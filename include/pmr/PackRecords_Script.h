#ifndef PMR_PACKRECORDS_SCRIPT_H
#define PMR_PACKRECORDS_SCRIPT_H

#include "pmr/types.h"
#include "pmr/ViewSize.h"

struct ShaderAnim;
namespace Gfx { struct AnimationData; struct AnimModelMaster; }
struct Script_Slave;
struct Script_SlaveTrack;
struct Script_Slave_ARRAY;
struct Script_Motion;
struct Script_EventSequence;
struct Script_SurfaceScript;
struct Script_CollisionProperties;
struct Script_PMR_Kart_Model;
struct Script_PMR_Kart_MotionEntry;
struct Script_PMR_Kart_MotionSet;
struct Script_F32Key;
struct Script_PointKey;
struct Script_VectorKey;
struct Script_ColorKey;
struct Script_UVKey;
struct Script_ActiveKey;
struct Script_Ele_Tracks;
struct Script_CodeArgs;
struct Script_CodeQuery;
struct Script_VarOp;
struct Script_VarOps;
struct Script_VarPair;
struct Script_Variable;
struct Script_Variable_ARRAY;
struct Script_Interface_Condition;
struct Script_Ele_Op;
struct Script_Ele_Actions_ARRAY;
struct Script_Interface_Action;
struct Script_Ele_InterfaceData;
struct Script_Interface_Triggers;
struct Script_Name;
struct Script_Ele_Align;
struct Script_Ele_StateKey;
struct Script_Ele_ActionKey;
struct Script_Ele_EventTracks;
struct Script_Ele_Event;
struct Script_Interface_ButtonCondition_ValueCompare;
struct Script_Interface_ButtonCondition_Input;
struct Script_Interface_ButtonCondition_Item;
struct Script_Interface_ButtonCondition;
struct Script_Elements;
struct Script_Ele_Interface;
struct Script_F32Key_ARRAY;
struct Script_Interface;
struct Script_SoundParams;
struct Script_Sound;
struct Script_SoundKey;
struct Script_Sound_Sequence;
struct Script_Ele_Sprite;
struct Script_Local_String;
struct Script_Font;
struct Script_Ele_FontStyle;
struct Script_Ele_FontSet;
struct Script_Ele_Text;
struct Script_Ele_TextList;
struct Script_Ele_Sound;
struct Script_Ele_Pair;
struct Script_Ele_Panel;
struct Script_Ele_Plain;
struct Script_Interface_Triggers_ARRAY;
struct Script_Ele_Button_Info;
struct Script_Value;
struct Script_ValuePair;
struct Script_Ele_SoundOp;
struct Script_PMR_Kart_HudSet;
struct Script_PMR_Kart;
struct ThingScriptRef;
struct DataPackScript_Kart;
struct DataPackScriptTable_Kart;
struct DataPackScript_Interface;
struct DataPackScriptTable_Interface;

struct Script_F32Key
{
    f32 m_value;
    u8 m_ease;
    u8 m_loop;
    u16 m_6;
    f32 m_duration;
};

struct Script_PointKey
{
    f32 m_value[2];
    u8 m_ease;
    u8 m_loop;
    u16 m_a;
    f32 m_duration;
};

struct Script_VectorKey
{
    f32 m_value[4];
    u8 m_ease;
    u8 m_loop;
    u16 m_12;
    f32 m_duration;
    u8 m_18[0x8];
};

struct Script_ColorKey
{
    u32 m_color;
    u8 m_ease;
    u8 m_loop;
    u16 m_6;
    f32 m_duration;
};

struct Script_UVKey
{
    f32 m_value[4];
    u8 m_ease;
    u8 m_loop;
    u16 m_12;
    f32 m_duration;
    f32 m_rect[4];
};

struct Script_ActiveKey
{
    u32 m_0;
    u8 m_value;
    u8 m_loop;
    u16 m_6;
    f32 m_duration;
    u8 m_c[0x8];
};

