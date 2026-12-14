#include "content/convert/Models.h"

#include "content/convert/GeVertex.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace pmr { namespace enh { namespace content {

const char* MeshKindName(MeshKind k)
{
    switch (k) {
    case MeshKind::None: return "none";
    case MeshKind::Empty: return "empty";
    case MeshKind::Normal: return "normal";
    case MeshKind::Skinned: return "skinned";
    case MeshKind::Shadow: return "shadow";
    }
    return "?";
}

PointerSet::PointerSet(const PackFile::Entry& e)
{
    m_sorted = e.relocs;
    for (const PackFixup& f : e.ptrFixups)
        if ((f.ref & 0xFFFF0000u) == 0)
            m_sorted.push_back(f.offset);
    std::sort(m_sorted.begin(), m_sorted.end());
}

bool PointerSet::Has(uint32_t off) const
{
    return std::binary_search(m_sorted.begin(), m_sorted.end(), off);
}

namespace {

struct Reader
{
    const PackFile& pack;
    const PackFile::Entry& e;
    uint32_t W(uint32_t off) const { return (uint64_t)off + 4 <= e.data.size() ? pack.Word(e, off) : 0; }
    uint16_t H(uint32_t off) const
    {
        if ((uint64_t)off + 2 > e.data.size())
            return 0;
        return pack.bigEndian ? Be16(e.data.data() + off) : Le16(e.data.data() + off);
    }
    float F(uint32_t off) const
    {
        uint32_t u = W(off);
        float f;
        std::memcpy(&f, &u, 4);
        return f;
    }
    bool In(uint32_t off, uint64_t n) const { return (uint64_t)off + n <= e.data.size(); }
};

bool NameAt(const Bytes& d, uint32_t off, std::string* out)
{
    if (off >= d.size())
        return false;
    size_t end = off;
    while (end < d.size() && end - off < 160 && d[end] >= 0x20 && d[end] < 0x7F)
        end++;
    if (end >= d.size() || d[end] != 0 || end - off < 4)
        return false;
    std::string s(d.begin() + off, d.begin() + (long)end);
    if (s.compare(s.size() - 3, 3, ".gx") != 0)
        return false;
    *out = s;
    return true;
}

uint32_t PspMask(uint32_t vtype)
{
    GeLayout l = GeVertexLayout(vtype);
    return kMaskPos | (l.normal ? kMaskNormal : 0) | (l.color ? kMaskColor : 0) | (l.tex ? kMaskUv : 0) | (l.weight ? kMaskSkin : 0);
}

}   // namespace

std::vector<ModelRecord> FindModels(const PackFile& pack, const PackFile::Entry& e, uint16_t version)
{
    std::vector<ModelRecord> out;
    PointerSet ptr(e);
    Reader r{ pack, e };
    const Bytes& d = e.data;
    for (uint32_t o = 0; o + 0x10 <= d.size(); o += 4) {
        if (r.H(o) != version)
            continue;
        uint16_t lods = r.H(o + 2);
        if (lods == 0 || lods > 8 || !ptr.Has(o + 4) || !ptr.Has(o + 8))
            continue;
        ModelRecord m;
        if (!NameAt(d, r.W(o + 8), &m.name))
            continue;
        uint32_t lists = r.W(o + 4);
        if (!r.In(lists, 8u * lods))
            continue;
        bool ok = true;
        for (uint32_t l = 0; l < lods && ok; l++) {
            uint32_t n = r.W(lists + 8 * l), arr = r.W(lists + 8 * l + 4);
            if (n > 1024 || (n && (!ptr.Has(lists + 8 * l + 4) || !r.In(arr, 4ull * n)))) {
                ok = false;
                break;
            }
            std::vector<uint32_t> meshes;
            for (uint32_t k = 0; k < n; k++) {
                uint32_t mesh = ptr.Has(arr + 4 * k) ? r.W(arr + 4 * k) : 0;
                if (mesh && !r.In(mesh, 0x60))
                    mesh = 0;
                meshes.push_back(mesh);
            }
            m.lods.push_back(meshes);
        }
        if (!ok)
            continue;
        m.offset = o;
        m.version = version;
        out.push_back(std::move(m));
    }
    return out;
}

