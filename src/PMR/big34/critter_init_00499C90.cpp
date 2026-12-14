#include "pmr/types.h"
#include "pmr/CritterLayout.h"
#include <math.h>
#include "pmr/Singleton.h"
#include "pmr/ThingManager_Process.h"

class __declspec(align(16)) Vector
{
public:
    float x, y, z, w;
    Vector& operator=(const Vector& o);
    Vector& SetIdentity();
    Vector& Set(float x_, float y_, float z_, float w_);
};
class __declspec(align(16)) VecW9C90 : public Vector
{
public:
    VecW9C90& operator=(const Vector& o) { Vector::operator=(o); return *this; }
};
inline float Max9C90(float a, float b) { return a > b ? a : b; }
struct Rot9C90 { float m[4]; void SetFromQuat(const Vector& q); };
#if defined(_MSC_VER)
struct Matrix
#else
struct alignas(16) Matrix
#endif
{
    float m[12];
    VecW9C90 m_pos;
    void FromQuaternion_(const Vector* q, float s);
    void FromQuaternion_(const Vector* q) { FromQuaternion_(q, 1.0f); }
};
struct Interp9C90
{
    u32 m_start;
    u32 m_end;
    u8 pad8[8];
    Rot9C90 m_from;
    Vector m_to;
    Vector m_rate;
    void Start(const Vector& from, u32 start, const Vector& to, u32 end);
    __forceinline void Reset(const Vector& v)
    {
        m_start = 0;
        m_end = 1;
        {
            Vector q;
            q.x = 0.0f;
            q.y = 0.0f;
            q.z = 0.0f;
            q.w = 1.0f;
            m_from.SetFromQuat(q);
        }
        {
            Vector r;
            r.Set(0.0f, 0.0f, 0.0f, 0.0f);
            m_rate = r;
        }
        Start(v, 0, v, 1);
    }
};
struct Bezier9C90
{
    u32 m_t0;
    u32 m_t1;
    u8 pad8[8];
    Vector m_p0;
    Vector m_c0;
    Vector m_c1;
    Vector m_c2;
    u8 pad50[0x80 - 0x50];
    void Set(const Vector* p0, const Vector* v0, u32 t0, const Vector* p1, const Vector* v1, u32 t1);
    __forceinline void Reset()
    {
        m_t0 = 0;
        m_t1 = 1;
        m_c0.SetIdentity();
        m_c1.SetIdentity();
        m_c2.SetIdentity();
    }
};
extern "C" u32 TimeGetTime();
struct Timed9C90
{
    u32 m_time;
    u8 pad4[0xC];
    Vector m_pos;
    Vector m_vel;
    __forceinline void Reset()
    {
        m_time = TimeGetTime();
        m_pos.SetIdentity();
        m_vel.SetIdentity();
    }
    __forceinline void Set(u32 t, const Vector& p, const Vector& v)
    {
        m_time = t;
        m_vel = v;
        m_pos = p;
    }
};
struct Timed2_9C90 : Timed9C90
{
    Vector m_acc;
    __forceinline void Set(u32 t, const Vector& p, const Vector& v)
    {
        m_time = t;
        m_vel = v;
        m_acc.SetIdentity();
        m_pos = p;
    }
};
struct Pair9C90
{
    Vector m_a; Vector m_b; u32 m_20, m_24, m_28; u8 pad2C[4];
    __forceinline void Reset()
    {
        m_a.SetIdentity();
        m_b.SetIdentity();
        m_20 = 0;
        m_24 = 0;
        m_28 = 0;
    }
};
extern "C" float RandomAdd(float lo, float hi);
extern "C" int RandomAdd_s32(int base, int range);
class Vector_Base { public: static Vector m_zero; };

