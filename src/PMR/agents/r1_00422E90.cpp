#include "pmr/types.h"
#include "pmr/KartLayout.h"
#include "pmr/KartExtrapolator.h"
#include "pmr/VSlots.h"
#include "pmr/Matrix.h"
#ifndef PMR_V1
#define PMR_V1(n) virtual void n();
#define PMR_V4(n) PMR_V1(n##0) PMR_V1(n##1) PMR_V1(n##2) PMR_V1(n##3)
#define PMR_V16(n) PMR_V4(n##0) PMR_V4(n##1) PMR_V4(n##2) PMR_V4(n##3)
#endif
#include <math.h>
inline float Dot422E90(const Vector* a, const Vector* b) { return DotProduct(*a, *b); }
struct S422E90_F4 { u8 pad0[4]; float m_4; };
struct S422E90_F8 { u8 pad0[8]; float m_8; float m_c; };
struct S422E90_E2 { u8 pad0[PMR_VIEW_SIZE(4, 0x8)]; S422E90_F8* m_4; };
struct S422E90_E1 { u8 pad0[PMR_VIEW_SIZE(4, 0x8)]; S422E90_E2* m_4; };
struct S422E90_D2 { u8 pad0[PMR_VIEW_SIZE(0x5C, 0x78)]; S422E90_F4* m_5c; };
struct S422E90_D1 { u8 pad0[PMR_VIEW_SIZE(4, 0x8)]; S422E90_D2* m_4; };
struct S422E90_Def { u8 pad0[PMR_KSCRIPT(0xB4)]; S422E90_D1* m_b4; S422E90_E1* m_b8; u8 padbc[PMR_KSCRIPT(0xC0) - PMR_KSCRIPT(0xBC)]; S422E90_F8* m_c0; };
class S422E90_State { public: virtual void V0(); virtual bool Is(int a, int b, int c); };
class S422E90_Ctl { public: PMR_V1(a0) PMR_VDTOR_2ND PMR_V1(a1) PMR_V1(a2) PMR_V1(a3) PMR_V1(b0) PMR_V1(b1) virtual S422E90_State* GetState(); };
class Thing_PMR_Kart
{
public:
    PMR_V1(v0) PMR_V1(v1)
    virtual Matrix* GetMatrix();
    virtual Vector* GetVelocity();
    float GetSteeringSpeedScalar(float speed);
    S422E90_Ctl* Ctl();
    bool TestFlag(int bit) { return (m_134 >> bit) & 1; }
    u8 pad4[PMR_KPAD(0x4, 0x28)];
    S422E90_Ctl* m_28;
    u8 pad2c[PMR_KPAD(0x2C, 0x134)];
    u32 m_134;
    S422E90_Def* m_138;
    u8 pad13c[PMR_KPAD(0x13C, 0x248)];
    S422E90_Def* m_248;
    u8 pad24c[PMR_KPAD(0x24C, 0x5B8)];
    u32 m_5b8;
    u8 pad5bc[PMR_KPAD(0x5BC, 0x8D4)];
    float m_8d4;
    u8 pad8d8[PMR_KPAD(0x8D8, 0x8EC)];
    float m_8ec;
    u8 pad8f0[PMR_KPAD(0x8F0, 0x954)];
    float m_954;
    u8 pad958[PMR_KPAD(0x958, 0x97A)];
    u8 m_97a;
    u8 pad97b[PMR_KPAD(0x97B, 0xA10)];
    S422E90_F4* m_a10;
};
S422E90_Ctl* Thing_PMR_Kart::Ctl() { return m_28; }
class KartPositionExtrapolator
{
public:
    u8 pad0[0x40];
    Thing_PMR_Kart* m_40;
    float GetSteeringScalar();
};
PMR_KPE_OFFSET(KartPositionExtrapolator, m_40, PMR_KPE_KART)
// FUNCTION: PMR 0x00422E90 // PSP: KartPositionExtrapolator::GetSteeringScalar()
float KartPositionExtrapolator::GetSteeringScalar()
{
    S422E90_Ctl* ctl = m_40->Ctl();
    Thing_PMR_Kart* k = m_40;
    S422E90_Ctl* driver = m_40->Ctl();
    float gain = k->GetSteeringSpeedScalar(m_40->GetVelocity()->Magnitude());
    float r;
    if (k->m_5b8 != 0)
    {
        float d = Dot422E90((Vector*)m_40->GetMatrix()->m[2], m_40->GetVelocity());
        if (m_40->m_248 == m_40->m_138 && ctl && ctl->GetState()->Is(5, 0, 0))
        {
            float t;
            if (d > 0.0f)
            {
                t = d - 1.0f;
                if (t < 0.0f)
                    t = 0.0f;
            }
            else
            {
                t = d + 1.0f;
                if (t > 0.0f)
                    t = 0.0f;
            }
            Thing_PMR_Kart* q = m_40;
            float s = (t * q->m_138->m_b8->m_4->m_4->m_8 + 1.5f) * (q->m_8d4 - q->m_954 * 0.9f) * (float)q->m_5b8;
            r = s * q->m_138->m_c0->m_8 * gain * 0.0384f;
        }
        else
        {
            float a = fabsf(d);
            if (1.0f < a)
                a = 1.0f;
            r = m_40->m_138->m_c0->m_8 * m_40->m_8d4 * a * gain * 1.6f;
        }
    }
    else
    {
        r = m_40->m_8d4 * m_40->m_138->m_c0->m_c * m_40->m_138->m_c0->m_8;
    }
    Thing_PMR_Kart* p = m_40;
    if (!p->TestFlag(28) && p->m_5b8 == 4 && p->m_8ec < 0.0f)
        r *= -2.0f;
    if (p->TestFlag(27))
    {
        float m = 1.0f;
        if (p->m_a10)
            m = p->m_a10->m_4;
        return m * r;
    }
    if (p->m_97a)
        r *= p->m_138->m_b4->m_4->m_5c->m_4;
    return r;
}

PMR_KOFFSET(Thing_PMR_Kart, m_134, 0x134); PMR_KOFFSET(Thing_PMR_Kart, m_8d4, 0x8D4); PMR_KOFFSET(Thing_PMR_Kart, m_a10, 0xA10);
