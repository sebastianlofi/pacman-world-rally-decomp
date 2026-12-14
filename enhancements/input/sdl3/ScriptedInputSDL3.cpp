// Developer-only scripted input, SDL3 part (input/sdl3/ScriptedInputSDL3.h).
#include "input/sdl3/ScriptedInputSDL3.h"

#include "game/AutoDrive.h"

#include <SDL3/SDL.h>

#include <cctype>
#include <cstring>
#include <fstream>
#include <sstream>

namespace pmr { namespace enh {

namespace {

struct PadKind
{
    const char* name;
    uint16_t vendor, product;
    const char* label;
};

// Real USB ids, so SDL's type detection and our ControllerFamily pick the matching glyph set.
const PadKind kPadKinds[] = {
    { "xbox", 0x045E, 0x028E, "Scripted Xbox 360 Controller" },
    { "ps4", 0x054C, 0x09CC, "Scripted DualShock 4" },
    { "ps5", 0x054C, 0x0CE6, "Scripted DualSense" },
    { "switch", 0x057E, 0x2009, "Scripted Switch Pro Controller" },
    { "gamecube", 0x057E, 0x0337, "Scripted GameCube Adapter" },
    { "generic", 0x1234, 0x5678, "Scripted Gamepad" },
    // Valve (input/ControllerFamily.h kVendorValve): Steam Controller wired / wireless receiver, Steam Deck, and
    // Steam Input's virtual gamepad (what a game sees when Steam Input is on and SDL has no Steam info for it).
    { "steam", 0x28DE, 0x1102, "Scripted Steam Controller" },
    { "steamwireless", 0x28DE, 0x1142, "Scripted Steam Controller (wireless)" },
    { "steam2026", 0x28DE, 0x1303, "Steam Controller" },   // the 2026 controller over Bluetooth LE (SDL's HIDAPI name)
    { "steamdeck", 0x28DE, 0x1205, "Scripted Steam Deck" },
    { "steamvirtual", 0x28DE, 0x11FF, "Scripted Steam Virtual Gamepad" },
};

std::string DirOf(const std::string& path)
{
    size_t s = path.find_last_of("/\\");
    return s == std::string::npos ? std::string(".") : path.substr(0, s);
}

int16_t AxisValue(int axis, float v)
{
    // Triggers: SDL maps a virtual pad's full joystick range onto 0..32767.
    if (axis == SDL_GAMEPAD_AXIS_LEFT_TRIGGER || axis == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER)
        v = v * 2.0f - 1.0f;
    float s = v * 32767.0f;
    if (s < -32768.0f)
        s = -32768.0f;
    if (s > 32767.0f)
        s = 32767.0f;
    return (int16_t)(v <= -1.0f ? -32768 : (int)s);
}

}   // namespace

int ScriptedInputSDL3::ScancodeFromName(const std::string& name)
{
    if (int sc = ScriptKeyFromGameName(name.c_str()))
        return sc;
    std::string n = name;
    for (char& c : n)
        if (c == '_')
            c = ' ';
    SDL_Scancode sc = SDL_GetScancodeFromName(n.c_str());
    return sc == SDL_SCANCODE_UNKNOWN ? 0 : (int)sc;
}

int ScriptedInputSDL3::GamepadButtonFromName(const std::string& name)
{
    std::string n;
    for (char c : name)
        n += (char)std::tolower((unsigned char)c);
    if (n == "south")
        return SDL_GAMEPAD_BUTTON_SOUTH;
    if (n == "east")
        return SDL_GAMEPAD_BUTTON_EAST;
    if (n == "west")
        return SDL_GAMEPAD_BUTTON_WEST;
    if (n == "north")
        return SDL_GAMEPAD_BUTTON_NORTH;
    SDL_GamepadButton b = SDL_GetGamepadButtonFromString(n.c_str());
    return b == SDL_GAMEPAD_BUTTON_INVALID ? -1 : (int)b;
}

int ScriptedInputSDL3::GamepadAxisFromName(const std::string& name)
{
    SDL_GamepadAxis a = SDL_GetGamepadAxisFromString(name.c_str());
    return a == SDL_GAMEPAD_AXIS_INVALID ? -1 : (int)a;
}

bool ScriptedInputSDL3::Load(const std::string& path, const std::string& logDir)
{
    std::ifstream f(path, std::ios::binary);
    m_scriptDir = DirOf(path);
    if (!f) {
        m_logPath = (logDir.empty() ? m_scriptDir : logDir) + "/script.log";
        Log(nullptr, "cannot read input script " + path);
        return false;
    }
    std::stringstream ss;
    ss << f.rdbuf();
    return LoadText(ss.str(), logDir.empty() ? m_scriptDir : logDir);
}

bool ScriptedInputSDL3::LoadText(const std::string& text, const std::string& logDir)
{
    m_logPath = (logDir.empty() ? std::string(".") : logDir) + "/script.log";
    if (m_scriptDir.empty())
        m_scriptDir = logDir;
    ScriptParseResult r = ParseInputScript(text);
    for (const std::string& e : r.errors)
        Log(nullptr, "input script: " + e);
    if (!r.Ok())
        return false;
    m_player.Load(r.commands);
    m_active = true;
    Log(nullptr, "input script: " + std::to_string(r.commands.size()) + " commands");
    return true;
}

void ScriptedInputSDL3::Shutdown()
{
    for (int p = 0; p < 4; p++)
        Disconnect(p);
    m_active = false;
}

void ScriptedInputSDL3::Log(const ScriptCommand* c, const std::string& msg)
{
    char head[64];
    std::snprintf(head, sizeof(head), "%6llu %8llu ", (unsigned long long)m_player.Frame(), (unsigned long long)m_nowMs);
    std::string line = std::string(head) + (c ? "line " + std::to_string(c->line) + ": " : std::string()) + msg;
    std::fprintf(stderr, "%s\n", line.c_str());
    if (FILE* f = std::fopen(m_logPath.c_str(), "a")) {
        std::fprintf(f, "%s\n", line.c_str());
        std::fclose(f);
    }
}

void ScriptedInputSDL3::Tick(uint64_t nowMs, uint32_t windowId)
{
    if (!m_active)
        return;
    m_nowMs = nowMs;
    for (const ScriptCommand& c : m_player.Due(nowMs))
        Run(c, windowId);
    AutoDriveTick(windowId);
}

void ScriptedInputSDL3::Key(int sc, bool down, uint32_t windowId)
{
    if (sc <= 0 || sc >= (int)SDL_arraysize(m_keys))
        return;
    m_keys[sc] = down;
    SDL_Keymod mod = 0;
    if (m_keys[SDL_SCANCODE_LSHIFT]) mod |= SDL_KMOD_LSHIFT;
    if (m_keys[SDL_SCANCODE_RSHIFT]) mod |= SDL_KMOD_RSHIFT;
    if (m_keys[SDL_SCANCODE_LCTRL]) mod |= SDL_KMOD_LCTRL;
    if (m_keys[SDL_SCANCODE_RCTRL]) mod |= SDL_KMOD_RCTRL;
    if (m_keys[SDL_SCANCODE_LALT]) mod |= SDL_KMOD_LALT;
    if (m_keys[SDL_SCANCODE_RALT]) mod |= SDL_KMOD_RALT;
    if (m_keys[SDL_SCANCODE_LGUI]) mod |= SDL_KMOD_LGUI;
    if (m_keys[SDL_SCANCODE_RGUI]) mod |= SDL_KMOD_RGUI;
    SDL_Event e;
    SDL_zero(e);
    e.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
    e.key.timestamp = SDL_GetTicksNS();
    e.key.windowID = windowId;
    e.key.which = kScriptKeyboardId;
    e.key.scancode = (SDL_Scancode)sc;
    e.key.key = SDL_GetKeyFromScancode((SDL_Scancode)sc, mod, false);
    e.key.mod = mod;
    e.key.down = down;
    e.key.repeat = false;
    SDL_PushEvent(&e);
}

bool ScriptedInputSDL3::Connect(int pad, const std::string& kind)
{
    if (m_pads[pad])
        return true;
    const PadKind* k = &kPadKinds[0];
    for (const PadKind& pk : kPadKinds)
        if (kind == pk.name)
            k = &pk;
    // SDL drops joystick presses while no window of the app has keyboard focus (releases still arrive), and a scripted
    // run's window is often hidden (PMR_ENH_HIDDEN) or in the background: a held virtual button never reached the game,
    // so the local kart moved only in bursts on "hold pad A". Script keys are injected, so unaffected.
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    if (!SDL_WasInit(SDL_INIT_GAMEPAD))
        SDL_InitSubSystem(SDL_INIT_GAMEPAD);
    SDL_VirtualJoystickDesc d;
    SDL_INIT_INTERFACE(&d);
    d.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    d.vendor_id = k->vendor;
    d.product_id = k->product;
    d.naxes = SDL_GAMEPAD_AXIS_COUNT;
    d.nbuttons = SDL_GAMEPAD_BUTTON_MISC1;   // South .. DpadRight (the buttons every pad has)
    d.name = k->label;
    SDL_JoystickID id = SDL_AttachVirtualJoystick(&d);
    if (!id)
        return false;
    SDL_Joystick* j = SDL_OpenJoystick(id);
    if (!j) {
        SDL_DetachVirtualJoystick(id);
        return false;
    }
    m_pads[pad] = j;
    m_padIds[pad] = id;
    {   // logged: SDL drivers under Wine dropped virtual joysticks (pcrun sets SDL_JOYSTICK_RAWINPUT / WGI / HIDAPI / DIRECTINPUT=0)
        int nj = 0; SDL_JoystickID* js = SDL_GetJoysticks(&nj); SDL_free(js);
        char ids[16];
        SDL_snprintf(ids, sizeof ids, "%04X:%04X", k->vendor, k->product);
        Log(nullptr, "virtual pad " + std::to_string(pad) + " kind " + k->name + " (" + ids + ") id " + std::to_string((unsigned)id) +
            " joysticks " + std::to_string(nj) + " gamepad " + std::to_string((int)SDL_IsGamepad(id)) + " sdl-type " +
            std::to_string((int)SDL_GetGamepadTypeForID(id)));
    }
    // Released triggers (the virtual axes start at 0 = half pressed on SDL's trigger scale).
    SDL_SetJoystickVirtualAxis(j, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, -32768);
    SDL_SetJoystickVirtualAxis(j, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, -32768);
    SDL_UpdateJoysticks();
    return true;
}

void ScriptedInputSDL3::Disconnect(int pad)
{
    if (!m_pads[pad])
        return;
    SDL_CloseJoystick(m_pads[pad]);
    SDL_DetachVirtualJoystick(m_padIds[pad]);
    m_pads[pad] = nullptr;
    m_padIds[pad] = 0;
}

void ScriptedInputSDL3::Run(const ScriptCommand& c, uint32_t windowId)
{
    bool pressable = c.op == ScriptOp::Key || c.op == ScriptOp::PadButton;
    const char* act = !pressable ? "" : c.action == ScriptAction::Down ? " (down)" : " (up)";
    std::string extra;
    switch (c.op) {
    case ScriptOp::Key: {
        int sc = ScancodeFromName(c.name);
        if (!sc) {
            Log(&c, "unknown key " + c.name);
            return;
        }
        Key(sc, c.action != ScriptAction::Up, windowId);
        break;
    }
    case ScriptOp::PadConnect:
        if (!Connect(c.pad, c.name)) {
            Log(&c, std::string("virtual gamepad failed: ") + SDL_GetError());
            return;
        }
        break;
    case ScriptOp::PadDisconnect:
        Disconnect(c.pad);
        break;
    case ScriptOp::PadButton: {
        int b = GamepadButtonFromName(c.name);
        if (b < 0 || b >= SDL_GAMEPAD_BUTTON_MISC1) {
            Log(&c, "unknown button " + c.name);
            return;
        }
        if (!m_pads[c.pad] && !Connect(c.pad, "xbox")) {
            Log(&c, std::string("virtual gamepad failed: ") + SDL_GetError());
            return;
        }
        SDL_SetJoystickVirtualButton(m_pads[c.pad], b, c.action != ScriptAction::Up);
        SDL_UpdateJoysticks();
        break;
    }
    case ScriptOp::PadAxis: {
        int a = GamepadAxisFromName(c.name);
        if (a < 0) {
            Log(&c, "unknown axis " + c.name);
            return;
        }
        if (!m_pads[c.pad] && !Connect(c.pad, "xbox")) {
            Log(&c, std::string("virtual gamepad failed: ") + SDL_GetError());
            return;
        }
        SDL_SetJoystickVirtualAxis(m_pads[c.pad], a, AxisValue(a, c.value));
        SDL_UpdateJoysticks();
        break;
    }
    case ScriptOp::Snapshot:
        m_snapshot = c.name;
        break;
    case ScriptOp::Resize:
        m_resizeW = c.a;
        m_resizeH = c.b;
        break;
    case ScriptOp::AutoDrive:
        if (c.a == 2) {
            for (int p = 0; p < kAutoDrivePlayers; p++)
                GetAutoDrive(p).SetSteerSign(c.value);
        } else if (c.a == 1) {
            if (!m_pads[c.pad] && !Connect(c.pad, "xbox")) {
                Log(&c, std::string("virtual gamepad failed: ") + SDL_GetError());
                return;
            }
            AutoDriveRelease(c.b, windowId);
            m_autoPad[c.b] = c.pad;
        } else if (c.a == 3) {
            std::string path = c.name;
            if (!m_scriptDir.empty() && path.find_first_of("/\\:") == std::string::npos)
                path = m_scriptDir + "/" + path;
            std::ofstream f(path, std::ios::binary);
            f << GetAutoDrive(0).TrailText();
            extra = f ? " (" + std::to_string(GetAutoDrive(0).TrailText().size()) + " bytes)" : " (cannot write)";
        } else if (c.a == 4) {
            std::string path = c.name;
            if (!m_scriptDir.empty() && path.find_first_of("/\\:") == std::string::npos)
                path = m_scriptDir + "/" + path;
            std::ifstream f(path, std::ios::binary);
            std::stringstream text;
            text << f.rdbuf();
            bool loaded = false;
            for (int p = 0; p < kAutoDrivePlayers; p++)
                loaded = GetAutoDrive(p).LoadTrailText(text.str());
            extra = loaded ? " (" + std::to_string(GetAutoDrive(0).FixedTrailSize()) + " points)" : " (no points)";
        } else {
            for (int p = 0; p < kAutoDrivePlayers; p++)
                AutoDriveRelease(p, windowId);
        }
        break;
    case ScriptOp::CodeVar:
        m_codeVars.push_back({ (unsigned)c.a, (unsigned)c.b, (unsigned)c.value });
        break;
    case ScriptOp::Log:
        Log(&c, "log: " + c.name);
        return;
    case ScriptOp::Quit:
        m_quit = true;
        break;
    }
    Log(&c, c.text + act + extra);
}

bool ScriptedInputSDL3::TakeQuit()
{
    bool q = m_quit;
    m_quit = false;
    return q;
}

bool ScriptedInputSDL3::TakeSnapshot(std::string* name)
{
    if (m_snapshot.empty())
        return false;
    *name = m_snapshot;
    m_snapshot.clear();
    return true;
}

// Autopilot (game/AutoDrive.h): steering on the virtual pad's left stick. Player 1 accelerates / reverses with the
// keyboard's W / S (keyboard 1 defaults), not the pad's south / west buttons: south is also Interface Accept and
// Interface Pause Accept, so holding it confirmed the pause menu and the results screens the moment they opened.
// Players 2-4 have no keyboard keys (their keyboards start unbound), so they use their pad's South /
// West; AutoDrive's output is invalid once their kart has finished (its race time stops), so South is up before the
// results pages open.
void ScriptedInputSDL3::AutoDriveRelease(int player, uint32_t windowId)
{
    int pad = m_autoPad[player];
    if (pad < 0)
        return;
    if (m_pads[pad]) {
        SDL_SetJoystickVirtualAxis(m_pads[pad], SDL_GAMEPAD_AXIS_LEFTX, 0);
        if (player > 0) {
            SDL_SetJoystickVirtualButton(m_pads[pad], SDL_GAMEPAD_BUTTON_SOUTH, false);
            SDL_SetJoystickVirtualButton(m_pads[pad], SDL_GAMEPAD_BUTTON_WEST, false);
        }
        SDL_UpdateJoysticks();
    }
    if (player == 0) {
        if (m_autoAcc[0])
            Key(SDL_SCANCODE_W, false, windowId);
        if (m_autoRev[0])
            Key(SDL_SCANCODE_S, false, windowId);
    }
    m_autoAcc[player] = m_autoRev[player] = false;
    m_autoPad[player] = -1;
}

void ScriptedInputSDL3::AutoDriveTick(uint32_t windowId)
{
    for (int p = 0; p < kAutoDrivePlayers; p++) {
        int pad = m_autoPad[p];
        if (pad < 0 || !m_pads[pad])
            continue;
        AutoDriveOutput o = GetAutoDrive(p).Output();
        SDL_Joystick* j = m_pads[pad];
        SDL_SetJoystickVirtualAxis(j, SDL_GAMEPAD_AXIS_LEFTX, o.valid ? AxisValue(SDL_GAMEPAD_AXIS_LEFTX, o.steer) : 0);
        bool acc = o.valid && o.accelerate, rev = o.valid && o.reverse;
        if (p == 0) {
            if (acc != m_autoAcc[0])
                Key(SDL_SCANCODE_W, acc, windowId);
            if (rev != m_autoRev[0])
                Key(SDL_SCANCODE_S, rev, windowId);
        } else {
            if (acc != m_autoAcc[p])
                SDL_SetJoystickVirtualButton(j, SDL_GAMEPAD_BUTTON_SOUTH, acc);
            if (rev != m_autoRev[p])
                SDL_SetJoystickVirtualButton(j, SDL_GAMEPAD_BUTTON_WEST, rev);
        }
        SDL_UpdateJoysticks();
        m_autoAcc[p] = acc;
        m_autoRev[p] = rev;
    }
}

bool ScriptedInputSDL3::TakeCodeVar(unsigned* code, unsigned* index, unsigned* value)
{
    if (m_codeVars.empty())
        return false;
    *code = m_codeVars.front().code;
    *index = m_codeVars.front().index;
    *value = m_codeVars.front().value;
    m_codeVars.erase(m_codeVars.begin());
    return true;
}

bool ScriptedInputSDL3::TakeResize(int* w, int* h)
{
    if (!m_resizeW)
        return false;
    *w = m_resizeW;
    *h = m_resizeH;
    m_resizeW = m_resizeH = 0;
    return true;
}

} }
