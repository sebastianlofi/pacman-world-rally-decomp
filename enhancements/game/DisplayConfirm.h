// "Keep these settings?" after a display change: window mode, resolution, display and
// GUI / HUD scale changed from the Options menu apply at once; a prompt then asks to keep them and
// puts the previous values back after 15 seconds without an answer, or when the player says no.
//
// Flow (platform/sdl3/RuntimeSDL3.cpp):
//   options::HandleSet  -> BeforeChange(snapshot of the current values) for the display codes; only
//                          the first change of a series is remembered, so stepping through a list
//                          reverts to where the player started;
//   ApplyPending        -> the change is applied, then Applied(now): the countdown (re)starts. A
//                          change that ends where it started needs no prompt;
//   every frame         -> Update(now, confirm, back): Keep (confirm pressed), Revert (back pressed
//                          or the time is up). While Active, the game gets no input (the keys answer
//                          the prompt) and the prompt is drawn over the frame: the frame dimmed and a
//                          popup in the style of the game's own dialogs, our bubble font on a blue box
//                          (gfx/OverlayText.h), with PromptLines() counting down live.
// Answers: keep = Enter / keypad Enter / Space or a pad's confirm face button / Start; revert = Escape /
// Backspace or a pad's back face button / Back (fixed keys, not the player's bindings: the prompt must work
// whatever was rebound). The hint line names the keyboard keys.
// Changes that are not display changes (V-Sync, frame cap, HUD border ...) apply without a prompt.
// Pure logic, no SDL.
#pragma once

#include "platform/Platform.h"

#include <cstdint>
#include <string>
#include <vector>

namespace pmr { namespace enh {

struct EnhancedSettings;

struct DisplaySnapshot
{
    platform::WindowMode windowMode = platform::WindowMode::Windowed;
    int width = 0, height = 0, display = 0;
    int hudScale = 0;

    static DisplaySnapshot From(const EnhancedSettings& s);
    void ApplyTo(EnhancedSettings* s) const;
    bool operator==(const DisplaySnapshot& o) const
    {
        return windowMode == o.windowMode && width == o.width && height == o.height && display == o.display && hudScale == o.hudScale;
    }
    bool operator!=(const DisplaySnapshot& o) const { return !(*this == o); }
};

enum class ConfirmResult { None, Keep, Revert };

class DisplayConfirm
{
public:
    static const uint32_t kTimeoutMs = 15000;

    // Before a display setting changes: remembers `current` unless a series is already open.
    void BeforeChange(const DisplaySnapshot& current);
    // The change is on screen (`now` = what the settings hold now): starts or restarts the
    // countdown; nothing to confirm when it equals the remembered values.
    void Applied(const DisplaySnapshot& now, uint64_t nowMs);
    bool Active() const { return m_active; }
    // The game gets no input while the prompt shows and after the answer until every key and button is up
    // again, so the key that answered (Escape, Enter) does not also act in the menu.
    bool BlocksInput() const { return m_active || m_hold; }
    void ReleaseInput(bool anyKeyOrButtonDown)
    {
        if (!anyKeyOrButtonDown)
            m_hold = false;
    }
    bool Remembering() const { return m_remember; }
    int SecondsLeft(uint64_t nowMs) const;
    // Once per frame while Active. Keep / Revert end the prompt; on Revert put Previous() back.
    ConfirmResult Update(uint64_t nowMs, bool confirmPressed, bool backPressed);
    const DisplaySnapshot& Previous() const { return m_previous; }
    void Reset() { m_active = m_remember = m_hold = false; }

    // The prompt's lines (our own text): the title "KEEP THESE SETTINGS?", the countdown "REVERTING IN 15
    // SECONDS" ("1 SECOND"), the hint "ENTER: KEEP   ESC: REVERT" (gfx/OverlayText.h draws line 0 as the
    // title and the last line as the hint).
    std::vector<std::string> PromptLines(uint64_t nowMs) const;

private:
    bool m_remember = false;   // a series of changes is open (m_previous valid)
    bool m_active = false;     // the prompt shows
    bool m_hold = false;       // answered: input stays blocked until everything is released
    uint64_t m_deadlineMs = 0;
    DisplaySnapshot m_previous;
};

DisplayConfirm& GetDisplayConfirm();

} }
