#include "lib4ad/sbinet.hh"
#include "pmr/NetTrace.h"
#include <string.h>

unsigned int strlcpy(char* dst, const char* src, unsigned int size) throw();
extern "C" int SdkGetTime(u32* t);

#if defined(_MSC_VER)
extern "C" __declspec(dllimport) u16 __stdcall htons(u16 v);
extern "C" __declspec(dllimport) u16 __stdcall ntohs(u16 v);
#else
#include <arpa/inet.h>
#endif

namespace sbi { namespace net {
struct EndPoint
{
    u8 m_bytes[0x20];
};
class GameSession
{
public:
    virtual ~GameSession() {}
    virtual EndPoint GetEndPoint() const = 0;
    virtual const char* GetName() const = 0;
    virtual u32 GetLevel() const = 0;
    virtual u32 GetGameType() const = 0;
    virtual u32 GetJoinedPlayers() const = 0;
    virtual u32 GetMaxPlayers() const = 0;
    virtual const u8* GetData() const = 0;
    virtual u8 GetDataCount() const = 0;
    virtual int GetLatency() const = 0;
};
class LobbySlot
{
public:
    virtual ~LobbySlot() {}
    virtual void OnGameSessionFound(const GameSession& session) = 0;
};
} }

template <class I, class Slot> sbi::net::impl::SingleSlotSignal<I, Slot>::~SingleSlotSignal()
{
    if (m_target)
        m_target->Release();
}

struct sbi::net::impl::GameSession : sbi::net::GameSession {
    GameSession(sbi::net::EndPoint from, const char* name, u32 a, u32 b, u32 c, u32 d, const u8* data, u8 size,
                int time);
    virtual sbi::net::EndPoint GetEndPoint() const { return m_from; }
    virtual const char* GetName() const { return m_name; }
    virtual u32 GetLevel() const { return m_44; }
    virtual u32 GetGameType() const { return m_48; }
    virtual u32 GetJoinedPlayers() const { return m_4c; }
    virtual u32 GetMaxPlayers() const { return m_50; }
    virtual const u8* GetData() const { return m_data; }
    virtual u8 GetDataCount() const { return m_size; }
    virtual int GetLatency() const { return m_time; }
    sbi::net::EndPoint m_from;
    char m_name[0x20];
    u32 m_44;
    u32 m_48;
    u32 m_4c;
    u32 m_50;
    u8 m_size;
    const u8* m_data;
    int m_time;
};

inline void sbi::net::impl::LobbySignal::EmitGameSessionFound(const sbi::net::GameSession& session)
{
    if (GetSlot())
        GetSlot()->OnGameSessionFound(session);
}

// FUNCTION: PMR 0x004B08A0
inline sbi::net::EndPoint ToPeerAddr(const SdkAddr* a)
{
    sbi::net::EndPoint r = {0};
    memcpy(&r, a, sizeof(SdkAddr));
    return r;
}

struct SdkPacket {
    u8 m_0[0x24];
    SdkAddr m_from;
    u8 m_3c[0x8c - 0x3c];
    char m_name[0x20];
    u32 m_size;
    const u8* m_data;
};
struct SdkLANFindParams {
    u32 m_0;
    u32 m_4;
    u32 m_8;
    u32 m_size;
    const void* m_data;
    u32 m_14;
    void (*m_callback)(SdkPacket* pkt);
    u32 m_1c;
};
extern "C" void SdkSetDefaultLANFindParams(SdkLANFindParams* p);
extern "C" int SdkLANFind(SdkLANFindParams* p);
// LAN find exchange (SDK NetLANFindExchangeCallbackInArgs / OutArgs): another machine's search
// query and this host's reply.
struct SdkFindExchangeIn {
    u8 m_0[0xAC];
    u32 m_size;
    const void* m_data;
};
struct SdkFindExchangeOut {
    u32 m_reply;
    u32 m_size;
    void* m_data;
};

static inline u16 ReadU16(const u8*& p, u32& left)
{
    u16 raw;
    memcpy(&raw, p, 2);
    u16 v = htons(raw);
    left -= 2;
    p += 2;
    return v;
}

// GLOBAL: PMR 0x0081F148
sbi::net::impl::LobbyService* sbi::net::impl::LobbyService::s_pInstance;

