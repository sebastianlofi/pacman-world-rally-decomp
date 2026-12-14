// Unit tests for the Controls screen (game/ControlsScreen.h), its drawing list (gfx/OverlayCanvas.h) and the controller
// join toasts (game/PadJoin.h).
#include "common/Ini.h"
#include "game/ControlsScreen.h"
#include "game/PadJoin.h"
#include "game/Settings.h"
#include "gfx/OverlayCanvas.h"
#include "input/Bindings.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

using namespace pmr::enh;
using namespace pmr::enh::controls;

static int g_failed = 0;
static int g_checks = 0;

#define CHECK(cond) do { g_checks++; if (!(cond)) { g_failed++; std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); } } while (0)

namespace {

DeviceView TwoPads()
{
    DeviceView dv;
    dv.pads[0].connected = true;
    dv.pads[0].name = "Xbox Series X Controller";
    dv.pads[0].info.family = ControllerFamily::Xbox;
    dv.pads[1].connected = true;
    dv.pads[1].name = "PS5 Controller";
    dv.pads[1].info.family = ControllerFamily::PlayStation;
    return dv;
}

// Routes the pads as the runtime would (input/Bindings.h ResolvePadSlots).
void Route(const EnhancedSettings& s, DeviceView* dv)
{
    bool connected[kMaxLocalPlayers];
    for (int i = 0; i < kMaxLocalPlayers; i++)
        connected[i] = dv->pads[i].connected;
    ResolvePadSlots(s.devices, connected, dv->routed);
}

void GoToRow(ControlsScreen& m, int row, EnhancedSettings* s, const DeviceView& dv)
{
    while (m.Row() > row)
        m.OnNav(Nav::Up, 0, s, dv);
    while (m.Row() < row)
        m.OnNav(Nav::Down, 0, s, dv);
}

bool HasText(const OverlayCanvas& c, const char* text)
{
    for (const OverlayCmd& k : c.Commands())
        if (k.kind == OverlayCmd::Text && k.text.find(text) != std::string::npos)
            return true;
    return false;
}

const int kRowAccelerate = kRowFirstAction + (int)Action::Accelerate;
const int kRowReverse = kRowFirstAction + (int)Action::Reverse;
}

static void TestNavMaps()
{
    Nav n;
    CHECK(NavFromKey("UP", &n) && n == Nav::Up && NavFromKey("RETURN", &n) && n == Nav::Confirm);
    CHECK(NavFromKey("ESCAPE", &n) && n == Nav::Back && NavFromKey("BACK", &n) && n == Nav::Back);
    CHECK(NavFromKey("DELETE", &n) && n == Nav::Clear && NavFromKey("R", &n) && n == Nav::Reset);
    CHECK(NavFromKey("Q", &n) && n == Nav::PrevPlayer && NavFromKey("E", &n) && n == Nav::NextPlayer);
    CHECK(!NavFromKey("W", &n) && !NavFromKey(nullptr, &n));   // the driving keys do not move the screen
    CHECK(NavFromPadButton(PadButton::South, &n) && n == Nav::Confirm && NavFromPadButton(PadButton::East, &n) && n == Nav::Back);
    CHECK(NavFromPadButton(PadButton::North, &n) && n == Nav::Clear && NavFromPadButton(PadButton::West, &n) && n == Nav::Reset);
    CHECK(NavFromPadButton(PadButton::LeftShoulder, &n) && n == Nav::PrevPlayer && NavFromPadButton(PadButton::RightShoulder, &n) &&
          n == Nav::NextPlayer);
    CHECK(!NavFromPadButton(PadButton::RightTrigger, &n));
    CHECK(TableItemOfAction(0) == 1 && ActionOfTableItem(0) == -1 && ActionOfTableItem(1) == 0);
    CHECK(ActionOfTableItem(kFirstMenuAction + 1) == -1 && TableItemOfAction(kFirstMenuAction) == kFirstMenuAction + 2);
    CHECK(ActionOfTableItem(kTableItems - 1) == kActionCount - 1 && ActionOfTableItem(kTableItems) == -1);
    HoldRepeat h;
    CHECK(h.Fire(true, 1000) && !h.Fire(true, 1300) && h.Fire(true, 1400) && !h.Fire(true, 1500) && h.Fire(true, 1510));
    CHECK(!h.Fire(false, 1600) && h.Fire(true, 1610));
}

