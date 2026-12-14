#ifndef PMR_PACKRECORDS_THING_H
#define PMR_PACKRECORDS_THING_H

#include "pmr/types.h"

struct Script_Slave;
struct Script_EventSequence;
struct Script_Critter;
struct Script_Projectile;
struct Script_Interface;
struct Script_Sound_Sequence;
struct Script_VectorKey;
struct Script_Sound;
struct Script_CollisionProperties;
struct Script_SurfaceScript;
struct Script_F32Key_ARRAY;
struct Script_ColorKey;
namespace Gfx { struct AnimationData; }
namespace sbi { namespace Shape { struct Header; } }
namespace Gfx {
struct AnimModelMaster
{
    u32 m_boneCount;
    void* m_name;
    u32 m_8;
    u32 m_c;
    void* m_nodes;
};
}

struct Script_Slave_ARRAY
{
    u32 m_count;
    Script_Slave* m_data;
    u32 m_8;
};

#if defined(_MSC_VER) && !defined(__clang__)
#define PMR_REC_ALIGN16
#else
#define PMR_REC_ALIGN16 alignas(16)
#endif

struct Script_Slave
{
    u8 m_type;
    u8 m_1;
    u8 m_2;
    u8 m_3;
    void* m_pData;
    void* m_extra;
    u32 m_c;
    PMR_REC_ALIGN16 f32 m_offset[4];
    f32 m_20[4];
    u32 m_30[4];
};

struct Script_Motion_Thing
{
    u8 m_mode;
    u8 m_1[3];
    s32 m_time;
};

// A model attached to a bone (8).
struct Script_MotionModel
{
    sbi::Shape::Header* m_model;
    u32 m_bone;
};
struct Script_MotionModelSet
{
    Gfx::AnimModelMaster* m_master;
    u32 m_modelCount;
    sbi::Shape::Header** m_models;
    u32 m_attachCount;
    Script_MotionModel* m_attach;
};

struct Script_Motion
{
    u32 m_0;
    char* m_name;
    Script_MotionModelSet* m_8;
    Gfx::AnimationData* m_anim;
    Gfx::AnimModelMaster* m_master;
    u32 m_modelCount;
    sbi::Shape::Header** m_models;
    u32 m_attachCount;
    Script_MotionModel* m_attach;
    f32 m_blendScale;
    Script_Slave_ARRAY m_slaves;
    void* m_34;
    f32* m_38;
    f32* m_3c;
    void* m_40;
    u32 m_44[3];
};

struct Script_ProjectileHit
{
    u32* m_surface;
    u8 m_dir;
    u8 m_5[3];
    Script_EventSequence* m_thing;
    s32 m_damage;
    s32 m_damageRange;
};
struct Script_ProjectileHole
{
    u16 m_texture;
    u8 m_2[2];
    u8 m_flip;
    u8 m_mode;
    u8 m_6[2];
    f32 m_size, m_sizeRange;
    s32 m_life, m_lifeRange;
    u32* m_color;
};
struct Script_ProjectileShot
{
    f32 m_range;
    u32 m_4;
    void* m_trail;
};
struct Script_Projectile
{
    u8 m_flag27;
    u8 m_kind;
    u8 m_state;
    u8 m_rotMode;
    s32 m_life, m_lifeRange;
    s32 m_damage, m_damageRange;
    f32 m_thrust;
    f32 m_maxSpeed;
    f32 m_bounce;
    Script_EventSequence* m_bounceThing;
    void* m_targetInfo;
    f32 m_mass;
    u32 m_2c;
    Script_CollisionProperties* m_collision;
    f32 m_impulse;
    Script_EventSequence* m_hitThing;
    u32 m_hitCount;
    Script_ProjectileHit* m_hits;
    Script_EventSequence* m_endThing;
    u8 m_trailMode;
    u8 m_bulletHoles;
    u8 m_aim;
    u8 m_4b;
    Script_EventSequence* m_trailThing;
    void* m_trail;
    Script_ProjectileHole* m_hole;
    Script_ProjectileShot* m_shot;
    u32 m_5c;
    u32 m_slaveCount;
    Script_Slave* m_slaves;
    f32 m_proximityRadius;
    s32 m_proximityPeriod;
};

struct Script_FFEffect { u8 m_type; u8 m_1[3]; u8* m_data; u16 m_duration; u8 m_a[2]; };
struct Script_Blast_FFEffect { Script_FFEffect* m_input; u8 m_a; u8 m_b; u8 m_6[2]; f32 m_time; };
struct Script_Blast_FFEffect_ARRAY { u32 m_count; Script_Blast_FFEffect* m_keys; };