std::set<std::string> ModelNames(const PackFile& pack, const PackFile::Entry& e, uint16_t version)
{
    std::set<std::string> s;
    for (const ModelRecord& m : FindModels(pack, e, version))
        s.insert(m.name);
    return s;
}

std::string MaterialKey(const PackFile& pack, const PackFile::Entry& e, uint32_t m)
{
    if (!m || (uint64_t)m + 0x38 > e.data.size())
        return std::string();
    std::string k(e.data.begin() + m + 4, e.data.begin() + m + 0x28);
    k.append(e.data.begin() + m + 0x2C, e.data.begin() + m + 0x38);
    // The texture slot holds the pack's own texture index (the loader replaces it through a
    // texture fixup): compare the texture's name instead.
    uint32_t slot = m + 0x28;
    k += '|';
    bool named = false;
    for (const PackFixup& f : e.texFixups)
        if (f.offset == slot) {
            if (f.ref >> 16) {
                k += "pack" + std::to_string(f.ref >> 16) + ":" + std::to_string(f.ref & 0xFFFF);
            } else {
                uint32_t idx = f.ref & 0xFFFF, table = e.H(kH_TexTable);
                if (idx < e.H(kH_TexCount) && (uint64_t)table + 0x40ull * (idx + 1) <= e.data.size()) {
                    const char* name = (const char*)e.data.data() + table + 0x40 * idx + 0x0C;
                    k.append(name, strnlen(name, 0x34));
                }
            }
            named = true;
            break;
        }
    if (!named)
        k += std::to_string(pack.Word(e, slot) & 0xFFFF);
    return k;
}

MeshKind PspMeshKind(const PackFile& pack, const PackFile::Entry& e, uint32_t m)
{
    Reader r{ pack, e };
    if (!m || !r.In(m, 0x68))
        return MeshKind::None;
    if (r.W(m) == 2)
        return MeshKind::Shadow;
    uint32_t vt = r.W(m + 0x44), nb = r.W(m + 0x3C);
    if (!vt || !nb)
        return MeshKind::Empty;
    return GeVertexLayout(vt).weight ? MeshKind::Skinned : MeshKind::Normal;
}

bool ReadPcMesh(const PackFile& pack, const PackFile::Entry& e, uint32_t m, PcMesh& out, std::string* error)
{
    Reader r{ pack, e };
    out = PcMesh();
    if (!m || !r.In(m, 0x60)) {
        out.kind = MeshKind::None;
        return true;
    }
    out.mType = r.W(m);
    out.material = MaterialKey(pack, e, m);
    out.vertices = r.W(m + 0x38);
    out.mask = r.W(m + 0x3C);
    bool skinned = r.W(m + 0x40) == 1;
    out.kind = out.mType == 2 ? MeshKind::Shadow : skinned ? MeshKind::Skinned : out.vertices == 0 ? MeshKind::Empty : MeshKind::Normal;
    uint32_t vc = out.vertices;
    if (vc > 4000000) {
        if (error)
            *error = "vertex count out of range";
        return false;
    }
    auto floats = [&](uint32_t ptr, uint32_t per, std::vector<float>& dst) {
        if (!ptr)
            return true;
        if (!r.In(ptr, 4ull * per * vc))
            return false;
        dst.resize((size_t)per * vc);
        for (size_t i = 0; i < dst.size(); i++)
            dst[i] = r.F(ptr + 4 * (uint32_t)i);
        return true;
    };
    auto bytes = [&](uint32_t ptr, uint32_t per, Bytes& dst) {
        if (!ptr)
            return true;
        if (!r.In(ptr, (uint64_t)per * vc))
            return false;
        dst.assign(e.data.begin() + ptr, e.data.begin() + (long)(ptr + per * vc));
        return true;
    };
    if (!floats(r.W(m + 0x44), 3, out.pos) || !bytes(r.W(m + 0x48), 4, out.color) || !floats(r.W(m + 0x4C), 3, out.normal) ||
        !floats(r.W(m + 0x50), 2, out.uv) || !bytes(r.W(m + 0x54), 1, out.bone)) {
        if (error)
            *error = "vertex arrays out of range";
        return false;
    }
    uint32_t nd = r.W(m + 0x58), dr = r.W(m + 0x5C);
    if (nd > 4096 || (nd && !r.In(dr, 16ull * nd))) {
        if (error)
            *error = "draw records out of range";
        return false;
    }
    for (uint32_t i = 0; i < nd; i++) {
        PcDraw d;
        d.tris = r.W(dr + 16 * i);
        d.first = r.W(dr + 16 * i + 4);
        uint32_t nbones = r.W(dr + 16 * i + 8), bl = r.W(dr + 16 * i + 12);
        if (skinned && nbones && nbones <= 64 && r.In(bl, 2ull * nbones))
            for (uint32_t k = 0; k < nbones; k++)
                d.bones.push_back(r.H(bl + 2 * k));
        if ((uint64_t)d.first + 3ull * d.tris > vc) {
            if (error)
                *error = "draw past the vertex arrays";
            return false;
        }
        out.draws.push_back(d);
    }
    return true;
}

