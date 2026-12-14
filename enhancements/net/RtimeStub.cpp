// "No network" definitions of the RTIME SDK entry points the decompiled game calls (see
// net/RtimeStub.h). One function per name the decomp uses; the address comment is the entry point
// in PMR.exe (net/rtime_entry_points.py reads it). Parameter types are opaque here: these have C
// linkage (the two C++ ones use only built-in types), so only names and the cdecl ABI matter.
#include "net/RtimeStub.h"

#include <chrono>
#include <cstring>

namespace {

pmr::enh::net::StubCounters g_counters;

int Ok()
{
    g_counters.calls++;
    return 0;
}

int Fail()
{
    g_counters.calls++;
    g_counters.failures++;
    return pmr::enh::net::kSdkNoNetwork;
}

void Done()
{
    g_counters.calls++;
}

template <class T> void Zero(T* p)
{
    if (p)
        *p = T();
}

struct SessionId { uint32_t v[3]; };   // SdkSessionId (0x0C bytes)
struct Metric { float f; uint32_t u; };
struct BandwidthInfo { Metric m[4]; }; // SdkBandwidthInfo (0x20 bytes)

} // namespace

namespace pmr { namespace enh { namespace net {
StubCounters GetStubCounters()
{
    return g_counters;
}
} } }

