#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/VSlots.h"
#include "pmr/Vector.h"
#include <string.h>
#include <math.h>
#include "pmr/Singleton.h"
#include "pmr/ThingList.h"

struct CBaseA46B250 { void* pad[0x74 / 4]; };
struct CBaseB46B250 { __w64 unsigned int m_0; };
struct CObj46B250 : public CBaseA46B250, public CBaseB46B250 {};
#if !defined(_MSC_VER)
static_assert(__builtin_offsetof(CObj46B250, m_0) == PMR_VIEW_SIZE(0x74, 0xE8), "EngineProcesses' network slot (Thing_Base.cpp)");
#endif

class C46B250
{
public:
    u8 pad4[PMR_PLAYER_ENGINE - sizeof(void*)];
    CObj46B250* m_18;
    virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void V3();
    virtual void V4(); virtual void V5(); virtual void V6(); virtual void V7();
    virtual void V8(); virtual void V9(); virtual void V10(); virtual void V11();
    virtual void V12();
    void Func_45BFD0(__w64 unsigned int v);
    void Refresh();
};

// FUNCTION: PMR 0x0046B250
void C46B250::Refresh()
{
    V12();
    CBaseB46B250* b = m_18;
    Func_45BFD0(b->m_0);
}

struct CBaseA46B210 { u8 pad[PMR_VIEW_SIZE(0x1C, 0x38)]; };   // (ProcessManager)
struct CBaseB46B210 { __w64 unsigned int m_0; };
struct CObj46B210 : public CBaseA46B210, public CBaseB46B210 {};

class C46B210
{
public:
    __w64 unsigned int m_0;
    __w64 unsigned int m_4;
    __w64 unsigned int m_8;
    __w64 unsigned int m_C;
    __w64 unsigned int m_10;
    __w64 unsigned int m_14;
    CObj46B210* m_18;
    __w64 unsigned int m_1C;
    __w64 unsigned int m_20;
    u8 pad24[PMR_PLAYER_REMOTE - PMR_PLAYER_NAME];
    u8 m_60;
    bool Init(CObj46B210* src, __w64 unsigned int arg);
};

// FUNCTION: PMR 0x0046B210
bool C46B210::Init(CObj46B210* src, __w64 unsigned int arg)
{
    m_4 = 0;
    m_18 = src;
    CBaseB46B210* b = src;
    m_10 = b->m_0;
    m_8 = arg;
    m_1C = 0;
    m_20 = 0;
    m_60 = 0;
    return m_10 != 0 ? true : false;
}

struct Hit46AE80
{
    u8 pad0[PMR_VIEW_SIZE(0x25, 0x31)];
    u8 m_25;
};

class C43A480 { public: void Func_43A480(Hit46AE80* hit); };

class C46AE80
{
public:
    u8 pad0[PMR_PLAYER_THING];
    C43A480* m_44;
    u32 m_48;
    bool IsPending() { return ((m_48 >> 10) & 1) != 0; }
    void Resolve(Hit46AE80* hit);
};

// FUNCTION: PMR 0x0046AE80
void C46AE80::Resolve(Hit46AE80* hit)
{
    C43A480* handler = m_44;
    if (handler)
    {
        hit->m_25 = 0;
        handler->Func_43A480(hit);
        return;
    }
    hit->m_25 = 2;
    if (IsPending())
    {
        hit->m_25 = 1;
        m_48 &= ~0x400;
    }
}

class CMatrix44;
class CVec3
{
public:
    float x, y, z;
    void SetInvTransformed(const CVec3& v, const CMatrix44& m);
};
struct __declspec(align(16)) CVec4A46AFF0 : public CVec3
{
    float w;
    CVec4A46AFF0& operator=(const CVec4A46AFF0& o);
    void InvTransform(const CVec3& v, const CMatrix44& m) { SetInvTransformed(v, m); }
    void SetTransformed(const CVec4A46AFF0* v, const CMatrix44* m);
    void Transform(const CVec4A46AFF0& v, const CMatrix44& m) { SetTransformed(&v, &m); }
    void Set(const CVec4A46AFF0& v) { *this = v; }
};
class CMatrix44
{
public:
    float m[3][4];
    CVec4A46AFF0 m_pos;
};

