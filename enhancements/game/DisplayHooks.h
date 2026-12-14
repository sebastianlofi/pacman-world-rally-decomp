// Live resize, resolution and window-mode changes.
//
// Engine path:
//   Gfx::Display::Resize (PSP name; PC C4B8940::Set, 0x004B8940) stores pending width / height /
//   aspect / depth with dirty bits; Gfx::Display::_Resize (Display4B8790::ApplyMode, 0x004B8A10)
//   applies them: 640x480 scales, reset, view 0 re-fitted, projection re-applied.
// Enhanced flow:
//   SDL3 pixel-size event -> OnDrawableResized() (coalesced) -> once per frame TakePending() ->
//   the hook calls Gfx::Display::Resize(w, h, EngineAspect(w, h), 32) and _Resize, then re-runs
//   the split layout (C45C380::SetLayout) so split views follow.
//
// Hooks: enhancements/hooks/02-window-and-resize.patch (display-resize in Game::Loop through
// EnhApplyDisplayResize, split-screen-views through EnhRelayoutViews); window events come from
// SDL3 (platform/sdl3/RuntimeSDL3.cpp PumpEvents), so WndProc_47CBC0 is not needed.
#pragma once

#include "platform/Platform.h"

namespace pmr { namespace enh {

struct DisplayChange
{
    int width = 0;            // drawable pixels
    int height = 0;
    float engineAspect = 0.75f;   // height / width, for Gfx::Display::Resize
};

class DisplayHooks
{
public:
    void OnDrawableResized(int w, int h);
    // Returns true once per batch of resize events (the last size wins).
    bool TakePending(DisplayChange* out);
    // Applies the current size again at the next TakePending (a setting changed what the engine
    // derives from it: projection, 2D scales).
    void Reapply();

    // Options menu / shortcut: applies through the platform; the resulting resize event comes
    // back through OnDrawableResized.
    bool ApplyWindowMode(platform::IPlatform& p, platform::WindowMode mode, int w, int h);
    // Alt+Enter / Cmd+Ctrl+F: windowed <-> the last fullscreen kind.
    bool ToggleFullscreen(platform::IPlatform& p);

private:
    bool m_pending = false;
    bool m_force = false;
    DisplayChange m_change;
    platform::WindowMode m_lastFullscreen = platform::WindowMode::BorderlessWindow;
    int m_lastW = 0, m_lastH = 0;
};

DisplayHooks& GetDisplayHooks();

} }
