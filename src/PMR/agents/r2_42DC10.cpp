#include "pmr/types.h"
#include "pmr/KartLayout.h"
#include "pmr/VSlots.h"
#include "pmr/Matrix.h"
#include "pmr/TimeHandler.h"
#include <math.h>
#include "pmr/Singleton.h"
#include "pmr/ThingManager_Process.h"

class KdMtx;
class KdV
{
public:
    float x, y, z, w;
    KdV() {}
    KdV(float x_, float y_, float z_, float w_);
    KdV& operator=(const KdV& o);
    void Identity();
    void Normalize();
    void operator+=(const KdV& v);
    void SetDiff(const KdV& a, const KdV& b);
    void AddScaled(const KdV& v, float s);
    void SetCross(const KdV& a, const KdV& b);
    void Transform(const KdV& v, const KdMtx& m);
    float Length();
    float LenSq();
    void SetAxisAngle(const KdV& axis, float angle);
    void RemoveComponent(const KdV& n);
    float Dot(const KdV& o);
    void ProjectOnPlane(const KdV* v, const KdV* n);
};
float Dot_47A5A0(const KdV& a, const KdV& b);
inline float KdV::Dot(const KdV& o) { return Dot_47A5A0(*this, o); }
class __declspec(align(16)) KdVA : public KdV { public: KdVA() {} KdVA(float x_, float y_, float z_, float w_) : KdV(x_, y_, z_, w_) {} KdVA& operator=(const KdV& o) { KdV::operator=(o); return *this; } };
#if defined(_MSC_VER)
class __declspec(align(16)) KdVB : public KdV { public: KdVB(float x_, float y_, float z_, float w_); };
#else
class __declspec(align(16)) KdVB : public KdV { public: KdVB(float x_, float y_, float z_, float w_) : KdV(x_, y_, z_, w_) {} };
#endif
float Dot_47A5A0(const KdV& a, const KdV& b);
inline float DotF(const KdV& a, const KdV& b) { return ((void)0, Dot_47A5A0(a, b)); }
#if !defined(_MSC_VER)
static inline double DotX87(const KdV& a, const KdV& b) { return ((double)a.x * b.x + (double)a.y * b.y) + (double)a.z * b.z; }
#endif
#if defined(_MSC_VER)
typedef int Kd4B3A10_C;
#else
typedef float Kd4B3A10_C;
#endif
float Smooth_4B3A10(float diff, float rate, float a, float b, Kd4B3A10_C c, float eps);
class KdMtx { public: KdV m_0; KdV m_10; KdV m_20; KdV m_pos; void Set(const KdMtx& m);  void SetRotation(const KdV& q, float scale);  };
class __declspec(align(16)) KdMtxA : public KdMtx {};
class KdGlob80 { public: bool Check(u32 id); };

struct KdSurf { u8 pad0[PMR_VIEW_SIZE(0x3C, 0x4C)]; int m_3c; void** m_40; float m_44; float m_48; };
struct __declspec(align(16)) KdHit
{
    u8 pad0[PMR_VIEW_SIZE(0x14, 0x20)];
    int m_14;
    __w64 int m_18;
    u8 pad1c[PMR_VIEW_SIZE(0x14, 0x20)];
    KdV m_30;
    KdV m_40;
    u8 pad50[0x10];
    KdSurf* m_60;
    u8 pad64[PMR_VIEW_SIZE(0x2C, 0x28)];
    bool IsSet();
};
struct KdQ4 { u32 a, b, c, d; };
struct __declspec(align(16)) KdFxMsg
{
    u32 m_0;
    union { __w64 unsigned int m_4; u8 m_4pad[PMR_VIEW_SIZE(0xC, 8)]; };