struct ILink46AFA0;
struct PMR_VIEW_ALIGN16 Hit46B0B0 { u8 pad0[PMR_SIZEOF_CollisionInfo]; };
struct Collisions_Process
{
    bool RayHitsTerrain(const CVec4A46AFF0* from, const CVec4A46AFF0* to, float* t, Hit46B0B0* hit);
};
struct World46AFF0 { u8 pad0[PMR_THINGMANAGER_COLLISIONS]; Collisions_Process* m_coll; u8 padC4[PMR_VIEW_SIZE(0x110 - 0xC4, 0x188 - 0xF0)]; ThingList m_110; Collisions_Process* Coll() { return m_coll; } };

struct ILink46AFA0
{
    virtual void V0(); virtual void V1();
    virtual CMatrix44* GetXform();
    virtual void V3();
    virtual void V4(); virtual void V5(); virtual void V6(); virtual void V7();
    virtual void V8(); PMR_THING_DTOR_SLOTS virtual void V9(); virtual void V10(); virtual void V11();
    virtual void V12(); virtual void V13();
    virtual void SetOwner(void* owner);
    virtual void V15(); virtual void V16(); virtual void V17(); virtual void V18(); virtual void V19();
    virtual void V20(); virtual void V21(); virtual void V22(); virtual void V23(); virtual void V24();
    virtual void V25(); virtual void V26(); virtual void V27(); virtual void V28(); virtual void V29();
    virtual void V30(); virtual void V31(); virtual void V32(); virtual void V33(); virtual void V34();
    virtual void V35(); virtual void V36(); virtual void V37(); virtual void V38(); virtual void V39();
    virtual void V40(); virtual void V41(); virtual void V42(); virtual void V43(); virtual void V44();
    virtual void V45(); virtual void V46(); virtual void V47(); virtual void V48(); virtual void V49();
    virtual void V50(); virtual void V51(); virtual void V52(); virtual void V53(); virtual void V54();
    virtual void V55(); virtual void V56(); virtual void V57(); virtual void V58();
    virtual bool CanLink(ILink46AFA0* l);
    virtual void OnLinked(ILink46AFA0* l);
    virtual void OnUnlinked(ILink46AFA0* l);
    CVec4A46AFF0* Pos() { return &GetXform()->m_pos; }
    struct PosRef { CVec4A46AFF0* p; };
    PosRef PosP() { PosRef r; r.p = &GetXform()->m_pos; return r; }
    u8 pad4[PMR_VIEW_SIZE(0x18 - 4, 0x30 - 8)];
    World46AFF0* m_world;
    u8 pad1C[PMR_VIEW_SIZE(0x30 - 0x1C, 0x5C - 0x38)];
    u32 m_flags;
    u8 pad34[PMR_VIEW_SIZE(0x50 - 0x34, 0x80 - 0x60)];
    ThingList m_50;
};

#include "pmr/InterfaceManager_Process.h"
struct Owner46B0B0 { u8 pad0[PMR_VIEW_SIZE(0x24, 0x30)]; InterfaceManager_Process* m_sound; };
class Player_Base
{
public:
#if defined(_MSC_VER)
    virtual void V0();
#else
    virtual ~Player_Base();
#endif
    virtual void V1(); virtual void V2(); virtual void V3();
    virtual void V4(); virtual void V5(); virtual void V6(); virtual void V7();
    virtual void V8(); virtual void V9(); virtual void V10(); virtual void V11();
    virtual void V12(); virtual void V13(); virtual void V14();
    virtual void OnUnlinked();
    u8 pad4[PMR_PLAYER_PROCESSES - sizeof(void*)];
    Owner46B0B0* m_10;
    u8 pad14[PMR_PLAYER_THING - PMR_PLAYER_PROCESSES - sizeof(void*)];
    ILink46AFA0* m_44;
    u32 m_48;
    u8 pad4C[PMR_VIEW_SIZE(0x58 - 0x4C, 0x80 - 0x74)];
    u32 m_sound;
    void SetLink(ILink46AFA0* link)
    {
        ILink46AFA0* old = m_44;
        m_44 = 0;
        if (old)
            old->SetOwner(0);
        m_44 = link;
    }
    void Unlink()
    {
        if (m_44)
        {
            m_48 &= ~0x800;
            SetLink(0);
            OnUnlinked();
        }
    }
    void DetachThingDeath();
    void Func_46ACC0();
    __declspec(noinline) void DetachThing();
    __declspec(noinline) void AttachThing(ILink46AFA0* link);
    bool Embark(ILink46AFA0* other);
    bool Disembark(ILink46AFA0* cur, const CVec4A46AFF0* pos);
    __forceinline void DetachInline()
    {
        ILink46AFA0* link = m_44;
        if (m_sound < 0xFFFFFFFF && m_10->m_sound)
        {
            m_10->m_sound->SetState(m_sound, 1);
            m_sound = 0xFFFFFFFF;
        }
        if (link)
            link->SetOwner(0);
        m_48 &= ~0x800;
    }
};