struct Script_BlastTargets
{
    u32 m_local;
    u32 m_4;
    u8 m_8;
    u8 m_lineOfSight;
    u8 m_a, m_b;
    void* m_c;
    u32 m_count;
    u32* m_types;
    u32 m_18;
    Script_Slave_ARRAY m_slaves;
};
struct Script_BlastLight
{
    u32 m_count;
    Script_ColorKey* m_keys;
    u8 m_index;
    u8 m_9[3];
};
struct Script_Blast
{
    u8 m_0[4];
    Script_BlastTargets* m_targets;
    u32 m_8;
    Script_BlastLight* m_light;
    s32 m_duration;
    Script_F32Key_ARRAY* m_amp;
    u32 m_18;
    Script_Blast_FFEffect_ARRAY* m_ff;
    u32 m_20;
    void* m_range;
    u8 m_mode;
    u8 m_29[3];
    u32 m_2c;
};

struct Script_Event
{
    u32 m_kind;
    void* m_def;
    void* m_arg;
    u32 m_value;
};

struct Script_EventSequence
{
    u32 m_count;
    Script_Event* m_events;
};

struct Script_Cmd_Advanced
{
    u32 m_count[2];
    f32 m_speed[2];
    f32 m_spin[2];
    f32 m_inherit[2];
    f32 m_life[2];
    u8 m_shape;
    u8 m_29;
    u8 m_velKind;
    u8 m_2b;
    f32 m_jitter;
    f32* m_rot;
    void* m_vel;
};

// Velocity kind 2 (DirVelocity): m_data is the model's parameters (axis scale, half space or cone).
struct Script_DirVelocity
{
    f32 m_speed[2];
    u8 m_model;
    u8 m_9[3];
    void* m_data;
};

struct Script_PlaceDesc
{
    u8 m_identity;
    u8 m_random;
    u8 m_2[2];
    f32* m_range;
};

struct Script_EventVarOp
{
    u8 m_by;
    u8 m_op;
    u8 m_2[2];
    f32 m_id;
    const char* m_name;
    s32 m_index;
    f32 m_value;
};

struct Script_EventHudOp
{
    u8 m_perOwner;
    u8 m_hide;
    u8 m_flag;
    u8 m_3;
    Script_Interface* m_interfaces[3];
    void* m_10;
};

// Event kind 9 (SoundDef).
struct Script_EventSound
{
    u32 m_id;
    u8 m_stream;
    u8 m_5[3];
    f32* m_8;
    u32 m_c;
    f32 m_vol;
    f32 m_pitch[2];
};

struct Script_Piece
{
    sbi::Shape::Header* m_model;
    f32 m_spin[2];
    f32 m_c;
    PMR_REC_ALIGN16 f32 m_offset[4];
    Script_Slave_ARRAY m_slaves;
    u32 m_2c;
};
struct Script_Pieces
{
    u32 m_count;
    Script_Piece* m_pieces;
    u8 m_percent;
    u8 m_centre;
    u8 m_scaled;
    u8 m_done;
    f32 m_jitter;
    f32 m_scale;
    s32 m_time[2];
};

struct Script_KartItem
{
    Script_Slave_ARRAY m_slaves;
    u32 m_c;
    u32 m_10;
    s16 m_14;
    u16 m_16;
    u8 m_id;
    u8 m_19[3];
};

// One choice of an odds list (IbChoice).
struct Script_ItemOddsChoice
{
    Script_KartItem* m_item;
    Script_KartItem* m_alt;
    u8 m_weight;
    u8 m_multi;
    u8 m_a[2];
};

// One race-position row (IbRow): the human, AI and special lists.
struct Script_ItemOddsRow
{
    u32 m_humanCount;
    Script_ItemOddsChoice* m_human;
    u32 m_aiCount;
    Script_ItemOddsChoice* m_ai;
    u32 m_specialCount;
    Script_ItemOddsChoice* m_special;
    f32 m_18;
};

struct Script_ItemOdds
{
    u32 m_count;
    Script_ItemOddsRow* m_rows;
    Script_EventSequence* m_fx;
    Script_EventSequence* m_fxFull;
};

struct Script_ItemCounter
{
    u32 m_kind;
    u32 m_add;
};

struct Script_ItemHealth
{
    u8 m_type;
    u8 m_1[3];
    s32 m_value;
};

struct Script_ItemStatus
{
    u32 m_time;
    Script_Slave_ARRAY m_slaves;
};

struct Script_ItemStatusRef
{
    Script_ItemStatus* m_status;
};

// The sprite an item is drawn as (Script_Item::m_spriteDef when m_sprite is 1; Thing_Item::Draw_Internal's 3D sprite).
struct Script_ItemSprite
{
    u16 m_texture;
    u16 m_2;
    u8 m_4;
    u8 m_5[3];
    u32 m_8;
    f32 m_height;
    u32* m_color;
};

