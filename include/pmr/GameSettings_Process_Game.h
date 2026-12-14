#ifndef PMR_GAMESETTINGS_PROCESS_GAME_H
#define PMR_GAMESETTINGS_PROCESS_GAME_H

#include "pmr/types.h"
#include "pmr/GameSettings_Process.h"
#include "pmr/GhostKartData.h"
#include "pmr/NetSource.h"

class Players_Process;
class Players_Process_PMR;
struct GameProcesses;
struct MCP;
struct GameInfo;
class NetInstance;
class Network_Process;
struct GameData;

namespace sbi { namespace net {
class Message;
class MessageReader;
#ifndef PMR_SBI_MESSAGESLOT
#define PMR_SBI_MESSAGESLOT
class MessageSlot
{
public:
    virtual ~MessageSlot() {}
    virtual void OnMessage(int type, int from, MessageReader* reader) = 0;
};
#endif
} }

class GameSettingsNetMessageSource : public sbi::net::MessageSlot
{
public:
    GameSettingsNetMessageSource() {}
    inline void Connect(sbi::net::Message* message);
    sbi::net::Message* m_message;
    NetSignalConnection m_connection;
};
class GameSettingsNetSource : public NetSourceBase, public GameSettingsNetMessageSource
{
public:
    virtual sbi::net::Message* GetNetMessage() { return m_message; }
};
#include "pmr/NetInstance.h"

struct GamePlayerState
{
    s8 m_inTurbo;
    s8 m_teleporting;
    s8 m_withLeaderWeapon;
    s8 m_hasWeapon;
    s8 m_shortCircuitedTrack;
    s8 m_arenaComplete;
    u8 m_arenaFinishOrder;
    s8 m_arenaOverallLeader;
    s8 m_powerslideUpgradeAvailable;
    u8 pad9[3];
    u32 m_powerslideDirection;
    u32 m_goingTheRightDirection;
    u32 m_lapsCompleted;
    u32 m_racePosition;
    u32 m_lapTimes[8];
    u32 m_totalRaceTime;
    u32 m_raceTime;
    u32 m_inventory[13];
    u32 m_arenaHitpoints;
    u32 m_arenaKills;
    u32 m_arenaDeaths;
    u32 m_perchPoints;
    int m_circuitPoints;
    u32 m_circuitPositionAdjustment;
    u32 m_powerslideLevel;
    u32 m_freezeTimer;
    u32 m_nitro;
    u32 m_arenaAmmo;
    u32 m_arenaWeaponId;
    u8 m_sessionJoined;
    u8 m_sessionLocked;
    u8 padA6[2];
};

struct MemcardCircuitDifficulty
{
    u8 m_awardLevel;
    s8 m_newRecord;
    u8 m_characterUsed;
    u8 pad3;
    u32 m_totalPoints;
    u32 m_totalRaceTime;
    u32 m_lockedMode;
};
struct MemcardTimeTrialPlace { u8 m_initials[3]; u8 m_characterUsed; u32 m_bestRaceTime; u32 m_8; };
struct MemcardTimeTrialLevel
{
    u32 m_lockedMode;
    u32 m_testerGhostLockedMode;
    s8 m_ghostDataExists;
    s8 m_bestLapNewRecord;
    u8 m_newRecord;
    u8 m_bestLapInitials[3];
    u8 m_bestLapCharacterUsed;
    u8 padF;
    u32 m_bestLapTime;
    u32 m_14;
    MemcardTimeTrialPlace m_places[4];
    u8 pad48[8];
};
struct MemcardLetterHuntPlace { u8 m_awardLevel; u8 m_characterUsed; u8 m_initials[6]; u32 m_totalRaceTime; };
struct MemcardLetterHuntLevel
{
    u8 m_newRecord;
    u8 pad1[3];
    u32 m_lockedMode;
    MemcardLetterHuntPlace m_places[5];
};
struct MemcardClockbusterPlace { u8 m_awardLevel; u8 m_characterUsed; u8 m_initials[6]; u32 m_numPacDots; u32 m_totalRaceTime; };
struct MemcardClockbusterLevel
{
    u8 m_newRecord;
    u8 pad1[3];
    u32 m_lockedMode;
    MemcardClockbusterPlace m_places[5];
};

