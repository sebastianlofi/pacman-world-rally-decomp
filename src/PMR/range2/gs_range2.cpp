#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/VSlots.h"
#include "pmr/TimeHandler.h"
#include <stdio.h>
#include <string.h>
#include "pmr/Singleton.h"
#include "pmr/GameSettings_Process.h"

struct Profile_Data { u8 pad[0xC]; char m_name[0xC]; u32 m_18, m_1c, m_20, m_24, m_28; u8 pad2c[8]; u8 m_volumeSfx, m_volumeMusic, m_36, m_widescreen; };

// FUNCTION: PMR 0x00444590 // PSP: GameSettings_Process::SetSaveGameName(unsigned int*)
void GameSettings_Process::SetSaveGameName(u32* digits)
{
    char* p = m_saveGameCode;
    for (int n = 10; n != 0; n--) {
        if (*digits < 26)
            *p = (char)*digits + 'A';
        else if (*digits < 36)
            *p = (char)*digits + ('0' - 26);
        else
            *p = ' ';
        digits++;
        p++;
    }
    m_saveGameCode[10] = 0;
    u8 msg[sizeof(void*) == 8 ? 0x158 : 0x150];
    GetProfileInfo((GameInfo*)msg, 0);
}

// FUNCTION: PMR 0x004444F0 // PSP: GameSettings_Process::GetSaveGameName(unsigned int*)
void GameSettings_Process::GetSaveGameName(u32* digits)
{
    char name[12];
    if (m_slotUsed[m_state.m_currentSlot - 1])
        strncpy(name, m_saveNames[m_state.m_currentSlot - 1], 11);
    else
        sprintf(name, "SAVE GAME%d", m_state.m_currentSlot);
    for (u32 i = 0; i < 10; i++) {
        char c = name[i];
        if (c >= 'A' && c <= 'Z')
            digits[i] = c - 'A';
        else if (c >= '0' && c <= '9')
            digits[i] = c - ('0' - 26);
        else
            digits[i] = 36;
    }
}

// Motion state graph: writes each state once as a Graphviz node ("digraph MO_States").
#if defined(_MSC_VER)
void File_Write(u32 file, __w64 int len, const char* text);
#else
void File_Write(u32 file, int len, const char* text);
#endif
struct C44FBE0_State
{
    int m_type;
    u8 pad4[5];
    u8 m_written;
    u8 m_linkCount;
    u8 m_kind;
    C44FBE0_State* m_links[32];
    const char* m_name;
    u8 pad90[PMR_VIEW_SIZE(8, 0x10)];
    const char* m_title;
    u32 m_9c;
};
struct MissionObjectiveList { u8 pad[PMR_VIEW_SIZE(8, 0x10)]; u32 m_count; C44FBE0_State** m_items; };
extern "C" u32 File_Open(u32 device, const char* name, u32 mode, int* err);
extern "C" void File_Close(u32 file);
class Triggers_Process
{
public:
    void MissionObjectives_FileOutput_Clusters(C44FBE0_State* s, u32 file);
    void MissionObjectives_FileOutput(char* name);
    u8 pad0[PMR_TRIGGERS_OBJECTIVES];
    MissionObjectiveList* m_38;
};
// FUNCTION: PMR 0x0044FBE0 // PSP: Triggers_Process::MissionObjectives_FileOutput_Clusters(TACScript_MissionObjective*, int)
void Triggers_Process::MissionObjectives_FileOutput_Clusters(C44FBE0_State* s, u32 file)
{
    char line[0x400];
    if (!s->m_written) {
        s->m_written = 1;
        sprintf(line, "\t\t\"%s\";\n", s->m_name);
        File_Write(file, strlen(line), line);
        if (s->m_kind != 3) {
            for (u32 i = 0; i < s->m_linkCount; i++)
                MissionObjectives_FileOutput_Clusters(s->m_links[i], file);
        }
    }
}

