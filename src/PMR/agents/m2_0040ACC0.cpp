#include "pmr/types.h"
#include "pmr/NetStateManager.h"
#include "PMR/agents/w8_network_process.h"   // Network_Process_Game (OpStartPlatform)

// FUNCTION: PMR 0x004333B0
void NetStateManager::OnForceShutdown()
{
    OpStopPlatform();
}

// FUNCTION: PMR 0x00433320 // PSP: NetStateManager::IsSessionJoinable() const
bool NetStateManager::IsSessionJoinable() const
{
    return m_516 && (IsHost() || (m_514 && m_510 != m_544));
}

// FUNCTION: PMR 0x00433D10 // PSP: NetStateManager::OpStartPlatform()
void NetStateManager::OpStartPlatform()
{
    if (m_88 == 0)
    {
        m_network->StartPlatform();
        Network_Process_Game* n = m_network;
        if (n->m_platform)
        {
            m_88 = 1;
            m_adhoc.Invoke(n->m_platform);
        }
        else
        {
            n->StartEngine();
            Next();
        }
    }
}
