#include "pmr/types.h"
#include "pmr/KartLayout.h"
#include "pmr/VSlots.h"
#include "pmr/TimeHandler.h"
#include "pmr/NetTrace.h"
#include "pmr/Singleton.h"
#include "pmr/GameSettings_Process_Game.h"
#include "pmr/ThingManager_Process.h"
#include "pmr/Players_Process.h"
#include "pmr/NetworkProcessView.h"
#include "pmr/ViewSize.h"   // PMR_DATAPACK_TEXCOUNT
#include <string.h>
#include <stdio.h>
#include <new>

extern "C" void AudioLib_SetMasterVolume(int a, int b, int c);
extern "C" int __cdecl _stricmp(const char* a, const char* b);

#define PMR_V1(n) virtual void n();
#define PMR_V4(n) PMR_V1(n##0) PMR_V1(n##1) PMR_V1(n##2) PMR_V1(n##3)
#define PMR_V16(n) PMR_V4(n##0) PMR_V4(n##1) PMR_V4(n##2) PMR_V4(n##3)

struct GameInfo
{
    char m_title[0x40];
    char m_name[0x40];
    char m_name2[0x40];
    char m_icon[0x40];
    char m_title2[0x20];
    char m_desc[0x20];
    int m_140;
    int m_144;
    char* m_data;
    u32 m_size;
};

struct ProgScript;
struct ProgScriptEntry { ProgScript* m_script; u32 m_4; };
struct ProgScriptHeader { u8 pad0[8]; ProgScript* m_script; };
#if defined(_MSC_VER)
struct MCPFontSpacing { u8 m_char; u8 pad1[3]; int m_before; int m_after; };
struct MCPFont { u16 m_texture; u8 pad2[6]; u8 m_w; u8 m_h; u8 m_count; u8 padb; int m_spacing; u8 pad10[0x10]; u32 m_numSpacings; MCPFontSpacing* m_spacings; };
#else
struct MCPFontSpacing { u8 m_char; u8 pad1[3]; float m_before; float m_after; };
struct MCPFont { u16 m_texture; u8 pad2[6]; u8 m_w; u8 m_h; u8 m_count; u8 padb; float m_spacing; u32 pad10[3]; float* m_size; u32 m_numSpacings; MCPFontSpacing* m_spacings; };
#endif
struct ClockbusterReq { u8 m_bronze, m_silver, m_gold, m_total; };
struct MCP
{
#if defined(_MSC_VER)
    u8 pad0[0x1C];
#else
    void* m_0; u32 m_stepCount; void* m_steps; const char* m_interfacePack; s32 m_10; const char* m_loadingPack; s32 m_18;
#endif
    u32 m_numScripts;
    ProgScriptEntry* m_scripts;
#if defined(_MSC_VER)
    u8 pad24[0x30 - 0x24];
#else
    const char* m_kartPack; const char* m_itemPack; u32 m_2c;
#endif
    ProgScriptHeader* m_progScript;
    u8 pad34[0x3C - 0x34];
    MCPFont* m_font;
    u32 m_numLevels;
    ClockbusterReq* m_clockbusterReqs;
};

namespace Gfx { class GFX_Base
{
public:
    void UnloadTexture(u16 id);
#if defined(_MSC_VER)
    int AddFont(u16 id, float w, float h, int count, int spacing, int first);
    void ReleaseFont(u32 font);
    void SetCharacterSpacing(int font, u8 c, int before, int after);
#else
    int AddFont(u16 id, float w, float h, u32 count, float spacing, int first);
    void ReleaseFont(u32 font);
    void SetCharacterSpacing(u32 font, u8 c, float before, float after);
#endif
}; }

struct DataPack { u8 pad[PMR_DATAPACK_TEXCOUNT]; u32 m_numTextures; u16* m_textures; };
#if !defined(_MSC_VER)
static_assert(__builtin_offsetof(DataPack, m_textures) == PMR_DATAPACK_TEXCOUNT + 4, "DataPack view: m_tex");
#endif
class FileStreaming_Process
{
public:
    int LoadDataPack(const char* name, u32 key, u32 type, bool async, u32 mode);
    DataPack* InitializeDataPack(u32 index, u32 key, bool queue);
    MCP* GetScript(DataPack* pack, u32 index);
    void RefreshTextures(DataPack* pack);
    bool ReleaseAllDataPacks(u32 key, bool force);
};

class TextConsole_Listener { public: int m_0; };
class GameBase { public: __w64 int m_0; char m_name[4]; };
class Game : public TextConsole_Listener, public GameBase
{
public:
    bool SetState(u32 hash);
};
class ProcessManager
{
public:
    void* GetProcess(u32 id);
    u32 m_0;
    GameBase* m_game;
};

struct KartCharacterInfo { u8 pad[0xA8]; u32 m_character; };
class Thing_PMR_Kart_Base
{
public:
    PMR_V1(a00) PMR_V1(a01) PMR_V1(a02) PMR_V1(a03) PMR_V1(a10) PMR_V1(a11) PMR_V1(a12) PMR_V1(a13) PMR_V1(a20)
#if !defined(_MSC_VER)
    virtual ~Thing_PMR_Kart_Base();
#endif
    PMR_V1(a21) PMR_V1(a22) PMR_V1(a23) PMR_V1(a30) PMR_V1(a31) PMR_V1(a32) PMR_V1(a33) PMR_V16(b) PMR_V16(c) PMR_V16(d) PMR_V16(e) PMR_V1(f0)
#if !defined(_MSC_VER)
    virtual bool IsOfType(u32 id); virtual u32 GetTypeID();
#endif
    PMR_V1(f1) PMR_V1(f2) PMR_V1(f3) PMR_V1(g0) PMR_V1(g1)
    virtual s16 GetCurrentMotionState();
    virtual char IsOriginalKart();
    virtual char IsGhost();
    virtual char IsPacMachine();
    u8 pad4[PMR_KPAD(0x4, 0x248)];
    KartCharacterInfo* m_info;
};

class Player_Human;
class Player_Base
{
public:
    PMR_V1(a0) PMR_VDTOR_2ND PMR_V1(a1) PMR_V1(a2) PMR_V1(a3)
    virtual Player_Human* GetPlayerHuman();
    virtual char IsHumanPlayer();
    u8 pad4[PMR_VIEW_SIZE(0x1C - 4, 0x30)];
    Player_Base* m_next;
    u8 pad20[PMR_VIEW_SIZE(0x44 - 0x20, 0x28)];
    Thing_PMR_Kart_Base* m_kart;
    u8 pad48[4];
    u32 m_playerNum;
    u8 pad50[0x5C - 0x50];
    int m_inputHandle;
    u8 m_remote;
    u8 pad61[0xAE - 0x61];
    u16 m_ae;
    void SetRaceRank(u16 rank, Player_Base** list, int n);
};
class Players_Process_PMR { public: void CompleteAllPlayers(); };
struct WorldData { u8 pad[PMR_WORLDHEADER_RULES]; GameData* m_gameData; };
class World_Process { public: WorldData* World_GetWorldData(); };

struct GameProcesses_E0 {}; struct GameProcesses_E1 {}; struct GameProcesses_E2 {}; struct GameProcesses_E3 {};
struct GameProcesses_E4 {}; struct GameProcesses_E5 {}; struct GameProcesses_E6 {};
#if defined(_MSC_VER)
struct GameProcesses_B08 { int m_0; u8 pad[0x14]; };
struct GameProcesses_B20 { int m_0; };
struct GameProcesses_B24 { Players_Process_PMR* m_0; u8 pad[0x18]; };
struct GameProcesses_B40 { int m_0; u8 pad[0x30]; };
#else
struct GameProcesses_P08 { void* pad[2]; };
struct GameProcesses_B08 { __w64 int m_0; void* pad[0x14 / 4]; };
struct GameProcesses_B20 { __w64 int m_0; };
struct GameProcesses_B24 { Players_Process_PMR* m_0; void* pad[0x18 / 4]; };
struct GameProcesses_B40 { __w64 int m_0; void* pad[0x30 / 4]; };
#endif
struct SessionLobby { u8 pad0[PMR_MATCHMAKER_ACTIVE]; __w64 int m_10; u8 pad1[PMR_MATCHMAKER_COUNT - PMR_MATCHMAKER_ACTIVE - sizeof(__w64 int)]; u8 m_numGroups; };
class Session
{
public:
    u8 pad0[PMR_NETPROC_MATCHMAKER];
    SessionLobby m_lobby;
    SessionLobby* GetLobby() { return m_lobby.m_10 ? &m_lobby : 0; }
};
#if defined(_MSC_VER)
struct GameProcesses_B74 { Session* m_0; u8 pad[4]; };
#else
struct GameProcesses_B74 { Session* m_0; void* pad[1]; };
#endif
class NetInstance;
struct NetSourceEntry;
class Network_Process;
struct GameProcesses_B7C { Network_Process* m_0; };
struct GameProcesses : public GameProcesses_E0, public GameProcesses_E1, public GameProcesses_E2, public GameProcesses_E3,
                       public GameProcesses_E4, public GameProcesses_E5, public GameProcesses_E6,
#if !defined(_MSC_VER)
                       public GameProcesses_P08,
#endif
                       public GameProcesses_B08, public GameProcesses_B20, public GameProcesses_B24,
                       public GameProcesses_B40, public GameProcesses_B74, public GameProcesses_B7C
{
};

// Network objects NetInit / NetDestroy connect to.
class NetSignal { public: virtual void V0(); PMR_VDTOR_2ND virtual void Add(void* connection, void* slot); };
namespace sbi { namespace net {
class MessageFormatter
{
public:
    virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2();
    virtual void ReadU32(MessageReader* reader, u32* value);
    virtual void V4(); virtual void V5(); virtual void V6();
    virtual void ReadU8(MessageReader* reader, u8* value);
    PMR_V1(c0)
    virtual void WriteString(const char* s, char** p, char** end);
    virtual void V10();
    virtual void WriteInt(int v, char** p);
    virtual void WriteU32(u32 v, char** p);
    virtual void WriteU16(u16 v, char** p);
    virtual void V14();
    virtual void WriteByte(u8 v, char** p);
};
struct Address { u32 m_0; u32 m_4; };
class Message
{
public:
    virtual void V0(); PMR_VDTOR_2ND
    virtual NetSignal* GetSignal();
    virtual void V2();
    virtual void Send(u8 channel, Address* to, char* buf, int len, int flags);
    static MessageFormatter* GetFormatter();
};
} }
struct NetTable { u8 pad[3 * PMR_SIZEOF_NetTypePair + PMR_NETTYPEPAIR_C]; sbi::net::Message* m_message; };
class Network_Process { public: u8 pad[PMR_NETPROC_GAME_MESSAGEPAIRS]; NetTable* m_1b04; NetInstance* Add(NetSourceBase* source); };

namespace IO
{
    class InputManager
    {
    public:
        void FFEnable(int handle, bool on);
        u8 pad0[sizeof(void*) == 8 ? 0xC : 8];
        u32 m_numInputSets;
    };
    class InputDevice { public: static void GenerateAxisTable(void* table, int count, int a, int b, float scale); };
}

struct INIEntry { char m_section[0x40]; char m_key[0x40]; char m_value[0x80]; };
struct INIBlock
{
    INIEntry m_entries[64];
    int m_count;
    INIBlock* m_next;
};
struct INICallback { char m_name[0x40]; void* m_fns[3]; };
class INIParser
{
public:
    INICallback m_callbacks[8];
    INIBlock* m_blocks;
    const char* Lookup(const char* section, const char* key, const char* def);
};

struct GameSettingsSwitchMessage
{
    u8 m_event;
    u32 m_kind;
    u32 m_index;
    void Send(sbi::net::Message* message, sbi::net::Address to);
};

// The ghost save writer (PostSaveGameData).
#if defined(_MSC_VER)
struct __declspec(align(8)) GameInfoA8 { u8 pad[0x80]; u8 m_path[0x14C - 0x80]; u32 m_size; };
#else
struct __declspec(align(8)) GameInfoA8 { u8 pad[0x80]; u8 m_path[0x148 - 0x80]; char* m_data; u32 m_size; };
#endif
struct GhostKartBuffer { char data[0x2598]; };
extern "C" void FileManager_SetProfileInfo(GameInfoA8* r);
extern "C" int File_Open(u32 a, const u8* path, u32 mode, int* b);
extern "C" void Res_Close_475B70(int f);

// FUNCTION: PMR 0x0040D9D0
void GhostState::Reset()
{
    if (m_current)
        m_current = 0;
    m_slot = -1;
    m_dirty = 0;
}

class C40D9F0_B { public: int m_0; class C40D9F0_A* m_4; };
class C40D9F0_A { public: void F45BFB0(__w64 int c); void F45BF90(C40D9F0_B* b); };
class C40D9F0 { public: void Link(C40D9F0_A* a, C40D9F0_B* b, __w64 int c); };
// FUNCTION: PMR 0x0040D9F0
void C40D9F0::Link(C40D9F0_A* a, C40D9F0_B* b, __w64 int c)
{
    a->F45BFB0(c);
    b->m_4 = a;
    a->F45BF90(b);
}

// FUNCTION: PMR 0x0040DA20
const char* INIParser::Lookup(const char* section, const char* key, const char* def)
{
    for (INIBlock* b = m_blocks; b; b = b->m_next)
    {
        for (int i = b->m_count - 1; i >= 0; i--)
        {
            if (_stricmp(section, b->m_entries[i].m_section) == 0 && _stricmp(key, b->m_entries[i].m_key) == 0)
                return b->m_entries[i].m_value;
        }
    }
    return def;
}

// FUNCTION: PMR 0x0040DAA0
void GameSettingsSwitchMessage::Send(sbi::net::Message* message, sbi::net::Address to)
{
    char buf[0xC];
    char* p = buf;
    sbi::net::MessageFormatter* w = sbi::net::Message::GetFormatter();
    u8 ch = 3;
    w->WriteByte(m_event, &p);
    if (!m_event)
    {
        ch = 2;
        w->WriteInt(m_kind, &p);
        w->WriteInt(m_index, &p);
    }
#if defined(_MSC_VER)
    message->Send(ch, &to, buf, p - buf, 1);
#else
    message->Send(ch, &to, buf, (int)(p - buf), 1);
#endif
}

// FUNCTION: PMR 0x0040DB40 // PSP: GameSettings_Process_Game::Create(const GameProcesses*)
bool GameSettings_Process_Game::Create(GameProcesses* processes)
{
    m_pGameProcesses = processes;
    return GameSettings_Process::Create((const EngineProcesses*)static_cast<GameProcesses_B08*>(processes));
}

// FUNCTION: PMR 0x0040DB70 // PSP: GameSettings_Process_Game::Destroy()
void GameSettings_Process_Game::Destroy()
{
    GameSettings_Process::Destroy();
}

// FUNCTION: PMR 0x0040DB80 // PSP: GameSettings_Process_Game::Heartbeat(ProcessManager*)
void GameSettings_Process_Game::Heartbeat(ProcessManager* pm)
{
    GameSettings_Process::Heartbeat(pm);
    if (m_powerPelletActiveTimer > 0 && m_pThingManager && !m_pThingManager->m_paused)
    {
        if (m_powerPelletActiveTimer > (int)g_iDeltaTimeMS)
            m_powerPelletActiveTimer -= g_iDeltaTimeMS;
        else
        {
            m_powerPelletActiveTimer = 0;
            m_numGhostsEaten = 0;
        }
    }
}

// FUNCTION: PMR 0x0040DBE0 // PSP: GameSettings_Process_Game::GetProfileInfo(GameInfo*, char)
void GameSettings_Process_Game::GetProfileInfo(GameInfo* info, char save)
{
    strcpy(info->m_title, "Pac-Man World Rally");
    if (save)
    {
        strcpy(info->m_name, m_globalSaveName.m_name);
        strcpy(info->m_name2, info->m_name);
        strcpy(info->m_title2, "Pac-Man World Rally");
        strcpy(info->m_desc, "Global Save Data");
        info->m_size = 0x10;
    }
    else
    {
        strcpy(info->m_name, m_genericSaveName.m_name);
        strcpy(info->m_name2, info->m_name);
        strcpy(info->m_title2, "Pac-Man World Rally");
        strcpy(info->m_desc, "Generic Save Data");
        info->m_size = 0x1280;
    }
    sprintf(info->m_icon, "%s", "PMR_Win32.ico");
    info->m_140 = GetProfileSize(save);
    info->m_144 = save ? 1 : 0x11;
    info->m_data = m_globalSaveName.m_name;
}

// FUNCTION: PMR 0x0040DDB0 // PSP: GameSettings_Process_Game::GetProfileSize(char)
u32 GameSettings_Process_Game::GetProfileSize(char save)
{
    return save ? 0x10 : 0x24668;
}

// FUNCTION: PMR 0x0040DDD0 // PSP: GameSettings_Process_Game::RefreshMCPTextures()
void GameSettings_Process_Game::RefreshMCPTextures()
{
    FileStreaming_Process* p = (FileStreaming_Process*)m_pProcessManager->GetProcess(0x128C19DB);
    if (p)
    {
        GameBase* game = m_pProcessManager->m_game;
        int q = p->LoadDataPack(game->m_name, 3, 0, 0, 1);
        DataPack* s = p->InitializeDataPack(q, 3, 1);
        if (s)
        {
            for (u32 i = 0; i < s->m_numTextures; i++)
                Singleton<Gfx::GFX_Base>::pSingleton->UnloadTexture(s->m_textures[i]);
            p->RefreshTextures(s);
        }
    }
}

// FUNCTION: PMR 0x0040DE50 // PSP: GameSettings_Process_Game::GetMCP()
MCP* GameSettings_Process_Game::GetMCP() { return m_mcp; }

