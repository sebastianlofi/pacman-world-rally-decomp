#ifndef PMR_PROCESS_BASE_H
#define PMR_PROCESS_BASE_H

#include "pmr/types.h"

class ProcessManager;
class WGX_TileQuadrant;

class Process_Serializer
{
public:
    virtual bool SaveProcess() = 0;
    virtual bool RestoreProcess() = 0;
};

class Process_Base
{
public:
    Process_Base(u32 id, const char* name);
    virtual ~Process_Base() {}
    virtual void ProcessAdded(ProcessManager* mgr, Process_Base* p) = 0;
    virtual void Heartbeat(ProcessManager* mgr) {}
    virtual void Render(ProcessManager* mgr) {}
    virtual bool Shutdown(ProcessManager* mgr) = 0;
    virtual bool Startup(ProcessManager* mgr) = 0;
    virtual void ProcessRemoved(ProcessManager* mgr, Process_Base* p) = 0;
    virtual Process_Serializer* GetSerializeInterface();
    virtual int GetRestorePriority() { return 10; }
    virtual void RefreshingQuadrantPack(WGX_TileQuadrant* q);
    virtual void ReleasingQuadrantPack(WGX_TileQuadrant* q) {}

    char m_name[16];
    u32 m_id;
    u8 m_active;
};

#endif