// FUNCTION: PMR 0x0044FCA0 // PSP: Triggers_Process::MissionObjectives_FileOutput(char*)
void Triggers_Process::MissionObjectives_FileOutput(char* name)
{
    char label[0x40];
    char line[0x400];
    u32 file = File_Open(0, name, 7, 0);
    if (file) {
        sprintf(line, "digraph MO_States {\n");
        File_Write(file, strlen(line), line);
        sprintf(line, "\tsize=\"6,6\";\n");
        File_Write(file, strlen(line), line);
        sprintf(line, "\tnode [style=filled];\n");
        File_Write(file, strlen(line), line);
        u32 i, n;
        for (i = 0; i < m_38->m_count; i++) {
            C44FBE0_State* o = m_38->m_items[i];
            sprintf(line, "\t\"%s\" [", o->m_name);
            File_Write(file, strlen(line), line);
            switch (o->m_type) {
            case 0: sprintf(line, "color=red"); break;
            case 1: sprintf(line, "color=green"); break;
            case 2: sprintf(line, "color=dodgerblue"); break;
            case 3: sprintf(line, "color=orange"); break;
            }
            File_Write(file, strlen(line), line);
            if (o->m_9c > 0)
                sprintf(line, ", shape=diamond");
            else
                sprintf(line, ", shape=ellipse");
            File_Write(file, strlen(line), line);
            sprintf(line, "];\n");
            File_Write(file, strlen(line), line);
        }
        for (n = 0; n < m_38->m_count; n++) {
            C44FBE0_State* o = m_38->m_items[n];
            for (u32 j = 0; j < o->m_linkCount; j++) {
                sprintf(line, "\t\"%s\" -> \"%s\";\n", o->m_name, o->m_links[j]->m_name);
                File_Write(file, strlen(line), line);
            }
        }
        int cluster = 0;
        for (i = 0; i < m_38->m_count; i++)
            m_38->m_items[i]->m_written = 0;
        for (n = 0; n < m_38->m_count; n++) {
            C44FBE0_State* o = m_38->m_items[n];
            if (o->m_kind == 1) {
                const char* title = o->m_title;
                if (title)
                    sprintf(label, " (%s)", title);
                else
                    sprintf(label, " (%s)", o->m_name);
                sprintf(line, "\tsubgraph cluster_%d {\n", cluster);
                File_Write(file, strlen(line), line);
                sprintf(line, "\t\tnode [style=filled];\n\t\tlabel = \"Mission%s\";\n\t\tcolor=blue;\n", label);
                File_Write(file, strlen(line), line);
                MissionObjectives_FileOutput_Clusters(o, file);
                sprintf(line, "\t}\n");
                File_Write(file, strlen(line), line);
                cluster++;
            }
        }
        sprintf(line, "}\n");
        File_Write(file, strlen(line), line);
    }
    File_Close(file);
}

// Deletes the profile on the current device.
extern "C" char Memcard_PSP_DeleteProfile(u32 device, void* data);
extern "C" int FileManager_GetDeviceLastError(u32 device);
extern "C" void C445870_Refresh();
// FUNCTION: PMR 0x00445870 // PSP: GameSettings_Process::DeleteGameFile()
u8 GameSettings_Process::DeleteGameFile()
{
    if (GetMemoryCardStatus(m_state.m_memoryCardPort, 1) == 9) {
        u32 device = m_state.m_memoryCardPort + 10;
        u8 msg[sizeof(void*) == 8 ? 0x158 : 0x150];
        GetProfileInfo((GameInfo*)msg, 0);
        m_state.m_269a = Memcard_PSP_DeleteProfile(device, msg + 0x80);
        m_2c62 = 1;
        m_2c63 = 1;
        m_2c64 = 1;
        if (FileManager_GetDeviceLastError(m_state.m_memoryCardPort + 10) != -4) {
            C445870_Refresh();
            GetMemoryCardStatus(m_state.m_memoryCardPort, 1);
        } else {
            m_2c68 = 5;
        }
    }
    return m_state.m_269a;
}

// Saves the profile and/or the game to the current device.
void GetSystemDate(u32* a, u32* b, u32* c, u32* d, u32* e);
// FUNCTION: PMR 0x00445420 // PSP: GameSettings_Process::SaveProfile(char, char)
u8 GameSettings_Process::SaveProfile(char profile, char game)
{
    int n = GetMemoryCardStatus(m_state.m_memoryCardPort, 1);
    if (n != 0 && n != 1) {
        m_state.m_saved = 0;
        return 0;
    }
    if (!PreSaveGameData()) {
        m_state.m_saved = 0;
        GetMemoryCardStatus(m_state.m_memoryCardPort, 1);
        return 0;
    }
    bool okProfile = true;
    bool okGame = true;
    u8 res[sizeof(void*) == 8 ? 0x158 : 0x150];
    if (profile) {
        GetProfileInfo((GameInfo*)res, 1);
        if (!SaveProfileData(m_state.m_memoryCardPort + 10, (GameInfo*)res, m_pGlobalProfileData))
            okProfile = false;
    }
    if (game) {
        GetProfileInfo((GameInfo*)res, 0);
        strcpy(m_pProfileData->m_name, m_saveGameCode);
        GetSystemDate(&m_pProfileData->m_18, &m_pProfileData->m_1c, &m_pProfileData->m_20, &m_pProfileData->m_24, &m_pProfileData->m_28);
        if (!SaveProfileData(m_state.m_memoryCardPort + 10, (GameInfo*)res, m_pProfileData))
            okGame = false;
    }
    m_state.m_saved = okProfile && okGame;
    PostSaveGameData();
    m_2c62 = 1;
    m_2c63 = 1;
    m_2c64 = 1;
    if (FileManager_GetDeviceLastError(m_state.m_memoryCardPort + 10) != -4)
        GetMemoryCardStatus(m_state.m_memoryCardPort, 1);
    else
        m_2c68 = 5;
    return m_state.m_saved;
}