struct Script_Ele_Tracks
{
    u32 m_positionCount;
    Script_VectorKey* m_position;
    u32 m_rotationCount;
    Script_VectorKey* m_rotation;
    u32 m_scaleCount;
    Script_VectorKey* m_scale;
    u32 m_colorCount;
    Script_ColorKey* m_color;
    u32 m_uvCount;
    Script_UVKey* m_uv;
    u8 m_28[0x8];
};

struct Script_CodeArgs
{
    u8 m_aIsVar;
    u8 m_bIsVar;
    u16 m_2;
    u32 m_a;
    u32 m_b;
};

struct Script_CodeQuery
{
    u32 m_code;
    Script_CodeArgs* m_args;
};

struct Script_VarOp
{
    u8 m_0[0x8];
    void* m_8;
};

struct Script_VarOps
{
    u32 m_count;
    Script_VarOp* m_ops;
};

struct Script_VarPair
{
    u8 m_0[0x8];
};

struct Script_Variable
{
    const char* m_name;
    u8 m_kind;
    u8 m_hasMinVar;
    u8 m_hasMaxVar;
    u8 m_wrap;
    u32 m_default;
    void* m_payload;
    u32 m_min;
    u32 m_minVar;
    u32 m_max;
    u32 m_maxVar;
    u8 m_dynamic;
    u8 m_21[0x3];
};

struct Script_Variable_ARRAY
{
    u32 m_count;
    Script_Variable* m_variables;
};

struct Script_Interface_Test
{
    u8 m_aKind;
    u8 m_op;
    u8 m_bKind;
    u8 m_3;
    s32 m_a;
    Script_CodeQuery* m_aQuery;
    s32 m_b;
    Script_CodeQuery* m_bQuery;
};
struct Script_Interface_VarTrigger
{
    u8 m_0;
    u8 m_mode;
    u8 m_2[6];
    u32 m_var;
};

struct Script_ValuePair
{
    Script_Value* m_a;
    Script_Value* m_b;
};

struct Script_Interface_Condition
{
    u32 m_type;
    Script_Interface_Test* m_arg;
};

struct Script_Ele_Op
{
    void* m_0;
    u16 m_type;
    u16 m_6;
    void* m_arg;
};

struct Script_Ele_Actions_ARRAY
{
    u32 m_count;
    Script_Ele_Op* m_ops;
    u8 m_8[0x8];
};

struct Script_Interface_Action
{
    u8 m_type;
    u8 m_flags[0x3];
    void* m_arg;
    void* m_8;
    u8 m_c[0xC];
    Script_Sound_Sequence* m_sound;
    u8 m_1c[0x8];
};

struct Script_Ele_InterfaceData
{
    u32 m_stringCount;
    Script_Local_String** m_strings;
    u32 m_opCount;
    void* m_ops;
    u32 m_10;
};

struct Script_Interface_Triggers
{
    u32 m_type;
    void* m_trigger;
    u32 m_8;
    u32 m_conditionCount;
    Script_Interface_Condition* m_conditions;
    u32 m_actionCount;
    Script_Interface_Action* m_actions;
};

struct Script_Name
{
    const char* m_name;
    u32 m_id;
};

struct Script_Ele_Align
{
    u8 m_xy[0x8];
};

struct Script_Ele_StateKey
{
    u8 m_0[0x8];
    void* m_8;
    u32 m_c;
};

struct Script_Ele_ActionKey
{
    u32 m_0;
    u8 m_value;
    u8 m_loop;
    u16 m_6;
    f32 m_duration;
    u32 m_opCount;
    Script_Ele_Op* m_ops;
};

struct Script_Ele_EventTracks
{
    u32 m_actionCount;
    Script_Ele_ActionKey* m_actions;
    u32 m_positionCount;
    Script_VectorKey* m_position;
    u32 m_rotationCount;
    Script_VectorKey* m_rotation;
    u32 m_scaleCount;
    Script_VectorKey* m_scale;
    u32 m_colorCount;
    Script_ColorKey* m_color;
    u32 m_uvCount;
    Script_UVKey* m_uv;
    void* m_30;
    u8 m_34[0xC];
};