    KdV m_pos;
    KdQ4 m_rot;
    KdV m_vel;
    KdV m_q;
    void* m_fx;
    __w64 unsigned int m_54;   // (the player)
    float m_58;
    float m_5c;
    u8 pad60[4];
    u8 m_64;
    u8 pad65[11];
};
#if !defined(_MSC_VER)
static_assert(sizeof(KdHit) == PMR_SIZEOF_CollisionInfo && __builtin_offsetof(KdHit, m_30) == 0x50 && __builtin_offsetof(KdHit, m_60) == 0x80, "KdHit: CollisionLib::CollisionInfo natively");
static_assert(__builtin_offsetof(KdFxMsg, m_pos) == 0x10 && __builtin_offsetof(KdFxMsg, m_fx) == 0x50 && __builtin_offsetof(KdFxMsg, m_58) == 0x60 && __builtin_offsetof(KdFxMsg, m_64) == 0x6C, "KdFxMsg: EventSequence_InitData natively");
static_assert(__builtin_offsetof(KdSurf, m_3c) == 0x4C && __builtin_offsetof(KdSurf, m_44) == 0x58, "KdSurf: Script_SurfaceScript natively");
#endif
struct KdBoost { u8 pad0[4]; u32 m_4; int m_8; u16 m_c; u16 m_e; float m_10; int m_14; float m_18; };
struct KdStage { u32 m_0; u32 m_4; KdBoost* m_8; void* m_c; void* m_10; };
struct KdP0 { u8 pad0[PMR_VIEW_SIZE(0xC, 0x10)]; u32 m_c; KdStage* m_10; };
struct KdLim { float m_0; u8 pad4[4]; float m_8; };
struct KdPhysBlk { float m_0; u8 pad4[4]; float m_8; float m_c; u8 pad10[0x10]; float m_20; float m_24; float m_28; u8 pad2c[PMR_VIEW_SIZE(0x30, 0x4C)]; KdLim* m_5c; };
struct KdSndB { u8 pad0[4]; u32 m_4; u8 pad8; u8 m_9; };
struct KdSndDef { u32 m_0; u8 m_4; u8 m_5; u8 pad6[2]; KdSndB* m_8; };
struct KdPhys { KdP0* m_0; KdPhysBlk* m_4; u8 pad8[PMR_VIEW_SIZE(4, 0x8)]; KdSndDef* m_c; };
struct KdB8b { u8 pad0[PMR_VIEW_SIZE(4, 0x8)]; float* m_4; void* m_8; float m_c; float m_10; float m_14; float m_18; float m_1c; float m_20; u8 pad24[4]; float m_28; float m_2c; float m_30; };
struct KdB8 { u8 pad0[PMR_VIEW_SIZE(4, 0x8)]; KdB8b* m_4; };
struct KdGear { float m_0; float m_4; float m_8; };
struct KdGears { float m_0; float m_4; u8 pad8[8]; KdBoost* m_10; u8 pad14[PMR_VIEW_SIZE(4, 0x8)]; KdGear* m_18; u8 m_1c; };
struct KdSndRec { u8 pad[PMR_VIEW_SIZE(0xC, 0x18)]; };
struct KdModel
{
    u8 pad0[PMR_KSCRIPT(0xB4)];
    KdPhys* m_b4;
    KdB8* m_b8;
    u8* m_bc;
    KdGears* m_c0;
    u8 padc4[PMR_KSCRIPT(0xD4) - PMR_KSCRIPT(0xC4)];
    u32 m_d4;
    KdSndRec* m_d8;
};
namespace CollisionLib { class CollisionActor_Base; class CollisionManager
{
public:
    bool AddActorToExclusionList(void* key, u8 a, u8 b);
    void RemoveActorFromExclusionList(CollisionActor_Base* actor);
}; }
class Collisions_Process
{
public:
    u8 pad0[PMR_COLLISIONS_MANAGER]; CollisionLib::CollisionManager m_40;
    bool RayHitsTerrainAndObjects(u32 mask, const KdV* from, const KdV* d, float* io, KdHit* hit, int max, u8 a);
};
struct KdVolRec { u8 pad0[PMR_VIEW_SIZE(4, 8)]; __w64 unsigned int m_4; };
struct KdVol { u8 pad0[PMR_VOLUME_PARAMS]; KdVolRec* m_4c; };
class Volumes_Process { public: KdVol* IsSegmentWithinVolumesOfType(const KdV* from, const KdV* to, int kind); };
class SoundManager { public: void SetSoundSource(int voice, int kind, const void* value);  void Start(int voice);
#if defined(_MSC_VER) && !defined(__clang__)
    int CreateSoundSource(int group, int flag);
#else
    int CreateSoundSource(u8 group, u8 flag);
#endif
 };
class GameSettings_Process { public: u32 Query(int code, u32 a, int b, int c, int d); };
class KdInput
{
public:
    virtual void V0();
    virtual bool Held(int a, int b, int c);
    virtual bool Pressed(int a, int b, int c);
    virtual void V3();
    virtual float Analog(int a);
    virtual void V5(); virtual void V6(); virtual void V7(); virtual void V8();
    virtual bool Locked(int a);
    u8 pad4[0x29C];
    float m_2a0;
};
class KdPlayer
{
public:
    virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void V3();
    virtual __w64 int Pad();
    virtual bool IsHuman();
    virtual KdInput* Input();
    u8 pad4[PMR_VIEW_SIZE(0x44, 0x68)];
    u32 m_48;
    u32 m_4c;
    u8 pad50[0x10];
    u8 m_60;
    bool Flag1() { return (m_48 >> 1) & 1; }
};
class Motion
{
public:
    void ReleaseSlavesByType(u8 t);
    void InitAllSlavesNow(class Thing_PMR_Kart* k, void* r, u8 a, void* b);
    u8 m_0;
};
struct KdHover { int m_0; s16 m_4; u8 pad6[2]; float m_8; };

class Thing_PMR_Kart
{
public:
    virtual void V0(); virtual void V1();
    virtual KdMtx* GetXform();
    virtual KdV* GetVelocity();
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

    u8 pad4[PMR_KPAD(0x4, 0x18)];
    ThingManager_Process* m_18;
    u8 pad1c[PMR_KPAD(0x1C, 0x28)];
    KdPlayer* m_28;
    u8 pad2c[4];
    u32 m_30;
    u32 m_34;
    u8 pad38[PMR_KPAD(0x38, 0xA0)];
    KdQ4 m_a0;
    u8 padb0[PMR_KPAD(0xB0, 0x124)];
    u32 m_124;
    u8 pad128[0xC];
    u32 m_134;
    KdModel* m_138;
    u8 pad13c[PMR_KPAD(0x13C, 0x248)];
    KdModel* m_248;
    u8 pad24c[PMR_KPAD(0x24C, 0x250)];
    Motion m_250;
    u8 pad251[PMR_KPAD(0x251, 0x490)];
    KdV m_490;
    KdV m_4a0;
    KdV m_4b0;
    u8 pad4c0[0x40];
    KdV m_500;
    u8 pad510[0x40];
    KdV m_550;
    u8 pad560[PMR_KPAD(0x560, 0x5A0)];
    KdV m_5a0;
    u8 pad5b0[8];
    u32 m_5b8;
    u8 pad5bc[PMR_KPAD(0x5BC, 0x8C0)];
    u32 m_8c0;
    u8 pad8c4[0x10];
    float m_8d4;
    int m_8d8;
    int m_8dc;
    u8 pad8e0[PMR_KPAD(0x8E0, 0x8EC)];
    float m_8ec;
    int m_8f0;
    u8 pad8f4[4];
    int m_8f8;
    int m_8fc;
    int m_900;
    int m_904;
    u8 pad908[PMR_KPAD(0x908, 0x928)];
    __w64 unsigned int m_928;
    u32 m_92c;
    u8 m_930;
    u8 pad931[0xF];
    int m_940;
    u8 pad944[4];
    float m_948;
    u8 pad94c[8];
    float m_954;
    int m_958;
    u8 pad95c[PMR_KPAD(0x95C, 0x960)];
    KdBoost* m_960;
    KdHover* m_964;
    u8 pad968[PMR_KPAD(0x968, 0x976)];
    u8 m_976;
    u8 pad977;
    u8 m_978;
    u8 pad979;
    u8 m_97a;
    u8 pad97b[5];
    float m_980;
    float m_984;
    float m_988;
    u8 pad98c[4];
    KdV m_990;
    u8 pad9a0[0x10];
    float m_9b0;
    u8 pad9b4[4];
    float m_9b8;
    u8 pad9bc[8];
    int m_9c4;
    u8 pad9c8[4];
    u32 m_9cc;
    float m_9d0;
    float m_9d4;
    u8 pad9d8[0x18];
    float m_9f0;
    u8 pad9f4[PMR_KPAD(0x9F4, 0xA08)];
    u32 m_a08;
    float m_a0c;
    float* m_a10;
    u8 pada14[0x10];
    float m_a24;