// FUNCTION: PMR 0x0046AF50 // PSP: Player_Base::AttachThing(Thing_Base*)
void Player_Base::AttachThing(ILink46AFA0* link)
{
    ILink46AFA0* old = m_44;
    if (old != link)
    {
        m_48 &= ~0x800;
        m_44 = 0;
        if (old)
            old->SetOwner(0);
        if (link)
            link->SetOwner(this);
        m_44 = link;
        OnUnlinked();
        if (link)
        {
            Func_46ACC0();
            m_48 |= 0x800;
        }
    }
}

// FUNCTION: PMR 0x0046AE40 // PSP: Player_Base::DetachThing()
void Player_Base::DetachThing()
{
    DetachInline();
}

// FUNCTION: PMR 0x0046AFF0 // PSP: Player_Base::Embark(Thing_Base*)
bool Player_Base::Embark(ILink46AFA0* other)
{
    ILink46AFA0* cur = m_44;
    bool r = false;
    if (other != cur && other->CanLink(cur)) {
        CVec4A46AFF0 pos;
        pos = cur->GetXform()->m_pos;
        cur->GetXform()->m_pos.InvTransform(pos, *other->GetXform());
        DetachThing();
        cur->m_world->m_110.Remove((Thing_Base*)cur);
        other->m_50.Append((Thing_Base*)cur);
        AttachThing(other);
        cur->m_flags |= 0x1000000;
        r = true;
        other->OnLinked(cur);
    }
    return r;
}

// FUNCTION: PMR 0x0046B0B0 // PSP: Player_Base::Disembark(Thing_Base*, Vector*)
bool Player_Base::Disembark(ILink46AFA0* cur, const CVec4A46AFF0* pos)
{
    ILink46AFA0* holder = m_44;
    holder->m_50.Remove((Thing_Base*)cur);
    if (pos)
    {
        cur->GetXform()->m_pos.Set(*pos);
        float t = 1.0f;
        CVec4A46AFF0 to;
        to = cur->GetXform()->m_pos;
        to.y -= 3.0f;
        Hit46B0B0 hit;
        if (holder->m_world->Coll()->RayHitsTerrain(&cur->GetXform()->m_pos, &to, &t, &hit))
            cur->GetXform()->m_pos.y -= t * 3.0f;
    }
    else
    {
        CVec4A46AFF0 p;
        p = *cur->PosP().p;
        cur->GetXform()->m_pos.Transform(p, *holder->GetXform());
    }
    holder->m_world->m_110.Append((Thing_Base*)cur);
    DetachInline();
    AttachThing(cur);
    cur->m_flags &= ~0x1000000;
    holder->OnUnlinked(cur);
    return true;
}

// FUNCTION: PMR 0x0046AFA0 // PSP: Player_Base::DetachThingDeath()
void Player_Base::DetachThingDeath()
{
    if (m_44)
    {
        m_44->SetOwner(0);
        Unlink();
        m_48 = (m_48 & ~0x800) | 0x400;
    }
}

struct Handle46B570;
struct IOwner46B570
{
#if defined(_MSC_VER)
    virtual void V0();
#else
    virtual ~IOwner46B570();
#endif
    virtual void Release(Handle46B570* h);
};
struct Handle46B570
{
    __w64 unsigned int m_0;
    IOwner46B570* m_4;
    __w64 unsigned int m_8;
    void Reset()
    {
        if (m_4)
            m_4->Release(this);
        m_4 = 0;
        m_8 = 0;
    }
};

