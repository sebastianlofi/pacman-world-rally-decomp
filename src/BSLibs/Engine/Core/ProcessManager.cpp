#include "pmr/types.h"
#include "pmr/Memory.h"
#include "pmr/Process_Base.h"
#include "pmr/Singleton.h"
#include <string.h>
#line 7 "C:\\Projects_PMR\\BSLibs\\Engine\\Core\\ProcessManager.cpp"

void* operator new(size_t size, const char* file, int line);
u32 strlcpy(char* dst, const char* src, u32 siz);

namespace sbi
{
class CmdLine
{
public:
#if defined(_MSC_VER)
    virtual ~CmdLine();
    virtual bool GetArg(const char* name, char* out, u32 size);
#else
    virtual bool GetIndex(int index, char* out, u32 size) const;
    virtual bool GetArg(const char* name, char* out, u32 size);
#endif
    static CmdLine* s_pInstance;
};
class DistributedInterval;
}
class C4B3310 { public: void Func_4B3310(); };
class INIParser
{
public:
    const char* GetString(const char* section, const char* key, const char* def);
};

#if defined(_MSC_VER)
class GameBase
{
public:
    u32 m_0;
#else
class GameBase
{
public:
    void* m_0;
#endif
    char m_map[0x40];
    bool Init();
};
class TimeService;

struct ProcessEntry
{
    Process_Base* m_process;
    u32 m_flags;
    u32 m_id;
};

class ProcessManager
{
public:
    ProcessEntry* m_entries;
    GameBase* m_game;
    TimeService* m_time;
    u32 m_capacity;
    u32 m_count;

