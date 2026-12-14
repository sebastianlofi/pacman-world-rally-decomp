// Compile-time check of game/InterfaceRecords.h against the decomp's interface records (include/pmr/PackRecords_Script.h),
// whose natural layout is the PC file's on x86-32 and the pack translator's natively (enhancements/port/PackSchema_Script.cpp
// lists every member with its file offset). Built into pmr_enh_port_packs, so wherever the decomp's include/ is known
// (every native game build, and the 32-bit builds that have it). Nothing to run: the static_asserts are the check.
// Only the script records are included, so the check also compiles for x86-32 (i686 MinGW).
#include "game/InterfaceRecords.h"

#include <cstddef>

#include "pmr/PackRecords_Script.h"
#include "pmr/PackRecords_Thing.h"

namespace pmr { namespace enh { namespace iface { namespace {

#define PMR_SAME(ours, m, theirs, t) \
    static_assert(offsetof(ours, m) == offsetof(theirs, t) && sizeof(((ours*)nullptr)->m) == sizeof(((theirs*)nullptr)->t), \
                  #ours "::" #m " is " #theirs "::" #t)
#define PMR_SAME_SIZE(ours, theirs) static_assert(sizeof(ours) == sizeof(theirs), #ours " is " #theirs)

PMR_SAME_SIZE(CodeArgs, Script_CodeArgs);
PMR_SAME(CodeArgs, aIsVar, Script_CodeArgs, m_aIsVar);
PMR_SAME(CodeArgs, bIsVar, Script_CodeArgs, m_bIsVar);
PMR_SAME(CodeArgs, a, Script_CodeArgs, m_a);
PMR_SAME(CodeArgs, b, Script_CodeArgs, m_b);

PMR_SAME_SIZE(CodeQuery, Script_CodeQuery);
PMR_SAME(CodeQuery, code, Script_CodeQuery, m_code);
PMR_SAME(CodeQuery, args, Script_CodeQuery, m_args);

PMR_SAME_SIZE(VarDef, Script_Variable);
PMR_SAME(VarDef, name, Script_Variable, m_name);
PMR_SAME(VarDef, kind, Script_Variable, m_kind);
PMR_SAME(VarDef, hasMinVar, Script_Variable, m_hasMinVar);
PMR_SAME(VarDef, hasMaxVar, Script_Variable, m_hasMaxVar);
PMR_SAME(VarDef, wrap, Script_Variable, m_wrap);
PMR_SAME(VarDef, defaultValue, Script_Variable, m_default);
PMR_SAME(VarDef, payload, Script_Variable, m_payload);
PMR_SAME(VarDef, min, Script_Variable, m_min);
PMR_SAME(VarDef, minVar, Script_Variable, m_minVar);
PMR_SAME(VarDef, max, Script_Variable, m_max);
PMR_SAME(VarDef, maxVar, Script_Variable, m_maxVar);
PMR_SAME(VarDef, dynamic, Script_Variable, m_dynamic);

PMR_SAME_SIZE(VarTable, Script_Variable_ARRAY);
PMR_SAME(VarTable, count, Script_Variable_ARRAY, m_count);
PMR_SAME(VarTable, defs, Script_Variable_ARRAY, m_variables);

PMR_SAME_SIZE(NameRecord, Script_Name);
PMR_SAME(NameRecord, name, Script_Name, m_name);
PMR_SAME(NameRecord, id, Script_Name, m_id);

PMR_SAME_SIZE(ScriptInterface, Script_Interface);
PMR_SAME(ScriptInterface, notify, Script_Interface, m_notify);
PMR_SAME(ScriptInterface, mode, Script_Interface, m_mode);
PMR_SAME(ScriptInterface, kind, Script_Interface, m_kind);
PMR_SAME(ScriptInterface, vars, Script_Interface, m_variables);
PMR_SAME(ScriptInterface, ruleCount, Script_Interface, m_triggerCount);
PMR_SAME(ScriptInterface, rules, Script_Interface, m_triggers);
PMR_SAME(ScriptInterface, priority, Script_Interface, m_priority);
PMR_SAME(ScriptInterface, name, Script_Interface, m_name);
PMR_SAME(ScriptInterface, elementCount, Script_Interface, m_elementCount);
PMR_SAME(ScriptInterface, elements, Script_Interface, m_elements);
#if UINTPTR_MAX != 0xFFFFFFFFu
PMR_SAME(ScriptInterface, sound, Script_Interface, m_sound);
PMR_SAME(ScriptInterface, sound24, Script_Interface, m_24);
PMR_SAME(ScriptInterface, sound28, Script_Interface, m_28);
PMR_SAME(ScriptInterface, fadeCount, Script_Interface, m_fadeCount);
PMR_SAME(ScriptInterface, fade, Script_Interface, m_fade);
PMR_SAME(ScriptInterface, sound34, Script_Interface, m_34);
PMR_SAME(ScriptInterface, fadeVolume, Script_Interface, m_fadeVolume);
#endif

PMR_SAME_SIZE(VectorKeyRec, Script_VectorKey);
PMR_SAME(VectorKeyRec, value, Script_VectorKey, m_value);
PMR_SAME(VectorKeyRec, duration, Script_VectorKey, m_duration);

PMR_SAME_SIZE(TracksRec, Script_Ele_Tracks);
PMR_SAME(TracksRec, positionCount, Script_Ele_Tracks, m_positionCount);
PMR_SAME(TracksRec, position, Script_Ele_Tracks, m_position);
PMR_SAME(TracksRec, scaleCount, Script_Ele_Tracks, m_scaleCount);
PMR_SAME(TracksRec, scale, Script_Ele_Tracks, m_scale);
PMR_SAME(TracksRec, uv, Script_Ele_Tracks, m_uv);

PMR_SAME_SIZE(EventTracksRec, Script_Ele_EventTracks);
PMR_SAME(EventTracksRec, positionCount, Script_Ele_EventTracks, m_positionCount);
PMR_SAME(EventTracksRec, position, Script_Ele_EventTracks, m_position);
PMR_SAME(EventTracksRec, u30, Script_Ele_EventTracks, m_30);
PMR_SAME_SIZE(EventRec, Script_Ele_Event);
PMR_SAME(EventRec, tracks, Script_Ele_Event, m_tracks);
PMR_SAME(EventRec, value, Script_Ele_Event, m_8);
PMR_SAME_SIZE(ElementRec, Script_Elements);
PMR_SAME(ElementRec, name, Script_Elements, m_name);
PMR_SAME(ElementRec, condition, Script_Elements, m_condition);
PMR_SAME(ElementRec, type, Script_Elements, m_type);
PMR_SAME(ElementRec, kind, Script_Elements, m_kind);
PMR_SAME(ElementRec, u14, Script_Elements, m_14);
PMR_SAME(ElementRec, data, Script_Elements, m_data);
PMR_SAME(ElementRec, selectable, Script_Elements, m_selectable);
PMR_SAME(ElementRec, anchor, Script_Elements, m_anchor);
PMR_SAME(ElementRec, parent, Script_Elements, m_parent);
PMR_SAME(ElementRec, buttonInfo, Script_Elements, m_buttonInfo);
PMR_SAME(ElementRec, align, Script_Elements, m_align);
PMR_SAME(ElementRec, u30, Script_Elements, m_30);
PMR_SAME(ElementRec, tracks, Script_Elements, m_tracks);
PMR_SAME(ElementRec, eventCount, Script_Elements, m_eventCount);
PMR_SAME(ElementRec, events, Script_Elements, m_events);
PMR_SAME(ElementRec, first, Script_Elements, m_first);

PMR_SAME_SIZE(ConditionRec, Script_Interface_ButtonCondition);
PMR_SAME(ConditionRec, mode, Script_Interface_ButtonCondition, m_mode);
PMR_SAME(ConditionRec, count, Script_Interface_ButtonCondition, m_count);
PMR_SAME(ConditionRec, items, Script_Interface_ButtonCondition, m_items);

PMR_SAME_SIZE(LocalStringRec, Script_Local_String);
PMR_SAME(LocalStringRec, text, Script_Local_String, m_text);

PMR_SAME_SIZE(TextRec, Script_Ele_Text);
PMR_SAME(TextRec, source, Script_Ele_Text, m_source);
PMR_SAME(TextRec, indirect, Script_Ele_Text, m_indirect);
PMR_SAME(TextRec, string, Script_Ele_Text, m_string);
PMR_SAME(TextRec, list, Script_Ele_Text, m_list);
PMR_SAME(TextRec, font, Script_Ele_Text, m_font);
PMR_SAME(TextRec, u10, Script_Ele_Text, m_10);

PMR_SAME_SIZE(TextEntryRec, Script_Ele_TextEntry);
PMR_SAME(TextEntryRec, string, Script_Ele_TextEntry, m_string);
PMR_SAME_SIZE(TextListRec, Script_Ele_TextList);
PMR_SAME(TextListRec, count, Script_Ele_TextList, m_count);
PMR_SAME(TextListRec, entries, Script_Ele_TextList, m_entries);
static_assert(offsetof(TextListRec, enabled) == offsetof(Script_Ele_TextList, m_8) &&
              offsetof(TextListRec, variable) == offsetof(Script_Ele_TextList, m_8) + 2, "the text list's flags word is m_8");

PMR_SAME_SIZE(ButtonInfoRec, Script_Ele_Button_Info);
static_assert(offsetof(ButtonInfoRec, priority) == offsetof(Script_Ele_Button_Info, m_neighbours) &&
              offsetof(ButtonInfoRec, left) == offsetof(Script_Ele_Button_Info, m_neighbours) + 3, "the neighbour bytes are m_neighbours");
PMR_SAME(ButtonInfoRec, u4, Script_Ele_Button_Info, m_4);
PMR_SAME(ButtonInfoRec, keyCount, Script_Ele_Button_Info, m_keyCount);
PMR_SAME(ButtonInfoRec, keys, Script_Ele_Button_Info, m_keys);
PMR_SAME(ButtonInfoRec, enterCount, Script_Ele_Button_Info, m_enterCount);
PMR_SAME(ButtonInfoRec, enter, Script_Ele_Button_Info, m_enter);
PMR_SAME(ButtonInfoRec, pressCount, Script_Ele_Button_Info, m_pressCount);
PMR_SAME(ButtonInfoRec, press, Script_Ele_Button_Info, m_press);
PMR_SAME(ButtonInfoRec, ruleCount, Script_Ele_Button_Info, m_triggerCount);
PMR_SAME(ButtonInfoRec, rules, Script_Ele_Button_Info, m_triggers);
PMR_SAME(ButtonInfoRec, u28, Script_Ele_Button_Info, m_28);

PMR_SAME_SIZE(RuleRec, Script_Interface_Triggers);
PMR_SAME(RuleRec, type, Script_Interface_Triggers, m_type);
PMR_SAME(RuleRec, trigger, Script_Interface_Triggers, m_trigger);
PMR_SAME(RuleRec, u08, Script_Interface_Triggers, m_8);
PMR_SAME(RuleRec, conditionCount, Script_Interface_Triggers, m_conditionCount);
PMR_SAME(RuleRec, conditions, Script_Interface_Triggers, m_conditions);
PMR_SAME(RuleRec, actionCount, Script_Interface_Triggers, m_actionCount);
PMR_SAME(RuleRec, actions, Script_Interface_Triggers, m_actions);

PMR_SAME_SIZE(ActionRec, Script_Interface_Action);
PMR_SAME(ActionRec, type, Script_Interface_Action, m_type);
PMR_SAME(ActionRec, arg, Script_Interface_Action, m_arg);
PMR_SAME(ActionRec, u08, Script_Interface_Action, m_8);
PMR_SAME(ActionRec, uc, Script_Interface_Action, m_c);
PMR_SAME(ActionRec, sound, Script_Interface_Action, m_sound);
static_assert(offsetof(ActionRec, stepCount) == offsetof(Script_Interface_Action, m_1c) &&
              offsetof(ActionRec, steps) == offsetof(Script_Interface_Action, m_1c) + 4 &&
              offsetof(ActionRec, steps) + sizeof(ActionStepsWord) ==
                  offsetof(Script_Interface_Action, m_1c) + sizeof(((Script_Interface_Action*)nullptr)->m_1c),
              "the action's steps are m_1c (a count and a 32-bit word natively)");

PMR_SAME_SIZE(OpRec, Script_Ele_Op);
PMR_SAME(OpRec, u0, Script_Ele_Op, m_0);
PMR_SAME(OpRec, type, Script_Ele_Op, m_type);
PMR_SAME(OpRec, arg, Script_Ele_Op, m_arg);

PMR_SAME_SIZE(OpsRec, Script_Ele_Actions_ARRAY);
PMR_SAME(OpsRec, count, Script_Ele_Actions_ARRAY, m_count);
PMR_SAME(OpsRec, ops, Script_Ele_Actions_ARRAY, m_ops);

PMR_SAME_SIZE(ValueRec, Script_Value);
PMR_SAME(ValueRec, isVar, Script_Value, m_isVar);
PMR_SAME(ValueRec, value, Script_Value, m_value);

PMR_SAME_SIZE(TestRec, Script_Interface_Test);
PMR_SAME(TestRec, aKind, Script_Interface_Test, m_aKind);
PMR_SAME(TestRec, op, Script_Interface_Test, m_op);
PMR_SAME(TestRec, bKind, Script_Interface_Test, m_bKind);
PMR_SAME(TestRec, a, Script_Interface_Test, m_a);
PMR_SAME(TestRec, aQuery, Script_Interface_Test, m_aQuery);
PMR_SAME(TestRec, b, Script_Interface_Test, m_b);
PMR_SAME(TestRec, bQuery, Script_Interface_Test, m_bQuery);

PMR_SAME_SIZE(VarTimerRec, Script_VarPair);

PMR_SAME_SIZE(SoundOpRec, Script_Ele_SoundOp);
PMR_SAME(SoundOpRec, query, Script_Ele_SoundOp, m_query);
PMR_SAME(SoundOpRec, value, Script_Ele_SoundOp, m_value);

PMR_SAME_SIZE(PanelRec, Script_Ele_Panel);
PMR_SAME(PanelRec, u114, Script_Ele_Panel, m_114);

PMR_SAME_SIZE(RuleCondRec, Script_Interface_Condition);
PMR_SAME(RuleCondRec, type, Script_Interface_Condition, m_type);
PMR_SAME(RuleCondRec, test, Script_Interface_Condition, m_arg);

PMR_SAME_SIZE(VarCalcRec, Script_VarOp);
PMR_SAME(VarCalcRec, u8, Script_VarOp, m_8);
PMR_SAME_SIZE(VarCalcListRec, Script_VarOps);
PMR_SAME(VarCalcListRec, count, Script_VarOps, m_count);
PMR_SAME(VarCalcListRec, ops, Script_VarOps, m_ops);

// The term's type is a byte the condition check reads (the decomp's record declares the word as a pointer).
PMR_SAME_SIZE(TermRec, Script_Interface_ButtonCondition_Item);
PMR_SAME(TermRec, data, Script_Interface_ButtonCondition_Item, m_arg);
PMR_SAME(TermRec, value, Script_Interface_ButtonCondition_Item, m_8);

PMR_SAME_SIZE(SpriteRec, Script_Ele_Sprite);
PMR_SAME(SpriteRec, texture, Script_Ele_Sprite, m_texture);
PMR_SAME(SpriteRec, anim, Script_Ele_Sprite, m_anim);
PMR_SAME(SpriteRec, uc, Script_Ele_Sprite, m_c);

PMR_SAME_SIZE(ChildInterfaceRec, Script_Ele_Interface);
PMR_SAME(ChildInterfaceRec, page, Script_Ele_Interface, m_interface);
PMR_SAME(ChildInterfaceRec, count, Script_Ele_Interface, m_count);
PMR_SAME(ChildInterfaceRec, items, Script_Ele_Interface, m_items);

PMR_SAME_SIZE(ModelClipRec, Script_Ele_ModelClip);
PMR_SAME(ModelClipRec, clip, Script_Ele_ModelClip, m_clip);
PMR_SAME(ModelClipRec, sound, Script_Ele_ModelClip, m_sound);
PMR_SAME_SIZE(ModelRec, Script_Ele_Model);
PMR_SAME(ModelRec, clips, Script_Ele_Model, m_clips);
PMR_SAME(ModelRec, mode, Script_Ele_Model, m_mode);
PMR_SAME(ModelRec, var, Script_Ele_Model, m_var);
PMR_SAME(ModelRec, actionCount, Script_Ele_Model, m_actionCount);
PMR_SAME(ModelRec, actions, Script_Ele_Model, m_actions);

// A kart pack entry, down to its driver motions (the 1P wheel's models of slots 16 / 17).
PMR_SAME(KartScriptRefRec, script, ThingScriptRef, m_script);
PMR_SAME(KartScriptRefRec, type, ThingScriptRef, m_type);
PMR_SAME(KartScriptRec, master, Script_PMR_Kart, m_b0);
PMR_SAME(KartScriptRec, model, Script_PMR_Kart, m_bc);
PMR_SAME(KartModelRec, bones, Script_PMR_Kart_Model, m_bones);
PMR_SAME(KartModelRec, motionCount, Script_PMR_Kart_Model, m_motionCount);
PMR_SAME(KartModelRec, motions, Script_PMR_Kart_Model, m_motions);
PMR_SAME_SIZE(KartMotionEntryRec, Script_PMR_Kart_MotionEntry);
PMR_SAME(KartMotionEntryRec, state, Script_PMR_Kart_MotionEntry, m_state);
PMR_SAME(KartMotionEntryRec, set, Script_PMR_Kart_MotionEntry, m_set);
PMR_SAME_SIZE(KartMotionSetRec, Script_PMR_Kart_MotionSet);
PMR_SAME(KartMotionSetRec, count, Script_PMR_Kart_MotionSet, m_count);
PMR_SAME(KartMotionSetRec, motions, Script_PMR_Kart_MotionSet, m_motions);
PMR_SAME(MotionRec, name, Script_Motion, m_name);
PMR_SAME(MotionRec, modelSet, Script_Motion, m_8);
PMR_SAME(MotionRec, master, Script_Motion, m_master);
PMR_SAME(MotionRec, modelCount, Script_Motion, m_modelCount);
PMR_SAME(MotionRec, attachCount, Script_Motion, m_attachCount);
PMR_SAME(MotionRec, blendScale, Script_Motion, m_blendScale);
PMR_SAME(MotionRec, slaves, Script_Motion, m_slaves);
static_assert(offsetof(MotionRec, slaves) + offsetof(decltype(MotionRec::slaves), count) ==
                  offsetof(Script_Motion, m_slaves) + offsetof(Script_Slave_ARRAY, m_count), "MotionRec::slaves.count");
PMR_SAME_SIZE(MotionModelSetRec, Script_MotionModelSet);
PMR_SAME(MotionModelSetRec, master, Script_MotionModelSet, m_master);
PMR_SAME(MotionModelSetRec, modelCount, Script_MotionModelSet, m_modelCount);
PMR_SAME(MotionModelSetRec, attachCount, Script_MotionModelSet, m_attachCount);
PMR_SAME(MotionModelSetRec, attach, Script_MotionModelSet, m_attach);

#undef PMR_SAME
#undef PMR_SAME_SIZE

} } } }
