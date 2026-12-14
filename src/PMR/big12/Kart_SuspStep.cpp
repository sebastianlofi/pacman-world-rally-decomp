#include "pmr/types.h"
#include "pmr/KartLayout.h"
#include "pmr/VSlots.h"
#include "pmr/Plane.h"
#include "pmr/Matrix.h"
#include "pmr/Memory.h"
#define PMR_ARRAYTEMPLATE_FILE "..\\..\\..\\..\\BSLibs\\Engine\\Utilities/ArrayTemplate.h"
#include "pmr/Array.h"
#include "pmr/TimeHandler.h"
#include "pmr/ThingManager_Process.h"
#include <math.h>

extern "C" float RandomAdd(float base, float range);

namespace CollisionLib { class CollisionActor_Base; }
typedef CollisionLib::CollisionActor_Base* KsElem;
template <class T> __forceinline bool ArrayAdd(Array<T>& a, const T& v)
{
    if (a.m_count == a.m_capacity && !a.Grow(0, 0))
        return false;
    a.m_count++;
    int i = a.m_count - 1;
    if (i != -1)
        a.m_data[i] = v;
    return true;
}

#if defined(_MSC_VER)
typedef void* KsRaw;
typedef u32* KsRawU32P;
#define PMR_KS_RAW(T, v) (v)
#else
typedef u32 KsRaw;
typedef u32 KsRawU32P;
#define PMR_KS_RAW(T, v) ((T)(__UINTPTR_TYPE__)(v))
#endif
struct KsSurf
{
    u8 pad0[0xC];
    float m_c;
    u8 m_10;
    u8 m_11;
    u16 m_12;
    int m_14;
    __w64 int m_18;
    void* m_1c;
    float m_20;
    void* m_24;
    float m_28;
    KsRaw m_2c;
    float m_30;
    KsRaw m_34;
    float m_38;
    u8 pad3c[PMR_VIEW_SIZE(0x10, 0x14)];
    float* m_4c;
    u8 pad50[PMR_VIEW_SIZE(0x14, 0x1C)];
    KsRawU32P m_64;
};
#if !defined(_MSC_VER) && __SIZEOF_POINTER__ == 8
static_assert(__builtin_offsetof(KsSurf, m_1c) == 0x20 && __builtin_offsetof(KsSurf, m_24) == 0x30
    && __builtin_offsetof(KsSurf, m_2c) == 0x3C && __builtin_offsetof(KsSurf, m_38) == 0x48
    && __builtin_offsetof(KsSurf, m_4c) == 0x60 && __builtin_offsetof(KsSurf, m_64) == 0x84,
    "KsSurf is not at the translated Script_SurfaceScript layout");
#endif
struct KsHit
{
    u8 pad0[PMR_VIEW_SIZE(0x14, 0x20)];
    int m_14;
    class KsListener* m_18;
    u8 pad1c[PMR_VIEW_SIZE(0x30 - 0x1C, 0x50 - 0x30)];
    Vector m_30;
    Vector m_40;
    u8 pad50[0x10];
    KsSurf* m_60;
    u8 pad64[PMR_VIEW_SIZE(0x70 - 0x64, 0x90 - 0x88)];
    Vector m_70;
    float m_80;
    u8 pad84[0xC];
    KsHit& operator=(const KsHit& o);
};
class KsListener { public: virtual void V00(); virtual void V01(); virtual void V02(); virtual void V03();
    virtual void V04(); virtual void V05(); virtual void V06(); virtual void V07(); virtual void V08(); PMR_THING_DTOR_SLOTS virtual void V09();
    virtual void V0A(); virtual void V0B(); virtual void V0C(); virtual void V0D(); virtual void V0E(); virtual void V0F();
    virtual void V10(); virtual void V11(); virtual void V12(); virtual void V13(); virtual void V14(); virtual void V15();
    virtual void V16(); virtual void V17(); virtual void V18(); virtual void V19(); virtual void V1A(); virtual void V1B();
    virtual void V1C(); virtual void V1D(); virtual void V1E(); virtual void V1F(); virtual void V20(); virtual void V21();
    virtual void V22(); virtual void V23(); virtual void V24(); virtual void V25(); virtual void V26(); virtual void V27();
    virtual struct KsBody* Body();
    virtual void V29();
    virtual void OnContact(Vector* pos, Vector* rot); };
