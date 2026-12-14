#include "pmr/types.h"
#include "pmr/State_Base.h"

struct C41BB40_E0 {}; struct C41BB40_E1 {}; struct C41BB40_E2 {}; struct C41BB40_E3 {};
struct C41BB40_E4 {}; struct C41BB40_E5 {}; struct C41BB40_E6 {};
#if !defined(_MSC_VER)
struct C41BB40_P08 { void* pad[2]; };
#endif
struct C41BB40_B08 { __w64 int m_0; void* pad[0x14 / 4]; };
struct C41BB40_B20 { __w64 int m_0; };
class C41BB40_Comp : public C41BB40_E0, public C41BB40_E1, public C41BB40_E2, public C41BB40_E3,
                     public C41BB40_E4, public C41BB40_E5, public C41BB40_E6,
#if !defined(_MSC_VER)
                     public C41BB40_P08,
#endif
                     public C41BB40_B08, public C41BB40_B20
{
};
struct S41DF40_Obj;
class ProcessManager { public: void ReleaseProcess(S41DF40_Obj* obj); void* pad[0x1C / 4]; };
class C41DF40 : public ProcessManager
{
public:
    C41BB40_Comp m_1c;
    void Release();
};

// FUNCTION: PMR 0x0041DF40
void C41DF40::Release()
{
    C41BB40_Comp* comp = &m_1c;
    C41BB40_E3* e = comp;
    C41BB40_B20* b = static_cast<C41BB40_Comp*>(e);
    S41DF40_Obj* obj = (S41DF40_Obj*)b->m_0;
    if (obj)
    {
        ReleaseProcess(obj);
        e = comp;
        b = static_cast<C41BB40_Comp*>(e);
        b->m_0 = 0;
    }
}

class State_Shutdown : public State_Base
{
public:
    State_Shutdown();
    virtual bool Initialize(StateManager* sm, State_Base* prev);
    virtual bool Heartbeat(StateManager* sm, char* done);
    virtual bool Shutdown(StateManager* sm, State_Base* next);
};

// FUNCTION: PMR 0x0041DF90 // PSP: State_Shutdown::State_Shutdown()
State_Shutdown::State_Shutdown() : State_Base(0x17E9FEF3, "Shutdown")
{
}

// FUNCTION: PMR 0x0041DFB0 // PSP: State_Shutdown::Initialize(StateManager*, State_Base*)
bool State_Shutdown::Initialize(StateManager* sm, State_Base* prev)
{
    return true;
}

// FUNCTION: PMR 0x0041DFC0 // PSP: State_Shutdown::Heartbeat(StateManager*, char*)
bool State_Shutdown::Heartbeat(StateManager* sm, char* done)
{
    return false;
}

// FUNCTION: PMR 0x0041DFD0 // PSP: State_Shutdown::Shutdown(StateManager*, State_Base*)
bool State_Shutdown::Shutdown(StateManager* sm, State_Base* next)
{
    return true;
}

#if !defined(_MSC_VER)
#include <stddef.h>
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(C41DF40, m_1c) == 0x38 && sizeof(C41BB40_Comp) == 2 * 0x24, "native process table view");
#pragma clang diagnostic pop
#endif
