#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/Thing_SoundSequence.h"
#include "pmr/TimeHandler.h"
#include "pmr/ThingManager_Process.h"
#include <math.h>
#pragma intrinsic(sqrt)

extern "C" int _stricmp(const char* a, const char* b);
extern "C" u32 RandomAdd_s32(u32 lo, u32 hi);
extern "C" float RandomAdd(float lo, float hi);

class Matrix;
class CVec3 { public: float x, y, z; void Normalize(); };
class __declspec(align(16)) Vector : public CVec3
{
public:
    float w;
    Vector() {}
#if defined(_MSC_VER) && !defined(__clang__)
    Vector(float x_, float y_, float z_, float w_) { Set(x_, y_, z_, w_); }
#else
    Vector(float x_, float y_, float z_, float w_);
#endif
    Vector& operator=(const Vector& o);
    Vector& SetIdentity();
    void Add(const Vector& o);
    void TransformOrientation(const Vector& v, const Matrix& m);
    void SetScaled(const Vector& v, float s) { x = v.x * s; y = v.y * s; z = v.z * s; }
    float Length();
    float DistanceSquared(const Vector& o);
    void Set(float x_, float y_, float z_, float w_);
};
#if defined(_MSC_VER)
class Matrix
#else
class alignas(16) Matrix
#endif
{
public:
    Vector m_r[3];
    Vector m_pos;
    Vector& Pos() { return m_pos; }
    void FromQuaternion_(const Vector& q, float scale);
    void SetRotation(const Vector& q) { FromQuaternion_(q, 1.0f); }
    void SetIdentity();
};
void RandomNumberGenerator_GetRandomVector(Vector* out);
class Quaternion;
class Quaternion_Base { public: static Quaternion m_identity; };
class Vector_Base { public: static Vector m_zero; };

class Vec2
{
public:
    float x, y;
    Vec2() {}
    Vec2(const Vec2& o) { *(u32*)&x = *(u32*)&o.x; *(u32*)&y = *(u32*)&o.y; }
};
struct RangeF { float lo, hi; float Rand() const { return RandomAdd(lo, hi); } };
struct RangeU { u32 lo, hi; u32 Rand() const { return RandomAdd_s32(lo, hi); } };

struct SeqEvent
{
    u32 m_kind;
    void* m_a;
    void* m_b;
    u32 m_c;
    u32 Kind() const { return m_kind; } void* Def() const { return m_a; } void* Arg() const { return m_b; } u32 Value() const { return m_c; }
};
struct SeqEventP { SeqEvent* p; };
struct SeqList { u32 m_count; SeqEventP m_items; SeqEventP Items() const { return m_items; } u32 Count() const { return m_count; } };

struct EmitterDesc
{
    RangeU m_count;
    RangeF m_speed;
    RangeF m_spin;
    RangeF m_inherit;
    RangeF m_life;
};
// m_b of the placed events: where relative to the runner
struct PlaceDesc
{
    u8 m_identity;
    u8 m_random;
    u8 pad2[2];
    RangeF* m_range;
    bool IsIdentity() const { return m_identity == 1; } bool IsRandom() const { return m_random != 0; } RangeF* Range() const { return m_range; }
};

#if defined(_MSC_VER)
struct MsgHead { u32 m_sender; u32 m_4; u32 m_8; u32 m_c; void Set(u32 id) { m_sender = id; m_4 = 0; } };
#else
struct MsgHead { u32 m_sender; u32 pad4; __w64 unsigned int m_4; void Set(u32 id) { m_sender = id; m_4 = 0; } };
#endif

struct ParticleDef { u8 m_shape2; u8 pad1[PMR_VIEW_SIZE(0xF, 0x17)]; float m_10; };
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || __builtin_offsetof(ParticleDef, m_10) == 0x18, "ParticleDef: Script_Particle::m_range natively");
#endif
class Particles_Process
{
public:
#if defined(_MSC_VER)
    void AddParticle(Vector* pos, Vector* vel, Vector* spin, Vector* rot, ParticleDef* def, float scale, int flag);
#else
    void AddParticle(Vector* pos, Vector* vel, Vector* spin, Vector* rot, ParticleDef* def, float scale, float flag);
#endif
};

struct ProjDef { u8 m_0; };
struct ProjMsg
{
    MsgHead h;
    Vector m_pos;
    Vector m_vel;
    float m_life;
    u32 pad34[3];
    Vector m_rot;
    ProjDef* m_def;
    void* m_owner;
    u8 m_flag;
    u32 m_5c;
};
class Thing_Projectile { public: static void CreateNewProjectile(Thing_Base* from, ProjMsg* msg); };

struct Msg3
{
    MsgHead h;
    Vector m_pos;
    Vector m_rot;
    Vector m_vel;
    Vector m_40;
    void* m_def;
    void* m_owner;
    float m_58;
    float m_5c;
    u32 m_60;
    u8 m_flag;
};
struct Msg4
{
    MsgHead h;
    Vector m_pos;
    Vector m_rot;
    Vector m_vel;
    void* m_def;
    void* m_owner;
    u32 m_48;
};
#if defined(_MSC_VER)
typedef MsgHead MsgHead1f;
#else
struct MsgHead1f { u32 m_sender; u32 pad4; __w64 unsigned int m_4; u32 m_8, m_c; void Set(u32 id) { m_sender = id; m_4 = 0; } };
#endif
struct Msg1f        // NewCritterData
{
    MsgHead1f h;
    Vector m_pos;
    Vector m_rot;
    Vector m_vel;
    void* m_def;
    void* m_owner;
    u8 m_flag;
};
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(Msg1f, m_pos) == 0x20 && __builtin_offsetof(Msg1f, m_def) == 0x50 && __builtin_offsetof(Msg1f, m_flag) == 0x60), "Msg1f: NewCritterData's native layout");
#endif
struct ThingDef { u8 pad0[PMR_VIEW_SIZE(0x18, 0x30)]; float m_18; };
struct SpawnMsg
{
    MsgHead h;
    Vector m_pos;
    Vector m_vel;
    Vector m_30;
    Vector m_rot;
    void* m_def;
    u32 m_54;
    float m_58;
    u32 m_5c;
    u32 m_60;
    u32 m_64;
    __w64 unsigned int m_68;
    u32 m_6c;
    char m_name[16];
};
#if !defined(_MSC_VER) && defined(__LP64__)
static_assert(sizeof(MsgHead) == 0x10 && __builtin_offsetof(MsgHead, m_4) == 8, "ThingInitHeader natively");
static_assert(__builtin_offsetof(ProjMsg, m_def) == 0x50 && __builtin_offsetof(ProjMsg, m_owner) == 0x58 && __builtin_offsetof(ProjMsg, m_5c) == 0x64, "NewProjectileData natively");
static_assert(__builtin_offsetof(Msg3, m_def) == 0x50 && __builtin_offsetof(Msg3, m_58) == 0x60 && __builtin_offsetof(Msg3, m_flag) == 0x6C, "EventSequence_InitData natively");
static_assert(__builtin_offsetof(Msg4, m_def) == 0x40 && __builtin_offsetof(Msg4, m_48) == 0x50, "Emitter_InitData natively");
static_assert(__builtin_offsetof(SpawnMsg, m_def) == 0x50 && __builtin_offsetof(SpawnMsg, m_54) == 0x58 && __builtin_offsetof(SpawnMsg, m_64) == 0x68
              && __builtin_offsetof(SpawnMsg, m_68) == 0x70 && __builtin_offsetof(SpawnMsg, m_name) == 0x7C, "Thing_Destructible_InitData natively");