extern "C" {

// ---- start-up and shutdown: succeed, nothing to do ----------------------------------------------
void SdkPlatformInit() { Done(); }                                         // 0x004E1D60
void SdkPreInit() { Done(); }                                              // 0x004E1B20
int SdkInitCoreParams(void*) { return Ok(); }                              // 0x004E2F90
int SdkCoreInit(void*) { return Ok(); }                                    // 0x004D72C0
int SdkInitThreadParams(void*) { return Ok(); }                            // 0x004D16F0
int SdkThreadInit(void*) { return Ok(); }                                  // 0x004D1740
int SdkInitAppParams(void*) { return Ok(); }                               // 0x004E2820
int SdkAppStart(void*, void*) { return Ok(); }                             // 0x004E2890
void SdkShutdown() { Done(); }                                             // 0x004E29A0
void SdkShutdown4D1950() { Done(); }                                       // 0x004D1950
int SdkSessionStartup() { return Fail(); }                                 // 0x004D16C0 (no session without a network)
void SdkSessionShutdown() { Done(); }                                      // 0x004E2DB0
void SdkPoll() { Done(); }                                                 // 0x004E2D80
void SdkFree4E2DE0(uint32_t) { Done(); }                                   // 0x004E2DE0

// ---- parameter initialisers (the caller fills the fields it needs) ------------------------------
int SdkInitCreateParams(void*) { return Ok(); }                            // 0x004D17F0
int SdkInitCloseParams(void*) { return Ok(); }                             // 0x004E2E20
int SdkInitSendParams(void*) { return Ok(); }                              // 0x004E2B00
int SdkInitEntryParams(void*) { return Ok(); }                             // 0x004E2B90
void SdkInitHostParams(void*) { Done(); }                                  // 0x004E5AE0
void SdkInitJoinParams(void*) { Done(); }                                  // 0x004E4900
void SdkSetDefaultLANFindParams(void*) { Done(); }                         // 0x004E76C0
void SdkInitGroup(void*) { Done(); }                                       // 0x004E7430
int SdkInitAppMessageParams(void*) { return Ok(); }                        // 0x004E2EC0

// ---- local bookkeeping: succeeds ----------------------------------------------------------------
int SdkGetTime(uint32_t* t)                                                // 0x004E2CC0
{
    using namespace std::chrono;
    if (t)
        *t = (uint32_t)duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
    return Ok();
}
int SdkRegisterCallback(uint32_t* id, void*)                               // 0x004E2AC0
{
    static uint32_t s_next = 0;
    if (id)
        *id = s_next++;
    return Ok();
}
int SdkSetHostCallback(int, void*, void*) { return Ok(); }                 // 0x004E7620
void SdkSetLocalName(const char*, int) { Done(); }                         // 0x004E2F30
void SdkSetCallbacks(uint32_t, void*, void*, void*) { Done(); }            // 0x004D1A40
void SdkSetCallbacks4D1A40(uint32_t, void*, void*, void*) { Done(); }      // 0x004D1A40
int SdkGetBandwidthInfo(void* info)                                        // 0x004E2A80
{
    Zero((BandwidthInfo*)info);
    return Ok();
}
int SdkClose(void*) { return Ok(); }                                       // 0x004E2E40

// ---- network operations: no network ------------------------------------------------------------
int SdkLANFind(void*) { return Fail(); }                                   // 0x004E7670
int SdkHostSession(void*, void* id)                                        // 0x004E2BC0
{
    // HostSession completes its request with an error when the call fails with a non-zero id word.
    if (id) {
        Zero((SessionId*)id);
        ((SessionId*)id)->v[0] = 1;
    }
    return Fail();
}
int SdkJoinSession(void*, void* id)                                        // 0x004E2B30
{
    if (id) {
        Zero((SessionId*)id);
        ((SessionId*)id)->v[0] = 1;
    }
    return Fail();
}
int SdkCreateEntry(void*, void*) { return Fail(); }                        // 0x004E2E80
int SdkCreate(void*, void*) { return Fail(); }                             // 0x004D1810
int SdkCreateObject(uint32_t* handle, int, int, int, int, unsigned int, int, const void*, const char*, uint32_t)   // 0x004D1850
{
    if (handle)
        *handle = 0;
    return Fail();
}
int SdkSend(void*) { return Fail(); }                                      // 0x004E2B20
int SdkSend4E2A30(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t) { return Fail(); }   // 0x004E2A30
int SdkSendTo(int* result, uint32_t, uint32_t, uint32_t, uint32_t, void*)  // 0x004D17A0
{
    if (result)
        *result = 0;
    return Fail();
}
int SdkSendAppMessage(void*, void*) { return Fail(); }                     // 0x004E2EF0
int SdkBegin4D1A90(uint32_t* out, uint32_t)                                // 0x004D1A90
{
    if (out)
        *out = 0;
    return Fail();
}
int SdkGetPeerAddr4E2C20(uint32_t* out, uint32_t, uint32_t)               // 0x004E2C20
{
    if (out)
        *out = 0;
    return Fail();
}
int SdkGetHostId4E2C80(uint32_t* id, uint32_t)                             // 0x004E2C80
{
    if (id)
        *id = 0;
    return Fail();
}
void SdkGetLocalId4E2CE0(uint32_t, uint32_t* id)                           // 0x004E2CE0
{
    Done();
    if (id)
        *id = 0;
}
int SdkGetSessionInfo4E74F0(uint32_t, void*) { return Fail(); }            // 0x004E74F0
int SdkGetPlayers4E7580(uint32_t, void*) { return Fail(); }                // 0x004E7580

// ---- object and connection lookups: nothing exists -----------------------------------------------
int SdkGetObjectData(uint8_t** data, uint32_t)                             // 0x004D18C0
{
    if (data)
        *data = nullptr;
    return Fail();
}
void SdkFindConn4D18C0(void** out, uint32_t)                               // 0x004D18C0
{
    Done();
    if (out)
        *out = nullptr;
}
void SdkCreateConn4D18C0(void** out, uint32_t)                             // 0x004D18C0
{
    Done();
    if (out)
        *out = nullptr;
}

// ---- the same entry points under the decomp's later names (lib4ad/sbinet_object.cpp, sbinet_session.cpp) --
void SdkGetNetObject(void** out, uint32_t)                                 // 0x004D18C0
{
    Done();
    if (out)
        *out = nullptr;
}
void SdkDestroyNetObject(uint32_t) { Done(); }                             // 0x004D1910
int SdkLockNetObject(uint32_t) { return Fail(); }                          // 0x004D1980 (0 = request sent)
void SdkLeaveSession() { Done(); }                                         // 0x004D1950
void SdkFreeConnection(uint32_t) { Done(); }                               // 0x004E2DE0
int SdkGetSessionMaster(int* out, uint32_t)                                // 0x004D1A90
{
    if (out)
        *out = 0;
    return Fail();
}
void SdkInitLatencyMetricsData(void*) { Done(); }                          // 0x004E8380
void SdkGetLatencyMetrics(void*) { Done(); }                               // 0x004E83B0 (no callback)
int SdkGetClientList(uint32_t, void*) { return Fail(); }                   // 0x004E7580
int SdkGetPeerRecord(uint32_t* out, uint32_t, int)                         // 0x004E2C20
{
    if (out)
        *out = 0;
    return Fail();
}

} // extern "C"

// ---- C++ linkage in the decomp (built-in parameter types only) ----------------------------------
int CloseHandle4D1A00(int* result, unsigned int, unsigned int)             // 0x004D1A00
{
    if (result)
        *result = 0;
    return Ok();
}
void Free4D19C0(void*) { Done(); }                                         // 0x004D19C0
void SdkUnlockNetObject(unsigned int) { Done(); }                         // 0x004D19C0
