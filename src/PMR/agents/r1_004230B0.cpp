#include "pmr/types.h"
#include "pmr/KartLayout.h"
#include "pmr/KartExtrapolator.h"
#include "pmr/VSlots.h"
#include "pmr/Matrix.h"
#include "pmr/TimeHandler.h"
#include "pmr/ThingManager_Process.h"

void TimeHandler_SetTimeElapsedSec_f32(float sec);
struct KcInfo { u8 pad0[4]; float m_4; };
class KcObj { public: virtual void V0();  };
class KcBody
{
public:
    virtual void V00(); virtual void V01(); virtual void V02(); virtual void V03(); virtual void V04();
    virtual void V05(); virtual void V06(); virtual void V07(); virtual void V08(); PMR_THING_DTOR_SLOTS virtual void V09();
    virtual void V10(); virtual void V11(); virtual void V12(); virtual void V13(); virtual void V14();
    virtual void V15(); virtual void V16(); virtual void V17(); virtual void V18(); virtual void V19();
    virtual void V20(); virtual void V21(); virtual void V22(); virtual void V23(); virtual void V24();
    virtual void V25(); virtual void V26(); virtual void V27(); virtual void V28(); virtual void V29();
    virtual void V30(); virtual void V31(); virtual void V32(); virtual void V33(); virtual void V34();
    virtual void V35(); virtual void V36(); virtual void V37(); virtual void V38(); virtual void V39();
    virtual KcInfo* GetInfo();
};
#if defined(_MSC_VER)
struct KcRec { int v[5]; };
#else
struct KcRec { int v0; void* v1; int v2, v3, v4; };
#endif
struct __declspec(align(16)) KcQuad { float x, y, z, w; };
class __declspec(align(16)) KcHitA
{
public:
    KcHitA& operator=(const KcHitA& o);
    KcRec m_0;
    KcRec m_14;
#if !defined(_MSC_VER)
    u8 pad28[8];
#endif
    Vector m_30;
    KcQuad m_40;
    Vector m_50;
    int m_60;
    Vector m_70;
    float m_80;
    u8 m_84;
};
class __declspec(align(16)) KcHitB
{
public:
    KcHitB& operator=(const KcHitB& o);
    int m_0;
    u8 pad4[PMR_VIEW_SIZE(0x10, 0x1C)];
    int m_14;
    KcBody* m_18;
    u8 pad1c[PMR_VIEW_SIZE(0x14, 0x20)];
    Vector m_30;
    Vector m_40;
    Vector m_50;
    int m_60;
    Vector m_70;
    float m_80;
    u8 m_84;
    KcBody* To() { return m_14 == 0 ? m_18 : 0; }
};
class Collisions_Process { public: bool RayHitsTerrainAndObjects(u32 mask, const Vector* a, const Vector* b, float* len, KcHitB* hit, u32 flags, bool fast); };
struct KcSusp { u8 pad0[4]; float m_4; u8 pad8[0x38]; float m_40; u8 pad44[8]; float m_4c; float m_50; float m_54; };
struct KcMass { float m_0; float m_4; u8 pad8[0x1C]; float m_24; };
struct KcModel
{
    u8 pad0[PMR_KSCRIPT(0xB4)];
    struct { u8 pad0[4]; KcMass* m_4; }* m_b4;
    struct { u8 pad0[4]; struct { u8 pad0[PMR_VIEW_SIZE(8, 0x10)]; KcSusp* m_8; }* m_4; }* m_b8;
    u8 padbc[PMR_KSCRIPT(0xC0) - PMR_KSCRIPT(0xBC)];
    struct { u8 pad0[PMR_VIEW_SIZE(0x1C, 0x28)]; bool m_1c; }* m_c0;
};
class KcKart
{
public:
    virtual void V0(); virtual void V1();
    virtual Matrix* GetMatrix();
    u8 pad4[PMR_KPAD(0x4, 0x18)];
    ThingManager_Process* m_18;
    u8 pad1c[PMR_KPAD(0x1C, 0x138)];
    KcModel* m_138;
    u8 pad13c[PMR_KPAD(0x13C, 0x8EC)];
    float m_8ec;
    u8 pad8f0[PMR_KPAD(0x8F0, 0xA24)];
    float m_a24;
    KcSusp* Susp() { return m_138->m_b8->m_4->m_8; }
    KcMass* Mass() { return m_138->m_b4->m_4; }
    Collisions_Process* Coll() { return m_18->m_pCollisions; }
};

