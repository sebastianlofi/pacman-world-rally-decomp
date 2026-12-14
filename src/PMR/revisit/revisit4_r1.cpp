#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/KartLayout.h"
#include "pmr/KartExtrapolator.h"
#include "pmr/VSlots.h"
#include "pmr/Memory.h"
#include "pmr/TimeHandler.h"
#include "pmr/Singleton.h"
#include "pmr/SoundManager.h"

extern "C" void AudioLib_SetAllVoicesState(int a, int b);
class StreamingAudio { public: void PauseAll(int on); };
struct SoundVoice { u8 pad[0x4c]; bool m_paused; u8 pad4D[0x13]; };

// FUNCTION: PMR 0x0049E310 // PSP: SoundManager::Pause(char)
void SoundManager::Pause(char p)
{
    bool change = false;
    if (p) {
        if (++m_pause == 1) change = true;
    } else if (m_pause > 0) {
        if (--m_pause == 0) change = true;
    }
    if (!change) return;
    if (p) {
        AudioLib_SetAllVoicesState(1, 3); AudioLib_SetAllVoicesState(0, 3);
        m_lib->PauseAll(1);
    } else {
        AudioLib_SetAllVoicesState(1, 2); AudioLib_SetAllVoicesState(0, 2);
        m_lib->PauseAll(0);
    }

    if (m_voices) {
        for (int i = 0; i < m_voiceCount; i++)
            m_voices[i].m_paused = p == 1;
    }
}

class C423800_Vec { public: C423800_Vec& operator=(const C423800_Vec& o); C423800_Vec& Reset(); float x, y, z, w; };
float Dot_47A5A0(const C423800_Vec* a, const C423800_Vec* b);
inline float Dot(const C423800_Vec* a, const C423800_Vec* b) { return Dot_47A5A0(a, b); }
struct C423800_Frame { C423800_Vec m_side, m_up, m_fwd, m_pos; };
struct S423800_Tuning { u32 data[PMR_SIZEOF_KsWheel / 4]; };
class C423800_Kart
{
public:
    virtual void V0(); virtual void V1();
    virtual C423800_Frame* GetXform();
    virtual C423800_Vec* GetVelocity();
    C423800_Vec* Forward() { return &GetXform()->m_fwd; }
    u8 pad4[PMR_KPAD(0x4, 0x5A0)];
    C423800_Vec m_5a0;
    u8 pad5b0[PMR_KPAD(0x5B0, 0x8D4)];
    float m_8d4;
    u8 pad8d8[PMR_KPAD(0x8D8, 0x8F8)];
    u32 m_8f8;
    u8 pad8fc[PMR_KPAD(0x8FC, 0x954)];
    float m_954; float Steer() const { return m_954; }
    u8 pad958[PMR_KPAD(0x958, 0x9D4)];
    u32 m_9d4;
    u8 pad9d8[PMR_KPAD(0x9D8, 0xA90)];
    S423800_Tuning m_a90;
};
class KartPositionExtrapolator
{
public:
    u8 pad0[0x40];
    C423800_Kart* m_kart;
    u32 m_44;
    u32 m_48;
    u8 pad4c[PMR_KPE_WHEEL - PMR_KPE_4C];
    S423800_Tuning m_tuning;
    C423800_Vec m_110;
    float m_120, m_124, m_128;
    u8 pad12c[4];
    C423800_Vec m_130;
    float GetSteeringScalar();
    void UpdateKart(C423800_Kart* k);
};
// FUNCTION: PMR 0x00423800 // PSP: KartPositionExtrapolator::UpdateKart(Thing_PMR_Kart*)
void KartPositionExtrapolator::UpdateKart(C423800_Kart* k)
{
    m_kart = k;
    m_48 = k->m_8f8;
    m_44 = k->m_9d4;
    m_110 = k->m_5a0;
    float s = GetSteeringScalar();
    m_120 = s * k->GetXform()->m_up.x;
    m_124 = s * k->GetXform()->m_up.y;
    m_128 = s * k->GetXform()->m_up.z;
    m_tuning = m_kart->m_a90;
    float speed = Dot(k->GetVelocity(), &k->GetXform()->m_fwd);
    if (speed > 30.0f && k->Steer() * k->m_8d4 <= 0.0f)
    {
        float f = (k->m_8d4 * 0.1f - k->Steer() * 0.35f) * speed * 1e-5f;
        m_130.x = f * k->GetXform()->m_side.x;
        m_130.y = f * k->GetXform()->m_side.y;
        m_130.z = f * k->GetXform()->m_side.z;
    }
    else
        m_130.Reset();
}

