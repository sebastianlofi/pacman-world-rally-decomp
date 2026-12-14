#include "pmr/types.h"
#include "pmr/KartLayout.h"
#include "pmr/Singleton.h"
#include "pmr/ThingManager_Process.h"
#include "pmr/GameSettings_Process_Game.h"
#include "pmr/ViewSize.h"

struct Matrix;
#if defined(_MSC_VER)
class Vector
#else
class alignas(16) Vector
#endif
{
public:
    float x, y, z, w;
    Vector& operator=(const Vector& o);
    void Transform(const Vector& v, const Matrix& m);
};
class __declspec(align(16)) CVec4A : public Vector {};
#if defined(_MSC_VER)
class Quaternion_Base : public Vector
#else
class alignas(16) Quaternion_Base : public Vector
#endif
{
public:
    __declspec(noinline) Quaternion_Base();
};
class __declspec(align(16)) CQuatA : public Quaternion_Base {};
extern "C" int TimeGetTime();
#if defined(_MSC_VER)
inline void Ident(Vector& v) { static_cast<Quaternion_Base&>(v).Quaternion_Base::Quaternion_Base(); }
#else
inline void Ident(Vector& v) { static_cast<Quaternion_Base&>(v) = Quaternion_Base(); }
#endif

#if defined(_MSC_VER)
struct Matrix
#else
struct alignas(16) Matrix
#endif
{
    u8 pad0[0x10];
    Vector m_10;
    u8 pad20[0x10];
    Vector m_pos;
    void FromQuaternion_(const Vector* q, float s);
};

class SoundManager
{
public:
    void PlaySoundSource(int voice);
    void StopSoundSource(int voice);
    void SetSoundSource(int voice, int kind, const void* value);
#if defined(_MSC_VER) && !defined(__clang__)
    int CreateSoundSource(int group, int flag);
#else
    int CreateSoundSource(u8 group, u8 flag);
#endif
};
struct KmCurrent { u8 pad0[PMR_VIEW_SIZE(0x20, 0x40)]; void** m_20; };
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || __builtin_offsetof(KmCurrent, m_20) == 0x40, "KmCurrent: WorldGameRules::m_eyes natively");
#endif

struct KmShapeList { u32 m_count; u8* m_items; u32 m_8; };
struct KmSlotSrc { u16 m_id; u8 m_local; u8 pad3; u8 pad4[0x10]; };
struct KmSub { u8 pad0[4]; u8 m_4; u8 pad5[4]; u8 m_9; };
struct KmVoiceDesc { u32 m_0; u8 m_4; u8 m_5; u8 pad6[2]; KmSub* m_8; };
struct KmVoices { KmVoiceDesc* m_0; u32 m_4; KmVoiceDesc* m_8; };
struct KmBodyRef { u8 pad0[0x10]; Vector m_pos; };
struct KmBody { u8 pad0[PMR_VIEW_SIZE(4, 0x8)]; KmBodyRef* m_4; KmVoiceDesc* m_8; };
#if defined(_MSC_VER)
struct KmShape { u8 pad0[0x20]; int m_20; };
#else
struct KmShape { u8 pad0[0x20]; float m_20; };
#endif
struct KmDesc { u8 pad0[0xC]; u8 m_c; u8 padd[3]; KmShape* m_10; };
struct KmDescs { u8 pad0[PMR_VIEW_SIZE(4, 0x8)]; KmDesc** m_4; };
struct KmBoneRef { u8 pad0[PMR_VIEW_SIZE(0x10, 0x20)]; void* m_10; };
struct KmSkel
{
    u8 pad0[PMR_VIEW_SIZE(4, 0x8)];
    KmBoneRef* m_4;
    void* m_8;
    void* m_c;
    void* m_10;
    u8 pad14[PMR_VIEW_SIZE(4, 0x8)];
    void* m_18;
    u8 pad1c[PMR_VIEW_SIZE(0x38 - 0x1C, 0x20)];
    u32 m_slotCount;
    KmSlotSrc* m_slots;
};
struct KmModel
{
    int m_refs;
    u8 pad4[0xAC - 4];
    u32 m_ac;
    u8 padb0[PMR_KSCRIPT(0xB4) - PMR_KSCRIPT(0xB0)];
    KmBody* m_b4;
    KmDescs* m_b8;
    KmSkel* m_bc;
    u8 padc0[PMR_KSCRIPT(0xC4) - PMR_KSCRIPT(0xC0)];
    KmVoices* m_c4;
    u8 padc8[PMR_KSCRIPT(0xD4) - PMR_KSCRIPT(0xC8)];
    u32 m_listCount;
    KmShapeList* m_lists;
    u8 paddc[PMR_KSCRIPT(0xE0) - PMR_KSCRIPT(0xDC)];
    KmShapeList* m_e0;
};

