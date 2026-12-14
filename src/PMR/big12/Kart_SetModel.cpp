#include "pmr/types.h"
#include "pmr/KartLayout.h"
#include "pmr/Matrix.h"
#include "pmr/ThingManager_Process.h"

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
static_assert(sizeof(void*) != 8 || __builtin_offsetof(KmCurrent, m_20) == 0x40, "Kart_SetModel.cpp: KmCurrent view (WorldGameRules::m_eyes)");
#endif
class GameSettings_Process { public: u32 GetCodeVariable(u32 code, u32 index, u32 c, u32 d, u32 e); }; class GameSettings_Process_Game : public GameSettings_Process
{
public:
    KmCurrent* GetGameData();
};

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
struct Script_PMR_Kart
{
    int m_refs;
    u8 pad4[PMR_KSCRIPT(0xB4) - PMR_KSCRIPT(0x4)];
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
    Quaternion m_50;
};

class Motion
{
public:
    void InitAllSlavesNow(Thing_PMR_Kart* k, const KmShapeList* list, u8 mask, void* at);
    void Build();
    void Update(const Vector* pos, const void* rot, KmPose* pose, const float* a);
    void Release();
    void AddSlotA(__w64 unsigned int* p);
    void AddSlot(KmSlot* s);
    void AddDifferenceAnimModifier(KmBind* b);
};

class InterfaceObject { public: void SetState(u32 a, int b, int c); };
struct KmOwner { u8 pad0[PMR_VIEW_SIZE(0x58, 0x80)]; u32 m_58; };

class Thing_PMR_Kart
{
public:
    virtual void V00(); virtual void V01();
    virtual Matrix* GetMatrix();
    virtual void V03(); virtual void V04(); virtual void V05(); virtual void V06();
    virtual void V07(); virtual void V08();
#if !defined(_MSC_VER)
    virtual ~Thing_PMR_Kart();
#endif
    virtual void V09(); virtual void V10();
    virtual void V11(); virtual void V12(); virtual void V13();
    virtual void Attach(KmOwner* o);
    virtual void V15(); virtual void V16(); virtual void V17(); virtual void V18(); virtual void V19();
    virtual void V20(); virtual void V21(); virtual void V22(); virtual void V23(); virtual void V24();
    virtual void V25(); virtual void V26(); virtual void V27(); virtual void V28(); virtual void V29();
    virtual void V30(); virtual void V31(); virtual void V32(); virtual void V33(); virtual void V34();
    virtual void V35(); virtual void V36(); virtual void V37(); virtual void V38();
#if defined(_MSC_VER)
    virtual void SetShape(int s);
#else
    virtual void SetShape(float s);
#endif
    virtual void ChangeScript(Script_PMR_Kart* model);

    PMR_KVGAP16 u8 pad10[PMR_KPAD(0x10, 0x18)];
    ThingManager_Process* m_18;
    u8 pad1c[PMR_KPAD(0x1C, 0x28)];
    KmOwner* m_28;
    u8 pad2c[0x31 - 0x2C];
    u8 m_31;
    u8 m_32;
    u8 pad33[0x4A - 0x33];
    u16 m_4a;
    u8 pad4c[PMR_KPAD(0x4C, 0xA0)];
    u8 m_a0[0x10];
    u8 padb0[PMR_KPAD(0xB0, 0x137)];
    u8 m_137;
    Script_PMR_Kart* m_model;
    u8 pad13c[PMR_KPAD(0x13C, 0x140)];
    Vector m_140;
    u8 pad150[0x1ED - 0x150];
    u8 m_1ed;
    u8 pad1ee[PMR_KPAD(0x1EE, 0x248)];
    Script_PMR_Kart* m_248;
    u8 pad24c[PMR_KPAD(0x24C, 0x250)];
    Motion m_player;
    u8 pad251[PMR_KPAD(0x251, 0x27C)];
    ThingManager_Process* m_27c;
    u8 pad280[PMR_KPAD(0x280, 0x350)];
    s16 m_animState;
    u8 pad352[PMR_KPAD(0x352, 0x560)];
    KmBind m_binds[4];
    u8 pad5a0[0x5C0 - 0x5A0];
    KmSlot m_slots[8];
    u32 m_8c0;
    u8 pad8c4[PMR_KPAD(0x8C4, 0x8FC)];
    u32 m_8fc;
    u8 pad900[PMR_KPAD(0x900, 0x910)];
    __w64 unsigned int m_910[3];
    InterfaceObject* m_91c[2];
    u8 pad924[PMR_KPAD(0x924, 0x930)];
    u8 m_930;
    u8 pad931[3];
    int m_voices[4];
    u8 pad944[PMR_KPAD(0x944, 0x975)];
    u8 m_975;
    u8 m_976;
    u8 pad977[0x9E0 - 0x977];
    u32 m_9e0;
    u8 pad9e4[0x9F0 - 0x9E4];
    float m_9f0;
    u8 pad9f4[PMR_KPAD(0x9F4, 0xA00)];
    int m_a00;
    u32 m_a04;
    int m_a08;
    float m_a0c;
    u8 pada10[PMR_KPAD(0xA10, 0xA14)];
    u32 m_a14;
    u8 pada18[PMR_KPAD(0xA18, 0x10E9)];
    u8 m_10e9;

