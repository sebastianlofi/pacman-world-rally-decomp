#ifndef PMR_PLAYERS_PROCESS_H
#define PMR_PLAYERS_PROCESS_H

#include "pmr/types.h"
#include "pmr/Process_Base.h"
#include "pmr/Singleton.h"

class ProcessManager;
class Player_Base;

// A list of players (newest at m_head, linked through Player_Base::m_next).
class PlayerList
{
public:
    PlayerList() { m_head = 0; m_valid = 0; }
    void Init();
    void Append(Player_Base* node);
    void Remove(Player_Base* node);
    Player_Base* Pop();
    int GetTotal();
    __w64 unsigned int m_valid;
    Player_Base* m_head;
};

struct PlayerTypeData
{
    PlayerTypeData() { m_numPlayers = 0; m_playerSize = 0; m_typeID = 0; m_players = 0; }
    PlayerList m_list;
    u32 m_typeID;
    u8* m_players;
    u16 m_playerSize;
    u16 m_numPlayers;
};

class Players_Process : public Process_Base, public Singleton<Players_Process>, public Process_Serializer
{
public:
    Players_Process();
    void Destroy();
    virtual ~Players_Process();
    virtual void ProcessAdded(ProcessManager* mgr, Process_Base* p);
    virtual void Heartbeat(ProcessManager* mgr);
    virtual void Render(ProcessManager* mgr);
    virtual bool Shutdown(ProcessManager* mgr);
    virtual bool Startup(ProcessManager* mgr);
    virtual void ProcessRemoved(ProcessManager* mgr, Process_Base* p);
    virtual Process_Serializer* GetSerializeInterface() { return this; }
    virtual int GetRestorePriority() { return 2; }
    virtual bool SaveProcess();
    virtual bool RestoreProcess();
    Player_Base* GetPlayerByIndex(u32 type, u32 index);
    Player_Base* GetPlayerByNum(u32 num);
    int GetPlayerCount();
    bool RemovePlayer(Player_Base* player);
    __declspec(noinline) PlayerTypeData* GetPlayerTypeData(u32 typeID);
    int GetHumanCount();
    void InitPlayerType(u32 typeID);
    bool RegisterPlayerType(const PlayerTypeData* type);
    Player_Base* CreatePlayer(u32 typeID, __w64 unsigned int data);
    bool Create(__w64 unsigned int engine, u32 count);
    __forceinline u16 FindType(u32 id)
    {
        u16 i;
        for (i = 0; i < m_numTypes; i++)
            if (m_types[i].m_typeID == id)
                break;
        return i;
    }

    Process_Base* m_thingManager;
    Process_Base* m_interface;
    PlayerList m_players;
    PlayerTypeData* m_types;
    u16 m_maxTypes;
    u16 m_numTypes;
    __w64 unsigned int m_engine;
};

#endif
