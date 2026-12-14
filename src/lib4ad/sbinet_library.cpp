#include "lib4ad/sbinet_library.hh"
#include <new>
#include <string.h>
#include <utility>

void DebugPrintf(const char* fmt, ...);

namespace sbi {
// GLOBAL: PMR 0x0081EAEC
template <class T> typename ExplicitSingleton<T>::Storage ExplicitSingleton<T>::s_storage;
}

// FUNCTION: PMR 0x004AEA00 sym=?GetName@HostInfo@@
// FUNCTION: PMR 0x004AEB90 sym=?GetHostInfo@NetSystem@@UAEPAVHostInfo@@XZ
// FUNCTION: PMR 0x004AEBE0 sym=?GetEngine@NetSystem@@

// FUNCTION: PMR 0x004AEAE0
// FUNCLET: PMR 0x004AEB22 parent=?Destroy@EngineHolder@@
void EngineHolder::Destroy(sbi::net::Engine* e)
{
    if (m_owner) {}
    try {
        e->~Engine();
    } catch (...) {
        throw;
    }
}

// FUNCTION: PMR 0x004AEB30
NetSystem::~NetSystem() {}

// FUNCTION: PMR 0x004AEBA0 sym=?Free@NetSystem@@UAEXPAUEngine@net@sbi@@@Z
void NetSystem::Free(sbi::net::Engine* e)
{
    if (m_engines.m_engine == e) {
        m_engines.Reset();
    } else {
        DebugPrintf("SBINET: attempted to free invalid engine");
    }
}

// FUNCTION: PMR 0x004AEBF0
NetSystem::NetSystem()
{

}

// FUNCTION: PMR 0x004AEA10
NetSystem* GetNetSystem()
{
    return sbi::ExplicitSingleton<NetSystem>::s_storage.m_created ? &sbi::ExplicitSingleton<NetSystem>::Object() : 0;
}

// FUNCTION: PMR 0x004AEA20
void NetShutdown()
{
    if (sbi::ExplicitSingleton<NetSystem>::s_storage.m_created)
        sbi::ExplicitSingleton<NetSystem>::Object().~NetSystem();
}

// FUNCTION: PMR 0x004AEC40
void NetStartup()
{
    if (sbi::ExplicitSingleton<NetSystem>::s_storage.m_created)
        sbi::ExplicitSingleton<NetSystem>::Object().~NetSystem();
    new (&sbi::ExplicitSingleton<NetSystem>::Object()) NetSystem;
    sbi::ExplicitSingleton<NetSystem>::s_storage.m_created = true;
}

// FUNCTION: PMR 0x004AEA40
NetSystem* NetInit()
{
    NetStartup();
    return GetNetSystem();
}

// FUNCTION: PMR 0x004AEA60
NetAddr18 NetSystem::GetAddress(const SdkAddr* a)
{
    SdkAddr tmp = *a;
    NetAddr18 r = {0};
    memcpy(&r, tmp.m_ip, 16);
    return r;
}

struct SdkAppParams {
    u32 m_0[3];
    u32 m_c;
    char m_name[0x50];
    u32 m_60;
    u32 m_64[2];
};
struct SdkAppInfo {
    char m_0[0x18];
};
extern "C" void SdkPreInit();
extern "C" int SdkInitAppParams(SdkAppParams* p);
extern "C" int SdkAppStart(SdkAppParams* p, SdkAppInfo* info);

// FUNCTION: PMR 0x004AED60
inline NetLocalName::NetLocalName()
{
    StartSdk();
    SdkPreInit();
    SdkAppParams p;
    SdkInitAppParams(&p);
    p.m_c = 0;
    p.m_60 = 2;
    strcpy(p.m_name, "SBINET");
    SdkAppInfo info;
    SdkAppStart(&p, &info);
}

