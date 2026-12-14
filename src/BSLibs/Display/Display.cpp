#include "PMR/agents/b9_gfx.h"
#include <string.h>

// FUNCTION: PMR 0x004B8710 // PSP: Gfx::Display::PrintMessage(const char*)
void Gfx::Display::PrintMessage(const char* msg)
{
    sbi_DebugPrint(msg);
    sbi_DebugPrint("\n");
}

// FUNCTION: PMR 0x004B8730 // PSP: Gfx::Display::Event_DrawScene()
void Gfx::Display::Event_DrawScene() {}

// FUNCTION: PMR 0x004B8740 // PSP: Gfx::Display::SwapBuffers(bool)
void Gfx::Display::SwapBuffers(bool wait) { _SwapBuffers(wait); }

// FUNCTION: PMR 0x004B8750 // PSP: Gfx::Display::ClearBuffer()
void Gfx::Display::ClearBuffer()
{
    SetCurrentViewport(VIEW_0);
    _ClearBuffer();
}

// FUNCTION: PMR 0x004B8770 // PSP: Gfx::Display::SetCurrentViewport(Gfx::ViewIndex)
void Gfx::Display::SetCurrentViewport(ViewIndex view)
{
    m_4 = view;
    GFX_Base::m_pView = m_views[view];
    GFX_Base::m_pView->Activate();
}

// FUNCTION: PMR 0x004B8790 sym=?SetViewportSize@Display@Gfx@@QAEXW4ViewIndex@2@IIIIW4ViewScale@2@@Z // PSP: Gfx::Display::SetViewportSize(Gfx::ViewIndex, unsigned int, unsigned int, unsigned int, unsigned int, Gfx::ViewScale)
__declspec(noinline) void Gfx::Display::SetViewportSize(ViewIndex view, u32 x0, u32 y0, u32 x1, u32 y1, ViewScale mode)
{
    Viewport* v = m_views[view];
    if (mode <= 0 || mode > 2) {
        v->SetSize(x0, y0, x1, y1, 1.0f, mode);
        return;
    }
    v->SetSize(x0, y0, x1, y1, ((float)(y1 - y0) / m_height) / ((float)(x1 - x0) / m_width), mode);
}

// FUNCTION: PMR 0x004B8830 // PSP: Gfx::Display::GetViewportSize(Gfx::ViewIndex, int&, int&, int&, int&)
void Gfx::Display::GetViewportSize(ViewIndex view, int& x0, int& y0, int& x1, int& y1)
{
    Viewport* v = m_views[view];
    x0 = v->m_x0;
    y0 = v->m_y0;
    x1 = v->m_x1;
    y1 = v->m_y1;
}

// FUNCTION: PMR 0x004B8870 // PSP: Gfx::Display::GetViewport(Gfx::ViewIndex)
Gfx::Viewport* Gfx::Display::GetViewport(ViewIndex view) { return m_views[view]; }

// FUNCTION: PMR 0x004B8880 // PSP: Gfx::Display::GetCurrentView_Frame(float&, float&)
void Gfx::Display::GetCurrentView_Frame(float& w, float& h)
{
    w = m_size[0];
    h = m_size[1];
}

static inline void SetScale(float* p, float x, float y) { p[0] = x; p[1] = y; }
inline void Gfx::Display::UpdateScale()
{
    SetScale(m_fromVirt, 640.0f / (float)m_width, 480.0f / (float)m_height);
    SetScale(m_toVirt, (float)m_width * (1.0f / 640.0f), (float)m_height * (1.0f / 480.0f));
}

// FUNCTION: PMR 0x004B88B0 // PSP: Gfx::Display::Create(unsigned int, unsigned int, float, unsigned int)
void Gfx::Display::Create(u32 w, u32 h, float ratio, u32 mode)
{
    m_width = w;
    m_ratio = ratio;
    m_height = h;
    m_mode = mode;
    UpdateScale();
    m_newWidth = w;
    m_newHeight = h;
    m_newRatio = ratio;
    m_newC = mode;
    m_size[0] = (s16)w;
    m_size[1] = (s16)h;
    m_halfSize[0] = m_size[0] / 2;
    m_halfSize[1] = m_size[1] / 2;
    m_74 = 0;
}

// FUNCTION: PMR 0x004B8940 // PSP: Gfx::Display::Resize(int, int, float, unsigned int)
void Gfx::Display::Resize(int w, int h, float ratio, u32 c)
{
    if (w && m_width != w) {
        m_newWidth = w;
        m_resize.Insert((ResizeFlag)0);
    }
    if (h && m_height != h) {
        m_newHeight = h;
        m_resize.Insert((ResizeFlag)1);
    }
    if (ratio != 0.0f && m_ratio != ratio) {
        m_newRatio = ratio;
        m_resize.Insert((ResizeFlag)2);
    }
    if (c && m_mode != c) {
        m_newC = c;
        m_resize.Insert((ResizeFlag)3);
    }
}

