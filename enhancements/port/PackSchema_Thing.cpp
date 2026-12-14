// The thing script records of the pack schema: one line per member of each record in the decomp's
// include/pmr/PackRecords_Thing.h, in member order, with the 32-bit file offset (the `// 0x..` of the definition).
// Same rules as PackSchema.cpp: compiled for a 32-bit target, every native offset and size must equal the file's
// (CheckPackRecordType). Members whose record type depends on the data (a slave's type, an event's kind, an item's
// kind) get a select function.
#include "port/PackSchema_Thing.h"
#include "port/PackSchema_Script.h"

#include <cstddef>

// Script_Radar_Blip_ReticuleDisplay_ARRAY derives from Script_Radar_Blip_ReticuleSet (the short form), so it is not
// standard-layout; offsetof is well defined for it with gcc / clang (no virtual bases).
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif

#include "content/Pack.h"
#include "pmr/PackRecords.h"
#include "pmr/PackRecords_Thing.h"

namespace pmr { namespace enh { namespace port {

namespace {

#define PMR_TS(T, m, off) \
    { #m, off, (uint32_t)sizeof(((T*)nullptr)->m), (uint32_t)offsetof(T, m), (uint32_t)sizeof(((T*)nullptr)->m), \
      FieldKind::Scalar, -1, -1, nullptr }
#define PMR_TP(T, m, off, kind, target, countOff) \
    { #m, off, 4u, (uint32_t)offsetof(T, m), (uint32_t)sizeof(((T*)nullptr)->m), FieldKind::kind, target, countOff, \
      nullptr }
#define PMR_TSEL(T, m, off, kind, select, countOff) \
    { #m, off, 4u, (uint32_t)offsetof(T, m), (uint32_t)sizeof(((T*)nullptr)->m), FieldKind::kind, -1, countOff, \
      select }
// A pointer-or-value member (PackField::valueElements on a Ptr): a word that is not relocated is a value.
#define PMR_TPV(T, m, off, target) \
    { #m, off, 4u, (uint32_t)offsetof(T, m), (uint32_t)sizeof(((T*)nullptr)->m), FieldKind::Ptr, target, -1, \
      nullptr, true }
// A Script_Slave_ARRAY embedded at `off` (its count, pointer and flag word as members of T).
#define PMR_TSLAVES(T, m, off) \
    PMR_TS(T, m.m_count, off), PMR_TP(T, m.m_data, off + 4, PtrArray, kRec_Script_Slave, off), \
    PMR_TS(T, m.m_8, off + 8)

uint32_t Rd32(const uint8_t* d, uint32_t size, uint32_t o) { return (uint64_t)o + 4 <= size ? content::Le32(d + o) : 0; }
uint32_t Rd8(const uint8_t* d, uint32_t size, uint32_t o) { return o < size ? d[o] : 0; }

// Script_Slave::m_pData by m_type (ThingManager_Process::TriggerSlaves).
int SelectSlaveData(const uint8_t* d, uint32_t size, uint32_t record, uint32_t)
{
    switch (Rd8(d, size, record)) {
    case 1: return kRec_Script_EventSequence;
    case 2: return kRec_Script_Emitter;
    case 3: return kRec_Script_Sound_Sequence;
    case 5: case 6: return kRec_Script_Attach;
    case 8: return kRec_Script_Motion;
    case 0xA: return kRec_Script_SlaveTrack;
    case 0xB: return kRec_Script_Critter;
    case 0xD: return kRec_Script_Item;
    case 7: return kRec_Script_Tracer;
    case 9: return kRec_Script_Radar_Blip;
    case 0x10: return kRec_Script_Lightning;
    default: return -1;
    }
}
// Script_Radar_Blip_ReticuleDisplay::m_bar by m_extra (Thing_RadarBlip::Render: 1 health bar, 2 percentage label).
int SelectBlipExtra(const uint8_t* d, uint32_t size, uint32_t record, uint32_t)
{
    switch (Rd8(d, size, record + 0x27)) {
    case 1: return kRec_Script_Radar_Blip_Bar;
    case 2: return kRec_Script_Radar_Blip_Label;
    default: return -1;
    }
}
// Script_Lightning::m_target by m_targetMode (Thing_Lightning::Init_Internal).
int SelectLightningTarget(const uint8_t* d, uint32_t size, uint32_t record, uint32_t)
{
    return Rd8(d, size, record + 3) == 1 ? kRec_Script_LightningTarget : kRec_Script_LightningDirection;
}
int SelectSlaveExtra(const uint8_t* d, uint32_t size, uint32_t record, uint32_t)
{
    return Rd8(d, size, record) == 8 ? kRec_Script_Motion_Thing : -1;
}

// Script_Event::m_def / m_arg by m_kind (Thing_EventSequence::Move_Internal).
int SelectEventDef(const uint8_t* d, uint32_t size, uint32_t record, uint32_t)
{
    switch (Rd32(d, size, record)) {
    case 1: return kRec_Script_Particle;
    case 2: return kRec_Script_Projectile;
    case 3: return kRec_Script_EventSequence;
    case 4: return kRec_Script_Emitter;
    case 5: return kRec_Script_Blast;
    case 6: return kRec_Script_Destructible;    // (r10_gs.cpp's ThingDef; also reached as a tile's destructible)
    case 9: return kRec_Script_EventSound;
    case 0x19: return kRec_Script_Item;
    case 0x1A: return kRec_Script_Sound_Sequence;
    case 0x1D: return kRec_Script_Pieces;
    case 0x1F: return kRec_Script_Critter;
    default: return -1;     // (0xF debris: no definition in any PC pack)
    }
}
int SelectEventArg(const uint8_t* d, uint32_t size, uint32_t record, uint32_t)
{
    switch (Rd32(d, size, record)) {
    case 1: case 2: case 3: case 4: case 7: case 0xF: case 0x1D: case 0x1F:
        return kRec_Script_Cmd_Advanced;
    case 5: case 6: case 8: case 9: case 0x19: case 0x1A:
        return kRec_Script_PlaceDesc;
    case 0x20:
        return kRec_Script_EventVarOp;      // (the converted PSP packs)
    case 0x22:
        return kRec_Script_EventHudOp;
    default:
        return -1;
    }
}

// Script_Cmd_Advanced::m_vel by m_velKind (2: Script_DirVelocity; 1 / 3 point to plain ranges).
int SelectVelocity(const uint8_t* d, uint32_t size, uint32_t record, uint32_t)
{
    return Rd8(d, size, record + 0x2A) == 2 ? kRec_Script_DirVelocity : -1;
}

// Script_Item::m_kindData by m_kind.
int SelectItemKind(const uint8_t* d, uint32_t size, uint32_t record, uint32_t)
{
    switch (Rd8(d, size, record + 0xB)) {
    case 0xF: return kRec_Script_ItemOdds;
    case 0x10: return kRec_Script_ItemCounter;
    case 0x11: return kRec_Script_ItemHealth;
    case 0x12: return kRec_Script_ItemStatusRef;
    default: return -1;
    }
}

constexpr PackField kSlaveArray[] = {
    PMR_TS(Script_Slave_ARRAY, m_count, 0x00),
    PMR_TP(Script_Slave_ARRAY, m_data, 0x04, PtrArray, kRec_Script_Slave, 0x00),
    PMR_TS(Script_Slave_ARRAY, m_8, 0x08),
};
constexpr PackField kSlave[] = {
    PMR_TS(Script_Slave, m_type, 0x00), PMR_TS(Script_Slave, m_1, 0x01), PMR_TS(Script_Slave, m_2, 0x02),
    PMR_TS(Script_Slave, m_3, 0x03), PMR_TSEL(Script_Slave, m_pData, 0x04, Ptr, SelectSlaveData, -1),
    PMR_TSEL(Script_Slave, m_extra, 0x08, Ptr, SelectSlaveExtra, -1), PMR_TS(Script_Slave, m_c, 0x0C),
    PMR_TS(Script_Slave, m_offset, 0x10), PMR_TS(Script_Slave, m_20, 0x20), PMR_TS(Script_Slave, m_30, 0x30),
};
constexpr PackField kMotionThing[] = {
    PMR_TS(Script_Motion_Thing, m_mode, 0x00), PMR_TS(Script_Motion_Thing, m_1, 0x01),
    PMR_TS(Script_Motion_Thing, m_time, 0x04),
};
constexpr PackField kAnimModelMaster[] = {
    PMR_TS(Gfx::AnimModelMaster, m_boneCount, 0x00), PMR_TP(Gfx::AnimModelMaster, m_name, 0x04, Opaque, -1, -1),
    PMR_TS(Gfx::AnimModelMaster, m_8, 0x08), PMR_TS(Gfx::AnimModelMaster, m_c, 0x0C),
    PMR_TP(Gfx::AnimModelMaster, m_nodes, 0x10, Blob, -1, -1),
};
constexpr PackField kMotionModel[] = {
    PMR_TP(Script_MotionModel, m_model, 0x00, Ptr, kRec_ShapeHeader, -1), PMR_TS(Script_MotionModel, m_bone, 0x04),
};
constexpr PackField kMotionModelSet[] = {
    PMR_TP(Script_MotionModelSet, m_master, 0x00, Ptr, kRec_Gfx_AnimModelMaster, -1),
    PMR_TS(Script_MotionModelSet, m_modelCount, 0x04),
    PMR_TP(Script_MotionModelSet, m_models, 0x08, PtrPtrArray, kRec_ShapeHeader, 0x04),
    PMR_TS(Script_MotionModelSet, m_attachCount, 0x0C),
    PMR_TP(Script_MotionModelSet, m_attach, 0x10, PtrArray, kRec_Script_MotionModel, 0x0C),
};
constexpr PackField kMotion[] = {
    PMR_TS(Script_Motion, m_0, 0x00), PMR_TP(Script_Motion, m_name, 0x04, Blob, -1, -1),
    PMR_TP(Script_Motion, m_8, 0x08, Ptr, kRec_Script_MotionModelSet, -1),
    PMR_TP(Script_Motion, m_anim, 0x0C, Ptr, kRec_Gfx_AnimationData, -1),
    PMR_TP(Script_Motion, m_master, 0x10, Ptr, kRec_Gfx_AnimModelMaster, -1),
    PMR_TS(Script_Motion, m_modelCount, 0x14),
    PMR_TP(Script_Motion, m_models, 0x18, PtrPtrArray, kRec_ShapeHeader, 0x14),
    PMR_TS(Script_Motion, m_attachCount, 0x1C),
    PMR_TP(Script_Motion, m_attach, 0x20, PtrArray, kRec_Script_MotionModel, 0x1C),
    PMR_TS(Script_Motion, m_blendScale, 0x24),
    PMR_TSLAVES(Script_Motion, m_slaves, 0x28), PMR_TP(Script_Motion, m_34, 0x34, Blob, -1, -1),
    PMR_TP(Script_Motion, m_38, 0x38, Blob, -1, -1), PMR_TP(Script_Motion, m_3c, 0x3C, Blob, -1, -1),
    PMR_TP(Script_Motion, m_40, 0x40, Blob, -1, -1), PMR_TS(Script_Motion, m_44, 0x44),
};
constexpr PackField kEvent[] = {
    PMR_TS(Script_Event, m_kind, 0x00), PMR_TSEL(Script_Event, m_def, 0x04, Ptr, SelectEventDef, -1),
    PMR_TSEL(Script_Event, m_arg, 0x08, Ptr, SelectEventArg, -1), PMR_TS(Script_Event, m_value, 0x0C),
};
constexpr PackField kEventSequence[] = {
    PMR_TS(Script_EventSequence, m_count, 0x00),
    PMR_TP(Script_EventSequence, m_events, 0x04, PtrArray, kRec_Script_Event, 0x00),
};
constexpr PackField kCmdAdvanced[] = {
    PMR_TS(Script_Cmd_Advanced, m_count, 0x00), PMR_TS(Script_Cmd_Advanced, m_speed, 0x08),
    PMR_TS(Script_Cmd_Advanced, m_spin, 0x10), PMR_TS(Script_Cmd_Advanced, m_inherit, 0x18),
    PMR_TS(Script_Cmd_Advanced, m_life, 0x20), PMR_TS(Script_Cmd_Advanced, m_shape, 0x28),
    PMR_TS(Script_Cmd_Advanced, m_29, 0x29), PMR_TS(Script_Cmd_Advanced, m_velKind, 0x2A),
    PMR_TS(Script_Cmd_Advanced, m_2b, 0x2B), PMR_TS(Script_Cmd_Advanced, m_jitter, 0x2C),
    PMR_TP(Script_Cmd_Advanced, m_rot, 0x30, Blob, -1, -1),
    PMR_TSEL(Script_Cmd_Advanced, m_vel, 0x34, Ptr, SelectVelocity, -1),
};
constexpr PackField kDirVelocity[] = {
    PMR_TS(Script_DirVelocity, m_speed, 0x00), PMR_TS(Script_DirVelocity, m_model, 0x08),
    PMR_TS(Script_DirVelocity, m_9, 0x09), PMR_TP(Script_DirVelocity, m_data, 0x0C, Blob, -1, -1),
};
constexpr PackField kPlaceDesc[] = {
    PMR_TS(Script_PlaceDesc, m_identity, 0x00), PMR_TS(Script_PlaceDesc, m_random, 0x01),
    PMR_TS(Script_PlaceDesc, m_2, 0x02), PMR_TP(Script_PlaceDesc, m_range, 0x04, Blob, -1, -1),
};
constexpr PackField kEventSound[] = {
    PMR_TS(Script_EventSound, m_id, 0x00), PMR_TS(Script_EventSound, m_stream, 0x04), PMR_TS(Script_EventSound, m_5, 0x05),
    PMR_TP(Script_EventSound, m_8, 0x08, Blob, -1, -1), PMR_TS(Script_EventSound, m_c, 0x0C),
    PMR_TS(Script_EventSound, m_vol, 0x10), PMR_TS(Script_EventSound, m_pitch, 0x14),
};
constexpr PackField kKartItem[] = {
    PMR_TSLAVES(Script_KartItem, m_slaves, 0x00), PMR_TS(Script_KartItem, m_c, 0x0C), PMR_TS(Script_KartItem, m_10, 0x10),
    PMR_TS(Script_KartItem, m_14, 0x14), PMR_TS(Script_KartItem, m_16, 0x16), PMR_TS(Script_KartItem, m_id, 0x18),
    PMR_TS(Script_KartItem, m_19, 0x19),
};
constexpr PackField kOddsChoice[] = {
    PMR_TP(Script_ItemOddsChoice, m_item, 0x00, Ptr, kRec_Script_KartItem, -1),
    PMR_TP(Script_ItemOddsChoice, m_alt, 0x04, Ptr, kRec_Script_KartItem, -1),
    PMR_TS(Script_ItemOddsChoice, m_weight, 0x08), PMR_TS(Script_ItemOddsChoice, m_multi, 0x09),
    PMR_TS(Script_ItemOddsChoice, m_a, 0x0A),
};
constexpr PackField kOddsRow[] = {
    PMR_TS(Script_ItemOddsRow, m_humanCount, 0x00),
    PMR_TP(Script_ItemOddsRow, m_human, 0x04, PtrArray, kRec_Script_ItemOddsChoice, 0x00),
    PMR_TS(Script_ItemOddsRow, m_aiCount, 0x08),
    PMR_TP(Script_ItemOddsRow, m_ai, 0x0C, PtrArray, kRec_Script_ItemOddsChoice, 0x08),
    PMR_TS(Script_ItemOddsRow, m_specialCount, 0x10),
    PMR_TP(Script_ItemOddsRow, m_special, 0x14, PtrArray, kRec_Script_ItemOddsChoice, 0x10),
    PMR_TS(Script_ItemOddsRow, m_18, 0x18),
};
constexpr PackField kOdds[] = {
    PMR_TS(Script_ItemOdds, m_count, 0x00),
    PMR_TP(Script_ItemOdds, m_rows, 0x04, PtrArray, kRec_Script_ItemOddsRow, 0x00),
    PMR_TP(Script_ItemOdds, m_fx, 0x08, Ptr, kRec_Script_EventSequence, -1),
    PMR_TP(Script_ItemOdds, m_fxFull, 0x0C, Ptr, kRec_Script_EventSequence, -1),
};
constexpr PackField kItemCounter[] = {
    PMR_TS(Script_ItemCounter, m_kind, 0x00), PMR_TS(Script_ItemCounter, m_add, 0x04),
};
constexpr PackField kItemHealth[] = {
    PMR_TS(Script_ItemHealth, m_type, 0x00), PMR_TS(Script_ItemHealth, m_1, 0x01), PMR_TS(Script_ItemHealth, m_value, 0x04),
};
constexpr PackField kItemStatus[] = {
    PMR_TS(Script_ItemStatus, m_time, 0x00), PMR_TSLAVES(Script_ItemStatus, m_slaves, 0x04),
};
constexpr PackField kItemStatusRef[] = {
    PMR_TP(Script_ItemStatusRef, m_status, 0x00, Ptr, kRec_Script_ItemStatus, -1),
};
// Script_Item::m_spriteDef (Thing_Item::Draw_Internal reads the colour pointer natively at +0x10: as an untyped target
// the record stayed in the file layout and its +0x10 word, a file offset, was read as the colour's address).
constexpr PackField kItemSprite[] = {
    PMR_TS(Script_ItemSprite, m_texture, 0x00), PMR_TS(Script_ItemSprite, m_2, 0x02), PMR_TS(Script_ItemSprite, m_4, 0x04),
    PMR_TS(Script_ItemSprite, m_5, 0x05), PMR_TS(Script_ItemSprite, m_8, 0x08), PMR_TS(Script_ItemSprite, m_height, 0x0C),
    PMR_TP(Script_ItemSprite, m_color, 0x10, Blob, -1, -1),
};
constexpr PackField kItem[] = {
    PMR_TS(Script_Item, m_lifetime, 0x00), PMR_TS(Script_Item, m_4, 0x04), PMR_TS(Script_Item, m_sprite, 0x08),
    PMR_TS(Script_Item, m_anyone, 0x09), PMR_TS(Script_Item, m_delay, 0x0A), PMR_TS(Script_Item, m_kind, 0x0B),
    PMR_TP(Script_Item, m_spriteDef, 0x0C, Ptr, kRec_Script_ItemSprite, -1), PMR_TP(Script_Item, m_10, 0x10, Opaque, -1, -1),
    PMR_TS(Script_Item, m_radius, 0x14), PMR_TS(Script_Item, m_magnet, 0x18), PMR_TS(Script_Item, m_magnetAccel, 0x1C),
    PMR_TSEL(Script_Item, m_kindData, 0x20, Ptr, SelectItemKind, -1), PMR_TS(Script_Item, m_height, 0x24),
    PMR_TS(Script_Item, m_spin, 0x28), PMR_TP(Script_Item, m_collect, 0x30, Ptr, kRec_Script_EventSequence, -1),
    PMR_TS(Script_Item, m_fxHeight, 0x34), PMR_TS(Script_Item, m_38, 0x38),
    PMR_TP(Script_Item, m_sound, 0x3C, Opaque, -1, -1), PMR_TP(Script_Item, m_next, 0x40, Ptr, kRec_Script_Item, -1),
    PMR_TP(Script_Item, m_spawn, 0x44, Ptr, kRec_Script_EventSequence, -1),
    PMR_TP(Script_Item, m_expire, 0x48, Ptr, kRec_Script_EventSequence, -1), PMR_TS(Script_Item, m_viewDistance, 0x4C),
    PMR_TP(Script_Item, m_health, 0x50, Opaque, -1, -1), PMR_TS(Script_Item, m_hasCollision, 0x54),
    PMR_TS(Script_Item, m_55, 0x55), PMR_TP(Script_Item, m_collision, 0x58, Ptr, kRec_Script_CollisionProperties, -1),
    PMR_TS(Script_Item, m_5c, 0x5C), PMR_TSLAVES(Script_Item, m_slaves, 0x60), PMR_TS(Script_Item, m_6c, 0x6C),
};
// Script_Destructible::m_model: a model when the target starts with the model version (0x601).
int SelectModel(const uint8_t* d, uint32_t size, uint32_t, uint32_t target)
{
    return (uint64_t)target + 0x40 <= size && content::Le16(d + target) == 0x601 ? kRec_ShapeHeader : -1;
}
#define PMR_TO(T, m, off) PMR_TP(T, m, off, Opaque, -1, -1)
// Script_Cr_Condition::m_data by m_tag (Thing_Critter::EvaluateState 0x00498070).
int SelectCrCondition(const uint8_t* d, uint32_t size, uint32_t record, uint32_t)
{
    switch (Rd8(d, size, record)) {
    case 0: return kRec_Script_Cr_TargetCondition;
    case 0xD: return kRec_Script_Cr_CodeCompare;
    default: return -1;     // compares, rays: pointer-free
    }
}
// Script_Cr_Action::m_data by m_op (Thing_Critter::ExecuteActions 0x004944A0).
int SelectCrAction(const uint8_t* d, uint32_t size, uint32_t record, uint32_t)
{
    switch (Rd32(d, size, record)) {
    case 4: case 5: case 6: return kRec_Script_Critter;
    case 8: case 0x17: case 0x18: return kRec_Script_Slave_ARRAY;
    case 0x11: return kRec_Script_Cr_TargetSlaves;
    case 0x12: return kRec_Script_Cr_Damage;
    case 0x16: return kRec_Script_Cr_CodeMath;
    case 0x14: return kRec_Script_Cr_Lerp;      // (r5_action.cpp's Lerp44A0 reads it with the native layout)
    case 0x19: case 0x1A: return kRec_Script_Cr_Forward;
    default: return -1;     // variable operations, flags, ranges, a vector (0x14): pointer-free
    }
}
#define PMR_TACTS(T, m, off) \
    PMR_TS(T, m.m_count, off), PMR_TP(T, m.m_actions, off + 4, PtrArray, kRec_Script_Cr_Action, off)
constexpr PackField kAttach[] = {
    PMR_TS(Script_Attach, m_type, 0x00), PMR_TS(Script_Attach, m_kind, 0x01), PMR_TS(Script_Attach, m_animated, 0x02),
    PMR_TS(Script_Attach, m_blendMode, 0x03), PMR_TS(Script_Attach, m_lifetime, 0x04),
    PMR_TP(Script_Attach, m_range, 0x08, Blob, -1, -1), PMR_TS(Script_Attach, m_frameCount, 0x0C),
    { "m_frames", 0x10, 4u, (uint32_t)offsetof(Script_Attach, m_frames), (uint32_t)sizeof(void*), FieldKind::PtrPtrArray, -1,
      0x0C, SelectModel, true }, PMR_TS(Script_Attach, m_frameTime, 0x14), PMR_TS(Script_Attach, m_occlude, 0x18),
    PMR_TS(Script_Attach, m_cone, 0x19), PMR_TS(Script_Attach, m_1a, 0x1A), PMR_TP(Script_Attach, m_coneDef, 0x1C, Blob, -1, -1),
    PMR_TS(Script_Attach, m_scaleCCount, 0x20),
    PMR_TP(Script_Attach, m_scaleCKeys, 0x24, PtrArray, kRec_Script_VectorKey, 0x20), PMR_TS(Script_Attach, m_scaleBCount, 0x28),
    PMR_TP(Script_Attach, m_scaleBKeys, 0x2C, PtrArray, kRec_Script_VectorKey, 0x28), PMR_TS(Script_Attach, m_colorCount, 0x30),
    PMR_TP(Script_Attach, m_colorKeys, 0x34, PtrArray, kRec_Script_ColorKey, 0x30),
    PMR_TP(Script_Attach, m_spin, 0x38, Blob, -1, -1),
};
// Script_Particle::m_info by m_kind (Particles_Process::AddParticle).
int SelectParticleInfo(const uint8_t* d, uint32_t size, uint32_t record, uint32_t)
{
    switch (Rd8(d, size, record)) {
    case 0: return kRec_Script_ParticleMeshInfo;
    case 1: return kRec_Script_ParticleSpriteInfo;
    case 2: return kRec_Script_ParticleLineInfo;    // Particles_Process::AddParticle: 2 lines, 3 heat
    default: return -1;     // heat: pointer-free
    }
}
constexpr PackField kParticleLineInfo[] = {
    PMR_TS(Script_ParticleLineInfo, m_keyCount0, 0x00), PMR_TP(Script_ParticleLineInfo, m_keys0, 0x04, Blob, -1, -1),
    PMR_TS(Script_ParticleLineInfo, m_speedMin, 0x08), PMR_TS(Script_ParticleLineInfo, m_speedMax, 0x0C),
    PMR_TS(Script_ParticleLineInfo, m_keyCount1, 0x10), PMR_TP(Script_ParticleLineInfo, m_keys1, 0x14, Blob, -1, -1),
    PMR_TS(Script_ParticleLineInfo, m_18, 0x18),
};
constexpr PackField kParticlePointSet[] = {
    PMR_TS(Script_ParticlePointSet, m_count, 0x00), PMR_TP(Script_ParticlePointSet, m_points, 0x04, Blob, -1, -1),
};
constexpr PackField kParticleMeshInfo[] = {
    PMR_TS(Script_ParticleMeshInfo, m_meshCount, 0x00),
    PMR_TSEL(Script_ParticleMeshInfo, m_meshes, 0x04, PtrPtrArray, SelectModel, 0x00),
    PMR_TS(Script_ParticleMeshInfo, m_mode, 0x08), PMR_TS(Script_ParticleMeshInfo, m_9, 0x09),
    PMR_TS(Script_ParticleMeshInfo, m_axis, 0x0A), PMR_TS(Script_ParticleMeshInfo, m_sizeMode, 0x0B),
    PMR_TS(Script_ParticleMeshInfo, m_c, 0x0C), PMR_TS(Script_ParticleMeshInfo, m_10, 0x10),
    PMR_TS(Script_ParticleMeshInfo, m_keyCount24, 0x24), PMR_TO(Script_ParticleMeshInfo, m_keys24, 0x28),
    PMR_TS(Script_ParticleMeshInfo, m_keyCount2c, 0x2C), PMR_TO(Script_ParticleMeshInfo, m_keys2c, 0x30),
    PMR_TS(Script_ParticleMeshInfo, m_shapeType, 0x34), PMR_TS(Script_ParticleMeshInfo, m_35, 0x35),
    PMR_TO(Script_ParticleMeshInfo, m_shape, 0x38), PMR_TS(Script_ParticleMeshInfo, m_setCount, 0x3C),
    PMR_TP(Script_ParticleMeshInfo, m_sets, 0x40, PtrArray, kRec_Script_ParticlePointSet, 0x3C),
};
constexpr PackField kParticleSpriteInfo[] = {
    PMR_TS(Script_ParticleSpriteInfo, m_frameCount, 0x00), PMR_TP(Script_ParticleSpriteInfo, m_frames, 0x04, Blob, -1, -1),
    PMR_TS(Script_ParticleSpriteInfo, m_mode, 0x08), PMR_TS(Script_ParticleSpriteInfo, m_9, 0x09),
    PMR_TS(Script_ParticleSpriteInfo, m_a, 0x0A), PMR_TS(Script_ParticleSpriteInfo, m_shapeType, 0x0B),
    PMR_TS(Script_ParticleSpriteInfo, m_c, 0x0C), PMR_TS(Script_ParticleSpriteInfo, m_10, 0x10),
    PMR_TS(Script_ParticleSpriteInfo, m_keyCount28, 0x28), PMR_TO(Script_ParticleSpriteInfo, m_keys28, 0x2C),
    PMR_TS(Script_ParticleSpriteInfo, m_keyCount30, 0x30), PMR_TO(Script_ParticleSpriteInfo, m_keys30, 0x34),
    PMR_TO(Script_ParticleSpriteInfo, m_shape, 0x38), PMR_TS(Script_ParticleSpriteInfo, m_setCount, 0x3C),
    PMR_TP(Script_ParticleSpriteInfo, m_sets, 0x40, PtrArray, kRec_Script_ParticlePointSet, 0x3C),
    PMR_TS(Script_ParticleSpriteInfo, m_done, 0x44), PMR_TS(Script_ParticleSpriteInfo, m_45, 0x45),
};
constexpr PackField kParticle[] = {
    PMR_TS(Script_Particle, m_kind, 0x00), PMR_TS(Script_Particle, m_1, 0x01),
    PMR_TSEL(Script_Particle, m_info, 0x04, Ptr, SelectParticleInfo, -1), PMR_TS(Script_Particle, m_lifeMin, 0x08),
    PMR_TS(Script_Particle, m_lifeMax, 0x0C), PMR_TS(Script_Particle, m_range, 0x10),
    PMR_TS(Script_Particle, m_colorCount, 0x14), PMR_TP(Script_Particle, m_colors, 0x18, Blob, -1, -1),
    PMR_TS(Script_Particle, m_spawnCount, 0x1C),
    PMR_TP(Script_Particle, m_spawns, 0x20, PtrPtrArray, kRec_Script_EventSequence, 0x1C), PMR_TS(Script_Particle, m_24, 0x24),
};
constexpr PackField kEmitter[] = {
    PMR_TS(Script_Emitter, m_count, 0x00),
    PMR_TP(Script_Emitter, m_things, 0x04, PtrPtrArray, kRec_Script_EventSequence, 0x00),
    PMR_TS(Script_Emitter, m_mode, 0x08), PMR_TS(Script_Emitter, m_hasSpawnLimit, 0x09),
    PMR_TS(Script_Emitter, m_alwaysInRange, 0x0A), PMR_TS(Script_Emitter, m_b, 0x0B), PMR_TS(Script_Emitter, m_spawnLimit, 0x0C),
    PMR_TS(Script_Emitter, m_delayBase, 0x10), PMR_TS(Script_Emitter, m_delayRange, 0x14),
    PMR_TS(Script_Emitter, m_speedScale, 0x18), PMR_TP(Script_Emitter, m_sound, 0x1C, Ptr, kRec_Script_Sound_Sequence, -1), PMR_TS(Script_Emitter, m_range, 0x20),
};
// Script_TargetType::m_ref by m_type (4: a thing class).
int SelectTargetRef(const uint8_t* d, uint32_t size, uint32_t record, uint32_t)
{
    return Rd32(d, size, record) == 4 ? kRec_Script_TargetThing : -1;
}
constexpr PackField kTargetThing[] = {
    PMR_TS(Script_TargetThing, m_hash, 0x00), PMR_TP(Script_TargetThing, m_filter, 0x04, Blob, -1, -1),
    PMR_TS(Script_TargetThing, m_condCount, 0x08), PMR_TP(Script_TargetThing, m_conds, 0x0C, Blob, -1, -1),
};
constexpr PackField kTargetType[] = {
    PMR_TS(Script_TargetType, m_type, 0x00), PMR_TSEL(Script_TargetType, m_ref, 0x04, Ptr, SelectTargetRef, -1),
};
constexpr PackField kTargetSelection[] = {
    PMR_TS(Script_TargetSelection, m_count, 0x00),
    PMR_TP(Script_TargetSelection, m_types, 0x04, PtrArray, kRec_Script_TargetType, 0x00),
    PMR_TS(Script_TargetSelection, m_minRange, 0x08), PMR_TS(Script_TargetSelection, m_maxRange, 0x0C),
    PMR_TS(Script_TargetSelection, m_angle, 0x10), PMR_TS(Script_TargetSelection, m_angleRange, 0x14),
    PMR_TS(Script_TargetSelection, m_18, 0x18),
};
constexpr PackField kCrActionArray[] = {
    PMR_TS(Script_Cr_Action_ARRAY, m_count, 0x00),
    PMR_TP(Script_Cr_Action_ARRAY, m_actions, 0x04, PtrArray, kRec_Script_Cr_Action, 0x00),
};
constexpr PackField kCrAction[] = {
    PMR_TS(Script_Cr_Action, m_op, 0x00), PMR_TS(Script_Cr_Action, m_arg, 0x04), PMR_TS(Script_Cr_Action, m_5, 0x05),
    PMR_TSEL(Script_Cr_Action, m_data, 0x08, Ptr, SelectCrAction, -1),
};
constexpr PackField kCrTargetSlaves[] = {
    PMR_TS(Script_Cr_TargetSlaves, m_fromSelf, 0x00), PMR_TS(Script_Cr_TargetSlaves, m_slot, 0x01),
    PMR_TS(Script_Cr_TargetSlaves, m_2, 0x02), PMR_TSLAVES(Script_Cr_TargetSlaves, m_slaves, 0x04),
};
// The kart's event data (0x004210F0, the kart's slot 82) by its kind: Script_Cr_KartEffect::m_data by m_effect,
// Script_BlastTargets::m_c by m_8 (100 + the kind). 5: the timed slaves directly, 6: two words and the timed slaves;
// 0 (103): pointer-free words (the time at +4, read as a u32).
int KartEventData(uint32_t kind)
{
    switch (kind) {
    case 5: return kRec_Script_ItemStatus;
    case 6: return kRec_Script_Cr_KartEffect6;
    default: return -1;
    }
}
int SelectKartEffect(const uint8_t* d, uint32_t size, uint32_t record, uint32_t)
{
    return KartEventData(Rd32(d, size, record));
}
int SelectBlastEvent(const uint8_t* d, uint32_t size, uint32_t record, uint32_t)
{
    uint32_t k = Rd8(d, size, record + 8);
    return k >= 100 ? KartEventData(k - 100) : -1;
}
constexpr PackField kCrKartEffect[] = {
    PMR_TS(Script_Cr_KartEffect, m_effect, 0x00), PMR_TSEL(Script_Cr_KartEffect, m_data, 0x04, Ptr, SelectKartEffect, -1),
};
constexpr PackField kCrKartEffect6[] = {
    PMR_TS(Script_Cr_KartEffect6, m_0, 0x00), PMR_TS(Script_Cr_KartEffect6, m_4, 0x04),
    PMR_TP(Script_Cr_KartEffect6, m_status, 0x08, Ptr, kRec_Script_ItemStatus, -1),
};
// Script_Cr_Damage::m_status (b2_Thing_PMR_Critter.cpp reads the effect's data pointer natively at +8: untyped, the
// record stayed in the file layout and the data read as 0).
constexpr PackField kCrDamage[] = {
    PMR_TS(Script_Cr_Damage, m_damage, 0x00), PMR_TS(Script_Cr_Damage, m_react, 0x04),
    PMR_TP(Script_Cr_Damage, m_status, 0x08, Ptr, kRec_Script_Cr_KartEffect, -1),
};
constexpr PackField kCrLerpVector[] = { PMR_TS(Script_Cr_LerpVector, m_v, 0x00) };
constexpr PackField kCrLerp[] = {
    PMR_TPV(Script_Cr_Lerp, m_target, 0x00, kRec_Script_Cr_LerpVector), PMR_TS(Script_Cr_Lerp, m_time, 0x04),
    PMR_TS(Script_Cr_Lerp, m_mode, 0x08), PMR_TS(Script_Cr_Lerp, m_9, 0x09),
};
constexpr PackField kCrCodeMath[] = {
    PMR_TP(Script_Cr_CodeMath, m_var, 0x00, Ptr, kRec_Script_CodeQuery, -1), PMR_TS(Script_Cr_CodeMath, m_op, 0x04),
    PMR_TS(Script_Cr_CodeMath, m_5, 0x05), PMR_TS(Script_Cr_CodeMath, m_lo, 0x08), PMR_TS(Script_Cr_CodeMath, m_hi, 0x0C),
};
constexpr PackField kCrForward[] = { PMR_TACTS(Script_Cr_Forward, m_list, 0x00), PMR_TS(Script_Cr_Forward, m_8, 0x08) };
constexpr PackField kCrCondition[] = {
    PMR_TS(Script_Cr_Condition, m_tag, 0x00), PMR_TS(Script_Cr_Condition, m_arg, 0x01), PMR_TS(Script_Cr_Condition, m_2, 0x02),
    PMR_TSEL(Script_Cr_Condition, m_data, 0x04, Ptr, SelectCrCondition, -1),
};
constexpr PackField kCrTargetCondition[] = {
    PMR_TS(Script_Cr_TargetCondition, m_flags, 0x00),
    PMR_TP(Script_Cr_TargetCondition, m_target, 0x04, Ptr, kRec_Script_TargetSelection, -1),
};
constexpr PackField kCrCodeCompare[] = {
    PMR_TP(Script_Cr_CodeCompare, m_var, 0x00, Ptr, kRec_Script_CodeQuery, -1), PMR_TS(Script_Cr_CodeCompare, m_op, 0x04),
    PMR_TS(Script_Cr_CodeCompare, m_5, 0x05), PMR_TS(Script_Cr_CodeCompare, m_value, 0x08),
};
constexpr PackField kCrStep[] = {
    PMR_TP(Script_Cr_Step, m_name, 0x00, Blob, -1, -1), PMR_TS(Script_Cr_Step, m_motionCount, 0x04),
    PMR_TP(Script_Cr_Step, m_motions, 0x08, PtrPtrArray, kRec_Script_Motion, 0x04), PMR_TS(Script_Cr_Step, m_pick, 0x0C),
    PMR_TS(Script_Cr_Step, m_d, 0x0D), PMR_TS(Script_Cr_Step, m_flags, 0x0E), PMR_TS(Script_Cr_Step, m_moveStyle, 0x0F),
    PMR_TP(Script_Cr_Step, m_delay, 0x10, Blob, -1, -1), PMR_TS(Script_Cr_Step, m_variable, 0x14),
    PMR_TS(Script_Cr_Step, m_speed, 0x18), PMR_TP(Script_Cr_Step, m_rate, 0x20, Blob, -1, -1),
    PMR_TP(Script_Cr_Step, m_24, 0x24, Blob, -1, -1), PMR_TS(Script_Cr_Step, m_28, 0x28), PMR_TS(Script_Cr_Step, m_mode, 0x2A),
    PMR_TS(Script_Cr_Step, m_2b, 0x2B), PMR_TS(Script_Cr_Step, m_accelScale, 0x2C), PMR_TS(Script_Cr_Step, m_speedScale, 0x30),
    PMR_TP(Script_Cr_Step, m_wander, 0x34, Blob, -1, -1), PMR_TS(Script_Cr_Step, m_turnAccelScale, 0x38),
    PMR_TS(Script_Cr_Step, m_3c, 0x3C), PMR_TS(Script_Cr_Step, m_end, 0x3D), PMR_TS(Script_Cr_Step, m_3e, 0x3E),
    PMR_TS(Script_Cr_Step, m_turnScale, 0x40), PMR_TACTS(Script_Cr_Step, m_actions, 0x44),
    PMR_TP(Script_Cr_Step, m_endRange, 0x4C, Blob, -1, -1),
};
constexpr PackField kCrState[] = {
    PMR_TS(Script_Cr_State, m_count, 0x00),
    PMR_TP(Script_Cr_State, m_conds, 0x04, PtrArray, kRec_Script_Cr_Condition, 0x00),
    PMR_TP(Script_Cr_State, m_name, 0x08, Blob, -1, -1), PMR_TS(Script_Cr_State, m_c, 0x0C),
    PMR_TP(Script_Cr_State, m_sound, 0x14, Ptr, kRec_Script_Sound_Sequence, -1), PMR_TS(Script_Cr_State, m_18, 0x18),
    PMR_TS(Script_Cr_State, m_count20, 0x1C),
    PMR_TP(Script_Cr_State, m_steps, 0x20, PtrArray, kRec_Script_Cr_Step, 0x1C),
};
constexpr PackField kCrWallHit[] = { PMR_TS(Script_Cr_WallHit, m_0, 0x00), PMR_TACTS(Script_Cr_WallHit, m_actions, 0x04) };
// Critter variables / timers / sense triggers (critter_init_00499C90.cpp, unit_00490000.cpp,
// r7_0049A7F0.cpp views).
int SelectCritterVariable(const uint8_t* d, uint32_t size, uint32_t record, uint32_t)
{
    switch (Rd8(d, size, record)) {
    case 4: return kRec_Script_CodeQuery;
    case 5: return kRec_Script_CritterVariable_Operator_ARRAY;
    case 6: return kRec_Script_CritterVariable_TacVariable;
    default: return -1;
    }
}
constexpr PackField kCritterVariable[] = {
    PMR_TS(Script_CritterVariable, m_kind, 0x00), PMR_TS(Script_CritterVariable, m_wrap, 0x01),
    PMR_TS(Script_CritterVariable, m_2, 0x02), PMR_TSEL(Script_CritterVariable, m_ref, 0x04, Ptr, SelectCritterVariable, -1),
    PMR_TS(Script_CritterVariable, m_base, 0x08), PMR_TS(Script_CritterVariable, m_range, 0x0C),
    PMR_TS(Script_CritterVariable, m_min, 0x10), PMR_TS(Script_CritterVariable, m_max, 0x14),
};
constexpr PackField kCritterTacVariable[] = {
    PMR_TS(Script_CritterVariable_TacVariable, m_kind, 0x00), PMR_TS(Script_CritterVariable_TacVariable, m_1, 0x01),
    PMR_TS(Script_CritterVariable_TacVariable, m_id, 0x04),
    PMR_TP(Script_CritterVariable_TacVariable, m_name, 0x08, Blob, -1, -1),
    PMR_TS(Script_CritterVariable_TacVariable, m_index, 0x0C),
};
constexpr PackField kCritterOperatorArray[] = {
    PMR_TS(Script_CritterVariable_Operator_ARRAY, m_count, 0x00),
    PMR_TP(Script_CritterVariable_Operator_ARRAY, m_ops, 0x04, Blob, -1, -1),
};
constexpr PackField kCrTimerCond[] = {
    PMR_TS(Script_Cr_TimerCond, m_kind, 0x00), PMR_TS(Script_Cr_TimerCond, m_1, 0x01),
    PMR_TP(Script_Cr_TimerCond, m_arg, 0x04, Blob, -1, -1),
};
constexpr PackField kCrTimer[] = {
    PMR_TS(Script_Cr_Timer, m_kind, 0x00), PMR_TS(Script_Cr_Timer, m_1, 0x01),
    PMR_TP(Script_Cr_Timer, m_arg, 0x04, Blob, -1, -1), PMR_TS(Script_Cr_Timer, m_condCount, 0x08),
    PMR_TP(Script_Cr_Timer, m_conds, 0x0C, PtrArray, kRec_Script_Cr_TimerCond, 0x08),
    PMR_TACTS(Script_Cr_Timer, m_actions, 0x10),
};
constexpr PackField kCritterNode[] = {
    PMR_TS(Script_CritterNode, m_0, 0x00), PMR_TS(Script_CritterNode, m_bone, 0x04), PMR_TS(Script_CritterNode, m_6, 0x06),
    PMR_TS(Script_CritterNode, m_8, 0x08), PMR_TO(Script_CritterNode, m_c, 0x0C), PMR_TS(Script_CritterNode, m_offset, 0x10),
    PMR_TACTS(Script_CritterNode, m_actions, 0x20), PMR_TS(Script_CritterNode, m_28, 0x28),
};
// Event 0x1D's pieces (r10_gs.cpp PieceDef / PieceRec): natively the offset keeps its 16-byte alignment; the slave
// list's flag word holds the piece's scale at run time.
constexpr PackField kPiece[] = {
    PMR_TP(Script_Piece, m_model, 0x00, Ptr, kRec_ShapeHeader, -1), PMR_TS(Script_Piece, m_spin, 0x04),
    PMR_TS(Script_Piece, m_c, 0x0C), PMR_TS(Script_Piece, m_offset, 0x10), PMR_TSLAVES(Script_Piece, m_slaves, 0x20),
    PMR_TS(Script_Piece, m_2c, 0x2C),
};
constexpr PackField kPieces[] = {
    PMR_TS(Script_Pieces, m_count, 0x00), PMR_TP(Script_Pieces, m_pieces, 0x04, PtrArray, kRec_Script_Piece, 0x00),
    PMR_TS(Script_Pieces, m_percent, 0x08), PMR_TS(Script_Pieces, m_centre, 0x09), PMR_TS(Script_Pieces, m_scaled, 0x0A),
    PMR_TS(Script_Pieces, m_done, 0x0B), PMR_TS(Script_Pieces, m_jitter, 0x0C), PMR_TS(Script_Pieces, m_scale, 0x10),
    PMR_TS(Script_Pieces, m_time, 0x14),
};
constexpr PackField kCritterDamageTrigger[] = {
    PMR_TS(Script_CritterDamageTrigger, m_kind, 0x00), PMR_TS(Script_CritterDamageTrigger, m_mode, 0x01),
    PMR_TS(Script_CritterDamageTrigger, m_2, 0x02), PMR_TS(Script_CritterDamageTrigger, m_count, 0x04),
    PMR_TS(Script_CritterDamageTrigger, m_value, 0x08), PMR_TACTS(Script_CritterDamageTrigger, m_actions, 0x0C),
};
constexpr PackField kCrSenseTrigger[] = {
    PMR_TS(Script_Cr_SenseTrigger, m_id, 0x00), PMR_TACTS(Script_Cr_SenseTrigger, m_on, 0x04),
    PMR_TACTS(Script_Cr_SenseTrigger, m_off, 0x0C),
};
constexpr PackField kCritter[] = {
    PMR_TS(Script_Critter, m_0, 0x00), PMR_TO(Script_Critter, m_4, 0x04), PMR_TO(Script_Critter, m_8, 0x08),
    PMR_TS(Script_Critter, m_c, 0x0C), PMR_TS(Script_Critter, m_varCount, 0x14),
    PMR_TP(Script_Critter, m_vars, 0x18, PtrArray, kRec_Script_CritterVariable, 0x14),
    PMR_TS(Script_Critter, m_timerCount, 0x1C),
    PMR_TP(Script_Critter, m_timers, 0x20, PtrArray, kRec_Script_Cr_Timer, 0x1C), PMR_TP(Script_Critter, m_targetInfo, 0x24, Ptr, kRec_Script_TargetInfo, -1), PMR_TS(Script_Critter, m_28, 0x28),
    PMR_TP(Script_Critter, m_surfaceScript, 0x44, Ptr, kRec_Script_SurfaceScript, -1), PMR_TS(Script_Critter, m_48, 0x48), PMR_TP(Script_Critter, m_wallHit, 0x6C, Ptr, kRec_Script_Cr_WallHit, -1),
    PMR_TS(Script_Critter, m_hashCount, 0x70), PMR_TP(Script_Critter, m_hashes, 0x74, Blob, -1, -1), PMR_TS(Script_Critter, m_78, 0x78),
    PMR_TS(Script_Critter, m_hasCollisionProperties, 0x7A), PMR_TS(Script_Critter, m_7b, 0x7B),
    PMR_TO(Script_Critter, m_flyer, 0x7C), PMR_TS(Script_Critter, m_80, 0x80), PMR_TS(Script_Critter, m_mass, 0x84), PMR_TS(Script_Critter, m_88, 0x88),
    PMR_TS(Script_Critter, m_nodeCount, 0x8C), PMR_TP(Script_Critter, m_90, 0x90, PtrArray, kRec_Script_CritterNode, 0x8C),
    PMR_TP(Script_Critter, m_collisionProperties, 0x94, Ptr, kRec_Script_CollisionProperties, -1), PMR_TS(Script_Critter, m_98, 0x98),
    PMR_TS(Script_Critter, m_endEventByVariable, 0x9A), PMR_TS(Script_Critter, m_endEventVariable, 0x9B),
    PMR_TS(Script_Critter, m_damageTriggerCount, 0x9C), PMR_TP(Script_Critter, m_damageTriggers, 0xA0, PtrArray, kRec_Script_CritterDamageTrigger, 0x9C),
    PMR_TS(Script_Critter, m_aimCount, 0xA4), PMR_TS(Script_Critter, m_a5, 0xA5), PMR_TP(Script_Critter, m_aims, 0xA8, Blob, -1, -1),
    PMR_TS(Script_Critter, m_senseCount, 0xAC),
    PMR_TP(Script_Critter, m_senses, 0xB0, PtrArray, kRec_Script_Cr_SenseTrigger, 0xAC), PMR_TS(Script_Critter, m_attachCount, 0xB4),
    PMR_TP(Script_Critter, m_attach, 0xB8, PtrArray, kRec_Script_Slave_ARRAY, 0xB4), PMR_TS(Script_Critter, m_bc, 0xBC), PMR_TO(Script_Critter, m_c0, 0xC0),
    PMR_TS(Script_Critter, m_teamCount, 0xC4), PMR_TP(Script_Critter, m_teamSlaves, 0xC8, PtrArray, kRec_Script_Slave_ARRAY, 0xC4),
    PMR_TS(Script_Critter, m_drawDistance, 0xCC), PMR_TS(Script_Critter, m_deathCount, 0xD0),
    PMR_TP(Script_Critter, m_death, 0xD4, PtrPtrArray, kRec_Script_EventSequence, 0xD0), PMR_TACTS(Script_Critter, m_deathActions, 0xD8),
    PMR_TS(Script_Critter, m_expiryCount, 0xE0),
    PMR_TP(Script_Critter, m_expiry, 0xE4, PtrPtrArray, kRec_Script_EventSequence, 0xE0),
    PMR_TS(Script_Critter, m_expiryByVariable, 0xE8), PMR_TS(Script_Critter, m_e9, 0xE9),
    PMR_TACTS(Script_Critter, m_expiryActions, 0xEC), PMR_TS(Script_Critter, m_stateCount, 0xF4),
    PMR_TP(Script_Critter, m_states, 0xF8, PtrArray, kRec_Script_Cr_State, 0xF4), PMR_TS(Script_Critter, m_fc, 0xFC),
};
constexpr PackField kTargetInfo[] = {
    PMR_TS(Script_TargetInfo, m_valid, 0x00), PMR_TS(Script_TargetInfo, m_1, 0x01),
    PMR_TP(Script_TargetInfo, m_attachment, 0x04, Blob, -1, -1),
};
constexpr PackField kDestructibleAnim[] = {
    PMR_TS(Script_DestructibleAnim, m_relative, 0x00), PMR_TS(Script_DestructibleAnim, m_1, 0x01),
    PMR_TS(Script_DestructibleAnim, m_positionCount, 0x04),
    PMR_TP(Script_DestructibleAnim, m_position, 0x08, PtrArray, kRec_Script_VectorKey, 0x04),
    PMR_TS(Script_DestructibleAnim, m_rotationCount, 0x0C),
    PMR_TP(Script_DestructibleAnim, m_rotation, 0x10, PtrArray, kRec_Script_VectorKey, 0x0C),
    PMR_TP(Script_DestructibleAnim, m_target, 0x14, Ptr, kRec_Script_TargetInfo, -1),
    PMR_TS(Script_DestructibleAnim, m_slaveCount, 0x18),
    PMR_TP(Script_DestructibleAnim, m_slaves, 0x1C, PtrArray, kRec_Script_Slave, 0x18),
};
constexpr PackField kDestructibleTeam[] = { PMR_TSLAVES(Script_DestructibleTeam, m_slaves, 0x00) };
constexpr PackField kDestructibleStage[] = {
    PMR_TS(Script_DestructibleStage, m_mode, 0x00), PMR_TS(Script_DestructibleStage, m_threshold, 0x04),
    PMR_TS(Script_DestructibleStage, m_slaveCount, 0x08),
    PMR_TP(Script_DestructibleStage, m_slaves, 0x0C, PtrArray, kRec_Script_Slave, 0x08),
};
// Script_Destructible::m_model by m_type (Thing_Destructible::Init_Internal: type 1 runs it as a motion slave).
int SelectDestructibleModel(const uint8_t* d, uint32_t size, uint32_t record, uint32_t target)
{
    return Rd8(d, size, record) == 1 ? kRec_Script_Motion : SelectModel(d, size, record, target);
}
constexpr PackField kDestructible[] = {
    PMR_TS(Script_Destructible, m_type, 0x00), PMR_TS(Script_Destructible, m_animated, 0x01),
    PMR_TS(Script_Destructible, m_2, 0x02),
    PMR_TSEL(Script_Destructible, m_model, 0x04, Ptr, SelectDestructibleModel, -1),
    PMR_TP(Script_Destructible, m_8, 0x08, Ptr, kRec_Gfx_AnimModelMaster, -1),
    PMR_TP(Script_Destructible, m_props, 0x0C, Ptr, kRec_Script_Physical_Properties, -1),
    PMR_TS(Script_Destructible, m_animCount, 0x10),
    PMR_TP(Script_Destructible, m_anims, 0x14, PtrArray, kRec_Script_DestructibleAnim, 0x10),
    PMR_TS(Script_Destructible, m_drawDistance, 0x18), PMR_TS(Script_Destructible, m_slaveCount, 0x1C),
    PMR_TP(Script_Destructible, m_20, 0x20, PtrArray, kRec_Script_Slave, 0x1C),
    PMR_TS(Script_Destructible, m_teamCount, 0x24),
    PMR_TP(Script_Destructible, m_teams, 0x28, PtrArray, kRec_Script_DestructibleTeam, 0x24),
    PMR_TS(Script_Destructible, m_stageCount, 0x2C),
    PMR_TP(Script_Destructible, m_stages, 0x30, PtrArray, kRec_Script_DestructibleStage, 0x2C),
    PMR_TP(Script_Destructible, m_target, 0x34, Ptr, kRec_Script_TargetInfo, -1),
    PMR_TP(Script_Destructible, m_destroyed, 0x38, Ptr, kRec_Script_Destructible, -1),
    PMR_TS(Script_Destructible, m_count, 0x3C), PMR_TS(Script_Destructible, m_maxCount, 0x40),
    PMR_TS(Script_Destructible, m_44, 0x44),
};

// Projectiles and blasts.
constexpr PackField kProjectileHit[] = {
    PMR_TP(Script_ProjectileHit, m_surface, 0x00, Blob, -1, -1), PMR_TS(Script_ProjectileHit, m_dir, 0x04),
    PMR_TS(Script_ProjectileHit, m_5, 0x05),
    PMR_TP(Script_ProjectileHit, m_thing, 0x08, Ptr, kRec_Script_EventSequence, -1),
    PMR_TS(Script_ProjectileHit, m_damage, 0x0C), PMR_TS(Script_ProjectileHit, m_damageRange, 0x10),
};
constexpr PackField kProjectileHole[] = {
    PMR_TS(Script_ProjectileHole, m_texture, 0x00), PMR_TS(Script_ProjectileHole, m_2, 0x02),
    PMR_TS(Script_ProjectileHole, m_flip, 0x04), PMR_TS(Script_ProjectileHole, m_mode, 0x05),
    PMR_TS(Script_ProjectileHole, m_6, 0x06), PMR_TS(Script_ProjectileHole, m_size, 0x08),
    PMR_TS(Script_ProjectileHole, m_sizeRange, 0x0C), PMR_TS(Script_ProjectileHole, m_life, 0x10),
    PMR_TS(Script_ProjectileHole, m_lifeRange, 0x14), PMR_TP(Script_ProjectileHole, m_color, 0x18, Blob, -1, -1),
};
constexpr PackField kProjectileShot[] = {
    PMR_TS(Script_ProjectileShot, m_range, 0x00), PMR_TS(Script_ProjectileShot, m_4, 0x04),
    PMR_TO(Script_ProjectileShot, m_trail, 0x08),
};
constexpr PackField kProjectile[] = {
    PMR_TS(Script_Projectile, m_flag27, 0x00), PMR_TS(Script_Projectile, m_kind, 0x01),
    PMR_TS(Script_Projectile, m_state, 0x02), PMR_TS(Script_Projectile, m_rotMode, 0x03),
    PMR_TS(Script_Projectile, m_life, 0x04), PMR_TS(Script_Projectile, m_lifeRange, 0x08),
    PMR_TS(Script_Projectile, m_damage, 0x0C), PMR_TS(Script_Projectile, m_damageRange, 0x10),
    PMR_TS(Script_Projectile, m_thrust, 0x14), PMR_TS(Script_Projectile, m_maxSpeed, 0x18),
    PMR_TS(Script_Projectile, m_bounce, 0x1C),
    PMR_TP(Script_Projectile, m_bounceThing, 0x20, Ptr, kRec_Script_EventSequence, -1),
    PMR_TP(Script_Projectile, m_targetInfo, 0x24, Ptr, kRec_Script_TargetInfo, -1), PMR_TS(Script_Projectile, m_mass, 0x28),
    PMR_TS(Script_Projectile, m_2c, 0x2C),
    PMR_TP(Script_Projectile, m_collision, 0x30, Ptr, kRec_Script_CollisionProperties, -1),
    PMR_TS(Script_Projectile, m_impulse, 0x34),
    PMR_TP(Script_Projectile, m_hitThing, 0x38, Ptr, kRec_Script_EventSequence, -1),
    PMR_TS(Script_Projectile, m_hitCount, 0x3C),
    PMR_TP(Script_Projectile, m_hits, 0x40, PtrArray, kRec_Script_ProjectileHit, 0x3C),
    PMR_TP(Script_Projectile, m_endThing, 0x44, Ptr, kRec_Script_EventSequence, -1),
    PMR_TS(Script_Projectile, m_trailMode, 0x48), PMR_TS(Script_Projectile, m_bulletHoles, 0x49),
    PMR_TS(Script_Projectile, m_aim, 0x4A), PMR_TS(Script_Projectile, m_4b, 0x4B),
    PMR_TP(Script_Projectile, m_trailThing, 0x4C, Ptr, kRec_Script_EventSequence, -1),
    PMR_TP(Script_Projectile, m_trail, 0x50, Blob, -1, -1),
    PMR_TP(Script_Projectile, m_hole, 0x54, Ptr, kRec_Script_ProjectileHole, -1),
    PMR_TP(Script_Projectile, m_shot, 0x58, Ptr, kRec_Script_ProjectileShot, -1),
    PMR_TS(Script_Projectile, m_5c, 0x5C), PMR_TS(Script_Projectile, m_slaveCount, 0x60),
    PMR_TP(Script_Projectile, m_slaves, 0x64, PtrArray, kRec_Script_Slave, 0x60),
    PMR_TS(Script_Projectile, m_proximityRadius, 0x68), PMR_TS(Script_Projectile, m_proximityPeriod, 0x6C),
};
constexpr PackField kFFEffect[] = {
    PMR_TS(Script_FFEffect, m_type, 0x00), PMR_TS(Script_FFEffect, m_1, 0x01),
    PMR_TP(Script_FFEffect, m_data, 0x04, Blob, -1, -1), PMR_TS(Script_FFEffect, m_duration, 0x08),
    PMR_TS(Script_FFEffect, m_a, 0x0A),
};
constexpr PackField kBlastFFEffect[] = {
    PMR_TP(Script_Blast_FFEffect, m_input, 0x00, Ptr, kRec_Script_FFEffect, -1), PMR_TS(Script_Blast_FFEffect, m_a, 0x04),
    PMR_TS(Script_Blast_FFEffect, m_b, 0x05), PMR_TS(Script_Blast_FFEffect, m_6, 0x06),
    PMR_TS(Script_Blast_FFEffect, m_time, 0x08),
};
constexpr PackField kBlastFFEffectArray[] = {
    PMR_TS(Script_Blast_FFEffect_ARRAY, m_count, 0x00),
    PMR_TP(Script_Blast_FFEffect_ARRAY, m_keys, 0x04, PtrArray, kRec_Script_Blast_FFEffect, 0x00),
};
constexpr PackField kBlastTargets[] = {
    PMR_TS(Script_BlastTargets, m_local, 0x00), PMR_TS(Script_BlastTargets, m_4, 0x04),
    PMR_TS(Script_BlastTargets, m_8, 0x08), PMR_TS(Script_BlastTargets, m_lineOfSight, 0x09),
    PMR_TS(Script_BlastTargets, m_a, 0x0A), PMR_TS(Script_BlastTargets, m_b, 0x0B),
    PMR_TSEL(Script_BlastTargets, m_c, 0x0C, Ptr, SelectBlastEvent, -1),
    PMR_TS(Script_BlastTargets, m_count, 0x10), PMR_TP(Script_BlastTargets, m_types, 0x14, Blob, -1, -1),
    PMR_TS(Script_BlastTargets, m_18, 0x18), PMR_TSLAVES(Script_BlastTargets, m_slaves, 0x1C),
};
constexpr PackField kEventVarOp[] = {
    PMR_TS(Script_EventVarOp, m_by, 0x00), PMR_TS(Script_EventVarOp, m_op, 0x01), PMR_TS(Script_EventVarOp, m_2, 0x02),
    PMR_TS(Script_EventVarOp, m_id, 0x04), PMR_TP(Script_EventVarOp, m_name, 0x08, Blob, -1, -1),
    PMR_TS(Script_EventVarOp, m_index, 0x0C), PMR_TS(Script_EventVarOp, m_value, 0x10),
};
constexpr PackField kEventHudOp[] = {
    PMR_TS(Script_EventHudOp, m_perOwner, 0x00), PMR_TS(Script_EventHudOp, m_hide, 0x01),
    PMR_TS(Script_EventHudOp, m_flag, 0x02), PMR_TS(Script_EventHudOp, m_3, 0x03),
    PMR_TP(Script_EventHudOp, m_interfaces[0], 0x04, Ptr, kRec_Script_Interface, -1),
    PMR_TP(Script_EventHudOp, m_interfaces[1], 0x08, Ptr, kRec_Script_Interface, -1),
    PMR_TP(Script_EventHudOp, m_interfaces[2], 0x0C, Ptr, kRec_Script_Interface, -1),
    // InterfacePlay's start data (r10_gs.cpp passes it on; InterfaceUpdateData reads it with the native layout, so as an
    // untyped target its counts / pointers were read from the file's 16 bytes and what follows them)
    PMR_TPV(Script_EventHudOp, m_10, 0x10, kRec_Script_Ele_InterfaceData),
};
constexpr PackField kTracer[] = {
    PMR_TS(Script_Tracer, m_type, 0x00), PMR_TS(Script_Tracer, m_maxCount, 0x01),
    PMR_TS(Script_Tracer, m_blendMode, 0x02), PMR_TS(Script_Tracer, m_axis, 0x03),
    PMR_TS(Script_Tracer, m_lifetime, 0x04), PMR_TS(Script_Tracer, m_frameCount, 0x08),
    PMR_TP(Script_Tracer, m_frames, 0x0C, Blob, -1, -1), PMR_TS(Script_Tracer, m_10, 0x10),
    PMR_TS(Script_Tracer, m_u, 0x14), PMR_TS(Script_Tracer, m_length, 0x18), PMR_TS(Script_Tracer, m_growth, 0x1C),
    PMR_TS(Script_Tracer, m_startCount, 0x20),
    PMR_TP(Script_Tracer, m_start, 0x24, PtrArray, kRec_Script_ColorKey, 0x20),
    PMR_TS(Script_Tracer, m_endCount, 0x28),
    PMR_TP(Script_Tracer, m_end, 0x2C, PtrArray, kRec_Script_ColorKey, 0x28),
    PMR_TS(Script_Tracer, m_width, 0x30), PMR_TS(Script_Tracer, m_endWidth, 0x34),
};
constexpr PackField kBlipKey[] = {
    PMR_TS(Script_Radar_Blip_Key, m_char, 0x00), PMR_TS(Script_Radar_Blip_Key, m_1, 0x01),
    PMR_TS(Script_Radar_Blip_Key, m_before, 0x04), PMR_TS(Script_Radar_Blip_Key, m_after, 0x08),
};
constexpr PackField kBlipFont[] = {
    PMR_TS(Script_Radar_Blip_Font, m_texture, 0x00), PMR_TS(Script_Radar_Blip_Font, m_2, 0x02),
    PMR_TS(Script_Radar_Blip_Font, m_width, 0x08), PMR_TS(Script_Radar_Blip_Font, m_height, 0x09),
    PMR_TS(Script_Radar_Blip_Font, m_count, 0x0A), PMR_TS(Script_Radar_Blip_Font, m_b, 0x0B),
    PMR_TS(Script_Radar_Blip_Font, m_spacing, 0x0C), PMR_TS(Script_Radar_Blip_Font, m_10, 0x10),
    PMR_TP(Script_Radar_Blip_Font, m_size, 0x1C, Blob, -1, -1), PMR_TS(Script_Radar_Blip_Font, m_numKeys, 0x20),
    PMR_TP(Script_Radar_Blip_Font, m_keys, 0x24, PtrArray, kRec_Script_Radar_Blip_Key, 0x20),
};
constexpr PackField kBlipLabel[] = {
    PMR_TP(Script_Radar_Blip_Label, m_font, 0x00, Ptr, kRec_Script_Radar_Blip_Font, -1),
    PMR_TS(Script_Radar_Blip_Label, m_blend, 0x04), PMR_TS(Script_Radar_Blip_Label, m_5, 0x05),
    PMR_TS(Script_Radar_Blip_Label, m_sx, 0x08), PMR_TS(Script_Radar_Blip_Label, m_sy, 0x0C),
    PMR_TS(Script_Radar_Blip_Label, m_x, 0x10), PMR_TS(Script_Radar_Blip_Label, m_y, 0x14),
    PMR_TP(Script_Radar_Blip_Label, m_color, 0x18, Blob, -1, -1),
    PMR_TP(Script_Radar_Blip_Label, m_colors, 0x1C, Blob, -1, -1),
};
// The tag label: +0x18 counts the colours at +0x1C.
constexpr PackField kBlipTagLabel[] = {
    PMR_TP(Script_Radar_Blip_Label, m_font, 0x00, Ptr, kRec_Script_Radar_Blip_Font, -1),
    PMR_TS(Script_Radar_Blip_Label, m_blend, 0x04), PMR_TS(Script_Radar_Blip_Label, m_5, 0x05),
    PMR_TS(Script_Radar_Blip_Label, m_sx, 0x08), PMR_TS(Script_Radar_Blip_Label, m_sy, 0x0C),
    PMR_TS(Script_Radar_Blip_Label, m_x, 0x10), PMR_TS(Script_Radar_Blip_Label, m_y, 0x14),
    PMR_TS(Script_Radar_Blip_Label, m_count, 0x18), PMR_TP(Script_Radar_Blip_Label, m_colors, 0x1C, Blob, -1, -1),
};
constexpr PackField kBlipBar[] = {
    PMR_TS(Script_Radar_Blip_Bar, m_tex, 0x00), PMR_TS(Script_Radar_Blip_Bar, m_blend, 0x04),
    PMR_TS(Script_Radar_Blip_Bar, m_vertical, 0x05), PMR_TS(Script_Radar_Blip_Bar, m_6, 0x06),
    PMR_TP(Script_Radar_Blip_Bar, m_fill, 0x08, Blob, -1, -1), PMR_TP(Script_Radar_Blip_Bar, m_back, 0x0C, Blob, -1, -1),
    PMR_TS(Script_Radar_Blip_Bar, m_w, 0x10), PMR_TS(Script_Radar_Blip_Bar, m_h, 0x14),
    PMR_TS(Script_Radar_Blip_Bar, m_x, 0x18), PMR_TS(Script_Radar_Blip_Bar, m_y, 0x1C),
};
constexpr PackField kBlipDisplay[] = {
    PMR_TS(Script_Radar_Blip_ReticuleDisplay, m_tex, 0x00), PMR_TS(Script_Radar_Blip_ReticuleDisplay, m_blend, 0x04),
    PMR_TS(Script_Radar_Blip_ReticuleDisplay, m_firstFrame, 0x05),
    PMR_TS(Script_Radar_Blip_ReticuleDisplay, m_lastFrame, 0x06),
    PMR_TS(Script_Radar_Blip_ReticuleDisplay, m_needVisible, 0x07),
    PMR_TP(Script_Radar_Blip_ReticuleDisplay, m_color, 0x08, Blob, -1, -1),
    PMR_TS(Script_Radar_Blip_ReticuleDisplay, m_frameTime, 0x0C), PMR_TS(Script_Radar_Blip_ReticuleDisplay, m_size, 0x10),
    PMR_TS(Script_Radar_Blip_ReticuleDisplay, m_d, 0x14), PMR_TS(Script_Radar_Blip_ReticuleDisplay, m_needHidden, 0x24),
    PMR_TS(Script_Radar_Blip_ReticuleDisplay, m_edge, 0x25), PMR_TS(Script_Radar_Blip_ReticuleDisplay, m_hasDist, 0x26),
    PMR_TS(Script_Radar_Blip_ReticuleDisplay, m_extra, 0x27),
    PMR_TP(Script_Radar_Blip_ReticuleDisplay, m_dist, 0x28, Ptr, kRec_Script_Radar_Blip_Label, -1),
    PMR_TSEL(Script_Radar_Blip_ReticuleDisplay, m_bar, 0x2C, Ptr, SelectBlipExtra, -1),
    PMR_TS(Script_Radar_Blip_ReticuleDisplay, m_hasTag, 0x30), PMR_TS(Script_Radar_Blip_ReticuleDisplay, m_31, 0x31),
    PMR_TP(Script_Radar_Blip_ReticuleDisplay, m_tag, 0x34, Ptr, kRec_Script_Radar_Blip_TagLabel, -1),
};
constexpr PackField kBlipDisplayArray[] = {
    PMR_TS(Script_Radar_Blip_ReticuleDisplay_ARRAY, m_count, 0x00),
    PMR_TP(Script_Radar_Blip_ReticuleDisplay_ARRAY, m_displays, 0x04, PtrArray, kRec_Script_Radar_Blip_ReticuleDisplay,
           0x00),
    PMR_TS(Script_Radar_Blip_ReticuleDisplay_ARRAY, m_mode, 0x08), PMR_TS(Script_Radar_Blip_ReticuleDisplay_ARRAY, m_flat, 0x09),
    PMR_TS(Script_Radar_Blip_ReticuleDisplay_ARRAY, m_kind, 0x0A), PMR_TS(Script_Radar_Blip_ReticuleDisplay_ARRAY, m_fade, 0x0B),
    PMR_TP(Script_Radar_Blip_ReticuleDisplay_ARRAY, m_second, 0x0C, Ptr, kRec_Script_Radar_Blip_ReticuleSet, -1),
    PMR_TP(Script_Radar_Blip_ReticuleDisplay_ARRAY, m_fadeTimes, 0x10, Blob, -1, -1),
    PMR_TS(Script_Radar_Blip_ReticuleDisplay_ARRAY, m_facing, 0x14), PMR_TS(Script_Radar_Blip_ReticuleDisplay_ARRAY, m_15, 0x15),
};
constexpr PackField kBlipSet[] = {
    PMR_TS(Script_Radar_Blip_ReticuleSet, m_count, 0x00),
    PMR_TP(Script_Radar_Blip_ReticuleSet, m_displays, 0x04, PtrArray, kRec_Script_Radar_Blip_ReticuleDisplay, 0x00),
    PMR_TS(Script_Radar_Blip_ReticuleSet, m_mode, 0x08), PMR_TS(Script_Radar_Blip_ReticuleSet, m_flat, 0x09),
    PMR_TS(Script_Radar_Blip_ReticuleSet, m_kind, 0x0A), PMR_TS(Script_Radar_Blip_ReticuleSet, m_fade, 0x0B),
    PMR_TP(Script_Radar_Blip_ReticuleSet, m_second, 0x0C, Ptr, kRec_Script_Radar_Blip_ReticuleSet, -1),
};
constexpr PackField kBlipPart[] = {
    PMR_TS(Script_Radar_Blip_Part, m_tex, 0x00), PMR_TS(Script_Radar_Blip_Part, m_blend, 0x04),
    PMR_TS(Script_Radar_Blip_Part, m_first, 0x05), PMR_TS(Script_Radar_Blip_Part, m_last, 0x06),
    PMR_TS(Script_Radar_Blip_Part, m_7, 0x07), PMR_TP(Script_Radar_Blip_Part, m_color, 0x08, Blob, -1, -1),
    PMR_TS(Script_Radar_Blip_Part, m_frameTime, 0x0C), PMR_TS(Script_Radar_Blip_Part, m_size, 0x10),
    PMR_TP(Script_Radar_Blip_Part, m_14, 0x14, Opaque, -1, -1), PMR_TS(Script_Radar_Blip_Part, m_first2, 0x18),
    PMR_TS(Script_Radar_Blip_Part, m_last2, 0x19), PMR_TS(Script_Radar_Blip_Part, m_1a, 0x1A),
    PMR_TS(Script_Radar_Blip_Part, m_frameTime2, 0x1C),
};
constexpr PackField kBlip[] = {
    PMR_TS(Script_Radar_Blip, m_0, 0x00), PMR_TS(Script_Radar_Blip, m_on, 0x03),
    PMR_TP(Script_Radar_Blip, m_partA, 0x04, Ptr, kRec_Script_Radar_Blip_Part, -1),
    PMR_TP(Script_Radar_Blip, m_partB, 0x08, Ptr, kRec_Script_Radar_Blip_Part, -1),
    PMR_TP(Script_Radar_Blip, m_reticule, 0x0C, Ptr, kRec_Script_Radar_Blip_ReticuleDisplay_ARRAY, -1),
};
constexpr PackField kLightningTarget[] = {
    PMR_TS(Script_LightningTarget, m_retargetTime, 0x00),
    PMR_TP(Script_LightningTarget, m_selection, 0x04, Ptr, kRec_Script_TargetSelection, -1),
};
constexpr PackField kLightningDirection[] = {
    PMR_TS(Script_LightningDirection, m_length, 0x00), PMR_TS(Script_LightningDirection, m_lengthRange, 0x04),
    PMR_TP(Script_LightningDirection, m_angles, 0x08, Blob, -1, -1),
};
constexpr PackField kLightning[] = {
    PMR_TS(Script_Lightning, m_mode, 0x00), PMR_TS(Script_Lightning, m_branchCount, 0x01),
    PMR_TS(Script_Lightning, m_branchChance, 0x02), PMR_TS(Script_Lightning, m_targetMode, 0x03),
    PMR_TS(Script_Lightning, m_lifeTime, 0x04), PMR_TP(Script_Lightning, m_color0, 0x08, Blob, -1, -1),
    PMR_TP(Script_Lightning, m_color1, 0x0C, Blob, -1, -1), PMR_TS(Script_Lightning, m_texture, 0x10),
    PMR_TS(Script_Lightning, m_width0, 0x14), PMR_TS(Script_Lightning, m_width1, 0x18),
    PMR_TS(Script_Lightning, m_regenerateTime, 0x1C), PMR_TS(Script_Lightning, m_spread, 0x20),
    PMR_TSEL(Script_Lightning, m_target, 0x24, Ptr, SelectLightningTarget, -1),
};
constexpr PackField kBlastLight[] = {
    PMR_TS(Script_BlastLight, m_count, 0x00),
    PMR_TP(Script_BlastLight, m_keys, 0x04, PtrArray, kRec_Script_ColorKey, 0x00),
    PMR_TS(Script_BlastLight, m_index, 0x08), PMR_TS(Script_BlastLight, m_9, 0x09),
};
constexpr PackField kBlast[] = {
    PMR_TS(Script_Blast, m_0, 0x00), PMR_TP(Script_Blast, m_targets, 0x04, Ptr, kRec_Script_BlastTargets, -1),
    PMR_TS(Script_Blast, m_8, 0x08), PMR_TP(Script_Blast, m_light, 0x0C, Ptr, kRec_Script_BlastLight, -1),
    PMR_TS(Script_Blast, m_duration, 0x10),
    PMR_TP(Script_Blast, m_amp, 0x14, Ptr, kRec_Script_F32Key_ARRAY, -1), PMR_TS(Script_Blast, m_18, 0x18),
    PMR_TP(Script_Blast, m_ff, 0x1C, Ptr, kRec_Script_Blast_FFEffect_ARRAY, -1), PMR_TS(Script_Blast, m_20, 0x20),
    PMR_TP(Script_Blast, m_range, 0x24, Blob, -1, -1), PMR_TS(Script_Blast, m_mode, 0x28),
    PMR_TS(Script_Blast, m_29, 0x29), PMR_TS(Script_Blast, m_2c, 0x2C),
};

// Collision / surface / physical properties.
constexpr PackField kCollisionFilter[] = {
    PMR_TS(Script_CollisionFilter, m_weCount, 0x00), PMR_TP(Script_CollisionFilter, m_we, 0x04, Blob, -1, -1),
    PMR_TS(Script_CollisionFilter, m_usCount, 0x08), PMR_TP(Script_CollisionFilter, m_us, 0x0C, Blob, -1, -1),
};
constexpr PackField kCollisionShape[] = {
    PMR_TS(Script_CollisionShape, m_0, 0x00), PMR_TS(Script_CollisionShape, m_type, 0x01),
    PMR_TS(Script_CollisionShape, m_2, 0x02), PMR_TS(Script_CollisionShape, m_4, 0x04),
    PMR_TP(Script_CollisionShape, m_8, 0x08, Blob, -1, -1), 
    // m_c: the shape's surface (CollisionInfo::m_60, read as a Script_SurfaceScript by Kart_SuspStep); a value or a pointer.
    PMR_TPV(Script_CollisionShape, m_c, 0x0C, kRec_Script_SurfaceScript),
    PMR_TS(Script_CollisionShape, m_scale, 0x10), PMR_TO(Script_CollisionShape, m_14, 0x14),
};
constexpr PackField kCollisionGroup[] = {
    PMR_TP(Script_CollisionGroup, m_filter, 0x00, Ptr, kRec_Script_CollisionFilter, -1),
    PMR_TS(Script_CollisionGroup, m_count, 0x04),
    PMR_TP(Script_CollisionGroup, m_shapes, 0x08, PtrArray, kRec_Script_CollisionShape, 0x04),
};
constexpr PackField kCollisionNode[] = {
    PMR_TP(Script_CollisionNode, m_filter, 0x00, Ptr, kRec_Script_CollisionFilter, -1),
    PMR_TS(Script_CollisionNode, m_count, 0x04),
    PMR_TP(Script_CollisionNode, m_groups, 0x08, PtrArray, kRec_Script_CollisionGroup, 0x04),
};
constexpr PackField kCollisionProperties[] = {
    PMR_TS(Script_CollisionProperties, m_size, 0x00),
    PMR_TP(Script_CollisionProperties, m_extents, 0x04, Blob, -1, -1),
    PMR_TP(Script_CollisionProperties, m_first, 0x08, Ptr, kRec_Script_CollisionNode, -1),
    PMR_TP(Script_CollisionProperties, m_last, 0x0C, Ptr, kRec_Script_CollisionNode, -1),
};
constexpr PackField kSurfaceScript[] = {
    PMR_TS(Script_SurfaceScript, m_0, 0x00), PMR_TS(Script_SurfaceScript, m_friction, 0x04),
    PMR_TS(Script_SurfaceScript, m_restitution, 0x08), PMR_TS(Script_SurfaceScript, m_c, 0x0C),
    PMR_TS(Script_SurfaceScript, m_10, 0x10), PMR_TO(Script_SurfaceScript, m_18, 0x18),
    // m_1c: the effect Kart_SuspStep.cpp hands Thing_EventSequence (as an untyped target it stayed in the file layout).
    PMR_TPV(Script_SurfaceScript, m_1c, 0x1C, kRec_Script_EventSequence), PMR_TS(Script_SurfaceScript, m_20, 0x20),
    PMR_TP(Script_SurfaceScript, m_24, 0x24, Ptr, kRec_Script_EventSequence, -1),
    PMR_TS(Script_SurfaceScript, m_28, 0x28), PMR_TS(Script_SurfaceScript, m_fxCount, 0x3C),
    PMR_TP(Script_SurfaceScript, m_fx, 0x40, PtrPtrArray, kRec_Script_EventSequence, 0x3C),
    PMR_TS(Script_SurfaceScript, m_44, 0x44),
    PMR_TP(Script_SurfaceScript, m_sound, 0x4C, Ptr, kRec_Script_Sound, -1),
    // m_50 / m_54: Kart_SuspStep's surface sound (Thing_SoundSequence_Play) and force-feedback effect (PlayFFEffect).
    PMR_TPV(Script_SurfaceScript, m_50, 0x50, kRec_Script_Sound_Sequence),
    PMR_TPV(Script_SurfaceScript, m_54, 0x54, kRec_Script_FFEffect), PMR_TS(Script_SurfaceScript, m_58, 0x58),
};
constexpr PackField kPhysicalEvents[] = {
    PMR_TP(Script_PhysicalEvents, m_0, 0x00, Ptr, kRec_Script_EventSequence, -1),
    PMR_TO(Script_PhysicalEvents, m_4[0], 0x04), PMR_TO(Script_PhysicalEvents, m_4[1], 0x08),
    PMR_TO(Script_PhysicalEvents, m_4[2], 0x0C),
};
constexpr PackField kOuterBox[] = {
    PMR_TS(Script_OuterBox, m_min, 0x00), PMR_TS(Script_OuterBox, m_max, 0x10), PMR_TS(Script_OuterBox, m_radius, 0x20),
    PMR_TS(Script_OuterBox, m_24, 0x24), PMR_TO(Script_OuterBox, m_obox, 0x28),
};
// Script_Physical_Properties::m_shapeData by m_collisionType (Thing_Destructible::Init_Internal): 8 the outer box (the
// game writes its oriented box into it, so it needs a native record); 1 / 6 a ConvexHull (followed as bytes).
int SelectShapeData(const uint8_t* d, uint32_t size, uint32_t record, uint32_t)
{
    return Rd8(d, size, record + 0xC) == 8 ? kRec_Script_OuterBox : -1;
}
constexpr PackField kPhysicalProperties[] = {
    PMR_TS(Script_Physical_Properties, m_hitPoints, 0x00), PMR_TS(Script_Physical_Properties, m_armour, 0x04),
    PMR_TS(Script_Physical_Properties, m_lifeTime, 0x08), PMR_TS(Script_Physical_Properties, m_collisionType, 0x0C),
    PMR_TS(Script_Physical_Properties, m_destructible, 0x0D), PMR_TS(Script_Physical_Properties, m_e, 0x0E),
    PMR_TP(Script_Physical_Properties, m_boundingBox, 0x10, Blob, -1, -1),
    PMR_TSEL(Script_Physical_Properties, m_shapeData, 0x14, Ptr, SelectShapeData, -1), PMR_TS(Script_Physical_Properties, m_radius, 0x18),
    PMR_TP(Script_Physical_Properties, m_collisionProperties, 0x1C, Ptr, kRec_Script_CollisionProperties, -1),
    PMR_TS(Script_Physical_Properties, m_mass, 0x20), PMR_TS(Script_Physical_Properties, m_gravity, 0x24),
    PMR_TS(Script_Physical_Properties, m_angularDrag, 0x28),
    PMR_TP(Script_Physical_Properties, m_surfaceScript, 0x2C, Ptr, kRec_Script_SurfaceScript, -1),
    PMR_TS(Script_Physical_Properties, m_inertia, 0x30), PMR_TS(Script_Physical_Properties, m_3c, 0x3C),
    PMR_TP(Script_Physical_Properties, m_44, 0x44, Ptr, kRec_Script_PhysicalEvents, -1), PMR_TS(Script_Physical_Properties, m_debrisCount, 0x48),
    PMR_TP(Script_Physical_Properties, m_debris, 0x4C, Blob, -1, -1),
};

#define PMR_TR(T, f, fileSize) \
    { #T, fileSize, (uint32_t)sizeof(T), (uint32_t)alignof(T), f, (int)(sizeof(f) / sizeof(f[0])) }

constexpr PackRecordType kTypes[kRec_ThingEnd - kRec_ThingBase] = {
    PMR_TR(Script_Slave_ARRAY, kSlaveArray, 0x0C),
    PMR_TR(Script_Slave, kSlave, 0x40),
    PMR_TR(Script_Motion_Thing, kMotionThing, 0x08),
    PMR_TR(Script_Motion, kMotion, 0x50),
    PMR_TR(Script_Event, kEvent, 0x10),
    PMR_TR(Script_EventSequence, kEventSequence, 0x08),
    PMR_TR(Script_Cmd_Advanced, kCmdAdvanced, 0x38),
    PMR_TR(Script_DirVelocity, kDirVelocity, 0x10),
    PMR_TR(Script_PlaceDesc, kPlaceDesc, 0x08),
    PMR_TR(Script_EventSound, kEventSound, 0x1C),
    PMR_TR(Script_KartItem, kKartItem, 0x1C),
    PMR_TR(Script_ItemOddsChoice, kOddsChoice, 0x0C),
    PMR_TR(Script_ItemOddsRow, kOddsRow, 0x1C),
    PMR_TR(Script_ItemOdds, kOdds, 0x10),
    PMR_TR(Script_ItemCounter, kItemCounter, 0x08),
    PMR_TR(Script_ItemHealth, kItemHealth, 0x08),
    PMR_TR(Script_ItemStatus, kItemStatus, 0x10),
    PMR_TR(Script_ItemStatusRef, kItemStatusRef, 0x04),
    PMR_TR(Script_Item, kItem, 0x70),
    PMR_TR(Script_Cr_State, kCrState, 0x24),
    PMR_TR(Script_Critter, kCritter, 0x100),
    PMR_TR(Script_DestructibleAnim, kDestructibleAnim, 0x20),
    PMR_TR(Script_Destructible, kDestructible, 0x50),
    PMR_TR(Script_TargetType, kTargetType, 0x08),
    PMR_TR(Script_TargetSelection, kTargetSelection, 0x24),
    PMR_TR(Script_Cr_Action_ARRAY, kCrActionArray, 0x08),
    PMR_TR(Script_Cr_Action, kCrAction, 0x0C),
    PMR_TR(Script_Cr_TargetSlaves, kCrTargetSlaves, 0x10),
    PMR_TR(Script_Cr_Damage, kCrDamage, 0x0C),
    PMR_TR(Script_Cr_CodeMath, kCrCodeMath, 0x10),
    PMR_TR(Script_Cr_Forward, kCrForward, 0x0C),
    PMR_TR(Script_Cr_Condition, kCrCondition, 0x08),
    PMR_TR(Script_Cr_TargetCondition, kCrTargetCondition, 0x08),
    PMR_TR(Script_Cr_CodeCompare, kCrCodeCompare, 0x0C),
    PMR_TR(Script_Cr_Step, kCrStep, 0x50),
    PMR_TR(Script_Cr_WallHit, kCrWallHit, 0x0C),
    PMR_TR(Script_TargetThing, kTargetThing, 0x10),
    PMR_TR(Script_Attach, kAttach, 0x3C),
    PMR_TR(Script_ParticlePointSet, kParticlePointSet, 0x08),
    PMR_TR(Script_ParticleMeshInfo, kParticleMeshInfo, 0x44),
    PMR_TR(Script_ParticleSpriteInfo, kParticleSpriteInfo, 0x48),
    PMR_TR(Script_Particle, kParticle, 0x30),
    PMR_TR(Script_Emitter, kEmitter, 0x24),
    PMR_TR(Script_CollisionFilter, kCollisionFilter, 0x10),
    PMR_TR(Script_CollisionShape, kCollisionShape, 0x18),
    PMR_TR(Script_CollisionGroup, kCollisionGroup, 0x0C),
    PMR_TR(Script_CollisionNode, kCollisionNode, 0x0C),
    PMR_TR(Script_CollisionProperties, kCollisionProperties, 0x10),
    PMR_TR(Script_SurfaceScript, kSurfaceScript, 0x80),
    PMR_TR(Script_Physical_Properties, kPhysicalProperties, 0x50),
    PMR_TR(Script_ProjectileHit, kProjectileHit, 0x14),
    PMR_TR(Script_ProjectileHole, kProjectileHole, 0x1C),
    PMR_TR(Script_ProjectileShot, kProjectileShot, 0x0C),
    PMR_TR(Script_Projectile, kProjectile, 0x70),
    PMR_TR(Script_FFEffect, kFFEffect, 0x0C),
    PMR_TR(Script_Blast_FFEffect, kBlastFFEffect, 0x0C),
    PMR_TR(Script_Blast_FFEffect_ARRAY, kBlastFFEffectArray, 0x08),
    PMR_TR(Script_BlastTargets, kBlastTargets, 0x28),
    PMR_TR(Script_BlastLight, kBlastLight, 0x0C),
    PMR_TR(Script_Blast, kBlast, 0x30),
    PMR_TR(Gfx::AnimModelMaster, kAnimModelMaster, 0x14),
    PMR_TR(Script_MotionModel, kMotionModel, 0x08),
    PMR_TR(Script_MotionModelSet, kMotionModelSet, 0x14),
    PMR_TR(Script_EventHudOp, kEventHudOp, 0x14),
    PMR_TR(Script_Tracer, kTracer, 0x38),
    PMR_TR(Script_Radar_Blip_Key, kBlipKey, 0x0C),
    PMR_TR(Script_Radar_Blip_Font, kBlipFont, 0x28),
    PMR_TR(Script_Radar_Blip_Label, kBlipLabel, 0x20),
    PMR_TR(Script_Radar_Blip_Bar, kBlipBar, 0x20),
    PMR_TR(Script_Radar_Blip_ReticuleDisplay, kBlipDisplay, 0x38),
    PMR_TR(Script_Radar_Blip_ReticuleDisplay_ARRAY, kBlipDisplayArray, 0x18),
    PMR_TR(Script_Radar_Blip_Part, kBlipPart, 0x20),
    PMR_TR(Script_Radar_Blip, kBlip, 0x10),
    PMR_TR(Script_LightningTarget, kLightningTarget, 0x08),
    PMR_TR(Script_LightningDirection, kLightningDirection, 0x0C),
    PMR_TR(Script_Lightning, kLightning, 0x28),
    { "Script_Radar_Blip_Label (tag)", 0x20, (uint32_t)sizeof(Script_Radar_Blip_Label),
      (uint32_t)alignof(Script_Radar_Blip_Label), kBlipTagLabel, (int)(sizeof(kBlipTagLabel) / sizeof(kBlipTagLabel[0])) },
    PMR_TR(Script_Radar_Blip_ReticuleSet, kBlipSet, 0x10),
    PMR_TR(Script_TargetInfo, kTargetInfo, 0x08),
    PMR_TR(Script_DestructibleTeam, kDestructibleTeam, 0x0C),
    PMR_TR(Script_DestructibleStage, kDestructibleStage, 0x10),
    PMR_TR(Script_PhysicalEvents, kPhysicalEvents, 0x10),
    PMR_TR(Script_OuterBox, kOuterBox, 0x2C),
    PMR_TR(Script_CritterVariable, kCritterVariable, 0x18),
    PMR_TR(Script_CritterVariable_TacVariable, kCritterTacVariable, 0x10),
    PMR_TR(Script_CritterVariable_Operator_ARRAY, kCritterOperatorArray, 0x08),
    PMR_TR(Script_Cr_TimerCond, kCrTimerCond, 0x08),
    PMR_TR(Script_Cr_Timer, kCrTimer, 0x18),
    PMR_TR(Script_Cr_SenseTrigger, kCrSenseTrigger, 0x14),
    PMR_TR(Script_ParticleLineInfo, kParticleLineInfo, 0x1C),
    PMR_TR(Script_EventVarOp, kEventVarOp, 0x14),
    PMR_TR(Script_CritterNode, kCritterNode, 0x30),
    PMR_TR(Script_CritterDamageTrigger, kCritterDamageTrigger, 0x14),
    PMR_TR(Script_Piece, kPiece, 0x30),
    PMR_TR(Script_Pieces, kPieces, 0x1C),
    PMR_TR(Script_ItemSprite, kItemSprite, 0x14),
    PMR_TR(Script_Cr_KartEffect, kCrKartEffect, 0x08),
    PMR_TR(Script_Cr_KartEffect6, kCrKartEffect6, 0x0C),
    PMR_TR(Script_Cr_Lerp, kCrLerp, 0x0C),
    PMR_TR(Script_Cr_LerpVector, kCrLerpVector, 0x10),
};

constexpr bool CheckAll()
{
    for (const PackRecordType& t : kTypes)
        if (!CheckPackRecordType(t))
            return false;
    return true;
}
static_assert(CheckAll(), "thing pack schema does not match the record definitions");

constexpr PackRecordTable kTable = { kRec_ThingBase, kRec_ThingEnd - kRec_ThingBase, kTypes };

} // namespace

const PackRecordTable& ThingRecordTable()
{
    return kTable;
}

} } }
