#include "input/Bindings.h"
#include "common/Ini.h"
#include "input/EngineInput.h"
#include "input/Glyphs.h"

#include <algorithm>
#include <cstring>

namespace pmr { namespace enh {

static const char* const kActionNames[kActionCount] = {
    "Accelerate", "Reverse", "Turn Left", "Turn Right", "Hop/Powerslide", "Fire Weapon",
    "Throw Weapon", "Drop Weapon", "Guardian", "Power Pellet", "Pause", "Interface Up",
    "Interface Down", "Interface Left", "Interface Right", "Interface Accept", "Interface Back",
    "Interface Pause Accept", "Interface Pause Exit",
};

const char* ActionIniName(Action a)
{
    int i = (int)a;
    return (i >= 0 && i < kActionCount) ? kActionNames[i] : nullptr;
}

bool ActionFromIniName(const char* name, Action* out)
{
    for (int i = 0; i < kActionCount; i++)
        if (EqualsNoCase(name, kActionNames[i])) {
            *out = (Action)i;
            return true;
        }
    return false;
}

std::string Binding::ToString() const
{
    switch (kind) {
    case Key: return keyName;
    case Button: return PadButtonName(button);
    case AxisPositive: return std::string(PadAxisName(axis)) + "+";
    case AxisNegative: return std::string(PadAxisName(axis)) + "-";
    }
    return std::string();
}

bool Binding::Parse(const std::string& text, bool gamepad, Binding* out)
{
    std::string t = Trim(text);
    if (t.empty())
        return false;
    Binding b;
    if (!gamepad) {
        b.kind = Key;
        b.keyName = t;
        for (char& c : b.keyName)
            c = (char)toupper((unsigned char)c);   // the game upper-cases Settings.ini anyway
        *out = b;
        return true;
    }
    char last = t.back();
    if (last == '+' || last == '-') {
        PadAxis a;
        if (!PadAxisFromName(t.substr(0, t.size() - 1).c_str(), &a))
            return false;
        b.kind = last == '+' ? AxisPositive : AxisNegative;
        b.axis = a;
        *out = b;
        return true;
    }
    PadButton pb;
    if (!PadButtonFromName(t.c_str(), &pb))
        return false;
    b.kind = Button;
    b.button = pb;
    *out = b;
    return true;
}

bool Binding::operator==(const Binding& o) const
{
    if (kind != o.kind)
        return false;
    switch (kind) {
    case Key: return EqualsNoCase(keyName, o.keyName);
    case Button: return button == o.button;
    default: return axis == o.axis;
    }
}

std::string BindingSet::SectionName() const
{
    return std::string("Bindings ") + (device == DeviceKind::Keyboard ? "Keyboard" : "Gamepad") + std::to_string(index);
}

void BindingSet::Bind(Action a, const Binding& b)
{
    std::vector<Binding>& v = actions[(int)a];
    if (std::find(v.begin(), v.end(), b) == v.end())
        v.push_back(b);
}

void BindingSet::Clear(Action a)
{
    actions[(int)a].clear();
}

static void Add(BindingSet& s, Action a, const char* text)
{
    Binding b;
    if (Binding::Parse(text, s.device == DeviceKind::Gamepad, &b))
        s.Bind(a, b);
}

void BindingSet::ClearAll()
{
    for (int i = 0; i < kActionCount; i++)
        actions[i].clear();
}

bool BindingSet::Empty() const
{
    return Count() == 0;
}

int BindingSet::Count() const
{
    int n = 0;
    for (int i = 0; i < kActionCount; i++)
        n += (int)actions[i].size();
    return n;
}

// Player 1: the original keyboard 1 (Bindings.h): Play.exe's preset, then the built-in interface keys.
static void AddPlayer1Keys(BindingSet& s)
{
    Add(s, Action::Accelerate, "W");
    Add(s, Action::Reverse, "S");
    Add(s, Action::TurnRight, "D");
    Add(s, Action::TurnLeft, "A");
    Add(s, Action::HopPowerslide, "E");
    Add(s, Action::ThrowWeapon, "Z");
    Add(s, Action::DropWeapon, "C");
    Add(s, Action::Guardian, "Q");
    Add(s, Action::PowerPellet, "R");
    Add(s, Action::FireWeapon, "Z");
    Add(s, Action::FireWeapon, "C");
    Add(s, Action::Pause, "ESCAPE");
    Add(s, Action::InterfaceRight, "RIGHT");
    Add(s, Action::InterfaceLeft, "LEFT");
    Add(s, Action::InterfaceUp, "UP");
    Add(s, Action::InterfaceDown, "DOWN");
    Add(s, Action::InterfaceAccept, "RETURN");
    Add(s, Action::InterfaceAccept, "SPACE");
    Add(s, Action::InterfaceAccept, "NUMPADENTER");
    Add(s, Action::InterfaceBack, "ESCAPE");
    Add(s, Action::InterfacePauseAccept, "RETURN");
    Add(s, Action::InterfacePauseAccept, "NUMPADENTER");
    Add(s, Action::InterfacePauseExit, "ESCAPE");
}

// Players 2-4 (Bindings.h DefaultKeyboardBindings): one row per action, the keys in order.
struct LayoutRow
{
    Action action;
    const char* keys[2];
};

// Player 2: I J K L, player 1's shape six keys to the right (Q W E R / A S D / Z C -> U I O P / J K L / M .).
static const LayoutRow kPlayer2Keys[] = {
    { Action::Accelerate, { "I" } }, { Action::Reverse, { "K" } }, { Action::TurnLeft, { "J" } },
    { Action::TurnRight, { "L" } }, { Action::HopPowerslide, { "O" } }, { Action::FireWeapon, { "M", "PERIOD" } },
    { Action::ThrowWeapon, { "M" } }, { Action::DropWeapon, { "PERIOD" } }, { Action::Guardian, { "U" } },
    { Action::PowerPellet, { "P" } }, { Action::Pause, { "0" } }, { Action::InterfaceUp, { "I" } },
    { Action::InterfaceDown, { "K" } }, { Action::InterfaceLeft, { "J" } }, { Action::InterfaceRight, { "L" } },
    { Action::InterfaceAccept, { "U" } }, { Action::InterfaceBack, { "O" } }, { Action::InterfacePauseAccept, { "U" } },
    { Action::InterfacePauseExit, { "0" } },
};

// Player 3: the numeric keypad, PMR.exe's own second keyboard map (g_keyBindings 0x0050A318 group 1: Accelerate 8,
// Reverse 5, Turn 4 / 6, Hop 7 / 9, Throw 1, Drop 3, Fire 1 / 3, Guardian 2, Power Pellet 0, Pause PAUSE), with
// menu keys added (the original has none for it): + / 0 confirm, . back, - pauses too (keyboards without PAUSE).
static const LayoutRow kPlayer3Keys[] = {
    { Action::Accelerate, { "NUMPAD8" } }, { Action::Reverse, { "NUMPAD5" } }, { Action::TurnLeft, { "NUMPAD4" } },
    { Action::TurnRight, { "NUMPAD6" } }, { Action::HopPowerslide, { "NUMPAD7", "NUMPAD9" } },
    { Action::FireWeapon, { "NUMPAD1", "NUMPAD3" } }, { Action::ThrowWeapon, { "NUMPAD1" } },
    { Action::DropWeapon, { "NUMPAD3" } }, { Action::Guardian, { "NUMPAD2" } }, { Action::PowerPellet, { "NUMPAD0" } },
    { Action::Pause, { "PAUSE", "SUBTRACT" } }, { Action::InterfaceUp, { "NUMPAD8" } },
    { Action::InterfaceDown, { "NUMPAD5", "NUMPAD2" } }, { Action::InterfaceLeft, { "NUMPAD4" } },
    { Action::InterfaceRight, { "NUMPAD6" } }, { Action::InterfaceAccept, { "ADD", "NUMPAD0" } },
    { Action::InterfaceBack, { "DECIMAL" } }, { Action::InterfacePauseAccept, { "ADD", "NUMPAD0" } },
    { Action::InterfacePauseExit, { "PAUSE", "SUBTRACT" } },
};

// Player 4: T F G H in the middle of the letter rows (Y hop, V / N weapons, B guardian, 5 pause, 6 power pellet).
static const LayoutRow kPlayer4Keys[] = {
    { Action::Accelerate, { "T" } }, { Action::Reverse, { "G" } }, { Action::TurnLeft, { "F" } },
    { Action::TurnRight, { "H" } }, { Action::HopPowerslide, { "Y" } }, { Action::FireWeapon, { "V", "N" } },
    { Action::ThrowWeapon, { "V" } }, { Action::DropWeapon, { "N" } }, { Action::Guardian, { "B" } },
    { Action::PowerPellet, { "6" } }, { Action::Pause, { "5" } }, { Action::InterfaceUp, { "T" } },
    { Action::InterfaceDown, { "G" } }, { Action::InterfaceLeft, { "F" } }, { Action::InterfaceRight, { "H" } },
    { Action::InterfaceAccept, { "B" } }, { Action::InterfaceBack, { "Y" } }, { Action::InterfacePauseAccept, { "B" } },
    { Action::InterfacePauseExit, { "5" } },
};

template <size_t N>
static void AddRows(BindingSet& s, const LayoutRow (&rows)[N])
{
    for (const LayoutRow& r : rows)
        for (const char* k : r.keys)
            if (k)
                Add(s, r.action, k);
}

BindingSet DefaultKeyboardBindings(int index)
{
    BindingSet s;
    s.device = DeviceKind::Keyboard;
    s.index = index;
    switch (index) {
    case 2: AddRows(s, kPlayer2Keys); break;
    case 3: AddRows(s, kPlayer3Keys); break;
    case 4: AddRows(s, kPlayer4Keys); break;
    default: AddPlayer1Keys(s); break;
    }
    return s;
}

bool GiveKeyboardLayoutIfEmpty(BindingSet* keyboard, int player)
{
    if (!keyboard || !keyboard->Empty() || player < 1 || player > kMaxLocalPlayers)
        return false;
    *keyboard = DefaultKeyboardBindings(player);
    return true;
}

BindingSet DefaultGamepadBindings(int index)
{
    // The original controller defaults in positions (Bindings.h): PMR.exe's Logitech RumblePad 2
    // map (g_keyBindings group 3) under the launcher's joystick preset.
    BindingSet s;
    s.device = DeviceKind::Gamepad;
    s.index = index;
    Add(s, Action::Accelerate, "South");               // launcher 2, built-in 1 (0-based)
    Add(s, Action::Reverse, "West");                   // launcher 1, built-in 0
    Add(s, Action::TurnLeft, "LeftStickX-");           // built-in "X Axis -", "POV0 Left"
    Add(s, Action::TurnLeft, "DpadLeft");
    Add(s, Action::TurnRight, "LeftStickX+");
    Add(s, Action::TurnRight, "DpadRight");
    Add(s, Action::HopPowerslide, "RightShoulder");    // launcher 6, built-in 5
    Add(s, Action::ThrowWeapon, "LeftShoulder");       // launcher 5 (replaces the built-in stick up)
    Add(s, Action::FireWeapon, "LeftShoulder");        // the launcher writes Fire = the Throw button
    Add(s, Action::DropWeapon, "LeftStickY+");         // built-in "Y Axis +", "POV0 Down"
    Add(s, Action::DropWeapon, "DpadDown");
    Add(s, Action::Guardian, "East");                  // launcher 3 (replaces the built-in 2 / LT / RT)
    Add(s, Action::PowerPellet, "North");              // launcher 4, built-in 3
    Add(s, Action::Pause, "Start");                    // launcher 10, built-in 9
    Add(s, Action::InterfaceRight, "DpadRight");
    Add(s, Action::InterfaceRight, "LeftStickX+");
    Add(s, Action::InterfaceLeft, "DpadLeft");
    Add(s, Action::InterfaceLeft, "LeftStickX-");
    Add(s, Action::InterfaceUp, "DpadUp");
    Add(s, Action::InterfaceUp, "LeftStickY-");
    Add(s, Action::InterfaceDown, "DpadDown");
    Add(s, Action::InterfaceDown, "LeftStickY+");
    Add(s, Action::InterfaceAccept, "South");
    Add(s, Action::InterfaceAccept, "Start");
    Add(s, Action::InterfaceBack, "North");
    Add(s, Action::InterfacePauseAccept, "South");
    Add(s, Action::InterfacePauseExit, "Start");
    Add(s, Action::InterfacePauseExit, "West");
    return s;
}

BindingSet DefaultBindings(DeviceKind device, int index)
{
    return device == DeviceKind::Keyboard ? DefaultKeyboardBindings(index) : DefaultGamepadBindings(index);
}

BindingSet InitialBindings(DeviceKind device, int player)
{
    BindingSet s = DefaultBindings(device, player);
    if (device == DeviceKind::Keyboard && player != 1)
        s.ClearAll();
    return s;
}

PlayerDevices DefaultPlayerDevices(int player)
{
    PlayerDevices d;
    d.keyboard = player == 1;
    d.pad = kPadAuto;
    return d;
}

bool PromptsShowController(const PlayerDevices& d, const BindingSet& keyboard, bool padConnected)
{
    if (padConnected)
        return true;
    if (d.keyboard)
        for (const Binding& b : keyboard.actions[(int)Action::InterfaceAccept])
            if (b.kind == Binding::Key)
                return false;
    return d.pad != kPadNone;
}

std::string PadAssignName(int pad)
{
    if (pad == kPadAuto)
        return "Auto";
    if (pad < 1 || pad > kMaxLocalPlayers)
        return "None";
    return std::to_string(pad);
}

bool PadAssignFromName(const std::string& text, int* out)
{
    std::string t = Trim(text);
    if (EqualsNoCase(t, "Auto")) {
        *out = kPadAuto;
        return true;
    }
    if (EqualsNoCase(t, "None") || EqualsNoCase(t, "Off")) {
        *out = kPadNone;
        return true;
    }
    if (t.size() == 1 && t[0] >= '1' && t[0] < '1' + kMaxLocalPlayers) {
        *out = t[0] - '0';
        return true;
    }
    return false;
}

void ResolvePadSlots(const PlayerDevices devices[kMaxLocalPlayers], const bool connected[kMaxLocalPlayers], int slotOut[kMaxLocalPlayers],
                     int held[kMaxLocalPlayers])
{
    bool used[kMaxLocalPlayers] = {};
    for (int p = 0; p < kMaxLocalPlayers; p++) {
        slotOut[p] = -1;
        int pad = devices[p].pad;
        if (pad >= 1 && pad <= kMaxLocalPlayers && !used[pad - 1]) {
            used[pad - 1] = true;   // reserved even while unplugged, so it comes back to its player
            if (connected[pad - 1])
                slotOut[p] = pad - 1;
        }
    }
    // Auto players keep the slot they had (also while it is unplugged), unless someone chose it explicitly.
    for (int p = 0; held && p < kMaxLocalPlayers; p++) {
        const int h = held[p];
        if (devices[p].pad != kPadAuto || h < 0 || h >= kMaxLocalPlayers || used[h]) {
            held[p] = -1;
            continue;
        }
        used[h] = true;
        if (connected[h])
            slotOut[p] = h;
    }
    for (int p = 0; p < kMaxLocalPlayers; p++) {
        if (devices[p].pad != kPadAuto || slotOut[p] >= 0)
            continue;
        for (int s = 0; s < kMaxLocalPlayers; s++)
            if (connected[s] && !used[s]) {
                used[s] = true;
                slotOut[p] = s;
                if (held)
                    held[p] = s;
                break;
            }
    }
}

bool AssignPad(PlayerDevices devices[kMaxLocalPlayers], int player, int slot)
{
    if (player < 1 || player > kMaxLocalPlayers || slot < 1 || slot > kMaxLocalPlayers)
        return false;
    bool changed = false;
    for (int p = 0; p < kMaxLocalPlayers; p++)
        if (p != player - 1 && devices[p].pad == slot) {
            devices[p].pad = kPadAuto;
            changed = true;
        }
    if (devices[player - 1].pad != slot) {
        devices[player - 1].pad = slot;
        changed = true;
    }
    return changed;
}

bool DeviceCapture::OnKey(PlayerDevices devices[kMaxLocalPlayers])
{
    if (!m_active)
        return false;
    m_active = false;
    PlayerDevices& d = devices[m_player - 1];
    PlayerDevices before = d;
    d.keyboard = true;
    d.pad = kPadNone;
    return !(before == d);
}

bool DeviceCapture::OnPadButton(int slot, PlayerDevices devices[kMaxLocalPlayers])
{
    if (!m_active || slot < 1 || slot > kMaxLocalPlayers)
        return false;
    m_active = false;
    bool changed = AssignPad(devices, m_player, slot);
    if (devices[m_player - 1].keyboard) {
        devices[m_player - 1].keyboard = false;
        changed = true;
    }
    return changed;
}

void LoadBindings(const Ini& ini, BindingSet* set)
{
    const std::string section = set->SectionName();
    if (!ini.FindSection(section))
        return;
    bool gamepad = set->device == DeviceKind::Gamepad;
    for (int i = 0; i < kActionCount; i++) {
        std::vector<std::string> values = ini.GetAll(section, kActionNames[i]);
        if (values.empty())
            continue;
        set->actions[i].clear();
        for (const std::string& v : values)
            for (const std::string& item : SplitList(v)) {
                Binding b;
                if (item != "None" && Binding::Parse(item, gamepad, &b))
                    set->Bind((Action)i, b);
            }
    }
}

void SaveBindings(const BindingSet& set, Ini* ini)
{
    const std::string section = set.SectionName();
    for (int i = 0; i < kActionCount; i++) {
        std::string v;
        for (const Binding& b : set.actions[i]) {
            if (!v.empty())
                v += ", ";
            v += b.ToString();
        }
        ini->Set(section, kActionNames[i], v.empty() ? "None" : v);
    }
}

void WriteEngineButtonMap(const BindingSet& set, Ini* settingsIni)
{
    std::string section = std::string("ButtonMap ") + (set.device == DeviceKind::Keyboard ? "Keyboard" : "Joystick") +
                          std::to_string(set.index);
    settingsIni->RemoveSection(section);
    for (int i = 0; i < kActionCount; i++)
        for (const Binding& b : set.actions[i]) {
            if (b.kind == Binding::Key) {
                if (set.device == DeviceKind::Keyboard && DikFromName(b.keyName.c_str()) >= 0)
                    settingsIni->Add(section, kActionNames[i], b.keyName);
            } else if (set.device == DeviceKind::Gamepad) {
                // Engine joystick button names: "0".."31" for buttons, "X Axis -" etc. for axis
                // directions (see input/EngineInput.h).
                const char* name = EngineJoyName(EngineJoyIndex(b));
                if (name)
                    settingsIni->Add(section, kActionNames[i], name);
            }
        }
}

void WriteAllEngineButtonMaps(const BindingSet* sets, int count, Ini* settingsIni)
{
    for (int i = 0; i < count; i++)
        WriteEngineButtonMap(sets[i], settingsIni);
}

void WritePlayerButtonMaps(const BindingSet keyboard[kMaxLocalPlayers], const BindingSet gamepad[kMaxLocalPlayers],
                           const PlayerDevices devices[kMaxLocalPlayers], Ini* settingsIni)
{
    for (int p = 0; p < kMaxLocalPlayers; p++) {
        BindingSet kb = keyboard[p];
        kb.device = DeviceKind::Keyboard;
        kb.index = p + 1;
        if (!devices[p].keyboard)
            kb.ClearAll();
        WriteEngineButtonMap(kb, settingsIni);
        BindingSet gp = gamepad[p];
        gp.device = DeviceKind::Gamepad;
        gp.index = p + 1;
        if (devices[p].pad == kPadNone)
            gp.ClearAll();
        WriteEngineButtonMap(gp, settingsIni);
    }
}

PadButton ApplyFaceMapping(PadButton pos, ControllerFamily family, FaceMapping mapping)
{
    if (mapping == FaceMapping::ByPosition)
        return pos;
    if (family != ControllerFamily::Nintendo && family != ControllerFamily::GameCube)
        return pos;
    if (pos != PadButton::South && pos != PadButton::East && pos != PadButton::West && pos != PadButton::North)
        return pos;
    // Label the binding means (Xbox position -> Xbox label), then find that label on this pad.
    FaceLabel wanted = FaceLabelFor(ControllerFamily::Xbox, pos);
    static const PadButton faces[4] = { PadButton::South, PadButton::East, PadButton::West, PadButton::North };
    for (PadButton f : faces)
        if (FaceLabelFor(family, f) == wanted)
            return f;
    return pos;
}

void BindingCapture::Begin(DeviceKind device)
{
    m_active = true;
    m_device = device;
}

bool BindingCapture::IsCancelKey(const char* keyName)
{
    return keyName && std::strcmp(keyName, "ESCAPE") == 0;
}

bool BindingCapture::OnKey(const char* keyName, Binding* out)
{
    if (m_active && IsCancelKey(keyName)) {
        m_active = false;
        return false;
    }
    if (!m_active || m_device != DeviceKind::Keyboard || !keyName)
        return false;
    m_active = false;
    return Binding::Parse(keyName, false, out);
}

bool BindingCapture::OnButton(PadButton b, Binding* out)
{
    if (!m_active || m_device != DeviceKind::Gamepad)
        return false;
    m_active = false;
    out->kind = Binding::Button;
    out->button = b;
    return true;
}

bool BindingCapture::OnAxis(PadAxis a, float value, Binding* out)
{
    if (!m_active || m_device != DeviceKind::Gamepad)
        return false;
    if (value > -0.6f && value < 0.6f)
        return false;
    m_active = false;
    if (a == PadAxis::LeftTrigger || a == PadAxis::RightTrigger) {
        out->kind = Binding::Button;
        out->button = a == PadAxis::LeftTrigger ? PadButton::LeftTrigger : PadButton::RightTrigger;
    } else {
        out->kind = value > 0.0f ? Binding::AxisPositive : Binding::AxisNegative;
        out->axis = a;
    }
    return true;
}

bool CaptureRelease::Update(bool capturing, bool anyDown)
{
    if (m_was && !capturing)
        m_hold = true;
    m_was = capturing;
    if (m_hold && !anyDown)
        m_hold = false;
    return m_hold;
}

} }
