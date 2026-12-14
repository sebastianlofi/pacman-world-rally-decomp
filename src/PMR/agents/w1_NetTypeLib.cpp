#include "pmr/types.h"
#include "pmr/NetTypeLib.h"

struct NetCritterData { static int Register(NetTypes* types, sbi::net::Engine* engine); };

// FUNCTION: PMR 0x0044CAF0 // PSP: NetTypes::OnEngineStart(sbi::net::Engine*)
void NetTypes::OnEngineStart(sbi::net::Engine* engine)
{
    m_pairs[0].m_handle = NetCritterData::Register(this, engine);
}

// FUNCTION: PMR 0x0044CBF0 // PSP: NetMessages::OnEngineStart(sbi::net::Engine*)
void NetMessages::OnEngineStart(sbi::net::Engine* engine)
{
    m_pairs[0].m_handle = engine->CreateMessageType();
    m_pairs[1].m_handle = engine->CreateMessageType();
    m_pairs[2].m_handle = engine->CreateMessageType();
    m_pairs[3].m_handle = engine->CreateMessageType();
}