struct KsBody { u8 pad[4]; float m_4; };
struct KsWheel
{
    Vector m_0;
    KsHit m_10;
    Plane m_a0;
    bool m_b0;
    bool m_b1;
    u8 padb2[0xC0 - 0xB2];
};
union KsCol { u32 v; struct { u8 r, g, b, a; }; };
struct KsSusp
{
    float m_0;
    s16 m_4;
    s16 m_6;
    int m_8;
    float m_c;
    union { u32 m_10; struct { u8 m_10pad[3]; u8 m_13; }; };
    u32 m_14;
    KsSurf* m_18;
    u8 pad1c[8];
    float m_24[4];
    u8 pad34[PMR_KPAD(0x620, 0x64C)];
};
struct KsJoint { u16 m_0; u8 m_2; u8 pad3; float m_4; float m_8; float m_c; u8 m_10; u8 pad11[3]; };
struct KsTuning { u8 pad0[PMR_VIEW_SIZE(0x38, 0x58)]; u32 m_38; KsJoint* m_3c; };
struct KsWheelDef { const Vector& Pos(int i) const { return m_pos[i]; } const Vector* PosP(int i) const { return &m_pos[i]; } Vector m_pos[4]; float m_40; u8 pad44[4]; float m_48; float m_4c; float m_50; float m_54; };
struct KsB8b { u8 pad0[PMR_VIEW_SIZE(8, 0x10)]; KsWheelDef* m_8; };
struct KsB8 { u8 pad0[PMR_VIEW_SIZE(4, 0x8)]; KsB8b* m_4; };
struct KsBoost { u8 pad0[4]; u32 m_4; int m_8; u16 m_c; u8 pade[2]; float m_10; int m_14; };
struct KsPhysBlk { float m_0; u8 pad4[0x20]; float m_24; float m_28; u8 pad2c[0xC]; KsBoost* m_38; int m_3c; };
struct KsP0 { u8 pad0[4]; u32 m_4; u32* m_8; };
struct KsPhys { KsP0* m_0; KsPhysBlk* m_4; };
struct KsGear { u8 pad0[8]; float m_8; };
struct KsGears { u8 pad0[PMR_VIEW_SIZE(0x18, 0x20)]; KsGear* m_18; };
struct KsSndRec { u8 pad[PMR_VIEW_SIZE(0xC, 0x18)]; };
struct KsModel
{
    u8 pad0[PMR_KSCRIPT(0xB4)];
    KsPhys* m_b4;
    KsB8* m_b8;
    KsTuning* m_bc;
    KsGears* m_c0;
    u8 padc4[PMR_KSCRIPT(0xD8) - PMR_KSCRIPT(0xC4)];
    KsSndRec* m_d8;
};
class KsMaskSrc { public: virtual void V0(); virtual void V1(); virtual void V2(); virtual int Mask(); };
namespace CollisionLib { class CollisionActor_Base; class CollisionManager
{
public:
    bool AddActorToExclusionList(void* key, u8 a, u8 b);
    void RemoveActorFromExclusionList(CollisionActor_Base* actor);
    bool RayCollides(const Vector* from, const Vector* dir, float len, KsHit* out, int n, int mask);
}; }
struct KsWorldObj { u8 pad0[PMR_VIEW_SIZE(0x1C, 0x20)]; KsMaskSrc m_1c; u8 pad20[PMR_VIEW_SIZE(0x40 - 0x20, 0x50 - 0x28)]; CollisionLib::CollisionManager m_40; u8 pad41[0x17]; void* m_58; };
#if defined(_MSC_VER)
#define KS_STATIC_MASK(o) ((o)->m_1c.Mask())
#else
static inline int KsStaticMask(KsWorldObj* o) { void* sub = &o->m_1c; typedef int (*Fn)(void*); return (*(Fn**)sub)[3](sub); }
#define KS_STATIC_MASK(o) KsStaticMask(o)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(KsWorldObj, m_40) == PMR_COLLISIONS_MANAGER && __builtin_offsetof(KsWorldObj, m_58) == PMR_COLLISIONS_MANAGER + 0x18), "KsWorldObj (pmr/Collisions_Process.h)");
#endif
struct KsRec60 { u8 pad0[8]; float m_8; u8 padc[PMR_VIEW_SIZE(0x41, 0x4D)]; u8 m_4d; };
class World_Process
{
public:
    u32 GetTotalTilesOfType(u32 key, u32 size);
    KsRec60* GetTileOfType(u32 key, u32 index, u32 size);
};
struct KsFxMsg
{
    u32 m_0;
    __w64 unsigned int m_4;
#if !(defined(__LP64__) || defined(_WIN64))
    u8 pad8[8];
#endif
    Vector m_pos;
    Vector m_rot;
    Vector m_vel;
    Quaternion_Base m_q;
    void* m_fx;
    __w64 unsigned int m_54;
    float m_58;
    float m_5c;
    u8 pad60[4];
    u8 m_64;
    u8 pad65[11];
};
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(KsFxMsg, m_pos) == 0x10 && __builtin_offsetof(KsFxMsg, m_fx) == 0x50 && __builtin_offsetof(KsFxMsg, m_54) == 0x58
              && __builtin_offsetof(KsFxMsg, m_58) == 0x60 && __builtin_offsetof(KsFxMsg, m_64) == 0x6C && __builtin_offsetof(KsRec60, m_4d) == 0x59),
              "KsFxMsg (EventSequence_InitData) / KsRec60 (WGX_TileDestructible) natively");
#endif
class SoundManager { public: void SetSoundSource(int voice, int kind, const void* value); };
#if defined(_MSC_VER)
class Particles_Process { public: void AddParticle(const void* pos, const void* vel, const void* acc, void* d, void* def, float arg, int age); };
#else
class Particles_Process { public: void AddParticle(const void* pos, const void* vel, const void* acc, void* d, void* def, float arg, float age); };
#endif
class GameSettings_Process_Game { public: bool IsPlayerComplete(u32 slot); };
class KsRumble { public: virtual void V0(); virtual void V1(); virtual void Pulse(int t); virtual void Set(int a, int b, s16 c); virtual void V4(); virtual void Strength(s16 v);
    virtual void V6(); virtual void V7(); virtual void V8(); virtual void V9(); virtual void V10(); virtual void V11(); virtual void Stop(); };
