// The course / arena level records of the pack schema (PackSchema.h; decomp include/pmr/PackRecords_Course.h): ids
// from kRec_CourseBase, the table, and the level root rule.
#pragma once

#include "port/PackSchema.h"

#include "content/Pack.h"

namespace pmr { namespace enh { namespace port {

enum CourseRecordId
{
    kRec_WorldData = kRec_CourseBase,
    kRec_TileList,
    kRec_TileBase,
    kRec_Tile_BW_Car,
    kRec_TileMovable,
    kRec_TileQuadrant,
    kRec_QuadrantTiles,
    kRec_TileSpeaker,
    kRec_TilePoint2Point,
    kRec_TileGX,
    kRec_TileVolume,
    kRec_TileCritter,
    kRec_TilePlayer,
    kRec_TileDestructible,
    kRec_TileEmitter,
    kRec_TileItem,
    kRec_CollisionGrid,
    kRec_CollisionCell,
    kRec_CollisionCellMesh,
    kRec_BSPCollision,
    kRec_CDPoly,
    kRec_NavHolder,
    kRec_NavPoint,
    kRec_VolumeGrid,
    kRec_VolumeGroup,
    kRec_VolumeList,
    kRec_WorldGameHeader,
    kRec_WorldGameRules,
    kRec_WorldGameRulesEntry,
    kRec_WorldPacingProfiles,
    kRec_TACScript_Variable,
    kRec_TACScript_Action,
    kRec_TACScript_Condition,
    kRec_TACScript_Trigger,
    kRec_TACScript_MO_Trigger,
    kRec_TACScript_MO_Activation,
    kRec_TACScript_MO_Completion,
    kRec_TACScript_MissionObjective,
    kRec_TACScript_Root,
    kRec_TACScript_A_SelectTile,
    kRec_TACScript_CodeOperands,
    kRec_TACScript_A_CodeVariable,
    kRec_TACScript_T_ValueCheck,
    kRec_TACScript_T_VolumeTrigger,
    kRec_TACScript_T_DamageTaken,
    kRec_TACScript_T_TilesRemaining,
    kRec_TACScript_T_MissionObjectiveActiveCounter,
    kRec_TACScript_T_TileWithinAngle,
    kRec_TACScript_T_SequenceEnd,
    kRec_TACScript_T_PairDef0,
    kRec_TACScript_T_PairDef1,
    kRec_TACScript_T_Pair,
    kRec_TACScript_Condition_ARRAY,
    kRec_TACScript_Trigger_640,     // TACScript_Trigger by its TACScript_MO_Trigger kind (m_params typed)
    kRec_TACScript_Trigger_644,
    kRec_TACScript_Trigger_648,
    kRec_TACScript_Trigger_650,
    kRec_TACScript_Trigger_652,
    kRec_TACScript_Trigger_654,
    kRec_TACScript_Trigger_664,
    kRec_TACScript_Trigger_B,
    kRec_TACScript_A_ChangeControlData,
    kRec_TACScript_A_ChangeControl,
    kRec_TACScript_A_ChangeMode,
    kRec_TACScript_CameraTarget,
    kRec_TACScript_ChangeMode_Camera,
    kRec_TACScript_ChangeMode_Tiles,
    kRec_TACScript_ChangeMode_Timer,
    kRec_TACScript_A_GameControls,
    kRec_TACScript_A_GameControlsData,
    kRec_TACScript_A_InterfaceControlsData,
    kRec_TACScript_A_InterfaceControls,
    kRec_TACScript_A_ModifyInventory,
    kRec_TACScript_A_ModifyValue,
    kRec_TACScript_A_Teleport,
    kRec_TACScript_A_SetMissionObjectiveStatus,
    kRec_TACScript_A_PlayEvent,
    kRec_QuadrantData,
    kRec_VolumeKartZoneFx,
    kRec_VolumeKartZone,
    kRec_VGlowParams,
    kRec_VGlowDef,
    kRec_WorldGameFog,
    kRec_WorldPacingProfile,
    kRec_CourseEnd
};

const PackRecordTable& CourseRecordTable();

// kRec_WorldData when data + 0 of `e` is a level (a course's or arena's group-4 entry: 16 tile lists, the pointer
// members relocated), else -1.
int CourseRootRecord(const content::PackFile::Entry& e);
// The tile record type for tile list type `type` (WGX_TileBase for a type without its own record).
int TileRecordOfType(uint32_t type);

} } }
