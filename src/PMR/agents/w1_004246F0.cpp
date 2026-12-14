#include "pmr/types.h"
#include "pmr/KartLayout.h"
#include "pmr/VSlots.h"
#include "pmr/Plane.h"
#include "pmr/Matrix.h"
#include "pmr/TimeHandler.h"
#include "pmr/ThingManager_Process.h"
#include "pmr/GameSettings_Process_Game.h"
#include <math.h>

float MinF_00422A30(float a, float b);

inline float KcDot(const Vector& a, const Vector* b) { return DotProduct(a, *b); }

class Thing_PMR_Kart;
namespace CollisionLib {
class CollisionInfo
{
public:
    u32 m_0;
    Thing_PMR_Kart* m_4;
    u8 pad8[PMR_VIEW_SIZE(0xC, 0x10)];
    u32 m_14;
    Thing_PMR_Kart* m_18;
    u8 pad1c[PMR_VIEW_SIZE(0x14, 0x20)];
    Vector m_pos;
    Plane m_n;
    u8 pad50[0x34];
    u8 m_84;
    Thing_PMR_Kart* A() { return m_0 == 0 ? m_4 : 0; }
    Thing_PMR_Kart* B() { return m_14 == 0 ? m_18 : 0; }
};
}
struct KcMsg
{
    u32 m_0;
    u32 m_4;
    u8 pad8[8];
    Vector m_pos;
    Vector m_rot;
    Vector m_vel;
    Quaternion_Base m_q;
    __w64 int m_fx;
    class KcCtl* m_54;
    float m_58;
    float m_5c;
    u8 pad60[0x10];
};
class KcState
{
public:
    virtual void V0(); virtual bool Is(int a, int b, int c);
    virtual void V2(); virtual void V3(); virtual void V4(); virtual void V5(); virtual void V6(); virtual void V7();
    virtual void V8(); virtual void V9();
    virtual void Set(int s);
};
class KcRumble
{
public:
    virtual void V0(); virtual void V1(); virtual void V2(); virtual void V3(); virtual void V4(); virtual void V5();
    virtual void Side(s16 v);
    virtual void Front(u16 v);
};
struct KcPad { u8 pad0[PMR_VIEW_SIZE(0x3C8, 0x408)]; KcRumble m_3c8; KcRumble* Rumble() { return &m_3c8; } };
class KcCtl
{
public:
    virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void V3();
    virtual KcPad* Pad();
    virtual bool Active();
    virtual KcState* State();
    u8 pad4[PMR_VIEW_SIZE(0x48, 0x6C)];
    u32 m_4c;
    u8 pad50[0x10];
    u8 m_60;
};
struct KcType { u8 pad0[PMR_VIEW_SIZE(0x10, 0x20)]; u32 m_10; };
struct KcLim { u8 pad0[PMR_VIEW_SIZE(0x18, 0x28)]; int m_18; __w64 int m_1c; __w64 int m_20; __w64 int m_24; };
struct KcMass { u8 pad0[4]; float m_4; u8 pad8[0x28]; float m_30; float m_34; };
struct KcRest { u8 pad0[8]; float m_8; };
struct KcModel
{
    u8 pad0[PMR_KSCRIPT(0xB4)];
    struct { KcLim* m_0; KcMass* m_4; }* m_b4;
    u8 padb8[PMR_KSCRIPT(0xC0) - PMR_KSCRIPT(0xB8)];
    struct { u8 pad0[PMR_VIEW_SIZE(0x18, 0x20)]; KcRest* m_18; }* m_c0;
};