class Thing_Critter;
struct Type9C90 { u8 pad0[PMR_VIEW_SIZE(0x10, 0x20)]; u32 m_hash; };
struct Motion
{
    void Release();
    void InitAllSlavesNow(Thing_Critter* owner, void* id, u8 a, __w64 int b);
};
struct ThingLights_Process { void AddThing(Thing_Critter* o, int a); };
namespace sbi { class DistributedInterval { public: void CreateObjectRandom(void* who, int a, int ms); }; }
struct B8_9C90 { u8 pad0[PMR_VIEW_SIZE(0x18, 0x1C)]; u8 m_18; };    // DynamicObjectManager_Process (m_pDynamicObjectManager)
struct Owner9C90 { u8 pad0[PMR_VIEW_SIZE(0x4C, 0x74)]; u32 m_4c; };
struct Rec24_9C90 { u8 m_0; u8 pad1[3]; float m_4, m_8, m_c, m_10; u8 pad14[0x24 - 0x14]; };
struct Var18_9C90 { u8 m_0; u8 pad1[PMR_VIEW_SIZE(3, 0x7)]; __w64 unsigned int m_4; float m_8, m_c; u8 pad10[8]; };   // Script_CritterVariable (m_4 its source)
struct Rec30_9C90 { u32 m_0; u8 pad4[4]; u32 m_8; u8 padC[PMR_VIEW_SIZE(0x30 - 0xC, 0x50 - 0xC)]; };
struct Ext9C90 { u8 pad0[0x10]; float m_10, m_14, m_18; };
struct Size9C90 { float m_0; Ext9C90* m_4; };
struct Mode3_9C90 { u8 m_0, m_1; u8 pad2[6]; float m_8, m_c, m_10, m_14; u32 m_18; };
struct AnimId9C90 { u8 raw[PMR_VIEW_SIZE(0xC, 0x18)]; };   // Script_Slave_ARRAY
struct Def9C90
{
    u8 m_0;
    u8 m_1;
    u8 pad2[PMR_VIEW_SIZE(2, 0x6)];
    __w64 unsigned int m_4;
    u8 pad8[PMR_VIEW_SIZE(4, 8)];
    int m_c;
    u8 pad10[4];
    u32 m_varCount;
    Var18_9C90* m_vars;
    u8 pad1C[PMR_VIEW_SIZE(0x30 - 0x1C, 0x20)];
    int m_30, m_34;
    int m_38, m_3c;
    u32 m_40;
    u8 pad44[PMR_VIEW_SIZE(4, 0xC)];
    float m_48, m_4c, m_50, m_54, m_58, m_5c, m_60, m_64;
    u32 m_68;
    u8 pad6C[PMR_VIEW_SIZE(4, 0xC)];
    u32 m_hashCount;
    u32* m_hashes;
    u8 m_78, m_79, m_7a, m_7b;
    Mode3_9C90* m_7c;
    u32 m_80;
    u8 pad84[4];
    float m_88;
    u32 m_pairCount;
    Rec30_9C90* m_pairs;
    Size9C90* m_94;
    u8 pad98[PMR_VIEW_SIZE(0xA4 - 0x98, 0x10)];
    u8 m_slotCount;
    u8 padA5[PMR_VIEW_SIZE(3, 0x7)];
    Rec24_9C90* m_slots;
    u8 padAC[PMR_VIEW_SIZE(0xB4 - 0xAC, 0x10)];
    u32 m_animCount;
    AnimId9C90* m_anims;
    u8 padBC[PMR_VIEW_SIZE(0xC4 - 0xBC, 0x10)];
    u32 m_extraCount;
    AnimId9C90* m_extra;
    u8 padCC[PMR_VIEW_SIZE(0xFC - 0xCC, 0x58)];
    int m_spawned;
};
struct Msg9C90
{
    u8 pad0[PMR_VIEW_SIZE(0x10, 0x20)];
    Vector m_pos;
    Vector m_rot;
    Vector m_vel;
    Def9C90* m_def;
    __w64 unsigned int m_44;
    u8 m_48;
};
#if defined(_MSC_VER)
typedef Vector Slot9C90_V;
#else
struct Slot9C90_V { float x, y, z, w; };
#endif
struct __declspec(align(16)) Slot9C90
{
    u8 pad0[PMR_CPAD(0x2C0, 0x2C4)];
    u8 m_on;
    u8 pad5[7];
    float m_c;
    Slot9C90_V m_v;
    u8 pad20[4];
    u32 m_24, m_28;
    u8 pad2C[PMR_CPAD(0x2EC, 0x310)];
};
struct IdPair9C90 { u32 m_a, m_b; };

