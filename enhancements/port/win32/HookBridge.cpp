// Game side of pmr_enh.dll (port/win32/EnhDll.cpp), compiled with clang-cl like the game's objects:
// defines every pmr::enh::hooks function of game/HookApi.h with the MSVC ABI (the names the hook
// patches' calls reference) and forwards it to the DLL's C export pmr_enh_<Name>. Linked by
// winlink.py together with pmr_enh.lib (import library of the DLL).
#include "game/HookApi.h"
#include "game/HookApiExports.h"

#define PMR_ENH_IMPORT_FN(ret, name, params, args) extern "C" __declspec(dllimport) ret pmr_enh_##name params;
PMR_ENH_HOOK_LIST(PMR_ENH_IMPORT_FN)

namespace pmr { namespace enh { namespace hooks {
#define PMR_ENH_BRIDGE_FN(ret, name, params, args) ret name params { return ::pmr_enh_##name args; }
PMR_ENH_HOOK_LIST(PMR_ENH_BRIDGE_FN)
} } }