class Thing_PMR_Kart
{
public:
    virtual void V0(); virtual void V1();
    virtual Matrix* GetMatrix();
    virtual Vector* GetVelocity();
    virtual void V4(); virtual void V5(); virtual void V6(); virtual void V7();
    virtual void V8();
#if !defined(_MSC_VER)
    virtual ~Thing_PMR_Kart();
#endif
    virtual void V9(); virtual void V10(); virtual void V11(); virtual void V12(); virtual void V13();
    virtual void V14(); virtual void V15(); virtual void V16(); virtual void V17(); virtual void V18(); virtual void V19();
    virtual void V20(); virtual void V21(); virtual void V22(); virtual void V23(); virtual void V24(); virtual void V25();
    virtual void V26(); virtual void V27(); virtual void V28(); virtual void V29();
    virtual int GetHealth();
    virtual void SetHealth(int v, Thing_PMR_Kart* by);
    virtual void V32(); virtual void V33(); virtual void V34(); virtual void V35(); virtual void V36(); virtual void V37();
    virtual void V38(); virtual void V39(); virtual void V40(); virtual void V41(); virtual void V42(); virtual void V43();
    virtual void V44(); virtual void V45(); virtual void V46(); virtual void V47(); virtual void V48(); virtual void V49();
    virtual void V50(); virtual void V51(); virtual void V52(); virtual void V53(); virtual void V54(); virtual void V55();
    virtual void V56(); virtual void V57(); virtual void V58(); virtual void V59(); virtual void V60(); virtual void V61();
    virtual void V62(); virtual void V63(); virtual void V64(); virtual void V65(); virtual void V66(); virtual void V67();
    virtual void V68(); virtual void V69(); virtual void V70(); virtual void V71(); virtual void V72(); virtual void V73();
    virtual void V74(); virtual void V75(); virtual void V76(); virtual void V77(); virtual void V78(); virtual void V79();
    virtual void V80();
#if !defined(_MSC_VER)
    virtual bool IsOfType(u32 id); virtual u32 GetTypeID();
#endif
    virtual void V81();
    virtual void Spin(int a, int b, int c);
    virtual u8 Rank();
    virtual void V84(); virtual void V85(); virtual void V86();
    virtual bool CanSpin();
    virtual bool CanBump();
    virtual bool Bumpable();
    PMR_KVGAP16 KcType* m_10;
    u8 pad14[PMR_KPAD(0x14, 0x18)];
    ThingManager_Process* m_18;
    u8 pad1c[PMR_KPAD(0x1C, 0x28)];
    KcCtl* m_28;
    u8 pad2c[4];
    u32 m_30;
    u32 m_34;
    u8 pad38[PMR_KPAD(0x38, 0xA0)];
    Quaternion m_a0;
    u8 padb0[PMR_KPAD(0xB0, 0x134)];
    u32 m_134;
    KcModel* m_138;
    u8 pad13c[PMR_KPAD(0x13C, 0x248)];
    KcModel* m_248;
    u8 pad24c[PMR_KPAD(0x24C, 0x540)];
    Vector m_540;
    u8 pad550[PMR_KPAD(0x550, 0x5B8)];
    u32 m_5b8;
    u8 pad5bc[PMR_KPAD(0x5BC, 0x8E0)];
    u32 m_8e0;
    int m_8e4;
    u8 pad8e8[PMR_KPAD(0x8E8, 0x8EC)];
    float m_8ec;
    u8 pad8f0[PMR_KPAD(0x8F0, 0x980)];
    float m_980;
    float m_984;
    u8 pad988[0x68];
    float m_9f0;
    u8 pad9f4[PMR_KPAD(0x9F4, 0xA08)];
    int m_a08;
    GameSettings_Process_Game* Rules() { return ((GameSettings_Process_Game*)m_18->m_pGameSettings); }
    bool PlayerOut(u32 p) { return ((GameSettings_Process_Game*)m_18->m_pGameSettings)->IsPlayerComplete(p); }
    void RefreshAngularVelocity();
    void ProcessImpulse(const Vector* n, const Vector* p, const Vector* v, float e);
    void ActivateEyes();
    virtual void DynamicCollideImpact(CollisionLib::CollisionInfo* c, float impulse, int damage);
};

