#include "content/Zip.h"
#include "content/Inflate.h"

#include <algorithm>

namespace pmr { namespace enh { namespace content {

bool ZipArchive::Open(std::shared_ptr<ByteSource> src)
{
    m_src = std::move(src);
    m_files.clear();
    uint64_t size = m_src->Size();
    if (size < 22)
        return Fail("not a zip archive");
    uint64_t tail = std::min<uint64_t>(size, 0x10000 + 22);
    Bytes t;
    if (!m_src->ReadRange(size - tail, tail, t))
        return Fail("read error");
    int64_t eocd = -1;
    for (int64_t i = (int64_t)t.size() - 22; i >= 0; i--)
        if (Le32(&t[(size_t)i]) == 0x06054b50) {
            eocd = i;
            break;
        }
    if (eocd < 0)
        return Fail("not a zip archive");
    const uint8_t* e = &t[(size_t)eocd];
    uint64_t count = Le16(e + 10), cdSize = Le32(e + 12), cdOff = Le32(e + 16);
    if (count == 0xFFFF || cdSize == 0xFFFFFFFFu || cdOff == 0xFFFFFFFFu) {
        // Zip64 end-of-central-directory locator just before the EOCD.
        uint64_t locPos = size - tail + (uint64_t)eocd - 20;
        uint8_t loc[20];
        if ((uint64_t)eocd + (size - tail) < 20 || !m_src->Read(locPos, loc, 20) || Le32(loc) != 0x07064b50)
            return Fail("bad zip64 locator");
        uint8_t z[56];
        if (!m_src->Read(Le64(loc + 8), z, 56) || Le32(z) != 0x06064b50)
            return Fail("bad zip64 directory");
        count = Le64(z + 32);
        cdSize = Le64(z + 40);
        cdOff = Le64(z + 48);
    }
    if (cdOff + cdSize > size || cdSize > (256u << 20))
        return Fail("bad central directory");
    Bytes cd;
    if (!m_src->ReadRange(cdOff, cdSize, cd))
        return Fail("read error");
    size_t p = 0;
    for (uint64_t i = 0; i < count; i++) {
        if (p + 46 > cd.size() || Le32(&cd[p]) != 0x02014b50)
            return Fail("bad central directory entry");
        const uint8_t* h = &cd[p];
        File f;
        uint16_t flags = Le16(h + 8);
        f.method = Le16(h + 10);
        f.crc = Le32(h + 16);
        f.packedSize = Le32(h + 20);
        f.size = Le32(h + 24);
        size_t nameLen = Le16(h + 28), extraLen = Le16(h + 30), commentLen = Le16(h + 32);
        f.localOffset = Le32(h + 42);
        f.encrypted = (flags & 1) != 0;
        if (p + 46 + nameLen + extraLen + commentLen > cd.size())
            return Fail("bad central directory entry");
        f.name.assign((const char*)h + 46, nameLen);
        std::replace(f.name.begin(), f.name.end(), '\\', '/');
        f.isDir = !f.name.empty() && f.name.back() == '/';
        // Zip64 extra field: the 0xFFFFFFFF fields follow in order size, packed, offset.
        const uint8_t* x = h + 46 + nameLen;
        size_t xp = 0;
        while (xp + 4 <= extraLen) {
            uint16_t id = Le16(x + xp), len = Le16(x + xp + 2);
            if (xp + 4 + len > extraLen)
                break;
            if (id == 1) {
                const uint8_t* v = x + xp + 4;
                size_t vp = 0;
                if (f.size == 0xFFFFFFFFu && vp + 8 <= len) { f.size = Le64(v + vp); vp += 8; }
                if (f.packedSize == 0xFFFFFFFFu && vp + 8 <= len) { f.packedSize = Le64(v + vp); vp += 8; }
                if (f.localOffset == 0xFFFFFFFFu && vp + 8 <= len) { f.localOffset = Le64(v + vp); vp += 8; }
            }
            xp += 4 + len;
        }
        m_files.push_back(f);
        p += 46 + nameLen + extraLen + commentLen;
    }
    return true;
}

std::shared_ptr<ByteSource> ZipArchive::OpenFile(size_t index, uint64_t maxInflate)
{
    if (index >= m_files.size()) {
        m_error = "no such member";
        return nullptr;
    }
    const File& f = m_files[index];
    if (f.encrypted) {
        m_error = "encrypted zip members are not supported";
        return nullptr;
    }
    uint8_t lh[30];
    if (!m_src->Read(f.localOffset, lh, 30) || Le32(lh) != 0x04034b50) {
        m_error = "bad local header";
        return nullptr;
    }
    uint64_t data = f.localOffset + 30 + Le16(lh + 26) + Le16(lh + 28);
    if (data + f.packedSize > m_src->Size()) {
        m_error = "member runs past the end of the archive";
        return nullptr;
    }
    if (f.method == 0)
        return std::make_shared<SubSource>(m_src, data, f.size);
    if (f.method != 8) {
        m_error = "unsupported zip compression method (only stored and deflate)";
        return nullptr;
    }
    if (f.size > maxInflate) {
        m_error = "the compressed member is too large to read in memory; extract the archive first";
        return nullptr;
    }
    Bytes packed, out;
    if (!m_src->ReadRange(data, f.packedSize, packed)) {
        m_error = "read error";
        return nullptr;
    }
    out.reserve((size_t)f.size);
    if (!InflateRaw(packed.data(), packed.size(), out, (size_t)f.size) || out.size() != f.size || Crc32(out.data(), out.size()) != f.crc) {
        m_error = "corrupt zip member";
        return nullptr;
    }
    return std::make_shared<MemorySource>(std::move(out));
}

} } }