struct Player_Human { u8 pad[PMR_VIEW_SIZE(0x3C8, 0x408)]; KsRumble m_3c8; void PlayFFEffect(void* p);  KsRumble* Rumble() { return &m_3c8; } };
class KsPlayer
{
public:
    virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void V3();
    virtual Player_Human* Pad();
    virtual bool IsHuman();
    u8 pad4[PMR_VIEW_SIZE(0x48, 0x6C)];
    u32 m_4c;
    u8 pad50[0x10];
    u8 m_60;
};
class Motion
{
public:
    void ReleaseSlavesByType(u8 t);
    void InitAllSlavesNow(class Thing_PMR_Kart* k, void* r, u8 a, void* b);
    u8 m_0;
};
struct KsSeqDef { u8 pad[PMR_VIEW_SIZE(0x50, 0x68)]; void* m_50;   // the same Script_SurfaceScript
    void* m_54; float m_58; float m_5c; float m_60; };
u32 Thing_SoundSequence_Play(ThingManager_Process* w, void* seq, const Vector* pos, u8 flag, void* cond);
void Forward_414E50(void* p);

class Thing_PMR_Kart
{
public:
    virtual void V0(); virtual void V1();
    virtual Matrix* GetMatrix();
    virtual Vector* GetVelocity();
    virtual void V4(); virtual void V5(); virtual void V6(); virtual void V7(); virtual void V8();
#if !defined(_MSC_VER)
    virtual ~Thing_PMR_Kart();
#endif
    virtual void V9();
    virtual void V10(); virtual void V11(); virtual void V12(); virtual void V13(); virtual void V14(); virtual void V15();
    virtual void V16(); virtual void V17(); virtual void V18(); virtual void V19(); virtual void V20(); virtual void V21();
    virtual void V22(); virtual void V23(); virtual void V24(); virtual void V25(); virtual void V26(); virtual void V27();
    virtual void V28(); virtual void V29(); virtual void V30(); virtual void V31(); virtual void V32(); virtual void V33();
    virtual void V34(); virtual void V35(); virtual void V36(); virtual void V37(); virtual void V38(); virtual void V39();
    virtual void V40(); virtual void V41(); virtual void V42(); virtual void V43(); virtual void V44(); virtual void V45();
    virtual void V46(); virtual void V47(); virtual void V48(); virtual void V49(); virtual void V50(); virtual void V51();
    virtual void V52(); virtual void V53(); virtual void V54(); virtual void V55(); virtual void V56(); virtual void V57();
    virtual void V58(); virtual void V59(); virtual void V60(); virtual void V61(); virtual void V62(); virtual void V63();
    virtual void V64(); virtual void V65(); virtual void V66(); virtual void V67(); virtual void V68(); virtual void V69();
    virtual void V70(); virtual void V71(); virtual void V72(); virtual void V73(); virtual void V74(); virtual void V75();
    virtual void V76(); virtual void V77(); virtual void V78(); virtual void V79(); virtual void V80();
#if !defined(_MSC_VER)
    virtual bool IsOfType(u32 id); virtual u32 GetTypeID();
#endif
    virtual void V81();
    virtual void V82(); virtual void V83();
    virtual bool CanBoost();

    PMR_KVGAP16 u8 pad10[PMR_KPAD(0x10, 0x18)];
    ThingManager_Process* m_18;
    u8 pad1c[PMR_KPAD(0x1C, 0x28)];
    KsPlayer* m_28;
    u8 pad2c[4];
    u32 m_30;
    u32 m_34;
    u8 pad38[PMR_KPAD(0x38, 0x134)];
    u32 m_134;
    KsModel* m_138;
    u8 pad13c[PMR_KPAD(0x13C, 0x140)];
    Vector m_140;
    u8 pad150[PMR_KPAD(0x150, 0x250)];
    Motion m_250;
    u8 pad251[PMR_KPAD(0x251, 0x265)];
    u8 m_265;
    u8 pad266[PMR_KPAD(0x266, 0x268)];
    struct { Matrix* m_0; }* m_268;
    u8 pad26c[PMR_KPAD(0x26C, 0x500)];
    Vector m_500;
    u8 pad510[PMR_KPAD(0x510, 0x5A0)];
    Vector m_5a0;
    u8 pad5b0[8];
    u32 m_5b8;
    u8 pad5bc[4];
    KsSeqDef* m_5c0;
    u8 pad5c4[PMR_KPAD(0x5C4, 0x5EC)];
    KsSusp m_susp[4];
    u8 pad76c[PMR_KPAD(0x76C, 0x8C0)];
    u32 m_8c0;
    u8 pad8c4[0x14];
    int m_8d8;
    u8 pad8dc[0xC];
    float* m_8e8;
    float m_8ec;
    u8 pad8f0[0x14];
    int m_904;
    u8 pad908[PMR_KPAD(0x908, 0x934)];
    int m_934;
    u8 pad938[4];
    int m_93c;
    u8 pad940[8];
    float m_948;
    u8 pad94c[0xC];
    int m_958;
    int m_95c;
    KsBoost* m_960;
    struct { int m_0; s16 m_4; u8 pad6[2]; float m_8; }* m_964;
    u8 pad968[PMR_KPAD(0x968, 0x976)];
    u8 m_976;
    u8 pad977[0x11];
    float m_988;
    u8 pad98c[0x38];
    int m_9c4;
    float m_9c8;
    float m_9cc;
    float m_9d0;
    float m_9d4;
    u8 pad9d8[8];
    int m_9e0;
    u8 pad9e4[PMR_KPAD(0x9E4, 0xA10)];
    __w64 unsigned int m_a10;
    u8 pada14[8];
    int m_a1c;
    u8 pada20[4];
    float m_a24;
    u8 pada28[PMR_KPAD(0xA28, 0xA90)];
    KsWheel m_wheels[4];

