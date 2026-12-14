#include "input/EngineInput.h"
#include "common/Ini.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace pmr { namespace enh {

namespace {

// DirectInput DIK codes with their names (DirectInput's DIK_ names without the prefix, the same
// spelling the engine's key table uses) and the USB HID usage (SDL_Scancode value) of the key.
struct KeyEntry
{
    uint8_t dik;
    uint16_t usb;
    const char* name;
};
const KeyEntry kKeys[] = {
    { 0x01, 41, "ESCAPE" }, { 0x02, 30, "1" }, { 0x03, 31, "2" }, { 0x04, 32, "3" }, { 0x05, 33, "4" },
    { 0x06, 34, "5" }, { 0x07, 35, "6" }, { 0x08, 36, "7" }, { 0x09, 37, "8" }, { 0x0A, 38, "9" },
    { 0x0B, 39, "0" }, { 0x0C, 45, "MINUS" }, { 0x0D, 46, "EQUALS" }, { 0x0E, 42, "BACK" },
    { 0x0F, 43, "TAB" }, { 0x10, 20, "Q" }, { 0x11, 26, "W" }, { 0x12, 8, "E" }, { 0x13, 21, "R" },
    { 0x14, 23, "T" }, { 0x15, 28, "Y" }, { 0x16, 24, "U" }, { 0x17, 12, "I" }, { 0x18, 18, "O" },
    { 0x19, 19, "P" }, { 0x1A, 47, "LBRACKET" }, { 0x1B, 48, "RBRACKET" }, { 0x1C, 40, "RETURN" },
    { 0x1D, 224, "LCONTROL" }, { 0x1E, 4, "A" }, { 0x1F, 22, "S" }, { 0x20, 7, "D" }, { 0x21, 9, "F" },
    { 0x22, 10, "G" }, { 0x23, 11, "H" }, { 0x24, 13, "J" }, { 0x25, 14, "K" }, { 0x26, 15, "L" },
    { 0x27, 51, "SEMICOLON" }, { 0x28, 52, "APOSTROPHE" }, { 0x29, 53, "GRAVE" }, { 0x2A, 225, "LSHIFT" },
    { 0x2B, 49, "BACKSLASH" }, { 0x2C, 29, "Z" }, { 0x2D, 27, "X" }, { 0x2E, 6, "C" }, { 0x2F, 25, "V" },
    { 0x30, 5, "B" }, { 0x31, 17, "N" }, { 0x32, 16, "M" }, { 0x33, 54, "COMMA" }, { 0x34, 55, "PERIOD" },
    { 0x35, 56, "SLASH" }, { 0x36, 229, "RSHIFT" }, { 0x37, 85, "MULTIPLY" }, { 0x38, 226, "LMENU" },
    { 0x39, 44, "SPACE" }, { 0x3A, 57, "CAPITAL" }, { 0x3B, 58, "F1" }, { 0x3C, 59, "F2" },
    { 0x3D, 60, "F3" }, { 0x3E, 61, "F4" }, { 0x3F, 62, "F5" }, { 0x40, 63, "F6" }, { 0x41, 64, "F7" },
    { 0x42, 65, "F8" }, { 0x43, 66, "F9" }, { 0x44, 67, "F10" }, { 0x45, 83, "NUMLOCK" },
    { 0x46, 71, "SCROLL" }, { 0x47, 95, "NUMPAD7" }, { 0x48, 96, "NUMPAD8" }, { 0x49, 97, "NUMPAD9" },
    { 0x4A, 86, "SUBTRACT" }, { 0x4B, 92, "NUMPAD4" }, { 0x4C, 93, "NUMPAD5" }, { 0x4D, 94, "NUMPAD6" },
    { 0x4E, 87, "ADD" }, { 0x4F, 89, "NUMPAD1" }, { 0x50, 90, "NUMPAD2" }, { 0x51, 91, "NUMPAD3" },
    { 0x52, 98, "NUMPAD0" }, { 0x53, 99, "DECIMAL" }, { 0x56, 100, "OEM_102" }, { 0x57, 68, "F11" },
    { 0x58, 69, "F12" }, { 0x64, 104, "F13" }, { 0x65, 105, "F14" }, { 0x66, 106, "F15" },
    { 0x70, 136, "KANA" }, { 0x73, 135, "ABNT_C1" }, { 0x79, 138, "CONVERT" }, { 0x7B, 139, "NOCONVERT" },
    { 0x7D, 137, "YEN" }, { 0x7E, 0, "ABNT_C2" }, { 0x8D, 103, "NUMPADEQUALS" }, { 0x90, 0, "PREVTRACK" },
    { 0x91, 0, "AT" }, { 0x92, 0, "COLON" }, { 0x93, 0, "UNDERLINE" }, { 0x94, 0, "KANJI" },
    { 0x95, 0, "STOP" }, { 0x96, 0, "AX" }, { 0x97, 0, "UNLABELED" }, { 0x99, 0, "NEXTTRACK" },
    { 0x9C, 88, "NUMPADENTER" }, { 0x9D, 228, "RCONTROL" }, { 0xA0, 127, "MUTE" },
    { 0xA1, 0, "CALCULATOR" }, { 0xA2, 0, "PLAYPAUSE" }, { 0xA4, 0, "MEDIASTOP" },
    { 0xAE, 129, "VOLUMEDOWN" }, { 0xB0, 128, "VOLUMEUP" }, { 0xB2, 0, "WEBHOME" },
    { 0xB3, 133, "NUMPADCOMMA" }, { 0xB5, 84, "DIVIDE" }, { 0xB7, 70, "SYSRQ" }, { 0xB8, 230, "RMENU" },
    { 0xC5, 72, "PAUSE" }, { 0xC7, 74, "HOME" }, { 0xC8, 82, "UP" }, { 0xC9, 75, "PRIOR" },
    { 0xCB, 80, "LEFT" }, { 0xCD, 79, "RIGHT" }, { 0xCF, 77, "END" }, { 0xD0, 81, "DOWN" },
    { 0xD1, 78, "NEXT" }, { 0xD2, 73, "INSERT" }, { 0xD3, 76, "DELETE" }, { 0xDB, 227, "LWIN" },
    { 0xDC, 231, "RWIN" }, { 0xDD, 101, "APPS" }, { 0xDE, 102, "POWER" }, { 0xDF, 0, "SLEEP" },
    { 0xE3, 0, "WAKE" }, { 0xE5, 0, "WEBSEARCH" }, { 0xE6, 0, "WEBFAVORITES" }, { 0xE7, 0, "WEBREFRESH" },
    { 0xE8, 0, "WEBSTOP" }, { 0xE9, 0, "WEBFORWARD" }, { 0xEA, 0, "WEBBACK" }, { 0xEB, 0, "MYCOMPUTER" },
    { 0xEC, 0, "MAIL" }, { 0xED, 0, "MEDIASELECT" },
};

// The engine's aliases (table at 0x0050B238), DirectInput's alternate DIK_ names.
struct Alias
{
    const char* name;
    uint8_t dik;
};
const Alias kAliases[] = {
    { "BACKSPACE", 0x0E }, { "NUMPADSTAR", 0x37 }, { "LALT", 0x38 }, { "CAPSLOCK", 0x3A },
    { "NUMPADMINUS", 0x4A }, { "NUMPADPLUS", 0x4E }, { "NUMPADPERIOD", 0x53 }, { "NUMPADSLASH", 0xB5 },
    { "RALT", 0xB8 }, { "UPARROW", 0xC8 }, { "PGUP", 0xC9 }, { "LEFTARROW", 0xCB },
    { "RIGHTARROW", 0xCD }, { "DOWNARROW", 0xD0 }, { "PGDN", 0xD1 },
};

const KeyEntry* FindDik(int dik)
{
    for (const KeyEntry& k : kKeys)
        if (k.dik == dik)
            return &k;
    return nullptr;
}

const char* const kAxisNames[8] = { "X Axis", "Y Axis", "Z Axis", "Rot X Axis", "Rot Y Axis", "Rot Z Axis", "Slider0", "Slider1" };
const char* const kPovDirs[4] = { "Up", "Right", "Down", "Left" };

int EngineAxisFor(PadAxis a)
{
    switch (a) {
    case PadAxis::LeftX: return kJoyX;
    case PadAxis::LeftY: return kJoyY;
    case PadAxis::RightX: return kJoyRotX;
    case PadAxis::RightY: return kJoyRotY;
    case PadAxis::LeftTrigger: return kJoySlider0;
    case PadAxis::RightTrigger: return kJoySlider1;
    default: return -1;
    }
}

int32_t StickToEngine(float v)
{
    if (v < -1.0f)
        v = -1.0f;
    if (v > 1.0f)
        v = 1.0f;
    return (int32_t)(v * (float)kEngineAxisRange + (v < 0.0f ? -0.5f : 0.5f));
}

} // namespace

