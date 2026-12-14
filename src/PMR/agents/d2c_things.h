#ifndef D2C_THINGS_H
#define D2C_THINGS_H
#include "b7_thing.h"
#include "pmr/Color.h"
#include "pmr/Thing_Destructible.h"

class Script_Event;
struct Script_Item;
struct Script_Lightning;
namespace Gfx { struct TriShaded; }
#ifndef PMR_GAME_BUTTON_ENUMS
#define PMR_GAME_BUTTON_ENUMS
enum InterfaceDirectionalButton { };
enum LookerButton { };
enum WildcardButton { };
#endif
class Script_Attach;
class Script_Projectile;
struct Script_Cmd_Advanced;
struct Script_EventSequence;
namespace sbi { namespace net { class Message; struct ClientSet; } }
struct NewProjectileData;
class Script_Tracer;
struct Script_Sound_Sequence;
class SoundManager;
struct TracerColor { u8 r, g, b, a; };
struct TracerNode
{
    Vector_Base m_edge0;
    Vector_Base m_edge1;
    Vector_Base m_vel0;
    Vector_Base m_vel1;
    float m_width;
    TracerColor m_color;
    TracerNode* m_next;
    u8 pad4c[0x50 - 0x4C];
};
struct ColorFrame { u8 pad0[0x24]; Color m_color; u8 pad28[0x2C - 0x28]; u8 m_dirty; u8 pad2d[0x30 - 0x2D]; };
class Script_Debris;
class Script_Emitter;
class AINavPoint;

class Thing_Attach : public Thing_Base
{
public:
    Thing_Attach() {}
    virtual bool IsOfType(u32 id);
    virtual u32 GetTypeID();
    static TypeRegistrationObject m_TypeID;
    virtual u32 GetWorldTileType() { return (u32)-1; }
    virtual Script_Physical_Properties* GetScriptPhysicalProperties() { return 0; }
#if defined(_WIN64)
    virtual void InvalidateRange(long long a, long long b);
#else
    virtual void InvalidateRange(long a, long b);
#endif
    virtual void SlaveTransform(const Matrix* m);
    virtual char Init_Internal(void* data);
    virtual void Release_Internal();
    virtual u32 GetSlaveArrays_Internal(Thing_Base** out, u32 max) { return 0; }
    virtual void PreMove_Internal(char a);
    virtual void Move_Internal(char a);
    virtual void SlaveMove_Internal(Matrix* m, Vector* v, PosDataCache* c);
    virtual char Draw_Internal();
    void DrawCorona();
    float m_minFacing;
    Script_Attach* m_script;
    short m_occludeTimer;
    union
    {
        struct
        {
            u16 m_attached : 1;         // bit 0: moves with its master (sprite / light otherwise)
            u16 m_static : 1;           // bit 1: the script's keys are constant
            u16 m_hidden : 2;           // bits 2-3 (Init clears both)
        };
        struct
        {
            u16 m_hiddenPad : 2;
            u16 m_occluded : 1;         // bit 2: the corona's occlusion ray hit
            u16 m_facingAway : 1;       // bit 3: SlaveTransform's camera test
        };
        u16 m_attachFlags;
        u8 m_attachFlags8;
    };
    float m_alpha;
    float m_spinSpeed;
    u8 pad144[0x150 - 0x144];
    ScaleFrame m_scaleB;
    ScaleFrame m_scaleC;
    ColorFrame m_color;
    int m_timeLeft;
    u32 m_frame;
    int m_frameLeft;
    u8 pad1ec[0x1F0 - 0x1EC];
};