    SoundManager* Sound() { return ((SoundManager*)m_18->m_pSoundManager); }
    void Extract_Keyframes(KmPose* pose);
    void SelectMotionState(bool active, s16 state);
    void InitInverseBodyInertiaTensor();
};

// FUNCTION: PMR 0x00421760 // PSP: Thing_PMR_Kart::ChangeScript(Script_PMR_Kart*)
void Thing_PMR_Kart::ChangeScript(Script_PMR_Kart* model)
{
    if (m_model == model)
        return;
    bool alt = model == m_248 && m_model;
    if (model == *((GameSettings_Process_Game*)m_18->m_pGameSettings)->GetGameData()->m_20)
    {
        KmOwner* o = m_28;
        for (int i = 0; i < 2; i++)
        {
            if (m_91c[i] && o)
                m_91c[i]->SetState(o->m_58, 1, 0);
            m_91c[i] = 0;
            m_910[i] = 0;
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
    m_8c0 = 0;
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
    Vector pos;
    pos.Transform(m_140, *GetMatrix());
    m_27c = m_18;
    m_player.Update(&pos, m_a0, &pose, 0);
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
        KmSlot* s = &m_slots[i];
        s->m_14 = 0;
        s->m_id = src->m_id;
        m_player.AddSlot(s);
        if (!src->m_local)
            s->m_28 = (Vector*)GetMatrix()->m[1];
        s->m_24 = src->m_id - src->m_local;
        m_player.AddSlotA(&s->m_1c);
        s->m_34 = 0;
        s->m_30 = 0;
        s->m_32 = 0;
        s->m_3f = 0;
        s->m_38 = 0;
        s->m_2c = 0;
        s->m_50.Identity();
        s->m_44 = 0;
    }
    KmSkel* bc0 = m_model->m_bc;
    if (bc0->m_18)
    {
        m_binds[0].m_0 = bc0->m_4->m_10;
        m_binds[0].m_4 = m_model->m_bc->m_18;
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
        Sound()->SetSoundSource(m_voices[0], 5, (Vector*)GetMatrix()->m[3]);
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
        Sound()->SetSoundSource(m_voices[1], 5, (Vector*)GetMatrix()->m[3]);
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
        Sound()->SetSoundSource(m_voices[2], 5, (Vector*)GetMatrix()->m[3]);
        Sound()->SetSoundSource(m_voices[2], 0, &on);
        if (!m_model->m_b4->m_8->m_4)
        {
            u32 c = v->m_8->m_9;
            Sound()->SetSoundSource(m_voices[2], 2, v->m_8);
            Sound()->SetSoundSource(m_voices[2], 3, &v->m_8->m_4);
            Sound()->SetSoundSource(m_voices[2], 0xC, &c);
        }
        Sound()->PlaySoundSource(m_voices[2]);
        u32 off = 0;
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

PMR_KOFFSET(Thing_PMR_Kart, m_137, 0x137); PMR_KOFFSET(Thing_PMR_Kart, m_91c, 0x91C); PMR_KOFFSET(Thing_PMR_Kart, m_10e9, 0x10E9);