struct NetRegistryRequest;
struct ClientMetric;
struct sbi::net::impl::Engine : sbi::net::Engine {
    Engine();
    virtual ~Engine();
    virtual void Heartbeat();
    virtual NetRegistryRequest* CreateHostConnection(const char* name, int maxPlayers, NetRegistryRequest* req);
    virtual NetRegistryRequest* CreateConnection(NetPeerAddr addr, int maxPlayers, NetRegistryRequest* req);
#if defined(_MSC_VER)
    virtual void Free(sbi::net::impl::Connection* r);
    virtual int Free(sbi::net::impl::Registration* r);
    virtual void Free(sbi::net::impl::LobbyService* l);
#else
    virtual void Free(sbi::net::impl::LobbyService* l);
    virtual int Free(sbi::net::impl::Registration* r);
    virtual void Free(sbi::net::impl::Connection* r);
#endif
    virtual sbi::net::impl::Registration* CreateRegistration(const char* name, unsigned int id);
    virtual int CreateMessageType();
    virtual void GetBandwidthInfo(ClientMetric& a, ClientMetric& b, ClientMetric& c, ClientMetric& d);
    virtual bool StartService(sbi::net::NetworkService* s);
    virtual void StopService(sbi::net::NetworkService* s);
    virtual sbi::net::impl::LobbyService* CreateLobbyService();
    u8 m_4[PMR_SIZEOF_SbinetEngine - sizeof(void*)];
};

// FUNCTION: PMR 0x004AEE50 sym=??1NetHostEngine@@UAE@XZ
// FUNCTION: PMR 0x004AEE30 sym=??_GNetHostEngine@@UAEPAXI@Z
// FUNCTION: PMR 0x004AEE20 sym=??1NetLocalName@@QAE@XZ
struct NetHostEngine : NetLocalName, sbi::net::impl::Engine {
    __forceinline NetHostEngine() {}
};

template <class T> T* ConstructAt(void* mem)
{
    T* p = (T*)mem;
    if (p) {
        try {
            new (p) T;
        } catch (...) {
            throw;
        }
    }
    return p;
}

struct ConstructGuard {
    void* m_p;
    ConstructGuard() : m_p(0) {}
    ~ConstructGuard() {}
};

template <class T> EngineHolder MakeEngineAt(void* mem)
{
    ConstructGuard g;
    T* p = ConstructAt<T>(mem);
    return EngineHolder(mem, p);
}
// FUNCTION: PMR 0x004AECB0 sym=??$MakeEngineAt@UNetHostEngine@@@@YA?AUEngineHolder@@PAX@Z
// FUNCTION: PMR 0x004AECE0 sym=??$ConstructAt@UNetHostEngine@@@@YAPAUNetHostEngine@@PAX@Z
// FUNCLET: PMR 0x004AED48 parent=??$ConstructAt@UNetHostEngine@@

// FUNCTION: PMR 0x004AEC70
sbi::net::Engine* NetSystem::CreateEngine()
{
    if (!m_engines.m_engine)
        m_engines = MakeEngineAt<NetHostEngine>(m_194);
    return m_engines.m_engine;
}

struct SdkCoreParams {
    u32 m_0;
    u32 m_4;
    u32 m_8;
    u32 m_c;
};
struct SdkThreadParams {
    u32 m_0[5];
};
extern "C" void SdkPlatformInit();
extern "C" int SdkInitCoreParams(SdkCoreParams* p);
extern "C" int SdkCoreInit(SdkCoreParams* p);
extern "C" int SdkInitThreadParams(SdkThreadParams* p);
extern "C" int SdkThreadInit(SdkThreadParams* p);

// FUNCTION: PMR 0x004AEDE0
inline void NetLocalName::StartSdk()
{
    try {
        SdkPlatformInit();
        SdkCoreParams core;
        SdkInitCoreParams(&core);
        core.m_8 = 1;
        SdkCoreInit(&core);
        SdkThreadParams thread;
        SdkInitThreadParams(&thread);
        SdkThreadInit(&thread);
    } catch (...) {
        throw;
    }
}

// FUNCTION: PMR 0x004AEE90 sym=??4EngineHolder@@QAEAAU0@U0@@Z // STANDIN: __declspec(noinline), dead owner read in EngineHolder::Destroy
__declspec(noinline) inline EngineHolder& EngineHolder::operator=(EngineHolder o)
{
    std::swap(o.m_engine, m_engine);
    std::swap(o.m_owner, m_owner);
    return *this;
}

#if !defined(_MSC_VER)
static_assert(sizeof(NetHostEngine) <= sizeof(((NetSystem*)0)->m_194) && alignof(NetHostEngine) <= 8
              && __builtin_offsetof(NetSystem, m_194) % alignof(NetHostEngine) == 0,
              "NetSystem::m_194 holds the in-place NetHostEngine (lib4ad/sbinet_library.hh)");
static_assert(sizeof(sbi::ExplicitSingleton<NetSystem>::Storage::m_bytes) >= sizeof(NetSystem)
              && alignof(sbi::ExplicitSingleton<NetSystem>::Storage) >= alignof(NetSystem),
              "NetStartup builds NetSystem in ExplicitSingleton's storage");
#endif
