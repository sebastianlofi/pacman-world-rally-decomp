#include "content/Convert.h"

#include "content/Texture.h"

#include <algorithm>

namespace pmr { namespace enh { namespace content {

void TextureLibrary::AddPcPack(const PackFile& pc, const std::set<std::string>* wanted)
{
    for (const auto& e : pc.entries)
        for (const auto& t : pc.Textures(e)) {
            if (m_items.count(t.name) || (wanted && !wanted->count(t.name)))
                continue;
            size_t n = PcTextureBytes(t.format, t.mips, t.Width(), t.Height());
            if ((uint64_t)t.b + n > e.data.size())
                continue;
            Item it;
            it.desc = t;
            it.data.assign(e.data.begin() + t.b, e.data.begin() + (long)(t.b + n));
            m_items.emplace(t.name, std::move(it));
        }
}

const TextureLibrary::Item* TextureLibrary::Find(const std::string& name) const
{
    auto it = m_items.find(name);
    return it == m_items.end() ? nullptr : &it->second;
}

std::vector<uint32_t> PspHeaderToPc(const std::vector<uint32_t>& h)
{
    if (h.size() != 0x20)
        return h;
    std::vector<uint32_t> out(h.begin(), h.begin() + kH_PspLocCount);
    out.insert(out.end(), h.begin() + kH_PspLocTable + 1, h.end());
    return out;
}

static void Append(Bytes& data, const Bytes& add, uint32_t& offset)
{
    while (data.size() & 0x1F)
        data.push_back(0);
    offset = (uint32_t)data.size();
    data.insert(data.end(), add.begin(), add.end());
}

bool ConvertPackTexturesToPc(const PackFile& psp, PackFile& pc, ConvertReport* report, std::string* error, const TextureLibrary* preferPc)
{
    ConvertReport rep;
    if (psp.platform != PackPlatform::PSP) {
        if (error)
            *error = "not a PSP pack";
        return false;
    }
    pc = psp;
    pc.platform = PackPlatform::PC;
    pc.version = 0x10B;
    for (size_t ei = 0; ei < pc.entries.size(); ei++) {
        PackFile::Entry& e = pc.entries[ei];
        const PackFile::Entry& src = psp.entries[ei];
        e.type = 0x10B;
        e.header = PspHeaderToPc(e.header);
        auto texs = psp.Textures(src);
        uint32_t table = src.H(kH_TexTable);
        for (size_t i = 0; i < texs.size(); i++) {
            const TexDesc& t = texs[i];
            TexDesc out = t;
            Bytes pixels;
            const TextureLibrary::Item* lib = preferPc ? preferPc->Find(t.name) : nullptr;
            if (lib) {
                out.format = lib->desc.format;
                out.mips = lib->desc.mips;
                out.log2W = lib->desc.log2W;
                out.log2H = lib->desc.log2H;
                pixels = lib->data;
                rep.fromPc++;
            } else {
                Image img;
                if (!DecodeTexture(psp, src, t, img)) {
                    rep.failed++;
                    continue;
                }
                out.format = 0xA0;
                out.mips = 0;
                pixels = EncodePcRgba(img);
                rep.converted++;
            }
            Append(e.data, pixels, out.b);
            out.a = 0;
            pc.SetTexture(e, i, out);
            // The pointer word moves from descriptor +4 (PSP record) to +8 (PC pixels).
            uint32_t from = table + 0x40 * (uint32_t)i + 4, to = from + 4;
            for (auto& r : e.relocs)
                if (r == from) {
                    r = to;
                    rep.relocsMoved++;
                }
            for (auto& f : e.ptrFixups)
                if (f.offset == from && (f.ref & 0xFFFF0000u) == 0) {
                    f.offset = to;
                    rep.relocsMoved++;
                }
        }
    }
    if (report)
        *report = rep;
    return true;
}

} } }