class KartPositionExtrapolator
{
public:
    u8 pad0[0x34];
    int m_34;
    u8 pad38[8];
    KcKart* m_kart;
    float m_44;
    u32 m_48;
    float m_4c;
    Vector m_50;
    KcHitB m_hit;
    u8 padf0[0x10];
    u8 m_100;
    u8 m_101;
    u8 pad102[0xE];
    Vector m_110;
    void Sim(const Vector* pos, Vector* vel, float dt);
};

// FUNCTION: PMR 0x004230B0 // PSP: KartPositionExtrapolator::Sim(Vector&, Vector&, float)
void KartPositionExtrapolator::Sim(const Vector* pos, Vector* vel, float dt)
{
    float z = -m_kart->GetMatrix()->m[1][2];
    float y = -m_kart->GetMatrix()->m[1][1];
    float x = -m_kart->GetMatrix()->m[1][0];
    Vector down(x, y, z, 1.0f);
    float h;
    Vector up;
    up = (Vector&)m_kart->GetMatrix()->m[1];
    Vector nsum;
    nsum = Vector_Base::m_zero;
    Vector force(0.0f, 0.0f, 0.0f, 1.0f);
    float saved = g_fDeltaTimeSec;
    TimeHandler_SetTimeElapsedSec_f32(dt);
    u32 mask = ~m_kart->m_18->GetThingTypeData(0x18721B16)->m_domMask & m_kart->m_18->GetDOMMaskDefault(1) | m_kart->m_18->GetThingTypeData(0x129A4A7E)->m_domMask;
    u32 n = 0;
    u32 i;
    {
        Vector ofs(0.0f, m_kart->Susp()->m_4, 0.0f, 1.0f);
        Matrix m;
        m = *m_kart->GetMatrix();
        (Vector&)m.m[3] = *pos;
        m_50.Transform(ofs, m);
        Vector from;
        from.x = m_50.x - down.x * m_kart->Susp()->m_40;
        from.y = m_50.y - down.y * m_kart->Susp()->m_40;
        from.z = m_50.z - down.z * m_kart->Susp()->m_40;
        h = m_kart->Susp()->m_40 + m_kart->Susp()->m_40 + m_kart->Susp()->m_4c;
        float dist = h * 1.5f;
        m_100 = 0;
        if (m_kart->Coll()->RayHitsTerrainAndObjects(mask, &from, &down, &dist, &m_hit, 0xC, m_kart->m_138->m_c0->m_1c)
            && dist > 0.0f && DotProduct(m_hit.m_40, up) > 0.65f)
            m_100 = 1;
        m_101 = m_100 && dist < h;
    }
    for (i = 0; i < 1; i++) {
        KcHitA probe;
        probe = *(KcHitA*)&m_hit;
        if (m_101 && probe.m_40.y > 0.1f)
            n++;
    }
    if (n < 4)
        m_48 += g_iDeltaTimeMS;
    else
        m_48 = 0;
    if (m_48 < 300) {
        m_44 = g_fDeltaTimeSec * 1.6f + m_44;
        if (m_44 > 1.0f)
            m_44 = 1.0f;
        m_34 = 0;
    } else if (m_48 > 800) {
        m_44 = 0.0f;
    }
    KcHitB hit;
    hit = m_hit;
    if (m_101 && hit.m_40.y > 0.1f) {
        float comp = m_kart->Susp()->m_40 + m_kart->Susp()->m_40 - hit.m_80;
        if (m_101)
            comp += m_kart->Susp()->m_4c;
        Vector zero(0.0f, 0.0f, 0.0f, 1.0f);
        n++;
        Vector rel;
        rel.x = zero.x + vel->x;
        rel.y = zero.y + vel->y;
        rel.z = zero.z + vel->z;
        if (hit.m_70.MagnitudeSquared() > 1.0f) {
            Vector fwd;
            fwd = (Vector&)m_kart->GetMatrix()->m[2];
            fwd.Flatten(m_110);
            Vector dir;
            dir.ScaleSub(*vel, fwd, m_kart->m_a24 * m_kart->m_8ec);
            dir += hit.m_70;
            dir.Normalize();
            float k = m_kart->Mass()->m_24;
            force.x = (k * hit.To()->GetInfo()->m_4 * 12.0f) * dir.x + force.x;
            force.y = (k * hit.To()->GetInfo()->m_4 * 12.0f) * dir.y + force.y;
            force.z = (k * hit.To()->GetInfo()->m_4 * 12.0f) * dir.z + force.z;
        }
        float ld = comp * m_kart->Susp()->m_50;
        Vector n2;
        n2 = hit.m_40;
        nsum += n2;
        if (hit.m_40.y < 0.45f) {
            force.x = n2.x * ld * 4.0f + force.x;
            force.y = n2.y * ld * 4.0f + force.y;
            force.z = n2.z * ld * 4.0f + force.z;
        } else {
            float reach = comp + m_kart->Susp()->m_40;
            float d = (DotProduct(down, rel));
            float s = m_kart->Susp()->m_54 * m_44 * d;
            Vector at;
            at.ScaleAdd(m_50, down, reach);
            float f = s + ld;
            force.x = up.x * f * 4.0f + force.x;
            force.y = up.y * f * 4.0f + force.y;
            force.z = up.z * f * 4.0f + force.z;
        }
    }
    if (n != 0) {
        m_110 = nsum;
        m_110.Normalize();
        m_34 = 0;
    }
    Vector g(0.0f, m_kart->Mass()->m_4 * m_kart->Mass()->m_0, 0.0f, 1.0f);
    g.Flatten((Vector&)m_kart->GetMatrix()->m[2]);
    force.x = g.x + force.x;
    force.y = g.y + force.y;
    force.z = g.z + force.z;
    float s = g_fDeltaTimeSec / m_kart->Mass()->m_4;
    vel->x = force.x * s + vel->x;
    vel->y = force.y * s + vel->y;
    vel->z = s * force.z + vel->z;
    TimeHandler_SetTimeElapsedSec_f32(saved);
}