struct Ring9C90
{
    void* m_data;
    int m_capacity;
    void* m_head;
    void* m_tail;
    __forceinline void Clear() { m_head = m_tail = m_data; }
};
class Thing_Critter
{
public:
    virtual void V0(); virtual void V1();
    virtual Matrix* GetXform();
    virtual VecW9C90* GetVelocity();
    virtual void V4(); virtual void V5(); virtual void V6(); virtual void V7(); virtual void V8();
#if !defined(_MSC_VER)
    virtual ~Thing_Critter();
#endif
    virtual void V9(); virtual void V10(); virtual void V11(); virtual void V12(); virtual void V13();
    virtual void SetE(__w64 unsigned int a);
    virtual void V15(); virtual void V16(); virtual void V17(); virtual void V18();
    virtual void V19(); virtual void V20(); virtual void V21(); virtual void V22(); virtual void V23();
    virtual void V24(); virtual void V25(); virtual void V26(); virtual void V27(); virtual void V28();
    virtual void V29(); virtual void V30();
    virtual void SetHealth(int h, int a);
    virtual void V32(); virtual void V33(); virtual void V34(); virtual void V35();
    virtual void V36(); virtual void V37(); virtual void V38();
    virtual void SetRadius(float r);
    virtual void V40(); virtual void V41(); virtual void V42(); virtual void V43(); virtual void V44();
    virtual void V45(); virtual void V46(); virtual void V47(); virtual void V48(); virtual void V49();
    virtual void V50(); virtual void V51(); virtual void V52(); virtual void V53(); virtual void V54();
    virtual void V55(); virtual void V56(); virtual void V57(); virtual void V58(); virtual void V59();
    virtual void V60(); virtual void V61(); virtual void V62(); virtual void V63(); virtual void V64();
    virtual void V65();
    virtual void Reset();
    PMR_CVGAP16 Type9C90* m_type;
    u8 pad14[PMR_CPAD(0x14, 0x18)];
    ThingManager_Process* m_world;
    Thing_Critter* m_next;
    u8 pad20[PMR_CPAD(0x20, 0x28)];
    Owner9C90* m_28;
    u8 pad2C[0x30 - 0x2C];
    union { u32 m_flags; u8 m_flagB[4]; };
    u32 m_34;
    u8 pad38[0x4A - 0x38];
    u16 m_4a;
    u8 pad4C[PMR_CPAD(0x4C, 0xA0)];
    Vector m_rot;
    u8 padB0[PMR_CPAD(0xB0, 0x124)];
    u32 m_124;
    u8 pad128[PMR_CPAD(0x128, 0x140)];
    Vector m_140;
    Vector m_150;
    u8 pad160[0x170 - 0x160];
    u8 m_170;
    u8 pad171[PMR_CPAD(0x171, 0x174)];
    __w64 unsigned int m_174, m_178, m_17c;
    u8 pad180[PMR_CPAD(0x180, 0x1B0)];
    Motion m_anim;
    u8 pad1B1[PMR_CPAD(0x1B1, 0x1DC)];
    ThingManager_Process* m_1dc;
    u8 pad1E0[PMR_CPAD(0x1E0, 0x2B0)];
    Vector m_2b0;
    Slot9C90 m_slots[2];
    u8 pad360[PMR_CPAD(0x360, 0x3D0)];   // (the path's node pointers)
    u16 m_3d0; s16 m_3d2;
    u8 pad3D4[4];
    int m_3d8, m_3dc;
    __w64 unsigned int m_3e0;
    u8 pad3E4[PMR_CPAD(0x3E4, 0x404)];
    u8 m_slotCount;
    u8 pad405[0x410 - 0x405];
    __w64 unsigned int m_410;
    u8 pad414[0x420 - 0x414];
    IdPair9C90 m_ids[16];
    float m_vars[10];
    Def9C90* m_def;
    u32 m_4cc;
    union { u32 m_4d0; u8 m_4d0b[4]; };
    u32 m_4d4;
    u32 m_4d8, m_4dc, m_4e0;
    int m_4e4;
    u32 m_4e8, m_4ec, m_4f0;
    float m_4f4, m_4f8, m_4fc, m_500;
    u32 m_504, m_508, m_50c, m_510;
    u8 pad514[PMR_CPAD(0x514, 0x518)];
    void* m_518;
    u32 m_51c;
    u8 m_520;
    u8 pad521[3];
    u32 m_524;
    u8 pad528[8];
    union { u32 m_530; u8 m_530b; };
    float m_534;
    u32 m_538;
    float m_53c;
    u32 m_540;
    float m_544;
    u8 pad548[4];
    u32 m_54c;
    u32 m_550;
    float m_554;
    u8 pad558[PMR_CPAD(0x558, 0x560)];
    Vector m_560;
    Vector m_570;
    u32 m_580;
    u8 m_584[8];
    float m_58c;
    u16 m_590;
    u8 pad592[PMR_CPAD(0x592, 0x594)];
    void* m_594;
    u8 pad598[8];
    void* m_5a0;
    int m_5a4;
    u32 m_5a8;
    u8 m_5ac;
    u8 pad5AD[PMR_CPAD(0x5AD, 0x5C0)];
    Timed9C90 m_5c0;
    Timed2_9C90 m_5f0;
    Pair9C90 m_630;
    Bezier9C90 m_660;
    Interp9C90 m_6e0;
    u32 m_720;
    u32 m_724;
    u8 m_728;
    u8 pad729[0x748 - 0x729];
    Ring9C90 m_events;
    u8 pad758[0x800 - 0x758];
    u8 m_800;
    u8 pad801[3];
    u32 m_804;
    u8 m_808;
    bool Test4D0(int bit) { return ((m_4d0 >> bit) & 1) != 0; }
    bool TestFlag(int bit) { return ((m_flags >> bit) & 1) != 0; }
    void InitAllSlavesNow(void* id, u8 a);
    float CritterVariable_GetCodeVariable(__w64 unsigned int a);
    float CritterVariable_GetOperatorControlledValue(__w64 unsigned int a);
    float CritterVariable_GetTacVariable(__w64 unsigned int a);
    void FindValidState();
    virtual char Init_Internal(void* data);
};

