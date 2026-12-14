#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/VSlots.h"
#include "pmr/Vector.h"
#include "pmr/Matrix.h"
#include "pmr/Plane.h"
#define PMR_MEMORY_HEAP_API
#include "pmr/Memory.h"
#include "pmr/Process_Base.h"
#include "pmr/NetTypeLib.h"
#include "pmr/TimeHandler.h"
#include "pmr/math_util.h"
#include "pmr/NetTrace.h"
#include "pmr/SignalConnection.h"
#include "pmr/NetworkProcessSlot.h"
#include "pmr/MatchMaker.h"
#include <math.h>
#include <string.h>
#include "pmr/Singleton.h"
#include "pmr/Players_Process.h"
#include "pmr/NetInstance.h"   // the instance pool
#include "pmr/NetworkProcessView.h"
class Plane;
#define VSLOTS4(a) virtual void a##0(); virtual void a##1(); virtual void a##2(); virtual void a##3();
#define VSLOTS16(a) VSLOTS4(a##0) VSLOTS4(a##1) VSLOTS4(a##2) VSLOTS4(a##3)

void* operator new(size_t size, const char* file, int line);

// GLOBAL: PMR 0x0080C3CC
void* pEnginePool;
// GLOBAL: PMR 0x0080C3C8
void* pSessionPool;
#line 34 "C:\\Projects_PMR\\BSLibs\\Engine\\Processes\\Network_Process.cpp"
// FUNCTION: PMR 0x0045A300
extern "C" void* C45A9D0_Alloc(u32 size)
{
    if (pEnginePool)
        return operator new(size, __FILE__, 0x21, (sbi::Memory::Heap)4);
    if (pSessionPool)
        return operator new(size, __FILE__, 0x25, (sbi::Memory::Heap)3);
    return operator new(size, __FILE__, 0x29);
}
#line 44 "src\\PMR\\range2b\\unit_00450000b.cpp"

class Process { public: Process(u32 id, const char* name); virtual ~Process() {} u8 m_base[0x18]; };
struct C451840_Info;
struct VolumeTable;
class World_Process { public: VolumeTable* GetTable(); u32 GetTilesOfType(u32 key, void* first, u32 a, u32 b);
    C451840_Info* World_GetWorldData();
    u8 pad[PMR_WORLD_DATA]; void* m_2c; };

struct C451840_Node;
struct WGX_TileBase;
class Tiles_Process { public: WGX_TileBase* GetTileByID(u32 type, u32 id); };

#define C451840_ROW(M, i) (*(const Vector*)(M)->m[i])
class C451840_Obj
{
public:
    virtual void V0(); virtual void V1(); virtual Matrix* GetFrame();
    VSLOTS4(a) virtual void b0(); virtual void b1(); PMR_THING_DTOR_SLOTS virtual void b2();
    virtual void Set(u32 what, u32 value);
    const Vector* Fwd() { return (const Vector*)GetFrame()->m[2]; }
    virtual void c1(); virtual void c2(); virtual void c3(); virtual void c4(); virtual void c5(); virtual void c6(); virtual void c7();
    virtual u32 GetKey();
    u8 pad4[PMR_THING_D0 - sizeof(void*)];
    u32 m_id;
    bool HasId() { return m_id != 0xFFFFFFFF; }
};
struct C451840_Node { u8 pad[PMR_PLAYER_THING]; C451840_Obj* m_obj; };
#if !defined(_MSC_VER) || defined(__clang__)
static_assert(__builtin_offsetof(C451840_Node, m_obj) == PMR_PLAYER_THING, "C451840_Node: Player_Base");
#endif
struct C451840_Slot { u8 m_state; u8 pad1[3]; C451840_Obj* m_obj; };
class GameSettings_Process { public: u32 GetCodeVariable(u32 kind, u32 a, u32 b, u32 c, u32 d); };
struct WGX_TileBase { u8 pad[8]; void* m_thing; u16 m_state; };
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || __builtin_offsetof(WGX_TileBase, m_state) == 0x10, "WGX_TileBase::m_state natively (the translated tile record)");
#endif
struct C451840_Ctx { u8 pad[PMR_VIEW_SIZE(0xF8, 0x158)]; Tiles_Process* m_net; u8 padfc[PMR_VIEW_SIZE(4, 0x8)]; GameSettings_Process* m_counter; };
struct C451840_Found { u8 pad[8]; C451840_Obj* m_item; };
struct C450500_Bind;
class ActionManager_Process { public: C451840_Found* GetSelectedTACTile(const char* name, u32* iter, void* filter); u32 GetSelectedTACTile(void* source, u32* out, void* filter); void QueryCodeVariable(C450500_Bind* b, u32 v, float* value, u32 flags); };
struct C451840_Info { u8 pad[PMR_VIEW_SIZE(0xBC, 0x108)]; u32 m_bc; };
class Triggers_Process
{
public:
    u8 pad[PMR_TRIGGERS_THINGMGR];
    C451840_Ctx* m_ctx;
    World_Process* m_world;
    ActionManager_Process* m_sink;
    Players_Process* m_list;
    u8 pad34[PMR_TRIGGERS_TARGETS - PMR_TRIGGERS_PAUSED];
    C451840_Slot m_slots[5];
    const char* m_kind;
    void MissionTarget_CalculateNewTarget(u32 i);
    __declspec(noinline) bool MissionTarget_IsTargetValid(u32 i);
    float MissionTarget_GetAngle(u32 i);
};
// FUNCTION: PMR 0x00451A30 // PSP: Triggers_Process::MissionTarget_CalculateNewTarget(unsigned int)
void Triggers_Process::MissionTarget_CalculateNewTarget(u32 i)
{
    if (i < 5) {
        if (i <= m_ctx->m_counter->GetCodeVariable(0xDA, 0, 0, 0, 0)) {
            C451840_Node* n = (C451840_Node*)m_list->GetPlayerByNum(i);
            if (n && n->m_obj) {
                float best = 3.4028235e38f;
                u32 iter = 0;
                if (m_kind) {
                    C451840_Obj* found = 0;
                    C451840_Found* f = m_sink->GetSelectedTACTile(m_kind, &iter, 0);
                    if (f) {
                        do {
                            if (f->m_item) {
                                float d = C451840_ROW(n->m_obj->GetFrame(), 3).DistanceSquared(C451840_ROW(f->m_item->GetFrame(), 3));
                                if (d < best) {
                                    best = d;
                                    found = f->m_item;
                                }
                            }
                        } while ((f = m_sink->GetSelectedTACTile(m_kind, &iter, 0)) != 0);
                    }
                    if (found) {
                        m_slots[i].m_obj = found;
                        m_slots[i].m_state = 1;
                        if (m_world->World_GetWorldData() && m_world->World_GetWorldData()->m_bc) {
                            u32 v = m_world->World_GetWorldData()->m_bc;
                            m_slots[i].m_obj->Set(2, v);
                        }
                    }
                }
            }
        }
    }
}

