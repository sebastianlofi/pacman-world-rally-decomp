#include "pmr/types.h"
#include "pmr/CritterLayout.h"
#include "pmr/TimeHandler.h"
#include <math.h>
#include "pmr/Singleton.h"
#include "pmr/MotionView.h"

class __declspec(align(16)) Vector
{
public:
    float x, y, z, w;
    float X() const { return x; }
    float Y() const { return y; }
    float Z() const { return z; }
    Vector& operator=(const Vector& o);
    Vector& SetIdentity();
    void Normalize();
    void SetDiff(const Vector* a, const Vector* b);
    void Scale(float s);
    void SetScaled(const Vector* v, float s);
    void TransformOrientation(const void* rot, const void* xform);
    float Length();
    float LengthSq();
    float DistanceSquared(const Vector* o);
};
class __declspec(align(16)) VecWA7F0 : public Vector
{
public:
    VecWA7F0& operator=(const Vector& o) { Vector::operator=(o); return *this; }
};
struct IdA7F0 { u32 v; };
class CVec3A7F0;
bool operator!=(const CVec3A7F0& a, const CVec3A7F0& b);
extern "C" u32 TimeGetTime();

struct XformA7F0
{
    float m[8];
    Vector m_fwd;
    VecWA7F0 m_pos;
};
struct ViewInfoA7F0
{
    u32 m_index;
    u8 pad4[0xC];
    Vector m_pos;
    ViewInfoA7F0();
};
namespace Gfx { class GFX_Base { public: u32 GetAllCameraPositions(ViewInfoA7F0* out); }; }
struct PMR_VIEW_ALIGN16 HitA7F0 { u8 raw[PMR_SIZEOF_CollisionInfo]; };
#if defined(_MSC_VER)
struct BoneMatA7F0 { u8 raw[0x20]; };
#else
struct alignas(16) BoneMatA7F0 { u8 raw[0x20]; };
#endif

namespace sbi { class DistributedInterval { public: bool DoInterval(u32 id); }; }