struct IAttach46B510
{
#if defined(_MSC_VER)
    virtual void V0();
#else
    virtual ~IAttach46B510();
#endif
    virtual void Attach(Handle46B570* h, void* owner);
};
struct Stream46B570
{
#if defined(_MSC_VER)
    virtual void V0();
#else
    virtual ~Stream46B570();
#endif
    virtual void V1(); virtual void V2(); virtual void V3();
    virtual void V4(); virtual void V5(); virtual void V6(); virtual void V7();
    virtual void V8();
    virtual IAttach46B510* GetAttach();
    u32 m_4;
};
struct IDevice46B570
{
#if defined(_MSC_VER)
    virtual void V0();
#else
    virtual ~IDevice46B570();
#endif
    virtual void V1(); virtual void V2(); virtual void V3();
    virtual void Destroy(Stream46B570* s);
    virtual void V5(); virtual void V6(); virtual void V7(); virtual void V8();
    virtual void V9();
    virtual void Play(u32* id);
    virtual void Stop(u32* id);
    virtual Stream46B570* CreateStream();
};

class GameSession
{
public:
    void* m_vptr;
    u8 pad4[0xA0];
    bool m_A4;
    u8 padA5[3];
    u32 m_count;
    float m_avg;
    void SampleLatency(int v);
    void ResetUpdate();
    int GetConnectionRating();
};

#if defined(_MSC_VER)
typedef u32 C46B510_Id;
#else
typedef __w64 unsigned int C46B510_Id;
#endif
class MatchMaker
{
public:
    void* m_vptr;
    u32 m_4;
    u32 m_8;
    IDevice46B570* m_device;
    Stream46B570* m_stream;
    Handle46B570 m_14;
    GameSession m_peers[20];
    u32 m_DE0;
    void Stop();
    void PackSessions();
    void Refresh();
    void Open(C46B510_Id id, IDevice46B570* device);
};
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (offsetof(MatchMaker, m_8) == 0xC && offsetof(MatchMaker, m_device) == 0x10 && offsetof(MatchMaker, m_stream) == 0x18
              && offsetof(MatchMaker, m_14) == 0x20 && offsetof(MatchMaker, m_peers) == 0x38 && offsetof(MatchMaker, m_DE0) == 0xE98
              && sizeof(GameSession) == 0xB8 && offsetof(GameSession, m_A4) == 0xA8 && offsetof(GameSession, m_count) == 0xAC), "pmr/MatchMaker.h");
#endif

// FUNCTION: PMR 0x0046B510
void MatchMaker::Open(C46B510_Id id, IDevice46B570* device)
{
    m_8 = id;
    m_device = device;
    m_DE0 = 0;
    m_stream = device->CreateStream();
    m_stream->GetAttach()->Attach(&m_14, this);
    m_device->Play(m_stream ? &m_stream->m_4 : 0);
}

// FUNCTION: PMR 0x0046B570 // PSP: MatchMaker::Stop()
void MatchMaker::Stop()
{
    m_DE0 = 0;
    if (m_stream)
    {
        m_device->Stop(&m_stream->m_4);
        m_14.Reset();
        if (m_stream)
        {
            m_device->Destroy(m_stream);
            m_stream = 0;
        }
    }
    m_device = 0;
}

// FUNCTION: PMR 0x0046B370 // PSP: GameSession::GetConnectionRating() const
int GameSession::GetConnectionRating()
{
    float v = m_avg;
    if (v > 500.0f)
        v = 500.0f;
    return (int)((500.0f - v) * 0.2f);
}

// FUNCTION: PMR 0x0046B300 // PSP: GameSession::SampleLatency(int)
void GameSession::SampleLatency(int v)
{
    if (v < 0)
        v = 500;
    u32 n = m_count;
    if (n == 5)
        n = 4;
    m_avg = (n * m_avg + v) / (n + 1);
    m_count = n + 1;
}

// FUNCTION: PMR 0x0046B4B0 // PSP: GameSession::ResetUpdate()
void GameSession::ResetUpdate()
{
    if (!m_A4)
        SampleLatency(1500);
    m_A4 = false;
}

struct IReset46AEC0
{
    virtual void V0(); virtual void V1(); virtual void V2(); virtual void V3(); virtual void V4();
    virtual void V5(); virtual void V6(); virtual void V7(); virtual void V8(); virtual void V9();
    virtual void V10();
    virtual void Reset();
};

