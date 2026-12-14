#include "game/ControlsScreen.h"

#include "input/EngineInput.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace pmr { namespace enh { namespace controls {

int DeviceView::PlayerOfSlot(int slot) const
{
    for (int p = 0; p < kMaxLocalPlayers; p++)
        if (routed[p] == slot && slot >= 0)
            return p + 1;
    return 0;
}

bool NavFromKey(const char* k, Nav* out)
{
    if (!k)
        return false;
    struct Map { const char* key; Nav nav; };
    static const Map kMap[] = {
        { "UP", Nav::Up }, { "DOWN", Nav::Down }, { "LEFT", Nav::Left }, { "RIGHT", Nav::Right },
        { "RETURN", Nav::Confirm }, { "NUMPADENTER", Nav::Confirm }, { "SPACE", Nav::Confirm },
        { "ESCAPE", Nav::Back }, { "BACK", Nav::Back }, { "DELETE", Nav::Clear }, { "R", Nav::Reset },
        { "Q", Nav::PrevPlayer }, { "PRIOR", Nav::PrevPlayer }, { "E", Nav::NextPlayer }, { "NEXT", Nav::NextPlayer },
        { "TAB", Nav::NextPlayer },
    };
    for (const Map& m : kMap)
        if (std::strcmp(k, m.key) == 0) {
            *out = m.nav;
            return true;
        }
    return false;
}

bool NavFromPadButton(PadButton b, Nav* out)
{
    switch (b) {
    case PadButton::DpadUp: *out = Nav::Up; return true;
    case PadButton::DpadDown: *out = Nav::Down; return true;
    case PadButton::DpadLeft: *out = Nav::Left; return true;
    case PadButton::DpadRight: *out = Nav::Right; return true;
    case PadButton::South:
    case PadButton::Start: *out = Nav::Confirm; return true;
    case PadButton::East:
    case PadButton::Back: *out = Nav::Back; return true;
    case PadButton::North: *out = Nav::Clear; return true;
    case PadButton::West: *out = Nav::Reset; return true;
    case PadButton::LeftShoulder: *out = Nav::PrevPlayer; return true;
    case PadButton::RightShoulder: *out = Nav::NextPlayer; return true;
    default: return false;
    }
}

int TableItemOfAction(int action)
{
    return action < kFirstMenuAction ? action + 1 : action + 2;
}

int ActionOfTableItem(int item)
{
    if (item <= 0 || item == kFirstMenuAction + 1 || item >= kTableItems)
        return -1;
    return item <= kFirstMenuAction ? item - 1 : item - 2;
}

const char* ActionLabel(Action a)
{
    static const char* const kLabels[kActionCount] = {
        "ACCELERATE", "REVERSE", "STEER LEFT", "STEER RIGHT", "HOP / POWERSLIDE", "FIRE WEAPON", "THROW WEAPON",
        "DROP WEAPON", "GUARDIAN", "POWER PELLET", "PAUSE", "MENU UP", "MENU DOWN", "MENU LEFT", "MENU RIGHT",
        "MENU ACCEPT", "MENU BACK", "PAUSE MENU ACCEPT", "PAUSE MENU EXIT",
    };
    int i = (int)a;
    return i >= 0 && i < kActionCount ? kLabels[i] : "";
}

namespace {
std::string PadName(const PadView& p, int slot)
{
    std::string n = SanitizeOverlayText(p.name);
    while (!n.empty() && n.back() == ' ')
        n.pop_back();
    return n.empty() ? "CONTROLLER " + std::to_string(slot + 1) : n;
}
}

std::vector<ControllerChoice> ControllerChoices(int player, const EnhancedSettings& s, const DeviceView& dv)
{
    std::vector<ControllerChoice> out;
    const PlayerDevices& d = s.devices[player];
    ControllerChoice any;
    any.pad = kPadAuto;
    any.label = "ANY CONTROLLER";
    if (d.pad == kPadAuto && dv.routed[player] >= 0)
        any.label += ": " + PadName(dv.pads[dv.routed[player]], dv.routed[player]);
    out.push_back(any);
    ControllerChoice none;
    none.pad = kPadNone;
    none.label = "NONE";
    out.push_back(none);
    for (int slot = 0; slot < kMaxLocalPlayers; slot++) {
        const bool own = d.pad == slot + 1;
        if (!dv.pads[slot].connected && !own)
            continue;
        ControllerChoice c;
        c.pad = slot + 1;
        c.label = PadName(dv.pads[slot], slot);
        if (!dv.pads[slot].connected)
            c.label += " (NOT CONNECTED)";
        const int user = dv.PlayerOfSlot(slot);
        if (user && user != player + 1)
            c.label += " (PLAYER " + std::to_string(user) + ")";
        out.push_back(c);
    }
    return out;
}

// ---- the model -------------------------------------------------------------------------------------------------

ControlsScreen& Screen()
{
    static ControlsScreen s;
    return s;
}

void ControlsScreen::Open(uint64_t)
{
    m_open = true;
    m_hold = true;   // the key that opened the screen (Enter) is still down
    m_listen = Listen::None;
    m_confirmReset = false;
    m_row = kRowTabs;
    m_first = 0;
    m_changes = Changes();
    m_event = "opened";
}

void ControlsScreen::Close()
{
    m_open = false;
    m_hold = true;   // the key that closed it (Escape) must not also go back a page in the menu
    m_listen = Listen::None;
    m_confirmReset = false;
    m_event = "closed";
}

void ControlsScreen::SetPlayer(int p)
{
    m_player = (p % kMaxLocalPlayers + kMaxLocalPlayers) % kMaxLocalPlayers;
    m_listen = Listen::None;
    m_confirmReset = false;
}

void ControlsScreen::SetCapacity(int items)
{
    m_capacity = std::max(1, std::min(items, kTableItems));
    EnsureVisible();
}