struct Script_Item
{
    u32 m_lifetime;
    u32 m_4;
    u8 m_sprite;
    u8 m_anyone;
    u8 m_delay;
    u8 m_kind;
    Script_ItemSprite* m_spriteDef;
    void* m_10;
    f32 m_radius;
    f32 m_magnet;
    f32 m_magnetAccel;
    void* m_kindData;
    f32 m_height;
    f32 m_spin[2];
    Script_EventSequence* m_collect;
    f32 m_fxHeight;
    u8 m_38[4];
    void* m_sound;
    Script_Item* m_next;
    Script_EventSequence* m_spawn;
    Script_EventSequence* m_expire;
    f32 m_viewDistance;
    void* m_health;
    u8 m_hasCollision;
    u8 m_55[3];
    Script_CollisionProperties* m_collision;
    u32 m_5c;
    Script_Slave_ARRAY m_slaves;
    u32 m_6c;
};

struct Script_Attach
{
    u8 m_type;
    u8 m_kind;
    u8 m_animated;
    u8 m_blendMode;
    s32 m_lifetime;
    void* m_range;
    u32 m_frameCount;
    void* m_frames;
    s32 m_frameTime;
    u8 m_occlude;
    u8 m_cone;
    u8 m_1a[2];
    void* m_coneDef;
    u32 m_scaleCCount;
    Script_VectorKey* m_scaleCKeys;
    u32 m_scaleBCount;
    Script_VectorKey* m_scaleBKeys;
    u32 m_colorCount;
    Script_ColorKey* m_colorKeys;
    void* m_spin;
};

struct Script_Emitter
{
    u32 m_count;
    Script_EventSequence** m_things;
    u8 m_mode;
    u8 m_hasSpawnLimit;
    u8 m_alwaysInRange;
    u8 m_b;
    u32 m_spawnLimit;
    s32 m_delayBase;
    s32 m_delayRange;
    f32 m_speedScale;
    Script_Sound_Sequence* m_sound;
    f32 m_range;
};

struct Script_ParticlePointSet
{
    u32 m_count;
    void* m_points;
};

struct Script_ParticleMeshInfo
{
    u32 m_meshCount;
    void** m_meshes;
    u8 m_mode;
    u8 m_9;
    u8 m_axis;
    u8 m_sizeMode;
    u32 m_c;
    f32 m_10[5];
    u32 m_keyCount24;
    void* m_keys24;
    u32 m_keyCount2c;
    void* m_keys2c;
    u8 m_shapeType;
    u8 m_35[3];
    void* m_shape;
    u32 m_setCount;
    Script_ParticlePointSet* m_sets;
};

struct Script_ParticleSpriteInfo
{
    u32 m_frameCount;
    void* m_frames;
    u8 m_mode;
    u8 m_9;
    u8 m_a;
    u8 m_shapeType;
    u32 m_c;
    f32 m_10[6];
    u32 m_keyCount28;
    void* m_keys28;
    u32 m_keyCount30;
    void* m_keys30;
    void* m_shape;
    u32 m_setCount;
    Script_ParticlePointSet* m_sets;
    u8 m_done;
    u8 m_45[3];
};

struct Script_ParticleLineInfo
{
    u32 m_keyCount0;
    void* m_keys0;
    f32 m_speedMin;
    f32 m_speedMax;
    u32 m_keyCount1;
    void* m_keys1;
    u8 m_18[4];
};

struct Script_Particle
{
    u8 m_kind;
    u8 m_1[3];
    void* m_info;
    s32 m_lifeMin;
    s32 m_lifeMax;
    f32 m_range;
    u32 m_colorCount;
    void* m_colors;
    u32 m_spawnCount;
    Script_EventSequence** m_spawns;
    u32 m_24[3];
};

struct Script_TargetType;
struct Script_CodeQuery;

struct Script_TargetThing
{
    u32 m_hash;
    void* m_filter;
    u32 m_condCount;
    void* m_conds;
};

struct Script_TargetType
{
    u32 m_type;
    void* m_ref;
};

struct Script_TargetSelection
{
    u32 m_count;
    Script_TargetType* m_types;
    f32 m_minRange;
    f32 m_maxRange;
    f32 m_angle;
    f32 m_angleRange;
    u8 m_18[0x0C];
};

struct Script_Cr_Action;
struct Script_Cr_Action_ARRAY
{
    u32 m_count;
    Script_Cr_Action* m_actions;
};

struct Script_Cr_Action
{
    u32 m_op;
    u8 m_arg;
    u8 m_5[3];
    void* m_data;
};

struct Script_Cr_TargetSlaves
{
    u8 m_fromSelf;
    u8 m_slot;
    u8 m_2[2];
    Script_Slave_ARRAY m_slaves;
};

struct Script_Cr_KartEffect
{
    u32 m_effect;
    void* m_data;
};

struct Script_Cr_KartEffect6
{
    u32 m_0;
    u32 m_4;
    Script_ItemStatus* m_status;
};

struct Script_Cr_Damage
{
    s32 m_damage;
    u32 m_react;
    Script_Cr_KartEffect* m_status;
};

struct Script_Cr_LerpVector
{
    f32 m_v[4];
};
struct Script_Cr_Lerp
{
    void* m_target;
    u32 m_time;
    u8 m_mode;
    u8 m_9[3];
};