// FUNCTION: PMR 0x004246F0 // PSP: Thing_PMR_Kart::DynamicCollideImpact(CollisionLib::CollisionInfo*, float, int)
void Thing_PMR_Kart::DynamicCollideImpact(CollisionLib::CollisionInfo* c, float impulse, int damage)
{
    Vector old;
    old = (Vector&)GetMatrix()->m[3];
    KcCtl* ctl = m_28;
    float d = 0.0f;
    Vector n;
    n = c->m_n;
    n.Normalize();
    c->m_n(n, 1.0f);
    m_134 |= 0x4000000;
    Thing_PMR_Kart* other;
    if (c->A() != this)
        other = c->A();
    else
        other = c->B();
    if (!(u8)((m_30 >> 27) & 1))
        SetHealth(GetHealth() - damage, other);
    if (other && other->m_10->m_10 == 0x18721B16) {
        if (other->m_a08 && other->CanSpin())
            Spin(0, 2, 0);
        if (m_248 != m_138 && CanBump() && other->Bumpable() && !(u8)((m_30 >> 27) & 1)) {
            ActivateEyes();
            KcCtl* oc = other->m_28;
            if (oc && oc->Active() && ((GameSettings_Process_Game*)m_18->m_pGameSettings)->GetCodeVariable(0xDA, 0, 0, 0, 0) == 1) {
                GameSettings_Process_Game* r = ((GameSettings_Process_Game*)m_18->m_pGameSettings);
                r->SetCodeVariable(0x808, 0, r->GetCodeVariable(0x808, 0, 0, 0, 0) + 1, 0, 0, 0);
                if (((GameSettings_Process_Game*)m_18->m_pGameSettings)->m_3be4 == 4) {
                    u32 k = ((GameSettings_Process_Game*)m_18->m_pGameSettings)->GetCodeVariable(0x80C, 0, 0, 0, 0);
                    ((GameSettings_Process_Game*)m_18->m_pGameSettings)->SetCodeVariable(0x80C, 0, k + 1, 0, 0, 0);
                }
            }
        }
        Vector rel;
        u8 ro = other->Rank();
        s8 diff = ro - Rank();
        if (diff == 1) {
            rel.x = c->m_pos.x - other->GetMatrix()->m[3][0];
            rel.y = c->m_pos.y - other->GetMatrix()->m[3][1];
            rel.z = c->m_pos.z - other->GetMatrix()->m[3][2];
            d = KcDot((Vector&)other->GetMatrix()->m[2], &rel);
        }
        if ((!(u8)((m_30 >> 27) & 1) && diff == 1 && d > 4.0f) || diff == 2) {
            KcMass* m = m_138->m_b4->m_4;
            d = m->m_30;
            if (diff == 2)
                d = m->m_34;
            float dz = other->GetMatrix()->m[3][2] - GetMatrix()->m[3][2];
            float dy = other->GetMatrix()->m[3][1] - GetMatrix()->m[3][1];
            float dx = other->GetMatrix()->m[3][0] - GetMatrix()->m[3][0];
            Vector dv(dx, dy, dz, 1.0f);
            dv.Negate();
            dv.Normalize();
            Vector imp(-(dv.x * d), -(dv.y * d), -(dv.z * d), 1.0f);
            ProcessImpulse(&dv, (Vector*)GetMatrix()->m[3], &imp, 1.0f);
        }
        if (GetVelocity()->MagnitudeSquared() > 4000.0f) {
            rel.x = c->m_pos.x - GetMatrix()->m[3][0];
            rel.y = c->m_pos.y - GetMatrix()->m[3][1];
            rel.z = c->m_pos.z - GetMatrix()->m[3][2];
            KcDot((Vector&)GetMatrix()->m[2], &rel);
        }
        if (m_8e4 > m_138->m_b4->m_0->m_18) {
            KcMsg msg;
            msg.m_pos = c->m_pos;
            msg.m_vel = *GetVelocity();
            msg.m_rot = *(Vector*)&m_a0;
            msg.m_54 = (KcCtl*)m_28;
            msg.m_58 = 0.0f;
            msg.m_5c = 0.0f;
            msg.m_q.Identity();
            msg.m_0 = m_34;
            msg.m_4 = 0;
            switch (diff) {
            case 0:
                msg.m_fx = m_138->m_b4->m_0->m_1c;
                break;
            case -1:
            case 1:
                msg.m_fx = m_138->m_b4->m_0->m_20;
                break;
            case -2:
            case 2:
                msg.m_fx = m_138->m_b4->m_0->m_24;
                break;
            }
            if (msg.m_fx)
                m_18->CreateThing((Thing_Base*)this, 0x129960A0, &msg);
        }
        m_8e4 = 0;
    }
    float s = impulse / m_138->m_b4->m_4->m_4;
    if ((!other || (u8)((other->m_30 >> 4) & 1)) && m_5b8 != 0) {
        if (KcDot((Vector&)GetMatrix()->m[1], &n) < 0.9f) {
            Vector rel;
            rel.Sub(c->m_pos, (Vector&)GetMatrix()->m[3]);
            d = -KcDot((Vector&)GetMatrix()->m[0], &n);
            if (m_980 <= 0.0f || (d >= 0.0f && m_984 >= 0.0f) || (d <= 0.0f && m_984 <= 0.0f)) {
                m_980 = 0.2f;
                m_984 = d;
                if (d < 0.0f && d > -0.75f)
                    m_984 = -0.75f;
                else if (d >= 0.0f && d < 0.75f)
                    m_984 = 0.75f;
            }
        }
    }
    if (c->A() == this && (!other || (u8)((other->m_30 >> 4) & 1))) {
        float vn = KcDot(*GetVelocity(), &n);
        GetVelocity()->ScaleSub(n, vn);
        if (c->m_84)
            ((Vector&)GetMatrix()->m[3]).ScaleAdd(n, 1.0f);
        if (ctl) {
            if (fabsf(KcDot((Vector&)GetMatrix()->m[1], &n)) < 0.707f
                && (!other || other->m_10->m_10 != 0x129A4A7E || other->GetHealth() > 0))
                ctl->State()->Set(5);
        }
        m_134 |= 0x4000;
    } else {
        Vector t;
        t = c->m_n;
        t.Flatten((Vector&)GetMatrix()->m[1]);
        GetVelocity()->ScaleAdd(t, s);
    }
    if (ctl && !ctl->m_60 && ctl->Active() && !PlayerOut(ctl->m_4c)) {
        if (KcDot((Vector&)GetMatrix()->m[1], &n) < 0.9f) {
            d = m_540.Magnitude();
            if (d > 0.0f) {
                Vector u;
                u.Scale(m_540, 1.0f / d);
                float mx = m_138->m_c0->m_18->m_8 * m_9f0;
                float fa = KcDot((Vector&)GetMatrix()->m[2], &u);
                float fb = KcDot((Vector&)GetMatrix()->m[0], &u);
                float inv = 1.0f / g_fDeltaTimeSec ;
                float a = MinF_00422A30(inv * (fa * d) / (mx * 1.0f), 1.0f);
                float b = MinF_00422A30(inv * (fabsf(fb) * d) / (mx * 1.0f), 1.0f);
                if (a > 0.5f) {
                    float front = (-KcDot((Vector&)GetMatrix()->m[2], &n)) * a;
                    if (front > 0.5f)
                        ctl->Pad()->Rumble()->Front((u16)(front * 65535.0f));
                }
                if (fabsf(b) > 0.5f) {
                    float side = KcDot((Vector&)GetMatrix()->m[0], &n) * b;
                    if (fabsf(side) > 0.4f)
                        ctl->Pad()->Rumble()->Side((s16)(side * 32767.0f));
                }
            }
        }
    }
    d = KcDot((Vector&)GetMatrix()->m[2], GetVelocity());
    if (DotProduct(n, (Vector&)GetMatrix()->m[2]) * s > 0.0f && d > m_8ec) {
        float mx = m_138->m_c0->m_18->m_8 * m_9f0;
        if (m_8ec < mx) {
            m_8ec = d;
            if (d > mx)
                m_8ec = mx;
        }
    }
    if (m_5b8 == 4 && ctl && ctl->State()->Is(1, 0, 0) && KcDot((Vector&)GetMatrix()->m[2], &n) < 0.0f)
        m_8ec = KcDot((Vector&)GetMatrix()->m[2], GetVelocity());
    RefreshAngularVelocity();
    m_8e0 = 0;
}

PMR_KOFFSET(Thing_PMR_Kart, m_134, 0x134); PMR_KOFFSET(Thing_PMR_Kart, m_8e4, 0x8E4); PMR_KOFFSET(Thing_PMR_Kart, m_a08, 0xA08);