float ControlsScreen::ListenLeft(uint64_t nowMs) const
{
    if (m_listen == Listen::None)
        return 0.0f;
    const uint64_t e = nowMs > m_listenStart ? nowMs - m_listenStart : 0;
    return e >= kListenTimeoutMs ? 0.0f : 1.0f - (float)e / (float)kListenTimeoutMs;
}

void ControlsScreen::StartListen(Listen kind, uint64_t nowMs)
{
    m_listen = kind;
    m_listenStart = nowMs;
    m_event = kind == Listen::Device ? "waiting for a device" : "waiting for a binding";
}

void ControlsScreen::StopListen(const char* why)
{
    m_listen = Listen::None;
    m_event = why;
}

void ControlsScreen::Update(uint64_t nowMs)
{
    if (m_listen != Listen::None && nowMs >= m_listenStart + kListenTimeoutMs)
        StopListen("timed out");
}

void ControlsScreen::EnsureVisible()
{
    if (m_row < kRowFirstAction) {
        m_first = 0;
        return;
    }
    const int item = TableItemOfAction(m_row - kRowFirstAction);
    const bool header = ActionOfTableItem(item - 1) < 0;   // the first action of its group: show the header too
    const int top = header ? item - 1 : item;
    if (top < m_first)
        m_first = top;
    if (item >= m_first + m_capacity)
        m_first = item - m_capacity + 1;
    m_first = std::max(0, std::min(m_first, kTableItems - m_capacity));
}

void ControlsScreen::Move(int delta)
{
    m_row = std::max(0, std::min(kRowCount - 1, m_row + delta));
    EnsureVisible();
}

BindingSet& ControlsScreen::Set(EnhancedSettings* s) const
{
    return m_col == Column::Keyboard ? s->keyboard[m_player] : s->gamepad[m_player];
}

void ControlsScreen::Bind(EnhancedSettings* s, const Binding& b)
{
    const Action a = (Action)(m_row - kRowFirstAction);
    BindingSet& set = Set(s);
    set.Clear(a);   // Confirm replaces the action's bindings for this device
    set.Bind(a, b);
    m_changes.bindings = true;
    StopListen("bound");
    m_event = std::string("bound ") + ActionLabel(a) + (m_col == Column::Keyboard ? " keyboard " : " controller ") + b.ToString();
}

void ControlsScreen::OnNav(Nav n, uint64_t nowMs, EnhancedSettings* s, const DeviceView& dv)
{
    if (!m_open)
        return;
    if (m_listen != Listen::None) {
        if (n == Nav::Back)
            StopListen("cancelled");
        return;
    }
    if (m_confirmReset) {
        if (n == Nav::Confirm) {
            ResetBindings(s, m_player + 1, DeviceKind::Keyboard);
            ResetBindings(s, m_player + 1, DeviceKind::Gamepad);
            m_changes.bindings = true;
            m_confirmReset = false;
            m_event = "reset player " + std::to_string(m_player + 1);
        } else if (n == Nav::Back) {
            m_confirmReset = false;
            m_event = "reset cancelled";
        }
        return;
    }
    PlayerDevices& d = s->devices[m_player];
    auto stepController = [&](int delta) {
        std::vector<ControllerChoice> choices = ControllerChoices(m_player, *s, dv);
        int i = 0;
        for (int k = 0; k < (int)choices.size(); k++)
            if (choices[k].pad == d.pad)
                i = k;
        const int next = choices[(i + delta + (int)choices.size()) % (int)choices.size()].pad;
        if (next >= 1)
            AssignPad(s->devices, m_player + 1, next);
        else
            d.pad = next;
        m_changes.devices = true;
        m_event = "controller " + PadAssignName(next);
    };
    switch (n) {
    case Nav::PrevPlayer: SetPlayer(m_player - 1); return;
    case Nav::NextPlayer: SetPlayer(m_player + 1); return;
    case Nav::Up: Move(-1); return;
    case Nav::Down: Move(1); return;
    case Nav::Left:
    case Nav::Right: {
        const int delta = n == Nav::Left ? -1 : 1;
        if (m_row == kRowTabs)
            SetPlayer(m_player + delta);
        else if (m_row == kRowKeyboard) {
            if (SetPlayerKeyboard(s, m_player + 1, !d.keyboard))
                m_changes.bindings = true;   // turned on with nothing bound: the player's keyboard layout
            m_changes.devices = true;
            m_event = d.keyboard ? "keyboard on" : "keyboard off";
        } else if (m_row == kRowController)
            stepController(delta);
        else if (m_row >= kRowFirstAction)
            m_col = n == Nav::Left ? Column::Keyboard : Column::Controller;
        return;
    }
    case Nav::Confirm:
        if (m_row == kRowTabs)
            Move(1);
        else if (m_row == kRowKeyboard) {
            if (SetPlayerKeyboard(s, m_player + 1, !d.keyboard))
                m_changes.bindings = true;   // turned on with nothing bound: the player's keyboard layout
            m_changes.devices = true;
            m_event = d.keyboard ? "keyboard on" : "keyboard off";
        } else if (m_row == kRowController)
            stepController(1);
        else if (m_row == kRowDetect)
            StartListen(Listen::Device, nowMs);
        else
            StartListen(Listen::Binding, nowMs);
        return;
    case Nav::Clear:
        if (m_row >= kRowFirstAction) {
            Set(s).Clear((Action)(m_row - kRowFirstAction));
            m_changes.bindings = true;
            m_event = std::string("cleared ") + ActionLabel((Action)(m_row - kRowFirstAction));
        }
        return;
    case Nav::Reset:
        m_confirmReset = true;
        m_event = "reset asked";
        return;
    case Nav::Back:
        Close();
        return;
    }
}