struct ControllerSettings { u8 m_forceFeedback; u8 pad1; u8 m_2; u8 pad3; int m_4; };

struct GameSettings_Game_StateBlock { u32 m_words[0x19F]; };

struct GameSaveName { char m_name[0x40]; u32 m_size; };

struct GhostState
{
    GhostState() { m_slot = -1; }
    void Reset();

    u8 m_dirty;
    u8 pad1[3];
    GhostKartData* m_current;
    GhostKartData m_record;
    GhostKartData m_ghost;
    int m_slot;
};

class GameSettings_Process_Game : public GameSettings_Process, public GameSettingsNetSource, public NetInstantiable
{
public:
    GameSettings_Process_Game();

    // Process_Base / Process_Serializer
    virtual void ProcessAdded(ProcessManager* mgr, Process_Base* p);
    virtual void Heartbeat(ProcessManager* mgr);
    virtual void ProcessRemoved(ProcessManager* mgr, Process_Base* p);
    virtual bool SaveProcess();
    virtual bool RestoreProcess();

    // GameSettings_Process
    virtual void Destroy();
    virtual void GetProfileInfo(GameInfo* info, char save);
    virtual u32 GetProfileSize(char save);
    virtual ProgScript* GetProgScript(u32 index);
    virtual void RestartCurrentLevel();
    virtual void EndLevel(char kind, u8 mode);
    virtual void ApplyDefaultGameData();
    virtual IO::InputSetID GetPlayerInputSet(u32 player) const;
    virtual int GetInterfaceDirectionalButton(InterfaceDirectionalButton b) const;
    virtual int GetLookerButton(LookerButton b) const;
    virtual int GetWildcardButton(WildcardButton b) const;
    virtual void DeviceAttached(IO::InputSetID set, u32 device);
    virtual void DeviceDetached(IO::InputSetID set, u32 device);
    virtual void SetMemcardDefaults(char unlock);
    virtual void SetCodeVariable_Internal(u32 id, u32 p1, u32 value, u32 p3, u32 p4, u32 p5);
    virtual u32 GetCodeVariable_Internal(u32 id, u32 p1, u32 p2, u32 p3, u32 p4);
    virtual void RestartCurrentLevel_Internal();
    virtual void ResetCurrentLevel_Internal();
    virtual void ResetGame_Internal();
    virtual bool PreSaveGameData();
    virtual void PostSaveGameData();

    // sbi::net::MessageSlot
    virtual void OnMessage(int type, int from, sbi::net::MessageReader* reader);

    bool Create(GameProcesses* processes);
    void NetInit();
    void NetDestroy();
    MCP* GetMCP();
    void RefreshMCPTextures();
    GameData* GetGameData();
    void SetPlayerControls();
    u32 GetPlayerBestLapTime(u32 player);
    bool IsPlayerComplete(u32 player);
    void ArenaComplete();
    void GetGhostProfileInfo(GameInfo* info, u32 slot);
    bool SaveGhostData(void* buffer, u32 slot);
    bool LoadGhostData(void* buffer, u32 slot);
    void SetSwitch(u32 kind, u32 index, bool on);
    int IsNetworkReady();
    char IsNetworkReadyAsChar();
    Players_Process_PMR* GetPlayersProcess();
    bool IsForceFeedbackEnabled(u32 player) { return GetControllerSettings(player)->m_forceFeedback != 0; }
    void InitializeInput();