// Script variables (type 0/2/3 integer, 1 float, 4 bool): wrapped into [min, max] or clamped after a change.
int Wrap_s32(int v, int lo, int hi);
float Wrap_f32(float v, float lo, float hi);
// Kind 2 variables ramp by a rate per ms (mode 0 up, 1 down) unless paused; kind 3 follow a bound source.
struct C450500_Rate { u8 m_mode; u8 pad1; u8 m_paused; u8 pad3; float m_perMs; };
struct C450500_Bind { u32 m_0; void* m_source; };
struct C450500_Var { u8 pad[PMR_VIEW_SIZE(8, 0x10)]; union { u8 m_type; u8 m_kind; }; u8 m_wrap; u8 pada[2]; union { C450500_Rate* m_rate; C450500_Bind* m_bind; };
    u8 pad10[0x18 - 0x10]; float m_min; float m_max; float m_value; };
struct C450500_Vars { u32 m_count; C450500_Var** m_items; };
extern u32 g_frameMs2;
class Triggers_Process_2
{
public:
    u8 pad[PMR_TRIGGERS_ACTIVE];
    u8 m_active;
    u8 pad19[PMR_TRIGGERS_ACTMGR - PMR_TRIGGERS_ACTIVE - 1];
    ActionManager_Process* m_sink;
    u8 pad30[PMR_TRIGGERS_OBJECTIVES - PMR_TRIGGERS_ACTMGR - sizeof(void*)];
    C450500_Vars* m_vars;
    __declspec(noinline) void ClampWrapVariable(C450500_Var* v);
    void Tick();
};
#if !defined(_MSC_VER)
static_assert(__builtin_offsetof(Triggers_Process_2, m_active) == PMR_TRIGGERS_ACTIVE && __builtin_offsetof(Triggers_Process_2, m_sink) == PMR_TRIGGERS_ACTMGR
              && __builtin_offsetof(Triggers_Process_2, m_vars) == PMR_TRIGGERS_OBJECTIVES, "Triggers_Process_2 (pmr/ViewSize.h PMR_TRIGGERS_*)");
#endif
// FUNCTION: PMR 0x00450120 // PSP: Triggers_Process::ClampWrapVariable(TACScript_Variable*)
void Triggers_Process_2::ClampWrapVariable(C450500_Var* v)
{
    if (m_active) {
        if (v->m_wrap) {
            switch (v->m_type) {
            case 0:
            case 2:
            case 3:
                v->m_value = (float)Wrap_s32((int)v->m_value, (int)v->m_min, (int)v->m_max);
                break;
            case 4:
                v->m_value = (float)Wrap_s32((int)v->m_value, 0, 1);
                break;
            case 1:
                v->m_value = Wrap_f32(v->m_value, v->m_min, v->m_max);
                break;
            }
        } else if (v->m_value < v->m_min) {
            v->m_value = v->m_min;
        } else if (v->m_value > v->m_max) {
            v->m_value = v->m_max;
        }
    }
}

