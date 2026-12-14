// Developer-only scripted input (PMR_ENH_DEVELOPER builds): PMR_ENH_INPUT_SCRIPT=<file> plays timed
// keyboard / gamepad input and frame captures, so the running game can be driven without a person at the
// keyboard. This file is the pure part: the
// script format, its parser and the scheduler that decides which commands are due on a frame. The SDL3
// part (input/sdl3/ScriptedInputSDL3.h) turns them into SDL events and SDL virtual gamepads, so the game,
// the bindings, rebinding capture and the glyph logic see them as real devices.
//
// Script format: one command per line, '#' starts a comment, blank lines are ignored. A line may start
// with a time; the line then waits until that time has passed:
//   12.5 <command>        absolute: seconds since the script started (the first frame)
//   +0.1 <command>        relative: seconds after the previous line ran
//   <command>             runs right after the previous line (same frame)
// Commands:
//   key <name> down|up|tap         keyboard key; <name> is the game's key name (RETURN, ESCAPE, UPARROW,
//                                  LALT; Settings.ini spelling) or an SDL key name ("Return", "Left_Alt":
//                                  '_' for spaces); tap = down now, up 3 frames later
//   pad<N> connect [kind]          plug in virtual gamepad N (0-3); kind xbox (default) | ps4 | ps5 |
//                                  switch | gamecube | generic | steam | steamwireless | steam2026 | steamdeck |
//                                  steamvirtual (vendor / product ids of that pad)
//   pad<N> disconnect
//   pad<N> button <b> down|up|tap  <b>: SDL gamepad button names (a b x y back guide start leftstick
//                                  rightstick leftshoulder rightshoulder dpup dpdown dpleft dpright ...)
//                                  or south / east / west / north; a pad not connected yet is connected
//                                  as xbox first
//   pad<N> axis <a> <value>        <a>: leftx lefty rightx righty (-1..1) lefttrigger righttrigger (0..1)
//   wait <seconds>                 the next line waits that long
//   wait_frame <N>                 the next line waits N frames
//   snapshot <name>                capture the next presented frame as <name>.bmp (PMR_ENH_SNAPSHOT folder,
//                                  else the script's folder)
//   resize <w> <h>                 set the window size (the real resize path)
//   codevar <code> [index] <value> set a game code variable as a menu selector would (hex 0x.. or decimal;
//                                  the enhancement range 0xE000-0xE0FF goes through the code-variables
//                                  hook, so live apply and "Keep these settings?" run as from the menu)
//   autodrive on [pad] [player] | off
//                                  developer autopilot (game/AutoDrive.h): steers with virtual pad N's stick
//                                  (default 0) along the best-placed CPU kart's line, accelerates / backs out of
//                                  walls with the keyboard's W / S; for player 2-4 (the 2nd-4th local kart) with
//                                  that pad's South / West (their controller defaults); off = every player
//   autodrive trail save|load <file>
//                                  save player 1's guide trail ("x z" per line) / follow a saved trail in races
//                                  without CPU karts (Versus)
//   autodrive sign <1|-1>          the steering direction (engine handedness)
//   log <text>                     write a line to script.log next to the captures
//   quit                           end the game (as closing the window)
// Every command that runs is logged to script.log with its frame number and time.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace pmr { namespace enh {

enum class ScriptOp
{
    Key,            // name, action
    PadConnect,     // pad, name = kind
    PadDisconnect,  // pad
    PadButton,      // pad, name, action
    PadAxis,        // pad, name, value
    Snapshot,       // name
    Resize,         // a, b
    CodeVar,        // a = code, b = index, value
    AutoDrive,      // a = 1 on / 0 off / 2 sign / 3 trail save / 4 trail load, pad, b = player (0-3), value = sign,
                    // name = trail file
    Log,            // name = text
    Quit,
};

enum class ScriptAction { Down, Up, Tap };

// Frames between the down and the up of a "tap".
const int kScriptTapFrames = 3;

struct ScriptCommand
{
    // When: waitMs after the previous line (relative / plain lines), or at absMs since the start.
    bool absolute = false;
    uint64_t absMs = 0;
    uint64_t waitMs = 0;       // relative wait (line time "+s" and pending "wait")
    int waitFrames = 0;        // pending "wait_frame"
    ScriptOp op = ScriptOp::Log;
    ScriptAction action = ScriptAction::Down;
    int pad = 0;
    std::string name;
    float value = 0.0f;
    int a = 0, b = 0;
    int line = 0;              // source line (log / errors)
    std::string text;          // the source line without the time
};

struct ScriptParseResult
{
    std::vector<ScriptCommand> commands;
    std::vector<std::string> errors;   // "line N: message"
    bool Ok() const { return errors.empty(); }
};

ScriptParseResult ParseInputScript(const std::string& text);

// The game's key name (DIK name or alias, Settings.ini spelling) -> USB HID usage (= SDL scancode), 0 if
// it is not one (the SDL layer then tries SDL's own key names).
int ScriptKeyFromGameName(const char* name);

// Plays a parsed script against the frame clock. Each frame: Due(nowMs) returns the commands to run now,
// in order (taps produce their "up" kScriptTapFrames frames later as a Key / PadButton with action Up).
class InputScriptPlayer
{
public:
    void Load(std::vector<ScriptCommand> commands);
    std::vector<ScriptCommand> Due(uint64_t nowMs);
    bool Finished() const { return m_next >= m_cmds.size() && m_releases.empty(); }
    uint64_t Frame() const { return m_frame; }

private:
    struct Release { uint64_t frame; ScriptCommand cmd; };
    std::vector<ScriptCommand> m_cmds;
    std::vector<Release> m_releases;
    size_t m_next = 0;
    uint64_t m_frame = 0;          // frames played (calls to Due)
    bool m_started = false;
    uint64_t m_startMs = 0;
    uint64_t m_prevMs = 0;         // when the previous line ran
    uint64_t m_prevFrame = 0;
};

} }
