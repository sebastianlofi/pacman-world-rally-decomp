#include "pmr/types.h"
#include "pmr/KartLayout.h"
#include "pmr/VSlots.h"
#include "pmr/TimeHandler.h"
#include <math.h>
#include "pmr/Singleton.h"
#include "pmr/GameSettings_Process.h"
#include "pmr/ThingManager_Process.h"

extern "C" u32 TimeGetTime();
extern "C" float RandomAdd(float base, float range);
extern "C" int RandomAdd_s32(int base, int range);
namespace sbi { class DistributedInterval { public: bool DoInterval(u32 id); }; }
float BlendValue(float x, float scale, float deadZone, float rampStart, float rampEnd, float minOut);

class Matrix;
#if defined(_MSC_VER)
class Vector
#else
class alignas(16) Vector
#endif
{
public:
    float x, y, z, w;
    Vector& operator=(const Vector& o);
    Vector& SetIdentity();
    void Normalize();
    void SetDiff(const Vector& a, const Vector& b);
    void operator*=(float s);
    void SetCross(const Vector& a, const Vector& b);
    float Length();
    float DistanceSquared(const Vector& o);
    Vector& SetFromMatrix(const Matrix& m);
    Vector& SetEuler(const Vector& e);
    void Assign(const Vector& v) { *this = v; }
    void SubScaled(const Vector& v, float s) { x -= v.x * s; y -= v.y * s; z -= v.z * s; }
};
class __declspec(align(16)) KmVA : public Vector { public: KmVA& operator=(const Vector& o) { Vector::operator=(o); return *this; } };
float Dot_47A5A0(const Vector& a, const Vector& b);
inline float DotF(const Vector& a, const Vector& b) { return (Dot_47A5A0(a, b)); }
#if defined(_MSC_VER)
class Matrix
#else
class alignas(16) Matrix
#endif
{
public:
    Vector m_0; Vector m_10; Vector m_20; Vector m_pos;
    void Set(const Matrix& m);
    void FromQuaternion_(const Vector& q, float scale);
    void SetM(const Matrix& m) { Set(m); }
    void SetRot(const Vector& q, float s) { FromQuaternion_(q, s); }
};
class __declspec(align(16)) KmMtxA : public Matrix {};
#if defined(__LP64__) || defined(_WIN64)
struct KmRecordMatrix { float m[16]; operator Matrix() const { Matrix r; __builtin_memcpy((void*)&r, m, sizeof m); return r; } };
#else
typedef Matrix KmRecordMatrix;
#endif
struct KmBones { Matrix* m_mats; };

struct KmRec40 { u8 pad0[0x20]; u16 m_20; s16 m_22; u8 m_24; u8 pad25[3]; };
class KmInfoSrc { public: virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void V3(); virtual KmRec40* Get(); };
struct KmNet { u32 m_0; u8 pad4[PMR_VIEW_SIZE(8, 0xC)]; KmInfoSrc* m_c; };

class KmCtl
{
public:
    virtual void V0();
    virtual bool Test4(int a, int b, int c);
    virtual bool Test8(int a, int b, int c);
    virtual void V3(); virtual void V4(); virtual void V5(); virtual void V6(); virtual void V7();
    virtual void Rumble(int ch, int v);
    virtual void V9();
    virtual void Stop(int ch);
    u8 pad4[0x2A0 - 4];
    float m_2a0;
};
class InterfaceObject { public: void SetState(u32 id, int a, int b); };
class KuPlayer
{
public:
    virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void V3();
    virtual int Active();
    virtual bool IsHuman();
    virtual KmCtl* Ctl();
    u8 pad4[PMR_VIEW_SIZE(0x48, 0x6C)];
    u32 m_4c;
    u8 pad50[8];
    u32 m_58;
    u8 pad5c[PMR_VIEW_SIZE(0x55, 0xED - 0x84)];
    u8 m_b1;
};

struct KmRulesRef { GameSettings_Process* m_rules; };
struct KmGameBase { u8 pad[PMR_GAMEPROC(0x6C)]; };
struct KmGame : KmGameBase, KmRulesRef {};

struct __declspec(align(16)) KmQuery
{
    KmQuery(const Vector* pos, u32 id);
    u8 pad0[0xC];
    u32 m_c;
};
struct KmHit { u32 m_0; void* m_4; };
#if !defined(_MSC_VER)
struct KmHitN { u32 m_0; void* m_4; const void* m_8; };
#endif
class KmQ { public: virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void V3(); virtual void V4(); virtual void V5();
    virtual void V6(); virtual void V7(); virtual void V8(); virtual void V9(); virtual void V10(); virtual void V11(); virtual void V12(); virtual void V13(); virtual void V14();
    virtual int Query(KmQuery* q, u32 h, KmHit* out, int max); };
struct KmEntry { u8 pad[PMR_VIEW_SIZE(0xA0, 0xC0)]; Matrix m_a0; };
class ViewManager_Process
{
public:
    int GetTotalCameras();
    KmEntry* GetCameraByIndex(u32 i);
    u8 pad[PMR_VIEWMANAGER_PLAYERMODE];
    int m_504;
};
struct KmNode { u8 pad[0x20]; Vector m_20; };
struct KmKinds;
class NavPoints_Process
{
public:
    KmNode* GetNavPoint(int i);
    int FindIndexOfNearestNavPoint(const Vector* pos, int node, bool los, float maxDist, const KmKinds* kinds);
};
struct KmLoc { u8 pad[PMR_P2P_MATRIX]; KmRecordMatrix m_20; };
class World_Process
{
public:
    bool IsInRenderedQuadrant(const Vector* pos);
    KmLoc* GetTileOfType(u32 key, u32 index, u32 unused);
};
struct KmAnimRef { u8 pad[4]; int m_4; };
struct KmVolFx { u32 m_0; u8 pad4[8]; u32 m_c; u8 pad10[PMR_VIEW_SIZE(4, 8)]; volatile __w64 unsigned int m_14; };
struct KmVolDef { int m_0; KmAnimRef* m_4; KmVolFx* m_8; };
struct KmVolume { u8 pad[PMR_VOLUME_PARAMS]; KmVolDef* m_4c; };
class Volumes_Process { public: KmVolume* IsPointWithinVolumesOfType(const Vector* pos, int kind); };
class SoundManager
{
public:
    void StopSoundSource(int voice);
    void SetSoundSource(int voice, int kind, const void* value);
};
struct KmMsg
{
    u32 m_0;
    u32 m_4;
    u8 pad8[8];
    Vector m_pos;
    Vector m_rot;
    Vector m_vel;
    Vector m_q;
    __w64 unsigned int m_fx;
    __w64 unsigned int m_54;   // (its Player_Base*)
    float m_58;
    float m_5c;
    u8 pad60[4];
    u8 m_64;
    u8 pad65[11];
};