struct Script_Ele_Event
{
    u32 m_0;
    Script_Ele_EventTracks* m_tracks;
    u32 m_8;
};

struct Script_Interface_ButtonCondition_ValueCompare
{
    u32 m_code;
    Script_CodeArgs* m_args;
    u8 m_8[0x8];
};

struct Script_Interface_ButtonCondition_Input
{
    u8 m_0[0x10];
};

struct Script_Interface_ButtonCondition_Item
{
    void* m_type;
    void* m_arg;
    u32 m_8;
};

struct Script_Interface_ButtonCondition
{
    u32 m_mode;
    u32 m_count;
    Script_Interface_ButtonCondition_Item* m_items;
};

struct Script_Elements
{
    const char* m_name;
    u32 m_4;
    Script_Interface_ButtonCondition* m_condition;
    u32 m_type;
    u16 m_10;
    u8 m_12;
    u8 m_kind;
    void* m_14;
    void* m_data;
    u8 m_selectable;
    u8 m_anchor;
    s16 m_parent;
    Script_Ele_Button_Info* m_buttonInfo;
    f32 m_alignX;
    f32 m_alignY;
    Script_Ele_Align* m_align;
    void* m_30;
    Script_Ele_Tracks* m_tracks;
    u8 m_38[0xC];
    u32 m_eventCount;
    Script_Ele_Event* m_events;
    u8 m_first[0x18];
};

struct Script_Ele_Interface
{
    Script_Interface* m_interface;
    u32 m_4;
    u32 m_count;
    void* m_items;
};

struct Script_F32Key_ARRAY
{
    u32 m_count;
    Script_F32Key* m_keys;
};

struct Script_Interface
{
    u8 m_notify;
    u8 m_mode;
    u16 m_kind;
    Script_Variable_ARRAY* m_variables;
    u32 m_triggerCount;
    Script_Interface_Triggers* m_triggers;
    u32 m_priority;
    u8 m_14[0x8];
    Script_Sound_Sequence* m_sound;
    u32 m_20;
    Script_Sound_Sequence* m_24;
    Script_Sound_Sequence* m_28;
    u32 m_fadeCount;
    Script_F32Key* m_fade;
    Script_Sound_Sequence* m_34;
    Script_Name* m_name;
    u32 m_fadeVolume;
    u32 m_40;
    u32 m_elementCount;
    Script_Elements* m_elements;
};

struct Script_SoundParams
{
    f32 m_0;
    f32 m_4;
    u8 m_8;
    u8 m_9;
    u16 m_a;
};

struct Script_Sound
{
    u32 m_id;
    u8 m_kind;
    u8 m_group;
    u8 m_flag;
    u8 m_7;
    Script_SoundParams* m_params;
    u32 m_c;
    f32 m_volume;
    f32 m_pitchLo;
    f32 m_pitchHi;
};

struct Script_SoundKey
{
    u32 m_count;
    Script_Sound** m_sounds;
    u8 m_keep;
    u8 m_loop;
    u16 m_a;
    f32 m_duration;
};

struct Script_Sound_Sequence
{
    u32 m_0;
    u32 m_4;
    u32 m_flags;
    u32 m_keyCount;
    Script_SoundKey* m_keys;
    u8 m_14[0xC];
};

struct Script_Ele_Sprite
{
    u32 m_0;
    void* m_texture;
    ShaderAnim* m_anim;
    u32 m_c;
};

struct Script_Local_String
{
    const char* m_text;
    u8 m_4[0xC];
};

struct Script_Font
{
    u32 m_texture;
    u8 m_4[0x14];
    u32 m_pageCount;
    void* m_pages;
    u32 m_glyphCount;
    void* m_glyphs;
    u8 m_28[0x8];
};