    u8 GetCV_PMR_CLOCKBUSTER_GET_BRONZE_REQ(u32 level);
    u8 GetCV_PMR_CLOCKBUSTER_GET_SILVER_REQ(u32 level);
    u8 GetCV_PMR_CLOCKBUSTER_GET_GOLD_REQ(u32 level);
    u8 GetCV_PMR_CLOCKBUSTER_GET_TOTAL(u32 level);
    char GetCV_ANY_CIRCUIT_JUST_UNLOCKED();
    char GetCV_ANY_LEVEL_JUST_UNLOCKED();
    char GetCV_ANY_TIME_TRIAL_JUST_UNLOCKED();
    char GetCV_ANY_LETTER_HUNT_JUST_UNLOCKED();
    char GetCV_ANY_CLOCKBUSTER_JUST_UNLOCKED();
    char GetCV_ANY_BATTLE_JUST_UNLOCKED();
    char GetCV_ANY_CHARACTER_JUST_UNLOCKED();
    char GetCV_ANY_DIFFICULTY_JUST_UNLOCKED();
    char GetCV_ANY_WEAPONS_JUST_UNLOCKED();
    u32 GetCV_NEXT_LEVEL_NUMBER();
    char GetCV_NEXT_TIME_TRIAL_LEVEL_UNLOCKED();
    char GetCV_NEXT_LETTER_HUNT_LEVEL_UNLOCKED();
    char GetCV_NEXT_CLOCKBUSTER_LEVEL_UNLOCKED();
    char GetCV_ANYTHING_JUST_UNLOCKED();
    char GetCV_NEXT_LEVEL_UNLOCKED();
    u32 GetMEMCARD_CIRCUIT_DIFFICULTY_LOCKED_MODE(u32 circuit, u32 difficulty);
    char GetMEMCARD_CIRCUIT_DIFFICULTY_NEW_RECORD(u32 circuit, u32 difficulty);
    u8 GetMEMCARD_CIRCUIT_DIFFICULTY_AWARD_LEVEL(u32 circuit, u32 difficulty);
    u32 GetMEMCARD_CIRCUIT_DIFFICULTY_TOTAL_POINTS(u32 circuit, u32 difficulty);
    u32 GetMEMCARD_CIRCUIT_DIFFICULTY_TOTAL_RACE_TIME(u32 circuit, u32 difficulty);
    u8 GetMEMCARD_CIRCUIT_DIFFICULTY_CHARACTER_USED(u32 circuit, u32 difficulty);
    u32 GetMEMCARD_TIME_TRIAL_LEVEL_LOCKED_MODE(u32 level);
    u32 GetMEMCARD_TIME_TRIAL_LEVEL_TESTER_GHOST_LOCKED_MODE(u32 level);
    char GetMEMCARD_TIME_TRIAL_LEVEL_GHOST_DATA_EXISTS(u32 level);
    u8 GetMEMCARD_TIME_TRIAL_LEVEL_BEST_LAP_INITIALS(u32 level, u8 i);
    u8 GetMEMCARD_TIME_TRIAL_LEVEL_BEST_LAP_CHARACTER_USED(u32 level);
    u32 GetMEMCARD_TIME_TRIAL_LEVEL_BEST_LAP_TIME(u32 level);
    char GetMEMCARD_TIME_TRIAL_LEVEL_BEST_LAP_NEW_RECORD(u32 level);
    u8 GetMEMCARD_TIME_TRIAL_LEVEL_NEW_RECORD(u32 level, u32 place);
    u8 GetMEMCARD_TIME_TRIAL_LEVEL_PLACE_INITIALS(u32 level, u32 place, u8 i);
    u8 GetMEMCARD_TIME_TRIAL_LEVEL_PLACE_CHARACTER_USED(u32 level, u32 place);
    u32 GetMEMCARD_TIME_TRIAL_LEVEL_PLACE_BEST_RACE_TIME(u32 level, u32 place);
    u32 GetMEMCARD_LETTER_HUNT_LEVEL_LOCKED_MODE(u32 level);
    u8 GetMEMCARD_LETTER_HUNT_LEVEL_NEW_RECORD(u32 level, u32 place);
    u8 GetMEMCARD_LETTER_HUNT_LEVEL_PLACE_AWARD_LEVEL(u32 level, u32 place);
    u8 GetMEMCARD_LETTER_HUNT_LEVEL_PLACE_CHARACTER_USED(u32 level, u32 place);
    u8 GetMEMCARD_LETTER_HUNT_LEVEL_PLACE_INITIALS(u32 level, u32 place, u8 i);
    u32 GetMEMCARD_LETTER_HUNT_LEVEL_PLACE_TOTAL_RACE_TIME(u32 level, u32 place);
    u8 GetMEMCARD_CLOCKBUSTER_LEVEL_NEW_RECORD(u32 level, u32 place);
    u32 GetMEMCARD_CLOCKBUSTER_LEVEL_LOCKED_MODE(u32 level);
    u8 GetMEMCARD_CLOCKBUSTER_LEVEL_PLACE_AWARD_LEVEL(u32 level, u32 place);
    u8 GetMEMCARD_CLOCKBUSTER_LEVEL_PLACE_CHARACTER_USED(u32 level, u32 place);
    u8 GetMEMCARD_CLOCKBUSTER_LEVEL_PLACE_INITIALS(u32 level, u32 place, u8 i);
    u32 GetMEMCARD_CLOCKBUSTER_LEVEL_PLACE_NUM_PAC_DOTS(u32 level, u32 place);
    u32 GetMEMCARD_CLOCKBUSTER_LEVEL_PLACE_TOTAL_RACE_TIME(u32 level, u32 place);
    u32 GetMEMCARD_BATTLE_LEVEL_LOCKED_MODE(u32 level);
    u32 GetMEMCARD_CHARACTER_LOCKED_MODE(u32 character);
    char GetCV_1P_CHAR_SELECTION_WHEEL_CHARACTER_LOCKED(u32 character);
    u32 GetMEMCARD_LEVEL_LOCKED_MODE(u32 level);
    u32 GetMEMCARD_DIFFICULTY_LOCKED_MODE(u32 difficulty);
    u8 GetCV_CURRENT_DIFFICULTY_MAX();
    u8 GetMEMCARD_INITIALS(u8 i);
    u32 GetMEMCARD_CREDITS_LOCKED_MODE();
    u32 GetCV_MEMCARD_TOTAL_GHOSTS_EATEN();
    char GetMEMCARD_DISABLE_PACMACHINE_CAMERA();
    u32 GetMEMCARD_WEAPON_LOCKED_MODE(u32 weapon);
    __forceinline u32 GetPlayerInventory(u32 player, u32 item)
    {
        u32 r = 0;
        if (item < 13)
        {
            if (item == 12)
                return m_players[player - 1].m_inventory[2] + m_players[player - 1].m_inventory[3] + m_players[player - 1].m_inventory[4];
            r = m_players[player - 1].m_inventory[item];
        }
        return r;
    }
    u32 ArenaScore(u32 i) { return m_players[i].m_inventory[2] + m_players[i].m_inventory[3] + m_players[i].m_inventory[4]; }
    u32 GetCV_PMR_PLAYER_INVENTORY(u32 player, u32 item);
    u32 GetCV_PMR_SWITCH(u32 kind, u32 index);
    u32 GetCV_PMR_POWERPELLET_ACTIVE_TIMER();
    u32 GetCV_LOCALMACHINE_PLAYER();
    u32 GetCV_PLAYER_RACECOMPLETE(u32 player);
    u32 GetCV_PLAYER_NUM_GHOSTS_EATEN();
    u32 GetCV_PLAYER_IN_TURBO(u32 player);
    u32 GetCV_PLAYER_TELEPORTING(u32 player);
    u32 GetCV_PLAYER_WITHLEADERWEAPON();
    u32 GetCV_PLAYER_HASWEAPON(u32 player);
    u32 GetCV_RACECOMPLETE();
    u32 GetCV_TOTAL_LAPS();
    u32 GetCV_RACE_TIMER_PAUSED();
    u32 GetCV_PLAYER_ID_AT_RANK(u32 rank);
    u32 GetCV_PLAYER_LAPS_COMPLETED(u32 player);
    u32 GetCV_PLAYER_RACE_POSITION(u32 player);
    u32 GetCV_PLAYER_NUM_AT_RANK(u32 rank);
    u32 GetCV_PLAYER_GOING_THE_RIGHT_DIRECTION(u32 player);
    u32 GetCV_PLAYER_CURRENT_KART_ANIMATION_STATE(u32 player);
    u32 GetCV_PLAYER_SHORT_CIRCUITED_TRACK(u32 player);
    u32 GetCV_PLAYER_LAP_TIME(u32 player, u32 lap);
    u32 GetCV_PMR_PLAYER_PERCH_POINT_OCCUPIED(u32 player, u32 point);
    u32 GetCV_PLAYER_RACE_TIME(u32 player);
    u32 GetCV_PLAYER_LEADER_WEAPON_TARGET();
    u32 GetCV_PLAYER_AT_RANK_TOTAL_TIME(u32 rank);
    u32 GetCV_PMR_GAMEMODE();
    u32 GetCV_PMR_ARENA_STARTING_TIMER();
    u32 GetCV_PLAYER_FREEZE_TIMER(u32 player);
    u32 GetCV_PMR_RACE_ON_FINAL_LAP();
    u32 GetCV_PMR_ARENA_CURRENT_TIMER();
    u32 GetCV_PMR_ARENA_RESPAWN_MODE();
    u32 GetCV_PMR_ARENA_STARTING_KILLS();
    u32 GetCV_PMR_ARENA_STARTING_HITPOINTS();
    u32 GetCV_PMR_ARENA_PLAYER_CURRENT_HITPOINTS(u32 player);
    u32 GetCV_PMR_ARENA_PLAYER_CURRENT_KILLS(u32 player);
    u32 GetCV_PMR_CLASSIC_NUM_CYCLES();
    u32 GetCV_PMR_ARENA_PLAYER_COMPLETE(u32 player);
    u32 GetCV_PMR_ARENA_COMPLETE();
    u32 GetCV_PMR_ARENA_PLAYER_WINS_TALLY(u32 player);
    u32 GetCV_PMR_ARENA_PLAYER_IS_OVERALL_LEADER(u32 player);
    u32 GetCV_PMR_ARENA_PLAYER_CURRENT_DEATHS(u32 player);
    u32 GetCV_PMR_ARENA_PLAYER_WEAPON_ID(u32 player);
    u32 GetCV_PMR_ARENA_PLAYER_AMMO(u32 player);
    u32 GetCV_PLAYER_ID_FOR_PLAYER_NUM(u32 num);
    u32 GetCV_PMR_RACE_CIRCUIT_START();
    u32 GetCV_PMR_RACE_CIRCUIT_CUP_ID();
    u32 GetCV_PMR_RACE_CIRCUIT_CUP_AWARDLEVEL();
    u32 GetCV_PMR_RACE_CIRCUIT_RACES_TOTAL();
    u32 GetCV_PMR_RACE_CIRCUIT_RACES_COMPLETE();
    u32 GetCV_PMR_RACE_CIRCUIT_COMPLETE();
    u32 GetCV_PMR_RACE_CIRCUIT_PLAYER_POINTS_TOTAL(u32 player);
    u32 GetCV_PMR_RACE_CIRCUIT_PLAYER_POSITION_ADJUSTMENT(u32 player);
    u32 GetCV_PLAYER_POWERSLIDE_LEVEL(u32 player);
    u32 GetCV_PLAYER_POWERSLIDE_UPGRADE_AVAILABLE(u32 player);
    u32 GetCV_PLAYER_POWERSLIDE_DIRECTION(u32 player);
    u32 GetCV_PMR_RACE_CIRCUIT_PLAYER_NUM_AT_POINTS_LEADER_RANK(u32 rank);
    u32 GetCV_PMR_RACE_CIRCUIT_NUM_DIFFICULTIES_UNLOCKED(u32 circuit);
    u32 GetCV_PMR_RACE_CIRCUIT_GOLD_WON(u32 circuit);
    u32 GetCV_PLAYER_NITRO(u32 player);
    u32 GetCV_HUMAN_LEADER_PLAYER_NUM(u32 player);
    u8 GetCV_PMR_NETWORK_PLAYER_SESSION_JOINED(u32 player) const;
    u8 GetCV_PMR_NETWORK_PLAYER_SESSION_LOCKED(u32 player) const;
    u8 GetCV_PMR_NETWORK_NUMBER_OF_GROUPS() const;

