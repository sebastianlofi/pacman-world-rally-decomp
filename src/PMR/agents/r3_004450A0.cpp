#include "pmr/types.h"
#include "pmr/Process_Base.h"
#include <string.h>
#include "pmr/Singleton.h"
#include "pmr/GameSettings_Process.h"

extern "C" int __cdecl atoi(const char* s);
extern "C" int __cdecl _stricmp(const char* a, const char* b);
class C446C40
{
public:
    const char* Lookup(const char* section, const char* key, const char* def);
    bool GetBool(const char* section, const char* key, bool def);
    int GetInt(const char* section, const char* key, int def)
    {
        const char* v = Lookup(section, key, 0);
        if (v)
            return atoi(v);
        return def;
    }
    u8 GetU8(const char* section, const char* key, u8 def)
    {
        const char* v = Lookup(section, key, 0);
        if (v)
            return (u8)atoi(v);
        return def;
    }
};
extern "C" void AudioLib_SetMasterVolume(int a, int channel, int volume);
extern u8 gINI_VolumeMusic;
extern u8 gINI_VolumeSoundFX;
extern bool gINI_Disable_LODs;
struct Profile_Data { u8 pad[0x2C]; int m_difficulty; u8 pad30[4]; u8 m_sfxVolume; u8 m_musicVolume; };
class ProcessManager { public: Process_Base* GetProcess(u32 id); };
namespace Gfx { class GFX_Base { public: void EnableLOD(bool on); }; }
extern "C" u8 C4450A0_Active(void* owner);
// FUNCTION: PMR 0x004450A0 // PSP: GameSettings_Process::ProcessAdded(ProcessManager*, Process_Base*)
void GameSettings_Process::ProcessAdded(ProcessManager* mgr, Process_Base* p)
{
    if (p->m_id == 0x17E8EF0B) {
        m_pProcessManager = mgr;
        m_pauseCallback = 0;
        m_2c62 = 1;
        m_2c63 = 1;
        m_2c64 = 1;
        m_2c61 = 0;
        m_2df0 = 0;
        m_2df4 = 0;
        m_progressionScript = 0;
        m_ready = 0;
        m_progressionScriptID = 0;
        m_2e04 = 0;
        m_2e08 = 0;
        m_2e0c = 0;
        m_2e10 = 0;
        m_2e14 = 0;
        m_endMode = 1;
        m_endKind = 0;
        memset(&m_2c60, 0, 1);
        memset(&m_state, 0, sizeof(m_state));
        m_state.m_memoryCardPort = 1;
        m_state.m_controllerState[0] = 0;
        m_state.m_total = ((C446C40*&)Singleton<INIParser>::pSingleton)->GetInt("Game_Settings", "TotalPlayers", 0xFFFF);
        m_state.m_humans = ((C446C40*&)Singleton<INIParser>::pSingleton)->GetInt("Game_Settings", "TotalHumanPlayers", 1);
        m_state.m_lods = gINI_Disable_LODs == 0;
        m_state.m_currentSlot = 1;
        m_2e20 = 0;
        for (int i = 0; i < 8; i++)
            m_state.m_playerNames[i][0] = 0;
        Singleton<Gfx::GFX_Base>::pSingleton->EnableLOD(m_state.m_lods == 1);
        m_state.m_controllerState[1] = 1;
        m_state.m_controllerState[2] = 1;
        m_state.m_controllerState[3] = 1;
        m_state.m_controllerState[4] = 1;
        m_state.m_controllerState[5] = 1;
        m_state.m_controllerState[6] = 1;
        m_state.m_controllerState[7] = 1;
        m_state.m_controllerState[8] = 1;
        ResetGame();
        memset(m_pGlobalProfileData, 0, sizeof(Global_Profile_Data));
        m_pGlobalProfileData->m_c = 1;
        m_pProfileData->m_difficulty = ((C446C40*&)Singleton<INIParser>::pSingleton)->GetInt("Game_Settings", "GameDifficulty", 3);
        m_pProfileData->m_musicVolume = gINI_VolumeMusic;
        m_pProfileData->m_sfxVolume = gINI_VolumeSoundFX;
        AudioLib_SetMasterVolume(0, 0, (int)((float)(m_pProfileData->m_musicVolume * 0x7FFF) * 0.01f));
        AudioLib_SetMasterVolume(0, 1, (int)((float)(m_pProfileData->m_sfxVolume * 0x7FFF) * 0.01f));
        m_2cdc = 2;
        m_2ce0 = -1;
        m_2ce4 = 2;
        m_2ce8 = -1;
        m_2cec = -1;
        memset(m_2cf0, 0, sizeof(m_2cf0));
        m_movieName[0] = 0;
        m_movieScale = 0;
        m_movieStyle = 0;
        m_pThingManager = (ThingManager_Process*)m_pProcessManager->GetProcess(0x128ABB0F);
        m_pWorld = (World_Process*)m_pProcessManager->GetProcess(0x128C8D77);
        m_active = C4450A0_Active(this);
        for (int k = 0; k < 8; k++)
            m_state.m_2194[k] = k + 1;
        SetMemcardDefaults(0);
    } else if (p->m_id == 0x128ABB0F)
        m_pThingManager = (ThingManager_Process*)p;
}
