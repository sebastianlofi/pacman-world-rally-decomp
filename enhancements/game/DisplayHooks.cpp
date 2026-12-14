#include "game/DisplayHooks.h"
#include "display/DisplayMath.h"

namespace pmr { namespace enh {

void DisplayHooks::OnDrawableResized(int w, int h)
{
    if (w <= 0 || h <= 0)
        return;   // minimised
    m_change.width = w;
    m_change.height = h;
    m_change.engineAspect = EngineAspect(w, h);
    m_pending = true;
}

bool DisplayHooks::TakePending(DisplayChange* out)
{
    if (!m_pending)
        return false;
    m_pending = false;
    if (!m_force && m_change.width == m_lastW && m_change.height == m_lastH)
        return false;
    m_force = false;
    m_lastW = m_change.width;
    m_lastH = m_change.height;
    *out = m_change;
    return true;
}

void DisplayHooks::Reapply()
{
    if (m_lastW <= 0 || m_lastH <= 0)
        return;
    if (!m_pending) {
        m_change.width = m_lastW;
        m_change.height = m_lastH;
        m_change.engineAspect = EngineAspect(m_lastW, m_lastH);
    }
    m_pending = true;
    m_force = true;
}

bool DisplayHooks::ApplyWindowMode(platform::IPlatform& p, platform::WindowMode mode, int w, int h)
{
    if (mode != platform::WindowMode::Windowed)
        m_lastFullscreen = mode;
    return p.SetWindowMode(mode, w, h);
}

bool DisplayHooks::ToggleFullscreen(platform::IPlatform& p)
{
    if (p.GetWindowMode() == platform::WindowMode::Windowed)
        return p.SetWindowMode(m_lastFullscreen, 0, 0);
    m_lastFullscreen = p.GetWindowMode();
    return p.SetWindowMode(platform::WindowMode::Windowed, 0, 0);
}

DisplayHooks& GetDisplayHooks()
{
    static DisplayHooks h;
    return h;
}

} }
