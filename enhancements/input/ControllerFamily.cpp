#include "input/ControllerFamily.h"
#include "input/PadButton.h"

#include <cctype>
#include <cstdio>
#include <cstring>

namespace pmr { namespace enh {

static bool EqNoCase(const char* a, const char* b)
{
    for (; *a && *b; a++, b++)
        if (std::tolower((unsigned char)*a) != std::tolower((unsigned char)*b))
            return false;
    return *a == *b;
}

// ---- PadButton names (declared in PadButton.h) ----
static const char* const kButtonNames[kPadButtonCount] = {
    "South", "East", "West", "North", "Back", "Guide", "Start", "LeftStick", "RightStick",
    "LeftShoulder", "RightShoulder", "DpadUp", "DpadDown", "DpadLeft", "DpadRight", "Misc1",
    "RightPaddle1", "LeftPaddle1", "RightPaddle2", "LeftPaddle2", "Touchpad",
    "LeftTrigger", "RightTrigger",
};
static const char* const kAxisNames[kPadAxisCount] = {
    "LeftStickX", "LeftStickY", "RightStickX", "RightStickY", "LeftTriggerAxis", "RightTriggerAxis",
};

const char* PadButtonName(PadButton b)
{
    int i = (int)b;
    return (i >= 0 && i < kPadButtonCount) ? kButtonNames[i] : nullptr;
}

const char* PadAxisName(PadAxis a)
{
    int i = (int)a;
    return (i >= 0 && i < kPadAxisCount) ? kAxisNames[i] : nullptr;
}

bool PadButtonFromName(const char* name, PadButton* out)
{
    for (int i = 0; i < kPadButtonCount; i++)
        if (EqNoCase(name, kButtonNames[i])) {
            *out = (PadButton)i;
            return true;
        }
    return false;
}

bool PadAxisFromName(const char* name, PadAxis* out)
{
    for (int i = 0; i < kPadAxisCount; i++)
        if (EqNoCase(name, kAxisNames[i])) {
            *out = (PadAxis)i;
            return true;
        }
    return false;
}

// ---- families ----
ControllerInfo FamilyFromSdlType(SdlGamepadType t)
{
    ControllerInfo c;
    switch (t) {
    case SdlGamepadType::Xbox360: c.family = ControllerFamily::Xbox; c.variant = ControllerVariant::Xbox360; break;
    case SdlGamepadType::XboxOne: c.family = ControllerFamily::Xbox; c.variant = ControllerVariant::XboxOne; break;
    case SdlGamepadType::PS3: c.family = ControllerFamily::PlayStation; c.variant = ControllerVariant::PS3; break;
    case SdlGamepadType::PS4: c.family = ControllerFamily::PlayStation; c.variant = ControllerVariant::PS4; break;
    case SdlGamepadType::PS5: c.family = ControllerFamily::PlayStation; c.variant = ControllerVariant::PS5; break;
    case SdlGamepadType::NintendoSwitchPro: c.family = ControllerFamily::Nintendo; c.variant = ControllerVariant::SwitchPro; break;
    case SdlGamepadType::NintendoSwitchJoyConPair: c.family = ControllerFamily::Nintendo; c.variant = ControllerVariant::JoyConPair; break;
    case SdlGamepadType::NintendoSwitchJoyConLeft: c.family = ControllerFamily::Nintendo; c.variant = ControllerVariant::JoyConLeft; break;
    case SdlGamepadType::NintendoSwitchJoyConRight: c.family = ControllerFamily::Nintendo; c.variant = ControllerVariant::JoyConRight; break;
    case SdlGamepadType::GameCube: c.family = ControllerFamily::GameCube; break;
    case SdlGamepadType::Steam: c.family = ControllerFamily::SteamController; break;
    default: break;
    }
    return c;
}

ControllerInfo FamilyFromIds(uint16_t vendor, uint16_t product)
{
    ControllerInfo c;
    switch (vendor) {
    case kVendorMicrosoft:
        c.family = ControllerFamily::Xbox;
        break;
    case kVendorSony:
        c.family = ControllerFamily::PlayStation;
        break;
    case kVendorNintendo:
        // 0x0337 is the official GameCube controller adapter for Wii U / Switch.
        c.family = product == 0x0337 ? ControllerFamily::GameCube : ControllerFamily::Nintendo;
        break;
    case kVendorValve:
        // ControllerFamily.h: 0x1205 Steam Deck, 0x1302-0x1305 the second Steam Controller, the other Valve ids the
        // first Steam Controller (0x1102 wired, 0x1142 its wireless receiver, Bluetooth, prototypes).
        // Steam Input's virtual gamepad (0x11FF) is no Steam controller: it is an Xbox 360-style pad, and the
        // controller behind it is unknown.
        if (product == kProductSteamVirtualGamepad) {
            c.family = ControllerFamily::Xbox;
            c.variant = ControllerVariant::Xbox360;
        } else if (product == kProductSteamDeck)
            c.family = ControllerFamily::SteamDeck;
        else {
            c.family = ControllerFamily::SteamController;
            if (IsSteamController2026Product(product))
                c.variant = ControllerVariant::SteamController2026;
        }
        break;
    default:
        break;
    }
    return c;
}

ControllerInfo DetectController(SdlGamepadType type, uint16_t vendor, uint16_t product, uint64_t steamHandle)
{
    // Valve hardware first: SDL reports Steam Controller / Deck as Standard, Xbox-like or Steam types,
    // but their labels and grips differ. Not Steam Input's virtual gamepad: SDL's type, else its Xbox layout.
    if (vendor == kVendorValve && product != kProductSteamVirtualGamepad)
        return FamilyFromIds(vendor, product);
    ControllerInfo c = FamilyFromSdlType(type);
    if (c.family != ControllerFamily::Generic)
        return c;
    (void)steamHandle;   // Steam Input virtual pads keep their real vendor ids in SDL3
    return FamilyFromIds(vendor, product);
}

static const char* const kFamilyNames[(int)ControllerFamily::Count] = {
    "Generic", "Xbox", "PlayStation", "Nintendo", "GameCube", "SteamController", "SteamDeck", "Keyboard",
};

const char* ControllerFamilyName(ControllerFamily f)
{
    int i = (int)f;
    return (i >= 0 && i < (int)ControllerFamily::Count) ? kFamilyNames[i] : "Generic";
}

bool ControllerFamilyFromName(const char* name, ControllerFamily* out)
{
    for (int i = 0; i < (int)ControllerFamily::Count; i++)
        if (EqNoCase(name, kFamilyNames[i])) {
            *out = (ControllerFamily)i;
            return true;
        }
    return false;
}

const char* ControllerVariantName(ControllerVariant v)
{
    static const char* const names[] = {
        "None", "Xbox360", "XboxOne", "PS3", "PS4", "PS5", "SwitchPro", "JoyConPair", "JoyConLeft", "JoyConRight",
        "SteamController2026",
    };
    int i = (int)v;
    return (i >= 0 && i < (int)(sizeof(names) / sizeof(names[0]))) ? names[i] : "None";
}

bool IsRawPadBehindSteamInput(const PadIdentity& raw, const PadIdentity& steamVirtual)
{
    return raw.steamHandle == 0 && steamVirtual.steamHandle != 0 && raw.vendor == steamVirtual.vendor &&
           raw.product == steamVirtual.product && raw.vendor != 0;
}

bool IsPlatformTwinOfHidapiPad(const PadIdentity& platformPad, const PadIdentity& hidapiPad)
{
    if (!hidapiPad.hidapi || hidapiPad.steamHandle != 0 || hidapiPad.vendor != kVendorValve ||
        hidapiPad.product == kProductSteamVirtualGamepad)
        return false;
    if (platformPad.hidapi || platformPad.steamHandle != 0)
        return false;
    return (platformPad.vendor == kVendorValve && platformPad.product == hidapiPad.product) || platformPad.steamNamed;
}

bool LooksLikeSteamControllerName(const char* name)
{
    return name && (std::strstr(name, "Steam Controller") || std::strstr(name, "Steam Ctrl"));
}

bool WantSteamHidapiHints(const char* hidapiMaster)
{
    if (!hidapiMaster || !*hidapiMaster)
        return true;   // unset: SDL's default, HIDAPI on (desktop)
    // SDL_GetStringBoolean: "0" / "false" (any case) is off, anything else on.
    return !(std::strcmp(hidapiMaster, "0") == 0 || EqNoCase(hidapiMaster, "false"));
}

const char* SteamHidapiHintValue(const char* hidapiMaster, bool macOS)
{
    if (macOS)
        return "0";
    return WantSteamHidapiHints(hidapiMaster) ? "1" : nullptr;
}

std::string FormatPadReport(const PadReport& r)
{
    char buf[512];
    char slot[16] = "";
    if (r.slot >= 1)
        std::snprintf(slot, sizeof slot, " slot %d", r.slot);
    int n = std::snprintf(buf, sizeof buf, "pad%s %s: \"%s\" %04X:%04X", slot, r.event, r.name ? r.name : "?", r.vendor,
                          r.product);
    std::string out(buf, n > 0 ? (size_t)n < sizeof buf ? (size_t)n : sizeof buf - 1 : 0);
    out += " sdl-type ";
    out += r.sdlType ? r.sdlType : "none";
    out += r.mapping ? " mapping yes" : " mapping no";
    if (r.driver) {
        out += " driver ";
        out += r.driver;
    }
    if (r.sdlType) {
        out += " family ";
        out += ControllerFamilyName(r.info.family);
        out += " variant ";
        out += ControllerVariantName(r.info.variant);
    }
    if (r.face) {
        out += " face ";
        out += r.face;
    }
    if (r.sdlType)
        out += r.steamHandle ? " steam-input yes" : " steam-input no";
    if (r.note) {
        out += " (";
        out += r.note;
        out += ")";
    }
    return out;
}

} }
