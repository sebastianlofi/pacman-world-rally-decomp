
















#ifndef PMR_GAMESETTINGS_PROCESS_H
#define PMR_GAMESETTINGS_PROCESS_H

#include "pmr/types.h"
#include "pmr/Process_Base.h"
#include "pmr/Singleton.h"

class ProcessManager;
struct GameInfo;
struct Profile_Data;
struct EngineProcesses;
struct ProgScript;
struct ControllerSettings;
class World_Process;
class ThingManager_Process;
class Session;
struct ButtonName;

namespace IO {
#ifndef PMR_IO_INPUTSETID
#define PMR_IO_INPUTSETID
enum InputSetID { };
#endif
}
#ifndef PMR_GAME_BUTTON_ENUMS
#define PMR_GAME_BUTTON_ENUMS
enum InterfaceDirectionalButton { };
enum LookerButton { };
enum WildcardButton { };
#endif




struct Global_Profile_Data
{
    u32 m_0, m_4, m_8;
    u32 m_c;
};


struct ButtonMapEntry { int m_game; int m_physical; };
struct ButtonMap
{
    ButtonMap() { m_inputSet = -1; m_count = 0; }
    int m_inputSet;
    ButtonMapEntry m_entries[0x80];
    u32 m_count;
};

typedef void (*GameSettings_PauseCallback)(ProcessManager* mgr, void* data, char pause, char arg);


struct GameSettings_State
{
    u32 m_controllerState[9];
    u16 m_humans;
    u16 m_total;
    u32 m_2130;
    u32 m_2134[8];
    u32 m_2154[8];
    u32 m_2174[8];
    u32 m_2194[8];
    u8 m_21b4[8];
    float m_21bc[39];
    union {
        float m_busyTime;
        u32 m_2258;
    };
    u32 m_225c;
    char m_paused;
    s8 m_2261;
    char m_playerNames[8][0x80];
    s8 m_2662;
    u8 pad2663;
    u32 m_2664;
    u32 m_timeout;
    u32 m_266c;
    u32 m_2670;
    u32 m_2674;
    u8 m_2678;
    u8 pad2679[3];
    u32 m_267c;
    u8 pad2680;
    s8 m_2681;
    u8 pad2682[2];
    u32 m_2684;
    u8 pad2688[4];
    s8 m_268c;
    u8 pad268d[3];
    u32 m_memoryCardPort;
    u32 m_currentSlot;
    s8 m_saved;
    s8 m_loaded;
    s8 m_269a;
    char m_overwritingFile;
    s8 m_269c;
    u8 pad269d[3];
    u32 m_26a0;
    s8 m_26a4;
    u8 pad26a5[3];
    int m_26a8;
    s8 m_26ac;
    s8 m_26ad;
    s8 m_26ae;
    u8 pad26af;
    s16 m_26b0;
    u8 m_lods;
    u8 pad26b3;
#if !defined(_MSC_VER) && PMR_PTR64
    void* m_codeVariable10;
#endif
};

class GameSettings_Process : public Process_Base, public Singleton<GameSettings_Process>, public Process_Serializer
{
public:
    GameSettings_Process(Global_Profile_Data* global, Profile_Data* profile, Profile_Data* game);
    virtual ~GameSettings_Process();

    // Process_Base
    virtual void ProcessAdded(ProcessManager* mgr, Process_Base* p);
    virtual void Heartbeat(ProcessManager* mgr);
    virtual bool Shutdown(ProcessManager* mgr);
    virtual bool Startup(ProcessManager* mgr);
    virtual void ProcessRemoved(ProcessManager* mgr, Process_Base* p);
    virtual Process_Serializer* GetSerializeInterface() { return this; }
    virtual int GetRestorePriority() { return 0; }

    // Process_Serializer
    virtual bool SaveProcess();
    virtual bool RestoreProcess();

    virtual void Destroy();
    virtual void GetProfileInfo(GameInfo* info, char save) = 0;
    virtual u32 GetProfileSize(char save) = 0;
    virtual ProgScript* GetProgScript(u32 id);
    virtual void RestartCurrentLevel();
    virtual void EndLevel(char kind, u8 mode);
    virtual void ApplyDefaultGameData();
    virtual IO::InputSetID GetPlayerInputSet(u32 player) const { return (IO::InputSetID)0; }
    virtual int GetInterfaceDirectionalButton(InterfaceDirectionalButton b) const { return 0; }
    virtual int GetLookerButton(LookerButton b) const { return 0; }
    virtual int GetWildcardButton(WildcardButton b) const { return 0; }
    virtual void DeviceAttached(IO::InputSetID set, u32 device) {}
    virtual void DeviceDetached(IO::InputSetID set, u32 device) {}
    virtual void SetMemcardDefaults(char unlock);
    virtual void SetCodeVariable_Internal(u32 id, u32 index, u32 value, u32 c, u32 d, u32 e);
    virtual u32 GetCodeVariable_Internal(u32 id, u32 index, u32 c, u32 d, u32 e);
    virtual void RestartCurrentLevel_Internal() {}
    virtual void ResetCurrentLevel_Internal() {}
    virtual void ResetGame_Internal() {}
    virtual bool PreSaveGameData();
    virtual void PostSaveGameData() {}
    virtual bool PreLoadGameData() { return true; }
    virtual void PostLoadGameData() {}