class CRegistry4B3310
{
public:
    void Register(u32* id, u32 a, u32 b);
    u32 Get(u32 id);
};
// GLOBAL: PMR 0x0080D1EC
u32 g_netPlayerIntervalId;

class C46AEC0
{
public:
    virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void V3(); virtual void V4();
    virtual void V5();
    virtual IReset46AEC0* GetChild();
    virtual void V7(); virtual void V8(); virtual void V9(); virtual void V10();
    virtual bool Setup(__w64 unsigned int owner, const u8* def);
    u8 pad4[PMR_PLAYER_OWNER - sizeof(void*)];
    __w64 unsigned int m_owner;
    u8 pad18[PMR_PLAYER_NAME - PMR_PLAYER_OWNER - sizeof(void*)];
    u8 m_24;
    u8 pad25[PMR_PLAYER_THING - PMR_PLAYER_NAME - 1];
    __w64 unsigned int m_44;
    u32 m_48;
    int m_4C;
    u8 m_50;
    u8 pad51[0x58 - 0x51];
    int m_58;
    int m_5C;
    u8 m_60;
    u8 pad61[0x64 - 0x61];
    u32 m_64;
    bool Init(__w64 unsigned int owner, const u8* def);
};

// FUNCTION: PMR 0x0046AEC0 // PSP: Player_Base::Init(ProcessManager*, unsigned int)
bool C46AEC0::Init(__w64 unsigned int owner, const u8* def)
{
    GetChild()->Reset();
    u8 v = 0;
    m_24 = 0;
    m_48 = 0;
    m_44 = 0;
    m_4C = -1;
    m_50 = 0;
    m_58 = -1;
    m_5C = -2;
    m_owner = owner;
    if (!g_netPlayerIntervalId)
        ((CRegistry4B3310*&)Singleton<sbi::DistributedInterval>::pSingleton)->Register(&g_netPlayerIntervalId, 3, 1);
    m_64 = ((CRegistry4B3310*&)Singleton<sbi::DistributedInterval>::pSingleton)->Get(g_netPlayerIntervalId);
    if (def)
        v = *def;
    m_60 = v;
    return Setup(owner, def);
}

// FUNCTION: PMR 0x0046B910 // PSP: MatchMaker::Refresh()
void MatchMaker::Refresh()
{
    for (u32 i = 0; i < m_DE0; i++)
    {
        GameSession* p = &m_peers[i];
        if (!p->m_A4)
            p->SampleLatency(1500);
        p->m_A4 = false;
    }
    PackSessions();
    Stream46B570* s = m_stream;
    if (s)
        s->V1();
}

#if !defined(_MSC_VER)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(__builtin_offsetof(C46AEC0, m_owner) == PMR_PLAYER_OWNER && __builtin_offsetof(C46AEC0, m_24) == PMR_PLAYER_NAME
              && __builtin_offsetof(C46AEC0, m_44) == PMR_PLAYER_THING && __builtin_offsetof(C46AEC0, m_4C) == PMR_PLAYER_NUM
              && __builtin_offsetof(C46AEC0, m_60) == PMR_PLAYER_REMOTE, "C46AEC0 (Player_Base, pmr/ViewSize.h)");
static_assert(__builtin_offsetof(C46B210, m_8) == PMR_PLAYER_GROUP && __builtin_offsetof(C46B210, m_10) == PMR_PLAYER_PROCESSES
              && __builtin_offsetof(C46B210, m_14) == PMR_PLAYER_OWNER && __builtin_offsetof(C46B210, m_1C) == PMR_PLAYER_NEXT
              && __builtin_offsetof(C46B210, m_60) == PMR_PLAYER_REMOTE, "C46B210 (Player_Base, pmr/ViewSize.h)");
#pragma clang diagnostic pop
#endif

#if !defined(_MSC_VER)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(__builtin_offsetof(Player_Base, m_44) == PMR_PLAYER_THING && __builtin_offsetof(Player_Base, m_sound) == 0x80
              && __builtin_offsetof(ILink46AFA0, m_50) == 0x80 && __builtin_offsetof(World46AFF0, m_110) == 0x188, "unit_0046A000.cpp views (native)");
#pragma clang diagnostic pop
#endif