// FUNCTION: PMR 0x0040DE60 // PSP: GameSettings_Process_Game::GetProgScript(unsigned int)
ProgScript* GameSettings_Process_Game::GetProgScript(u32 index)
{
    MCP* mcp = GetMCP();
    ProgScript* script = 0;
    if (GetCodeVariable(0x198, 0, 0, 0, 0))
    {
        if (mcp)
            script = mcp->m_progScript->m_script;
    }
    else if (mcp && index < mcp->m_numScripts)
        script = mcp->m_scripts[index].m_script;
    return script;
}

// FUNCTION: PMR 0x0040DEB0 // PSP: GameSettings_Process_Game::RestartCurrentLevel()
void GameSettings_Process_Game::RestartCurrentLevel()
{
    Game* game = static_cast<Game*>(m_pProcessManager->m_game);
    GameSettings_Process::RestartCurrentLevel();
    if (game)
    {
        AudioLib_SetMasterVolume(0, 1, 0);
        game->SetState(0x1299AD18);
        PauseGame(0, 1);
    }
}

// FUNCTION: PMR 0x0040DF00 // PSP: GameSettings_Process_Game::EndLevel(char, unsigned char)
void GameSettings_Process_Game::EndLevel(char kind, u8 mode)
{
    Game* game = static_cast<Game*>(m_pProcessManager->m_game);
    GameSettings_Process::EndLevel(kind, mode);
    if (game)
        game->SetState(0x1299AD18);
}

// FUNCTION: PMR 0x0040DF40 // PSP: GameSettings_Process_Game::GetGameData()
GameData* GameSettings_Process_Game::GetGameData()
{
    GameData* r = 0;
    if (m_pThingManager->m_pWorld && m_pThingManager->m_pWorld->World_GetWorldData())
        r = m_pThingManager->m_pWorld->World_GetWorldData()->m_gameData;
    return r;
}

// FUNCTION: PMR 0x0040DF80 // PSP: GameSettings_Process_Game::GetCV_PMR_CLOCKBUSTER_GET_BRONZE_REQ(unsigned int)
u8 GameSettings_Process_Game::GetCV_PMR_CLOCKBUSTER_GET_BRONZE_REQ(u32 level)
{
    u8 r = 0;
    if (level == (u32)-1)
        level = GetCodeVariable(0x6A, 0, 0, 0, 0);
    MCP* mcp = m_mcp;
    if (mcp && level < mcp->m_numLevels)
        r = mcp->m_clockbusterReqs[level].m_bronze;
    return r;
}

// FUNCTION: PMR 0x0040DFC0 // PSP: GameSettings_Process_Game::GetCV_PMR_CLOCKBUSTER_GET_SILVER_REQ(unsigned int)
u8 GameSettings_Process_Game::GetCV_PMR_CLOCKBUSTER_GET_SILVER_REQ(u32 level)
{
    u8 r = 0;
    if (level == (u32)-1)
        level = GetCodeVariable(0x6A, 0, 0, 0, 0);
    MCP* mcp = m_mcp;
    if (mcp && level < mcp->m_numLevels)
        r = mcp->m_clockbusterReqs[level].m_silver;
    return r;
}

// FUNCTION: PMR 0x0040E000 // PSP: GameSettings_Process_Game::GetCV_PMR_CLOCKBUSTER_GET_GOLD_REQ(unsigned int)
u8 GameSettings_Process_Game::GetCV_PMR_CLOCKBUSTER_GET_GOLD_REQ(u32 level)
{
    u8 r = 0;
    if (level == (u32)-1)
        level = GetCodeVariable(0x6A, 0, 0, 0, 0);
    MCP* mcp = m_mcp;
    if (mcp && level < mcp->m_numLevels)
        r = mcp->m_clockbusterReqs[level].m_gold;
    return r;
}

// FUNCTION: PMR 0x0040E040 // PSP: GameSettings_Process_Game::GetCV_PMR_CLOCKBUSTER_GET_TOTAL(unsigned int)
u8 GameSettings_Process_Game::GetCV_PMR_CLOCKBUSTER_GET_TOTAL(u32 level)
{
    u8 r = 0;
    if (level == (u32)-1)
        level = GetCodeVariable(0x6A, 0, 0, 0, 0);
    MCP* mcp = m_mcp;
    if (mcp && level < mcp->m_numLevels)
        r = mcp->m_clockbusterReqs[level].m_total;
    return r;
}

// FUNCTION: PMR 0x0040E080 // PSP: GameSettings_Process_Game::GetCV_ANY_CIRCUIT_JUST_UNLOCKED()
char GameSettings_Process_Game::GetCV_ANY_CIRCUIT_JUST_UNLOCKED()
{
    for (u32 i = 0; i < 7; i++)
        for (u32 j = 0; j < 4; j++)
            if (m_circuitDifficulties[i][j].m_lockedMode == 2)
                return true;
    return false;
}

// FUNCTION: PMR 0x0040E0C0 // PSP: GameSettings_Process_Game::GetCV_ANY_LEVEL_JUST_UNLOCKED()
char GameSettings_Process_Game::GetCV_ANY_LEVEL_JUST_UNLOCKED()
{
    for (u32 i = 0; i < 16; i++)
        if (m_levelLockedMode[i] == 2)
            return true;
    return false;
}

// FUNCTION: PMR 0x0040E0E0 // PSP: GameSettings_Process_Game::GetCV_ANY_TIME_TRIAL_JUST_UNLOCKED()
char GameSettings_Process_Game::GetCV_ANY_TIME_TRIAL_JUST_UNLOCKED()
{
    for (u32 i = 0; i < 16; i++)
        if (m_timeTrialLevels[i].m_lockedMode == 2)
            return true;
    return false;
}

// FUNCTION: PMR 0x0040E100 // PSP: GameSettings_Process_Game::GetCV_ANY_LETTER_HUNT_JUST_UNLOCKED()
char GameSettings_Process_Game::GetCV_ANY_LETTER_HUNT_JUST_UNLOCKED()
{
    for (u32 i = 0; i < 16; i++)
        if (m_letterHuntLevels[i].m_lockedMode == 2)
            return true;
    return false;
}

// FUNCTION: PMR 0x0040E120 // PSP: GameSettings_Process_Game::GetCV_ANY_CLOCKBUSTER_JUST_UNLOCKED()
char GameSettings_Process_Game::GetCV_ANY_CLOCKBUSTER_JUST_UNLOCKED()
{
    for (u32 i = 0; i < 16; i++)
        if (m_clockbusterLevels[i].m_lockedMode == 2)
            return true;
    return false;
}

// FUNCTION: PMR 0x0040E140 // PSP: GameSettings_Process_Game::GetCV_ANY_BATTLE_JUST_UNLOCKED()
char GameSettings_Process_Game::GetCV_ANY_BATTLE_JUST_UNLOCKED()
{
    for (u32 i = 0; i < 6; i++)
        if (m_battleLevelLockedMode[i] == 2)
            return true;
    return false;
}

// FUNCTION: PMR 0x0040E160 // PSP: GameSettings_Process_Game::GetCV_ANY_CHARACTER_JUST_UNLOCKED()
char GameSettings_Process_Game::GetCV_ANY_CHARACTER_JUST_UNLOCKED()
{
    for (u32 i = 0; i < 17; i++)
        if (m_characterLockedMode[i] == 2)
            return true;
    return false;
}

// FUNCTION: PMR 0x0040E180 // PSP: GameSettings_Process_Game::GetCV_ANY_DIFFICULTY_JUST_UNLOCKED()
char GameSettings_Process_Game::GetCV_ANY_DIFFICULTY_JUST_UNLOCKED()
{
    for (u32 i = 0; i < 4; i++)
        if (m_difficultyLockedMode[i] == 2)
            return true;
    return false;
}

// FUNCTION: PMR 0x0040E1A0 // PSP: GameSettings_Process_Game::GetCV_ANY_WEAPONS_JUST_UNLOCKED()
char GameSettings_Process_Game::GetCV_ANY_WEAPONS_JUST_UNLOCKED()
{
    for (u32 i = 0; i < 13; i++)
        if (m_weaponLockedMode[i] == 2)
            return true;
    return false;
}

// FUNCTION: PMR 0x0040E1C0 // PSP: GameSettings_Process_Game::GetCV_NEXT_LEVEL_NUMBER()
u32 GameSettings_Process_Game::GetCV_NEXT_LEVEL_NUMBER()
{
    u32 v = GetCodeVariable(0x6A, 0, 0, 0, 0);
    if (v < 14)
        return v + 1;
    return 0;
}

// FUNCTION: PMR 0x0040E1E0 // PSP: GameSettings_Process_Game::GetCV_NEXT_TIME_TRIAL_LEVEL_UNLOCKED()
char GameSettings_Process_Game::GetCV_NEXT_TIME_TRIAL_LEVEL_UNLOCKED()
{
    if (m_timeTrialLevels[GetCV_NEXT_LEVEL_NUMBER()].m_lockedMode == 0)
        return true;
    return false;
}

// FUNCTION: PMR 0x0040E230 // PSP: GameSettings_Process_Game::GetCV_NEXT_LETTER_HUNT_LEVEL_UNLOCKED()
char GameSettings_Process_Game::GetCV_NEXT_LETTER_HUNT_LEVEL_UNLOCKED()
{
    if (m_letterHuntLevels[GetCV_NEXT_LEVEL_NUMBER()].m_lockedMode == 0)
        return true;
    return false;
}

// FUNCTION: PMR 0x0040E280 // PSP: GameSettings_Process_Game::GetCV_NEXT_CLOCKBUSTER_LEVEL_UNLOCKED()
char GameSettings_Process_Game::GetCV_NEXT_CLOCKBUSTER_LEVEL_UNLOCKED()
{
    u32 i = GetCV_NEXT_LEVEL_NUMBER();
    if (m_clockbusterLevels[i].m_lockedMode == 0)
        return true;
    return false;
}

// FUNCTION: PMR 0x0040E2C0
u32 GameSettings_Process_Game::GetMEMCARD_CIRCUIT_DIFFICULTY_LOCKED_MODE(u32 circuit, u32 difficulty)
{
    return m_circuitDifficulties[circuit][difficulty].m_lockedMode;
}

// FUNCTION: PMR 0x0040E2E0
char GameSettings_Process_Game::GetMEMCARD_CIRCUIT_DIFFICULTY_NEW_RECORD(u32 circuit, u32 difficulty)
{
    return m_circuitDifficulties[circuit][difficulty].m_newRecord;
}

// FUNCTION: PMR 0x0040E300
u8 GameSettings_Process_Game::GetMEMCARD_CIRCUIT_DIFFICULTY_AWARD_LEVEL(u32 circuit, u32 difficulty)
{
    return m_circuitDifficulties[circuit][difficulty].m_awardLevel;
}

// FUNCTION: PMR 0x0040E320
u32 GameSettings_Process_Game::GetMEMCARD_CIRCUIT_DIFFICULTY_TOTAL_POINTS(u32 circuit, u32 difficulty)
{
    return m_circuitDifficulties[circuit][difficulty].m_totalPoints;
}

// FUNCTION: PMR 0x0040E340
u32 GameSettings_Process_Game::GetMEMCARD_CIRCUIT_DIFFICULTY_TOTAL_RACE_TIME(u32 circuit, u32 difficulty)
{
    return m_circuitDifficulties[circuit][difficulty].m_totalRaceTime;
}

// FUNCTION: PMR 0x0040E360
u8 GameSettings_Process_Game::GetMEMCARD_CIRCUIT_DIFFICULTY_CHARACTER_USED(u32 circuit, u32 difficulty)
{
    return m_circuitDifficulties[circuit][difficulty].m_characterUsed;
}

// FUNCTION: PMR 0x0040E380
u32 GameSettings_Process_Game::GetMEMCARD_TIME_TRIAL_LEVEL_LOCKED_MODE(u32 level)
{
    return m_timeTrialLevels[level].m_lockedMode;
}

// FUNCTION: PMR 0x0040E3A0
u32 GameSettings_Process_Game::GetMEMCARD_TIME_TRIAL_LEVEL_TESTER_GHOST_LOCKED_MODE(u32 level)
{
    return m_timeTrialLevels[level].m_testerGhostLockedMode;
}

// FUNCTION: PMR 0x0040E3C0
char GameSettings_Process_Game::GetMEMCARD_TIME_TRIAL_LEVEL_GHOST_DATA_EXISTS(u32 level)
{
    return m_timeTrialLevels[level].m_ghostDataExists;
}

// FUNCTION: PMR 0x0040E3E0
u8 GameSettings_Process_Game::GetMEMCARD_TIME_TRIAL_LEVEL_BEST_LAP_INITIALS(u32 level, u8 i)
{
    return m_timeTrialLevels[level].m_bestLapInitials[i];
}

// FUNCTION: PMR 0x0040E400
u8 GameSettings_Process_Game::GetMEMCARD_TIME_TRIAL_LEVEL_BEST_LAP_CHARACTER_USED(u32 level)
{
    return m_timeTrialLevels[level].m_bestLapCharacterUsed;
}

// FUNCTION: PMR 0x0040E420
u32 GameSettings_Process_Game::GetMEMCARD_TIME_TRIAL_LEVEL_BEST_LAP_TIME(u32 level)
{
    return m_timeTrialLevels[level].m_bestLapTime;
}

// FUNCTION: PMR 0x0040E440
char GameSettings_Process_Game::GetMEMCARD_TIME_TRIAL_LEVEL_BEST_LAP_NEW_RECORD(u32 level)
{
    return m_timeTrialLevels[level].m_bestLapNewRecord;
}

// FUNCTION: PMR 0x0040E460
u8 GameSettings_Process_Game::GetMEMCARD_TIME_TRIAL_LEVEL_NEW_RECORD(u32 level, u32 place)
{
    return m_timeTrialLevels[level].m_newRecord;
}

// FUNCTION: PMR 0x0040E480 // PSP: GameSettings_Process_Game::GetMEMCARD_TIME_TRIAL_LEVEL_PLACE_INITIALS(unsigned int, unsigned int, unsigned char)
u8 GameSettings_Process_Game::GetMEMCARD_TIME_TRIAL_LEVEL_PLACE_INITIALS(u32 level, u32 place, u8 i)
{
    return m_timeTrialLevels[level].m_places[place].m_initials[i];
}

// FUNCTION: PMR 0x0040E4B0
u8 GameSettings_Process_Game::GetMEMCARD_TIME_TRIAL_LEVEL_PLACE_CHARACTER_USED(u32 level, u32 place)
{
    return m_timeTrialLevels[level].m_places[place].m_characterUsed;
}

// FUNCTION: PMR 0x0040E4D0
u32 GameSettings_Process_Game::GetMEMCARD_TIME_TRIAL_LEVEL_PLACE_BEST_RACE_TIME(u32 level, u32 place)
{
    return m_timeTrialLevels[level].m_places[place].m_bestRaceTime;
}

// FUNCTION: PMR 0x0040E4F0
u32 GameSettings_Process_Game::GetMEMCARD_LETTER_HUNT_LEVEL_LOCKED_MODE(u32 level)
{
    return m_letterHuntLevels[level].m_lockedMode;
}

// FUNCTION: PMR 0x0040E510
u8 GameSettings_Process_Game::GetMEMCARD_LETTER_HUNT_LEVEL_NEW_RECORD(u32 level, u32 place)
{
    return m_letterHuntLevels[level].m_newRecord;
}

// FUNCTION: PMR 0x0040E530 // PSP: GameSettings_Process_Game::GetMEMCARD_LETTER_HUNT_LEVEL_PLACE_AWARD_LEVEL(unsigned int, unsigned int)
u8 GameSettings_Process_Game::GetMEMCARD_LETTER_HUNT_LEVEL_PLACE_AWARD_LEVEL(u32 level, u32 place)
{
    return m_letterHuntLevels[level].m_places[place].m_awardLevel;
}

// FUNCTION: PMR 0x0040E550 // PSP: GameSettings_Process_Game::GetMEMCARD_LETTER_HUNT_LEVEL_PLACE_CHARACTER_USED(unsigned int, unsigned int)
u8 GameSettings_Process_Game::GetMEMCARD_LETTER_HUNT_LEVEL_PLACE_CHARACTER_USED(u32 level, u32 place)
{
    return m_letterHuntLevels[level].m_places[place].m_characterUsed;
}

// FUNCTION: PMR 0x0040E570 // PSP: GameSettings_Process_Game::GetMEMCARD_LETTER_HUNT_LEVEL_PLACE_INITIALS(unsigned int, unsigned int, unsigned char)
u8 GameSettings_Process_Game::GetMEMCARD_LETTER_HUNT_LEVEL_PLACE_INITIALS(u32 level, u32 place, u8 i)
{
    return m_letterHuntLevels[level].m_places[place].m_initials[i];
}

// FUNCTION: PMR 0x0040E5A0 // PSP: GameSettings_Process_Game::GetMEMCARD_LETTER_HUNT_LEVEL_PLACE_TOTAL_RACE_TIME(unsigned int, unsigned int)
u32 GameSettings_Process_Game::GetMEMCARD_LETTER_HUNT_LEVEL_PLACE_TOTAL_RACE_TIME(u32 level, u32 place)
{
    return m_letterHuntLevels[level].m_places[place].m_totalRaceTime;
}

// FUNCTION: PMR 0x0040E5C0
u8 GameSettings_Process_Game::GetMEMCARD_CLOCKBUSTER_LEVEL_NEW_RECORD(u32 level, u32 place)
{
    return m_clockbusterLevels[level].m_newRecord;
}

// FUNCTION: PMR 0x0040E5E0
u32 GameSettings_Process_Game::GetMEMCARD_CLOCKBUSTER_LEVEL_LOCKED_MODE(u32 level)
{
    return m_clockbusterLevels[level].m_lockedMode;
}

