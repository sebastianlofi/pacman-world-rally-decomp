#ifndef PMR_PACKRECORDS_H
#define PMR_PACKRECORDS_H

#include "pmr/types.h"

namespace Gfx {
struct DrawCmd
{
    u32 m_flags;
    u32 m_used;
    f32 m_u;
    f32 m_v;
    u32 m_texture;
    u32 m_color;
    s8 m_layer;
    s8 m_blend;
    u8 m_1a[6];
};
}

namespace sbi { namespace Shape {

struct Draw
{
    u32 m_triangles;
    u32 m_first;
    u32 m_boneCount;
    u16* m_bones;
};

struct Prim
{
    u32 m_type;
    u32 m_cfg;
    u32 m_08;
    u32 m_0c;
    u32 m_10;
    u32 m_14;
    Gfx::DrawCmd m_cmd;
    u32 m_vertexCount;
    u32 m_attribs;
    u32 m_skinned;
    f32* m_positions;
    u32* m_colors;
    f32* m_normals;
    f32* m_uvs;
    u8* m_boneIndices;
    u32 m_drawCount;
    Draw* m_draws;
};

// One level of detail: its meshes.
struct Lod
{
    u32 m_count;
    Prim** m_prims;
};

struct Header
{
    u16 m_version;
    u16 m_lodCount;
    Lod* m_lods;
    const char* m_name;
    f32* m_lodDistances;
    f32 m_bounds[4];
    f32 m_min[4];
    f32 m_max[4];
};

} }

struct ShaderColorKey { u8 m_r, m_g, m_b, m_a; u8 m_ease; u8 m_loop; u16 m_6; f32 m_ms; };
struct ShaderScrollKey { f32 m_u; f32 m_v; u8 m_ease; u8 m_loop; u16 m_a; f32 m_ms; };

struct ShaderAnim
{
    u32 m_count;
    u32* m_frames;
    u8 m_random;
    u8 m_mode;
    u8 m_a;
    u8 m_restart;
    u32 m_start;
    u32 m_10;
    u32 m_duration;
};

struct ShaderDef
{
    u8 m_type;
    u8 m_frame;
    u16 m_2;
    ShaderAnim* m_anim;
    u32 m_colorCount;
    ShaderColorKey* m_colorKeys;
    u32 m_scrollCount;
    ShaderScrollKey* m_scrollKeys;
    u32 m_18Count;
    void* m_18Keys;
    u32 m_20Count;
    void* m_20Keys;
};

struct DataPackSound
{
    void* m_samples;
    u32 m_size;
    s32 m_loop;
    u32 m_rate;
    u32 m_10;
    u16 m_volume;
    u16 m_16;
    u32 m_18;
    u32 m_1c;
};

struct DataPackScript { void* m_value; u32 m_key; };
struct DataPackScriptTable { u32 m_count; DataPackScript* m_entries; };

#if !defined(_MSC_VER) || defined(__clang__)
PMR_SIZE(Gfx::DrawCmd, 0x20);
PMR_SIZE(sbi::Shape::Draw, 0x10);
PMR_SIZE(sbi::Shape::Prim, 0x60);
PMR_OFFSET(sbi::Shape::Prim, m_cmd, 0x18);
PMR_OFFSET(sbi::Shape::Prim, m_vertexCount, 0x38);
PMR_OFFSET(sbi::Shape::Prim, m_draws, 0x5C);
PMR_SIZE(sbi::Shape::Lod, 8);
PMR_SIZE(sbi::Shape::Header, 0x40);
PMR_OFFSET(sbi::Shape::Header, m_bounds, 0x10);
PMR_FILE_SIZE(ShaderColorKey, 0xC);
PMR_FILE_SIZE(ShaderScrollKey, 0x10);
PMR_SIZE(ShaderAnim, 0x18);
PMR_SIZE(ShaderDef, 0x28);
PMR_SIZE(DataPackSound, 0x20);
PMR_SIZE(DataPackScript, 8);
PMR_SIZE(DataPackScriptTable, 8);
#endif

#include "pmr/PackRecords_Course.h"   // course / arena level records
#include "pmr/PackRecords_Script.h"   // interface / kart script records

#endif