class Thing_Debris : public Thing_Base
{
public:
    Thing_Debris() {}
    virtual bool IsOfType(u32 id);
    virtual u32 GetTypeID();
    static TypeRegistrationObject m_TypeID;
    virtual u32 GetWorldTileType() { return (u32)-1; }
    virtual Script_Physical_Properties* GetScriptPhysicalProperties() { return 0; }
#if defined(_WIN64)
    virtual void InvalidateRange(long long a, long long b) {}
#else
    virtual void InvalidateRange(long a, long b) {}
#endif
    virtual float GetMass();
    virtual char Init_Internal(void* data);
    virtual void Release_Internal();
    virtual u32 GetSlaveArrays_Internal(Thing_Base** out, u32 max) { return 0; }
    virtual void Move_Internal(char a);
    virtual char Draw_Internal();
    void MicroStep(float dt);
    void MacroStep(float dt);
    Vector m_spinAxis;
    Script_Debris* m_script;
    float m_gravity;
    int m_life;
    float m_mass;
    Vector m_home;
    Vector3 m_motion;
    u8 pad16c[0x170 - 0x16C];
    int m_bounceTimer;
    float m_heightOffset;
    u8 pad178[0x180 - 0x178];
};

class Thing_Emitter : public Thing_Base
{
public:
    Thing_Emitter() {}
    virtual bool IsOfType(u32 id);
    virtual u32 GetTypeID();
    static TypeRegistrationObject m_TypeID;
    virtual u32 GetWorldTileType();
    virtual Script_Physical_Properties* GetScriptPhysicalProperties() { return 0; }
#if defined(_WIN64)
    virtual void InvalidateRange(long long a, long long b);
#else
    virtual void InvalidateRange(long a, long b);
#endif
    virtual void SlaveTransform(const Matrix* m);
    virtual char Init_Internal(void* data);
    virtual void Release_Internal();
    virtual u32 GetSlaveArrays_Internal(Thing_Base** out, u32 max) { return 0; }
    virtual void Move_Internal(char a);
    virtual void SlaveMove_Internal(Matrix* m, Vector* v, PosDataCache* c);
    void SetIntensity(float target, u32 frames);
    bool InCameraRange(float range, char* visible);
    Script_Emitter* m_script;
    __w64 unsigned int m_thingType;
#if !(defined(__LP64__) || defined(_WIN64))
    u8 pad138[0x13C - 0x138];
#endif
    u32 m_timer;
    u32 m_index;
    int m_spawnsLeft;
    float m_range;
    float m_cameraDistSq;
    float m_targetIntensity;
    float m_intensityRate;
    float m_intensity;
    Thing_Base* m_sound;
    char m_moved;
    u8 pad161[0x170 - 0x161];
};

class Thing_EventSequence : public Thing_Base
{
public:
    virtual bool IsOfType(u32 id);
    virtual u32 GetTypeID();
    static TypeRegistrationObject m_TypeID;
    virtual u32 GetWorldTileType() { return (u32)-1; }
    virtual Script_Physical_Properties* GetScriptPhysicalProperties() { return 0; }
#if defined(_WIN64)
    virtual void InvalidateRange(long long a, long long b);
#else
    virtual void InvalidateRange(long a, long b);
#endif
    virtual void SlaveTransform(const Matrix* m);
    virtual char Init_Internal(void* data);
    virtual void Release_Internal();
    virtual u32 GetSlaveArrays_Internal(Thing_Base** out, u32 max) { return 0; }
    virtual void Move_Internal(char a);
    virtual void SlaveMove_Internal(Matrix* m, Vector* v, PosDataCache* c);
    virtual void HandleEvent(Script_Event* event, float t) {}
    int InCameraRange(float dist, char* visible);
    void Advanced_GetOffset(Script_Cmd_Advanced* cmd, Matrix* m, Vector* out);
    void EventSeq_Advanced_GetInitData(Script_Cmd_Advanced* cmd, Vector* vel, Vector* pos, Quaternion* rot,
                                       Vector* spin);
    void Advanced_GetInitData_NonDirectional(Script_Cmd_Advanced* cmd, Vector* vel, Vector* pos, Quaternion* rot,
                                             Vector* spin);
    Vector m_spin;
    Script_EventSequence* m_script;
    u32 m_index;
    u32 m_loopStart;
    u32 m_loopCount;
    u32 m_wait;
    u32 m_randCount;
    u32 m_randFirst;
    u32 m_randSpan;
    u32 m_160;
    float m_cameraDistSq;
    float m_speedScale;
    u8 m_randState;
    u8 pad16d[0x170 - 0x16D];
};

class Thing_EventSequence_Game : public Thing_EventSequence
{
public:
    Thing_EventSequence_Game() {}
    virtual void HandleEvent(Script_Event* event, float t);
};