class Thing_PMR_Kart;
struct KmBase20 { __w64 int m_0; };
struct KmPad20 { void* pad[0x20 / 4]; };
struct KmBase14 : KmPad20, KmBase20 {};
struct KmFlag2C { u8 pad0[0x2C]; u8 m_2c; };
struct KmMatrix { float m[16]; void SetIdentity(); };
struct KartPositionExtrapolator
{
    int m_time;
    u8 pad4[0xC];
    Vector m_a;
    Vector m_b;
    Vector m_c;
    void Init() { m_time = TimeGetTime(); Ident(m_a); Ident(m_b); }
    void Set(int t, const Vector& p, const Vector& z) { m_time = t; m_b = z; Ident(m_c); m_a = p; }
    void UpdateKart(class Thing_PMR_Kart* k);
};
struct KmPath
{
    u32 m_0;
    u32 m_4;
    u8 pad8[0x18];
    Vector m_20, m_30, m_40;
    u8 pad50[0x30];
    void Init() { m_0 = 0; m_4 = 1; Ident(m_20); Ident(m_30); Ident(m_40); }
    void Set(const Vector* p0, const Vector* v0, u32 t0, const Vector* p1, const Vector* v1, u32 t1);
};
struct KmLerp
{
    u8 m_data[0x40];
    void Reset();
    void Start(const Vector* from, u32 t0, const Vector* to, u32 t1);
};
struct KmSpawn
{
    u8 pad0[PMR_KARTSPAWN_SCRIPT]; KmModel* m_model; u8 pad14[0x20 - PMR_KARTSPAWN_SCRIPT - sizeof(void*)];
    Vector m_20; Vector m_30; u8 pad40[PMR_KARTSPAWN_PASSIVE - 0x40]; u8 m_5c;
};
#if !defined(_MSC_VER)
static_assert(__builtin_offsetof(KmSpawn, m_5c) == PMR_KARTSPAWN_PASSIVE && __builtin_offsetof(KmSpawn, m_20) == 0x20, "KmSpawn (pmr/ViewSize.h)");
#endif
namespace sbi { class DistributedInterval
{
public:
    void Register(u32* id, u32 a, u32 b);
    u32 Get(u32 id);
    void CreateObjectRandom(u32* t, u32 a, u32 b);
}; }
class Vector_Base { public: static Vector m_zero; };
#if defined(_MSC_VER)
struct KmPose { u8 m_data[0x800]; };
#else
struct alignas(16) KmPose { u8 m_data[0x800]; };
#endif
struct KmBind { void* m_0; void* m_4; u8 pad8[8]; };

struct KmSlot
{
    __w64 unsigned int m_0;
    u32 m_id;
    u8 pad8[0x14 - 8];
    u32 m_14;
    u8 pad18[4];
    __w64 unsigned int m_1c;
    u8 pad20[4];
    u32 m_24;
    Vector* m_28;
    u32 m_2c;
    u16 m_30;
    u16 m_32;
    u32 m_34;
    u32 m_38;
    u8 pad3c[3];
    u8 m_3f;
    u8 pad40[4];
    __w64 unsigned int m_44;
    u8 pad48[8];
    Vector m_50;
};
struct KmSlotBlock
{
    int m_id;
    u32 m_n;
    u32 m_5b8;
    u8 pad5bc[0x5C0 - 0x5BC];
    KmSlot m_slots[8];
    u32 m_8c0;
    u8 pad8c4[0x8D8 - 0x8C4];
    u32 m_8d8;
    u32 m_8dc;
    u32 m_8e0;
    u32 m_8e4;
    float* m_8e8;
    void Reset() { m_8e8 = 0; m_n = 0; m_id = -1; }
};

class Motion
{
public:
    void InitAllSlavesNow(Thing_PMR_Kart* k, const KmShapeList* list, u8 mask, void* at);
    void Build();
    void Update(const Vector* pos, const Vector* rot, KmPose* pose, const float* a);
    void Release();
    void AddSlotA(__w64 unsigned int* p);
    void AddSlot(KmSlot* s);
    void AddDifferenceAnimModifier(KmBind* b);
};

class InterfaceObject { public: void SetState(u32 a, int b, int c); };
struct KmOwner { u8 pad0[PMR_VIEW_SIZE(0x58, 0x80)]; u32 m_58; };

