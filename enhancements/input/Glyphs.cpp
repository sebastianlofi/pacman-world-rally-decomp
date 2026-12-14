#include "input/Glyphs.h"
#include "input/EngineInput.h"

#include <cctype>

#include <cstring>

namespace pmr { namespace enh {

namespace {

// Labels per family, one per PadButton in enum order:
// South, East, West, North, Back, Guide, Start, LeftStick, RightStick, LeftShoulder,
// RightShoulder, DpadUp, DpadDown, DpadLeft, DpadRight, Misc1, RightPaddle1, LeftPaddle1,
// RightPaddle2, LeftPaddle2, Touchpad, LeftTrigger, RightTrigger.
typedef const char* LabelRow[kPadButtonCount];

const LabelRow kXbox = { "A", "B", "X", "Y", "View", "Guide", "Menu", "LS", "RS", "LB", "RB",
    "Up", "Down", "Left", "Right", "Share", "P1", "P3", "P2", "P4", nullptr, "LT", "RT" };
const LabelRow kPlayStation = { "Cross", "Circle", "Square", "Triangle", "Create", "PS", "Options",
    "L3", "R3", "L1", "R1", "Up", "Down", "Left", "Right", "Mute", nullptr, nullptr, nullptr, nullptr,
    "Touchpad", "L2", "R2" };
const LabelRow kNintendo = { "B", "A", "Y", "X", "-", "Home", "+", "LS", "RS", "L", "R",
    "Up", "Down", "Left", "Right", "Capture", "SR", "SL", nullptr, nullptr, nullptr, "ZL", "ZR" };
const LabelRow kGameCube = { "A", "X", "B", "Y", nullptr, nullptr, "Start", nullptr, nullptr, nullptr, "Z",
    "Up", "Down", "Left", "Right", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "L", "R" };
const LabelRow kSteamController = { "A", "B", "X", "Y", "Back", "Steam", "Start", "Stick", "Right Pad",
    "LB", "RB", "Up", "Down", "Left", "Right", nullptr, "Right Grip", "Left Grip", nullptr, nullptr,
    nullptr, "LT", "RT" };
const LabelRow kSteamDeck = { "A", "B", "X", "Y", "View", "Steam", "Menu", "L3", "R3", "L1", "R1",
    "Up", "Down", "Left", "Right", "...", "R4", "L4", "R5", "L5", nullptr, "L2", "R2" };

const LabelRow& RowFor(ControllerFamily f)
{
    switch (f) {
    case ControllerFamily::PlayStation: return kPlayStation;
    case ControllerFamily::Nintendo: return kNintendo;
    case ControllerFamily::GameCube: return kGameCube;
    case ControllerFamily::SteamController: return kSteamController;
    case ControllerFamily::SteamDeck: return kSteamDeck;
    default: return kXbox;   // Xbox and generic pads
    }
}

// Art by label alone (no family): the PlayStation shapes. The PC pack textures exist in every PC
// install (Intrface.xpc: Cross, Square, R1; input/GLYPHS.md); the generated PlayStation set
// (input/GlyphGen.h) has all four shapes and the shoulders.
const ArtCandidate kArt[] = {
    { "Cross", "glyphs/ps_Cross", ArtOrigin::Generated },
    { "Cross", "Menu_control_button_X_PS2-nm-nc.btf", ArtOrigin::PcPack },
    { "Square", "glyphs/ps_Square", ArtOrigin::Generated },
    { "Square", "Menu_control_button_Sq_PS2-nm-nc.btf", ArtOrigin::PcPack },
    { "Circle", "glyphs/ps_Circle", ArtOrigin::Generated },
    { "Triangle", "glyphs/ps_Triangle", ArtOrigin::Generated },
    { "R1", "glyphs/ps_R1", ArtOrigin::Generated },
    { "R1", "Menu_control_button_R1_PS2-nm.btf", ArtOrigin::PcPack },
    { "L1", "glyphs/ps_L1", ArtOrigin::Generated },
    { "R2", "glyphs/ps_R2", ArtOrigin::Generated },
    { "L2", "glyphs/ps_L2", ArtOrigin::Generated },
};
const int kArtCount = (int)(sizeof(kArt) / sizeof(kArt[0]));

// Key cap labels (KeyCapLabel): DirectInput names whose cap text differs from the name. The
// numpad and the left / right modifiers carry a tag (KeyCapTag) next to the label.
struct KeyCap
{
    const char* dik;
    const char* label;
    const char* tag;
};
const KeyCap kKeyCaps[] = {
    { "ESCAPE", "ESC", "" }, { "BACK", "BKSP", "" }, { "RETURN", "ENTER", "" }, { "SPACE", "SPACE", "" },
    { "LCONTROL", "CTRL", "L" }, { "RCONTROL", "CTRL", "R" }, { "LSHIFT", "SHIFT", "L" }, { "RSHIFT", "SHIFT", "R" },
    { "LMENU", "ALT", "L" }, { "RMENU", "ALT", "R" }, { "LWIN", "WIN", "L" }, { "RWIN", "WIN", "R" },
    { "APPS", "MENU", "" }, { "CAPITAL", "CAPS", "" }, { "NUMLOCK", "NUM", "" }, { "SCROLL", "SCRL", "" },
    { "MINUS", "-", "" }, { "EQUALS", "=", "" }, { "LBRACKET", "[", "" }, { "RBRACKET", "]", "" },
    { "SEMICOLON", ";", "" }, { "APOSTROPHE", "'", "" }, { "GRAVE", "`", "" }, { "BACKSLASH", "\\", "" },
    { "COMMA", ",", "" }, { "PERIOD", ".", "" }, { "SLASH", "/", "" }, { "OEM_102", "<", "" },
    { "MULTIPLY", "*", "NUM" }, { "SUBTRACT", "-", "NUM" }, { "ADD", "+", "NUM" }, { "DECIMAL", ".", "NUM" },
    { "DIVIDE", "/", "NUM" }, { "NUMPADENTER", "ENTER", "NUM" }, { "NUMPADEQUALS", "=", "NUM" },
    { "NUMPADCOMMA", ",", "NUM" }, { "NUMPAD0", "0", "NUM" }, { "NUMPAD1", "1", "NUM" }, { "NUMPAD2", "2", "NUM" },
    { "NUMPAD3", "3", "NUM" }, { "NUMPAD4", "4", "NUM" }, { "NUMPAD5", "5", "NUM" }, { "NUMPAD6", "6", "NUM" },
    { "NUMPAD7", "7", "NUM" }, { "NUMPAD8", "8", "NUM" }, { "NUMPAD9", "9", "NUM" },
    { "SYSRQ", "PRINT", "" }, { "PAUSE", "PAUSE", "" }, { "PRIOR", "PGUP", "" }, { "NEXT", "PGDN", "" },
    { "INSERT", "INS", "" }, { "DELETE", "DEL", "" }, { "UP", "UP", "" }, { "DOWN", "DOWN", "" },
    { "LEFT", "LEFT", "" }, { "RIGHT", "RIGHT", "" }, { "VOLUMEDOWN", "VOL-", "" }, { "VOLUMEUP", "VOL+", "" },
    { "NOCONVERT", "NCONV", "" }, { "CONVERT", "CONV", "" }, { "ABNT_C1", "/", "" },
};

const char* FaceShape(const char* label)
{
    static const char* const shapes[] = { "Cross", "Circle", "Square", "Triangle" };
    for (const char* s : shapes)
        if (label && std::strcmp(label, s) == 0)
            return s;
    return nullptr;
}

} // namespace

const char* ButtonLabel(ControllerFamily family, ControllerVariant variant, PadButton button)
{
    int b = (int)button;
    if (b < 0 || b >= kPadButtonCount)
        return nullptr;
    if (family == ControllerFamily::PlayStation) {
        if (button == PadButton::Back)
            return variant == ControllerVariant::PS4 ? "Share" : (variant == ControllerVariant::PS3 ? "Select" : "Create");
        if (button == PadButton::Start && variant == ControllerVariant::PS3)
            return "Start";
    }
    // The second Steam Controller has the Steam Deck's controls (two sticks, L4/L5/R4/R5, View / Menu / "..."); the
    // first one's row names its stick click "Stick" and its right-pad click "Right Pad".
    if (family == ControllerFamily::SteamController && variant == ControllerVariant::SteamController2026) {
        // SDL 3.4.16 maps the left trackpad's click to the touchpad button (SDL_gamepad.c, SDL_IsJoystickSteamTriton:
        // "touchpad:b17" = SDL_hidapi_steam_triton.c SDL_GAMEPAD_BUTTON_TRITON_LEFT_TOUCHPAD).
        if (button == PadButton::Touchpad)
            return "Left Pad";
        return kSteamDeck[b];
    }
    if (family == ControllerFamily::Xbox && variant == ControllerVariant::Xbox360) {
        if (button == PadButton::Back)
            return "Back";
        if (button == PadButton::Start)
            return "Start";
    }
    return RowFor(family)[b];
}

const char* LabelText(FaceLabel label)
{
    static const char* const names[] = { nullptr, "A", "B", "X", "Y", "Cross", "Circle", "Square", "Triangle" };
    int i = (int)label;
    return (i >= 0 && i < (int)(sizeof(names) / sizeof(names[0]))) ? names[i] : nullptr;
}

FaceLabel FaceLabelFor(ControllerFamily family, PadButton button)
{
    if (button != PadButton::South && button != PadButton::East && button != PadButton::West && button != PadButton::North)
        return FaceLabel::Unknown;
    const char* t = RowFor(family)[(int)button];
    for (int i = 1; i <= (int)FaceLabel::Triangle; i++)
        if (t && std::strcmp(t, LabelText((FaceLabel)i)) == 0)
            return (FaceLabel)i;
    return FaceLabel::Unknown;
}

const char* GlyphFamilyKey(ControllerFamily f)
{
    switch (f) {
    case ControllerFamily::PlayStation: return "ps";
    case ControllerFamily::Nintendo: return "switch";
    case ControllerFamily::GameCube: return "gc";
    case ControllerFamily::SteamController:
    case ControllerFamily::SteamDeck: return "steam";
    case ControllerFamily::Keyboard: return "kb";
    default: return "xbox";   // Xbox and generic pads (Xbox-style labels)
    }
}

std::string GlyphFileLabel(const char* label)
{
    std::string out;
    if (!label)
        return out;
    if (std::strcmp(label, "+") == 0)
        return "Plus";
    if (std::strcmp(label, "-") == 0)
        return "Minus";
    if (std::strcmp(label, "...") == 0)
        return "More";
    for (const char* p = label; *p; p++)
        if (std::isalnum((unsigned char)*p))
            out += *p;
    return out;
}

const char* PadButtonLabel(ControllerFamily f, ControllerVariant v, PadButton physical, const FaceLabel* faceLabels)
{
    int i = (int)physical;
    if (faceLabels && i >= 0 && i < 4 && faceLabels[i] != FaceLabel::Unknown)
        return LabelText(faceLabels[i]);
    return ButtonLabel(f, v, physical);
}

std::string PadButtonGlyphName(ControllerFamily f, ControllerVariant v, PadButton physical, const FaceLabel* faceLabels)
{
    switch (physical) {
    case PadButton::DpadUp: return "glyphs/pad_DpadUp";
    case PadButton::DpadDown: return "glyphs/pad_DpadDown";
    case PadButton::DpadLeft: return "glyphs/pad_DpadLeft";
    case PadButton::DpadRight: return "glyphs/pad_DpadRight";
    default: break;
    }
    const char* label = PadButtonLabel(f, v, physical, faceLabels);
    if (!label)
        return std::string();
    // A PlayStation shape is drawn as the PlayStation glyph whatever family the pad reports.
    const char* fam = FaceShape(label) ? "ps" : GlyphFamilyKey(f);
    return std::string("glyphs/") + fam + "_" + GlyphFileLabel(label);
}

std::string PadGlyphName(ControllerFamily f, ControllerVariant v, const Binding& b, FaceMapping mapping, const FaceLabel* faceLabels)
{
    switch (b.kind) {
    case Binding::Button:
        return PadButtonGlyphName(f, v, ApplyFaceMapping(b.button, f, mapping), faceLabels);
    case Binding::AxisPositive:
    case Binding::AxisNegative: {
        bool pos = b.kind == Binding::AxisPositive;
        switch (b.axis) {
        case PadAxis::LeftX: return pos ? "glyphs/pad_LStick_Right" : "glyphs/pad_LStick_Left";
        case PadAxis::LeftY: return pos ? "glyphs/pad_LStick_Down" : "glyphs/pad_LStick_Up";
        case PadAxis::RightX: return pos ? "glyphs/pad_RStick_Right" : "glyphs/pad_RStick_Left";
        case PadAxis::RightY: return pos ? "glyphs/pad_RStick_Down" : "glyphs/pad_RStick_Up";
        case PadAxis::LeftTrigger: return PadButtonGlyphName(f, v, PadButton::LeftTrigger, faceLabels);
        case PadAxis::RightTrigger: return PadButtonGlyphName(f, v, PadButton::RightTrigger, faceLabels);
        default: return std::string();
        }
    }
    default:
        return std::string();
    }
}

std::string KeyGlyphName(const char* keyName)
{
    const char* name = DikName(DikFromName(keyName));
    return name ? std::string("glyphs/kb_") + name : std::string();
}

const char* KeyCapLabel(const char* dik)
{
    if (!dik)
        return nullptr;
    for (const KeyCap& k : kKeyCaps)
        if (std::strcmp(k.dik, dik) == 0)
            return k.label;
    return dik;   // letters, digits, F1-F15 and the rest print their name
}

const char* KeyCapTag(const char* dik)
{
    if (!dik)
        return "";
    for (const KeyCap& k : kKeyCaps)
        if (std::strcmp(k.dik, dik) == 0)
            return k.tag;
    return "";
}

static Glyph Resolve(const std::string& generated, const char* pcPack, const char* label, HasTextureFn has, void* user)
{
    Glyph g;
    g.label = label ? label : "?";
    if (!has)
        return g;
    if (!generated.empty() && has(generated.c_str(), user)) {
        g.source = GlyphSource::OriginalArt;
        g.texture = generated;
    } else if (pcPack && has(pcPack, user)) {
        g.source = GlyphSource::OriginalArt;
        g.texture = pcPack;
    }
    return g;
}

Glyph ResolvePadGlyph(ControllerFamily f, ControllerVariant v, const Binding& b, FaceMapping mapping, const FaceLabel* faceLabels,
                      HasTextureFn has, void* user)
{
    std::string name = PadGlyphName(f, v, b, mapping, faceLabels);
    const char* label = nullptr;
    if (b.kind == Binding::Button)
        label = PadButtonLabel(f, v, ApplyFaceMapping(b.button, f, mapping), faceLabels);
    std::string text = label ? label : b.ToString();
    // Without the generated set the PlayStation shapes still have the PC pack's art.
    ArtCandidate c[4];
    const char* pack = nullptr;
    int n = OriginalArtCandidates(text.c_str(), c, 4);
    for (int i = 0; i < n; i++)
        if (c[i].origin == ArtOrigin::PcPack)
            pack = c[i].texture;
    return Resolve(name, pack, text.c_str(), has, user);
}

Glyph ResolveKeyGlyph(const char* keyName, HasTextureFn has, void* user)
{
    const char* dik = DikName(DikFromName(keyName));
    return Resolve(KeyGlyphName(keyName), nullptr, dik ? KeyCapLabel(dik) : keyName, has, user);
}

int OriginalArtCandidates(const char* labelText, ArtCandidate* out, int max)
{
    int n = 0;
    if (!labelText)
        return 0;
    for (const ArtCandidate& e : kArt)
        if (std::strcmp(e.label, labelText) == 0 && n < max)
            out[n++] = e;
    return n;
}

const ArtCandidate* AllArtCandidates(int* count)
{
    if (count)
        *count = kArtCount;
    return kArt;
}

const char* OriginalArtTexture(const char* labelText)
{
    ArtCandidate c;
    return OriginalArtCandidates(labelText, &c, 1) ? c.texture : nullptr;
}

Glyph ResolveGlyph(const char* labelText, HasTextureFn hasTexture, void* user)
{
    Glyph g;
    g.label = labelText ? labelText : "?";
    if (!hasTexture || !labelText)
        return g;
    for (const ArtCandidate& e : kArt) {
        if (std::strcmp(e.label, labelText) == 0 && hasTexture(e.texture, user)) {
            g.source = GlyphSource::OriginalArt;
            g.texture = e.texture;
            break;
        }
    }
    return g;
}

} }