bool DecodePspMesh(const PackFile& pack, const PackFile::Entry& e, uint32_t m, PcMesh& out, std::string* error)
{
    Reader r{ pack, e };
    out = PcMesh();
    out.kind = PspMeshKind(pack, e, m);
    if (out.kind == MeshKind::None)
        return true;
    out.pspSourceVertices = r.W(m + 0x38);
    out.material = MaterialKey(pack, e, m);
    if (out.kind == MeshKind::Empty) {
        out.mType = r.W(m);
        return true;
    }
    if (out.kind == MeshKind::Shadow) {
        if (error)
            *error = "shadow mesh (no PC source)";
        return false;
    }
    uint32_t vt = r.W(m + 0x44), nb = r.W(m + 0x3C), batches = r.W(m + 0x64);
    GeScale sc;
    for (int k = 0; k < 3; k++)
        sc.pos[k] = r.F(m + 0x4C + 4 * (uint32_t)k);
    sc.uv[0] = r.F(m + 0x58);
    sc.uv[1] = r.F(m + 0x5C);
    if (nb > 4096 || !r.In(batches, 0x24ull * nb)) {
        if (error)
            *error = "batch table out of range";
        return false;
    }
    bool skinned = out.kind == MeshKind::Skinned;
    out.mType = skinned ? 1 : r.W(m);
    out.mask = PspMask(vt);
    std::vector<uint16_t> boneList;
    std::vector<uint32_t> tris;
    std::vector<GeVertex> verts;
    for (uint32_t b = 0; b < nb; b++) {
        uint32_t q = batches + 0x24 * b;
        uint32_t nbones = r.W(q), count = r.W(q + 0x14) & 0xFFFF, extra = r.W(q + 0x18), prim = r.W(q + 0x1C), vx = r.W(q + 0x20);
        GeLayout lay = GeVertexLayout(vt | extra);
        if (!lay.valid) {
            if (error)
                *error = "unsupported vertex type";
            return false;
        }
        if (lay.pos == 2)
            out.quantStep = std::max(out.quantStep, std::max(std::fabs(sc.pos[0]), std::max(std::fabs(sc.pos[1]), std::fabs(sc.pos[2]))) / 32768.0f);
        else if (lay.pos == 1)
            out.quantStep = std::max(out.quantStep, std::max(std::fabs(sc.pos[0]), std::max(std::fabs(sc.pos[1]), std::fabs(sc.pos[2]))) / 128.0f);
        verts.clear();
        if (vx >= e.data.size() || !DecodeGeVertices(e.data.data() + vx, e.data.size() - vx, lay, count, sc, verts)) {
            if (error)
                *error = "vertices out of range";
            return false;
        }
        tris.clear();
        if (!GeTriangulate((int)prim, verts, 0, verts.size(), lay, tris)) {
            if (error)
                *error = "unsupported primitive " + std::to_string(prim);
            return false;
        }
        for (uint32_t idx : tris) {
            const GeVertex& v = verts[idx];
            out.pos.insert(out.pos.end(), v.pos, v.pos + 3);
            if (out.mask & kMaskNormal)
                out.normal.insert(out.normal.end(), v.normal, v.normal + 3);
            if (out.mask & kMaskUv)
                out.uv.insert(out.uv.end(), v.uv, v.uv + 2);
            if (out.mask & kMaskColor)
                out.color.insert(out.color.end(), v.rgba, v.rgba + 4);
            if (skinned) {
                // The PC skins with one bone per vertex: the one with the largest weight.
                int best = 0;
                for (int k = 1; k < lay.weights && k < 8; k++)
                    if (v.weight[k] > v.weight[best])
                        best = k;
                uint16_t bone = (uint32_t)best < nbones && best < 8 ? r.H(q + 4 + 2 * (uint32_t)best) : r.H(q + 4);
                out.bone.push_back((uint8_t)bone);
                if (std::find(boneList.begin(), boneList.end(), bone) == boneList.end())
                    boneList.push_back(bone);
            }
        }
    }
    out.vertices = (uint32_t)(out.pos.size() / 3);
    if (out.vertices) {
        PcDraw d;
        d.tris = out.vertices / 3;
        d.first = 0;
        if (skinned)
            d.bones = boneList;
        out.draws.push_back(d);
    }
    return true;
}

