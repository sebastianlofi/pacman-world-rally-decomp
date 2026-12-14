#include "pmr/types.h"
#include "pmr/NetworkProcessView.h"
#include "pmr/NetTrace.h"
#include "pmr/MessageFormatter.h"
#include "PMR/agents/d3v_things.h"

class Tiles_Process;
class Network_Process;

struct EngineProcesses_Head { void* pad0[0x64 / 4]; };
struct EngineProcesses_Tiles { Tiles_Process* m_pTiles; };
struct EngineProcesses_Pad68 { void* pad68[(0x74 - 0x68) / 4]; };
struct EngineProcesses_Network { Network_Process* m_pNetwork; };
struct EngineProcesses : public EngineProcesses_Head, public EngineProcesses_Tiles, public EngineProcesses_Pad68,
                         public EngineProcesses_Network {};

// A world tile (Tiles_Process::GetTileByID): items are tiles of type 15 holding their thing.
struct WGX_TileBase { u32 m_id; u16 m_type; u8 pad6[2]; Thing_Base* m_thing; };
class Tiles_Process { public: WGX_TileBase* GetTileByID(u32 type, u32 id); };

namespace sbi { namespace net {
class MessageSignal { public: virtual ~MessageSignal(); virtual void Connect(NetSignalConnection* c, MessageSlot* s); };
class Message
{
public:
    virtual ~Message();
    virtual MessageSignal* GetSignal();
    static MessageFormatter* GetFormatter();
};
} }
struct NetMessages { u8 pad0[PMR_NETPROC_ITEMMESSAGE]; sbi::net::Message* m_item; };
class Network_Process { public: u8 pad0[PMR_NETPROC_MESSAGEPAIRS]; NetMessages* m_pMessages; };

// FUNCTION: PMR 0x0048FC60 // PSP: ThingSource_Item::Init(EngineProcesses*)
void ThingSource_Item::Init(EngineProcesses* processes)
{
    ThingSource_Base::Init(processes, 0x129B0D7B);
}

// FUNCTION: PMR 0x0048FC80 // PSP: ThingSource_Item::Destroy()
void ThingSource_Item::Destroy()
{
    m_connection.Disconnect();
}

// FUNCTION: PMR 0x0048FCA0 // PSP: ThingSource_Item::NetDestroy()
void ThingSource_Item::NetDestroy()
{
    m_connection.Disconnect();
}

// FUNCTION: PMR 0x0048FCC0 // PSP: ThingSource_Item::NetInit()
void ThingSource_Item::NetInit()
{
    sbi::net::MessageSlot* slot = this;
    EngineProcesses_Network* processes = m_pEngineProcesses;
    processes->m_pNetwork->m_pMessages->m_item->GetSignal()->Connect(&m_connection, slot);
}

// FUNCTION: PMR 0x0048FD00 // PSP: ThingSource_Item::OnMessage(int, int, sbi::net::MessageReader*)
void ThingSource_Item::OnMessage(int type, int from, sbi::net::MessageReader* reader)
{
    NetItemEvent::Event e;
    sbi::net::MessageFormatter* f = sbi::net::Message::GetFormatter();
    f->Read(reader, e.m_type);
    f->Read(reader, e.m_id);
    if (e.m_type == 0)
        f->Read(reader, e.m_value);
    EngineProcesses_Tiles* processes = m_pEngineProcesses;
    Tiles_Process* tiles = processes->m_pTiles;
    WGX_TileBase* tile = tiles->GetTileByID(15, e.m_id);
    if (tile->m_thing)
        ((Thing_Item*)tile->m_thing)->OnEvent(e);
    else
        NetTrace("Could not find an item for a corresponding message");
}