struct Script_Cr_CodeMath
{
    Script_CodeQuery* m_var;
    u8 m_op;
    u8 m_5[3];
    f32 m_lo, m_hi;
};

struct Script_Cr_Forward
{
    Script_Cr_Action_ARRAY m_list;
    u32 m_8;
};

struct Script_Cr_Condition
{
    u8 m_tag;
    u8 m_arg;
    u8 m_2[2];
    void* m_data;
};

// Condition 0: a target found by a selection ({flags, selection}).
struct Script_Cr_TargetCondition
{
    u32 m_flags;
    Script_TargetSelection* m_target;
};

struct Script_Cr_CodeCompare
{
    Script_CodeQuery* m_var;
    u8 m_op;
    u8 m_5[3];
    f32 m_value;
};

struct Script_Cr_Step
{
    void* m_name;
    u32 m_motionCount;
    Script_Motion** m_motions;
    u8 m_pick;
    u8 m_d;
    u8 m_flags;
    u8 m_moveStyle;
    void* m_delay;
    u32 m_variable;
    f32 m_speed[2];
    void* m_rate;
    void* m_24;
    u8 m_28[2];
    u8 m_mode;
    u8 m_2b;
    f32 m_accelScale;
    f32 m_speedScale;
    void* m_wander;
    f32 m_turnAccelScale;
    u8 m_3c;
    u8 m_end;
    u8 m_3e[2];
    f32 m_turnScale;
    Script_Cr_Action_ARRAY m_actions;
    void* m_endRange;
};

struct Script_Cr_State
{
    u32 m_count;
    Script_Cr_Condition* m_conds;
    void* m_name;
    u32 m_c[2];
    Script_Sound_Sequence* m_sound;
    u32 m_18;
    u32 m_count20;
    Script_Cr_Step* m_steps;
};

struct Script_Cr_WallHit
{
    u32 m_0;
    Script_Cr_Action_ARRAY m_actions;
};

struct Script_CritterVariable
{
    u8 m_kind;
    u8 m_wrap;
    u8 m_2[2];
    void* m_ref;
    f32 m_base;
    f32 m_range;
    f32 m_min;
    f32 m_max;
};
struct Script_CritterVariable_TacVariable
{
    u8 m_kind;
    u8 m_1[3];
    f32 m_id;
    const char* m_name;
    s32 m_index;
};
struct Script_CritterVariable_Operator_ARRAY
{
    u32 m_count;
    void* m_ops;
};
struct Script_Cr_TimerCond
{
    u8 m_kind;
    u8 m_1[3];
    void* m_arg;
};
struct Script_Cr_Timer
{
    u8 m_kind;
    u8 m_1[3];
    void* m_arg;
    u32 m_condCount;
    Script_Cr_TimerCond* m_conds;
    Script_Cr_Action_ARRAY m_actions;
};
struct Script_Cr_SenseTrigger
{
    s32 m_id;
    Script_Cr_Action_ARRAY m_on;
    Script_Cr_Action_ARRAY m_off;
};

struct Script_CritterNode
{
    u32 m_0;
    u16 m_bone;
    u8 m_6[2];
    u32 m_8;
    void* m_c;
    PMR_REC_ALIGN16 f32 m_offset[4];
    Script_Cr_Action_ARRAY m_actions;
    u32 m_28[2];
};
struct Script_CritterDamageTrigger
{
    u8 m_kind;
    u8 m_mode;
    u8 m_2[2];
    s32 m_count;
    s32 m_value;
    Script_Cr_Action_ARRAY m_actions;
};

struct Script_Critter
{
    u32 m_0;
    void* m_4;
    void* m_8;
    u32 m_c[2];
    u32 m_varCount;
    Script_CritterVariable* m_vars;
    u32 m_timerCount;
    Script_Cr_Timer* m_timers;
    void* m_targetInfo;
    u32 m_28[7];
    Script_SurfaceScript* m_surfaceScript;
    u32 m_48[9];
    Script_Cr_WallHit* m_wallHit;
    u32 m_hashCount;
    u32* m_hashes;
    u8 m_78[2];
    u8 m_hasCollisionProperties;
    u8 m_7b;
    void* m_flyer;
    u32 m_80;
    f32 m_mass;
    u32 m_88;
    u32 m_nodeCount;
    Script_CritterNode* m_90;
    Script_CollisionProperties* m_collisionProperties;
    u8 m_98[2];
    u8 m_endEventByVariable;
    u8 m_endEventVariable;
    u32 m_damageTriggerCount;
    Script_CritterDamageTrigger* m_damageTriggers;
    u8 m_aimCount;
    u8 m_a5[3];
    void* m_aims;
    u32 m_senseCount;
    Script_Cr_SenseTrigger* m_senses;
    u32 m_attachCount;
    Script_Slave_ARRAY* m_attach;
    u32 m_bc;
    void* m_c0;
    u32 m_teamCount;
    Script_Slave_ARRAY* m_teamSlaves;
    f32 m_drawDistance;
    u32 m_deathCount;
    Script_EventSequence** m_death;
    Script_Cr_Action_ARRAY m_deathActions;
    u32 m_expiryCount;
    Script_EventSequence** m_expiry;
    u8 m_expiryByVariable;
    u8 m_e9[3];
    Script_Cr_Action_ARRAY m_expiryActions;
    u32 m_stateCount;
    Script_Cr_State* m_states;
    u32 m_fc;
};