bool ControlsScreen::OnKey(const char* dikName, uint64_t, EnhancedSettings* s)
{
    if (!m_open || m_listen == Listen::None || !dikName)
        return false;
    if (BindingCapture::IsCancelKey(dikName)) {
        StopListen("cancelled");
        return true;
    }
    if (m_listen == Listen::Device) {
        if (SetPlayerKeyboard(s, m_player + 1, true))
            m_changes.bindings = true;
        m_changes.devices = true;
        StopListen("keyboard assigned");
        return true;
    }
    if (m_col != Column::Keyboard)
        return true;   // a controller button is awaited: other keys do nothing
    Binding b;
    if (Binding::Parse(dikName, false, &b))
        Bind(s, b);
    return true;
}

bool ControlsScreen::OnPadButton(int slot, PadButton button, uint64_t, EnhancedSettings* s)
{
    if (!m_open || m_listen == Listen::None)
        return false;
    if (m_listen == Listen::Device) {
        AssignPad(s->devices, m_player + 1, slot + 1);
        m_changes.devices = true;
        StopListen("controller assigned");
        m_event += " (slot " + std::to_string(slot + 1) + ")";
        return true;
    }
    if (m_col == Column::Keyboard) {
        if (button == PadButton::Start || button == PadButton::Back)
            StopListen("cancelled");
        return true;
    }
    Binding b;
    b.kind = Binding::Button;
    b.button = button;
    Bind(s, b);
    return true;
}

bool ControlsScreen::OnPadAxis(int slot, PadAxis axis, float value, uint64_t, EnhancedSettings* s)
{
    if (!m_open || m_listen != Listen::Binding || m_col != Column::Controller)
        return false;
    (void)slot;
    BindingCapture c;
    c.Begin(DeviceKind::Gamepad);
    Binding b;
    if (!c.OnAxis(axis, value, &b))
        return false;
    Bind(s, b);
    return true;
}

Changes ControlsScreen::TakeChanges()
{
    Changes c = m_changes;
    m_changes = Changes();
    return c;
}

std::string ControlsScreen::DuplicateNote(const EnhancedSettings& s) const
{
    if (m_row < kRowFirstAction)
        return std::string();
    const int a = m_row - kRowFirstAction;
    const BindingSet& set = m_col == Column::Keyboard ? s.keyboard[m_player] : s.gamepad[m_player];
    const int lo = a < kFirstMenuAction ? 0 : kFirstMenuAction, hi = a < kFirstMenuAction ? kFirstMenuAction : kActionCount;
    std::string names;
    for (int o = lo; o < hi; o++) {
        if (o == a)
            continue;
        bool shared = false;
        for (const Binding& b : set.actions[a])
            for (const Binding& c : set.actions[o])
                shared |= b == c;
        if (shared)
            names += (names.empty() ? "" : ", ") + std::string(ActionLabel((Action)o));
    }
    return names.empty() ? names : "ALSO USED BY " + names;
}

// ---- glyphs ------------------------------------------------------------------------------------------------------

namespace {
std::string StripPrefix(const std::string& n)
{
    return n.compare(0, 7, "glyphs/") == 0 ? n.substr(7) : n;
}

float AspectOf(const GlyphAtlas* atlas, const std::string& name)
{
    const GlyphAtlasRect* r = atlas ? atlas->Find(name.c_str()) : nullptr;
    return r && r->h > 0 ? (float)r->w / (float)r->h : 1.0f;
}

bool InAtlas(const GlyphAtlas* atlas, const std::string& name)
{
    return atlas && atlas->HasImage() && !name.empty() && atlas->Find(name.c_str()) != nullptr;
}

const char* AxisLabel(PadAxis a, bool positive)
{
    switch (a) {
    case PadAxis::LeftX: return positive ? "LS RIGHT" : "LS LEFT";
    case PadAxis::LeftY: return positive ? "LS DOWN" : "LS UP";
    case PadAxis::RightX: return positive ? "RS RIGHT" : "RS LEFT";
    case PadAxis::RightY: return positive ? "RS DOWN" : "RS UP";
    case PadAxis::LeftTrigger: return "LT";
    case PadAxis::RightTrigger: return "RT";
    default: return "?";
    }
}
}

BindingGlyph KeyBindingGlyph(const Binding& b, const GlyphAtlas* atlas)
{
    BindingGlyph g;
    const char* dik = DikName(DikFromName(b.keyName.c_str()));
    const char* label = dik ? KeyCapLabel(dik) : b.keyName.c_str();
    const char* tag = dik ? KeyCapTag(dik) : "";
    g.label = std::string(tag && *tag ? std::string(tag) + " " : std::string()) + (label ? label : "");
    const std::string name = StripPrefix(KeyGlyphName(b.keyName.c_str()));
    if (InAtlas(atlas, name)) {
        g.image = name;
        g.aspect = AspectOf(atlas, name);
    }
    return g;
}

BindingGlyph PadBindingGlyph(const Binding& b, const PadView& pad, FaceMapping mapping, const GlyphAtlas* atlas)
{
    BindingGlyph g;
    const ControllerFamily f = pad.info.family;
    if (b.kind == Binding::Button) {
        const char* l = PadButtonLabel(f, pad.info.variant, ApplyFaceMapping(b.button, f, mapping), pad.faceLabels);
        g.label = l ? l : PadButtonName(b.button);
    } else if (b.kind == Binding::AxisPositive || b.kind == Binding::AxisNegative)
        g.label = AxisLabel(b.axis, b.kind == Binding::AxisPositive);
    const std::string name = StripPrefix(PadGlyphName(f, pad.info.variant, b, mapping, pad.faceLabels));
    if (InAtlas(atlas, name)) {
        g.image = name;
        g.aspect = AspectOf(atlas, name);
    }
    return g;
}