// FUNCTION: PMR 0x0040E600 // PSP: GameSettings_Process_Game::GetMEMCARD_CLOCKBUSTER_LEVEL_PLACE_AWARD_LEVEL(unsigned int, unsigned int)
u8 GameSettings_Process_Game::GetMEMCARD_CLOCKBUSTER_LEVEL_PLACE_AWARD_LEVEL(u32 level, u32 place)
{
    return m_clockbusterLevels[level].m_places[place].m_awardLevel;
}

// FUNCTION: PMR 0x0040E630 // PSP: GameSettings_Process_Game::GetMEMCARD_CLOCKBUSTER_LEVEL_PLACE_CHARACTER_USED(unsigned int, unsigned int)
u8 GameSettings_Process_Game::GetMEMCARD_CLOCKBUSTER_LEVEL_PLACE_CHARACTER_USED(u32 level, u32 place)
{
    return m_clockbusterLevels[level].m_places[place].m_characterUsed;
}

// FUNCTION: PMR 0x0040E650 // PSP: GameSettings_Process_Game::GetMEMCARD_CLOCKBUSTER_LEVEL_PLACE_INITIALS(unsigned int, unsigned int, unsigned char)
u8 GameSettings_Process_Game::GetMEMCARD_CLOCKBUSTER_LEVEL_PLACE_INITIALS(u32 level, u32 place, u8 i)
{
    return m_clockbusterLevels[level].m_places[place].m_initials[i];
}

// FUNCTION: PMR 0x0040E680 // PSP: GameSettings_Process_Game::GetMEMCARD_CLOCKBUSTER_LEVEL_PLACE_NUM_PAC_DOTS(unsigned int, unsigned int)
u32 GameSettings_Process_Game::GetMEMCARD_CLOCKBUSTER_LEVEL_PLACE_NUM_PAC_DOTS(u32 level, u32 place)
{
    return m_clockbusterLevels[level].m_places[place].m_numPacDots;
}

// FUNCTION: PMR 0x0040E6A0 // PSP: GameSettings_Process_Game::GetMEMCARD_CLOCKBUSTER_LEVEL_PLACE_TOTAL_RACE_TIME(unsigned int, unsigned int)
u32 GameSettings_Process_Game::GetMEMCARD_CLOCKBUSTER_LEVEL_PLACE_TOTAL_RACE_TIME(u32 level, u32 place)
{
    return m_clockbusterLevels[level].m_places[place].m_totalRaceTime;
}

// FUNCTION: PMR 0x0040E6C0
u32 GameSettings_Process_Game::GetMEMCARD_BATTLE_LEVEL_LOCKED_MODE(u32 level)
{
    return m_battleLevelLockedMode[level];
}

// FUNCTION: PMR 0x0040E6D0 // PSP: GameSettings_Process_Game::GetMEMCARD_CHARACTER_LOCKED_MODE(unsigned int)
u32 GameSettings_Process_Game::GetMEMCARD_CHARACTER_LOCKED_MODE(u32 character)
{
    u32* v = m_characterLockedMode;
    if (character == 16 || character == 14)
        v[character] = 1;
    return v[character];
}

// FUNCTION: PMR 0x0040E700 // PSP: GameSettings_Process_Game::GetCV_1P_CHAR_SELECTION_WHEEL_CHARACTER_LOCKED(unsigned int)
char GameSettings_Process_Game::GetCV_1P_CHAR_SELECTION_WHEEL_CHARACTER_LOCKED(u32 character)
{
    int i;
    switch (character)
    {
    case 1: i = 1; break;
    case 2: i = 2; break;
    case 3: i = 5; break;
    case 4: i = 8; break;
    case 5: i = 6; break;
    case 6: i = 4; break;
    case 7: i = 10; break;
    case 8: i = 12; break;
    case 10: i = 13; break;
    case 11: i = 11; break;
    case 12: i = 15; break;
    case 13: i = 3; break;
    case 14: i = 9; break;
    case 15: i = 7; break;
    default: return false;
    }
    if (m_characterLockedMode[i] == 1)
        return true;
    return false;
}

// FUNCTION: PMR 0x0040E870
u32 GameSettings_Process_Game::GetMEMCARD_LEVEL_LOCKED_MODE(u32 level)
{
    return m_levelLockedMode[level];
}

// FUNCTION: PMR 0x0040E880
u32 GameSettings_Process_Game::GetMEMCARD_DIFFICULTY_LOCKED_MODE(u32 difficulty)
{
    return m_difficultyLockedMode[difficulty];
}

// FUNCTION: PMR 0x0040E890
u8 GameSettings_Process_Game::GetCV_CURRENT_DIFFICULTY_MAX()
{
    u8 r = 2;
    if (!GetMEMCARD_DIFFICULTY_LOCKED_MODE(3))
        r = 3;
    return r;
}

// FUNCTION: PMR 0x0040E8A0
u8 GameSettings_Process_Game::GetMEMCARD_INITIALS(u8 i)
{
    return m_memcardInitials[i];
}

// FUNCTION: PMR 0x0040E8B0
u32 GameSettings_Process_Game::GetMEMCARD_CREDITS_LOCKED_MODE()
{
    return m_creditsLockedMode;
}

// FUNCTION: PMR 0x0040E8C0
u32 GameSettings_Process_Game::GetCV_MEMCARD_TOTAL_GHOSTS_EATEN()
{
    return m_memcardTotalGhostsEaten;
}

// FUNCTION: PMR 0x0040E8D0
char GameSettings_Process_Game::GetMEMCARD_DISABLE_PACMACHINE_CAMERA()
{
    return m_disablePacmachineCamera;
}

// FUNCTION: PMR 0x0040E8E0 // PSP: GameSettings_Process_Game::GetMEMCARD_WEAPON_LOCKED_MODE(unsigned int)
u32 GameSettings_Process_Game::GetMEMCARD_WEAPON_LOCKED_MODE(u32 weapon)
{
    u32 r = 0;
    if (weapon < 32)
        r = m_weaponLockedMode[weapon];
    return r;
}

// FUNCTION: PMR 0x0040E900 // PSP: GameSettings_Process_Game::GetCV_PMR_PLAYER_INVENTORY(unsigned int, unsigned int)
u32 GameSettings_Process_Game::GetCV_PMR_PLAYER_INVENTORY(u32 player, u32 item)
{
    u32 r = 0;
    if (player > 0 && player <= 8)
        r = GetPlayerInventory(player, item);
    return r;
}

// FUNCTION: PMR 0x0040E960 // PSP: GameSettings_Process_Game::GetCV_PMR_SWITCH(unsigned int, unsigned int)
u32 GameSettings_Process_Game::GetCV_PMR_SWITCH(u32 kind, u32 index)
{
    u32 r = 0;
    if (kind < 13 && index > 0 && index < 10)
        r = m_switches[kind][index - 1];
    return r;
}

// FUNCTION: PMR 0x0040E990
u32 GameSettings_Process_Game::GetCV_PMR_POWERPELLET_ACTIVE_TIMER()
{
    return m_powerPelletActiveTimer;
}

// FUNCTION: PMR 0x0040E9A0
u32 GameSettings_Process_Game::GetCV_LOCALMACHINE_PLAYER()
{
    return m_localMachinePlayer;
}

// FUNCTION: PMR 0x0040E9B0 // PSP: GameSettings_Process_Game::GetCV_PLAYER_RACECOMPLETE(unsigned int)
u32 GameSettings_Process_Game::GetCV_PLAYER_RACECOMPLETE(u32 player)
{
    if (m_raceComplete == 0 && m_players[(int)(player - 1)].m_lapsCompleted < m_totalLaps)
        return 0;
    return 1;
}

// FUNCTION: PMR 0x0040E9F0
u32 GameSettings_Process_Game::GetCV_PLAYER_NUM_GHOSTS_EATEN()
{
    return m_numGhostsEaten;
}

// FUNCTION: PMR 0x0040EA00 // PSP: GameSettings_Process_Game::GetCV_PLAYER_IN_TURBO(unsigned int)
u32 GameSettings_Process_Game::GetCV_PLAYER_IN_TURBO(u32 player)
{
    u32 r = 0;
    if (player > 0 && player <= 8)
        r = m_players[player - 1].m_inTurbo;
    return r;
}

// FUNCTION: PMR 0x0040EA30 // PSP: GameSettings_Process_Game::GetCV_PLAYER_TELEPORTING(unsigned int)
u32 GameSettings_Process_Game::GetCV_PLAYER_TELEPORTING(u32 player)
{
    u32 r = 0;
    if (player > 0 && player <= 8)
        r = m_players[player - 1].m_teleporting;
    return r;
}

// FUNCTION: PMR 0x0040EA60 // PSP: GameSettings_Process_Game::GetCV_PLAYER_WITHLEADERWEAPON()
u32 GameSettings_Process_Game::GetCV_PLAYER_WITHLEADERWEAPON()
{
    for (u32 i = 0; i < 8; i++)
        if (m_players[i].m_withLeaderWeapon == 1)
            return i + 1;
    return 0;
}

// FUNCTION: PMR 0x0040EA80 // PSP: GameSettings_Process_Game::GetCV_PLAYER_HASWEAPON(unsigned int)
u32 GameSettings_Process_Game::GetCV_PLAYER_HASWEAPON(u32 player)
{
    u32 r = 0;
    if (player > 0 && player <= 8)
        r = m_players[player - 1].m_hasWeapon;
    return r;
}

// FUNCTION: PMR 0x0040EAB0 // PSP: GameSettings_Process_Game::GetCV_RACECOMPLETE()
u32 GameSettings_Process_Game::GetCV_RACECOMPLETE()
{
    return m_raceComplete;
}

// FUNCTION: PMR 0x0040EAC0
u32 GameSettings_Process_Game::GetCV_TOTAL_LAPS()
{
    return m_totalLaps;
}

// FUNCTION: PMR 0x0040EAD0
u32 GameSettings_Process_Game::GetCV_RACE_TIMER_PAUSED()
{
    return m_raceTimerPaused;
}

// FUNCTION: PMR 0x0040EAE0 // PSP: GameSettings_Process_Game::GetCV_PLAYER_ID_AT_RANK(unsigned int)
u32 GameSettings_Process_Game::GetCV_PLAYER_ID_AT_RANK(u32 rank)
{
    u32 r = 0;
    if (rank > 0 && rank <= 8)
        r = m_rankPlayer[rank - 1];
    return r;
}

// FUNCTION: PMR 0x0040EB00 // PSP: GameSettings_Process_Game::GetCV_PLAYER_LAPS_COMPLETED(unsigned int)
u32 GameSettings_Process_Game::GetCV_PLAYER_LAPS_COMPLETED(u32 player)
{
    u32 r = 0;
    if (player > 0 && player <= 8)
        r = m_players[player - 1].m_lapsCompleted;
    return r;
}

// FUNCTION: PMR 0x0040EB30 // PSP: GameSettings_Process_Game::GetCV_PLAYER_RACE_POSITION(unsigned int)
u32 GameSettings_Process_Game::GetCV_PLAYER_RACE_POSITION(u32 player)
{
    u32 r = 0;
    if (player > 0 && player <= 8)
        r = m_players[player - 1].m_racePosition;
    return r;
}

// FUNCTION: PMR 0x0040EB60 // PSP: GameSettings_Process_Game::GetCV_PLAYER_NUM_AT_RANK(unsigned int)
u32 GameSettings_Process_Game::GetCV_PLAYER_NUM_AT_RANK(u32 rank)
{
    u32 player;
    for (player = 1; player <= 8; player++)
        if (m_players[player - 1].m_racePosition == rank)
            break;
    return player;
}

// FUNCTION: PMR 0x0040EB90 // PSP: GameSettings_Process_Game::GetCV_PLAYER_GOING_THE_RIGHT_DIRECTION(unsigned int)
u32 GameSettings_Process_Game::GetCV_PLAYER_GOING_THE_RIGHT_DIRECTION(u32 player)
{
    u32 r = 0;
    if (player <= 8)
        r = m_players[(int)(player - 1)].m_goingTheRightDirection;
    return r;
}

// FUNCTION: PMR 0x0040EBC0 // PSP: GameSettings_Process_Game::GetCV_PLAYER_CURRENT_KART_ANIMATION_STATE(unsigned int)
u32 GameSettings_Process_Game::GetCV_PLAYER_CURRENT_KART_ANIMATION_STATE(u32 player)
{
    u32 r = 0;
    if (player <= 8)
    {
        Players_Process* players = m_pThingManager->m_pPlayers;
        Player_Base* p = players->GetPlayerByNum(player);
        if (p)
        {
            Thing_PMR_Kart_Base* kart = p->m_kart;
            if (kart)
                r = kart->GetCurrentMotionState();
        }
    }
    return r;
}

// FUNCTION: PMR 0x0040EC00 // PSP: GameSettings_Process_Game::GetCV_PLAYER_SHORT_CIRCUITED_TRACK(unsigned int)
u32 GameSettings_Process_Game::GetCV_PLAYER_SHORT_CIRCUITED_TRACK(u32 player)
{
    u32 r = 0;
    if (player <= 8)
        r = m_players[(int)(player - 1)].m_shortCircuitedTrack != 0;
    return r;
}

// FUNCTION: PMR 0x0040EC30 // PSP: GameSettings_Process_Game::GetCV_PLAYER_LAP_TIME(unsigned int, unsigned int)
u32 GameSettings_Process_Game::GetCV_PLAYER_LAP_TIME(u32 player, u32 lap)
{
    u32 r = 0;
    if (player <= 8 && lap < m_totalLaps) {
        if (lap <= m_players[(int)(player - 1)].m_lapsCompleted)
            r = m_players[(int)(player - 1)].m_lapTimes[lap];
        else
            r = 0;
    }
    return r;
}

// FUNCTION: PMR 0x0040EC80 // PSP: GameSettings_Process_Game::GetCV_PMR_PLAYER_PERCH_POINT_OCCUPIED(unsigned int, unsigned int)
u32 GameSettings_Process_Game::GetCV_PMR_PLAYER_PERCH_POINT_OCCUPIED(u32 player, u32 point)
{
    u32 r = 0;
    if (player <= 8 && point < 8)
        r = (m_players[(int)(player - 1)].m_perchPoints & (1 << point)) != 0;
    return r;
}

// FUNCTION: PMR 0x0040ECC0 // PSP: GameSettings_Process_Game::GetCV_PLAYER_RACE_TIME(unsigned int)
u32 GameSettings_Process_Game::GetCV_PLAYER_RACE_TIME(u32 player)
{
    u32 r = 0;
    if (player <= 8)
        r = m_players[(int)(player - 1)].m_raceTime;
    return r;
}

// FUNCTION: PMR 0x0040ECF0
u32 GameSettings_Process_Game::GetCV_PLAYER_LEADER_WEAPON_TARGET()
{
    return m_leaderWeaponTarget;
}

// FUNCTION: PMR 0x0040ED00 // PSP: GameSettings_Process_Game::GetCV_PLAYER_AT_RANK_TOTAL_TIME(unsigned int)
u32 GameSettings_Process_Game::GetCV_PLAYER_AT_RANK_TOTAL_TIME(u32 rank)
{
    u32 r = 0;
    if (rank > 0 && rank <= 8)
        r = m_rankTime[rank - 1];
    return r;
}

// FUNCTION: PMR 0x0040ED20 // PSP: GameSettings_Process_Game::GetCV_PMR_GAMEMODE()
u32 GameSettings_Process_Game::GetCV_PMR_GAMEMODE()
{
    return m_gameMode;
}

// FUNCTION: PMR 0x0040ED30 // PSP: GameSettings_Process_Game::GetCV_PMR_ARENA_STARTING_TIMER()
u32 GameSettings_Process_Game::GetCV_PMR_ARENA_STARTING_TIMER() { return m_arenaStartingTimer; }

// FUNCTION: PMR 0x0040ED40 // PSP: GameSettings_Process_Game::GetCV_PLAYER_FREEZE_TIMER(unsigned int)
u32 GameSettings_Process_Game::GetCV_PLAYER_FREEZE_TIMER(u32 player)
{
    u32 r = 0;
    if (player <= 8)
        r = m_players[(int)(player - 1)].m_freezeTimer;
    return r;
}

// FUNCTION: PMR 0x0040ED70
u32 GameSettings_Process_Game::GetCV_PMR_RACE_ON_FINAL_LAP()
{
    return m_raceOnFinalLap;
}

// FUNCTION: PMR 0x0040ED80
u32 GameSettings_Process_Game::GetCV_PMR_ARENA_CURRENT_TIMER()
{
    return m_arenaCurrentTimer;
}

// FUNCTION: PMR 0x0040ED90 // PSP: GameSettings_Process_Game::GetCV_PMR_ARENA_RESPAWN_MODE()
u32 GameSettings_Process_Game::GetCV_PMR_ARENA_RESPAWN_MODE() { return m_arenaRespawnMode; }

// FUNCTION: PMR 0x0040EDA0 // PSP: GameSettings_Process_Game::GetCV_PMR_ARENA_STARTING_KILLS()
u32 GameSettings_Process_Game::GetCV_PMR_ARENA_STARTING_KILLS() { return m_arenaStartingKills; }

// FUNCTION: PMR 0x0040EDB0 // PSP: GameSettings_Process_Game::GetCV_PMR_ARENA_STARTING_HITPOINTS()
u32 GameSettings_Process_Game::GetCV_PMR_ARENA_STARTING_HITPOINTS() { return m_arenaStartingHitpoints; }

// FUNCTION: PMR 0x0040EDC0 // PSP: GameSettings_Process_Game::GetCV_PMR_ARENA_PLAYER_CURRENT_HITPOINTS(unsigned int)
u32 GameSettings_Process_Game::GetCV_PMR_ARENA_PLAYER_CURRENT_HITPOINTS(u32 player)
{
    u32 r = 0;
    if (player <= 8)
        r = m_players[(int)(player - 1)].m_arenaHitpoints;
    return r;
}

