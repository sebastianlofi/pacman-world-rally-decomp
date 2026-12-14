// The pack record schema table. One line per member of each record in pmr/DataPack.h / pmr/PackRecords.h (decomp
// include/), in member order; the file offset is the 32-bit one (the `// 0x..` of the definition). Compiled for a
// 32-bit target, CheckLayout32 asserts that every native offset and size equals the file's, so the table cannot
// drift from the definitions; on 64-bit the same lines give the native column.
#include "port/PackSchema.h"

#include "port/PackSchema_Course.h"
#include "port/PackSchema_Script.h"
#include "port/PackSchema_Thing.h"

#include "pmr/DataPack.h"
#include "pmr/PackRecords.h"

namespace pmr { namespace enh { namespace port {

namespace {

#define PMR_S(T, m, off) \
    { #m, off, (uint32_t)sizeof(((T*)nullptr)->m), (uint32_t)offsetof(T, m), (uint32_t)sizeof(((T*)nullptr)->m), \
      FieldKind::Scalar, -1, -1 }
#define PMR_P(T, m, off, kind, target, countOff) \
    { #m, off, 4u, (uint32_t)offsetof(T, m), (uint32_t)sizeof(((T*)nullptr)->m), FieldKind::kind, target, countOff }

using Gfx::DrawCmd;
using sbi::Shape::Draw;
using sbi::Shape::Prim;
using sbi::Shape::Lod;
using ShapeHeader = sbi::Shape::Header;
using TexHeader = Gfx::TexHeader;

constexpr PackField kDrawCmd[] = {
    PMR_S(DrawCmd, m_flags, 0x00), PMR_S(DrawCmd, m_used, 0x04), PMR_S(DrawCmd, m_u, 0x08), PMR_S(DrawCmd, m_v, 0x0C),
    PMR_S(DrawCmd, m_texture, 0x10), PMR_S(DrawCmd, m_color, 0x14), PMR_S(DrawCmd, m_layer, 0x18),
    PMR_S(DrawCmd, m_blend, 0x19), PMR_S(DrawCmd, m_1a, 0x1A),
};
constexpr PackField kShapeDraw[] = {
    PMR_S(Draw, m_triangles, 0x00), PMR_S(Draw, m_first, 0x04), PMR_S(Draw, m_boneCount, 0x08),
    PMR_P(Draw, m_bones, 0x0C, Blob, -1, -1),
};
constexpr PackField kShapePrim[] = {
    PMR_S(Prim, m_type, 0x00), PMR_S(Prim, m_cfg, 0x04), PMR_S(Prim, m_08, 0x08), PMR_S(Prim, m_0c, 0x0C),
    PMR_S(Prim, m_10, 0x10), PMR_S(Prim, m_14, 0x14), PMR_S(Prim, m_cmd, 0x18),
    PMR_S(Prim, m_vertexCount, 0x38), PMR_S(Prim, m_attribs, 0x3C), PMR_S(Prim, m_skinned, 0x40),
    PMR_P(Prim, m_positions, 0x44, Blob, -1, -1), PMR_P(Prim, m_colors, 0x48, Blob, -1, -1),
    PMR_P(Prim, m_normals, 0x4C, Blob, -1, -1), PMR_P(Prim, m_uvs, 0x50, Blob, -1, -1),
    PMR_P(Prim, m_boneIndices, 0x54, Blob, -1, -1), PMR_S(Prim, m_drawCount, 0x58),
    PMR_P(Prim, m_draws, 0x5C, PtrArray, kRec_ShapeDraw, 0x58),
};
constexpr PackField kShapeLod[] = {
    PMR_S(Lod, m_count, 0x00), PMR_P(Lod, m_prims, 0x04, PtrPtrArray, kRec_ShapePrim, 0x00),
};
constexpr PackField kShapeHeader[] = {
    PMR_S(ShapeHeader, m_version, 0x00), PMR_S(ShapeHeader, m_lodCount, 0x02),
    PMR_P(ShapeHeader, m_lods, 0x04, PtrArray, kRec_ShapeLod, 0x02), PMR_P(ShapeHeader, m_name, 0x08, Blob, -1, -1),
    PMR_P(ShapeHeader, m_lodDistances, 0x0C, Blob, -1, -1), PMR_S(ShapeHeader, m_bounds, 0x10),
    PMR_S(ShapeHeader, m_min, 0x20), PMR_S(ShapeHeader, m_max, 0x30),
};
constexpr PackField kShaderColorKey[] = {
    PMR_S(ShaderColorKey, m_r, 0x00), PMR_S(ShaderColorKey, m_g, 0x01), PMR_S(ShaderColorKey, m_b, 0x02),
    PMR_S(ShaderColorKey, m_a, 0x03), PMR_S(ShaderColorKey, m_ease, 0x04), PMR_S(ShaderColorKey, m_loop, 0x05),
    PMR_S(ShaderColorKey, m_6, 0x06), PMR_S(ShaderColorKey, m_ms, 0x08),
};
constexpr PackField kShaderScrollKey[] = {
    PMR_S(ShaderScrollKey, m_u, 0x00), PMR_S(ShaderScrollKey, m_v, 0x04), PMR_S(ShaderScrollKey, m_ease, 0x08),
    PMR_S(ShaderScrollKey, m_loop, 0x09), PMR_S(ShaderScrollKey, m_a, 0x0A), PMR_S(ShaderScrollKey, m_ms, 0x0C),
};
constexpr PackField kShaderAnim[] = {
    PMR_S(ShaderAnim, m_count, 0x00), PMR_P(ShaderAnim, m_frames, 0x04, Blob, -1, 0x00),
    PMR_S(ShaderAnim, m_random, 0x08), PMR_S(ShaderAnim, m_mode, 0x09), PMR_S(ShaderAnim, m_a, 0x0A),
    PMR_S(ShaderAnim, m_restart, 0x0B), PMR_S(ShaderAnim, m_start, 0x0C), PMR_S(ShaderAnim, m_10, 0x10),
    PMR_S(ShaderAnim, m_duration, 0x14),
};
constexpr PackField kShaderDef[] = {
    PMR_S(ShaderDef, m_type, 0x00), PMR_S(ShaderDef, m_frame, 0x01), PMR_S(ShaderDef, m_2, 0x02),
    PMR_P(ShaderDef, m_anim, 0x04, Ptr, kRec_ShaderAnim, -1), PMR_S(ShaderDef, m_colorCount, 0x08),
    PMR_P(ShaderDef, m_colorKeys, 0x0C, PtrArray, kRec_ShaderColorKey, 0x08), PMR_S(ShaderDef, m_scrollCount, 0x10),
    PMR_P(ShaderDef, m_scrollKeys, 0x14, PtrArray, kRec_ShaderScrollKey, 0x10), PMR_S(ShaderDef, m_18Count, 0x18),
    PMR_P(ShaderDef, m_18Keys, 0x1C, Opaque, -1, -1), PMR_S(ShaderDef, m_20Count, 0x20),
    PMR_P(ShaderDef, m_20Keys, 0x24, Opaque, -1, -1),
};
constexpr PackField kTexHeader[] = {
    PMR_S(TexHeader, m_format, 0x00), PMR_S(TexHeader, m_mipCount, 0x01), PMR_S(TexHeader, m_log2W, 0x02),
    PMR_S(TexHeader, m_log2H, 0x03), PMR_S(TexHeader, m_4, 0x04), PMR_P(TexHeader, m_data, 0x08, Blob, -1, -1),
    PMR_S(TexHeader, m_name, 0x0C),
};
constexpr PackField kShaderRef[] = {
    PMR_P(DataPackShaderRef, m_def, 0x00, Ptr, kRec_ShaderDef, -1), PMR_S(DataPackShaderRef, m_4, 0x04),
    PMR_S(DataPackShaderRef, m_8, 0x08),
};
constexpr PackField kSound[] = {
    PMR_P(DataPackSound, m_samples, 0x00, Blob, -1, -1), PMR_S(DataPackSound, m_size, 0x04),
    PMR_S(DataPackSound, m_loop, 0x08), PMR_S(DataPackSound, m_rate, 0x0C), PMR_S(DataPackSound, m_10, 0x10),
    PMR_S(DataPackSound, m_volume, 0x14), PMR_S(DataPackSound, m_16, 0x16), PMR_S(DataPackSound, m_18, 0x18),
    PMR_S(DataPackSound, m_1c, 0x1C),
};
constexpr PackField kScript[] = {
    PMR_P(DataPackScript, m_value, 0x00, Opaque, -1, -1), PMR_S(DataPackScript, m_key, 0x04),
};
constexpr PackField kScriptTable[] = {
    PMR_S(DataPackScriptTable, m_count, 0x00),
    PMR_P(DataPackScriptTable, m_entries, 0x04, PtrArray, kRec_Script, 0x00),
};

#define PMR_R(T, name, f, fileSize) { name, fileSize, (uint32_t)sizeof(T), (uint32_t)alignof(T), f, (int)(sizeof(f) / sizeof(f[0])) }

constexpr PackRecordType kTypes[kRec_Count] = {
    PMR_R(DrawCmd, "Gfx::DrawCmd", kDrawCmd, 0x20),
    PMR_R(Draw, "sbi::Shape::Draw", kShapeDraw, 0x10),
    PMR_R(Prim, "sbi::Shape::Prim", kShapePrim, 0x60),
    PMR_R(Lod, "sbi::Shape::Lod", kShapeLod, 0x08),
    PMR_R(ShapeHeader, "sbi::Shape::Header", kShapeHeader, 0x40),
    PMR_R(ShaderColorKey, "ShaderColorKey", kShaderColorKey, 0x0C),
    PMR_R(ShaderScrollKey, "ShaderScrollKey", kShaderScrollKey, 0x10),
    PMR_R(ShaderAnim, "ShaderAnim", kShaderAnim, 0x18),
    PMR_R(ShaderDef, "ShaderDef (Script_Shader_Group)", kShaderDef, 0x28),
    PMR_R(TexHeader, "Gfx::TexHeader", kTexHeader, 0x40),
    PMR_R(DataPackShaderRef, "DataPackShaderRef", kShaderRef, 0x0C),
    PMR_R(DataPackSound, "DataPackSound", kSound, 0x20),
    PMR_R(DataPackScript, "DataPackScript", kScript, 0x08),
    PMR_R(DataPackScriptTable, "DataPackScriptTable", kScriptTable, 0x08),
};

constexpr bool CheckAll()
{
    for (int i = 0; i < kRec_Count; i++)
        if (!CheckPackRecordType(kTypes[i]))
            return false;
    return true;
}
static_assert(CheckAll(), "pack schema does not match the record definitions");

// The other record ranges (PackSchema.h, PackRecordRange): one line each.
const PackRecordTable& (*const kExtensions[])() = {
    CourseRecordTable,
    ThingRecordTable,
    ScriptRecordTable,
};

const PackRecordTable* ExtensionOf(int id)
{
    for (auto get : kExtensions) {
        const PackRecordTable& t = get();
        if (id >= t.base && id < t.base + t.count)
            return &t;
    }
    return nullptr;
}

} // namespace

const PackRecordType& PackRecord(int id)
{
    if (id >= 0 && id < kRec_Count)
        return kTypes[id];
    const PackRecordTable* t = ExtensionOf(id);
    static const PackRecordType kNone = {"(no record type)", 0, 0, 1, nullptr, 0};
    return t ? t->types[id - t->base] : kNone;
}

bool IsPackRecord(int id)
{
    return (id >= 0 && id < kRec_Count) || ExtensionOf(id) != nullptr;
}

int PackRecordIds(int* out, int max)
{
    int n = 0;
    for (int i = 0; i < kRec_Count; i++)
        if (n < max)
            out[n++] = i;
    for (auto get : kExtensions) {
        const PackRecordTable& t = get();
        for (int i = 0; i < t.count; i++)
            if (n < max)
                out[n++] = t.base + i;
    }
    return n;
}

const PackField* FieldAt(int id, uint32_t off)
{
    const PackRecordType& t = PackRecord(id);
    for (int i = 0; i < t.fieldCount; i++)
        if (t.fields[i].fileOffset == off)
            return &t.fields[i];
    return nullptr;
}

} } }