// FUNCTION: PMR 0x004B0DD0
sbi::net::impl::LobbyService::LobbyService()
{
    m_140 = false;
    m_164 = 0;
    m_168 = 0;
    m_174 = 0;
    m_name[0] = 0;
    s_pInstance = this;
    NetTrace("SBINET: enabling lan exchange\n");
    SdkSetHostCallback(1, (void (*)())LANFindExchangeCallback, 0);
}

// FUNCTION: PMR 0x004B0D50
void sbi::net::impl::LobbyService::Search()
{
    SdkLANFindParams params;
    SdkSetDefaultLANFindParams(&params);
    params.m_4 = 0;
    params.m_8 = 0;
    params.m_callback = LANFindCallback;
    u32 time = 0;
    SdkGetTime(&time);
    char data[300];
    memcpy(data, &time, 4);
    params.m_size = 4;
    params.m_data = data;
    NetTrace("SBINET: sending lan find packet\n");
    int error = SdkLANFind(&params);
    if (error)
        NetTrace("SBINET: NetLANFind failed: %i\n", error);
}

// FUNCTION: PMR 0x004B0BB0
void sbi::net::impl::LobbyService::LANFindCallback(SdkPacket* pkt)
{
    if (!s_pInstance)
        return;
    NetTrace("SBINET: received lan find response\n");
    u32 left = pkt->m_size;
    const u8* p = pkt->m_data;
    u16 a, b, c, d;
    if (left < 2)
        return;
    a = ReadU16(p, left);
    if (left < 2)
        return;
    b = ReadU16(p, left);
    if (left < 2)
        return;
    c = ReadU16(p, left);
    if (left < 2)
        return;
    d = ReadU16(p, left);
    if (left < 4)
        return;
    u32 sent = *(const u32*)p;
    p += 4;
    left -= 4;
    int age;
    {
        u32 now = 0;
        SdkGetTime(&now);
        age = now - sent;
    }
    if (left < 1)
        return;
    s8 len = *p;
    left -= 1;
    p += 1;
    if ((int)left < len)
        return;
    sbi::net::impl::GameSession e(ToPeerAddr(&pkt->m_from), pkt->m_name, a, b, c, d, p, len, age);
    s_pInstance->GetSignal()->EmitGameSessionFound(e);
}

// FUNCTION: PMR 0x004B09B0
void sbi::net::impl::LobbyService::LANFindExchangeCallback(const SdkFindExchangeIn* in, SdkFindExchangeOut* out)
{
    out->m_reply = 0;
    NetTrace("SBINET: received lan find packet\n");
    sbi::net::impl::LobbyService* host = s_pInstance;
    if (host && host->m_140) {
        NetTrace("SBINET: responding to lan find packet\n");
        u8* p = host->m_14;
        u16 level = ntohs((u16)host->m_164);
        u16 gameType = ntohs((u16)host->m_168);
        u16 joined = ntohs((u16)host->m_16c);
        u16 maxPlayers = ntohs((u16)host->m_170);
        u32 cookie = 0;
        if (in->m_size >= 4)
            memcpy(&cookie, in->m_data, 4);
        u8 size = (u8)host->m_174;
        memcpy(p, &level, 2);
        p += 2;
        memcpy(p, &gameType, 2);
        p += 2;
        memcpy(p, &joined, 2);
        p += 2;
        memcpy(p, &maxPlayers, 2);
        p += 2;
        memcpy(p, &cookie, 4);
        p += 4;
        memcpy(p, &size, 1);
#if defined(_MSC_VER) && !defined(__clang__)
        out->m_size = p + 1 - host->m_14;
#else
        out->m_size = (u32)(p + 1 - host->m_14);
#endif
        out->m_data = host->m_14;
        out->m_reply = 1;
    }
}

// FUNCTION: PMR 0x004B0A90
unsigned int sbi::net::impl::LobbyService::SetData(const char* data, unsigned int size)
{
    if (size >= sizeof(m_data))
        size = sizeof(m_data) - 1;
    m_174 = size;
    m_data[0] = (u8)size;
    memcpy(m_data, data, size);
    return size;
}

// FUNCTION: PMR 0x004B0AD0
sbi::net::impl::GameSession::GameSession(sbi::net::EndPoint from, const char* name, u32 a, u32 b, u32 c, u32 d,
                                         const u8* data, u8 size, int time)
    : m_from(from)
{
    strlcpy(m_name, name, sizeof(m_name));
    m_44 = a;
    m_48 = b;
    m_4c = c;
    m_50 = d;
    m_data = data;
    m_size = size;
    m_time = time;
}

