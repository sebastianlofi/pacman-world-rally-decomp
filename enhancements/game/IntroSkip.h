// Intros, logos and cutscenes play as in the original; any button skips them. During boot ONE press
// skips every boot screen up to the title screen ("Press Enter"), the copyright notice included;
// later, a press skips the timed screen or movie that is showing.
// There is deliberately no "skip automatically" setting.
//
// What plays on PC: the copyright notice and the boot logos as
// interface screens (Intrface.xpc, run by State_GameManager at start-up), the attract demo
// (Game::Loop, 0x00406DE0, already ends on input), and action-script sequences that switch to a
// full-screen mode (ActionManager_Process::ChangeMode, 0x00437B20). The PC has no intro movie file,
// and its movie player is the empty FMVideo base (InitMovie 0x0041C930 returns true, Heartbeat
// 0x0041C940 returns 3 = finished), so State_Movie (0x0041C7C0) runs through its list at once
// (16-movie-player plays a PSP intro movie where the PSP plays it).
//
// Boot order (headless content log, ms): copyright notice 60-5100 (its own script timer: a kind-7
// "Timer" variable and a 0x402 rule "Timer >= 5000" that sets "Interface_Complete?"), the autosave
// check and "Loading saved game..." 5100-5200 (a dialog with a focused part: never skipped), two
// logo screens 5200-10900 (the slot's 0x401 timer rule, which sets "Interface_Complete?"; the second
// one also waits for LoadProcessBootComplete, so skipping it never cuts the boot load short), then
// State_TitleScreen: "Loading" (the title data pack) and the title "Press Enter" at 11000.
//
// Hooks (enhancements/hooks/09-intro-skip.patch):
//   logo-skip    InterfaceManager_Process::MoveInterface (0x00457D10), for a screen that runs alone
//                (no other top-level interface; its own linked child interfaces do not count), with
//                no selectable part focused and no owner player:
//                - a timed screen (the slot's timer rule 0x401) asks Poll(LogoInterface); a skip ends
//                  its timer at once, which runs the screen's own timer event (the same path as when
//                  the time runs out);
//                - during boot only, a screen timed by a script timer variable (the copyright notice)
//                  asks hooks::SkipScriptTimer -> Poll(BootScreen); a skip sets the timer variable to
//                  the value at which the script's own timer rules fire (FindScriptTimerEnd);
//   movie-skip   State_Movie::Heartbeat (0x0041C7C0): any button joins the original's own skip
//                button (engine button 0x0E = Interface Accept, ignored for the first 10 frames);
//   title-start  State_TitleScreen::Initialize (0x0041E560): boot is over (OnTitleScreen).
//
// The boot latch: from start-up until the title screen starts, any press (edge-triggered: a key held
// since start-up counts only once it was released and pressed again) latches "skip boot", whether a
// boot item shows or not (the autosave check, a fade, the gap before the next screen); while it is
// latched every boot item ends at once (Poll returns true without waiting for another press; for a
// movie only after State_Movie's 10-frame guard, so its own skip path takes it: the PSP intro movie of
// 16-movie-player plays between the logos). It clears when State_TitleScreen starts, so the title
// screen, its attract timer and everything after it are not affected. Only what is shown is
// shortened: loading, the autosave load and the state transitions all run as before (the autosave
// dialog has a focused part and never qualifies).
#pragma once

namespace pmr { namespace enh {

enum class SkippableKind
{
    None,
    LogoInterface,     // 1 hook logo-skip: a timed interface screen, 0x401 rule (id = interface slot)
    ScriptSequence,    // 2 hook sequence-skip (not patched yet): jump the sequence to its end state
    Movie,             // 3 hook movie-skip: State_Movie (id = the state object)
    BootScreen,        // 4 hook logo-skip, boot only: a screen timed by a script timer variable (id = slot)
};

class IntroSkip
{
public:
    // Called by the hooks when something skippable starts / ends.
    void OnStart(SkippableKind kind, unsigned id);
    void OnEnd(unsigned id);

    // Called by a hook every frame while its item shows: starts tracking a new item and returns
    // true once when a press that began while it showed asks to skip it. While the boot latch is set
    // it returns true at once for every boot item. BootScreen items exist only during boot (false
    // and not tracked afterwards). An item that stops polling is forgotten at the next Update.
    bool Poll(SkippableKind kind, unsigned id);

    // Once per frame with "any button / key down" (IO::InputManager::AnyButtonDown, PSP name).
    // Edge-triggered: a button already held when the intro started does not skip it.
    // Returns the item to skip this frame (kind None if nothing). During boot any new press also sets
    // the boot latch.
    SkippableKind Update(bool anyButtonDown, unsigned* idOut);

    // Hook title-start: the title screen starts, so boot is over and the latch is cleared for good.
    void OnTitleScreen();

    bool InBoot() const { return m_boot; }
    bool BootSkipLatched() const { return m_bootSkip; }

private:
    SkippableKind m_kind = SkippableKind::None;
    unsigned m_id = 0;
    bool m_armed = false;     // becomes true once all buttons were up after the start
    bool m_polled = false;    // the current item was started by Poll
    bool m_seen = false;      // ... and polled since the last Update
    SkippableKind m_skipKind = SkippableKind::None;   // skip found by Update, not yet taken by Poll
    unsigned m_skipId = 0;
    bool m_boot = true;       // start-up until the title screen starts
    bool m_bootArmed = false; // all buttons were up once during boot
    bool m_bootSkip = false;  // the boot latch: a press during boot, end every boot item at once
    unsigned m_latchMovieId = 0, m_latchMovieFrames = 0;   // the latched movie skip waits out State_Movie's guard
    static const unsigned kMovieSkipGuard = 11;            // frames: State_Movie takes a skip once m_wait > 10
};

IntroSkip& GetIntroSkip();

// A screen timed by a script timer instead of the slot's 0x401 rule: a kind-7 variable that is not
// paused, tested by 0x402 rules "variable >= / > constant" (counting up) or "<= / < constant"
// (counting down). `script` is the slot's Script_Interface, `vars` its variable values. Gives the
// variable and the value at which all of those rules hold (the latest one: the timer ran out), and
// false when the script has no such timer or it has already run out.
bool FindScriptTimerEnd(const void* script, const int* vars, unsigned varCount, unsigned* var, int* end);

} }