namespace {

void Align(Bytes& d, size_t a)
{
    while (d.size() % a)
        d.push_back(0);
}

uint32_t AppendFloats(const PackFile& pack, Bytes& d, const std::vector<float>& v)
{
    if (v.empty())
        return 0;
    Align(d, 16);
    uint32_t off = (uint32_t)d.size();
    d.resize(d.size() + 4 * v.size());
    for (size_t i = 0; i < v.size(); i++) {
        uint32_t u;
        std::memcpy(&u, &v[i], 4);
        Put32(d.data() + off + 4 * i, u, pack.bigEndian);
    }
    return off;
}

uint32_t AppendBytes(Bytes& d, const Bytes& v)
{
    if (v.empty())
        return 0;
    Align(d, 16);
    uint32_t off = (uint32_t)d.size();
    d.insert(d.end(), v.begin(), v.end());
    return off;
}

}   // namespace

bool WritePcMesh(const PackFile& pack, PackFile::Entry& e, uint32_t m, const PcMesh& mesh, std::string* error)
{
    if (!m || (uint64_t)m + 0x60 > e.data.size()) {
        if (error)
            *error = "mesh header out of range";
        return false;
    }
    Bytes& d = e.data;
    uint32_t pos = AppendFloats(pack, d, mesh.pos);
    uint32_t col = AppendBytes(d, mesh.color);
    uint32_t nrm = AppendFloats(pack, d, mesh.normal);
    uint32_t uv = AppendFloats(pack, d, mesh.uv);
    uint32_t bone = AppendBytes(d, mesh.bone);
    uint32_t draws = 0;
    std::vector<uint32_t> boneLists;
    for (const PcDraw& dr : mesh.draws) {
        uint32_t bl = 0;
        if (!dr.bones.empty()) {
            Align(d, 16);
            bl = (uint32_t)d.size();
            d.resize(d.size() + 4 * dr.bones.size(), 0);   // the PC lists are padded to twice the count
            for (size_t k = 0; k < dr.bones.size(); k++) {
                d[bl + 2 * k] = (uint8_t)(pack.bigEndian ? dr.bones[k] >> 8 : dr.bones[k]);
                d[bl + 2 * k + 1] = (uint8_t)(pack.bigEndian ? dr.bones[k] : dr.bones[k] >> 8);
            }
        }
        boneLists.push_back(bl);
    }
    if (!mesh.draws.empty()) {
        Align(d, 16);
        draws = (uint32_t)d.size();
        d.resize(d.size() + 16 * mesh.draws.size(), 0);
        for (size_t i = 0; i < mesh.draws.size(); i++) {
            uint32_t q = draws + 16 * (uint32_t)i;
            pack.SetWord(e, q, mesh.draws[i].tris);
            pack.SetWord(e, q + 4, mesh.draws[i].first);
            pack.SetWord(e, q + 8, (uint32_t)mesh.draws[i].bones.size());
            pack.SetWord(e, q + 12, boneLists[i]);
            if (boneLists[i])
                e.relocs.push_back(q + 12);
        }
    }
    if (mesh.kind == MeshKind::Skinned || mesh.kind == MeshKind::Shadow)
        pack.SetWord(e, m, mesh.mType);
    pack.SetWord(e, m + 0x38, mesh.vertices);
    pack.SetWord(e, m + 0x3C, mesh.mask);
    pack.SetWord(e, m + 0x40, mesh.kind == MeshKind::Skinned ? 1u : 0u);
    const uint32_t ptrs[] = { pos, col, nrm, uv, bone };
    for (uint32_t k = 0; k < 5; k++) {
        pack.SetWord(e, m + 0x44 + 4 * k, ptrs[k]);
        if (ptrs[k])
            e.relocs.push_back(m + 0x44 + 4 * k);
    }
    pack.SetWord(e, m + 0x58, (uint32_t)mesh.draws.size());
    pack.SetWord(e, m + 0x5C, draws);
    if (draws)
        e.relocs.push_back(m + 0x5C);
    return true;
}

