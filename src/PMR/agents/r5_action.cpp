









































































#include "pmr/types.h"
#include "pmr/CritterLayout.h"
#include "pmr/MotionView.h"     // PMR_MOTION_SLAVES
#include "pmr/Vector.h"
#include "pmr/GameSettings_Process.h"
#include "pmr/ThingManager_Process.h"
#include <math.h>

#define PMR_V1(n) virtual void n();
#define PMR_V4(n) PMR_V1(n##0) PMR_V1(n##1) PMR_V1(n##2) PMR_V1(n##3)
#define PMR_V16(n) PMR_V4(n##0) PMR_V4(n##1) PMR_V4(n##2) PMR_V4(n##3)

struct Xform44A0 { float m[12]; Vector m_pos; };
extern "C" float RandomAdd(float lo, float hi);
extern "C" int RandomAdd_s32(int lo, int hi);
void RandomNumberGenerator_GetRandomVector(Vector_Base* out);
float Max_4935E0(float a, float b);
inline float Abs44A0(float x) { return (float)fabs(x); }

class Thing_Critter;
struct Type44A0 { u8 pad0[PMR_VIEW_SIZE(0x10, 0x20)]; u32 m_hash; };   // ThingTypeData
struct Thing44A0 { u8 pad0[PMR_VIEW_SIZE(0x44, 0x68)]; Thing_Critter* m_44; };   // a Player_Base (m_thing)
struct SDef44A0 { u8 pad0[PMR_VIEW_SIZE(0x7B, 0xB3)]; u8 m_7b; };   // Script_Critter
struct Msg44A0
{
    u32 m_0;
    __w64 unsigned int m_4;
    u8 pad8[PMR_VIEW_SIZE(8, 0x10)];
    Vector m_pos;
    Vector m_rot;
    Vector m_vel;
    SDef44A0* m_def;
    Thing44A0* m_44;
    u8 m_flag;
};
struct ActList44A0;
struct Act44A0 { u32 m_op; u8 m_arg; u8 pad5[3]; void* m_data; };
struct ActList44A0 { u32 m_count; Act44A0* m_acts; };
struct VarOp44A0 { u8 m_op; u8 pad1[3]; float m_lo, m_hi; };
struct Var18_44A0 { u8 m_0; u8 pad1[PMR_VIEW_SIZE(0x17, 0x1F)]; };   // Script_CritterVariable
struct Rec24_44A0 { u8 m_0; u8 pad1[3]; float m_4, m_8, m_c, m_10; u8 pad14[0x10]; };
struct Sub10_44A0 { u8 pad0[8]; u32 m_count; ActList44A0* m_lists; };
struct Def44A0
{
    u8 pad0[PMR_VIEW_SIZE(4, 8)];
    __w64 unsigned int m_4;
    u8 pad8[PMR_VIEW_SIZE(0x18 - 8, 0x18)];
    Var18_44A0* m_vars;
    u8 pad1C[PMR_VIEW_SIZE(0x80 - 0x1C, 0x90)];
    float m_80;
    u8 pad84[4];
    float m_88;
    u8 pad8C[PMR_VIEW_SIZE(0xA8 - 0x8C, 0x2C)];
    Rec24_44A0* m_a8;
    u8 padAC[PMR_VIEW_SIZE(0xB4 - 0xAC, 0x10)];
    u8 m_b4;
    u8 padB5[PMR_VIEW_SIZE(0xBC - 0xB5, 0xF)];
    u32 m_subCount;
    Sub10_44A0* m_subs;
};
struct Motion
{
    u8 pad0[PMR_MOTION_SLAVES];
    ThingList m_holder;
    void InitAllSlavesNow(Thing_Critter* owner, void* list, u8 a, __w64 int b);
    void ReleaseSlavesByType(u8 a);
};
struct Slot44A0
{
    s8 m_on;
    u8 pad1[7];
    float m_8;
    float m_c;
    float m_10, m_14, m_18;
    u8 pad1C[4];
    float m_20, m_24;
    u8 pad28[PMR_VIEW_SIZE(0x50 - 0x28, 0x48)];
};
struct Pair44A0 { u32 m_0, m_4; };
struct Mode3_44A0 { u8 m_0, m_1; u8 pad2[6]; float m_8, m_c, m_10, m_14; u32 m_18; };
struct ModeArg44A0 { u8 m_mode; u8 pad1[3]; Mode3_44A0* m_4; };
struct Scale44A0 { Vector m_v; float m_10; float m_14; int m_18; int m_1c; };
struct Rand44A0 { u8 m_0; u8 pad1[3]; int m_4, m_8; };
struct Ref2_44A0 { u8 m_0, m_1; u8 pad2[2]; int m_4; int m_8; };
struct Ref1_44A0 { int m_0; Ref2_44A0* m_4; };
struct Attr44A0 { Ref1_44A0* m_ref; u8 m_op; u8 pad5[3]; float m_8, m_c; };
#if defined(_MSC_VER)
struct Rec40_44A0 { u8 pad0[0x10]; Vector_Base m_10; u8 pad20[0x20]; };
#else
struct Rec40_44A0
{
    u8 pad0[0x20];
    struct { float x, y, z, w; void operator=(const Vector& v) { x = v.x; y = v.y; z = v.z; w = v.w; } } m_10;
    u8 pad30[0x50 - 0x30];
};
#endif
struct Emit44A0 { u8 m_0; u8 m_1; u8 pad2[PMR_VIEW_SIZE(2, 6)]; u32 m_count; Rec40_44A0* m_recs; };   // Script_Cr_TargetSlaves
struct Hurt44A0 { int m_0; };
struct Lerp44A0 { union { float m_f; Vector* m_v; }; u32 m_4; u8 m_8; };
struct Fwd44A0 { ActList44A0 m_list; u8 m_8; };
struct Tgt44A0 { int m_0, m_4, m_8; };
struct Call44A0 { u8 m_0; u8 pad1[3]; int m_4; };