// FUNCTION: PMR 0x004B89B0 // PSP: Gfx::Display::Event_BeginScene()
void Gfx::Display::Event_BeginScene()
{
    for (u32 i = 0; i < 5; i++)
        m_views[i]->m_worldMatrix = 0;
    if (m_resize.m_bits) {
        m_width = m_newWidth;
        m_height = m_newHeight;
        m_ratio = m_newRatio;
        m_mode = m_newC;
        _Resize();
        m_resize.m_bits |= 0x10;
    }
}

static inline bool TestResize(const Set<Gfx::ResizeFlag>& s, int bit) { return (s.m_bits >> bit) & 1; }

// FUNCTION: PMR 0x004B8A10 // PSP: Gfx::Display::Event_EndScene()
void Gfx::Display::Event_EndScene()
{
    _SwapBuffers(m_clearBuffer);
    if (TestResize(m_resize, 4)) {
        UpdateScale();
        SetCurrentViewport(VIEW_0);
        SetViewportSize(VIEW_0, 0, 0, m_width, m_height, m_views[0]->m_zoomMode);
        m_views[0]->SetProjectionAngle(0);
        m_newWidth = m_width;
        m_newHeight = m_height;
        m_newRatio = m_ratio;
        m_newC = m_mode;
        m_resize.m_bits = 0;
    }
}

// FUNCTION: PMR 0x004B8AB0 // PSP: Gfx::Display::LoadBuffer(const void*, unsigned int, unsigned int, Gfx::PixelType, float, Gfx::DisplayScale)
void Gfx::Display::LoadBuffer(const void* data, u32 w, u32 h, PixelType type, float ratio, DisplayScale mode)
{
    int y = 0;
    int x = 0;
    if (mode != DISPLAYSCALE_NONE && ratio != m_ratio) {
        if (ratio < m_ratio) {
            if (mode == DISPLAYSCALE_FIT_WIDTH)
                y = (int)((1.0f - ratio / m_ratio) * (m_height >> 1));
            else
                x = -(int)((m_ratio / ratio - 1.0f) * (m_width >> 1));
        } else {
            if (mode == DISPLAYSCALE_FIT_WIDTH)
                x = (int)((1.0f - m_ratio / ratio) * (m_width >> 1));
            else
                y = -(int)((ratio / m_ratio - 1.0f) * (m_height >> 1));
        }
    }
    Vector2i size, src, dst;
    size.Set(w, h);
    src.Set(x, y);
    dst.Set(m_width - x, m_height - y);
    _LoadBuffer(data, type, size, src, dst);
}

// FUNCTION: PMR 0x004B8C50 // PSP: Gfx::Display::SetViewportState(Gfx::ViewIndex, bool)
void Gfx::Display::SetViewportState(ViewIndex view, bool on)
{
    if (on)
        m_viewportStates.Insert(view);
    else
        m_viewportStates.Erase(view);
    m_viewCount = m_viewportStates.Count();
}

// FUNCTION: PMR 0x004B8C90 // PSP: Gfx::Display::IsFogEnabled()
bool Gfx::Display::IsFogEnabled()
{
    for (u32 i = 0; i < 5; i++)
        if ((m_viewportStates.m_bits & (1 << i)) && m_views[i]->m_fogEnabled)
            return true;
    return false;
}

// FUNCTION: PMR 0x004B8CD0 // PSP: Gfx::Display::Display()
Gfx::Display::Display() : Gfx_Event(1)
{
    m_7c = 0;
    m_saveBuffer = 0;
    memset(m_size, 0, 16);
    SetViewportState(VIEW_0, true);
    SetViewportState((ViewIndex)1, false);
    SetViewportState((ViewIndex)2, false);
    SetViewportState((ViewIndex)3, false);
    SetViewportState((ViewIndex)4, false);
    m_20 = -1;
    m_clearBuffer = 1;
}

// FUNCTION: PMR 0x004B8DB0 // PSP: Gfx::Display::_LoadBuffer(const void*, Gfx::PixelType, Vector2i, Vector2i, Vector2i)
void Gfx::Display::_LoadBuffer(const void*, PixelType, Vector2i, Vector2i, Vector2i) {}

// FUNCTION: PMR 0x004B8DC0 // PSP: Gfx::Display::GetTargetFrameRate()
u32 Gfx::Display::GetTargetFrameRate() { return 60; }