void ModelLibrary::AddPcPack(const PackFile& pc, const std::set<std::string>* wanted)
{
    for (const PackFile::Entry& e : pc.entries) {
        if (e.opaque)
            continue;
        for (const ModelRecord& rec : FindModels(pc, e, kShapeVersionPc)) {
            if (m_models.count(rec.name) || (wanted && !wanted->count(rec.name)))
                continue;
            Model model;
            bool ok = true;
            for (const auto& lod : rec.lods) {
                std::vector<PcMesh> ms;
                for (uint32_t m : lod) {
                    PcMesh mesh;
                    if (!ReadPcMesh(pc, e, m, mesh)) {
                        ok = false;
                        break;
                    }
                    ms.push_back(std::move(mesh));
                }
                model.push_back(std::move(ms));
            }
            if (ok)
                m_models.emplace(rec.name, std::move(model));
        }
    }
}

const ModelLibrary::Model* ModelLibrary::Find(const std::string& name) const
{
    auto it = m_models.find(name);
    return it == m_models.end() ? nullptr : &it->second;
}

namespace {

// The PC mesh stands for the PSP one: same kind; for drawn meshes the PSP's kept PC vertex count
// (M+0x38) and the attributes match.
bool Compatible(const PackFile& pack, const PackFile::Entry& e, uint32_t m, MeshKind kind, const PcMesh& pc)
{
    if (kind != pc.kind)
        return false;
    if (kind == MeshKind::Shadow || kind == MeshKind::Empty || kind == MeshKind::None)
        return true;
    Reader r{ pack, e };
    return r.W(m + 0x38) == pc.vertices && (PspMask(r.W(m + 0x44)) & 0xF) == (pc.mask & 0xF);
}

}   // namespace

