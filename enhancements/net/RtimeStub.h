// "No network" replacement for Sony's RTIME / SCE-RT network SDK in the enhanced build.
//
// The enhanced build does not contain the Sony code. The game's
// own network layer stays as decompiled (src/lib4ad/sbinet*.cpp, NetStateManager and its states,
// the SBINET classes in src/PMR/agents/); only the SDK entry points it calls are defined here, as
// plain functions that report "no network available". No hook in the game sources is needed: the
// byte-identical build links the SDK bytes from the player's PMR.exe (rtime_blob.obj), the enhanced build links this file instead.
//
// The SDK code lies at 0x004D16C0-0x004ED6B0 and 0x004F3800-0x004F46D0 in PMR.exe. Every function
// the decomp declares in those ranges must be defined here under the name the decomp uses;
// enhancements/net/rtime_entry_points.py lists them from a decomp tree and checks that this file
// covers each one (names are still decomp stand-ins in places, so the check is re-run when they
// change). Behaviour, from the call sites:
//  - start-up, shutdown, parameter initialisers, callback registration, polling: succeed and do
//    nothing (the SDK "starts" with no network adapter), so the game's net objects can be built and
//    torn down as in the original;
//  - LAN search, hosting, joining, sending, object and entry creation: fail at once with the
//    SDK's error convention (non-zero; 0 = success at every call site), so the game's requests
//    complete with an error (NetOperation::Complete(-1) in the callers) instead of waiting;
//  - queries with out-parameters: zero / null results; SdkGetTime: a millisecond clock (the game
//    stamps LAN-search packets with it).
#pragma once

#include <cstdint>

namespace pmr { namespace enh { namespace net {

const int kSdkNoNetwork = -1;   // the error every failing entry point returns

// Calls into the stub since start (all entry points), and how many of them failed.
struct StubCounters
{
    unsigned calls = 0;
    unsigned failures = 0;
};
StubCounters GetStubCounters();

} } }