int DikFromScancode(int usb)
{
    if (usb <= 0)
        return 0;
    for (const KeyEntry& k : kKeys)
        if (k.usb == usb)
            return k.dik;
    return 0;
}

int ScancodeFromDik(int dik)
{
    const KeyEntry* k = FindDik(dik);
    return k ? k->usb : 0;
}

const char* DikName(int dik)
{
    const KeyEntry* k = FindDik(dik);
    return k ? k->name : nullptr;
}

int DikFromName(const char* name)
{
    if (!name)
        return -1;
    for (const KeyEntry& k : kKeys)
        if (EqualsNoCase(name, k.name))
            return k.dik;
    for (const Alias& a : kAliases)
        if (EqualsNoCase(name, a.name))
            return a.dik;
    return -1;
}

void FillDIKeyboardState(const bool* down, int count, uint8_t out[256])
{
    std::memset(out, 0, 256);
    if (!down)
        return;
    for (const KeyEntry& k : kKeys)
        if (k.usb && k.usb < count && down[k.usb])
            out[k.dik] = 0x80;
}

void FillDIJoyState(const PadState& pad, FaceMapping mapping, DIJoyState* out)
{
    std::memset(out, 0, sizeof(*out));
    for (int i = 0; i < 4; i++)
        out->pov[i] = 0xFFFF;
    if (!pad.connected)
        return;
    for (int b = 0; b < kPadButtonCount && b < 32; b++) {
        // Logical button b (Xbox position) reads the physical button that carries its label.
        PadButton phys = ApplyFaceMapping((PadButton)b, pad.info.family, mapping);
        out->buttons[b] = pad.buttons[(int)phys] ? 0x80 : 0;
    }
    out->axes[kJoyX] = StickToEngine(pad.axes[(int)PadAxis::LeftX]);
    out->axes[kJoyY] = StickToEngine(pad.axes[(int)PadAxis::LeftY]);
    out->axes[kJoyRotX] = StickToEngine(pad.axes[(int)PadAxis::RightX]);
    out->axes[kJoyRotY] = StickToEngine(pad.axes[(int)PadAxis::RightY]);
    // Triggers rest at 0 (the centre of the engine's range), so "Slider -" never reads as held.
    out->axes[kJoySlider0] = StickToEngine(pad.axes[(int)PadAxis::LeftTrigger]);
    out->axes[kJoySlider1] = StickToEngine(pad.axes[(int)PadAxis::RightTrigger]);

    bool up = pad.buttons[(int)PadButton::DpadUp], down = pad.buttons[(int)PadButton::DpadDown];
    bool left = pad.buttons[(int)PadButton::DpadLeft], right = pad.buttons[(int)PadButton::DpadRight];
    if (up && down)
        up = down = false;
    if (left && right)
        left = right = false;
    int dx = right ? 1 : (left ? -1 : 0);
    int dy = up ? 1 : (down ? -1 : 0);
    if (dx || dy) {
        // Clockwise from up, in hundredths of a degree.
        static const uint32_t table[3][3] = {
            // dx = -1, 0, 1
            { 22500, 18000, 13500 },   // dy = -1 (down)
            { 27000, 0xFFFF, 9000 },   // dy = 0
            { 31500, 0, 4500 },        // dy = 1 (up)
        };
        out->pov[0] = table[dy + 1][dx + 1];
    }
}