struct Script_Ele_FontStyle
{
    u8 m_0[0xC];
    Script_Font* m_font;
    u8 m_10[0xC];
    Script_Font* m_font2;
    void* m_20;
    u8 m_24[0xC];
};

struct Script_Ele_FontSet
{
    u32 m_0;
    Script_Ele_FontStyle* m_style;
    u8 m_8[0x8];
};

struct Script_Ele_ModelClip
{
    Script_Motion* m_clip;
    Script_Sound_Sequence* m_sound;
};
struct Script_Ele_Model
{
    u32 m_count;
    Script_Ele_ModelClip* m_clips;
    u8 m_mode;
    u8 m_var;
    u8 m_a[2];
    u32 m_actionCount;
    Script_Ele_Op* m_actions;
    u8 m_14[8];
};
struct Script_Ele_Particle
{
    u16 m_texture;
    u8 m_2[6];
    s32 m_lifeMin;
    s32 m_lifeRange;
    u32 m_10[2];
    f32 m_speedMin;
    f32 m_speedRange;
    f32 m_spinMin;
    f32 m_spinRange;
    u32 m_28;
    u32 m_colorCount;
    Script_ColorKey* m_colors;
    u32 m_sizeCount;
    Script_VectorKey* m_sizes;
    u32 m_3c;
};
struct Script_Ele_EmitterDef
{
    f32 m_rate;
    u32 m_4;
    s32 m_spread;
    u32 m_count;
    Script_Ele_Particle* m_particles;
};
struct Script_Ele_Emitter
{
    Script_Ele_EmitterDef* m_def;
    u32 m_4[3];
};

struct Script_Ele_TextEntry
{
    Script_Local_String* m_string;
    u32 m_4;
};
struct Script_Ele_TextList
{
    u32 m_count;
    Script_Ele_TextEntry* m_entries;
    u32 m_8;
};

struct Script_Ele_Text
{
    u8 m_source;
    u8 m_1;
    u8 m_indirect;
    u8 m_3;
    Script_Local_String* m_string;
    Script_Ele_TextList* m_list;
    void* m_font;
    u8 m_10[0x10];
};

struct Script_Ele_Sound
{
    Script_Sound_Sequence* m_sequence;
    u8 m_4[0xC];
};

struct Script_Ele_Pair
{
    u32 m_0;
    void* m_4;
    u32 m_8;
    void* m_c;
};

struct Script_Ele_Panel
{
    u8 m_0[0x114];
    void* m_114;
    u8 m_118[0x8];
};

struct Script_Ele_Plain
{
    u8 m_0[0x10];
};

struct Script_Interface_Triggers_ARRAY
{
    u32 m_count;
    Script_Interface_Triggers* m_triggers;
};

struct Script_Ele_Button_Info
{
    u32 m_neighbours;
    u32 m_4;
    u32 m_keyCount;
    void* m_keys;
    u32 m_enterCount;
    Script_Ele_Op* m_enter;
    u32 m_pressCount;
    Script_Ele_Op* m_press;
    u32 m_triggerCount;
    Script_Interface_Triggers* m_triggers;
    u8 m_28[0x8];
};

struct Script_Value
{
    u8 m_isVar;
    u8 m_1[0x3];
    u32 m_value;
};

struct Script_Ele_SoundOp
{
    Script_CodeQuery* m_query;
    Script_Value* m_value;
    u8 m_8[0x8];
};

struct Script_PMR_Kart_HudSet
{
    Script_Interface* m_small0;
    Script_Interface* m_small1;
    Script_Interface* m_small2;
    Script_Interface* m_large0;
    Script_Interface* m_large1;
    Script_Interface* m_large2;
};

struct Script_SlaveTrack { u32 m_count; Script_Slave* m_slaves; u32 m_8; };

struct Script_PMR_Kart_DriftTier
{
    u32 m_start;
    u32 m_window;
    void* m_boost;
    Script_Slave_ARRAY* m_slavesA;
    Script_Slave_ARRAY* m_slavesB;
};