// FUNCTION: PMR 0x0040EDF0 // PSP: GameSettings_Process_Game::GetCV_PMR_ARENA_PLAYER_CURRENT_KILLS(unsigned int)
u32 GameSettings_Process_Game::GetCV_PMR_ARENA_PLAYER_CURRENT_KILLS(u32 player)
{
    u32 r = 0;
    if (player <= 8)
        r = m_players[(int)(player - 1)].m_arenaKills;
    return r;
}

// FUNCTION: PMR 0x0040EE20 // PSP: GameSettings_Process_Game::GetCV_PMR_CLASSIC_NUM_CYCLES()
u32 GameSettings_Process_Game::GetCV_PMR_CLASSIC_NUM_CYCLES() { return m_classicNumCycles; }

// FUNCTION: PMR 0x0040EE30 // PSP: GameSettings_Process_Game::GetCV_PMR_ARENA_PLAYER_COMPLETE(unsigned int)
u32 GameSettings_Process_Game::GetCV_PMR_ARENA_PLAYER_COMPLETE(u32 player)
{
    u32 r = 0;
    if (player <= 8)
        r = m_players[(int)(player - 1)].m_arenaComplete != 0;
    return r;
}

// FUNCTION: PMR 0x0040EE60
u32 GameSettings_Process_Game::GetCV_PMR_ARENA_COMPLETE()
{
    return m_arenaComplete != 0;
}

// FUNCTION: PMR 0x0040EE70 // PSP: GameSettings_Process_Game::GetCV_PMR_ARENA_PLAYER_WINS_TALLY(unsigned int)
u32 GameSettings_Process_Game::GetCV_PMR_ARENA_PLAYER_WINS_TALLY(u32 player)
{
    u32 r = 0;
    if (player <= 8)
        r = m_arenaWinsTally[(int)(player - 1)];
    return r;
}

// FUNCTION: PMR 0x0040EE90 // PSP: GameSettings_Process_Game::GetCV_PMR_ARENA_PLAYER_IS_OVERALL_LEADER(unsigned int)
u32 GameSettings_Process_Game::GetCV_PMR_ARENA_PLAYER_IS_OVERALL_LEADER(u32 player)
{
    u32 r = 0;
    if (player <= 8)
        r = m_players[(int)(player - 1)].m_arenaOverallLeader;
    return r;
}

// FUNCTION: PMR 0x0040EEC0 // PSP: GameSettings_Process_Game::GetCV_PMR_ARENA_PLAYER_CURRENT_DEATHS(unsigned int)
u32 GameSettings_Process_Game::GetCV_PMR_ARENA_PLAYER_CURRENT_DEATHS(u32 player)
{
    u32 r = 0;
    if (player <= 8)
        r = m_players[(int)(player - 1)].m_arenaDeaths;
    return r;
}

// FUNCTION: PMR 0x0040EEF0 // PSP: GameSettings_Process_Game::GetCV_PMR_ARENA_PLAYER_WEAPON_ID(unsigned int)
u32 GameSettings_Process_Game::GetCV_PMR_ARENA_PLAYER_WEAPON_ID(u32 player)
{
    u32 r = 0;
    if (player <= 8)
        r = m_players[(int)(player - 1)].m_arenaWeaponId;
    return r;
}

// FUNCTION: PMR 0x0040EF20 // PSP: GameSettings_Process_Game::GetCV_PMR_ARENA_PLAYER_AMMO(unsigned int)
u32 GameSettings_Process_Game::GetCV_PMR_ARENA_PLAYER_AMMO(u32 player)
{
    u32 r = 0;
    if (player <= 8)
        r = m_players[(int)(player - 1)].m_arenaAmmo;
    return r;
}

// FUNCTION: PMR 0x0040EF50 // PSP: GameSettings_Process_Game::GetCV_PLAYER_ID_FOR_PLAYER_NUM(unsigned int)
u32 GameSettings_Process_Game::GetCV_PLAYER_ID_FOR_PLAYER_NUM(u32 num)
{
    u32 r = 0;
    if (m_pThingManager)
    {
        Player_Base* p = m_pThingManager->m_pPlayers->GetPlayerByNum(num);
        if (num <= m_state.m_humans)
            r = m_65bc[(int)(num - 1)];
        else
            r = m_65fc[num - m_state.m_humans - 1];
        if (r > 100)
            r -= 100;
        if (p && p->m_kart)
            r = p->m_kart->m_info->m_character;
    }
    return r;
}

// FUNCTION: PMR 0x0040EFC0
u32 GameSettings_Process_Game::GetCV_PMR_RACE_CIRCUIT_START()
{
    return m_circuitStart != 0;
}

// FUNCTION: PMR 0x0040EFD0 // PSP: GameSettings_Process_Game::GetCV_PMR_RACE_CIRCUIT_CUP_ID()
u32 GameSettings_Process_Game::GetCV_PMR_RACE_CIRCUIT_CUP_ID() { return m_circuitCupId; }

// FUNCTION: PMR 0x0040EFE0
u32 GameSettings_Process_Game::GetCV_PMR_RACE_CIRCUIT_CUP_AWARDLEVEL()
{
    return m_circuitCupAwardLevel;
}

// FUNCTION: PMR 0x0040EFF0 // PSP: GameSettings_Process_Game::GetCV_PMR_RACE_CIRCUIT_RACES_TOTAL()
u32 GameSettings_Process_Game::GetCV_PMR_RACE_CIRCUIT_RACES_TOTAL() { return m_circuitRacesTotal; }

// FUNCTION: PMR 0x0040F000
u32 GameSettings_Process_Game::GetCV_PMR_RACE_CIRCUIT_RACES_COMPLETE()
{
    return m_circuitRacesComplete;
}

// FUNCTION: PMR 0x0040F010
u32 GameSettings_Process_Game::GetCV_PMR_RACE_CIRCUIT_COMPLETE()
{
    return m_circuitComplete != 0;
}

// FUNCTION: PMR 0x0040F020 // PSP: GameSettings_Process_Game::GetCV_PMR_RACE_CIRCUIT_PLAYER_POINTS_TOTAL(unsigned int)
u32 GameSettings_Process_Game::GetCV_PMR_RACE_CIRCUIT_PLAYER_POINTS_TOTAL(u32 player)
{
    u32 r = 0;
    if (player <= 8)
        r = m_players[(int)(player - 1)].m_circuitPoints;
    return r;
}

// FUNCTION: PMR 0x0040F050 // PSP: GameSettings_Process_Game::GetCV_PMR_RACE_CIRCUIT_PLAYER_POSITION_ADJUSTMENT(unsigned int)
u32 GameSettings_Process_Game::GetCV_PMR_RACE_CIRCUIT_PLAYER_POSITION_ADJUSTMENT(u32 player)
{
    u32 r = 0;
    if (player <= 8)
        r = m_players[(int)(player - 1)].m_circuitPositionAdjustment;
    return r;
}

// FUNCTION: PMR 0x0040F080 // PSP: GameSettings_Process_Game::GetCV_PLAYER_POWERSLIDE_LEVEL(unsigned int)
u32 GameSettings_Process_Game::GetCV_PLAYER_POWERSLIDE_LEVEL(u32 player)
{
    u32 r = 0;
    if (player <= 8)
        r = m_players[(int)(player - 1)].m_powerslideLevel;
    return r;
}

// FUNCTION: PMR 0x0040F0B0 // PSP: GameSettings_Process_Game::GetCV_PLAYER_POWERSLIDE_UPGRADE_AVAILABLE(unsigned int)
u32 GameSettings_Process_Game::GetCV_PLAYER_POWERSLIDE_UPGRADE_AVAILABLE(u32 player)
{
    u32 r = 0;
    if (player <= 8)
        r = m_players[(int)(player - 1)].m_powerslideUpgradeAvailable != 0;
    return r;
}

// FUNCTION: PMR 0x0040F0E0 // PSP: GameSettings_Process_Game::GetCV_PLAYER_POWERSLIDE_DIRECTION(unsigned int)
u32 GameSettings_Process_Game::GetCV_PLAYER_POWERSLIDE_DIRECTION(u32 player)
{
    u32 r = 0;
    if (player <= 8)
        r = m_players[(int)(player - 1)].m_powerslideDirection;
    return r;
}

// FUNCTION: PMR 0x0040F110 // PSP: GameSettings_Process_Game::GetCV_PMR_RACE_CIRCUIT_PLAYER_NUM_AT_POINTS_LEADER_RANK(unsigned int)
u32 GameSettings_Process_Game::GetCV_PMR_RACE_CIRCUIT_PLAYER_NUM_AT_POINTS_LEADER_RANK(u32 rank)
{
    u32 r = 0;
    if (rank > 0 && rank <= 8)
        r = m_circuitRankPlayer[rank - 1];
    return r;
}

// FUNCTION: PMR 0x0040F130 // PSP: GameSettings_Process_Game::GetCV_PMR_RACE_CIRCUIT_NUM_DIFFICULTIES_UNLOCKED(unsigned int)
u32 GameSettings_Process_Game::GetCV_PMR_RACE_CIRCUIT_NUM_DIFFICULTIES_UNLOCKED(u32 circuit)
{
    int n = 0;
    for (int i = 0; i < 4; i++)
        if (m_circuitDifficulties[circuit][i].m_lockedMode == 0)
            n++;
    return n;
}

// FUNCTION: PMR 0x0040F170 // PSP: GameSettings_Process_Game::GetCV_PMR_RACE_CIRCUIT_GOLD_WON(unsigned int)
u32 GameSettings_Process_Game::GetCV_PMR_RACE_CIRCUIT_GOLD_WON(u32 circuit)
{
    int n = 0;
    for (int i = 0; i < 4; i++)
        if (m_circuitDifficulties[circuit][i].m_awardLevel == 3)
            n++;
    return n;
}

// FUNCTION: PMR 0x0040F1B0 // PSP: GameSettings_Process_Game::GetCV_PLAYER_NITRO(unsigned int)
u32 GameSettings_Process_Game::GetCV_PLAYER_NITRO(u32 player)
{
    u32 r = 0;
    if (player > 0 && player <= 8)
        r = m_players[player - 1].m_nitro;
    return r;
}

// FUNCTION: PMR 0x0040F1E0 // PSP: GameSettings_Process_Game::GetCV_HUMAN_LEADER_PLAYER_NUM(unsigned int)
u32 GameSettings_Process_Game::GetCV_HUMAN_LEADER_PLAYER_NUM(u32 player)
{
    u32 bestValue = 9999;
    u32 best = 1;
    for (Player_Base* p = m_pThingManager->m_pPlayers->m_players.m_head; p; p = p->m_next)
    {
        if (p->GetPlayerHuman() && p->m_ae < bestValue)
        {
            best = p->m_playerNum;
            bestValue = p->m_ae;
        }
    }
    return best;
}

// FUNCTION: PMR 0x0040F230 // PSP: GameSettings_Process_Game::GetCV_PMR_NETWORK_PLAYER_SESSION_JOINED(unsigned int) const
u8 GameSettings_Process_Game::GetCV_PMR_NETWORK_PLAYER_SESSION_JOINED(u32 player) const
{
    u8 r = 0;
    if (player > 0 && player <= 8)
        r = m_players[player - 1].m_sessionJoined;
    return r;
}

// FUNCTION: PMR 0x0040F260 // PSP: GameSettings_Process_Game::GetCV_PMR_NETWORK_PLAYER_SESSION_LOCKED(unsigned int) const
u8 GameSettings_Process_Game::GetCV_PMR_NETWORK_PLAYER_SESSION_LOCKED(u32 player) const
{
    u8 r = 0;
    if (player > 0 && player <= 8)
        r = m_players[player - 1].m_sessionLocked;
    return r;
}

// FUNCTION: PMR 0x0040F290
void GameSettings_Process_Game::RestartCurrentLevel_Internal()
{
}

// FUNCTION: PMR 0x0040F2A0
void GameSettings_Process_Game::ResetCurrentLevel_Internal()
{
    m_arenaFinishCounter = 0;
    m_localMachinePlayer = 0;
    m_numGhostsEaten = 0;
    m_raceComplete = 0;
    m_leaderWeaponTarget = 0;
    m_raceTimerPaused = 1;
    m_powerPelletActiveTimer = 0;
    memset(m_switches, 0, sizeof(m_switches));
    m_arenaComplete = 0;
    m_raceOnFinalLap = 0;
    for (short i = 0; i < 8; i++)
    {
        m_players[i].m_inTurbo = 0;
        m_players[i].m_teleporting = 0;
        m_players[i].m_withLeaderWeapon = 0;
        m_players[i].m_hasWeapon = 0;
        m_players[i].m_shortCircuitedTrack = 0;
        m_players[i].m_lapsCompleted = 0;
        m_players[i].m_racePosition = 0;
        m_players[i].m_raceTime = (u32)-1;
        m_players[i].m_goingTheRightDirection = 1;
        m_players[i].m_nitro = 0;
        m_rankPlayer[i] = 0;
        m_rankTime[i] = 0;
        memset(m_players[i].m_lapTimes, 0, sizeof(m_players[i].m_lapTimes));
        memset(m_players[i].m_inventory, 0, sizeof(m_players[i].m_inventory));
        m_players[i].m_arenaComplete = 0;
        m_players[i].m_arenaHitpoints = m_arenaStartingHitpoints;
        m_players[i].m_arenaKills = 0;
        m_players[i].m_arenaFinishOrder = 0;
        m_players[i].m_arenaDeaths = 0;
        m_players[i].m_perchPoints = 0;
        m_players[i].m_arenaAmmo = 0;
        m_players[i].m_arenaWeaponId = 0;
        m_players[i].m_sessionJoined = 0;
        m_players[i].m_sessionLocked = 0;
    }
}

// FUNCTION: PMR 0x0040F3B0
void GameSettings_Process_Game::ResetGame_Internal()
{
    for (short i = 0; i < 8; i++)
    {
        GamePlayerState& p = m_players[i];
        p.m_powerslideLevel = 0;
        p.m_powerslideUpgradeAvailable = 0;
        p.m_powerslideDirection = 0;
        p.m_freezeTimer = 0;
        p.m_nitro = 0;
        m_circuitRankPlayer[i] = 0;
        p.m_circuitPositionAdjustment = 0;
        p.m_circuitPoints = 0;
        if (m_circuitStart)
            memset(m_3b40[i], 0, sizeof(m_3b40[i]));
    }
    m_arenaCurrentTimer = 0;
    m_circuitCupId = 1;
    m_circuitCupAwardLevel = 0;
    m_circuitRacesTotal = 0;
    m_circuitRacesComplete = 0;
    m_circuitComplete = 0;
    m_circuitStart = 1;
}