class Thing_PMR_Kart_Base
{
public:
    virtual void V00(); virtual void V01();
    virtual Matrix* GetXform();
    virtual void V03(); virtual void V04(); virtual void V05(); virtual void V06();
    virtual void V07(); virtual void V08();
#if !defined(_MSC_VER)
    virtual ~Thing_PMR_Kart_Base();
#endif
    virtual void V09(); virtual void V10();
    virtual void V11(); virtual void V12(); virtual void V13();
    virtual void Attach(KmOwner* o);
    virtual void V15(); virtual void V16(); virtual void V17(); virtual void V18(); virtual void V19();
    virtual void V20(); virtual void V21(); virtual void V22(); virtual void V23(); virtual void V24();
    virtual void V25(); virtual void V26(); virtual void V27(); virtual void V28(); virtual void V29();
    virtual void V30x(); virtual void SetLevel(int v, int b);
    virtual void V32x(); virtual void V33x(); virtual void V34x(); virtual void V35x(); virtual void V36x(); virtual void V37x(); virtual void V38x();
#if defined(_MSC_VER)
    virtual void SetShape(int s);
#else
    virtual void SetShape(float s);
#endif
    virtual void V40(); virtual void V41(); virtual void V42(); virtual void V43(); virtual void V44();
    virtual __w64 int GetTeam();
    virtual char Init_Internal(void* data);
};
class Thing_PMR_Kart : public Thing_PMR_Kart_Base
{
public:
    u8 pad4[PMR_KPAD(0x4, 0x14)];
    KmBase14* m_14;
    ThingManager_Process* m_18;
    u8 pad1c[PMR_KPAD(0x1C, 0x28)];
    KmOwner* m_28;
    u8 pad2c[0x30 - 0x2C];
    union
    {
        u32 m_flags;
        struct
        {
            u8 m_30;
            u8 m_31;
            u8 m_32;
            u8 m_33;
        };
    };
    u32 m_34;
    u8 pad38[0x4A - 0x38];
    u16 m_4a;
    u8 pad4c[PMR_KPAD(0x4C, 0xA0)];
    Vector m_a0;
    u8 padb0[PMR_KPAD(0xB0, 0x124)];
    u32 m_124;
    u8 pad128[0x134 - 0x128];
    union { u32 m_134; struct { u8 m_134pad[3]; u8 m_137; }; };
    KmModel* m_model;
    u8 pad13c[PMR_KPAD(0x13C, 0x140)];
    Vector m_140;
    u8 pad150[0x1ED - 0x150];
    u8 m_1ed;
    u8 pad1ee[PMR_KPAD(0x1EE, 0x248)];
    KmModel* m_248;
    u8 pad24c[PMR_KPAD(0x24C, 0x250)];
    Motion m_player;
    u8 pad251[PMR_KPAD(0x251, 0x27C)];
    ThingManager_Process* m_27c;
    u8 pad280[PMR_KPAD(0x280, 0x350)];
    s16 m_animState;
    u8 pad352[PMR_KPAD(0x352, 0x470)];
    KmFlag2C* m_470;
    u8 pad474[PMR_KPAD(0x474, 0x490)];
    Vector m_490;
    Vector m_4a0;
    Vector m_4b0;
    KmMatrix m_4c0;
    Vector m_500;
    Vector m_510;
    Vector m_520;
    u8 pad530[0x550 - 0x530];
    u32 m_550;
    u32 m_554;
    u32 m_558;
    u8 pad55c[0x560 - 0x55C];
    KmBind m_binds[4];
    u8 pad5a0[0x5B0 - 0x5A0];
    KmSlotBlock m_5b0;
    u32 m_8ec;
    u32 m_8f0;
    u32 m_8f4;
    u32 m_8f8;
    u32 m_8fc;
    u32 m_900;
    u32 m_904;
    u8 m_908;
    u8 pad909[0x90C - 0x909];
    __w64 unsigned int m_90c[3];
    union { struct { __w64 unsigned int m_918; InterfaceObject* m_91c[2]; }; __w64 unsigned int m_918a[3]; };
    u32 m_924;
    __w64 unsigned int m_928;
    u32 m_92c;
    u8 m_930;
    u8 pad931[0x934 - 0x931];
    int m_voices[4];
    float m_944;
    u8 pad948[0x954 - 0x948];
    u32 m_954;
    u32 m_958;
    u32 m_95c;
    __w64 unsigned int m_960;
    __w64 unsigned int m_964;
    __w64 unsigned int m_968;
    __w64 unsigned int m_96c;
    __w64 unsigned int m_970;
    u8 pad974[0x975 - 0x974];
    u8 m_975;
    u8 m_976;
    u8 pad977[0x978 - 0x977];
    u8 m_978;
    u8 m_979;
    u8 m_97a;
    u8 m_97b;
    u8 m_97c;
    u8 pad97d[0x9A0 - 0x97D];
    float m_9a0;
    u8 pad9a4[0x9C4 - 0x9A4];
    u32 m_9c4;
    u32 m_9c8;
    float m_9cc;
    float m_9d0;
    float m_9d4;
    float m_9d8;
    u32 m_9dc;
    u32 m_9e0;
    u32 m_9e4;
    u8 pad9e8[0x9EC - 0x9E8];
    u32 m_9ec;
    float m_9f0;
    u32 m_9f4;
    u32 m_9f8;
    __w64 unsigned int m_9fc;
    int m_a00;
    u32 m_a04;
    int m_a08;
    float m_a0c;
    __w64 unsigned int m_a10;
    u32 m_a14;
    u32 m_a18;
    u32 m_a1c;
    u32 m_a20;
    float m_a24;
    u32 m_a28;
    u8 pada2c[0xA30 - 0xA2C];
    u8 m_a30;
    u8 m_a31;
    u8 m_a32;
    u8 pada33[0xA8C - 0xA33];
    u32 m_a8c;
    u8 pada90[PMR_KPAD(0xA90, 0xD90)];
    u32 m_d90;
    u8 m_d94;
    u8 padd95[PMR_KPAD(0xD95, 0xDA4)];
    __w64 int m_da4;
    __w64 int m_da8;
#if !(defined(__LP64__) || defined(_WIN64))
    u8 paddac[PMR_KPAD(0xDAC, 0xDB0)];
#endif
    KartPositionExtrapolator m_db0;
    KartPositionExtrapolator m_df0;
    u8 pade30[PMR_KPAD(0xE30, 0xF30)];
    KmPath m_f30;
    KmLerp m_fb0;
    Vector m_ff0;
    u32 m_1000;
    u32 m_1004;
    u8 pad1008[0x1030 - 0x1008];
    u32 m_1030;
    int m_1034;
    u8 pad1038[0x1040 - 0x1038];
    Vector m_1040;
    Vector m_1050;
    int m_1060;
    u8 pad1064[0x1070 - 0x1064];
    Vector m_1070;
    Vector m_1080;
    Vector m_1090;
    Vector m_10a0;
    u32 m_10b0;
    u32 m_10b4;
    u32 m_10b8;
    u8 pad10bc[0x10C0 - 0x10BC];
    u32 m_10c0;
    u8 m_10c4;
    u8 pad10c5[0x10C6 - 0x10C5];
    u16 m_10c6;
    u16 m_10c8;
    u8 pad10ca[0x10E0 - 0x10CA];
    __w64 unsigned int m_10e0;
    __w64 unsigned int m_10e4;
    u8 m_10e8;
    u8 m_10e9;

