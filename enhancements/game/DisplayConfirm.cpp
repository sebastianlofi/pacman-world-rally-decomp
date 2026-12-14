#include "game/DisplayConfirm.h"

#include "game/OptionsPages.h"
#include "game/Settings.h"

#include <algorithm>

namespace pmr { namespace enh {

DisplaySnapshot DisplaySnapshot::From(const EnhancedSettings& s)
{
    DisplaySnapshot d;
    d.windowMode = s.windowMode;
    d.width = s.width;
    d.height = s.height;
    d.display = s.display;
    d.hudScale = s.hudScale;
    return d;
}

void DisplaySnapshot::ApplyTo(EnhancedSettings* s) const
{
    s->windowMode = windowMode;
    s->width = width;
    s->height = height;
    s->display = display;
    s->hudScale = hudScale;
}

void DisplayConfirm::BeforeChange(const DisplaySnapshot& current)
{
    if (m_remember)
        return;
    m_previous = current;
    m_remember = true;
    options_pages::MenuLog("confirm: series opened, revert target mode %d %dx%d hudScale %d", (int)current.windowMode, current.width,
                           current.height, current.hudScale);
}

void DisplayConfirm::Applied(const DisplaySnapshot& now, uint64_t nowMs)
{
    if (!m_remember)
        return;
    if (now == m_previous) {   // back where the series started
        m_remember = m_active = false;
        return;
    }
    m_active = true;
    m_deadlineMs = nowMs + kTimeoutMs;
    options_pages::MenuLog("confirm: prompt shown (\"%s\"), applied mode %d %dx%d hudScale %d, reverts at +%u ms",
                           PromptLines(nowMs)[0].c_str(), (int)now.windowMode, now.width, now.height, now.hudScale, kTimeoutMs);
}

int DisplayConfirm::SecondsLeft(uint64_t nowMs) const
{
    if (!m_active || nowMs >= m_deadlineMs)
        return 0;
    return (int)((m_deadlineMs - nowMs + 999) / 1000);
}

ConfirmResult DisplayConfirm::Update(uint64_t nowMs, bool confirmPressed, bool backPressed)
{
    if (!m_active)
        return ConfirmResult::None;
    if (confirmPressed && !backPressed) {
        options_pages::MenuLog("confirm: KEEP (confirm pressed, %d s left)", SecondsLeft(nowMs));
        m_active = m_remember = false;
        m_hold = true;
        return ConfirmResult::Keep;
    }
    if (backPressed || nowMs >= m_deadlineMs) {
        m_active = m_remember = false;
        m_hold = true;
        options_pages::MenuLog("confirm: REVERT (%s) to mode %d %dx%d hudScale %d", backPressed ? "back pressed" : "timed out",
                               (int)m_previous.windowMode, m_previous.width, m_previous.height, m_previous.hudScale);
        return ConfirmResult::Revert;
    }
    return ConfirmResult::None;
}

std::vector<std::string> DisplayConfirm::PromptLines(uint64_t nowMs) const
{
    // At least 1: the frame drawn at the deadline is presented before the next frame's Update reverts.
    int s = std::max(1, SecondsLeft(nowMs));
    return { "KEEP THESE SETTINGS?", "REVERTING IN " + std::to_string(s) + (s == 1 ? " SECOND" : " SECONDS"),
             "ENTER: KEEP   ESC: REVERT" };
}

DisplayConfirm& GetDisplayConfirm()
{
    static DisplayConfirm c;
    return c;
}

} }