#endif
struct DebrisItem { u8 pad0[PMR_VIEW_SIZE(0x1C, 0x2C)]; float m_scale; };
struct DebrisMsg
{
    MsgHead h;
    Vector m_pos;
    Vector m_rot;
    Vector m_axis;
    Vector m_vel;
    float m_life;
    DebrisItem* m_item;
    u32 m_58;
    u32 m_5c;
    u32 m_60;
};
struct DebrisDef   // event 15
{
    u32 m_count;
    DebrisItem** m_items;
    u8 m_scaled;
    u8 m_always;
    u8 m_percent;
    u8 padb;
    float m_scale;
    RangeU m_10;
    RangeF m_spin;
    u32 m_20;
    u32 m_24;
};
struct PieceRec
{
    DebrisItem* m_item;
    RangeF m_spin;
    float m_c;
    Vector m_off;
    u32 m_20;
    __w64 unsigned int pad24;
    float m_scale;
    u32 pad2c;
};
struct PieceRecP { PieceRec* p; };
struct PieceDef
{
    u32 m_count;
    PieceRecP m_items;
    u8 m_percent;
    u8 m_centre;
    u8 m_scaled;
    u8 m_done;
    float m_jitter;
    float m_scale;
    int m_14;
    int m_18;
};
#if !defined(_MSC_VER) && defined(__LP64__)
static_assert(sizeof(PieceRec) == 0x50 && __builtin_offsetof(PieceRec, m_off) == 0x20 && __builtin_offsetof(PieceRec, m_20) == 0x30
              && __builtin_offsetof(PieceRec, pad24) == 0x38 && __builtin_offsetof(PieceRec, m_scale) == 0x40, "PieceRec natively");
static_assert(sizeof(PieceDef) == 0x28 && __builtin_offsetof(PieceDef, m_items) == 8 && __builtin_offsetof(PieceDef, m_jitter) == 0x14
              && __builtin_offsetof(PieceDef, m_18) == 0x20, "PieceDef natively");
#endif
struct Msg19
{
    MsgHead h;
    Vector m_rot;
    Vector m_pos;
    u32 m_30, m_34, m_38, m_3c;
    void* m_def;
    u32 m_44;
    u8 m_48;
    u32 m_4c;
    u32 m_50;
    u32 m_54;
};

class Thing_Base
{
public:
    virtual void V0(); virtual void V1();
    virtual Matrix* GetXform();
    virtual void V3(); virtual void V4(); virtual void V5(); virtual void V6(); virtual void V7();
    virtual void V8();
#if !defined(_MSC_VER)
    virtual ~Thing_Base();
#endif
    virtual void V9(); virtual void V10(); virtual void V11(); virtual void V12();
    virtual void V13(); virtual void V14(); virtual void V15(); virtual void V16(); virtual void V17();
    virtual void V18(); virtual void V19(); virtual void V20(); virtual void V21();
    virtual short IsAlive(int a);
    u8 pad10[PMR_VIEW_SIZE(0x1C - 0x4, 0x30)];
    Thing_Base* m_next;
    u8 pad20[PMR_VIEW_SIZE(8, 0x10)];
    void* m_owner;
    u8 pad2c[4];
    u8 m_flags;
    u8 pad31[PMR_VIEW_SIZE(3 + 0x1C, 0x23)];
    u8 m_50[4];
#if defined(_MSC_VER)
    void InitAllSlavesNow(u32 h, int v);
#else
    void InitAllSlavesNow(class Script_Slave_ARRAY* slaves, u8 mode);
#endif
};

struct Owner { u8 pad0[PMR_VIEW_SIZE(0x48, 0x70)]; u32 m_flags; u8 pad4c[8]; volatile u32 m_54; u32 Slot() const { return m_54; } bool TestFlag(int bit) { return ((m_flags >> bit) & 1) != 0; } };

struct Falloff { float x, y; u32 m_8[5]; };
struct BlastDef
{
    u8 m_0, m_1, m_2, m_3;
    u8 pad4[PMR_VIEW_SIZE(0x20, 0x44)];
    RangeF* m_range;
    u8 m_28;
};
#if !defined(_MSC_VER) && defined(__LP64__)
static_assert(__builtin_offsetof(BlastDef, m_range) == 0x48 && __builtin_offsetof(BlastDef, m_28) == 0x50, "Script_Blast natively");
#endif
void Blast_Action(void* self, BlastDef* def, Vector* pos, Owner* owner);
class ViewManager_Process { public: u8 pad0[PMR_VIEWMANAGER_PLAYERMODE]; u32 m_mode; void AddCameraShake(Vector* pos, BlastDef* def); };
class ForceFeedback_Process { public: void Play(BlastDef* def, Vector* pos); };
#if defined(_MSC_VER)
class Flashes_Process { public: void AddFlash(BlastDef* def, float share, Vector* pos, int a); };
class Lights_Process { public: void AddLight(void* def, Vector* pos, int a); };
#else
class Flashes_Process { public: void AddFlash(BlastDef* def, float share, Vector* pos, const Vector* a); };
class Lights_Process { public: void AddLight(void* def, Vector* pos, const Vector* a); };
#endif