    SoundManager* Sound() { return ((SoundManager*)m_18->m_pSoundManager); }
    void Extract_Keyframes(KmPose* pose);
    void SelectMotionState(bool active, s16 state);
    void InitInverseBodyInertiaTensor();
    void ChangeScript(KmModel* model);
#if !defined(_MSC_VER)
    virtual u32 GetWorldTileType();
#endif
    virtual char Init_Internal(void* data);
};

void Thing_PMR_Kart::ChangeScript(KmModel* model)
{
    if (m_model == model)
        return;
    bool alt = model == m_248 && m_model;
    if (model == *((KmCurrent*)((GameSettings_Process_Game*)m_18->m_pGameSettings)->GetGameData())->m_20)
    {
        KmOwner* o = m_28;
        for (int i = 0; i < 2; i++)
        {
            if (m_91c[i] && o)
                m_91c[i]->SetState(o->m_58, 1, 0);
            m_91c[i] = 0;
            m_90c[i + 1] = 0;
        }
        m_10e9 = 0;
    }
    else
        m_10e9 = 1;
    if (m_voices[0] != -1)
    {
        Sound()->StopSoundSource(m_voices[0]);
        m_voices[0] = -1;
    }
    if (m_voices[1] != -1)
    {
        Sound()->StopSoundSource(m_voices[1]);
        m_voices[1] = -1;
    }
    if (m_voices[2] != -1)
    {
        Sound()->StopSoundSource(m_voices[2]);
        m_voices[2] = -1;
    }
    if (m_voices[3] != -1)
    {
        Sound()->StopSoundSource(m_voices[3]);
        m_voices[3] = -1;
    }
    m_player.Release();
    m_model->m_refs--;
    m_model = model;
    model->m_refs++;
    m_976 = 0;
    m_9e0 = 0;
    m_9f0 = 1.0f;
    m_930 = 0;
    m_a14 = 0;
    m_8fc = 0;
    m_5b0.m_8c0 = 0;
    m_975 = 0;
    KmDesc* d = *m_model->m_b8->m_4;
    if (!d->m_c)
    {
        SetShape(d->m_10->m_20);
        m_4a = 9;
    }
    m_animState = 0;
    SelectMotionState(true, -1);
    m_140 = m_model->m_b4->m_4->m_pos;
    KmPose pose;
    Extract_Keyframes(&pose);
    CVec4A pos;
    pos.Transform(m_140, *(Matrix*)GetXform());
    m_27c = m_18;
    m_player.Update(&pos, &m_a0, &pose, 0);
    if (m_model->m_listCount > 0)
    {
        m_18->m_pSlaveOwner = (Player_Base*)m_28;
        m_player.InitAllSlavesNow(this, m_model->m_lists, 0, 0);
        m_18->m_pSlaveOwner = 0;
    }
    switch (((GameSettings_Process_Game*)m_18->m_pGameSettings)->GetCodeVariable(0x7E9, 0, 0, 0, 0))
    {
    case 0:
        m_18->m_pSlaveOwner = (Player_Base*)m_28;
        m_player.InitAllSlavesNow(this, &m_model->m_e0[0], 10, 0);
        m_18->m_pSlaveOwner = 0;
        break;
    case 1:
        m_18->m_pSlaveOwner = (Player_Base*)m_28;
        m_player.InitAllSlavesNow(this, &m_model->m_e0[1], 10, 0);
        m_18->m_pSlaveOwner = 0;
        break;
    case 2:
        m_18->m_pSlaveOwner = (Player_Base*)m_28;
        m_player.InitAllSlavesNow(this, &m_model->m_e0[2], 10, 0);
        m_18->m_pSlaveOwner = 0;
        break;
    case 3:
        m_18->m_pSlaveOwner = (Player_Base*)m_28;
        m_player.InitAllSlavesNow(this, &m_model->m_e0[3], 10, 0);
        m_18->m_pSlaveOwner = 0;
        break;
    case 4:
        m_18->m_pSlaveOwner = (Player_Base*)m_28;
        m_player.InitAllSlavesNow(this, &m_model->m_e0[4], 10, 0);
        m_18->m_pSlaveOwner = 0;
        break;
    case 6:
        m_18->m_pSlaveOwner = (Player_Base*)m_28;
        m_player.InitAllSlavesNow(this, &m_model->m_e0[6], 10, 0);
        m_18->m_pSlaveOwner = 0;
        break;
    case 7:
        m_18->m_pSlaveOwner = (Player_Base*)m_28;
        m_player.InitAllSlavesNow(this, &m_model->m_e0[7], 10, 0);
        m_18->m_pSlaveOwner = 0;
        break;
    case 8:
        m_18->m_pSlaveOwner = (Player_Base*)m_28;
        m_player.InitAllSlavesNow(this, &m_model->m_e0[8], 10, 0);
        m_18->m_pSlaveOwner = 0;
        break;
    case 5:
        m_18->m_pSlaveOwner = (Player_Base*)m_28;
        m_player.InitAllSlavesNow(this, &m_model->m_e0[5], 10, 0);
        m_18->m_pSlaveOwner = 0;
        break;
    case 9:
        m_18->m_pSlaveOwner = (Player_Base*)m_28;
        m_player.InitAllSlavesNow(this, &m_model->m_e0[9], 10, 0);
        m_18->m_pSlaveOwner = 0;
        break;
    case 10:
        m_18->m_pSlaveOwner = (Player_Base*)m_28;
        m_player.InitAllSlavesNow(this, &m_model->m_e0[10], 10, 0);
        m_18->m_pSlaveOwner = 0;
        break;
    case 11:
        m_18->m_pSlaveOwner = (Player_Base*)m_28;
        m_player.InitAllSlavesNow(this, &m_model->m_e0[11], 10, 0);
        m_18->m_pSlaveOwner = 0;
        break;
    }
    m_player.Build();
    for (u32 i = 0; i < m_model->m_bc->m_slotCount; i++)
    {
        KmSlotSrc* src = &m_model->m_bc->m_slots[i];
        KmSlot* s = &m_5b0.m_slots[i];
        s->m_14 = 0;
        s->m_id = src->m_id;
        m_player.AddSlot(s);
        if (!src->m_local)
            s->m_28 = &GetXform()->m_10;
        s->m_24 = src->m_id - src->m_local;
        m_player.AddSlotA(&s->m_1c);
        s->m_34 = 0;
        s->m_30 = 0;
        s->m_32 = 0;
        s->m_3f = 0;
        s->m_38 = 0;
        s->m_2c = 0;
        Ident(s->m_50);
        s->m_44 = 0;
    }
    KmModel* mdl = m_model;
    KmSkel* bc0 = mdl->m_bc;
    if (bc0->m_18)
    {
        m_binds[0].m_0 = bc0->m_4->m_10;
        m_binds[0].m_4 = mdl->m_bc->m_18;
        m_player.AddDifferenceAnimModifier(&m_binds[0]);
    }
    KmSkel* bc1 = m_model->m_bc;
    if (bc1->m_8)
    {
        m_binds[1].m_0 = bc1->m_4->m_10;
        m_binds[1].m_4 = m_model->m_bc->m_8;
        m_player.AddDifferenceAnimModifier(&m_binds[1]);
    }
    KmSkel* bc2 = m_model->m_bc;
    if (bc2->m_c)
    {
        m_binds[2].m_0 = bc2->m_4->m_10;
        m_binds[2].m_4 = m_model->m_bc->m_c;
        m_player.AddDifferenceAnimModifier(&m_binds[2]);
    }
    KmSkel* bc3 = m_model->m_bc;
    if (bc3->m_10)
    {
        m_binds[3].m_0 = bc3->m_4->m_10;
        m_binds[3].m_4 = m_model->m_bc->m_10;
        m_player.AddDifferenceAnimModifier(&m_binds[3]);
    }
    KmVoiceDesc* v = m_model->m_c4->m_8;
    m_voices[0] = -1;
    if (v)
    {
        m_voices[0] = Sound()->CreateSoundSource(v->m_5, 0x1F);
        u32 id = v->m_0;
        Sound()->SetSoundSource(m_voices[0], 8, &id);
        Sound()->SetSoundSource(m_voices[0], 5, &GetXform()->m_pos);
        if (!v->m_4)
        {
            u32 c = v->m_8->m_9;
            Sound()->SetSoundSource(m_voices[0], 2, v->m_8);
            Sound()->SetSoundSource(m_voices[0], 3, &v->m_8->m_4);
            Sound()->SetSoundSource(m_voices[0], 0xC, &c);
        }
        Sound()->PlaySoundSource(m_voices[0]);
    }
    m_voices[1] = -1;
    v = m_model->m_c4->m_0;
    if (v)
    {
        m_voices[1] = Sound()->CreateSoundSource(v->m_5, 0x1F);
        u32 id = v->m_0;
        Sound()->SetSoundSource(m_voices[1], 8, &id);
        Sound()->SetSoundSource(m_voices[1], 5, &GetXform()->m_pos);
        if (!v->m_4)
        {
            u32 c = v->m_8->m_9;
            Sound()->SetSoundSource(m_voices[1], 2, v->m_8);
            Sound()->SetSoundSource(m_voices[1], 3, &v->m_8->m_4);
            Sound()->SetSoundSource(m_voices[1], 0xC, &c);
        }
        Sound()->PlaySoundSource(m_voices[1]);
    }
    m_voices[2] = -1;
    v = m_model->m_b4->m_8;
    if (v)
    {
        u32 on = 0;
        m_voices[2] = Sound()->CreateSoundSource(v->m_5, 0x1F);
        Sound()->SetSoundSource(m_voices[2], 5, &GetXform()->m_pos);
        Sound()->SetSoundSource(m_voices[2], 0, &on);
        if (!m_model->m_b4->m_8->m_4)
        {
            u32 c = v->m_8->m_9;
            Sound()->SetSoundSource(m_voices[2], 2, v->m_8);
            Sound()->SetSoundSource(m_voices[2], 3, &v->m_8->m_4);
            Sound()->SetSoundSource(m_voices[2], 0xC, &c);
        }
        Sound()->PlaySoundSource(m_voices[2]);
        float off = 0.0f;
        Sound()->SetSoundSource(m_voices[2], 0, &off);
    }
    m_voices[3] = -1;
    m_1ed = 1;
    InitInverseBodyInertiaTensor();
    m_31 |= 0x44;
    m_137 |= 4;
    KmShapeList* l = m_model->m_lists;
    for (u32 k = 0; k < l->m_count; k++)
    {
        u8* e = l->m_items + k * PMR_VIEW_SIZE(0x40, 0x50);
        if (e[0] == 6 && (*(u8**)(e + PMR_VIEW_SIZE(4, 8)))[PMR_VIEW_SIZE(0x1A, 0x26)])
            m_32 |= 0x80;
    }
    if (model != m_248)
    {
        m_a0c = 1.3f;
        m_a08 = 8000;
        m_a00 = 8000;
        m_a04 = 0;
    }
    else
    {
        m_a08 = 0;
        m_a00 = 0;
    }
    if (alt && m_model->m_listCount > 0xC)
        m_player.InitAllSlavesNow(this, &m_model->m_lists[12], 0xE, 0);
    Attach(m_28);
}