class Thing_Critter
{
public:
    PMR_V1(V0) PMR_V1(V1)
    virtual Xform44A0* GetXform();
    virtual Vector* GetVelocity();
    PMR_V1(a00) PMR_V1(a01) PMR_V1(a02) PMR_V1(a03) PMR_V1(a10)
#if !defined(_MSC_VER)
    virtual ~Thing_Critter();
#endif
    PMR_V1(a11) PMR_V1(a12) PMR_V1(a13) PMR_V1(a20) PMR_V1(a21) PMR_V1(a22) PMR_V1(a23) PMR_V1(a30) PMR_V1(a31) PMR_V1(a32) PMR_V1(a33) PMR_V4(b) PMR_V4(c) PMR_V1(d0) PMR_V1(d1)
    virtual int GetHealth();
    virtual void SetHealth(int h, Thing_Critter* by);
    virtual int GetMaxHealth();
    PMR_V16(e) PMR_V4(f) PMR_V1(g0) PMR_V1(g1) PMR_V1(g2)
    virtual void V56(Thing_Critter* from, int a, int b);
    PMR_V4(h) PMR_V4(i) PMR_V1(j0)
    virtual void V66();
    virtual void V67(int a);
    PMR_V1(k00) PMR_V1(k01) PMR_V1(k02) PMR_V1(k03) PMR_V1(k10) PMR_V1(k11) PMR_V1(k12) PMR_V1(k13) PMR_V1(k20) PMR_V1(k21) PMR_V1(k22) PMR_V1(k23) PMR_V1(k30)
#if !defined(_MSC_VER)
    virtual bool IsOfType(u32 id); virtual u32 GetTypeID();
#endif
    PMR_V1(k31) PMR_V1(k32) PMR_V1(k33) PMR_V16(l) PMR_V1(m0) PMR_V1(m1) PMR_V1(m2)
    virtual bool Filter(Act44A0* a);
    PMR_CVGAP16 Type44A0* m_type;
    u8 pad14[PMR_CPAD(0x14, 0x18)];
    ThingManager_Process* m_world;
    Thing_Critter* m_next;
    u8 pad20[PMR_CPAD(0x20, 0x28)];
    Thing44A0* m_28;
    u8 pad2C[4];
    u32 m_flags;
    u32 m_34;
    u8 pad38[0x48 - 0x38];
    u16 m_48;
    u8 pad4A[PMR_CPAD(0x4A, 0x50)];
    ThingList m_50;
    u8 pad5c[PMR_CPAD(0x5C, 0xA0)];
    Vector m_rot;
    u8 padB0[0x120 - 0xB0];
    Thing_Critter* m_parent;
    u8 pad124[PMR_CPAD(0x124, 0x170)];
    u8 m_170;
    u8 pad171[PMR_CPAD(0x171, 0x178)];
    Thing_Critter* m_target;
    u8 pad17C[PMR_CPAD(0x17C, 0x1B0)];
    Motion m_anim;
    u8 pad1D8[PMR_VIEW_SIZE(0x2B0 - 0x1D8, 0x3B0 - 0x220 - PMR_MOTION_SLAVES - sizeof(ThingList))];
    Vector m_2b0;
    u8 pad2C0[PMR_CPAD(0x2C0, 0x2C4)];
    Slot44A0 m_slots[2];
    u8 pad364[PMR_CPAD(0x364, 0x3F8)];
    int m_3f8;
    int m_3fc;
    u8 pad400[PMR_CPAD(0x400, 0x420)];
    Pair44A0 m_pairs[16];
    float m_vars[10];
    Def44A0* m_def;
    int m_4cc;
    u32 m_state;
    u32 m_4d4;
    u8 pad4D8[0x4E4 - 0x4D8];
    int m_4e4;
    u8 pad4E8[PMR_CPAD(0x4E8, 0x520)];
    u8 m_mode;
    u8 pad521[0x530 - 0x521];
    union { u32 m_530; u8 m_530b; };
    float m_534;
    u32 m_538;
    float m_53c;
    float m_540;
    u8 pad544[0x554 - 0x544];
    float m_554;
    u8 pad558[PMR_CPAD(0x558, 0x560)];
    Vector m_560;
    Vector m_570;
    float m_580;
    u8 pad584[0x590 - 0x584];
    u16 m_590;
    u8 m_592;
    u8 pad593;
    Thing_Critter* m_594;
    u8 pad598[PMR_CPAD(0x598, 0x808)];
    u8 m_808;