static void TestNavigationAndPlayers()
{
    EnhancedSettings s;
    DeviceView dv;
    ControlsScreen m;
    CHECK(!m.IsOpen() && !m.BlocksInput());
    m.Open(0);
    CHECK(m.IsOpen() && m.BlocksInput() && m.Row() == kRowTabs && m.Player() == 0);
    m.OnNav(Nav::Right, 0, &s, dv);   // tabs: left / right choose the player
    CHECK(m.Player() == 1);
    m.OnNav(Nav::NextPlayer, 0, &s, dv);
    m.OnNav(Nav::NextPlayer, 0, &s, dv);
    CHECK(m.Player() == 3);
    m.OnNav(Nav::NextPlayer, 0, &s, dv);   // wraps
    CHECK(m.Player() == 0);
    m.OnNav(Nav::PrevPlayer, 0, &s, dv);
    CHECK(m.Player() == 3);
    m.OnNav(Nav::Confirm, 0, &s, dv);      // Confirm on the tabs goes down to the devices
    CHECK(m.Row() == kRowKeyboard);
    m.OnNav(Nav::Up, 0, &s, dv);
    m.OnNav(Nav::Up, 0, &s, dv);           // stops at the top
    CHECK(m.Row() == kRowTabs);
    for (int i = 0; i < kRowCount + 3; i++)
        m.OnNav(Nav::Down, 0, &s, dv);
    CHECK(m.Row() == kRowCount - 1);       // stops at the last action
    m.OnNav(Nav::Right, 0, &s, dv);
    CHECK(m.Col() == Column::Controller);
    m.OnNav(Nav::Left, 0, &s, dv);
    CHECK(m.Col() == Column::Keyboard);
    // Back closes; the game's input stays held until everything is up.
    m.OnNav(Nav::Back, 0, &s, dv);
    CHECK(!m.IsOpen() && m.BlocksInput());
    m.ReleaseInput(true);
    CHECK(m.BlocksInput());
    m.ReleaseInput(false);
    CHECK(!m.BlocksInput());
    CHECK(!m.TakeChanges().bindings);
}

static void TestRebindCancelTimeoutClear()
{
    EnhancedSettings s;
    DeviceView dv = TwoPads();
    Route(s, &dv);
    ControlsScreen m;
    m.Open(0);
    GoToRow(m, kRowAccelerate, &s, dv);
    // Keyboard: Confirm waits for one key; the key replaces the action's keys.
    m.OnNav(Nav::Confirm, 1000, &s, dv);
    CHECK(m.Listening() == Listen::Binding && m.ListenLeft(1000) == 1.0f && m.ListenLeft(3500) > 0.49f && m.ListenLeft(3500) < 0.51f);
    m.OnNav(Nav::Down, 1100, &s, dv);   // navigation does nothing while waiting
    CHECK(m.Row() == kRowAccelerate);
    CHECK(m.OnPadButton(0, PadButton::South, 1200, &s) && m.Listening() == Listen::Binding);   // a button: not a key
    CHECK(m.OnKey("T", 1300, &s) && m.Listening() == Listen::None);
    CHECK(s.keyboard[0].actions[0].size() == 1 && s.keyboard[0].actions[0][0].keyName == "T");
    CHECK(m.TakeChanges().bindings && !m.TakeChanges().bindings);
    // Escape cancels and changes nothing.
    m.OnNav(Nav::Confirm, 2000, &s, dv);
    CHECK(m.OnKey("ESCAPE", 2100, &s) && m.Listening() == Listen::None && s.keyboard[0].actions[0][0].keyName == "T");
    CHECK(!m.TakeChanges().bindings);
    // A controller's Start / Back cancel a keyboard wait.
    m.OnNav(Nav::Confirm, 2200, &s, dv);
    CHECK(m.OnPadButton(1, PadButton::Start, 2300, &s) && m.Listening() == Listen::None);
    // The timeout cancels after 5 s.
    m.OnNav(Nav::Confirm, 3000, &s, dv);
    m.Update(7999);
    CHECK(m.Listening() == Listen::Binding);
    m.Update(8000);
    CHECK(m.Listening() == Listen::None && m.LastEvent() == "timed out" && s.keyboard[0].actions[0][0].keyName == "T");
    // Controller column: any connected pad's button binds (in Xbox positions); Start can be bound (Pause needs it).
    m.OnNav(Nav::Right, 9000, &s, dv);
    m.OnNav(Nav::Confirm, 9000, &s, dv);
    CHECK(m.OnKey("W", 9100, &s) && m.Listening() == Listen::Binding);   // other keys do nothing
    CHECK(m.OnPadButton(1, PadButton::East, 9200, &s) && m.Listening() == Listen::None);
    CHECK(s.gamepad[0].actions[0].size() == 1 && s.gamepad[0].actions[0][0].kind == Binding::Button &&
          s.gamepad[0].actions[0][0].button == PadButton::East);
    m.OnNav(Nav::Confirm, 9300, &s, dv);
    CHECK(m.OnPadButton(0, PadButton::Start, 9400, &s) && s.gamepad[0].actions[0][0].button == PadButton::Start);
    // A stick direction.
    m.OnNav(Nav::Confirm, 9500, &s, dv);
    CHECK(!m.OnPadAxis(0, PadAxis::LeftX, -0.3f, 9600, &s) && m.Listening() == Listen::Binding);
    CHECK(m.OnPadAxis(0, PadAxis::LeftX, -0.9f, 9600, &s) && s.gamepad[0].actions[0][0].kind == Binding::AxisNegative &&
          s.gamepad[0].actions[0][0].axis == PadAxis::LeftX);
    // Escape cancels a controller wait too.
    m.OnNav(Nav::Confirm, 9700, &s, dv);
    CHECK(m.OnKey("ESCAPE", 9800, &s) && m.Listening() == Listen::None);
    // Clear unbinds the cell; the layout shows UNBOUND.
    m.OnNav(Nav::Clear, 9900, &s, dv);
    CHECK(s.gamepad[0].actions[0].empty() && m.TakeChanges().bindings);
    OverlayCanvas c;
    BuildControlsScreen(m, s, dv, nullptr, 1280, 720, 1.0f, 10000, &c);
    CHECK(HasText(c, "UNBOUND") && HasText(c, "ACCELERATE") && HasText(c, "PLAYER 4"));
    // Listening shows the prompt in the cell and the status line.
    m.OnNav(Nav::Confirm, 10000, &s, dv);
    BuildControlsScreen(m, s, dv, nullptr, 1280, 720, 1.0f, 10000, &c);
    CHECK(HasText(c, "PRESS A BUTTON") && HasText(c, "PRESS A BUTTON FOR ACCELERATE"));
}

