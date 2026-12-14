// C++ exception-handling bridge for the clang-cl Windows x86 bring-up build (winlink.py).
//
// clang-cl's objects name `__CxxFrameHandler3` as the frame handler of every function with an EH
// state, with FuncInfo records of version 3 (magic 0x19930522, the VC 8+ layout: version 2 plus an
// EHFlags word). The MSVC 7.1 C runtime this build links (libcmt, the original's) has only
// `__CxxFrameHandler`, which accepts versions 1 and 2 and treats anything newer as an inconsistency
// (terminate). Version 3 only appends a field, so the bridge hands the old handler a copy of the
// record with the version-2 magic. The handler gets the record in EAX and its arguments on the stack,
// which the naked entry leaves untouched.

extern "C" int __cdecl __CxxFrameHandler(void*, void*, void*, void*);   // FuncInfo* in EAX

namespace {

const unsigned kMagicV2 = 0x19930521;
const unsigned kMagicV3 = 0x19930522;
const int kWords = 8;          // magic .. pESTypeList: the version-2 record
const int kSlots = 4096;

struct Clone { const unsigned* from; unsigned rec[kWords]; };
Clone g_clones[kSlots];
volatile long g_used;

extern "C" __declspec(dllimport) long __stdcall InterlockedIncrement(volatile long*);

} // namespace

extern "C" const unsigned* __cdecl PmrEhFuncInfoV2(const unsigned* fi)
{
    if (!fi || fi[0] != kMagicV3)
        return fi;
    long n = g_used;
    for (long i = 0; i < n && i < kSlots; ++i)
        if (g_clones[i].from == fi)
            return g_clones[i].rec;
    long i = InterlockedIncrement(&g_used) - 1;
    if (i >= kSlots)
        return fi;   // table full: the old handler terminates, as without the bridge
    for (int k = 0; k < kWords; ++k)
        g_clones[i].rec[k] = fi[k];
    g_clones[i].rec[0] = kMagicV2;
    g_clones[i].from = fi;
    return g_clones[i].rec;
}

extern "C" __declspec(naked) void __CxxFrameHandler3()
{
    __asm {
        push eax
        call PmrEhFuncInfoV2
        add esp, 4
        jmp __CxxFrameHandler
    }
}
