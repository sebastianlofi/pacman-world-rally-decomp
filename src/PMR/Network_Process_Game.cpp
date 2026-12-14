#include "pmr/types.h"
#include "agents/w8_network_process.h"

// FUNCTION: PMR 0x00414450 // PSP: Network_Process_Game::OnEngineStop()
void Network_Process_Game::OnEngineStop()
{
    m_types.OnEngineStop();
    m_messages.OnEngineStop();
}

// FUNCTION: PMR 0x00414470 // PSP: Network_Process_Game::OnConnectionStop()
void Network_Process_Game::OnConnectionStop()
{
    m_types.OnConnectionStop();
    m_messages.OnConnectionStop();
}

// FUNCTION: PMR 0x00414490 // PSP: Network_Process_Game::OnEngineStart()
void Network_Process_Game::OnEngineStart()
{
    static_cast<NetTypeLibBase&>(m_types).OnEngineStart(m_engine);
    static_cast<NetMessageLibBase&>(m_messages).OnEngineStart(m_engine);
}

// FUNCTION: PMR 0x004144C0 // PSP: Network_Process_Game::OnConnectionStart()
void Network_Process_Game::OnConnectionStart()
{
    m_types.OnConnectionStart(m_connection);
    m_messages.OnConnectionStart(m_connection);
}
