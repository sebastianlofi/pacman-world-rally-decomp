// Tests for the 64-bit pack loading (port/PackSchema, PackCensus, PackTranslate) on a synthetic pack entry: one
// model with one mesh, a shader with an animation and a scroll track, a texture. No game data. On a 64-bit host this
// is the translation the 64-bit build does; on a 32-bit host the native layout equals the file's.
// Real packs: `pmr_pack_census census|translate <PC folder>`.
#include "port/PackCensus.h"
#include "port/PackSchema.h"
#include "port/PackTranslate.h"

#include <cstddef>
#include <cstdio>
#include <cstring>

#include "pmr/DataPack.h"
#include "pmr/PackRecords.h"
#include "port/PackSchema_Course.h"
#include "port/PackSchema_Thing.h"
#include "pmr/PackRecords_Thing.h"

using namespace pmr::enh;

static int g_failed = 0;
static int g_checks = 0;
#define CHECK(cond) do { g_checks++; if (!(cond)) { g_failed++; std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); } } while (0)

namespace {

void Put32(content::Bytes& d, uint32_t o, uint32_t v) { content::PutLe32(d.data() + o, v); }
void PutF(content::Bytes& d, uint32_t o, float f) { uint32_t v; memcpy(&v, &f, 4); Put32(d, o, v); }

content::PackFile::Entry MakeEntry()
{
    content::PackFile::Entry e;
    e.header.assign(0x1E, 0);
    content::Bytes& d = e.data;
    d.assign(0x400, 0);
    // Model (sbi::Shape::Header) at 0x100: one LOD at 0x140 with one mesh, distances at 0x148, name at 0x150.
    d[0x100] = 0x01; d[0x101] = 0x06; d[0x102] = 1;
    Put32(d, 0x104, 0x140); Put32(d, 0x108, 0x150); Put32(d, 0x10C, 0x148);
    PutF(d, 0x110, 1.5f); PutF(d, 0x120, 2.0f);
    Put32(d, 0x140, 1); Put32(d, 0x144, 0x160);
    PutF(d, 0x148, 1e8f);
    memcpy(d.data() + 0x150, "test.gx", 8);
    Put32(d, 0x160, 0x180);
    // Mesh (sbi::Shape::Prim) at 0x180: a triangle, positions 0x200, UVs 0x240, one draw at 0x260.
    Put32(d, 0x188, 0xA138A271);
    Put32(d, 0x198, 0x181); Put32(d, 0x19C, 0x181); Put32(d, 0x1A8, 0xCCCC0000); Put32(d, 0x1AC, 0xFFFFFFFF);
    Put32(d, 0x1B8, 3); Put32(d, 0x1BC, 9);
    Put32(d, 0x1C4, 0x200); Put32(d, 0x1D0, 0x240); Put32(d, 0x1D8, 1); Put32(d, 0x1DC, 0x260);
    for (int i = 0; i < 9; i++)
        PutF(d, 0x200 + 4 * (uint32_t)i, (float)i * 0.25f);
    for (int i = 0; i < 6; i++)
        PutF(d, 0x240 + 4 * (uint32_t)i, (float)i * 0.5f);
    Put32(d, 0x260, 1);
    // ShaderDef at 0x280 (animation 0x2C0 with one frame slot at 0x2D8, two scroll keys at 0x2E0), shader table 0x300.
    Put32(d, 0x284, 0x2C0); Put32(d, 0x290, 2); Put32(d, 0x294, 0x2E0);
    Put32(d, 0x2C0, 1); Put32(d, 0x2C4, 0x2D8); Put32(d, 0x2D4, 100);
    PutF(d, 0x2E0, 0.0f); PutF(d, 0x2F0, 1.0f); PutF(d, 0x2FC, 500.0f);
    Put32(d, 0x300, 0x280);
    // Texture descriptor at 0x310 (4x4 RGBA8 at 0x380).
    d[0x310] = 0xA0; d[0x312] = 2; d[0x313] = 2; Put32(d, 0x318, 0x380);
    memcpy(d.data() + 0x31C, "t.btf", 6);
    e.header[0] = 0x400;
    e.header[5] = 1; e.header[6] = 0x310;
    e.header[12] = 1; e.header[15] = 0x300;
    e.relocs = {0x104, 0x108, 0x10C, 0x144, 0x160, 0x1C4, 0x1D0, 0x1DC, 0x284, 0x294, 0x2C4, 0x300, 0x318};
    e.texFixups = {{0x1A8, 0}, {0x2D8, 0}};
    e.links = {{0x198, 0}};
    return e;
}

void TestSchema()
{
    for (int i = 0; i < port::kRec_Count; i++) {
        const port::PackRecordType& t = port::PackRecord(i);
        CHECK(t.fieldCount > 0);
        if (sizeof(void*) == 4)
            CHECK(t.nativeSize == t.fileSize);
    }
    CHECK(port::PackRecord(port::kRec_ShapePrim).fileSize == 0x60);
    CHECK(port::FieldAt(port::kRec_ShapePrim, 0x5C) != nullptr);
    CHECK(port::FieldAt(port::kRec_ShapePrim, 0x5C)->kind == port::FieldKind::PtrArray);
    if (sizeof(void*) == 8)
        CHECK(port::PackRecord(port::kRec_ShapePrim).nativeSize > 0x60);
}

void TestCensus()
{
    content::PackFile::Entry e = MakeEntry();
    port::CensusResult r = port::RunCensus(e, "synthetic", "test");
    CHECK(r.slots == 13);
    CHECK(r.covered == 13);
    CHECK(r.errors == 0);
    CHECK(r.missingMember == 0);
    CHECK(r.linksTyped == 1 && r.links == 1);
    CHECK(r.texFixupsTyped == 2);
    // An unrelocated non-zero pointer member is an error; a relocated slot no record explains is unknown.
    content::PackFile::Entry e2 = MakeEntry();
    e2.relocs.erase(e2.relocs.begin() + 6);    // the mesh's UV pointer
    e2.relocs.push_back(0x3F0);
    Put32(e2.data, 0x3F0, 0x3E0);
    port::CensusResult r2 = port::RunCensus(e2, "synthetic", "test");
    CHECK(r2.errors == 1);
    CHECK(r2.covered == 12);
    CHECK(r2.slots - r2.covered == 1);
}

void TestTranslate()
{
    content::PackFile::Entry e = MakeEntry();
    port::PackTranslator t(e);
    t.TranslateKnownRoots();
    port::TranslateStats st;
    t.Verify(st);
    CHECK(st.mismatches == 0);
    for (auto& s : st.samples)
        std::printf("  %s\n", s.c_str());
    CHECK(st.models == 1 && st.meshes == 1 && st.vertices == 3);
    CHECK(st.texFixupsApplied == 2);
    const sbi::Shape::Header* h = (const sbi::Shape::Header*)t.Get(port::kRec_ShapeHeader, 0x100);
    CHECK(h && h->m_version == 0x601 && h->m_lodCount == 1);
    CHECK(h && !strcmp(h->m_name, "test.gx"));
    CHECK(h && h->m_lodDistances[0] == 1e8f && h->m_bounds[0] == 1.5f && h->m_min[0] == 2.0f);
    const sbi::Shape::Prim* p = h ? h->m_lods[0].m_prims[0] : nullptr;
    CHECK(p && p->m_vertexCount == 3 && p->m_positions[8] == 2.0f && p->m_uvs[5] == 2.5f);
    CHECK(p && p->m_colors == nullptr && p->m_normals == nullptr && p->m_drawCount == 1 && p->m_draws[0].m_triangles == 1);
    CHECK(p && p->m_cmd.m_texture == 1 && p->m_cmd.m_color == 0xFFFFFFFF && p->m_cmd.m_flags == 0x181);
    // The shader link's key (a data offset) reaches the native DrawCmd.
    CHECK(p && t.NativeAt(0x198) == &p->m_cmd);
    const DataPackShaderRef* ref = (const DataPackShaderRef*)t.Get(port::kRec_ShaderRef, 0x300);
    CHECK(ref && ref->m_def && ref->m_def->m_anim && ref->m_def->m_anim->m_duration == 100);
    CHECK(ref && ref->m_def->m_anim->m_frames[0] == 1);
    CHECK(ref && ref->m_def->m_scrollCount == 2 && ref->m_def->m_scrollKeys[1].m_ms == 500.0f);
    const Gfx::TexHeader* tex = (const Gfx::TexHeader*)t.Get(port::kRec_TexHeader, 0x310);
    CHECK(tex && tex->m_format == 0xA0 && tex->m_data == t.Data() + 0x380 && !strcmp(tex->m_name, "t.btf"));
}

// A pointer-or-value member (PackField::valueElements on a Ptr): TACScript_T_ValueCheck::m_right holds an f32 literal
// where it is not relocated (m_rkind 0) and a global where it is (m_rkind 1).
void TestPointerOrValue()
{
    content::PackFile::Entry e;
    e.header.assign(0x1E, 0);
    content::Bytes& d = e.data;
    d.assign(0x80, 0);
    Put32(d, 0x00, 0x40); PutF(d, 0x04, 2.5f);             // left: global at 0x40, right: literal 2.5
    Put32(d, 0x10, 0x40); Put32(d, 0x14, 0x40); d[0x1A] = 1;    // right: the same global
    PutF(d, 0x60, 7.0f);                                    // the global's value
    PutF(d, 0x64, 3.0f); d[0x68] = 5;                       // its saved copies (SaveProcess; 0x30-byte record)
    e.header[0] = 0x80;
    e.relocs = {0x00, 0x10, 0x14};
    port::PackTranslator t(e);
    const TACScript_T_ValueCheck* a = (const TACScript_T_ValueCheck*)t.Get(port::kRec_TACScript_T_ValueCheck, 0x00);
    const TACScript_T_ValueCheck* b = (const TACScript_T_ValueCheck*)t.Get(port::kRec_TACScript_T_ValueCheck, 0x10);
    CHECK(a && b);
    if (!a || !b)
        return;
    float lit;
    uint32_t w = (uint32_t)(uintptr_t)a->m_right;
    memcpy(&lit, &w, 4);
    CHECK(lit == 2.5f && a->m_rkind == 0);
    CHECK(a->m_left && a->m_left == b->m_right && b->m_rkind == 1);
    CHECK(((const TACScript_Variable*)b->m_right)->m_value == 7.0f);
    CHECK(((const TACScript_Variable*)b->m_right)->m_saved == 3.0f && ((const TACScript_Variable*)b->m_right)->m_savedA == 5);
    port::TranslateStats st;
    t.Verify(st);
    CHECK(st.mismatches == 0);
}

// An event sequence (Thing_EventSequence::Move_Internal, r10_gs.cpp) with a pieces event (0x1D) and a destructible
// event (6): both definitions are typed records, so the native code reads them in the native layout its views expect.
void TestEventDefs()
{
    content::PackFile::Entry e = MakeEntry();
    content::Bytes& d = e.data;
    d.resize(0x600, 0);
    Put32(d, 0x400, 2); Put32(d, 0x404, 0x410);                 // Script_EventSequence: two events at 0x410
    Put32(d, 0x410, 0x1D); Put32(d, 0x414, 0x440);              // pieces
    Put32(d, 0x420, 6); Put32(d, 0x424, 0x500);                 // destructible
    Put32(d, 0x440, 2); Put32(d, 0x444, 0x460);                 // Script_Pieces: two pieces at 0x460
    d[0x448] = 50; d[0x449] = 0; d[0x44A] = 1;
    PutF(d, 0x44C, 0.1f); PutF(d, 0x450, 0.5f); Put32(d, 0x454, 1000); Put32(d, 0x458, 2500);
    for (uint32_t i = 0; i < 2; i++) {                          // Script_Piece (0x30 each)
        uint32_t o = 0x460 + 0x30 * i;
        Put32(d, o, 0x100);                                     // the model
        PutF(d, o + 0x04, 100.0f); PutF(d, o + 0x08, 600.0f); PutF(d, o + 0x0C, 100.0f);
        PutF(d, o + 0x10, 1.0f + (float)i); PutF(d, o + 0x14, -2.0f); PutF(d, o + 0x18, 3.0f);
    }
    PutF(d, 0x518, 123.0f);                                     // Script_Destructible::m_drawDistance
    e.header[0] = 0x600;
    for (uint32_t r : {0x404u, 0x414u, 0x424u, 0x444u, 0x460u, 0x490u})
        e.relocs.push_back(r);
    port::CensusResult cr = port::RunCensus(e, "synthetic", "test");
    CHECK(cr.errors == 0);
    port::PackTranslator t(e);
    const Script_EventSequence* seq = (const Script_EventSequence*)t.Get(port::kRec_Script_EventSequence, 0x400);
    CHECK(seq && seq->m_count == 2 && seq->m_events);
    if (!seq || !seq->m_events)
        return;
    const Script_Pieces* pc = (const Script_Pieces*)seq->m_events[0].m_def;
    const sbi::Shape::Header* model = (const sbi::Shape::Header*)t.Get(port::kRec_ShapeHeader, 0x100);
    CHECK(pc && pc == t.Get(port::kRec_Script_Pieces, 0x440));
    CHECK(pc && pc->m_count == 2 && pc->m_percent == 50 && pc->m_scaled == 1 && pc->m_jitter == 0.1f && pc->m_scale == 0.5f);
    CHECK(pc && pc->m_time[0] == 1000 && pc->m_time[1] == 2500);
    CHECK(pc && pc->m_pieces[1].m_model == model && pc->m_pieces[1].m_offset[0] == 2.0f && pc->m_pieces[1].m_c == 100.0f);
    CHECK(pc && pc->m_pieces[0].m_slaves.m_count == 0 && pc->m_pieces[0].m_slaves.m_data == nullptr);
    const Script_Destructible* ds = (const Script_Destructible*)seq->m_events[1].m_def;
    CHECK(ds && ds == t.Get(port::kRec_Script_Destructible, 0x500) && ds->m_drawDistance == 123.0f);
    // The native offsets r10_gs.cpp's views (PieceRec, PieceDef, ThingDef, DebrisItem) and Thing_Debris.cpp's
    // Script_Debris read.
    if (sizeof(void*) == 8) {
        CHECK(sizeof(Script_Piece) == 0x50 && offsetof(Script_Piece, m_offset) == 0x20);
        CHECK(offsetof(Script_Piece, m_slaves) == 0x30 && offsetof(Script_Piece, m_slaves) + offsetof(Script_Slave_ARRAY, m_8) == 0x40);
        CHECK(sizeof(Script_Pieces) == 0x28 && offsetof(Script_Pieces, m_pieces) == 8 && offsetof(Script_Pieces, m_jitter) == 0x14);
        CHECK(offsetof(Script_Destructible, m_drawDistance) == 0x30);
        CHECK(offsetof(sbi::Shape::Header, m_bounds) + 12 == 0x2C);
    }
    port::TranslateStats st;
    t.Verify(st);
    CHECK(st.mismatches == 0);
    for (auto& s : st.samples)
        std::printf("  %s\n", s.c_str());
}

} // namespace

int main()
{
    TestSchema();
    TestCensus();
    TestTranslate();
    TestPointerOrValue();
    TestEventDefs();
    std::printf("pmr_enh_port_tests (pointer size %u): %d checks, %d failed\n", (unsigned)sizeof(void*), g_checks,
                g_failed);
    return g_failed ? 1 : 0;
}
