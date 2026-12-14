#ifndef PMR_AI_BASE_H
#define PMR_AI_BASE_H

#include "pmr/types.h"

class Player_AI;
struct Script_PMR_Racing_AI;

class AI_Base
{
public:
    AI_Base() {}
    virtual ~AI_Base() {}
    virtual char Init(Player_AI* player) = 0;
    virtual void Release() = 0;
    virtual void Heartbeat() {}
    virtual void InputHeartbeat() {}
    virtual void Post_MoveInternal() {}
    Script_PMR_Racing_AI* m_4;
    u8 m_8;
    u8 m_9;
    u8 padA[0x10 - 0xA];
    Player_AI* m_player;
};

#endif
