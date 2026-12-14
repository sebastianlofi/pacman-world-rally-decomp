#include "pmr/types.h"
#include "pmr/TimeHandler_Process.h"
#include "pmr/TimeHandler.h"
#include "pmr/Singleton.h"

class ProcessManager;
class Process_Serializer;
struct WGX_TileQuadrant;

struct TimeStats { void ResetFrame(); };
class TimeService { public: static TimeStats* const s_pStats; };
namespace Gfx { class GFX_Base { public: void LockFrameRate(u32 rate); }; }
extern "C" void Timer_Heartbeat();
void TimeHandler_Heartbeat();
void TimeHandler_Init();

class TimeHandlerWindow
{
public:
    void Init();
    void Destroy();
    void Update(const TimeStats& stats);
};

PMR_VIEW_SIZE_CHECK(TimeHandler_Process, PMR_SIZEOF_TimeHandler_Process)

// FUNCTION: PMR 0x0046A8A0 // PSP: TimeHandlerWindow::Init()
void TimeHandlerWindow::Init()
{
}

// FUNCTION: PMR 0x0046A8B0 // PSP: TimeHandlerWindow::Destroy()
void TimeHandlerWindow::Destroy()
{
}

// FUNCTION: PMR 0x0046A8C0 // PSP: TimeHandlerWindow::Update(const TimeStats&)
void TimeHandlerWindow::Update(const TimeStats& stats)
{
}

// FUNCTION: PMR 0x0046A8D0 // PSP: TimeHandler_Process::TimeHandler_Process()
TimeHandler_Process::TimeHandler_Process() : Process_Base(0x1299AD82, "TimeHandler") {}

// FUNCTION: PMR 0x0046A930 // PSP: TimeHandler_Process::Destroy()
void TimeHandler_Process::Destroy()
{
}

// FUNCTION: PMR 0x0046A940 // PSP: TimeHandler_Process::ProcessRemoved(ProcessManager*, Process_Base*)
void TimeHandler_Process::ProcessRemoved(ProcessManager* mgr, Process_Base* p)
{
    if (p == this)
        m_active = 0;
}

// FUNCTION: PMR 0x0046A950 // PSP: TimeHandler_Process::Shutdown(ProcessManager*)
bool TimeHandler_Process::Shutdown(ProcessManager* mgr)
{
    return true;
}

// FUNCTION: PMR 0x0046A960 // PSP: TimeHandler_Process::Startup(ProcessManager*)
bool TimeHandler_Process::Startup(ProcessManager* mgr)
{
    return true;
}

// FUNCTION: PMR 0x0046A970 // PSP: TimeHandler_Process::Create(TimeService*, unsigned short)
bool TimeHandler_Process::Create(TimeService* service, u16 frameRate)
{
    TimeHandler_Init();
#if !defined(__LP64__) && !defined(_WIN64)
    m_service = service;
#endif
    Singleton<Gfx::GFX_Base>::pSingleton->LockFrameRate(frameRate);
    return true;
}

// FUNCTION: PMR 0x0046A9A0 // PSP: TimeHandler_Process::ProcessAdded(ProcessManager*, Process_Base*)
void TimeHandler_Process::ProcessAdded(ProcessManager* mgr, Process_Base* p)
{
    if (p == this) {
        Singleton<sbi::DistributedInterval>::pSingleton->Reset();
        m_active = 1;
    }
}

// FUNCTION: PMR 0x0046A9C0 // PSP: TimeHandler_Process::Heartbeat(ProcessManager*)
void TimeHandler_Process::Heartbeat(ProcessManager* mgr)
{
    if (m_active) {
        Timer_Heartbeat();
        TimeHandler_Heartbeat();
        Singleton<sbi::DistributedInterval>::pSingleton->Update(g_iDeltaTimeMS );
        if (TimeService::s_pStats)
            TimeService::s_pStats->ResetFrame();
    }
}

// FUNCTION: PMR 0x0046AA00 sym=??_GTimeHandler_Process@@UAEPAXI@Z