#if 0
void Triggers_Process_2::Tick()
{
    if (m_active) {
        u32 dt = g_frameMs2;
        for (u32 i = 0; i < m_vars->m_count; i++) {
            C450500_Var* v = m_vars->m_items[i];
            switch (v->m_kind) {
            case 3: {
                C450500_Bind* b = v->m_bind;
                u32 out = 0;
                u32 value = 0;
                if (b->m_source)
                    value = m_sink->GetSelectedTACTile(b->m_source, &out, 0);
                m_sink->QueryCodeVariable(b, value, &v->m_value, 0);
                ClampWrapVariable(v);
                break;
            }
            case 2: {
                C450500_Rate* r = v->m_rate;
                if (r->m_paused)
                    break;
                switch (r->m_mode) {
                case 0:
                    v->m_value += (float)dt * r->m_perMs;
                    break;
                case 1:
                    v->m_value -= (float)dt * r->m_perMs;
                    break;
                }
                ClampWrapVariable(v);
                break;
            }
            }
        }
    }
}
#endif

// FUNCTION: PMR 0x00452320 // PSP: Triggers_Process::MissionTarget_GetAngle(unsigned int)
float Triggers_Process::MissionTarget_GetAngle(u32 i)
{
    float r = 0.0f;
    if (MissionTarget_IsTargetValid(i)) {
        C451840_Node* n = (C451840_Node*)m_list->GetPlayerByNum(i);
        if (n) {
            C451840_Obj* o = n->m_obj;
            if (o) {
                Vector dir;
                dir.Sub(C451840_ROW(m_slots[i].m_obj->GetFrame(), 3), C451840_ROW(o->GetFrame(), 3));
                dir.Flatten(C451840_ROW(o->GetFrame(), 1));
                if (dir == Vector_Base::m_zero)
                    return 0.0f;
                dir.Normalize();
                const Vector& fwd = C451840_ROW(o->GetFrame(), 2);
                r = SafeAcos(DotProduct(fwd, dir)) * 57.295776f;
                Vector side;
                side.Cross(*o->Fwd(), dir);
                r = side.Distance(*(const Plane*)o->GetFrame()->m[1]) > 0.0f ? -r : r;
                while (r > 360.0f)
                    r -= 360.0f;
                while (r < 0.0f)
                    r += 360.0f;
            }
        }
    }
    return r;
}

class C45AC80_Binder { public: virtual void V0(); PMR_VDTOR_2ND virtual void Bind(void* a, void* b); };
class C45AC80_Bindable { public: virtual void V0(); PMR_VDTOR_2ND virtual C45AC80_Binder* GetBinder(); };
class C45A9D0_Src { public: virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual u32 GetIndex(); virtual void V3(); virtual void V4(); virtual void V5(); virtual void V6(); virtual void V7(); virtual void Close(__w64 unsigned int handle);   // Connection::Free(Session*): m_enabled is the session pointer
    virtual void V9(); virtual void V10(); virtual void V11(); virtual void V12(); virtual void V13(); virtual void V14(); virtual C45AC80_Binder* GetBinder(); };
typedef void (*C45AC80_Fn)();
class C45AC80_Mode { public: virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void Set(int mode); };
struct C45AC80_Callbacks
{
    C45AC80_Fn m_a, m_b, m_c;
};
struct C45AC80_Owner { public: virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void V3(); virtual void V4(); virtual void V5(); virtual void Release(C45A9D0_Src* src); };
class C45A5A0_Named { public: virtual const char* GetName(); };
class C45A5A0_Profile { public: virtual void a0(); PMR_VDTOR_2ND virtual void a1(); virtual void a2(); virtual void a3(); virtual const char* GetName(); };
class C45AC80_Alloc { public: virtual void V0(); virtual void Free(__w64 unsigned int p); virtual void Free2(__w64 unsigned int p);   // NetSystem::Free(Engine*) / Free(AdhocPlatform*)
    virtual C45A5A0_Named* GetPlayer(); virtual C45AC80_Owner* Create();
#if defined(_MSC_VER)
    virtual void SetCallbacks(C45AC80_Callbacks cb); };
#else
    virtual void SetCallbacks(C45AC80_Fn a, C45AC80_Fn b, C45AC80_Fn c);
    void SetCallbacks(C45AC80_Callbacks cb) { SetCallbacks(cb.m_a, cb.m_b, cb.m_c); } };