// GLOBAL: PMR 0x0080B014
int g_saveDevice;
#if defined(_MSC_VER)
extern "C" bool C444A80_Busy();
#else
bool FileManager_Is_CD();
static inline bool C444A80_Busy() { return FileManager_Is_CD(); }
#endif
extern "C" int FileManager_GetDeviceStatus(int device);
extern "C" bool C444A80_IsFormatted(int device);
extern "C" bool FileManager_DoesDeviceHaveEnoughFreeSpace(int device, int size);
// FUNCTION: PMR 0x00444A80 // PSP: GameSettings_Process::GetMemoryCardStatus(unsigned int, char)
int GameSettings_Process::GetMemoryCardStatus(u32 port, char)
{
    static u32 s_curCount;
    static int s_curMemStatus = 2;
    int r = 2;
    int dev = port + 10;
    if (++s_curCount >= 30)
        s_curCount = 0;
    g_saveDevice = dev;
    m_2c62 = 0;
    if (m_state.m_busyTime != 0.0f || C444A80_Busy()) {
        m_2c68 = 15;
        return 15;
    }
    do {
        s_curMemStatus = FileManager_GetDeviceStatus(dev);
        if (s_curMemStatus == 1) {
            r = 1;
            if (!C444A80_IsFormatted(dev)) {
                r = 4;
            } else {
                u8 res[sizeof(void*) == 8 ? 0x158 : 0x150];
                GetProfileInfo((GameInfo*)res, 0);
                switch (LoadProfileData(dev, (GameInfo*)res, m_pGameData)) {
                case 1:
                    r = 9;
                    break;
                case 2:
                    r = FileManager_DoesDeviceHaveEnoughFreeSpace(dev, GetProfileSize(1) + GetProfileSize(0)) ? 0 : 3;
                    break;
                }
            }
            if (FileManager_GetDeviceStatus(dev) == 0)
                r = 2;
            m_2c68 = r;
            return r;
        }
        if (s_curMemStatus == 3) {
            switch (FileManager_GetDeviceLastError(dev)) {
            case -11: r = 14; break;
            case -10: r = 13; break;
            case -9: r = 12; break;
            case -8: r = 2; break;
            case -7: r = 10; break;
            case -6: r = 8; break;
            case -5: r = 4; break;
            case -4: r = 5; break;
            case -3: r = 6; break;
            case -2: r = 7; break;
            case -1: r = 3; break;
            }
        }
    } while (s_curMemStatus == 2);
    m_2c68 = r;
    return r;
}

// Verifies the saved profile/game on the card and applies the loaded settings.
extern "C" void AudioLib_SetMasterVolume(int a, int channel, int volume);
class C4455F0_Screen
{
public:
    virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void V3(); virtual void V4();
    virtual void V5(); virtual void V6(); virtual void V7(); virtual void V8();
    virtual void SetAspect(u32 a, u32 b, u32 c, float aspect, u32 d);
};
// FUNCTION: PMR 0x004455F0 // PSP: GameSettings_Process::LoadProfile(char, char)
u8 GameSettings_Process::LoadProfile(char profile, char game)
{
    GetMemoryCardStatus(m_state.m_memoryCardPort, 1);
    if (!PreLoadGameData()) {
        m_state.m_loaded = 0;
        GetMemoryCardStatus(m_state.m_memoryCardPort, 1);
        return m_state.m_loaded;
    }
    {
        bool okProfile = true;
        bool okGame = true;
        u8 res[sizeof(void*) == 8 ? 0x158 : 0x150];
        if (profile) {
            GetProfileInfo((GameInfo*)res, 1);
            if (LoadProfileData(m_state.m_memoryCardPort + 10, (GameInfo*)res, m_pGlobalProfileData))
                okProfile = false;
        }
        if (game) {
            GetProfileInfo((GameInfo*)res, 0);
            if (LoadProfileData(m_state.m_memoryCardPort + 10, (GameInfo*)res, m_pProfileData))
                okGame = false;
        }
        m_state.m_loaded = okProfile && okGame;
        if (m_state.m_loaded) {
            AudioLib_SetMasterVolume(0, 0, (int)((float)(m_pProfileData->m_volumeMusic * 0x7FFF) * 0.01f));
            AudioLib_SetMasterVolume(0, 1, (int)((float)(m_pProfileData->m_volumeSfx * 0x7FFF) * 0.01f));
        }
        PostLoadGameData();
        m_2c62 = 1;
        m_2c63 = 1;
        m_2c64 = 1;
        if (m_pProfileData->m_widescreen == 1)
            ((C4455F0_Screen*&)Singleton<Gfx::GFX_Base>::pSingleton)->SetAspect(0, 0, 0, 0.5625f, 0);
        else
            ((C4455F0_Screen*&)Singleton<Gfx::GFX_Base>::pSingleton)->SetAspect(0, 0, 0, 0.75f, 0);
    }
    GetMemoryCardStatus(m_state.m_memoryCardPort, 1);
    return m_state.m_loaded;
}