    bool TestFlag30(int bit) { return (m_30 >> bit) & 1; }
    bool TestFlag(int bit) { return (m_134 >> bit) & 1; }
    Collisions_Process* Obj() { return m_18->m_pCollisions; }
    __forceinline KdPhysBlk* Blk() { return m_138->m_b4->m_4; }
    __forceinline KdB8b* Tun() { return m_138->m_b8->m_4; }
    __forceinline KdGear* Gear() { return &m_138->m_c0->m_18[m_8c0]; }
    KdStage* Stage() { return &m_138->m_b4->m_0->m_10[m_930]; }
    SoundManager* Snd() { return (SoundManager*)m_18->m_pSoundManager; }
    Volumes_Process* Vols() { return m_18->m_pVolumes; }
    __forceinline u32 Query(int code, u32 arg) { return Rules()->Query(code, arg, 0, 0, 0); }
    __forceinline float CoastDecel()
    {
        if (m_8f0 < 750)
            return 10.0f;
        m_8f0 = 750;
        if (m_8ec < 20.0f)
            return 60.0f;
        float dd = DotF(GetXform()->m_20, *GetVelocity());
        return dd * dd * 0.0022222223f + 20.0f;
    }
    __forceinline float Decel() { float d = g_fDeltaTimeSec * Tun()->m_18; if (m_978) d *= 5.0f; return d; }
    __forceinline void ClampMin(float& v, float lim) { if (lim > v) v = lim; }
    GameSettings_Process* Rules() { return m_18->m_pGameSettings; }

    void RefreshAngularVelocity();
    void SelectAnim(u32 id);
    void ProcessImpulse(const KdV* n, const KdV* p, const KdV* v, float e);
    bool IsInputEnabled();
    void DriveAlongNavPath();
    void DriveStep();
};
PMR_KOFFSET(Thing_PMR_Kart, m_134, 0x134); PMR_KOFFSET(Thing_PMR_Kart, m_248, 0x248); PMR_KOFFSET(Thing_PMR_Kart, m_490, 0x490); PMR_KOFFSET(Thing_PMR_Kart, m_550, 0x550);
PMR_KOFFSET(Thing_PMR_Kart, m_5a0, 0x5A0); PMR_KOFFSET(Thing_PMR_Kart, m_8c0, 0x8C0); PMR_KOFFSET(Thing_PMR_Kart, m_8ec, 0x8EC); PMR_KOFFSET(Thing_PMR_Kart, m_928, 0x928);
PMR_KOFFSET(Thing_PMR_Kart, m_940, 0x940); PMR_KOFFSET(Thing_PMR_Kart, m_954, 0x954); PMR_KOFFSET(Thing_PMR_Kart, m_964, 0x964); PMR_KOFFSET(Thing_PMR_Kart, m_976, 0x976);
PMR_KOFFSET(Thing_PMR_Kart, m_97a, 0x97A); PMR_KOFFSET(Thing_PMR_Kart, m_980, 0x980); PMR_KOFFSET(Thing_PMR_Kart, m_990, 0x990); PMR_KOFFSET(Thing_PMR_Kart, m_9b0, 0x9B0);
PMR_KOFFSET(Thing_PMR_Kart, m_9c4, 0x9C4); PMR_KOFFSET(Thing_PMR_Kart, m_9d4, 0x9D4); PMR_KOFFSET(Thing_PMR_Kart, m_9f0, 0x9F0); PMR_KOFFSET(Thing_PMR_Kart, m_a08, 0xA08);
PMR_KOFFSET(Thing_PMR_Kart, m_a24, 0xA24); PMR_KOFFSET(Thing_PMR_Kart, m_124, 0x124); PMR_KOFFSET(Thing_PMR_Kart, m_a0, 0xA0);
PMR_OFFSET(KdPhysBlk, m_5c, 0x5C); PMR_OFFSET(KdB8b, m_30, 0x30); PMR_OFFSET(KdHit, m_60, 0x60); PMR_SIZE(KdHit, 0x90);
PMR_OFFSET(KdFxMsg, m_64, 0x64); PMR_OFFSET(KdModel, m_d8, 0xD8); PMR_OFFSET(KdPlayer, m_60, 0x60);
PMR_OFFSET(KdInput, m_2a0, 0x2A0); PMR_OFFSET(KdGears, m_1c, 0x1C);

// GLOBAL: PMR 0x004FC718
extern const volatile float g_4FC718 = 0.0078125f;

