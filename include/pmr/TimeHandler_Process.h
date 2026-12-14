#ifndef PMR_TIMEHANDLER_PROCESS_H
#define PMR_TIMEHANDLER_PROCESS_H

#include "pmr/types.h"
#include "pmr/Process_Base.h"
#include "pmr/ViewSize.h"

class ProcessManager;
class TimeService;
namespace sbi {
class DistributedInterval
{
public:
    DistributedInterval();
    ~DistributedInterval();
    void Update(u32 ms);
    void Reset();
    u8 m_data[PMR_VIEW_SIZE(0x4F48, 0x5F10)];
};
}

class TimeHandler_Process : public Process_Base
{
public:
    TimeHandler_Process();
    virtual void ProcessAdded(ProcessManager* mgr, Process_Base* p);
    virtual void Heartbeat(ProcessManager* mgr);
    virtual bool Shutdown(ProcessManager* mgr);
    virtual bool Startup(ProcessManager* mgr);
    virtual void ProcessRemoved(ProcessManager* mgr, Process_Base* p);
    bool Create(TimeService* service, u16 frameRate);
    void Destroy();

    sbi::DistributedInterval m_interval;
#if !defined(__LP64__) && !defined(_WIN64)
    TimeService* m_service;
#endif
};

#endif