// FUNCTION: PMR 0x004251F0 // PSP: Thing_PMR_Kart::Init_Internal(void*)
char Thing_PMR_Kart::Init_Internal(void* data)
{
    KmSpawn* sp = (KmSpawn*)data;
    static u32 id;
    if (sp->m_5c)
        m_flags |= 0x08000000;
    else
        m_flags &= ~0x08000000;
    m_model = sp->m_model;
    m_a30 = 0;
    m_5b0.m_5b8 = 4;
    m_9f8 = 0;
    m_9fc = 0;
    m_9f4 = 0;
    m_10e9 = 0;
    sp->m_model->m_refs++;
    m_970 = 0;
    m_34 = m_model->m_ac;
    m_9f0 = 1.0f;
    m_9cc = -1.0f;
    m_9d0 = -1.0f;
    m_9d8 = 1.0f;
    m_a32 = 1;
    m_a31 = 0;
    m_978 = 0;
    m_976 = 0;
    m_a10 = 0;
    m_a00 = 0;
    m_a08 = 0;
    m_9c4 = 0;
    m_a28 = 0;
    m_a14 = 0;
    m_9dc = 0;
    m_5b0.m_8c0 = 0;
    m_550 = 0;
    m_554 = 0;
    m_558 = 0;
    m_9e0 = 0;
    m_8ec = 0;
    m_8f0 = 0;
    m_8f4 = 0;
    m_97b = 0;
    m_908 = 0;
    m_954 = 0;
    m_92c = 0;
    m_930 = 0;
    m_958 = 0;
    m_95c = 0;
    m_97c = 0;
    m_904 = 100000;
    m_a20 = 0;
    m_a1c = 0;
    m_97a = 0;
    m_975 = 0;
    m_a18 = 0;
    Vector& p = GetXform()->m_pos;
    p = sp->m_20;
    Matrix* xf = GetXform();
    xf->FromQuaternion_(&sp->m_30, 1.0f);
    m_a0 = sp->m_30;
    KmDesc* d = *m_model->m_b8->m_4;
    if (!d->m_c)
    {
        SetShape(d->m_10->m_20);
        m_4a = 9;
    }
    SetLevel(((GameSettings_Process_Game*)m_18->m_pGameSettings)->GetCodeVariable(0x7F0, 0, 0, 0, 0), 0);
    m_9d4 = 1.0f;
    m_a24 = 1.0f;
    m_5b0.m_8d8 = 0;
    m_5b0.m_8dc = 3000;
    m_8fc = 0;
    m_900 = 0;
    m_134 = 0;
    m_animState = 0;
    m_9e4 = 0;
    m_9ec = 1000;
    m_928 = 0;
    m_960 = 0;
    m_964 = 0;
    m_979 = 0;
    m_968 = 0;
    m_96c = 0;
    m_9a0 = 0.2857143f;
    m_d94 = 0;
    KmBase20* b = m_14;
    __w64 int base = b->m_0;
    __w64 int team = GetTeam();
    m_da4 = base;
    m_da8 = team;
    m_db0.Init();
    m_df0.Init();
    m_f30.Init();
    m_fb0.Reset();
    Ident(m_1090);
    Ident(m_10a0);
    m_10b0 = 0;
    m_10b4 = 0;
    m_10b8 = 0;
    Ident(m_ff0);
    CQuatA zero;
    int t = TimeGetTime();
    m_db0.Set(t, GetXform()->m_pos, zero);
    m_df0.Set(t, GetXform()->m_pos, zero);
    m_df0.UpdateKart(this);
    m_f30.Set(&GetXform()->m_pos, &zero, 0, &GetXform()->m_pos, &zero, 1);
    m_fb0.Start(&m_a0, 0, &m_a0, 1);
    if (m_470 && m_470->m_2c)
        m_1090 = GetXform()->m_pos;
    m_1004 = 0;
    m_1030 = 0;
    m_1034 = t;
    m_1060 = t;
    m_1070 = m_1040 = GetXform()->m_pos;
    m_1080 = m_1050 = zero;
    m_10c4 = 0;
    m_10e8 = 0;
    m_10c6 = 0;
    m_10c8 = 0;
    m_10e4 = 0;
    m_10e0 = 0;
    SelectMotionState(true, -1);
    m_140 = m_model->m_b4->m_4->m_pos;
    m_model->m_b4->m_4->m_pos.w = 1.0f;
    zero.Transform(m_140, *(Matrix*)GetXform());
    m_27c = m_18;
    m_player.Update(&zero, &m_a0, 0, 0);
    if (m_model->m_listCount > 0)
    {
        m_18->m_pSlaveOwner = (Player_Base*)m_28;
        m_player.InitAllSlavesNow(this, m_model->m_lists, 0, 0);
        m_18->m_pSlaveOwner = 0;
    }
    switch (((GameSettings_Process_Game*)m_18->m_pGameSettings)->GetCodeVariable(0x7E9, 0, 0, 0, 0))
    {
    case 0:
        m_18->m_pSlaveOwner = (Player_Base*)m_28;
        m_player.InitAllSlavesNow(this, &m_model->m_e0[0], 10, 0);
        m_18->m_pSlaveOwner = 0;
        m_a30 = 1;
        break;
    case 1:
        m_18->m_pSlaveOwner = (Player_Base*)m_28;
        m_player.InitAllSlavesNow(this, &m_model->m_e0[1], 10, 0);
        m_18->m_pSlaveOwner = 0;
        break;
    case 2:
        m_18->m_pSlaveOwner = (Player_Base*)m_28;
        m_player.InitAllSlavesNow(this, &m_model->m_e0[2], 10, 0);
        m_18->m_pSlaveOwner = 0;
        break;
    case 3:
        m_18->m_pSlaveOwner = (Player_Base*)m_28;
        m_player.InitAllSlavesNow(this, &m_model->m_e0[3], 10, 0);
        m_18->m_pSlaveOwner = 0;
        break;
    case 4:
        m_18->m_pSlaveOwner = (Player_Base*)m_28;
        m_player.InitAllSlavesNow(this, &m_model->m_e0[4], 10, 0);
        m_18->m_pSlaveOwner = 0;
        m_a30 = 1;
        break;
    case 6:
        m_18->m_pSlaveOwner = (Player_Base*)m_28;
        m_player.InitAllSlavesNow(this, &m_model->m_e0[6], 10, 0);
        m_18->m_pSlaveOwner = 0;
        break;
    case 7:
        m_18->m_pSlaveOwner = (Player_Base*)m_28;
        m_player.InitAllSlavesNow(this, &m_model->m_e0[7], 10, 0);
        m_18->m_pSlaveOwner = 0;
        break;
    case 8:
        m_18->m_pSlaveOwner = (Player_Base*)m_28;
        m_player.InitAllSlavesNow(this, &m_model->m_e0[8], 10, 0);
        m_18->m_pSlaveOwner = 0;
        break;
    case 5:
        m_18->m_pSlaveOwner = (Player_Base*)m_28;
        m_player.InitAllSlavesNow(this, &m_model->m_e0[5], 10, 0);
        m_18->m_pSlaveOwner = 0;
        m_a30 = 1;
        break;
    case 9:
        m_18->m_pSlaveOwner = (Player_Base*)m_28;
        m_player.InitAllSlavesNow(this, &m_model->m_e0[9], 10, 0);
        m_18->m_pSlaveOwner = 0;
        m_a30 = 1;
        break;
    case 10:
        m_18->m_pSlaveOwner = (Player_Base*)m_28;
        m_player.InitAllSlavesNow(this, &m_model->m_e0[10], 10, 0);
        m_18->m_pSlaveOwner = 0;
        m_a30 = 1;
        break;
    case 11:
        m_18->m_pSlaveOwner = (Player_Base*)m_28;
        m_player.InitAllSlavesNow(this, &m_model->m_e0[11], 10, 0);
        m_18->m_pSlaveOwner = 0;
        m_a30 = 1;
        break;
    }
    for (u32 i = 0; i < m_model->m_bc->m_slotCount; i++)
    {
        KmSlot* s = &m_5b0.m_slots[i];
        KmSlotSrc* src = &m_model->m_bc->m_slots[i];
        s->m_id = src->m_id;
        s->m_14 = 0;
        m_player.AddSlot(s);
        if (!src->m_local)
            s->m_28 = &GetXform()->m_10;
        s->m_24 = src->m_id - src->m_local;
        m_player.AddSlotA(&s->m_1c);
        s->m_34 = 0;
        s->m_30 = 0;
        s->m_32 = 0;
        s->m_3f = 0;
        s->m_38 = 0;
        s->m_2c = 0;
        Ident(s->m_50);
        s->m_44 = 0;
    }
    KmVoiceDesc* v = m_model->m_c4->m_8;
    m_voices[0] = -1;
    if (v)
    {
        m_voices[0] = Sound()->CreateSoundSource(v->m_5, 0x1F);
        u32 id = v->m_0;
        Sound()->SetSoundSource(m_voices[0], 8, &id);
        Sound()->SetSoundSource(m_voices[0], 5, &GetXform()->m_pos);
        if (!v->m_4)
        {
            u32 c = v->m_8->m_9;
            Sound()->SetSoundSource(m_voices[0], 2, v->m_8);
            Sound()->SetSoundSource(m_voices[0], 3, &v->m_8->m_4);
            Sound()->SetSoundSource(m_voices[0], 0xC, &c);
        }
        Sound()->PlaySoundSource(m_voices[0]);
    }
    m_voices[1] = -1;
    v = m_model->m_c4->m_0;
    if (v)
    {
        m_voices[1] = Sound()->CreateSoundSource(v->m_5, 0x1F);
        u32 id = v->m_0;
        Sound()->SetSoundSource(m_voices[1], 8, &id);
        Sound()->SetSoundSource(m_voices[1], 5, &GetXform()->m_pos);
        if (!v->m_4)
        {
            u32 c = v->m_8->m_9;
            Sound()->SetSoundSource(m_voices[1], 2, v->m_8);
            Sound()->SetSoundSource(m_voices[1], 3, &v->m_8->m_4);
            Sound()->SetSoundSource(m_voices[1], 0xC, &c);
        }
        Sound()->PlaySoundSource(m_voices[1]);
    }
    m_voices[2] = -1;
    v = m_model->m_b4->m_8;
    if (v)
    {
        float vol = 1.0f;
        float pitch = 1.0f;
        u32 id = v->m_0;
        m_voices[2] = Sound()->CreateSoundSource(v->m_5, 0x1F);
        Sound()->SetSoundSource(m_voices[2], 8, &id);
        Sound()->SetSoundSource(m_voices[2], 5, &GetXform()->m_pos);
        Sound()->SetSoundSource(m_voices[2], 0, &vol);
        Sound()->SetSoundSource(m_voices[2], 1, &pitch);
        if (!m_model->m_b4->m_8->m_4)
        {
            u32 c = v->m_8->m_9;
            Sound()->SetSoundSource(m_voices[2], 2, v->m_8);
            Sound()->SetSoundSource(m_voices[2], 3, &v->m_8->m_4);
            Sound()->SetSoundSource(m_voices[2], 0xC, &c);
        }
        Sound()->PlaySoundSource(m_voices[2]);
        float off = 0.0f;
        Sound()->SetSoundSource(m_voices[2], 0, &off);
    }
    m_voices[3] = -1;
    Ident(m_4a0);
    Ident(m_4b0);
    m_924 = 0;
    for (int i = 0; i < 3; i++)
    {
        m_90c[i] = 0;
        m_918a[i] = 0;
    }
    m_8f8 = 0;
    m_5b0.m_8e0 = 1000;
    m_5b0.m_8e4 = 0;
    m_4c0.SetIdentity();
    m_1ed = 1;
    InitInverseBodyInertiaTensor();
    Ident(m_490);
    Ident(m_500);
    m_flags |= 0x4400;
    m_137 |= 4;
    m_5b0.Reset();
    m_510 = m_520 = Vector_Base::m_zero;
    KmModel* mdl = m_model;
    KmSkel* bc0 = mdl->m_bc;
    if (bc0->m_18)
    {
        m_binds[0].m_0 = bc0->m_4->m_10;
        m_binds[0].m_4 = mdl->m_bc->m_18;
        m_player.AddDifferenceAnimModifier(&m_binds[0]);
    }
    if (m_model->m_bc->m_8)
    {
        m_binds[1].m_0 = m_model->m_bc->m_4->m_10;
        m_binds[1].m_4 = m_model->m_bc->m_8;
        m_player.AddDifferenceAnimModifier(&m_binds[1]);
    }
    if (m_model->m_bc->m_c)
    {
        m_binds[2].m_0 = m_model->m_bc->m_4->m_10;
        m_binds[2].m_4 = m_model->m_bc->m_c;
        m_player.AddDifferenceAnimModifier(&m_binds[2]);
    }
    if (m_model->m_bc->m_10)
    {
        m_binds[3].m_0 = m_model->m_bc->m_4->m_10;
        m_binds[3].m_4 = m_model->m_bc->m_10;
        m_player.AddDifferenceAnimModifier(&m_binds[3]);
    }
    m_18->AddToDOM((Thing_Base*)this);
    Singleton<sbi::DistributedInterval>::pSingleton->CreateObjectRandom(&m_124, 2, 300);
    Singleton<sbi::DistributedInterval>::pSingleton->CreateObjectRandom(&m_9c8, 2, 60);
    m_1000 = 0;
    Singleton<sbi::DistributedInterval>::pSingleton->CreateObjectRandom(&m_10c0, 2, 500);
    if (!id)
        Singleton<sbi::DistributedInterval>::pSingleton->Register(&id, 1, 8);
    m_a8c = Singleton<sbi::DistributedInterval>::pSingleton->Get(id);
    m_d90 = 0;
    m_944 = 1.0f;
    KmShapeList* l = m_model->m_lists;
    for (u32 j = 0; j < l->m_count; j++)
    {
        u8* e = l->m_items + j * PMR_VIEW_SIZE(0x40, 0x50);
        if (e[0] == 6 && (*(u8**)(e + PMR_VIEW_SIZE(4, 8)))[PMR_VIEW_SIZE(0x1A, 0x26)])
            m_flags |= 0x800000;
    }
    return Thing_PMR_Kart_Base::Init_Internal(sp);
}

PMR_KOFFSET(Thing_PMR_Kart, m_model, 0x138); PMR_KOFFSET(Thing_PMR_Kart, m_da4, 0xDA4); PMR_KOFFSET(Thing_PMR_Kart, m_db0, 0xDB0);
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(KmBase14, m_0) == 0x40 && __builtin_offsetof(Thing_PMR_Kart, m_da8) == __builtin_offsetof(Thing_PMR_Kart, m_da4) + 8), "KmBase14 / the kart's S42BA20_Ctx natively");
#endif
PMR_KOFFSET(Thing_PMR_Kart, m_9d4, 0x9D4); PMR_KOFFSET(Thing_PMR_Kart, m_10e9, 0x10E9);