// FUNCTION: PMR 0x0042DC10 // STANDIN: volatile stick operands and m_138 read order the head pair
void Thing_PMR_Kart::DriveStep()
{
    KdPlayer* player = m_28;
    float maxSpeed = m_9f0;
    if (m_97a && maxSpeed > m_138->m_b4->m_4->m_5c->m_8)
        maxSpeed = m_138->m_b4->m_4->m_5c->m_8;
    m_550 = *GetVelocity();
    if (CanBoost())
        maxSpeed = 1.0f;
    else if (m_a08 > 0 && maxSpeed >= 1.0f)
        maxSpeed = maxSpeed * m_a0c;
    union { float steer; u32 vol; };
    float accel;
    float top0;
    if (player)
    {
        float rate = m_138->m_c0->m_4;
        float stick = *(volatile float*)&player->Input()->m_2a0 * g_4FC718;
        KdGear* g = &(*(KdModel* volatile*)&m_138)->m_c0->m_18[m_8c0];
        accel = g->m_0;
        bool braking = false;
        float accel2 = g->m_4;
        steer = stick;
        float top = maxSpeed * g->m_8;
        top0 = top;
        if (!IsInputEnabled())
        {
            if (!player->m_60 && player->Pad() && Query(2000, player->m_4c))
            {
                DriveAlongNavPath();
                steer = player->Input()->m_2a0 * 0.0078125f;
            }
            else
                steer = 0.0f;
        }
        else if (steer == 0.0f && m_980 > 0.0f)
            steer = m_984;
        m_980 = Smooth_4B3A10(m_980, 1.0f, 0.0f, 0.0f, 0, 0.0001f) + m_980;
        float want = steer * -0.7853982f;
        if (m_900 <= 0)
        {
            if (want > m_8d4)
            {
                m_8d4 = (g_fDeltaTimeSec * rate + m_8d4);
                if (m_8d4 > want)
                    m_8d4 = want;
            }
            else
            {
                m_8d4 = m_8d4 - g_fDeltaTimeSec * rate;
                if (m_8d4 < want)
                    m_8d4 = want;
            }
        }
        if (m_248 == m_138)
        {
            if (player->Input()->Pressed(5, 0, 0))
            {
                m_9b0 = -GetXform()->m_20.x;
                m_9b8 = -GetXform()->m_20.z;
            }
        }
        if (m_248 == m_138 && m_8ec > 5.0f && player->Input()->Held(5, 0, 0))
        {
            m_134 |= 0x4000;
            if (!TestFlag(18))
            {
                if (m_8ec > 40.0f && m_5b8 && fabsf(m_954) > 0.35f)
                {
                m_134 |= 0x40000;
                m_250.InitAllSlavesNow(this, m_138->m_b4->m_0->m_10[m_930].m_c, 4, m_138->m_bc + PMR_VIEW_SIZE(0x40, 0x68));
                m_250.InitAllSlavesNow(this, m_138->m_b4->m_0->m_10[m_930].m_10, 9, m_138->m_bc + PMR_VIEW_SIZE(0x48, 0x78));
                if (m_940 == -1)
                {
                    KdSndDef* sd = m_138->m_b4->m_c;
                    if (sd)
                    {
                        m_940 = Snd()->CreateSoundSource(sd->m_5, 0x1F);
                        u32 id = sd->m_0;
                        Snd()->SetSoundSource(m_940, 8, &id);
                        Snd()->SetSoundSource(m_940, 5, &GetXform()->m_pos);
                        if (!sd->m_4)
                        {
                            KdSndB* b = sd->m_8;
                            vol = b->m_9;
                            Snd()->SetSoundSource(m_940, 2, b);
                            Snd()->SetSoundSource(m_940, 3, &sd->m_8->m_4);
                            Snd()->SetSoundSource(m_940, 0xC, &vol);
                        }
                        Snd()->Start(m_940);
                    }
                }
                }
            }
            else
            {
                if (m_8ec < 35.0f || !m_5b8)
                {
                    m_250.ReleaseSlavesByType(4);
                    m_250.ReleaseSlavesByType(9);
                    m_134 &= ~0x40000;
                }
            }
        }
        else if (TestFlag(18))
        {
            m_250.ReleaseSlavesByType(4);
            m_250.ReleaseSlavesByType(9);
            m_134 &= ~0x40000;
        }
        if (TestFlag(11))
        {
            float k = 1.0f;
            if (TestFlag(1))
                k = 0.25f;
            if (!CanBoost())
            {
                if (m_138->m_d4 > 1)
                    m_250.InitAllSlavesNow(this, &m_138->m_d8[1], 1, 0);
                m_134 |= 0x4000;
                GetVelocity()->AddScaled(GetXform()->m_20, k * 60.0f);
            }
            m_134 &= ~0x802;
            m_8d8 = m_8dc;
        }
        if (m_8d8 > 0 && m_958 <= 0)
        {
            KdBoost* bst = m_960;
            m_8d8 -= g_iDeltaTimeMS;
            if (m_8d8 <= 0)
            {
                m_960 = 0;
                m_250.ReleaseSlavesByType(1);
            }
            if (bst || (bst = m_138->m_c0->m_10) != 0)
            {
                switch (bst->m_8)
                {
                case 1:
                    top = bst->m_10;
                    break;
                case 0:
                    {
                        float f = (float)bst->m_c * 0.01f;
                        top = f * Gear()->m_8;
                    }
                    break;
                }
                switch (bst->m_14)
                {
                case 2:
                    m_8ec = top;
                    if (m_5b8 > 0)
                    {
                        KdVA dir;
                        if (GetVelocity()->LenSq() > 0.0f)
                        {
                            dir = *GetVelocity();
                            dir.Normalize();
                        }
                        else
                            dir = GetXform()->m_20;
                        GetVelocity()->x = dir.x * top;
                        GetVelocity()->y = dir.y * top;
                        GetVelocity()->z = dir.z * top;
                    }
                    break;
                case 1:
                    accel = bst->m_18;
                    accel2 = bst->m_18;
                    break;
                case 0:
                    {
                        KdGear* g = Gear();
                        float f = (float)bst->m_e * 0.01f;
                        accel = f * g->m_0;
                        accel2 = f * g->m_4;
                    }
                    break;
                }
            }
        }
        bool coast = true;
        if (IsInputEnabled() && (player->Input()->Held(0, 0, 0) || (CanBoost() && !player->Input()->Held(1, 0, 0))))
        {
            if (TestFlag(14))
                accel = accel2;
            if (top * m_948 < m_8ec)
            {
                if (m_978)
                    m_8ec = m_8ec - g_fDeltaTimeSec * m_138->m_b8->m_4->m_18 * 5.0f;
                else
                    m_8ec = m_8ec - g_fDeltaTimeSec * m_138->m_b8->m_4->m_18;
            }
            else if (m_8ec >= 0.0f)
            {
                if (top == top0)
                    m_978 = 0;
                m_8ec = player->Input()->Analog(0) * ((1.0f - m_a24) * 5.0f + 1.0f) * g_fDeltaTimeSec * accel + m_8ec;
            }
            else
            {
                if (top == top0)
                    m_978 = 0;
                m_8ec = 0.0f;
                m_134 |= 0x4000;
            }
            coast = false;
            m_8f0 = 0;
        }
        if ((m_a24 < 1.0f || fabsf((float)(int)(m_8ec < 5.0f)) != 0.0f) && IsInputEnabled() && player->Input()->Held(0, 0, 0) && player->Input()->Held(1, 0, 0))
            m_a24 = 0.0f;
        else
        {
            m_a24 = g_fDeltaTimeSec * 1.3f + m_a24;
            if (m_a24 > 1.0f)
                m_a24 = 1.0f;
        }
        if (m_5b8 > 0 && m_a24 > 0.0f)
        {
            if ((IsInputEnabled() && m_a24 > 0.0f && player->Input()->Held(1, 0, 0)) ||
                (m_8ec > 0.0f && (Query(0x7D5, 0) || (player->Pad() && (Query(2000, player->m_4c) || m_28->Flag1())))))
            {
                if (m_5b8 > 0)
                {
                    KdB8b* t = m_138->m_b8->m_4;
                    accel = 1.0f;
                    float brake = t->m_c;
                    if (!coast)
                        accel = 0.5f;
                    if (TestFlag(28))
                        accel = 0.0f;
                    if ((m_134 & 0x8004000) || m_97a)
                        brake = t->m_14;
                    if (m_28 && m_28->Flag1())
                        m_8ec = m_8ec - (g_fDeltaTimeSec * t->m_c);
                    else if (!Query(0x7D5, 0) && !(player->Pad() && Query(2000, player->m_4c)))
                        m_8ec = m_8ec - (player->Input()->Analog(1) * g_fDeltaTimeSec) * brake * accel;
                    else
                        m_8ec = m_8ec - (m_138->m_b8->m_4->m_c * 0.6f) * g_fDeltaTimeSec * accel;
                    ClampMin(m_8ec, -(maxSpeed * m_138->m_c0->m_0));
                    coast = false;
                    m_8f0 = 0;
                }
                braking = true;
            }
        }
        if (coast)
        {
            m_8f0 += g_iDeltaTimeMS;
            float before = m_8ec;
            if (top * m_948 < m_8ec)
            {
                if (m_978)
                    m_8ec = m_8ec - g_fDeltaTimeSec * m_138->m_b8->m_4->m_18 * 5.0f;
                else
                    m_8ec = m_8ec - g_fDeltaTimeSec * m_138->m_b8->m_4->m_18;
            }
            else if (m_8ec > 0.0f)
            {
                if (top == top0)
                    m_978 = 0;
                if (m_8f0 < 750)
                    rate = 10.0f;
                else
                {
                    m_8f0 = 750;
                    if (m_8ec < 20.0f)
                        rate = 60.0f;
                    else
                    {
                        float dd = GetXform()->m_20.Dot(*GetVelocity());
                        rate = dd * dd * 0.0022222223f + 20.0f;
                    }
                }
                m_8ec = m_8ec - g_fDeltaTimeSec * rate;
            }
            else
            {
                if (top == top0)
                    m_978 = 0;
                m_8ec = g_fDeltaTimeSec * m_138->m_b8->m_4->m_10 + m_8ec;
            }
            if (before * m_8ec <= 0.0f)
                m_8ec = 0.0f;
        }
        if (braking)
        {
            if (m_8ec < 0.0f)
            {
                if (!TestFlag(24))
                {
                    m_134 &= ~0x10;
                    m_250.ReleaseSlavesByType(3);
                    m_134 |= 0x1000000;
                    if (m_138->m_d4 >= 3)
                        m_250.InitAllSlavesNow(this, &m_138->m_d8[3], 3, 0);
                }
            }
            else
            {
                if (!TestFlag(4))
                {
                    m_134 &= ~0x1000000;
                    m_250.ReleaseSlavesByType(3);
                    m_134 |= 0x10;
                    if (m_138->m_d4 >= 2)
                        m_250.InitAllSlavesNow(this, &m_138->m_d8[2], 3, 0);
                }
                if (!player->Input()->Held(0, 0, 0) && fabsf(player->Input()->m_2a0) > 100.0f)
                    m_134 |= 0x10000000;
            }
        }
        else if (TestFlag(4) || TestFlag(24))
        {
            m_134 &= ~0x1000010;
            m_250.ReleaseSlavesByType(3);
        }
    }
    else
        m_8ec = 0.0f;
    if (!player || player->Input()->Held(0, 0, 0) || !player->Input()->Held(1, 0, 0) || fabsf(player->Input()->m_2a0) < 100.0f)
        m_134 &= ~0x10000000;
    if (TestFlag(28))
    {
        m_8ec = GetVelocity()->Dot(GetXform()->m_20);
        float yaw = -player->Input()->m_2a0 * m_138->m_b8->m_4->m_30 * m_8ec;
        m_4b0.AddScaled(GetXform()->m_10, yaw);
        m_4b0.AddScaled(m_500, -GetXform()->m_10.Dot(m_5a0) * m_138->m_b8->m_4->m_2c);
        m_134 |= 0x4000;
        KdVA drag(-m_138->m_b8->m_4->m_28 * GetVelocity()->x, -m_138->m_b8->m_4->m_28 * GetVelocity()->y, -m_138->m_b8->m_4->m_28 * GetVelocity()->z, 1.0f);
        if (GetVelocity()->LenSq() < 49.0f)
        {
            GetVelocity()->x *= 0.85f;
            GetVelocity()->z *= 0.85f;
        }
        drag.RemoveComponent(m_5a0);
        m_4a0 += drag;
    }
    else if (m_900 <= 300 && m_8fc <= 300)
    {
        if (m_900 <= 0 && m_8fc <= 0)
        {
            if (m_5b8 < 4)
            {
                m_8f8 += g_iDeltaTimeMS;
                if (((KdGlob80*&)Singleton<sbi::DistributedInterval>::pSingleton)->Check(m_124) && m_8f8 > 0 && TestFlag(26))
                {
                    u32 mask = ~m_18->GetThingTypeData(0x18721B16)->m_domMask & m_18->GetDOMMaskDefault(1);
                    KdVA pos;
                    pos = GetXform()->m_pos;
                    KdVA vel;
                    vel = *GetVelocity();
                    m_990.y = -1.0f;
                    float acc = m_138->m_b4->m_4->m_0;
                    if (m_9c4 > 0 && m_964 && m_964->m_0 != 0)
                    {
                        switch (m_964->m_0)
                        {
                        case 2:
                            acc = m_964->m_8;
                            break;
                        case 1:
                            {
                                const int& pct = m_964->m_4;
                                acc = (float)pct * m_138->m_b4->m_4->m_0 * 0.01f;
                            }
                            break;
                        }
                    }
                    float h = GetVelocity()->x * GetVelocity()->x + GetVelocity()->z * GetVelocity()->z;
                    if (h > 0.001f)
                    {
                        float len = sqrtf(h);
                        KdVB flat(GetVelocity()->x, 0.0f, GetVelocity()->z, 1.0f);
                        const float& rl = len; float inv = 1.0f / rl;
                        KdVB dir(inv * GetVelocity()->x, 0.0f, inv * GetVelocity()->z, 1.0f);
                        float tt = 1.0f / (acc + acc);
                        float vy = tt * GetVelocity()->y * -2.0f;
                        m_18->m_pDrawThing = (Thing_Base*)this;
                        accel = -(vy * vy / (tt * 4.0f));
                        Obj()->m_40.AddActorToExclusionList(this, 1, 0);
                        bool ok = false;
                        for (float t = 0.2f; !ok; t += 0.2f)
                        {
                            if (!(t <= 2.0f))
                                break;
                            float u = t - vy;
                            KdVB p(flat.x * t + GetXform()->m_pos.x, (u * u / (tt * 4.0f) + accel) + GetXform()->m_pos.y, flat.z * t + GetXform()->m_pos.z, 1.0f);
                            KdVA d;
                            d.SetDiff(p, pos);
                            steer = 1.0f;
                            KdHit hit;
                            Obj()->RayHitsTerrainAndObjects(mask, &pos, &d, &steer, &hit, 8, m_138->m_c0->m_1c);
                            ok = hit.IsSet();
                            if (ok && hit.m_40.y > 0.45f)
                            {
                                m_990 = hit.m_40;
                                m_134 &= ~0x4000000;
                                break;
                            }
                            pos = p;
                        }
                    }
                    Obj()->m_40.RemoveActorFromExclusionList((CollisionLib::CollisionActor_Base*)this);
                    m_18->m_pDrawThing = 0;
                }
                if (m_8f8 > 0)
                {
                    if (m_990.y > 0.0f)
                    {
                        float k = GetXform()->m_10.Dot(m_990) * m_138->m_b4->m_4->m_c * -3.0f;
                        KdVB tq(k * m_500.x, k * m_500.y, k * m_500.z, 1.0f);
                        KdVA cr;
                        cr.SetCross(GetXform()->m_10, m_990);
                        m_4b0.AddScaled(cr, m_138->m_b4->m_4->m_8);
                        m_4b0 += tq;
                    }
                    else
                        m_4b0.AddScaled(m_500, -m_138->m_b4->m_4->m_c);
                    if (CanBoost())
                    {
                        KdVA pr;
                        pr.ProjectOnPlane(GetVelocity(), &GetXform()->m_10);
                        KdVA n;
                        n = pr;
                        n.Normalize();
                        KdVA c2;
                        c2.SetCross(GetXform()->m_20, n);
                        m_4b0.AddScaled(c2, m_138->m_b4->m_4->m_8 + m_138->m_b4->m_4->m_8);
                    }
                }
                m_134 |= 0x4000;
                m_988 = 0.0f;
            }
            else
            {
                KdVA fwd;
                fwd = GetXform()->m_20;
                fwd.RemoveComponent(m_5a0);
                KdVA side;
                side.SetCross(m_5a0, fwd);
                m_988 = Smooth_4B3A10(m_988 - 2.0f, 1.0f, 0.0f, 0.0f, 0, 0.0001f) + m_988;
                if (m_8f8 > 100)
                {
                    float vn = DotF(m_5a0, *GetVelocity());
                    vn = -vn;
                    KdVA pos;
                    pos = GetXform()->m_pos;
                    KdVA vel;
                    vel = *GetVelocity();
                    float frac = 0.033333335f;
                    u32 mask = m_18->GetDOMMaskDefault(1);
                    m_18->m_pDrawThing = (Thing_Base*)this;
                    Obj()->m_40.AddActorToExclusionList(this, 1, 0);
                    KdHit hit;
                    if (vn > 10.0f && Obj()->RayHitsTerrainAndObjects(mask, &pos, &vel, &frac, &hit, 0, m_138->m_c0->m_1c))
                    {
                        KdSurf* s = hit.m_60;
                        int n = s->m_3c;
                        if (n != 0 && vn > s->m_44)
                        {
                            int i = (int)((float)(u32)n * ((vn - s->m_44) / (s->m_48 - s->m_44)) - 1.0f);
                            if (i >= n)
                                i = n - 1;
                            if (i >= 0 && s->m_40[i])
                            {
                                KdFxMsg msg;
                                msg.m_fx = s->m_40[i];
                                msg.m_pos = pos;
                                msg.m_rot.d = m_a0.d;
                                msg.m_rot.a = m_a0.a;
                                msg.m_rot.b = m_a0.b;
                                msg.m_rot.c = m_a0.c;
                                msg.m_vel = *GetVelocity();
                                msg.m_54 = 0;
                                msg.m_q.Identity();
                                msg.m_58 = 0.0f;
                                msg.m_5c = 0.0f;
                                msg.m_64 = TestFlag30(27);
                                msg.m_0 = m_34;
                                msg.m_4 = 0;
                                m_18->CreateThing((Thing_Base*)this, 0x129960A0, &msg);
                            }
                        }
                    }
                    m_18->m_pDrawThing = 0;
                }
                m_8f8 = 0;
                float tqs = (1.0f - m_a24) * m_8d4 * 10000.0f;
                m_4b0.AddScaled(GetXform()->m_10, tqs);
                m_490.AddScaled(m_5a0, -(DotF(m_5a0, m_490) * m_a24));
                RefreshAngularVelocity();
                if (!(m_134 & 0x18004000) && !m_97a)
                {
                    float vd = (DotF(m_5a0, *GetVelocity()));
                    GetVelocity()->x = (m_a24 * m_8ec) * fwd.x + vd * m_5a0.x;
                    double ny = vd * m_5a0.y;
                    GetVelocity()->y = (float)ny + (m_a24 * m_8ec) * fwd.y;
                    double nz = vd * m_5a0.z;
                    GetVelocity()->z = (float)nz + (m_a24 * m_8ec) * fwd.z;
                    goto done;
                }
                else
                {
#if defined(_MSC_VER)
                    accel = DotF(*GetVelocity(), side);
#else
                    accel = (float)DotX87(*GetVelocity(), side);
#endif
                    float grip = m_138->m_b4->m_4->m_24;
                    if (player && !player->IsHuman())
                        grip = m_138->m_b4->m_4->m_28;
                    if (TestFlag(27))
                    {
                        float f = 1.0f;
                        if (m_a10)
                            f = *m_a10;
                        grip = f * grip;
                    }
                    else if (m_97a)
                        grip = grip * m_138->m_b4->m_4->m_5c->m_0;
                    KdVA nv;
                    if (m_248 == m_138 && player && player->Input()->Held(5, 0, 0))
                    {
                        KdMtxA rot;
                        rot.Set(((KdMtx&)Matrix_Base::m_identity));
                        player->Input();
                        player->Input();
                        if (m_8ec < 40.0f)
                        {
                            m_954 = 0.0f;
                            m_92c = 0;
                            m_930 = 0;
                        }
                        if (fabsf(m_954) < 1.0f)
                        {
                            top0 = m_9b0;
                            float sz = m_9b8;
                            float fx = -GetXform()->m_20.x;
                            float ang = atan2f(-GetXform()->m_20.z, fx) - atan2f(sz, top0);
                            while (ang > 3.1415925f)
                                ang -= 6.283185f;
                            while (ang < -3.1415925f)
                                ang += 6.283185f;
                            ang /= *m_138->m_b8->m_4->m_4;
                            if (fabsf(ang) > fabsf(m_954))
                                m_954 = ang;
                            if (m_954 > 1.0f)
                                m_954 = 1.0f;
                            if (m_954 < -1.0f)
                                m_954 = -1.0f;
                        }
                        KdVA q;
                        q.SetAxisAngle(m_5a0, *m_138->m_b8->m_4->m_4 * m_954);
                        rot.SetRotation(q, 1.0f);
                        KdVA rf;
                        rf.Transform(fwd, rot);
                        nv.x = GetVelocity()->x - (rf.x * m_a24) * m_8ec;
                        nv.y = GetVelocity()->y - (rf.y * m_a24) * m_8ec;
                        nv.z = GetVelocity()->z - (m_a24 * m_8ec) * rf.z;
                    }
                    else
                    {
                        nv.x = GetVelocity()->x - (m_a24 * m_8ec) * fwd.x;
                        nv.y = GetVelocity()->y - (m_a24 * m_8ec) * fwd.y;
                        nv.z = GetVelocity()->z - (m_a24 * m_8ec) * fwd.z;
                        if (player && !player->Input()->Locked(5) && m_930 && (m_134 & 0x180) && m_138->m_b4->m_0->m_10[m_930].m_8)
                        {
                            if (m_960)
                            {
                                if (CanBoost())
                                {
                                    KdBoost* cur = m_960;
                                    if (cur->m_14 == 0)
                                    {
                                        KdBoost* nx = m_138->m_b4->m_0->m_10[m_930].m_8;
                                        if (nx->m_14 == 0)
                                        {
                                            float nb = 0.0f;
                                            float cb = 0.0f;
                                            switch (cur->m_8)
                                            {
                                            case 1:
                                                cb = cur->m_10;
                                                break;
                                            case 0:
                                                {
                                                    float f = (float)cur->m_c * 0.01f;
                                                    cb = f * Gear()->m_8;
                                                }
                                                break;
                                            }
                                            switch (nx->m_8)
                                            {
                                            case 1:
                                                nb = nx->m_10;
                                                break;
                                            case 0:
                                                {
                                                    float f = (float)nx->m_c * 0.01f;
                                                    nb = f * Gear()->m_8;
                                                }
                                                break;
                                            }
                                            if ((float)m_8d8 * cb < (float)nx->m_4 * nb)
                                            {
                                                m_960 = 0;
                                                m_8d8 = 0;
                                            }
                                        }
                                    }
                                }
                                else if (!m_978)
                                {
                                    m_960 = 0;
                                    m_8d8 = 0;
                                }
                            }
                            if (!m_960)
                            {
                                m_960 = m_138->m_b4->m_0->m_10[m_930].m_8;
                                SelectAnim(m_138->m_b4->m_0->m_10[m_930].m_8->m_4);
                            }
                            m_134 &= ~0x180;
                            m_250.ReleaseSlavesByType(0x3C);
                            m_976 = 0;
                        }
                        m_954 = 0.0f;
                        m_92c = 0;
                        m_930 = 0;
                    }
                    KdVA lat;
                    lat = nv;
                    lat.RemoveComponent(m_5a0);
                    float l = lat.Length();
                    if (l > 0.00001f)
                    {
                        float s = -1.0f / l;
                        lat.x *= s;
                        lat.y *= s;
                        lat.z *= s;
                        KdVA f;
                        f.x = grip * lat.x;
                        f.y = grip * lat.y;
                        f.z = grip * lat.z;
                        GetVelocity()->x += f.x * g_fDeltaTimeSec;
                        GetVelocity()->y += f.y * g_fDeltaTimeSec;
                        GetVelocity()->z += f.z * g_fDeltaTimeSec;
                    }
#if defined(_MSC_VER)
                    if (DotF(*GetVelocity(), side) * accel < 0.0f)
#else
                    if (DotX87(*GetVelocity(), side) * accel < 0.0)
#endif
                        m_134 &= ~0x4000;
                    if (player && !player->Input()->Held(0, 0, 0) && !player->Input()->Held(1, 0, 0))
                    {
                        float fs = (GetXform()->m_20.Dot(*GetVelocity()));
                        if (fs > m_8ec + 5.0f)
                            m_8ec = g_fDeltaTimeSec * 90.0f + m_8ec;
                        else if (fs < m_8ec - 5.0f)
                            m_8ec = m_8ec - g_fDeltaTimeSec * 90.0f;
                    }
                }
            }
        }
        else
        {
            m_4b0.AddScaled(m_500, GetXform()->m_10.Dot(m_5a0) * m_138->m_b4->m_4->m_c * -3.0f);
            m_134 |= 0x4000;
        }
    }
    else
    {
        KdVA drag(-m_138->m_b4->m_4->m_20 * GetVelocity()->x, -m_138->m_b4->m_4->m_20 * GetVelocity()->y, -m_138->m_b4->m_4->m_20 * GetVelocity()->z, 1.0f);
        drag.RemoveComponent(m_5a0);
        m_4a0 += drag;
        m_8ec = m_8ec * 0.98f;
    }
done:
    if (m_8f8 < 300)
    {
        m_9d4 = g_fDeltaTimeSec * 1.6f + m_9d4;
        if (m_9d4 > 1.0f)
            m_9d4 = 1.0f;
    }
    else if (m_8f8 > 800)
        m_9d4 = 0.0f;
    if (TestFlag(22))
    {
        if (!player->Input()->Held(5, 0, 0))
            m_134 &= ~0x400000;
    }
    else if (IsInputEnabled() && player && player->Input()->Pressed(5, 0, 0) && m_900 <= 0 && m_904 > 250 && m_5b8 > 0)
    {
        KdVB up(m_5a0.x, m_138->m_b8->m_4->m_1c * m_5a0.y, m_5a0.z, 1.0f);
        m_18->GetDOMMaskDefault(1);
        m_18->GetThingTypeData(0x129A4A7E);
        if (m_5b8 > 0)
        {
            if (!m_928)
            {
                KdVA to;
                to.x = GetVelocity()->x * 0.25f + GetXform()->m_pos.x;
                to.y = GetVelocity()->y * 0.25f + GetXform()->m_pos.y;
                to.z = GetVelocity()->z * 0.25f + GetXform()->m_pos.z;
                KdVol* h = Vols()->IsSegmentWithinVolumesOfType(&GetXform()->m_pos, &to, 8);
                if (!h || !h->m_4c->m_4)
                {
                    GetVelocity()->RemoveComponent(m_5a0);
                    m_490.RemoveComponent(GetXform()->m_0);
                    ProcessImpulse(&m_5a0, &GetXform()->m_pos, &up, 1.0f);
                    m_904 = 0;
                    float kick = (m_138->m_b8->m_4->m_20 * 0.0078125f) * player->Input()->m_2a0;
                    m_490.x = kick * GetXform()->m_10.x + m_490.x;
                    m_490.y = kick * GetXform()->m_10.y + m_490.y;
                    m_490.z = kick * GetXform()->m_10.z + m_490.z;
                    RefreshAngularVelocity();
                    m_9cc = 0;
                    m_9d0 = 25.0f;
                }
            }
            m_134 |= 0x60;
        }
        m_134 |= 0x400000;
    }
    if (m_8ec < 35.0f)
    {
        if (m_134 & 0x180)
        {
            m_134 &= ~0x180;
            m_250.ReleaseSlavesByType(0x3C);
            m_976 = 0;
            m_930 = 0;
            m_92c = 0;
        }
        return;
    }
    if (TestFlag(8) || (m_5b8 && fabsf(m_954) > 0.35f))
        m_92c += g_iDeltaTimeMS;
    if (m_92c == 0)
    {
        if (m_134 & 0x180)
        {
            m_976 = 0;
            m_250.ReleaseSlavesByType(0x3C);
            m_134 &= ~0x180;
        }
        return;
    }
    if (m_930 < m_138->m_b4->m_0->m_c - 1 && m_92c >= m_138->m_b4->m_0->m_10[m_930].m_0)
    {
        if (m_92c < Stage()->m_4 + Stage()->m_0)
        {
            m_976 = 0;
            m_134 = m_134 & ~0x80 | 0x100;
            m_250.ReleaseSlavesByType(0x3C);
            m_250.InitAllSlavesNow(this, &m_138->m_d8[7], 0x3C, 0);
            if (m_248 == m_138 && player)
            {
                m_250.ReleaseSlavesByType(4);
                m_250.ReleaseSlavesByType(9);
                m_134 &= ~0x40000;
                m_930++;
                m_92c = 1;
            }
        }
        else
        {
            m_976 = 0;
            m_134 = m_134 & ~0x100 | 0x80;
            m_250.ReleaseSlavesByType(0x3C);
            m_250.InitAllSlavesNow(this, &m_138->m_d8[6], 0x3C, 0);
        }
    }
    else
    {
        m_976 = 0;
        m_134 = m_134 & ~0x100 | 0x80;
        m_250.ReleaseSlavesByType(0x3C);
        m_250.InitAllSlavesNow(this, &m_138->m_d8[6], 0x3C, 0);
    }
}

PMR_KOFFSET(Thing_PMR_Kart, m_134, 0x134); PMR_KOFFSET(Thing_PMR_Kart, m_940, 0x940); PMR_KOFFSET(Thing_PMR_Kart, m_a24, 0xA24);