    union {
        GameSettings_Game_StateBlock m_gameState;
        struct {
            u32 m_localMachinePlayer;
            u32 m_totalLaps;
            u32 m_circuitCupId;
            u32 m_circuitCupAwardLevel;
            u32 m_circuitRacesTotal;
            u32 m_circuitRacesComplete;
            u32 m_numGhostsEaten;
            u32 m_classicNumCycles;
            s8 m_raceOnFinalLap;
            u8 m_circuitComplete;
            u8 m_circuitStart;
            s8 m_raceComplete;
            s8 m_raceTimerPaused;
            u8 m_gameMode;
            u8 pad2e6a[2];
            int m_powerPelletActiveTimer;
            u32 m_leaderWeaponTarget;
            u32 m_arenaStartingTimer;
            u32 m_arenaCurrentTimer;
            u32 m_arenaRespawnMode;
            u32 m_arenaStartingKills;
            u32 m_arenaStartingHitpoints;
            u8 m_arenaComplete;
            u8 pad2e89[3];
            u32 m_memcardTotalGhostsEaten;
            u32 m_rankPlayer[8];
            u32 m_circuitRankPlayer[8];
            u32 m_rankTime[8];
            s8 m_switches[13][10];
            u8 pad2f72[2];
            GamePlayerState m_players[8];
            u8 m_34b4;
            u8 m_34b5;
            u8 m_34b6;
            u8 m_34b7;
            u8 m_34b8;
            u8 m_34b9;
            u8 m_34ba;
            u8 m_34bb;
            u8 m_34bc;
        };
    };
    GameSettings_Game_StateBlock m_savedGameState;
    MCP* m_mcp;
    u32 m_3b40[8][4];
    u32 m_arenaWinsTally[8];
    u8 m_arenaFinishCounter;
    u8 pad3be1[3];
    u32 m_3be4;
    u8 m_profileData[0x38];
    ControllerSettings m_padSettings[8];
    u8 pad3c60[0x3D00 - 0x3C60];
    u8 m_memcardInitials[3];
    s8 m_disablePacmachineCamera;
    u32 m_creditsLockedMode;
    MemcardCircuitDifficulty m_circuitDifficulties[7][4];
    MemcardTimeTrialLevel m_timeTrialLevels[16];
    MemcardLetterHuntLevel m_letterHuntLevels[16];
    MemcardClockbusterLevel m_clockbusterLevels[16];
    u32 m_battleLevelLockedMode[6];
    u32 m_characterLockedMode[17];
    u32 m_levelLockedMode[16];
    u32 m_difficultyLockedMode[4];
    u32 m_weaponLockedMode[13];
    u8 m_gameData[0x1280];
    Global_Profile_Data m_globalProfileData;
    char m_profileName[0x40];
    GameSaveName m_globalSaveName;
    GameSaveName m_genericSaveName;
    GameSaveName m_ghostSaveNames[15];
    u32 m_65bc[16];
    u32 m_65fc[8];
    GhostState m_ghostState;
    u16 m_axisTable[0x100];
    u16 m_axisTable3[0x100];
    GameProcesses* m_pGameProcesses;
};
PMR_OFFSET(GameSettings_Process_Game, m_localMachinePlayer, 0x2E44);
PMR_OFFSET(GameSettings_Process_Game, m_players, 0x2F74);
PMR_OFFSET(GameSettings_Process_Game, m_savedGameState, 0x34C0);
PMR_OFFSET(GameSettings_Process_Game, m_mcp, 0x3B3C);
PMR_OFFSET(GameSettings_Process_Game, m_padSettings, 0x3C20);
PMR_OFFSET(GameSettings_Process_Game, m_circuitDifficulties, 0x3D08);
PMR_OFFSET(GameSettings_Process_Game, m_gameData, 0x4E68);
PMR_OFFSET(GameSettings_Process_Game, m_globalProfileData, 0x60E8);
PMR_OFFSET(GameSettings_Process_Game, m_ghostSaveNames, 0x61C0);
PMR_OFFSET(GameSettings_Process_Game, m_65bc, 0x65BC);
PMR_OFFSET(GameSettings_Process_Game, m_ghostState, 0x661C);
PMR_OFFSET(GameSettings_Process_Game, m_ghostState.m_ghost, 0x8BCC);
PMR_OFFSET(GameSettings_Process_Game, m_ghostState.m_slot, 0xB174);
PMR_OFFSET(GameSettings_Process_Game, m_axisTable, 0xB178);
PMR_SIZE(GameSettings_Process_Game, 0xB57C);

#endif
