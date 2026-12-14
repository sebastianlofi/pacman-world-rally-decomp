#include "pmr/types.h"

namespace DTK { class Menu; class Button; }
namespace sbi { namespace net { class Engine; class Type; } }
namespace NetState { enum StateID { STATE_NONE }; }
namespace NetGameEvent { class SessionData; }
class NetGroup;

class NetStateManagerWindow
{
public:
    NetStateManagerWindow(DTK::Menu* menu);
    ~NetStateManagerWindow();
    void ReportState(NetState::StateID state);
    void ReportGroup(const NetGroup& group);
    void ReportSession(const NetGameEvent::SessionData& session);
    void OnClick(DTK::Button& button);
    DTK::Menu* m_menu;
};

// FUNCTION: PMR 0x00436180 // STANDIN: emitted through a dead if (0) reference in NetStateManagerWindow::ReportState
static float Clamp_f32(float v, float lo, float hi)
{
    if (v >= hi)
        return hi;
    if (v <= lo)
        return lo;
    return v;
}

// FUNCTION: PMR 0x00435EC0 // PSP: NetStateManagerWindow::NetStateManagerWindow(DTK::Menu*)
NetStateManagerWindow::NetStateManagerWindow(DTK::Menu* menu)
{
    m_menu = 0;
}

// FUNCTION: PMR 0x00435EE0 // PSP: NetStateManagerWindow::ReportState(NetState::StateID)
void NetStateManagerWindow::ReportState(NetState::StateID state)
{
    if (0)
        Clamp_f32(0.0f, 0.0f, 0.0f);
}

// FUNCTION: PMR 0x00435EF0 // PSP: NetStateManagerWindow::ReportGroup(const NetGroup&)
void NetStateManagerWindow::ReportGroup(const NetGroup& group)
{
}

// FUNCTION: PMR 0x00435F00 // PSP: NetStateManagerWindow::ReportSession(const NetGameEvent::SessionData&)
void NetStateManagerWindow::ReportSession(const NetGameEvent::SessionData& session)
{
}

// FUNCTION: PMR 0x00435F10 // PSP: NetStateManagerWindow::OnClick(DTK::Button&)
void NetStateManagerWindow::OnClick(DTK::Button& button)
{
}

#if defined(_MSC_VER)
typedef sbi::net::Type* NetTypeHandle;
struct NetTypeTable { u8 pad0[8]; NetTypeHandle m_player; u8 padc[0x18 - 0xC]; NetTypeHandle m_kart; };
#else
typedef int NetTypeHandle;
struct NetTypeTableSlot { u32 m_0; u32 m_4; NetTypeHandle m_handle; __w64 unsigned int m_c; };
struct NetTypeTable { NetTypeTableSlot m_pairs[2]; };
#endif
class NetTypes
{
public:
    virtual ~NetTypes();
    virtual void OnEngineStart(sbi::net::Engine* engine);
    u8 pad4[0xC - 4];
    NetTypeTable* m_types;
};
class NetTypes_Game : public NetTypes
{
public:
    virtual void OnEngineStart(sbi::net::Engine* engine);
};
struct NetPlayerType { static NetTypeHandle Register(NetTypes_Game* types, sbi::net::Engine* engine); };
struct NetKartType { static NetTypeHandle Register(NetTypes_Game* types, sbi::net::Engine* engine); };

// FUNCTION: PMR 0x00435F20 // PSP: NetTypes_Game::OnEngineStart(sbi::net::Engine*)
void NetTypes_Game::OnEngineStart(sbi::net::Engine* engine)
{
#if defined(_MSC_VER)
    m_types->m_player = NetPlayerType::Register(this, engine);
    m_types->m_kart = NetKartType::Register(this, engine);
#else
    m_types->m_pairs[0].m_handle = NetPlayerType::Register(this, engine);
    m_types->m_pairs[1].m_handle = NetKartType::Register(this, engine);
#endif
}