struct SoundDef
{
    u32 m_id;
    u8 m_stream;
    u8 m_5, m_6, m_7;
    float* m_8;
    u32 padc;
    float m_vol;
    RangeF m_pitch;
};
struct Sound3D { float m_0; float m_4; u8 m_8; u8 m_9; };
class SoundManager
{
public:
    int PlayAudioSample(u32 id, int vol, int pitch, u32 a, u8 b);
    void SetAudioSample(int h, int what, int v);
    int CreateSoundSource(u32 a, u8 b);
    void SetSoundSource(int h, int what, void* v);
    void PlaySoundSource(int h);
};

struct VarRec { u32 m_id; char* m_name; u8 pad8[PMR_VIEW_SIZE(0x18, 0x20)]; float m_value; };   // TACScript_Variable (m_params is a pointer)
struct VarList { u32 m_count; VarRec** m_items; u32 Count() const { return m_count; } VarRec* At(u32 i) const { return m_items[i]; } };
struct VarOp
{
    u8 m_by;
    u8 m_op;
    u8 pad2[2];
    float m_id;
    char* m_name;
    int m_index;
    float m_value;
};
struct Holder2c { u8 pad0[PMR_VIEW_SIZE(0x18, 0x30)]; VarList* m_vars; };
struct Holder_e8 { u8 pad0[PMR_WORLD_DATA]; Holder2c* m_2c; };

class Script_Interface;
class InterfaceManager_Process
{
public:
    void ReleaseInterface(Script_Interface* iface);
#if defined(_MSC_VER)
    void InterfacePlay(Script_Interface* iface, u8 flag, __w64 unsigned int time, Vec2 pos, Owner* owner);
#else
    void InterfacePlay(Script_Interface* iface, u32 flag, __w64 unsigned int time, Vec2 pos, Owner* owner)
        PMR_NATIVE_SYMBOL("_ZN27InterfaceManager_Process_1313InterfacePlayEyjy12C457330_Pairy");
#endif
};

struct HudOp
{
    u8 m_perOwner;
    u8 m_hide;
    u8 m_flag;
    u8 pad3;
    Script_Interface* m_one;
    Script_Interface* m_two;
    Script_Interface* m_four;
    __w64 unsigned int m_time;
    bool HideFirst() const { return m_hide != 0; } bool PerOwner() const { return m_perOwner != 0; }
};
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(HudOp, m_one) == 8 && __builtin_offsetof(HudOp, m_time) == 0x20),
              "HudOp: pmr/PackRecords_Thing.h Script_EventHudOp natively");
#endif
struct Holder_bc { u8 pad0[PMR_VIEW_SIZE(0x24, 0x30)]; InterfaceManager_Process* volatile m_hud; };   // Players_Process::m_interface

class Thing_EventSequence;
class ThingManager_Process_Get : public ThingManager_Process
{
public:
    Particles_Process* Particles() const { return m_pParticles; } Lights_Process* E0() const { return m_pLights; } SoundManager* Sound() const { return (SoundManager*)m_pSoundManager; } ViewManager_Process* Camera() const { return m_pViewManager; } Flashes_Process* Fc() const { return m_pFlashes; } ForceFeedback_Process* F4() const { return m_pForceFeedback; } Thing_Base* Things() const { return m_activeList.m_pLast; } Holder_bc* Bc() const { return (Holder_bc*)m_pPlayers; } Holder_e8* E8() const { return (Holder_e8*)m_pWorld; }
};

class Thing_EventSequence
{
public:
    virtual void V0();
    virtual void V1();
    virtual Matrix* GetXform();
    virtual Vector* GetVelocity();
    virtual void P4(); virtual void P5(); virtual void P6(); virtual void P7(); virtual void P8();
#if !defined(_MSC_VER)
    virtual ~Thing_EventSequence();
#endif
    virtual void P9();
    virtual void P10(); virtual void P11(); virtual void P12(); virtual void P13(); virtual void P14(); virtual void P15();
    virtual void P16(); virtual void P17(); virtual void P18(); virtual void P19(); virtual void P20(); virtual void P21();
    virtual void P22(); virtual void P23(); virtual void P24(); virtual void P25(); virtual void P26(); virtual void P27();
    virtual void P28(); virtual void P29(); virtual void P30(); virtual void P31(); virtual void P32(); virtual void P33();
    virtual void P34(); virtual void P35(); virtual void P36(); virtual void P37(); virtual void P38(); virtual void P39();
    virtual void P40(); virtual void P41(); virtual void P42(); virtual void P43(); virtual void P44(); virtual void P45();
    virtual void P46(); virtual void P47(); virtual void P48(); virtual void P49(); virtual void P50(); virtual void P51();
    virtual void P52(); virtual void P53(); virtual void P54(); virtual void P55(); virtual void P56(); virtual void P57();
    virtual void P58(); virtual void P59(); virtual void P60(); virtual void P61(); virtual void P62(); virtual void P63();
    virtual void P64(); virtual void P65(); virtual void P66(); virtual void P67(); virtual void P68(); virtual void P69();
    virtual void P70(); virtual void P71(); virtual void P72(); virtual void P73(); virtual void P74(); virtual void P75();
    virtual void P76(); virtual void P77(); virtual void P78(); virtual void P79(); virtual void P80();
#if !defined(_MSC_VER)
    virtual bool IsOfType(u32 id); virtual u32 GetTypeID();
#endif
    virtual void OnEvent(SeqEvent* ev, float scale);
    u8 pad10[PMR_VIEW_SIZE(0x18 - 0x10, 0x28)];
    ThingManager_Process_Get* m_world;
    u8 pad1c[PMR_VIEW_SIZE(0x28 - 0x1C, 0x18)];
    Owner* m_owner;
    u8 pad2c[4];
    u32 m_flags;
    u32 m_id;
    u8 pad38[PMR_VIEW_SIZE(0xA0 - 0x38, 0x7C)];
    Vector m_rot;
    u8 padb0[0x120 - 0xB0];
    Thing_Base* m_120;
    u8 pad124[PMR_VIEW_SIZE(0xC, 0x18)];
    Vector m_130;
    SeqList* m_seq;
    u32 m_index;
    u32 m_loopStart;
    u32 m_loopCount;
    u32 m_wait;
    u32 m_randCount;
    u32 m_randFirst;
    u32 m_randSpan;
    u32 m_160;
    u32 pad164;
    float m_speedScale;
    u8 m_randState;