// FUNCTION: PMR 0x004B0B40
sbi::net::impl::LobbyService::~LobbyService()
{
    s_pInstance = 0;
    SdkSetHostCallback(0, 0, 0);
}

// FUNCTION: PMR 0x004B0FC0
void sbi::net::impl::LobbyService::SetName(const char* name)
{
    strlcpy(m_name, name, sizeof(m_name));
}

// FUNCTION: PMR 0x004B0880 sym=??_GNetworkService@net@sbi@@UAEPAXI@Z
// FUNCTION: PMR 0x004B0930 sym=??1LobbySignal@net@sbi@@UAE@XZ
// FUNCTION: PMR 0x004B0940 sym=??_GLobbySignal@net@sbi@@UAEPAXI@Z
// FUNCTION: PMR 0x004B0960 sym=??1GameSession@net@sbi@@UAE@XZ
// FUNCTION: PMR 0x004B0970 sym=??1LobbyService@net@sbi@@UAE@XZ
// FUNCTION: PMR 0x004B09A0 sym=?Heartbeat@LobbyService@impl@net@sbi@@UAEXXZ
// FUNCTION: PMR 0x004B0E40 sym=??1?$SingleSlotSignal@ULobbySignal@net@sbi@@VLobbySlot@23@@impl@net@sbi@@UAE@XZ
// FUNCTION: PMR 0x004B0EA0 sym=??_G?$SingleSlotSignal@ULobbySignal@net@sbi@@VLobbySlot@23@@impl@net@sbi@@UAEPAXI@Z
// FUNCTION: PMR 0x004B0EC0 sym=??_E?$SingleSlotSignal@ULobbySignal@net@sbi@@VLobbySlot@23@@impl@net@sbi@@W3AEPAXI@Z
// FUNCTION: PMR 0x004B0ED0 sym=?EmitGameSessionFound@LobbySignal@impl@net@sbi@@QAEXABVGameSession@34@@Z
// FUNCTION: PMR 0x004B0F10 sym=?GetLevel@GameSession@impl@net@sbi@@UBEIXZ
// FUNCTION: PMR 0x004B0F20 sym=?GetGameType@GameSession@impl@net@sbi@@UBEIXZ
// FUNCTION: PMR 0x004B0F30 sym=?GetMaxPlayers@GameSession@impl@net@sbi@@UBEIXZ
// FUNCTION: PMR 0x004B0F40 sym=?GetDataCount@GameSession@impl@net@sbi@@UBEEXZ
// FUNCTION: PMR 0x004B0F50 sym=?GetData@GameSession@impl@net@sbi@@UBEPBEXZ
// FUNCTION: PMR 0x004B0F60 sym=?GetLatency@GameSession@impl@net@sbi@@UBEHXZ
// FUNCTION: PMR 0x004B0F70 sym=??_GGameSession@impl@net@sbi@@UAEPAXI@Z
// FUNCTION: PMR 0x004B0F90 sym=??1LobbySignal@impl@net@sbi@@UAE@XZ
// FUNCTION: PMR 0x004B0FA0 sym=?OnStart@LobbyService@impl@net@sbi@@
// FUNCTION: PMR 0x004B0FB0 sym=?ToggleReporting@LobbyService@impl@net@sbi@@UAEX_N@Z
// FUNCTION: PMR 0x004B0FE0 sym=?SetLevel@LobbyService@impl@net@sbi@@UAEXH@Z
// FUNCTION: PMR 0x004B0FF0 sym=?SetGameType@LobbyService@impl@net@sbi@@UAEXH@Z
// FUNCTION: PMR 0x004B1000 sym=?SetJoinedPlayers@LobbyService@impl@net@sbi@@UAEXH@Z
// FUNCTION: PMR 0x004B1010 sym=?SetMaxPlayers@LobbyService@impl@net@sbi@@UAEXH@Z
// FUNCTION: PMR 0x004B1020 sym=??_ELobbyService@impl@net@sbi@@W3AEPAXI@Z
// FUNCTION: PMR 0x004B1030 sym=??_GLobbyService@impl@net@sbi@@UAEPAXI@Z
// FUNCTION: PMR 0x004B1050 sym=??_ELobbySignal@impl@net@sbi@@W3AEPAXI@Z
// FUNCTION: PMR 0x004B1060 sym=??_GLobbySignal@impl@net@sbi@@UAEPAXI@Z