#endif
C45AC80_Alloc* C45AC80_GetAllocator();
#if defined(_MSC_VER) && !defined(__clang__)
void C45AC80_OnA();
void C45AC80_OnB();
void C45AC80_OnC();
#else
namespace NetworkProcessAlloc { void* net_malloc(unsigned int size); void* net_realloc(void* p, unsigned int size); void net_free(void* p); }
#define C45AC80_OnA ((C45AC80_Fn)NetworkProcessAlloc::net_malloc)
#define C45AC80_OnB ((C45AC80_Fn)NetworkProcessAlloc::net_realloc)
#define C45AC80_OnC ((C45AC80_Fn)NetworkProcessAlloc::net_free)
#endif
void strlcpy(char* dst, const char* src, int size);
int UTF8ToANSI(char* out, const char* in);
class NetSourceBase;
void C45AE20_Cleanup();
namespace sbi { namespace net {
class MessageReader;
class MessageSlot
{
public:
    virtual ~MessageSlot() {}
    virtual void OnMessage(int type, int from, MessageReader* reader) = 0;
};
class ConnectionSlot
{
public:
    virtual ~ConnectionSlot() {}
    virtual void OnRemoteConnect(int player) = 0;
    virtual void OnRemoteDisconnect(int player) = 0;
};
} }
class C45AB20_Block
{
public:
    C45AB20_Block() : m_library(0), m_platform(0), m_8(0), m_engineHandle(0), m_connection(0) {}
    ~C45AB20_Block() {}
    C45AC80_Alloc* m_library;
    union { __w64 unsigned int m_platform; C45A5A0_Profile* m_profile; };
    u32 m_8;
    union { __w64 unsigned int m_engineHandle; C45AC80_Owner* m_engine; };
    C45A9D0_Src* m_connection;
};
// FUNCTION: PMR 0x0045B070 sym=??_G?$SingleSlotSignal@VNetworkProcessSlot@@@sbi@@UAEPAXI@Z
class C45AB20_Peer { public: C45AB20_Peer(); int m_a, m_b; u32 m_c, m_d, m_e, m_f; };
class Network_Process : public Process_Base, public sbi::net::MessageSlot, public sbi::net::ConnectionSlot
{
public:
    Network_Process();
    virtual ~Network_Process();
    virtual void ProcessAdded(ProcessManager* mgr, Process_Base* p);
    virtual void Heartbeat(ProcessManager* mgr);
    virtual bool Shutdown(ProcessManager* mgr);
    virtual bool Startup(ProcessManager* mgr);
    virtual void ProcessRemoved(ProcessManager* mgr, Process_Base* p);
    virtual bool Create();
    virtual bool IsValid() const;
    virtual void OnMessage(int type, int from, sbi::net::MessageReader* reader);
    virtual void OnRemoteConnect(int player);
    virtual void OnRemoteDisconnect(int player);
    virtual void OnEngineStart() {}
    virtual void OnEngineStop() {}
    virtual void OnConnectionStart() {}
    virtual void OnConnectionStop() {}
    virtual void OnSessionStart() {}
    virtual void OnSessionStop() {}
    void StopPlatform();
    void Free(NetInstance* n);
    struct RemoteEvent { RemoteEvent(int player_, bool on_) : player(player_), on(on_) {} int player; bool on; };
    NetworkProcessSlot* GetSlot() { return m_e34.m_connection ? (NetworkProcessSlot*)m_e34.m_connection->GetSlot() : 0; }
    __forceinline void SendRemote(RemoteEvent e)
    {
        if (m_e34.m_connection && m_e34.m_connection->GetSlot()) {
            NetworkProcessSlot* s = GetSlot();
            if (e.on)
                s->OnRemoteConnect(e.player);
            else
                s->OnRemoteDisconnect(e.player);
        }
    }
    u32 m_24, m_28;
    C45AB20_Block m_2c;
    __w64 unsigned int m_enabled;
    MatchMaker m_matchMaker;
    NetSignalConnection m_e28;
    sbi::SingleSlotSignal<NetworkProcessSlot> m_e34;
    NetSignalConnection m_e3c;
    u8 m_e48;
    u32 m_e4c;
    NetTypes m_types;
    NetMessages m_messages;
    NetInstance m_pool[100];
    u32 m_count;
    NetInstance* m_free;
    NetInstance* m_buckets[83];
    int m_used;
    int m_chained;
    u8 m_1984;
    char m_name[300];
    u8 pad1ab1[0x1AB4 - 0x1AB1];
    u32 m_1ab4;
    u8 pad1ab8[0x1AC4 - 0x1AB8];
    NetInstance* CreateInstance(NetSourceBase* a, int key, int c);
    NetInstance* CreateInstance(NetSourceBase* a);
    NetInstance* AdvanceNextFreePtr();
    void StoreSession(__w64 unsigned int session);
    void StopSession();
    NetInstance* GetInstance(int key);
    void StartPlatform();
    bool StartEngine();
    void StoreConnection(C45A9D0_Src* connection);
    void StopConnection();
    void StopEngine();
    void Destroy();
    void FreePlatform(__w64 unsigned int& p) { if (p) { m_2c.m_library->Free2(p); p = 0; } }
    C45A5A0_Named* GetPlayer() { return m_2c.m_library ? m_2c.m_library->GetPlayer() : 0; }
};