struct NetItemEvent
{
    struct Event
    {
        u8 m_type;
        u32 m_id;
        int m_value;
        void Send(sbi::net::Message* message, sbi::net::ClientSet clients);
    };
};

class Thing_Item : public Thing_Base
{
public:
    Thing_Item() {}
    virtual bool IsOfType(u32 id);
    virtual u32 GetTypeID();
    static TypeRegistrationObject m_TypeID;
    virtual void* GetCollisionProperties(Matrix* m);
    virtual u32 GetWorldTileType() { return 15; }
    virtual Script_Physical_Properties* GetScriptPhysicalProperties() { return 0; }
#if defined(_WIN64)
    virtual void InvalidateRange(long long a, long long b);
#else
    virtual void InvalidateRange(long a, long b);
#endif
    virtual void EmancipateSlave();
    virtual void DynamicCollideImpact(CollisionLib::CollisionInfo* info, float f, int n);
    virtual AINavPoint* GetNearestNavPoint();
    virtual bool ValidateTarget(Script_TargetType* t, ThingTargetData* d, Script_TargetSelection* s, ThingTarget* tt, float* a, float* b);
    virtual void ResetTargetingScript();
    virtual void SetTargetingScript(const Script_TargetInfo* info);
    virtual const Script_TargetInfo* GetTargetingScript() const;
    virtual char Init_Internal(void* data);
    virtual void Release_Internal();
    virtual u32 GetSlaveArrays_Internal(Thing_Base** out, u32 max) { return 0; }
    virtual void Move_Internal(char a);
    virtual char Draw_Internal();
    void OnEvent(const NetItemEvent::Event& e);
    void SetScript(Script_Item* script);
    bool DoPickup(Thing_Base* thing);
    bool Pickup(Thing_Base* thing);
    sbi::net::Message* GetNetMessage();
    const Script_TargetInfo* m_targetInfo;
    u8 pad134[0x140 - 0x134];
    Vector m_spinAxis;
    Script_Item* m_script;
    float m_spinRate;
    float m_viewDistance;
    s16 m_life;
    u16 m_15E;
    int m_nearestNavPoint;
    float m_radiusSquared;
    int m_respawn;
    int m_respawnRange;
    u32 m_respawnTime;
    u32 m_lifetime;
    float m_speed;
    Thing_Base* m_target;
    u8 m_180;
    u8 m_lodState;
    u8 pad182[0x190 - 0x182];
};

class Thing_Looker : public Thing_Base
{
public:
    Thing_Looker() {}
    virtual bool IsOfType(u32 id);
    virtual u32 GetTypeID();
    static TypeRegistrationObject m_TypeID;
    virtual u32 GetWorldTileType() { return (u32)-1; }
    virtual Script_Physical_Properties* GetScriptPhysicalProperties() { return 0; }
#if defined(_WIN64)
    virtual void InvalidateRange(long long a, long long b) {}
#else
    virtual void InvalidateRange(long a, long b) {}
#endif
    virtual void GetCameraOrientationInfo(u32 index, CameraOrientationInfo* info);
    virtual char Init_Internal(void* data);
    virtual void Release_Internal();
    virtual u32 GetSlaveArrays_Internal(Thing_Base** out, u32 max) { return 0; }
    virtual void PreMove_Internal(char a);
    virtual void Move_Internal(char a);
    virtual char Draw_Internal();
    bool GetButtonPress(LookerButton button) const;
    bool GetButtonHeld(LookerButton button) const;
    float GetButtonValue(LookerButton button) const;
    static Thing_Looker* g_pLooker;
    float m_yaw;
    float m_pitch;
    Thing_Looker* m_pFollow;
    float m_fov;
    char m_invertPitch : 1;
    char m_orbit : 1;                   //        (the level's camera mode 2: circle the world's things)
    char m_freeOrbit : 1;
    float m_orbitDistance;
    u8 pad148[0x150 - 0x148];
};

