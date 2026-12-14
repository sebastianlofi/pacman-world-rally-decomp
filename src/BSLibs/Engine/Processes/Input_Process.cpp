#include "pmr/types.h"
#include "pmr/Input_Process.h"
#include "pmr/GameSettings_Process_Game.h"

class ProcessManager;
class Process_Serializer;
struct WGX_TileQuadrant;

namespace IO {
class InputManager
{
public:
    virtual ~InputManager();
    virtual bool Create_() = 0;
    virtual void Heartbeat();
    u8 pad4[0xC];
    void (*m_deviceAttached)(InputSetID set, u32 index);
    void (*m_deviceDetached)(InputSetID set, u32 index);
};
}

// FUNCTION: PMR 0x0046AA20 // PSP: Input_Process::ProcessAdded(ProcessManager*, Process_Base*)
void Input_Process::ProcessAdded(ProcessManager* mgr, Process_Base* p)
{
    if (p == this)
        m_active = 1;
}

// FUNCTION: PMR 0x0046AA30 // PSP: Input_Process::ProcessRemoved(ProcessManager*, Process_Base*)
void Input_Process::ProcessRemoved(ProcessManager* mgr, Process_Base* p)
{
    if (p == this)
        m_active = 0;
}

// FUNCTION: PMR 0x0046AA40 // PSP: Input_Process::Shutdown(ProcessManager*)
bool Input_Process::Shutdown(ProcessManager* mgr)
{
    return true;
}

// FUNCTION: PMR 0x0046AA50 // PSP: Input_Process::Startup(ProcessManager*)
bool Input_Process::Startup(ProcessManager* mgr)
{
    return true;
}

// FUNCTION: PMR 0x0046AA60 // PSP: Input_Process::Input_Process()
Input_Process::Input_Process() : Process_Base(0x1299ADAB, "Input") {}

// FUNCTION: PMR 0x0046AA90 // PSP: Input_Process::Destroy()
void Input_Process::Destroy()
{
    if (Singleton<IO::InputManager>::pSingleton)
        delete Singleton<IO::InputManager>::pSingleton;
}

// FUNCTION: PMR 0x0046AAB0 // PSP: Input_Process::Heartbeat(ProcessManager*)
void Input_Process::Heartbeat(ProcessManager* mgr)
{
    if (m_active)
        Singleton<IO::InputManager>::pSingleton->Heartbeat();
}

// FUNCTION: PMR 0x0046AAD0 // PSP: static Input_Process::DeviceAttachedCallback(IO::InputSetID, unsigned int)
void Input_Process::DeviceAttachedCallback(IO::InputSetID set, u32 index)
{
    Singleton<GameSettings_Process>::pSingleton->DeviceAttached(set, index);
}

// FUNCTION: PMR 0x0046AAF0 // PSP: static Input_Process::DeviceDetachedCallback(IO::InputSetID, unsigned int)
void Input_Process::DeviceDetachedCallback(IO::InputSetID set, u32 index)
{
    Singleton<GameSettings_Process>::pSingleton->DeviceDetached(set, index);
}

// FUNCTION: PMR 0x0046AB10 // PSP: Input_Process::Create()
bool Input_Process::Create()
{
    Singleton<IO::InputManager>::pSingleton->m_deviceAttached = DeviceAttachedCallback;
    Singleton<IO::InputManager>::pSingleton->m_deviceDetached = DeviceDetachedCallback;
    return Singleton<IO::InputManager>::pSingleton->Create_();
}

// FUNCTION: PMR 0x0046AB40 sym=??_GInput_Process@@UAEPAXI@Z
