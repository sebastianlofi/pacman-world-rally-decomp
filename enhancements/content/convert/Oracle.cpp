#include "content/convert/Oracle.h"

#include "content/Sound.h"
#include "content/convert/Models.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <deque>
#include <map>
#include <set>
#include <unordered_map>

namespace pmr { namespace enh { namespace content {

namespace {

struct Tri
{
    float p[3][3];
    uint32_t v[3];   // vertex indices into the mesh arrays
};

std::vector<Tri> Triangles(const PcMesh& m)
{
    std::vector<Tri> out;
    for (const PcDraw& d : m.draws)
        for (uint32_t t = 0; t < d.tris; t++) {
            Tri tr;
            for (int k = 0; k < 3; k++) {
                uint32_t i = d.first + 3 * t + (uint32_t)k;
                tr.v[k] = i;
                for (int a = 0; a < 3; a++)
                    tr.p[k][a] = 3 * (size_t)i + (size_t)a < m.pos.size() ? m.pos[3 * (size_t)i + (size_t)a] : 0.0f;
            }
            out.push_back(tr);
        }
    return out;
}

bool Near(const float* a, const float* b, float tol)
{
    return std::fabs(a[0] - b[0]) <= tol && std::fabs(a[1] - b[1]) <= tol && std::fabs(a[2] - b[2]) <= tol;
}

struct CellKey
{
    long x, y, z;
    bool operator==(const CellKey& o) const { return x == o.x && y == o.y && z == o.z; }
};
struct CellHash
{
    size_t operator()(const CellKey& k) const { return (size_t)(k.x * 73856093L ^ k.y * 19349663L ^ k.z * 83492791L); }
};

// Matches the converted mesh's triangles against the PC mesh's; `r` null: count only.
uint64_t CompareMesh(const PcMesh& conv, const PcMesh& pc, const std::string& name, OracleReport* rp)
{
    OracleReport dummy;
    OracleReport& r = rp ? *rp : dummy;
    std::vector<Tri> a = Triangles(pc), b = Triangles(conv);
    r.meshesCompared++;
    r.trisPc += a.size();
    r.trisConverted += b.size();
    if (a.size() != b.size())
        r.meshesTriangleCountDiffers++;
    float maxAbs = 0;
    for (float f : pc.pos)
        maxAbs = std::max(maxAbs, std::fabs(f));
    const float tol = std::max(1e-3f, maxAbs / 32767.0f * 0.75f);
    const float g = std::max(tol * 8, 1e-2f);
    std::unordered_map<CellKey, std::vector<uint32_t>, CellHash> grid;
    auto key = [&](const Tri& t) {
        CellKey k;
        k.x = (long)std::floor((t.p[0][0] + t.p[1][0] + t.p[2][0]) / 3 / g);
        k.y = (long)std::floor((t.p[0][1] + t.p[1][1] + t.p[2][1]) / 3 / g);
        k.z = (long)std::floor((t.p[0][2] + t.p[1][2] + t.p[2][2]) / 3 / g);
        return k;
    };
    for (uint32_t i = 0; i < a.size(); i++)
        grid[key(a[i])].push_back(i);
    std::vector<bool> used(a.size(), false);
    uint64_t matched = 0, reversed = 0;
    for (const Tri& t : b) {
        CellKey k = key(t);
        int bestI = -1, bestRot = 0;
        bool bestRev = false;
        for (long dx = -1; dx <= 1 && bestI < 0; dx++)
            for (long dy = -1; dy <= 1 && bestI < 0; dy++)
                for (long dz = -1; dz <= 1 && bestI < 0; dz++) {
                    auto it = grid.find(CellKey{ k.x + dx, k.y + dy, k.z + dz });
                    if (it == grid.end())
                        continue;
                    for (uint32_t i : it->second) {
                        if (used[i])
                            continue;
                        for (int rot = 0; rot < 3 && bestI < 0; rot++) {
                            if (Near(a[i].p[0], t.p[rot], tol) && Near(a[i].p[1], t.p[(rot + 1) % 3], tol) && Near(a[i].p[2], t.p[(rot + 2) % 3], tol)) {
                                bestI = (int)i;
                                bestRot = rot;
                            }
                        }
                        if (bestI >= 0)
                            break;
                        for (int rot = 0; rot < 3; rot++)
                            if (!bestRev && Near(a[i].p[0], t.p[rot], tol) && Near(a[i].p[1], t.p[(rot + 2) % 3], tol) &&
                                Near(a[i].p[2], t.p[(rot + 1) % 3], tol)) {
                                bestRev = true;
                            }
                    }
                }
        if (bestI < 0) {
            if (bestRev)
                reversed++;
            continue;
        }
        used[(size_t)bestI] = true;
        matched++;
        const Tri& pt = a[(size_t)bestI];
        // UVs: the PSP stores them unsigned, so its tool moved triangles by whole texture repeats
        // (the same picture with wrapping); compare modulo the triangle's integer offset.
        float du = 0, dv = 0;
        bool uvs = (pc.mask & kMaskUv) && (conv.mask & kMaskUv) && !pc.uv.empty() && !conv.uv.empty();
        if (uvs) {
            uint32_t ia = pt.v[0], ib = t.v[bestRot % 3];
            if (2 * (size_t)ia + 1 < pc.uv.size() && 2 * (size_t)ib + 1 < conv.uv.size()) {
                du = std::round(pc.uv[2 * ia] - conv.uv[2 * ib]);
                dv = std::round(pc.uv[2 * ia + 1] - conv.uv[2 * ib + 1]);
                if (du != 0 || dv != 0)
                    r.uvShiftedTris++;
            }
        }
        for (int k3 = 0; k3 < 3; k3++) {
            uint32_t ia = pt.v[k3], ib = t.v[(bestRot + k3) % 3];
            r.attrCompared++;
            if (uvs && 2 * (size_t)ia + 1 < pc.uv.size() && 2 * (size_t)ib + 1 < conv.uv.size()) {
                float e = std::max(std::fabs(pc.uv[2 * ia] - conv.uv[2 * ib] - du), std::fabs(pc.uv[2 * ia + 1] - conv.uv[2 * ib + 1] - dv));
                r.uvMaxError = std::max(r.uvMaxError, (double)e);
                if (e > 0.01f)
                    r.uvOver++;
            }
            if ((pc.mask & kMaskNormal) && (conv.mask & kMaskNormal) && 3 * (size_t)ia + 2 < pc.normal.size() && 3 * (size_t)ib + 2 < conv.normal.size()) {
                double dot = 0, la = 0, lb = 0;
                for (int q = 0; q < 3; q++) {
                    double x = pc.normal[3 * ia + (uint32_t)q], y = conv.normal[3 * ib + (uint32_t)q];
                    dot += x * y;
                    la += x * x;
                    lb += y * y;
                }
                dot = la > 0 && lb > 0 ? dot / std::sqrt(la * lb) : 1.0;
                r.normalMinDot = std::min(r.normalMinDot, dot);
                if (dot < 0.98)
                    r.normalOver++;
            }
            if ((pc.mask & kMaskColor) && (conv.mask & kMaskColor) && 4 * (size_t)ia + 3 < pc.color.size() && 4 * (size_t)ib + 3 < conv.color.size()) {
                for (int q = 0; q < 4; q++)
                    if (std::abs((int)pc.color[4 * ia + (uint32_t)q] - (int)conv.color[4 * ib + (uint32_t)q]) > 17) {
                        r.colorOver++;
                        break;
                    }
            }
            if (!pc.bone.empty() && !conv.bone.empty() && ia < pc.bone.size() && ib < conv.bone.size() && pc.bone[ia] != conv.bone[ib])
                r.boneMismatch++;
        }
    }
    r.trisMatched += matched;
    r.trisReversed += reversed;
    if (matched == a.size() && matched == b.size())
        r.meshesExact++;
    else if (rp && r.notes.size() < 40)
        r.notes.push_back(name + ": " + std::to_string(matched) + " of " + std::to_string(a.size()) + " PC triangles matched (converted " +
                          std::to_string(b.size()) + ", reversed " + std::to_string(reversed) + ", " + MeshKindName(pc.kind) + ")");
    return matched;
}

const PackFile::Entry* Level(const PackFile& p)
{
    for (const PackFile::Entry& e : p.entries)
        if (e.group == 4 && !e.opaque)
            return &e;
    return nullptr;
}

// ---- collision ----------------------------------------------------------------------------------

struct Collision
{
    unsigned dims[3] = { 0, 0, 0 };
    std::vector<Bytes> cells;   // per cell: bounds (pads skipped) + every tree's node bytes (pads skipped)
    uint64_t nodes = 0;
};

Collision ReadCollision(const PackFile& p, const PackFile::Entry& e)
{
    Collision c;
    const uint32_t g = 0xA0;
    if (e.data.size() < g + 0x40)
        return c;
    uint32_t cells = p.Word(e, g + 0x20);
    for (int k = 0; k < 3; k++)
        c.dims[k] = p.Word(e, g + 0x34 + 4 * (uint32_t)k);
    uint64_t n = (uint64_t)c.dims[0] * c.dims[1] * c.dims[2];
    if (!n || n > 1000000 || (uint64_t)cells + 48 * n > e.data.size())
        return c;
    for (uint64_t i = 0; i < n; i++) {
        uint32_t o = cells + 48 * (uint32_t)i;
        Bytes b;
        auto put = [&](uint32_t off, uint32_t len) {
            if ((uint64_t)off + len <= e.data.size())
                b.insert(b.end(), e.data.begin() + off, e.data.begin() + (long)(off + len));
        };
        put(o, 12);
        put(o + 16, 12);
        uint32_t trees = p.Word(e, o + 0x28), nt = p.Word(e, o + 0x2C);
        if (nt > 4096 || (uint64_t)trees + 12ull * nt > e.data.size())
            nt = 0;
        for (uint32_t t = 0; t < nt; t++) {
            uint32_t nodes = p.Word(e, trees + 12 * t), cnt = p.Word(e, trees + 12 * t + 4);
            if (cnt > 100000 || (uint64_t)nodes + 32ull * cnt > e.data.size())
                continue;
            for (uint32_t k = 0; k < cnt; k++)
                put(nodes + 32 * k, 0x18);
            c.nodes += cnt;
        }
        c.cells.push_back(std::move(b));
    }
    return c;
}

// ---- pointer graph (FORMATS.md, "Inside the data section") ---------------------------------------

struct Graph
{
    const PackFile* p;
    const PackFile::Entry* e;
    std::set<uint32_t> ptrs;
    std::vector<uint32_t> targets;
    Graph(const PackFile& pack, const PackFile::Entry& en) : p(&pack), e(&en)
    {
        for (uint32_t r : en.relocs)
            ptrs.insert(r);
        for (const PackFixup& f : en.ptrFixups)
            if ((f.ref & 0xFFFF0000u) == 0)
                ptrs.insert(f.offset);
        std::set<uint32_t> t;
        t.insert(0);
        for (uint32_t o : ptrs)
            if ((uint64_t)o + 4 <= en.data.size())
                t.insert(pack.Word(en, o));
        targets.assign(t.begin(), t.end());
    }
    uint32_t Size(uint32_t o) const
    {
        auto it = std::upper_bound(targets.begin(), targets.end(), o);
        uint32_t end = it == targets.end() ? (uint32_t)e->data.size() : *it;
        return end > o ? end - o : 0;
    }
};

void WalkGraphs(const Graph& a, const Graph& b, OracleReport& r)
{
    std::map<uint32_t, uint32_t> pairs;
    std::deque<std::pair<uint32_t, uint32_t>> q;
    q.push_back(std::make_pair(0u, 0u));
    while (!q.empty() && pairs.size() < 4000000) {
        auto cur = q.front();
        q.pop_front();
        if (pairs.count(cur.first) || cur.first >= a.e->data.size() || cur.second >= b.e->data.size())
            continue;
        pairs[cur.first] = cur.second;
        uint32_t sa = a.Size(cur.first), sb = b.Size(cur.second);
        for (uint32_t k = 0; k + 4 <= std::min(sa, sb); k += 4) {
            bool pa = a.ptrs.count(cur.first + k) != 0, pb = b.ptrs.count(cur.second + k) != 0;
            if (pa && pb)
                q.push_back(std::make_pair(a.p->Word(*a.e, cur.first + k), b.p->Word(*b.e, cur.second + k)));
            else if (pa != pb)
                break;
        }
    }
    r.objectsPaired = (unsigned)pairs.size();
    for (const auto& kv : pairs) {
        uint32_t sa = a.Size(kv.first), sb = b.Size(kv.second);
        if (sa != sb)
            continue;
        bool same = true;
        for (uint32_t k = 0; k + 4 <= sa && same; k += 4) {
            if (a.ptrs.count(kv.first + k) && b.ptrs.count(kv.second + k))
                continue;
            same = std::memcmp(a.e->data.data() + kv.first + k, b.e->data.data() + kv.second + k, 4) == 0;
        }
        if (same)
            r.objectsIdentical++;
    }
}

}   // namespace

bool CompareCourses(const PackFile& conv, const PackFile& pc, OracleReport& r, std::string* error)
{
    r = OracleReport();
    r.entriesConverted = (unsigned)conv.entries.size();
    r.entriesPc = (unsigned)pc.entries.size();
    r.entriesMatch = r.entriesConverted == r.entriesPc;
    for (size_t i = 0; r.entriesMatch && i < conv.entries.size(); i++)
        r.entriesMatch = conv.entries[i].group == pc.entries[i].group && conv.entries[i].id == pc.entries[i].id;
    const PackFile::Entry* ec = Level(conv);
    const PackFile::Entry* ep = Level(pc);
    if (!ec || !ep) {
        if (error)
            *error = "no level entry (group 4)";
        return false;
    }

    // models
    std::vector<ModelRecord> mc = FindModels(conv, *ec, kShapeVersionPc), mp = FindModels(pc, *ep, kShapeVersionPc);
    r.modelsConverted = (unsigned)mc.size();
    r.modelsPc = (unsigned)mp.size();
    std::map<std::string, const ModelRecord*> byName;
    for (const ModelRecord& m : mp)
        byName.emplace(m.name, &m);
    for (const ModelRecord& m : mc) {
        auto it = byName.find(m.name);
        if (it == byName.end())
            continue;
        r.modelsBoth++;
        const ModelRecord& o = *it->second;
        bool same = o.lods.size() == m.lods.size();
        for (size_t l = 0; same && l < m.lods.size(); l++)
            same = o.lods[l].size() == m.lods[l].size();
        if (!same) {
            r.modelStructureDiffers++;
            if (r.notes.size() < 40)
                r.notes.push_back(m.name + ": LOD / mesh structure differs");
            continue;
        }
        for (size_t l = 0; l < m.lods.size(); l++) {
            // Pair the meshes by material block (their order differs), the best match among equals.
            std::vector<PcMesh> pcm(o.lods[l].size());
            std::vector<bool> taken(pcm.size(), false);
            for (size_t j = 0; j < pcm.size(); j++)
                if (!ReadPcMesh(pc, *ep, o.lods[l][j], pcm[j]))
                    pcm[j] = PcMesh();
            for (size_t k = 0; k < m.lods[l].size(); k++) {
                PcMesh b;
                if (!ReadPcMesh(conv, *ec, m.lods[l][k], b) || b.kind == MeshKind::None || b.kind == MeshKind::Empty ||
                    b.kind == MeshKind::Shadow)
                    continue;
                int best = -1;
                uint64_t bestN = 0;
                int candidates = 0;
                for (size_t j = 0; j < pcm.size(); j++)
                    if (!taken[j] && pcm[j].material == b.material && pcm[j].kind == b.kind)
                        candidates++;
                for (size_t j = 0; j < pcm.size(); j++) {
                    if (taken[j] || pcm[j].material != b.material || pcm[j].kind != b.kind)
                        continue;
                    uint64_t n = candidates > 1 ? CompareMesh(b, pcm[j], std::string(), nullptr) : 1;
                    if (best < 0 || n > bestN) {
                        best = (int)j;
                        bestN = n;
                    }
                }
                std::string label = m.name + " lod " + std::to_string(l) + " mesh " + std::to_string(k);
                if (best < 0) {
                    r.meshesUnpaired++;
                    if (r.notes.size() < 40)
                        r.notes.push_back(label + ": no PC mesh with the same material");
                    continue;
                }
                taken[(size_t)best] = true;
                const PcMesh& a = pcm[(size_t)best];
                if (b.kind == MeshKind::Skinned)
                    r.meshesSkinned++;
                if (a.mask != b.mask || a.mType != b.mType) {
                    r.meshHeaderDiffers++;
                    if (r.notes.size() < 40)
                        r.notes.push_back(label + ": header differs (mask " + std::to_string(b.mask) + " / PC " + std::to_string(a.mask) +
                                          ", type " + std::to_string(b.mType) + " / PC " + std::to_string(a.mType) + ")");
                }
                CompareMesh(b, a, label, &r);
            }
        }
    }

    // collision
    Collision cc = ReadCollision(conv, *ec), cp = ReadCollision(pc, *ep);
    for (int k = 0; k < 3; k++) {
        r.gridConverted[k] = cc.dims[k];
        r.gridPc[k] = cp.dims[k];
    }
    r.nodesConverted = cc.nodes;
    r.nodesPc = cp.nodes;
    if (std::equal(cc.dims, cc.dims + 3, cp.dims)) {
        r.cellsCompared = (unsigned)std::min(cc.cells.size(), cp.cells.size());
        for (size_t i = 0; i < r.cellsCompared; i++)
            if (cc.cells[i] == cp.cells[i])
                r.cellsIdentical++;
    }

    // pointer graph
    Graph gc(conv, *ec), gp(pc, *ep);
    r.objectsConverted = (unsigned)gc.targets.size();
    r.objectsPc = (unsigned)gp.targets.size();
    WalkGraphs(gp, gc, r);

    // textures
    std::set<std::string> tc, tp;
    for (const PackFile::Entry& e : conv.entries)
        for (const TexDesc& t : conv.Textures(e))
            tc.insert(t.name);
    for (const PackFile::Entry& e : pc.entries)
        for (const TexDesc& t : pc.Textures(e))
            tp.insert(t.name);
    r.texConverted = (unsigned)tc.size();
    r.texPc = (unsigned)tp.size();
    for (const std::string& n : tc)
        r.texBoth += tp.count(n) ? 1u : 0u;

    // sounds (by index)
    std::vector<SoundDesc> sc = ReadSounds(conv, *ec), sp = ReadSounds(pc, *ep);
    r.soundsConverted = (unsigned)sc.size();
    r.soundsPc = (unsigned)sp.size();
    double sum = 0;
    size_t n = std::min(sc.size(), sp.size());
    for (size_t i = 0; i < n; i++) {
        r.soundRatesEqual += sc[i].rate == sp[i].rate ? 1u : 0u;
        if ((uint64_t)sc[i].data + sc[i].size > ec->soundData.size() || (uint64_t)sp[i].data + sp[i].size > ep->soundData.size())
            continue;
        sum += Correlation(ReadPcm16(ec->soundData.data() + sc[i].data, sc[i].size, false),
                           ReadPcm16(ep->soundData.data() + sp[i].data, sp[i].size, false), 4);
    }
    r.soundMeanCorrelation = n ? sum / (double)n : 0;
    return true;
}

bool CheckPcPack(const PackFile& pack, std::vector<std::string>* problems)
{
    size_t before = problems ? problems->size() : 0;
    bool ok = true;
    auto bad = [&](const std::string& what) {
        ok = false;
        if (problems && problems->size() < before + 50)
            problems->push_back(what);
    };
    if (pack.platform != PackPlatform::PC || pack.version != 0x10B)
        bad("not a PC pack container");
    for (const PackFile::Entry& e : pack.entries) {
        if (e.opaque)
            continue;
        std::string id = "entry " + std::to_string(e.group) + "/" + std::to_string(e.id) + ": ";
        if (e.header.size() != 0x1E)
            bad(id + "header is not 0x1E words");
        const uint64_t n = e.data.size();
        for (uint32_t r : e.relocs) {
            if ((uint64_t)r + 4 > n)
                bad(id + "relocation outside the data section");
            else if (pack.Word(e, r) > n)
                bad(id + "relocated pointer outside the data section at " + std::to_string(r));
        }
        for (const PackFixup& f : e.ptrFixups)
            if ((uint64_t)f.offset + 4 > n)
                bad(id + "pointer fixup outside the data section");
        for (const PackFixup& f : e.texFixups)
            if ((uint64_t)f.offset + 4 > n || ((f.ref >> 16) == 0 && (f.ref & 0xFFFF) >= e.H(kH_TexCount)))
                bad(id + "texture fixup out of range");
        for (const TexDesc& t : pack.Textures(e))
            if (t.format == 0 || (uint64_t)t.b + 1 > n)
                bad(id + "texture " + t.name + " out of range");
        for (const SoundDesc& d : ReadSounds(pack, e))
            if ((uint64_t)d.data + d.size > e.soundData.size())
                bad(id + "sound samples out of range");
        PointerSet ptr(e);
        for (uint32_t o = 0; o + 4 <= n; o += 4) {
            uint32_t w = pack.Word(e, o);
            if ((w & 0xFFFF) == kShapeVersionPsp && ptr.Has(o + 4) && ptr.Has(o + 8))
                bad(id + "PSP model record left at " + std::to_string(o));
        }
        for (const ModelRecord& m : FindModels(pack, e, kShapeVersionPc))
            for (const auto& lod : m.lods)
                for (uint32_t mesh : lod) {
                    PcMesh pm;
                    std::string err;
                    if (!ReadPcMesh(pack, e, mesh, pm, &err)) {
                        bad(id + m.name + ": " + err);
                        continue;
                    }
                    if (pm.kind == MeshKind::None)
                        continue;
                    uint32_t ptrs[] = { 0x44, 0x48, 0x4C, 0x50, 0x54, 0x5C };
                    for (uint32_t p : ptrs)
                        if (pack.Word(e, mesh + p) && !ptr.Has(mesh + p))
                            bad(id + m.name + ": mesh pointer without relocation");
                    if (pm.vertices && pm.pos.empty())
                        bad(id + m.name + ": vertices without positions");
                    if (pm.kind == MeshKind::Skinned && (pm.bone.size() != pm.vertices || pm.vertices > 10000))
                        bad(id + m.name + ": skinned mesh without one bone per vertex (or over 10,000 vertices)");
                }
    }
    return ok;
}

std::string FormatOracleReport(const OracleReport& r)
{
    char buf[2048];
    std::snprintf(buf, sizeof(buf),
                  "entries %u / %u (%s)\n"
                  "models: converted %u, PC %u, in both %u (structure differs %u)\n"
                  "meshes compared %u (skinned %u), exact %u, triangle count differs %u, header differs %u, unpaired %u\n"
                  "triangles: PC %llu, converted %llu, matched %llu (%.3f %%), reversed %llu\n"
                  "attributes: %llu vertices, UV max error %.4f (%llu over 0.01; %llu triangles moved by whole repeats), normal min dot %.3f (%llu under 0.98), colour %llu off, bones %llu off\n"
                  "collision: grid %ux%ux%u / %ux%ux%u, cells %u identical of %u, nodes %llu / %llu\n"
                  "objects (pointer graph): converted %u, PC %u, paired %u, identical %u\n"
                  "textures: converted %u, PC %u, both %u\n"
                  "sounds: converted %u, PC %u, rates equal %u, mean correlation %.3f\n",
                  r.entriesConverted, r.entriesPc, r.entriesMatch ? "same directory" : "directory differs", r.modelsConverted, r.modelsPc,
                  r.modelsBoth, r.modelStructureDiffers, r.meshesCompared, r.meshesSkinned, r.meshesExact, r.meshesTriangleCountDiffers, r.meshHeaderDiffers, r.meshesUnpaired,
                  (unsigned long long)r.trisPc, (unsigned long long)r.trisConverted, (unsigned long long)r.trisMatched,
                  r.trisPc ? 100.0 * (double)r.trisMatched / (double)r.trisPc : 0.0, (unsigned long long)r.trisReversed,
                  (unsigned long long)r.attrCompared, r.uvMaxError, (unsigned long long)r.uvOver, (unsigned long long)r.uvShiftedTris, r.normalMinDot, (unsigned long long)r.normalOver,
                  (unsigned long long)r.colorOver, (unsigned long long)r.boneMismatch, r.gridConverted[0], r.gridConverted[1], r.gridConverted[2],
                  r.gridPc[0], r.gridPc[1], r.gridPc[2], r.cellsIdentical, r.cellsCompared, (unsigned long long)r.nodesConverted,
                  (unsigned long long)r.nodesPc, r.objectsConverted, r.objectsPc, r.objectsPaired, r.objectsIdentical, r.texConverted, r.texPc,
                  r.texBoth, r.soundsConverted, r.soundsPc, r.soundRatesEqual, r.soundMeanCorrelation);
    return buf;
}

} } }
