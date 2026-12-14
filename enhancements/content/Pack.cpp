#include "content/Pack.h"

#include <algorithm>
#include <cctype>
#include <cstring>

namespace pmr { namespace enh { namespace content {

const char* PackPlatformName(PackPlatform p)
{
    switch (p) {
    case PackPlatform::PC: return "PC";
    case PackPlatform::PSP: return "PSP";
    case PackPlatform::GameCube: return "GameCube";
    case PackPlatform::PS2: return "PS2";
    case PackPlatform::Xbox: return "Xbox";
    default: return "unknown";
    }
}

PackPlatform DetectPackPlatform(const std::string& fileName, const Bytes& data)
{
    std::string ext;
    size_t dot = fileName.rfind('.');
    if (dot != std::string::npos)
        for (size_t i = dot + 1; i < fileName.size(); i++)
            ext += (char)std::tolower((unsigned char)fileName[i]);
    if (ext == "xpc") return PackPlatform::PC;
    if (ext == "xpp") return PackPlatform::PSP;
    if (ext == "xgc") return PackPlatform::GameCube;
    if (ext == "xps") return PackPlatform::PS2;
    if (ext == "xdx") return PackPlatform::Xbox;
    if (data.size() < 16)
        return PackPlatform::Unknown;
    if (Be32(data.data()) == 0x020100A0)
        return PackPlatform::GameCube;
    if (Le32(data.data() + 8) == 0x112)
        return PackPlatform::PSP;
    // PS2 packs align every entry header to 0x800 bytes.
    uint32_t n = Le32(data.data() + 12);
    if (n && data.size() >= 16 + 24 * (size_t)n && ((16 + 24 * n + Le32(data.data() + 16 + 20)) & 0x7FF) == 0)
        return PackPlatform::PS2;
    return PackPlatform::PC;
}

static uint32_t Pad32(uint32_t size) { return (size & 0x1F) ? 0x20 - (size & 0x1F) : 0; }

namespace {

struct Reader
{
    const Bytes& d;
    bool big;
    size_t pos;
    bool ok = true;
    uint32_t U32()
    {
        if (pos + 4 > d.size()) {
            ok = false;
            return 0;
        }
        uint32_t v = Rd32(d.data() + pos, big);
        pos += 4;
        return v;
    }
    void Raw(size_t n, Bytes& out)
    {
        if (pos + n > d.size()) {
            ok = false;
            return;
        }
        out.assign(d.begin() + (long)pos, d.begin() + (long)(pos + n));
        pos += n;
    }
    void Fixups(size_t n, std::vector<PackFixup>& out)
    {
        out.resize(n);
        for (auto& f : out) {
            f.offset = U32();
            f.ref = U32();
        }
    }
    void Words(size_t n, std::vector<uint32_t>& out)
    {
        out.resize(n);
        for (auto& w : out)
            w = U32();
    }
};

struct Writer
{
    Bytes& d;
    bool big;
    void U32(uint32_t v)
    {
        size_t p = d.size();
        d.resize(p + 4);
        Put32(d.data() + p, v, big);
    }
    void Raw(const Bytes& b) { d.insert(d.end(), b.begin(), b.end()); }
    void Fixups(const std::vector<PackFixup>& v)
    {
        for (const auto& f : v) {
            U32(f.offset);
            U32(f.ref);
        }
    }
    void Words(const std::vector<uint32_t>& v)
    {
        for (uint32_t w : v)
            U32(w);
    }
    // Pad of `size`, reusing the original bytes when the size did not change.
    void Pad(uint32_t size, const Bytes& original)
    {
        if (original.size() == size)
            Raw(original);
        else
            d.resize(d.size() + size, 0);
    }
};

}

static bool Err(std::string* e, const char* m)
{
    if (e)
        *e = m;
    return false;
}

bool PackFile::Parse(const Bytes& file, PackPlatform hint, std::string* error)
{
    entries.clear();
    trailer.clear();
    if (file.size() < 16)
        return Err(error, "file too small for a pack");
    if (Le32(file.data()) == 0x020100A0 && Le32(file.data() + 4) == 0x040100AF)
        bigEndian = false;
    else if (Be32(file.data()) == 0x020100A0 && Be32(file.data() + 4) == 0x040100AF)
        bigEndian = true;
    else
        return Err(error, "not a pack (bad magic)");
    platform = hint != PackPlatform::Unknown ? hint : DetectPackPlatform(std::string(), file);
    Reader r{ file, bigEndian, 0 };
    magic0 = r.U32();
    magic1 = r.U32();
    version = r.U32();
    uint32_t n = r.U32();
    if (n == 0 || n > 4096 || 16 + 24 * (size_t)n > file.size())
        return Err(error, "bad pack directory");
    if (version != 0x10B && version != 0x112)
        return Err(error, "unknown pack version");
    struct Dir { uint32_t w[6]; };
    std::vector<Dir> dir(n);
    for (auto& d : dir)
        for (auto& w : d.w)
            w = r.U32();
    size_t dirEnd = 16 + 24 * (size_t)n;
    size_t hwords = HeaderWords();
    size_t pos = dirEnd;
    entries.resize(n);
    for (uint32_t i = 0; i < n; i++) {
        Entry& e = entries[i];
        e.type = dir[i].w[0];
        e.group = dir[i].w[1];
        e.id = dir[i].w[2];
        e.unk = dir[i].w[3];
        e.dirSize = dir[i].w[4];
        size_t hdr = dirEnd + dir[i].w[5];
        if (hdr < pos || hdr + hwords * 4 > file.size() || e.dirSize > file.size() - hdr)
            return Err(error, "pack entries overlap or are out of order");
        e.lead.assign(file.begin() + (long)pos, file.begin() + (long)hdr);
        size_t entryEnd = hdr + e.dirSize;
        if (platform == PackPlatform::PS2) {
            // PS2 aligns the blocks inside an entry to sectors; kept as raw bytes (FORMATS.md).
            e.opaque = true;
            r.pos = hdr;
            r.Words(hwords, e.header);
            e.raw.assign(file.begin() + (long)hdr, file.begin() + (long)entryEnd);
            pos = entryEnd;
            continue;
        }
        r.pos = hdr;
        r.Words(hwords, e.header);
        uint32_t sndSize = e.H(kH_SoundSize), sndRelocs = e.H(kH_SoundRelocs);
        if (sndSize) {
            r.Words(sndRelocs, e.soundRelocs);
            r.Raw(Pad32(sndRelocs * 4), e.soundPad);
            r.Raw(sndSize, e.soundData);
        }
        r.Fixups(e.H(kH_TexFixups), e.texFixups);
        r.Fixups(e.H(kH_Links), e.links);
        r.Fixups(e.H(kH_HandleFixups), e.handleFixups);
        uint32_t tbl = (e.H(kH_TexFixups) + e.H(kH_Links) + e.H(kH_HandleFixups)) * 8;
        r.Raw(Pad32(tbl), e.tablePad);
        r.Raw(e.H(kH_DataSize), e.data);
        r.Fixups(e.H(kH_PtrFixups), e.ptrFixups);
        r.Words(e.H(kH_Relocs), e.relocs);
        if (!r.ok || r.pos > entryEnd)
            return Err(error, "pack entry is larger than its directory size");
        e.tail.assign(file.begin() + (long)r.pos, file.begin() + (long)entryEnd);
        pos = entryEnd;
    }
    trailer.assign(file.begin() + (long)pos, file.end());
    return true;
}

bool PackFile::Write(Bytes& out, std::string* error) const
{
    out.clear();
    Writer w{ out, bigEndian };
    size_t n = entries.size();
    if (n == 0)
        return Err(error, "pack has no entries");
    w.U32(magic0);
    w.U32(magic1);
    w.U32(version);
    w.U32((uint32_t)n);
    size_t dirPos = out.size();
    out.resize(out.size() + 24 * n, 0);
    size_t dirEnd = out.size();
    size_t hwords = HeaderWords();
    for (size_t i = 0; i < n; i++) {
        const Entry& e = entries[i];
        w.Raw(e.lead);
        size_t hdr = out.size();
        if (e.opaque) {
            w.Raw(e.raw);
        } else {
            std::vector<uint32_t> h = e.header;
            h.resize(hwords, 0);
            h[kH_DataSize] = (uint32_t)e.data.size();
            h[kH_SoundSize] = (uint32_t)e.soundData.size();
            h[kH_SoundRelocs] = e.soundData.empty() ? h[kH_SoundRelocs] : (uint32_t)e.soundRelocs.size();
            h[kH_Relocs] = (uint32_t)e.relocs.size();
            h[kH_TexFixups] = (uint32_t)e.texFixups.size();
            h[kH_HandleFixups] = (uint32_t)e.handleFixups.size();
            h[kH_Links] = (uint32_t)e.links.size();
            h[kH_PtrFixups] = (uint32_t)e.ptrFixups.size();
            w.Words(h);
            if (!e.soundData.empty()) {
                w.Words(e.soundRelocs);
                w.Pad(Pad32((uint32_t)e.soundRelocs.size() * 4), e.soundPad);
                w.Raw(e.soundData);
            }
            w.Fixups(e.texFixups);
            w.Fixups(e.links);
            w.Fixups(e.handleFixups);
            w.Pad(Pad32((uint32_t)(e.texFixups.size() + e.links.size() + e.handleFixups.size()) * 8), e.tablePad);
            w.Raw(e.data);
            w.Fixups(e.ptrFixups);
            w.Words(e.relocs);
            w.Raw(e.tail);
        }
        size_t size = out.size() - hdr;
        uint32_t d[6] = { e.type, e.group, e.id, e.unk, (uint32_t)size, (uint32_t)(hdr - dirEnd) };
        for (int k = 0; k < 6; k++)
            Put32(out.data() + dirPos + 24 * i + 4 * k, d[k], bigEndian);
    }
    w.Raw(trailer);
    return true;
}

PackFile::Entry* PackFile::Find(uint32_t group, uint32_t id)
{
    for (auto& e : entries)
        if (e.group == group && e.id == id)
            return &e;
    return nullptr;
}

uint32_t PackFile::Word(const Entry& e, uint32_t off) const
{
    if ((size_t)off + 4 > e.data.size())
        return 0;
    return Rd32(e.data.data() + off, bigEndian);
}

void PackFile::SetWord(Entry& e, uint32_t off, uint32_t value) const
{
    if ((size_t)off + 4 <= e.data.size())
        Put32(e.data.data() + off, value, bigEndian);
}

std::vector<TexDesc> PackFile::Textures(const Entry& e) const
{
    std::vector<TexDesc> out;
    uint32_t count = e.H(kH_TexCount), table = e.H(kH_TexTable);
    if (e.opaque || count == 0 || (uint64_t)table + (uint64_t)count * 0x40 > e.data.size())
        return out;
    for (uint32_t i = 0; i < count; i++) {
        const uint8_t* p = e.data.data() + table + 0x40 * i;
        TexDesc t;
        t.format = p[0];
        t.mips = p[1];
        t.log2W = p[2];
        t.log2H = p[3];
        t.a = Rd32(p + 4, bigEndian);
        t.b = Rd32(p + 8, bigEndian);
        size_t len = 0;
        while (len < 0x34 && p[12 + len])
            len++;
        t.name.assign((const char*)p + 12, len);
        out.push_back(t);
    }
    return out;
}

bool PackFile::SetTexture(Entry& e, size_t index, const TexDesc& t) const
{
    uint32_t count = e.H(kH_TexCount), table = e.H(kH_TexTable);
    if (index >= count || (uint64_t)table + (uint64_t)count * 0x40 > e.data.size() || t.name.size() >= 0x34)
        return false;
    uint8_t* p = e.data.data() + table + 0x40 * index;
    p[0] = t.format;
    p[1] = t.mips;
    p[2] = t.log2W;
    p[3] = t.log2H;
    Put32(p + 4, t.a, bigEndian);
    Put32(p + 8, t.b, bigEndian);
    std::memset(p + 12, 0, 0x34);
    std::memcpy(p + 12, t.name.data(), t.name.size());
    return true;
}

} } }
