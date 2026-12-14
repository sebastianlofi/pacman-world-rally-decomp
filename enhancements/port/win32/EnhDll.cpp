// pmr_enh.dll (Windows x86, MinGW gcc): the enhancements as one DLL for the clang-cl game build (with the
// hooks). The game's objects are MSVC-ABI (clang-cl, linked by MSVC 7.1 link.exe against
// libcmt); the enhancements need a C++17 library, which MinGW's libstdc++ gives. The two meet at C
// functions only:
//   pmr_enh_<Name>   every function of game/HookApi.h (list: game/HookApiExports.h), cdecl, exported here
//                    (dllexport); the game side's port/win32/HookBridge.cpp calls them.
//   FSOUND_*@N       the FMOD 3 replacement (audio/Fsound.h, __stdcall), exported by EnhDll.def
//   glu*@N           the GLU replacement (gfx/GluApi.cpp, __stdcall), exported by EnhDll.def
// No C runtime object crosses (no FILE*, no malloc / free pair, no C++ type): two C runtimes in one
// process are fine that way.
#include "game/HookApi.h"
#include "game/HookApiExports.h"

#define PMR_ENH_EXPORT_FN(ret, name, params, args) \
    extern "C" __declspec(dllexport) ret pmr_enh_##name params { return pmr::enh::hooks::name args; }

PMR_ENH_HOOK_LIST(PMR_ENH_EXPORT_FN)