    bool TestFlag(int bit) { return ((m_flags >> bit) & 1) != 0; }
    Owner* GetOwner() const { return m_owner; }
    ThingManager_Process_Get* GetWorld() const { return m_world; } Vector& Rot() { return m_rot; } u32 GetId() const { return m_id; } Thing_Base* From() const { return m_120; }
    bool InCameraRange(float dist, bool* visible);
    void EventSeq_Advanced_GetInitData(EmitterDesc* desc, Vector* vel, Vector* pos, Vector* rot, Vector* spin);
    void Advanced_GetInitData_NonDirectional(EmitterDesc* desc, Vector* vel, Vector* pos, Vector* rot, Vector* spin);
    void Release();
    virtual void Move_Internal(char paused);
};
PMR_OFFSET(Thing_EventSequence, m_rot, 0xA0);
PMR_OFFSET(Thing_EventSequence, m_seq, 0x140);
PMR_OFFSET(Thing_EventSequence, m_randState, 0x16C);

// FUNCTION: PMR 0x0047FBF0 // PSP: Thing_EventSequence::Move_Internal(char) // STANDIN: volatile Owner::m_54 / Holder::m_hud, float pun, dead flag
void Thing_EventSequence::Move_Internal(char paused)
{
    if (paused)
        return;
    float scale = 1.0f;
    u32 dt;
    if (m_speedScale != 0.0f) {
        scale = GetVelocity()->Length() * m_speedScale + 1.0f;
        dt = (int)(g_fDeltaTimeMS * scale);
    } else {
        dt = g_iDeltaTimeMS;
    }
    if (m_seq) {
        for (;;) {
            if (m_wait > 0) {
                if (dt <= m_wait) {
                    m_wait -= dt;
                    return;
                }
                dt -= m_wait;
                m_wait = 0;
            }
            SeqList* seq = m_seq;
            u32 idx = m_index;
            if (idx >= seq->Count())
                break;
            SeqEvent* ev = &m_seq->m_items.p[m_index];
            switch (ev->Kind()) {
            case 0x20: {
                if (GetWorld()) {
                    Holder_e8* h = GetWorld()->E8();
                    if (h) {
                        Holder2c* h2 = h->m_2c;
                        if (h2) {
                            VarList* vars = h2->m_vars;
                            if (vars) {
                                VarOp* op = (VarOp*)ev->Arg();
                                for (u32 i = 0; i < vars->Count(); i++) {
                                    if (op->m_index != -1)
                                        break;
                                    VarRec* v = vars->At(i);
                                    if (op->m_by == 2) {
                                        if (op->m_name && v && v->m_name && _stricmp(op->m_name, v->m_name) == 0)
                                            op->m_index = i;
                                    } else if (op->m_by == 1) {
                                        if (v && op->m_id == (float)v->m_id)
                                            op->m_index = i;
                                    }
                                }
                                if (op->m_index > -1) {
                                    VarRec* v = vars->At(op->m_index);
                                    switch (op->m_op) {
                                    case 4:
                                        v->m_value = op->m_value;
                                        break;
                                    case 0:
                                        v->m_value += op->m_value;
                                        break;
                                    case 1:
                                        v->m_value -= op->m_value;
                                        break;
                                    case 2:
                                        v->m_value *= op->m_value;
                                        break;
                                    case 6:
                                        v->m_value = 1.0f;
                                        break;
                                    case 7:
                                        v->m_value = 0.0f;
                                        break;
                                    case 3:
                                        if (op->m_value != 0.0f)
                                            v->m_value /= op->m_value;
                                        break;
                                    }
                                }
                            }
                        }
                    }
                }
                break;
            }
            case 0x22: {
                ThingManager_Process_Get* w = GetWorld();
                if (w) {
                    if (w->Camera()) {
                        if (w->Bc() && w->Bc()->m_hud) {
                            InterfaceManager_Process* hud = w->Bc()->m_hud;
                            HudOp* op = (HudOp*)ev->Arg();
                            Vec2 pos;
                            pos.x = 0.0f;
                            pos.y = 0.0f;
                            int mode = 1;
                            switch (w->Camera()->m_mode) {
                            case 1: mode = 1; break;
                            case 2:
                            case 3: mode = 2; break;
                            case 4: mode = 3; break;
                            case 5: mode = 4; break;
                            }
                            if (op->PerOwner() && GetOwner()) {
                                switch (mode) {
                                case 1:
                                    if (GetOwner()->Slot() == 1 && op->m_one) {
                                        if (op->HideFirst())
                                            hud->ReleaseInterface(op->m_one);
                                        hud->InterfacePlay(op->m_one, op->m_flag, op->m_time, pos, GetOwner());
                                    }
                                    break;
                                case 2:
                                    if (op->m_two && GetOwner()->Slot() >= 1 && GetOwner()->Slot() <= 2) {
                                        if (op->HideFirst())
                                            hud->ReleaseInterface(op->m_two);
                                        if (GetOwner()->Slot() == 1) {
                                            hud->InterfacePlay(op->m_two, op->m_flag, op->m_time, pos, GetOwner());
                                        } else {
                                            pos.y = 240.0f;
                                            hud->InterfacePlay(op->m_two, op->m_flag, op->m_time, pos, GetOwner());
                                        }
                                    }
                                    break;
                                case 3:
                                case 4:
                                    if (op->m_four && GetOwner()->Slot() >= 1 && GetOwner()->Slot() <= 4) {
                                        if (op->HideFirst())
                                            hud->ReleaseInterface(op->m_four);
                                        if (GetOwner()->Slot() == 1) {
                                            hud->InterfacePlay(op->m_four, op->m_flag, op->m_time, pos, GetOwner());
                                        } else if (GetOwner()->Slot() == 2) {
                                            pos.x = 320.0f;
                                            hud->InterfacePlay(op->m_four, op->m_flag, op->m_time, pos, GetOwner());
                                        } else if (GetOwner()->Slot() == 3) {
                                            pos.y = 240.0f;
                                            hud->InterfacePlay(op->m_four, op->m_flag, op->m_time, pos, GetOwner());
                                        } else if (GetOwner()->Slot() == 4) {
                                            pos.x = 320.0f;
                                            pos.y = 240.0f;
                                            hud->InterfacePlay(op->m_four, op->m_flag, op->m_time, pos, GetOwner());
                                        }
                                    }
                                    break;
                                }
                            } else if (mode == 1) {
                                if (op->m_one) {
                                    if (op->HideFirst())
                                        hud->ReleaseInterface(op->m_one);
                                    hud->InterfacePlay(op->m_one, op->m_flag, op->m_time, pos, GetOwner());
                                }
                            } else if (mode == 2) {
                                if (op->m_one) {
                                    if (op->HideFirst())
                                        hud->ReleaseInterface(op->m_two);
                                    hud->InterfacePlay(op->m_two, op->m_flag, op->m_time, pos, GetOwner());
                                    pos.y = 240.0f;
                                    hud->InterfacePlay(op->m_two, op->m_flag, op->m_time, pos, GetOwner());
                                }
                            } else if (mode == 3) {
                                if (op->m_one) {
                                    if (op->HideFirst())
                                        hud->ReleaseInterface(op->m_four);
                                    hud->InterfacePlay(op->m_four, op->m_flag, op->m_time, pos, GetOwner());
                                    pos.x = 320.0f;
                                    hud->InterfacePlay(op->m_four, op->m_flag, op->m_time, pos, GetOwner());
                                    pos.y = 240.0f;
                                    pos.x = 0.0f;
                                    hud->InterfacePlay(op->m_four, op->m_flag, op->m_time, pos, GetOwner());
                                }
                            } else if (mode == 4) {
                                if (op->m_one) {
                                    if (op->HideFirst())
                                        hud->ReleaseInterface(op->m_four);
                                    hud->InterfacePlay(op->m_four, op->m_flag, op->m_time, pos, GetOwner());
                                    pos.x = 320.0f;
                                    hud->InterfacePlay(op->m_four, op->m_flag, op->m_time, pos, GetOwner());
                                    pos.y = 240.0f;
                                    hud->InterfacePlay(op->m_four, op->m_flag, op->m_time, pos, GetOwner());
                                    pos.x = 0.0f;
                                    hud->InterfacePlay(op->m_four, op->m_flag, op->m_time, pos, GetOwner());
                                }
                            }
                        }
                    }
                }
                break;
            }
            case 1: {
                if (GetWorld()->Particles()) {
                    ParticleDef* def = (ParticleDef*)ev->Def();
                    if (def) {
                        Vector vel(0.0f, 0.0f, 0.0f, 1.0f);
                        Vector pos;
                        Vector rot;
                        Vector spin;
                        rot = ((Vector&)Quaternion_Base::m_identity);
                        EmitterDesc* desc = (EmitterDesc*)m_seq->m_items.p[m_index].m_b;
                        u32 n = desc->m_count.Rand();
#if defined(_MSC_VER) && !defined(__clang__)
                        bool* visible;
                        {
                            bool flag;
                            visible = &flag;
                        }
#else
                        bool flag;
                        bool* visible = &flag;
#endif
                        if (InCameraRange(def->m_10, visible)) {
                            GetXform()->SetRotation(Rot());
                            u32 cnt = (n == 0) ? 1 : n;
                            for (u32 i = 0; i < cnt; i++) {
                                if (!def->m_shape2)
                                    EventSeq_Advanced_GetInitData(desc, &vel, &pos, &rot, &spin);
                                else
                                    Advanced_GetInitData_NonDirectional(desc, &vel, &pos, &rot, &spin);
                                vel.x *= 0.001f;
                                vel.y *= 0.001f;
                                vel.z *= 0.001f;
                                spin.x *= 0.001f;
                                spin.y *= 0.001f;
                                spin.z *= 0.001f;
                                spin.y += desc->m_life.Rand() * 9.6667e-07f;
                                GetWorld()->Particles()->AddParticle(&pos, &vel, &spin, &rot, def, scale, 0);
                            }
                        }
                    }
                }
                break;
            }
            case 2: {
                ProjDef* def = (ProjDef*)ev->Def();
                const bool& has = def != 0;
                if (has && (!TestFlag(27) || !def->m_0)) {
                    EmitterDesc* desc = (EmitterDesc*)seq->m_items.p[idx].m_b;
                    u32 n = desc->m_count.Rand();
                    ProjMsg msg;
                    Vector spin;
                    msg.m_def = def;
                    msg.m_owner = GetOwner();
                    msg.m_flag = TestFlag(27);
                    msg.m_5c = m_160;
                    GetXform()->SetRotation(Rot());
                    if (n == 0)
                        n = 1;
                    for (u32 i = 0; i < n; i++) {
                        EventSeq_Advanced_GetInitData(desc, &msg.m_vel, &msg.m_pos, &msg.m_rot, &spin);
                        msg.m_life = (desc->m_life.Rand());
                        msg.h.Set(GetId());
                        Thing_Projectile::CreateNewProjectile(From(), &msg);
                    }
                }
                break;
            }
            case 3: {
                void* def = ev->Def();
                if (def) {
                    EmitterDesc* desc = (EmitterDesc*)seq->m_items.p[idx].m_b;
                    u32 n = desc->m_count.Rand();
                    GetXform()->SetRotation(Rot());
                    Msg3 msg;
                    Vector spin;
                    msg.m_owner = GetOwner();
                    msg.m_58 = 0.0f;
                    msg.m_5c = 0.0f;
                    msg.m_def = def;
                    msg.m_40.SetIdentity();
                    msg.m_flag = TestFlag(27);
                    if (n == 0)
                        n = 1;
                    for (u32 i = 0; i < n; i++) {
                        EventSeq_Advanced_GetInitData(desc, &msg.m_vel, &msg.m_pos, &msg.m_rot, &spin);
                        msg.h.Set(GetId());
                        GetWorld()->CreateThing(From(), 0x129960A0, &msg);
                    }
                }
                break;
            }
            case 4: {
                void* def = ev->Def();
                if (def) {
                    EmitterDesc* desc = (EmitterDesc*)seq->m_items.p[idx].m_b;
                    u32 n = desc->m_count.Rand();
                    GetXform()->SetRotation(Rot());
                    if (n == 0)
                        n = 1;
                    for (u32 i = 0; i < n; i++) {
                        Msg4 msg;
                        Vector spin;
                        msg.m_def = def;
                        msg.m_48 = 0;
                        EventSeq_Advanced_GetInitData(desc, &msg.m_vel, &msg.m_pos, &msg.m_rot, &spin);
                        msg.m_owner = GetOwner();
                        msg.h.Set(GetId());
                        GetWorld()->CreateThing(From(), 0x129A491C, &msg);
                    }
                }
                break;
            }
            case 6: {
                ThingDef* def = (ThingDef*)seq->m_items.p[idx].m_a;
                if (def) {
                    Vector off(0.0f, 0.0f, 0.0f, 0.0f);
                    Vector pos;
                    Vector tmp;
                    Matrix mat;
                    SpawnMsg msg;
                    PlaceDesc* place = (PlaceDesc*)m_seq->m_items.p[m_index].m_b;
                    msg.m_6c = 0;
                    if (place->IsIdentity()) {
                        mat.SetIdentity();
                        Rot().x = 0.0f;
                        Rot().y = 0.0f;
                        Rot().z = 0.0f;
                        Rot().w = 1.0f;
                    } else {
                        mat.SetRotation(Rot());
                    }
                    pos = GetXform()->m_pos;
                    if (place->IsRandom()) {
                        RangeF* r = place->Range();
                        off.x = r[0].Rand();
                        off.y = r[1].Rand();
                        off.z = r[2].Rand();
                    }
                    tmp.TransformOrientation(off, mat);
                    pos.Add(tmp);
                    msg.m_def = def;
                    msg.m_5c = 0;
                    msg.m_60 = 0;
                    msg.m_pos = pos;
                    msg.m_rot = Rot();
                    msg.m_vel = msg.m_30.SetIdentity();
                    msg.m_68 = 0;
                    msg.m_58 = def->m_18;
                    msg.h.Set(GetId());
                    GetWorld()->CreateThing(From(), 0x129A4A7E, &msg);
                }
                break;
            }
            case 7: {
                void* def = ev->Def();
                if (def) {
                    EmitterDesc* desc = (EmitterDesc*)seq->m_items.p[idx].m_b;
                    u32 n = desc->m_count.Rand();
                    GetXform()->SetRotation(Rot());
                    SpawnMsg msg;
                    Vector spin;
                    msg.m_5c = 0;
                    msg.m_60 = 2;
                    msg.m_30 = m_130;
                    msg.m_68 = 0;
                    msg.m_6c = 0;
                    if (n == 0)
                        n = 1;
                    for (u32 i = 0; i < n; i++) {
                        msg.m_def = def;
                        msg.h.m_sender = GetId();
                        msg.m_58 = 0.0f;
                        msg.h.m_4 = 0;
                        EventSeq_Advanced_GetInitData(desc, &msg.m_vel, &msg.m_pos, &msg.m_rot, &spin);
                        GetWorld()->CreateThing(From(), 0x129B5A1D, &msg);
                    }
                }
                break;
            }
            case 15: {
                DebrisDef* def = (DebrisDef*)ev->Def();
                if (def) {
                    EmitterDesc* desc = (EmitterDesc*)seq->m_items.p[idx].m_b;
                    u32 n = desc->m_count.Rand();
                    GetXform()->SetRotation(Rot());
                    u32 cnt = (n == 0) ? 1 : n;
                    for (u32 i = 0; i < cnt; i++) {
                        DebrisMsg msg;
                        Vector spin;
                        u32 pick = RandomAdd_s32(0, def->m_count);
                        EventSeq_Advanced_GetInitData(desc, &msg.m_vel, &msg.m_pos, &msg.m_rot, &spin);
                        msg.m_item = def->m_items[pick];
                        if (msg.m_item) {
                            int pct = RandomAdd_s32(0, 100);
                            float len = msg.m_vel.Length();
                            if (len > 900.0f) {
                                len = 900.0f / len;
                                msg.m_vel.x *= len;
                                msg.m_vel.y *= len;
                                msg.m_vel.z *= len;
                            }
                            msg.m_life = desc->m_life.Rand();
                            msg.m_58 = def->m_10.Rand();
                            msg.m_5c = def->m_20;
                            msg.m_60 = 0;
                            if (def->m_always == 1 || pct < def->m_percent)
                                msg.m_60 = 1;
                            RandomNumberGenerator_GetRandomVector(&msg.m_axis);
                            msg.m_axis.w = def->m_spin.Rand() * 0.017453292f;
                            msg.m_pos.w = def->m_scale;
                            if (def->m_scaled == 1)
                                msg.m_pos.w *= msg.m_item->m_scale;
                            Thing_Base* from = From();
                            msg.h.Set(GetId());
                            Thing_Base* t = m_world->CreateThing(from, 0x129A48F7, &msg);
                            if (t)
#if defined(_MSC_VER)
                                t->InitAllSlavesNow((u32)&def->m_24, 0xFF);
#else
                                t->InitAllSlavesNow((Script_Slave_ARRAY*)&def->m_24, 0xFF);
#endif
                        }
                    }
                }
                break;
            }
            case 0x1d: {
                PieceDef* def = (PieceDef*)ev->Def();
                if (def) {
                    EmitterDesc* pieceDesc = (EmitterDesc*)seq->m_items.p[idx].m_b;
                    u32 n = pieceDesc->m_count.Rand();
                    Vector base(0.0f, 0.0f, 0.0f, 0.0f);
                    GetXform()->SetRotation(Rot());
                    if (n == 0)
                        n = 1;
                    for (u32 i = 0; i < n; i++) {
                        Vector avg;
                        Vector sum;
                        Vector jit;
                        Vector spin;
                        DebrisMsg msg;
                        avg = Vector_Base::m_zero;
                        EventSeq_Advanced_GetInitData(pieceDesc, &msg.m_vel, &base, &msg.m_rot, &spin);
                        if (def->m_centre == 1 && def->m_count != 0) {
                            sum.SetIdentity();
                            for (u32 k = 0; k < def->m_count; k++) {
                                sum.x += def->m_items.p[k].m_off.x;
                                sum.y += def->m_items.p[k].m_off.y;
                                sum.z += def->m_items.p[k].m_off.z;
                            }
                            avg.SetScaled(sum, 1.0f / (float)def->m_count);
                        }
                        for (u32 j = 0; j < def->m_count; j++) {
                            float spd = pieceDesc->m_speed.Rand();
                            def->m_items.p[j].m_off.x -= avg.x;
                            def->m_items.p[j].m_off.y -= avg.y;
                            def->m_items.p[j].m_off.z -= avg.z;
                            { Vector& o = def->m_items.p[j].m_off; msg.m_vel.TransformOrientation(o, *GetXform()); }
                            msg.m_vel.Normalize();
                            RandomNumberGenerator_GetRandomVector(&jit);
                            jit.x *= def->m_jitter;
                            jit.y *= def->m_jitter;
                            jit.z *= def->m_jitter;
                            msg.m_item = def->m_items.p[j].m_item;
                            if (msg.m_item) {
                                float inherit = pieceDesc->m_inherit.Rand();
                                msg.m_life = pieceDesc->m_life.Rand();
                                { Vector& o = def->m_items.p[j].m_off; msg.m_pos.TransformOrientation(o, *GetXform()); }
                                msg.m_rot = Rot();
                                msg.m_pos.x = base.x + msg.m_pos.x + avg.x;
                                msg.m_pos.y = base.y + msg.m_pos.y + avg.y;
                                msg.m_pos.z = base.z + msg.m_pos.z + avg.z;
                                msg.m_vel.x = (msg.m_vel.x + jit.x) * spd;
                                msg.m_vel.y = (msg.m_vel.y + jit.y) * spd;
                                msg.m_vel.z = (msg.m_vel.z + jit.z) * spd;
                                msg.m_vel.x += inherit * GetVelocity()->x;
                                msg.m_vel.y += inherit * GetVelocity()->y;
                                msg.m_vel.z += inherit * GetVelocity()->z;
                                msg.m_58 = RandomAdd_s32(def->m_14, def->m_18);
                                *(float*)&msg.m_5c = def->m_items.p[j].m_c;
                                msg.m_60 = (float)(int)msg.m_58 >= ((float)(100 - def->m_percent) * 0.01f) * (float)def->m_18 + (float)def->m_14;
                                RandomNumberGenerator_GetRandomVector(&msg.m_axis);
                                msg.m_axis.w = RandomAdd(def->m_items.p[j].m_spin.lo, def->m_items.p[j].m_spin.hi) * 0.017453292f;
                                float len = msg.m_vel.Length();
                                if (len > 900.0f) {
                                    len = 900.0f / len;
                                    msg.m_vel.x *= len;
                                    msg.m_vel.y *= len;
                                    msg.m_vel.z *= len;
                                }
                                if (!def->m_done) {
                                    def->m_items.p[j].m_scale = def->m_scale;
                                    if (def->m_scaled == 1)
                                        def->m_items.p[j].m_scale = msg.m_item->m_scale * def->m_items.p[j].m_scale;
                                }
                                msg.m_pos.w = def->m_items.p[j].m_scale;
                                msg.h.Set(GetId());
                                Thing_Base* from = From();
                                Thing_Base* t = m_world->CreateThing(from, 0x129A48F7, &msg);
                                if (t)
                                    ((ThingList*)t->m_50)->InitAllSlavesNow(m_world, t, t, (Script_Slave_ARRAY*)&def->m_items.p[j].m_20, 0xFF);
                            }
                        }
                        def->m_done = 1;

                    }
                }
                break;
            }
            case 0x19: {
                void* def = ev->Def();
                if (def) {
                    PlaceDesc* place = (PlaceDesc*)seq->m_items.p[idx].m_b;
                    Vector pos;
                    Msg19 msg;
                    pos = GetXform()->Pos();
                    if (place->IsRandom()) {
                        RangeF* r = place->Range();
                        pos.x += r[0].Rand();
                        pos.y += r[1].Rand();
                        pos.z += r[2].Rand();
                    }

                    msg.m_4c = 0;
                    msg.m_50 = 0;
                    msg.m_48 = 1;
                    msg.m_def = def;
                    msg.m_pos = pos;
                    msg.m_44 = 0;
                    msg.m_rot = Rot();
                    msg.m_30 = 0;
                    msg.m_34 = 0;
                    msg.m_38 = 0;
                    msg.h.Set(GetId());
                    GetWorld()->CreateThing(From(), 0x129B0D7B, &msg);

                }
                break;
            }
            case 8: {
                if (GetWorld()->E0()) {
                    void* def = seq->m_items.p[idx].m_a;
                    if (def) {
                        Vector off(0.0f, 0.0f, 0.0f, 0.0f);
                        Vector pos;
                        Vector tmp;
                        Matrix mat;
                        PlaceDesc* place = (PlaceDesc*)m_seq->m_items.p[m_index].m_b;
                        if (place->IsIdentity())
                            mat.SetIdentity();
                        mat.SetRotation(Rot());
                        pos = GetXform()->Pos();
                        if (place->IsRandom()) {
                            RangeF* r = place->Range();
                            off.x = r[0].Rand();
                            off.y = r[1].Rand();
                            off.z = r[2].Rand();
                        }
                        tmp.TransformOrientation(off, mat);
                        pos.Add(tmp);
                        GetWorld()->E0()->AddLight(def, &pos, 0);
                    }
                }
                break;
            }
            case 9: {
                SoundManager* snd = GetWorld()->Sound();
                if (snd) {
                    SoundDef* def = (SoundDef*)seq->m_items.p[idx].m_a;
                    if (def) {
                        if (def->m_stream == 1) {
                            float pitch = def->m_pitch.Rand();
                            int h = snd->PlayAudioSample(def->m_id, (int)(def->m_vol * 32767.0f), (int)(65536.0f * pitch), def->m_5, def->m_6);
                            if (h) {
                                float* p = def->m_8;
                                if (*p != 0.0f)
                                    snd->SetAudioSample(h, 4, (int)(*p * 32767.0f));
                            }
                        } else {
                            PlaceDesc* place = (PlaceDesc*)seq->m_items.p[idx].m_b;
                            int h = snd->CreateSoundSource(def->m_5, def->m_6);
                            if (h >= 0) {
                                u32 id = def->m_id;
                                float pitch = def->m_pitch.Rand();
                                Vector off(0.0f, 0.0f, 0.0f, 0.0f);
                                Vector vel;
                                Vector pos;
                                Vector tmp;
                                Matrix mat;
                                vel = *GetVelocity();
                                if (place->IsIdentity()) {
                                    mat.SetIdentity();
                                    vel.z = 0.0f;
                                    vel.y = 0.0f;
                                    vel.x = 0.0f;
                                }
                                mat.SetRotation(Rot());
                                pos = GetXform()->Pos();
                                if (place->IsRandom()) {
                                    RangeF* r = place->Range();
                                    off.x = r[0].Rand();
                                    off.y = r[1].Rand();
                                    off.z = r[2].Rand();
                                }
                                tmp.TransformOrientation(off, mat);
                                pos.Add(tmp);
                                snd->SetSoundSource(h, 8, &id);
                                snd->SetSoundSource(h, 5, &pos);
                                snd->SetSoundSource(h, 6, &vel);
                                snd->SetSoundSource(h, 0, &def->m_vol);
                                snd->SetSoundSource(h, 1, &pitch);
                                if (def->m_stream == 0) {
                                    u32 mode = ((Sound3D*)def->m_8)->m_9;
                                    snd->SetSoundSource(h, 12, &mode);
                                    snd->SetSoundSource(h, 2, &((Sound3D*)def->m_8)->m_0);
                                    snd->SetSoundSource(h, 3, &((Sound3D*)def->m_8)->m_4);
                                }
                                snd->PlaySoundSource(h);
                            }
                        }
                    }
                }
                break;
            }
            case 5: {
                BlastDef* def = (BlastDef*)m_seq->Items().p[m_index].m_a;
                if (def) {
                    PlaceDesc* place = (PlaceDesc*)seq->m_items.p[idx].m_b;
                    Vector off(0.0f, 0.0f, 0.0f, 0.0f);
                    Vector pos;
                    Vector tmp;
                    Matrix mat;
                    if (place->IsIdentity())
                        mat.SetIdentity();
                    mat.SetRotation(Rot());
                    pos = GetXform()->Pos();
                    if (place->IsRandom()) {
                        RangeF* r = place->Range();
                        off.x = r[0].Rand();
                        off.y = r[1].Rand();
                        off.z = r[2].Rand();
                    }
                    tmp.TransformOrientation(off, mat);
                    pos.Add(tmp);
                    if (def->m_0 == 1)
                        Blast_Action(this, def, &pos, GetOwner());
                    if (def->m_2 == 1)
                        GetWorld()->Camera()->AddCameraShake(&pos, def);
                    if (def->m_3 == 1 && GetWorld()->F4())
                        GetWorld()->F4()->Play(def, &pos);
                    if (def->m_1 == 1) {
                        Flashes_Process* hits = GetWorld()->Fc();
                        if (hits) {
                            Falloff r;
                            r.x = def->m_range->lo;
                            r.y = def->m_range->hi;
                            float lo2 = r.x * r.x;
                            float hi2 = r.y * r.y;
                            for (Thing_Base* t = GetWorld()->Things(); t; t = t->m_next) {
                                bool doHit = true;
                                if (t->m_owner == GetOwner()) {
                                    if (def->m_28 == 0)
                                        doHit = false;
                                } else if (def->m_28 == 2) {
                                    doHit = false;
                                }
                                if (doHit && (t->m_flags & 1) == 0 && t->IsAlive(0)) {
                                    float d = pos.DistanceSquared(t->GetXform()->Pos());
                                    if (d < hi2) {
                                        float share = 1.0f;
                                        if (d > lo2)
                                            share = (r.y - (float)sqrt(d)) / (r.y - r.x);
                                        hits->AddFlash(def, share, &pos, 0);
                                    }
                                }
                            }
                        }
                    }
                }
                break;
            }
            case 0x1a: {
                u8* def = (u8*)m_seq->Items().p[m_index].m_a;
                Owner* owner = GetOwner();
                if (def && (!owner || owner->TestFlag(7) || def[8])) {
                    PlaceDesc* place = (PlaceDesc*)seq->m_items.p[idx].m_b;
                    Vector off(0.0f, 0.0f, 0.0f, 0.0f);
                    Vector pos;
                    Vector tmp;
                    Matrix mat;
                    if (place->IsIdentity())
                        mat.SetIdentity();
                    mat.SetRotation(Rot());
                    pos = GetXform()->Pos();
                    if (place->IsRandom()) {
                        RangeF* r = place->Range();
                        off.x = r[0].Rand();
                        off.y = r[1].Rand();
                        off.z = r[2].Rand();
                    }
                    tmp.TransformOrientation(off, mat);
                    pos.Add(tmp);
                    Thing_SoundSequence_Play((ThingManager_Process*)GetWorld(), (Script_Sound_Sequence*)def, &pos, 0, (Player_Base*)owner);
                }
                break;
            }
            case 10:
                m_loopStart = idx;
                m_loopCount = seq->m_items.p[idx].m_c;
                break;
            case 11:
                if (m_loopCount) {
                    m_loopCount--;
                    m_index = m_loopStart;
                }
                break;
            case 14:
                m_wait = ev->Value();
                break;
            case 12:
{
                u32 i = idx + 1;
                m_randFirst = i;
                m_randCount = seq->m_items.p[idx].m_c;
                m_randSpan = 0;
                for (; i < m_seq->m_count; i++) {
                    if (seq->m_items.p[i].m_kind == 13)
                        break;
                    m_randSpan++;
                }
                }
                m_randState = 1;
                break;
            case 13:
                if (m_randCount > 1) {
                    m_randCount--;
                    m_randState = 1;
                }
                break;
            case 0x1f: {
                u8* def = (u8*)ev->Def();
                const bool& has = def != 0;
                if (has && (!TestFlag(27) || !def[0x7B])) {
                    EmitterDesc* desc = (EmitterDesc*)seq->m_items.p[idx].m_b;
                    u32 n = desc->m_count.Rand();
                    Msg1f msg;
                    Vector spin;
                    msg.m_def = def;
                    msg.m_owner = GetOwner();
                    msg.m_flag = TestFlag(27);
                    GetXform()->SetRotation(Rot());
                    if (n == 0)
                        n = 1;
                    for (u32 i = 0; i < n; i++) {
                        EventSeq_Advanced_GetInitData(desc, &msg.m_vel, &msg.m_pos, &msg.m_rot, &spin);
                        msg.h.Set(GetId());
                        GetWorld()->CreateThing(From(), 0x129A71C4, &msg);
                    }
                }
                break;
            }
            case 0:
            case 0x1e:
            case 0x21:
                break;
            default:
                OnEvent(ev, scale);
                break;
            }
            switch (m_randState) {
            case 0:
                m_index++;
                break;
            case 1:
                m_index = RandomAdd_s32(m_randFirst, m_randSpan);
                m_randState = 2;
                break;
            case 2:
                m_randState = 0;
                m_index = m_randSpan + m_randFirst;
                break;
            }
        }
        Release();
    }
}

#if !defined(_MSC_VER) && defined(__LP64__)
static_assert(__builtin_offsetof(DebrisMsg, m_item) == 0x58 && __builtin_offsetof(DebrisMsg, m_60) == 0x68, "Debris_InitData natively");
static_assert(__builtin_offsetof(Msg19, m_def) == 0x40 && __builtin_offsetof(Msg19, m_44) == 0x48 && __builtin_offsetof(Msg19, m_50) == 0x54, "Item_InitData natively");
#endif