    void Set808(u8 v) { m_808 = v; }
    GameSettings_Process* Rules() { return m_world->m_pGameSettings; }



    __forceinline int ApplyI(int i, VarOp44A0* d)
    {
        float f = (float)i;
        float v;
        if (m_mode)
            v = f;
        else if (m_state & 1)
            v = f;
        else
            v = f;
        ChangeConditionStat(&v, d->m_lo, d->m_hi, d->m_op);
        return (int)v;
    }
    bool TestState(int bit) { return ((m_state >> bit) & 1) != 0; }
    void ChangeVariableStat(u32 idx, float lo, float hi, u8 op);
    void ChangeConditionStat(float* v, float lo, float hi, u8 op);
    void SetCritterOffscreenState(u8 a);
    void LaunchEndEvent();
    void InitAllSlavesNow(void* list, u8 n);
    Xform44A0* GetData();
    __forceinline void Spawn(Act44A0* a)
    {
        Msg44A0 msg;
        msg.m_rot = m_rot;
        msg.m_pos = GetXform()->m_pos;
        msg.m_44 = m_28;
        msg.m_def = (SDef44A0*)a->m_data;
        msg.m_vel = *GetVelocity();
        msg.m_0 = m_34;
        u8 det = (m_flags >> 27) & 1;
        msg.m_4 = 0;
        msg.m_flag = det;
        if (!det || !msg.m_def->m_7b)
            m_world->CreateThing((Thing_Base*)this, 0x129A71C4, &msg);
    }
    void RunAction(ActList44A0* list);
};
PMR_COFFSET(Thing_Critter, m_rot, 0xA0);
PMR_COFFSET(Thing_Critter, m_target, 0x178);
PMR_COFFSET(Thing_Critter, m_anim, 0x1B0);
PMR_COFFSET(Thing_Critter, m_2b0, 0x2B0);
PMR_COFFSET(Thing_Critter, m_slots, 0x2C4);
PMR_COFFSET(Thing_Critter, m_pairs, 0x420);
PMR_COFFSET(Thing_Critter, m_def, 0x4C8);
PMR_COFFSET(Thing_Critter, m_mode, 0x520);
PMR_COFFSET(Thing_Critter, m_560, 0x560);
PMR_COFFSET(Thing_Critter, m_594, 0x594);
PMR_COFFSET(Thing_Critter, m_808, 0x808);