// ---- layout ------------------------------------------------------------------------------------------------------

namespace {
// The game's front-end colours: gold / orange accents on deep blue.
const OverlayColor kGold(255, 214, 58), kOrange(240, 132, 16), kCream(255, 246, 214), kDark(40, 20, 0);
const OverlayColor kDim(0, 0, 0, 150);
const OverlayColor kPanelTop(18, 24, 66, 238), kPanelBottom(6, 8, 30, 238);
const OverlayColor kCard(36, 46, 104, 230), kCardSel(255, 214, 58), kCardSelBottom(240, 150, 30);
const OverlayColor kSection(24, 32, 82, 220), kRow(255, 255, 255, 12), kRowSel(255, 190, 40, 60);
const OverlayColor kCell(10, 14, 44, 200), kMuted(172, 180, 222), kFaint(110, 116, 150), kGreen(90, 226, 110);
const OverlayColor kAmber(255, 176, 40), kKeyCap(70, 78, 120), kKeyCapTop(96, 106, 160);

PadView GenericPad()
{
    PadView p;
    p.info.family = ControllerFamily::Xbox;
    return p;
}

struct Painter
{
    OverlayCanvas* c;
    const GlyphAtlas* atlas;
    float u;
    // One binding as an image or a text key cap, left-aligned at x, vertically centred in [y, y + h). Returns its width.
    float Glyph(float x, float y, float h, const BindingGlyph& g, OverlayColor tint, bool measureOnly = false)
    {
        if (!g.image.empty()) {
            const float w = h * g.aspect;
            if (!measureOnly)
                c->Image(OverlayRect(x, y, w, h), g.image, tint);
            return w;
        }
        const float ts = h * 0.45f;
        const float w = std::max(h, c->TextWidth(g.label, ts) + 2 * 3 * u);
        if (!measureOnly) {
            c->Rect(OverlayRect(x, y, w, h), 3 * u, kKeyCapTop.WithAlpha((unsigned char)(tint.a * 0.9f)), kKeyCap.WithAlpha(tint.a));
            c->Text(x + w * 0.5f, y + (h - ts) * 0.5f, ts, g.label, kCream.WithAlpha(tint.a), OverlayAlign::Center);
        }
        return w;
    }
    void KeyboardIcon(float x, float y, float h, OverlayColor col)
    {
        const float w = h * 1.6f;
        c->Rect(OverlayRect(x, y, w, h), h * 0.18f, col);
        const float k = h * 0.16f, g = h * 0.08f;
        for (int row = 0; row < 3; row++)
            for (int i = 0; i < 5; i++) {
                const float kx = x + g * 2 + i * (k + g * 1.4f), ky = y + g * 2 + row * (k + g);
                if (kx + k < x + w - g)
                    c->Rect(OverlayRect(kx, ky, k, k), 0, OverlayColor(20, 24, 50, col.a));
            }
    }
    void Dot(float cx, float cy, float r, OverlayColor col) { c->Rect(OverlayRect(cx - r, cy - r, 2 * r, 2 * r), r, col); }
    void Arrow(float x, float cy, float s, bool left, OverlayColor col)
    {
        if (left)
            c->Triangle(x + s, cy - s, x + s, cy + s, x, cy, col);
        else
            c->Triangle(x, cy - s, x, cy + s, x + s, cy, col);
    }
};

// The glyphs of the prompt bar for the device that navigates.
BindingGlyph PromptGlyph(const char* key, PadButton button, int source, const DeviceView& dv, const GlyphAtlas* atlas)
{
    if (source < 0 || source >= kMaxLocalPlayers || !dv.pads[source].connected) {
        Binding b;
        b.keyName = key;
        return KeyBindingGlyph(b, atlas);
    }
    Binding b;
    b.kind = Binding::Button;
    b.button = button;
    return PadBindingGlyph(b, dv.pads[source], dv.faceMapping, atlas);
}

// What the player's tab says about their devices.
struct TabInfo
{
    bool keyboard = false;      // keyboard on with at least one key
    int pad = -1;               // the routed controller slot
    bool padMissing = false;    // an own (explicit) controller that is unplugged
    std::string text;
};
TabInfo PlayerTab(int p, const EnhancedSettings& s, const DeviceView& dv)
{
    TabInfo t;
    t.keyboard = s.devices[p].keyboard && !s.keyboard[p].Empty();
    t.pad = dv.routed[p];
    t.padMissing = s.devices[p].pad >= 1 && t.pad < 0;
    if (t.pad >= 0)
        t.text = PadName(dv.pads[t.pad], t.pad);
    else if (t.padMissing)
        t.text = "CONTROLLER " + std::to_string(s.devices[p].pad) + " UNPLUGGED";
    if (t.keyboard)
        t.text = t.text.empty() ? "KEYBOARD" : "KEYBOARD + " + t.text;
    if (t.text.empty())
        t.text = s.devices[p].keyboard ? "KEYBOARD (NO KEYS)" : "NO DEVICE";
    return t;
}

// A tab's device text on two lines: "KEYBOARD +" / the controller when both fit; else word-wrapped, the first line as
// full as `fits1` allows (it starts after the icons), the rest on the second (`fits2`, from the tab's left edge).
template <typename Fits1, typename Fits2>
void SplitTabText(const std::string& text, Fits1 fits1, Fits2 fits2, std::string* first, std::string* second)
{
    const size_t plus = text.find(" + ");
    if (plus != std::string::npos && fits1(text.substr(0, plus + 2)) && fits2(text.substr(plus + 3))) {
        *first = text.substr(0, plus + 2);
        *second = text.substr(plus + 3);
        return;
    }
    size_t cut = text.find(' ');
    for (size_t i = cut; i != std::string::npos; i = text.find(' ', i + 1))
        if (fits1(text.substr(0, i)))
            cut = i;
    if (cut == std::string::npos) {
        *first = text;
        second->clear();
        return;
    }
    *first = text.substr(0, cut);
    *second = text.substr(cut + 1);
}
}

