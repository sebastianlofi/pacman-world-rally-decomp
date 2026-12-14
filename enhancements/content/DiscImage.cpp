#include "content/DiscImage.h"

#include "content/Inflate.h"

#include <algorithm>
#include <cctype>
#include <cstring>

namespace pmr { namespace enh { namespace content {

const char* DiscKindName(DiscKind k)
{
    switch (k) {
    case DiscKind::Psp: return "PSP";
    case DiscKind::Ps2: return "PS2";
    case DiscKind::GameCube: return "GameCube";
    case DiscKind::OtherIso: return "ISO 9660";
    default: return "unknown";
    }
}

static bool SetErr(std::string* e, const char* msg)
{
    if (e)
        *e = msg;
    return false;
}

// ---------------------------------------------------------------------------------------------
// CSO

bool CsoSource::Open(std::shared_ptr<ByteSource> src, std::string* error)
{
    m_src = std::move(src);
    uint8_t h[0x18];
    if (!m_src->Read(0, h, sizeof(h)) || std::memcmp(h, "CISO", 4) != 0)
        return SetErr(error, "not a CSO image");
    m_total = Le64(h + 8);
    m_blockSize = Le32(h + 0x10);
    unsigned ver = h[0x14];
    m_align = h[0x15];
    if (ver > 1)
        return SetErr(error, "CSO version 2 (LZ4) is not supported; use a v1 CSO or a plain ISO");
    if (m_blockSize < 0x800 || m_blockSize > (1u << 20) || (m_blockSize & (m_blockSize - 1)) || m_total == 0 || m_align > 16)
        return SetErr(error, "bad CSO header");
    uint64_t blocks = (m_total + m_blockSize - 1) / m_blockSize;
    if (blocks > (1u << 26))
        return SetErr(error, "bad CSO header");
    Bytes idx;
    if (!m_src->ReadRange(0x18, (blocks + 1) * 4, idx))
        return SetErr(error, "truncated CSO index");
    m_index.resize((size_t)blocks + 1);
    for (size_t i = 0; i < m_index.size(); i++)
        m_index[i] = Le32(idx.data() + 4 * i);
    m_cached = 0xFFFFFFFF;
    return true;
}

bool CsoSource::LoadBlock(uint32_t block)
{
    if (block == m_cached)
        return true;
    if (block + 1 >= m_index.size())
        return false;
    uint64_t start = (uint64_t)(m_index[block] & 0x7FFFFFFF) << m_align;
    uint64_t end = (uint64_t)(m_index[block + 1] & 0x7FFFFFFF) << m_align;
    if (end < start || end - start > m_blockSize * 2u + 64)
        return false;
    bool plain = (m_index[block] & 0x80000000u) != 0;
    if (plain) {
        m_block.resize(m_blockSize);
        size_t n = (size_t)std::min<uint64_t>(end - start, m_blockSize);
        std::fill(m_block.begin(), m_block.end(), 0);
        if (!m_src->Read(start, m_block.data(), n))
            return false;
    } else {
        if (!m_src->ReadRange(start, end - start, m_tmp))
            return false;
        m_block.clear();
        if (!InflateRaw(m_tmp.data(), m_tmp.size(), m_block, m_blockSize))
            return false;
        m_block.resize(m_blockSize, 0);
    }
    m_cached = block;
    return true;
}

bool CsoSource::Read(uint64_t off, void* dst, size_t n)
{
    if (off > m_total || n > m_total - off)
        return false;
    uint8_t* d = (uint8_t*)dst;
    while (n) {
        uint32_t block = (uint32_t)(off / m_blockSize);
        size_t in = (size_t)(off % m_blockSize);
        size_t k = std::min<size_t>(n, m_blockSize - in);
        if (!LoadBlock(block))
            return false;
        std::memcpy(d, m_block.data() + in, k);
        d += k;
        off += k;
        n -= k;
    }
    return true;
}

// ---------------------------------------------------------------------------------------------
// GameCube CISO

bool GcCisoSource::Open(std::shared_ptr<ByteSource> src, std::string* error)
{
    m_src = std::move(src);
    Bytes h;
    if (!m_src->ReadRange(0, 0x8000, h) || std::memcmp(h.data(), "CISO", 4) != 0)
        return SetErr(error, "not a GameCube CISO image");
    m_blockSize = Le32(h.data() + 4);
    if (m_blockSize < 0x8000 || m_blockSize > (64u << 20))
        return SetErr(error, "bad CISO block size");
    m_map.assign(0x7FF8, -1);
    int64_t n = 0, last = -1;
    for (size_t i = 0; i < 0x7FF8; i++) {
        if (h[8 + i]) {
            m_map[i] = n++;
            last = (int64_t)i;
        }
    }
    m_size = (uint64_t)(last + 1) * m_blockSize;
    if (0x8000 + (uint64_t)n * m_blockSize > m_src->Size() + m_blockSize)
        return SetErr(error, "truncated CISO image");
    return true;
}

bool GcCisoSource::Read(uint64_t off, void* dst, size_t n)
{
    if (off > m_size || n > m_size - off)
        return false;
    uint8_t* d = (uint8_t*)dst;
    while (n) {
        uint64_t block = off / m_blockSize;
        uint64_t in = off % m_blockSize;
        size_t k = (size_t)std::min<uint64_t>(n, m_blockSize - in);
        int64_t idx = m_map[(size_t)block];
        if (idx < 0) {
            std::memset(d, 0, k);
        } else {
            uint64_t pos = 0x8000 + (uint64_t)idx * m_blockSize + in;
            // The last stored block may be cut short in the file.
            uint64_t avail = pos < m_src->Size() ? m_src->Size() - pos : 0;
            size_t r = (size_t)std::min<uint64_t>(k, avail);
            if (r && !m_src->Read(pos, d, r))
                return false;
            std::memset(d + r, 0, k - r);
        }
        d += k;
        off += k;
        n -= k;
    }
    return true;
}

// ---------------------------------------------------------------------------------------------
// Stream

bool StreamSource::Restart()
{
    m_r = m_open();
    m_pos = 0;
    m_restarts++;
    return m_r != nullptr;
}

bool StreamSource::Read(uint64_t off, void* dst, size_t n)
{
    if (off > m_size || n > m_size - off)
        return false;
    if (off + n <= m_head.size()) {
        if (n)
            std::memcpy(dst, m_head.data() + off, n);
        return true;
    }
    if (!m_r || off < m_pos) {
        if (!Restart())
            return false;
    }
    uint8_t tmp[1 << 15];
    // Skip forward, filling the head cache on the way.
    while (m_pos < off) {
        size_t want = (size_t)std::min<uint64_t>(sizeof(tmp), off - m_pos);
        size_t got = m_r->Read(tmp, want);
        if (!got)
            return false;
        if (m_pos == m_head.size() && m_head.size() < m_headMax)
            m_head.insert(m_head.end(), tmp, tmp + std::min<size_t>(got, m_headMax - m_head.size()));
        m_pos += got;
    }
    uint8_t* d = (uint8_t*)dst;
    size_t done = 0;
    while (done < n) {
        size_t got = m_r->Read(d + done, n - done);
        if (!got)
            return false;
        if (m_pos == m_head.size() && m_head.size() < m_headMax)
            m_head.insert(m_head.end(), d + done, d + done + std::min<size_t>(got, m_headMax - m_head.size()));
        m_pos += got;
        done += got;
    }
    return !m_r->Failed();
}

// ---------------------------------------------------------------------------------------------
// File systems

static std::string Lower(std::string s)
{
    for (auto& c : s)
        c = (char)std::tolower((unsigned char)c);
    return s;
}

const DiscFile* Disc::Find(const std::string& pathOrName) const
{
    std::string want = Lower(pathOrName);
    for (auto& c : want)
        if (c == '\\')
            c = '/';
    while (!want.empty() && want[0] == '/')
        want.erase(0, 1);
    bool byName = want.find('/') == std::string::npos;
    for (const auto& f : files) {
        std::string p = Lower(f.path);
        if (p == want)
            return &f;
        if (byName) {
            size_t s = p.rfind('/');
            if ((s == std::string::npos ? p : p.substr(s + 1)) == want)
                return &f;
        }
    }
    return nullptr;
}

bool Disc::ExtractInOrder(const std::vector<const DiscFile*>& want, const std::function<bool(const DiscFile&, const Bytes&)>& sink)
{
    std::vector<const DiscFile*> order(want);
    std::sort(order.begin(), order.end(), [](const DiscFile* a, const DiscFile* b) { return a->offset < b->offset; });
    Bytes data;
    for (const DiscFile* f : order) {
        if (!ReadFile(*f, data))
            return false;
        if (!sink(*f, data))
            return false;
    }
    return true;
}

static std::string Trim(const char* p, size_t n)
{
    std::string s(p, n);
    while (!s.empty() && (s.back() == ' ' || s.back() == 0))
        s.pop_back();
    return s;
}

bool ReadIso9660(ByteSource& img, std::vector<DiscFile>& files, std::string* volumeId, std::string* systemId)
{
    files.clear();
    uint8_t pvd[2048];
    bool found = false;
    for (uint32_t s = 16; s < 32; s++) {
        if (!img.Read((uint64_t)s * 2048, pvd, 2048))
            return false;
        if (std::memcmp(pvd + 1, "CD001", 5) != 0)
            return false;
        if (pvd[0] == 1) {
            found = true;
            break;
        }
        if (pvd[0] == 255)
            break;
    }
    if (!found)
        return false;
    if (systemId)
        *systemId = Trim((const char*)pvd + 8, 32);
    if (volumeId)
        *volumeId = Trim((const char*)pvd + 40, 32);
    const uint8_t* root = pvd + 156;
    struct Dir { uint32_t lba, size; std::string prefix; int depth; };
    std::vector<Dir> stack{ { Le32(root + 2), Le32(root + 10), std::string(), 0 } };
    size_t visited = 0;
    while (!stack.empty()) {
        Dir d = stack.back();
        stack.pop_back();
        if (++visited > 100000 || d.depth > 32 || d.size > (16u << 20))
            return false;
        Bytes buf;
        if (!img.ReadRange((uint64_t)d.lba * 2048, d.size, buf))
            return false;
        size_t p = 0;
        while (p < buf.size()) {
            unsigned len = buf[p];
            if (len == 0) {
                p = (p / 2048 + 1) * 2048;
                continue;
            }
            if (len < 34 || p + len > buf.size())
                break;
            const uint8_t* r = buf.data() + p;
            unsigned nameLen = r[32];
            std::string name((const char*)r + 33, std::min<unsigned>(nameLen, len - 33));
            uint8_t flags = r[25];
            uint32_t lba = Le32(r + 2), size = Le32(r + 10);
            p += len;
            if (nameLen == 1 && (name[0] == 0 || name[0] == 1))
                continue;
            size_t semi = name.find(';');
            if (semi != std::string::npos)
                name.resize(semi);
            if (!name.empty() && name.back() == '.')
                name.pop_back();
            std::string path = d.prefix.empty() ? name : d.prefix + "/" + name;
            if (flags & 2) {
                stack.push_back({ lba, size, path, d.depth + 1 });
            } else {
                DiscFile f;
                f.path = path;
                f.offset = (uint64_t)lba * 2048;
                f.size = size;
                files.push_back(f);
            }
        }
    }
    return true;
}

bool ReadGameCubeFst(ByteSource& img, std::vector<DiscFile>& files, std::string* gameId)
{
    files.clear();
    uint8_t h[0x440];
    if (!img.Read(0, h, sizeof(h)) || Be32(h + 0x1C) != 0xC2339F3Du)
        return false;
    if (gameId)
        *gameId = std::string((const char*)h, 6);
    uint32_t fstOff = Be32(h + 0x424), fstSize = Be32(h + 0x428);
    if (fstSize < 12 || fstSize > (16u << 20))
        return false;
    Bytes fst;
    if (!img.ReadRange(fstOff, fstSize, fst))
        return false;
    uint32_t n = Be32(fst.data() + 8);
    if (n == 0 || (uint64_t)n * 12 > fst.size())
        return false;
    const char* strings = (const char*)fst.data() + n * 12;
    size_t strLen = fst.size() - n * 12;
    auto nameAt = [&](uint32_t o) -> std::string {
        if (o >= strLen)
            return std::string();
        size_t e = o;
        while (e < strLen && strings[e])
            e++;
        return std::string(strings + o, e - o);
    };
    std::vector<std::pair<uint32_t, std::string>> stack{ { n, std::string() } };
    for (uint32_t i = 1; i < n; i++) {
        while (stack.size() > 1 && i >= stack.back().first)
            stack.pop_back();
        const uint8_t* e = fst.data() + i * 12;
        uint32_t w0 = Be32(e), w1 = Be32(e + 4), w2 = Be32(e + 8);
        std::string name = nameAt(w0 & 0xFFFFFF);
        std::string path = stack.back().second.empty() ? name : stack.back().second + "/" + name;
        if (w0 >> 24) {
            if (w2 <= i || w2 > n)
                return false;
            stack.push_back({ w2, path });
        } else {
            DiscFile f;
            f.path = path;
            f.offset = w1;
            f.size = w2;
            files.push_back(f);
        }
    }
    return true;
}

static std::string Ext(const std::string& name)
{
    size_t dot = name.rfind('.');
    return dot == std::string::npos ? std::string() : Lower(name.substr(dot + 1));
}

std::unique_ptr<Disc> OpenDiscSource(std::shared_ptr<ByteSource> src, const std::string& nameHint, std::string* error)
{
    std::unique_ptr<Disc> disc(new Disc());
    uint8_t magic[0x20] = {};
    if (!src->Read(0, magic, std::min<uint64_t>(sizeof(magic), src->Size()))) {
        SetErr(error, "cannot read the image");
        return nullptr;
    }
    std::string container = "iso";
    if (std::memcmp(magic, "7z\xBC\xAF\x27\x1C", 6) == 0) {
        auto arc = std::make_shared<SevenZipArchive>();
        if (!arc->Open(src)) {
            SetErr(error, arc->Error().c_str());
            return nullptr;
        }
        // The disc image: the largest member with an image extension, else the largest member.
        int best = -1;
        for (size_t i = 0; i < arc->Files().size(); i++) {
            const auto& f = arc->Files()[i];
            if (!f.hasStream)
                continue;
            std::string e = Ext(f.name);
            bool image = e == "iso" || e == "cso" || e == "ciso" || e == "gcm" || e == "bin";
            if (best < 0)
                best = (int)i;
            else {
                const auto& b = arc->Files()[(size_t)best];
                std::string be = Ext(b.name);
                bool bImage = be == "iso" || be == "cso" || be == "ciso" || be == "gcm" || be == "bin";
                if ((image && !bImage) || (image == bImage && f.size > b.size))
                    best = (int)i;
            }
        }
        if (best < 0) {
            SetErr(error, "the archive holds no files");
            return nullptr;
        }
        size_t idx = (size_t)best;
        uint64_t size = arc->Files()[idx].size;
        auto stream = std::make_shared<StreamSource>([arc, idx]() { return arc->OpenFile(idx); }, size);
        std::string inner;
        std::unique_ptr<Disc> d = OpenDiscSource(stream, arc->Files()[idx].name, &inner);
        if (!d) {
            SetErr(error, inner.c_str());
            return nullptr;
        }
        d->container = "7z+" + d->container;
        return d;
    }
    std::shared_ptr<ByteSource> img = src;
    if (std::memcmp(magic, "CISO", 4) == 0) {
        uint32_t w4 = Le32(magic + 4), bs = Le32(magic + 0x10);
        bool cso = (w4 == 0x18 || w4 == 0) && bs >= 0x800 && bs <= 0x10000 && (bs & (bs - 1)) == 0;
        std::string err;
        if (cso) {
            auto c = std::make_shared<CsoSource>();
            if (!c->Open(src, &err)) {
                SetErr(error, err.c_str());
                return nullptr;
            }
            img = c;
            container = "cso";
        } else {
            auto c = std::make_shared<GcCisoSource>();
            if (!c->Open(src, &err)) {
                SetErr(error, err.c_str());
                return nullptr;
            }
            img = c;
            container = "ciso";
        }
    }
    disc->image = img;
    disc->container = container;
    uint8_t gc[0x20];
    if (img->Read(0, gc, sizeof(gc)) && Be32(gc + 0x1C) == 0xC2339F3Du) {
        if (!ReadGameCubeFst(*img, disc->files, &disc->gameId)) {
            SetErr(error, "bad GameCube file system");
            return nullptr;
        }
        disc->kind = DiscKind::GameCube;
        return disc;
    }
    std::string vol, sys;
    if (!ReadIso9660(*img, disc->files, &vol, &sys)) {
        SetErr(error, Ext(nameHint) == "7z" ? "unsupported archive content" : "not a PSP / PS2 / GameCube disc image");
        return nullptr;
    }
    disc->kind = DiscKind::OtherIso;
    if (const DiscFile* umd = disc->Find("UMD_DATA.BIN")) {
        Bytes b;
        if (umd->size < 256 && disc->ReadFile(*umd, b)) {
            std::string s(b.begin(), b.end());
            disc->gameId = s.substr(0, s.find('|'));
        }
        disc->kind = DiscKind::Psp;
    } else if (disc->Find("PSP_GAME/PARAM.SFO")) {
        disc->kind = DiscKind::Psp;
    } else if (const DiscFile* cnf = disc->Find("SYSTEM.CNF")) {
        Bytes b;
        if (cnf->size < 4096 && disc->ReadFile(*cnf, b)) {
            std::string s(b.begin(), b.end());
            size_t p = s.find("cdrom0:");
            if (p != std::string::npos) {
                p += 7;
                while (p < s.size() && (s[p] == '\\' || s[p] == '/'))
                    p++;
                size_t e = s.find_first_of(";\r\n", p);
                disc->gameId = s.substr(p, e == std::string::npos ? std::string::npos : e - p);
            }
        }
        disc->kind = DiscKind::Ps2;
    }
    return disc;
}

std::unique_ptr<Disc> OpenDisc(const std::string& path, std::string* error)
{
    auto f = std::make_shared<FileSource>();
    if (!f->Open(path)) {
        SetErr(error, "cannot open the file");
        return nullptr;
    }
    return OpenDiscSource(f, path, error);
}

} } }