class Thing_Projectile : public Thing_Base
{
public:
    Thing_Projectile() {}
    virtual bool IsOfType(u32 id);
    virtual u32 GetTypeID();
    static TypeRegistrationObject m_TypeID;
    virtual void* GetCollisionProperties(Matrix* m);
    virtual u32 GetWorldTileType() { return (u32)-1; }
    virtual Script_Physical_Properties* GetScriptPhysicalProperties() { return 0; }
#if defined(_WIN64)
    virtual void InvalidateRange(long long a, long long b);
#else
    virtual void InvalidateRange(long a, long b);
#endif
    virtual float GetMass();
    virtual void DynamicCollideImpact(CollisionLib::CollisionInfo* info, float f, int n);
    virtual bool AccountForVelocityInDOM() { return true; }
    virtual void SetTarget(Thing_Base* target, TACScript_A_SetTargetElement_Array_ARRAY* list);
    virtual void ResetTargetingScript();
    virtual void SetTargetingScript(const Script_TargetInfo* info);
    virtual const Script_TargetInfo* GetTargetingScript() const;
    virtual char Init_Internal(void* data);
    virtual void Release_Internal();
    virtual u32 GetSlaveArrays_Internal(Thing_Base** out, u32 max) { return 0; }
    virtual void PreMove_Internal(char a);
    virtual void Move_Internal(char a);
    virtual char Draw_Internal();
    virtual void HandleThingCollision(Thing_Base* thing);
    static void DynamicCollisionCorrection(ThingManager_Process* things, Thing_Projectile* projectile,
                                           Script_Projectile* script, Thing_Base* owner, Matrix& m,
                                           CollisionLib::CollisionInfo* info, int& damage);
    static Thing_Base* CreateNewProjectile(Thing_Base* owner, NewProjectileData& data);
    void ProximityDetection();
    void YAim(Vector* target, float a, float b);
    void TrailUpdate(float dt);
    void MoveBase();
    Script_Projectile* m_script;
    u8 pad134[0x140 - 0x134];
    Vector m_spinAxis;
    int m_lifeTime;
    float m_trailAccum;
    float m_trailStep;
    float m_spinSpeed;
    int m_proximityTimer;
    float m_gravity;
    u32 m_168, m_16C, m_170;
    u16 m_collisionCount;
    u8 m_hitThing;
    Thing_Base* m_target;
    u8 pad17c[0x17E - 0x17C];
    bool m_hasTargetInfo;
    const Script_TargetInfo* m_targetInfo;
    u8 pad184[0x190 - 0x184];
};

struct ReticuleInfo
{
    ReticuleInfo() { m_visible = 0; }
    u16 m_frameTimer;
    u8 m_frame;
    u8 pad3;
    u32 m_font;
    int m_fade[4];
    u32 m_font2;
    u32 m_font3;
    u32 m_visible;
    int m_recheck;
};
struct Script_Radar_Blip_ReticuleDisplay_ARRAY;

class Thing_RadarBlip : public Thing_Base
{
public:
    Thing_RadarBlip() {}
    virtual bool IsOfType(u32 id);
    virtual u32 GetTypeID();
    static TypeRegistrationObject m_TypeID;
    virtual void SlaveChangeMode_RadarBlip(u8 mode, Script_Radar_Blip* blip);
    virtual char CanSlavesBeRemovedForPerformanceOptimization() { return false; }
    virtual u32 GetWorldTileType() { return (u32)-1; }
    virtual Script_Physical_Properties* GetScriptPhysicalProperties() { return 0; }
#if defined(_WIN64)
    virtual void InvalidateRange(long long a, long long b) {}
#else
    virtual void InvalidateRange(long a, long b) {}
#endif
    virtual void SlaveTransform(const Matrix* m);
    virtual char Init_Internal(void* data);
    virtual void Release_Internal();
    virtual u32 GetSlaveArrays_Internal(Thing_Base** out, u32 max) { return 0; }
    virtual void Move_Internal(char a);
    virtual void SlaveMove_Internal(Matrix* m, Vector* v, PosDataCache* c);
    void ReleaseReticuleInfo(ReticuleInfo* info, Script_Radar_Blip_ReticuleDisplay_ARRAY* displays);
    void SetHealthRatio(float ratio);
    void InitReticuleInfo(ReticuleInfo* info, Script_Radar_Blip_ReticuleDisplay_ARRAY* displays);
    void MoveReticuleInfo(ReticuleInfo* info, Script_Radar_Blip_ReticuleDisplay_ARRAY* displays);
    void DrawReticule();
    void ChangeScript(Script_Radar_Blip* script);
    Script_Radar_Blip* m_script;
    Script_Radar_Blip* m_defaultScript;
    ReticuleInfo m_reticuleInfo[4];
    u8 pad1d8[0x1E0 - 0x1D8];
    Vector m_pos;
    Vector m_offset;
    float m_healthRatio;
    u16 m_timerA;
    u16 m_timerB;
    u16 m_timerA2;
    s16 m_selected[5];
    u8 m_edgeMask;
    u8 m_frameA;
    u8 m_frameA2;
    u8 m_frameB;
    float m_heading;
    u8 m_showA;
    u8 m_showB;
    u8 m_showReticule;
    u8 pad21f;
    int m_fadeTime;
    float m_alpha;
    u8 pad228[0x230 - 0x228];
    Vector m_direction;
};