struct Script_PMR_Kart_Drift
{
    f32 m_0;
    u16 m_trail;
    u8 m_6[2];
    void* m_skid;
    u32 m_tierCount;
    Script_PMR_Kart_DriftTier* m_tiers;
    Script_EventSequence* m_14;
    u32 m_hitTime;
    Script_EventSequence* m_hitFx[3];
    u32 m_28[2];
};

struct Script_PMR_Kart_TimedSlaves
{
    u32 m_time;
    u32 m_count;
    Script_Slave* m_slaves;
    u32 m_flags;
};

struct Script_PMR_Kart_ParamsFx
{
    u32 m_0[2];
    f32 m_8;
    u32 m_c;
    Script_EventSequence* m_fx;
    u32 m_14[3];
};

struct Script_PMR_Kart_Params
{
    f32 m_0[14];
    void* m_hopBoost;
    u32 m_hopTime;
    void* m_aiBoost;
    Script_EventSequence* m_44;
    f32 m_slideRate;
    f32 m_4c;
    Script_PMR_Kart_ParamsFx* m_50;
    Script_PMR_Kart_TimedSlaves* m_54;
    Script_PMR_Kart_TimedSlaves* m_58;
    void* m_limits;
};

struct Script_PMR_Kart_CameraEntry
{
    u8 m_kind;
    u8 m_1[3];
    void* m_view;
};
struct Script_PMR_Kart_CameraSet { u32 m_count; Script_PMR_Kart_CameraEntry* m_entries; };

struct Script_PMR_Kart_Handling
{
    Script_PMR_Kart_Drift* m_drift;
    Script_PMR_Kart_Params* m_params;
    Script_Sound* m_engineSound;
    Script_Sound* m_driftSound;
    Script_PMR_Kart_CameraSet m_cameras[4];
};

struct Script_PMR_Kart_Chassis
{
    u8 m_0[0xC];
    u8 m_eye;
    u8 m_d[3];
    void* m_10;
    f32 m_14[6];
    Script_SurfaceScript* m_surface;
    f32 m_30[8];
};

struct Script_PMR_Kart_Engine
{
    struct Script_Physical_Properties* m_chassis;
    void* m_4;
    void* m_wheels;
    f32 m_c[13];
};
struct Script_PMR_Kart_EngineRef { u32 m_0; Script_PMR_Kart_Engine* m_engine; };

struct Script_PMR_Kart_Gears
{
    f32 m_0[4];
    void* m_boost;
    u32 m_gearCount;
    void* m_gears;
    u8 m_hasCollision;
    u8 m_1d[3];
    Script_CollisionProperties* m_collision;
    u32 m_24[3];
};

struct Script_PMR_Kart_Voices
{
    Script_Sound* m_0;
    f32 m_4;
    Script_Sound* m_8;
    f32 m_c[3];
};

struct Script_PMR_Kart_Offsets
{
    struct List { u32 m_count; void* m_data; } m_lists[8];
};

struct Script_PMR_Kart_MotionSet
{
    u32 m_count;
    Script_Motion** m_motions;
    u32 m_8;
    u32 m_c;
};
struct Script_PMR_Kart_MotionEntry
{
    u32 m_state;
    Script_PMR_Kart_MotionSet* m_set;
};
struct Script_PMR_Kart_Model
{
    Gfx::AnimModelMaster* m_skeleton;
    Script_Motion* m_bones;
    Gfx::AnimationData* m_8;
    Gfx::AnimationData* m_c;
    Gfx::AnimationData* m_10;
    u32 m_14;
    Gfx::AnimationData* m_18;
    f32 m_1c[5];
    u32 m_motionCount;
    Script_PMR_Kart_MotionEntry* m_motions;
    u32 m_slotCount;
    void* m_slots;
    u32 m_40;
    void* m_44;
    u32 m_48;
    void* m_4c;
    u32 m_50;
    void* m_54;
    f32 m_58[10];
};

