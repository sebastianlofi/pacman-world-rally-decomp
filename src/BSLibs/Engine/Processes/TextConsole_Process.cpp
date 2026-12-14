#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/Process_Base.h"
#include <stdio.h>
#include <string.h>
#line 7 "C:\\Projects_PMR\\BSLibs\\Engine\\Processes\\TextConsole_Process.cpp"

class ProcessManager;
class Player_Base { public: u8 pad[PMR_VIEW_SIZE(0x24, 0x48)]; char m_name[0x20]; };

// The console's owner (the network game): takes the keyboard focus and sends the typed line.
class TextConsole_Listener
{
public:
    virtual bool AcquireKeyboardFocus(Player_Base** player);
    virtual void ReleaseKeyboardFocus();
    virtual bool SendMessage(Player_Base* player, char* text);
};

namespace Gfx { struct Text
{
    u8 pad0[0x40];
    float m_x;
    float m_y;
    u32 m_48, m_4c;
    Text(bool screen);
    float Print(const char* s) const;
}; }

bool TextConsole_Pressed_Capture_(u32 pad);
bool TextConsole_Pressed_Backspace_(u32 pad);
bool TextConsole_Pressed_Send_(u32 pad);
bool TextConsole_Pressed_GetText_(u32 pad, u8* c);
extern u32 g_iDeltaTimeMS;

struct TextConsole_Line
{
    char m_text[0x80];
    Player_Base* m_player;
    int m_time;
    u16 m_length;
};

class TextConsole_Process : public Process_Base
{
public:
    TextConsole_Process();
    bool Create(TextConsole_Listener* listener, u16 lines);
    void Destroy();
    virtual ~TextConsole_Process() {}
    virtual void ProcessAdded(ProcessManager* mgr, Process_Base* p);
    virtual void Heartbeat(ProcessManager* mgr);
    virtual void Render(ProcessManager* mgr);
    virtual bool Shutdown(ProcessManager* mgr);
    virtual bool Startup(ProcessManager* mgr);
    virtual void ProcessRemoved(ProcessManager* mgr, Process_Base* p);
    virtual void Heartbeat_Internal(ProcessManager* mgr) {}
    virtual void Render_Internal(ProcessManager* mgr);
    void AddMessage(Player_Base* player, const char* text, int time);
    void RecvBroadcastMessage(Player_Base* player, const char* text);
    void RecvSystemMessage(const char* text);
    void RecvPrivateMessage(Player_Base* from, Player_Base* to, const char* text);

    TextConsole_Listener* m_listener;
    Player_Base* m_player;
    TextConsole_Line m_lines[4];
    TextConsole_Line m_input;
    u16 m_capacity;
    u16 m_count;
    u32 m_cursorTime;
    char m_capturing;
};

// FUNCTION: PMR 0x00460570 // PSP: TextConsole_Process::TextConsole_Process()
TextConsole_Process::TextConsole_Process() : Process_Base(0x1826E26F, "TextConsole") {}

// FUNCTION: PMR 0x00460590 // PSP: TextConsole_Process::Create(TextConsole_Listener*, unsigned short)
bool TextConsole_Process::Create(TextConsole_Listener* listener, u16 lines)
{
    if (lines < 4)
        m_capacity = lines;
    else
        m_capacity = 4;
    m_listener = listener;
    return true;
}

// FUNCTION: PMR 0x004605D0 // PSP: TextConsole_Process::Destroy()
void TextConsole_Process::Destroy()
{
}

// FUNCTION: PMR 0x004605E0 // PSP: TextConsole_Process::ProcessAdded(ProcessManager*, Process_Base*)
void TextConsole_Process::ProcessAdded(ProcessManager* mgr, Process_Base* p)
{
    if (p == this) {
        m_count = 0;
        m_input.m_length = 0;
        m_capturing = 0;
        m_player = 0;
        m_active = 1;
    }
}

// FUNCTION: PMR 0x00460610 // PSP: TextConsole_Process::ProcessRemoved(ProcessManager*, Process_Base*)
void TextConsole_Process::ProcessRemoved(ProcessManager* mgr, Process_Base* p)
{
    if (p == this)
        m_active = 0;
}

// FUNCTION: PMR 0x00460620 // PSP: TextConsole_Process::Render(ProcessManager*)
void TextConsole_Process::Render(ProcessManager* mgr)
{
    if (m_active)
        Render_Internal(mgr);
}

