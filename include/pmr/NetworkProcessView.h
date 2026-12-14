#ifndef PMR_NETWORKPROCESSVIEW_H
#define PMR_NETWORKPROCESSVIEW_H

#include "pmr/ViewSize.h"

// Network_Process members
#define PMR_NETPROC_OWN             PMR_VIEW_SIZE(0x24, 0x30)       // the first own member (after the three bases)
#define PMR_NETPROC_PLATFORM        PMR_VIEW_SIZE(0x30, 0x40)
#define PMR_NETPROC_ENGINE          PMR_VIEW_SIZE(0x38, 0x50)       // the engine (m_2c's m_engine)
#define PMR_NETPROC_CONNECTION      PMR_VIEW_SIZE(0x3C, 0x58)       // sbi::net::Connection* (StoreConnection)
#define PMR_NETPROC_SESSION         PMR_VIEW_SIZE(0x40, 0x60)
#define PMR_NETPROC_MATCHMAKER      PMR_VIEW_SIZE(0x44, 0x68)
#define PMR_NETPROC_SIGNAL          PMR_VIEW_SIZE(0xE34, 0xF20)     // the NetworkProcessSlot signal (m_e34)
#define PMR_NETPROC_ADDED           PMR_VIEW_SIZE(0xE48, 0xF48)
#define PMR_NETPROC_SHUTDOWN        PMR_VIEW_SIZE(0xE4C, 0xF4C)
#define PMR_NETPROC_TYPES           PMR_VIEW_SIZE(0xE50, 0xF50)
#define PMR_NETPROC_MESSAGEPAIRS    PMR_VIEW_SIZE(0xE80, 0xF98)
#define PMR_NETPROC_ITEMMESSAGE     (3 * PMR_SIZEOF_NetTypePair + PMR_NETTYPEPAIR_C)
#define PMR_NETPROC_DISCONNECT      PMR_VIEW_SIZE(0x1984, 0x2258)   // m_1984 (a peer asked to disconnect)
#define PMR_NETPROC_NAME            PMR_VIEW_SIZE(0x1985, 0x2259)
#define PMR_SIZEOF_Network_Process  PMR_VIEW_SIZE(0x1AC4, 0x2398)

#define PMR_MATCHMAKER_ACTIVE       PMR_VIEW_SIZE(0x10, 0x18)       // m_10 (the lobby is valid while it is set)
#define PMR_MATCHMAKER_SESSIONS     PMR_VIEW_SIZE(0x20, 0x38)       // GameSession m_sessions[20]
#define PMR_SIZEOF_GameSession      PMR_VIEW_SIZE(0xB0, 0xB8)
#define PMR_MATCHMAKER_COUNT        PMR_VIEW_SIZE(0xDE0, 0xE98)     // m_count
#define PMR_SIZEOF_MatchMaker       PMR_VIEW_SIZE(0xDE4, 0xEA0)

#define PMR_NETPROC_GAME_TYPEPAIRS      PMR_VIEW_SIZE(0x1AD0, 0x23A8)
#define PMR_NETPROC_GAME_MESSAGEPAIRS   PMR_VIEW_SIZE(0x1B04, 0x23F8)
#define PMR_SIZEOF_NetTypePair          PMR_VIEW_SIZE(0x10, 0x18)
#define PMR_NETTYPEPAIR_C               PMR_VIEW_SIZE(0xC, 0x10)

#endif