class Thing_Critter;
class Thing_RadarBlip { public: void SetHealthRatio(float r); };
class ThingList { public: Thing_RadarBlip* GetByType(u32 hash); };
class World_Process { public: bool IsInRenderedQuadrant(const Vector* p); };
class BoneDriverA7F0 { public: void Apply(BoneMatA7F0* m, float pitch, float yaw); };
class MoverA7F0
{
public:
    virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void V3(); virtual void V4(); virtual void V5();
    virtual void V6(); virtual void V7(); virtual void V8(); virtual void V9(); virtual void V10(); virtual void V11();
    virtual void Place(IdA7F0 id, const Vector* pos);
};
class SenseA7F0
{
public:
    virtual void V0();
    virtual bool Test(int id, int a, int b);
};
class OwnerA7F0
{
public:
    virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void V3(); virtual void V4(); virtual void V5();
    virtual SenseA7F0* GetSense();
    u8 pad4[PMR_VIEW_SIZE(0x4C - 4, 0x6C)];
    u32 m_4c;
};
struct WorldA7F0
{
    u8 pad0[PMR_VIEW_SIZE(0xB8, 0xD8)];
    MoverA7F0* m_b8;
    __w64 unsigned int m_bc;
    u8 padC0[PMR_VIEW_SIZE(0xD4 - 0xC0, 0x28)];
    BoneDriverA7F0* m_d4;
    u8 padD8[PMR_VIEW_SIZE(0xE8 - 0xD8, 0x20)];
    World_Process* m_e8;
    u8 padEC[PMR_VIEW_SIZE(0x100 - 0xEC, 0x28)];
    __w64 unsigned int m_100;
    u8 pad104[PMR_VIEW_SIZE(0x120 - 0x104, 0x38)];
    OwnerA7F0* m_120;
};
struct TeamA7F0 { u8 pad0[PMR_VIEW_SIZE(0x4C, 0x74)]; u32 m_4c; };      // a Player_Base
struct Team2A7F0 { u8 pad0[PMR_VIEW_SIZE(0x4C, 0x74)]; u32 m_4c; };
struct TypeA7F0 { u8 pad0[PMR_VIEW_SIZE(0x10, 0x20)]; u32 m_hash; };   // ThingTypeData (m_type)
struct VarDefA7F0 { u8 Kind() const { return m_kind; } u8 m_kind; u8 m_wrap; u8 pad2[PMR_VIEW_SIZE(2, 0x6)]; __w64 unsigned int m_id; u8 pad8[8]; float m_min; float m_max; };
struct TimerDefA7F0 { u8 raw[PMR_VIEW_SIZE(0x18, 0x30)]; };   // Script_Cr_Timer
struct SlotDefA7F0 { u8 pad0[2]; u16 m_bone; u8 pad4[0x10]; float m_yawMin, m_yawMax, m_pitchMin, m_pitchMax; };
#if defined(_MSC_VER)
struct TrigDefA7F0 { int m_id; u8 m_on[8]; u8 m_off[8]; };
#else
struct TrigDefA7F0 { int m_id; u8 pad4[4]; u8 m_on[0x10]; u8 m_off[0x10]; };
#endif
struct DefA7F0
{
    u8 pad0[PMR_VIEW_SIZE(4, 0x8)];
    __w64 unsigned int m_4;
    u8 pad8[PMR_VIEW_SIZE(0x14 - 8, 0x10)];
    s16 m_varCount;
    u8 pad16[PMR_VIEW_SIZE(2, 0x6)];
    VarDefA7F0* m_vars;
    s16 m_timerCount;
    u8 pad1E[PMR_VIEW_SIZE(2, 0x6)];
    TimerDefA7F0* m_timers;
    u8 pad24[PMR_VIEW_SIZE(0xA8 - 0x24, 0xB8)];
    SlotDefA7F0* m_slots;
    u32 m_trigCount;
    TrigDefA7F0* m_trigs;
    u8 padB4[PMR_VIEW_SIZE(0xCC - 0xB4, 0x30)];
    float m_wakeRadius;
    VarDefA7F0* Var(int i) { return &m_vars[i]; }
};
struct MoveDefA7F0
{
    u8 pad0[PMR_VIEW_SIZE(0xD, 0x19)];
    u8 m_d;
    u8 padE;
    u8 m_mode;
    u8 pad10[PMR_VIEW_SIZE(0x10, 0x1C)];
    float* m_rate;
    void* m_24;
    u8 pad28[4];
#if defined(_MSC_VER)
    union { struct { float m_2c; float m_30, m_34; float m_38; }; float m_gain[4]; };
#else
    float m_2c; float m_30; void* m_34; float m_38;
#endif
};
struct AimInfoA7F0 { u8 pad0[PMR_VIEW_SIZE(0x20, 0x28)]; u8 m_20; u8 m_21; };
struct NodeA7F0 { u8 pad0[0x20]; Vector m_pos; };
class EntityA7F0
{
public:
    virtual void V0(); virtual void V1();
    virtual XformA7F0* GetXform();
    virtual VecWA7F0* GetVelocity();
    virtual void V4(); virtual void V5(); virtual void V6(); virtual void V7(); virtual void V8();
    PMR_THING_DTOR_SLOTS
    virtual void V9(); virtual void V10(); virtual void V11(); virtual void V12(); virtual void V13();
    virtual void V14(); virtual void V15(); virtual void V16(); virtual void V17(); virtual void V18();
    virtual void V19(); virtual void V20(); virtual void V21(); virtual void V22(); virtual void V23();
    virtual void V24(); virtual void V25(); virtual void V26(); virtual void V27(); virtual void V28();
    virtual void V29();
    virtual int GetHealth();
    virtual void SetHealth(int h, int a);
    virtual int GetMaxHealth();
    virtual void V33(); virtual void V34(); virtual void V35(); virtual void V36(); virtual void V37();
    virtual void V38(); virtual void V39(); virtual void V40(); virtual void V41(); virtual void V42();
    virtual void V43(); virtual void V44(); virtual void V45(); virtual void V46(); virtual void V47();
    virtual void V48(); virtual void V49(); virtual void V50(); virtual void V51(); virtual void V52();
    virtual void V53();
    virtual bool GetAimPoint(Thing_Critter* who, Vector* out, u32 part);
    virtual void V55(); virtual void V56(); virtual void V57(); virtual void V58(); virtual void V59();
    virtual void V60(); virtual void V61(); virtual void V62(); virtual void V63(); virtual void V64();
    virtual void V65(); virtual void V66(); virtual void V67(); virtual void V68(); virtual void V69();
    virtual void V70(); virtual void V71(); virtual void V72(); virtual void V73(); virtual void V74();
    virtual void V75(); virtual void V76(); virtual void V77(); virtual void V78(); virtual void V79();
    virtual void V80();
    PMR_THING_TYPE_SLOTS
    virtual void V81(); virtual void V82(); virtual void V83(); virtual void V84();
    virtual void V85();
    virtual int GetMoveKind();
    PMR_CVGAP16 TypeA7F0* m_type;
    u8 pad14[PMR_CPAD(0x14, 0x18)];
    WorldA7F0* m_world;
    u8 pad1C[PMR_CPAD(0x1C, 0x24)];
    Thing_Critter* m_24;
    OwnerA7F0* m_28;
    IdA7F0 m_2c;
    u32 m_flags;
    u8 pad34[PMR_CPAD(0x34, 0x50)];
    ThingList m_50;
    u8 pad51[PMR_CPAD(0x51, 0xA0)];
    Vector m_rot;
    u8 padB0[0xE0 - 0xB0];
    XformA7F0 m_e0;
    bool TestFlag(int bit) { return ((m_flags >> bit) & 1) != 0; }
    XformA7F0* Xform() { return TestFlag(2) ? &m_e0 : GetXform(); }
    XformA7F0* GetBase();
};
struct TargetA7F0
{
    u8 m_kind;
    u8 pad1[PMR_VIEW_SIZE(0x3, 0x7)];
    AimInfoA7F0* m_info;
    EntityA7F0* m_obj;
    Vector* m_aim;
    u8 pad10[0x10];
    Vector m_point;
    XformA7F0* m_xform;
    u16 m_part;
    u8 m_36;
    u8 m_37;
    u8 pad38[PMR_VIEW_SIZE(0x8, 0x14)];
};
class Motion
{
public:
    u8 pad0[PMR_MOTION_SCRIPT];
    u8* m_model;
    u8 pad14[2];
    u8 m_16;
    u8 pad17;
#if !defined(_MSC_VER)
    u8 m_time[4];
#endif
    __w64 unsigned int m_18;
    u8 pad1C[PMR_MOTION_SCALE - PMR_MOTION_BONES - sizeof(void*)];
    float m_e0;
    u8 padE4[PMR_SIZEOF_Motion - PMR_MOTION_SCALE - 4];
    void SetAlpha(float a) { m_e0 = a; m_16 &= 0x7F; }
    Thing_RadarBlip* GetSlaveByType(u32 hash);
    void ExtractBlendedKeyFrame(BoneMatA7F0* out);
    void SetTint(float r, float g, float b);
    void Update(const Vector* pos, const Vector* rot, BoneMatA7F0* bones, __w64 int a);
    void Heartbeat_FPS(int a, float rate, bool* looped);
    void BlendTriggerEvents(Thing_Critter* who, void* list, Vector* vel);
    void MoveSlaves(Vector* vel, __w64 int a);
};
struct __declspec(align(16)) SlotA7F0
{
    u8 pad0[PMR_VIEW_SIZE(0x4, 0x8)];
    u8 m_on;
    u8 pad5[7];
    float m_goal;
    float m_accel;
    float m_speed;
    float m_yaw;
    float m_pitch;
    u8 pad20[4];
    float m_yawLeft;
    float m_pitchLeft;
    u8 pad2C[PMR_VIEW_SIZE(0x24, 0x40)];
};
struct Block590A7F0 { u32 a; __w64 unsigned int b; u32 c, d; };