ControlsLayout BuildControlsScreen(const ControlsScreen& m, const EnhancedSettings& s, const DeviceView& dv,
                                   const GlyphAtlas* atlas, int width, int height, float hud, uint64_t nowMs,
                                   OverlayCanvas* canvas)
{
    ControlsLayout L;
    canvas->Clear();
    if (width <= 0 || height <= 0)
        return L;
    const float W = (float)width, H = (float)height;
    const float u = std::max(0.25f, H / 480.0f * (hud > 0 ? hud : 1.0f));
    L.unit = u;
    L.window = OverlayRect(0, 0, W, H);
    canvas->SetLightBelow(kLightBelow * u);   // small text in the light face (gfx/LightFont.h)
    Painter P{ canvas, atlas, u };
    const int player = m.Player();

    // The frame dimmed, the panel: a centred column of at most 620 units (12 units from the edges).
    canvas->Rect(L.window, 0, kDim);
    const float margin = 12 * u;
    const float cw = std::min(W - 2 * margin, 620 * u);
    L.panel = OverlayRect((W - cw) * 0.5f, margin, cw, H - 2 * margin);
    const OverlayRect& pn = L.panel;
    canvas->Rect(OverlayRect(pn.x + 3 * u, pn.y + 4 * u, pn.w, pn.h), 12 * u, OverlayColor(0, 0, 20, 120));
    canvas->Rect(pn, 12 * u, kGold, kOrange);
    canvas->Rect(OverlayRect(pn.x + 2 * u, pn.y + 2 * u, pn.w - 4 * u, pn.h - 4 * u), 10 * u, kPanelTop, kPanelBottom);
    const float x0 = pn.x + 12 * u, x1 = pn.Right() - 12 * u, iw = x1 - x0;
    float y = pn.y + 10 * u;

    // Title.
    L.title = OverlayRect(x0, y, iw, 18 * u);
    canvas->Text(x0, y, 18 * u, "CONTROLS", kGold, kOrange, OverlayFontStyle::Outlined);
    canvas->Text(x1, y + 6 * u, 7 * u, "CHANGES ARE SAVED AT ONCE", kMuted, OverlayAlign::Right);
    y += 28 * u;

    // Player tabs.
    const float gap = 6 * u, tw = (iw - 3 * gap) / 4, th = 38 * u;
    for (int p = 0; p < kMaxLocalPlayers; p++) {
        const OverlayRect r(x0 + p * (tw + gap), y, tw, th);
        L.tabs[p] = r;
        const bool sel = p == player;
        const bool focus = sel && m.Row() == kRowTabs;
        if (focus)
            canvas->Rect(OverlayRect(r.x - 2 * u, r.y - 2 * u, r.w + 4 * u, r.h + 4 * u), 8 * u, kCream);
        canvas->Rect(r, 6 * u, sel ? kCardSel : kCard, sel ? kCardSelBottom : kCard);
        const OverlayColor ink = sel ? kDark : kCream;
        const TabInfo t = PlayerTab(p, s, dv);
        canvas->Text(r.x + 8 * u, r.y + 7 * u, 10 * u, "PLAYER " + std::to_string(p + 1), ink);
        const OverlayColor dot = (t.keyboard || t.pad >= 0) ? kGreen : (t.padMissing ? kAmber : kFaint);
        P.Dot(r.Right() - 10 * u, r.y + 12 * u, 4 * u, OverlayColor(0, 0, 0, 120));
        P.Dot(r.Right() - 10 * u, r.y + 12 * u, 3 * u, dot);
        // The devices: icons, then the text in the light face on one line; when it does not fit, on two (the icons
        // smaller, beside the first line, the second line from the tab's left edge), cut with "..." only when even that
        // does not fit.
        BindingGlyph padGlyph;
        if (t.pad >= 0) {
            Binding south;
            south.kind = Binding::Button;
            south.button = PadButton::South;
            padGlyph = PadBindingGlyph(south, dv.pads[t.pad], dv.faceMapping, atlas);
        }
        auto icons = [&](float iy, float ih, bool draw) {   // returns where the text starts
            float ix = r.x + 8 * u;
            if (t.keyboard) {
                if (draw)
                    P.KeyboardIcon(ix, iy + ih * 0.1f, ih * 0.8f, sel ? OverlayColor(60, 40, 10) : kMuted);
                ix += ih * 0.8f * 1.6f + 3 * u;
            }
            if (!padGlyph.image.empty()) {
                if (draw)
                    canvas->Image(OverlayRect(ix, iy, ih * padGlyph.aspect, ih), padGlyph.image);
                ix += ih * padGlyph.aspect + 3 * u;
            }
            return ix;
        };
        const OverlayColor tc = sel ? kDark : kMuted;
        const float right = r.Right() - 6 * u;
        if (canvas->TextWidth(t.text, 7 * u) <= right - icons(r.y + 21 * u, 10 * u, false)) {
            const float ix = icons(r.y + 21 * u, 10 * u, true);
            canvas->Text(ix, r.y + 22.5f * u, 7 * u, t.text, tc);
        } else {
            const float ix = icons(r.y + 18.75f * u, 8 * u, true);
            std::string first, second;
            SplitTabText(
                t.text, [&](const std::string& a) { return canvas->TextWidth(a, 6.5f * u) <= right - ix; },
                [&](const std::string& a) { return canvas->TextWidth(a, 6.5f * u) <= right - r.x - 8 * u; }, &first, &second);
            canvas->Text(ix, r.y + 19.5f * u, 6.5f * u, canvas->Fit(first, 6.5f * u, right - ix), tc);
            canvas->Text(r.x + 8 * u, r.y + 29 * u, 6.5f * u, canvas->Fit(second, 6.5f * u, right - r.x - 8 * u), tc);
        }
    }
    y += th + 8 * u;

    // The selected player's devices.
    const float dr = 19 * u;
    L.deviceCard = OverlayRect(x0, y, iw, 3 * dr + 6 * u);
    canvas->Rect(L.deviceCard, 6 * u, kSection);
    {
        const std::vector<ControllerChoice> choices = ControllerChoices(player, s, dv);
        std::string controller = "NONE";
        for (const ControllerChoice& c : choices)
            if (c.pad == s.devices[player].pad)
                controller = c.label;
        const char* labels[3] = { "KEYBOARD", "CONTROLLER", "ASSIGN BY BUTTON PRESS" };
        std::string values[3] = { s.devices[player].keyboard ? "ON" : "OFF", controller,
                                  m.Listening() == Listen::Device ? "PRESS A BUTTON ON ANY DEVICE..." : "PRESS CONFIRM, THEN ANY KEY OR BUTTON" };
        for (int i = 0; i < 3; i++) {
            const OverlayRect r(x0 + 4 * u, y + 3 * u + i * dr, iw - 8 * u, dr - 2 * u);
            L.deviceRows[i] = r;
            const bool sel = m.Row() == kRowKeyboard + i;
            if (sel)
                canvas->Rect(r, 4 * u, kRowSel, kRowSel);
            const float ty = r.y + (r.h - 9 * u) * 0.5f;
            canvas->Text(r.x + 8 * u, ty, 9 * u, labels[i], sel ? kGold : kCream);
            const float vx1 = r.Right() - 8 * u;
            const bool arrows = i < 2;
            const float vmax = r.w * 0.6f - (arrows ? 24 * u : 0);
            const std::string v = canvas->Fit(values[i], 8 * u, vmax);
            const float vw = canvas->TextWidth(v, 8 * u);
            const float vx = arrows ? vx1 - 10 * u : vx1;
            OverlayColor vc = i == 2 ? (m.Listening() == Listen::Device ? kAmber : kMuted) : kCream;
            if (i == 2 && m.Listening() == Listen::Device && std::fmod((float)nowMs, 800.0f) > 400.0f)
                vc = vc.WithAlpha(150);
            canvas->Text(vx, ty + 0.5f * u, 8 * u, v, vc, OverlayAlign::Right);
            if (arrows) {
                const float cy = r.y + r.h * 0.5f;
                P.Arrow(vx - vw - 10 * u, cy, 3.5f * u, true, sel ? kGold : kFaint);
                P.Arrow(vx1 - 4 * u, cy, 3.5f * u, false, sel ? kGold : kFaint);
            }
        }
    }
    y += L.deviceCard.h + 8 * u;

    // The table: column header, then the items that fit.
    const float colK = x0 + iw * 0.40f, colC = x0 + iw * 0.70f;
    L.header = OverlayRect(x0, y, iw, 12 * u);
    canvas->Text(x0 + 8 * u, y + 2 * u, 7 * u, "ACTION", kMuted);
    {
        const bool kbOn = s.devices[player].keyboard;
        const bool padOn = s.devices[player].pad != kPadNone;
        canvas->Text(colK + 4 * u, y + 2 * u, 7 * u, kbOn ? "KEYBOARD" : "KEYBOARD (OFF)", kbOn ? kMuted : kFaint);
        canvas->Text(colC + 4 * u, y + 2 * u, 7 * u, padOn ? "CONTROLLER" : "CONTROLLER (NONE)", padOn ? kMuted : kFaint);
    }
    y += 14 * u;
    const float footerH = 22 * u, statusH = 14 * u;
    const float tableBottom = pn.Bottom() - 8 * u - footerH - 4 * u - statusH - 4 * u;
    const float rh = 18 * u;
    L.table = OverlayRect(x0, y, iw, std::max(0.0f, tableBottom - y));
    L.capacity = std::max(1, std::min(kTableItems, (int)std::floor((L.table.h + 0.01f) / rh)));
    // The model's scroll position is for its capacity; clamp to this one (the runtime passes it back: SetCapacity).
    int first = std::max(0, std::min(m.FirstItem(), kTableItems - L.capacity));
    if (m.Row() >= kRowFirstAction) {
        const int sel = TableItemOfAction(m.Row() - kRowFirstAction);
        if (sel >= first + L.capacity)
            first = sel - L.capacity + 1;
        if (sel < first)
            first = sel;
    }
    L.firstItem = first;
    L.shownItems = std::min(L.capacity, kTableItems - first);
    L.moreAbove = first > 0;
    L.moreBelow = first + L.shownItems < kTableItems;
    const PadView padForColumn = dv.routed[player] >= 0 ? dv.pads[dv.routed[player]] : GenericPad();
    for (int k = 0; k < L.shownItems; k++) {
        const int item = first + k;
        const OverlayRect r(x0, y + k * rh, iw, rh - 2 * u);
        L.itemRects.push_back(r);
        const int a = ActionOfTableItem(item);
        if (a < 0) {   // a group header
            canvas->Text(x0 + 4 * u, r.y + r.h - 9 * u, 7.5f * u, item == 0 ? "DRIVING" : "MENUS", kOrange);
            canvas->Rect(OverlayRect(x0 + 4 * u + canvas->TextWidth(item == 0 ? "DRIVING" : "MENUS", 7.5f * u) + 6 * u,
                                     r.y + r.h - 5.5f * u, iw * 0.5f, 1 * u), 0, kOrange.WithAlpha(110));
            continue;
        }
        const bool selRow = m.Row() == kRowFirstAction + a;
        canvas->Rect(r, 4 * u, selRow ? kRowSel : kRow);
        canvas->Text(x0 + 8 * u, r.y + (r.h - 8.5f * u) * 0.5f, 8.5f * u, ActionLabel((Action)a), selRow ? kGold : kCream);
        for (int col = 0; col < 2; col++) {
            const OverlayRect cell(col == 0 ? colK : colC, r.y + 0.5f * u, (col == 0 ? colC - colK : x1 - colC) - 4 * u, r.h - 1 * u);
            const bool selCell = selRow && (int)m.Col() == col;
            const bool listening = selCell && m.Listening() == Listen::Binding;
            if (selCell) {
                canvas->Rect(OverlayRect(cell.x - 1.5f * u, cell.y - 1.5f * u, cell.w + 3 * u, cell.h + 3 * u), 5 * u,
                             listening ? kAmber : kGold);
            }
            canvas->Rect(cell, 4 * u, kCell);
            const bool deviceOn = col == 0 ? s.devices[player].keyboard : s.devices[player].pad != kPadNone;
            const unsigned char alpha = deviceOn ? 255 : 110;
            if (listening) {
                const float left = m.ListenLeft(nowMs);
                const bool blink = std::fmod((float)nowMs, 800.0f) > 400.0f;
                canvas->Text(cell.x + 6 * u, cell.y + (cell.h - 7 * u) * 0.5f, 7 * u, col == 0 ? "PRESS A KEY" : "PRESS A BUTTON",
                             kAmber.WithAlpha(blink ? 170 : 255));
                canvas->Rect(OverlayRect(cell.x + 2 * u, cell.Bottom() - 2.5f * u, (cell.w - 4 * u) * left, 1.5f * u), 0.75f * u, kOrange);
                continue;
            }
            const BindingSet& set = col == 0 ? s.keyboard[player] : s.gamepad[player];
            const std::vector<pmr::enh::Binding>& list = set.actions[a];
            if (list.empty()) {
                canvas->Text(cell.x + 6 * u, cell.y + (cell.h - 7 * u) * 0.5f, 7 * u, "UNBOUND", kFaint.WithAlpha((unsigned char)(alpha * 0.8f)));
                continue;
            }
            const float ih = cell.h - 1 * u;
            float bx = cell.x + 3 * u;
            const float more = canvas->TextWidth("+9", 7 * u) + 4 * u;
            for (size_t i = 0; i < list.size(); i++) {
                const BindingGlyph g = col == 0 ? KeyBindingGlyph(list[i], atlas) : PadBindingGlyph(list[i], padForColumn, dv.faceMapping, atlas);
                const float w = P.Glyph(bx, cell.y + 0.5f * u, ih, g, OverlayColor(255, 255, 255, alpha), true);
                const bool last = i + 1 == list.size();
                if (bx + w > cell.Right() - 2 * u - (last ? 0 : more)) {
                    canvas->Text(bx, cell.y + (cell.h - 7 * u) * 0.5f, 7 * u, "+" + std::to_string(list.size() - i), kMuted.WithAlpha(alpha));
                    break;
                }
                P.Glyph(bx, cell.y + 0.5f * u, ih, g, OverlayColor(255, 255, 255, alpha));
                bx += w + 3 * u;
            }
        }
    }
    // Scroll marks: a triangle above / below the table when items are hidden.
    if (L.moreAbove)
        canvas->Triangle(x1 - 10 * u, L.table.y - 2 * u, x1 - 4 * u, L.table.y - 2 * u, x1 - 7 * u, L.table.y - 7 * u, kGold);
    if (L.moreBelow) {
        const float by = y + L.shownItems * rh;
        canvas->Triangle(x1 - 10 * u, by, x1 - 4 * u, by, x1 - 7 * u, by + 5 * u, kGold);
    }

    // Status line.
    L.status = OverlayRect(x0, pn.Bottom() - 8 * u - footerH - 4 * u - statusH, iw, statusH);
    {
        std::string text;
        OverlayColor col = kMuted;
        if (m.Listening() == Listen::Binding) {
            const char* what = ActionLabel((Action)(m.Row() - kRowFirstAction));
            text = m.Col() == Column::Keyboard ? std::string("PRESS A KEY FOR ") + what + "  -  ESC CANCELS"
                                                : std::string("PRESS A BUTTON FOR ") + what + "  -  ESC OR WAIT TO CANCEL";
            col = kAmber;
        } else if (m.Listening() == Listen::Device) {
            text = "PRESS A BUTTON ON ANY DEVICE TO ASSIGN IT TO PLAYER " + std::to_string(player + 1) + "  -  ESC CANCELS";
            col = kAmber;
        } else if (!m.DuplicateNote(s).empty()) {
            text = m.DuplicateNote(s);
            col = kAmber;
        } else if (m.Row() == kRowTabs)
            text = "CHOOSE A PLAYER: LEFT / RIGHT";
        else if (m.Row() == kRowKeyboard)
            text = "PLAYERS MAY SHARE THE KEYBOARD, EACH WITH THEIR OWN KEYS";
        else if (m.Row() == kRowController)
            text = "A CONTROLLER ANOTHER PLAYER USES MOVES TO THIS PLAYER";
        else if (m.Row() == kRowDetect)
            text = "PRESS A BUTTON ON ANY DEVICE TO ASSIGN IT TO THIS PLAYER";
        canvas->Text(x0 + 4 * u, L.status.y + (statusH - 7.5f * u) * 0.5f, 7.5f * u, canvas->Fit(text, 7.5f * u, iw - 8 * u), col);
    }

    // Prompt bar.
    L.footer = OverlayRect(x0, pn.Bottom() - 8 * u - footerH, iw, footerH);
    canvas->Rect(L.footer, 6 * u, OverlayColor(255, 255, 255, 18));
    {
        struct Prompt { const char* key; PadButton button; const char* key2; PadButton button2; std::string label; };
        std::vector<Prompt> prompts;
        const bool action = m.Row() >= kRowFirstAction;
        const char* confirmLabel = m.Row() == kRowTabs ? "SELECT" : m.Row() == kRowDetect ? "ASSIGN" : action ? "REBIND" : "CHANGE";
        if (m.Listening() != Listen::None)
            prompts.push_back({ "ESCAPE", PadButton::East, nullptr, PadButton::Count, "CANCEL" });
        else {
            prompts.push_back({ "RETURN", PadButton::South, nullptr, PadButton::Count, confirmLabel });
            if (action)
                prompts.push_back({ "DELETE", PadButton::North, nullptr, PadButton::Count, "CLEAR" });
            prompts.push_back({ "R", PadButton::West, nullptr, PadButton::Count, "RESET TO DEFAULTS" });
            prompts.push_back({ "Q", PadButton::LeftShoulder, "E", PadButton::RightShoulder, "PLAYER" });
            prompts.push_back({ "ESCAPE", PadButton::East, nullptr, PadButton::Count, "BACK" });
        }
        const float ph = 16 * u, ts = 8 * u, sp = 14 * u;
        // Measure, then centre the row.
        float total = 0;
        std::vector<float> widths;
        for (const Prompt& p : prompts) {
            float w = P.Glyph(0, 0, ph, PromptGlyph(p.key, p.button, m.Source(), dv, atlas), OverlayColor(), true);
            if (p.key2)
                w += 2 * u + P.Glyph(0, 0, ph, PromptGlyph(p.key2, p.button2, m.Source(), dv, atlas), OverlayColor(), true);
            w += 4 * u + canvas->TextWidth(p.label, ts);
            widths.push_back(w);
            total += w;
        }
        total += sp * (float)(prompts.size() - 1);
        const float scale = total > iw - 8 * u ? (iw - 8 * u) / total : 1.0f;   // a narrow window: everything smaller
        float px = L.footer.x + (L.footer.w - total * scale) * 0.5f;
        const float py = L.footer.y + (footerH - ph * scale) * 0.5f;
        for (size_t i = 0; i < prompts.size(); i++) {
            const Prompt& p = prompts[i];
            float x = px;
            x += P.Glyph(x, py, ph * scale, PromptGlyph(p.key, p.button, m.Source(), dv, atlas), OverlayColor());
            if (p.key2)
                x += 2 * u * scale + P.Glyph(x + 2 * u * scale, py, ph * scale, PromptGlyph(p.key2, p.button2, m.Source(), dv, atlas), OverlayColor());
            canvas->Text(x + 4 * u * scale, py + (ph - ts) * 0.5f * scale, ts * scale, p.label, kCream);
            px += (widths[i] + sp) * scale;
        }
    }

    // Reset confirmation: a card over the panel (layer 1).
    if (m.ConfirmingReset()) {
        canvas->SetLayer(1);
        canvas->Rect(pn, 10 * u, OverlayColor(0, 0, 0, 120));
        const float mw = std::min(iw, 330 * u), mh = 92 * u;
        L.modal = OverlayRect(pn.x + (pn.w - mw) * 0.5f, pn.y + (pn.h - mh) * 0.5f, mw, mh);
        canvas->Rect(L.modal, 10 * u, kGold, kOrange);
        canvas->Rect(OverlayRect(L.modal.x + 2 * u, L.modal.y + 2 * u, mw - 4 * u, mh - 4 * u), 8 * u, kPanelTop, kPanelBottom);
        const float cx = L.modal.x + mw * 0.5f;
        canvas->Text(cx, L.modal.y + 12 * u, 14 * u, "RESET PLAYER " + std::to_string(player + 1) + "?", kGold, kOrange,
                     OverlayFontStyle::Outlined, OverlayAlign::Center);
        canvas->Text(cx, L.modal.y + 36 * u, 7 * u, canvas->Fit("KEYBOARD AND CONTROLLER BINDINGS GO BACK TO THEIR DEFAULTS", 7 * u, mw - 16 * u),
                     kCream, OverlayAlign::Center);
        const float ph = 16 * u;
        const BindingGlyph yes = PromptGlyph("RETURN", PadButton::South, m.Source(), dv, atlas);
        const BindingGlyph no = PromptGlyph("ESCAPE", PadButton::East, m.Source(), dv, atlas);
        const float yw = P.Glyph(0, 0, ph, yes, OverlayColor(), true), nw = P.Glyph(0, 0, ph, no, OverlayColor(), true);
        const float total = yw + 4 * u + canvas->TextWidth("RESET", 8 * u) + 20 * u + nw + 4 * u + canvas->TextWidth("CANCEL", 8 * u);
        float bx = cx - total * 0.5f;
        const float by = L.modal.Bottom() - 26 * u;
        bx += P.Glyph(bx, by, ph, yes, OverlayColor()) + 4 * u;
        bx += canvas->Text(bx, by + (ph - 8 * u) * 0.5f, 8 * u, "RESET", kCream) + 20 * u;
        bx += P.Glyph(bx, by, ph, no, OverlayColor()) + 4 * u;
        canvas->Text(bx, by + (ph - 8 * u) * 0.5f, 8 * u, "CANCEL", kCream);
        canvas->SetLayer(0);
    }

    // The checks the developer log reports: everything inside the window, everything but the dimming in the panel.
    for (size_t i = 0; i < canvas->Commands().size(); i++) {
        const OverlayRect& r = canvas->Commands()[i].rect;
        L.insideWindow &= L.window.Contains(r);
        if (i > 1)   // 0 = the dimming, 1 = the panel's shadow (offset down-right by design)
            L.insidePanel &= pn.Contains(r);
    }
    return L;
}

} } }