struct Script_PMR_Kart
{
    u32 m_refs;
    u8 m_4[0xAC];
    Gfx::AnimModelMaster* m_b0;
    Script_PMR_Kart_Handling* m_b4;
    Script_PMR_Kart_EngineRef* m_b8;
    Script_PMR_Kart_Model* m_bc;
    Script_PMR_Kart_Gears* m_c0;
    Script_PMR_Kart_Voices* m_c4;
    Script_PMR_Kart_HudSet* m_hud;
    u32 m_cc;
    Script_PMR_Kart_Offsets* m_d0;
    u32 m_slaveCount;
    Script_Slave_ARRAY* m_slaves;
    u32 m_modeSlaveCount;
    Script_Slave_ARRAY* m_modeSlaves;
    u32 m_e4;
    Script_EventSequence** m_e8;
    u32 m_ec;
};

#if !defined(_MSC_VER)
static_assert(__builtin_offsetof(Script_PMR_Kart, m_b4) == PMR_KSCRIPT(0xB4) && __builtin_offsetof(Script_PMR_Kart, m_bc) == PMR_KSCRIPT(0xBC)
              && __builtin_offsetof(Script_PMR_Kart, m_cc) == PMR_KSCRIPT(0xCC) && __builtin_offsetof(Script_PMR_Kart, m_slaves) == PMR_KSCRIPT(0xD8)
              && __builtin_offsetof(Script_PMR_Kart, m_e4) == PMR_KSCRIPT(0xE4) && __builtin_offsetof(Script_PMR_Kart, m_ec) == PMR_KSCRIPT(0xEC),
              "Script_PMR_Kart: pmr/ViewSize.h PMR_KSCRIPT");
#endif

struct ThingScriptRef
{
    Script_PMR_Kart* m_script;
    u8 m_type;
    u8 m_5[0xB];
};

struct DataPackScript_Kart
{
    ThingScriptRef* m_value;
    u32 m_key;
};

struct DataPackScriptTable_Kart
{
    u32 m_count;
    DataPackScript_Kart* m_entries;
};

struct DataPackScript_Interface
{
    Script_Interface* m_value;
    u32 m_key;
};

struct DataPackScriptTable_Interface
{
    u32 m_count;
    DataPackScript_Interface* m_entries;
};

struct Script_Radar_Blip_Font;
// A pack and a script id in it (S41C280_Track: the interface the step plays).
struct Script_MCP_Track
{
    const char* m_name;
    s32 m_id;
};
struct Script_MCP_Step
{
    u8 m_kind;
    u8 m_1[3];
    void* m_4;
    u8* m_8;
    Script_MCP_Track* m_track;
};
struct Script_MCP_TrackList
{
    u32 m_count;
    Script_MCP_Track* m_tracks;
};
struct Script_MCP_TrackSet
{
    u32 m_count;
    Script_MCP_TrackList* m_lists;
    u32 m_8;
};
struct Script_MCP_ProgEntry
{
    u32 m_listCount;
    Script_MCP_TrackList* m_lists;
    Script_MCP_Track* m_track;
    const char* m_pack;
    u32 m_setCount;
    Script_MCP_TrackSet* m_sets;
    u32 m_set2Count;
    Script_MCP_TrackSet* m_sets2;
};
struct Script_MCP_ProgScript
{
    u32 m_count;
    Script_MCP_ProgEntry* m_entries;
    u32 m_8;
};
struct Script_MCP_ProgScriptEntry
{
    Script_MCP_ProgScript* m_script;
    u32 m_4;
};
struct Script_MCP_ProgScriptHeader
{
    u32 m_0;
    s32 m_4;
    Script_MCP_ProgScript* m_script;
    u32 m_c;
};
struct Script_MCP_Table0Entry
{
    u32 m_0;
    void* m_records;
    u32 m_count;
    u32 m_c;
};
struct Script_MCP_Table0
{
    u32 m_count;
    Script_MCP_Table0Entry** m_entries;
};
struct Script_MCP
{
    Script_MCP_Table0* m_0;
    u32 m_stepCount;
    Script_MCP_Step* m_steps;
    const char* m_interfacePack;
    s32 m_10;
    const char* m_loadingPack;
    s32 m_18;
    u32 m_numScripts;
    Script_MCP_ProgScriptEntry* m_scripts;
    const char* m_kartPack;
    const char* m_itemPack;
    u32 m_2c;
    Script_MCP_ProgScriptHeader* m_progScript;
    u16 m_envMap0;
    u16 m_36;
    u16 m_envMap1;
    u16 m_3a;
    Script_Radar_Blip_Font* m_font;
    u32 m_numLevels;
    u8* m_clockbusterReqs;
    const char* m_48;
    u32 m_4c;
};
struct DataPackScript_MCP
{
    Script_MCP* m_value;
    u32 m_key;
};
struct DataPackScriptTable_MCP
{
    u32 m_count;
    DataPackScript_MCP* m_entries;
};

