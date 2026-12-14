#include "input/sdl3/GamepadsSDL3.h"

#include "game/DevLog.h"
#include "game/HookApi.h"
#include "game/SplitScreen.h"
#include "input/InputLog.h"

#include <SDL3/SDL.h>

#include <cstring>
#include <mutex>
#include <set>
#include <string>
#include <vector>

#if defined(__APPLE__)
#include <dlfcn.h>
#include <libproc.h>
#elif defined(__linux__)
#include <dirent.h>
#include <fstream>
#endif

namespace pmr { namespace enh {

// Our enums mirror SDL3's; keep them in step.
static_assert((int)SdlGamepadType::GameCube == (int)SDL_GAMEPAD_TYPE_GAMECUBE, "SDL_GamepadType mirror out of date");
#if SDL_VERSION_ATLEAST(3, 4, 20)
static_assert((int)SdlGamepadType::Steam == (int)SDL_GAMEPAD_TYPE_STEAM, "SDL_GamepadType mirror out of date");
#endif
static_assert((int)SdlGamepadType::NintendoSwitchPro == (int)SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO, "SDL_GamepadType mirror out of date");
static_assert((int)FaceLabel::Triangle == (int)SDL_GAMEPAD_BUTTON_LABEL_TRIANGLE, "SDL_GamepadButtonLabel mirror out of date");
static_assert((int)PadButton::Touchpad == (int)SDL_GAMEPAD_BUTTON_TOUCHPAD, "PadButton must follow SDL_GamepadButton up to Touchpad");

namespace {

// stderr in every build (a player can run the game from a terminal and send the lines), <user data>/input.log
// (input/InputLog.h, opened by OpenInputLog) and the content log in developer builds (PMR_ENH_CONTENT_LOG).
void LogLine(const std::string& line)
{
    SDL_Log("pmr: input: %s", line.c_str());
    InputLog().Write("pmr: input: " + line);
    devlog::Printf("input %s", line.c_str());
}

// SDL's own input lines (SDL_LOG_CATEGORY_INPUT). At debug level its HIDAPI joystick driver says which HID devices it
// looked at, which driver took them and why an open failed (SDL 3.4.16 src/joystick/hidapi/SDL_hidapijoystick.c
// HIDAPI_AddDevice "Added HIDAPI device ...", HIDAPI_SetupDeviceDriver "couldn't open <path>: <error>"). OpenInputLog
// lowers the category to debug for input.log; stderr keeps SDL's own threshold.
struct SdlLogCapture
{
    std::mutex mutex;
    SDL_LogOutputFunction prev = nullptr;
    void* prevUser = nullptr;
    SDL_LogPriority inputPriority = SDL_LOG_PRIORITY_ERROR;   // what SDL printed before
    bool installed = false;
    std::set<std::string> failedPaths;                        // HID paths SDL could not open
};

SdlLogCapture& Capture()
{
    static SdlLogCapture c;
    return c;
}

void SDLCALL CaptureLogOutput(void*, int category, SDL_LogPriority priority, const char* message)
{
    SdlLogCapture& c = Capture();
    if (category == SDL_LOG_CATEGORY_INPUT && message) {
        std::string line = RedactSerial(message);
        InputLog().Write("sdl: " + line);
        std::string path;
        if (ParseHidapiOpenFailure(line, &path)) {
            std::lock_guard<std::mutex> lock(c.mutex);
            c.failedPaths.insert(path);
        }
        if (priority < c.inputPriority)
            return;   // only raised for the file
    }
    if (c.prev)
        c.prev(c.prevUser, category, priority, message);
}

bool OpenFailedFor(const char* path)
{
    SdlLogCapture& c = Capture();
    std::lock_guard<std::mutex> lock(c.mutex);
    return path && c.failedPaths.count(path) != 0;
}

// The Steam client: 1 running, 0 not, -1 unknown (Windows: not looked at). Process names only.
int SteamClientRunning()
{
#if defined(__APPLE__)
    int n = proc_listallpids(nullptr, 0);
    if (n <= 0)
        return -1;
    std::vector<pid_t> pids((size_t)n + 64);
    n = proc_listallpids(pids.data(), (int)(pids.size() * sizeof(pid_t)));
    if (n <= 0)
        return -1;
    for (int i = 0; i < n && i < (int)pids.size(); i++) {
        char name[256] = {};
        if (pids[i] > 0 && proc_name(pids[i], name, sizeof name) > 0 && IsSteamClientProcess(name))
            return 1;
    }
    return 0;
#elif defined(__linux__)
    DIR* proc = opendir("/proc");
    if (!proc)
        return -1;
    int found = 0;
    while (dirent* e = readdir(proc)) {
        if (e->d_name[0] < '1' || e->d_name[0] > '9')
            continue;
        std::ifstream comm(std::string("/proc/") + e->d_name + "/comm");
        std::string name;
        if (std::getline(comm, name) && IsSteamClientProcess(name.c_str())) {
            found = 1;
            break;
        }
    }
    closedir(proc);
    return found;
#else
    return -1;
#endif
}

// macOS Input Monitoring (IOHIDCheckAccess(kIOHIDRequestTypeListenEvent), macOS 10.15+, looked up at run time; asks
// nothing): 1 granted, 0 denied, 2 not decided yet, -1 elsewhere.
int InputMonitoringAccess()
{
#if defined(__APPLE__)
    typedef int (*CheckAccessFn)(int);
    CheckAccessFn check = (CheckAccessFn)dlsym(RTLD_DEFAULT, "IOHIDCheckAccess");
    if (!check)
        return -1;
    switch (check(1 /* kIOHIDRequestTypeListenEvent */)) {
    case 0: return 1;    // kIOHIDAccessTypeGranted
    case 1: return 0;    // kIOHIDAccessTypeDenied
    default: return 2;   // kIOHIDAccessTypeUnknown
    }
#else
    return -1;
#endif
}

// SDL3 puts its joystick driver's signature into byte 14 of the joystick GUID (SDL_CreateJoystickGUID); the
// platforms' own joystick APIs (IOKit, evdev, DirectInput) leave it 0.
const char* DriverFromGuid(SDL_GUID g)
{
    switch (g.data[14]) {
    case 'h': return "hidapi";
    case 'v': return "virtual";
    case 'x': return "xinput";
    case 'r': return "rawinput";
    case 'w': return "wgi";
    case 'm': return "mfi";
    case 'g': return "gameinput";
    case 0: return "os";
    default: return "other";
    }
}

const char* SdlTypeName(SDL_GamepadType t)
{
    const char* n = SDL_GetGamepadStringForType(t);
    return n && *n ? n : "unknown";
}

std::string FaceText(const PadState& s)
{
    std::string f;
    for (int i = 0; i < 4; i++) {
        const char* l = LabelText(s.faceLabels[i]);
        f += i ? "/" : "";
        f += l ? l : "?";
    }
    return f;
}

std::string GamepadReport(SDL_Gamepad* pad, const PadState& s, int slot, const char* event, const char* note)
{
    PadReport r;
    r.event = event;
    r.slot = slot;
    r.name = s.name;
    r.vendor = s.vendor;
    r.product = s.product;
    r.sdlType = SdlTypeName(SDL_GetGamepadType(pad));
    char* mapping = SDL_GetGamepadMapping(pad);
    r.mapping = mapping != nullptr;
    SDL_free(mapping);
    r.driver = DriverFromGuid(SDL_GetJoystickGUID(SDL_GetGamepadJoystick(pad)));
    r.info = s.info;
    std::string face = FaceText(s);
    r.face = face.c_str();
    r.steamHandle = s.steamHandle;
    r.note = note;
    return FormatPadReport(r);
}

// A joystick SDL has no gamepad mapping for: the game cannot use it (its buttons have no positions).
void LogJoystickWithoutMapping(SDL_JoystickID id)
{
    PadReport r;
    r.event = "not a gamepad";
    const char* n = SDL_GetJoystickNameForID(id);
    r.name = n ? n : "Joystick";
    r.vendor = SDL_GetJoystickVendorForID(id);
    r.product = SDL_GetJoystickProductForID(id);
    r.driver = DriverFromGuid(SDL_GetJoystickGUIDForID(id));
    r.note = "SDL has no gamepad mapping for it; not used";
    LogLine(FormatPadReport(r));
}

bool EnvSet(const char* name)
{
    const char* v = SDL_getenv(name);
    return v && *v;
}

const char* HintText(const char* name)
{
    const char* v = SDL_GetHint(name);
    return v ? v : "default";
}

} // namespace

void OpenInputLog(const std::string& dir)
{
    bool open = InputLog().Open(InputLogPath(dir));
    SdlLogCapture& c = Capture();
    if (!c.installed) {
        SDL_GetLogOutputFunction(&c.prev, &c.prevUser);
        c.inputPriority = SDL_GetLogPriority(SDL_LOG_CATEGORY_INPUT);
        SDL_SetLogOutputFunction(&CaptureLogOutput, nullptr);
        if (c.inputPriority > SDL_LOG_PRIORITY_DEBUG)
            SDL_SetLogPriority(SDL_LOG_CATEGORY_INPUT, SDL_LOG_PRIORITY_DEBUG);
        c.installed = true;
    }
    if (open)
        InputLog().Write(std::string("pmr: input: log of this start (controllers SDL saw, what the game made of them), ") +
                         SDL_GetPlatform());
    else
        SDL_Log("pmr: input: cannot write %s", InputLogPath(dir).c_str());
}

void ConfigureGamepadHints()
{
#if defined(__APPLE__)
    const bool macOS = true;    // off on macOS: no Input Monitoring use (SteamHidapiHintValue)
#else
    const bool macOS = false;
#endif
    const char* value = SteamHidapiHintValue(SDL_GetHint(SDL_HINT_JOYSTICK_HIDAPI), macOS);
    if (!value)
        return;
    // SDL 3.4.16 already has these drivers on by default on desktop systems (src/joystick/hidapi/SDL_hidapi_steam.c
    // SDL_HINT_JOYSTICK_HIDAPI_STEAM_DEFAULT; the header's "default 0" is out of date): set explicitly so the Steam
    // Controller, the Steam Deck and HORI's Steam pad do not depend on that default. Default priority: a player's
    // environment variable (e.g. SDL_JOYSTICK_HIDAPI_STEAM=0 while Steam should own the controller) still wins.
    SDL_SetHintWithPriority(SDL_HINT_JOYSTICK_HIDAPI_STEAM, value, SDL_HINT_DEFAULT);
    SDL_SetHintWithPriority(SDL_HINT_JOYSTICK_HIDAPI_STEAMDECK, value, SDL_HINT_DEFAULT);
    SDL_SetHintWithPriority(SDL_HINT_JOYSTICK_HIDAPI_STEAM_HORI, value, SDL_HINT_DEFAULT);
}

bool GamepadsSDL3::Init()
{
    // The local-multiplayer player count (hooks::LocalPlayersWithDevices, core) asks the routed controllers here.
    SetPadMaskSource(&hooks::ConnectedPadMask);
    if (!SDL_WasInit(SDL_INIT_GAMEPAD) && !SDL_InitSubSystem(SDL_INIT_GAMEPAD))
        return false;
    {
        int v = SDL_GetVersion();
        int nj = 0, ng = 0;
        SDL_JoystickID* js = SDL_GetJoysticks(&nj);
        SDL_free(SDL_GetGamepads(&ng));
        char line[512];
        // Steam sets the first three when it launches the game with Steam Input on (src/joystick/SDL_gamepad.c,
        // SDL_steam_virtual_gamepad.c): then the game should see Steam's virtual pads, not the controllers.
        SDL_snprintf(line, sizeof line,
                     "start: SDL %d.%d.%d, hints hidapi %s steam %s steamdeck %s steam-hori %s; steam virtual pads %s, steam pad info %s, "
                     "ignore list %s; joysticks %d gamepads %d",
                     SDL_VERSIONNUM_MAJOR(v), SDL_VERSIONNUM_MINOR(v), SDL_VERSIONNUM_MICRO(v), HintText(SDL_HINT_JOYSTICK_HIDAPI),
                     HintText(SDL_HINT_JOYSTICK_HIDAPI_STEAM), HintText(SDL_HINT_JOYSTICK_HIDAPI_STEAMDECK),
                     HintText(SDL_HINT_JOYSTICK_HIDAPI_STEAM_HORI),
                     EnvSet("SDL_GAMECONTROLLER_ALLOW_STEAM_VIRTUAL_GAMEPAD") ? "allowed" : "ignored",
                     EnvSet("SteamVirtualGamepadInfo") ? "yes" : "no", EnvSet(SDL_HINT_GAMECONTROLLER_IGNORE_DEVICES) ? "set" : "none",
                     nj, ng);
        LogLine(line);
        for (int i = 0; js && i < nj; i++)
            if (!SDL_IsGamepad(js[i]))
                LogJoystickWithoutMapping(js[i]);
        SDL_free(js);
    }
    int count = 0;
    SDL_JoystickID* ids = SDL_GetGamepads(&count);
    for (int i = 0; ids && i < count; i++)
        Open(ids[i]);
    SDL_free(ids);
    SDL_AddEventWatch(&GamepadsSDL3::EventWatch, this);
    m_diagnoseAtMs = SDL_GetTicks() + 5000;
    return true;
}

void GamepadsSDL3::Diagnose()
{
    m_diagnoseRuns++;
    m_diagnoseAtMs = 0;
    ValveStatus vs;
    std::string open;
    for (int i = 0; i < kMaxPadSlots; i++)
        if (m_pads[i] && m_state[i].vendor == kVendorValve) {
            char b[64];
            SDL_snprintf(b, sizeof b, "%s%04X:%04X slot %d", vs.gamepads ? ", " : "", m_state[i].vendor, m_state[i].product, i + 1);
            open += b;
            vs.gamepads++;
            vs.directGamepads += m_state[i].steamHandle == 0 ? 1 : 0;
        }
    vs.steamClient = SteamClientRunning();
    {
        // The Steam HIDAPI driver is off (macOS: SteamHidapiHintValue): Valve controllers are not opened, and the
        // Input Monitoring state is not asked about.
        const char* steamHint = SDL_GetHint(SDL_HINT_JOYSTICK_HIDAPI_STEAM);
        vs.directOff = steamHint && !SDL_GetHintBoolean(SDL_HINT_JOYSTICK_HIDAPI_STEAM, true);
    }
    vs.inputMonitoring = vs.directOff ? -1 : InputMonitoringAccess();
    std::string line = "valve: gamepads " + (vs.gamepads ? open : std::string("none"));
    if (!WantSteamHidapiHints(SDL_GetHint(SDL_HINT_JOYSTICK_HIDAPI))) {
        vs.hidChecked = false;
        line += "; hid not checked (SDL_JOYSTICK_HIDAPI off)";
    } else {
        // Listing HID devices opens none (SDL's own HIDAPI joystick driver lists them the same way).
        std::set<std::string> seen;
        std::string hid;
        SDL_hid_device_info* list = SDL_hid_enumerate(kVendorValve, 0);
        for (SDL_hid_device_info* d = list; d; d = d->next) {
            // The first Steam Controller's USB keyboard and mouse interfaces (its lizard mode) are no controller. Over
            // Bluetooth one HID device carries mouse, keyboard and controller reports (the 2026 controller: mouse is
            // its primary usage) and is listed once per usage under one path.
            if (d->bus_type != SDL_HID_API_BUS_BLUETOOTH && d->usage_page == 0x01 && (d->usage == 0x02 || d->usage == 0x06))
                continue;
            if (d->product_id != kProductSteamVirtualGamepad && OpenFailedFor(d->path))
                vs.openFailed = true;
            char b[48];
            SDL_snprintf(b, sizeof b, "%04X:%04X if %d%s", d->vendor_id, d->product_id, d->interface_number,
                         d->bus_type == SDL_HID_API_BUS_BLUETOOTH ? " bt" : "");
            if (!seen.insert(b).second)
                continue;
            hid += hid.empty() ? "" : ", ";
            hid += b;
            if (d->product_id != kProductSteamVirtualGamepad)
                vs.hidControllers++;
        }
        SDL_hid_free_enumeration(list);
        line += "; hid " + (hid.empty() ? std::string("none") : hid);
    }
    line += ValveVerdict(vs);
    LogLine(line);
    // A controller attached but not a gamepad: look once more later (a receiver's controller switched on, Bluetooth
    // reconnecting).
    if (m_diagnoseRuns == 1 && vs.gamepads == 0 && vs.hidControllers > 0)
        m_diagnoseAtMs = SDL_GetTicks() + 25000;
}

void GamepadsSDL3::Shutdown()
{
    SDL_RemoveEventWatch(&GamepadsSDL3::EventWatch, this);
    for (int i = 0; i < kMaxPadSlots; i++)
        if (m_pads[i]) {
            SDL_CloseGamepad(m_pads[i]);
            m_pads[i] = nullptr;
            m_state[i] = PadState();
        }
}

bool GamepadsSDL3::EventWatch(void* user, SDL_Event* e)
{
    static_cast<GamepadsSDL3*>(user)->HandleEvent(*e);
    return true;
}

int GamepadsSDL3::SlotOf(uint32_t id) const
{
    for (int i = 0; i < kMaxPadSlots; i++)
        if (m_pads[i] && m_ids[i] == id)
            return i;
    return -1;
}

void GamepadsSDL3::Open(uint32_t id)
{
    if (SlotOf(id) >= 0)
        return;
    // The slot: the one this controller had before in this session, else the lowest slot no controller has used yet
    // (a slot kept for an unplugged controller stays free for it), else the lowest free one.
    char identity[160];
    {
        const char* n = SDL_GetGamepadNameForID(id);
        SDL_snprintf(identity, sizeof identity, "%04X:%04X:%s", SDL_GetGamepadVendorForID(id), SDL_GetGamepadProductForID(id),
                     n ? n : "");
    }
    int slot = -1;
    for (int i = 0; i < kMaxPadSlots && slot < 0; i++)
        if (!m_pads[i] && m_lastIdentity[i] == identity)
            slot = i;
    for (int i = 0; i < kMaxPadSlots && slot < 0; i++)
        if (!m_pads[i] && m_lastIdentity[i].empty())
            slot = i;
    for (int i = 0; i < kMaxPadSlots && slot < 0; i++)
        if (!m_pads[i])
            slot = i;
    if (slot < 0)
        return;   // more pads than the engine has input sets
    SDL_Gamepad* pad = SDL_OpenGamepad(id);
    if (!pad)
        return;
    m_pads[slot] = pad;
    m_ids[slot] = id;
    PadState& s = m_state[slot];
    s = PadState();
    s.connected = true;
    s.id = id;
    s.vendor = SDL_GetGamepadVendor(pad);
    s.product = SDL_GetGamepadProduct(pad);
    s.steamHandle = SDL_GetGamepadSteamHandle(pad);
    s.info = DetectController((SdlGamepadType)SDL_GetGamepadType(pad), s.vendor, s.product, s.steamHandle);
    const char* n = SDL_GetGamepadName(pad);
    SDL_strlcpy(s.name, n ? n : "Gamepad", sizeof(s.name));
    s.hidapi = SDL_GetJoystickGUID(SDL_GetGamepadJoystick(pad)).data[14] == 'h';
    for (int f = 0; f < 4; f++)
        s.faceLabels[f] = (FaceLabel)SDL_GetGamepadButtonLabel(pad, (SDL_GamepadButton)f);
    if (DropSteamDuplicates(slot))
        return;
    SDL_SetGamepadPlayerIndex(pad, slot);
    m_lastIdentity[slot] = identity;
    LogLine(GamepadReport(pad, s, slot + 1, "opened", nullptr));
    // The engine's joystick enumeration picks the slot up through ConnectedPadMask (06-input.patch).
}

// The pad in `slot` against the other open pads (ControllerFamily.h IsRawPadBehindSteamInput, IsPlatformTwinOfHidapiPad):
// a raw controller that Steam Input also presents as a virtual pad, or a platform backend's copy of a Valve controller
// SDL's HIDAPI driver already reads, gets no slot. Returns true if `slot` itself was released.
bool GamepadsSDL3::DropSteamDuplicates(int slot)
{
    auto identity = [this](int i) {
        PadIdentity p;
        p.vendor = m_state[i].vendor;
        p.product = m_state[i].product;
        p.steamHandle = m_state[i].steamHandle;
        p.hidapi = m_state[i].hidapi;
        p.steamNamed = LooksLikeSteamControllerName(m_state[i].name);
        return p;
    };
    auto release = [this](int i, const char* why, int other) {
        char note[128];
        SDL_snprintf(note, sizeof note, "the same controller is open %s in slot %d", why, other + 1);
        LogLine(GamepadReport(m_pads[i], m_state[i], -1, "skipped", note));
        SDL_CloseGamepad(m_pads[i]);
        m_pads[i] = nullptr;
        m_ids[i] = 0;
        m_state[i] = PadState();
        m_prev[i] = PadState();
    };
    static const char kSteamInput[] = "through Steam Input";
    static const char kHidapi[] = "through SDL's HIDAPI driver";
    for (int i = 0; i < kMaxPadSlots; i++) {
        if (i == slot || !m_pads[i])
            continue;
        if (IsRawPadBehindSteamInput(identity(slot), identity(i))) {
            release(slot, kSteamInput, i);
            return true;
        }
        if (IsPlatformTwinOfHidapiPad(identity(slot), identity(i))) {
            release(slot, kHidapi, i);
            return true;
        }
        if (IsRawPadBehindSteamInput(identity(i), identity(slot)))
            release(i, kSteamInput, slot);
        else if (IsPlatformTwinOfHidapiPad(identity(i), identity(slot)))
            release(i, kHidapi, slot);
    }
    return false;
}

void GamepadsSDL3::Close(uint32_t id)
{
    int slot = SlotOf(id);
    if (slot < 0)
        return;
    LogLine(GamepadReport(m_pads[slot], m_state[slot], slot + 1, "closed", nullptr));
    // A pad another one was skipped for (Steam Input's virtual pad, a HIDAPI Valve pad): the skipped one may come back.
    bool reopen = m_state[slot].steamHandle != 0 || (m_state[slot].hidapi && m_state[slot].vendor == kVendorValve);
    SDL_CloseGamepad(m_pads[slot]);
    m_pads[slot] = nullptr;
    m_ids[slot] = 0;
    m_state[slot] = PadState();
    m_prev[slot] = PadState();
    // The engine sees the slot as disconnected on its next enumeration; whether the game pauses
    // on its own when a player's pad disappears is to be checked on the running build.
    if (reopen) {
        int count = 0;
        SDL_JoystickID* ids = SDL_GetGamepads(&count);
        for (int i = 0; ids && i < count; i++)
            if (ids[i] != id)
                Open(ids[i]);
        SDL_free(ids);
    }
}

void GamepadsSDL3::SteamHandleChanged(uint32_t id)
{
    int slot = SlotOf(id);
    if (slot < 0)
        return;
    PadState& s = m_state[slot];
    s.steamHandle = SDL_GetGamepadSteamHandle(m_pads[slot]);
    s.info = DetectController((SdlGamepadType)SDL_GetGamepadType(m_pads[slot]), s.vendor, s.product, s.steamHandle);
    if (!DropSteamDuplicates(slot))
        LogLine(GamepadReport(m_pads[slot], s, slot + 1, "steam handle changed", nullptr));
}

void GamepadsSDL3::HandleEvent(const SDL_Event& e)
{
    switch (e.type) {
    case SDL_EVENT_JOYSTICK_ADDED:
        // Gamepads follow as SDL_EVENT_GAMEPAD_ADDED; a joystick without a mapping only gets a log line.
        if (!SDL_IsGamepad(e.jdevice.which))
            LogJoystickWithoutMapping(e.jdevice.which);
        break;
    case SDL_EVENT_GAMEPAD_ADDED:
        Open(e.gdevice.which);
        break;
    case SDL_EVENT_GAMEPAD_REMOVED:
        Close(e.gdevice.which);
        break;
    case SDL_EVENT_GAMEPAD_STEAM_HANDLE_UPDATED:
        SteamHandleChanged(e.gdevice.which);
        break;
    default:
        break;
    }
}

void GamepadsSDL3::Update()
{
    if (m_diagnoseAtMs && SDL_GetTicks() >= m_diagnoseAtMs)
        Diagnose();
    for (int i = 0; i < kMaxPadSlots; i++) {
        SDL_Gamepad* pad = m_pads[i];
        if (!pad)
            continue;
        PadState& s = m_state[i];
        m_prev[i] = s;
        for (int b = 0; b <= (int)PadButton::Touchpad; b++)
            s.buttons[b] = SDL_GetGamepadButton(pad, (SDL_GamepadButton)b);
        static const SDL_GamepadAxis axes[kPadAxisCount] = {
            SDL_GAMEPAD_AXIS_LEFTX, SDL_GAMEPAD_AXIS_LEFTY, SDL_GAMEPAD_AXIS_RIGHTX,
            SDL_GAMEPAD_AXIS_RIGHTY, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER,
        };
        for (int a = 0; a < kPadAxisCount; a++) {
            float v = (float)SDL_GetGamepadAxis(pad, axes[a]) / 32767.0f;
            s.axes[a] = v < -1.0f ? -1.0f : (v > 1.0f ? 1.0f : v);
        }
        s.buttons[(int)PadButton::LeftTrigger] = s.axes[(int)PadAxis::LeftTrigger] > m_triggerThreshold;
        s.buttons[(int)PadButton::RightTrigger] = s.axes[(int)PadAxis::RightTrigger] > m_triggerThreshold;
    }
}

int GamepadsSDL3::ConnectedCount() const
{
    int n = 0;
    for (int i = 0; i < kMaxPadSlots; i++)
        n += m_pads[i] ? 1 : 0;
    return n;
}

PadButton GamepadsSDL3::Resolve(int slot, PadButton xboxPosition) const
{
    return ApplyFaceMapping(xboxPosition, m_state[slot].info.family, m_faceMapping);
}

const char* GamepadsSDL3::Label(int slot, PadButton b) const
{
    const PadState& s = m_state[slot];
    int i = (int)b;
    if (i >= 0 && i < 4 && s.faceLabels[i] != FaceLabel::Unknown)
        return LabelText(s.faceLabels[i]);   // what is printed on this pad
    return ButtonLabel(s.info.family, s.info.variant, b);
}

bool GamepadsSDL3::NewlyPressed(int slot, PadButton b) const
{
    if (slot < 0 || slot >= kMaxPadSlots)
        return false;
    int i = (int)b;
    return m_state[slot].buttons[i] && !m_prev[slot].buttons[i];
}

bool GamepadsSDL3::AnyNewPress() const
{
    for (int s = 0; s < kMaxPadSlots; s++)
        for (int b = 0; b < kPadButtonCount; b++)
            if (NewlyPressed(s, (PadButton)b))
                return true;
    return false;
}

void GamepadsSDL3::Rumble(int slot, const RumbleCommand& r)
{
    if (slot >= 0 && slot < kMaxPadSlots && m_pads[slot])
        SDL_RumbleGamepad(m_pads[slot], r.low, r.high, r.durationMs);
}

} }