int EngineKeyboardGroup(int player)
{
    return player >= 1 && player <= kMaxLocalPlayers ? player - 1 : -1;
}

int EnginePadGroup(int player)
{
    return player >= 1 && player <= kMaxLocalPlayers ? kMaxLocalPlayers + player - 1 : -1;
}

int ButtonMapGroupForSection(const char* section, bool enhanced)
{
    // ButtonMapSection_ skips the first 10 characters ("ButtonMap " as written; the engine's INI
    // reader passes "BUTTONMAP " upper-cased), then expects KEYBOARD<n> or JOYSTICK<n>.
    if (!section || std::strlen(section) <= 10)
        return -1;
    const char* s = section + 10;
    bool keyboard = EqualsNoCase(std::string(s, std::strlen(s) < 8 ? std::strlen(s) : 8), "KEYBOARD");
    bool joystick = !keyboard && EqualsNoCase(std::string(s, std::strlen(s) < 8 ? std::strlen(s) : 8), "JOYSTICK");
    if (!keyboard && !joystick)
        return -1;
    int idx = std::atoi(s + 8);
    if (keyboard) {
        int max = enhanced ? kMaxLocalPlayers : 2;
        return idx >= 1 && idx <= max ? (enhanced ? EngineKeyboardGroup(idx) : idx - 1) : -1;
    }
    if (idx < 1 || idx > 4)
        return -1;
    return enhanced ? EnginePadGroup(idx) : idx + 1;
}