struct Script_CollisionFilter
{
    u32 m_weCount;
    u32* m_we;
    u32 m_usCount;
    u32* m_us;
};

struct Script_CollisionShape
{
    u8 m_0;
    u8 m_type;
    u8 m_2[2];
    u32 m_4;
    void* m_8;
    void* m_c;
    f32 m_scale;
    void* m_14;
};
struct Script_CollisionGroup
{
    Script_CollisionFilter* m_filter;
    u32 m_count;
    Script_CollisionShape* m_shapes;
};
struct Script_CollisionNode
{
    Script_CollisionFilter* m_filter;
    u32 m_count;
    Script_CollisionGroup* m_groups;
};
struct Script_CollisionProperties
{
    f32 m_size;
    void* m_extents;
    Script_CollisionNode* m_first;
    Script_CollisionNode* m_last;
};

struct Script_SurfaceScript
{
    u32 m_0;
    f32 m_friction;
    f32 m_restitution;
    f32 m_c;
    u32 m_10[2];
    void* m_18;
    Script_EventSequence* m_1c;
    f32 m_20;
    Script_EventSequence* m_24;
    f32 m_28[5];
    u32 m_fxCount;
    Script_EventSequence** m_fx;
    f32 m_44[2];
    Script_Sound* m_sound;
    void* m_50;
    void* m_54;
    u32 m_58[10];
};

struct Script_PhysicalEvents
{
    Script_EventSequence* m_0;
    void* m_4[3];
};
struct Script_OuterBox
{
    f32 m_min[4];
    f32 m_max[4];
    f32 m_radius;
    u32 m_24;
    void* m_obox;
};

struct Script_Physical_Properties
{
    s32 m_hitPoints;
    s32 m_armour;
    s32 m_lifeTime;
    u8 m_collisionType;
    u8 m_destructible;
    u8 m_e[2];
    void* m_boundingBox;
    void* m_shapeData;
    f32 m_radius;
    Script_CollisionProperties* m_collisionProperties;
    f32 m_mass;
    f32 m_gravity;
    f32 m_angularDrag;
    Script_SurfaceScript* m_surfaceScript;
    f32 m_inertia[3];
    u32 m_3c[2];
    Script_PhysicalEvents* m_44;
    u32 m_debrisCount;
    u32* m_debris;
};

struct Script_TargetInfo
{
    u8 m_valid;
    u8 m_1[3];
    void* m_attachment;
};

#if defined(_MSC_VER) && !defined(__clang__)
#define PMR_REC_PAIR
#else
#define PMR_REC_PAIR alignas(sizeof(void*))
#endif

struct Script_DestructibleAnim
{
    u8 m_relative;
    u8 m_1[3];
    PMR_REC_PAIR u32 m_positionCount;
    Script_VectorKey* m_position;
    PMR_REC_PAIR u32 m_rotationCount;
    Script_VectorKey* m_rotation;
    Script_TargetInfo* m_target;
    PMR_REC_PAIR u32 m_slaveCount;
    Script_Slave* m_slaves;
};

struct Script_DestructibleTeam
{
    Script_Slave_ARRAY m_slaves;
};
struct Script_DestructibleStage
{
    s32 m_mode;
    f32 m_threshold;
    u32 m_slaveCount;
    Script_Slave* m_slaves;
};

struct Script_Destructible
{
    u8 m_type;
    u8 m_animated;
    u8 m_2[2];
    void* m_model;
    Gfx::AnimModelMaster* m_8;
    Script_Physical_Properties* m_props;
    u32 m_animCount;
    Script_DestructibleAnim* m_anims;
    f32 m_drawDistance;
    PMR_REC_PAIR u32 m_slaveCount;
    Script_Slave* m_20;
    u32 m_teamCount;
    Script_DestructibleTeam* m_teams;
    u32 m_stageCount;
    Script_DestructibleStage* m_stages;
    Script_TargetInfo* m_target;
    Script_Destructible* m_destroyed;
    u32 m_count;
    u32 m_maxCount;
    u32 m_44[3];
};

struct Script_Tracer
{
    u8 m_type;
    u8 m_maxCount;
    u8 m_blendMode;
    u8 m_axis;
    s32 m_lifetime;
    u32 m_frameCount;
    u32* m_frames;
    u32 m_10;
    f32 m_u;
    f32 m_length;
    f32 m_growth;
    u32 m_startCount;
    Script_ColorKey* m_start;
    u32 m_endCount;
    Script_ColorKey* m_end;
    f32 m_width;
    f32 m_endWidth;
};

