// Tests for the 64-bit pack loader (port/PackLoader.h) on synthetic entries, no game data: an entry read from a
// stream as DataPack_Base::LoadDataPack reads it (header, sound block, tables, data, pointer fixups, relocations),
// a cross-pack pointer fixup into a shared pack's root table, texture and sound-handle fixups, a sound descriptor,
// and a tile quadrant's pack (LoadQuadPack / RefreshQuadPackPtrs). Real packs: `pmr_pack_load <PC folder>`.
#include "port/PackLoader.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "pmr/DataPack.h"
#include "pmr/PackRecords.h"

using namespace pmr::enh;
using namespace pmr::enh::port;

static int g_failed = 0;
static int g_checks = 0;
#define CHECK(cond) do { g_checks++; if (!(cond)) { g_failed++; std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); } } while (0)

namespace {

struct Buf
{
    std::vector<uint8_t> b;
    void U32(uint32_t v) { uint8_t t[4]; content::PutLe32(t, v); b.insert(b.end(), t, t + 4); }
    void Bytes(const std::vector<uint8_t>& v) { b.insert(b.end(), v.begin(), v.end()); }
    void Zero(size_t n) { b.insert(b.end(), n, 0); }
};
void Put32(std::vector<uint8_t>& d, uint32_t o, uint32_t v) { content::PutLe32(d.data() + o, v); }

struct Stream : PackStream
{
    std::vector<uint8_t> b;
    size_t pos = 0;
    bool Read(void* dst, uint32_t n) override
    {
        if (pos + n > b.size())
            return false;
        memcpy(dst, b.data() + pos, n);
        pos += n;
        return true;
    }
};

// header words (0x1E), then the slots
std::vector<uint8_t> Header(const std::vector<uint32_t>& w, const char* slot0, uint32_t id0)
{
    Buf h;
    for (int i = 0; i < 20; i++)
        h.U32(i < (int)w.size() ? w[(size_t)i] : 0);
    std::vector<uint8_t> s(0x28, 0);
    if (slot0) {
        memcpy(s.data(), slot0, strlen(slot0));
        Put32(s, 0xC, id0);
    }
    h.Bytes(s);
    return h.b;
}

struct Services : PackServices
{
    DataPack* shared = nullptr;
    uint16_t next = 0x100;
    std::vector<void*> shapes;
    int opened = 0;
    void* Alloc(size_t n) override { return new uint8_t[n]; }
    void* AllocSound(size_t n, char*) override { return new uint8_t[n]; }
    void FreeBlock(void* p) override { delete[] (uint8_t*)p; }
    uint16_t LoadTexture(const Gfx::TexHeader&) override { return next++; }
    void UnloadTexture(uint16_t) override {}
    uint16_t LoadSound(DataPackSound* d) override { return d && d->m_size == 0x20 ? 0x77 : 0; }
    uint16_t AddShader(ShaderDef*) override { return 1; }
    void ReleaseShader(ShaderDef*) override {}
    void AddShape(void* key, uint32_t) override { shapes.push_back(key); }
    void Unlink(void*) override {}
    DataPack* OpenShared(DataPackSlot*, uint32_t) override { opened++; return shared; }
};

void Free(DataPack& p)
{
    ReleaseLoadedPack(&p);
    delete[] (uint8_t*)p.m_sounds;
    delete[] (uint8_t*)p.m_sndBlock;
}

void TestLoad()
{
    Services sv;
    // Shared pack (group 8): root word 0 -> a model at 0x20 (no LODs), name "m.gx" at 0x70; one texture at 0x80.
    DataPack shared;
    DataPackHeader hs;
    {
        std::vector<uint8_t> d(0xC0, 0);
        Put32(d, 0, 0x20);
        Put32(d, 0x20, 0x601);
        Put32(d, 0x24, 0x60);
        Put32(d, 0x28, 0x70);
        memcpy(d.data() + 0x70, "m.gx", 5);
        d[0x82] = 2; d[0x83] = 2;
        Stream s;
        Buf b;
        b.Bytes(Header({0xC0, 0, 0, 3, 0, 1, 0x80}, nullptr, 0));
        b.Bytes(d);
        b.U32(0); b.U32(0x24); b.U32(0x28);
        s.b = b.b;
        LoadDataPack64(s, &shared, 1, sv, &hs, "Shr", 8);
        Initialize64(&shared, sv);
    }
    sv.shared = &shared;
    LoadedPack* ls = LoadedPackOf(&shared);
    CHECK(ls && ls->rootTable.size() == 1);
    const auto* model = (const sbi::Shape::Header*)ls->rootTable[0];
    CHECK(model && model->m_version == 0x601 && model->m_name && strcmp(model->m_name, "m.gx") == 0);
    CHECK(shared.m_base == (uintptr_t)ls->rootTable.data());
    CHECK(shared.m_tex[0] == 0x100);

    // The pack: sound block (1 relocation, a descriptor at 0 whose samples are at 0x20), a texture, a texture fixup
    // at 0x10 (local), one at 0x14 (the shared pack's texture 0), a sound fixup at 0x18, a cross-pack pointer
    // fixup at 0 (shared root word 0), a relocation at 4 (-> 0x40).
    DataPack p;
    DataPackHeader h;
    {
        std::vector<uint8_t> snd(0x40, 0);
        Put32(snd, 0, 0x20);
        Put32(snd, 4, 0x20);
        snd[0x20] = 0xAB;
        std::vector<uint8_t> d(0xC0, 0);
        Put32(d, 4, 0x40);
        d[0x82] = 3; d[0x83] = 3;
        Buf b;
        b.Bytes(Header({0xC0, 0x40, 1, 1, 2, 1, 0x80, 1, 1, 0, 0, 0, 0, 0, 1, 0}, "Shr", 1));
        b.U32(0);           // sound relocation table: descriptor 0's m_samples
        b.Zero(28);         // pad to 32
        b.Bytes(snd);
        b.U32(0x10); b.U32(0); b.U32(0x14); b.U32(0x10000);    // texture fixups
        b.U32(0x18); b.U32(0);                                  // sound-handle fixup
        b.Zero(8);          // tables 0x18 bytes: pad to 32
        b.Bytes(d);
        b.U32(0); b.U32(0x10000);                               // pointer fixup: shared word 0
        b.U32(4);                                               // relocation
        Stream s;
        s.b = b.b;
        LoadDataPack64(s, &p, 1, sv, &h, "Test", 0);
        CHECK(s.pos == s.b.size());
    }
    LoadedPack* lp = LoadedPackOf(&p);
    CHECK(lp != nullptr);
    if (!lp)
        return;
    CHECK(h.m_dataSize == 0xC0 && h.m_slots.m_s[0].m_id == 1);
    CHECK(p.m_sndCount == 1 && p.m_sounds[0] == 0x77);
    const DataPackSound* sd = (const DataPackSound*)p.m_sndDescs;
    CHECK(sd && sd->m_size == 0x20 && sd->m_samples && *(const uint8_t*)sd->m_samples == 0xAB);
    CHECK(lp->soundRelocsPlaced == 1);
    CHECK(lp->crossSlots == 1);
    CHECK(OtherRootWord(&shared, 0, -1) == model);
    CHECK(p.m_texDescs && p.m_texDescs[0].m_log2W == 3);
    Initialize64(&p, sv);
    CHECK(p.m_tex[0] == 0x101);
    const uint8_t* data = lp->tr->Data();
    CHECK(content::Le32(data + 0x10) == 0x101);
    CHECK(content::Le32(data + 0x14) == 0x100);     // the shared pack's texture
    CHECK(content::Le32(data + 0x18) == 0x77);
    CHECK(lp->unplacedFixups == 0);
    CHECK(p.m_slots.m_s[0].m_pack == &shared);
    // Pack ownership (the game's range tests on [m_base, m_base + m_dataSize) natively): the shared pack's model is a
    // separate allocation, the shared pack's and not the test pack's, at data offset 0x20 there.
    CHECK(PackOwns(&shared, model) && !PackOwns(&p, model));
    CHECK(PackOwns(&shared, ls->rootTable.data()) && PackOwns(&p, data + 0x40) && !PackOwns(&p, &p));
    CHECK(RangeOwns((intptr_t)shared.m_base, (intptr_t)(shared.m_base + shared.m_dataSize), model) == 1);
    CHECK(RangeOwns((intptr_t)p.m_base, (intptr_t)(p.m_base + p.m_dataSize), model) == 0);
    CHECK(RangeOwns((intptr_t)p.m_base + 4, (intptr_t)(p.m_base + p.m_dataSize), model) == -1);
    uint32_t off = 0;
    CHECK(PackFileOffsetOf(&shared, model, &off) && off == 0x20);
    CHECK(PackFileOffsetOf(&shared, &model->m_lodCount, &off) && off == 0x22);
    CHECK(PackFileOffsetOf(&shared, &model->m_name, &off) && off == 0x28);
    CHECK(PackFileOffsetOf(&shared, &model->m_bounds[1], &off) && off == 0x34);
    if (sizeof(void*) == 8)
        CHECK(!PackFileOffsetOf(&shared, (const uint8_t*)&model->m_name + 4, &off));   // inside a native pointer
    CHECK(PackAddressAt(&shared, 0x22) == &model->m_lodCount);
    CHECK(PackFileOffsetOf(&shared, &ls->rootTable[0], &off) && off == 0);
    CHECK(PackFileOffsetOf(&p, data + 0x40, &off) && off == 0x40);
    CHECK(!PackFileOffsetOf(&p, model, &off));
    CHECK(PackAddressAt(&shared, 0x20) == model && PackAddressAt(&shared, 0) == &ls->rootTable[0]);
    CHECK(PackAddressAt(&p, 0x40) == data + 0x40);
    UnInitialize64(&p, sv);
    Free(p);
    CHECK(!PackOwns(&p, data + 0x40) && RangeOwns(0, 0xC0, model) == -1);

    // A tile quadrant's pack: header, a texture fixup at 4, one relocation (word 0 -> 8), 4 gap bytes, the data.
    {
        Buf b;
        std::vector<uint8_t> qh(0x54, 0);
        Put32(qh, 0, 1); Put32(qh, 4, 1); Put32(qh, 8, 1); Put32(qh, 0x24, 4);
        b.Bytes(qh);
        b.U32(4); b.U32(0);     // texture fixup
        b.U32(0);               // relocation
        b.Zero(4);              // gap
        std::vector<uint8_t> d(0x10, 0);
        Put32(d, 0, 8);
        Put32(d, 8, 0x12345678);
        b.Bytes(d);
        Stream s;
        s.b = b.b;
        DataPack course;
        memset((void*)&course, 0, sizeof course);
        uint16_t tex[1] = {0x55};
        uint16_t ids[1] = {0};
        course.m_tex = tex;
        course.m_resIds = ids;
        std::unique_ptr<LoadedQuad> q = LoadQuadPack64(s, (uint32_t)s.b.size(), sv);
        CHECK(q && q->header && q->header->m_hasData == 1 && q->tr);
        if (q && q->tr) {
            CHECK(q->root0 && content::Le32((const uint8_t*)q->root0) == 0x12345678);
            RefreshQuadPack64(*q, &course, sv);
            CHECK(content::Le32(q->tr->Data() + 4) == 0x55);
            CHECK(q->unplacedFixups == 0);
            ReleaseQuadPack64(*q, sv);
        }
    }
    UnInitialize64(&shared, sv);
    Free(shared);
}

} // namespace

int main()
{
    TestLoad();
    std::printf("pmr_enh_port_loader_tests (pointer size %zu): %d checks, %d failed\n", sizeof(void*), g_checks, g_failed);
    return g_failed ? 1 : 0;
}