static void TestResetAndDuplicates()
{
    EnhancedSettings s;
    DeviceView dv;
    ControlsScreen m;
    m.Open(0);
    GoToRow(m, kRowReverse, &s, dv);
    CHECK(m.DuplicateNote(s).empty());   // S is only Reverse's
    m.OnNav(Nav::Confirm, 0, &s, dv);
    m.OnKey("W", 0, &s);   // Accelerate's key: allowed, with a note
    CHECK(s.keyboard[0].actions[(int)Action::Reverse][0].keyName == "W" && s.keyboard[0].actions[0][0].keyName == "W");
    CHECK(m.DuplicateNote(s) == "ALSO USED BY ACCELERATE");
    OverlayCanvas c;
    BuildControlsScreen(m, s, dv, nullptr, 640, 480, 1.0f, 0, &c);
    CHECK(HasText(c, "ALSO USED BY ACCELERATE"));
    // A menu action sharing a driving key is not a duplicate (other group).
    GoToRow(m, kRowFirstAction + (int)Action::InterfaceAccept, &s, dv);
    m.OnNav(Nav::Confirm, 0, &s, dv);
    m.OnKey("W", 0, &s);
    CHECK(m.DuplicateNote(s).empty());
    // Player 2: clear something, then Reset asks first; Back keeps everything, Confirm restores both devices.
    m.OnNav(Nav::NextPlayer, 0, &s, dv);
    m.OnNav(Nav::Confirm, 0, &s, dv);
    m.OnKey("K", 0, &s);
    m.OnNav(Nav::Right, 0, &s, dv);
    m.OnNav(Nav::Clear, 0, &s, dv);
    CHECK(s.keyboard[1].Count() == 1 && s.gamepad[1].actions[(int)Action::InterfaceAccept].empty());
    m.TakeChanges();
    m.OnNav(Nav::Reset, 0, &s, dv);
    CHECK(m.ConfirmingReset());
    BuildControlsScreen(m, s, dv, nullptr, 640, 480, 1.0f, 0, &c);
    CHECK(HasText(c, "RESET PLAYER 2?"));
    m.OnNav(Nav::Down, 0, &s, dv);   // nothing else while asking
    m.OnNav(Nav::Back, 0, &s, dv);
    CHECK(!m.ConfirmingReset() && m.IsOpen() && s.keyboard[1].Count() == 1 && !m.TakeChanges().bindings);
    m.OnNav(Nav::Reset, 0, &s, dv);
    m.OnNav(Nav::Confirm, 0, &s, dv);
    CHECK(!m.ConfirmingReset() && m.TakeChanges().bindings);
    CHECK(s.keyboard[1].Count() == 0);   // players 2-4: keyboard unbound
    CHECK(s.gamepad[1].Count() == DefaultGamepadBindings(2).Count());
    CHECK(s.keyboard[0].actions[(int)Action::Reverse][0].keyName == "W");   // player 1 untouched
    CHECK(s.devices[1] == DefaultPlayerDevices(2));                         // devices untouched
}

