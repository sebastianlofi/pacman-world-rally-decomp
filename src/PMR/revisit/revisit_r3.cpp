#include "pmr/types.h"

class C47C1D0
{
public:
    u8 pad0[0x1C];
    bool m_valid;
    void Func_47C1D0(const char* text);
};
extern C47C1D0 g_80DB40;
namespace sbi { class CmdLine { public: static CmdLine* s_pInstance; }; }
// GLOBAL: PMR 0x0080DB3C
sbi::CmdLine* sbi::CmdLine::s_pInstance;

__declspec(noinline) void Set_47C560(const char* const* p);

#if defined(_MSC_VER) && !defined(__clang__)
void Set_47C560(const char* const* p)
{
    g_80DB40.Func_47C1D0(*p);
    g_80DB40.m_valid = true;
}
#endif

// FUNCTION: PMR 0x0047C580
C47C1D0* SetCommandLine_47C580(const char* v)
{
    Set_47C560(&v);
    return ((C47C1D0*&)sbi::CmdLine::s_pInstance) = g_80DB40.m_valid ? &g_80DB40 : 0;
}
