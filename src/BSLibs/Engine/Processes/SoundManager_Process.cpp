#include "pmr/types.h"
#include "pmr/Process_Base.h"
#include "pmr/Singleton.h"
#include "pmr/SoundManager.h"
#line 6 "C:\\Projects_PMR\\BSLibs\\Engine\\Processes\\SoundManager_Process.cpp"

class ProcessManager { public: Process_Base* GetProcess(u32 id); };

class World_Process : public Process_Base, public SoundOutput {};

void SoundManager_Process_BeginHeartbeat_(SoundManager* sm);
void SoundManager_Process_FinishHeartbeat_(SoundManager* sm);
void AudioLib_Update();

// FUNCTION: PMR 0x004615C0 // PSP: SoundManager_Process::Destroy()
void SoundManager_Process::Destroy()
{
    DestroySoundManager();
}

// FUNCTION: PMR 0x004615D0 // PSP: SoundManager_Process::ProcessAdded(ProcessManager*, Process_Base*)
void SoundManager_Process::ProcessAdded(ProcessManager* mgr, Process_Base* p)
{
    if (p == this) {
        World_Process* w = (World_Process*)mgr->GetProcess(0x128C8D77);
        if (w)
            SetSoundOutput(w);
        Reset();
        m_active = 1;
    } else if (p->m_id == 0x128C8D77) {
        SetSoundOutput((World_Process*)p);
    }
}

// FUNCTION: PMR 0x00461630 // PSP: SoundManager_Process::Heartbeat(ProcessManager*)
void SoundManager_Process::Heartbeat(ProcessManager* mgr)
{
    if (m_active) {
        SoundManager_Process_BeginHeartbeat_(this);
        SFX_Heartbeat();
        MusicHearbeat();
        StreamingAudioHeartbeat();
        AudioLib_Update();
        SoundManager_Process_FinishHeartbeat_(this);
    }
}

// FUNCTION: PMR 0x00461670 // PSP: SoundManager_Process::ProcessRemoved(ProcessManager*, Process_Base*)
void SoundManager_Process::ProcessRemoved(ProcessManager* mgr, Process_Base* p)
{
    if (p == this) {
        if (m_active)
            m_active = 0;
    } else if (p->m_id == 0x128C8D77) {
        m_output = 0;
    }
}

// FUNCTION: PMR 0x004616B0 // PSP: SoundManager_Process::Shutdown(ProcessManager*)
bool SoundManager_Process::Shutdown(ProcessManager* mgr)
{
    return true;
}

// FUNCTION: PMR 0x004616C0 // PSP: SoundManager_Process::Startup(ProcessManager*)
bool SoundManager_Process::Startup(ProcessManager* mgr)
{
    return true;
}

// FUNCTION: PMR 0x004616D0 // PSP: SoundManager_Process::SoundManager_Process()
SoundManager_Process::SoundManager_Process() : Process_Base(0x128AB8F6, "SoundManager")
{
    m_294 = 0;
    m_298 = 0;
    m_29c = 0;
    m_2a4 = 0;
    m_2a6 = 0;
    m_44 = 0;
    m_48 = 0;
}

// FUNCTION: PMR 0x00461760 // PSP: SoundManager_Process::~SoundManager_Process()
SoundManager_Process::~SoundManager_Process()
{
    Destroy();
}

// FUNCTION: PMR 0x004617D0 // PSP: SoundManager_Process::Create(unsigned int, unsigned int)
u8 SoundManager_Process::Create(u32 voices, u32 channels)
{
    Destroy();
    return CreateSoundManager(voices, channels);
}

// FUNCTION: PMR 0x004617F0 sym=??1?$Singleton@VSoundManager_Process@@@@QAE@XZ
// FUNCTION: PMR 0x00461800 sym=??_ESoundManager_Process@@WCLA@AEPAXI@Z
// FUNCTION: PMR 0x00461810 sym=??_GSoundManager_Process@@UAEPAXI@Z