class Thing_Critter : public EntityA7F0
{
public:
    u8 pad120[PMR_CPAD(0x120, 0x124)];
    u32 m_124;
    u8 pad128[PMR_CPAD(0x128, 0x170)];
    TargetA7F0 m_target;
    Motion m_anim;
    Vector m_2b0;
    SlotA7F0 m_slots[2];
    NodeA7F0* m_path[28];
    s16 m_3d0, m_3d2;
    u8 pad3D4[0x3E0 - 0x3D4];
    __w64 unsigned int m_3e0;
    MoveDefA7F0* m_move;
    u8 pad3E8[4];
    u32 m_3ec, m_3f0, m_3f4;
    u32 m_3f8;
    float m_3fc;
    int m_400;
    u8 m_slotCount;
    u8 pad405[2];
    u8 m_407;
    u8 pad408[PMR_CPAD(0x408, 0x4A0)];
    float m_vars[10];
    DefA7F0* m_def;
    u8 pad4CC[4];
    union { u32 m_4d0; u8 m_4d0b[4]; };
    u8 pad4D4[4];
    u32 m_4d8, m_4dc, m_4e0;
    u32 m_4e4;
    u32 m_4e8, m_4ec;
    u8 pad4F0[4];
    union { struct { float m_4f4; float m_4f8; float m_4fc; }; float m_scale[3]; };
    u8 pad500[4];
    float m_504, m_508, m_50c, m_510;
    u8 pad514[PMR_CPAD(0x514, 0x518)];
    void* m_518;
    u8 pad51C[0x544 - 0x51C];
    float m_544;
    float m_548;
    u8 pad54C[4];
    u32 m_550;
    float m_554;
    float m_558;
    u8 pad55C[PMR_CPAD(0x55C, 0x560)];
    Vector m_560;
    Vector m_570;
    float m_580;
    u8 m_584[8];
    u8 pad58C[4];
    Block590A7F0 m_590;
    u8 pad5A0[PMR_CPAD(0x5A0, 0x7E9)];
    u8 m_7e9;
    u8 pad7EA[0x7FC - 0x7EA];
    u16 m_7fc;
    u8 pad7FE[2];
    u8 m_800;
    u8 pad801[3];
    u32 m_804;