#ifndef R4_V1
#define R4_V1(n) virtual void n();
#define R4_V4(n) R4_V1(n##0) R4_V1(n##1) R4_V1(n##2) R4_V1(n##3)
#define R4_V16(n) R4_V4(n##0) R4_V4(n##1) R4_V4(n##2) R4_V4(n##3)
#endif
class __declspec(align(16)) C43E070_Vec
{
public:
    C43E070_Vec& operator=(const C43E070_Vec& o);
    void SetScaled(const C43E070_Vec& v, float s);
    float Length();
    void operator+=(const C43E070_Vec& o);
    float x, y, z, w;
};
struct S43E070_Hit { u8 pad0[4]; class C43E070_Obj* m_4; };
class C43E070_Obj
{
public:
    R4_V4(a0) R4_V4(a1) R4_V1(a20) PMR_THING_DTOR_SLOTS R4_V1(a21) R4_V1(a22) R4_V1(a23) R4_V4(a3) R4_V16(b) R4_V4(c0) R4_V4(c1) R4_V4(c2) R4_V1(d0) R4_V1(d1) R4_V1(d2)
    virtual float Sweep(const C43E070_Vec* from, float radius, const C43E070_Vec* dir, float best, S43E070_Hit* hit);
    u8 pad4[PMR_VIEW_SIZE(0x2C, 0x54)];
    u32 m_flags;
    bool TestFlag(int bit) { return (m_flags >> bit) & 1; }
};
struct S43E070_Entry { u32 m_0; C43E070_Obj* m_obj; u32 m_8; };
class C43E070_Grid { public: R4_V1(a0) PMR_VDTOR_2ND R4_V1(a1) R4_V1(a2) R4_V1(a3) R4_V4(b) R4_V4(c) R4_V1(d0) R4_V1(d1) R4_V1(d2) virtual u32 Query(C43E070_Vec* sphere, u32 mask, S43E070_Entry* out, u32 max); };
class C43E070
{
public:
    u8 pad0[PMR_VIEW_SIZE(0x18, 0x1C)];
    u8 m_18;
    u8 pad19[PMR_VIEW_SIZE(0x28 - 0x19, 0x38 - 0x1D)];
    C43E070_Grid* m_28;
    bool TestImpl(u32 mask, const C43E070_Vec* from, float radius, const C43E070_Vec* dir, float* dist, S43E070_Hit* hit);
    bool Test(u32 mask, const C43E070_Vec* from, float radius, const C43E070_Vec* dir, float* dist, S43E070_Hit* hit);
};
__forceinline bool C43E070::TestImpl(u32 mask, const C43E070_Vec* from, float radius, const C43E070_Vec* dir, float* dist, S43E070_Hit* hit)
{
    float best = *dist;
    C43E070_Vec half;
    half.SetScaled(*dir, *dist * 0.5f);
    float r = half.Length() + radius;
    half += *from;
    C43E070_Vec sphere;
    sphere = half;
    sphere.w = r;
    S43E070_Entry list[0x200];
    u32 n = m_28->Query(&sphere, mask, list, 0x200);
    if (n > 0)
    {
        S43E070_Entry* e = list;
        for (; n != 0; n--, e++)
        {
            C43E070_Obj* o = e->m_obj;
            if (o && !(o->m_flags & 0x9000) && !o->TestFlag(2))
            {
                float d = o->Sweep(from, radius, dir, best, hit);
                if (d < *dist)
                {
                    if (hit)
                        hit->m_4 = o;
                    best = d;
                }
            }
        }
    }
    if (best < *dist)
    {
        *dist = best;
        return true;
    }
    return false;
}