    ProcessManager();
    ~ProcessManager();
    bool AddProcess(Process_Base* p, u32 flags);
    void ReleaseProcess(Process_Base* p);
    void PopProcess();
    Process_Base* GetProcess(u32 id);
    void Heartbeat(bool paused);
    void Render(bool all);
    void ReleaseAllProcesses();
    void RefreshingQuadrantPack(WGX_TileQuadrant* q);
    void ReleasingQuadrantPack(WGX_TileQuadrant* q);
    bool SaveAllProcesses();
    void Destroy();
    void StateChanging(bool enter);
    void RestoreAllProcesses();
    bool Init(GameBase* game, TimeService* time, u32 capacity);
};

void ShaderHolder_Heartbeat();

// FUNCTION: PMR 0x0049D7C0 // PSP: Process_Base::Process_Base(unsigned int, const char*)
Process_Base::Process_Base(u32 id, const char* name)
{
    m_active = 0;
    m_id = id;
    if (name)
        strcpy(m_name, name);
    else
        strcpy(m_name, "No name set");
}

// FUNCTION: PMR 0x0049D820 // PSP: ProcessManager::ProcessManager()
ProcessManager::ProcessManager()
{
    m_entries = 0;
    m_count = 0;
}

// FUNCTION: PMR 0x0049D830 // PSP: ProcessManager::AddProcess(Process_Base*, unsigned int)
bool ProcessManager::AddProcess(Process_Base* p, u32 flags)
{
    bool r = false;
    u32 n = m_count;
    if (n < m_capacity)
    {
        for (u32 i = 0; i < m_count; i++)
        {
            if (m_entries[i].m_process == p)
                return true;
        }
        m_count = n + 1;
        m_entries[n].m_process = p;
        m_entries[n].m_flags = flags;
        m_entries[n].m_id = p->m_id;
        p->ProcessAdded(this, p);
        for (u32 j = 0; j < m_count - 1; j++)
            m_entries[j].m_process->ProcessAdded(this, p);
        r = true;
    }
    return r;
}

// FUNCTION: PMR 0x0049D8D0 // PSP: ProcessManager::ReleaseProcess(Process_Base*)
void ProcessManager::ReleaseProcess(Process_Base* p)
{
    if (p)
    {
        u32 idx = m_count;
        for (u32 i = 0; i < m_count; i++)
        {
            if (m_entries[i].m_process == p)
                idx = i;
            else
                m_entries[i].m_process->ProcessRemoved(this, p);
        }
        if (idx < m_count)
        {
            p->ProcessRemoved(this, p);
            for (; idx < m_count - 1; idx++)
                m_entries[idx] = m_entries[idx + 1];
            m_count--;
        }
    }
}

// FUNCTION: PMR 0x0049D980 // PSP: ProcessManager::PopProcess()
void ProcessManager::PopProcess()
{
    if (m_count > 0)
        ReleaseProcess(m_entries[m_count - 1].m_process);
}

// FUNCTION: PMR 0x0049D9A0 // PSP: ProcessManager::GetProcess(unsigned int)
Process_Base* ProcessManager::GetProcess(u32 id)
{
    Process_Base* r = 0;
    for (u32 i = 0; !r && i < m_count; i++)
        if (m_entries[i].m_id == id)
            r = m_entries[i].m_process;
    return r;
}

// FUNCTION: PMR 0x0049D9E0 // PSP: ProcessManager::Heartbeat(char)
void ProcessManager::Heartbeat(bool paused)
{
    for (u32 i = 0; i < m_count; i++)
    {
        if (!paused || (m_entries[i].m_flags & 1))
            m_entries[i].m_process->Heartbeat(this);
    }
    ShaderHolder_Heartbeat();
}

// FUNCTION: PMR 0x0049DA30 // PSP: ProcessManager::Render(char)
void ProcessManager::Render(bool all)
{
    for (u32 i = 0; i < m_count; i++)
    {
        if (all || (m_entries[i].m_flags & 2))
            m_entries[i].m_process->Render(this);
    }
}

// FUNCTION: PMR 0x0049DA70 // PSP: ProcessManager::ReleaseAllProcesses()
void ProcessManager::ReleaseAllProcesses()
{
    if (m_entries)
    {
        while (m_count > 0)
            ReleaseProcess(m_entries[m_count - 1].m_process);
    }
}

// FUNCTION: PMR 0x0049DAA0 // PSP: ProcessManager::RefreshingQuadrantPack(WGX_TileQuadrant*)
void ProcessManager::RefreshingQuadrantPack(WGX_TileQuadrant* q)
{
    for (u32 i = 0; i < m_count; i++)
        m_entries[i].m_process->RefreshingQuadrantPack(q);
}

// FUNCTION: PMR 0x0049DAD0 // PSP: ProcessManager::ReleasingQuadrantPack(WGX_TileQuadrant*)
void ProcessManager::ReleasingQuadrantPack(WGX_TileQuadrant* q)
{
    for (u32 i = 0; i < m_count; i++)
        m_entries[i].m_process->ReleasingQuadrantPack(q);
}

// FUNCTION: PMR 0x0049DB00 // PSP: ProcessManager::SaveAllProcesses()
bool ProcessManager::SaveAllProcesses()
{
    bool ok = true;
    for (u32 i = 0; i < m_count && ok == true; i++)
    {
        Process_Serializer* s = m_entries[i].m_process->GetSerializeInterface();
        if (s)
            ok = s->SaveProcess();
    }
    return ok;
}

// FUNCTION: PMR 0x0049DB40 // PSP: GameBase::Init()
bool GameBase::Init()
{
    if (!sbi::CmdLine::s_pInstance->GetArg("-file", m_map, 0x40))
        strlcpy(m_map, Singleton<INIParser>::pSingleton->GetString("Game_Settings", "DefaultMapToLoad", "mcp"), 0x40);
    for (u32 i = 0; i < strlen(m_map); i++)
    {
        if (m_map[i] == '.')
        {
            m_map[i] = 0;
            break;
        }
    }
    return true;
}

// FUNCTION: PMR 0x0049DBE0 // PSP: ProcessManager::Destroy()
void ProcessManager::Destroy()
{
    if (m_entries)
    {
        while (m_count > 0)
            ReleaseProcess(m_entries[m_count - 1].m_process);
        if (m_entries)
        {
            operator delete[](m_entries);
            m_entries = 0;
        }
    }
}

// FUNCTION: PMR 0x0049DC30 // PSP: ProcessManager::StateChanging(char)
void ProcessManager::StateChanging(bool enter)
{
    for (int i = m_count - 1; i >= 0; i--)
    {
        if (enter)
            m_entries[i].m_process->Shutdown(this);
        else
            m_entries[i].m_process->Startup(this);
    }
    if (enter)
        ((C4B3310*&)Singleton<sbi::DistributedInterval>::pSingleton)->Func_4B3310();
}

// FUNCTION: PMR 0x0049DC90 // PSP: ProcessManager::RestoreAllProcesses() // STANDIN: volatile view re-read of ok
void ProcessManager::RestoreAllProcesses()
{
    bool ok = true;
    int i;
    for (i = m_count - 1; i >= 0; i--)
        m_entries[i].m_process->Shutdown(this);
    ((C4B3310*&)Singleton<sbi::DistributedInterval>::pSingleton)->Func_4B3310();
    for (i = m_count - 1; i >= 0; i--)
        m_entries[i].m_process->Startup(this);
    for (u32 phase = 0; phase <= 15; phase++)
    {
        bool cur = ok;
        if (cur != true)
            return;
        for (u32 j = 0; j < m_count; j++)
        {
            if (cur != true)
                break;
            if (m_entries[j].m_process->GetRestorePriority() == phase)
            {
                Process_Serializer* s = m_entries[j].m_process->GetSerializeInterface();
                if (s)
                    ok = s->RestoreProcess();
            }
            cur = *(volatile bool*)&ok;
        }
    }
}

// FUNCTION: PMR 0x0049DD50 // PSP: ProcessManager::~ProcessManager()
ProcessManager::~ProcessManager()
{
    Destroy();
}

// FUNCTION: PMR 0x0049DD60 // PSP: ProcessManager::Init(GameBase*, TimeService*, unsigned int)
bool ProcessManager::Init(GameBase* game, TimeService* time, u32 capacity)
{
    bool ok = false;
    Destroy();
    m_time = time;
    m_entries = (ProcessEntry*)operator new(capacity * sizeof(ProcessEntry), __FILE__, 0xA4);
    if (m_entries)
    {
        m_capacity = capacity;
        m_count = 0;
        m_game = game;
        ok = true;
    }
    return ok;
}