// FUNCTION: PMR 0x0040F460 // PSP: GameSettings_Process_Game::ArenaComplete()
void GameSettings_Process_Game::ArenaComplete()
{
    if (!m_arenaComplete) {
        u32 best = 0;
        GamePlayerState* slots = m_players;
        int list[8];
        int n;
        int i;
        for (i = 0; i < 8; i++) {
            m_players[i].m_lapsCompleted = m_totalLaps;
            m_players[i].m_arenaComplete = 1;
        }
        m_arenaCurrentTimer = 0;
        m_arenaComplete = 1;
        switch (m_gameMode) {
        case 1: {
            u32 top = 0;
            GamePlayerState* s = slots;
            for (n = 8; n != 0; n--, s++) {
                if (s->m_arenaKills > top)
                    top = s->m_arenaKills;
            }
            s16 rank = 1;
            GamePlayerState* first = slots;
            for (int v = top; v >= 0; v--) {
                bool found = false;
                s = first;
                for (n = 8; n != 0; n--, s++) {
                    if (s->m_arenaKills == v) {
                        s->m_racePosition = rank;
                        found = true;
                    }
                }
                if (found)
                    rank++;
            }
            break;
        }
        case 2: {
            int hi = 0;
            int lo = 0;
            GamePlayerState* s = slots;
            for (n = 8; n != 0; n--, s++) {
                int d = s->m_arenaKills - s->m_arenaDeaths;
                if (d > hi)
                    hi = d;
                if (d < lo)
                    lo = d;
            }
            s16 rank = 1;
            for (int v = hi; v >= lo; v--) {
                bool found = false;
                for (s16 j = 0; j < m_state.m_total; j++) {
                    if (m_players[j].m_arenaKills - m_players[j].m_arenaDeaths == v) {
                        m_players[j].m_racePosition = rank;
                        found = true;
                    }
                }
                if (found)
                    rank++;
            }
            break;
        }
        case 3: {
            u32 top = 0;
            GamePlayerState* s = slots;
            for (n = 8; n != 0; n--, s++) {
                if (s->m_arenaFinishOrder > top)
                    top = s->m_arenaFinishOrder;
            }
            s = slots;
            for (n = 8; n != 0; n--, s++)
                s->m_racePosition = top - s->m_arenaFinishOrder + 1;
            break;
        }
        case 6: {
            n = 0;
            for (s16 p = 0; p < 8; p++) {
                int j = 0;
                for (; j < n; j++) {
                    if (ArenaScore(p) > ArenaScore(list[j])) {
                        if (j < n) {
                            for (int m = n - 1; m >= j; m--)
                                list[m + 1] = list[m];
                        }
                        break;
                    }
                }
                list[j] = p;
                n++;
            }
            s16 rank = 1;
            for (s16 j = 0; j < n; j++) {
                if (j > 0 && ArenaScore(list[j]) != ArenaScore(list[j - 1]))
                    rank++;
                m_players[list[j]].m_racePosition = rank;
            }
            break;
        }
        case 7: {
            n = 0;
            for (s16 p = 0; p < 8; p++) {
                int j = 0;
                for (; j < n; j++) {
                    if (m_players[p].m_inventory[0] > m_players[list[j]].m_inventory[0]) {
                        if (j < n) {
                            for (int m = n - 1; m >= j; m--)
                                list[m + 1] = list[m];
                        }
                        break;
                    }
                }
                list[j] = p;
                n++;
            }
            s16 rank = 1;
            for (s16 j = 0; j < n; j++) {
                if (j > 0 && m_players[list[j]].m_inventory[0] != m_players[list[j - 1]].m_inventory[0])
                    rank++;
                m_players[list[j]].m_racePosition = rank;
            }
            break;
        }
        case 8: {
            u32 top50 = 0;
            u32 top54 = 0;
            u32 top4c = 0;
            int top = 0;
            GamePlayerState* first = slots;
            GamePlayerState* s = first;
            for (n = 8; n != 0; n--, s++) {
                if (s->m_inventory[3] > top50)
                    top50 = s->m_inventory[3];
                if (s->m_inventory[2] > top4c)
                    top4c = s->m_inventory[2];
                if (s->m_inventory[4] > top54)
                    top54 = s->m_inventory[4];
            }
            s = first;
            int* c = list;
            for (n = 8; n != 0; n--, s++, c++) {
                if (s->m_inventory[3] == top50)
                    (*c)++;
                if (s->m_inventory[2] == top4c)
                    (*c)++;
                if (s->m_inventory[4] == top54)
                    (*c)++;
                if (*c > top)
                    top = *c;
            }
            s16 rank = 1;
            for (int v = top; v >= 0; v--) {
                bool found = false;
                c = list;
                s = slots;
                for (n = 8; n != 0; n--, c++, s++) {
                    if (*c == v) {
                        s->m_racePosition = rank;
                        found = true;
                    }
                }
                if (found)
                    rank++;
            }
            break;
        }
        }

        u32 count = 0;
        for (u32 pos = 0; pos < 16; pos++) {
            for (Player_Base* p = m_pThingManager->m_pPlayers->m_players.m_head; p; p = p->m_next) {
                if (count >= 8)
                    break;
                if (p->m_kart && pos == m_players[p->m_playerNum - 1].m_racePosition - 1)
                    m_rankPlayer[count++] = p->m_kart->m_info->m_character;
            }
        }
        for (Player_Base* p = m_pThingManager->m_pPlayers->m_players.m_head; p; p = p->m_next)
            p->SetRaceRank((u16)m_players[p->m_playerNum - 1].m_racePosition, 0, 0);
        u32* w = m_arenaWinsTally;
        GamePlayerState* s = slots;
        for (n = 8; n != 0; n--, w++, s++) {
            if (s->m_racePosition == 1)
                (*w)++;
            if (*w > best)
                best = *w;
        }
        w = m_arenaWinsTally;
        s = slots;
        for (n = 8; n != 0; n--, w++, s++)
            s->m_arenaOverallLeader = *w == best;
    }
}

// FUNCTION: PMR 0x0040FA80
int GameSettings_Process_Game::GetInterfaceDirectionalButton(InterfaceDirectionalButton b) const
{
    switch (b)
    {
    case 0: return 0xA;
    case 1: return 0xB;
    case 2: return 0xC;
    case 3: return 0xD;
    }
    return -1;
}

// FUNCTION: PMR 0x0040FAD0
int GameSettings_Process_Game::GetLookerButton(LookerButton b) const
{
    switch (b)
    {
    case 0: return 0x17;
    case 1: return 2;
    case 2: return 3;
    case 3: return 4;
    case 4: return 7;
    case 5: return 6;
    case 6: return 0x1C;
    case 7: return 0x1D;
    case 8: return 0x1E;
    case 9: return 0x1F;
    case 10: return 8;
    case 11: return 1;
    case 13: return 0;
    }
    return -1;
}

// FUNCTION: PMR 0x0040FB90
int GameSettings_Process_Game::GetWildcardButton(WildcardButton b) const
{
    return -1;
}

// FUNCTION: PMR 0x0040FBA0 // PSP: GameSettings_Process_Game::SaveProcess()
bool GameSettings_Process_Game::SaveProcess()
{
    bool r = GameSettings_Process::SaveProcess();
    m_savedGameState = m_gameState;
    return r;
}

// FUNCTION: PMR 0x0040FBC0 // PSP: GameSettings_Process_Game::RestoreProcess()
bool GameSettings_Process_Game::RestoreProcess()
{
    bool r = GameSettings_Process::RestoreProcess();
    m_gameState = m_savedGameState;
    return r;
}

// FUNCTION: PMR 0x0040FBE0 // PSP: GameSettings_Process_Game::PreSaveGameData()
bool GameSettings_Process_Game::PreSaveGameData()
{
    if (GameSettings_Process::PreSaveGameData())
        return true;
    return false;
}

// FUNCTION: PMR 0x0040FBF0 // PSP: GameSettings_Process_Game::GetGhostProfileInfo(GameInfo*, unsigned int)
void GameSettings_Process_Game::GetGhostProfileInfo(GameInfo* info, u32 slot)
{
    GetProfileInfo(info, 0);
    sprintf(info->m_name, "%s", m_profileName);
    sprintf(info->m_name2, "%s", m_ghostSaveNames[slot].m_name);
    info->m_size = 0x2598;
}

// FUNCTION: PMR 0x0040FC50 // PSP: GameSettings_Process_Game::SaveGhostData(GhostKartBuffer*, unsigned int)
bool GameSettings_Process_Game::SaveGhostData(void* buffer, u32 slot)
{
    GameInfo info;
    GetGhostProfileInfo(&info, slot);
    return SaveProfileData(m_state.m_memoryCardPort + 10, &info, buffer) ? true : false;
}

// FUNCTION: PMR 0x0040FCC0 // PSP: GameSettings_Process_Game::LoadGhostData(GhostKartBuffer*, unsigned int)
bool GameSettings_Process_Game::LoadGhostData(void* buffer, u32 slot)
{
    GameInfo info;
    bool ok = false;
    GetGhostProfileInfo(&info, slot);
    if (GetMemoryCardStatus(m_state.m_memoryCardPort, 1) == 1)
    {
        if (LoadProfileData(m_state.m_memoryCardPort + 10, &info, buffer) == 0)
            ok = true;
        GetMemoryCardStatus(m_state.m_memoryCardPort, 1);
    }
    m_state.m_loaded = ok;
    return ok;
}

// FUNCTION: PMR 0x0040FD60 // PSP: GameSettings_Process_Game::SetSwitch(unsigned int, unsigned int, bool)
void GameSettings_Process_Game::SetSwitch(u32 kind, u32 index, bool on)
{
    if (kind < 13 && index > 0 && index < 10)
        m_switches[kind][index - 1] = on;
}

// FUNCTION: PMR 0x0040FD90 // PSP: GameSettings_Process_Game::GetPlayerBestLapTime(unsigned int)
u32 GameSettings_Process_Game::GetPlayerBestLapTime(u32 player)
{
    u32 r = 0xFFFFFFFF;
    if (player > 0 && player <= 8)
    {
        GamePlayerState* s = &m_players[player - 1];
        for (u32 i = 0; i < m_totalLaps; i++)
            if (s->m_lapTimes[i] < r)
                r = s->m_lapTimes[i];
    }
    return r;
}

// FUNCTION: PMR 0x0040FDE0 // PSP: GameSettings_Process_Game::IsPlayerComplete(unsigned int)
bool GameSettings_Process_Game::IsPlayerComplete(u32 player)
{
    bool r = false;
    if (player > 0 && player <= 8)
    {
        switch (m_gameMode)
        {
        case 1: case 2: case 3: case 6: case 7: case 8:
            if (!m_arenaComplete && !m_players[player - 1].m_arenaComplete)
                return false;
            return true;
        case 0: case 4: case 5: case 9: case 10: case 11:
            r = GetCV_PLAYER_RACECOMPLETE(player) != 0;
            break;
        }
    }
    return r;
}

// FUNCTION: PMR 0x0040FE60 // PSP: GameSettings_Process_Game::ProcessAdded(ProcessManager*, Process_Base*)
void GameSettings_Process_Game::ProcessAdded(ProcessManager* mgr, Process_Base* p)
{
    u8 old = m_active;
    GameSettings_Process::ProcessAdded(mgr, p);
    if (!old && m_active == 1)
    {
        bool ff = true;
        const char* s = Singleton<INIParser>::pSingleton->Lookup("Input", "Force Feedback Enabled", "Yes");
        if (!_stricmp(s, "No") || !_stricmp(s, "False") || !_stricmp(s, "0"))
            ff = false;
        for (int i = 0; i < 8; i++)
        {
            m_padSettings[i].m_forceFeedback = ff;
            m_padSettings[i].m_2 = 1;
            m_padSettings[i].m_4 = 100;
            m_arenaWinsTally[i] = 0;
            m_players[i].m_arenaOverallLeader = 0;
        }
        m_totalLaps = 3;
        m_gameMode = 0;
        m_arenaRespawnMode = 1;
        m_arenaStartingKills = 5;
        m_arenaStartingHitpoints = 100;
        m_34b4 = 0;
        m_34b5 = 0;
        m_34b8 = 0;
        m_34b7 = 0;
        m_34b9 = 0;
        m_34ba = 0;
        m_34bb = 1;
        m_34b6 = 0;
        m_34bc = 0;
        m_ghostState.m_ghost.m_kartScript = 0;
        m_ghostState.m_ghost.m_raceTime = 0;
        m_ghostState.m_ghost.m_numKeys = 0;
        m_ghostState.m_ghost.m_complete = 0;
        m_ghostState.m_ghost.m_index = 0;
        m_ghostState.m_current = 0;
        m_ghostState.m_slot = -1;
        m_ghostState.m_dirty = 0;
    }
    if (m_mcp == 0)
    {
        FileStreaming_Process* fs = (FileStreaming_Process*)m_pProcessManager->GetProcess(0x128C19DB);
        if (fs)
        {
            GameBase* game = mgr->m_game;
            int h = fs->LoadDataPack(game->m_name, 3, 0, 0, 1);
            DataPack* pack = fs->InitializeDataPack(h, 3, 1);
            if (pack)
            {
                m_mcp = fs->GetScript(pack, 0);
                if (m_mcp)
                {
                    m_2e20 = 0;
                    if (m_mcp->m_font)
                    {
                        m_2e20 = Singleton<Gfx::GFX_Base>::pSingleton->AddFont(m_mcp->m_font->m_texture, m_mcp->m_font->m_w, m_mcp->m_font->m_h, m_mcp->m_font->m_count, m_mcp->m_font->m_spacing, 0);
                        for (u32 i = 0; i < m_mcp->m_font->m_numSpacings; i++)
                        {
                            Singleton<Gfx::GFX_Base>::pSingleton->SetCharacterSpacing(m_2e20, m_mcp->m_font->m_spacings[i].m_char, m_mcp->m_font->m_spacings[i].m_before, m_mcp->m_font->m_spacings[i].m_after);
                        }
                    }
                }
            }
        }
    }
}

// FUNCTION: PMR 0x004100F0 // PSP: GameSettings_Process_Game::ProcessRemoved(ProcessManager*, Process_Base*)
void GameSettings_Process_Game::ProcessRemoved(ProcessManager* pm, Process_Base* p)
{
    if (p->m_id == 0x17E8EF0B)
    {
        m_ghostState.Reset();
        FileStreaming_Process* fs = (FileStreaming_Process*)m_pProcessManager->GetProcess(0x128C19DB);
        if (fs)
            fs->ReleaseAllDataPacks(3, 1);
        m_mcp = 0;
        if (m_2e20)
            Singleton<Gfx::GFX_Base>::pSingleton->ReleaseFont(m_2e20);
    }
    GameSettings_Process::ProcessRemoved(pm, p);
}

// FUNCTION: PMR 0x00410180 // PSP: GameSettings_Process_Game::SetPlayerControls()
void GameSettings_Process_Game::SetPlayerControls()
{
    if (m_mcp && m_pThingManager)
    {
        for (Player_Base* n = m_pThingManager->m_pPlayers->m_players.m_head; n; n = n->m_next)
        {
            if (!n->m_remote && n->GetPlayerHuman())
                Singleton<IO::InputManager>::pSingleton->FFEnable(n->m_inputHandle, IsForceFeedbackEnabled(n->m_playerNum));
        }
    }
}

// FUNCTION: PMR 0x004101E0 // PSP: GameSettings_Process_Game::ApplyDefaultGameData()
void GameSettings_Process_Game::ApplyDefaultGameData()
{
    SetPlayerControls();
    m_3be4 = GetCodeVariable(0x7E9, 0, 0, 0, 0);
    GameSettings_Process::ApplyDefaultGameData();
}

// FUNCTION: PMR 0x00410210 // PSP: GameSettings_Process_Game::SetMemcardDefaults(char)
void GameSettings_Process_Game::SetMemcardDefaults(char unlock)
{
    if (!unlock)
    {
        const char* s = Singleton<INIParser>::pSingleton->Lookup("Game_Settings", "UnlockAll", "No");
        if (!_stricmp(s, "Yes") || !_stricmp(s, "True") || !_stricmp(s, "1"))
            unlock = true;
    }
    GameSettings_Process::SetMemcardDefaults(unlock);
    u32 locked = !unlock;
    m_memcardInitials[0] = 0xF;
    m_memcardInitials[1] = 0;
    m_memcardInitials[2] = 2;
    m_creditsLockedMode = locked;
    memset(m_weaponLockedMode, 0, sizeof(m_weaponLockedMode));
    m_weaponLockedMode[7] = locked;
    m_weaponLockedMode[10] = locked;
    m_weaponLockedMode[11] = locked;
    m_weaponLockedMode[12] = locked;
    memset(m_circuitDifficulties, 0, sizeof(m_circuitDifficulties));
    m_circuitDifficulties[3][0].m_lockedMode = locked;
    m_circuitDifficulties[3][1].m_lockedMode = locked;
    m_circuitDifficulties[3][2].m_lockedMode = locked;
    m_circuitDifficulties[3][3].m_lockedMode = locked;
    m_circuitDifficulties[4][0].m_lockedMode = locked;
    m_circuitDifficulties[4][1].m_lockedMode = locked;
    m_circuitDifficulties[4][2].m_lockedMode = locked;
    m_circuitDifficulties[4][3].m_lockedMode = locked;
    m_circuitDifficulties[5][0].m_lockedMode = locked;
    m_circuitDifficulties[5][1].m_lockedMode = locked;
    m_circuitDifficulties[5][2].m_lockedMode = locked;
    m_circuitDifficulties[5][3].m_lockedMode = locked;
    memset(m_timeTrialLevels, 0, sizeof(m_timeTrialLevels));
    m_timeTrialLevels[8].m_lockedMode = locked;
    m_timeTrialLevels[9].m_lockedMode = locked;
    m_timeTrialLevels[10].m_lockedMode = locked;
    m_timeTrialLevels[11].m_lockedMode = locked;
    m_timeTrialLevels[12].m_lockedMode = locked;
    m_timeTrialLevels[13].m_lockedMode = locked;
    m_timeTrialLevels[14].m_lockedMode = locked;
    m_timeTrialLevels[15].m_lockedMode = locked;
    memset(m_letterHuntLevels, 0, sizeof(m_letterHuntLevels));
    m_letterHuntLevels[8].m_lockedMode = locked;
    m_letterHuntLevels[9].m_lockedMode = locked;
    m_letterHuntLevels[10].m_lockedMode = locked;
    m_letterHuntLevels[11].m_lockedMode = locked;
    m_letterHuntLevels[12].m_lockedMode = locked;
    m_letterHuntLevels[13].m_lockedMode = locked;
    m_letterHuntLevels[14].m_lockedMode = locked;
    m_letterHuntLevels[15].m_lockedMode = locked;
    memset(m_clockbusterLevels, 0, sizeof(m_clockbusterLevels));
    m_clockbusterLevels[8].m_lockedMode = locked;
    m_clockbusterLevels[9].m_lockedMode = locked;
    m_clockbusterLevels[10].m_lockedMode = locked;
    m_clockbusterLevels[11].m_lockedMode = locked;
    m_clockbusterLevels[12].m_lockedMode = locked;
    m_clockbusterLevels[13].m_lockedMode = locked;
    m_clockbusterLevels[14].m_lockedMode = locked;
    m_clockbusterLevels[15].m_lockedMode = locked;
    for (int i = 0; i < 16; i++)
    {
        for (int j = 0; j < 5; j++)
        {
            m_timeTrialLevels[i].m_places[j].m_initials[0] = 9;
            m_timeTrialLevels[i].m_places[j].m_initials[1] = 4;
            m_timeTrialLevels[i].m_places[j].m_initials[2] = 13;
            m_letterHuntLevels[i].m_places[j].m_initials[0] = 22;
            m_letterHuntLevels[i].m_places[j].m_initials[1] = 19;
            m_letterHuntLevels[i].m_places[j].m_initials[2] = 7;
            m_clockbusterLevels[i].m_places[j].m_initials[0] = 2;
            m_clockbusterLevels[i].m_places[j].m_initials[1] = 10;
            m_clockbusterLevels[i].m_places[j].m_initials[2] = 9;
        }
    }
    memset(m_battleLevelLockedMode, 0, sizeof(m_battleLevelLockedMode));
    memset(m_characterLockedMode, 0, sizeof(m_characterLockedMode));
    m_characterLockedMode[15] = locked;
    m_characterLockedMode[16] = locked;
    m_characterLockedMode[14] = locked;
    m_characterLockedMode[13] = locked;
    m_characterLockedMode[3] = locked;
    memset(m_levelLockedMode, 0, sizeof(m_levelLockedMode));
    m_levelLockedMode[8] = locked;
    m_levelLockedMode[9] = locked;
    m_levelLockedMode[10] = locked;
    m_levelLockedMode[11] = locked;
    m_levelLockedMode[12] = locked;
    m_levelLockedMode[13] = locked;
    m_levelLockedMode[14] = locked;
    m_levelLockedMode[15] = locked;
    memset(m_difficultyLockedMode, 0, sizeof(m_difficultyLockedMode));
    m_difficultyLockedMode[3] = locked;
}