    bool TestFlag30(int bit) { return (m_30 >> bit) & 1; }
    bool TestFlag(int bit) { return (m_134 >> bit) & 1; }
    KsWheelDef* Def() { return m_138->m_b8->m_4->m_8; }
    KsWorldObj* Obj() { return (KsWorldObj*)m_18->m_pCollisions; }
    Matrix* Bone(u32 i) { return (m_268 && i < m_265) ? &m_268->m_0[i] : 0; }
    KsPhysBlk* Blk() { return m_138->m_b4->m_4; }
    SoundManager* Snd() { return ((SoundManager*)m_18->m_pSoundManager); }
    GameSettings_Process_Game* Rules() { return ((GameSettings_Process_Game*)m_18->m_pGameSettings); }
    bool RulesReady(u32 s) { return ((GameSettings_Process_Game*)m_18->m_pGameSettings)->IsPlayerComplete(s); }
    bool RulesReady2(u32 s) { return Rules()->IsPlayerComplete(s); }

    void HandlePreTeleport();
    void ProcessForce(const Vector* at, const Vector* dir, float amount);
    void SelectAnim(int id);
    void DriveStep();
    KsPlayer* Driver() { return m_28; }
    void ComputeSuspensionForces();
};

struct KsOrder { int v[4]; int& operator[](u32 i) { return v[i]; } };
struct KsOrder2 { int v[4]; KsOrder2(int a, int b, int c, int d) { v[0] = a; v[1] = b; v[2] = c; v[3] = d; } int operator[](u32 i) const { return v[i]; } };
struct KsOrder3 { int v[4]; int Get(u32 i) const { return v[i]; } int* Ptr() { return v; } };
// FUNCTION: PMR 0x004307F0 // PSP: Thing_PMR_Kart::ComputeSuspensionForces()
void Thing_PMR_Kart::ComputeSuspensionForces()
{
    Vector grav;
    grav = Vector_Base::m_zero;
    float* bestSnd = 0;
    float bestLoad = 0.0f;
    float rumble = 0.0f;
    float loads[4];
    loads[0] = 0.0f;
    loads[1] = 0.0f;
    loads[2] = 0.0f;
    loads[3] = 0.0f;
    KsPlayer* player = m_28;
    Vector up;
    up = (Vector&)GetMatrix()->m[1];
    Vector down;
    down = (Vector&)GetMatrix()->m[1];
    down.Negate();
    m_5b8 = 0;
    Vector spin;
    spin.Transform(m_140, *GetMatrix());
    m_948 = 0.0f;
    if (fabsf(m_8ec) < 1.0f)
    {
        float a = fabsf(m_8ec);
        up.x *= a;
        up.z *= a;
        up.Flatten((Vector&)GetMatrix()->m[2]);
        up.Normalize();
        down = up;
        down.Negate();
    }
    int mask = KS_STATIC_MASK(Obj());
    Obj()->m_40.AddActorToExclusionList(this, 1, 1);
    ArrayStatic<KsElem, 10, 0> list;
    u32 n = m_18->m_pWorld->GetTotalTilesOfType(0xD, 0x60);
    for (u32 j = 0; j < n; j++)
    {
        KsRec60* r = m_18->m_pWorld->GetTileOfType(0xD, j, 0x60);
        if (r->m_4d)
        {
            KsElem e = *(KsElem*)&r->m_8;
            if (e)
                ArrayAdd(list, e);
        }
    }
    Obj()->m_58 = &list;
    Plane ground;
    float comp;
    float len;
    u32 wi = 0;
    KsOrder order;
    order[0] = 3;
    order[1] = 2;
    order[2] = 1;
    order[3] = 0;
    KsWheel* w = m_wheels;
    for (; wi < 4; wi++, w++)
    {
        w->m_0.Transform(Def()->Pos(order[wi]), *GetMatrix());
        Vector from;
        from = w->m_0;
        from.ScaleSub(down, Def()->m_40);
        len = Def()->m_40 + Def()->m_40 + Def()->m_4c;
        if ((!m_28 || !m_28->IsHuman()) && wi && m_wheels[0].m_b0)
        {
            w->m_10 = m_wheels[0].m_10;
            Vector to;
            to = from;
            to.ScaleAdd(down, len * 20.0f);
            float d0 = from.Distance(ground);
            float d1 = to.Distance(ground);
            if (d0 > 0.0f && d1 < 0.0f)
            {
                w->m_b0 = true;
                w->m_10.m_80 = d0 / (d0 - d1) * len * 20.0f;
                w->m_10.m_30 = from;
                w->m_10.m_30.ScaleAdd(down, w->m_10.m_80);
                w->m_b1 = (w->m_10.m_80 < len) ? true : false;
            }
            else
            {
                w->m_b0 = false;
                w->m_b1 = false;
            }
        }
        else
        {
            bool hit = Obj()->m_40.RayCollides(&from, &down, len * 20.0f, &w->m_10, 4, mask);
            w->m_b0 = hit;
            w->m_b1 = (hit && w->m_10.m_80 < len) ? true : false;
            if (hit)
            {
                Vector nrm;
                nrm = w->m_10.m_40;
                ground(nrm, w->m_10.m_30);
                w->m_a0 = ground;
                w->m_10.m_70.Zero();
                if (!w->m_10.m_14 && w->m_10.m_18)
                    w->m_10.m_18->OnContact(&w->m_10.m_30, &w->m_10.m_70);
            }
        }
    }
    Obj()->m_40.RemoveActorFromExclusionList((CollisionLib::CollisionActor_Base*)this);
    if (m_28 && !m_28->IsHuman())
    {
        if (m_wheels[0].m_b1 != m_wheels[1].m_b1)
        {
            m_wheels[0].m_b1 = false;
            m_wheels[1].m_b1 = false;
        }
        else if (m_wheels[0].m_b1 && m_988 < 1.0f)
            m_wheels[0].m_10.m_80 = m_wheels[1].m_10.m_80;
    }
    for (wi = 0; wi < 4; wi++)
    {
        if (m_wheels[wi].m_b1 && m_wheels[wi].m_10.m_40.y > 0.1f)
        {
            comp = Def()->m_40 + Def()->m_40 - m_wheels[wi].m_10.m_80;
            if (m_wheels[wi].m_b1)
                comp += Def()->m_4c;
            KsSurf* s = m_wheels[wi].m_10.m_60;
            Vector rel;
            rel.Sub(m_wheels[wi].m_10.m_30, (Vector&)GetMatrix()->m[3]);
            Vector cr;
            cr.Cross(m_500, rel);
            Vector vel;
            vel.Add(*GetVelocity(), cr);
            if (!TestFlag(11) || (m_960 && !((u8*)m_960)[0x20]))
                m_948 += s->m_c;
            if (s->m_10 && m_958 <= 0)
            {
                HandlePreTeleport();
                m_95c = s->m_14;
            }
            m_5b8++;
            if (m_wheels[wi].m_10.m_70.MagnitudeSquared() > 1.0f)
            {
                Vector fwd;
                fwd = (Vector&)GetMatrix()->m[2];
                fwd.Flatten(m_5a0);
                Vector imp;
                imp.ScaleSub(*GetVelocity(), fwd, m_a24 * m_8ec);
                imp += m_wheels[wi].m_10.m_70;
                imp.Normalize();
                m_134 |= 0x4000;
                float f = Blk()->m_24;
                if (player && !player->IsHuman())
                    f = Blk()->m_28;
                KsListener* l = !m_wheels[wi].m_10.m_14 ? m_wheels[wi].m_10.m_18 : 0;
                ProcessForce(&m_wheels[wi].m_10.m_30, &imp, f * l->Body()->m_4 * 3.0f);
            }
            float* ld = &loads[wi];
            *ld = comp * Def()->m_50;
            Vector n2;
            n2 = m_wheels[wi].m_10.m_40;
            grav += n2;
            if (n2.y < 0.45f)
                ProcessForce((Vector*)GetMatrix()->m[3], &n2, *ld);
            else
            {
                float d = comp + Def()->m_40;
                float dv = (DotProduct(down, vel));
                float sp = Def()->m_54 * m_9d4 * dv + *ld;
                if (sp * *ld > 0.0f)
                {
                    Vector at;
                    at.ScaleAdd(m_wheels[wi].m_0, down, d);
                    at.w = 1.0f;
                    ProcessForce(&at, &up, sp);
                }
            }
        }
        else
            m_948 += 1.0f;
    }
    m_948 *= 0.25f;
    if (m_5b8)
    {
        m_5a0 = grav;
        m_5a0.Normalize();
        if (!TestFlag(6) && TestFlag(5))
        {
            m_134 &= ~0x20;
            if (m_904 > Blk()->m_3c && m_904 < 100000 && Blk()->m_38 && m_138 == *(KsModel**)((u8*)this + PMR_KART(0x248)))
            {
                if (m_960)
                {
                    if (CanBoost() && !m_960->m_14)
                    {
                        KsBoost* nb = Blk()->m_38;
                        if (!nb->m_14)
                        {
                            float cur = 0.0f;
                            float nxt = 0.0f;
                            switch (m_960->m_8)
                            {
                            case 0:
                                cur = ((float)(int)m_960->m_c * 0.01f) * m_138->m_c0->m_18[m_8c0].m_8;
                                break;
                            case 1:
                                cur = m_960->m_10;
                                break;
                            }
                            switch (nb->m_8)
                            {
                            case 0:
                                nxt = ((float)(int)nb->m_c * 0.01f) * m_138->m_c0->m_18[m_8c0].m_8;
                                break;
                            case 1:
                                nxt = nb->m_10;
                                break;
                            }
                            if ((float)m_8d8 * cur < (float)nb->m_4 * nxt)
                            {
                                m_960 = 0;
                                m_8d8 = 0;
                            }
                        }
                    }
                    if (m_960)
                        goto done;
                }
                m_960 = Blk()->m_38;
                SelectAnim(Blk()->m_38->m_4);
            }
        done:
            m_134 &= ~0x800000;
            m_904 = 10000;
            m_9e0 = 0;
            m_250.ReleaseSlavesByType(0x28);
        }
    }
    else
    {
        if (TestFlag(6))
            m_134 = m_134 & ~0x40 | 0x20;
        if (!TestFlag(23) && !TestFlag(6) && TestFlag(5) && m_904 > Blk()->m_3c && m_9e0 != -1)
        {
            m_250.ReleaseSlavesByType(0x3C);
            m_134 |= 0x800000;
            m_976 = 0;
            m_250.InitAllSlavesNow(this, &m_138->m_d8[8], 0x28, 0);
            m_9e0 = 1000;
        }
        m_5a0 = (Vector&)Matrix_Base::m_identity.m[1];
    }
    KsHit hit;
    if (m_9d0 >= 0.0f && !TestFlag(25))
    {
        float acc = 0.0f;
        if (m_9c4 <= 0 || !m_964 || m_964->m_0 == 0)
            acc = Blk()->m_0;
        else
        {
            switch (m_964->m_0)
            {
            case 1:
                {
                    const int& pct = m_964->m_4;
                    acc = (float)pct * Blk()->m_0 * 0.01f;
                }
                break;
            case 2:
                acc = m_964->m_8;
                break;
            }
        }
        if (Obj()->m_40.RayCollides((Vector*)GetMatrix()->m[3], &down, m_9cc, &hit, 4, mask))
            GetVelocity()->ScaleAdd(up, (m_9cc - hit.m_80) * (1.0f / g_fDeltaTimeSec));
        m_9d0 = acc * g_fDeltaTimeSec + m_9d0;
        m_9cc = m_9d0 * g_fDeltaTimeSec + m_9cc;
    }
    m_134 &= ~0x8000000;
    m_a10 = 0;
    if (!TestFlag(25))
    {
        {
            for (wi = 0; wi < m_138->m_bc->m_38; wi++)
            {
                KsJoint* j = &m_138->m_bc->m_3c[wi];
                Vector cp(0.0f, 0.0f, 0.0f, 0.0f);
                Vector bu, bf, bs;
                u8 n = j->m_2;
                if (n)
                {
                    Matrix* b = Bone(j->m_0 - n);
                    bu = (Vector&)b->m[1];
                    bf = (Vector&)b->m[2];
                    bs = (Vector&)b->m[0];
                }
                else
                {
                    bu = (Vector&)GetMatrix()->m[1];
                    bf = (Vector&)GetMatrix()->m[2];
                    bs = (Vector&)GetMatrix()->m[0];
                }
                Vector dn;
                dn = bu;
                dn.Negate();
                bool on = false;
                u32 k;
                if (wi < 4)
                    k = wi;
                else
                    k = (wi & 1) | 2;
                Matrix* bb = Bone(j->m_0);
                len = j->m_4 + j->m_4 + j->m_8;
                if (m_wheels[k].m_b0)
                {
                    Vector p;
                    p.x = bb->m[3][0] - dn.x * j->m_4;
                    p.y = bb->m[3][1] - dn.y * j->m_4;
                    p.z = bb->m[3][2] - dn.z * j->m_4;
                    Vector q;
                    q = p;
                    q.ScaleAdd(dn, len);
                    Vector nn;
                    nn = m_wheels[k].m_10.m_40;
                    Plane pl;
                    pl(nn, m_wheels[k].m_10.m_30);
                    float d0 = p.Distance(pl);
                    float d1 = q.Distance(pl);
                    if (d0 > 0.0f && d1 < 0.0f)
                    {
                        on = true;
                        len = d0 / (d0 - d1) * len;
                        hit = m_wheels[k].m_10;
                        hit.m_80 = len;
                    }
                }
                m_susp[wi].m_13 = 0;
                float v = j->m_4 + j->m_4 - len;
                if (on)
                {
                    len = (v + j->m_8) + j->m_4;
                    KsSurf* s = hit.m_60;
                    m_susp[wi].m_18 = s;
                    float ld = loads[wi];
                    if (!TestFlag(27) && s && s->m_18)
                    {
                        m_134 |= 0x8000000;
                        m_a10 = s->m_18;
                    }
                    if (ld > bestLoad && s && s->m_4c)
                    {
                        bestSnd = s->m_4c;
                        bestLoad = ld;
                    }
                    cp = (Vector&)bb->m[3];
                    cp.ScaleAdd(dn, len);
                    Vector rel;
                    rel.Sub(cp, (Vector&)GetMatrix()->m[3]);
                    Vector cr;
                    cr.Cross(m_500, rel);
                    Vector vel;
                    vel.Add(*GetVelocity(), cr);
                    Vector side;
                    side = vel;
                    side.ScaleSub(bf, m_8ec);
                    side -= hit.m_70;
                    Vector tv;
                    tv = hit.m_40;
                    side.Flatten(tv);
                    *(Vector*)m_susp[wi].m_24 = side;
                    float speed = side.Magnitude();
                    if (j->m_10 && s->m_24 && Def()->m_48 != 0.0f && speed > 20.0f)
                    {
                        float t = 450.0f - (speed - 20.0f) * Def()->m_48 * 3.0f;
                        if (t < 50.0f)
                            t = 50.0f;
                        else if (t > 1000.0f)
                            t = 1000.0f;
                        m_susp[wi].m_6 += (u16)g_iDeltaTimeMS;
                        if ((s16)m_susp[wi].m_6 > 0x32)
                        {
                            float a = t * 0.01f;
                            do
                            {
                                KsFxMsg msg;
                                msg.m_fx = s->m_24;
                                msg.m_pos = cp;
                                msg.m_rot = (Vector&)Quaternion_Base::m_identity;
                                msg.m_vel = *GetVelocity();
                                msg.m_54 = 0;
                                msg.m_q.Identity();
                                msg.m_5c = a;
                                msg.m_64 = (m_30 >> 27) & 1;
                                msg.m_58 = 0.0f;
                                msg.m_0 = m_34;
                                msg.m_4 = 0;
                                m_18->CreateThing((Thing_Base*)this, 0x129960A0, &msg);
                                m_susp[wi].m_6 -= 0x32;
                            } while ((s16)m_susp[wi].m_6 > 0x32);
                        }
                    }
                    float a1;
                    if (s->m_1c && (a1 = fabsf(m_8ec)) > 50.0f)
                    {
                        int lim = (int)((50.0f / a1) * s->m_20 + speed) + 10;
                        if ((u32)lim > 200)
                            lim = 200;
                        m_susp[wi].m_6 += (u16)g_iDeltaTimeMS;
                        if ((s16)m_susp[wi].m_6 > lim)
                        {
                            do
                            {
                                KsFxMsg msg;
                                msg.m_fx = s->m_1c;
                                msg.m_pos = cp;
                                msg.m_rot = (Vector&)Quaternion_Base::m_identity;
                                msg.m_vel = *GetVelocity();
                                msg.m_54 = 0;
                                msg.m_q.Identity();
                                msg.m_58 = 0.0f;
                                msg.m_5c = 0.0f;
                                msg.m_64 = (m_30 >> 27) & 1;
                                msg.m_0 = m_34;
                                msg.m_4 = 0;
                                m_18->CreateThing((Thing_Base*)this, 0x129960A0, &msg);
                                m_susp[wi].m_6 -= (u16)lim;
                            } while ((s16)m_susp[wi].m_6 > lim);
                        }
                    }
                    float a2;
                    if (m_a24 < 1.0f && s->m_34 && (a2 = fabsf(m_8ec)) > 50.0f)
                    {
                        int lim = (int)((50.0f / a2) * s->m_38 + speed) + 10;
                        if ((u32)lim > 200)
                            lim = 200;
                        m_susp[wi].m_6 += (u16)g_iDeltaTimeMS;
                        if ((s16)m_susp[wi].m_6 > lim)
                        {
                            do
                            {
                                KsFxMsg msg;
                                msg.m_fx = PMR_KS_RAW(void*, s->m_34);
                                msg.m_pos = cp;
                                msg.m_rot = (Vector&)Quaternion_Base::m_identity;
                                msg.m_vel = *GetVelocity();
                                msg.m_54 = 0;
                                msg.m_q.Identity();
                                msg.m_58 = 0.0f;
                                msg.m_5c = 0.0f;
                                msg.m_64 = (m_30 >> 27) & 1;
                                msg.m_0 = m_34;
                                msg.m_4 = 0;
                                m_18->CreateThing((Thing_Base*)this, 0x129960A0, &msg);
                                m_susp[wi].m_6 -= (u16)lim;
                            } while ((s16)m_susp[wi].m_6 > lim);
                        }
                    }
                    if (s->m_2c && speed > 60.0f && ld > 60.0f)
                    {
                        u16 lim = (u16)(int)((62500.0f / ld) * s->m_30);
                        m_susp[wi].m_4 += (u16)g_iDeltaTimeMS;
                        if ((s16)m_susp[wi].m_4 > lim)
                        {
                            do
                            {
                                len = Def()->m_48 * m_8ec * 0.3f;
                                Vector base;
                                base = (Vector&)Quaternion_Base::m_identity;
                                float rnd = RandomAdd(5.0f, 30.0f);
                                rnd *= Def()->m_48;
                                Vector acc2(0.0f, -0.0001f, 0.0f, 1.0f);
                                Vector pv;
                                pv.x = (GetVelocity()->x * 1.02f - bf.x * len + bu.x * rnd) * 0.001f;
                                pv.y = (GetVelocity()->y * 1.02f - bf.y * len + bu.y * rnd) * 0.001f;
                                pv.z = (GetVelocity()->z * 1.02f - bf.z * len + bu.z * rnd) * 0.001f;
                                m_18->m_pParticles->AddParticle(&cp, &pv, &acc2, &base, PMR_KS_RAW(void*, s->m_2c), 1.0f, 0);
                                m_susp[wi].m_4 -= lim;
                            } while ((s16)m_susp[wi].m_4 > lim);
                        }
                    }
                    if (m_138->m_b4->m_0->m_4 > 0 && j->m_10 && s->m_11 != 1)
                    {
                        float r = ld * 0.0005f;
                        KsCol snd;
                        snd.v = *m_138->m_b4->m_0->m_8;
                        u32 vol = 0x1F4;
                        u8 hi = snd.a;
                        if (r < 0.01f)
                            r = 0.01f;
                        else if (r > 1.0f)
                            r = 1.0f;
                        if (speed > 30.0f)
                        {
                            rumble = 0.3f * r + rumble;
                            if (s->m_11 == 2)
                            {
                                snd.v = *PMR_KS_RAW(u32*, s->m_64);
                                vol = s->m_12;
                            }
                            if (TestFlag(14))
                            {
                                snd.a = (u8)(int)(r * 128.0f);
                                if (snd.a > hi)
                                    snd.a = hi;
                            }
                            else
                                snd.a = 0;
                            if (r > 0.01f)
                            {
                                m_susp[wi].m_10 = snd.v;
                                m_susp[wi].m_14 = vol;
                            }
                        }
                        else
                            rumble = ((speed * 0.033333335f) * r) * 0.3f + rumble;
                    }
                }
                m_susp[wi].m_c = v;
                m_susp[wi].m_0 = v;
                if (v > j->m_c)
                    m_susp[wi].m_0 = j->m_c;
            }
        }
        if (m_5b8 > 1)
        {
            KsSeqDef* sd = (KsSeqDef*)m_susp[0].m_18;
            if (sd == (KsSeqDef*)m_susp[1].m_18)
            {
                m_a1c += g_iDeltaTimeMS;
                if (m_8ec != 0.0f && sd && (sd->m_50 || sd->m_54))
                {
                    float hi = sd->m_60;
                    float lo = sd->m_5c;
                    float t = 1.0f - fabsf(m_8ec) / sd->m_58;
                    if (t < 0.0f)
                        t = 0.0f;
                    int per = (int)((hi - lo) * t + lo);
                    if ((float)per < hi)
                    {
                        if (m_a1c > per)
                        {
                            if (sd->m_50)
                                Thing_SoundSequence_Play(m_18, ((KsSeqDef*)m_susp[0].m_18)->m_50, (Vector*)GetMatrix()->m[3], 1, Driver());
                            if (((KsSeqDef*)m_susp[0].m_18)->m_54 && !m_28->m_60 && m_28->IsHuman())
                                m_28->Pad()->PlayFFEffect(((KsSeqDef*)m_susp[0].m_18)->m_54);
                            m_a1c -= per;
                        }
                        goto after;
                    }
                }
            }
        }
        m_a1c = 0;
    }
    else
    {
        m_a1c = 0;
        for (u32 i = 0; i < m_138->m_bc->m_38; i++)
        {
            m_susp[i].m_8 = 0;
            m_susp[i].m_4 = 0;
            m_susp[i].m_6 = 0;
            m_susp[i].m_13 = 0;
            m_susp[i].m_c = 0;
            m_susp[i].m_0 = 0;
            ((Vector*)m_susp[i].m_24)->Zero();
            m_susp[i].m_18 = 0;
        }
    }
after:
    if (m_93c != -1)
    {
        float zero = 0.0f;
        if (bestSnd && player && !RulesReady(player->m_4c))
        {
            if (m_958 > 0)
                rumble = 0.0f;
            else if (rumble > 1.0f)
                rumble = 1.0f;
            if (bestSnd != m_8e8)
            {
                float f = *bestSnd;
                ((SoundManager*)m_18->m_pSoundManager)->SetSoundSource(m_93c, 8, &f);
                m_8e8 = bestSnd;
            }
            else
            {
                ((SoundManager*)m_18->m_pSoundManager)->SetSoundSource(m_93c, 0, &rumble);
                Snd()->SetSoundSource(m_93c, 5, (Vector*)GetMatrix()->m[3]);
                Snd()->SetSoundSource(m_93c, 6, GetVelocity());
            }
        }
        else
        {
            ((SoundManager*)m_18->m_pSoundManager)->SetSoundSource(m_93c, 0, &zero);
            if (m_934 != -1)
                ((SoundManager*)m_18->m_pSoundManager)->SetSoundSource(m_934, 0, &zero);
        }
    }
    DriveStep();
    if (player && !player->m_60 && player->Pad() && !RulesReady(player->m_4c))
    {
        if (m_5b8)
        {
            s16 a = (s16)(int)((1.0f - m_8ec * 0.004f) * 16383.0f);
            if (a < 0)
                a = 0;
            player->Pad()->Rumble()->Strength(a);
            s16 b = (s16)(int)((m_8ec * 0.004f) * 16383.0f);
            if (b < 0)
                b = 0;
            player->Pad()->Rumble()->Set(0, 0xFFFF, b);
            player->Pad()->Rumble()->Pulse(10);
        }
        else
            player->Pad()->Rumble()->Stop();
    }
    Obj()->m_58 = 0;
}

PMR_KOFFSET(Thing_PMR_Kart, m_134, 0x134); PMR_KOFFSET(Thing_PMR_Kart, m_93c, 0x93C); PMR_KOFFSET(Thing_PMR_Kart, m_wheels, 0xA90);

#if !defined(_MSC_VER)
KsHit& KsHit::operator=(const KsHit& o) { __builtin_memcpy((void*)this, &o, sizeof(KsHit)); return *this; }
static_assert(sizeof(KsHit) == PMR_VIEW_SIZE(0x90, 0xB0), "KsHit (CollisionLib::CollisionInfo, pmr/KartLayout.h)"); static_assert(offsetof(KsHit, m_18) == PMR_VIEW_SIZE(0x18, 0x28) && offsetof(KsHit, m_30) == PMR_VIEW_SIZE(0x30, 0x50) && offsetof(KsHit, m_70) == PMR_VIEW_SIZE(0x70, 0x90) && offsetof(KsHit, m_80) == PMR_VIEW_SIZE(0x80, 0xA0), "KsHit: CollisionInfo m_b.m_4 / m_rot / +0x70 / m_time");
#endif