    bool Test4D0(int bit) { return ((m_4d0 >> bit) & 1) != 0; }
    void Release();
    void UpdateTarget(TargetA7F0* t);
    void LaunchEndEvent();
    void SetCritterOffscreenState(bool on);
    bool HitsTerrainAndObjects(const Vector& from, const Vector& to, float* t, HitA7F0* hit, u8* slide);
    float CritterVariable_GetCodeVariable(__w64 unsigned int id);
    float CritterVariable_GetOperatorControlledValue(__w64 unsigned int id);
    float CritterVariable_GetTacVariable(__w64 unsigned int id);
    void UpdateHeading();
    void EvaluateTarget(AimInfoA7F0* info, TargetA7F0* t, TargetA7F0* found, int b);
    void RunAction(void* id);
    void StepTimer(TimerDefA7F0* t);
    void LaunchFuseEndEvent();
    void Advance();
    void Think();
    void SetVel(const Vector& v) { *GetVelocity() = v; }
    void DoMove_Internal();
};

// FUNCTION: PMR 0x0049A7F0 // PSP: Thing_Critter::DoMove_Internal()
void Thing_Critter::DoMove_Internal()
{
    World_Process* cull = m_world->m_e8;
    if (cull->IsInRenderedQuadrant(&GetXform()->m_pos))
        m_4d0b[2] |= 2;
    else
        m_4d0b[2] &= ~2;
    if (Test4D0(15)) {
        m_4d0 &= ~0x8000;
        return;
    }
    Vector dir;

    u32 ms = g_iDeltaTimeMS;
    float dt = g_fDeltaTimeSec;
    if (Singleton<sbi::DistributedInterval>::pSingleton->DoInterval(m_124)) {
        Thing_RadarBlip* v;
        if (m_def->m_4)
            v = m_anim.GetSlaveByType(0x129A4AB6);
        else
            v = m_50.GetByType(0x129A4AB6);
        if (v)
            v->SetHealthRatio((float)GetHealth() / (float)GetMaxHealth());
    }
    if (m_550 > ms)
        m_550 -= ms;
    else
        m_550 = 0;
    if (m_550 == 0 && (m_flags & 3) == 0 && !TestFlag(2)) {
        float best = 1.0e9f;
        bool inside = false;
        ViewInfoA7F0 views[5];
        u32 count = Singleton<Gfx::GFX_Base>::pSingleton->GetAllCameraPositions(views);
        for (u32 i = 0; i < count && !inside; i++) {
            float d = GetXform()->m_pos.DistanceSquared(&views[i].m_pos);
            if (d < best) {
                best = d;
                if (d < m_def->m_wakeRadius * m_def->m_wakeRadius)
                    inside = true;
                else
                    inside = false;
            }
        }
        if ((!Test4D0(12) && !inside) || (Test4D0(12) && inside))
            SetCritterOffscreenState(!inside);
    }
    if (Test4D0(14)) {
        SetHealth(0, 0);
        m_4d0b[1] &= ~0x40;
    } else if (m_4e4 > 0) {
        if (m_4e4 > ms)
            m_4e4 -= ms;
        else
            m_4e4 = 0;
        if (m_4e4 == 0) {
            SetHealth(0, 0);
            LaunchFuseEndEvent();
        }
    }
    if (GetHealth() > 0) {
        float f;
        if (m_554 != m_544) {
            if (m_554 < m_544) {
                m_544 = m_554;
            } else {
                f = m_544;
                m_544 = m_554;
                float t = 1.0f;
                HitA7F0 hit;
                u8 slide;
                if (HitsTerrainAndObjects(GetXform()->m_pos, GetXform()->m_fwd, &t, &hit, &slide) && t == 0.0f)
                    m_544 = f;
            }
        }
        if (TestFlag(2) && m_24 && m_24->m_type->m_hash == 0x129A71C4) {
            m_518 = m_24->m_518;
            m_590 = m_24->m_590;
        }
        if (m_4e8 > ms)
            m_4e8 -= ms;
        else
            m_4e8 = 0;
        if (m_4d0b[0] & 1) {
            m_4dc += ms;
            m_4d8 = 0;
        } else {
            m_4d8 += ms;
            m_4dc = 0;
        }
        if (Test4D0(1))
            m_4e0 += ms;
        else
            m_4e0 = 0;
        if (Test4D0(10)) {
            for (s16 i = 0; i < m_def->m_varCount; i++) {
                switch (m_def->m_vars[i].m_kind) {
                case 2:
                    m_vars[i] -= (float)ms;
                    if (m_vars[i] < m_def->m_vars[i].m_min) {
                        if (m_def->m_vars[i].m_wrap)
                            m_vars[i] = m_def->m_vars[i].m_max;
                        else
                            m_vars[i] = m_def->m_vars[i].m_min;
                    }
                    break;
                case 1:
                    m_vars[i] += (float)ms;
                    if (m_vars[i] > m_def->m_vars[i].m_max) {
                        if (m_def->m_vars[i].m_wrap)
                            m_vars[i] = m_def->m_vars[i].m_min;
                        else
                            m_vars[i] = m_def->m_vars[i].m_max;
                    }
                    break;
                case 3:
                    m_vars[i] = 0.0f;
                    if (m_world->m_bc && m_28)
                        m_vars[i] = (float)m_28->m_4c;
                    break;
                case 4:
                    if (m_world && m_world->m_100)
                        { __w64 unsigned int id = m_def->m_vars[i].m_id; m_vars[i] = CritterVariable_GetCodeVariable(id); }
                    break;
                case 5:
                    m_vars[i] = CritterVariable_GetOperatorControlledValue(m_def->m_vars[i].m_id);
                    break;
                case 6:
                    { __w64 unsigned int id = m_def->m_vars[i].m_id; m_vars[i] = CritterVariable_GetTacVariable(id); }
                    break;
                case 8:
                    m_vars[i] = 0.0f;
                    if (m_target.m_kind && m_target.m_obj && m_target.m_obj->m_28)
                        m_vars[i] = (float)((TeamA7F0*)m_target.m_obj->m_28)->m_4c;
                    break;
                }
            }
        }
        if (*(CVec3A7F0*)&m_560 != *(CVec3A7F0*)&m_570) {
            float step = (float)ms * m_580;
            if (m_560.x > m_570.x) {
                m_560.x -= step;
                if (m_560.x < m_570.x)
                    m_560.x = m_570.x;
            } else if (m_560.x < m_570.x) {
                m_560.x += step;
                if (m_560.x > m_570.x)
                    m_560.x = m_570.x;
            }
            if (m_560.y > m_570.y) {
                m_560.y -= step;
                if (m_560.y < m_570.y)
                    m_560.y = m_570.y;
            } else if (m_560.y < m_570.y) {
                m_560.y += step;
                if (m_560.y > m_570.y)
                    m_560.y = m_570.y;
            }
            if (m_560.z > m_570.z) {
                m_560.z -= step;
                if (m_560.z < m_570.z)
                    m_560.z = m_570.z;
            } else if (m_560.z < m_570.z) {
                m_560.z += step;
                if (m_560.z > m_570.z)
                    m_560.z = m_570.z;
            }
        }
        for (s16 k = 0; k < m_def->m_timerCount; k++)
            StepTimer(&m_def->m_timers[k]);
        if (m_3e0) {
            if (m_3ec > ms)
                m_3ec -= ms;
            else
                m_3ec = 0;
            if (m_3f0 > ms)
                m_3f0 -= ms;
            else
                m_3f0 = 0;
            if (m_3f4 > ms)
                m_3f4 -= ms;
            else
                m_3f4 = 0;
            TargetA7F0* tg = &m_target;
            if (tg->m_kind == 1)
                EvaluateTarget(m_target.m_info, tg, 0, 0);
            if (Test4D0(9) || m_3f0 == 0)
                Think();
            if (GetHealth() > 0 && tg->m_kind) {
                if (!TestFlag(27)) {
                    UpdateTarget(tg);
                } else {
                    tg->m_xform = 0;
                    tg->m_36 = 0;
                    tg->m_37 = 0;
                    if (tg->m_info && tg->m_obj && tg->m_info->m_20) {
                        EntityA7F0* obj = tg->m_obj;
                        u32 part = 0xFFFFFFFF;
                        if (m_800 && (m_7e9 & 4)) {
                            m_target.m_part = m_7fc;
                            m_target.m_36 = (m_7e9 >> 3) & 1;
                        }
                        if (tg->m_info->m_20 == 2)
                            *(u16*)&part = tg->m_info->m_21;
                        tg->m_xform = obj->Xform();
                        if (obj->GetAimPoint(this, &tg->m_point, part)) {
                            tg->m_aim = &tg->m_point;
                        } else {
                            tg->m_aim = &obj->GetBase()->m_pos;
                            tg->m_part = 0;
                        }
                    }
                }
                if (m_move) {
                    EntityA7F0* obj = m_target.m_obj;
                    if (m_target.m_info->m_20) {
                        if (m_target.m_37) {
                            m_4d0b[1] |= 0x20;
                            SetHealth(0, 0);
                        }
                        if (obj)
                            m_4d0b[1] |= 0x80;
                    }
                    if (m_move->m_mode == 2) {
                        if (obj) {
                            XformA7F0* x = obj->Xform();
                            if (m_target.m_info->m_20)
                                x = m_target.m_xform;
                            dir.TransformOrientation(m_move->m_24, x);
                            GetXform()->m_pos.x = dir.X() + m_target.m_aim->x;
                            GetXform()->m_pos.y = dir.Y() + m_target.m_aim->y;
                            GetXform()->m_pos.z = dir.Z() + m_target.m_aim->z;
                        } else {
                            GetXform()->m_pos = *m_target.m_aim;
                        }
                    } else if (m_target.m_info->m_20 && m_target.m_36) {
                        GetXform()->m_pos = *m_target.m_aim;
                    }
                }
            }
        }
        MoveDefA7F0* move;
        if (GetHealth() > 0 && (move = m_move) != 0) {
            if (m_50c != m_510) {
                if (m_50c < m_510) {
                    m_50c += m_4fc * move->m_38 * dt;
                    if (m_50c > m_510)
                        m_50c = m_510;
                } else {
                    m_50c -= m_4fc * move->m_38 * dt;
                    if (m_50c < m_510)
                        m_50c = m_510;
                }
            }
            if (m_504 != m_508) {
                if (m_504 < m_508) {
                    m_504 += m_4f4 * move->m_2c * dt;
                    if (m_504 > m_508)
                        m_504 = m_508;
                } else {
                    m_504 -= m_4f4 * move->m_2c * dt;
                    if (m_504 < m_508)
                        m_504 = m_508;
                }
            }
            if (!TestFlag(4))
                UpdateHeading();
            Vector want;
            if (m_target.m_kind) {
                if (m_3d0 <= m_3d2)
                    dir.SetDiff(&m_path[m_3d0]->m_pos, &GetXform()->m_pos);
                else
                    dir.SetDiff(m_target.m_aim, &GetXform()->m_pos);
                want = dir;
            }
            if (!TestFlag(2)) {
                if (m_target.m_kind && m_move && m_move->m_mode == 2 && m_target.m_info && m_target.m_info->m_20) {
                    if (m_target.m_obj)
                        SetVel(*m_target.m_obj->GetVelocity());
                } else if (m_move->m_mode != 0 && m_target.m_kind) {
                    if (dir.LengthSq() > 0.001f)
                        dir.Normalize();
                    GetVelocity()->SetScaled(&dir, m_504);
                } else {
                    GetVelocity()->SetScaled(&GetXform()->m_fwd, m_504);
                }
            }
            int kind = GetMoveKind();
            if (m_target.m_kind && (m_move->m_mode == 1 || kind == 1 || kind == 3)) {
                want.Scale(1.0f / dt);
                float cur = GetVelocity()->LengthSq();
                if (want.LengthSq() < cur) {
                    *GetVelocity() = want;
                    m_504 = want.Length();
                }
            }
            if (!TestFlag(4)) {
                if (!TestFlag(2)) {
                    Vector from;
                    from = GetXform()->m_pos;
                    Advance();
                    if (m_move->m_mode == 2)
                        GetXform()->m_pos = from;
                } else {
                    MoverA7F0* mover = m_world->m_b8;
                    if (mover)
{ IdA7F0 id = m_2c; mover->Place(id, &GetXform()->m_pos); }
                }
            }
            if (m_4ec)
                m_4ec += ms;
            if (m_3f8) {
                if (m_3f8 > ms)
                    m_3f8 -= ms;
                else
                    m_3f8 = 0;
                if (m_3f8 == 0) {
                    m_2b0.SetIdentity();
                } else if (m_3fc != 0.0f) {
                    float k = dt * m_3fc * 10.0f;
                    m_2b0.x -= k * m_2b0.x;
                    m_2b0.y -= k * m_2b0.y;
                    m_2b0.z -= k * m_2b0.z;
                }
            }
            if (m_anim.m_model) {
                Motion* anim = &m_anim;
                bool looped = false;
                Vector* pos = &GetXform()->m_pos;
                Vector* rot = &m_rot;
                if (anim->m_18) {
                    BoneMatA7F0 bones[64];
                    if (m_407 || Test4D0(17))
                        anim->ExtractBlendedKeyFrame(bones);
                    for (s16 i = 0; i < m_slotCount; i++) {
                        if (m_slots[i].m_on) {
                            if (m_slots[i].m_speed != m_slots[i].m_goal) {
                                if (m_slots[i].m_speed < m_slots[i].m_goal) {
                                    m_slots[i].m_speed += dt * m_slots[i].m_accel;
                                    if (m_slots[i].m_speed > m_slots[i].m_goal)
                                        m_slots[i].m_speed = m_slots[i].m_goal;
                                } else {
                                    m_slots[i].m_speed -= dt * m_slots[i].m_accel;
                                    if (m_slots[i].m_speed < m_slots[i].m_goal)
                                        m_slots[i].m_speed = m_slots[i].m_goal;
                                }
                            }
                            if (m_slots[i].m_speed != 0.0f) {
                                if (m_slots[i].m_pitchLeft != 0.0f) {
                                    float step = dt * m_slots[i].m_speed;
                                    if (m_slots[i].m_pitchLeft > 0.0f) {
                                        if (step > m_slots[i].m_pitchLeft)
                                            step = m_slots[i].m_pitchLeft;
                                        m_slots[i].m_pitch += step;
                                        float* lim = &m_def->m_slots[i].m_pitchMax;
                                        if (*lim != 180.0f && m_slots[i].m_pitch > *lim) {
                                            m_slots[i].m_pitch = *lim;
                                            m_slots[i].m_pitchLeft = 0.0f;
                                        } else {
                                            m_slots[i].m_pitchLeft -= step;
                                        }
                                    } else {
                                        float left = -m_slots[i].m_pitchLeft;
                                        if (step > left)
                                            step = left;
                                        m_slots[i].m_pitch -= step;
                                        float* lim = &m_def->m_slots[i].m_pitchMin;
                                        if (*lim != -180.0f && m_slots[i].m_pitch < *lim) {
                                            m_slots[i].m_pitch = *lim;
                                            m_slots[i].m_pitchLeft = 0.0f;
                                        } else {
                                            m_slots[i].m_pitchLeft += step;
                                        }
                                    }
                                }
                                if (m_slots[i].m_yawLeft != 0.0f) {
                                    float step = dt * m_slots[i].m_speed;
                                    if (m_slots[i].m_yawLeft > 0.0f) {
                                        if (step > m_slots[i].m_yawLeft)
                                            step = m_slots[i].m_yawLeft;
                                        m_slots[i].m_yaw += step;
                                        float* lim = &m_def->m_slots[i].m_yawMax;
                                        if (*lim != 180.0f && m_slots[i].m_yaw > *lim) {
                                            m_slots[i].m_yaw = *lim;
                                            m_slots[i].m_yawLeft = 0.0f;
                                        } else {
                                            m_slots[i].m_yawLeft -= step;
                                        }
                                    } else {
                                        float left = -m_slots[i].m_yawLeft;
                                        if (step > left)
                                            step = left;
                                        m_slots[i].m_yaw -= step;
                                        float* lim = &m_def->m_slots[i].m_yawMin;
                                        if (*lim != -180.0f && m_slots[i].m_yaw < *lim) {
                                            m_slots[i].m_yaw = *lim;
                                            m_slots[i].m_yawLeft = 0.0f;
                                        } else {
                                            m_slots[i].m_yawLeft += step;
                                        }
                                    }
                                }
                            }
                            if (m_407 || Test4D0(17))
                                m_world->m_d4->Apply(&bones[m_def->m_slots[i].m_bone], m_slots[i].m_yaw, m_slots[i].m_pitch);
                        }
                    }
                    if (m_4d0b[2] & 1) {
                        anim->SetTint(m_560.x, m_560.y, m_560.z);
                    } else {
                        anim->SetAlpha(m_560.x);
                    }
                    if (m_407 || Test4D0(17))
                        anim->Update(pos, rot, bones, 0);
                }
                MoveDefA7F0* mv = m_move;
                f = m_558;
                if (mv && mv->m_d) {
                    float speed = m_504;
                    if (m_move->m_mode == 2) {
                        if (m_target.m_kind && m_target.m_obj) {
                            speed = m_target.m_obj->GetVelocity()->Length();
                            if (speed > m_508)
                                speed = m_508;
                        }
                        if (m_508 != 0.0f)
                            f = (m_move->m_rate[1] - m_move->m_rate[0]) * (speed / m_508) + m_move->m_rate[0];
                        else
                            f = 0.0f;
                    }
                }
                anim->Heartbeat_FPS(2, f, &looped);
                if (looped) {
                    m_400--;
                    m_548 += 1.0f;
                    m_4d0b[1] |= 2;
                }
                m_407 = 0;
                OwnerA7F0* saved = m_world->m_120;
                m_world->m_120 = m_28;
{ u8* model = m_anim.m_model; m_anim.BlendTriggerEvents(this, model + PMR_SCRIPTMOTION_SLAVES, GetVelocity()); }
                m_world->m_120 = saved;
                m_anim.MoveSlaves(GetVelocity(), 0);
            }
            if (m_def->m_trigCount > 0) {
                OwnerA7F0* owner = m_28;
                if (owner) {
                    for (u32 i = 0; i < m_def->m_trigCount; i++) {
                        if (m_def->m_trigs[i].m_id != -1) {
                            bool on = owner->GetSense()->Test(m_def->m_trigs[i].m_id, 0, 0);
                            if (m_584[i] != on) {
                                if (on)
                                    RunAction(m_def->m_trigs[i].m_on);
                                else
                                    RunAction(m_def->m_trigs[i].m_off);
                                m_584[i] = on;
                            }
                        }
                    }
                }
            }
        }
    }

    if (GetHealth() <= 0) {
        LaunchEndEvent();
        Release();
    }
    if (m_804 && TimeGetTime() >= m_804)
        Release();
}

PMR_COFFSET(Thing_Critter, m_target, 0x170); PMR_COFFSET(Thing_Critter, m_4e4, 0x4E4); PMR_COFFSET(Thing_Critter, m_804, 0x804);
