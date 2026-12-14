#ifndef PMR_INPUT_PROCESS_H
#define PMR_INPUT_PROCESS_H

#include "pmr/types.h"
#include "pmr/Process_Base.h"
#include "pmr/Singleton.h"

class ProcessManager;
namespace IO {
#ifndef PMR_IO_INPUTSETID
#define PMR_IO_INPUTSETID
enum InputSetID { };
#endif
}

class Input_Process : public Process_Base, public Singleton<Input_Process>
{
public:
    Input_Process();
    virtual ~Input_Process();
    virtual void ProcessAdded(ProcessManager* mgr, Process_Base* p);
    virtual void Heartbeat(ProcessManager* mgr);
    virtual bool Shutdown(ProcessManager* mgr);
    virtual bool Startup(ProcessManager* mgr);
    virtual void ProcessRemoved(ProcessManager* mgr, Process_Base* p);
    bool Create();
    void Destroy();
    static void DeviceAttachedCallback(IO::InputSetID set, u32 index);
    static void DeviceDetachedCallback(IO::InputSetID set, u32 index);
};

#endif