struct KmJoint { u16 m_0; u8 m_2; u8 pad3; float m_4; u8 pad8[0xC]; };
struct KmTuning { u8 pad0[PMR_VIEW_SIZE(0x38, 0x58)]; u32 m_38; KmJoint* m_3c; };
struct KmGear { u8 pad0[8]; float m_8; };
struct KmGears { u8 pad0[PMR_VIEW_SIZE(0x14, 0x18)]; u32 m_14; KmGear* m_18; u8 m_1c; };
struct KmRange { u8 pad0[PMR_VIEW_SIZE(0x10, 0x14)]; float m_10, m_14, m_18; };
struct KmEngine { u8 pad0[PMR_VIEW_SIZE(4, 0x8)]; float m_4; KmRange* m_8; float m_c, m_10, m_14; };
#if defined(_MSC_VER)
struct KmSndList { u32 m_0; u8 m_4[0xC]; };
#else
struct KmSlaveArray { u32 m_count; void* m_slaves; u32 m_flags; };
struct KmSndList
{
    u32 m_0;
    u32 m_count;
    void* m_slaves;
    u32 m_flags;
    KmSlaveArray Slaves() const { KmSlaveArray a = { m_count, m_slaves, m_flags }; return a; }
};
static_assert(__builtin_offsetof(KmSndList, m_count) == 4 && __builtin_offsetof(KmSndList, m_slaves) == 8, "Script_PMR_Kart_TimedSlaves natively");
#endif
struct KmBlk { u8 pad0[PMR_VIEW_SIZE(0x4C, 0x5C)]; float m_4c; void* m_50; KmSndList* m_54; KmSndList* m_58; };
struct KmP0 { u8 pad0[PMR_VIEW_SIZE(0xC, 0x10)]; int m_c; };
struct KmPhys { KmP0* m_0; KmBlk* m_4; u32 m_8; KmRange* m_c; };
struct KmB8c { u8 pad[0x48]; float m_48; };
struct KmB8b { u8 pad[PMR_VIEW_SIZE(8, 0x10)]; KmB8c* m_8; u8 padc[0x1C]; int m_28, m_2c, m_30; };
struct KmB8 { u8 pad[PMR_VIEW_SIZE(4, 0x8)]; KmB8b* m_4; };
struct KmSndRec { u8 pad[PMR_VIEW_SIZE(0xC, 0x18)]; };
struct KmModel
{
    u8 pad0[PMR_KSCRIPT(0xB4)];
    KmPhys* m_b4;
    KmB8* m_b8;
    KmTuning* m_bc;
    KmGears* m_c0;
    KmEngine* m_c4;
    u8 padc8[PMR_KSCRIPT(0xD4) - PMR_KSCRIPT(0xC8)];
    u32 m_d4;
    KmSndRec* m_d8;
};
struct KmItemRec { u32 m_0; u8 pad4[PMR_VIEW_SIZE(4, 0xC)]; u32 m_8; u8 padc[PMR_VIEW_SIZE(8, 0xC)]; u16 m_14; };
class Thing_PMR_Kart;
class Motion
{
public:
    void ReleaseSlavesByType(u8 t);
    void InitAllSlavesNow(Thing_PMR_Kart* k, void* r, u8 a, void* b);
    u8 m_0;
};
class KartWindow
{
public:
    void GetBrakeSlide(int* a, int* b, int* c);
    void SetSpeed(float v);
    void SetT(float t);
    void SetC(int v);
    void SetA(Vector* v);
    void SetB(Vector* v);
};
struct KmSpawn { u8 pad[4]; int m_4; };
#if defined(__LP64__) || defined(_WIN64)
struct KmRecordVector { float v[4]; operator Vector() const { Vector r; __builtin_memcpy((void*)&r, v, sizeof v); return r; } };
#else
typedef Vector KmRecordVector;
#endif
struct KmPose { u8 pad[PMR_SIZEOF_WGX_TileBase]; KmRecordVector m_20; KmRecordVector m_30; };
struct KmPath { u8 pad[0x20]; Vector m_20; u8 pad30[PMR_VIEW_SIZE(0x10, 0x20)]; int* m_40; };
struct KmWheel { float m_0; u8 pad4[PMR_KPAD(0x5D8, 0x5EC)]; float m_18; u8 pad1c[PMR_KPAD(0x5F0, 0x634)]; };
struct KmSnap { u32 m_0; u8 pad4[0xC]; Vector m_10; Vector m_20; Vector m_30;
    void Reset(u32 t, const Vector& q, const Vector& p) { m_0 = t; m_20 = q; m_30.SetIdentity(); m_10 = p; } };
struct KartPositionExtrapolator : KmSnap { void UpdateKart(Thing_PMR_Kart* k); };
struct KmCurve { u32 m_start; u32 m_end; void Eval(Vector* out, u32 time); };
class KmFlagA { public: virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void V3(); virtual void V4(); virtual void V5(); virtual void V6(); virtual bool Done(); };
class KmFlagB { public: virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void V3(); virtual void V4(); virtual bool Busy(); };