// FUNCTION: PMR 0x0045A3B0 // PSP: Network_Process::GetInstance(int)
NetInstance* Network_Process::GetInstance(int key)
{
    NetInstance* e;
    for (e = m_buckets[(u32)key % 0x53]; e && e->m_key != key; e = e->m_next)
        ;
    return e;
}

// FUNCTION: PMR 0x0045A3E0 // PSP: Network_Process::AdvanceNextFreePtr()
NetInstance* Network_Process::AdvanceNextFreePtr()
{
    NetInstance* start = m_free;
    NetInstance* p = start;
    do {
        p++;
        if (p == &m_pool[100])
            p = m_pool;
        if (p == start) {
            p = 0;
            break;
        }
    } while (p && p->m_key != -1);
    m_free = p;
    return p;
}

// FUNCTION: PMR 0x0045A520 // PSP: Network_Process::Create()
bool Network_Process::Create()
{
    m_1ab4 = 0;
    m_2c.m_library = C45AC80_GetAllocator();
    pSessionPool = C45A9D0_Alloc(0x43800);
    if (pSessionPool)
        sbi::Memory::InitHeap((sbi::Memory::Heap)3, pSessionPool, 0x43800);
    C45AC80_Alloc* a = m_2c.m_library;
    C45AC80_Callbacks cb;
    cb.m_a = C45AC80_OnA;
    cb.m_b = C45AC80_OnB;
    cb.m_c = C45AC80_OnC;
    if (a)
        a->SetCallbacks(cb);
    m_e4c = 0;
    return m_2c.m_library != 0;
}

// FUNCTION: PMR 0x0045A5A0 // PSP: Network_Process::StartPlatform()
void Network_Process::StartPlatform()
{
    if (m_2c.m_profile)
        strlcpy(m_name, m_2c.m_profile->GetName(), 300);
    else if (GetPlayer())
        strlcpy(m_name, GetPlayer()->GetName(), 300);
    else
        strlcpy(m_name, "SBI Bob", 300);
    UTF8ToANSI(m_name, m_name);
    __w64 int n = strlen(m_name);
    for (int i = 0; i < n; i++)
        if (m_name[i] == '|')
            m_name[i] = '<';
    m_e4c = 0;
}

// FUNCTION: PMR 0x0045A650 // PSP: Network_Process::StartEngine()
bool Network_Process::StartEngine()
{
    if (m_2c.m_engine)
        return true;
    if (!pSessionPool)
        return false;
    sbi::Memory::ResetHeap((sbi::Memory::Heap)3);
    m_2c.m_engine = m_2c.m_library->Create();
    if (m_2c.m_engine) {
        m_types.OnEngineStart((sbi::net::Engine*)m_2c.m_engine);
        m_messages.OnEngineStart((sbi::net::Engine*)m_2c.m_engine);
        m_matchMaker.Start(m_2c.m_library, m_2c.m_engine);
        ((C45AC80_Mode*)m_matchMaker.m_10)->Set(0);
        OnEngineStart();
    }
    return m_2c.m_engine != 0;
}

// FUNCTION: PMR 0x0045A6E0 // PSP: Network_Process::StoreConnection(sbi::net::Connection*)
void Network_Process::StoreConnection(C45A9D0_Src* connection)
{
    m_2c.m_connection = connection;
    m_1984 = 0;
    connection->GetBinder()->Bind(&m_e3c, static_cast<sbi::net::ConnectionSlot*>(this));
    m_types.OnConnectionStart((sbi::net::Connection*)m_2c.m_connection);
    m_messages.OnConnectionStart((sbi::net::Connection*)m_2c.m_connection);
    ((C45AC80_Bindable*)m_messages.m_pairs->m_c)->GetBinder()->Bind(&m_e28, static_cast<sbi::net::MessageSlot*>(this));
    OnConnectionStart();
}

// FUNCTION: PMR 0x0045A950 // PSP: Network_Process::StopConnection()
void Network_Process::StopConnection()
{
    StopSession();
    if (m_2c.m_connection) {
        OnConnectionStop();
        m_e28.Disconnect();
        m_messages.OnConnectionStop();
        m_types.OnConnectionStop();
        m_e3c.Disconnect();
        if (m_2c.m_connection) {
            m_2c.m_engine->Release(m_2c.m_connection);
            m_2c.m_connection = 0;
        }
    }
}

// FUNCTION: PMR 0x0045AC80 // PSP: Network_Process::StopEngine()
void Network_Process::StopEngine()
{
    StopConnection();
    if (m_2c.m_engineHandle) {
        OnEngineStop();
        m_matchMaker.Stop();
        m_types.OnEngineStop();
        m_messages.OnEngineStop();
        if (m_2c.m_engineHandle) {
            m_2c.m_library->Free(m_2c.m_engineHandle);
            m_2c.m_engineHandle = 0;
        }
    }
}