struct Script_Radar_Blip_Key
{
    u8 m_char;
    u8 m_1[3];
    f32 m_before;
    f32 m_after;
};
struct Script_Radar_Blip_Font
{
    u16 m_texture;
    u8 m_2[6];
    u8 m_width;
    u8 m_height;
    u8 m_count;
    u8 m_b;
    f32 m_spacing;
    u32 m_10[3];
    f32* m_size;
    u32 m_numKeys;
    Script_Radar_Blip_Key* m_keys;
};
struct Script_Radar_Blip_Label
{
    Script_Radar_Blip_Font* m_font;
    u8 m_blend;
    u8 m_5[3];
    f32 m_sx;
    f32 m_sy;
    s32 m_x;
    s32 m_y;
    union {
        u32* m_color;
        u32 m_count;
    };
    u32* m_colors;
};
struct Script_Radar_Blip_Bar
{
    u32 m_tex;
    u8 m_blend;
    u8 m_vertical;
    u8 m_6[2];
    u32* m_fill;
    u32* m_back;
    u32 m_w;
    u32 m_h;
    s32 m_x;
    s32 m_y;
};
struct Script_Radar_Blip_ReticuleDisplay
{
    u32 m_tex;
    u8 m_blend;
    u8 m_firstFrame;
    u8 m_lastFrame;
    u8 m_needVisible;
    u32* m_color;
    u32 m_frameTime;
    f32 m_size;
    f32 m_d[4];
    u8 m_needHidden;
    u8 m_edge;
    u8 m_hasDist;
    u8 m_extra;
    Script_Radar_Blip_Label* m_dist;
    void* m_bar;
    u8 m_hasTag;
    u8 m_31[3];
    Script_Radar_Blip_Label* m_tag;
};
struct Script_Radar_Blip_ReticuleSet
{
    u32 m_count;
    Script_Radar_Blip_ReticuleDisplay* m_displays;
    u8 m_mode;
    u8 m_flat;
    u8 m_kind;
    u8 m_fade;
    Script_Radar_Blip_ReticuleSet* m_second;
};
struct Script_Radar_Blip_ReticuleDisplay_ARRAY : Script_Radar_Blip_ReticuleSet
{
    s32* m_fadeTimes;
    u8 m_facing;
    u8 m_15[3];
};
struct Script_Radar_Blip_Part
{
    u32 m_tex;
    u8 m_blend;
    u8 m_first;
    u8 m_last;
    u8 m_7;
    u32* m_color;
    u32 m_frameTime;
    f32 m_size;
    void* m_14;
    u8 m_first2;
    u8 m_last2;
    u8 m_1a[2];
    u32 m_frameTime2;
};
struct Script_Radar_Blip
{
    u8 m_0[3];
    u8 m_on;
    Script_Radar_Blip_Part* m_partA;
    Script_Radar_Blip_Part* m_partB;
    Script_Radar_Blip_ReticuleDisplay_ARRAY* m_reticule;
};

struct Script_TargetSelection;
struct Script_LightningTarget
{
    s32 m_retargetTime;
    Script_TargetSelection* m_selection;
};
struct Script_LightningDirection
{
    f32 m_length;
    f32 m_lengthRange;
    f32* m_angles;
};
struct Script_Lightning
{
    u8 m_mode;
    u8 m_branchCount;
    u8 m_branchChance;
    u8 m_targetMode;
    s32 m_lifeTime;
    f32* m_color0;
    f32* m_color1;
    u32 m_texture;
    f32 m_width0;
    f32 m_width1;
    s32 m_regenerateTime;
    f32 m_spread;
    void* m_target;
};