class Thing_PMR_Kart_Base
{
public:
    virtual void V0(); virtual void V1();
    virtual Matrix* GetXform();
    virtual Vector* GetVelocity();
    virtual u32* GetId(int a);
    virtual void V5(); virtual void V6(); virtual void V7(); virtual void V8();
#if !defined(_MSC_VER)
    virtual ~Thing_PMR_Kart_Base();
#endif
    virtual void V9();
    virtual void V10(); virtual void V11(); virtual void V12(); virtual void V13(); virtual void V14(); virtual void V15();
    virtual void V16(); virtual void V17(); virtual void V18(); virtual void V19(); virtual void V20(); virtual void V21();
    virtual void V22(); virtual void V23(); virtual void V24(); virtual void V25(); virtual void V26(); virtual void V27();
    virtual void V28(); virtual void V29();
    virtual int GetHealth();
    virtual void SetMode(u32 a, int b);
    virtual void V32(); virtual void V33(); virtual void V34(); virtual void V35(); virtual void V36(); virtual void V37(); virtual void V38();
    virtual void V39(); virtual void V40(); virtual void V41(); virtual void V42(); virtual void V43(); virtual void V44();
    virtual void V45(); virtual void V46(); virtual void V47(); virtual void V48(); virtual void V49(); virtual void V50();
    virtual void V51(); virtual void V52(); virtual void V53(); virtual void V54(); virtual void V55(); virtual void V56();
    virtual void V57(); virtual void V58(); virtual void V59(); virtual void V60(); virtual void V61(); virtual void V62();
    virtual void V63(); virtual void V64(); virtual void V65(); virtual void V66(); virtual void V67(); virtual void V68();
    virtual void V69(); virtual void V70(); virtual void V71(); virtual void V72(); virtual void V73(); virtual void V74();
    virtual void PreMove_Internal(char paused) ; virtual void V76(); virtual void V77(); virtual void V78(); virtual void V79(); virtual void V80();
#if !defined(_MSC_VER)
    virtual bool IsOfType(u32 id); virtual u32 GetTypeID();
#endif
    virtual void V81(); virtual void V82(); virtual void V83(); virtual void V84(); virtual void V85(); virtual void V86();
    virtual void V87();
    virtual bool IsSpinning();
    virtual bool IsFlipped();

    u8 pad4[PMR_KPAD(0x4, 0xC)];
    KmNet* m_c;
    u8 pad10[PMR_KPAD(0x10, 0x14)];
    KmGame* m_14;
    ThingManager_Process* m_18;
    u8 pad1c[PMR_KPAD(0x1C, 0x28)];
    KuPlayer* m_28;
    u8 pad2c[4];
    u32 m_30;
    u32 m_34;
    u8 pad38[PMR_KPAD(0x38, 0x50)];
    ThingList m_50;
    u8 pad5c[PMR_KPAD(0x5C, 0xA0)];
    Vector m_a0;
    u8 padb0[PMR_KPAD(0xB0, 0x124)];
    u32 m_124;
    u8 pad128[8];
    u32 m_130;
    u32 m_134;
    KmModel* m_138;
    u8 pad13c[PMR_KPAD(0x13C, 0x250)];
    Motion m_250;
    u8 pad251[PMR_KPAD(0x251, 0x265)];
    u8 m_265;
    u8 pad266[PMR_KPAD(0x266, 0x268)];
    KmBones* m_268;
    u8 pad26c[PMR_KPAD(0x26C, 0x468)];
    u16 m_468;
    u8 pad46a[6];
    KartWindow* m_470;
    u8 pad474[PMR_KPAD(0x474, 0x490)];
    Vector m_490;
    u8 pad4a0[0x90];
    Vector m_530;
    Vector m_540;
    Vector m_550;
    u8 pad560[PMR_KPAD(0x560, 0x5B0)];
    int m_5b0;
    int m_5b4;
    u32 m_5b8;
    u8 pad5bc[PMR_KPAD(0x5BC, 0x5D4)];
    KmWheel m_wheels[7];
    u8 pad874[PMR_KPAD(0x874, 0x8C0)];
    u32 m_8c0;
    u8 pad8c4[0x14];
    int m_8d8;
    u8 pad8dc[4];
    u32 m_8e0;
    u32 m_8e4;
    u8 pad8e8[PMR_KPAD(0x8E8, 0x8EC)];
    float m_8ec;
    u8 pad8f0[4];
    float m_8f4;
    u8 pad8f8[4];
    int m_8fc;
    int m_900;
    u32 m_904;
    u8 m_908;
    u8 pad909[3];
    KmItemRec* m_90c[3];
    InterfaceObject* m_918[3];
    u32 m_924;
    KmVolDef* m_928;
    u8 pad92c[4];
    u8 m_930;
    u8 pad931[3];
    int m_934;
    int m_938;
    u8 pad93c[4];
    int m_940;
    float m_944;
    float m_948;
    u8 pad94c[0xC];
    int m_958;
    int m_95c;
    KmAnimRef* m_960;
    KmVolFx* m_964;
    KmSpawn* m_968;
    KmPose* m_96c;
    KmPath* m_970;
    u8 m_974;
    u8 m_975;
    u8 pad976[2];
    u8 m_978;
    u8 pad979[3];
    u8 m_97c;
    u8 pad97d[0x47];
    int m_9c4;
    u8 pad9c8[0x14];
    int m_9dc;
    u8 pad9e0[8];
    int m_9e8;
    u8 pad9ec[PMR_KPAD(0x9EC, 0xA00)];
    u32 m_a00;
    u32 m_a04;
    u32 m_a08;
    u8 pada0c[PMR_KPAD(0xA0C, 0xA30)];
    u8 m_a30;
    u8 m_a31;
    u8 m_a32;
    u8 pada33[PMR_KPAD(0xA33, 0xDB0)];
    KmSnap m_db0;
    KartPositionExtrapolator m_df0;
    u8 pade30[PMR_KPAD(0xE30, 0xF30)];
    KmCurve m_f30;
    u8 padf38[0xFF0 - 0xF38];
    Vector m_ff0;
    u8 pad1000[4];
    int m_1004;
    u8 pad1008[0x58];
    u32 m_1060;
    u8 pad1064[0xC];
    Vector m_1070;
    Vector m_1080;
    u8 pad1090[0x34];
    u8 m_10c4;
    u8 pad10c5;
    u16 m_10c6;
    u16 m_10c8;
    u8 pad10ca[0x16];
    KmFlagA* m_10e0;
    KmFlagB* m_10e4;
    u8 m_10e8;
    u8 m_10e9;