// FUNCTION: PMR 0x0043E070
bool C43E070::Test(u32 mask, const C43E070_Vec* from, float radius, const C43E070_Vec* dir, float* dist, S43E070_Hit* hit)
{
    bool r = false;
    if (m_18)
        r = TestImpl(mask, from, radius, dir, dist, hit);
    return r;
}

struct S421080_Flags { u8 m_0; u8 m_1; };
struct S421080_Inner { int m_0; S421080_Flags* m_4; };
class Script_TargetType { public: int m_0; S421080_Inner* m_4; };
class ThingTargetData; class Script_TargetSelection; class ThingTarget;
class KartOwner { public: R4_V1(v0) PMR_VDTOR_2ND R4_V1(v1) R4_V1(v2) R4_V1(v3) virtual __w64 int IsActive(); u8 pad4[PMR_VIEW_SIZE(0x48, 0x6C)]; int m_4c; u8 pad50[0x10]; u8 m_60; };
struct S4215B0_Race { u8 pad[PMR_VIEW_SIZE(0x18, 0x30)]; __w64 int* m_18; __w64 int* m_1c; __w64 int* m_20; };
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || __builtin_offsetof(S4215B0_Race, m_20) == 0x40, "S4215B0_Race: WorldGameRules::m_eyes natively");
#endif
class GameSettings_Process
{
public:
    u32 GetCodeVariable(int code, int a, int b, int c, int d);
    void SetCodeVariable(int code, int a, int b, int c, int d, int e);
};
class GameSettings_Process_Game : public GameSettings_Process { public: S4215B0_Race* GetGameData(); };
struct S4215B0_Game { u8 pad[PMR_THINGMANAGER_GAMESETTINGS]; GameSettings_Process_Game* m_100; };
struct S4215B0_Handle { S4215B0_Handle() { m_0 = 0; m_4 = 0; } int m_0, m_4; };
class C4215B0_Res { public: virtual void V0(); PMR_VDTOR_2ND virtual void* Get(); };
struct S4215B0_Link { int m_id; u8 pad4[PMR_VIEW_SIZE(0xC, 0x14)]; C4215B0_Res* m_10; };
struct S4215B0_Msg
{
    S4215B0_Msg(u8 type, int id) { m_id = id; m_type = type; }
    void Send(void* res, S4215B0_Handle h) PMR_NATIVE_SYMBOL("_ZN7C42B4204SendEP14C415520_Socket12S415520_Addr");
    u8 m_type;
    int m_id;
    u8 pad8[0x1C];
};
class Thing_Base
{
public:
    R4_V1(a00) R4_V1(a01) R4_V1(a02) R4_V1(a03) R4_V1(a10) R4_V1(a11) R4_V1(a12) R4_V1(a13) R4_V1(a20)
#if !defined(_MSC_VER)
    virtual ~Thing_Base();
#endif
    R4_V1(a21) R4_V1(a22) R4_V1(a23) R4_V1(a30) R4_V1(a31) R4_V1(a32) R4_V1(a33) R4_V16(b) R4_V16(c) R4_V16(d) R4_V16(e) R4_V1(f0)
#if !defined(_MSC_VER)
    virtual bool IsOfType(u32 id); virtual u32 GetTypeID();
#endif
    virtual void ChangeScript(__w64 int script);
    virtual bool ValidateTarget(Script_TargetType* r, ThingTargetData* a, Script_TargetSelection* b, ThingTarget* c, float* d,
                                float* e);
};
class Thing_PMR_Kart : public Thing_Base
{
public:
    u8 pad4[PMR_KPAD(0x4, 0xC)];
    S4215B0_Link* m_c;
    u8 pad10[PMR_KPAD(0x10, 0x18)];
    S4215B0_Game* m_18;
    u8 pad1c[PMR_KPAD(0x1C, 0x28)];
    KartOwner* m_28;
    u8 pad2c[4];
    u32 m_flags;
    u8 pad34[PMR_KPAD(0x34, 0x130)];
    int m_130;
    bool TestFlag(int bit) { return (m_flags >> bit) & 1; }
    bool Allowed(S421080_Flags* f);
#if !defined(_MSC_VER)
    virtual u32 GetWorldTileType();
#endif
    virtual bool ValidateTarget(Script_TargetType* r, ThingTargetData* a, Script_TargetSelection* b, ThingTarget* c, float* d,
                                float* e);
    GameSettings_Process_Game* Rules() { return m_18->m_100; }
    bool HasLink() { return m_c != 0; }
    static int IdOf(S4215B0_Link*& l) { if (l) return l->m_id; return -1; }
    static void* ResOf(S4215B0_Link*& l) { if (l) { C4215B0_Res* r = l->m_10; if (r) return r->Get(); } return 0; }
    void ActivateEyes();
};
__forceinline bool Thing_PMR_Kart::Allowed(S421080_Flags* f)
{
    KartOwner* s = m_28;
    if (s && s->IsActive()) {
        if (f->m_0)
            goto ok;
    } else if (f->m_1)
        goto ok;
    return false;
ok:
    return true;
}