// FUNCTION: PMR 0x00410500 // PSP: GameSettings_Process_Game::GetCV_ANYTHING_JUST_UNLOCKED()
char GameSettings_Process_Game::GetCV_ANYTHING_JUST_UNLOCKED()
{
    if (GetCV_ANY_CIRCUIT_JUST_UNLOCKED() || GetCV_ANY_LEVEL_JUST_UNLOCKED() || GetCV_ANY_TIME_TRIAL_JUST_UNLOCKED()
        || GetCV_ANY_LETTER_HUNT_JUST_UNLOCKED() || GetCV_ANY_CLOCKBUSTER_JUST_UNLOCKED() || GetCV_ANY_BATTLE_JUST_UNLOCKED()
        || GetCV_ANY_CHARACTER_JUST_UNLOCKED() || GetCV_ANY_DIFFICULTY_JUST_UNLOCKED() || GetCV_ANY_WEAPONS_JUST_UNLOCKED())
        return true;
    return false;
}

// FUNCTION: PMR 0x00410590 // PSP: GameSettings_Process_Game::GetCV_NEXT_LEVEL_UNLOCKED()
char GameSettings_Process_Game::GetCV_NEXT_LEVEL_UNLOCKED()
{
    char r = false;
    u32 i = GetCV_NEXT_LEVEL_NUMBER();
    switch (m_gameMode)
    {
    case 0: case 4: case 11:
        r = m_levelLockedMode[i] == 0;
        break;
    case 5:
        r = GetCV_NEXT_TIME_TRIAL_LEVEL_UNLOCKED();
        break;
    case 9:
        r = GetCV_NEXT_LETTER_HUNT_LEVEL_UNLOCKED();
        break;
    case 10:
        r = GetCV_NEXT_CLOCKBUSTER_LEVEL_UNLOCKED();
        break;
    }
    return r;
}

// FUNCTION: PMR 0x00410630
IO::InputSetID GameSettings_Process_Game::GetPlayerInputSet(u32 player) const
{
    player--;
    if (player < Singleton<IO::InputManager>::pSingleton->m_numInputSets)
        return (IO::InputSetID)player;
    return (IO::InputSetID)-2;
}

// FUNCTION: PMR 0x00410650 // PSP: GameSettings_Process_Game::PostSaveGameData()
void GameSettings_Process_Game::PostSaveGameData()
{
    if (m_state.m_saved)
    {
        GameInfoA8 info;
        GetGhostProfileInfo((GameInfo*)&info, 0);
        FileManager_SetProfileInfo(&info);
        int f = File_Open(m_state.m_memoryCardPort + 10, info.m_path, 0, 0);
        if (f != -1)
            Res_Close_475B70(f);
        else
        {
            GhostKartBuffer empty;
            memset(&empty, 0, sizeof(empty));
            for (u32 i = 0; i < 15; i++)
            {
                if (!SaveGhostData(&empty, i))
                    m_state.m_saved = 0;
            }
        }
        if (m_ghostState.m_dirty && m_ghostState.m_slot >= 0)
        {
            SaveGhostData(m_ghostState.m_ghost.pad8, m_ghostState.m_slot);
            m_ghostState.m_dirty = 0;
        }
    }
}

// FUNCTION: PMR 0x00410730
void GameSettings_Process_Game::OnMessage(int type, int from, sbi::net::MessageReader* reader)
{
    sbi::net::MessageFormatter* f = sbi::net::Message::GetFormatter();
    GameSettingsSwitchMessage e;
    f->ReadU8(reader, &e.m_event);
    if (e.m_event == 0)
    {
        f->ReadU32(reader, &e.m_kind);
        f->ReadU32(reader, &e.m_index);
    }
    switch (e.m_event)
    {
    case 0:
        SetSwitch(e.m_kind, e.m_index, true);
        break;
    default:
        NetTrace("Unhandled network game settings event");
        break;
    }
}

inline void GameSettingsNetMessageSource::Connect(sbi::net::Message* message)
{
    m_message = message;
    message->GetSignal()->Add(&m_connection, this);
}
inline void NetInstantiable::Attach(NetInstance* instance)
{
    instance->SetRemote(0);
    m_netInstance = instance;
    instance->SetLocal(this);
}

// FUNCTION: PMR 0x004107B0 // PSP: GameSettings_Process_Game::NetInit()
void GameSettings_Process_Game::NetInit()
{
    GameProcesses_E6* e = m_pGameProcesses;
    GameProcesses_B7C* b = static_cast<GameProcesses*>(e);
    Network_Process* network = b->m_0;
    Connect(network->m_1b04->m_message);
    m_netInstance = 0;
    NetInstantiable::Attach(network->Add(this));
}

// FUNCTION: PMR 0x00410830 // PSP: GameSettings_Process_Game::GetCV_PMR_NETWORK_NUMBER_OF_GROUPS() const
u8 GameSettings_Process_Game::GetCV_PMR_NETWORK_NUMBER_OF_GROUPS() const
{
    u8 r = 0;
    Session* session = static_cast<const GameProcesses_B74*>((const GameProcesses*)m_pEngineProcesses)->m_0;
    if (session)
    {
        SessionLobby* lobby = session->GetLobby();
        if (lobby)
            r = lobby->m_numGroups;
    }
    return r;
}

// FUNCTION: PMR 0x00410860 // PSP: GameSettings_Process_Game::NetDestroy()
void GameSettings_Process_Game::NetDestroy()
{
    NetInstantiable::Destroy(static_cast<GameProcesses_B7C*>(m_pGameProcesses)->m_0);
    m_connection.Disconnect();
    m_message = 0;
}

