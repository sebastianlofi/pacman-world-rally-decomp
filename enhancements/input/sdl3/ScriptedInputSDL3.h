// Developer-only scripted input, SDL3 part (PMR_ENH_DEVELOPER builds; format in input/ScriptedInput.h).
//
// Injection happens where real input enters SDL, so every layer above treats it as a device:
//   keyboard  SDL_EVENT_KEY_DOWN / _UP pushed into SDL's queue with keyboard id kScriptKeyboardId;
//             PlatformSDL3::PollEvent keeps their key state and KeyboardState() reports real | scripted
//             keys (SDL's own state array cannot be written by an application);
//   gamepads  SDL virtual joysticks (SDL_AttachVirtualJoystick, gamepad type, the vendor / product ids of
//             the chosen pad kind): SDL announces them with SDL_EVENT_GAMEPAD_ADDED, GamepadsSDL3 opens
//             them like a USB pad, reads them with SDL_GetGamepadButton / Axis, detects the family from
//             the ids (glyphs) and routes them to players.
#pragma once

#include "input/ScriptedInput.h"

#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

struct SDL_Joystick;

namespace pmr { namespace enh {

const uint32_t kScriptKeyboardId = 0x7FFF5C01u;   // SDL_KeyboardID of scripted key events

class ScriptedInputSDL3
{
public:
    // Reads the script; false (and a message on stderr / script.log) if it cannot be read or parsed.
    // logDir: where script.log goes (the capture folder).
    bool Load(const std::string& path, const std::string& logDir);
    bool LoadText(const std::string& text, const std::string& logDir);
    bool Active() const { return m_active; }
    void Shutdown();

    // Once per frame, before the SDL event queue is read: runs the commands that are due.
    void Tick(uint64_t nowMs, uint32_t windowId);

    // Requests from the script, taken by the runtime.
    bool TakeQuit();
    bool TakeSnapshot(std::string* name);
    bool TakeResize(int* w, int* h);
    // codevar lines due this frame, in order: code, index, value.
    bool TakeCodeVar(unsigned* code, unsigned* index, unsigned* value);

    // Folder the script came from (fallback capture folder).
    const std::string& ScriptDir() const { return m_scriptDir; }

    // Key / pad name resolution (also used by the tests).
    static int ScancodeFromName(const std::string& name);       // 0 = unknown
    static int GamepadButtonFromName(const std::string& name);  // -1 = unknown
    static int GamepadAxisFromName(const std::string& name);    // -1 = unknown

private:
    void Run(const ScriptCommand& c, uint32_t windowId);
    void Key(int scancode, bool down, uint32_t windowId);
    bool Connect(int pad, const std::string& kind);
    void Disconnect(int pad);
    void AutoDriveTick(uint32_t windowId);
    void Log(const ScriptCommand* c, const std::string& msg);

    bool m_active = false;
    InputScriptPlayer m_player;
    std::string m_scriptDir;
    std::string m_logPath;
    uint64_t m_nowMs = 0;
    bool m_keys[512] = {};
    uint32_t m_padIds[4] = {};
    SDL_Joystick* m_pads[4] = {};
    bool m_quit = false;
    std::string m_snapshot;
    int m_resizeW = 0, m_resizeH = 0;
    // autodrive per player (0-3): the virtual pad it steers with (-1 = off) and its accelerate / reverse held
    // (player 1: the keyboard's W / S; players 2-4: that pad's South / West)
    int m_autoPad[4] = { -1, -1, -1, -1 };
    bool m_autoAcc[4] = {}, m_autoRev[4] = {};
    void AutoDriveRelease(int player, uint32_t windowId);
    struct CodeVarSet { unsigned code, index, value; };
    std::vector<CodeVarSet> m_codeVars;
};

} }