// FUNCTION: PMR 0x0045ACD0 // PSP: Network_Process::StopPlatform()
void Network_Process::StopPlatform()
{
    StopConnection();
    if (m_2c.m_engineHandle) {
        OnEngineStop();
        m_matchMaker.Stop();
        m_types.OnEngineStop();
        m_messages.OnEngineStop();
        if (m_2c.m_engineHandle) {
            m_2c.m_library->Free(m_2c.m_engineHandle);
            m_2c.m_engineHandle = 0;
        }
    }
    if (m_2c.m_platform)
        FreePlatform(m_2c.m_platform);
}

// FUNCTION: PMR 0x0045AD40 // PSP: Network_Process::Destroy()
void Network_Process::Destroy()
{
    StopPlatform();
    C45AE20_Cleanup();
    m_2c.m_library = 0;
    if (pSessionPool) {
        sbi::Memory::ReleaseHeap((sbi::Memory::Heap)3);
        operator delete[](pSessionPool);
        pSessionPool = 0;
    }
}

// FUNCTION: PMR 0x0045A760 // PSP: Network_Process::StoreSession(sbi::net::Session*)
void Network_Process::StoreSession(__w64 unsigned int session)
{
    pEnginePool = C45A9D0_Alloc(0x7800);
    if (pEnginePool)
        sbi::Memory::InitHeap((sbi::Memory::Heap)4, pEnginePool, 0x7800);
    m_enabled = session;
    m_free = m_pool;
    m_chained = 0;
    m_used = 0;
    m_count = 1;
    for (int i = 0; i < 83; i++)
        m_buckets[i] = 0;
    OnSessionStart();
}

// FUNCTION: PMR 0x0045A7D0 // PSP: Network_Process::StopSession()
void Network_Process::StopSession()
{
    if (m_enabled) {
        OnSessionStop();
        for (int i = 0; i < 100; i++)
            m_pool[i].Destroy((sbi::net::Connection*)m_2c.m_connection);
        for (int j = 0; j < 83; j++)
            m_buckets[j] = 0;
        if (m_enabled) {
            m_2c.m_connection->Close(m_enabled);
            m_enabled = 0;
        }
    }
    if (pEnginePool) {
        sbi::Memory::ReleaseHeap((sbi::Memory::Heap)4);
        operator delete[](pEnginePool);
        pEnginePool = 0;
    }
}
// FUNCTION: PMR 0x0045A860 // PSP: Network_Process::CreateInstance(NetSourceBase*, int, int)
NetInstance* Network_Process::CreateInstance(NetSourceBase* a, int key, int c)
{
    NetInstance* n = 0;
    u32 b = (u32)key % 83;
    if (m_enabled && m_free) {
        n = m_free;
        n->Create(key, a, c);
        NetTrace("NetInstance 0x%x with key %i is created\n", n, key);
        n->m_next = m_buckets[b];
        m_used += 1;
        if (m_buckets[b])
            m_chained += 1;
        m_buckets[b] = n;
        AdvanceNextFreePtr();
    }
    return n;
}

// FUNCTION: PMR 0x0045A8E0 // PSP: Network_Process::Free(NetInstance*)
void Network_Process::Free(NetInstance* n)
{
    NetTrace("NetInstance 0x%x with key %i is expiring\n", n, n->m_key);
    u32 b = (u32)n->m_key % 83;
    NetInstance* p = m_buckets[b];
    if (p == n) {
        m_buckets[b] = n->m_next;
    } else {
        for (; p; p = p->m_next) {
            if (p->m_next == n) {
                p->m_next = n->m_next;
                m_chained--;
                break;
            }
        }
    }
    m_used--;
    n->Destroy((sbi::net::Connection*)m_2c.m_connection);
    m_free = n;
}

// FUNCTION: PMR 0x0045A9D0 // PSP: Network_Process::CreateInstance(NetSourceBase*)
NetInstance* Network_Process::CreateInstance(NetSourceBase* a)
{
    __w64 unsigned int ok = 0;
    if (m_enabled) {
        u32 idx = m_2c.m_connection->GetIndex();
        ok = (__w64 unsigned int)CreateInstance(a, m_count + idx * 3000, idx);
        if (ok)
            m_count++;
    }
    return (NetInstance*)ok;
}

// FUNCTION: PMR 0x004517C0 // PSP: Triggers_Process::MissionTarget_IsTargetValid(unsigned int)
bool Triggers_Process::MissionTarget_IsTargetValid(u32 i)
{
    if (i < 5 && m_ctx->m_counter && i <= m_ctx->m_counter->GetCodeVariable(0xDA, 0, 0, 0, 0)) {
        Tiles_Process* net = m_ctx->m_net;
        if (net && m_slots[i].m_obj && m_slots[i].m_obj->HasId()) {
            u32 id = m_slots[i].m_obj->m_id;
            WGX_TileBase* e = net->GetTileByID(m_slots[i].m_obj->GetKey(), id);
            if (e && e->m_state == 1)
                return true;
        }
    }
    return false;
}