static void TestDevices()
{
    EnhancedSettings s;
    DeviceView dv = TwoPads();
    s.devices[1].pad = 1;   // player 2 chose the Xbox pad (slot 1)
    Route(s, &dv);
    CHECK(dv.routed[0] == 1 && dv.routed[1] == 0);   // player 1 (Any) gets the other one
    std::vector<ControllerChoice> ch = ControllerChoices(0, s, dv);
    CHECK(ch.size() == 4 && ch[0].pad == kPadAuto && ch[0].label == "ANY CONTROLLER: PS5 CONTROLLER" && ch[1].pad == kPadNone);
    CHECK(ch[2].pad == 1 && ch[2].label == "XBOX SERIES X CONTROLLER (PLAYER 2)" && ch[3].pad == 2 && ch[3].label == "PS5 CONTROLLER");
    ControlsScreen m;
    m.Open(0);
    GoToRow(m, kRowController, &s, dv);
    m.OnNav(Nav::Right, 0, &s, dv);   // Any -> None
    CHECK(s.devices[0].pad == kPadNone && m.TakeChanges().devices);
    m.OnNav(Nav::Right, 0, &s, dv);   // None -> the Xbox pad: taken from player 2, who goes back to Any
    CHECK(s.devices[0].pad == 1 && s.devices[1].pad == kPadAuto);
    Route(s, &dv);
    CHECK(dv.routed[0] == 0 && dv.routed[1] == 1);   // player 2 (Any) now has the PS5 pad
    m.OnNav(Nav::Left, 0, &s, dv);
    CHECK(s.devices[0].pad == kPadNone);
    // Keyboard row: left / right / Confirm toggle.
    GoToRow(m, kRowKeyboard, &s, dv);
    m.OnNav(Nav::Left, 0, &s, dv);
    CHECK(!s.devices[0].keyboard);
    m.OnNav(Nav::Confirm, 0, &s, dv);
    CHECK(s.devices[0].keyboard);
    CHECK(s.keyboard[0].Count() == DefaultKeyboardBindings(1).Count());   // player 1's own keys stay
    // Player 2 turns the keyboard on (unbound until now): player 2's layout; off and on again keeps the keys.
    m.OnNav(Nav::NextPlayer, 0, &s, dv);
    GoToRow(m, kRowKeyboard, &s, dv);
    m.TakeChanges();
    m.OnNav(Nav::Right, 0, &s, dv);
    CHECK(s.devices[1].keyboard && s.keyboard[1].actions[(int)Action::Accelerate][0].keyName == "I");
    CHECK(m.TakeChanges().bindings);
    s.keyboard[1].Clear(Action::Pause);
    m.OnNav(Nav::Confirm, 0, &s, dv);
    m.OnNav(Nav::Confirm, 0, &s, dv);
    CHECK(s.devices[1].keyboard && s.keyboard[1].actions[(int)Action::Pause].empty());
    m.OnNav(Nav::Left, 0, &s, dv);
    CHECK(!s.devices[1].keyboard);
    m.OnNav(Nav::PrevPlayer, 0, &s, dv);
    // Assign by button press: a controller button gives this player that controller, a key turns the keyboard on;
    // nothing else is switched off.
    m.OnNav(Nav::NextPlayer, 0, &s, dv);
    m.OnNav(Nav::NextPlayer, 0, &s, dv);   // player 3
    GoToRow(m, kRowDetect, &s, dv);
    m.OnNav(Nav::Confirm, 0, &s, dv);
    CHECK(m.Listening() == Listen::Device);
    CHECK(m.OnPadButton(1, PadButton::South, 0, &s) && s.devices[2].pad == 2 && !s.devices[2].keyboard);
    m.OnNav(Nav::Confirm, 0, &s, dv);
    m.TakeChanges();
    CHECK(m.OnKey("J", 0, &s) && s.devices[2].keyboard && s.devices[2].pad == 2);
    // Player 3's keyboard had nothing bound: it gets player 3's layout (the numpad).
    CHECK(s.keyboard[2].Count() == DefaultKeyboardBindings(3).Count() && s.keyboard[2].actions[0][0].keyName == "NUMPAD8");
    CHECK(m.TakeChanges().bindings);
    m.OnNav(Nav::Confirm, 0, &s, dv);
    CHECK(m.OnKey("ESCAPE", 0, &s) && m.Listening() == Listen::None);
    m.OnNav(Nav::Confirm, 0, &s, dv);
    m.Update(kListenTimeoutMs);
    CHECK(m.Listening() == Listen::None);
    // An own controller that is unplugged stays listed ("NOT CONNECTED") and the tab says so.
    s.keyboard[2].ClearAll();   // keyboard on without keys (cleared by hand): not shown on the tab
    dv.pads[1].connected = false;
    Route(s, &dv);
    ch = ControllerChoices(2, s, dv);
    CHECK(ch.back().pad == 2 && ch.back().label == "PS5 CONTROLLER (NOT CONNECTED)");
    OverlayCanvas c;
    BuildControlsScreen(m, s, dv, nullptr, 1280, 720, 1.0f, 0, &c);
    CHECK(HasText(c, "UNPLUGGED") && !HasText(c, "KEYBOARD +"));   // its keyboard is on but has no keys: not shown
}