    bool Create(const EngineProcesses* processes);
    void ResetCurrentLevel();
    void ResetGame();
    void GetLoadedProgression(int* script, int* id);
    void SetProgressionScriptID(int script, int id);
    void GetSaveGameName(u32* digits);
    void SetSaveGameName(u32* digits);
    void RefreshMemoryCardState();
    void SetMovieToPlay(char* name, float scale, int style);
    void CreateButtonMaps();
    bool SetProgressiveScan(int a, int b);
    char* GetActiveMemoryCardLevelDetails();
    ControllerSettings* GetControllerSettings(u32 pad);
    char IsGamePaused();
    void PauseGame(char pause, char arg);
    char* GetPlayerName(u32 player) const;
    void SetPlayerName(u32 player, const char* name);
    void SetDefaultControllerState();
    void DetermineIfOverwritingFile();
    int LoadProfileData(u32 device, GameInfo* info, void* data);
    bool SaveProfileData(u32 device, GameInfo* info, void* data);
    int GetMemoryCardStatus(u32 port, char refresh);
    void SetPause_Callback(GameSettings_PauseCallback callback, void* data);
    void OverrideButtonMapEntries(int map, int gameButton, u32 physical);
    u8 SaveProfile(char profile, char game);
    u8 LoadProfile(char profile, char game);
    u8 FormatMemoryCard();
    void ManageMemoryCard();
    u8 DeleteGameFile();
    static void ButtonMapPair(const char* gameButton, const char* physicalButton);
    void SetCodeVariable(u32 id, u32 index, u32 value, u32 c, u32 d, u32 e);
    u32 GetCodeVariable(u32 id, u32 index, u32 c, u32 d, u32 e);
#if !defined(_MSC_VER)
    void SetCodeVariablePtr(u32 id, void* value);
    void* GetCodeVariablePtr(u32 id);
#endif
    u32 GetDefaultMemoryCardStatus(u32* status, char refresh);
    static void ButtonMapSection_(const char* section);
    Session* GetSession();

    static ButtonName mButtonNames[];
    static ButtonMapEntry mButtonMapEntries[];

    ButtonMap m_buttonMaps[8];
    u8 m_2060;
    u8 pad2061[0x20E0 - 0x2061];
    int m_currentButtonMap;
    Global_Profile_Data* m_pGlobalProfileData;
    Profile_Data* m_pProfileData;
    Profile_Data* m_pGameData;
    ProcessManager* m_pProcessManager;
    const EngineProcesses* m_pEngineProcesses;



    ThingManager_Process* m_pThingManager;
    World_Process* m_pWorld;
    GameSettings_PauseCallback m_pauseCallback;
    void* m_pauseData;
    GameSettings_State m_state;
    GameSettings_State m_savedState;
    union {
        char m_slotUsed[8];
        struct {
            u8 m_2c60;
            u8 m_2c61;
            u8 m_2c62;
            u8 m_2c63;
            u8 m_2c64;
        };
    };
    u32 m_2c68;
    u32 m_2c6c;
    u32 m_2c70;
    char m_saveNames[1][0x29];
    char m_movieName[0x2B];
    float m_movieScale;
    int m_movieStyle;
    char m_saveGameCode[11];
    u8 pad2cdb;
    int m_2cdc;
    int m_2ce0;
    int m_2ce4;
    int m_2ce8;
    int m_2cec;
    union {
        char m_changedText[0x10C];
        struct {
            u32 m_2cf0[0x40];
            __w64 unsigned int m_2df0;
            u32 m_2df4;
            int m_progressionScript;
        };
    };
    u8 m_ready;
    u8 pad2dfd[3];
    int m_progressionScriptID;
    u32 m_2e04;
    u8 m_2e08;
    u8 pad2e09[3];
    u32 m_2e0c;
    u32 m_2e10;
    __w64 unsigned int m_2e14;
    u32 m_endMode;
    u8 m_endKind;
    u8 pad2e1d[3];
    u32 m_2e20;
};
PMR_OFFSET(GameSettings_Process, m_buttonMaps, 0x20);
PMR_OFFSET(GameSettings_Process, m_currentButtonMap, 0x20E0);
PMR_OFFSET(GameSettings_Process, m_pauseData, 0x2104);
PMR_OFFSET(GameSettings_Process, m_state, 0x2108);
PMR_OFFSET(GameSettings_Process, m_state.m_2194, 0x2194);
PMR_OFFSET(GameSettings_Process, m_state.m_2258, 0x2258);
PMR_OFFSET(GameSettings_Process, m_state.m_playerNames, 0x2262);
PMR_OFFSET(GameSettings_Process, m_state.m_memoryCardPort, 0x2690);
PMR_OFFSET(GameSettings_Process, m_state.m_lods, 0x26B2);
PMR_OFFSET(GameSettings_Process, m_savedState, 0x26B4);
PMR_OFFSET(GameSettings_Process, m_2c60, 0x2C60);
PMR_OFFSET(GameSettings_Process, m_saveNames, 0x2C74);
PMR_OFFSET(GameSettings_Process, m_movieName, 0x2C9D);
PMR_OFFSET(GameSettings_Process, m_saveGameCode, 0x2CD0);
PMR_OFFSET(GameSettings_Process, m_2cdc, 0x2CDC);
PMR_OFFSET(GameSettings_Process, m_2cf0, 0x2CF0);
PMR_OFFSET(GameSettings_Process, m_progressionScript, 0x2DF8);
PMR_OFFSET(GameSettings_Process, m_ready, 0x2DFC);
PMR_OFFSET(GameSettings_Process, m_endMode, 0x2E18);
PMR_SIZE(GameSettings_Process, 0x2E24);

#endif