bool ConvertModelsToPc(const PackFile& pack, PackFile::Entry& e, const ModelOptions& opt, ModelReport* report, std::string* error)
{
    ModelReport rep;
    std::vector<ModelRecord> models = FindModels(pack, e, kShapeVersionPsp);
    std::map<uint32_t, PcMesh> out;   // material block -> converted mesh (blocks can be shared)
    Reader r{ pack, e };
    for (const ModelRecord& rec : models) {
        rep.models++;
        const ModelLibrary::Model* lib = opt.preferPc ? opt.preferPc->Find(rec.name) : nullptr;
        if (lib && lib->size() != rec.lods.size())
            lib = nullptr;
        for (size_t l = 0; l < rec.lods.size(); l++) {
            const std::vector<PcMesh>* libLod = lib && (*lib)[l].size() == rec.lods[l].size() ? &(*lib)[l] : nullptr;
            std::vector<bool> taken(libLod ? libLod->size() : 0, false);
            for (size_t k = 0; k < rec.lods[l].size(); k++) {
                uint32_t m = rec.lods[l][k];
                if (!m || out.count(m))
                    continue;
                rep.meshes++;
                MeshKind kind = PspMeshKind(pack, e, m);
                // The PC mesh with the same material block (the order of the meshes differs).
                const PcMesh* pc = nullptr;
                if (libLod && !(opt.pcShadowsOnly && kind != MeshKind::Shadow)) {
                    std::string key = MaterialKey(pack, e, m);
                    for (size_t j = 0; j < libLod->size() && !pc; j++)
                        if (!taken[j] && (*libLod)[j].material == key && Compatible(pack, e, m, kind, (*libLod)[j])) {
                            taken[j] = true;
                            pc = &(*libLod)[j];
                        }
                }
                PcMesh mesh;
                std::string why;
                if (pc) {
                    mesh = *pc;
                    if (kind == MeshKind::Shadow)
                        rep.shadowFromPc++;
                    else
                        rep.fromPc++;
                } else if (kind == MeshKind::Shadow) {
                    mesh.kind = MeshKind::Shadow;
                    mesh.mType = 2;
                    mesh.mask = kMaskPos | kMaskNormal;
                    rep.shadowDropped++;
                    rep.problems.push_back(rec.name + ": shadow mesh without a PC original (no shadow)");
                } else if (!DecodePspMesh(pack, e, m, mesh, &why)) {
                    mesh = PcMesh();
                    mesh.kind = MeshKind::Empty;
                    rep.failed++;
                    rep.problems.push_back(rec.name + ": " + why);
                } else if (kind == MeshKind::Empty) {
                    rep.empty++;
                } else {
                    rep.decoded++;
                    if (kind == MeshKind::Skinned && mesh.vertices > 10000) {
                        // ShaderManager_GL::_Draw_Skin skins into 10,000-vertex buffers.
                        rep.problems.push_back(rec.name + ": skinned mesh with more than 10,000 vertices (dropped)");
                        mesh = PcMesh();
                        mesh.kind = MeshKind::Empty;
                        rep.decoded--;
                        rep.failed++;
                    }
                }
                if (mesh.kind == MeshKind::Skinned)
                    rep.skinned++;
                rep.pspVertices += r.W(m + 0x38);
                rep.pcVertices += mesh.vertices;
                out[m] = std::move(mesh);
            }
        }
    }
    // Relocations inside the rewritten headers (PSP pointers there) go.
    std::vector<uint32_t> starts;
    for (const auto& kv : out)
        starts.push_back(kv.first + 0x38);
    auto inHeader = [&](uint32_t off) {
        auto it = std::upper_bound(starts.begin(), starts.end(), off);
        return it != starts.begin() && off < *(it - 1) + 0x28;
    };
    e.relocs.erase(std::remove_if(e.relocs.begin(), e.relocs.end(), inHeader), e.relocs.end());
    e.ptrFixups.erase(std::remove_if(e.ptrFixups.begin(), e.ptrFixups.end(),
                                     [&](const PackFixup& f) { return inHeader(f.offset); }),
                      e.ptrFixups.end());
    for (const auto& kv : out)
        if (!WritePcMesh(pack, e, kv.first, kv.second, error))
            return false;
    for (const ModelRecord& rec : models) {
        // u16 version 0x602 -> 0x601 (the low half of the record's first word, little-endian packs)
        uint32_t w = pack.Word(e, rec.offset);
        pack.SetWord(e, rec.offset, pack.bigEndian ? (w & 0x0000FFFFu) | ((uint32_t)kShapeVersionPc << 16) : (w & 0xFFFF0000u) | kShapeVersionPc);
    }
    // Keep the data section a multiple of 32 bytes (as the packs are).
    while (e.data.size() & 0x1F)
        e.data.push_back(0);
    if (report)
        *report = rep;
    return true;
}

} } }
