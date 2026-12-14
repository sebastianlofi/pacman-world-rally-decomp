#ifndef PMR_NETTYPES_GAME_H
#define PMR_NETTYPES_GAME_H
#include "pmr/types.h"
#include "pmr/NetTypeLib.h"

class NetTypes_Game : public NetTypeLibBase
{
public:
    NetTypes_Game() : NetTypeLibBase(m_types, 2) {}
    virtual void OnEngineStart(sbi::net::Engine* engine);
    NetTypePair m_types[2];
};

class NetMessages_Game : public NetMessageLibBase
{
public:
    NetMessages_Game() : NetMessageLibBase(m_messages, 4) {}
    virtual void OnEngineStart(sbi::net::Engine* engine)
    {
        m_pairs[0].m_handle = engine->CreateMessageType();
        m_pairs[1].m_handle = engine->CreateMessageType();
        m_pairs[2].m_handle = engine->CreateMessageType();
        m_pairs[3].m_handle = engine->CreateMessageType();
    }
    NetMessagePair m_messages[4];
};

#endif