int ButtonMapForDevice(int set, int deviceType, const char* name, bool enhanced)
{
    if (set < 0 || set >= kMaxLocalPlayers)
        return -1;
    if (deviceType == kEngineDeviceKeyboard) {
        if (enhanced)
            return EngineKeyboardGroup(set + 1);
        return set <= 1 ? set : -1;
    }
    if (deviceType != kEngineDeviceJoystick)
        return -1;
    if (enhanced)
        return EnginePadGroup(set + 1);
    std::string n = name ? name : "";
    if (n == "Logitech Cordless RumblePad 2 USB" || n == "Logitech RumblePad 2 USB")
        return 3;
    if (n == "Logitech MOMO Force USB")
        return 4;
    if (n == "Logitech Driving Force Pro USB" || n == "Logitech Driving Force USB")
        return 5;
    return 2;
}

int KeyboardInputSets(bool enhanced)
{
    return enhanced ? kMaxLocalPlayers : 2;
}

unsigned PadRouting::EngineMask() const
{
    unsigned m = 0;
    for (int p = 0; p < kMaxLocalPlayers; p++)
        if (slot[p] >= 0)
            m |= 1u << p;
    return m;
}

bool PadRouting::SamePads(const PadRouting& o) const
{
    for (int p = 0; p < kMaxLocalPlayers; p++)
        if (slot[p] != o.slot[p] || padId[p] != o.padId[p])
            return false;
    return true;
}

int PadRouting::PlayerOfSlot(int padSlot) const
{
    for (int p = 0; p < kMaxLocalPlayers; p++)
        if (slot[p] == padSlot && padSlot >= 0)
            return p + 1;
    return 0;
}

PadRouting RoutePads(const PlayerDevices devices[kMaxLocalPlayers], const PadState pads[kMaxLocalPlayers], const PadRouting* previous)
{
    bool connected[kMaxLocalPlayers];
    for (int i = 0; i < kMaxLocalPlayers; i++)
        connected[i] = pads[i].connected;
    PadRouting r;
    if (previous)
        for (int p = 0; p < kMaxLocalPlayers; p++)
            r.held[p] = previous->held[p];
    ResolvePadSlots(devices, connected, r.slot, r.held);
    for (int p = 0; p < kMaxLocalPlayers; p++)
        r.padId[p] = r.slot[p] >= 0 ? pads[r.slot[p]].id : 0;
    return r;
}

bool FillEnginePad(const PadRouting& routing, int enginePad, const PadState pads[kMaxLocalPlayers], FaceMapping mapping,
                   DIJoyState* out)
{
    int slot = enginePad >= 0 && enginePad < kMaxLocalPlayers ? routing.slot[enginePad] : -1;
    if (slot < 0 || !pads[slot].connected) {
        FillDIJoyState(PadState(), mapping, out);
        return false;
    }
    FillDIJoyState(pads[slot], mapping, out);
    return true;
}

int EngineJoyIndex(const Binding& b)
{
    switch (b.kind) {
    case Binding::Button:
        return (int)b.button < 32 ? (int)b.button : -1;
    case Binding::AxisPositive:
    case Binding::AxisNegative: {
        int a = EngineAxisFor(b.axis);
        if (a < 0)
            return -1;
        return (b.kind == Binding::AxisPositive ? 0x20 : 0x28) + a;
    }
    default:
        return -1;
    }
}

const char* EngineJoyName(int index)
{
    static char names[64][20];
    static bool built = false;
    if (!built) {
        for (int i = 0; i < 32; i++)
            std::snprintf(names[i], sizeof(names[i]), "%d", i);
        for (int i = 0; i < 8; i++) {
            std::snprintf(names[0x20 + i], sizeof(names[0]), "%s +", kAxisNames[i]);
            std::snprintf(names[0x28 + i], sizeof(names[0]), "%s -", kAxisNames[i]);
        }
        for (int d = 0; d < 4; d++)
            for (int p = 0; p < 4; p++)
                std::snprintf(names[0x30 + d * 4 + p], sizeof(names[0]), "POV%d %s", p, kPovDirs[d]);
        built = true;
    }
    return (index >= 0 && index < 64) ? names[index] : nullptr;
}

bool EngineJoyIndexFromName(const char* name, int* out)
{
    if (!name)
        return false;
    for (int i = 0; i < 64; i++)
        if (EqualsNoCase(name, EngineJoyName(i))) {
            *out = i;
            return true;
        }
    return false;
}

} }