#if !defined(_MSC_VER) || defined(__clang__)
PMR_SIZE(Script_Tracer, 0x38);
PMR_SIZE(Script_Radar_Blip_Key, 0x0C);
PMR_SIZE(Script_Radar_Blip_Font, 0x28);
PMR_SIZE(Script_Radar_Blip_Label, 0x20);
PMR_SIZE(Script_Radar_Blip_Bar, 0x20);
PMR_SIZE(Script_Radar_Blip_ReticuleDisplay, 0x38);
PMR_SIZE(Script_Radar_Blip_ReticuleSet, 0x10);
PMR_SIZE(Script_Radar_Blip_ReticuleDisplay_ARRAY, 0x18);
PMR_SIZE(Script_Radar_Blip_Part, 0x20);
PMR_SIZE(Script_Radar_Blip, 0x10);
PMR_SIZE(Script_LightningTarget, 0x08);
PMR_SIZE(Script_LightningDirection, 0x0C);
PMR_SIZE(Script_Lightning, 0x28);
PMR_SIZE(Gfx::AnimModelMaster, 0x14);
PMR_SIZE(Script_MotionModel, 0x08);
PMR_SIZE(Script_MotionModelSet, 0x14);
PMR_SIZE(Script_ProjectileHit, 0x14);
PMR_SIZE(Script_ProjectileHole, 0x1C);
PMR_SIZE(Script_ProjectileShot, 0x0C);
PMR_SIZE(Script_Projectile, 0x70);
PMR_SIZE(Script_FFEffect, 0x0C);
PMR_SIZE(Script_Blast_FFEffect, 0x0C);
PMR_SIZE(Script_Blast_FFEffect_ARRAY, 0x08);
PMR_SIZE(Script_BlastTargets, 0x28);
#if defined(__LP64__) || defined(_WIN64)
static_assert(__builtin_offsetof(Script_BlastTargets, m_c) == 0x10 && __builtin_offsetof(Script_BlastTargets, m_count) == 0x18
              && __builtin_offsetof(Script_BlastTargets, m_types) == 0x20 && __builtin_offsetof(Script_BlastTargets, m_slaves) == 0x30,
              "Script_BlastTargets natively (Thing_EventSequence.cpp's view, unit_00420000.cpp's S420CA0_Spec)");
#endif
PMR_SIZE(Script_BlastLight, 0x0C);
PMR_SIZE(Script_EventHudOp, 0x14);
PMR_SIZE(Script_Blast, 0x30);
PMR_SIZE(Script_CollisionFilter, 0x10);
PMR_SIZE(Script_CollisionShape, 0x18);
PMR_SIZE(Script_CollisionGroup, 0x0C);
PMR_SIZE(Script_CollisionNode, 0x0C);
PMR_SIZE(Script_CollisionProperties, 0x10);
PMR_SIZE(Script_SurfaceScript, 0x80);
#if defined(__LP64__) || defined(_WIN64)
static_assert(sizeof(Script_SurfaceScript) == 0xA0, "natively 0xA0: b3_Collisions.cpp's default material (s_default) view");
#endif
PMR_SIZE(Script_Physical_Properties, 0x50);
PMR_SIZE(Script_Cr_State, 0x24);
PMR_SIZE(Script_Cr_Step, 0x50);
PMR_OFFSET(Script_Cr_Step, m_mode, 0x2A);
PMR_OFFSET(Script_Cr_Step, m_actions, 0x44);
PMR_SIZE(Script_Cr_Condition, 0x08);
PMR_SIZE(Script_Cr_Action, 0x0C);
PMR_SIZE(Script_Cr_Action_ARRAY, 0x08);
PMR_SIZE(Script_Cr_TargetSlaves, 0x10);
PMR_SIZE(Script_Cr_Damage, 0x0C);
PMR_SIZE(Script_Cr_KartEffect, 0x08);
PMR_SIZE(Script_Cr_KartEffect6, 0x0C);
PMR_SIZE(Script_Cr_LerpVector, 0x10);
PMR_SIZE(Script_Cr_Lerp, 0x0C);
#if defined(__LP64__) || defined(_WIN64)
static_assert(__builtin_offsetof(Script_Cr_KartEffect, m_data) == 8 && __builtin_offsetof(Script_Cr_KartEffect6, m_status) == 8
              && __builtin_offsetof(Script_Cr_Lerp, m_time) == 8 && __builtin_offsetof(Script_Cr_Lerp, m_mode) == 0xC
              && sizeof(Script_Cr_Lerp) == 0x10 && __builtin_offsetof(Script_ItemStatus, m_slaves) == 8,
              "kart effect / lerp records natively (b2_Thing_PMR_Critter.cpp's CritterKartEffect, unit_00420000.cpp's "
              "C4210F0_Data5 / Data6, r5_action.cpp's Lerp44A0)");