class Thing_SoundSequence : public Thing_Base
{
public:
    Thing_SoundSequence() {}
    virtual bool IsOfType(u32 id);
    virtual u32 GetTypeID();
    static TypeRegistrationObject m_TypeID;
    virtual u32 GetWorldTileType() { return (u32)-1; }
    virtual Script_Physical_Properties* GetScriptPhysicalProperties() { return 0; }
#if defined(_WIN64)
    virtual void InvalidateRange(long long a, long long b);
#else
    virtual void InvalidateRange(long a, long b);
#endif
    virtual void SlaveTransform(const Matrix* m);
    virtual char Init_Internal(void* data);
    virtual void Release_Internal();
    virtual u32 GetSlaveArrays_Internal(Thing_Base** out, u32 max) { return 0; }
    virtual void Move_Internal(char a);
    virtual void SlaveMove_Internal(Matrix* m, Vector* v, PosDataCache* c);
    SoundManager* m_soundManager;
    Script_Sound_Sequence* m_script;
    Vector* m_attachPosition;
    u32 m_keyState;
    u8 pad140[0x148 - 0x140];
    u8 m_148;
    u8 pad149[0x14C - 0x149];
    int m_delay;
    Thing_SoundSequence* m_linked;
    float m_rate;
    int m_sources[4];
    bool m_isLinkOwner;
    bool m_isLinked;
    bool m_finished;
    bool m_tracking;
    bool m_paused;
    u8 pad16d[0x170 - 0x16D];
};

class Thing_Tracer : public Thing_Base
{
public:
    Thing_Tracer() {}
    virtual bool IsOfType(u32 id);
    virtual u32 GetTypeID();
    static TypeRegistrationObject m_TypeID;
    virtual u32 GetWorldTileType() { return (u32)-1; }
    virtual Script_Physical_Properties* GetScriptPhysicalProperties() { return 0; }
#if defined(_WIN64)
    virtual void InvalidateRange(long long a, long long b);
#else
    virtual void InvalidateRange(long a, long b);
#endif
    virtual char Init_Internal(void* data);
    virtual void Release_Internal();
    virtual u32 GetSlaveArrays_Internal(Thing_Base** out, u32 max) { return 0; }
    virtual void Move_Internal(char a);
    virtual char Draw_Internal();
    void SetExtents(const Vector& from, const Vector& to);
    Script_Tracer* m_script;
    int m_life;
    u8 pad138[0x190 - 0x138];
    TracerNode m_nodes[32];
    TracerNode* m_tail;
    TracerNode* m_head;
    s8 m_colorStep[4];
    float m_widthStep;
    float m_width;
    u32 m_time;
    u32 m_frameTime;
    u16 m_count;
    u16 m_frame;
    int m_blendMode;
    u16 m_frameIndex;
    u8 m_maxCount;
    u8 padbb7;
    float m_steps;
    u8 m_frozen;
    u8 m_noExpire;
    u8 padbbe[0xBC0 - 0xBBE];
};