static void TestScrollAndLayout()
{
    EnhancedSettings s;
    DeviceView dv;
    ControlsScreen m;
    m.Open(0);
    m.SetCapacity(8);
    GoToRow(m, kRowCount - 1, &s, dv);   // the last action
    CHECK(m.FirstItem() == kTableItems - 8);
    GoToRow(m, kRowFirstAction + kFirstMenuAction, &s, dv);   // the first menu action: its header is shown too
    CHECK(m.FirstItem() == TableItemOfAction(kFirstMenuAction) - 1);
    GoToRow(m, kRowFirstAction, &s, dv);
    CHECK(m.FirstItem() == 0);
    GoToRow(m, kRowCount - 1, &s, dv);
    GoToRow(m, kRowDetect, &s, dv);   // back on the devices: the table shows its top
    CHECK(m.FirstItem() == 0);

    // Layout at the sizes the round checks: everything inside the window and the panel, a centred column of at
    // most 620 units, every table item when the height allows it.
    struct Size { int w, h; float hud; bool all; };
    const Size sizes[] = { { 640, 480, 1.0f, false }, { 1920, 1080, 1.0f, false }, { 3440, 1440, 0.75f, true },
                           { 640, 480, 0.75f, true }, { 1920, 1080, 0.75f, true }, { 3440, 1440, 1.0f, false },
                           { 800, 600, 1.5f, false }, { 400, 480, 1.0f, false } };
    for (const Size& z : sizes) {
        OverlayCanvas c;
        m.SetCapacity(kTableItems);
        GoToRow(m, kRowCount - 1, &s, dv);
        ControlsLayout L = BuildControlsScreen(m, s, dv, nullptr, z.w, z.h, z.hud, 0, &c);
        CHECK(L.insideWindow && L.insidePanel);
        CHECK(L.panel.w <= 620 * L.unit + 0.5f && L.panel.x >= 0 && std::fabs(L.panel.x + L.panel.w * 0.5f - z.w * 0.5f) < 0.5f);
        CHECK((L.capacity >= kTableItems) == z.all);
        CHECK(L.firstItem + L.shownItems == kTableItems);   // the selected (last) action is shown
        CHECK(L.moreAbove == !z.all && !L.moreBelow);
        for (const OverlayRect& r : L.itemRects)
            CHECK(L.table.Contains(r) && r.Bottom() <= L.status.y + 0.01f);
        m.SetCapacity(L.capacity);
        CHECK(m.FirstItem() == L.firstItem);
    }
}

namespace {
// A GL table that records the calls the canvas makes (no context).
struct Rec
{
    int push = 0, pop = 0, pushM = 0, popM = 0, begin = 0, end = 0, textures = 0, uploads = 0, vertices = 0;
    unsigned bound = 0;
};
Rec g_rec;
void PMR_GL_APIENTRY PushAttrib(unsigned) { g_rec.push++; }
void PMR_GL_APIENTRY PopAttrib() { g_rec.pop++; }
void PMR_GL_APIENTRY MatrixMode(unsigned) {}
void PMR_GL_APIENTRY PushMatrix() { g_rec.pushM++; }
void PMR_GL_APIENTRY PopMatrix() { g_rec.popM++; }
void PMR_GL_APIENTRY LoadIdentity() {}
void PMR_GL_APIENTRY Ortho(double, double, double, double, double, double) {}
void PMR_GL_APIENTRY Viewport(int, int, int, int) {}
void PMR_GL_APIENTRY Enable(unsigned) {}
void PMR_GL_APIENTRY Disable(unsigned) {}
void PMR_GL_APIENTRY BlendFunc(unsigned, unsigned) {}
void PMR_GL_APIENTRY GenTextures(int n, unsigned* t) { for (int i = 0; i < n; i++) t[i] = (unsigned)++g_rec.textures; }
void PMR_GL_APIENTRY BindTexture(unsigned, unsigned t) { g_rec.bound = t; }
void PMR_GL_APIENTRY TexParameteri(unsigned, unsigned, int) {}
void PMR_GL_APIENTRY TexEnvf(unsigned, unsigned, float) {}
void PMR_GL_APIENTRY PixelStorei(unsigned, int) {}
void PMR_GL_APIENTRY TexImage2D(unsigned, int, int, int, int, int, unsigned, unsigned, const void*) { g_rec.uploads++; }
void PMR_GL_APIENTRY Begin(unsigned) { g_rec.begin++; }
void PMR_GL_APIENTRY End() { g_rec.end++; }
void PMR_GL_APIENTRY Color4ub(unsigned char, unsigned char, unsigned char, unsigned char) {}
void PMR_GL_APIENTRY TexCoord2f(float, float) {}
void PMR_GL_APIENTRY Vertex2f(float, float) { g_rec.vertices++; }
PromptGlyphGl RecGl()
{
    PromptGlyphGl gl;
    gl.PushAttrib = PushAttrib; gl.PopAttrib = PopAttrib; gl.MatrixMode = MatrixMode; gl.PushMatrix = PushMatrix;
    gl.PopMatrix = PopMatrix; gl.LoadIdentity = LoadIdentity; gl.Ortho = Ortho; gl.Viewport = Viewport; gl.Enable = Enable;
    gl.Disable = Disable; gl.BlendFunc = BlendFunc; gl.GenTextures = GenTextures; gl.BindTexture = BindTexture;
    gl.TexParameteri = TexParameteri; gl.TexEnvf = TexEnvf; gl.PixelStorei = PixelStorei; gl.TexImage2D = TexImage2D;
    gl.Begin = Begin; gl.End = End; gl.Color4ub = Color4ub; gl.TexCoord2f = TexCoord2f; gl.Vertex2f = Vertex2f;
    return gl;
}
}