// FUNCTION: PMR 0x004944A0 // STANDIN: ApplyI's v store written in three identical if / else-if / else arms
void Thing_Critter::RunAction(ActList44A0* list)
{
    u32 n = list->m_count;
    for (u32 i = 0; i < n; i++) {
        Act44A0* a = &list->m_acts[i];
        if (Filter(a))
            continue;
        switch (a->m_op) {
        case 0: {
            VarOp44A0* d = (VarOp44A0*)a->m_data;
            if (a->m_arg < 10)
                ChangeVariableStat(a->m_arg, d->m_lo, d->m_hi, d->m_op);
            break;
        }
        case 0x16: {
            Attr44A0* d = (Attr44A0*)a->m_data;
            float f = RandomAdd(d->m_8, d->m_c);
            Ref2_44A0* p = d->m_ref->m_4;
            u8 ok = 1;
            u32 a1;
            if (p->m_0 && p->m_4 < 10) {
                a1 = (int)m_vars[p->m_4];
                if (a1 <= 0) {
                    u8 t = m_def->m_vars[p->m_4].m_0;
                    if (t == 3 || t == 8)
                        ok = 0;
                }
            } else
                a1 = p->m_4;
            u32 a2;
            if (p->m_1 && p->m_8 < 10) {
                a2 = (int)m_vars[p->m_8];
                if (a2 <= 0) {
                    u8 t = m_def->m_vars[p->m_8].m_0;
                    if (t == 3 || t == 8)
                        ok = 0;
                }
            } else
                a2 = p->m_8;
            if (ok == 1) {
                u32 v = Rules()->GetCodeVariable(d->m_ref->m_0, a1, 0, a2, 0);
                switch (d->m_op) {
                case 0:
                    v += (int)f;
                    break;
                case 1:
                    v -= (int)f;
                    break;
                case 2:
                    v *= (int)f;
                    break;
                case 3:
                    if (f != 0.0f)
                        v /= (u32)(int)f;
                    break;
                case 4:
                    v = (int)f;
                    break;
                case 6:
                case 7:
                    v = 0;
                    break;
                }
                m_world->m_pGameSettings->SetCodeVariable(d->m_ref->m_0, a1, v, 0, a2, 0);
            }
            break;
        }
        case 0x22:
            Set808(*(u8*)a->m_data);
            break;
        case 1: {
            u32* d = (u32*)a->m_data;
            if (a->m_arg < 0x10) {
                m_pairs[a->m_arg].m_4 = d[0];
                m_pairs[a->m_arg].m_0 = d[1];
            }
            break;
        }
        case 0xE: {
            Scale44A0* d = (Scale44A0*)a->m_data;
            m_3f8 = d->m_1c + 1;
            m_3fc = d->m_18;
            m_2b0 = d->m_v;
            if (d->m_10 != 1.0f) {
                m_2b0.x *= d->m_10;
                m_2b0.y *= d->m_10;
                m_2b0.z *= d->m_10;
            }
            if (d->m_14 != 0.0f) {
                Vector r;
                RandomNumberGenerator_GetRandomVector(&r);
                r.x *= d->m_10;
                r.y *= d->m_10;
                r.z *= d->m_10;
                m_2b0 += r;
            }
            break;
        }
        case 2: {
            VarOp44A0* d = (VarOp44A0*)a->m_data;
            SetHealth(ApplyI(GetHealth(), d), 0);
            break;
        }
        case 3: {
            VarOp44A0* d = (VarOp44A0*)a->m_data;
            m_4cc = ApplyI(m_4cc, d);
            break;
        }
        case 4:
            SetHealth(0, 0);
            LaunchEndEvent();
            if (a->m_data)
                Spawn(a);
            break;
        case 5:
            SetHealth(0, 0);
            m_state |= 0x2000;
            if (a->m_data)
                Spawn(a);
            break;
        case 6:
            Spawn(a);
            break;
        case 0xA: {
            u8 mode = ((ModeArg44A0*)a->m_data)->m_mode;
            m_mode = mode;
            switch (mode) {
            case 3: {
                Mode3_44A0* m = ((ModeArg44A0*)a->m_data)->m_4;
                m_530b = m->m_1;
                m_534 = RandomAdd(m->m_8, m->m_c);
                m_538 = m->m_18;
                m_53c = RandomAdd(m->m_10, m->m_14);
                break;
            }
            case 5:
                m_530 = 0;
                m_534 = 0.0f;
                break;
            case 6:
                m_530 = 0;
                m_534 = 0.0f;
                m_538 = 0;
                break;
            }
            m_state &= ~0x40;
            break;
        }
        case 0xB: {
            VarOp44A0* d = (VarOp44A0*)a->m_data;
            m_554 = m_def->m_88;
            ChangeConditionStat(&m_554, d->m_lo, d->m_hi, d->m_op);
            break;
        }
        case 0xC: {
            VarOp44A0* d = (VarOp44A0*)a->m_data;
            m_540 = m_def->m_80;
            ChangeConditionStat(&m_540, d->m_lo, d->m_hi, d->m_op);
            break;
        }
        case 0x20:
            if (m_170) {
                Thing_Critter* t = m_target;
                if (t) {
                    Tgt44A0* d = (Tgt44A0*)a->m_data;
                    if (d) {
                        switch (d->m_0) {
                        case 0:
                            t->V56(this, -1, d->m_8);
                            break;
                        case 1:
                            t->V56(this, d->m_4, d->m_8);
                            break;
                        }
                    }
                }
            }
            break;
        case 7: {
            u8* d = (u8*)a->m_data;
            Slot44A0* s = &m_slots[a->m_arg];
            if (s->m_on != *d) {
                s->m_on = *d;
                if (m_slots[a->m_arg].m_on) {
                    m_slots[a->m_arg].m_8 = RandomAdd(m_def->m_a8[a->m_arg].m_c, m_def->m_a8[a->m_arg].m_10);
                    m_slots[a->m_arg].m_c = RandomAdd(m_def->m_a8[a->m_arg].m_4, m_def->m_a8[a->m_arg].m_8);
                    m_slots[a->m_arg].m_10 = 0.0f;
                    m_slots[a->m_arg].m_14 = 0.0f;
                    m_slots[a->m_arg].m_18 = 0.0f;
                    m_slots[a->m_arg].m_20 = 0.0f;
                    m_slots[a->m_arg].m_24 = 0.0f;
                }
            }
            break;
        }
        case 8: {
            void* d = a->m_data;
            if (TestState(12))
                SetCritterOffscreenState(0);
            m_state |= 0x800;
            if (m_def->m_4)
                m_anim.InitAllSlavesNow(this, d, a->m_arg, 0);
            else
                InitAllSlavesNow(d, a->m_arg);
            break;
        }
        case 0x18: {
            void* d = a->m_data;
            if (TestState(12))
                SetCritterOffscreenState(0);
            Def44A0* def = m_def;
            m_state |= 0x800;
            if (def->m_4)
                m_anim.InitAllSlavesNow(this, d, def->m_b4 + 1, 0);
            else
                InitAllSlavesNow(d, def->m_b4 + 1);
            break;
        }
        case 0x17: {
            void* d = a->m_data;
            if (TestState(12))
                SetCritterOffscreenState(0);
            m_state |= 0x800;
            m_world->m_pSlaveOwner = (Player_Base*)m_28;
            if (m_def->m_4)
                m_anim.InitAllSlavesNow(this, d, a->m_arg, 0);
            else
                InitAllSlavesNow(d, a->m_arg);
            m_world->m_pSlaveOwner = 0;
            break;
        }
        case 9:
            if (TestState(12))
                SetCritterOffscreenState(0);
            m_state |= 0x800;
            if (m_def->m_4)
                m_anim.ReleaseSlavesByType(a->m_arg);
            else
                m_50.ReleaseSlavesBySlaveType(a->m_arg);
            break;
        case 0xD:
            if (*(u8*)a->m_data == 1)
                m_state |= 0x300;
            else
                m_state |= 0x100;
            break;
        case 0xF: {
            Rand44A0* d = (Rand44A0*)a->m_data;
            if (d) {
                if (d->m_0 == 1)
                    m_4e4 = RandomAdd_s32(d->m_4, d->m_8);
                else
                    m_4e4 = 0;
            }
            break;
        }
        case 0x10: {
            s16* d = (s16*)a->m_data;
            if (d) {
                switch (*d) {
                case 0:
                    m_590 = 0;
                    m_594 = 0;
                    break;
                case 2: {
                    Thing44A0* o = m_28;
                    m_590 = 2;
                    m_594 = 0;
                    if (o && o->m_44)
                        m_594 = o->m_44;
                    break;
                }
                case 3:
                    m_590 = 3;
                    m_594 = 0;
                    if (m_170)
                        m_594 = m_target;
                    break;
                case 1: {
                    m_590 = 1;
                    m_592 = 1;
                    m_594 = 0;
#if defined(_MSC_VER)
                    Thing44A0* o = (Thing44A0*)m_world->m_pGameSettings->GetCodeVariable(10, 0, 0, 0, 0);
#else
                    // code variable 10: the race leader's Player* (written by Players_Process_PMR::Heartbeat)
                    Thing44A0* o = (Thing44A0*)m_world->m_pGameSettings->GetCodeVariablePtr(10);
#endif
                    if (o && o->m_44)
                        m_594 = o->m_44;
                    break;
                }
                }
            }
            break;
        }
        case 0x11: {
            Thing_Critter* t = m_target;
            if (t) {
                Emit44A0* d = (Emit44A0*)a->m_data;
                if (d->m_0) {
                    Vector v;
                    v(0.0f, 0.0f, 0.0f, 0.0f);
                    v.x = GetXform()->m_pos.x - t->GetData()->m_pos.x;
                    v.y = GetXform()->m_pos.y - t->GetData()->m_pos.y;
                    v.z = GetXform()->m_pos.z - t->GetData()->m_pos.z;
                    for (u32 j = 0; j < d->m_count; j++)
                        d->m_recs[j].m_10 = v;
                }
                m_world->m_pSlaveOwner = (Player_Base*)t->m_28;
                t->InitAllSlavesNow(&d->m_count, d->m_1);
                m_world->m_pSlaveOwner = 0;
            }
            break;
        }
        case 0x12: {
            Thing_Critter* t = m_target;
            if (t) {
                Hurt44A0* d = (Hurt44A0*)a->m_data;
                int h = t->GetHealth() - d->m_0;
                if (h < 0)
                    h = 0;
                else if (h > t->GetMaxHealth())
                    h = t->GetMaxHealth();
                t->SetHealth(h, this);
            }
            break;
        }
        case 0x13:
            m_4d4 = *(u8*)a->m_data;
            break;
        case 0x14: {
            Lerp44A0* d = (Lerp44A0*)a->m_data;
            switch (d->m_8) {
            case 0:
                m_state &= ~0x10000;
                m_570.x = d->m_f;
                m_570.y = 1.0f;
                m_570.z = 1.0f;
                m_580 = Abs44A0(m_570.x - m_560.x) / (float)d->m_4;
                break;
            case 1:
                m_state |= 0x10000;
                m_570 = *d->m_v;
                m_580 = Max_4935E0(Max_4935E0((float)fabs((double)(m_570.x - m_560.x)), (float)fabs((double)(m_570.y - m_560.y))),
                                   (float)fabs((double)(m_570.z - m_560.z))) / (float)d->m_4;
                break;
            }
            break;
        }
        case 0x19: {
            Fwd44A0* d = (Fwd44A0*)a->m_data;
            if (d) {
                Thing_Critter* p = m_parent;
                if (p) {
                    if (d->m_8) {
                        while (p->m_parent)
                            p = p->m_parent;
                    }
                    if (p->m_type->m_hash == 0x129A71C4)
                        p->RunAction(&d->m_list);
                }
            }
            break;
        }
        case 0x1A: {
            Fwd44A0* d = (Fwd44A0*)a->m_data;
            if (d) {
                Thing_Critter* c = (Thing_Critter*)m_50.m_pLast;
                if (m_def && m_def->m_4)
                    c = (Thing_Critter*)m_anim.m_holder.m_pLast;
                while (c) {
                    if (c->m_48 == (u16)d->m_8 && c->m_type->m_hash == 0x129A71C4)
                        c->RunAction(&d->m_list);
                    c = c->m_next;
                }
            }
            break;
        }
        case 0x1B: {
            u8* d = (u8*)a->m_data;
            if (d) {
                Thing_Critter* p = m_parent;
                if (p && p->m_type->m_hash == 0x129A71C4) {
                    u32 k = m_48;
                    if (k < p->m_def->m_subCount) {
                        Sub10_44A0* subs = p->m_def->m_subs;
                        if (*d < subs[k].m_count)
                            p->RunAction(&subs[k].m_lists[*d]);
                    }
                }
            }
            break;
        }
        case 0x1C: {
            u8* d = (u8*)a->m_data;
            if (d) {
                ThingList* h;
                if (m_def && m_def->m_4)
                    h = &m_anim.m_holder;
                else
                    h = &m_50;
                if (h)
                    h->EmancipateSlavesByType((Matrix*)GetXform(), d[0], d[1]);
            }
            break;
        }
        case 0x1E: {
            u8* d = (u8*)a->m_data;
            if (d) {
                if (*d)
                    m_flags &= ~0x1000;
                else
                    m_flags |= 0x1000;
            }
            break;
        }
        case 0x1F: {
            u8* d = (u8*)a->m_data;
            if (d) {
                if (*d)
                    m_flags &= ~0x400000;
                else
                    m_flags |= 0x400000;
            }
            break;
        }
        case 0x21: {
            Call44A0* d = (Call44A0*)a->m_data;
            if (d) {
                if (d->m_0)
                    V66();
                else
                    V67(d->m_4);
            }
            break;
        }
        }
    }
}