// FUNCTION: PMR 0x00460630 // PSP: TextConsole_Process::Render_Internal(ProcessManager*)
void TextConsole_Process::Render_Internal(ProcessManager* mgr)
{
    Gfx::Text text(false);
    char buf[256];
    text.m_x = 25.0f;
    if (m_count > 0) {
        float y = 380.0f;
        for (u16 i = 0; i < m_count; i++) {
            if (m_lines[i].m_player)
                sprintf(buf, "%s: %s", m_lines[i].m_player->m_name, m_lines[i].m_text);
            else
                sprintf(buf, "System Message: %s", m_lines[i].m_text);
            text.m_y = y;
            text.Print(buf);
            y -= 25.0f;
        }
    }
    if (m_capturing) {
        if (m_player)
            sprintf(buf, "%s: %s", m_player->m_name, m_input.m_text);
        else
            sprintf(buf, "System Message: %s", m_input.m_text);
        if (m_cursorTime > 500)
            sprintf(buf, "%s.", buf);
        text.m_y = 435.0f;
        text.Print(buf);
    }
}

// FUNCTION: PMR 0x004607A0 // PSP: TextConsole_Process::AddMessage(Player_Base*, const signed char*, unsigned int)
void TextConsole_Process::AddMessage(Player_Base* player, const char* text, int time)
{
    for (u16 i = m_capacity - 1; i > 0; i--)
        m_lines[i] = m_lines[i - 1];
    m_lines[0].m_length = strlen(text);
    if (m_lines[0].m_length >= 0x80) {
        m_lines[0].m_length--;
        memcpy(m_lines[0].m_text, text, m_lines[0].m_length);
        m_lines[0].m_text[m_lines[0].m_length] = 0;
    } else {
        strcpy(m_lines[0].m_text, text);
    }
    m_lines[0].m_player = player;
    m_lines[0].m_time = time;
    if (m_count < m_capacity)
        m_count++;
}

// FUNCTION: PMR 0x00460880 // PSP: TextConsole_Process::RecvBroadcastMessage(Player_Base*, const signed char*)
void TextConsole_Process::RecvBroadcastMessage(Player_Base* player, const char* text)
{
    AddMessage(player, text, 10000);
}

// FUNCTION: PMR 0x004608A0 // PSP: TextConsole_Process::RecvSystemMessage(const signed char*)
void TextConsole_Process::RecvSystemMessage(const char* text)
{
    AddMessage(0, text, 10000);
}

// FUNCTION: PMR 0x004608C0 // PSP: TextConsole_Process::RecvPrivateMessage(Player_Base*, Player_Base*, const signed char*)
void TextConsole_Process::RecvPrivateMessage(Player_Base* from, Player_Base* to, const char* text)
{
    AddMessage(from, text, 10000);
}

// FUNCTION: PMR 0x004608E0 // PSP: TextConsole_Process::Shutdown(ProcessManager*)
bool TextConsole_Process::Shutdown(ProcessManager* mgr)
{
    return true;
}

// FUNCTION: PMR 0x004608F0 // PSP: TextConsole_Process::Startup(ProcessManager*)
bool TextConsole_Process::Startup(ProcessManager* mgr)
{
    return true;
}

// FUNCTION: PMR 0x00460900 // PSP: TextConsole_Process::Heartbeat(ProcessManager*)
void TextConsole_Process::Heartbeat(ProcessManager* mgr)
{
    if (!m_active)
        return;
    if (!m_capturing) {
        if (TextConsole_Pressed_Capture_(0)) {
            if (!m_listener || m_listener->AcquireKeyboardFocus(&m_player)) {
                m_capturing = 1;
                m_cursorTime = 1000;
            }
        }
    } else {
        if (m_cursorTime > g_iDeltaTimeMS)
            m_cursorTime -= g_iDeltaTimeMS;
        else
            m_cursorTime = 1000;
        if (TextConsole_Pressed_Capture_(0)) {
            if (m_listener)
                m_listener->ReleaseKeyboardFocus();
            m_player = 0;
            m_capturing = 0;
        } else if (TextConsole_Pressed_Send_(0)) {
            if (m_input.m_length > 0) {
                if (!m_listener || m_listener->SendMessage(m_player, m_input.m_text))
                    AddMessage(m_player, m_input.m_text, 10000);
                m_input.m_text[0] = 0;
                m_input.m_length = 0;
            }
        } else if (TextConsole_Pressed_Backspace_(0)) {
            if (m_input.m_length > 0) {
                m_input.m_length--;
                m_input.m_text[m_input.m_length] = 0;
            }
            m_cursorTime = 1000;
        } else {
            u8 c;
            if (TextConsole_Pressed_GetText_(0, &c)) {
                if (m_input.m_length < 0x7F) {
                    m_input.m_text[m_input.m_length++] = c;
                    m_input.m_text[m_input.m_length] = 0;
                }
                m_cursorTime = 1000;
            }
        }
    }
    if (m_count > 0) {
        for (s16 i = m_count - 1; i >= 0; i--) {
            if (m_lines[i].m_time >= 0) {
                if ((u32)m_lines[i].m_time > g_iDeltaTimeMS) {
                    m_lines[i].m_time -= g_iDeltaTimeMS;
                } else {
                    m_lines[i].m_time = 0;
                    if (i == m_count - 1)
                        m_count--;
                }
            }
        }
    }
    Heartbeat_Internal(mgr);
}