class Thing_Lightning : public Thing_Base
{
public:
    Thing_Lightning() {}
    virtual bool IsOfType(u32 id);
    virtual u32 GetTypeID();
    static TypeRegistrationObject m_TypeID;
    virtual u32 GetWorldTileType() { return (u32)-1; }
    virtual Script_Physical_Properties* GetScriptPhysicalProperties() { return 0; }
#if defined(_WIN64)
    virtual void InvalidateRange(long long a, long long b);
#else
    virtual void InvalidateRange(long a, long b);
#endif
    virtual void SlaveTransform(const Matrix* m);
    virtual char Init_Internal(void* data);
    virtual void Release_Internal();
    virtual u32 GetSlaveArrays_Internal(Thing_Base** out, u32 max) { return 0; }
    virtual void Move_Internal(char a);
    virtual void SlaveMove_Internal(Matrix* m, Vector* v, PosDataCache* c);
    virtual char Draw_Internal();

    class Branch
    {
    public:
        void Allocate(u32 count, const Color& color0, const Color& color1, float width0, float width1);
        void Free();
        void FreeChildren();
        int Draw(Gfx::TriShaded*& out, const Vector& side);
        static int Draw(Gfx::TriShaded*& out, const Vector& pos, const Vector& target, u32 n, const Vector& axis,
                        const Color& color0, const Color& color1, float width0, float width1, float spread, u8 chance,
                        bool last);
        void Generate(const Vector& from, const Vector& to, float spread, u8 chance, bool last);
        int m_count;
        float m_width0;
        float m_width1;
        Color m_color0;
        Color m_color1;
        u8 pad14[0x20 - 0x14];
        Vector m_points[33];
        Branch* m_children[32];
    };
    void GetDirectionalEndPos();
    static Branch* AllocateBranch(u32 count, const Color& color0, const Color& color1, float width0, float width1);
    void GetTargetEndPos();
    static u16 mDefaultTexture;
    static Branch mBranches[64];
    Vector m_endPos;
    Script_Lightning* m_script;
    Vector* m_target;
    Branch* m_branch;
    int m_regenerateTimer;
    int m_targetTimer;
    int m_lifeTimer;
    u8 pad158[0x160 - 0x158];
};

class WildCardState : public Motion
{
public:
    WildCardState() {}
    s16 m_count;
    u16 m_102;
    int m_timer;
    float m_blend;
    float m_roll;
    Script_Item* m_item;
    u32 m_fireTime;
    u32 m_stepTime;
    u8 pad11c[0x120 - 0x11C];
};
class Thing_WildCard : public Thing_Base
{
public:
    Thing_WildCard() {}
    virtual bool IsOfType(u32 id);
    virtual u32 GetTypeID();
    static TypeRegistrationObject m_TypeID;
    virtual u32 GetWorldTileType() { return (u32)-1; }
    virtual Script_Physical_Properties* GetScriptPhysicalProperties() { return 0; }
#if defined(_WIN64)
    virtual void InvalidateRange(long long a, long long b);
#else
    virtual void InvalidateRange(long a, long b);
#endif
    virtual char Init_Internal(void* data);
    virtual void Release_Internal();
    virtual u32 GetSlaveArrays_Internal(Thing_Base** out, u32 max) { return 0; }
    virtual void PreMove_Internal(char a);
    virtual void Move_Internal(char a);
    virtual void SlaveMove_Internal(Matrix* m, Vector* v, PosDataCache* c);
    virtual char Draw_Internal();
    void Add(Script_Item* item, unsigned int count);
    void TurretControls();
    void Upgrade(int delta, Script_Item* item);
    void Jettison(u8 slot);
    void WildcardState_Heartbeat(Player_Base* player, WildCardState* state, Matrix* m, Vector* pos);
    void JettisonAll();
    void JettisonItem(Script_Item* item);
    bool GetButtonPress(WildcardButton button) const;
    bool GetButtonHeld(WildcardButton button) const;
    WildCardState m_states[12];
    int m_level[12];
    u8 m_current;
    u8 padee1;
    u8 m_noFire;
    u8 padee3[0xEE8 - 0xEE3];
    Thing_Base* m_target;
    float m_targetDist;
    u32 m_ef0;
    u8 m_ef4;
    u8 m_altButtons;
    u8 padef6[0xF00 - 0xEF6];
};

#endif