// FUNCTION: PMR 0x004108C0 // PSP: GameSettings_Process_Game::SetCodeVariable_Internal(unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int)
void GameSettings_Process_Game::SetCodeVariable_Internal(u32 id, u32 p1, u32 value, u32 p3, u32 p4, u32 p5)
{
    switch (id)
    {
    case 0x7D2:
        if (p1 > 0 && p1 <= 8)
            m_players[p1 - 1].m_teleporting = value != 0;
        break;
    case 0x7D1:
        if (p1 > 0 && p1 <= 8)
            m_players[p1 - 1].m_inTurbo = value != 0;
        break;
    case 0x3E9:
        m_localMachinePlayer = value;
        break;
    case 0x7D3:
        if (p1 > 0 && p1 <= 8)
            m_players[p1 - 1].m_withLeaderWeapon = value != 0;
        break;
    case 0x7D5:
        if (m_raceComplete && !value)
            m_raceComplete = 0;
        else if (!m_raceComplete && value)
        {
            m_2060 = 0;
            m_raceComplete = 1;
            u32 i;
            for (i = 0; i < 8; i++)
                if (m_players[i].m_raceTime != (u32)-1)
                    m_players[i].m_totalRaceTime += m_players[i].m_raceTime;
            switch (m_gameMode)
            {
            case 0: case 4: case 5: case 9: case 11:
            {
                for (i = 0; i < m_state.m_total; i++)
                    m_players[i].m_racePosition = m_state.m_total;
                for (u32 rank = 1; rank <= m_state.m_total; rank++)
                {
                    u32 best = m_state.m_total;
                    for (u32 j = 0; j < m_state.m_total; j++)
                    {
                        if (m_players[j].m_racePosition >= rank
                            && (best >= m_state.m_total || m_players[j].m_raceTime < m_players[best].m_raceTime))
                            best = j;
                    }
                    if (best < m_state.m_total)
                    {
                        Players_Process* players = m_pThingManager->m_pPlayers;
                        Player_Base* player = players->GetPlayerByNum(best + 1);
                        u32 character = best < m_state.m_humans ? m_65bc[best] : m_65fc[best - m_state.m_humans];
                        if (character > 100)
                            character -= 100;
                        if (player)
                        {
                            if (player->m_kart)
                                character = player->m_kart->m_info->m_character;
                            player->SetRaceRank(rank, 0, 0);
                        }
                        m_rankPlayer[rank - 1] = character;
                        m_players[best].m_racePosition = rank;
                        m_rankTime[rank - 1] = m_players[best].m_raceTime;
                    }
                }
                break;
            }
            }
            if (m_gameMode == 4)
            {
                int oldPoints[8];
                int newPoints[8];
                int sorted[8];
                int oldSorted[8];
                int newSorted[8];
                m_circuitRacesComplete++;
                if (m_circuitRacesComplete == m_circuitRacesTotal)
                    m_circuitComplete = 1;
                for (i = 0; i < m_state.m_total; i++)
                {
                    oldPoints[i] = m_players[i].m_circuitPoints;
                    switch (m_players[i].m_racePosition)
                    {
                    case 1: m_players[i].m_circuitPoints += 10; break;
                    case 2: m_players[i].m_circuitPoints += 8; break;
                    case 3: m_players[i].m_circuitPoints += 6; break;
                    case 4: m_players[i].m_circuitPoints += 4; break;
                    case 5: m_players[i].m_circuitPoints += 3; break;
                    case 6: m_players[i].m_circuitPoints += 2; break;
                    case 7: m_players[i].m_circuitPoints += 1; break;
                    case 8: m_players[i].m_circuitPoints += 0; break;
                    }
                    newPoints[i] = m_players[i].m_circuitPoints;
                }
                memcpy(sorted, oldPoints, sizeof(sorted));
                for (i = 0; i < m_state.m_total; i++)
                    for (int j = i + 1; j < m_state.m_total; j++)
                        if (sorted[j] > sorted[i])
                        {
                            int t = sorted[j];
                            sorted[j] = sorted[i];
                            sorted[i] = t;
                        }
                memcpy(oldSorted, sorted, sizeof(sorted));
                memcpy(sorted, newPoints, sizeof(sorted));
                for (i = 0; i < m_state.m_total; i++)
                    for (int j = i + 1; j < m_state.m_total; j++)
                        if (sorted[j] > sorted[i])
                        {
                            int t = sorted[j];
                            sorted[j] = sorted[i];
                            sorted[i] = t;
                        }
                memcpy(newSorted, sorted, sizeof(sorted));
                memset(m_circuitRankPlayer, 0, sizeof(m_circuitRankPlayer));
                for (i = 0; i < m_state.m_total; i++)
                {
                    int newRank;
                    for (newRank = 0; newRank < m_state.m_total; newRank++)
                        if (newPoints[i] == newSorted[newRank])
                            break;
                    int oldRank;
                    for (oldRank = 0; oldRank < m_state.m_total; oldRank++)
                        if (oldPoints[i] == oldSorted[oldRank])
                            break;
                    if (newRank > oldRank)
                        m_players[i].m_circuitPositionAdjustment = 2;
                    else
                        m_players[i].m_circuitPositionAdjustment = newRank != oldRank;
                    int slot = newRank;
                    while (m_circuitRankPlayer[slot] != 0)
                        slot++;
                    m_circuitRankPlayer[slot] = i + 1;
                }
            }
            else if (m_gameMode == 11)
            {
                for (i = 0; i < m_state.m_total; i++)
                {
                    u32 pos = m_players[i].m_racePosition;
                    if (pos <= 4 && pos > 0)
                        m_3b40[i][pos - 1]++;
                }
            }
        }
        break;
    case 0x7D4:
        if (p1 > 0 && p1 <= 8)
            m_players[p1 - 1].m_hasWeapon = value != 0;
        break;
    case 0x7D6:
        if (value <= 8)
            m_totalLaps = (u16)value;
        break;
    case 0x7D7:
        m_raceTimerPaused = value == 1;
        break;
    case 0x7D9:
        if (p1 > 0 && p1 <= 8 && value <= m_totalLaps)
        {
            m_players[p1 - 1].m_lapsCompleted = value;
            if (!m_raceOnFinalLap && value >= m_totalLaps - 1)
                m_raceOnFinalLap = 1;
        }
        break;
    case 0x7DA:
        if (p1 <= 8 && p1 > 0)
        {
            m_players[p1 - 1].m_racePosition = value;
            m_rankPlayer[value - 1] = p3;
            m_rankTime[value - 1] = m_players[p1 - 1].m_raceTime;
        }
        break;
    case 0x7DB:
        if (p1 > 0 && p1 <= 8)
            m_players[p1 - 1].m_goingTheRightDirection = value;
        break;
    case 0x7DC:
        if (p1 > 0 && p1 <= 8)
        {
            GamePlayerState* player = &m_players[p1 - 1];
            if (p4 < m_totalLaps)
            {
                player->m_lapTimes[p4] = value;
                player->m_raceTime = 0;
                for (u32 lap = 0; lap < m_totalLaps; lap++)
                {
                    if (player->m_lapTimes[lap] == (u32)-1)
                        player->m_raceTime = (u32)-1;
                    else
                        player->m_raceTime += player->m_lapTimes[lap];
                }
            }
        }
        break;
    case 0x7DD:
        if (p1 > 0 && p1 <= 8)
        {
            m_players[p1 - 1].m_raceTime = value;
            m_rankTime[(int)(p3 - 1)] = value;   // Original bug: Player_Manager passes p3 = 0, so this writes rank -1
        }
        break;
    case 0x7DE:
        if (value > 0 && value <= 8)
            m_leaderWeaponTarget = (u16)value;
        else
            m_leaderWeaponTarget = 0;
        break;
    case 0x7E6:
        if (p1 > 0 && p1 <= 8 && p4 < 13)
        {
            switch (p4)
            {
            case 0: case 11:
                m_players[p1 - 1].m_inventory[p4] = value;
                break;
            case 12:
                break;
            case 1: case 2: case 3: case 4:
                switch (m_gameMode)
                {
                case 0: case 4: case 5: case 9: case 11:
                    if (value > 1)
                        value = 1;
                    m_players[p1 - 1].m_inventory[p4] = value;
                    break;
                case 1: case 2: case 3: case 6: case 7: case 8: case 10:
                    m_players[p1 - 1].m_inventory[p4] = value;
                    break;
                }
                break;
            default:
                m_players[p1 - 1].m_inventory[p4] = value;
                break;
            }
        }
        break;
    case 0x7E7:
        SetSwitch(p1, p4, value != 0);
        if (m_netInstance)
        {
            GameSettingsSwitchMessage msg;
            msg.m_event = 0;
            msg.m_kind = p1;
            msg.m_index = p4;
            sbi::net::Address to;
            to.m_0 = 0;
            to.m_4 = 0;
            msg.Send(m_message, to);
        }
        break;
    case 0x7E8:
        m_powerPelletActiveTimer = value;
        break;
    case 0x7E0:
        if (p1 > 0 && p1 <= 8)
            m_players[p1 - 1].m_shortCircuitedTrack = value != 0;
        break;
    case 0x7E9:
        if (value < 12)
        {
            m_gameMode = (u8)value;
            m_3be4 = m_gameMode;
        }
        break;
    case 0x7EA:
        m_arenaStartingTimer = value;
        break;
    case 0x7E2:
        if (p1 > 0 && p1 <= 8)
            m_players[p1 - 1].m_freezeTimer = value;
        break;
    case 0x7EB:
        if (IsNetworkReadyAsChar() && m_arenaCurrentTimer && !value)
        {
            m_arenaCurrentTimer = value;
            if (m_gameMode == 2 || m_gameMode == 8 || m_gameMode == 6)
                GetPlayersProcess()->CompleteAllPlayers();
        }
        else
            m_arenaCurrentTimer = value;
        break;
    case 0x7EC:
        m_arenaRespawnMode = value;
        break;
    case 0x7ED:
        m_arenaStartingKills = value;
        break;
    case 0x7F0:
        m_arenaStartingHitpoints = value;
        break;
    case 0x7EE:
        if (p1 > 0 && p1 <= 8)
            m_players[p1 - 1].m_arenaKills = value;
        break;
    case 0x7EF:
        if (p1 > 0 && p1 <= 8)
            m_players[p1 - 1].m_arenaDeaths = value;
        break;
    case 0x7F1:
        if (p1 > 0 && p1 <= 8)
        {
            if (!m_players[p1 - 1].m_arenaComplete)
            {
                if (value == 0 && m_players[p1 - 1].m_arenaHitpoints > 0 && m_arenaRespawnMode == 0)
                {
                    if (!IsNetworkReadyAsChar())
                    {
                        m_players[p1 - 1].m_arenaHitpoints = 0;
                        m_players[p1 - 1].m_arenaComplete = 1;
                        break;
                    }
                    m_players[p1 - 1].m_arenaHitpoints = 0;
                    m_players[p1 - 1].m_arenaComplete = 1;
                    m_players[p1 - 1].m_arenaFinishOrder = m_arenaFinishCounter++;
                    if (m_gameMode == 3)
                    {
                        u32 alive = 0;
                        u32 humans = 0;
                        Player_Base* p;
                        for (p = m_pThingManager->m_pPlayers->m_players.m_head; humans < 2 && p; p = p->m_next)
                        {
                            if (m_players[p->m_playerNum - 1].m_arenaHitpoints > 0)
                            {
                                if (p->GetPlayerHuman())
                                    humans++;
                                alive++;
                            }
                        }
                        if (alive >= 2 && humans)
                            break;
                        bool any = false;
                        if (!humans && alive >= 2)
                        {
                            for (p = m_pThingManager->m_pPlayers->m_players.m_head; alive >= 2 && p; p = p->m_next)
                            {
                                if (m_players[p->m_playerNum - 1].m_arenaHitpoints > 0)
                                {
                                    m_players[p->m_playerNum - 1].m_arenaHitpoints = 0;
                                    m_players[p->m_playerNum - 1].m_arenaComplete = 1;
                                    m_players[p->m_playerNum - 1].m_arenaFinishOrder = m_arenaFinishCounter++;
                                    alive--;
                                }
                            }
                        }
                        for (u32 i = 0; i < 8; i++)
                        {
                            if (m_players[i].m_arenaHitpoints > 0)
                            {
                                m_players[i].m_arenaHitpoints = 0;
                                m_players[i].m_arenaComplete = 1;
                                if (i < m_state.m_total)
                                    m_players[i].m_arenaFinishOrder = m_arenaFinishCounter;
                                else
                                    m_players[i].m_arenaFinishOrder = 0;
                                any = true;
                            }
                        }
                        if (any)
                            m_arenaFinishCounter++;
                        GetPlayersProcess()->CompleteAllPlayers();
                    }
                }
                else
                    m_players[p1 - 1].m_arenaHitpoints = value;
            }
        }
        break;
    case 0x808:
        m_numGhostsEaten = value;
        break;
    case 0x7F8:
        if (p1 <= 8 && p4 < 8)
        {
            if (value)
                m_players[p1 - 1].m_perchPoints |= 1 << p4;
            else
                m_players[p1 - 1].m_perchPoints &= ~(1 << p4);
        }
        break;
    case 0x809:
        if (p1 > 0 && p1 <= 8)
            m_players[p1 - 1].m_arenaWeaponId = value;
        break;
    case 0x80A:
        if (p1 > 0 && p1 <= 8)
            m_players[p1 - 1].m_arenaAmmo = value;
        break;
    case 0x7F3:
        if (p1 > 0 && p1 <= 8)
            m_arenaWinsTally[p1 - 1] = value;
        break;
    case 0x7F4:
        if (p1 > 0 && p1 <= 8)
            m_players[p1 - 1].m_arenaOverallLeader = value != 0;
        break;
    case 0x7F2:
        if (p1 > 0 && p1 <= 8)
            m_players[p1 - 1].m_arenaComplete = value != 0;
        break;
    case 0x7F5:
        if (!value)
            m_arenaComplete = 0;
        else if (!m_arenaComplete && IsNetworkReadyAsChar() && m_gameMode == 7)
            GetPlayersProcess()->CompleteAllPlayers();
        break;
    case 0x7F9:
        m_circuitStart = value != 0;
        if (m_circuitStart)
        {
            for (u32 i = 0; i < 8; i++)
            {
                for (u32 j = 0; j < 4; j++)
                    m_3b40[i][j] = 0;
                m_arenaWinsTally[i] = 0;
                m_players[i].m_circuitPoints = 0;
                m_players[i].m_circuitPositionAdjustment = 0;
                m_circuitRankPlayer[i] = 0;
                m_players[i].m_totalRaceTime = 0;
            }
            m_circuitRacesComplete = 0;
            m_circuitComplete = 0;
            m_memcardTotalGhostsEaten = 0;
            m_arenaStartingTimer = 0;
        }
        break;
    case 0x7FA:
        m_circuitCupId = value;
        break;
    case 0x7FB:
        m_circuitCupAwardLevel = value;
        break;
    case 0x7FC:
        m_circuitRacesTotal = value;
        break;
    case 0x7FD:
        m_circuitRacesComplete = value;
        if (value == m_circuitRacesTotal)
            m_circuitComplete = 1;
        break;
    case 0x7FE:
        m_circuitComplete = value != 0;
        break;
    case 0x7FF:
        if (p1 > 0 && p1 <= 8)
            m_players[p1 - 1].m_circuitPoints = value;
        break;
    case 0x800:
        if (p1 > 0 && p1 <= 8)
            m_players[p1 - 1].m_circuitPositionAdjustment = value;
        break;
    case 0x804:
        if (p1 > 0 && p1 <= 8)
            m_players[p1 - 1].m_powerslideLevel = value;
        break;
    case 0x805:
        if (p1 > 0 && p1 <= 8)
            m_players[p1 - 1].m_powerslideUpgradeAvailable = value != 0;
        break;
    case 0x806:
        if (p1 > 0 && p1 <= 8)
            m_players[p1 - 1].m_powerslideDirection = value;
        break;
    case 0x807:
        if (p1 > 0 && p1 <= 8)
            m_players[p1 - 1].m_nitro = value;
        break;
    case 0x80C:
        m_memcardTotalGhostsEaten = value;
        break;
    case 0x80D: m_circuitDifficulties[p1][p4].m_lockedMode = value; break;
    case 0x80E: m_circuitDifficulties[p1][p4].m_newRecord = (s8)value; break;
    case 0x80F: m_circuitDifficulties[p1][p4].m_awardLevel = (u8)value; break;
    case 0x810: m_circuitDifficulties[p1][p4].m_totalPoints = value; break;
    case 0x811: m_circuitDifficulties[p1][p4].m_totalRaceTime = value; break;
    case 0x812: m_circuitDifficulties[p1][p4].m_characterUsed = (u8)value; break;
    case 0x813: m_timeTrialLevels[p1].m_lockedMode = value; break;
    case 0x84A:
        m_raceOnFinalLap = value != 0;
        break;
    case 0x836:
        m_classicNumCycles = value;
        break;
    case 0x847:
        m_disablePacmachineCamera = value == 1;
        break;
    case 0x837:
        if (p1 < 32)
            m_weaponLockedMode[p1] = value;
        break;
    case 0x814: m_timeTrialLevels[p1].m_testerGhostLockedMode = value; break;
    case 0x815: m_timeTrialLevels[p1].m_ghostDataExists = (s8)value; break;
    case 0x816: m_timeTrialLevels[p1].m_bestLapInitials[0] = (u8)value; break;
    case 0x817: m_timeTrialLevels[p1].m_bestLapInitials[1] = (u8)value; break;
    case 0x818: m_timeTrialLevels[p1].m_bestLapInitials[2] = (u8)value; break;
    case 0x819: m_timeTrialLevels[p1].m_bestLapCharacterUsed = (u8)value; break;
    case 0x81A: m_timeTrialLevels[p1].m_bestLapTime = value; break;
    case 0x81B: m_timeTrialLevels[p1].m_places[p4].m_initials[0] = (u8)value; break;
    case 0x81C: m_timeTrialLevels[p1].m_places[p4].m_initials[1] = (u8)value; break;
    case 0x81D: m_timeTrialLevels[p1].m_places[p4].m_initials[2] = (u8)value; break;
    case 0x81E: m_timeTrialLevels[p1].m_places[p4].m_characterUsed = (u8)value; break;
    case 0x81F: m_timeTrialLevels[p1].m_places[p4].m_bestRaceTime = value; break;
    case 0x821: m_letterHuntLevels[p1].m_places[p4].m_awardLevel = (u8)value; break;
    case 0x822: m_letterHuntLevels[p1].m_places[p4].m_characterUsed = (u8)value; break;
    case 0x823: m_letterHuntLevels[p1].m_places[p4].m_initials[0] = (u8)value; break;
    case 0x824: m_letterHuntLevels[p1].m_places[p4].m_initials[1] = (u8)value; break;
    case 0x825: m_letterHuntLevels[p1].m_places[p4].m_initials[2] = (u8)value; break;
    case 0x848: m_letterHuntLevels[p1].m_places[p4].m_totalRaceTime = value; break;
    case 0x827: m_clockbusterLevels[p1].m_places[p4].m_awardLevel = (u8)value; break;
    case 0x828: m_clockbusterLevels[p1].m_places[p4].m_characterUsed = (u8)value; break;
    case 0x829: m_clockbusterLevels[p1].m_places[p4].m_initials[0] = (u8)value; break;
    case 0x82A: m_clockbusterLevels[p1].m_places[p4].m_initials[1] = (u8)value; break;
    case 0x82B: m_clockbusterLevels[p1].m_places[p4].m_initials[2] = (u8)value; break;
    case 0x82C: m_clockbusterLevels[p1].m_places[p4].m_numPacDots = (u8)value; break;
    case 0x849: m_clockbusterLevels[p1].m_places[p4].m_totalRaceTime = value; break;
    case 0x82D: m_battleLevelLockedMode[p1] = value; break;
    case 0x82E:
        if (p1 == 16 || p1 == 14)
            value = 1;
        m_characterLockedMode[p1] = value;
        break;
    case 0x830: m_levelLockedMode[p1] = value; break;
    case 0x832: m_memcardInitials[0] = (u8)value; break;
    case 0x833: m_memcardInitials[1] = (u8)value; break;
    case 0x834: m_memcardInitials[2] = (u8)value; break;
    case 0x835: m_creditsLockedMode = value; break;
    case 0x831: m_difficultyLockedMode[p1] = value; break;
    case 0x839: m_timeTrialLevels[p1].m_bestLapNewRecord = (s8)value; break;
    case 0x83A: m_timeTrialLevels[p1].m_newRecord = (u8)value; break;
    case 0x83B: m_letterHuntLevels[p1].m_newRecord = (u8)value; break;
    case 0x83C: m_clockbusterLevels[p1].m_newRecord = (u8)value; break;
    case 0x820: m_letterHuntLevels[p1].m_lockedMode = value; break;
    case 0x826: m_clockbusterLevels[p1].m_lockedMode = value; break;
    case 0x846:
    {
        u32 i, j;
        for (i = 0; i < 7; i++)
            for (j = 0; j < 4; j++)
                if (m_circuitDifficulties[i][j].m_lockedMode == 2)
                    m_circuitDifficulties[i][j].m_lockedMode = 0;
        for (i = 0; i < 16; i++)
            if (m_timeTrialLevels[i].m_lockedMode == 2)
                m_timeTrialLevels[i].m_lockedMode = 0;
        for (i = 0; i < 16; i++)
            if (m_letterHuntLevels[i].m_lockedMode == 2)
                m_letterHuntLevels[i].m_lockedMode = 0;
        for (i = 0; i < 16; i++)
            if (m_levelLockedMode[i] == 2)
                m_levelLockedMode[i] = 0;
        for (i = 0; i < 16; i++)
            if (m_clockbusterLevels[i].m_lockedMode == 2)
                m_clockbusterLevels[i].m_lockedMode = 0;
        for (i = 0; i < 6; i++)
            if (m_battleLevelLockedMode[i] == 2)
                m_battleLevelLockedMode[i] = 0;
        for (i = 0; i < 17; i++)
            if (m_characterLockedMode[i] == 2)
                m_characterLockedMode[i] = 0;
        for (i = 0; i < 4; i++)
            if (m_difficultyLockedMode[i] == 2)
                m_difficultyLockedMode[i] = 0;
        for (i = 0; i < 13; i++)
            if (m_weaponLockedMode[i] == 2)
                m_weaponLockedMode[i] = 0;
        if (m_creditsLockedMode == 2)
            m_creditsLockedMode = 0;
        break;
    }
    case 0x84B: m_34b4 = value != 0; break;
    case 0x84E: m_34b5 = value != 0; break;
    case 0x84D: m_34b7 = (u8)value; break;
    case 0x84C: m_34b8 = (u8)value; break;
    case 0x850: m_34b9 = (u8)value; break;
    case 0x851: m_34ba = (u8)value; break;
    case 0x853: m_34bb = (u8)value; break;
    case 0x852: m_34b6 = value != 0; break;
    case 0x854:
        if (p1 > 0 && p1 <= 8)
            m_players[p1 - 1].m_sessionJoined = value != 0;
        break;
    case 0x855:
        if (p1 > 0 && p1 <= 8)
            m_players[p1 - 1].m_sessionLocked = value != 0;
        break;
    case 0x858: m_34bc = value != 0; break;
    }
}