    bool TestFlag30(int bit) { return (m_30 >> bit) & 1; }
    bool TestFlag(int bit) { return (m_134 >> bit) & 1; }
    GameSettings_Process* Rules() { return m_18->m_pGameSettings; }
    bool Halted() { KmRulesRef* r = m_14; return r->m_rules->GetCodeVariable(0x7D7, 0, 0, 0, 0) == 1; }
    KmInfoSrc* Src() { return m_c ? m_c->m_c : 0; }
    KmRec40* Info() { return Src() ? Src()->Get() : 0; }
    Matrix* Bone(u32 i)
    {
        return m_268 && i < m_265 ? &m_268->m_mats[i] : 0;
    }
    KmBlk* Blk() { return m_138->m_b4->m_4; }
    u8 CheckReplay()
    {
        if (!m_10c4)
        {
            if (m_10e0 && !m_10e0->Done() && m_28)
                m_10c4 = 1;
            if (m_10e4 && !m_10e4->Busy())
                m_10c4 = 1;
            if (m_10c4)
            {
                m_10c6 = 0;
                m_10c8 = 0;
            }
        }
        return m_10c4;
    }
    SoundManager* Snd() { return ((SoundManager*)m_18->m_pSoundManager); }
    Volumes_Process* Vols() { return m_18->m_pVolumes; }
    World_Process* Lvl() { return m_18->m_pWorld; }
    NavPoints_Process* Nodes() { return m_18->m_pNavPoints; }
    ViewManager_Process* Busy() { return m_18->m_pViewManager; }

};

class Thing_PMR_Kart : public Thing_PMR_Kart_Base
{
public:
    void ComputeForces();
    void IntegrateNonLateral();
    void SimpleTurboUpdate();
    void SimpleCosmeticWheelUpdate();
    void* CollideWithForceBoxes();
    void RefreshAngularVelocity();
    void SelectMotionState(bool active, s16 state);
    void SelectAnim(int id);
    void ExecuteCombo();
#if !defined(_MSC_VER)
    virtual u32 GetWorldTileType();
#endif
    virtual void PreMove_Internal(char paused);
};

PMR_KOFFSET(Thing_PMR_Kart, m_14, 0x14); PMR_KOFFSET(Thing_PMR_Kart, m_50, 0x50); PMR_KOFFSET(Thing_PMR_Kart, m_a0, 0xA0); PMR_KOFFSET(Thing_PMR_Kart, m_124, 0x124);
PMR_KOFFSET(Thing_PMR_Kart, m_250, 0x250); PMR_KOFFSET(Thing_PMR_Kart, m_268, 0x268); PMR_KOFFSET(Thing_PMR_Kart, m_468, 0x468); PMR_KOFFSET(Thing_PMR_Kart, m_470, 0x470);
PMR_KOFFSET(Thing_PMR_Kart, m_490, 0x490); PMR_KOFFSET(Thing_PMR_Kart, m_530, 0x530); PMR_KOFFSET(Thing_PMR_Kart, m_5b0, 0x5B0); PMR_KOFFSET(Thing_PMR_Kart, m_wheels, 0x5D4);
PMR_KOFFSET(Thing_PMR_Kart, m_8c0, 0x8C0); PMR_KOFFSET(Thing_PMR_Kart, m_8d8, 0x8D8); PMR_KOFFSET(Thing_PMR_Kart, m_8ec, 0x8EC); PMR_KOFFSET(Thing_PMR_Kart, m_8fc, 0x8FC);
PMR_KOFFSET(Thing_PMR_Kart, m_90c, 0x90C); PMR_KOFFSET(Thing_PMR_Kart, m_924, 0x924); PMR_KOFFSET(Thing_PMR_Kart, m_930, 0x930); PMR_KOFFSET(Thing_PMR_Kart, m_940, 0x940);
PMR_KOFFSET(Thing_PMR_Kart, m_958, 0x958); PMR_KOFFSET(Thing_PMR_Kart, m_970, 0x970); PMR_KOFFSET(Thing_PMR_Kart, m_97c, 0x97C); PMR_KOFFSET(Thing_PMR_Kart, m_9c4, 0x9C4);
PMR_KOFFSET(Thing_PMR_Kart, m_9dc, 0x9DC); PMR_KOFFSET(Thing_PMR_Kart, m_9e8, 0x9E8); PMR_KOFFSET(Thing_PMR_Kart, m_a00, 0xA00); PMR_KOFFSET(Thing_PMR_Kart, m_a30, 0xA30);
PMR_KOFFSET(Thing_PMR_Kart, m_db0, 0xDB0); PMR_KOFFSET(Thing_PMR_Kart, m_df0, 0xDF0); PMR_KOFFSET(Thing_PMR_Kart, m_f30, 0xF30); PMR_KOFFSET(Thing_PMR_Kart, m_ff0, 0xFF0);
PMR_KOFFSET(Thing_PMR_Kart, m_1004, 0x1004); PMR_KOFFSET(Thing_PMR_Kart, m_1060, 0x1060); PMR_KOFFSET(Thing_PMR_Kart, m_1070, 0x1070); PMR_KOFFSET(Thing_PMR_Kart, m_10c4, 0x10C4);
PMR_KOFFSET(Thing_PMR_Kart, m_10e0, 0x10E0); PMR_KOFFSET(Thing_PMR_Kart, m_10e8, 0x10E8); PMR_OFFSET(KuPlayer, m_4c, 0x4C); PMR_OFFSET(KuPlayer, m_58, 0x58);
PMR_OFFSET(KuPlayer, m_b1, 0xB1); PMR_OFFSET(KmCtl, m_2a0, 0x2A0);
PMR_OFFSET(KmModel, m_b4, 0xB4); PMR_OFFSET(KmModel, m_d4, 0xD4);
PMR_OFFSET(ViewManager_Process, m_504, 0x504); PMR_OFFSET(KmMsg, m_fx, 0x50); PMR_OFFSET(KmMsg, m_64, 0x64); PMR_OFFSET(KmB8b, m_28, 0x28);
PMR_OFFSET(KmBlk, m_4c, 0x4C); PMR_OFFSET(KmItemRec, m_14, 0x14); PMR_OFFSET(KmGame, m_rules, 0x6C);
#if !defined(_MSC_VER)
static_assert(__builtin_offsetof(KmEntry, m_a0) == 0xC0, "KmEntry is CameraStack (m_matrix)");
static_assert(__builtin_offsetof(KmItemRec, m_8) == 0x10 && __builtin_offsetof(KmItemRec, m_14) == 0x20, "KmItemRec is Script_KartItem (m_slaves.m_8, m_14)");
static_assert(__builtin_offsetof(KmPath, m_20) == 0x20 && __builtin_offsetof(KmPath, m_40) == 0x50, "KmPath is NavPoint (m_pos, m_children)");
static_assert(__builtin_offsetof(KmPose, m_20) == PMR_VIEW_SIZE(0x20, 0x28) && __builtin_offsetof(KmPose, m_30) == PMR_VIEW_SIZE(0x30, 0x38), "KmPose is WGX_TilePlayer (m_pos, m_rot; pmr/PackRecords_Course.h)");
#endif