#if !defined(_MSC_VER) || defined(__clang__)
PMR_SIZE(Script_F32Key, 0xC);
PMR_SIZE(Script_PointKey, 0x10);
PMR_SIZE(Script_VectorKey, 0x20);
PMR_SIZE(Script_ColorKey, 0xC);
PMR_SIZE(Script_UVKey, 0x28);
PMR_SIZE(Script_ActiveKey, 0x14);
PMR_SIZE(Script_Ele_Tracks, 0x30);
PMR_SIZE(Script_CodeArgs, 0xC);
PMR_SIZE(Script_CodeQuery, 0x8);
PMR_SIZE(Script_VarOp, 0xC);
PMR_SIZE(Script_VarOps, 0x8);
PMR_SIZE(Script_VarPair, 0x8);
PMR_SIZE(Script_Variable, 0x24);
PMR_SIZE(Script_Variable_ARRAY, 0x8);
PMR_SIZE(Script_Interface_Condition, 0x8);
PMR_SIZE(Script_Ele_Op, 0xC);
PMR_SIZE(Script_Ele_Actions_ARRAY, 0x10);
PMR_SIZE(Script_Interface_Action, 0x24);
PMR_SIZE(Script_Ele_InterfaceData, 0x14);
PMR_SIZE(Script_Interface_Triggers, 0x1C);
PMR_SIZE(Script_Name, 0x8);
PMR_SIZE(Script_Ele_Align, 0x8);
PMR_SIZE(Script_Ele_StateKey, 0x10);
PMR_SIZE(Script_Ele_ActionKey, 0x14);
PMR_SIZE(Script_Ele_EventTracks, 0x40);
PMR_SIZE(Script_Ele_Event, 0xC);
PMR_SIZE(Script_Interface_ButtonCondition_ValueCompare, 0x10);
PMR_SIZE(Script_Interface_ButtonCondition_Input, 0x10);
PMR_SIZE(Script_Interface_ButtonCondition_Item, 0xC);
PMR_SIZE(Script_Interface_ButtonCondition, 0xC);
PMR_SIZE(Script_Elements, 0x64);
PMR_SIZE(Script_Ele_Interface, 0x10);
PMR_SIZE(Script_F32Key_ARRAY, 0x8);
PMR_SIZE(Script_Interface, 0x4C);
PMR_SIZE(Script_SoundParams, 0xC);
PMR_SIZE(Script_Sound, 0x1C);
PMR_SIZE(Script_SoundKey, 0x10);
PMR_SIZE(Script_Sound_Sequence, 0x20);
PMR_SIZE(Script_Ele_Sprite, 0x10);
PMR_SIZE(Script_Local_String, 0x10);
PMR_SIZE(Script_Font, 0x30);
PMR_SIZE(Script_Ele_FontStyle, 0x30);
PMR_SIZE(Script_Ele_FontSet, 0x10);
PMR_SIZE(Script_Ele_Text, 0x20);
PMR_SIZE(Script_Ele_Sound, 0x10);
PMR_SIZE(Script_Ele_Pair, 0x10);
PMR_SIZE(Script_Ele_Panel, 0x120);
PMR_SIZE(Script_Ele_Plain, 0x10);
PMR_SIZE(Script_Interface_Triggers_ARRAY, 0x8);
PMR_SIZE(Script_Ele_Button_Info, 0x30);
PMR_SIZE(Script_Value, 0x8);
PMR_SIZE(Script_Ele_SoundOp, 0x10);
PMR_SIZE(Script_SlaveTrack, 0xC);
PMR_SIZE(Script_PMR_Kart_MotionSet, 0x10);
PMR_SIZE(Script_PMR_Kart_MotionEntry, 8);
PMR_SIZE(Script_PMR_Kart_Model, 0x80);
PMR_SIZE(Script_Ele_TextEntry, 0x8);
PMR_SIZE(Script_Ele_ModelClip, 0x8);
PMR_SIZE(Script_Ele_Model, 0x1C);
PMR_SIZE(Script_Ele_Particle, 0x40);
PMR_SIZE(Script_Ele_EmitterDef, 0x14);
PMR_SIZE(Script_Ele_Emitter, 0x10);
PMR_SIZE(Script_Ele_TextList, 0xC);
PMR_SIZE(Script_PMR_Kart_DriftTier, 0x14);
PMR_SIZE(Script_PMR_Kart_Drift, 0x30);
PMR_SIZE(Script_PMR_Kart_TimedSlaves, 0x10);
PMR_SIZE(Script_PMR_Kart_ParamsFx, 0x20);
PMR_SIZE(Script_PMR_Kart_Params, 0x60);
PMR_SIZE(Script_PMR_Kart_CameraEntry, 0x8);
PMR_SIZE(Script_PMR_Kart_CameraSet, 0x8);
PMR_SIZE(Script_PMR_Kart_Handling, 0x30);
PMR_SIZE(Script_PMR_Kart_Chassis, 0x50);
PMR_SIZE(Script_PMR_Kart_Engine, 0x40);
PMR_SIZE(Script_PMR_Kart_EngineRef, 0x8);
PMR_SIZE(Script_PMR_Kart_Gears, 0x30);
PMR_SIZE(Script_PMR_Kart_Voices, 0x18);
PMR_SIZE(Script_PMR_Kart_Offsets, 0x40);
PMR_SIZE(Script_PMR_Kart_HudSet, 0x18);
PMR_SIZE(Script_PMR_Kart, 0xF0);
PMR_SIZE(ThingScriptRef, 0x10);
PMR_SIZE(DataPackScript_Kart, 0x8);
PMR_SIZE(DataPackScriptTable_Kart, 0x8);
PMR_SIZE(DataPackScript_Interface, 0x8);
PMR_SIZE(DataPackScriptTable_Interface, 0x8);
PMR_SIZE(Script_Interface_Test, 0x14);
PMR_SIZE(Script_Interface_VarTrigger, 0xC);
PMR_SIZE(Script_ValuePair, 0x8);
PMR_SIZE(Script_MCP_Track, 0x8);
PMR_SIZE(Script_MCP_Step, 0x10);
PMR_SIZE(Script_MCP_TrackList, 0x8);
PMR_SIZE(Script_MCP_TrackSet, 0xC);
PMR_SIZE(Script_MCP_ProgEntry, 0x20);
PMR_SIZE(Script_MCP_ProgScript, 0xC);
PMR_SIZE(Script_MCP_ProgScriptEntry, 0x8);
PMR_SIZE(Script_MCP_ProgScriptHeader, 0x10);
PMR_SIZE(Script_MCP_Table0Entry, 0x10);
PMR_SIZE(Script_MCP_Table0, 0x8);
PMR_SIZE(Script_MCP, 0x50);
PMR_SIZE(DataPackScript_MCP, 0x8);
PMR_SIZE(DataPackScriptTable_MCP, 0x8);
#endif

#endif