#if defined(_MSC_VER)
#define PMR_NPCONN_BASE 0x20
#define PMR_NPCONN_SIGNAL 0xE14
#define PMR_NPCONN_GAP (0xEA8 - 0xE1C)
#else
#define PMR_NPCONN_BASE 0
#define PMR_NPCONN_SIGNAL __builtin_offsetof(Network_Process, m_e34)
#define PMR_NPCONN_GAP (__builtin_offsetof(Network_Process, m_pool) - __builtin_offsetof(Network_Process, m_e34) - sizeof(sbi::SingleSlotSignal<NetworkProcessSlot>))
#endif
class Network_Process_ConnectionPart
{
public:
    u8 pad0[PMR_NPCONN_SIGNAL];
    sbi::SingleSlotSignal<NetworkProcessSlot> m_signal;
    u8 pade1c[PMR_NPCONN_GAP];
    NetInstance m_pool[100];
    NetworkProcessSlot* GetSlot() { return m_signal.m_connection ? (NetworkProcessSlot*)m_signal.m_connection->GetSlot() : 0; }
    __forceinline void SendRemote(Network_Process::RemoteEvent e)
    {
        if (m_signal.m_connection && m_signal.m_connection->GetSlot()) {
            NetworkProcessSlot* s = GetSlot();
            if (e.on)
                s->OnRemoteConnect(e.player);
            else
                s->OnRemoteDisconnect(e.player);
        }
    }
    __forceinline void Disconnect(int player)
    {
        SendRemote(Network_Process::RemoteEvent(player, false));
        for (int i = 0; i < 100; i++)
            if (m_pool[i].m_type == player)
                ((Network_Process*)((char*)this - PMR_NPCONN_BASE))->Free(&m_pool[i]);
    }
};

#if !defined(_MSC_VER)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(__builtin_offsetof(Network_Process_ConnectionPart, m_signal) == __builtin_offsetof(Network_Process, m_e34)
              && __builtin_offsetof(Network_Process_ConnectionPart, m_pool) == __builtin_offsetof(Network_Process, m_pool), "Network_Process_ConnectionPart natively (origin: the process)");
#pragma clang diagnostic pop
#endif

// FUNCTION: PMR 0x0045AA20 // PSP: Network_Process::OnRemoteConnect(int)
void Network_Process::OnRemoteConnect(int player)
{
    SendRemote(RemoteEvent(player, true));
}

// FUNCTION: PMR 0x0045AA90 // PSP: Network_Process::OnRemoteDisconnect(int)
void Network_Process::OnRemoteDisconnect(int player)
{
    ((Network_Process_ConnectionPart*)((char*)this + PMR_NPCONN_BASE))->Disconnect(player);
}

// FUNCTION: PMR 0x0045AB20 // PSP: Network_Process::Network_Process()
// FUNCTION: PMR 0x0045B220 sym=??_GNetwork_Process@@UAEPAXI@Z
// FUNCTION: PMR 0x0045B200 sym=??_ENetwork_Process@@WBM@AEPAXI@Z
// FUNCTION: PMR 0x0045B210 sym=??_ENetwork_Process@@WCA@AEPAXI@Z
// FUNCTION: PMR 0x0045A230 sym=??_GConnectionSlot@net@sbi@@UAEPAXI@Z
// FUNCTION: PMR 0x0045A220 sym=??1ConnectionSlot@net@sbi@@UAE@XZ
Network_Process::Network_Process()
    : Process_Base(0x1E47A25E, 0), m_enabled(0), m_e48(0), m_e4c(0)
{
}

// FUNCTION: PMR 0x0045AE20 // PSP: Network_Process::~Network_Process()
Network_Process::~Network_Process()
{
    C45AC80_Alloc* library = m_2c.m_library;
    if (library) {
        StopPlatform();
        C45AE20_Cleanup();
        m_2c.m_library = 0;
        if (pSessionPool) {
            sbi::Memory::ReleaseHeap((sbi::Memory::Heap)3);
            operator delete[](pSessionPool);
            pSessionPool = 0;
        }
    }
}