// FUNCTION: PMR 0x00421080 // PSP: Thing_PMR_Kart::ValidateTarget(Script_TargetType*, ThingTargetData*, Script_TargetSelection*, ThingTarget*, float*, float*)
bool Thing_PMR_Kart::ValidateTarget(Script_TargetType* r, ThingTargetData* a, Script_TargetSelection* b, ThingTarget* c,
                                    float* d, float* e)
{
    bool ok = false;
    if (!TestFlag(15)) {
        S421080_Flags* f = r->m_4->m_4;
        if (Allowed(f))
            ok = Thing_Base::ValidateTarget(r, a, b, c, d, e);
    }
    return ok;
}

// FUNCTION: PMR 0x004215B0 // PSP: Thing_PMR_Kart::ActivateEyes()
void Thing_PMR_Kart::ActivateEyes()
{
    if (!TestFlag(27) && HasLink())
    {
        S4215B0_Msg msg(2, IdOf(m_c));
        S4215B0_Handle h;
        msg.Send(ResOf(m_c), h);
    }
    ChangeScript(*Rules()->GetGameData()->m_20);
    m_130 = 4000;
    if (m_28 && !m_28->m_60)
    {
        Rules()->SetCodeVariable(0x7E6, m_28->m_4c, 0, 0, 0, 0);
        Rules()->SetCodeVariable(0x7E6, m_28->m_4c, 0, 0, 1, 0);
    }
}

PMR_KOFFSET(C423800_Kart, m_5a0, 0x5A0); PMR_KOFFSET(C423800_Kart, m_954, 0x954); PMR_KOFFSET(C423800_Kart, m_a90, 0xA90);
PMR_KOFFSET(Thing_PMR_Kart, m_130, 0x130);
PMR_KPE_OFFSET(KartPositionExtrapolator, m_kart, PMR_KPE_KART) PMR_KPE_OFFSET(KartPositionExtrapolator, m_44, PMR_KPE_44)
PMR_KPE_OFFSET(KartPositionExtrapolator, m_48, PMR_KPE_48) PMR_KPE_OFFSET(KartPositionExtrapolator, m_tuning, PMR_KPE_WHEEL)
PMR_KPE_OFFSET(KartPositionExtrapolator, m_110, PMR_KPE_110) PMR_KPE_OFFSET(KartPositionExtrapolator, m_120, PMR_KPE_120)
PMR_KPE_OFFSET(KartPositionExtrapolator, m_130, PMR_KPE_130)
PMR_VIEW_SIZE_CHECK(KartPositionExtrapolator, PMR_SIZEOF_KartPositionExtrapolator) PMR_VIEW_SIZE_CHECK(S423800_Tuning, PMR_SIZEOF_KsWheel)