static void TestCanvas()
{
    CHECK(SanitizeOverlayText("Pro Controller <BT> #2_x") == "PRO CONTROLLER BT 2 X");
    CHECK(OverlayTextWidth("ABC", 20.0f) > OverlayTextWidth("ABC", 10.0f) && OverlayTextWidth("", 10.0f) == 0.0f);
    const std::string fit = FitOverlayText("A VERY LONG CONTROLLER NAME INDEED", 10.0f, 60.0f);
    CHECK(fit.size() > 3 && fit.compare(fit.size() - 3, 3, "...") == 0 && OverlayTextWidth(fit, 10.0f) <= 60.0f);
    CHECK(FitOverlayText("PS5", 10.0f, 200.0f) == "PS5");
    OverlayCanvas c;
    c.Rect(OverlayRect(10, 10, 100, 50), 8, OverlayColor(1, 2, 3));
    const float w = c.Text(200, 20, 12, "Right", OverlayColor(), OverlayAlign::Right);
    CHECK(c.Commands().size() == 2 && std::fabs(c.Commands()[1].rect.Right() - 200.0f) < 0.01f && w > 0);
    c.SetLayer(1);
    c.Image(OverlayRect(0, 0, 16, 16), "xbox_A");
    c.Triangle(0, 0, 10, 0, 5, 8, OverlayColor());
    CHECK(c.Commands()[2].layer == 1 && c.Commands()[3].rect.w == 10.0f && c.Commands()[3].rect.h == 8.0f);
    // Drawn through a recording GL table: balanced state, the font uploaded once, images skipped without an atlas.
    const PromptGlyphGl gl = RecGl();
    OverlayCanvasRenderer r;
    r.Draw(gl, c.Commands(), nullptr, 640, 480);
    CHECK(g_rec.push == 1 && g_rec.pop == 1 && g_rec.pushM == 2 && g_rec.popM == 2 && g_rec.begin == g_rec.end);
    CHECK(g_rec.uploads == 1 && r.FontTexture() != 0 && r.AtlasTexture() == 0 && g_rec.begin == 3);   // layer 0 shapes + text, layer 1 triangle
    r.Draw(gl, c.Commands(), nullptr, 640, 480);
    CHECK(g_rec.uploads == 1 && g_rec.push == 2 && g_rec.pop == 2);
    GlyphAtlas atlas;
    Ini ini;
    ini.Parse("[Atlas]\nWidth = 4\nHeight = 4\nCount = 1\n[Glyphs]\nxbox_A = 0, 0, 4, 4\n");
    CHECK(atlas.Parse(ini));
    atlas.rgba.assign(4 * 4 * 4, 255);
    const int begins = g_rec.begin;
    r.Draw(gl, c.Commands(), &atlas, 640, 480);
    CHECK(g_rec.uploads == 2 && r.AtlasTexture() != 0 && g_rec.begin == begins + 4);   // + the image
    // A full screen through the same table.
    EnhancedSettings s;
    ControlsScreen m;
    m.Open(0);
    OverlayCanvas screen;
    BuildControlsScreen(m, s, DeviceView(), &atlas, 1920, 1080, 1.0f, 0, &screen);
    const int pushes = g_rec.push;
    r.Draw(gl, screen.Commands(), &atlas, 1920, 1080);
    CHECK(g_rec.push == pushes + 1 && g_rec.pop == g_rec.push && g_rec.begin == g_rec.end && g_rec.vertices > 1000);
}

// ---- controller join (game/PadJoin.h) ----------------------------------------------------------------------------

namespace {

struct JoinRig
{
    EnhancedSettings s;
    join::SlotView pads[kMaxLocalPlayers];
    int routed[kMaxLocalPlayers] = { -1, -1, -1, -1 };
    int held[kMaxLocalPlayers] = { -1, -1, -1, -1 };   // as the runtime's routing keeps it (PadRouting::held)
    join::PadJoin j;
    void Plug(int slot, bool on)
    {
        pads[slot].connected = on;
        pads[slot].name = on ? "Xbox 360 Controller" : "";
    }
    void Tick(uint64_t now, bool menus)
    {
        bool c[kMaxLocalPlayers];
        for (int i = 0; i < kMaxLocalPlayers; i++)
            c[i] = pads[i].connected;
        ResolvePadSlots(s.devices, c, routed, held);
        j.Update(now, pads, s, routed, menus);
    }
};

}

