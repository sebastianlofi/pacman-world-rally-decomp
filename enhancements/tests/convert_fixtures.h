// Synthetic PSP and PC course packs for the converter tests (content/convert/). Everything is
// made up here: a level header with a one-cell collision grid, one model ("synthetic.gx") with a
// strip mesh (GE type 0x11A: 16-bit UVs, ABGR4444 colours, 16-bit positions), a skinned mesh
// (0x3A2 + four 8-bit weights, float positions) and a shadow mesh, one localised string and one
// PlayStation ADPCM sound; and the PC pack of the same "course" (float arrays, PCM). No game data.
#pragma once

#include "content/Bytes.h"
#include "content/Pack.h"

#include <cmath>
#include <cstring>
#include <string>
#include <vector>

namespace fixtures { namespace convert {

using pmr::enh::content::Bytes;
using pmr::enh::content::PackFile;
using pmr::enh::content::PackPlatform;

struct Builder
{
    Bytes d;
    std::vector<uint32_t> relocs;
    uint32_t Alloc(uint32_t n, uint32_t align = 16)
    {
        while (d.size() % align)
            d.push_back(0);
        uint32_t o = (uint32_t)d.size();
        d.resize(d.size() + n, 0);
        return o;
    }
    void W32(uint32_t o, uint32_t v) { pmr::enh::content::PutLe32(d.data() + o, v); }
    void W16(uint32_t o, uint16_t v) { d[o] = (uint8_t)v; d[o + 1] = (uint8_t)(v >> 8); }
    void F32(uint32_t o, float f)
    {
        uint32_t u;
        std::memcpy(&u, &f, 4);
        W32(o, u);
    }
    void Ptr(uint32_t o, uint32_t target)
    {
        W32(o, target);
        relocs.push_back(o);
    }
    uint32_t Str(const std::string& s)
    {
        uint32_t o = Alloc((uint32_t)s.size() + 1, 4);
        std::memcpy(d.data() + o, s.data(), s.size());
        return o;
    }
};

// The strip mesh's source triangles (what the PC pack holds) and its strip: v0 v1 v2 v3 v3 v4 v4 v5 v6
// gives the triangles (0 1 2), (2 1 3), (4 5 6) (odd strip triangles swap their first two).
const float kPos[7][3] = { { 10, 0, 5 }, { 12, 0, 5 }, { 10, 2, 5.5f }, { 12.5f, 2, 6 }, { -20, 3, 1 }, { -18, 3, 1 }, { -20, 5, 0.5f } };
const float kUv[7][2] = { { 0, 0 }, { 1, 0 }, { 0, 1 }, { 1, 1 }, { 0.25f, 0.5f }, { 0.75f, 0.5f }, { 0.25f, 1.5f } };
const uint8_t kRgba[7][4] = { { 255, 255, 255, 255 }, { 255, 0, 0, 255 }, { 0, 255, 0, 255 }, { 0, 0, 255, 136 },
                              { 17, 34, 51, 68 }, { 255, 255, 255, 255 }, { 0, 0, 0, 255 } };
const int kStrip[9] = { 0, 1, 2, 3, 3, 4, 4, 5, 6 };
const int kTris[9] = { 0, 1, 2, 2, 1, 3, 4, 5, 6 };
const float kPosScale[3] = { 20, 5, 6 };   // the largest |coordinate| per axis
const float kUvScale[2] = { 2, 2 };       // 16-bit UVs reach 32767 / 32768 of these
// Skinned mesh: one triangle list of 3 vertices, bones 7 and 9 in the batch palette.
const float kSkinPos[3][3] = { { 0, 1, 2 }, { 1, 1, 2 }, { 0, 2, 2 } };
const uint8_t kSkinWeights[3][4] = { { 128, 0, 0, 0 }, { 30, 98, 0, 0 }, { 64, 64, 0, 0 } };   // max: bone slot 0, 1, 0
const uint16_t kSkinBones[2] = { 7, 9 };
const uint8_t kSkinExpectedBone[3] = { 7, 9, 7 };

inline int16_t Quantise(float x, float scale) { return (int16_t)(int)(x / scale * 32767.0f); }   // truncates, as the game's tool

// Material block (0x38 bytes) shared by both versions. `id` makes it unique.
inline void Material(Builder& b, uint32_t m, uint32_t type, uint32_t id)
{
    b.W32(m, type);
    b.W32(m + 0x08, 0x12345600 + id);
    b.W32(m + 0x10, 0x0E);
    b.W32(m + 0x18, 0x181);
    b.W32(m + 0x1C, 0x181);
    b.W32(m + 0x2C, 0xFFFFFFFF);
}

struct Layout
{
    uint32_t record = 0, meshA = 0, meshB = 0, meshC = 0, locSlot = 0, collisionEnd = 0;
};

// Level header + collision (identical on both versions), returns the end offset.
inline uint32_t LevelAndCollision(Builder& b)
{
    b.Alloc(0x100);
    uint32_t cell = b.Alloc(48);
    uint32_t tree = b.Alloc(12);
    uint32_t nodes = b.Alloc(64);
    b.Ptr(0xA0 + 0x20, cell);
    b.W32(0xA0 + 0x34, 1);
    b.W32(0xA0 + 0x38, 1);
    b.W32(0xA0 + 0x3C, 1);
    for (int k = 0; k < 3; k++) {
        b.F32(cell + 4 * (uint32_t)k, -100.0f);
        b.F32(cell + 16 + 4 * (uint32_t)k, 100.0f);
    }
    b.Ptr(cell + 0x28, tree);
    b.W32(cell + 0x2C, 1);
    b.Ptr(tree, nodes);
    b.W32(tree + 4, 2);
    for (uint32_t n = 0; n < 2; n++) {
        b.F32(nodes + 32 * n + 4, 1.0f);
        b.F32(nodes + 32 * n + 12, 3.0f + (float)n);
        b.W32(nodes + 32 * n + 16, 0x45);
        b.W16(nodes + 32 * n + 20, 0xFFFF);
        b.W16(nodes + 32 * n + 22, (uint16_t)(n ? 0xFFFF : 1));
    }
    return (uint32_t)b.d.size();
}

inline uint32_t ModelRecord(Builder& b, uint16_t version, uint32_t meshes[3])
{
    uint32_t name = b.Str("synthetic.gx");
    uint32_t rec = b.Alloc(0x30);
    uint32_t lists = b.Alloc(8);
    uint32_t dist = b.Alloc(16);
    uint32_t arr = b.Alloc(12);
    b.W32(rec, (uint32_t)version | (1u << 16));
    b.Ptr(rec + 4, lists);
    b.Ptr(rec + 8, name);
    b.Ptr(rec + 12, dist);
    b.W32(lists, 3);
    b.Ptr(lists + 4, arr);
    b.F32(dist, 1e8f);
    for (uint32_t k = 0; k < 3; k++)
        b.Ptr(arr + 4 * k, meshes[k]);
    return rec;
}

inline void Finish(PackFile& p, PackFile::Entry level, bool psp)
{
    p.platform = psp ? PackPlatform::PSP : PackPlatform::PC;
    p.version = psp ? 0x112 : 0x10B;
    PackFile::Entry small;
    small.type = p.version;
    small.group = 3;
    small.id = 1;
    small.header.assign(p.HeaderWords(), 0);
    small.data.assign(32, 0);
    level.type = p.version;
    level.group = 4;
    level.id = 1;
    p.entries.push_back(small);
    p.entries.push_back(level);
    p.trailer.assign(0x80, ' ');
}

// PlayStation ADPCM: a silent frame, then two frames of filter-0 nibbles (end flag on the last).
inline Bytes Adpcm()
{
    Bytes a(48, 0);
    for (int f = 1; f < 3; f++) {
        a[16 * (size_t)f] = 0x00;
        a[16 * (size_t)f + 1] = f == 2 ? 1 : 0;
        for (int i = 0; i < 14; i++)
            a[16 * (size_t)f + 2 + (size_t)i] = (uint8_t)(((i + f) & 7) | (((i * 3 + f) & 7) << 4));
    }
    return a;
}

// The 56 samples Adpcm() decodes to after its silent frame.
inline std::vector<int16_t> AdpcmSamples()
{
    std::vector<int16_t> s;
    Bytes a = Adpcm();
    for (int f = 1; f < 3; f++)
        for (int i = 0; i < 28; i++) {
            int nib = (a[16 * (size_t)f + 2 + (size_t)(i / 2)] >> ((i & 1) * 4)) & 15;
            s.push_back((int16_t)(nib << 12));
        }
    return s;
}

inline Bytes MakePspCourse(Layout* lay = nullptr)
{
    Builder b;
    Layout L;
    L.collisionEnd = LevelAndCollision(b);
    // Mesh A: strip, GE type 0x11A (stride 12: u16 uv[2], u16 abgr4444, s16 pos[3]).
    L.meshA = b.Alloc(0x70);
    uint32_t batchA = b.Alloc(0x24);
    uint32_t vxA = b.Alloc(12 * 9);
    Material(b, L.meshA, 0, 1);
    b.W32(L.meshA + 0x38, 9);   // the PC vertex count the PSP keeps
    b.W32(L.meshA + 0x3C, 1);
    b.W32(L.meshA + 0x40, 0x70);
    b.W32(L.meshA + 0x44, 0x11A);
    b.W32(L.meshA + 0x48, 0x40000);
    for (int k = 0; k < 3; k++)
        b.F32(L.meshA + 0x4C + 4 * (uint32_t)k, kPosScale[k]);
    b.F32(L.meshA + 0x58, kUvScale[0]);
    b.F32(L.meshA + 0x5C, kUvScale[1]);
    b.Ptr(L.meshA + 0x64, batchA);
    b.W32(batchA + 0x14, 9);
    b.W32(batchA + 0x1C, 4);   // strip
    b.Ptr(batchA + 0x20, vxA);
    for (int i = 0; i < 9; i++) {
        int v = kStrip[i];
        uint32_t o = vxA + 12 * (uint32_t)i;
        b.W16(o, (uint16_t)(kUv[v][0] / kUvScale[0] * 32768.0f));
        b.W16(o + 2, (uint16_t)(kUv[v][1] / kUvScale[1] * 32768.0f));
        b.W16(o + 4, (uint16_t)((kRgba[v][0] >> 4) | ((kRgba[v][1] >> 4) << 4) | ((kRgba[v][2] >> 4) << 8) | ((kRgba[v][3] >> 4) << 12)));
        for (int k = 0; k < 3; k++)
            b.W16(o + 6 + 2 * (uint32_t)k, (uint16_t)Quantise(kPos[v][k], kPosScale[k]));
    }
    // Mesh B: skinned triangle list, GE type 0x3A2 | 0xC000 (4 x u8 weights, u16 uv[2], s8 normal[3],
    // float pos[3]: stride 24).
    L.meshB = b.Alloc(0x70);
    uint32_t batchB = b.Alloc(0x24);
    uint32_t vxB = b.Alloc(24 * 3);
    Material(b, L.meshB, 0, 2);
    b.W32(L.meshB + 0x38, 3);
    b.W32(L.meshB + 0x3C, 1);
    b.W32(L.meshB + 0x40, 0x2A);
    b.W32(L.meshB + 0x44, 0x3A2);
    b.W32(L.meshB + 0x48, 0x40000);
    for (int k = 0; k < 3; k++)
        b.F32(L.meshB + 0x4C + 4 * (uint32_t)k, 1.0f);
    b.F32(L.meshB + 0x58, 1.0f);
    b.F32(L.meshB + 0x5C, 1.0f);
    b.Ptr(L.meshB + 0x64, batchB);
    b.W32(batchB, 2);
    b.W16(batchB + 4, kSkinBones[0]);
    b.W16(batchB + 6, kSkinBones[1]);
    b.W32(batchB + 0x14, 3);
    b.W32(batchB + 0x18, 0xC000);
    b.W32(batchB + 0x1C, 3);   // triangles
    b.Ptr(batchB + 0x20, vxB);
    for (uint32_t i = 0; i < 3; i++) {
        uint32_t o = vxB + 24 * i;
        std::memcpy(b.d.data() + o, kSkinWeights[i], 4);
        b.W16(o + 4, 0x4000);
        b.W16(o + 6, 0x2000);
        b.d[o + 8] = 0;
        b.d[o + 9] = 127;
        b.d[o + 10] = 0;
        for (uint32_t k = 0; k < 3; k++)
            b.F32(o + 12 + 4 * k, kSkinPos[i][k]);
    }
    // Mesh C: shadow (edge data stands in as an opaque block).
    L.meshC = b.Alloc(0x80);
    Material(b, L.meshC, 2, 3);
    b.W32(L.meshC + 0x44, 0x180);
    uint32_t edges = b.Alloc(32);
    b.Ptr(L.meshC + 0x64, edges);
    uint32_t meshes[3] = { L.meshA, L.meshB, L.meshC };
    L.record = ModelRecord(b, 0x602, meshes);
    // Localised string: slot -> key "Pause"; table {0, slot}.
    uint32_t key = b.Str("Pause");
    L.locSlot = b.Alloc(4);
    b.Ptr(L.locSlot, key);
    uint32_t table = b.Alloc(8);
    b.W32(table, 0);
    b.Ptr(table + 4, L.locSlot);
    b.Alloc(0, 32);

    PackFile::Entry e;
    e.header.assign(0x20, 0);
    e.header[pmr::enh::content::kH_SoundCount] = 1;
    e.header[pmr::enh::content::kH_SoundDescs] = 0;
    e.header[pmr::enh::content::kH_PspLocCount] = 1;
    e.header[pmr::enh::content::kH_PspLocTable] = table;
    e.data = b.d;
    e.relocs = b.relocs;
    Bytes adpcm = Adpcm();
    e.soundData.assign(0x20, 0);
    pmr::enh::content::PutLe32(e.soundData.data(), 0x20);
    pmr::enh::content::PutLe32(e.soundData.data() + 4, (uint32_t)adpcm.size());
    pmr::enh::content::PutLe32(e.soundData.data() + 8, 0xFFFFFFFF);
    pmr::enh::content::PutLe32(e.soundData.data() + 12, 22050);
    e.soundData[20] = 0xFF;
    e.soundData[21] = 0x7F;
    e.soundData[22] = 0x10;
    e.soundData.insert(e.soundData.end(), adpcm.begin(), adpcm.end());
    e.soundRelocs.push_back(0);
    PackFile p;
    Finish(p, e, true);
    Bytes out;
    p.Write(out);
    if (lay)
        *lay = L;
    return out;
}

// A progression pack (mcp): one group-3 entry whose data is a table of pointers to pack names.
inline Bytes MakeProgression(bool psp, const std::vector<std::string>& names)
{
    Builder b;
    uint32_t table = b.Alloc(4 * (uint32_t)names.size());
    for (size_t i = 0; i < names.size(); i++)
        b.Ptr(table + 4 * (uint32_t)i, b.Str(names[i]));
    PackFile p;
    p.platform = psp ? PackPlatform::PSP : PackPlatform::PC;
    p.version = psp ? 0x112 : 0x10B;
    PackFile::Entry e;
    e.type = p.version;
    e.group = 3;
    e.id = 1;
    e.header.assign(p.HeaderWords(), 0);
    e.data = b.d;
    e.relocs = b.relocs;
    p.entries.push_back(e);
    p.trailer.assign(0x80, ' ');
    Bytes out;
    p.Write(out);
    return out;
}

// The PC pack of the same course: float arrays, a shadow volume, PCM.
inline Bytes MakePcCourse(int shadowTris = 4)
{
    Builder b;
    LevelAndCollision(b);
    auto mesh = [&](uint32_t type, uint32_t id, uint32_t vc, uint32_t mask, bool skinned) {
        uint32_t m = b.Alloc(0x60);
        Material(b, m, type, id);
        b.W32(m + 0x38, vc);
        b.W32(m + 0x3C, mask);
        b.W32(m + 0x40, skinned ? 1 : 0);
        return m;
    };
    uint32_t a = mesh(0, 1, 9, 13, false);
    uint32_t pos = b.Alloc(12 * 9), col = b.Alloc(4 * 9), uv = b.Alloc(8 * 9), dr = b.Alloc(16);
    for (uint32_t i = 0; i < 9; i++) {
        int v = kTris[i];
        for (uint32_t k = 0; k < 3; k++)
            b.F32(pos + 12 * i + 4 * k, kPos[v][k]);
        std::memcpy(b.d.data() + col + 4 * i, kRgba[v], 4);
        b.F32(uv + 8 * i, kUv[v][0]);
        b.F32(uv + 8 * i + 4, kUv[v][1]);
    }
    b.Ptr(a + 0x44, pos);
    b.Ptr(a + 0x48, col);
    b.Ptr(a + 0x50, uv);
    b.W32(a + 0x58, 1);
    b.Ptr(a + 0x5C, dr);
    b.W32(dr, 3);
    uint32_t s = mesh(1, 2, 3, 0x1B, true);
    uint32_t spos = b.Alloc(36), snrm = b.Alloc(36), suv = b.Alloc(24), sbone = b.Alloc(4), sdr = b.Alloc(16), sbl = b.Alloc(8);
    for (uint32_t i = 0; i < 3; i++) {
        for (uint32_t k = 0; k < 3; k++)
            b.F32(spos + 12 * i + 4 * k, kSkinPos[i][k]);
        b.F32(snrm + 12 * i + 4, 1.0f);
        b.F32(suv + 8 * i, 0.5f);
        b.F32(suv + 8 * i + 4, 0.25f);
        b.d[sbone + i] = kSkinExpectedBone[i];
    }
    b.Ptr(s + 0x44, spos);
    b.Ptr(s + 0x4C, snrm);
    b.Ptr(s + 0x50, suv);
    b.Ptr(s + 0x54, sbone);
    b.W32(s + 0x58, 1);
    b.Ptr(s + 0x5C, sdr);
    b.W32(sdr, 1);
    b.W32(sdr + 8, 2);
    b.Ptr(sdr + 12, sbl);
    b.W16(sbl, kSkinBones[0]);
    b.W16(sbl + 2, kSkinBones[1]);
    uint32_t c = mesh(2, 3, 3 * (uint32_t)shadowTris, 3, false);
    uint32_t cpos = b.Alloc(36 * (uint32_t)shadowTris), cnrm = b.Alloc(36 * (uint32_t)shadowTris), cdr = b.Alloc(16);
    for (uint32_t i = 0; i < 3 * (uint32_t)shadowTris; i++) {
        b.F32(cpos + 12 * i, (float)i);
        b.F32(cnrm + 12 * i + 8, 1.0f);
    }
    b.Ptr(c + 0x44, cpos);
    b.Ptr(c + 0x4C, cnrm);
    b.W32(c + 0x58, 1);
    b.Ptr(c + 0x5C, cdr);
    b.W32(cdr, (uint32_t)shadowTris);
    uint32_t meshes[3] = { a, s, c };
    ModelRecord(b, 0x601, meshes);
    b.Alloc(0, 32);
    PackFile::Entry e;
    e.header.assign(0x1E, 0);
    e.header[pmr::enh::content::kH_SoundCount] = 1;
    e.data = b.d;
    e.relocs = b.relocs;
    // PCM: the first 50 of the ADPCM samples (the PSP pads to whole frames).
    std::vector<int16_t> pcm = AdpcmSamples();
    pcm.resize(50);
    e.soundData.assign(0x20, 0);
    pmr::enh::content::PutLe32(e.soundData.data(), 0x20);
    pmr::enh::content::PutLe32(e.soundData.data() + 4, 100);
    pmr::enh::content::PutLe32(e.soundData.data() + 8, 0xFFFFFFFF);
    pmr::enh::content::PutLe32(e.soundData.data() + 12, 22050);
    for (int16_t v : pcm) {
        e.soundData.push_back((uint8_t)v);
        e.soundData.push_back((uint8_t)((uint16_t)v >> 8));
    }
    e.soundRelocs.push_back(0);
    PackFile p;
    Finish(p, e, false);
    Bytes out;
    p.Write(out);
    return out;
}

} }
