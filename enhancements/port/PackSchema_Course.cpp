// The course / arena level records of the pack schema: one line per member of each record in the decomp's
// include/pmr/PackRecords_Course.h, in member order, with the 32-bit file offset (the `// 0x..` of the definition).
// Same rules as PackSchema.cpp: compiled for a 32-bit target, every native offset and size must equal the file's
// (CheckPackRecordType).
#include "port/PackSchema_Course.h"
#include "port/PackSchema_Script.h"
#include "port/PackSchema_Thing.h"

#include <cstddef>
#include <cstring>
#include <unordered_set>

#include "pmr/DataPack.h"
#include "pmr/PackRecords.h"
#include "pmr/PackRecords_Course.h"
#include "pmr/PackRecords_Script.h"

// The tiles derive from WGX_TileBase (as on the PSP), so they are not standard-layout; offsetof is well defined for
// them with gcc / clang (no virtual bases).
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif

namespace pmr { namespace enh { namespace port {

namespace {

#define PMR_CS(T, m, off) \
    { #m, off, (uint32_t)sizeof(((T*)nullptr)->m), (uint32_t)offsetof(T, m), (uint32_t)sizeof(((T*)nullptr)->m), \
      FieldKind::Scalar, -1, -1, nullptr }
#define PMR_CP(T, m, off, kind, target, countOff) \
    { #m, off, 4u, (uint32_t)offsetof(T, m), (uint32_t)sizeof(((T*)nullptr)->m), FieldKind::kind, target, countOff, \
      nullptr }
#define PMR_CSEL(T, m, off, kind, select, countOff) \
    { #m, off, 4u, (uint32_t)offsetof(T, m), (uint32_t)sizeof(((T*)nullptr)->m), FieldKind::kind, -1, countOff, \
      select }
// A pointer-or-value member (PackField::valueElements on a Ptr): a word that is not relocated is a value.
#define PMR_CPV(T, m, off, target) \
    { #m, off, 4u, (uint32_t)offsetof(T, m), (uint32_t)sizeof(((T*)nullptr)->m), FieldKind::Ptr, target, -1, \
      nullptr, true }
#define PMR_CSELV(T, m, off, select) \
    { #m, off, 4u, (uint32_t)offsetof(T, m), (uint32_t)sizeof(((T*)nullptr)->m), FieldKind::Ptr, -1, -1, select, \
      true }
// The members every tile starts with (WGX_TileBase), for each tile record.
#define PMR_TILEBASE(T) \
    PMR_CS(T, m_id, 0x00), PMR_CS(T, m_type, 0x04), PMR_CS(T, m_6, 0x06), PMR_CP(T, m_thing, 0x08, Opaque, -1, -1), \
    PMR_CS(T, m_state, 0x0C), PMR_CS(T, m_saved, 0x10), PMR_CS(T, m_14, 0x14), PMR_CS(T, m_18, 0x18), \
    PMR_CP(T, m_radarBlip, 0x1C, Opaque, -1, -1)

uint32_t Rd32(const uint8_t* d, uint32_t size, uint32_t o) { return (uint64_t)o + 4 <= size ? content::Le32(d + o) : 0; }

// A tile list's records: the type from the list's m_type, if the list's stride is that record's size.
int SelectTileListData(const uint8_t* d, uint32_t size, uint32_t record, uint32_t)
{
    int t = TileRecordOfType(Rd32(d, size, record));
    return PackRecord(t).fileSize == Rd32(d, size, record + 4) ? t : -1;
}

// A pointer to some tile: its type from the tile's m_type.
int SelectTile(const uint8_t* d, uint32_t size, uint32_t, uint32_t target)
{
    if ((uint64_t)target + 0x20 > size)
        return -1;
    return TileRecordOfType(content::Le16(d + target + 4));
}

// ---- TAC parameters by kind (triggers_004526C0.cpp's TestConditions 0x004524A0 / MissionObjective_TestTriggers
// 0x00452CD0) --------------------------------------------------------------------------------------------------------

uint8_t Rd8(const uint8_t* d, uint32_t size, uint32_t o) { return o < size ? d[o] : 0xFF; }

// A trigger by the kind its TACScript_MO_Trigger gives (the record's m_params depends on it).
int SelectTriggerOfKind(const uint8_t* d, uint32_t size, uint32_t record, uint32_t)
{
    switch (Rd32(d, size, record)) {
    case 0x640: return kRec_TACScript_Trigger_640;
    case 0x644: return kRec_TACScript_Trigger_644;
    case 0x648: return kRec_TACScript_Trigger_648;
    case 0x650: return kRec_TACScript_Trigger_650;
    case 0x652: return kRec_TACScript_Trigger_652;
    case 0x654: return kRec_TACScript_Trigger_654;
    case 0x664: return kRec_TACScript_Trigger_664;
    case 0xB: case 0xC: return kRec_TACScript_Trigger_B;
    default: return kRec_TACScript_Trigger;
    }
}
// TACScript_Condition::m_params by m_kind.
int SelectConditionParams(const uint8_t* d, uint32_t size, uint32_t record, uint32_t)
{
    switch (Rd32(d, size, record)) {
    case 1: return kRec_TACScript_T_DamageTaken;
    case 2: return kRec_TACScript_T_SequenceEnd;
    case 3: return kRec_TACScript_T_Pair;
    case 4: return kRec_TACScript_T_TileWithinAngle;
    case 5: return kRec_TACScript_T_ValueCheck;
    case 6: return kRec_TACScript_T_VolumeTrigger;
    case 7: case 8: case 9: return kRec_TACScript_Condition_ARRAY;
    case 12: return kRec_TACScript_T_TilesRemaining;
    case 13: case 14: return kRec_TACScript_T_MissionObjectiveActiveCounter;
    default: return -1;
    }
}
// TACScript_T_ValueCheck's operands: left by m_lkind (+8), right by m_rkind (+0xA).
int SelectValueLeft(const uint8_t* d, uint32_t size, uint32_t record, uint32_t)
{
    switch (Rd8(d, size, record + 8)) {
    case 0: return kRec_TACScript_Variable;
    case 1: return kRec_TACScript_A_CodeVariable;
    default: return -1;
    }
}
int SelectValueRight(const uint8_t* d, uint32_t size, uint32_t record, uint32_t)
{
    switch (Rd8(d, size, record + 0xA)) {
    case 1: return kRec_TACScript_Variable;
    case 2: return kRec_TACScript_A_CodeVariable;
    default: return -1;
    }
}
// TACScript_Variable::m_params by m_type (+8): 3 (attribute mirror) a TACScript_A_CodeVariable (Variables_Update
// 0x00450500 reads its selection and hands it to QueryCodeVariable); 2 (timer) the pointer-free rate block.
int SelectVariableParams(const uint8_t* d, uint32_t size, uint32_t record, uint32_t)
{
    return Rd8(d, size, record + 8) == 3 ? kRec_TACScript_A_CodeVariable : -1;
}
int SelectPairDef(const uint8_t* d, uint32_t size, uint32_t record, uint32_t)
{
    return Rd8(d, size, record) == 0 ? kRec_TACScript_T_PairDef0 : kRec_TACScript_T_PairDef1;
}

// TACScript_Action::m_params by m_kind (ActivateAction 0x004389B0).
int SelectActionParams(const uint8_t* d, uint32_t size, uint32_t record, uint32_t)
{
    switch (Rd32(d, size, record + 4)) {
    case 1: return kRec_TACScript_A_ChangeControl;
    case 2: return kRec_TACScript_A_ChangeMode;
    case 5: return kRec_TACScript_A_GameControls;
    case 6: return kRec_TACScript_A_InterfaceControls;
    case 7: return kRec_TACScript_A_ModifyInventory;
    case 8: return kRec_TACScript_A_ModifyValue;
    case 0xE: return kRec_TACScript_A_Teleport;
    case 0x10: return kRec_TACScript_A_SetMissionObjectiveStatus;
    case 0x18: return kRec_TACScript_A_PlayEvent;
    default: return -1;
    }
}
// TACScript_A_GameControls::m_4 by m_0: type 1's block (GameControls 0x00436E30 reads it as S436E30_Sub); type 2
// uses m_1 only.
int SelectGameControlsData(const uint8_t* d, uint32_t size, uint32_t record, uint32_t)
{
    return Rd8(d, size, record) == 1 ? kRec_TACScript_A_GameControlsData : -1;
}
int SelectChangeControlData(const uint8_t* d, uint32_t size, uint32_t record, uint32_t)
{
    return Rd8(d, size, record + 4) == 1 ? -1 : kRec_TACScript_A_ChangeControlData;
}
int SelectChangeModeBlock(const uint8_t* d, uint32_t size, uint32_t record, uint32_t)
{
    switch (Rd32(d, size, record)) {
    case 1: return kRec_TACScript_ChangeMode_Camera;
    case 3: case 4: case 5: case 6: case 7: case 8: case 9: case 0xB: case 0xD: case 0xE:
    case 0x11: case 0x12: case 0x13: case 0x14: return kRec_TACScript_ChangeMode_Tiles;
    case 0x10: return kRec_TACScript_ChangeMode_Timer;
    default: return -1;
    }
}
int SelectModifyVar(const uint8_t* d, uint32_t size, uint32_t record, uint32_t)
{
    return Rd8(d, size, record + 8) == 2 ? kRec_TACScript_A_CodeVariable : kRec_TACScript_Variable;
}
int SelectModifySource(const uint8_t* d, uint32_t size, uint32_t record, uint32_t)
{
    switch (Rd8(d, size, record + 0xA)) {
    case 2: return kRec_TACScript_Variable;
    case 3: return kRec_TACScript_A_CodeVariable;
    default: return -1;     // 1: a {lo, hi} range (pointer-free)
    }
}

// A collision grid's cells: BSP trees in mode 1, polygon indices otherwise (CollisionGrid::m_mode).
int SelectCells(const uint8_t* d, uint32_t size, uint32_t record, uint32_t)
{
    return Rd32(d, size, record + 0x58) == 1 ? kRec_CollisionCell : kRec_CollisionCellMesh;
}

using namespace CollisionLib;

constexpr PackField kWorldData[] = {
    PMR_CP(WorldData, m_header, 0x00, Ptr, kRec_WorldGameHeader, -1),
    PMR_CP(WorldData, m_collisionGrid, 0x04, Ptr, kRec_CollisionGrid, -1),
    PMR_CP(WorldData, m_volumeGrid, 0x08, Ptr, kRec_VolumeGrid, -1),
    PMR_CP(WorldData, m_navHolder, 0x0C, Ptr, kRec_NavHolder, -1),
    PMR_CS(WorldData, m_numTileLists, 0x10),
    PMR_CP(WorldData, m_tileLists, 0x14, PtrArray, kRec_TileList, 0x10),
    PMR_CP(WorldData, m_tac, 0x18, Ptr, kRec_TACScript_Root, -1),
    PMR_CS(WorldData, m_numMaterials, 0x1C),
    PMR_CP(WorldData, m_materials, 0x20, PtrPtrArray, kRec_Script_SurfaceScript, 0x1C),
    // The tail LoadWorldProcess reads (0 in every PC pack): the names of two more packs and their flags.
    PMR_CS(WorldData, m_24, 0x24), PMR_CP(WorldData, m_30, 0x30, Blob, -1, -1), PMR_CS(WorldData, m_34, 0x34),
    PMR_CP(WorldData, m_38, 0x38, Blob, -1, -1), PMR_CS(WorldData, m_3c, 0x3C), PMR_CS(WorldData, m_40, 0x40),
    PMR_CS(WorldData, m_48, 0x48), PMR_CS(WorldData, m_49, 0x49), PMR_CS(WorldData, m_4a, 0x4A),
    PMR_CS(WorldData, m_4b, 0x4B), PMR_CS(WorldData, m_4c, 0x4C),
};
constexpr PackField kTileList[] = {
    PMR_CS(WGX_TileList, m_type, 0x00), PMR_CS(WGX_TileList, m_size, 0x04), PMR_CS(WGX_TileList, m_count, 0x08),
    { "m_data", 0x0C, 4u, (uint32_t)offsetof(WGX_TileList, m_data), (uint32_t)sizeof(void*), FieldKind::PtrArray, -1, 0x08,
      SelectTileListData, false, (int)offsetof(WGX_TileList, m_size) },   // m_size: the native element size
};
constexpr PackField kTileBase[] = {
    PMR_TILEBASE(WGX_TileBase),
};
constexpr PackField kTile_BW_Car[] = {
    PMR_TILEBASE(WGX_Tile_BW_Car),
    PMR_CS(WGX_Tile_BW_Car, m_pos, 0x20), PMR_CS(WGX_Tile_BW_Car, m_rot, 0x30), PMR_CP(WGX_Tile_BW_Car, m_script, 0x40, Opaque, -1, -1),
    PMR_CS(WGX_Tile_BW_Car, m_44, 0x44), PMR_CS(WGX_Tile_BW_Car, m_48, 0x48), PMR_CS(WGX_Tile_BW_Car, m_78, 0x78), PMR_CS(WGX_Tile_BW_Car, m_79, 0x79),
    PMR_CS(WGX_Tile_BW_Car, m_7a, 0x7A),
};
constexpr PackField kTileMovable[] = {
    PMR_TILEBASE(WGX_TileMovable),
    PMR_CS(WGX_TileMovable, m_pos, 0x20), PMR_CS(WGX_TileMovable, m_rot, 0x30),
    PMR_CP(WGX_TileMovable, m_script, 0x40, Ptr, kRec_Gfx_AnimationData, -1), PMR_CS(WGX_TileMovable, m_44, 0x44),
    PMR_CP(WGX_TileMovable, m_def, 0x48, Ptr, kRec_Script_Destructible, -1), PMR_CS(WGX_TileMovable, m_4c, 0x4C),
    PMR_CS(WGX_TileMovable, m_4d, 0x4D), PMR_CS(WGX_TileMovable, m_4e, 0x4E), PMR_CS(WGX_TileMovable, m_4f, 0x4F),
    PMR_CS(WGX_TileMovable, m_50, 0x50), PMR_CS(WGX_TileMovable, m_54, 0x54),
};
constexpr PackField kTileQuadrant[] = {
    PMR_TILEBASE(WGX_TileQuadrant),
    PMR_CS(WGX_TileQuadrant, m_20, 0x20), PMR_CS(WGX_TileQuadrant, m_24, 0x24), PMR_CS(WGX_TileQuadrant, m_28, 0x28),
    PMR_CP(WGX_TileQuadrant, m_2c, 0x2C, Opaque, -1, -1), PMR_CP(WGX_TileQuadrant, m_30, 0x30, Opaque, -1, -1),
    PMR_CS(WGX_TileQuadrant, m_34, 0x34),
    PMR_CP(WGX_TileQuadrant, m_bounds, 0x38, Blob, -1, -1), PMR_CS(WGX_TileQuadrant, m_boundsCount, 0x3C),
    PMR_CP(WGX_TileQuadrant, m_40, 0x40, Opaque, -1, -1), PMR_CP(WGX_TileQuadrant, m_def, 0x44, Opaque, -1, -1),
    PMR_CP(WGX_TileQuadrant, m_base, 0x48, Ptr, kRec_QuadrantData, 0x28),  // passes m_28 to the list's count
    PMR_CP(WGX_TileQuadrant, m_tiles, 0x4C, Ptr, kRec_QuadrantTiles, -1), PMR_CS(WGX_TileQuadrant, m_50, 0x50),
    PMR_CS(WGX_TileQuadrant, m_51, 0x51), PMR_CS(WGX_TileQuadrant, m_skip, 0x58), PMR_CS(WGX_TileQuadrant, m_size, 0x5C),
    PMR_CP(WGX_TileQuadrant, m_60, 0x60, Opaque, -1, -1), PMR_CP(WGX_TileQuadrant, m_gxTiles, 0x64, Blob, -1, -1),
    PMR_CS(WGX_TileQuadrant, m_numGxTiles, 0x68), PMR_CS(WGX_TileQuadrant, m_6c, 0x6C),
};
constexpr PackField kQuadrantData[] = {
    PMR_CSEL(WGX_QuadrantData, m_gx, 0x00, PtrPtrArray, SelectTile, kCountFromParent),
    PMR_CP(WGX_QuadrantData, m_4, 0x04, Opaque, -1, -1), PMR_CS(WGX_QuadrantData, m_8, 0x08),
    PMR_CS(WGX_QuadrantData, m_c, 0x0C),
};
constexpr PackField kQuadrantTiles[] = {
    PMR_CS(WGX_QuadrantTiles, m_0, 0x00), PMR_CS(WGX_QuadrantTiles, m_4, 0x04), PMR_CS(WGX_QuadrantTiles, m_count, 0x08),
    PMR_CSEL(WGX_QuadrantTiles, m_tiles, 0x0C, PtrPtrArray, SelectTile, 0x08),
};
constexpr PackField kTileSpeaker[] = {
    PMR_TILEBASE(WGX_TileSpeaker),
    PMR_CS(WGX_TileSpeaker, m_pos, 0x20), PMR_CP(WGX_TileSpeaker, m_script, 0x30, Ptr, kRec_Script_Sound_Sequence, -1),
    PMR_CS(WGX_TileSpeaker, m_34, 0x34),
};
constexpr PackField kTilePoint2Point[] = {
    PMR_TILEBASE(WGX_TilePoint2Point),
    // m_fx: the arrival effect (Kart_CheckTeleport.cpp / unit_00430000.cpp hand it Thing_EventSequence), m_68 the
    // interface Kart_Update.cpp creates (InterfaceManager_Process::CreateInterface); untyped, both stayed in the file layout.
    PMR_CS(WGX_TilePoint2Point, m_matrix, 0x20), PMR_CPV(WGX_TilePoint2Point, m_fx, 0x60, kRec_Script_EventSequence),
    PMR_CS(WGX_TilePoint2Point, m_64, 0x64), PMR_CPV(WGX_TilePoint2Point, m_68, 0x68, kRec_Script_Interface),
    PMR_CS(WGX_TilePoint2Point, m_6c, 0x6C), PMR_CS(WGX_TilePoint2Point, m_70, 0x70),
    PMR_CS(WGX_TilePoint2Point, m_radius, 0x74), PMR_CS(WGX_TilePoint2Point, m_count, 0x78),
    PMR_CS(WGX_TilePoint2Point, m_flags, 0x7C), PMR_CS(WGX_TilePoint2Point, m_7d, 0x7D),
    PMR_CP(WGX_TilePoint2Point, m_targets, 0x80, Blob, -1, -1), PMR_CS(WGX_TilePoint2Point, m_damage, 0x84),
    PMR_CS(WGX_TilePoint2Point, m_88, 0x88),
};
constexpr PackField kTileGX[] = {
    PMR_TILEBASE(WGX_TileGX),
    PMR_CS(WGX_TileGX, m_matrix, 0x20), PMR_CS(WGX_TileGX, m_60, 0x60),
    PMR_CP(WGX_TileGX, m_shape, 0x64, Ptr, kRec_ShapeHeader, -1), PMR_CS(WGX_TileGX, m_68, 0x68),
    PMR_CS(WGX_TileGX, m_6c, 0x6C),
};
// WGX_TileVolume::m_params by m_kind (Volumes_Process / Kart_UpdateMain: 8 kart zone, 9 glow; 1 / 2 / 7 pointer-free).
int SelectVolumeParams(const uint8_t* d, uint32_t size, uint32_t record, uint32_t)
{
    switch (Rd32(d, size, record + 0x24)) {
    case 8: return kRec_VolumeKartZone;
    case 9: return kRec_VGlowDef;
    default: return -1;
    }
}
constexpr PackField kVolumeKartZoneFx[] = {
    PMR_CS(WGX_VolumeKartZoneFx, m_0, 0x00), PMR_CS(WGX_VolumeKartZoneFx, m_4, 0x04), PMR_CS(WGX_VolumeKartZoneFx, m_6, 0x06),
    PMR_CS(WGX_VolumeKartZoneFx, m_8, 0x08), PMR_CS(WGX_VolumeKartZoneFx, m_c, 0x0C),
    PMR_CP(WGX_VolumeKartZoneFx, m_10, 0x10, Ptr, kRec_Script_EventSequence, -1),
    PMR_CP(WGX_VolumeKartZoneFx, m_14, 0x14, Ptr, kRec_Script_EventSequence, -1),
};
constexpr PackField kVolumeKartZone[] = {
    PMR_CS(WGX_VolumeKartZone, m_0, 0x00), PMR_CP(WGX_VolumeKartZone, m_boost, 0x04, Blob, -1, -1),
    PMR_CP(WGX_VolumeKartZone, m_fx, 0x08, Ptr, kRec_VolumeKartZoneFx, -1), PMR_CS(WGX_VolumeKartZone, m_c, 0x0C),
};
constexpr PackField kVGlowParams[] = {
    PMR_CS(VGlowParams, m_spriteCount, 0x00), PMR_CP(VGlowParams, m_sprites, 0x04, Blob, -1, -1),
    PMR_CP(VGlowParams, m_color, 0x08, Blob, -1, -1), PMR_CS(VGlowParams, m_sizeMin, 0x0C),
    PMR_CS(VGlowParams, m_sizeMax, 0x10), PMR_CS(VGlowParams, m_r0, 0x14), PMR_CS(VGlowParams, m_r1, 0x18),
    PMR_CP(VGlowParams, m_tint, 0x1C, Blob, -1, -1),
};
constexpr PackField kVGlowDef[] = {
    PMR_CS(VGlowDef, m_count, 0x00), PMR_CP(VGlowDef, m_params, 0x04, PtrArray, kRec_VGlowParams, 0x00),
};
constexpr PackField kTileVolume[] = {
    PMR_TILEBASE(WGX_TileVolume),
    PMR_CS(WGX_TileVolume, m_shape, 0x20), PMR_CS(WGX_TileVolume, m_kind, 0x24), PMR_CS(WGX_TileVolume, m_28, 0x28),
    PMR_CS(WGX_TileVolume, m_center, 0x30), PMR_CS(WGX_TileVolume, m_near, 0x40), PMR_CS(WGX_TileVolume, m_range, 0x44),
    PMR_CP(WGX_TileVolume, m_box, 0x48, Blob, -1, -1), PMR_CSEL(WGX_TileVolume, m_params, 0x4C, Ptr, SelectVolumeParams, -1),
};
constexpr PackField kTileCritter[] = {
    PMR_TILEBASE(WGX_TileCritter),
    PMR_CS(WGX_TileCritter, m_pos, 0x20), PMR_CS(WGX_TileCritter, m_30, 0x30), PMR_CS(WGX_TileCritter, m_34, 0x34),
    PMR_CS(WGX_TileCritter, m_38, 0x38), PMR_CS(WGX_TileCritter, m_3c, 0x3C),
    PMR_CP(WGX_TileCritter, m_script, 0x40, Ptr, kRec_Script_Critter, -1), PMR_CS(WGX_TileCritter, m_44, 0x44),
    PMR_CS(WGX_TileCritter, m_5c, 0x5C), PMR_CS(WGX_TileCritter, m_5d, 0x5D),
};
constexpr PackField kTilePlayer[] = {
    PMR_TILEBASE(WGX_TilePlayer),
    PMR_CS(WGX_TilePlayer, m_pos, 0x20), PMR_CS(WGX_TilePlayer, m_rot, 0x30), PMR_CS(WGX_TilePlayer, m_40, 0x40),
    PMR_CP(WGX_TilePlayer, m_car, 0x44, Ptr, kRec_Tile_BW_Car, -1), PMR_CS(WGX_TilePlayer, m_48, 0x48),
};
constexpr PackField kTileDestructible[] = {
    PMR_TILEBASE(WGX_TileDestructible),
    PMR_CS(WGX_TileDestructible, m_pos, 0x20), PMR_CS(WGX_TileDestructible, m_rot, 0x30),
    PMR_CP(WGX_TileDestructible, m_def, 0x40, Ptr, kRec_Script_Destructible, -1), PMR_CS(WGX_TileDestructible, m_44, 0x44),
    PMR_CS(WGX_TileDestructible, m_48, 0x48), PMR_CS(WGX_TileDestructible, m_49, 0x49),
    PMR_CS(WGX_TileDestructible, m_4a, 0x4A), PMR_CS(WGX_TileDestructible, m_4b, 0x4B),
    PMR_CS(WGX_TileDestructible, m_4c, 0x4C), PMR_CS(WGX_TileDestructible, m_4d, 0x4D),
    PMR_CS(WGX_TileDestructible, m_50, 0x50), PMR_CS(WGX_TileDestructible, m_54, 0x54),
};
constexpr PackField kTileEmitter[] = {
    PMR_TILEBASE(WGX_TileEmitter),
    PMR_CS(WGX_TileEmitter, m_pos, 0x20), PMR_CS(WGX_TileEmitter, m_30, 0x30),
    PMR_CP(WGX_TileEmitter, m_script, 0x40, Ptr, kRec_Script_Emitter, -1), PMR_CP(WGX_TileEmitter, m_44, 0x44, Opaque, -1, -1),
    PMR_CS(WGX_TileEmitter, m_48, 0x48), PMR_CS(WGX_TileEmitter, m_4c, 0x4C), PMR_CS(WGX_TileEmitter, m_4d, 0x4D),
    PMR_CS(WGX_TileEmitter, m_4e, 0x4E),
};
constexpr PackField kTileItem[] = {
    PMR_TILEBASE(WGX_TileItem),
    PMR_CS(WGX_TileItem, m_pos, 0x20), PMR_CS(WGX_TileItem, m_30, 0x30), PMR_CS(WGX_TileItem, m_timer, 0x34),
    PMR_CP(WGX_TileItem, m_def, 0x38, Ptr, kRec_Script_Item, -1), PMR_CS(WGX_TileItem, m_3c, 0x3C), PMR_CS(WGX_TileItem, m_40, 0x40),
    PMR_CS(WGX_TileItem, m_48, 0x48), PMR_CS(WGX_TileItem, m_49, 0x49), PMR_CS(WGX_TileItem, m_4a, 0x4A),
    PMR_CS(WGX_TileItem, m_4c, 0x4C), PMR_CS(WGX_TileItem, m_4d, 0x4D),
};
constexpr PackField kCollisionGrid[] = {
    PMR_CS(CollisionGrid, m_min, 0x00), PMR_CS(CollisionGrid, m_max, 0x10),
    PMR_CSEL(CollisionGrid, m_cells, 0x20, PtrArray, SelectCells, 0x44), PMR_CS(CollisionGrid, m_24, 0x24),
    PMR_CS(CollisionGrid, m_cellSize, 0x28), PMR_CS(CollisionGrid, m_nx, 0x34), PMR_CS(CollisionGrid, m_ny, 0x38),
    PMR_CS(CollisionGrid, m_nz, 0x3C), PMR_CP(CollisionGrid, m_cellIndex, 0x40, Blob, -1, -1),
    PMR_CS(CollisionGrid, m_cellCount, 0x44), PMR_CS(CollisionGrid, m_polyCount, 0x48),
    PMR_CP(CollisionGrid, m_polys, 0x4C, PtrArray, kRec_CDPoly, 0x48), PMR_CS(CollisionGrid, m_primCount, 0x50),
    PMR_CP(CollisionGrid, m_prims, 0x54, Blob, -1, -1), PMR_CS(CollisionGrid, m_mode, 0x58),
    PMR_CS(CollisionGrid, m_5c, 0x5C),
};
constexpr PackField kCollisionCell[] = {
    PMR_CS(CollisionCell, m_min, 0x00), PMR_CS(CollisionCell, m_max, 0x10), PMR_CS(CollisionCell, m_primCount, 0x20),
    PMR_CP(CollisionCell, m_prims, 0x24, Blob, -1, -1),
    PMR_CP(CollisionCell, m_bsps, 0x28, PtrArray, kRec_BSPCollision, 0x2C), PMR_CS(CollisionCell, m_count, 0x2C),
};
constexpr PackField kCollisionCellMesh[] = {
    PMR_CS(CollisionCell, m_min, 0x00), PMR_CS(CollisionCell, m_max, 0x10), PMR_CS(CollisionCell, m_primCount, 0x20),
    PMR_CP(CollisionCell, m_prims, 0x24, Blob, -1, -1),
    PMR_CP(CollisionCell, m_polys, 0x28, Blob, -1, -1), PMR_CS(CollisionCell, m_count, 0x2C),
};
constexpr PackField kBSPCollision[] = {
    PMR_CP(BSPCollision, m_nodes, 0x00, Blob, -1, -1), PMR_CS(BSPCollision, m_count, 0x04),
    PMR_CS(BSPCollision, m_id, 0x08),
};
constexpr PackField kCDPoly[] = {
    PMR_CS(CDPoly, m_plane, 0x00), PMR_CP(CDPoly, m_verts, 0x10, Blob, -1, -1), PMR_CS(CDPoly, m_count, 0x14),
    PMR_CS(CDPoly, m_stamp, 0x18), PMR_CS(CDPoly, m_1a, 0x1A), PMR_CS(CDPoly, m_material, 0x1C),
};
constexpr PackField kNavHolder[] = {
    PMR_CP(NavHolder, m_points, 0x00, PtrArray, kRec_NavPoint, 0x04), PMR_CS(NavHolder, m_count, 0x04),
    PMR_CS(NavHolder, m_firstWayPoint, 0x08), PMR_CS(NavHolder, m_c, 0x0C),
};
constexpr PackField kNavPoint[] = {
    PMR_CS(NavPoint, m_tile, 0x00), PMR_CS(NavPoint, m_4, 0x04), PMR_CS(NavPoint, m_pos, 0x20),
    PMR_CS(NavPoint, m_outCount, 0x30), PMR_CP(NavPoint, m_outDist, 0x34, Blob, -1, -1),
    PMR_CP(NavPoint, m_out, 0x38, Blob, -1, -1), PMR_CS(NavPoint, m_childCount, 0x3C),
    PMR_CP(NavPoint, m_children, 0x40, Blob, -1, -1), PMR_CS(NavPoint, m_radius, 0x44), PMR_CS(NavPoint, m_kind, 0x48),
    PMR_CS(NavPoint, m_4a, 0x4A), PMR_CS(NavPoint, m_flags, 0x58), PMR_CS(NavPoint, m_5c, 0x5C),
    PMR_CP(NavPoint, m_next, 0x60, Opaque, -1, -1), PMR_CS(NavPoint, m_64, 0x64), PMR_CS(NavPoint, m_dist, 0x70),
    PMR_CS(NavPoint, m_74, 0x74), PMR_CS(NavPoint, m_depth, 0x78), PMR_CS(NavPoint, m_7a, 0x7A),
};
constexpr PackField kVolumeGrid[] = {
    PMR_CS(VolumeGrid, m_origin, 0x00), PMR_CS(VolumeGrid, m_c, 0x0C),
    PMR_CP(VolumeGrid, m_groups, 0x10, PtrArray, kRec_VolumeGroup, 0x1C), PMR_CP(VolumeGrid, m_cells, 0x14, Blob, -1, -1),
    PMR_CS(VolumeGrid, m_cellCount, 0x18), PMR_CS(VolumeGrid, m_groupCount, 0x1C), PMR_CS(VolumeGrid, m_cellSize, 0x20),
    PMR_CS(VolumeGrid, m_nx, 0x2C), PMR_CS(VolumeGrid, m_ny, 0x30), PMR_CS(VolumeGrid, m_nz, 0x34),
    PMR_CS(VolumeGrid, m_38, 0x38),
};
#define PMR_VLIST(i) \
    PMR_CS(VolumeGroup, m_kinds[i].m_count, 8 * i), \
    PMR_CP(VolumeGroup, m_kinds[i].m_volumes, 8 * i + 4, PtrPtrArray, kRec_TileVolume, 8 * i)
constexpr PackField kVolumeGroup[] = {
    PMR_VLIST(0), PMR_VLIST(1), PMR_VLIST(2), PMR_VLIST(3), PMR_VLIST(4),
    PMR_VLIST(5), PMR_VLIST(6), PMR_VLIST(7), PMR_VLIST(8), PMR_VLIST(9),
};
constexpr PackField kVolumeList[] = {
    PMR_CS(VolumeList, m_count, 0x00), PMR_CP(VolumeList, m_volumes, 0x04, PtrPtrArray, kRec_TileVolume, 0x00),
};
constexpr PackField kWorldGameHeader[] = {
    PMR_CS(WorldGameHeader, m_0, 0x00), PMR_CP(WorldGameHeader, m_4, 0x04, Opaque, -1, -1),
    PMR_CS(WorldGameHeader, m_8, 0x08), PMR_CP(WorldGameHeader, m_c, 0x0C, Opaque, -1, -1),
    PMR_CS(WorldGameHeader, m_textures, 0x10), PMR_CS(WorldGameHeader, m_1c, 0x1C), PMR_CS(WorldGameHeader, m_20, 0x20),
    PMR_CP(WorldGameHeader, m_24, 0x24, Opaque, -1, -1), PMR_CS(WorldGameHeader, m_28, 0x28),
    PMR_CS(WorldGameHeader, m_2c, 0x2C),
    PMR_CP(WorldGameHeader, m_30[0], 0x30, Ptr, kRec_WorldGameFog, -1), PMR_CP(WorldGameHeader, m_30[1], 0x34, Opaque, -1, -1),
    PMR_CP(WorldGameHeader, m_30[2], 0x38, Opaque, -1, -1), PMR_CP(WorldGameHeader, m_30[3], 0x3C, Opaque, -1, -1),
    PMR_CP(WorldGameHeader, m_30[4], 0x40, Opaque, -1, -1), PMR_CP(WorldGameHeader, m_30[5], 0x44, Opaque, -1, -1),
    PMR_CP(WorldGameHeader, m_30[6], 0x48, Opaque, -1, -1), PMR_CP(WorldGameHeader, m_30[7], 0x4C, Opaque, -1, -1),
    PMR_CS(WorldGameHeader, m_50, 0x50), PMR_CS(WorldGameHeader, m_muteSound, 0x51),
    PMR_CS(WorldGameHeader, m_reverbDelay, 0x52), PMR_CS(WorldGameHeader, m_54, 0x54),
    PMR_CP(WorldGameHeader, m_58, 0x58, Opaque, -1, -1), PMR_CS(WorldGameHeader, m_5c, 0x5C),
    PMR_CS(WorldGameHeader, m_reverbFeedback, 0x68), PMR_CS(WorldGameHeader, m_musicVolume, 0x6C),
    PMR_CS(WorldGameHeader, m_musicPitch, 0x70), PMR_CS(WorldGameHeader, m_musicBPM, 0x74),
    PMR_CS(WorldGameHeader, m_reverbVolume, 0x78), PMR_CS(WorldGameHeader, m_reverbState, 0x7C),
    PMR_CS(WorldGameHeader, m_7d, 0x7D), PMR_CS(WorldGameHeader, m_80, 0x80), PMR_CS(WorldGameHeader, m_texture88, 0x88),
    PMR_CS(WorldGameHeader, m_8c, 0x8C), PMR_CS(WorldGameHeader, m_cameraPoints.m_count, 0xAC),
    PMR_CP(WorldGameHeader, m_cameraPoints.m_points, 0xB0, Blob, -1, -1),
    PMR_CS(WorldGameHeader, m_cameraPoints2.m_count, 0xB4),
    PMR_CP(WorldGameHeader, m_cameraPoints2.m_points, 0xB8, Blob, -1, -1), PMR_CS(WorldGameHeader, m_bc, 0xBC),
    PMR_CP(WorldGameHeader, m_rules, 0xC0, Ptr, kRec_WorldGameRules, -1),
    PMR_CP(WorldGameHeader, m_pacing, 0xC4, Ptr, kRec_WorldPacingProfiles, -1), PMR_CS(WorldGameHeader, m_c8, 0xC8),
};
constexpr PackField kWorldPacingProfile[] = {
    PMR_CS(WorldPacingProfile, m_aheadCount, 0x00), PMR_CP(WorldPacingProfile, m_ahead, 0x04, Blob, -1, -1),
    PMR_CS(WorldPacingProfile, m_behindCount, 0x08), PMR_CP(WorldPacingProfile, m_behind, 0x0C, Blob, -1, -1),
    PMR_CS(WorldPacingProfile, m_lapTime, 0x10),
};
constexpr PackField kWorldGameFog[] = {
    PMR_CP(WorldGameFog, m_color, 0x00, Blob, -1, -1), PMR_CS(WorldGameFog, m_start, 0x04), PMR_CS(WorldGameFog, m_end, 0x08),
};
constexpr PackField kWorldGameRules[] = {
    PMR_CP(WorldGameRules, m_0, 0x00, Ptr, kRec_Script_Interface, -1),
    PMR_CP(WorldGameRules, m_4, 0x04, Ptr, kRec_Script_Interface, -1),
    PMR_CS(WorldGameRules, m_8, 0x08), PMR_CP(WorldGameRules, m_kartName, 0x0C, Blob, -1, -1),
    PMR_CP(WorldGameRules, m_itemName, 0x10, Blob, -1, -1), PMR_CS(WorldGameRules, m_texture, 0x14),
    PMR_CP(WorldGameRules, m_pacMachine, 0x18, Ptr, kRec_ThingScriptRef, -1),
    PMR_CP(WorldGameRules, m_ghost, 0x1C, Ptr, kRec_ThingScriptRef, -1),
    PMR_CP(WorldGameRules, m_eyes, 0x20, Ptr, kRec_ThingScriptRef, -1), PMR_CS(WorldGameRules, m_entryCount, 0x24),
    PMR_CP(WorldGameRules, m_entries, 0x28, PtrArray, kRec_WorldGameRulesEntry, 0x24), PMR_CS(WorldGameRules, m_2c, 0x2C),
};
constexpr PackField kWorldGameRulesEntry[] = {
    PMR_CP(WorldGameRulesEntry, m_data, 0x00, Opaque, -1, -1), PMR_CS(WorldGameRulesEntry, m_kind, 0x04),
};
constexpr PackField kWorldPacingProfiles[] = {
    PMR_CS(WorldPacingProfiles, m_0, 0x00),
    PMR_CP(WorldPacingProfiles, m_profiles[0], 0x04, Ptr, kRec_WorldPacingProfile, -1),
    PMR_CP(WorldPacingProfiles, m_profiles[1], 0x08, Ptr, kRec_WorldPacingProfile, -1),
    PMR_CP(WorldPacingProfiles, m_profiles[2], 0x0C, Ptr, kRec_WorldPacingProfile, -1),
    PMR_CP(WorldPacingProfiles, m_profiles[3], 0x10, Ptr, kRec_WorldPacingProfile, -1),
};
constexpr PackField kTACVariable[] = {
    PMR_CS(TACScript_Variable, m_id, 0x00), PMR_CP(TACScript_Variable, m_name, 0x04, Blob, -1, -1),
    PMR_CS(TACScript_Variable, m_type, 0x08), PMR_CS(TACScript_Variable, m_wrap, 0x09), PMR_CS(TACScript_Variable, m_a, 0x0A),
    PMR_CS(TACScript_Variable, m_b, 0x0B), PMR_CSEL(TACScript_Variable, m_params, 0x0C, Ptr, SelectVariableParams, -1),
    PMR_CS(TACScript_Variable, m_init, 0x10), PMR_CS(TACScript_Variable, m_rand, 0x14), PMR_CS(TACScript_Variable, m_min, 0x18),
    PMR_CS(TACScript_Variable, m_max, 0x1C), PMR_CS(TACScript_Variable, m_value, 0x20),
    // Triggers_Process::SaveProcess / RestoreProcess's copies (unit_00450000.cpp's C4515F0_Item; zero in the packs)
    PMR_CS(TACScript_Variable, m_saved, 0x24), PMR_CS(TACScript_Variable, m_savedA, 0x28), PMR_CS(TACScript_Variable, m_29, 0x29),
};
constexpr PackField kTACAction[] = {
    PMR_CP(TACScript_Action, m_name, 0x00, Blob, -1, -1), PMR_CS(TACScript_Action, m_kind, 0x04),
    PMR_CP(TACScript_Action, m_comment, 0x08, Blob, -1, -1),
    PMR_CSEL(TACScript_Action, m_params, 0x0C, Ptr, SelectActionParams, -1),
    PMR_CS(TACScript_Action, m_runs, 0x10), PMR_CS(TACScript_Action, m_runsInit, 0x14),
};
constexpr PackField kTACCondition[] = {
    PMR_CS(TACScript_Condition, m_kind, 0x00), PMR_CP(TACScript_Condition, m_name, 0x04, Blob, -1, -1),
    PMR_CSEL(TACScript_Condition, m_params, 0x08, Ptr, SelectConditionParams, -1),
};
constexpr PackField kTACTrigger[] = {
    PMR_CS(TACScript_Trigger, m_state, 0x00), PMR_CS(TACScript_Trigger, m_4, 0x04),
    PMR_CP(TACScript_Trigger, m_name, 0x08, Blob, -1, -1), PMR_CP(TACScript_Trigger, m_params, 0x0C, Opaque, -1, -1),
    PMR_CS(TACScript_Trigger, m_conditionCount, 0x10),
    PMR_CP(TACScript_Trigger, m_conditions, 0x14, PtrArray, kRec_TACScript_Condition, 0x10),
    PMR_CS(TACScript_Trigger, m_actionCount, 0x18),
    PMR_CP(TACScript_Trigger, m_actions, 0x1C, PtrArray, kRec_TACScript_Action, 0x18),
};
// TAC parameters.
constexpr PackField kTACSelectTile[] = {
    PMR_CSELV(TACScript_A_SelectTile, m_tile, 0x00, SelectTile), PMR_CS(TACScript_A_SelectTile, m_type, 0x04),
    PMR_CS(TACScript_A_SelectTile, m_mode, 0x08), PMR_CS(TACScript_A_SelectTile, m_9, 0x09),
};
constexpr PackField kTACCodeOperands[] = {
    PMR_CS(TACScript_CodeOperands, m_src, 0x00), PMR_CS(TACScript_CodeOperands, m_2, 0x02),
    PMR_CS(TACScript_CodeOperands, m_v0, 0x04), PMR_CP(TACScript_CodeOperands, m_g0, 0x08, Ptr, kRec_TACScript_Variable, -1),
    PMR_CS(TACScript_CodeOperands, m_v1, 0x0C), PMR_CP(TACScript_CodeOperands, m_g1, 0x10, Ptr, kRec_TACScript_Variable, -1),
};
constexpr PackField kTACCodeVariable[] = {
    PMR_CS(TACScript_A_CodeVariable, m_0, 0x00),
    PMR_CP(TACScript_A_CodeVariable, m_select, 0x04, Ptr, kRec_TACScript_A_SelectTile, -1),
    PMR_CS(TACScript_A_CodeVariable, m_code, 0x08),
    PMR_CP(TACScript_A_CodeVariable, m_operands, 0x0C, Ptr, kRec_TACScript_CodeOperands, -1),
};
constexpr PackField kTACValueCheck[] = {
    PMR_CSEL(TACScript_T_ValueCheck, m_left, 0x00, Ptr, SelectValueLeft, -1),
    PMR_CSELV(TACScript_T_ValueCheck, m_right, 0x04, SelectValueRight),
    PMR_CS(TACScript_T_ValueCheck, m_lkind, 0x08), PMR_CS(TACScript_T_ValueCheck, m_op, 0x09),
    PMR_CS(TACScript_T_ValueCheck, m_rkind, 0x0A), PMR_CS(TACScript_T_ValueCheck, m_b, 0x0B),
};
constexpr PackField kTACVolumeTrigger[] = {
    PMR_CP(TACScript_T_VolumeTrigger, m_select, 0x00, Ptr, kRec_TACScript_A_SelectTile, -1),
    PMR_CS(TACScript_T_VolumeTrigger, m_mode, 0x04), PMR_CS(TACScript_T_VolumeTrigger, m_5, 0x05),
    PMR_CP(TACScript_T_VolumeTrigger, m_volume, 0x08, Ptr, kRec_TileVolume, -1),
};
constexpr PackField kTACDamageTaken[] = {
    PMR_CS(TACScript_T_DamageTaken, m_value, 0x00),
    PMR_CP(TACScript_T_DamageTaken, m_select, 0x04, Ptr, kRec_TACScript_A_SelectTile, -1),
    PMR_CS(TACScript_T_DamageTaken, m_kind, 0x08), PMR_CS(TACScript_T_DamageTaken, m_9, 0x09),
};
constexpr PackField kTACTilesRemaining[] = {
    PMR_CP(TACScript_T_TilesRemaining, m_select, 0x00, Ptr, kRec_TACScript_A_SelectTile, -1),
    PMR_CS(TACScript_T_TilesRemaining, m_4, 0x04), PMR_CS(TACScript_T_TilesRemaining, m_filter, 0x05),
    PMR_CS(TACScript_T_TilesRemaining, m_op, 0x06), PMR_CS(TACScript_T_TilesRemaining, m_kind, 0x07),
    PMR_CS(TACScript_T_TilesRemaining, m_value, 0x08),
    PMR_CP(TACScript_T_TilesRemaining, m_source, 0x0C, Ptr, kRec_TACScript_Variable, -1),
};
constexpr PackField kTACActiveCounter[] = {
    PMR_CS(TACScript_T_MissionObjectiveActiveCounter, m_op, 0x00),
    PMR_CS(TACScript_T_MissionObjectiveActiveCounter, m_kind, 0x01),
    PMR_CS(TACScript_T_MissionObjectiveActiveCounter, m_2, 0x02),
    PMR_CS(TACScript_T_MissionObjectiveActiveCounter, m_value, 0x04),
    PMR_CP(TACScript_T_MissionObjectiveActiveCounter, m_source, 0x08, Ptr, kRec_TACScript_Variable, -1),
    PMR_CP(TACScript_T_MissionObjectiveActiveCounter, m_default, 0x0C, Ptr, kRec_TACScript_MissionObjective, -1),   // (TestMOActiveCounter reads its activation count)
};
constexpr PackField kTACTileWithinAngle[] = {
    PMR_CP(TACScript_T_TileWithinAngle, m_select, 0x00, Ptr, kRec_TACScript_A_SelectTile, -1),
    PMR_CP(TACScript_T_TileWithinAngle, m_select2, 0x04, Ptr, kRec_TACScript_A_SelectTile, -1),
    PMR_CS(TACScript_T_TileWithinAngle, m_los, 0x08), PMR_CS(TACScript_T_TileWithinAngle, m_cone, 0x09),
    PMR_CS(TACScript_T_TileWithinAngle, m_a, 0x0A), PMR_CS(TACScript_T_TileWithinAngle, m_min, 0x0C),
    PMR_CS(TACScript_T_TileWithinAngle, m_max, 0x10), PMR_CS(TACScript_T_TileWithinAngle, m_angle, 0x14),
    PMR_CS(TACScript_T_TileWithinAngle, m_tol, 0x18),
};
constexpr PackField kTACSequenceEnd[] = {
    PMR_CS(TACScript_T_SequenceEnd, m_type, 0x00), PMR_CS(TACScript_T_SequenceEnd, m_1, 0x01),
    PMR_CP(TACScript_T_SequenceEnd, m_interface, 0x04, Ptr, kRec_Script_Interface, -1),
    PMR_CSEL(TACScript_T_SequenceEnd, m_tile, 0x08, Ptr, SelectTile, -1),
};
constexpr PackField kTACPairDef0[] = {
    PMR_CP(TACScript_T_PairDef0, m_select, 0x00, Ptr, kRec_TACScript_A_SelectTile, -1),
    PMR_CP(TACScript_T_PairDef0, m_select2, 0x04, Ptr, kRec_TACScript_A_SelectTile, -1),
    PMR_CS(TACScript_T_PairDef0, m_mode, 0x08), PMR_CS(TACScript_T_PairDef0, m_9, 0x09),
};
constexpr PackField kTACPairDef1[] = {
    PMR_CP(TACScript_T_PairDef1, m_select, 0x00, Ptr, kRec_TACScript_A_SelectTile, -1),
    PMR_CS(TACScript_T_PairDef1, m_4, 0x04), PMR_CS(TACScript_T_PairDef1, m_mode, 0x05),
    PMR_CS(TACScript_T_PairDef1, m_6, 0x06),
};
constexpr PackField kTACPair[] = {
    PMR_CS(TACScript_T_Pair, m_kind, 0x00), PMR_CS(TACScript_T_Pair, m_1, 0x01),
    PMR_CSEL(TACScript_T_Pair, m_def, 0x04, Ptr, SelectPairDef, -1),
};
constexpr PackField kTACConditionArray[] = {
    PMR_CS(TACScript_Condition_ARRAY, m_count, 0x00),
    PMR_CP(TACScript_Condition_ARRAY, m_conditions, 0x04, PtrArray, kRec_TACScript_Condition, 0x00),
};
constexpr PackField kTACChangeControlData[] = {
    PMR_CP(TACScript_A_ChangeControlData, m_select, 0x00, Ptr, kRec_TACScript_A_SelectTile, -1),
    PMR_CS(TACScript_A_ChangeControlData, m_pause, 0x04), PMR_CS(TACScript_A_ChangeControlData, m_5, 0x05),
    PMR_CS(TACScript_A_ChangeControlData, m_freeze, 0x06), PMR_CS(TACScript_A_ChangeControlData, m_7, 0x07),
};
constexpr PackField kTACChangeControl[] = {
    PMR_CSEL(TACScript_A_ChangeControl, m_data, 0x00, Ptr, SelectChangeControlData, -1),
    PMR_CS(TACScript_A_ChangeControl, m_type, 0x04), PMR_CS(TACScript_A_ChangeControl, m_5, 0x05),
};
constexpr PackField kTACChangeMode[] = {
    PMR_CS(TACScript_A_ChangeMode, m_opcode, 0x00),
    PMR_CSEL(TACScript_A_ChangeMode, m_block, 0x04, Ptr, SelectChangeModeBlock, -1),
};
constexpr PackField kTACCameraTarget[] = {
    PMR_CSELV(TACScript_CameraTarget, m_tile, 0x00, SelectTile), PMR_CS(TACScript_CameraTarget, m_type, 0x04),
    PMR_CS(TACScript_CameraTarget, m_mode, 0x08), PMR_CS(TACScript_CameraTarget, m_9, 0x09),
    PMR_CS(TACScript_CameraTarget, m_c, 0x0C),
};
constexpr PackField kTACChangeModeCamera[] = {
    PMR_CS(TACScript_ChangeMode_Camera, m_0, 0x00), PMR_CS(TACScript_ChangeMode_Camera, m_4, 0x04),
    PMR_CS(TACScript_ChangeMode_Camera, m_8, 0x08), PMR_CP(TACScript_ChangeMode_Camera, m_c, 0x0C, Blob, -1, -1),
    PMR_CP(TACScript_ChangeMode_Camera, m_from, 0x10, Ptr, kRec_TACScript_CameraTarget, -1),
    PMR_CP(TACScript_ChangeMode_Camera, m_to, 0x14, Ptr, kRec_TACScript_CameraTarget, -1),
    PMR_CS(TACScript_ChangeMode_Camera, m_blendMs, 0x18), PMR_CS(TACScript_ChangeMode_Camera, m_slowMotion, 0x1C),
};
constexpr PackField kTACChangeModeTiles[] = {
    PMR_CS(TACScript_ChangeMode_Tiles, m_0, 0x00), PMR_CS(TACScript_ChangeMode_Tiles, m_4, 0x04),
    PMR_CS(TACScript_ChangeMode_Tiles, m_8, 0x08), PMR_CS(TACScript_ChangeMode_Tiles, m_c, 0x0C),
    PMR_CP(TACScript_ChangeMode_Tiles, m_select, 0x10, Ptr, kRec_TACScript_A_SelectTile, -1),
    PMR_CS(TACScript_ChangeMode_Tiles, m_14, 0x14), PMR_CS(TACScript_ChangeMode_Tiles, m_15, 0x15),
};
constexpr PackField kTACChangeModeTimer[] = {
    PMR_CS(TACScript_ChangeMode_Timer, m_0, 0x00), PMR_CS(TACScript_ChangeMode_Timer, m_16, 0x16),
    PMR_CS(TACScript_ChangeMode_Timer, m_17, 0x17),
    PMR_CP(TACScript_ChangeMode_Timer, m_timer, 0x18, Ptr, kRec_TACScript_Variable, -1),
};
constexpr PackField kTACGameControls[] = {
    PMR_CS(TACScript_A_GameControls, m_0, 0x00), PMR_CS(TACScript_A_GameControls, m_1, 0x01),
    PMR_CS(TACScript_A_GameControls, m_2, 0x02), PMR_CSEL(TACScript_A_GameControls, m_4, 0x04, Ptr, SelectGameControlsData, -1),
};
constexpr PackField kTACGameControlsData[] = {
    PMR_CS(TACScript_A_GameControlsData, m_0, 0x00), PMR_CS(TACScript_A_GameControlsData, m_1, 0x01),
    PMR_CS(TACScript_A_GameControlsData, m_4, 0x04), PMR_CP(TACScript_A_GameControlsData, m_8, 0x08, Blob, -1, -1),
};
constexpr PackField kTACInterfaceControlsData[] = {
    PMR_CPV(TACScript_A_InterfaceControlsData, m_0, 0x00, kRec_Script_Interface),
    PMR_CPV(TACScript_A_InterfaceControlsData, m_4, 0x04, kRec_Script_Interface),
    PMR_CPV(TACScript_A_InterfaceControlsData, m_8, 0x08, kRec_Script_Ele_InterfaceData),   // type 1's TACScript_InterfaceData (InterfacePlay's ops)
    PMR_CS(TACScript_A_InterfaceControlsData, m_c, 0x0C),
};
constexpr PackField kTACInterfaceControls[] = {
    PMR_CP(TACScript_A_InterfaceControls, m_data, 0x00, Ptr, kRec_TACScript_A_InterfaceControlsData, -1),
    PMR_CS(TACScript_A_InterfaceControls, m_type, 0x04), PMR_CS(TACScript_A_InterfaceControls, m_5, 0x05),
};
constexpr PackField kTACModifyInventory[] = {
    PMR_CP(TACScript_A_ModifyInventory, m_select, 0x00, Ptr, kRec_TACScript_A_SelectTile, -1),
    PMR_CP(TACScript_A_ModifyInventory, m_item, 0x04, Ptr, kRec_Script_Item, -1),
    PMR_CS(TACScript_A_ModifyInventory, m_8, 0x08), PMR_CS(TACScript_A_ModifyInventory, m_9, 0x09),
    PMR_CS(TACScript_A_ModifyInventory, m_a, 0x0A), PMR_CS(TACScript_A_ModifyInventory, m_b, 0x0B),
};
constexpr PackField kTACModifyValue[] = {
    PMR_CSEL(TACScript_A_ModifyValue, m_var, 0x00, Ptr, SelectModifyVar, -1),
    PMR_CSELV(TACScript_A_ModifyValue, m_src, 0x04, SelectModifySource),
    PMR_CS(TACScript_A_ModifyValue, m_mode, 0x08), PMR_CS(TACScript_A_ModifyValue, m_op, 0x09),
    PMR_CS(TACScript_A_ModifyValue, m_source, 0x0A), PMR_CS(TACScript_A_ModifyValue, m_b, 0x0B),
};
constexpr PackField kTACTeleport[] = {
    PMR_CP(TACScript_A_Teleport, m_select, 0x00, Ptr, kRec_TACScript_A_SelectTile, -1),
    PMR_CS(TACScript_A_Teleport, m_4, 0x04), PMR_CSEL(TACScript_A_Teleport, m_dest, 0x08, Ptr, SelectTile, -1),
};
constexpr PackField kTACSetObjectiveStatus[] = {
    PMR_CP(TACScript_A_SetMissionObjectiveStatus, m_objective, 0x00, Ptr, kRec_TACScript_MissionObjective, -1),
    PMR_CS(TACScript_A_SetMissionObjectiveStatus, m_state, 0x04),
};
constexpr PackField kTACPlayEvent[] = {
    PMR_CP(TACScript_A_PlayEvent, m_events, 0x00, Ptr, kRec_Script_EventSequence, -1),
    PMR_CP(TACScript_A_PlayEvent, m_select, 0x04, Ptr, kRec_TACScript_A_SelectTile, -1),
};
// TACScript_Trigger with m_params typed by the trigger kind.
#define PMR_TACTRIGGER(name, params) \
    constexpr PackField name[] = { \
        PMR_CS(TACScript_Trigger, m_state, 0x00), PMR_CS(TACScript_Trigger, m_4, 0x04), \
        PMR_CP(TACScript_Trigger, m_name, 0x08, Blob, -1, -1), params, \
        PMR_CS(TACScript_Trigger, m_conditionCount, 0x10), \
        PMR_CP(TACScript_Trigger, m_conditions, 0x14, PtrArray, kRec_TACScript_Condition, 0x10), \
        PMR_CS(TACScript_Trigger, m_actionCount, 0x18), \
        PMR_CP(TACScript_Trigger, m_actions, 0x1C, PtrArray, kRec_TACScript_Action, 0x18), \
    };
PMR_TACTRIGGER(kTACTrigger640, PMR_CP(TACScript_Trigger, m_params, 0x0C, Ptr, kRec_TACScript_T_DamageTaken, -1))
PMR_TACTRIGGER(kTACTrigger644, PMR_CP(TACScript_Trigger, m_params, 0x0C, Blob, -1, -1))
PMR_TACTRIGGER(kTACTrigger648, PMR_CP(TACScript_Trigger, m_params, 0x0C, Ptr, kRec_TACScript_T_SequenceEnd, -1))
PMR_TACTRIGGER(kTACTrigger650, PMR_CP(TACScript_Trigger, m_params, 0x0C, Ptr, kRec_TACScript_T_TileWithinAngle, -1))
PMR_TACTRIGGER(kTACTrigger652, PMR_CP(TACScript_Trigger, m_params, 0x0C, Ptr, kRec_TACScript_T_ValueCheck, -1))
PMR_TACTRIGGER(kTACTrigger654, PMR_CP(TACScript_Trigger, m_params, 0x0C, Ptr, kRec_TACScript_T_VolumeTrigger, -1))
PMR_TACTRIGGER(kTACTrigger664, PMR_CP(TACScript_Trigger, m_params, 0x0C, Ptr, kRec_TACScript_T_TilesRemaining, -1))
PMR_TACTRIGGER(kTACTriggerB, PMR_CP(TACScript_Trigger, m_params, 0x0C, Ptr,
                                    kRec_TACScript_T_MissionObjectiveActiveCounter, -1))
#undef PMR_TACTRIGGER
constexpr PackField kTACMOTrigger[] = {
    PMR_CS(TACScript_MO_Trigger, m_kind, 0x00),
    PMR_CSEL(TACScript_MO_Trigger, m_trigger, 0x04, Ptr, SelectTriggerOfKind, -1),
};
constexpr PackField kTACActivation[] = {
    PMR_CS(TACScript_MO_Activation, m_count, 0x00), PMR_CS(TACScript_MO_Activation, m_done, 0x04),
    PMR_CS(TACScript_MO_Activation, m_5, 0x05), PMR_CS(TACScript_MO_Activation, m_initCount, 0x08),
    PMR_CP(TACScript_MO_Activation, m_init, 0x0C, PtrArray, kRec_TACScript_Action, 0x08),
    PMR_CS(TACScript_MO_Activation, m_triggerCount, 0x10),
    PMR_CP(TACScript_MO_Activation, m_triggers, 0x14, PtrArray, kRec_TACScript_MO_Trigger, 0x10),
    PMR_CS(TACScript_MO_Activation, m_18, 0x18),
};
constexpr PackField kTACCompletion[] = {
    PMR_CS(TACScript_MO_Completion, m_done, 0x00), { "m_1", 0x01, 3u, (uint32_t)offsetof(TACScript_MO_Completion, m_1), 3u, FieldKind::Scalar, -1, -1, nullptr },   // (natively 7 bytes: the {count, pointer} pair after it is 8-aligned)
    PMR_CS(TACScript_MO_Completion, m_actionCount, 0x04),
    PMR_CP(TACScript_MO_Completion, m_actions, 0x08, PtrArray, kRec_TACScript_Action, 0x04),
    PMR_CS(TACScript_MO_Completion, m_c, 0x0C),
};
constexpr PackField kTACObjective[] = {
    PMR_CS(TACScript_MissionObjective, m_state, 0x00), PMR_CS(TACScript_MissionObjective, m_restore, 0x04),
    PMR_CS(TACScript_MissionObjective, m_changed, 0x08), PMR_CS(TACScript_MissionObjective, m_9, 0x09),
    PMR_CS(TACScript_MissionObjective, m_dependentCount, 0x0A),
    // m_dependents (0x0C, 32 words): run-time pointer slots, zero in the packs and pointer-sized natively; not
    // translated (the native record starts zeroed).
    PMR_CP(TACScript_MissionObjective, m_name, 0x8C, Blob, -1, -1), PMR_CS(TACScript_MissionObjective, m_prereqCount, 0x90),
    PMR_CP(TACScript_MissionObjective, m_prereqs, 0x94, PtrPtrArray, kRec_TACScript_MissionObjective, 0x90),
    PMR_CP(TACScript_MissionObjective, m_98, 0x98, Blob, -1, -1), PMR_CS(TACScript_MissionObjective, m_9c, 0x9C),
    PMR_CP(TACScript_MissionObjective, m_activation, 0xA4, Ptr, kRec_TACScript_MO_Activation, -1),
    PMR_CP(TACScript_MissionObjective, m_completion, 0xA8, Ptr, kRec_TACScript_MO_Completion, -1),
    PMR_CS(TACScript_MissionObjective, m_ac, 0xAC),
};
constexpr PackField kTACRoot[] = {
    PMR_CS(TACScript_Root, m_variableCount, 0x00),
    PMR_CP(TACScript_Root, m_variables, 0x04, PtrPtrArray, kRec_TACScript_Variable, 0x00),
    PMR_CS(TACScript_Root, m_objectiveCount, 0x08),
    PMR_CP(TACScript_Root, m_objectives, 0x0C, PtrPtrArray, kRec_TACScript_MissionObjective, 0x08),
    PMR_CS(TACScript_Root, m_10, 0x10),
};

#define PMR_CR(T, name, f, fileSize) \
    { name, fileSize, (uint32_t)sizeof(T), (uint32_t)alignof(T), f, (int)(sizeof(f) / sizeof(f[0])) }

constexpr PackRecordType kTypes[kRec_CourseEnd - kRec_CourseBase] = {
    PMR_CR(WorldData, "WorldData", kWorldData, 0x50),
    PMR_CR(WGX_TileList, "WGX_TileList", kTileList, 0x10),
    PMR_CR(WGX_TileBase, "WGX_TileBase", kTileBase, 0x20),
    PMR_CR(WGX_Tile_BW_Car, "WGX_Tile_BW_Car", kTile_BW_Car, 0x80),
    PMR_CR(WGX_TileMovable, "WGX_TileMovable", kTileMovable, 0x60),
    PMR_CR(WGX_TileQuadrant, "WGX_TileQuadrant", kTileQuadrant, 0x70),
    PMR_CR(WGX_QuadrantTiles, "WGX_QuadrantTiles", kQuadrantTiles, 0x10),
    PMR_CR(WGX_TileSpeaker, "WGX_TileSpeaker", kTileSpeaker, 0x40),
    PMR_CR(WGX_TilePoint2Point, "WGX_TilePoint2Point", kTilePoint2Point, 0x90),
    PMR_CR(WGX_TileGX, "WGX_TileGX", kTileGX, 0x70),
    PMR_CR(WGX_TileVolume, "WGX_TileVolume", kTileVolume, 0x50),
    PMR_CR(WGX_TileCritter, "WGX_TileCritter", kTileCritter, 0x60),
    PMR_CR(WGX_TilePlayer, "WGX_TilePlayer", kTilePlayer, 0x50),
    PMR_CR(WGX_TileDestructible, "WGX_TileDestructible", kTileDestructible, 0x60),
    PMR_CR(WGX_TileEmitter, "WGX_TileEmitter", kTileEmitter, 0x50),
    PMR_CR(WGX_TileItem, "WGX_TileItem", kTileItem, 0x50),
    PMR_CR(CollisionGrid, "CollisionLib::CollisionGrid", kCollisionGrid, 0x60),
    PMR_CR(CollisionCell, "CollisionLib::CollisionCell", kCollisionCell, 0x30),
    PMR_CR(CollisionCell, "CollisionLib::CollisionCell (polygons)", kCollisionCellMesh, 0x30),
    PMR_CR(BSPCollision, "CollisionLib::BSPCollision", kBSPCollision, 0x0C),
    PMR_CR(CDPoly, "CollisionLib::CDPoly", kCDPoly, 0x20),
    PMR_CR(NavHolder, "NavHolder", kNavHolder, 0x10),
    PMR_CR(NavPoint, "NavPoint", kNavPoint, 0x80),
    PMR_CR(VolumeGrid, "VolumeGrid", kVolumeGrid, 0x40),
    PMR_CR(VolumeGroup, "VolumeGroup", kVolumeGroup, 0x50),
    PMR_CR(VolumeList, "VolumeList", kVolumeList, 0x08),
    PMR_CR(WorldGameHeader, "WorldGameHeader", kWorldGameHeader, 0xD0),
    PMR_CR(WorldGameRules, "WorldGameRules", kWorldGameRules, 0x30),
    PMR_CR(WorldGameRulesEntry, "WorldGameRulesEntry", kWorldGameRulesEntry, 0x08),
    PMR_CR(WorldPacingProfiles, "WorldPacingProfiles", kWorldPacingProfiles, 0x14),
    PMR_CR(TACScript_Variable, "TACScript_Variable", kTACVariable, 0x30),
    PMR_CR(TACScript_Action, "TACScript_Action", kTACAction, 0x18),
    PMR_CR(TACScript_Condition, "TACScript_Condition", kTACCondition, 0x0C),
    PMR_CR(TACScript_Trigger, "TACScript_Trigger", kTACTrigger, 0x20),
    PMR_CR(TACScript_MO_Trigger, "TACScript_MO_Trigger", kTACMOTrigger, 0x08),
    PMR_CR(TACScript_MO_Activation, "TACScript_MO_Activation", kTACActivation, 0x20),
    PMR_CR(TACScript_MO_Completion, "TACScript_MO_Completion", kTACCompletion, 0x10),
    PMR_CR(TACScript_MissionObjective, "TACScript_MissionObjective", kTACObjective, 0xB0),
    PMR_CR(TACScript_Root, "TACScript_Root", kTACRoot, 0x60),
    PMR_CR(TACScript_A_SelectTile, "TACScript_A_SelectTile", kTACSelectTile, 0x0C),
    PMR_CR(TACScript_CodeOperands, "TACScript_CodeOperands", kTACCodeOperands, 0x14),
    PMR_CR(TACScript_A_CodeVariable, "TACScript_A_CodeVariable", kTACCodeVariable, 0x10),
    PMR_CR(TACScript_T_ValueCheck, "TACScript_T_ValueCheck", kTACValueCheck, 0x0C),
    PMR_CR(TACScript_T_VolumeTrigger, "TACScript_T_VolumeTrigger", kTACVolumeTrigger, 0x0C),
    PMR_CR(TACScript_T_DamageTaken, "TACScript_T_DamageTaken", kTACDamageTaken, 0x0C),
    PMR_CR(TACScript_T_TilesRemaining, "TACScript_T_TilesRemaining", kTACTilesRemaining, 0x10),
    PMR_CR(TACScript_T_MissionObjectiveActiveCounter, "TACScript_T_MissionObjectiveActiveCounter", kTACActiveCounter,
           0x10),
    PMR_CR(TACScript_T_TileWithinAngle, "TACScript_T_TileWithinAngle", kTACTileWithinAngle, 0x1C),
    PMR_CR(TACScript_T_SequenceEnd, "TACScript_T_SequenceEnd", kTACSequenceEnd, 0x0C),
    PMR_CR(TACScript_T_PairDef0, "TACScript_T_PairDef0", kTACPairDef0, 0x0C),
    PMR_CR(TACScript_T_PairDef1, "TACScript_T_PairDef1", kTACPairDef1, 0x08),
    PMR_CR(TACScript_T_Pair, "TACScript_T_Pair", kTACPair, 0x08),
    PMR_CR(TACScript_Condition_ARRAY, "TACScript_Condition_ARRAY", kTACConditionArray, 0x08),
    PMR_CR(TACScript_Trigger, "TACScript_Trigger (0x640)", kTACTrigger640, 0x20),
    PMR_CR(TACScript_Trigger, "TACScript_Trigger (0x644)", kTACTrigger644, 0x20),
    PMR_CR(TACScript_Trigger, "TACScript_Trigger (0x648)", kTACTrigger648, 0x20),
    PMR_CR(TACScript_Trigger, "TACScript_Trigger (0x650)", kTACTrigger650, 0x20),
    PMR_CR(TACScript_Trigger, "TACScript_Trigger (0x652)", kTACTrigger652, 0x20),
    PMR_CR(TACScript_Trigger, "TACScript_Trigger (0x654)", kTACTrigger654, 0x20),
    PMR_CR(TACScript_Trigger, "TACScript_Trigger (0x664)", kTACTrigger664, 0x20),
    PMR_CR(TACScript_Trigger, "TACScript_Trigger (0xB / 0xC)", kTACTriggerB, 0x20),
    PMR_CR(TACScript_A_ChangeControlData, "TACScript_A_ChangeControlData", kTACChangeControlData, 0x08),
    PMR_CR(TACScript_A_ChangeControl, "TACScript_A_ChangeControl", kTACChangeControl, 0x08),
    PMR_CR(TACScript_A_ChangeMode, "TACScript_A_ChangeMode", kTACChangeMode, 0x08),
    PMR_CR(TACScript_CameraTarget, "TACScript_CameraTarget", kTACCameraTarget, 0x20),
    PMR_CR(TACScript_ChangeMode_Camera, "TACScript_ChangeMode_Camera", kTACChangeModeCamera, 0x20),
    PMR_CR(TACScript_ChangeMode_Tiles, "TACScript_ChangeMode_Tiles", kTACChangeModeTiles, 0x18),
    PMR_CR(TACScript_ChangeMode_Timer, "TACScript_ChangeMode_Timer", kTACChangeModeTimer, 0x1C),
    PMR_CR(TACScript_A_GameControls, "TACScript_A_GameControls", kTACGameControls, 0x08),
    PMR_CR(TACScript_A_GameControlsData, "TACScript_A_GameControlsData", kTACGameControlsData, 0x0C),
    PMR_CR(TACScript_A_InterfaceControlsData, "TACScript_A_InterfaceControlsData", kTACInterfaceControlsData, 0x10),
    PMR_CR(TACScript_A_InterfaceControls, "TACScript_A_InterfaceControls", kTACInterfaceControls, 0x08),
    PMR_CR(TACScript_A_ModifyInventory, "TACScript_A_ModifyInventory", kTACModifyInventory, 0x0C),
    PMR_CR(TACScript_A_ModifyValue, "TACScript_A_ModifyValue", kTACModifyValue, 0x0C),
    PMR_CR(TACScript_A_Teleport, "TACScript_A_Teleport", kTACTeleport, 0x0C),
    PMR_CR(TACScript_A_SetMissionObjectiveStatus, "TACScript_A_SetMissionObjectiveStatus", kTACSetObjectiveStatus, 0x08),
    PMR_CR(TACScript_A_PlayEvent, "TACScript_A_PlayEvent", kTACPlayEvent, 0x08),
    PMR_CR(WGX_QuadrantData, "WGX_QuadrantData", kQuadrantData, 0x10),
    PMR_CR(WGX_VolumeKartZoneFx, "WGX_VolumeKartZoneFx", kVolumeKartZoneFx, 0x18),
    PMR_CR(WGX_VolumeKartZone, "WGX_VolumeKartZone", kVolumeKartZone, 0x10),
    PMR_CR(VGlowParams, "VGlowParams", kVGlowParams, 0x20),
    PMR_CR(VGlowDef, "VGlowDef", kVGlowDef, 0x08),
    PMR_CR(WorldGameFog, "WorldGameFog", kWorldGameFog, 0x0C),
    PMR_CR(WorldPacingProfile, "WorldPacingProfile (Script_PMR_Racing_AI)", kWorldPacingProfile, 0x14),
};

constexpr bool CheckAll()
{
    for (const PackRecordType& t : kTypes)
        if (!CheckPackRecordType(t))
            return false;
    return true;
}
static_assert(CheckAll(), "course pack schema does not match the record definitions");
// The decomp's view of a global in Triggers_Process::SaveProcess / RestoreProcess (unit_00450000.cpp's C4515F0_Item,
// which cannot include this header) keeps the saved copies at these native offsets.
static_assert(sizeof(void*) != 8 || (offsetof(TACScript_Variable, m_value) == 0x30 && offsetof(TACScript_Variable, m_saved) == 0x34
              && offsetof(TACScript_Variable, m_savedA) == 0x38 && sizeof(TACScript_Variable) == 0x40), "TACScript_Variable natively (C4515F0_Item)");

constexpr PackRecordTable kTable = { kRec_CourseBase, kRec_CourseEnd - kRec_CourseBase, kTypes };

} // namespace

const PackRecordTable& CourseRecordTable()
{
    return kTable;
}

int TileRecordOfType(uint32_t type)
{
    switch (type) {
    case 0: return kRec_Tile_BW_Car;
    case 1: return kRec_TileMovable;
    case 2: return kRec_TileQuadrant;
    case 3: return kRec_TileSpeaker;
    case 4: return kRec_TilePoint2Point;
    case 5: return kRec_TileGX;
    case 8: return kRec_TileVolume;
    case 10: return kRec_TileCritter;
    case 11: return kRec_TilePlayer;
    case 13: return kRec_TileDestructible;
    case 14: return kRec_TileEmitter;
    case 15: return kRec_TileItem;
    default: return kRec_TileBase;
    }
}

int CourseRootRecord(const content::PackFile::Entry& e)
{
    // WorldData: the pointer members relocated, 16 tile lists of 0x10 bytes inside the data, each list's stride and
    // count fitting. (Only levels have this shape: script tables start with a count and one pointer.)
    const uint8_t* d = e.data.data();
    uint32_t size = (uint32_t)e.data.size();
    if (size < 0x24 || e.group != 4)
        return -1;
    std::unordered_set<uint32_t> rel(e.relocs.begin(), e.relocs.end());
    for (uint32_t o : {0u, 4u, 8u, 0xCu, 0x14u, 0x18u})
        if (!rel.count(o))
            return -1;
    uint32_t n = content::Le32(d + 0x10), lists = content::Le32(d + 0x14);
    if (n == 0 || n > 64 || (uint64_t)lists + 16ull * n > size)
        return -1;
    for (uint32_t i = 0; i < n; i++) {
        uint32_t stride = content::Le32(d + lists + 16 * i + 4), count = content::Le32(d + lists + 16 * i + 8);
        uint32_t data = content::Le32(d + lists + 16 * i + 12);
        if (stride && count && (!rel.count(lists + 16 * i + 12) || (uint64_t)data + (uint64_t)stride * count > size))
            return -1;
    }
    return kRec_WorldData;
}

} } }