// FUNCTION: PMR 0x00499C90 // PSP: Thing_Critter::Init_Internal(void*)
char Thing_Critter::Init_Internal(void* data)
{
    Msg9C90* msg = (Msg9C90*)data;
    u8 ok = 1;
    Def9C90* def = msg->m_def;
    u16 i;
    if (!m_world->m_pDynamicObjectManager || !((B8_9C90*)m_world->m_pDynamicObjectManager)->m_18)
        return 0;
    m_def = def;
    m_808 = def->m_1;
    m_410 = 0;
    m_5a0 = 0;
    m_5a4 = -1;
    Reset();
    int lim = m_def->m_c;
    if (lim >= 0) {
        if (m_def->m_spawned >= lim) {
            m_def = 0;
            return 0;
        }
    } else if (m_def->m_spawned >= -lim) {
        Thing_Critter* last = 0;
        for (Thing_Critter* c = (Thing_Critter*)m_world->m_activeList.m_pLast; c; c = c->m_next) {
            if (c != this && c->m_type->m_hash == 0x129A71C4 && c->m_def == msg->m_def) {
                if (c->Test4D0(14))
                    break;
                last = c;
            }
        }
        if (last)
            last->m_4d0b[1] |= 0x40;
    }
    def->m_spawned++;
    m_170 = 0;
    m_174 = 0;
    m_178 = 0;
    m_17c = 0;
    m_2b0 = Vector_Base::m_zero;
    m_410 = 0;
    m_3e0 = 0;
    m_anim.Release();
    m_1dc = m_world;
    m_slotCount = m_def->m_slotCount;
    m_3d8 = -1;
    m_3dc = -1;
    m_3d0 = 0;
    m_3d2 = -1;
    for (i = 0; i < m_slotCount; i++) {
        u8 on = m_def->m_slots[i].m_0;
        m_slots[i].m_on = on;
        if (on) {
            m_slots[i].m_c = RandomAdd(m_def->m_slots[i].m_c, m_def->m_slots[i].m_10);
            float f = RandomAdd(m_def->m_slots[i].m_4, m_def->m_slots[i].m_8);
            m_slots[i].m_v.y = 0;
            m_slots[i].m_v.z = 0;
            m_slots[i].m_v.x = f;
            m_slots[i].m_v.w = 0;
            m_slots[i].m_24 = 0;
            m_slots[i].m_28 = 0;
        }
    }
    m_550 = 0;
    m_4d8 = 0;
    m_4dc = 0;
    m_4e0 = 0;
    m_4e8 = 0;
    if (!m_def->m_30 && !m_def->m_34)
        m_4e4 = 0;
    else
        m_4e4 = RandomAdd_s32(m_def->m_30, m_def->m_34);
    m_590 = 0;
    m_594 = 0;
    m_518 = 0;
    m_4cc = m_def->m_40;
    m_4d0 = 0x300;
    m_50c = 0;
    m_504 = 0;
    m_510 = 0;
    m_508 = 0;
    m_4d4 = m_def->m_79;
    m_4f4 = RandomAdd(m_def->m_48, m_def->m_4c);
    m_4f8 = RandomAdd(m_def->m_50, m_def->m_54);
    m_4fc = RandomAdd(m_def->m_58, m_def->m_5c);
    m_500 = RandomAdd(m_def->m_60, m_def->m_64);
    m_51c = 0;
    m_540 = m_def->m_80;
    m_554 = m_544 = m_def->m_88;
    for (u16 k = 0; k < 8; k++)
        m_584[k] = 0;
    m_560.x = m_560.y = m_560.z = 1.0f;
    m_570 = m_560;
    m_580 = 0;
    if (m_def->m_hashCount > 0) {
        m_54c = 0;
        for (u32 k = 0; k < m_def->m_hashCount; k++)
            m_54c |= m_world->GetThingTypeData(m_def->m_hashes[k])->m_domMask;
    }
    m_520 = m_def->m_78;
    m_524 = m_def->m_68;
    switch (m_520) {
    case 3: {
        Mode3_9C90* r = m_def->m_7c;
        m_530b = r->m_1;
        m_534 = RandomAdd(r->m_8, r->m_c);
        m_53c = RandomAdd(r->m_10, r->m_14);
        m_538 = r->m_18;
        break;
    }
    case 5:
        m_530 = 0;
        *(u32*)&m_534 = 0;
        break;
    case 6:
        m_530 = 0;
        *(u32*)&m_534 = 0;
        m_538 = 0;
        break;
    }
    SetE(msg->m_44);
    for (i = 0; i < m_def->m_varCount; i++) {
        m_vars[i] = RandomAdd(m_def->m_vars[i].m_8, m_def->m_vars[i].m_c);
        switch (m_def->m_vars[i].m_0) {
        case 1:
        case 2:
            m_4d0b[1] |= 4;
            break;
        case 3:
            m_4d0b[1] |= 4;
            m_vars[i] = 0;
            if (m_world->m_pPlayers && m_28)
                m_vars[i] = (float)m_28->m_4c;
            break;
        case 4:
            if (m_world && m_world->m_pGameSettings) {
                m_4d0b[1] |= 4;
                __w64 unsigned int id = m_def->m_vars[i].m_4;
                m_vars[i] = CritterVariable_GetCodeVariable(id);
            }
            break;
        case 5:
            m_4d0b[1] |= 4;
            m_vars[i] = CritterVariable_GetOperatorControlledValue(m_def->m_vars[i].m_4);
            break;
        case 6:
            m_4d0b[1] |= 4;
            {
                __w64 unsigned int id = m_def->m_vars[i].m_4;
                m_vars[i] = CritterVariable_GetTacVariable(id);
            }
            break;
        case 8:
            m_4d0b[1] |= 4;
            m_vars[i] = 0;
            break;
        }
    }
    for (u16 j = 0; j < m_def->m_pairCount; j++) {
        m_ids[j].m_a = m_def->m_pairs[j].m_8;
        m_ids[j].m_b = m_def->m_pairs[j].m_0;
    }
    m_4ec = 0;
    m_4f0 = 0;
    m_140 = msg->m_pos;
    m_150 = msg->m_rot;
    GetXform()->m_pos = msg->m_pos;
    *GetVelocity() = msg->m_vel;
    m_rot = msg->m_rot;
    m_4a = 2;
    m_58c = Max9C90(m_544 * 3.0f, m_def->m_94->m_0);
    if (m_def->m_7a) {
        float a = Max9C90(fabsf(m_def->m_94->m_4->m_10),
                          fabsf(m_def->m_94->m_4->m_14));
        m_58c = Max9C90(a, fabsf(m_def->m_94->m_4->m_18)) + m_def->m_94->m_0;
    }
    SetRadius(m_58c);
    SetHealth(RandomAdd_s32(m_def->m_38, m_def->m_3c), 0);
    GetXform()->FromQuaternion_(&m_rot);
    m_world->AddToDOM((Thing_Base*)this);
    m_5ac = 0;
    m_800 = 0;
    m_804 = 0;
    m_events.Clear();
    Vector tmp;
    tmp.SetIdentity();
    u32 now = TimeGetTime();
    m_5c0.Reset();
    m_5c0.Set(now, GetXform()->m_pos, tmp);
    m_5f0.Reset();
    m_5f0.Set(now, GetXform()->m_pos, tmp);
    m_630.Reset();
    m_660.Reset();
    m_660.Set(&GetXform()->m_pos, &tmp, now, &GetXform()->m_pos, &tmp, now + 1);
    m_6e0.Reset(m_rot);
    m_728 = 1;
    m_724 = 0;
    if (def->m_7b && msg->m_48)
        m_flagB[3] |= 8;
    else
        m_flagB[3] &= ~8;
    if (!TestFlag(27)) {
        FindValidState();
        ok = m_3e0 != 0;
    }
    if (m_def->m_4) {
        if (m_world->m_pMotions) {
            for (u32 k = 0; k < m_def->m_animCount; k++)
                m_anim.InitAllSlavesNow(this, &m_def->m_anims[k], k, 0);
        }
        if (m_def->m_extraCount && m_34 < m_def->m_extraCount)
            m_anim.InitAllSlavesNow(this, &m_def->m_extra[m_34], m_def->m_animCount + 1, 0);
    } else {
        for (u32 k = 0; k < m_def->m_animCount; k++)
            InitAllSlavesNow(&m_def->m_anims[k], k);
        if (m_def->m_extraCount && m_34 < m_def->m_extraCount)
            InitAllSlavesNow(&m_def->m_extra[m_34], m_def->m_animCount + 1);
    }
    if (m_world->m_pThingLights)
        m_world->m_pThingLights->AddThing(this, 10);
    if (!ok)
        m_def = 0;
    else {
        Singleton<sbi::DistributedInterval>::pSingleton->CreateObjectRandom(&m_124, 2, 300);
        Singleton<sbi::DistributedInterval>::pSingleton->CreateObjectRandom(&m_5a8, 2, 1000);
        m_720 = 0;
    }
    return ok;
}

PMR_COFFSET(Thing_Critter, m_140, 0x140); PMR_COFFSET(Thing_Critter, m_510, 0x510); PMR_COFFSET(Thing_Critter, m_808, 0x808);

#if !defined(_MSC_VER)
#include <stddef.h>
#include "pmr/PackRecords_Thing.h"
static_assert(sizeof(void*) != 8 || (sizeof(Rec30_9C90) == sizeof(Script_CritterNode) && offsetof(Rec30_9C90, m_8) == offsetof(Script_CritterNode, m_8)),
              "Rec30_9C90 (Script_CritterNode, the stride of Script_Critter::m_90)");
#endif