static void TestJoin()
{
    // The menu tracker: pages with a selectable element, counted per creation.
    join::MenuTracker mt;
    int a = 0, b = 0;
    mt.Created(&a, true);
    mt.Created(&b, false);
    mt.Created(&a, true);
    CHECK(mt.Count() == 2 && mt.InMenu());
    mt.Released(&b);
    mt.Released(&a);
    CHECK(mt.Count() == 1);
    mt.Released(&a);
    CHECK(!mt.InMenu());

    // Default setup, one controller already connected at start, no menu yet: the offer waits.
    JoinRig r;
    CHECK(r.s.devices[0].keyboard && r.s.devices[0].pad == kPadAuto && !r.s.devices[1].keyboard);
    r.Plug(0, true);
    r.Tick(1000, false);
    CHECK(!r.j.Offer() && r.j.Waiting() == 1 && r.j.Infos().empty());
    CHECK(!r.j.Masks(0, PadButton::South));
    // The title / main menu: Player 1 (default setup, nobody else has a device), Y = Player 2 (Player 1 has the keyboard).
    r.Tick(2000, true);
    CHECK(r.j.Offer() && r.j.Offer()->slot == 0 && r.j.Offer()->player == 1 && r.j.Offer()->second == 2);
    CHECK(r.j.Masks(0, PadButton::South) && r.j.Masks(0, PadButton::North) && !r.j.Masks(0, PadButton::East) &&
          !r.j.Masks(1, PadButton::South));
    // Only that controller's A / Y answer.
    CHECK(!r.j.OnPadButton(1, PadButton::South, 2100, &r.s));
    CHECK(!r.j.OnPadButton(0, PadButton::East, 2100, &r.s));
    CHECK(r.j.OnPadButton(0, PadButton::North, 2100, &r.s));
    CHECK(r.s.devices[1].pad == 1 && r.s.devices[0].pad == kPadAuto && !r.j.Offer());
    CHECK(r.j.Infos().size() == 1 && r.j.Infos()[0].kind == join::ToastKind::Joined && r.j.Infos()[0].player == 2);
    CHECK(r.j.Masks(0, PadButton::North) && r.j.Masks(0, PadButton::South));   // held until released
    r.j.ReleaseInput(0, true);
    CHECK(r.j.Masks(0, PadButton::North));
    r.j.ReleaseInput(0, false);
    CHECK(!r.j.Masks(0, PadButton::North));
    r.Tick(2200, true);
    CHECK(r.routed[1] == 0);

    // A second controller: Player 1 has the keyboard, Player 2 the first pad: the offer names Player 3; A takes it.
    r.Plug(1, true);
    r.Tick(3000, true);
    CHECK(r.j.Offer() && r.j.Offer()->slot == 1 && r.j.Offer()->player == 3 && r.j.Offer()->second == 0);
    CHECK(!r.j.Masks(1, PadButton::North));
    // Ignored: gone after 8 s, nothing changed.
    r.Tick(3000 + join::PadJoin::kOfferMs, true);
    CHECK(!r.j.Offer() && r.s.devices[2].pad == kPadAuto);
    // Info toasts end after 4 s.
    CHECK(r.j.Infos().empty());

    // Disconnect the joined pad: a toast, the choice stays; it comes back: "reconnected", no offer.
    r.Plug(0, false);
    r.Tick(20000, true);
    CHECK(r.j.Infos().size() == 1 && r.j.Infos()[0].kind == join::ToastKind::Disconnected && r.j.Infos()[0].player == 2);
    CHECK(r.s.devices[1].pad == 1);
    r.Plug(0, true);
    r.Tick(21000, true);
    CHECK(r.j.Infos().size() == 1 && r.j.Infos()[0].kind == join::ToastKind::Reconnected && r.j.Infos()[0].player == 2);
    CHECK(!r.j.Offer() && r.j.Waiting() == 0);

    // Four Auto players (offers ignored): one controller goes in a race, the others stay with their players; it comes
    // back: "reconnected" to the same player, no offer.
    JoinRig au;
    for (int i = 0; i < kMaxLocalPlayers; i++)
        au.Plug(i, true);
    au.Tick(100, false);
    for (uint64_t t = 1000; t < 60000; t += join::PadJoin::kOfferMs + 1)
        au.Tick(t, true);
    CHECK(!au.j.Offer() && au.j.Waiting() == 0);
    CHECK(au.routed[0] == 0 && au.routed[1] == 1 && au.routed[2] == 2 && au.routed[3] == 3);
    au.Plug(1, false);
    au.Tick(70000, false);
    CHECK(au.routed[0] == 0 && au.routed[1] == -1 && au.routed[2] == 2 && au.routed[3] == 3);
    CHECK(au.j.Infos().size() == 1 && au.j.Infos()[0].kind == join::ToastKind::Disconnected && au.j.Infos()[0].player == 2);
    au.Plug(1, true);
    au.Tick(71000, false);
    CHECK(au.routed[0] == 0 && au.routed[1] == 1 && au.routed[2] == 2 && au.routed[3] == 3);
    CHECK(au.j.Infos().size() == 1 && au.j.Infos()[0].kind == join::ToastKind::Reconnected && au.j.Infos()[0].player == 2);
    au.Tick(72000, true);
    CHECK(!au.j.Offer() && au.j.Waiting() == 0);
    for (int p = 0; p < kMaxLocalPlayers; p++)
        CHECK(au.s.devices[p].pad == kPadAuto);

    // An offer shown when a race starts goes back to the queue and returns in the next menu.
    JoinRig q;
    q.Plug(2, true);
    q.Tick(100, true);
    CHECK(q.j.Offer() && q.j.Offer()->slot == 2);
    q.Tick(200, false);
    CHECK(!q.j.Offer() && q.j.Waiting() == 1);
    CHECK(!q.j.Masks(2, PadButton::South));
    q.Tick(300, true);
    CHECK(q.j.Offer() && q.j.Offer()->slot == 2 && q.j.Offer()->player == 1);
    // A, with the player's controller bindings cleared: the defaults come back.
    q.s.gamepad[0].ClearAll();
    CHECK(q.j.OnPadButton(2, PadButton::South, 400, &q.s));
    CHECK(q.s.devices[0].pad == 3 && !q.s.gamepad[0].Empty());
    // Chosen elsewhere (the Controls screen) while waiting: the offer goes.
    q.Plug(0, true);
    q.Tick(500, false);
    CHECK(q.j.Waiting() == 1);
    q.s.devices[3].pad = 1;
    q.Tick(600, true);
    CHECK(!q.j.Offer() && q.j.Waiting() == 0);

    // Every player has a device: no offer.
    JoinRig f;
    for (int p = 0; p < kMaxLocalPlayers; p++)
        f.s.devices[p].keyboard = true;
    f.Plug(1, true);
    f.Tick(100, true);
    CHECK(!f.j.Offer() && f.j.Waiting() == 0);

    // Targets: keyboard-only Player 1 with Player 1's controller None still gets the first controller; with a controller
    // of their own the next player without a device.
    {
        EnhancedSettings s;
        int routed[kMaxLocalPlayers] = { -1, -1, -1, -1 };
        int p = 0, y = 0;
        join::JoinTargets(s, routed, 0, &p, &y);
        CHECK(p == 1 && y == 2);
        s.devices[0].keyboard = false;
        join::JoinTargets(s, routed, 0, &p, &y);
        CHECK(p == 1 && y == 0);
        routed[0] = 1;   // Auto feeds Player 1 another controller
        join::JoinTargets(s, routed, 0, &p, &y);
        CHECK(p == 2 && y == 0);
    }

    // Toast layout: top-right corner, inside the window, at every size.
    JoinRig t;
    t.Plug(0, true);
    t.Tick(0, true);
    t.Plug(1, true);
    t.s.devices[1].pad = 2;
    t.Plug(1, false);
    t.Tick(10, true);
    t.Plug(1, true);
    t.Tick(20, true);
    controls::DeviceView dv;
    dv.pads[0].connected = dv.pads[1].connected = true;
    const int sizes[][2] = { { 640, 480 }, { 1920, 1080 }, { 3440, 1440 }, { 320, 240 } };
    for (const auto& sz : sizes)
        for (float hud : { 0.75f, 1.0f }) {
            OverlayCanvas c;
            std::vector<OverlayRect> boxes;
            const int n = join::BuildToasts(t.j, dv, nullptr, sz[0], sz[1], hud, 1000, &c, &boxes);
            CHECK(n == 2 && boxes.size() == 2);
            const OverlayRect win(0, 0, (float)sz[0], (float)sz[1]);
            for (const OverlayCmd& cmd : c.Commands())
                CHECK(cmd.kind == OverlayCmd::Triangle || win.Contains(cmd.rect, 0.5f));
            const float u = std::max(sz[1] / 480.0f * hud, std::min(join::kMinTextPx / 7.0f, sz[0] / 290.0f));   // see BuildToasts
            CHECK(std::fabs(boxes[0].Right() - (sz[0] - 10 * u)) < 0.5f && boxes[0].y < boxes[1].y);
        }
}

int main()
{
    TestNavMaps();
    TestNavigationAndPlayers();
    TestRebindCancelTimeoutClear();
    TestResetAndDuplicates();
    TestDevices();
    TestScrollAndLayout();
    TestCanvas();
    TestJoin();
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