extern "C" int sprintf(char* buf, const char* fmt, ...);
extern "C" void FloatToStr(char* buf, const char* fmt, float v);
struct C450280_Def { u8 m_0; u8 m_format; };
struct C450280_Var { u8 pad[PMR_VIEW_SIZE(8, 0x10)]; u8 m_type; u8 pad9; u8 m_set; u8 padb; C450280_Def* m_def; u8 pad10[0x10]; float m_value; };
class Triggers_Process_3 { public: u8 pad[PMR_TRIGGERS_ACTIVE]; u8 m_enabled; void FormatVariable(const C450280_Var* v, char* out); };
static const char s_blank1[] = " ";
static const char s_blank2[] = " ";
static const char s_blank3[] = " ";
static const char s_blank4[] = " ";
// FUNCTION: PMR 0x00450280 // PSP: Triggers_Process::FormatVariable(TACScript_Variable*, char*)
void Triggers_Process_3::FormatVariable(const C450280_Var* v, char* out)
{
    if (m_enabled) {
        switch (v->m_type) {
        case 0:
            if (v->m_set)
                sprintf(out, "%d", (int)v->m_value);
            else
                sprintf(out, s_blank1);
            break;
        case 1:
            if (v->m_set)
                FloatToStr(out, "%.3f", v->m_value);
            else
                sprintf(out, s_blank2);
            break;
        case 2: {
            if (!v->m_set) {
                sprintf(out, s_blank3);
                break;
            }
            u32 t = (int)(v->m_value * 0.1f);
            u32 h = t / 360000;
            u32 m = t / 6000 - h * 60;
            u32 s = t / 100 - (h * 60 + m) * 60;
            u32 cs = t - ((h * 60 + m) * 60 + s) * 100;
            switch (v->m_def->m_format) {
            case 0:
                sprintf(out, "%.2d:%.2d", m, s);
                break;
            case 1:
                sprintf(out, "%.2d:%.2d:%.2d", m, s, cs);
                break;
            case 2:
                sprintf(out, "%.2d:%.2d", h, m);
                break;
            case 3:
                sprintf(out, "%.2d:%.2d:%.2d", h, m, s);
                break;
            case 4:
                sprintf(out, "%.2d:%.2d:%.2d:%.2d", h, m, s, cs);
                break;
            }
            break;
        }
        case 4:
            if (v->m_set) {
                if (v->m_value != 0.0f)
                    sprintf(out, "True");
                else
                    sprintf(out, "False");
            } else
                sprintf(out, s_blank4);
            break;
        }
    }
}

#if !defined(_MSC_VER)
#include <stddef.h>
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(Network_Process, m_2c) + offsetof(C45AB20_Block, m_connection) == PMR_NETPROC_CONNECTION
              && offsetof(Network_Process, m_enabled) == PMR_NETPROC_SESSION && sizeof(((Network_Process*)0)->m_enabled) == sizeof(void*)
              && offsetof(Network_Process, m_matchMaker) == PMR_NETPROC_MATCHMAKER && offsetof(Network_Process, m_e4c) == PMR_NETPROC_SHUTDOWN
              && offsetof(Network_Process, m_messages) + offsetof(NetMessageLibBase, m_pairs) == PMR_NETPROC_MESSAGEPAIRS
              && sizeof(NetMessagePair) == PMR_SIZEOF_NetTypePair && offsetof(NetMessagePair, m_c) == PMR_NETTYPEPAIR_C
              && offsetof(Network_Process, m_24) == PMR_NETPROC_OWN
              && offsetof(Network_Process, m_2c) + offsetof(C45AB20_Block, m_platform) == PMR_NETPROC_PLATFORM
              && offsetof(Network_Process, m_2c) + offsetof(C45AB20_Block, m_engine) == PMR_NETPROC_ENGINE
              && offsetof(Network_Process, m_e34) == PMR_NETPROC_SIGNAL && offsetof(Network_Process, m_e48) == PMR_NETPROC_ADDED
              && offsetof(Network_Process, m_1984) == PMR_NETPROC_DISCONNECT && offsetof(Network_Process, m_name) == PMR_NETPROC_NAME,
              "Network_Process moved: update pmr/NetworkProcessView.h");
static_assert(offsetof(MatchMaker, m_10) == PMR_MATCHMAKER_ACTIVE && offsetof(MatchMaker, m_sessions) == PMR_MATCHMAKER_SESSIONS
              && offsetof(MatchMaker, m_count) == PMR_MATCHMAKER_COUNT && sizeof(MatchMaker) == PMR_SIZEOF_MatchMaker
              && sizeof(GameSession) == PMR_SIZEOF_GameSession, "MatchMaker moved: update pmr/NetworkProcessView.h");
#pragma clang diagnostic pop
PMR_VIEW_SIZE_CHECK(Network_Process, PMR_SIZEOF_Network_Process)
#endif

#if !defined(_MSC_VER)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(__builtin_offsetof(Triggers_Process, m_ctx) == PMR_TRIGGERS_THINGMGR
              && __builtin_offsetof(Triggers_Process, m_world) == PMR_TRIGGERS_WORLD
              && __builtin_offsetof(Triggers_Process, m_sink) == PMR_TRIGGERS_ACTMGR
              && __builtin_offsetof(Triggers_Process, m_list) == PMR_TRIGGERS_PLAYERS
              && __builtin_offsetof(Triggers_Process, m_slots) == PMR_TRIGGERS_TARGETS
              && __builtin_offsetof(Triggers_Process, m_kind) == PMR_TRIGGERS_NUMTARGETS, "Triggers_Process view (pmr/ViewSize.h)");
#pragma clang diagnostic pop
#endif
