#ifndef LIB4AD_SBINET_LIBRARY_HH
#define LIB4AD_SBINET_LIBRARY_HH

#include "lib4ad/sbinet.hh"
#include "pmr/ViewSize.h"

#if defined(_MSC_VER)
extern "C" {
__declspec(dllimport) int __stdcall WSAStartup(u16 version, void* data);
__declspec(dllimport) int __stdcall WSACleanup();
__declspec(dllimport) int __stdcall gethostname(char* name, int len);
}
#else
#include <unistd.h>
extern "C" int WSAStartup(u16 version, void* data);
extern "C" int WSACleanup();
#endif

struct NetAddr18 {
    u8 m_bytes[0x18];
};

struct WinsockData {
    u8 m_bytes[0x190];
};

struct WinsockInit {
    WinsockData m_wsa;
    WinsockInit() { WSAStartup(0x202, &m_wsa); }
    ~WinsockInit() { WSACleanup(); }
};

class HostInfo {
public:
    HostInfo()
    {
        m_name[0] = 0;
        gethostname(m_name, 0x80);
    }
    virtual char* GetName() { return m_name; }
    char m_name[0x80];
};

namespace sbi { namespace net { class AdhocPlatform; } }
class NetSystem : public WinsockInit {
public:
    NetSystem();
    ~NetSystem();
    virtual sbi::net::AdhocPlatform* CreateAdhocPlatform(const char* name) { return 0; }
#if defined(_MSC_VER)
    virtual void Free(sbi::net::AdhocPlatform* platform) {}
    virtual void Free(sbi::net::Engine* e);
#else
    virtual void Free(sbi::net::Engine* e);
    virtual void Free(sbi::net::AdhocPlatform* platform) {}
#endif
    virtual HostInfo* GetHostInfo() { return &m_host; }
    virtual sbi::net::Engine* CreateEngine();
#if defined(_MSC_VER)
    virtual void SetMemoryCallbacks(u32 a, u32 b, u32 c);
#else
    virtual void SetMemoryCallbacks(__w64 unsigned int a, __w64 unsigned int b, __w64 unsigned int c);
#endif
    virtual struct NetAddr18 GetAddress(const struct SdkAddr* a);
    virtual sbi::net::Engine* GetEngine() { return m_engines.m_engine; }

    u8 m_194[PMR_VIEW_SIZE(0x5CC - 0x194, PMR_SIZEOF_SbinetEngine + 0x10)];
    EngineHolder m_engines;
    HostInfo m_host;
};

namespace sbi {
template <class T> class ExplicitSingleton
{
public:
    struct Storage
    {
#if defined(_MSC_VER)
        union { u8 m_bytes[sizeof(T)]; u32 m_align; };
#else
        union { alignas(T) u8 m_bytes[sizeof(T)]; u32 m_align; };
#endif
        bool m_created;
    };
    static Storage s_storage;
    static T& Object() { return *(T*)s_storage.m_bytes; }
};
}
#if defined(_MSC_VER) || PMR_LAYOUT32
typedef char NetSystemSize[sizeof(NetSystem) == 0x658 ? 1 : -1];
#endif

#endif