// FUNCTION: PMR 0x00426080 // PSP: Thing_PMR_Kart::PreMove_Internal(char) // STANDIN: volatile u32 m_14 in KmVolFx (test then re-read)
void Thing_PMR_Kart::PreMove_Internal(char paused)
{
    static float fBumpOffset;
    Thing_PMR_Kart_Base::PreMove_Internal(paused);
    if (m_470)
    {
        KmB8b* s = m_138->m_b8->m_4;
        m_470->GetBrakeSlide(&s->m_2c, &s->m_30, &s->m_28);
    }
    if (paused)
        goto tail;
    {
    KuPlayer* player = m_28;
    int mode = Rules()->GetCodeVariable(0x7E9, 0, 0, 0, 0);
    m_540.SetDiff(GetXform()->m_pos, m_530);
    m_530 = GetXform()->m_pos;
    if (m_138->m_c0->m_1c)
    {
        if (TestFlag(29))
        {
            if (!m_97c && !m_10e8 && !m_130 && m_8d8 <= 0 && m_9e8 <= 0 && (!m_975 || m_975 == 4))
            {
            u32 h = m_18->GetThingTypeData(0x18721B16)->m_domMask;
            KmQuery qry(&GetXform()->m_pos, *GetId(0));
#if defined(_MSC_VER)
            KmHit hits[4];
#else
            KmHitN hits[8];
#endif
            int n = ((KmQ*)m_18->m_pDynamicObjectManager)->Query(&qry, h, (KmHit*)hits, 8);
            if (n == 0 || (n == 1 && this == hits[0].m_4))
                m_134 &= ~0x20000000;
            }
        }
        else if (m_97c || m_130 > 0 || m_10e8 || m_8d8 > 0 || m_9e8 > 0 || (m_975 && m_975 != 4))
            m_134 |= 0x20000000;
    }
    if (player && m_9dc > 0)
    {
        player->Ctl()->m_2a0 = 0.0f;
        player->Ctl()->Rumble(5, 0);
        player->Ctl()->Rumble(6, 0);
        player->Ctl()->Rumble(7, 0);
    }
    m_134 |= 0x2000000;
    u32 busy = m_18->m_pViewManager->GetTotalCameras();
    float range;
    float vol;
    switch (m_18->m_pViewManager->m_504)
    {
    case 1:
        range = 200.0f;
        break;
    case 2:
    case 3:
        range = 165.0f;
        break;
    case 4:
    case 5:
        range = 125.0f;
        break;
    default:
        range = 100.0f;
        break;
    }
    World_Process* lv = m_18->m_pWorld;
    if (lv->IsInRenderedQuadrant(&GetXform()->m_pos))
        m_134 |= 0x40000000;
    else
        m_134 &= ~0x40000000;
    if (TestFlag(30))
    {
        range = range * range;
        while (TestFlag(25) && busy > 0 && m_a32)
        {
            busy--;
            KmEntry* e = Busy()->GetCameraByIndex(busy);
            KmMtxA m;
            m.Set(e->m_a0);
            if (e && m.m_pos.DistanceSquared(GetXform()->m_pos) < range)
                m_134 &= ~0x2000000;
        }
    }
    for (m_8c0 = 0; m_8c0 < m_138->m_c0->m_14 - 1; m_8c0++)
    {
        if (!(m_138->m_c0->m_18[m_8c0].m_8 * m_948 < m_8ec))
            break;
    }
    if (m_924 <= 0 && !TestFlag(19) && !IsSpinning() && !IsFlipped())
    {
        if (player && m_908 > 0 && --m_908 == 0)
        {
            int a;
            int b;
            if (m_10e9)
            {
                m_10e9 = 0;
                a = 1;
                b = 2;
            }
            else
            {
                a = 3;
                b = 5;
                if (m_918[0])
                    m_918[0]->SetState(player->m_58, 1, 0);
                for (int k = 0; k < 2; k++)
                {
                    m_90c[k] = m_90c[k + 1];
                    m_918[k] = m_918[k + 1];
                }
                m_90c[2] = 0;
                m_918[2] = 0;
            }
            if (m_90c[0])
            {
                if (m_918[0])
                    m_918[0]->SetState(player->m_58, 1, a);
                m_468 = m_90c[0]->m_14;
                if (m_90c[0]->m_0 > 0)
                {
                    m_18->m_pSlaveOwner = (Player_Base*)player;
                    m_250.InitAllSlavesNow(this, m_90c[0], 0x32, 0);
                    m_18->m_pSlaveOwner = 0;
                    u32 t = m_90c[0]->m_8;
                    m_924 = t;
                    if (t <= 0)
                        m_924 = 1;
                }
            }
            if (m_90c[1] && m_918[1])
                m_918[1]->SetState(player->m_58, 1, b);
        }
    }
    else
        m_908 = 2;
    m_134 &= ~0x80000;
    m_550 = *GetVelocity();
    m_944 = BlendValue(m_944 - 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1e-4f);
    if (Singleton<sbi::DistributedInterval>::pSingleton->DoInterval(m_124))
        m_134 &= ~0x8000;
    bool halted = Halted();
    if (m_10c4 && !halted)
        m_10c6 += (u16)g_iDeltaTimeMS;
    for (u32 i = 0; i < m_138->m_bc->m_38; i++)
    {
        KmJoint* j = &m_138->m_bc->m_3c[i];
        Vector* d;
        u8 k = j->m_2;
        if (k)
        {
            Matrix* b = Bone(j->m_0 - k);
            d = &b->m_10;
            b->m_pos.x -= m_wheels[i].m_18 * d->x;
            b->m_pos.y -= d->y * m_wheels[i].m_18;
            b->m_pos.z -= d->z * m_wheels[i].m_18;
        }
        else
            d = &GetXform()->m_10;
        Matrix* b2 = Bone(j->m_0);
        b2->m_pos.x -= m_wheels[i].m_18 * d->x;
        b2->m_pos.y -= d->y * m_wheels[i].m_18;
        b2->m_pos.z -= d->z * m_wheels[i].m_18;
    }
    KmVA prev;
    prev = *GetVelocity();
    if (!TestFlag30(27))
    {
        ComputeForces();
        IntegrateNonLateral();
    }
    else
    {
        if (!m_10c4 && !Info())
            GetVelocity()->SetIdentity();
        else
        {
            u32 t = TimeGetTime();
            if (m_10c4)
                t = m_10c6;
            if (m_470)
                m_470->SetT((float)(t - m_f30.m_start) / (float)(m_f30.m_end - m_f30.m_start));
            KmVA p;
            m_f30.Eval(&p, t);
            GetVelocity()->SetDiff(p, GetXform()->m_pos);
            *GetVelocity() *= 1.0f / g_fDeltaTimeSec;
            m_1060 = t;
            m_1070 = p;
            m_1080.Assign(*GetVelocity());
            m_1080 *= 0.001f;
            if (m_470)
            {
                m_470->SetA(&m_1070);
                m_470->SetB(&m_1080);
            }
            if (Info())
            {
                float* v = &m_8ec;
                *v = (float)Info()->m_22;
                *v *= 2.0f;
                SetMode(Info()->m_20, 0);
                if (Info()->m_24 & 1)
                    m_134 |= 0x20000000;
                else
                    m_134 &= ~0x20000000;
            }
            else
            {
                m_8ec = DotF(*GetVelocity(), GetXform()->m_20);
            }
            float sp = GetVelocity()->Length();
            float old = prev.Length();
            if (sp > 0.005f && sp >= old)
                m_1004 += g_iDeltaTimeMS;
            else
                m_1004 = 0;
            if (m_470)
                m_470->SetC(m_1004);
        }
        SimpleTurboUpdate();
        SimpleCosmeticWheelUpdate();
    }
    m_ff0.SetDiff(*GetVelocity(), prev);
    m_ff0 *= 0.001f;
    m_ff0 *= 1.0f / g_fDeltaTimeMS;
    if (m_470)
        m_470->SetSpeed(m_8ec);
    KmVolume* vz = Vols()->IsPointWithinVolumesOfType(&GetXform()->m_pos, 8);
    if (vz)
    {
        KmVolDef* d = vz->m_4c;
        if (m_928 != d)
        {
            m_928 = d;
            if (d->m_4)
            {
                m_8d8 = 0;
                m_9e8 = d->m_0;
                m_978 = 1;
                m_960 = d->m_4;
            }
            KmVolFx* f = d->m_8;
            if (f)
            {
                m_964 = f;
                if (f->m_14)
                {
                    KmMsg msg;
                    msg.m_fx = f->m_14;
                    msg.m_pos = GetXform()->m_pos;
                    msg.m_vel = *GetVelocity();
                    {
                        float k = (float)g_iLastDeltaTimeMS * 0.001f;
                        msg.m_rot.x = 0.0f;
                        msg.m_rot.y = 0.0f;
                        msg.m_rot.z = 0.0f;
                        msg.m_rot.w = 1.0f;
                        msg.m_58 = 0.0f;
                        msg.m_5c = 0.0f;
                        msg.m_54 = 0;
                        msg.m_pos.SubScaled(msg.m_vel, k);
                    }
                    msg.m_q.SetIdentity();
                    msg.m_64 = (m_30 >> 27) & 1;
                    msg.m_0 = m_34;
                    msg.m_4 = 0;
                    m_18->CreateThing((Thing_Base*)this, 0x129960A0, &msg);
                }
                if (m_964->m_c == 1)
                {
                    GetVelocity()->x = 0.0f;
                    GetVelocity()->y = 0.0f;
                    GetVelocity()->z = 0.0f;
                }
            }
        }
        if (m_5b8 && d->m_4)
            SelectAnim(d->m_4->m_4);
        if (!m_9c4 && d->m_8 && m_964->m_0)
            m_9c4 = -1;
    }
    else
        m_928 = 0;
    CollideWithForceBoxes();
    if (m_9dc > 0)
    {
        if (m_9dc > (int)g_iDeltaTimeMS)
            m_9dc -= g_iDeltaTimeMS;
        else
            m_9dc = 0;
    }
    if (m_8fc > 0 && (m_8fc -= g_iDeltaTimeMS) <= 0)
    {
#if defined(_MSC_VER) && !defined(__clang__)
        if (m_a00 > 0 && Blk()->m_54 > 0)
#else
        if (m_a00 > 0 && Blk()->m_54 != 0)
#endif
        {
            m_18->m_pSlaveOwner = (Player_Base*)player;
#if defined(_MSC_VER)
            m_250.InitAllSlavesNow(this, (void*)&Blk()->m_54->m_4, 0xB, 0);
#else
            KmSlaveArray slaves = Blk()->m_54->Slaves();
            m_250.InitAllSlavesNow(this, &slaves, 0xB, 0);
#endif
            m_18->m_pSlaveOwner = 0;
        }
        m_8ec = 0.0f;
    }
    if (m_900 > 0)
    {
        if (m_a08 > 0)
            m_900 = 0;
        else if (player && player->Ctl()->Test8(0, 0, 0))
            m_900 -= 500;
        else
            m_900 -= g_iDeltaTimeMS;
        if (m_900 <= 0)
        {
            if (m_a08 <= 0)
            {
#if defined(_MSC_VER) && !defined(__clang__)
                if (m_a00 > 0 && Blk()->m_54 > 0)
#else
                if (m_a00 > 0 && Blk()->m_54 != 0)
#endif
                {
                    m_18->m_pSlaveOwner = (Player_Base*)player;
#if defined(_MSC_VER)
                    m_250.InitAllSlavesNow(this, (void*)&Blk()->m_54->m_4, 0xB, 0);
#else
                    KmSlaveArray slaves = Blk()->m_54->Slaves();
                    m_250.InitAllSlavesNow(this, &slaves, 0xB, 0);
#endif
                    m_18->m_pSlaveOwner = 0;
                }
                m_8ec = 0.0f;
            }
            if (player)
                Rules()->SetCodeVariable(0x7E2, player->m_4c, 0, 0, 0, 0);
        }
        else if (player)
            Rules()->SetCodeVariable(0x7E2, player->m_4c, m_900, 0, 0, 0);
    }
    if (m_a00 > 0)
    {
        if (m_a00 > g_iDeltaTimeMS)
            m_a00 -= g_iDeltaTimeMS;
        else
        {
            m_a00 = 0;
            m_250.ReleaseSlavesByType(0xB);
        }
    }
    if (m_a08 > 0)
    {
        if (m_a08 > g_iDeltaTimeMS)
            m_a08 -= g_iDeltaTimeMS;
        else
            m_a08 = 0;
    }
    if (m_958 > 0)
    {
        m_97c = 0;
        m_95c -= g_iDeltaTimeMS;
        if (m_95c <= 0 && (m_958 -= g_iDeltaTimeMS) <= 0)
        {
            KmVA q;
            KmLoc* loc = 0;
            if ((!player || !player->m_b1) && m_968 && !m_974 && m_968->m_4 != -1)
                loc = Lvl()->GetTileOfType(4, m_968->m_4, 0x90);
            if (loc)
            {
                GetXform()->SetM(loc->m_20);
                GetXform()->m_pos.y += Blk()->m_4c;
                m_a0.SetFromMatrix(*GetXform());
            }
            else if (m_96c)
            {
                m_a0.SetEuler(m_96c->m_30);
                q.SetEuler(m_96c->m_30);
                GetXform()->SetRot(q, 1.0f);
                GetXform()->m_pos.Assign(m_96c->m_20);
                GetXform()->m_pos.y += Blk()->m_4c;
            }
            else if (m_970)
            {
                KmNode* n = Nodes()->GetNavPoint(*m_970->m_40);
                GetXform()->m_20.SetDiff(n->m_20, m_970->m_20);
                GetXform()->m_20.Normalize();
                GetXform()->m_pos.Assign(m_970->m_20);
                GetXform()->m_pos.y += Blk()->m_4c;
                GetXform()->m_10.x = 0.0f;
                GetXform()->m_10.y = 1.0f;
                GetXform()->m_10.z = 0.0f;
                GetXform()->m_0.SetCross(GetXform()->m_10, GetXform()->m_20);
                GetXform()->m_10.SetCross(GetXform()->m_20, GetXform()->m_0);
                GetXform()->m_0.Normalize();
                GetXform()->m_10.Normalize();
                m_a0.SetFromMatrix(*GetXform());
            }
            if (!TestFlag30(27))
                m_97c = 1;
            GetXform()->m_pos.x += fBumpOffset;
            fBumpOffset += 0.1f;
            if (fBumpOffset >= 1.0f)
                fBumpOffset = 0.0f;
            KmModel* md = m_138;
            m_964 = (KmVolFx*)md->m_b4->m_4->m_50;
            m_9c4 = -1;
            if (md->m_d4 > 9)
                m_250.InitAllSlavesNow(this, &md->m_d8[9], 0xC, 0);
            if (m_a00 > 0)
            {
                m_a00 = 0;
                m_250.ReleaseSlavesByType(0xB);
            }
            m_50.ReleaseSlavesBySlaveType(0x46);
            GetVelocity()->x = 0.0f;
            GetVelocity()->y = 0.0f;
            GetVelocity()->z = 0.0f;
            m_8ec = 0.0f;
            u32 now = TimeGetTime();
            q.SetIdentity();
            m_db0.Reset(now, q, GetXform()->m_pos);
            m_df0.Reset(now, q, GetXform()->m_pos);
            m_df0.UpdateKart(this);
            m_490.SetIdentity();
            RefreshAngularVelocity();
            m_968 = 0;
            m_95c = 0;
            m_958 = 0;
            m_96c = 0;
            m_960 = 0;
            m_8d8 = 0;
            m_250.ReleaseSlavesByType(1);
            m_134 &= ~0x800;
            SelectMotionState(true, 0);
            if (player)
            {
                Rules()->SetCodeVariable(0x809, player->m_4c, 0, 0, 0, 0);
                player->Ctl()->Stop(5);
            }
            m_904 = 100000;
            if (TestFlag(23))
            {
                m_250.ReleaseSlavesByType(0x28);
                m_250.InitAllSlavesNow(this, &m_138->m_d8[4], 0x3C, 0);
            }
            switch (mode)
            {
            case 1:
            case 2:
            case 6:
            case 7:
            case 8:
                if (!TestFlag30(27))
                    SetMode(Rules()->GetCodeVariable(0x7F0, 0, 0, 0, 0), 0);
                break;
            case 3:
                if (!TestFlag30(27))
                    SetMode(0, 0);
                break;
            case 0:
            case 4:
            case 5:
            case 9:
            case 10:
            case 11:
                m_a30 = 2;
                break;
            }
            if (GetHealth() > 0 && Blk()->m_58)
            {
                m_18->m_pSlaveOwner = (Player_Base*)player;
#if defined(_MSC_VER)
                m_250.InitAllSlavesNow(this, &Blk()->m_58->m_4, 0xB, 0);
#else
                KmSlaveArray slaves = Blk()->m_58->Slaves();
                m_250.InitAllSlavesNow(this, &slaves, 0xB, 0);
#endif
                m_18->m_pSlaveOwner = 0;
                u32 n = Blk()->m_58->m_0;
                if (m_a00 < n)
                {
                    m_a00 = n;
                    m_a04 = n;
                }
            }
        }
    }
    else if (m_97c && m_5b8 > 0)
        m_97c = 0;
    if ((m_5b4 -= g_iDeltaTimeMS) < 0)
    {
        m_5b0 = Nodes()->FindIndexOfNearestNavPoint(&GetXform()->m_pos, m_5b0, false, 1e10f, 0);
        m_5b4 = RandomAdd_s32(300, 100);
        if (m_958 <= 0 && m_5b0 != -1 && m_970)
        {
            KmNode* n = Nodes()->GetNavPoint(m_5b0);
            if (n && GetXform()->m_pos.DistanceSquared(n->m_20) > 4000000.0f)
                m_958 = 1500;
        }
    }
    m_8e0 += g_iDeltaTimeMS;
    m_8e4 += g_iDeltaTimeMS;
    if (m_940 != -1)
    {
        float v4;
        float p4;
        if (!TestFlag(18) && m_930 <= 0)
        {
            Snd()->StopSoundSource(m_940);
            m_940 = -1;
        }
        else if (m_5b8)
        {
            KmRange* r = m_138->m_b4->m_c;
            p4 = RandomAdd(r->m_14, r->m_18);
            u32 c = m_138->m_b4->m_0->m_c;
            if (c - 1)
                p4 *= (float)m_930 / (float)(c - 1) * 0.4f + 0.8f;
            v4 = m_138->m_b4->m_c->m_10;
            Snd()->SetSoundSource(m_940, 5, &GetXform()->m_pos);
            Snd()->SetSoundSource(m_940, 6, GetVelocity());
            Snd()->SetSoundSource(m_940, 1, &p4);
            Snd()->SetSoundSource(m_940, 0, &v4);
        }
        else
        {
            v4 = 0.0f;
            Snd()->SetSoundSource(m_940, 0, &v4);
        }
    }
    if (m_938 != -1 && fabsf(m_8ec) < 90.0f)
    {
        float e4 = m_138->m_c4->m_4;
        vol = (e4 - fabsf(m_8ec)) / e4 * m_138->m_c4->m_8->m_10;
        range = RandomAdd(m_138->m_c4->m_8->m_14, m_138->m_c4->m_8->m_18);
        if (vol < 0.0f)
            vol = 0.0f;
        else if (vol > 1.0f)
            vol = 1.0f;
        Snd()->SetSoundSource(m_938, 5, &GetXform()->m_pos);
        Snd()->SetSoundSource(m_938, 6, GetVelocity());
        Snd()->SetSoundSource(m_938, 1, &range);
        Snd()->SetSoundSource(m_938, 0, &vol);
    }
    if (m_934 != -1)
    {
        if (m_8f4 > m_8ec)
            m_8f4 = m_8ec;
        else if (m_8f4 != m_8ec)
        {
            m_8f4 += g_fDeltaTimeSec * 300.0f;
            if (m_8f4 > m_8ec)
                m_8f4 = m_8ec;
        }
        KmModel* md = m_138;
        float e4 = md->m_c4->m_4;
        vol = (1.0f - (e4 - fabsf(m_8ec)) / e4) * md->m_c4->m_8->m_10;
        range = m_8f4 / md->m_c4->m_c;
        if (range < 0.0f)
            range = range * -1.0f;
        range = range + md->m_c4->m_10;
        if (range > md->m_c4->m_14)
            range = md->m_c4->m_14;
        if (vol < 0.0f)
            vol = 0.0f;
        else if (vol > 1.0f)
            vol = 1.0f;
        Snd()->SetSoundSource(m_934, 0, &vol);
        Snd()->SetSoundSource(m_934, 5, &GetXform()->m_pos);
        Snd()->SetSoundSource(m_934, 6, GetVelocity());
        Snd()->SetSoundSource(m_934, 1, &range);
    }
    float fwd = DotF(*GetVelocity(), GetXform()->m_20) * g_fDeltaTimeSec;
    float spd = g_fDeltaTimeSec * m_8ec;
    if (player && player->Ctl()->Test4(1, 0, 0))
    {
        for (u32 i = 0; i < m_138->m_bc->m_38; i++)
        {
            m_wheels[i].m_0 += ((1.0f - m_138->m_b8->m_4->m_8->m_48) * fwd + spd * m_138->m_b8->m_4->m_8->m_48) / m_138->m_bc->m_3c[i].m_4;
        }
    }
    else
    {
        for (u32 i = 0; i < m_138->m_bc->m_38; i++)
        {
            m_wheels[i].m_0 += ((1.0f - m_138->m_b8->m_4->m_8->m_48) * fwd + spd * m_138->m_b8->m_4->m_8->m_48) / m_138->m_bc->m_3c[i].m_4;
        }
    }
    if (player)
        ExecuteCombo();
    }
tail:
    if (!CheckReplay())
        return;
    if (m_10e4 && m_10e4->Busy())
    {
        GetVelocity()->SetIdentity();
        m_10c4 = 0;
    }
}

PMR_KOFFSET(Thing_PMR_Kart_Base, m_130, 0x130); PMR_KOFFSET(Thing_PMR_Kart_Base, m_948, 0x948); PMR_KOFFSET(Thing_PMR_Kart_Base, m_10e9, 0x10E9);

#if !defined(_MSC_VER)
KmQuery::KmQuery(const Vector* pos, u32 id)
{
    __builtin_memcpy(this, pos, 0xC);
    m_c = id;
}
#endif