PMR_KOFFSET(KcKart, m_138, 0x138); PMR_KOFFSET(KcKart, m_8ec, 0x8EC); PMR_KOFFSET(KcKart, m_a24, 0xA24);
PMR_KPE_OFFSET(KartPositionExtrapolator, m_kart, PMR_KPE_KART) PMR_KPE_OFFSET(KartPositionExtrapolator, m_44, PMR_KPE_44)
PMR_KPE_OFFSET(KartPositionExtrapolator, m_4c, PMR_KPE_4C) PMR_KPE_OFFSET(KartPositionExtrapolator, m_50, PMR_KPE_WHEEL)
PMR_KPE_OFFSET(KartPositionExtrapolator, m_hit, PMR_KPE_WHEEL + PMR_KSWHEEL_HIT)
PMR_KPE_OFFSET(KartPositionExtrapolator, m_100, PMR_KPE_WHEEL + PMR_KSWHEEL_B0) PMR_KPE_OFFSET(KartPositionExtrapolator, m_110, PMR_KPE_110)
PMR_VIEW_SIZE_CHECK(KcHitA, PMR_SIZEOF_CollisionInfo) PMR_VIEW_SIZE_CHECK(KcHitB, PMR_SIZEOF_CollisionInfo)

#if !defined(_MSC_VER)
KcHitA& KcHitA::operator=(const KcHitA& o) { __builtin_memcpy((void*)this, &o, sizeof(KcHitA)); return *this; }
KcHitB& KcHitB::operator=(const KcHitB& o) { __builtin_memcpy((void*)this, &o, sizeof(KcHitB)); return *this; }
static_assert(__builtin_offsetof(KcHitB, m_14) == 0x20 && __builtin_offsetof(KcHitB, m_18) == 0x28 && __builtin_offsetof(KcHitB, m_30) == 0x50
              && __builtin_offsetof(KcHitB, m_40) == PMR_COLLISIONINFO_NORMAL && __builtin_offsetof(KcHitB, m_70) == 0x90
              && __builtin_offsetof(KcHitB, m_80) == PMR_COLLISIONINFO_TIME, "KcHitB: CollisionLib::CollisionInfo natively");
static_assert(__builtin_offsetof(KcHitA, m_40) == PMR_COLLISIONINFO_NORMAL && __builtin_offsetof(KcHitA, m_80) == PMR_COLLISIONINFO_TIME, "KcHitA: CollisionLib::CollisionInfo natively");
#endif
