// The script records of the pack schema: one line per member of each record in the decomp's
// include/pmr/PackRecords_Script.h, in member order, with the 32-bit file offset (the `// 0x..` of the definition).
// Same rules as PackSchema.cpp: compiled for a 32-bit target, every native offset and size must equal the file's
// (CheckPackRecordType).
//
// Discriminated members (a `void*` whose record type depends on a value of the same record) have a select function
// (PackField::select); a value without a case is followed like Opaque.
#include "port/PackSchema_Script.h"
#include "port/PackSchema_Thing.h"

#include <cstddef>

#include "content/Pack.h"
#include "pmr/DataPack.h"
// pmr/GfxAnim.h's AnimNode has an anonymous struct in a union (MSVC style, as the decomp writes it); -Wpedantic
// flags it (clang, gcc). The header is the matching build's, so the warning is silenced here, not there.
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wgnu-anonymous-struct"
#pragma clang diagnostic ignored "-Wnested-anon-types"
#elif defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wpedantic"
#endif
#include "pmr/GfxAnim.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#elif defined(__GNUC__)
#pragma GCC diagnostic pop
#endif
#include "pmr/PackRecords.h"
#include "pmr/PackRecords_Thing.h"

namespace pmr { namespace enh { namespace port {

namespace {

#define PMR_SS(T, m, off) \
    { #m, off, (uint32_t)sizeof(((T*)nullptr)->m), (uint32_t)offsetof(T, m), (uint32_t)sizeof(((T*)nullptr)->m), \
      FieldKind::Scalar, -1, -1, nullptr }
#define PMR_SP(T, m, off, kind, target, countOff) \
    { #m, off, 4u, (uint32_t)offsetof(T, m), (uint32_t)sizeof(((T*)nullptr)->m), FieldKind::kind, target, countOff, \
      nullptr }
#define PMR_SSEL(T, m, off, kind, select, countOff) \
    { #m, off, 4u, (uint32_t)offsetof(T, m), (uint32_t)sizeof(((T*)nullptr)->m), FieldKind::kind, -1, countOff, \
      select }
// A pointer-or-value member (PackField::valueElements on a Ptr): a word that is not relocated is a value.
#define PMR_SPV(T, m, off, target) \
    { #m, off, 4u, (uint32_t)offsetof(T, m), (uint32_t)sizeof(((T*)nullptr)->m), FieldKind::Ptr, target, -1, \
      nullptr, true }
#define PMR_SR(T, f, fileSize) \
    { #T, fileSize, (uint32_t)sizeof(T), (uint32_t)alignof(T), f, (int)(sizeof(f) / sizeof(f[0])) }

// The discriminator: `n` bytes (1, 2 or 4) at data offset `o`, little-endian; ~0 outside the data.
uint32_t Disc(const uint8_t* d, uint32_t size, uint32_t o, uint32_t n)
{
    if ((uint64_t)o + n > size)
        return ~0u;
    return n == 1 ? d[o] : n == 2 ? content::Le16(d + o) : content::Le32(d + o);
}

// Gfx::AnimationData::m_remap / m_compound by m_type (Gfx::AnimExtractKeyFrame 0x004BDC00): 5 = compound linear fixed.
int Select_AnimationData_remap(const uint8_t* d, uint32_t size, uint32_t record, uint32_t)
{
    // Type 5: the fixed-point tracks; type 1 with flag 0x80: the pose remap (pmr/GfxAnim.h). Otherwise the word is
    // not read (a value in two FTa clips: the field is pointer-or-value).
    uint32_t type = Disc(d, size, record, 4);
    if (type == 5)
        return kRec_Gfx_AnimCompoundLinearFixed;
    return type == 1 && (Disc(d, size, record + 4, 4) & 0x80) ? (int)kRec_Gfx_AnimRemap : -1;
}

// Script_Variable::m_payload by the 1-byte value at +0x4.
int Select_Script_Variable_payload(const uint8_t* d, uint32_t size, uint32_t record, uint32_t)
{
    switch (Disc(d, size, record + 0x4, 1)) {
    case 1: return kRec_Script_CodeQuery;
    case 5: return kRec_Script_VarPair;
    case 7: return kRec_Script_VarPair;
    case 8: return kRec_Script_VarOps;
    default: return -1;
    }
}

// Script_Ele_Op::m_arg by the 2-byte value at +0x4.
int Select_Script_Ele_Op_arg(const uint8_t* d, uint32_t size, uint32_t record, uint32_t)
{
    switch (Disc(d, size, record + 0x4, 2)) {
    case 0: return kRec_Script_VarOp;
    case 1: return kRec_Script_Ele_SoundOp;
    case 3: return kRec_Script_Sound_Sequence;
    case 100: return kRec_Script_Interface;
    case 101: return kRec_Script_Interface;
    default: return -1;
    }
}

// Script_Ele_Op::m_0 by the 2-byte op type at +0x4: a type-100 op (start an interface) carries the started
// interface's data (InterfaceManager_Process::ExecuteActions case 100 -> InterfacePlay -> InterfaceUpdateData).
int Select_Script_Ele_Op_0(const uint8_t* d, uint32_t size, uint32_t record, uint32_t)
{
    switch (Disc(d, size, record + 0x4, 2)) {
    case 100: return kRec_Script_Ele_InterfaceData;
    default: return -1;
    }
}

// Script_Interface_Action::m_arg by the 1-byte value at +0x0.
int Select_Script_Interface_Action_arg(const uint8_t* d, uint32_t size, uint32_t record, uint32_t)
{
    switch (Disc(d, size, record + 0x0, 1)) {
    case 1: return kRec_Script_Interface;
    case 11: return kRec_Script_Ele_Actions_ARRAY;
    case 31: return kRec_Script_Interface;   // ButtonAction case 31: CreateInterface(act->m_script)
    default: return -1;
    }
}

// Script_Interface_Action::m_8 by the 1-byte type at +0x0 (InterfaceManager_Process::ButtonAction): types 6 / 15 the
// two progression values, 17 one value.
int Select_Script_Interface_Action_8(const uint8_t* d, uint32_t size, uint32_t record, uint32_t)
{
    switch (Disc(d, size, record + 0x0, 1)) {
    case 6: case 15: return kRec_Script_ValuePair;
    case 17: return kRec_Script_Value;
    default: return -1;
    }
}

// Script_Interface_ButtonCondition_Item::m_arg by the 4-byte value at +0x0.
int Select_Script_Interface_ButtonCondition_Item_arg(const uint8_t* d, uint32_t size, uint32_t record, uint32_t)
{
    switch (Disc(d, size, record + 0x0, 4)) {
    case 2: return kRec_Script_Interface_ButtonCondition_ValueCompare;
    case 6: return kRec_Script_Interface_ButtonCondition_Input;
    default: return -1;
    }
}

// Script_Elements::m_data by the 1-byte value at +0x13.
int Select_Script_Elements_data(const uint8_t* d, uint32_t size, uint32_t record, uint32_t)
{
    switch (Disc(d, size, record + 0x13, 1)) {
    case 0: return kRec_Script_Ele_Sprite;
    case 1: return kRec_Script_Ele_Text;
    case 3: return kRec_Script_Ele_Model;
    case 5: return kRec_Script_Ele_Plain;
    case 6: return kRec_Script_Ele_Interface;
    case 7: return kRec_Script_Ele_Interface;
    case 10: return kRec_Script_Ele_Plain;
    case 12: return kRec_Script_Ele_Plain;
    case 13: return kRec_Script_Ele_Pair;
    case 14: return kRec_Script_Ele_Panel;
    case 15: return kRec_Script_Ele_Emitter;
    default: return -1;
    }
}

// Script_Ele_Sprite::m_texture by the type byte at +0x0 (InterfaceObject::Initialize, kind 0): type 1 a 3D model (the
// part draws it with DrawStandardGeometry -> Gfx::GFX_Base::DrawShape; one in the PC data, the character select's
// 3D_lock), the other types a texture handle (a texture fixup's slot: pointer-or-value).
int Select_Script_Ele_Sprite_texture(const uint8_t* d, uint32_t size, uint32_t record, uint32_t)
{
    return Disc(d, size, record, 1) == 1 ? (int)kRec_ShapeHeader : -1;
}

// Script_Ele_Text::m_font by the 1-byte value at +0x2.
int Select_Script_Ele_Text_font(const uint8_t* d, uint32_t size, uint32_t record, uint32_t)
{
    switch (Disc(d, size, record + 0x2, 1)) {
    case 0: return kRec_Script_Font;
    case 1: return kRec_Script_Ele_FontSet;
    default: return -1;
    }
}

constexpr PackField kScript_F32Key[] = {
    PMR_SS(Script_F32Key, m_value, 0x00), PMR_SS(Script_F32Key, m_ease, 0x04), PMR_SS(Script_F32Key, m_loop, 0x05),
    PMR_SS(Script_F32Key, m_6, 0x06), PMR_SS(Script_F32Key, m_duration, 0x08),
};
constexpr PackField kScript_PointKey[] = {
    PMR_SS(Script_PointKey, m_value, 0x00), PMR_SS(Script_PointKey, m_ease, 0x08),
    PMR_SS(Script_PointKey, m_loop, 0x09), PMR_SS(Script_PointKey, m_a, 0x0A),
    PMR_SS(Script_PointKey, m_duration, 0x0C),
};
constexpr PackField kScript_VectorKey[] = {
    PMR_SS(Script_VectorKey, m_value, 0x00), PMR_SS(Script_VectorKey, m_ease, 0x10),
    PMR_SS(Script_VectorKey, m_loop, 0x11), PMR_SS(Script_VectorKey, m_12, 0x12),
    PMR_SS(Script_VectorKey, m_duration, 0x14), PMR_SS(Script_VectorKey, m_18, 0x18),
};
constexpr PackField kScript_ColorKey[] = {
    PMR_SS(Script_ColorKey, m_color, 0x00), PMR_SS(Script_ColorKey, m_ease, 0x04),
    PMR_SS(Script_ColorKey, m_loop, 0x05), PMR_SS(Script_ColorKey, m_6, 0x06),
    PMR_SS(Script_ColorKey, m_duration, 0x08),
};
constexpr PackField kScript_UVKey[] = {
    PMR_SS(Script_UVKey, m_value, 0x00), PMR_SS(Script_UVKey, m_ease, 0x10), PMR_SS(Script_UVKey, m_loop, 0x11),
    PMR_SS(Script_UVKey, m_12, 0x12), PMR_SS(Script_UVKey, m_duration, 0x14), PMR_SS(Script_UVKey, m_rect, 0x18),
};
constexpr PackField kScript_ActiveKey[] = {
    PMR_SS(Script_ActiveKey, m_0, 0x00), PMR_SS(Script_ActiveKey, m_value, 0x04),
    PMR_SS(Script_ActiveKey, m_loop, 0x05), PMR_SS(Script_ActiveKey, m_6, 0x06),
    PMR_SS(Script_ActiveKey, m_duration, 0x08), PMR_SS(Script_ActiveKey, m_c, 0x0C),
};
constexpr PackField kScript_Ele_Tracks[] = {
    PMR_SS(Script_Ele_Tracks, m_positionCount, 0x00),
    PMR_SP(Script_Ele_Tracks, m_position, 0x04, PtrArray, kRec_Script_VectorKey, 0x00),
    PMR_SS(Script_Ele_Tracks, m_rotationCount, 0x08),
    PMR_SP(Script_Ele_Tracks, m_rotation, 0x0C, PtrArray, kRec_Script_VectorKey, 0x08),
    PMR_SS(Script_Ele_Tracks, m_scaleCount, 0x10),
    PMR_SP(Script_Ele_Tracks, m_scale, 0x14, PtrArray, kRec_Script_VectorKey, 0x10),
    PMR_SS(Script_Ele_Tracks, m_colorCount, 0x18),
    PMR_SP(Script_Ele_Tracks, m_color, 0x1C, PtrArray, kRec_Script_ColorKey, 0x18),
    PMR_SS(Script_Ele_Tracks, m_uvCount, 0x20),
    PMR_SP(Script_Ele_Tracks, m_uv, 0x24, PtrArray, kRec_Script_UVKey, 0x20), PMR_SS(Script_Ele_Tracks, m_28, 0x28),
};
constexpr PackField kScript_CodeArgs[] = {
    PMR_SS(Script_CodeArgs, m_aIsVar, 0x00), PMR_SS(Script_CodeArgs, m_bIsVar, 0x01),
    PMR_SS(Script_CodeArgs, m_2, 0x02), PMR_SS(Script_CodeArgs, m_a, 0x04), PMR_SS(Script_CodeArgs, m_b, 0x08),
};
constexpr PackField kScript_CodeQuery[] = {
    PMR_SS(Script_CodeQuery, m_code, 0x00), PMR_SP(Script_CodeQuery, m_args, 0x04, Ptr, kRec_Script_CodeArgs, -1),
};
constexpr PackField kScript_VarOp[] = {
    PMR_SS(Script_VarOp, m_0, 0x00), PMR_SP(Script_VarOp, m_8, 0x08, Opaque, -1, -1),
};
constexpr PackField kScript_VarOps[] = {
    PMR_SS(Script_VarOps, m_count, 0x00), PMR_SP(Script_VarOps, m_ops, 0x04, PtrArray, kRec_Script_VarOp, 0x00),
};
constexpr PackField kScript_VarPair[] = {
    PMR_SS(Script_VarPair, m_0, 0x00),
};
constexpr PackField kScript_Variable[] = {
    PMR_SP(Script_Variable, m_name, 0x00, Blob, -1, -1), PMR_SS(Script_Variable, m_kind, 0x04),
    PMR_SS(Script_Variable, m_hasMinVar, 0x05), PMR_SS(Script_Variable, m_hasMaxVar, 0x06),
    PMR_SS(Script_Variable, m_wrap, 0x07), PMR_SS(Script_Variable, m_default, 0x08),
    PMR_SSEL(Script_Variable, m_payload, 0x0C, Ptr, Select_Script_Variable_payload, -1),
    PMR_SS(Script_Variable, m_min, 0x10), PMR_SS(Script_Variable, m_minVar, 0x14),
    PMR_SS(Script_Variable, m_max, 0x18), PMR_SS(Script_Variable, m_maxVar, 0x1C),
    PMR_SS(Script_Variable, m_dynamic, 0x20), PMR_SS(Script_Variable, m_21, 0x21),
};
constexpr PackField kScript_Variable_ARRAY[] = {
    PMR_SS(Script_Variable_ARRAY, m_count, 0x00),
    PMR_SP(Script_Variable_ARRAY, m_variables, 0x04, PtrArray, kRec_Script_Variable, 0x00),
};
// Interface rule tests.
int SelectTestQueryA(const uint8_t* d, uint32_t size, uint32_t record, uint32_t)
{
    return Disc(d, size, record, 1) == 2 ? (int)kRec_Script_CodeQuery : -1;
}
int SelectTestQueryB(const uint8_t* d, uint32_t size, uint32_t record, uint32_t)
{
    return Disc(d, size, record + 2, 1) == 2 ? (int)kRec_Script_CodeQuery : -1;
}
int SelectConditionArg(const uint8_t* d, uint32_t size, uint32_t record, uint32_t)
{
    return Disc(d, size, record, 1) == 2 ? (int)kRec_Script_Interface_Test : -1;
}
int SelectTriggerRecord(const uint8_t* d, uint32_t size, uint32_t record, uint32_t)
{
    switch (Disc(d, size, record, 4)) {
    case 0x402: return kRec_Script_Interface_Test;
    case 0x403: return kRec_Script_Interface_VarTrigger;
    default: return -1;
    }
}
constexpr PackField kScript_Interface_Test[] = {
    PMR_SS(Script_Interface_Test, m_aKind, 0x00), PMR_SS(Script_Interface_Test, m_op, 0x01),
    PMR_SS(Script_Interface_Test, m_bKind, 0x02), PMR_SS(Script_Interface_Test, m_3, 0x03),
    PMR_SS(Script_Interface_Test, m_a, 0x04), PMR_SSEL(Script_Interface_Test, m_aQuery, 0x08, Ptr, SelectTestQueryA, -1),
    PMR_SS(Script_Interface_Test, m_b, 0x0C), PMR_SSEL(Script_Interface_Test, m_bQuery, 0x10, Ptr, SelectTestQueryB, -1),
};
constexpr PackField kScript_Interface_VarTrigger[] = {
    PMR_SS(Script_Interface_VarTrigger, m_0, 0x00), PMR_SS(Script_Interface_VarTrigger, m_mode, 0x01),
    PMR_SS(Script_Interface_VarTrigger, m_2, 0x02), PMR_SS(Script_Interface_VarTrigger, m_var, 0x08),
};
constexpr PackField kScript_ValuePair[] = {
    PMR_SP(Script_ValuePair, m_a, 0x00, Ptr, kRec_Script_Value, -1), PMR_SP(Script_ValuePair, m_b, 0x04, Ptr, kRec_Script_Value, -1),
};
constexpr PackField kScript_Interface_Condition[] = {
    PMR_SS(Script_Interface_Condition, m_type, 0x00),
    PMR_SSEL(Script_Interface_Condition, m_arg, 0x04, Ptr, SelectConditionArg, -1),
};
constexpr PackField kScript_Ele_Op[] = {
    PMR_SSEL(Script_Ele_Op, m_0, 0x00, Ptr, Select_Script_Ele_Op_0, -1), PMR_SS(Script_Ele_Op, m_type, 0x04),
    PMR_SS(Script_Ele_Op, m_6, 0x06), PMR_SSEL(Script_Ele_Op, m_arg, 0x08, Ptr, Select_Script_Ele_Op_arg, -1),
};
constexpr PackField kScript_Ele_Actions_ARRAY[] = {
    PMR_SS(Script_Ele_Actions_ARRAY, m_count, 0x00),
    PMR_SP(Script_Ele_Actions_ARRAY, m_ops, 0x04, PtrArray, kRec_Script_Ele_Op, 0x00),
    PMR_SS(Script_Ele_Actions_ARRAY, m_8, 0x08),
};
constexpr PackField kScript_Interface_Action[] = {
    PMR_SS(Script_Interface_Action, m_type, 0x00), PMR_SS(Script_Interface_Action, m_flags, 0x01),
    PMR_SSEL(Script_Interface_Action, m_arg, 0x04, Ptr, Select_Script_Interface_Action_arg, -1),
    PMR_SSEL(Script_Interface_Action, m_8, 0x08, Ptr, Select_Script_Interface_Action_8, -1), PMR_SS(Script_Interface_Action, m_c, 0x0C),
    PMR_SP(Script_Interface_Action, m_sound, 0x18, Ptr, kRec_Script_Sound_Sequence, -1),
    PMR_SS(Script_Interface_Action, m_1c, 0x1C),
};
constexpr PackField kScript_Ele_InterfaceData[] = {
    // InterfaceUpdateData 0x00456B30: the texts (Script_Local_String pointers, indexed by a type-5 part's target) and
    // the 8-byte variable operations
    PMR_SS(Script_Ele_InterfaceData, m_stringCount, 0x00),
    PMR_SP(Script_Ele_InterfaceData, m_strings, 0x04, PtrPtrArray, kRec_Script_Local_String, 0x00),
    PMR_SS(Script_Ele_InterfaceData, m_opCount, 0x08),
    PMR_SP(Script_Ele_InterfaceData, m_ops, 0x0C, Blob, -1, -1),
    PMR_SS(Script_Ele_InterfaceData, m_10, 0x10),
};
constexpr PackField kScript_Interface_Triggers[] = {
    PMR_SS(Script_Interface_Triggers, m_type, 0x00),
    { "m_trigger", 0x04, 4u, (uint32_t)offsetof(Script_Interface_Triggers, m_trigger), (uint32_t)sizeof(void*),
      FieldKind::Ptr, -1, -1, SelectTriggerRecord, true },    // a button's word is a value
    PMR_SS(Script_Interface_Triggers, m_8, 0x08),
    PMR_SS(Script_Interface_Triggers, m_conditionCount, 0x0C),
    PMR_SP(Script_Interface_Triggers, m_conditions, 0x10, PtrArray, kRec_Script_Interface_Condition, 0x0C),
    PMR_SS(Script_Interface_Triggers, m_actionCount, 0x14),
    PMR_SP(Script_Interface_Triggers, m_actions, 0x18, PtrArray, kRec_Script_Interface_Action, 0x14),
};
constexpr PackField kScript_Name[] = {
    PMR_SP(Script_Name, m_name, 0x00, Blob, -1, -1), PMR_SS(Script_Name, m_id, 0x04),
};
constexpr PackField kScript_Ele_Align[] = {
    PMR_SS(Script_Ele_Align, m_xy, 0x00),
};
constexpr PackField kScript_Ele_StateKey[] = {
    PMR_SS(Script_Ele_StateKey, m_0, 0x00), PMR_SP(Script_Ele_StateKey, m_8, 0x08, Opaque, -1, -1),
    PMR_SS(Script_Ele_StateKey, m_c, 0x0C),
};
constexpr PackField kScript_Ele_ActionKey[] = {
    PMR_SS(Script_Ele_ActionKey, m_0, 0x00), PMR_SS(Script_Ele_ActionKey, m_value, 0x04),
    PMR_SS(Script_Ele_ActionKey, m_loop, 0x05), PMR_SS(Script_Ele_ActionKey, m_6, 0x06),
    PMR_SS(Script_Ele_ActionKey, m_duration, 0x08),
    // The key's actions (+0xC) are a Script_Ele_Actions_ARRAY head {count, Script_Ele_Op*}: InterfaceObject::Move hands
    // key + 0xC to ExecuteActions (PC 0x00471930, PSP 0x0009F95C) when the key becomes current.
    PMR_SS(Script_Ele_ActionKey, m_opCount, 0x0C),
    PMR_SP(Script_Ele_ActionKey, m_ops, 0x10, PtrArray, kRec_Script_Ele_Op, 0x0C),
};
constexpr PackField kScript_Ele_EventTracks[] = {
    PMR_SS(Script_Ele_EventTracks, m_actionCount, 0x00),
    PMR_SP(Script_Ele_EventTracks, m_actions, 0x04, PtrArray, kRec_Script_Ele_ActionKey, 0x00),
    PMR_SS(Script_Ele_EventTracks, m_positionCount, 0x08),
    PMR_SP(Script_Ele_EventTracks, m_position, 0x0C, PtrArray, kRec_Script_VectorKey, 0x08),
    PMR_SS(Script_Ele_EventTracks, m_rotationCount, 0x10),
    PMR_SP(Script_Ele_EventTracks, m_rotation, 0x14, PtrArray, kRec_Script_VectorKey, 0x10),
    PMR_SS(Script_Ele_EventTracks, m_scaleCount, 0x18),
    PMR_SP(Script_Ele_EventTracks, m_scale, 0x1C, PtrArray, kRec_Script_VectorKey, 0x18),
    PMR_SS(Script_Ele_EventTracks, m_colorCount, 0x20),
    PMR_SP(Script_Ele_EventTracks, m_color, 0x24, PtrArray, kRec_Script_ColorKey, 0x20),
    PMR_SS(Script_Ele_EventTracks, m_uvCount, 0x28),
    PMR_SP(Script_Ele_EventTracks, m_uv, 0x2C, PtrArray, kRec_Script_UVKey, 0x28),
    // m_30: the track's sound (InterfaceObject::SetState -> Thing_SoundSequence_Play); a pointer in one record, else a value.
    PMR_SPV(Script_Ele_EventTracks, m_30, 0x30, kRec_Script_Sound_Sequence), PMR_SS(Script_Ele_EventTracks, m_34, 0x34),
};
constexpr PackField kScript_Ele_Event[] = {
    PMR_SS(Script_Ele_Event, m_0, 0x00),
    PMR_SP(Script_Ele_Event, m_tracks, 0x04, Ptr, kRec_Script_Ele_EventTracks, -1),
    PMR_SS(Script_Ele_Event, m_8, 0x08),
};
constexpr PackField kScript_Interface_ButtonCondition_ValueCompare[] = {
    PMR_SS(Script_Interface_ButtonCondition_ValueCompare, m_code, 0x00),
    PMR_SP(Script_Interface_ButtonCondition_ValueCompare, m_args, 0x04, Ptr, kRec_Script_CodeArgs, -1),
    PMR_SS(Script_Interface_ButtonCondition_ValueCompare, m_8, 0x08),
};
constexpr PackField kScript_Interface_ButtonCondition_Input[] = {
    PMR_SS(Script_Interface_ButtonCondition_Input, m_0, 0x00),
};
constexpr PackField kScript_Interface_ButtonCondition_Item[] = {
    PMR_SP(Script_Interface_ButtonCondition_Item, m_type, 0x00, Opaque, -1, -1),
    PMR_SSEL(Script_Interface_ButtonCondition_Item, m_arg, 0x04, Ptr, Select_Script_Interface_ButtonCondition_Item_arg,
             -1),
    PMR_SS(Script_Interface_ButtonCondition_Item, m_8, 0x08),
};
constexpr PackField kScript_Interface_ButtonCondition[] = {
    PMR_SS(Script_Interface_ButtonCondition, m_mode, 0x00), PMR_SS(Script_Interface_ButtonCondition, m_count, 0x04),
    PMR_SP(Script_Interface_ButtonCondition, m_items, 0x08, PtrArray, kRec_Script_Interface_ButtonCondition_Item, 0x04),
};
constexpr PackField kScript_Elements[] = {
    PMR_SP(Script_Elements, m_name, 0x00, Blob, -1, -1), PMR_SS(Script_Elements, m_4, 0x04),
    PMR_SP(Script_Elements, m_condition, 0x08, Ptr, kRec_Script_Interface_ButtonCondition, -1),
    PMR_SS(Script_Elements, m_type, 0x0C), PMR_SS(Script_Elements, m_10, 0x10), PMR_SS(Script_Elements, m_12, 0x12),
    PMR_SS(Script_Elements, m_kind, 0x13), PMR_SP(Script_Elements, m_14, 0x14, Opaque, -1, -1),
    PMR_SSEL(Script_Elements, m_data, 0x18, Ptr, Select_Script_Elements_data, -1),
    PMR_SS(Script_Elements, m_selectable, 0x1C), PMR_SS(Script_Elements, m_anchor, 0x1D),
    PMR_SS(Script_Elements, m_parent, 0x1E),
    PMR_SP(Script_Elements, m_buttonInfo, 0x20, Ptr, kRec_Script_Ele_Button_Info, -1),
    PMR_SS(Script_Elements, m_alignX, 0x24), PMR_SS(Script_Elements, m_alignY, 0x28),
    PMR_SP(Script_Elements, m_align, 0x2C, Ptr, kRec_Script_Ele_Align, -1),
    PMR_SP(Script_Elements, m_30, 0x30, Blob, -1, -1),
    PMR_SP(Script_Elements, m_tracks, 0x34, Ptr, kRec_Script_Ele_Tracks, -1), PMR_SS(Script_Elements, m_38, 0x38),
    PMR_SS(Script_Elements, m_eventCount, 0x44),
    PMR_SP(Script_Elements, m_events, 0x48, PtrArray, kRec_Script_Ele_Event, 0x44),
    PMR_SS(Script_Elements, m_first, 0x4C),
};
constexpr PackField kScript_Ele_Interface[] = {
    PMR_SP(Script_Ele_Interface, m_interface, 0x00, Ptr, kRec_Script_Interface, -1),
    PMR_SS(Script_Ele_Interface, m_4, 0x04), PMR_SS(Script_Ele_Interface, m_count, 0x08),
    PMR_SP(Script_Ele_Interface, m_items, 0x0C, Blob, -1, -1),
};
constexpr PackField kScript_F32Key_ARRAY[] = {
    PMR_SS(Script_F32Key_ARRAY, m_count, 0x00),
    PMR_SP(Script_F32Key_ARRAY, m_keys, 0x04, PtrArray, kRec_Script_F32Key, 0x00),
};
constexpr PackField kScript_Interface[] = {
    PMR_SS(Script_Interface, m_notify, 0x00), PMR_SS(Script_Interface, m_mode, 0x01),
    PMR_SS(Script_Interface, m_kind, 0x02),
    PMR_SP(Script_Interface, m_variables, 0x04, Ptr, kRec_Script_Variable_ARRAY, -1),
    PMR_SS(Script_Interface, m_triggerCount, 0x08),
    PMR_SP(Script_Interface, m_triggers, 0x0C, PtrArray, kRec_Script_Interface_Triggers, 0x08),
    PMR_SS(Script_Interface, m_priority, 0x10), PMR_SS(Script_Interface, m_14, 0x14),
    PMR_SP(Script_Interface, m_sound, 0x1C, Ptr, kRec_Script_Sound_Sequence, -1),
    PMR_SS(Script_Interface, m_20, 0x20),
    PMR_SP(Script_Interface, m_24, 0x24, Ptr, kRec_Script_Sound_Sequence, -1),
    PMR_SP(Script_Interface, m_28, 0x28, Ptr, kRec_Script_Sound_Sequence, -1),
    PMR_SS(Script_Interface, m_fadeCount, 0x2C),
    PMR_SP(Script_Interface, m_fade, 0x30, PtrArray, kRec_Script_F32Key, 0x2C),
    PMR_SP(Script_Interface, m_34, 0x34, Ptr, kRec_Script_Sound_Sequence, -1),
    PMR_SP(Script_Interface, m_name, 0x38, Ptr, kRec_Script_Name, -1), PMR_SS(Script_Interface, m_fadeVolume, 0x3C),
    PMR_SS(Script_Interface, m_40, 0x40), PMR_SS(Script_Interface, m_elementCount, 0x44),
    PMR_SP(Script_Interface, m_elements, 0x48, PtrArray, kRec_Script_Elements, 0x44),
};
constexpr PackField kScript_SoundParams[] = {
    PMR_SS(Script_SoundParams, m_0, 0x00), PMR_SS(Script_SoundParams, m_4, 0x04),
    PMR_SS(Script_SoundParams, m_8, 0x08), PMR_SS(Script_SoundParams, m_9, 0x09),
    PMR_SS(Script_SoundParams, m_a, 0x0A),
};
constexpr PackField kScript_Sound[] = {
    PMR_SS(Script_Sound, m_id, 0x00), PMR_SS(Script_Sound, m_kind, 0x04), PMR_SS(Script_Sound, m_group, 0x05),
    PMR_SS(Script_Sound, m_flag, 0x06), PMR_SS(Script_Sound, m_7, 0x07),
    PMR_SP(Script_Sound, m_params, 0x08, Ptr, kRec_Script_SoundParams, -1), PMR_SS(Script_Sound, m_c, 0x0C),
    PMR_SS(Script_Sound, m_volume, 0x10), PMR_SS(Script_Sound, m_pitchLo, 0x14),
    PMR_SS(Script_Sound, m_pitchHi, 0x18),
};
constexpr PackField kScript_SoundKey[] = {
    PMR_SS(Script_SoundKey, m_count, 0x00),
    PMR_SP(Script_SoundKey, m_sounds, 0x04, PtrPtrArray, kRec_Script_Sound, 0x00),
    PMR_SS(Script_SoundKey, m_keep, 0x08), PMR_SS(Script_SoundKey, m_loop, 0x09), PMR_SS(Script_SoundKey, m_a, 0x0A),
    PMR_SS(Script_SoundKey, m_duration, 0x0C),
};
constexpr PackField kScript_Sound_Sequence[] = {
    PMR_SS(Script_Sound_Sequence, m_0, 0x00), PMR_SS(Script_Sound_Sequence, m_4, 0x04),
    PMR_SS(Script_Sound_Sequence, m_flags, 0x08), PMR_SS(Script_Sound_Sequence, m_keyCount, 0x0C),
    PMR_SP(Script_Sound_Sequence, m_keys, 0x10, PtrArray, kRec_Script_SoundKey, 0x0C),
    PMR_SS(Script_Sound_Sequence, m_14, 0x14),
};
constexpr PackField kScript_Ele_Sprite[] = {
    PMR_SS(Script_Ele_Sprite, m_0, 0x00),
    { "m_texture", 0x04, 4u, (uint32_t)offsetof(Script_Ele_Sprite, m_texture), (uint32_t)sizeof(void*), FieldKind::Ptr, -1, -1,
      Select_Script_Ele_Sprite_texture, true },    // a texture handle where not relocated
    PMR_SP(Script_Ele_Sprite, m_anim, 0x08, Ptr, kRec_ShaderAnim, -1), PMR_SS(Script_Ele_Sprite, m_c, 0x0C),
};
constexpr PackField kScript_Local_String[] = {
    PMR_SP(Script_Local_String, m_text, 0x00, Blob, -1, -1), PMR_SS(Script_Local_String, m_4, 0x04),
};
constexpr PackField kScript_Font[] = {
    PMR_SS(Script_Font, m_texture, 0x00), PMR_SS(Script_Font, m_4, 0x04), PMR_SS(Script_Font, m_pageCount, 0x18),
    PMR_SP(Script_Font, m_pages, 0x1C, Blob, -1, -1), PMR_SS(Script_Font, m_glyphCount, 0x20),
    PMR_SP(Script_Font, m_glyphs, 0x24, Blob, -1, -1), PMR_SS(Script_Font, m_28, 0x28),
};
constexpr PackField kScript_Ele_FontStyle[] = {
    PMR_SS(Script_Ele_FontStyle, m_0, 0x00), PMR_SP(Script_Ele_FontStyle, m_font, 0x0C, Ptr, kRec_Script_Font, -1),
    PMR_SS(Script_Ele_FontStyle, m_10, 0x10), PMR_SP(Script_Ele_FontStyle, m_font2, 0x1C, Ptr, kRec_Script_Font, -1),
    // +0x20: pointer-or-value (not relocated in some styles); a relocated word is the mode-2 font
    // (InterfaceObject::Move case 5 reads it as a Script_Font, natively pointer-sized)
    { "m_20", 0x20, 4u, (uint32_t)offsetof(Script_Ele_FontStyle, m_20), (uint32_t)sizeof(((Script_Ele_FontStyle*)nullptr)->m_20),
      FieldKind::Ptr, kRec_Script_Font, -1, nullptr, true },
    PMR_SS(Script_Ele_FontStyle, m_24, 0x24),
};
constexpr PackField kScript_Ele_FontSet[] = {
    PMR_SS(Script_Ele_FontSet, m_0, 0x00),
    PMR_SP(Script_Ele_FontSet, m_style, 0x04, Ptr, kRec_Script_Ele_FontStyle, -1),
    PMR_SS(Script_Ele_FontSet, m_8, 0x08),
};
constexpr PackField kScript_Ele_Text[] = {
    PMR_SS(Script_Ele_Text, m_source, 0x00), PMR_SS(Script_Ele_Text, m_1, 0x01),
    PMR_SS(Script_Ele_Text, m_indirect, 0x02), PMR_SS(Script_Ele_Text, m_3, 0x03),
    PMR_SP(Script_Ele_Text, m_string, 0x04, Ptr, kRec_Script_Local_String, -1),
    PMR_SP(Script_Ele_Text, m_list, 0x08, Ptr, kRec_Script_Ele_TextList, -1),
    PMR_SSEL(Script_Ele_Text, m_font, 0x0C, Ptr, Select_Script_Ele_Text_font, -1),
    PMR_SS(Script_Ele_Text, m_10, 0x10),
};
constexpr PackField kScript_Ele_Sound[] = {
    PMR_SP(Script_Ele_Sound, m_sequence, 0x00, Ptr, kRec_Script_Sound_Sequence, -1),
    PMR_SS(Script_Ele_Sound, m_4, 0x04),
};
constexpr PackField kScript_Ele_Pair[] = {
    PMR_SS(Script_Ele_Pair, m_0, 0x00), PMR_SP(Script_Ele_Pair, m_4, 0x04, Blob, -1, -1),
    PMR_SS(Script_Ele_Pair, m_8, 0x08), PMR_SP(Script_Ele_Pair, m_c, 0x0C, Blob, -1, -1),
};
constexpr PackField kScript_Ele_Panel[] = {
    PMR_SS(Script_Ele_Panel, m_0, 0x00), PMR_SP(Script_Ele_Panel, m_114, 0x114, Opaque, -1, -1),
    PMR_SS(Script_Ele_Panel, m_118, 0x118),
};
constexpr PackField kScript_Ele_Plain[] = {
    PMR_SS(Script_Ele_Plain, m_0, 0x00),
};
constexpr PackField kScript_Interface_Triggers_ARRAY[] = {
    PMR_SS(Script_Interface_Triggers_ARRAY, m_count, 0x00),
    PMR_SP(Script_Interface_Triggers_ARRAY, m_triggers, 0x04, PtrArray, kRec_Script_Interface_Triggers, 0x00),
};
constexpr PackField kScript_Ele_Button_Info[] = {
    PMR_SS(Script_Ele_Button_Info, m_neighbours, 0x00), PMR_SS(Script_Ele_Button_Info, m_4, 0x04),
    PMR_SS(Script_Ele_Button_Info, m_keyCount, 0x08), PMR_SP(Script_Ele_Button_Info, m_keys, 0x0C, Blob, -1, -1),
    // {m_enterCount, m_enter} / {m_pressCount, m_press} are Script_Ele_Actions_ARRAY heads {count, Script_Ele_Op*}: the
    // ops run when the part is entered (InterfaceManager_Process::CreateInterface, the input path) / on a key press;
    // ExecuteActions (PSP: ExecuteActions(InterfaceData*, Script_Ele_Actions_ARRAY*)) reads them (not
    // Script_Interface_ButtonCondition, which is also 0xC bytes in the file).
    PMR_SS(Script_Ele_Button_Info, m_enterCount, 0x10),
    PMR_SP(Script_Ele_Button_Info, m_enter, 0x14, PtrArray, kRec_Script_Ele_Op, 0x10),
    PMR_SS(Script_Ele_Button_Info, m_pressCount, 0x18),
    PMR_SP(Script_Ele_Button_Info, m_press, 0x1C, PtrArray, kRec_Script_Ele_Op, 0x18),
    PMR_SS(Script_Ele_Button_Info, m_triggerCount, 0x20),
    PMR_SP(Script_Ele_Button_Info, m_triggers, 0x24, PtrArray, kRec_Script_Interface_Triggers, 0x20),
    PMR_SS(Script_Ele_Button_Info, m_28, 0x28),
};
constexpr PackField kScript_Value[] = {
    PMR_SS(Script_Value, m_isVar, 0x00), PMR_SS(Script_Value, m_1, 0x01), PMR_SS(Script_Value, m_value, 0x04),
};
constexpr PackField kScript_Ele_SoundOp[] = {
    PMR_SP(Script_Ele_SoundOp, m_query, 0x00, Ptr, kRec_Script_CodeQuery, -1),
    PMR_SP(Script_Ele_SoundOp, m_value, 0x04, Ptr, kRec_Script_Value, -1), PMR_SS(Script_Ele_SoundOp, m_8, 0x08),
};
// The kart's handling / engine / gear records.
constexpr PackField kScript_PMR_Kart_DriftTier[] = {
    PMR_SS(Script_PMR_Kart_DriftTier, m_start, 0x00), PMR_SS(Script_PMR_Kart_DriftTier, m_window, 0x04),
    PMR_SP(Script_PMR_Kart_DriftTier, m_boost, 0x08, Blob, -1, -1),
    PMR_SP(Script_PMR_Kart_DriftTier, m_slavesA, 0x0C, Ptr, kRec_Script_Slave_ARRAY, -1),
    PMR_SP(Script_PMR_Kart_DriftTier, m_slavesB, 0x10, Ptr, kRec_Script_Slave_ARRAY, -1),
};
constexpr PackField kScript_PMR_Kart_Drift[] = {
    PMR_SS(Script_PMR_Kart_Drift, m_0, 0x00), PMR_SS(Script_PMR_Kart_Drift, m_trail, 0x04),
    PMR_SS(Script_PMR_Kart_Drift, m_6, 0x06), PMR_SP(Script_PMR_Kart_Drift, m_skid, 0x08, Blob, -1, -1),
    PMR_SS(Script_PMR_Kart_Drift, m_tierCount, 0x0C),
    PMR_SP(Script_PMR_Kart_Drift, m_tiers, 0x10, PtrArray, kRec_Script_PMR_Kart_DriftTier, 0x0C),
    PMR_SP(Script_PMR_Kart_Drift, m_14, 0x14, Ptr, kRec_Script_EventSequence, -1),
    PMR_SS(Script_PMR_Kart_Drift, m_hitTime, 0x18),
    PMR_SP(Script_PMR_Kart_Drift, m_hitFx[0], 0x1C, Ptr, kRec_Script_EventSequence, -1),
    PMR_SP(Script_PMR_Kart_Drift, m_hitFx[1], 0x20, Ptr, kRec_Script_EventSequence, -1),
    PMR_SP(Script_PMR_Kart_Drift, m_hitFx[2], 0x24, Ptr, kRec_Script_EventSequence, -1),
    PMR_SS(Script_PMR_Kart_Drift, m_28, 0x28),
};
constexpr PackField kScript_PMR_Kart_TimedSlaves[] = {
    PMR_SS(Script_PMR_Kart_TimedSlaves, m_time, 0x00), PMR_SS(Script_PMR_Kart_TimedSlaves, m_count, 0x04),
    PMR_SP(Script_PMR_Kart_TimedSlaves, m_slaves, 0x08, PtrArray, kRec_Script_Slave, 0x04),
    PMR_SS(Script_PMR_Kart_TimedSlaves, m_flags, 0x0C),
};
constexpr PackField kScript_PMR_Kart_ParamsFx[] = {
    PMR_SS(Script_PMR_Kart_ParamsFx, m_0, 0x00), PMR_SS(Script_PMR_Kart_ParamsFx, m_8, 0x08),
    PMR_SS(Script_PMR_Kart_ParamsFx, m_c, 0x0C),
    PMR_SP(Script_PMR_Kart_ParamsFx, m_fx, 0x10, Ptr, kRec_Script_EventSequence, -1),
    PMR_SS(Script_PMR_Kart_ParamsFx, m_14, 0x14),
};
constexpr PackField kScript_PMR_Kart_Params[] = {
    PMR_SS(Script_PMR_Kart_Params, m_0, 0x00), PMR_SP(Script_PMR_Kart_Params, m_hopBoost, 0x38, Blob, -1, -1),
    PMR_SS(Script_PMR_Kart_Params, m_hopTime, 0x3C), PMR_SP(Script_PMR_Kart_Params, m_aiBoost, 0x40, Blob, -1, -1),
    PMR_SP(Script_PMR_Kart_Params, m_44, 0x44, Ptr, kRec_Script_EventSequence, -1),
    PMR_SS(Script_PMR_Kart_Params, m_slideRate, 0x48), PMR_SS(Script_PMR_Kart_Params, m_4c, 0x4C),
    PMR_SP(Script_PMR_Kart_Params, m_50, 0x50, Ptr, kRec_Script_PMR_Kart_ParamsFx, -1),
    PMR_SP(Script_PMR_Kart_Params, m_54, 0x54, Ptr, kRec_Script_PMR_Kart_TimedSlaves, -1),
    PMR_SP(Script_PMR_Kart_Params, m_58, 0x58, Ptr, kRec_Script_PMR_Kart_TimedSlaves, -1),
    PMR_SP(Script_PMR_Kart_Params, m_limits, 0x5C, Blob, -1, -1),
};
constexpr PackField kScript_PMR_Kart_CameraEntry[] = {
    PMR_SS(Script_PMR_Kart_CameraEntry, m_kind, 0x00), PMR_SS(Script_PMR_Kart_CameraEntry, m_1, 0x01),
    PMR_SP(Script_PMR_Kart_CameraEntry, m_view, 0x04, Blob, -1, -1),
};
constexpr PackField kScript_PMR_Kart_Handling[] = {
    PMR_SP(Script_PMR_Kart_Handling, m_drift, 0x00, Ptr, kRec_Script_PMR_Kart_Drift, -1),
    PMR_SP(Script_PMR_Kart_Handling, m_params, 0x04, Ptr, kRec_Script_PMR_Kart_Params, -1),
    PMR_SP(Script_PMR_Kart_Handling, m_engineSound, 0x08, Ptr, kRec_Script_Sound, -1),
    PMR_SP(Script_PMR_Kart_Handling, m_driftSound, 0x0C, Ptr, kRec_Script_Sound, -1),
    PMR_SS(Script_PMR_Kart_Handling, m_cameras[0].m_count, 0x10),
    PMR_SP(Script_PMR_Kart_Handling, m_cameras[0].m_entries, 0x14, PtrArray, kRec_Script_PMR_Kart_CameraEntry, 0x10),
    PMR_SS(Script_PMR_Kart_Handling, m_cameras[1].m_count, 0x18),
    PMR_SP(Script_PMR_Kart_Handling, m_cameras[1].m_entries, 0x1C, PtrArray, kRec_Script_PMR_Kart_CameraEntry, 0x18),
    PMR_SS(Script_PMR_Kart_Handling, m_cameras[2].m_count, 0x20),
    PMR_SP(Script_PMR_Kart_Handling, m_cameras[2].m_entries, 0x24, PtrArray, kRec_Script_PMR_Kart_CameraEntry, 0x20),
    PMR_SS(Script_PMR_Kart_Handling, m_cameras[3].m_count, 0x28),
    PMR_SP(Script_PMR_Kart_Handling, m_cameras[3].m_entries, 0x2C, PtrArray, kRec_Script_PMR_Kart_CameraEntry, 0x28),
};
constexpr PackField kScript_PMR_Kart_Chassis[] = {
    PMR_SS(Script_PMR_Kart_Chassis, m_0, 0x00), PMR_SS(Script_PMR_Kart_Chassis, m_eye, 0x0C),
    PMR_SS(Script_PMR_Kart_Chassis, m_d, 0x0D), PMR_SP(Script_PMR_Kart_Chassis, m_10, 0x10, Blob, -1, -1),
    PMR_SS(Script_PMR_Kart_Chassis, m_14, 0x14),
    PMR_SP(Script_PMR_Kart_Chassis, m_surface, 0x2C, Ptr, kRec_Script_SurfaceScript, -1),
    PMR_SS(Script_PMR_Kart_Chassis, m_30, 0x30),
};
constexpr PackField kScript_PMR_Kart_Engine[] = {
    PMR_SP(Script_PMR_Kart_Engine, m_chassis, 0x00, Ptr, kRec_Script_Physical_Properties, -1),   // a Script_Physical_Properties (shape / collision properties pointers at +0x14 / +0x1C)
    PMR_SP(Script_PMR_Kart_Engine, m_4, 0x04, Blob, -1, -1), PMR_SP(Script_PMR_Kart_Engine, m_wheels, 0x08, Blob, -1, -1),
    PMR_SS(Script_PMR_Kart_Engine, m_c, 0x0C),
};
constexpr PackField kScript_PMR_Kart_EngineRef[] = {
    PMR_SS(Script_PMR_Kart_EngineRef, m_0, 0x00),
    PMR_SP(Script_PMR_Kart_EngineRef, m_engine, 0x04, Ptr, kRec_Script_PMR_Kart_Engine, -1),
};
constexpr PackField kScript_PMR_Kart_Gears[] = {
    PMR_SS(Script_PMR_Kart_Gears, m_0, 0x00), PMR_SP(Script_PMR_Kart_Gears, m_boost, 0x10, Blob, -1, -1),
    PMR_SS(Script_PMR_Kart_Gears, m_gearCount, 0x14), PMR_SP(Script_PMR_Kart_Gears, m_gears, 0x18, Blob, -1, -1),
    PMR_SS(Script_PMR_Kart_Gears, m_hasCollision, 0x1C), PMR_SS(Script_PMR_Kart_Gears, m_1d, 0x1D),
    PMR_SP(Script_PMR_Kart_Gears, m_collision, 0x20, Ptr, kRec_Script_CollisionProperties, -1), PMR_SS(Script_PMR_Kart_Gears, m_24, 0x24),
};
constexpr PackField kScript_PMR_Kart_Voices[] = {
    PMR_SP(Script_PMR_Kart_Voices, m_0, 0x00, Ptr, kRec_Script_Sound, -1), PMR_SS(Script_PMR_Kart_Voices, m_4, 0x04),
    PMR_SP(Script_PMR_Kart_Voices, m_8, 0x08, Ptr, kRec_Script_Sound, -1), PMR_SS(Script_PMR_Kart_Voices, m_c, 0x0C),
};
#define PMR_KART_OFFSETS(i) \
    PMR_SS(Script_PMR_Kart_Offsets, m_lists[i].m_count, 8 * i), \
    PMR_SP(Script_PMR_Kart_Offsets, m_lists[i].m_data, 8 * i + 4, Blob, -1, -1)
constexpr PackField kScript_PMR_Kart_Offsets[] = {
    PMR_KART_OFFSETS(0), PMR_KART_OFFSETS(1), PMR_KART_OFFSETS(2), PMR_KART_OFFSETS(3),
    PMR_KART_OFFSETS(4), PMR_KART_OFFSETS(5), PMR_KART_OFFSETS(6), PMR_KART_OFFSETS(7),
};
#undef PMR_KART_OFFSETS

constexpr PackField kScript_Ele_TextEntry[] = {
    PMR_SP(Script_Ele_TextEntry, m_string, 0x00, Ptr, kRec_Script_Local_String, -1),
    PMR_SS(Script_Ele_TextEntry, m_4, 0x04),
};
constexpr PackField kScript_Ele_TextList[] = {
    PMR_SS(Script_Ele_TextList, m_count, 0x00),
    PMR_SP(Script_Ele_TextList, m_entries, 0x04, PtrArray, kRec_Script_Ele_TextEntry, 0x00),
    PMR_SS(Script_Ele_TextList, m_8, 0x08),
};
// Element kinds 3 / 15.
constexpr PackField kScript_Ele_ModelClip[] = {
    PMR_SP(Script_Ele_ModelClip, m_clip, 0x00, Ptr, kRec_Script_Motion, -1),
    PMR_SP(Script_Ele_ModelClip, m_sound, 0x04, Ptr, kRec_Script_Sound_Sequence, -1),
};
constexpr PackField kScript_Ele_Model[] = {
    PMR_SS(Script_Ele_Model, m_count, 0x00),
    PMR_SP(Script_Ele_Model, m_clips, 0x04, PtrArray, kRec_Script_Ele_ModelClip, 0x00),
    PMR_SS(Script_Ele_Model, m_mode, 0x08), PMR_SS(Script_Ele_Model, m_var, 0x09), PMR_SS(Script_Ele_Model, m_a, 0x0A),
    PMR_SS(Script_Ele_Model, m_actionCount, 0x0C),
    PMR_SP(Script_Ele_Model, m_actions, 0x10, PtrArray, kRec_Script_Ele_Op, 0x0C), PMR_SS(Script_Ele_Model, m_14, 0x14),
};
constexpr PackField kScript_Ele_Particle[] = {
    PMR_SS(Script_Ele_Particle, m_texture, 0x00), PMR_SS(Script_Ele_Particle, m_2, 0x02),
    PMR_SS(Script_Ele_Particle, m_lifeMin, 0x08), PMR_SS(Script_Ele_Particle, m_lifeRange, 0x0C),
    PMR_SS(Script_Ele_Particle, m_10, 0x10), PMR_SS(Script_Ele_Particle, m_speedMin, 0x18),
    PMR_SS(Script_Ele_Particle, m_speedRange, 0x1C), PMR_SS(Script_Ele_Particle, m_spinMin, 0x20),
    PMR_SS(Script_Ele_Particle, m_spinRange, 0x24), PMR_SS(Script_Ele_Particle, m_28, 0x28),
    PMR_SS(Script_Ele_Particle, m_colorCount, 0x2C),
    PMR_SP(Script_Ele_Particle, m_colors, 0x30, PtrArray, kRec_Script_ColorKey, 0x2C),
    PMR_SS(Script_Ele_Particle, m_sizeCount, 0x34),
    PMR_SP(Script_Ele_Particle, m_sizes, 0x38, PtrArray, kRec_Script_VectorKey, 0x34), PMR_SS(Script_Ele_Particle, m_3c, 0x3C),
};
constexpr PackField kScript_Ele_EmitterDef[] = {
    PMR_SS(Script_Ele_EmitterDef, m_rate, 0x00), PMR_SS(Script_Ele_EmitterDef, m_4, 0x04),
    PMR_SS(Script_Ele_EmitterDef, m_spread, 0x08), PMR_SS(Script_Ele_EmitterDef, m_count, 0x0C),
    PMR_SP(Script_Ele_EmitterDef, m_particles, 0x10, PtrArray, kRec_Script_Ele_Particle, 0x0C),
};
constexpr PackField kScript_Ele_Emitter[] = {
    PMR_SP(Script_Ele_Emitter, m_def, 0x00, Ptr, kRec_Script_Ele_EmitterDef, -1), PMR_SS(Script_Ele_Emitter, m_4, 0x04),
};
// The game script (group 3).
constexpr PackField kScript_MCP_Track[] = {
    PMR_SP(Script_MCP_Track, m_name, 0x00, Blob, -1, -1), PMR_SS(Script_MCP_Track, m_id, 0x04),
};
constexpr PackField kScript_MCP_Step[] = {
    PMR_SS(Script_MCP_Step, m_kind, 0x00), PMR_SS(Script_MCP_Step, m_1, 0x01),
    PMR_SP(Script_MCP_Step, m_4, 0x04, Opaque, -1, -1),     // State_GameManager passes it on as an int (pointer-or-value)
    PMR_SP(Script_MCP_Step, m_8, 0x08, Blob, -1, -1),
    PMR_SP(Script_MCP_Step, m_track, 0x0C, Ptr, kRec_Script_MCP_Track, -1),
};
constexpr PackField kScript_MCP_TrackList[] = {
    PMR_SS(Script_MCP_TrackList, m_count, 0x00),
    PMR_SP(Script_MCP_TrackList, m_tracks, 0x04, PtrArray, kRec_Script_MCP_Track, 0x00),
};
constexpr PackField kScript_MCP_TrackSet[] = {
    PMR_SS(Script_MCP_TrackSet, m_count, 0x00),
    PMR_SP(Script_MCP_TrackSet, m_lists, 0x04, PtrArray, kRec_Script_MCP_TrackList, 0x00),
    PMR_SS(Script_MCP_TrackSet, m_8, 0x08),
};
constexpr PackField kScript_MCP_ProgEntry[] = {
    PMR_SS(Script_MCP_ProgEntry, m_listCount, 0x00),
    PMR_SP(Script_MCP_ProgEntry, m_lists, 0x04, PtrArray, kRec_Script_MCP_TrackList, 0x00),
    PMR_SP(Script_MCP_ProgEntry, m_track, 0x08, Ptr, kRec_Script_MCP_Track, -1),
    PMR_SP(Script_MCP_ProgEntry, m_pack, 0x0C, Blob, -1, -1), PMR_SS(Script_MCP_ProgEntry, m_setCount, 0x10),
    PMR_SP(Script_MCP_ProgEntry, m_sets, 0x14, PtrArray, kRec_Script_MCP_TrackSet, 0x10),
    PMR_SS(Script_MCP_ProgEntry, m_set2Count, 0x18),
    PMR_SP(Script_MCP_ProgEntry, m_sets2, 0x1C, PtrArray, kRec_Script_MCP_TrackSet, 0x18),
};
constexpr PackField kScript_MCP_ProgScript[] = {
    PMR_SS(Script_MCP_ProgScript, m_count, 0x00),
    PMR_SP(Script_MCP_ProgScript, m_entries, 0x04, PtrArray, kRec_Script_MCP_ProgEntry, 0x00),
    PMR_SS(Script_MCP_ProgScript, m_8, 0x08),
};
constexpr PackField kScript_MCP_ProgScriptEntry[] = {
    PMR_SP(Script_MCP_ProgScriptEntry, m_script, 0x00, Ptr, kRec_Script_MCP_ProgScript, -1),
    PMR_SS(Script_MCP_ProgScriptEntry, m_4, 0x04),
};
constexpr PackField kScript_MCP_ProgScriptHeader[] = {
    PMR_SS(Script_MCP_ProgScriptHeader, m_0, 0x00), PMR_SS(Script_MCP_ProgScriptHeader, m_4, 0x04),
    PMR_SP(Script_MCP_ProgScriptHeader, m_script, 0x08, Ptr, kRec_Script_MCP_ProgScript, -1),
    PMR_SS(Script_MCP_ProgScriptHeader, m_c, 0x0C),
};
constexpr PackField kScript_MCP_Table0Entry[] = {
    PMR_SS(Script_MCP_Table0Entry, m_0, 0x00), PMR_SP(Script_MCP_Table0Entry, m_records, 0x04, Blob, -1, -1),
    PMR_SS(Script_MCP_Table0Entry, m_count, 0x08), PMR_SS(Script_MCP_Table0Entry, m_c, 0x0C),
};
constexpr PackField kScript_MCP_Table0[] = {
    PMR_SS(Script_MCP_Table0, m_count, 0x00),
    PMR_SP(Script_MCP_Table0, m_entries, 0x04, PtrPtrArray, kRec_Script_MCP_Table0Entry, 0x00),
};
constexpr PackField kScript_MCP[] = {
    PMR_SP(Script_MCP, m_0, 0x00, Ptr, kRec_Script_MCP_Table0, -1), PMR_SS(Script_MCP, m_stepCount, 0x04),
    PMR_SP(Script_MCP, m_steps, 0x08, PtrArray, kRec_Script_MCP_Step, 0x04),
    PMR_SP(Script_MCP, m_interfacePack, 0x0C, Blob, -1, -1), PMR_SS(Script_MCP, m_10, 0x10),
    PMR_SP(Script_MCP, m_loadingPack, 0x14, Blob, -1, -1), PMR_SS(Script_MCP, m_18, 0x18),
    PMR_SS(Script_MCP, m_numScripts, 0x1C),
    PMR_SP(Script_MCP, m_scripts, 0x20, PtrArray, kRec_Script_MCP_ProgScriptEntry, 0x1C),
    PMR_SP(Script_MCP, m_kartPack, 0x24, Blob, -1, -1), PMR_SP(Script_MCP, m_itemPack, 0x28, Blob, -1, -1),
    PMR_SS(Script_MCP, m_2c, 0x2C),
    PMR_SP(Script_MCP, m_progScript, 0x30, Ptr, kRec_Script_MCP_ProgScriptHeader, -1),
    PMR_SS(Script_MCP, m_envMap0, 0x34), PMR_SS(Script_MCP, m_36, 0x36), PMR_SS(Script_MCP, m_envMap1, 0x38),
    PMR_SS(Script_MCP, m_3a, 0x3A), PMR_SP(Script_MCP, m_font, 0x3C, Ptr, kRec_Script_Radar_Blip_Font, -1),
    PMR_SS(Script_MCP, m_numLevels, 0x40), PMR_SP(Script_MCP, m_clockbusterReqs, 0x44, Blob, -1, -1),
    PMR_SP(Script_MCP, m_48, 0x48, Blob, -1, -1), PMR_SS(Script_MCP, m_4c, 0x4C),
};
constexpr PackField kDataPackScript_MCP[] = {
    PMR_SP(DataPackScript_MCP, m_value, 0x00, Ptr, kRec_Script_MCP, -1), PMR_SS(DataPackScript_MCP, m_key, 0x04),
};
constexpr PackField kDataPackScriptTable_MCP[] = {
    PMR_SS(DataPackScriptTable_MCP, m_count, 0x00),
    PMR_SP(DataPackScriptTable_MCP, m_entries, 0x04, PtrArray, kRec_DataPackScript_MCP, 0x00),
};
constexpr PackField kScript_PMR_Kart_HudSet[] = {
    PMR_SP(Script_PMR_Kart_HudSet, m_small0, 0x00, Ptr, kRec_Script_Interface, -1),
    PMR_SP(Script_PMR_Kart_HudSet, m_small1, 0x04, Ptr, kRec_Script_Interface, -1),
    PMR_SP(Script_PMR_Kart_HudSet, m_small2, 0x08, Ptr, kRec_Script_Interface, -1),
    PMR_SP(Script_PMR_Kart_HudSet, m_large0, 0x0C, Ptr, kRec_Script_Interface, -1),
    PMR_SP(Script_PMR_Kart_HudSet, m_large1, 0x10, Ptr, kRec_Script_Interface, -1),
    PMR_SP(Script_PMR_Kart_HudSet, m_large2, 0x14, Ptr, kRec_Script_Interface, -1),
};
constexpr PackField kScript_PMR_Kart[] = {
    PMR_SS(Script_PMR_Kart, m_refs, 0x00), PMR_SS(Script_PMR_Kart, m_4, 0x04),
    PMR_SP(Script_PMR_Kart, m_b0, 0xB0, Ptr, kRec_Gfx_AnimModelMaster, -1),
    PMR_SP(Script_PMR_Kart, m_b4, 0xB4, Ptr, kRec_Script_PMR_Kart_Handling, -1),
    PMR_SP(Script_PMR_Kart, m_b8, 0xB8, Ptr, kRec_Script_PMR_Kart_EngineRef, -1),
    PMR_SP(Script_PMR_Kart, m_bc, 0xBC, Ptr, kRec_Script_PMR_Kart_Model, -1),
    PMR_SP(Script_PMR_Kart, m_c0, 0xC0, Ptr, kRec_Script_PMR_Kart_Gears, -1),
    PMR_SP(Script_PMR_Kart, m_c4, 0xC4, Ptr, kRec_Script_PMR_Kart_Voices, -1),
    PMR_SP(Script_PMR_Kart, m_hud, 0xC8, Ptr, kRec_Script_PMR_Kart_HudSet, -1), PMR_SS(Script_PMR_Kart, m_cc, 0xCC),
    PMR_SP(Script_PMR_Kart, m_d0, 0xD0, Ptr, kRec_Script_PMR_Kart_Offsets, -1), PMR_SS(Script_PMR_Kart, m_slaveCount, 0xD4),
    PMR_SP(Script_PMR_Kart, m_slaves, 0xD8, PtrArray, kRec_Script_Slave_ARRAY, 0xD4),
    PMR_SS(Script_PMR_Kart, m_modeSlaveCount, 0xDC),
    PMR_SP(Script_PMR_Kart, m_modeSlaves, 0xE0, PtrArray, kRec_Script_Slave_ARRAY, 0xDC),
    PMR_SS(Script_PMR_Kart, m_e4, 0xE4),
    PMR_SP(Script_PMR_Kart, m_e8, 0xE8, PtrPtrArray, kRec_Script_EventSequence, 0xE4), PMR_SS(Script_PMR_Kart, m_ec, 0xEC),
};
constexpr PackField kThingScriptRef[] = {
    PMR_SP(ThingScriptRef, m_script, 0x00, Ptr, kRec_Script_PMR_Kart, -1), PMR_SS(ThingScriptRef, m_type, 0x04),
    PMR_SS(ThingScriptRef, m_5, 0x05),
};
constexpr PackField kDataPackScript_Kart[] = {
    PMR_SP(DataPackScript_Kart, m_value, 0x00, Ptr, kRec_ThingScriptRef, -1),
    PMR_SS(DataPackScript_Kart, m_key, 0x04),
};
constexpr PackField kDataPackScriptTable_Kart[] = {
    PMR_SS(DataPackScriptTable_Kart, m_count, 0x00),
    PMR_SP(DataPackScriptTable_Kart, m_entries, 0x04, PtrArray, kRec_DataPackScript_Kart, 0x00),
};
constexpr PackField kDataPackScript_Interface[] = {
    PMR_SP(DataPackScript_Interface, m_value, 0x00, Ptr, kRec_Script_Interface, -1),
    PMR_SS(DataPackScript_Interface, m_key, 0x04),
};
constexpr PackField kDataPackScriptTable_Interface[] = {
    PMR_SS(DataPackScriptTable_Interface, m_count, 0x00),
    PMR_SP(DataPackScriptTable_Interface, m_entries, 0x04, PtrArray, kRec_DataPackScript_Interface, 0x00),
};
constexpr PackField kScript_SlaveTrack[] = {
    PMR_SS(Script_SlaveTrack, m_count, 0x00),
    PMR_SP(Script_SlaveTrack, m_slaves, 0x04, PtrArray, kRec_Script_Slave, 0x00), PMR_SS(Script_SlaveTrack, m_8, 0x08),
};
// A clip header (pmr/GfxAnim.h). Its key pointers depend on m_type / m_flags and hold leftover heap bytes (0xCDCDCDCD)
// where the sampler does not use them, so they stay untyped (pointer-or-value).
using Gfx::AnimationData;
constexpr PackField kGfx_AnimationData[] = {
    PMR_SS(AnimationData, m_type, 0x00), PMR_SS(AnimationData, m_flags, 0x04), PMR_SS(AnimationData, m_start, 0x08),
    PMR_SS(AnimationData, m_end, 0x0C), PMR_SS(AnimationData, m_nodeCount, 0x10),
    PMR_SS(AnimationData, m_constCount, 0x14), PMR_SP(AnimationData, m_animBits, 0x18, Opaque, -1, -1),
    PMR_SP(AnimationData, m_masks, 0x1C, Opaque, -1, -1), PMR_SP(AnimationData, m_times, 0x20, Opaque, -1, -1),
    PMR_SP(AnimationData, m_stream, 0x24, Opaque, -1, -1), PMR_SS(AnimationData, m_frameCount, 0x28),
    PMR_SP(AnimationData, m_consts, 0x2C, Opaque, -1, -1), PMR_SS(AnimationData, m_animCount, 0x30),
    { "m_remap", 0x34, 4u, (uint32_t)offsetof(AnimationData, m_remap), (uint32_t)sizeof(void*), FieldKind::Ptr, -1, -1,
      Select_AnimationData_remap, true },
};
using Gfx::AnimRemap;
constexpr PackField kGfx_AnimRemap[] = {
    PMR_SS(AnimRemap, m_constCount, 0x00), PMR_SS(AnimRemap, pad4, 0x04),
    PMR_SP(AnimRemap, m_animOfs, 0x08, Blob, -1, -1),
    PMR_SP(AnimRemap, m_constOfs, 0x0C, Opaque, -1, -1),     // pointer-or-value (0xCDCDCDCD without constants)
};
using Gfx::AnimCompoundLinearFixed;
constexpr PackField kGfx_AnimCompoundLinearFixed[] = {
    PMR_SS(AnimCompoundLinearFixed, m_constCount, 0x00), PMR_SS(AnimCompoundLinearFixed, m_linCount, 0x04),
    PMR_SS(AnimCompoundLinearFixed, m_quatCount, 0x08),
    PMR_SP(AnimCompoundLinearFixed, m_constOfs, 0x0C, Opaque, -1, -1),
    PMR_SP(AnimCompoundLinearFixed, m_quatOfs, 0x10, Opaque, -1, -1),
    PMR_SP(AnimCompoundLinearFixed, m_linOfs, 0x14, Opaque, -1, -1),
    PMR_SP(AnimCompoundLinearFixed, m_consts, 0x18, Opaque, -1, -1),
    PMR_SP(AnimCompoundLinearFixed, m_lin, 0x1C, Opaque, -1, -1),
    PMR_SP(AnimCompoundLinearFixed, m_quat, 0x20, Opaque, -1, -1),
};
constexpr PackField kScript_PMR_Kart_MotionSet[] = {
    PMR_SS(Script_PMR_Kart_MotionSet, m_count, 0x00),
    PMR_SP(Script_PMR_Kart_MotionSet, m_motions, 0x04, PtrPtrArray, kRec_Script_Motion, 0x00),
    PMR_SS(Script_PMR_Kart_MotionSet, m_8, 0x08), PMR_SS(Script_PMR_Kart_MotionSet, m_c, 0x0C),
};
constexpr PackField kScript_PMR_Kart_MotionEntry[] = {
    PMR_SS(Script_PMR_Kart_MotionEntry, m_state, 0x00),
    PMR_SP(Script_PMR_Kart_MotionEntry, m_set, 0x04, Ptr, kRec_Script_PMR_Kart_MotionSet, -1),
};
constexpr PackField kScript_PMR_Kart_Model[] = {
    PMR_SP(Script_PMR_Kart_Model, m_skeleton, 0x00, Ptr, kRec_Gfx_AnimModelMaster, -1),
    PMR_SP(Script_PMR_Kart_Model, m_bones, 0x04, Ptr, kRec_Script_Motion, -1),
    PMR_SP(Script_PMR_Kart_Model, m_8, 0x08, Ptr, kRec_Gfx_AnimationData, -1),
    PMR_SP(Script_PMR_Kart_Model, m_c, 0x0C, Ptr, kRec_Gfx_AnimationData, -1),
    PMR_SP(Script_PMR_Kart_Model, m_10, 0x10, Ptr, kRec_Gfx_AnimationData, -1),
    PMR_SS(Script_PMR_Kart_Model, m_14, 0x14),
    PMR_SP(Script_PMR_Kart_Model, m_18, 0x18, Ptr, kRec_Gfx_AnimationData, -1),
    PMR_SS(Script_PMR_Kart_Model, m_1c, 0x1C),
    PMR_SS(Script_PMR_Kart_Model, m_motionCount, 0x30),
    PMR_SP(Script_PMR_Kart_Model, m_motions, 0x34, PtrArray, kRec_Script_PMR_Kart_MotionEntry, 0x30),
    PMR_SS(Script_PMR_Kart_Model, m_slotCount, 0x38), PMR_SP(Script_PMR_Kart_Model, m_slots, 0x3C, Opaque, -1, -1),
    PMR_SS(Script_PMR_Kart_Model, m_40, 0x40), PMR_SP(Script_PMR_Kart_Model, m_44, 0x44, Opaque, -1, -1),
    PMR_SS(Script_PMR_Kart_Model, m_48, 0x48), PMR_SP(Script_PMR_Kart_Model, m_4c, 0x4C, Opaque, -1, -1),
    PMR_SS(Script_PMR_Kart_Model, m_50, 0x50), PMR_SP(Script_PMR_Kart_Model, m_54, 0x54, Opaque, -1, -1),
    PMR_SS(Script_PMR_Kart_Model, m_58, 0x58),
};

constexpr PackRecordType kTypes[] = {
    PMR_SR(Script_F32Key, kScript_F32Key, 0xC),
    PMR_SR(Script_PointKey, kScript_PointKey, 0x10),
    PMR_SR(Script_VectorKey, kScript_VectorKey, 0x20),
    PMR_SR(Script_ColorKey, kScript_ColorKey, 0xC),
    PMR_SR(Script_UVKey, kScript_UVKey, 0x28),
    PMR_SR(Script_ActiveKey, kScript_ActiveKey, 0x14),
    PMR_SR(Script_Ele_Tracks, kScript_Ele_Tracks, 0x30),
    PMR_SR(Script_CodeArgs, kScript_CodeArgs, 0xC),
    PMR_SR(Script_CodeQuery, kScript_CodeQuery, 0x8),
    PMR_SR(Script_VarOp, kScript_VarOp, 0xC),
    PMR_SR(Script_VarOps, kScript_VarOps, 0x8),
    PMR_SR(Script_VarPair, kScript_VarPair, 0x8),
    PMR_SR(Script_Variable, kScript_Variable, 0x24),
    PMR_SR(Script_Variable_ARRAY, kScript_Variable_ARRAY, 0x8),
    PMR_SR(Script_Interface_Condition, kScript_Interface_Condition, 0x8),
    PMR_SR(Script_Ele_Op, kScript_Ele_Op, 0xC),
    PMR_SR(Script_Ele_Actions_ARRAY, kScript_Ele_Actions_ARRAY, 0x10),
    PMR_SR(Script_Interface_Action, kScript_Interface_Action, 0x24),
    PMR_SR(Script_Ele_InterfaceData, kScript_Ele_InterfaceData, 0x14),
    PMR_SR(Script_Interface_Triggers, kScript_Interface_Triggers, 0x1C),
    PMR_SR(Script_Name, kScript_Name, 0x8),
    PMR_SR(Script_Ele_Align, kScript_Ele_Align, 0x8),
    PMR_SR(Script_Ele_StateKey, kScript_Ele_StateKey, 0x10),
    PMR_SR(Script_Ele_ActionKey, kScript_Ele_ActionKey, 0x14),
    PMR_SR(Script_Ele_EventTracks, kScript_Ele_EventTracks, 0x40),
    PMR_SR(Script_Ele_Event, kScript_Ele_Event, 0xC),
    PMR_SR(Script_Interface_ButtonCondition_ValueCompare, kScript_Interface_ButtonCondition_ValueCompare, 0x10),
    PMR_SR(Script_Interface_ButtonCondition_Input, kScript_Interface_ButtonCondition_Input, 0x10),
    PMR_SR(Script_Interface_ButtonCondition_Item, kScript_Interface_ButtonCondition_Item, 0xC),
    PMR_SR(Script_Interface_ButtonCondition, kScript_Interface_ButtonCondition, 0xC),
    PMR_SR(Script_Elements, kScript_Elements, 0x64),
    PMR_SR(Script_Ele_Interface, kScript_Ele_Interface, 0x10),
    PMR_SR(Script_F32Key_ARRAY, kScript_F32Key_ARRAY, 0x8),
    PMR_SR(Script_Interface, kScript_Interface, 0x4C),
    PMR_SR(Script_SoundParams, kScript_SoundParams, 0xC),
    PMR_SR(Script_Sound, kScript_Sound, 0x1C),
    PMR_SR(Script_SoundKey, kScript_SoundKey, 0x10),
    PMR_SR(Script_Sound_Sequence, kScript_Sound_Sequence, 0x20),
    PMR_SR(Script_Ele_Sprite, kScript_Ele_Sprite, 0x10),
    PMR_SR(Script_Local_String, kScript_Local_String, 0x10),
    PMR_SR(Script_Font, kScript_Font, 0x30),
    PMR_SR(Script_Ele_FontStyle, kScript_Ele_FontStyle, 0x30),
    PMR_SR(Script_Ele_FontSet, kScript_Ele_FontSet, 0x10),
    PMR_SR(Script_Ele_Text, kScript_Ele_Text, 0x20),
    PMR_SR(Script_Ele_Sound, kScript_Ele_Sound, 0x10),
    PMR_SR(Script_Ele_Pair, kScript_Ele_Pair, 0x10),
    PMR_SR(Script_Ele_Panel, kScript_Ele_Panel, 0x120),
    PMR_SR(Script_Ele_Plain, kScript_Ele_Plain, 0x10),
    PMR_SR(Script_Interface_Triggers_ARRAY, kScript_Interface_Triggers_ARRAY, 0x8),
    PMR_SR(Script_Ele_Button_Info, kScript_Ele_Button_Info, 0x30),
    PMR_SR(Script_Value, kScript_Value, 0x8),
    PMR_SR(Script_Ele_SoundOp, kScript_Ele_SoundOp, 0x10),
    PMR_SR(Script_PMR_Kart_HudSet, kScript_PMR_Kart_HudSet, 0x18),
    PMR_SR(Script_PMR_Kart, kScript_PMR_Kart, 0xF0),
    PMR_SR(ThingScriptRef, kThingScriptRef, 0x10),
    PMR_SR(DataPackScript_Kart, kDataPackScript_Kart, 0x8),
    PMR_SR(DataPackScriptTable_Kart, kDataPackScriptTable_Kart, 0x8),
    PMR_SR(DataPackScript_Interface, kDataPackScript_Interface, 0x8),
    PMR_SR(DataPackScriptTable_Interface, kDataPackScriptTable_Interface, 0x8),
    PMR_SR(Script_SlaveTrack, kScript_SlaveTrack, 0xC),
    PMR_SR(Gfx::AnimationData, kGfx_AnimationData, 0x38),
    PMR_SR(Gfx::AnimCompoundLinearFixed, kGfx_AnimCompoundLinearFixed, 0x24),
    PMR_SR(Script_PMR_Kart_MotionSet, kScript_PMR_Kart_MotionSet, 0x10),
    PMR_SR(Script_PMR_Kart_MotionEntry, kScript_PMR_Kart_MotionEntry, 0x8),
    PMR_SR(Script_PMR_Kart_Model, kScript_PMR_Kart_Model, 0x80),
    PMR_SR(Script_PMR_Kart_DriftTier, kScript_PMR_Kart_DriftTier, 0x14),
    PMR_SR(Script_PMR_Kart_Drift, kScript_PMR_Kart_Drift, 0x30),
    PMR_SR(Script_PMR_Kart_TimedSlaves, kScript_PMR_Kart_TimedSlaves, 0x10),
    PMR_SR(Script_PMR_Kart_ParamsFx, kScript_PMR_Kart_ParamsFx, 0x20),
    PMR_SR(Script_PMR_Kart_Params, kScript_PMR_Kart_Params, 0x60),
    PMR_SR(Script_PMR_Kart_CameraEntry, kScript_PMR_Kart_CameraEntry, 0x8),
    PMR_SR(Script_PMR_Kart_Handling, kScript_PMR_Kart_Handling, 0x30),
    PMR_SR(Script_PMR_Kart_Chassis, kScript_PMR_Kart_Chassis, 0x50),
    PMR_SR(Script_PMR_Kart_Engine, kScript_PMR_Kart_Engine, 0x40),
    PMR_SR(Script_PMR_Kart_EngineRef, kScript_PMR_Kart_EngineRef, 0x8),
    PMR_SR(Script_PMR_Kart_Gears, kScript_PMR_Kart_Gears, 0x30),
    PMR_SR(Script_PMR_Kart_Voices, kScript_PMR_Kart_Voices, 0x18),
    PMR_SR(Script_PMR_Kart_Offsets, kScript_PMR_Kart_Offsets, 0x40),
    PMR_SR(Script_Ele_TextEntry, kScript_Ele_TextEntry, 0x8),
    PMR_SR(Script_Ele_TextList, kScript_Ele_TextList, 0xC),
    PMR_SR(Script_Ele_ModelClip, kScript_Ele_ModelClip, 0x8),
    PMR_SR(Script_Ele_Model, kScript_Ele_Model, 0x1C),
    PMR_SR(Script_Ele_Particle, kScript_Ele_Particle, 0x40),
    PMR_SR(Script_Ele_EmitterDef, kScript_Ele_EmitterDef, 0x14),
    PMR_SR(Script_Ele_Emitter, kScript_Ele_Emitter, 0x10),
    PMR_SR(Script_MCP_Track, kScript_MCP_Track, 0x8),
    PMR_SR(Script_MCP_Step, kScript_MCP_Step, 0x10),
    PMR_SR(Script_MCP_TrackList, kScript_MCP_TrackList, 0x8),
    PMR_SR(Script_MCP_TrackSet, kScript_MCP_TrackSet, 0xC),
    PMR_SR(Script_MCP_ProgEntry, kScript_MCP_ProgEntry, 0x20),
    PMR_SR(Script_MCP_ProgScript, kScript_MCP_ProgScript, 0xC),
    PMR_SR(Script_MCP_ProgScriptEntry, kScript_MCP_ProgScriptEntry, 0x8),
    PMR_SR(Script_MCP_ProgScriptHeader, kScript_MCP_ProgScriptHeader, 0x10),
    PMR_SR(Script_MCP, kScript_MCP, 0x50),
    PMR_SR(DataPackScript_MCP, kDataPackScript_MCP, 0x8),
    PMR_SR(DataPackScriptTable_MCP, kDataPackScriptTable_MCP, 0x8),
    PMR_SR(Script_MCP_Table0Entry, kScript_MCP_Table0Entry, 0x10),
    PMR_SR(Script_MCP_Table0, kScript_MCP_Table0, 0x8),
    PMR_SR(Gfx::AnimRemap, kGfx_AnimRemap, 0x10),
    PMR_SR(Script_Interface_Test, kScript_Interface_Test, 0x14),
    PMR_SR(Script_Interface_VarTrigger, kScript_Interface_VarTrigger, 0xC),
    PMR_SR(Script_ValuePair, kScript_ValuePair, 0x8),
};

static_assert(sizeof(kTypes) / sizeof(kTypes[0]) == kRec_ScriptEnd - kRec_ScriptBase, "one type per id");

constexpr bool CheckAll()
{
    for (const PackRecordType& t : kTypes)
        if (!CheckPackRecordType(t))
            return false;
    return true;
}
static_assert(CheckAll(), "script pack schema does not match the record definitions");

} // namespace

const PackRecordTable& ScriptRecordTable()
{
    static const PackRecordTable t = {kRec_ScriptBase, kRec_ScriptEnd - kRec_ScriptBase, kTypes};
    return t;
}

} } }