#endif
PMR_SIZE(Script_Cr_CodeMath, 0x10);
PMR_SIZE(Script_Cr_Forward, 0x0C);
PMR_SIZE(Script_Cr_TargetCondition, 0x08);
PMR_SIZE(Script_Cr_CodeCompare, 0x0C);
PMR_SIZE(Script_Cr_WallHit, 0x0C);
PMR_SIZE(Script_TargetType, 0x08);
PMR_SIZE(Script_TargetThing, 0x10);
PMR_SIZE(Script_Attach, 0x3C);
PMR_SIZE(Script_ParticlePointSet, 0x08);
PMR_SIZE(Script_ParticleMeshInfo, 0x44);
PMR_OFFSET(Script_ParticleMeshInfo, m_sets, 0x40);
PMR_SIZE(Script_ParticleSpriteInfo, 0x48);
PMR_OFFSET(Script_ParticleSpriteInfo, m_sets, 0x40);
PMR_SIZE(Script_Particle, 0x30);
PMR_SIZE(Script_Emitter, 0x24);
PMR_OFFSET(Script_Attach, m_spin, 0x38);
PMR_SIZE(Script_TargetSelection, 0x24);
PMR_SIZE(Script_ParticleLineInfo, 0x1C);
PMR_SIZE(Script_EventVarOp, 0x14);
PMR_SIZE(Script_CritterVariable, 0x18);
PMR_SIZE(Script_CritterVariable_TacVariable, 0x10);
PMR_SIZE(Script_CritterVariable_Operator_ARRAY, 0x08);
PMR_SIZE(Script_Cr_TimerCond, 0x08);
PMR_SIZE(Script_Cr_Timer, 0x18);
PMR_SIZE(Script_Cr_SenseTrigger, 0x14);
PMR_SIZE(Script_CritterNode, 0x30);
PMR_OFFSET(Script_CritterNode, m_actions, 0x20);
PMR_SIZE(Script_CritterDamageTrigger, 0x14);
PMR_SIZE(Script_Critter, 0x100);
PMR_OFFSET(Script_Critter, m_hasCollisionProperties, 0x7A);
PMR_OFFSET(Script_Critter, m_collisionProperties, 0x94);
PMR_OFFSET(Script_Critter, m_drawDistance, 0xCC);
PMR_OFFSET(Script_Critter, m_states, 0xF8);
PMR_SIZE(Script_TargetInfo, 0x08);
PMR_SIZE(Script_PhysicalEvents, 0x10);
PMR_SIZE(Script_OuterBox, 0x2C);
PMR_SIZE(Script_DestructibleAnim, 0x20);
PMR_SIZE(Script_DestructibleTeam, 0x0C);
PMR_SIZE(Script_DestructibleStage, 0x10);
PMR_SIZE(Script_Destructible, 0x50);
PMR_OFFSET(Script_Destructible, m_anims, 0x14);
PMR_OFFSET(Script_Destructible, m_target, 0x34);
#if defined(__LP64__) || defined(_WIN64)
static_assert(sizeof(Script_DestructibleAnim) == 0x40 && __builtin_offsetof(Script_DestructibleAnim, m_rotationCount) == 0x18
              && __builtin_offsetof(Script_DestructibleAnim, m_slaveCount) == 0x30 && __builtin_offsetof(Script_Destructible, m_slaveCount) == 0x38
              && __builtin_offsetof(Script_Destructible, m_teamCount) == 0x48 && __builtin_offsetof(Script_Destructible, m_maxCount) == 0x7C,
              "Script_Destructible / Script_DestructibleAnim natively (pmr/Script_Destructible.h's view asserts the same offsets)");
#endif
PMR_SIZE(Script_Slave_ARRAY, 0x0C);
PMR_SIZE(Script_Slave, 0x40);
PMR_OFFSET(Script_Slave, m_offset, 0x10);
#if defined(__LP64__) || defined(_WIN64)
static_assert(sizeof(Script_Slave) == 0x50 && __builtin_offsetof(Script_Slave, m_offset) == 0x20 && __builtin_offsetof(Script_Slave, m_20) == 0x30
              && __builtin_offsetof(Script_Slave, m_30) == 0x40, "Script_Slave natively (the views in ThingList.cpp, ThingManager_Process.cpp, ...)");
#endif
PMR_SIZE(Script_Motion_Thing, 0x08);
PMR_SIZE(Script_Motion, 0x50);
PMR_OFFSET(Script_Motion, m_slaves, 0x28);
PMR_OFFSET(Script_Motion, m_40, 0x40);
PMR_SIZE(Script_Event, 0x10);
PMR_SIZE(Script_EventSequence, 0x08);
PMR_SIZE(Script_Cmd_Advanced, 0x38);
PMR_OFFSET(Script_Cmd_Advanced, m_vel, 0x34);
PMR_SIZE(Script_DirVelocity, 0x10);
PMR_SIZE(Script_PlaceDesc, 0x08);
PMR_SIZE(Script_EventSound, 0x1C);
PMR_SIZE(Script_Piece, 0x30);
PMR_OFFSET(Script_Piece, m_slaves, 0x20);
PMR_SIZE(Script_Pieces, 0x1C);
PMR_SIZE(Script_KartItem, 0x1C);
PMR_SIZE(Script_ItemOddsChoice, 0x0C);
PMR_SIZE(Script_ItemOddsRow, 0x1C);
PMR_SIZE(Script_ItemOdds, 0x10);
PMR_SIZE(Script_ItemCounter, 0x08);
PMR_SIZE(Script_ItemHealth, 0x08);
PMR_SIZE(Script_ItemStatus, 0x10);
PMR_SIZE(Script_ItemStatusRef, 0x04);
PMR_SIZE(Script_ItemSprite, 0x14);
PMR_SIZE(Script_Item, 0x70);
PMR_OFFSET(Script_Item, m_kindData, 0x20);
PMR_OFFSET(Script_Item, m_collision, 0x58);
PMR_OFFSET(Script_Item, m_slaves, 0x60);
#endif

#endif