// FUNCTION: PMR 0x00412A20 // PSP: GameSettings_Process_Game::GetCodeVariable_Internal(unsigned int, unsigned int, unsigned int, unsigned int, unsigned int)
u32 GameSettings_Process_Game::GetCodeVariable_Internal(u32 id, u32 p1, u32 p2, u32 p3, u32 p4)
{
    switch (id)
    {
    case 0x7D0: return GetCV_PLAYER_RACECOMPLETE(p1);
    case 0x3E9: return GetCV_LOCALMACHINE_PLAYER();
    case 0x7D1: return GetCV_PLAYER_IN_TURBO(p1);
    case 0x7D2: return GetCV_PLAYER_TELEPORTING(p1);
    case 0x7D3: return GetCV_PLAYER_WITHLEADERWEAPON();
    case 0x7D4: return GetCV_PLAYER_HASWEAPON(p1);
    case 0x7D5: return GetCV_RACECOMPLETE();
    case 0x7D6: return GetCV_TOTAL_LAPS();
    case 0x7D7: return GetCV_RACE_TIMER_PAUSED();
    case 0x7D8: return GetCV_PLAYER_ID_AT_RANK(p1);
    case 0x7D9: return GetCV_PLAYER_LAPS_COMPLETED(p1);
    case 0x7DA: return GetCV_PLAYER_RACE_POSITION(p1);
    case 0x7DB: return GetCV_PLAYER_GOING_THE_RIGHT_DIRECTION(p1);
    case 0x7E0: return GetCV_PLAYER_SHORT_CIRCUITED_TRACK(p1);
    case 0x7DC: return GetCV_PLAYER_LAP_TIME(p1, p3);
    case 0x7DD: return GetCV_PLAYER_RACE_TIME(p1);
    case 0x7DE: return GetCV_PLAYER_LEADER_WEAPON_TARGET();
    case 0x7DF: return GetCV_PLAYER_AT_RANK_TOTAL_TIME(p1);
    case 0x7E1: return GetCV_PLAYER_CURRENT_KART_ANIMATION_STATE(p1);
    case 0x7E6: return GetCV_PMR_PLAYER_INVENTORY(p1, p3);
    case 0x7E7: return GetCV_PMR_SWITCH(p1, p3);
    case 0x7E8: return GetCV_PMR_POWERPELLET_ACTIVE_TIMER();
    case 0x7E9: return GetCV_PMR_GAMEMODE();
    case 0x7EA: return GetCV_PMR_ARENA_STARTING_TIMER();
    case 0x7E2: return GetCV_PLAYER_FREEZE_TIMER(p1);
    case 0x7EB: return GetCV_PMR_ARENA_CURRENT_TIMER();
    case 0x7EC: return GetCV_PMR_ARENA_RESPAWN_MODE();
    case 0x7ED: return GetCV_PMR_ARENA_STARTING_KILLS();
    case 0x7F0: return GetCV_PMR_ARENA_STARTING_HITPOINTS();
    case 0x7F1: return GetCV_PMR_ARENA_PLAYER_CURRENT_HITPOINTS(p1);
    case 0x7EE: return GetCV_PMR_ARENA_PLAYER_CURRENT_KILLS(p1);
    case 0x7F2: return GetCV_PMR_ARENA_PLAYER_COMPLETE(p1);
    case 0x7F5: return GetCV_PMR_ARENA_COMPLETE();
    case 0x7F3: return GetCV_PMR_ARENA_PLAYER_WINS_TALLY(p1);
    case 0x7F4: return GetCV_PMR_ARENA_PLAYER_IS_OVERALL_LEADER(p1);
    case 0x7EF: return GetCV_PMR_ARENA_PLAYER_CURRENT_DEATHS(p1);
    case 0x7F6: return GetCV_PLAYER_ID_FOR_PLAYER_NUM(p1);
    case 0x808: return GetCV_PLAYER_NUM_GHOSTS_EATEN();
    case 0x7F7: return GetCV_PLAYER_NUM_AT_RANK(p1);
    case 0x7F8: return GetCV_PMR_PLAYER_PERCH_POINT_OCCUPIED(p1, p3);
    case 0x809: return GetCV_PMR_ARENA_PLAYER_WEAPON_ID(p1);
    case 0x80A: return GetCV_PMR_ARENA_PLAYER_AMMO(p1);
    case 0x7F9: return GetCV_PMR_RACE_CIRCUIT_START();
    case 0x7FA: return GetCV_PMR_RACE_CIRCUIT_CUP_ID();
    case 0x7FB: return GetCV_PMR_RACE_CIRCUIT_CUP_AWARDLEVEL();
    case 0x7FC: return GetCV_PMR_RACE_CIRCUIT_RACES_TOTAL();
    case 0x7FD: return GetCV_PMR_RACE_CIRCUIT_RACES_COMPLETE();
    case 0x7FE: return GetCV_PMR_RACE_CIRCUIT_COMPLETE();
    case 0x7FF: return GetCV_PMR_RACE_CIRCUIT_PLAYER_POINTS_TOTAL(p1);
    case 0x800: return GetCV_PMR_RACE_CIRCUIT_PLAYER_POSITION_ADJUSTMENT(p1);
    case 0x804: return GetCV_PLAYER_POWERSLIDE_LEVEL(p1);
    case 0x805: return GetCV_PLAYER_POWERSLIDE_UPGRADE_AVAILABLE(p1);
    case 0x806: return GetCV_PLAYER_POWERSLIDE_DIRECTION(p1);
    case 0x801: return GetCV_PMR_RACE_CIRCUIT_PLAYER_NUM_AT_POINTS_LEADER_RANK(p1);
    case 0x802: return GetCV_PMR_RACE_CIRCUIT_NUM_DIFFICULTIES_UNLOCKED(p1);
    case 0x803: return GetCV_PMR_RACE_CIRCUIT_GOLD_WON(p1);
    case 0x807: return GetCV_PLAYER_NITRO(p1);
    case 0x80B: return GetCV_HUMAN_LEADER_PLAYER_NUM(p1);
    case 0x80C: return GetCV_MEMCARD_TOTAL_GHOSTS_EATEN();
    case 0x80D: return GetMEMCARD_CIRCUIT_DIFFICULTY_LOCKED_MODE(p1, p3);
    case 0x80E: return GetMEMCARD_CIRCUIT_DIFFICULTY_NEW_RECORD(p1, p3);
    case 0x80F: return GetMEMCARD_CIRCUIT_DIFFICULTY_AWARD_LEVEL(p1, p3);
    case 0x810: return GetMEMCARD_CIRCUIT_DIFFICULTY_TOTAL_POINTS(p1, p3);
    case 0x811: return GetMEMCARD_CIRCUIT_DIFFICULTY_TOTAL_RACE_TIME(p1, p3);
    case 0x812: return GetMEMCARD_CIRCUIT_DIFFICULTY_CHARACTER_USED(p1, p3);
    case 0x814: return GetMEMCARD_TIME_TRIAL_LEVEL_TESTER_GHOST_LOCKED_MODE(p1);
    case 0x815: return GetMEMCARD_TIME_TRIAL_LEVEL_GHOST_DATA_EXISTS(p1);
    case 0x816: return GetMEMCARD_TIME_TRIAL_LEVEL_BEST_LAP_INITIALS(p1, 0);
    case 0x817: return GetMEMCARD_TIME_TRIAL_LEVEL_BEST_LAP_INITIALS(p1, 1);
    case 0x818: return GetMEMCARD_TIME_TRIAL_LEVEL_BEST_LAP_INITIALS(p1, 2);
    case 0x819: return GetMEMCARD_TIME_TRIAL_LEVEL_BEST_LAP_CHARACTER_USED(p1);
    case 0x81A: return GetMEMCARD_TIME_TRIAL_LEVEL_BEST_LAP_TIME(p1);
    case 0x813: return GetMEMCARD_TIME_TRIAL_LEVEL_LOCKED_MODE(p1);
    case 0x81B: return GetMEMCARD_TIME_TRIAL_LEVEL_PLACE_INITIALS(p1, p3, 0);
    case 0x84A: return GetCV_PMR_RACE_ON_FINAL_LAP();
    case 0x836: return GetCV_PMR_CLASSIC_NUM_CYCLES();
    case 0x81C: return GetMEMCARD_TIME_TRIAL_LEVEL_PLACE_INITIALS(p1, p3, 1);
    case 0x81D: return GetMEMCARD_TIME_TRIAL_LEVEL_PLACE_INITIALS(p1, p3, 2);
    case 0x81E: return GetMEMCARD_TIME_TRIAL_LEVEL_PLACE_CHARACTER_USED(p1, p3);
    case 0x81F: return GetMEMCARD_TIME_TRIAL_LEVEL_PLACE_BEST_RACE_TIME(p1, p3);
    case 0x821: return GetMEMCARD_LETTER_HUNT_LEVEL_PLACE_AWARD_LEVEL(p1, p3);
    case 0x822: return GetMEMCARD_LETTER_HUNT_LEVEL_PLACE_CHARACTER_USED(p1, p3);
    case 0x823: return GetMEMCARD_LETTER_HUNT_LEVEL_PLACE_INITIALS(p1, p3, 0);
    case 0x824: return GetMEMCARD_LETTER_HUNT_LEVEL_PLACE_INITIALS(p1, p3, 1);
    case 0x825: return GetMEMCARD_LETTER_HUNT_LEVEL_PLACE_INITIALS(p1, p3, 2);
    case 0x848: return GetMEMCARD_LETTER_HUNT_LEVEL_PLACE_TOTAL_RACE_TIME(p1, p3);
    case 0x827: return GetMEMCARD_CLOCKBUSTER_LEVEL_PLACE_AWARD_LEVEL(p1, p3);
    case 0x828: return GetMEMCARD_CLOCKBUSTER_LEVEL_PLACE_CHARACTER_USED(p1, p3);
    case 0x829: return GetMEMCARD_CLOCKBUSTER_LEVEL_PLACE_INITIALS(p1, p3, 0);
    case 0x82A: return GetMEMCARD_CLOCKBUSTER_LEVEL_PLACE_INITIALS(p1, p3, 1);
    case 0x82B: return GetMEMCARD_CLOCKBUSTER_LEVEL_PLACE_INITIALS(p1, p3, 2);
    case 0x82C: return GetMEMCARD_CLOCKBUSTER_LEVEL_PLACE_NUM_PAC_DOTS(p1, p3);
    case 0x849: return GetMEMCARD_CLOCKBUSTER_LEVEL_PLACE_TOTAL_RACE_TIME(p1, p3);
    case 0x82D: return GetMEMCARD_BATTLE_LEVEL_LOCKED_MODE(p1);
    case 0x82E: return GetMEMCARD_CHARACTER_LOCKED_MODE(p1);
    case 0x82F: return GetCV_1P_CHAR_SELECTION_WHEEL_CHARACTER_LOCKED(p1);
    case 0x830: return GetMEMCARD_LEVEL_LOCKED_MODE(p1);
    case 0x832: return GetMEMCARD_INITIALS(0);
    case 0x833: return GetMEMCARD_INITIALS(1);
    case 0x834: return GetMEMCARD_INITIALS(2);
    case 0x835: return GetMEMCARD_CREDITS_LOCKED_MODE();
    case 0x847: return GetMEMCARD_DISABLE_PACMACHINE_CAMERA();
    case 0x837: return GetMEMCARD_WEAPON_LOCKED_MODE(p1);
    case 0x831: return GetMEMCARD_DIFFICULTY_LOCKED_MODE(p1);
    case 0x838: return GetCV_CURRENT_DIFFICULTY_MAX();
    case 0x839: return GetMEMCARD_TIME_TRIAL_LEVEL_BEST_LAP_NEW_RECORD(p1);
    case 0x83A: return GetMEMCARD_TIME_TRIAL_LEVEL_NEW_RECORD(p1, p3);
    case 0x83B: return GetMEMCARD_LETTER_HUNT_LEVEL_NEW_RECORD(p1, p3);
    case 0x83C: return GetMEMCARD_CLOCKBUSTER_LEVEL_NEW_RECORD(p1, p3);
    case 0x820: return GetMEMCARD_LETTER_HUNT_LEVEL_LOCKED_MODE(p1);
    case 0x826: return GetMEMCARD_CLOCKBUSTER_LEVEL_LOCKED_MODE(p1);
    case 0x83D: return GetCV_ANYTHING_JUST_UNLOCKED();
    case 0x83E: return GetCV_ANY_CIRCUIT_JUST_UNLOCKED();
    case 0x859: return GetCV_ANY_LEVEL_JUST_UNLOCKED();
    case 0x83F: return GetCV_ANY_TIME_TRIAL_JUST_UNLOCKED();
    case 0x840: return GetCV_ANY_LETTER_HUNT_JUST_UNLOCKED();
    case 0x841: return GetCV_ANY_CLOCKBUSTER_JUST_UNLOCKED();
    case 0x842: return GetCV_ANY_BATTLE_JUST_UNLOCKED();
    case 0x843: return GetCV_ANY_CHARACTER_JUST_UNLOCKED();
    case 0x844: return GetCV_ANY_DIFFICULTY_JUST_UNLOCKED();
    case 0x845: return GetCV_ANY_WEAPONS_JUST_UNLOCKED();
    case 0x84B: return m_34b4;
    case 0x84E: return m_34b5;
    case 0x84D: return m_34b7;
    case 0x84C: return m_34b8;
    case 0x850: return m_34b9;
    case 0x84F: return GetCV_PMR_NETWORK_NUMBER_OF_GROUPS();
    case 0x851: return m_34ba;
    case 0x853: return m_34bb;
    case 0x852: return m_34b6;
    case 0x854: return GetCV_PMR_NETWORK_PLAYER_SESSION_JOINED(p1);
    case 0x855: return GetCV_PMR_NETWORK_PLAYER_SESSION_LOCKED(p1);
    case 0x858: return m_34bc;
    case 0x85B: return GetCV_NEXT_LEVEL_NUMBER();
    case 0x85A: return GetCV_NEXT_LEVEL_UNLOCKED();
    case 0x85C: return GetCV_NEXT_TIME_TRIAL_LEVEL_UNLOCKED();
    case 0x85D: return GetCV_NEXT_LETTER_HUNT_LEVEL_UNLOCKED();
    case 0x85E: return GetCV_NEXT_CLOCKBUSTER_LEVEL_UNLOCKED();
    case 0x85F:
    {
        Players_Process* players = m_pThingManager->m_pPlayers;
        Player_Base* player = players->GetPlayerByNum(p1);
        if (player)
        {
            Thing_PMR_Kart_Base* kart = player->m_kart;
            if (kart)
            {
                if (kart->IsOriginalKart())
                    return 0;
                if (kart->IsPacMachine())
                    return 1;
                return kart->IsGhost() ? 2 : 3;
            }
        }
        break;
    }
    case 0x860:
    {
        Players_Process* players = m_pThingManager->m_pPlayers;
        Player_Base* player = players->GetPlayerByNum(p1);
        if (player)
            return player->IsHumanPlayer() != 0;
        break;
    }
    case 0x861:
    {
        u32 best = 0;
        for (u32 i = 0; i <= m_state.m_total; i++)
            if (m_3b40[i][0] > best)
                best = m_3b40[i][0];
        return m_3b40[p1 - 1][0] >= best;
    }
    case 0x862:
        if (p1 > 0 && p1 <= 8)
            return m_players[p1 - 1].m_racePosition;
        return 1;
    case 0x863:
        if (p1 > 0 && p1 <= 8 && p3 > 0 && p3 <= 4)
            return m_3b40[p1 - 1][p3 - 1];
        break;
    case 0x864: return GetCV_PMR_CLOCKBUSTER_GET_BRONZE_REQ(p1);
    case 0x865: return GetCV_PMR_CLOCKBUSTER_GET_SILVER_REQ(p1);
    case 0x866: return GetCV_PMR_CLOCKBUSTER_GET_GOLD_REQ(p1);
    case 0x867: return GetCV_PMR_CLOCKBUSTER_GET_TOTAL(p1);
    }
    return 0;
}

// FUNCTION: PMR 0x00413710 // PSP: GameSettings_Process_Game::GameSettings_Process_Game()
GameSettings_Process_Game::GameSettings_Process_Game()
    : GameSettings_Process(&m_globalProfileData, (Profile_Data*)m_profileData, (Profile_Data*)m_gameData)
{
    m_mcp = 0;
    m_3be4 = 0;
    m_2060 = 0;
    IO::InputDevice::GenerateAxisTable(m_axisTable, 0x100, 0, 0xFFFF, 1.0f);
    IO::InputDevice::GenerateAxisTable(m_axisTable3, 0x100, 0, 0xFFFF, -1.0f);
    sprintf(m_profileName, "Profile 1");
    sprintf(m_globalSaveName.m_name, "%s", "PMR");
    m_globalSaveName.m_size = 0x10;
    sprintf(m_genericSaveName.m_name, "%s", m_profileName);
    m_genericSaveName.m_size = 0x1280;
    u32 i = 0;
    u32* size = &m_ghostSaveNames[0].m_size;
    do
    {
        sprintf((char*)size - 0x40, "Ghost%d", i);
        *size = 0x2598;
        size += sizeof(GameSaveName) / sizeof(u32);
    } while (++i < 15);
    memset(m_65bc, 0, sizeof(m_65bc));
}

// FUNCTION: PMR 0x004138F0 // PSP: GameSettings_Process_Game::IsNetworkReady() // STANDIN: SetCodeVariable_Internal calls it as IsNetworkReadyAsChar (char return, linked by /alternatename)
int GameSettings_Process_Game::IsNetworkReady()
{
    if (m_34b4 && !m_34b5)
        return 0;
    return 1;
}
#pragma comment(linker, "/alternatename:?IsNetworkReadyAsChar@GameSettings_Process_Game@@QAEDXZ=?IsNetworkReady@GameSettings_Process_Game@@QAEHXZ")

// FUNCTION: PMR 0x00413A40
Players_Process_PMR* GameSettings_Process_Game::GetPlayersProcess()
{
    GameProcesses_E4* e = m_pGameProcesses;
    GameProcesses_B24* b = static_cast<GameProcesses*>(e);
    return b->m_0;
}

// FUNCTION: PMR 0x00413910 sym=?Reset@?$GhostKartSinkBase@VGhostKartData@@@@UAEXXZ
// FUNCTION: PMR 0x00413930 sym=?IsComplete@?$GhostKartSinkBase@VGhostKartData@@@@UBE_NXZ
// FUNCTION: PMR 0x00413940 sym=??_G?$GhostKartSourceBase@VGhostKartData@@@@UAEPAXI@Z
// FUNCTION: PMR 0x00413960 sym=?Reset@?$GhostKartSourceBase@VGhostKartData@@@@UAEXXZ
// FUNCTION: PMR 0x00413980 sym=?IsComplete@?$GhostKartSourceBase@VGhostKartData@@@@UBE_NXZ
// FUNCTION: PMR 0x004139B0 sym=?GetKartScript@GhostKartData@@UBEIXZ
// FUNCTION: PMR 0x004139C0 sym=?SetKartScript@GhostKartData@@UAEXI@Z
// FUNCTION: PMR 0x004139D0 sym=?Complete@GhostKartData@@UAEXI@Z
// FUNCTION: PMR 0x004139F0 sym=?GetRaceTime@GhostKartData@@UBEIXZ
// FUNCTION: PMR 0x00413A00 sym=??_EGhostKartData@@W3AEPAXI@Z
// FUNCTION: PMR 0x00413A10 sym=?GetRaceTime@GhostKartData@@W3BEIXZ
// FUNCTION: PMR 0x00413A20 sym=??_GGhostKartData@@UAEPAXI@Z
// FUNCTION: PMR 0x00413A60 sym=??_GGameSettingsNetSource@@UAEPAXI@Z
// FUNCTION: PMR 0x00413A80 sym=??_EGameSettings_Process_Game@@WCOCE@AEPAXI@Z
// FUNCTION: PMR 0x00413A90 sym=??_EGameSettings_Process_Game@@WCOCI@AEPAXI@Z
// FUNCTION: PMR 0x00413AA0 sym=??_EGameSettings_Process_Game@@WCODM@AEPAXI@Z
// FUNCTION: PMR 0x00413AB0 sym=??_GGameSettings_Process_Game@@UAEPAXI@Z
// FUNCTION: PMR 0x004144F0 sym=??1NetInstantiable@@UAE@XZ

#if !defined(_MSC_VER)
#include <stddef.h>
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(sizeof(void*) != 8 || (offsetof(GameSettings_Process_Game, m_2df0) == 0x2E38 && offsetof(GameSettings_Process_Game, m_2e0c) == 0x2E58
    && offsetof(GameSettings_Process_Game, m_2e14) == 0x2E60 && offsetof(GameSettings_Process_Game, m_endMode) == 0x2E68
    && offsetof(GameSettings_Process_Game, m_endKind) == 0x2E6C), "native GameSettings_Process progression state (unit_00410000.cpp, r11_gs.cpp)");
static_assert(sizeof(void*) != 8 || (sizeof(GameInfo) == 0x158 && offsetof(GameInfo, m_size) == 0x150 && offsetof(GameInfoA8, m_path) == offsetof(GameInfo, m_name2)
    && offsetof(GameInfoA8, m_size) == offsetof(GameInfo, m_size)), "native GameInfo (gs_range2.cpp's buffers 0x158, unit_00440000.cpp's view)");
static_assert(sizeof(void*) != 8 || (sizeof(GameProcesses) == 0x100 && sizeof(GameProcesses_B08) == 0x30 && sizeof(GameProcesses_B24) == 0x38
    && sizeof(GameProcesses_B40) == 0x68), "native process table view (Game.cpp's WorldCtx: 32-bit offset X at 2X)");
static_assert(offsetof(SessionLobby, m_numGroups) == PMR_MATCHMAKER_COUNT && offsetof(Session, m_lobby) == PMR_NETPROC_MATCHMAKER,
    "Network_Process view (pmr/NetworkProcessView.h)");
static_assert(offsetof(Network_Process, m_1b04) == PMR_NETPROC_GAME_MESSAGEPAIRS,
    "Network_Process_Game view (pmr/NetworkProcessView.h)");
#pragma clang diagnostic pop
#endif

#if !defined(_MSC_VER)
#include "pmr/ViewSize.h"
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(__builtin_offsetof(GameSettings_Process_Game, m_2060) == PMR_GS_NAME
              && __builtin_offsetof(GameSettings_Process_Game, m_pProfileData) == PMR_GS_PROFILEDATA
              && __builtin_offsetof(GameSettings_Process_Game, m_gameState) == PMR_GS_GAMESTATE
              && __builtin_offsetof(GameSettings_Process_Game, m_players) == PMR_GS_STATE(0x2F74)
              && __builtin_offsetof(GameSettings_Process_Game, m_34b4) == PMR_GS_STATE(0x34B4)
              && __builtin_offsetof(GameSettings_Process_Game, m_3be4) == PMR_GS_3BE4
              && __builtin_offsetof(GameSettings_Process_Game, m_65bc) == PMR_GS_65B8 + 4
              && __builtin_offsetof(GameSettings_Process_Game, m_ghostState) == PMR_GS_GHOSTSTATE
              && __builtin_offsetof(GameSettings_Process_Game, m_ghostState.m_ghost) == PMR_GS_GHOST
              && __builtin_offsetof(GameSettings_Process_Game, m_ghostState.m_slot) == PMR_GS_GHOSTSLOT
              && sizeof(GamePlayerState) == 0xA8, "GameSettings_Process_Game (pmr/ViewSize.h)");
#pragma clang diagnostic pop
#endif

PMR_KOFFSET(Thing_PMR_Kart_Base, m_info, 0x248);
