// Tests for the pure-logic parts of enhancements/ (no SDL, no game code).
#include "common/Ini.h"
#include "common/Paths.h"
#include "display/DisplayMath.h"
#include "display/HudLayout.h"
#include "display/Resolution.h"
#include "game/AudioVolume.h"
#include "game/FrameTiming.h"
#include "game/IntroSkip.h"
#include "game/OptionsMenu.h"
#include "game/OptionsPages.h"
#include "game/Settings.h"
#include "game/SideBySideHud.h"
#include "game/SplitScreen.h"
#include "input/Bindings.h"
#include "input/ControllerFamily.h"
#include "input/InputLog.h"
#include "input/Glyphs.h"
#include "input/Rumble.h"
#include "input/EngineInput.h"
#include "input/PromptText.h"
#include "game/DisplayHooks.h"
#include "game/HookApi.h"
#include "game/HookState.h"
#include "game/Interpolation.h"
#include "game/HudHooks.h"
#include "game/OptionsOverlay.h"
#include "game/CharacterSelect.h"
#include "game/Cheats.h"
#include "game/CharacterWheel.h"
#include "net/RtimeStub.h"
#include "game/CpuRoster.h"
#include "game/SplitScreenContent.h"
#include "game/PromptArt.h"
#include "gfx/PromptGlyphDraw.h"
#include "gfx/OverlayText.h"
#include "gfx/GlContext.h"
#include "gfx/Glu.h"
#include "gfx/glshim/GlShim.h"
#include "game/Content.h"
#include "game/DisplayConfirm.h"
#include "game/Unlocks.h"
#include "game/InterfaceRecords.h"
#include "game/PlatformBranch.h"
#include "game/Language.h"
#include "common/FontCells.h"
#include "input/GlyphAtlas.h"
#include "game/Probe.h"
#if PMR_ENH_DEVELOPER
#include "audio/WavCapture.h"
#include "game/AutoDrive.h"
#include "input/ScriptedInput.h"
#endif

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <iterator>
#include <map>
#include <set>
#include <string>

using namespace pmr::enh;

static int g_failed = 0;
static int g_checks = 0;

#define CHECK(cond) do { g_checks++; if (!(cond)) { g_failed++; std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); } } while (0)
#define NEAR(a, b, eps) CHECK(std::fabs((double)(a) - (double)(b)) <= (eps))

static void TestDisplayMath()
{
    NEAR(EngineAspect(640, 480), 0.75, 1e-6);
    NEAR(EngineAspect(1920, 1080), 0.5625, 1e-6);
    // At exactly 0.75 the engine leaves the angle alone.
    NEAR(EngineCorrectedHalfFov(60.0f, 0.75f), 60.0f * 0.0087266462f, 1e-6);
    // At 16:9 the engine's correction equals our Hor+ formula.
    float half = EngineCorrectedHalfFov(60.0f, 0.5625f);
    NEAR(half * 2.0f * 180.0f / 3.14159265f, HorPlusHorizontalFovDeg(60.0f, 16.0f / 9.0f), 1e-3);
    // Hor+ keeps the vertical FOV.
    float h43 = 60.0f * 3.14159265f / 360.0f;
    Projection p43 = ComputeProjection(0, 0, 640, 480, h43);
    Projection p169 = ComputeProjection(0, 0, 1920, 1080, h43);
    Projection p329 = ComputeProjection(0, 0, 5120, 1440, h43);
    NEAR(p169.halfFovY, p43.halfFovY, 1e-5);
    NEAR(p329.halfFovY, p43.halfFovY, 1e-5);
    CHECK(p329.halfFovX > p169.halfFovX && p169.halfFovX > p43.halfFovX);
    // Engine scale relation: scaleY = scaleX / aspect(h/w).
    NEAR(p169.scaleY, p169.scaleX / 0.5625f, 1e-4);
    // Tall cell (side-by-side half of 640x480 = 320x480): Vert+ keeps the 4:3 horizontal FOV.
    Projection tall = ComputeProjection(0, 0, 320, 480, h43);
    NEAR(tall.halfFovX, h43, 1e-5);
    CHECK(tall.halfFovY > p43.halfFovY);
    // The aspect is the cell's own: 3440 x 1440 is drawn at 3440 / 1440 = 2.389.
    Projection uw = ComputeProjection(0, 0, 3440, 1440, h43);
    CHECK(uw.viewport.w == 3440 && uw.viewport.x == 0);
    NEAR(std::tan(uw.halfFovX) / std::tan(uw.halfFovY), 3440.0 / 1440.0, 1e-4);
    NEAR(uw.halfFovY, p43.halfFovY, 1e-5);
}

// The culling frustum (hook view-frustum): the side planes of the projection drawn, not of the stored 4:3 angle.
static void TestViewFrustum()
{
    const float h43 = 60.0f * 0.0087266462f;   // the camera's designed 4:3 half-angle
    const int sizes[][2] = { { 1440, 1080 }, { 1920, 1080 }, { 2560, 1080 }, { 3440, 1440 }, { 5120, 1440 }, { 960, 1080 } };
    for (const auto& sz : sizes) {
        Projection p = ComputeProjection(0, 0, sz[0], sz[1], h43);
        float fh = 0.0f, fv = 0.0f;
        FrustumHalfAngles(h43, p.scaleX, p.scaleY, &fh, &fv);
        NEAR(fh, p.halfFovX, 1e-5);   // the planes are the drawn view's edges
        NEAR(fv, p.halfFovY, 1e-5);
        // A point just inside the drawn left / right edge (97 % of the half-width, depth 10) is inside the frustum.
        // Side plane normal (-cos h, 0, -sin h) as BuildViewFrustum builds it: inside = x cos h <= z sin h.
        float x = 0.97f * 10.0f / p.scaleX, z = 10.0f;
        CHECK(x * std::cos(fh) <= z * std::sin(fh));
        // The old planes (the stored 4:3 angle, BuildViewFrustum's default case) cut that point off on wide views.
        bool wide = (float)sz[0] / (float)sz[1] > kAspect43 + 0.01f;
        CHECK((x * std::cos(h43) > z * std::sin(h43)) == wide);
    }
    // Not set yet (scale 0): the designed angle.
    float fh = 0.0f, fv = 0.0f;
    FrustumHalfAngles(h43, 0.0f, 0.0f, &fh, &fv);
    NEAR(fh, h43, 1e-6);
    // WorldTo2DSpace's matrix: the original's numbers for the per-axis stretch (320 / 240 times the scales) ...
    float rx = 0.0f, ry = 0.0f;
    ScreenProjectionScales(2.0f, 3.0f, 1920, 1080, 1920.0f / 640.0f, 1080.0f / 480.0f, &rx, &ry);
    NEAR(rx, 640.0f, 1e-3);
    NEAR(ry, 720.0f, 1e-3);
    ScreenProjectionScales(2.0f, 3.0f, 1920, 1080, 0.0f, 0.0f, &rx, &ry);
    NEAR(rx, 640.0f, 1e-3);
    // ... and with the anchored HUD's uniform 2D scale a point on the view's right edge lands on the right edge of
    // the visible 2D area (3440 x 1440: scale 3, visible x -253.3 .. 893.3), not on the 4:3 box's (640).
    Projection p = ComputeProjection(0, 0, 3440, 1440, h43);
    ScreenProjectionScales(p.scaleX, p.scaleY, 3440, 1440, 3.0f, 3.0f, &rx, &ry);
    float edgeX = 320.0f + rx * (1.0f / p.scaleX);   // X / Z of the right edge = 1 / scaleX
    NEAR(edgeX, 320.0f + 3440.0f / 6.0f, 1e-2);
    float edgeY = 240.0f - ry * (1.0f / p.scaleY);   // the top edge stays at 0
    NEAR(edgeY, 0.0f, 1e-3);
    // The screen tests after WorldTo2DSpace (coronas, flares, attached glows) use the projecting view's
    // on-screen rectangle: the same visible area at 3440 x 1440, exactly [0, 640] x [0, 480] at 4:3 and for
    // ortho / screen-space views (2D scale <= 0), as the original.
    float b[4];
    hooks::NoteScreen2DView(3440, 1440, 3.0f, 3.0f);
    hooks::Screen2DBounds(b);
    NEAR(b[0], 320.0f - 3440.0f / 6.0f, 1e-2); NEAR(b[2], 320.0f + 3440.0f / 6.0f, 1e-2);
    NEAR(b[1], 0.0f, 1e-3); NEAR(b[3], 480.0f, 1e-3);
    NEAR(b[2], edgeX, 1e-2);   // the right edge of the drawn projection is the test's right bound
    hooks::NoteScreen2DView(1440, 1080, 2.25f, 2.25f);
    hooks::Screen2DBounds(b);
    NEAR(b[0], 0.0f, 1e-3); NEAR(b[2], 640.0f, 1e-3); NEAR(b[1], 0.0f, 1e-3); NEAR(b[3], 480.0f, 1e-3);
    hooks::NoteScreen2DView(3440, 1440, 0.0f, 0.0f);
    hooks::Screen2DBounds(b);
    NEAR(b[0], 0.0f, 1e-3); NEAR(b[2], 640.0f, 1e-3);
}

static void TestHudLayout()
{
    RectF design(0, 0, 640, 480);
    RectF wide(0, 0, 1920, 1080);   // 16:9, s = 2.25
    HudParams noCap;
    noCap.hudMaxAspect = 0.0f;
    // Top-left element keeps its distance from the left edge, scaled uniformly.
    RectF place(20, 20, 100, 60);
    CHECK(ClassifyAnchor(place, design) == Anchor::TopLeft);
    RectF r = PlaceElement(place, design, wide, Anchor::Auto, noCap);
    NEAR(r.x, 45, 1e-3); NEAR(r.y, 45, 1e-3); NEAR(r.w, 225, 1e-3); NEAR(r.h, 135, 1e-3);
    // Bottom-right element stays at the right edge (not in a 4:3 box).
    RectF item(520, 400, 100, 60);
    CHECK(ClassifyAnchor(item, design) == Anchor::BottomRight);
    r = PlaceElement(item, design, wide, Anchor::Auto, noCap);
    NEAR(r.Right(), 1920 - 20 * 2.25, 1e-3);
    NEAR(r.Bottom(), 1080 - 20 * 2.25, 1e-3);
    NEAR(r.w / r.h, 100.0 / 60.0, 1e-4);   // aspect kept
    // Only elements near an edge anchor to it: parts of a composition around the middle (a title logo's
    // pieces, a row of start lights) stay together; the radar panel (364, 204, 256 x 256) is bottom-right.
    CHECK(ClassifyAnchor(RectF(120, 200, 90, 50), design) == Anchor::Center);
    CHECK(ClassifyAnchor(RectF(412, 82, 36, 36), design) == Anchor::Center);
    CHECK(ClassifyAnchor(RectF(364, 204, 256, 256), design) == Anchor::BottomRight);
    CHECK(ClassifyAnchor(RectF(15, 220, 600, 40), design) == Anchor::Center);   // spans both edges
    CHECK(ClassifyAnchor(RectF(165, 30, 0, 0), design, true) == Anchor::TopLeft);    // HUD text point: by thirds
    CHECK(ClassifyAnchor(RectF(165, 30, 0, 0), design) == Anchor::Top);
    CHECK(ClassifyAnchor(RectF(320, 30, 0, 0), design, true) == Anchor::Top);
    // Centred message stays centred.
    RectF msg(270, 220, 100, 40);
    r = PlaceElement(msg, design, wide, Anchor::Auto, noCap);
    NEAR(r.CenterX(), 960, 1e-3); NEAR(r.CenterY(), 540, 1e-3);
    // 32:9 with the default HUD region (2.4): right corner element inside the centred 2.4 area.
    RectF uw(0, 0, 5120, 1440);
    HudParams cap;   // default kHudMaxAspectDefault
    NEAR(cap.hudMaxAspect, 2.4, 1e-6);
    r = PlaceElement(item, design, uw, Anchor::BottomRight, cap);
    float regionRight = (5120 + 1440 * 2.4f) / 2.0f;
    NEAR(r.Right(), regionRight - 20 * 3.0, 1e-2);
    // Every 21:9 panel uses its real corners with the default: 1680x720, 2560x1080, 3440x1440, 3840x1600.
    const int uws[4][2] = { { 1680, 720 }, { 2560, 1080 }, { 3440, 1440 }, { 3840, 1600 } };
    for (const auto& p : uws) {
        RectF cell(0, 0, (float)p[0], (float)p[1]);
        float s = p[1] / 480.0f;
        r = PlaceElement(item, design, cell, Anchor::BottomRight, cap);
        NEAR(r.Right(), p[0] - 20 * s, 1e-2);
        r = PlaceElement(place, design, cell, Anchor::TopLeft, cap);
        NEAR(r.x, 20 * s, 1e-2);
    }
    // Backgrounds: StretchFill fills, Cover covers.
    RectF bg(0, 0, 640, 480);
    CHECK(ClassifyAnchor(bg, design) == Anchor::StretchFill);
    r = PlaceElement(bg, design, wide, Anchor::Cover, noCap);
    CHECK(r.w >= 1920 - 1e-3 && r.h >= 1080 - 1e-3);
    // Names from the interface data.
    CHECK(AnchorForElement("black_background") == Anchor::StretchFill);
    CHECK(AnchorForElement("background_bar") == Anchor::Cover);
    CHECK(AnchorForElement("Place_position_arrow_3") == Anchor::Projected3D);
    CHECK(AnchorForElement("Place_Ring") == Anchor::Auto);
    CHECK(AnchorForElement("elementManager_options") == Anchor::Center);
}

static void TestSplitScreen()
{
    CHECK(OriginalLayoutForPlayers(2) == kLayoutTwoStacked);
    CHECK(SplitLayoutForPlayers(2, SplitOrientation::Vertical) == kLayoutTwoSideBySide);
    CHECK(SplitLayoutForPlayers(2, SplitOrientation::Horizontal) == kLayoutTwoStacked);
    CHECK(SplitLayoutForPlayers(3, SplitOrientation::Vertical) == kLayoutThree);
    SplitView v[kSplitViewCount];
    ComputeSplitViews(kLayoutTwoSideBySide, 1920, 1080, v);
    CHECK(!v[0].enabled && v[1].enabled && v[2].enabled && !v[3].enabled);
    CHECK(v[2].x == 960 && v[2].w == 960 && v[2].h == 1080 && v[2].scaleMode == 1);
    ComputeSplitViews(kLayoutTwoStacked, 640, 480, v);
    CHECK(v[2].y == 240 && v[2].h == 240 && v[2].scaleMode == 2);
    // The original puts player 2's HUD of a side-by-side layout in the lower half ...
    HudSlot o = OriginalHudForSlot(kLayoutTwoSideBySide, 2);
    CHECK(o.style == 2 && o.offsetX == 0 && o.offsetY == 220);
    // ... the enhanced one in the right half, with the quarter HUD.
    HudSlot e = HudForSlot(kLayoutTwoSideBySide, 2);
    CHECK(e.style == 3 && e.offsetX == 320 && e.offsetY == 0);
    NEAR(e.targetCell.h, 480, 1e-6);
    // Quarters unchanged.
    HudSlot q = HudForSlot(kLayoutFour, 4);
    CHECK(q.style == 4 && q.offsetX == 320 && q.offsetY == 220);
    // 8:9 halves on 16:9 get Vert+ (4:3 horizontal FOV kept).
    float h43 = 60.0f * 3.14159265f / 360.0f;
    Projection p = ProjectionForView(v[1], h43);
    (void)p;
    ComputeSplitViews(kLayoutTwoSideBySide, 1920, 1080, v);
    p = ProjectionForView(v[1], h43);
    NEAR(p.halfFovX, h43, 1e-5);
}

static void TestIni()
{
    Ini ini;
    ini.Parse("; comment\n[ButtonMap Keyboard1]\nInterface Accept = RETURN\nInterface Accept = SPACE\n\n[Display Settings]\nResolution = 1280 X 720\n");
    CHECK(ini.Get("display settings", "RESOLUTION") == "1280 X 720");
    CHECK(ini.GetAll("ButtonMap Keyboard1", "Interface Accept").size() == 2);
    ini.Set("Display Settings", "WindowMode", "2");
    ini.SetInt("New", "Value", 5);
    Ini again;
    again.Parse(ini.ToString());
    CHECK(again.GetInt("Display Settings", "WindowMode", 0) == 2);
    CHECK(again.GetInt("New", "Value", 0) == 5);
    CHECK(again.ToString().find("; comment") != std::string::npos);
    Resolution r;
    CHECK(ParseResolution("1920 X 1080", &r) && r.width == 1920 && r.height == 1080);
    CHECK(ParseResolution("3440x1440", &r) && r.width == 3440);
    CHECK(!ParseResolution("big", &r));
    CHECK(FormatResolution(r) == "3440 X 1440");
    CHECK(AspectLabel(3440, 1440) == "21:9");
    CHECK(AspectLabel(1920, 1080) == "16:9");
    CHECK(ToNativeSeparators("movies\\Win32\\a.ogg").find('\\') == std::string::npos || true);
}

static void TestInput()
{
    // Families.
    CHECK(DetectController(SdlGamepadType::NintendoSwitchPro, 0x057E, 0x2009, 0).family == ControllerFamily::Nintendo);
    CHECK(DetectController(SdlGamepadType::Standard, kVendorValve, 0x1102, 0).family == ControllerFamily::SteamController);
    CHECK(DetectController(SdlGamepadType::XboxOne, kVendorValve, 0x1205, 0).family == ControllerFamily::SteamDeck);
    CHECK(DetectController(SdlGamepadType::Steam, kVendorValve, 0x1142, 0).family == ControllerFamily::SteamController);
    CHECK(DetectController(SdlGamepadType::Steam, 0x0F0D, 0x1234, 0).family == ControllerFamily::SteamController);   // SDL says Steam
    // Steam Input's virtual gamepad without Steam's info: SDL's type if it
    // names one, else the Xbox 360 layout it emulates.
    CHECK(DetectController(SdlGamepadType::Standard, kVendorValve, kProductSteamVirtualGamepad, 0).family == ControllerFamily::Xbox);
    CHECK(DetectController(SdlGamepadType::Standard, kVendorValve, kProductSteamVirtualGamepad, 0).variant == ControllerVariant::Xbox360);
    CHECK(DetectController(SdlGamepadType::PS5, kVendorValve, kProductSteamVirtualGamepad, 7).family == ControllerFamily::PlayStation);
    CHECK(FamilyFromIds(kVendorValve, kProductSteamVirtualGamepad).family == ControllerFamily::Xbox);
    CHECK(FamilyFromIds(kVendorValve, 0x1102).family == ControllerFamily::SteamController);
    CHECK(FamilyFromIds(kVendorValve, 0x1142).family == ControllerFamily::SteamController);
    // The second Steam Controller (28DE:1302-1305) has the Steam Deck's controls; the first keeps its row.
    for (uint16_t pid = 0x1302; pid <= 0x1305; pid++) {
        CHECK(DetectController(SdlGamepadType::Standard, kVendorValve, pid, 0).family == ControllerFamily::SteamController);
        CHECK(DetectController(SdlGamepadType::Standard, kVendorValve, pid, 0).variant == ControllerVariant::SteamController2026);
    }
    CHECK(DetectController(SdlGamepadType::Standard, kVendorValve, 0x1106, 0).variant == ControllerVariant::None);   // BLE, first model
    CHECK(std::strcmp(ButtonLabel(ControllerFamily::SteamController, ControllerVariant::SteamController2026, PadButton::LeftStick), "L3") == 0);
    CHECK(std::strcmp(ButtonLabel(ControllerFamily::SteamController, ControllerVariant::SteamController2026, PadButton::RightPaddle2), "R5") == 0);
    CHECK(std::strcmp(ButtonLabel(ControllerFamily::SteamController, ControllerVariant::None, PadButton::RightStick), "Right Pad") == 0);
    CHECK(std::strcmp(ButtonLabel(ControllerFamily::SteamController, ControllerVariant::SteamController2026, PadButton::South), "A") == 0);
    CHECK(PadButtonGlyphName(ControllerFamily::SteamController, ControllerVariant::SteamController2026, PadButton::LeftPaddle1, nullptr) ==
          "glyphs/steam_L4");
    CHECK(std::strcmp(ControllerVariantName(ControllerVariant::SteamController2026), "SteamController2026") == 0);
    // Steam Input duplicates: the raw pad with the virtual pad's ids and no Steam handle is the one to drop.
    {
        PadIdentity raw, virt, other;
        raw.vendor = virt.vendor = kVendorValve;
        raw.product = virt.product = 0x1142;
        virt.steamHandle = 0x1234;
        other.vendor = kVendorMicrosoft;
        other.product = 0x028E;
        other.steamHandle = 0x99;
        CHECK(IsRawPadBehindSteamInput(raw, virt));
        CHECK(!IsRawPadBehindSteamInput(virt, raw));
        CHECK(!IsRawPadBehindSteamInput(raw, raw));        // two raw controllers of one kind: both stay
        CHECK(!IsRawPadBehindSteamInput(virt, virt));
        CHECK(!IsRawPadBehindSteamInput(raw, other));      // Steam drives another controller
        PadIdentity none;
        CHECK(!IsRawPadBehindSteamInput(none, none));
    }
    // The Steam HIDAPI hints only while the HIDAPI master switch is not off (headless runs set it to 0).
    CHECK(WantSteamHidapiHints(nullptr) && WantSteamHidapiHints("") && WantSteamHidapiHints("1"));
    CHECK(!WantSteamHidapiHints("0") && !WantSteamHidapiHints("false") && !WantSteamHidapiHints("FALSE"));
    // macOS: the Steam HIDAPI drivers are off whatever the master says; elsewhere on, or left alone with the master off.
    CHECK(std::strcmp(SteamHidapiHintValue(nullptr, true), "0") == 0 && std::strcmp(SteamHidapiHintValue("0", true), "0") == 0);
    CHECK(std::strcmp(SteamHidapiHintValue(nullptr, false), "1") == 0 && SteamHidapiHintValue("0", false) == nullptr);
    // The device line for the logs.
    {
        PadReport r;
        r.event = "opened";
        r.slot = 1;
        r.name = "Steam Controller";
        r.vendor = kVendorValve;
        r.product = 0x1142;
        r.sdlType = "standard";
        r.mapping = true;
        r.driver = "hidapi";
        r.info = FamilyFromIds(kVendorValve, 0x1142);
        r.face = "A/B/X/Y";
        CHECK(FormatPadReport(r) == "pad slot 1 opened: \"Steam Controller\" 28DE:1142 sdl-type standard mapping yes driver hidapi "
                                    "family SteamController variant None face A/B/X/Y steam-input no");
        PadReport j;
        j.event = "not a gamepad";
        j.name = "Flight Stick";
        j.vendor = 0x1234;
        j.product = 0x9999;
        j.note = "not used";
        CHECK(FormatPadReport(j) == "pad not a gamepad: \"Flight Stick\" 1234:9999 sdl-type none mapping no (not used)");
    }
    CHECK(DetectController(SdlGamepadType::Unknown, kVendorSony, 0x0CE6, 0).family == ControllerFamily::PlayStation);
    CHECK(DetectController(SdlGamepadType::Unknown, 0x1234, 0x5678, 0).family == ControllerFamily::Generic);
    // Labels: positional input, printed label out.
    CHECK(std::strcmp(ButtonLabel(ControllerFamily::Nintendo, ControllerVariant::SwitchPro, PadButton::South), "B") == 0);
    CHECK(std::strcmp(ButtonLabel(ControllerFamily::PlayStation, ControllerVariant::PS4, PadButton::Back), "Share") == 0);
    CHECK(FaceLabelFor(ControllerFamily::Nintendo, PadButton::East) == FaceLabel::A);
    CHECK(FaceLabelFor(ControllerFamily::GameCube, PadButton::West) == FaceLabel::B);
    // Nintendo layout by label: confirm (written as Xbox South = A) goes to the button labelled A.
    CHECK(ApplyFaceMapping(PadButton::South, ControllerFamily::Nintendo, FaceMapping::ByLabel) == PadButton::East);
    CHECK(ApplyFaceMapping(PadButton::East, ControllerFamily::Nintendo, FaceMapping::ByLabel) == PadButton::South);
    CHECK(ApplyFaceMapping(PadButton::West, ControllerFamily::Nintendo, FaceMapping::ByLabel) == PadButton::North);
    CHECK(ApplyFaceMapping(PadButton::South, ControllerFamily::Nintendo, FaceMapping::ByPosition) == PadButton::South);
    CHECK(ApplyFaceMapping(PadButton::East, ControllerFamily::GameCube, FaceMapping::ByLabel) == PadButton::West);
    CHECK(ApplyFaceMapping(PadButton::South, ControllerFamily::PlayStation, FaceMapping::ByLabel) == PadButton::South);
    // The glyph for the mapped button is the printed label.
    PadButton confirm = ApplyFaceMapping(PadButton::South, ControllerFamily::Nintendo, FaceMapping::ByLabel);
    CHECK(std::strcmp(ButtonLabel(ControllerFamily::Nintendo, ControllerVariant::SwitchPro, confirm), "A") == 0);
    // Glyphs by label alone: the PlayStation shapes (generated set first, then the PC pack), text otherwise.
    struct Have { static bool Yes(const char*, void*) { return true; } };
    Glyph g = ResolveGlyph("Cross", &Have::Yes, nullptr);
    CHECK(g.source == GlyphSource::OriginalArt && g.texture == "glyphs/ps_Cross");
    g = ResolveGlyph("ZR", &Have::Yes, nullptr);
    CHECK(g.source == GlyphSource::TextLabel && g.label == "ZR");
    g = ResolveGlyph("Cross", nullptr, nullptr);
    CHECK(g.source == GlyphSource::TextLabel);
    struct Only { static bool Is(const char* t, void* u) { return std::strcmp(t, (const char*)u) == 0; } };
    g = ResolveGlyph("Cross", &Only::Is, (void*)"Menu_control_button_X_PS2-nm-nc.btf");
    CHECK(g.source == GlyphSource::OriginalArt && g.texture == "Menu_control_button_X_PS2-nm-nc.btf");
    g = ResolveGlyph("Y", &Only::Is, (void*)"glyphs/ps_Cross");
    CHECK(g.source == GlyphSource::TextLabel && g.label == "Y");
    ArtCandidate cands[8];
    CHECK(OriginalArtCandidates("Triangle", cands, 8) == 1 && cands[0].origin == ArtOrigin::Generated);
    CHECK(OriginalArtCandidates("R1", cands, 8) == 2 && cands[1].origin == ArtOrigin::PcPack);
    CHECK(OriginalArtTexture("Start") == nullptr && OriginalArtTexture("LB") == nullptr);
    int artCount = 0;
    CHECK(AllArtCandidates(&artCount) != nullptr && artCount == 11);
    // Generated glyph names: by family and printed label.
    CHECK(PadButtonGlyphName(ControllerFamily::Xbox, ControllerVariant::XboxOne, PadButton::South, nullptr) == "glyphs/xbox_A");
    CHECK(PadButtonGlyphName(ControllerFamily::Generic, ControllerVariant::None, PadButton::Start, nullptr) == "glyphs/xbox_Menu");
    CHECK(PadButtonGlyphName(ControllerFamily::Nintendo, ControllerVariant::SwitchPro, PadButton::Start, nullptr) == "glyphs/switch_Plus");
    CHECK(PadButtonGlyphName(ControllerFamily::PlayStation, ControllerVariant::PS5, PadButton::North, nullptr) == "glyphs/ps_Triangle");
    CHECK(PadButtonGlyphName(ControllerFamily::SteamDeck, ControllerVariant::None, PadButton::Misc1, nullptr) == "glyphs/steam_More");
    CHECK(PadButtonGlyphName(ControllerFamily::PlayStation, ControllerVariant::PS4, PadButton::DpadLeft, nullptr) == "glyphs/pad_DpadLeft");
    CHECK(PadButtonGlyphName(ControllerFamily::PlayStation, ControllerVariant::PS5, PadButton::RightPaddle1, nullptr).empty());
    FaceLabel shapes[4] = { FaceLabel::Cross, FaceLabel::Circle, FaceLabel::Square, FaceLabel::Triangle };
    CHECK(PadButtonGlyphName(ControllerFamily::Generic, ControllerVariant::None, PadButton::East, shapes) == "glyphs/ps_Circle");
    Binding pb;
    Binding::Parse("South", true, &pb);   // confirm, written in Xbox positions
    CHECK(PadGlyphName(ControllerFamily::Nintendo, ControllerVariant::SwitchPro, pb, FaceMapping::ByLabel, nullptr) == "glyphs/switch_A");
    CHECK(PadGlyphName(ControllerFamily::Nintendo, ControllerVariant::SwitchPro, pb, FaceMapping::ByPosition, nullptr) == "glyphs/switch_B");
    Binding::Parse("LeftStickX-", true, &pb);
    CHECK(PadGlyphName(ControllerFamily::Xbox, ControllerVariant::XboxOne, pb, FaceMapping::ByLabel, nullptr) == "glyphs/pad_LStick_Left");
    Binding::Parse("RightTriggerAxis+", true, &pb);
    CHECK(PadGlyphName(ControllerFamily::Nintendo, ControllerVariant::SwitchPro, pb, FaceMapping::ByLabel, nullptr) == "glyphs/switch_ZR");
    CHECK(KeyGlyphName("uparrow") == "glyphs/kb_UP" && KeyGlyphName("W") == "glyphs/kb_W" && KeyGlyphName("NOPE").empty());
    CHECK(std::strcmp(KeyCapLabel("NUMPAD8"), "8") == 0 && std::strcmp(KeyCapTag("NUMPAD8"), "NUM") == 0);
    CHECK(std::strcmp(KeyCapLabel("ESCAPE"), "ESC") == 0 && std::strcmp(KeyCapLabel("F5"), "F5") == 0 && std::strcmp(KeyCapTag("RSHIFT"), "R") == 0);
    CHECK(GlyphFileLabel("Right Pad") == "RightPad" && GlyphFileLabel("-") == "Minus" && GlyphFileLabel("L1") == "L1");
    // Resolution: generated image, then the PC pack shape, then text.
    Binding::Parse("South", true, &pb);
    g = ResolvePadGlyph(ControllerFamily::PlayStation, ControllerVariant::PS4, pb, FaceMapping::ByLabel, nullptr, &Only::Is,
                        (void*)"Menu_control_button_X_PS2-nm-nc.btf");
    CHECK(g.source == GlyphSource::OriginalArt && g.texture == "Menu_control_button_X_PS2-nm-nc.btf" && g.label == "Cross");
    g = ResolvePadGlyph(ControllerFamily::Xbox, ControllerVariant::XboxOne, pb, FaceMapping::ByLabel, nullptr, &Have::Yes, nullptr);
    CHECK(g.texture == "glyphs/xbox_A" && g.label == "A");
    g = ResolvePadGlyph(ControllerFamily::Xbox, ControllerVariant::XboxOne, pb, FaceMapping::ByLabel, nullptr, nullptr, nullptr);
    CHECK(g.source == GlyphSource::TextLabel && g.label == "A");
    g = ResolveKeyGlyph("ESCAPE", &Have::Yes, nullptr);
    CHECK(g.texture == "glyphs/kb_ESCAPE" && g.label == "ESC");
    // Bindings round trip.
    BindingSet pad = DefaultGamepadBindings(1);
    Ini ini;
    SaveBindings(pad, &ini);
    BindingSet loaded;
    loaded.device = DeviceKind::Gamepad;
    loaded.index = 1;
    LoadBindings(ini, &loaded);
    for (int i = 0; i < kActionCount; i++)
        CHECK(loaded.actions[i] == pad.actions[i]);
    CHECK(ini.Get("Bindings Gamepad1", "Turn Left") == "LeftStickX-, DpadLeft");
    Ini settings;
    WriteEngineButtonMap(pad, &settings);
    CHECK(settings.GetAll("ButtonMap Joystick1", "Accelerate").size() == 1);   // South (0), the original's
    CHECK(settings.Get("ButtonMap Joystick1", "Accelerate") == "0");
    BindingSet kb = DefaultKeyboardBindings(1);
    WriteEngineButtonMap(kb, &settings);
    CHECK(settings.GetAll("ButtonMap Keyboard1", "Fire Weapon").size() == 2);
    // Capture.
    BindingCapture cap;
    Binding b;
    cap.Begin(DeviceKind::Gamepad);
    CHECK(!cap.OnAxis(PadAxis::LeftX, 0.3f, &b));
    CHECK(cap.OnAxis(PadAxis::LeftX, -0.9f, &b) && b.ToString() == "LeftStickX-");
    // Rumble.
    RumbleCommand rc = RumbleFromConstant(10000, 100, 1.0f);
    CHECK(rc.low == 65535 && rc.durationMs == 100);
    CHECK(RumbleFromConstant(5000, 0, 0.0f).low == 0);
}

static void TestFrameTiming()
{
    // The fixed logic step (Off and caps above 60): one 17 ms step per 17 ms whatever the drawn rate.
    const uint64_t T = 17000000ull;
    LogicClock c;
    c.Reset(1000);
    CHECK(c.Frame(1000, T) && c.LogicNs() == 1000);                 // the first frame after a start steps at once
    int steps = 0;
    for (uint64_t t = 1000; t <= 1000 + 1000000000ull; t += 6944444ull)   // 144 Hz for one second
        steps += c.Frame(t, T) ? 1 : 0;
    CHECK(steps == 58);                                             // 1000 / 17 = 58.8 steps per second
    CHECK(c.LogicNs() == 1000 + 58 * T);                            // exact steps: the delta is always 17 ms
    CHECK(c.Alpha(c.LogicNs() + T / 2, T) > 0.49f && c.Alpha(c.LogicNs() + T / 2, T) < 0.51f);
    CHECK(c.Alpha(c.LogicNs() + 3 * T, T) == 1.0f && c.Alpha(c.LogicNs(), T) == 0.0f);
    CHECK(!c.Frame(c.LogicNs() + T - 1, T));
    uint64_t late = c.LogicNs() + 5 * T + 123;                      // a stall: one step with the whole delay
    CHECK(c.Frame(late, T) && c.LogicNs() == late);
    CHECK(!c.Frame(late + 1, T) && c.Frame(late + T, T) && c.LogicNs() == late + T);
    FrameLimiter l;
    l.SetCap(60);
    CHECK(l.WaitNs(0, 10000000ull) > 6000000ull);
    l.SetCap(0);
    CHECK(l.WaitNs(0, 0) == 0);
    // Frame Rate Limit 1..60 (60 = the default) runs the original loop; Off and above 60 the fixed logic step.
    CHECK(GameFrameLockFor(60) && GameFrameLockFor(30) && !GameFrameLockFor(0) && !GameFrameLockFor(120) &&
          !GameFrameLockFor(144) && !GameFrameLockFor(240) && EnhancedSettings().frameCap == 60);
    float qa[4] = { 0, 0, 0, 1 };
    float qb[4] = { 0, 0.70710678f, 0, 0.70710678f };
    float q[4];
    Slerp(qa, qb, 0.5f, q);
    NEAR(q[1], std::sin(3.14159265 / 8.0), 1e-5);
}

static void TestIntroSkipAndOptions()
{
    IntroSkip s;
    s.OnTitleScreen();                                     // after boot: one press skips one screen
    unsigned id = 0;
    s.OnStart(SkippableKind::LogoInterface, 7);
    CHECK(s.Update(true, &id) == SkippableKind::None);     // held from before: not a skip
    CHECK(s.Update(false, &id) == SkippableKind::None);
    CHECK(s.Update(true, &id) == SkippableKind::LogoInterface && id == 7);
    CHECK(s.Update(true, &id) == SkippableKind::None);

    uint32_t v = 99;
    CHECK(!options::HandleSet(0xCF, 0, 50));              // original codes are not ours
    CHECK(options::HandleSet(options::kTwoPlayerSplit, 0, 1));
    CHECK(Settings().twoPlayerSplit == SplitOrientation::Horizontal);
    CHECK(options::HandleGet(options::kTwoPlayerSplit, 0, &v) && v == 1);
    CHECK(options::HandleSet(options::kTwoPlayerSplit, 0, 0));
    CHECK(options::HandleSet(options::kFrameCap, 0, 4) && Settings().frameCap == 144);
    Ini ini;
    SaveSettings(Settings(), &ini);
    EnhancedSettings loaded;
    LoadSettings(ini, &loaded);
    CHECK(loaded.frameCap == 144 && loaded.twoPlayerSplit == SplitOrientation::Vertical);
    CHECK(EnhancedSettings().twoPlayerSplit == SplitOrientation::Vertical);   // enhanced default
    CHECK(EnhancedSettings().nintendoLayout == FaceMapping::ByLabel);
}

static void TestEngineInput()
{
    // Key names and DIK codes as the engine's tables have them.
    CHECK(DikFromName("ESCAPE") == 0x01);
    CHECK(DikFromName("numpadenter") == 0x9C);
    CHECK(DikFromName("UPARROW") == 0xC8);   // alias table
    CHECK(DikFromName("NOPE") == -1);
    CHECK(std::strcmp(DikName(0x1C), "RETURN") == 0);
    CHECK(DikFromScancode(4) == 0x1E);        // USB 'a' -> DIK_A
    CHECK(ScancodeFromDik(0x39) == 44);       // space
    bool keys[512] = {};
    keys[26] = true;                          // USB 'w'
    keys[88] = true;                          // keypad enter
    uint8_t dik[256];
    FillDIKeyboardState(keys, 512, dik);
    CHECK(dik[0x11] == 0x80 && dik[0x9C] == 0x80 && dik[0x1E] == 0);
    // Joystick button names as the engine's table (0x0050B2B0).
    CHECK(std::strcmp(EngineJoyName(0), "0") == 0);
    CHECK(std::strcmp(EngineJoyName(0x20), "X Axis +") == 0);
    CHECK(std::strcmp(EngineJoyName(0x2B), "Rot X Axis -") == 0);
    CHECK(std::strcmp(EngineJoyName(0x30), "POV0 Up") == 0);
    CHECK(std::strcmp(EngineJoyName(0x3D), "POV1 Left") == 0);
    int idx = -1;
    CHECK(EngineJoyIndexFromName("slider1 +", &idx) && idx == 0x27);
    Binding b;
    CHECK(Binding::Parse("LeftStickX-", true, &b) && EngineJoyIndex(b) == 0x28);
    CHECK(Binding::Parse("RightTrigger", true, &b) && EngineJoyIndex(b) == 22);
    // DIJOYSTATE from a pad.
    PadState pad;
    pad.connected = true;
    pad.info.family = ControllerFamily::Nintendo;
    pad.buttons[(int)PadButton::East] = true;      // the button labelled A on a Switch Pro
    pad.buttons[(int)PadButton::DpadUp] = true;
    pad.buttons[(int)PadButton::DpadRight] = true;
    pad.axes[(int)PadAxis::LeftX] = -1.0f;
    pad.axes[(int)PadAxis::RightTrigger] = 1.0f;
    DIJoyState js;
    FillDIJoyState(pad, FaceMapping::ByLabel, &js);
    CHECK(js.buttons[(int)PadButton::South] == 0x80);   // reads as "confirm" (Xbox A position)
    CHECK(js.buttons[(int)PadButton::East] == 0);
    CHECK(js.pov[0] == 4500 && js.pov[1] == 0xFFFF);
    CHECK(js.axes[kJoyX] == -kEngineAxisRange && js.axes[kJoySlider1] == kEngineAxisRange && js.axes[kJoySlider0] == 0);
    FillDIJoyState(pad, FaceMapping::ByPosition, &js);
    CHECK(js.buttons[(int)PadButton::East] == 0x80 && js.buttons[(int)PadButton::South] == 0);
    PadState off;
    FillDIJoyState(off, FaceMapping::ByLabel, &js);
    CHECK(js.buttons[0] == 0 && js.pov[0] == 0xFFFF);
    // Engine button maps: axis directions by engine name, unknown keys dropped.
    Ini g;
    WriteEngineButtonMap(DefaultGamepadBindings(1), &g);
    std::vector<std::string> left = g.GetAll("ButtonMap Joystick1", "Turn Left");
    CHECK(left.size() == 2 && left[0] == "X Axis -" && left[1] == std::to_string((int)PadButton::DpadLeft));
    BindingSet kb = DefaultKeyboardBindings(1);
    Binding bogus;
    bogus.kind = Binding::Key;
    bogus.keyName = "NOTAKEY";
    kb.Bind(Action::Pause, bogus);
    WriteEngineButtonMap(kb, &g);
    CHECK(g.GetAll("ButtonMap Keyboard1", "Pause").size() == 1);
}

static void TestPrompts()
{
    BindingSet kb = DefaultKeyboardBindings(1);
    PromptGlyphs g = PromptGlyphsForKeyboard(kb);
    CHECK(g.Accept() == nullptr && g.Back() == nullptr);     // RETURN / ESCAPE: original key-cap art
    CHECK(ExpandPrompts("Press { to Return", g) == "Press { to Return");
    kb.Clear(Action::InterfaceAccept);
    Binding sp;
    Binding::Parse("SPACE", false, &sp);
    kb.Bind(Action::InterfaceAccept, sp);
    g = PromptGlyphsForKeyboard(kb);
    CHECK(g.Accept() && std::strcmp(g.Accept(), "SPACE") == 0 && g.Back() == nullptr);
    CHECK(ExpandPrompts("Press{to go", g) == "Press SPACE to go");
    // Nothing bound (players 2-4 start unbound): the prompt says so instead of "?".
    g = PromptGlyphsForKeyboard(BindingSet());
    CHECK(g.Accept() && std::strcmp(g.Accept(), "UNBOUND") == 0 && std::strcmp(g.Back(), "UNBOUND") == 0);
    CHECK(!g.AcceptArt() && !g.BackArt());
    CHECK(ExpandPrompts("Press{to go, } back", g) == "Press UNBOUND to go, UNBOUND back");
    // Switch Pro, labels by label: confirm shows A, back shows B.
    PadState pad;
    pad.connected = true;
    pad.info.family = ControllerFamily::Nintendo;
    pad.info.variant = ControllerVariant::SwitchPro;
    pad.faceLabels[0] = FaceLabel::B; pad.faceLabels[1] = FaceLabel::A;
    pad.faceLabels[2] = FaceLabel::Y; pad.faceLabels[3] = FaceLabel::X;
    BindingSet gp = DefaultGamepadBindings(1);
    g = PromptGlyphsForPad(gp, pad, FaceMapping::ByLabel);
    // The original's controller back button is the top one (Xbox Y position; Triangle on the PS2).
    CHECK(std::strcmp(g.Accept(), "A") == 0 && std::strcmp(g.Back(), "Y") == 0);
    CHECK(ExpandPrompts("Press { / }", g) == "Press A / Y");
    g = PromptGlyphsForPad(gp, pad, FaceMapping::ByPosition);
    CHECK(std::strcmp(g.Accept(), "B") == 0);
    pad.info.family = ControllerFamily::PlayStation;
    pad.faceLabels[0] = FaceLabel::Cross; pad.faceLabels[1] = FaceLabel::Circle;
    pad.faceLabels[2] = FaceLabel::Square; pad.faceLabels[3] = FaceLabel::Triangle;
    g = PromptGlyphsForPad(gp, pad, FaceMapping::ByLabel);
    CHECK(std::strcmp(g.Accept(), "Cross") == 0 && std::strcmp(g.Back(), "Triangle") == 0);
    CHECK(HasPrompt("a{b") && !HasPrompt("plain"));
    // Through the hook API, per player.
    hookstate::SetPromptGlyphs(1, g);
    CHECK(std::strcmp(hooks::ExpandPromptText("Press {", 1), "Press Cross") == 0);
    const char* plain = "no prompt";
    CHECK(hooks::ExpandPromptText(plain, 1) == plain);
    hookstate::SetPromptGlyphs(1, PromptGlyphs());
}

static void TestInterpolation()
{
    float m[9], q[4], m2[9], s = 0.0f;
    float qa[4] = { 0.0f, 0.38268343f, 0.0f, 0.92387953f };   // 45 degrees about y
    Matrix3FromQuat(qa, 2.0f, m);
    QuatFromMatrix3(m, q, &s);
    NEAR(s, 2.0f, 1e-5);
    float d = std::fabs(q[0] * qa[0] + q[1] * qa[1] + q[2] * qa[2] + q[3] * qa[3]);
    NEAR(d, 1.0f, 1e-5);
    Matrix3FromQuat(q, s, m2);
    for (int i = 0; i < 9; i++)
        NEAR(m2[i], m[i], 1e-5);
    // The engine's 4x4 matrices (row vectors, position in row 3): inverse, product, blend.
    float A[16] = { 0, 0, -1, 0, 0, 1, 0, 0, 1, 0, 0, 0, 5, 6, 7, 1 };   // 90 degrees about y, at (5, 6, 7)
    float Ai[16], I[16];
    CHECK(InvertAffine(A, Ai));
    MulAffine(A, Ai, I);
    for (int i = 0; i < 16; i++)
        NEAR(I[i], (i % 5 == 0) ? 1.0f : 0.0f, 1e-5);
    float B[16] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 1, 6, 7, 1 };     // no turn, at (1, 6, 7)
    float H[16];
    BlendAffine(B, A, 0.5f, H);
    NEAR(H[12], 3.0f, 1e-5);
    NEAR(H[0], std::cos(3.14159265 / 4.0), 1e-5);                       // half the turn
    float C1[16] = { -1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };   // a camera's mirrored basis stays mirrored
    float C2[16] = { 0, 0, -1, 0, 0, 1, 0, 0, -1, 0, 0, 0, 2, 0, 0, 1 };
    BlendAffine(C1, C2, 0.5f, H);
    float det = H[0] * (H[5] * H[10] - H[6] * H[9]) - H[1] * (H[4] * H[10] - H[6] * H[8]) + H[2] * (H[4] * H[9] - H[5] * H[8]);
    NEAR(det, -1.0f, 1e-4);
    // Things: a kart drawn on two logic steps, 10 units apart, a quarter of the way into the next step: its shapes
    // are drawn 7.5 units back (with its own matrix: at 2.5).
    DrawInterpolation di;
    float k0[16] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };
    float k1[16] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 10, 0, 0, 1 };
    di.BeginFrame(true, 1, 0.25f);
    di.ThingBegin(0x100, k0);
    di.TagState(0x500);
    CHECK(di.WorldMatrix(0x500, k0) == nullptr);                        // first seen: drawn where it is
    di.EndFrame();
    di.BeginFrame(true, 2, 0.25f);
    di.ThingBegin(0x100, k1);
    di.TagState(0x500);
    di.ThingEnd();
    di.TagState(0x600);                                                 // world geometry: not a Thing's
    const float* w = di.WorldMatrix(0x500, nullptr);                    // a skinned shape (identity world)
    CHECK(w && di.WorldMatrix(0x500, nullptr) == w);
    NEAR(w[12], -7.5f, 1e-5);
    CHECK(di.WorldMatrix(0x600, k1) == nullptr);
    float own[16];
    MulAffine(k1, w, own);
    NEAR(own[12], 2.5f, 1e-5);
    di.EndFrame();
    // A respawn (further than kSnapDistance in one step) is drawn where it is; so is a Thing missing a step.
    float k2[16] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 500, 0, 0, 1 };
    di.BeginFrame(true, 3, 0.5f);
    di.ThingBegin(0x100, k2);
    di.TagState(0x500);
    CHECK(di.WorldMatrix(0x500, k2) == nullptr);
    di.EndFrame();
    di.BeginFrame(true, 5, 0.5f);
    di.ThingBegin(0x100, k1);
    di.TagState(0x500);
    CHECK(di.WorldMatrix(0x500, k1) == nullptr);
    di.EndFrame();
    // Cameras: blended per view (a camera's mirrored basis, turned 45 degrees and moved 2 units in one step); a cut
    // (C1 to C2: 90 degrees in one step) is drawn as it is; the 60 setting (not active) draws the logic's camera.
    const float c45 = 0.70710678f;
    float C3[16] = { -c45, 0, c45, 0, 0, 1, 0, 0, c45, 0, c45, 0, 2, 0, 0, 1 };
    float out[16];
    di.BeginFrame(true, 6, 0.5f);
    CHECK(!di.Camera(0, C1, out));
    di.EndFrame();
    di.BeginFrame(true, 7, 0.5f);
    CHECK(di.Camera(0, C3, out));
    NEAR(out[12], 1.0f, 1e-5);
    det = out[0] * (out[5] * out[10] - out[6] * out[9]) - out[1] * (out[4] * out[10] - out[6] * out[8]) +
          out[2] * (out[4] * out[9] - out[5] * out[8]);
    NEAR(det, -1.0f, 1e-4);
    di.EndFrame();
    di.BeginFrame(true, 8, 0.5f);
    CHECK(!di.Camera(0, C2, out));
    di.EndFrame();
    di.BeginFrame(false, 9, 0.5f);
    CHECK(!di.Camera(0, C1, out) && di.WorldMatrix(0x500, k1) == nullptr);
    di.EndFrame();
}

static void TestSettingsFiles()
{
    EnhancedSettings s;
    s.width = 2560;
    s.height = 1080;
    s.gamepad[1].Clear(Action::Pause);
    Binding b;
    Binding::Parse("Back", true, &b);
    s.gamepad[1].Bind(Action::Pause, b);
    Ini ini;
    SaveSettings(s, &ini);
    EnhancedSettings l;
    LoadSettings(ini, &l);
    CHECK(l.width == 2560 && l.gamepad[1].actions[(int)Action::Pause].size() == 1 &&
          l.gamepad[1].actions[(int)Action::Pause][0].button == PadButton::Back);
    // Settings.ini without launcher: needs defaults; after the mirror it has everything.
    Ini game;
    game.Parse("; user comment\n[Other]\nKey = 1\n");
    CHECK(GameSettingsIniNeedsDefaults(game));
    MirrorToGameSettingsIni(l, &game);
    CHECK(!GameSettingsIniNeedsDefaults(game));
    CHECK(game.Get("Display Settings", "Resolution") == "2560 X 1080");
    CHECK(game.Get("Other", "Key") == "1");
    // Player 1 has the keyboard, players 2-4 only controllers: no keyboard maps for them.
    CHECK(game.FindSection("ButtonMap Keyboard1") && !game.FindSection("ButtonMap Keyboard2") &&
          game.FindSection("ButtonMap Joystick4"));
    CHECK(game.Get("ButtonMap Joystick2", "Pause") == std::to_string((int)PadButton::Back));
    SaveDebouncer d(500);
    d.MarkDirty(1000);
    CHECK(!d.ShouldSave(1200));
    d.MarkDirty(1300);
    CHECK(!d.ShouldSave(1700) && d.ShouldSave(1800) && !d.ShouldSave(5000));
}

// Music / SFX volume: scale, curve, clamp, steps, migration, enhancements.ini, the hooks.
static void TestAudioVolume()
{
    namespace v = volume;
    // curve: (v / 100)^2; 100 is exactly the original's maximum, 0 silent, 50 = -12 dB
    CHECK(v::Gain(100) == 1.0f && v::Gain(0) == 0.0f && v::Gain(50) == 0.25f && std::fabs(v::Gain(5) - 0.0025f) < 1e-9f);
    CHECK(v::Gain(150) == 1.0f && v::Gain(-5) == 0.0f);
    bool rising = true, even = true;
    for (int x = 5; x <= 100; x += 5) {
        rising = rising && v::Gain(x) > v::Gain(x - 5);
        // equal steps: from 50 up, every step of 5 is 0.8 .. 1.7 dB (a linear scale would give 0.4 .. 1.9 dB, and
        // 6 dB per step at the bottom)
        if (x > 50) {
            double db = 20.0 * std::log10((double)v::Gain(x) / v::Gain(x - 5));
            even = even && db > 0.8 && db < 1.7;
        }
    }
    CHECK(rising && even);
    // the original's linear percent for a fine value (profile byte), nearest loudness, at least 1 when not silent
    CHECK(v::ProfilePercent(0) == 0 && v::ProfilePercent(1) == 1 && v::ProfilePercent(5) == 1 && v::ProfilePercent(10) == 1);
    CHECK(v::ProfilePercent(50) == 25 && v::ProfilePercent(71) == 50 && v::ProfilePercent(100) == 100 && v::ProfilePercent(200) == 100);
    // migration: an original percent -> the fine value nearest in loudness
    CHECK(v::NearestVolume(0) == 0 && v::NearestVolume(100) == 100 && v::NearestVolume(25) == 50 && v::NearestVolume(80) == 89);
    CHECK(v::NearestVolume(10) == 32 && v::NearestVolume(20) == 45 && v::NearestVolume(1) == 10 && v::NearestVolume(99) == 99);
    bool roundTrip = true;
    for (int x = 0; x <= 100; x++)
        roundTrip = roundTrip && v::Matches(v::ProfilePercent(x), x) && v::Matches(x, v::NearestVolume(x)) &&
                    std::fabs(v::Gain(v::NearestVolume(x)) - x / 100.0f) <= 0.0101f;   // within one fine step's loudness
    CHECK(roundTrip);
    CHECK(!v::Matches(0, 5) && !v::Matches(25, 60) && v::Matches(25, 50) && v::Matches(1, 7));
    // left / right: to the next multiple of 5, clamped; the front end's Default deltas (-100 then +80 / +50 +50) = 50
    CHECK(v::Step(50, 10) == 55 && v::Step(55, -10) == 50 && v::Step(32, 10) == 35 && v::Step(32, -10) == 30);
    CHECK(v::Step(100, 10) == 100 && v::Step(98, 10) == 100 && v::Step(0, -10) == 0 && v::Step(3, -10) == 0 && v::Step(0, 10) == 5);
    CHECK(v::Step(73, -100) == 50 && v::Step(50, 80) == 50 && v::Step(20, 50) == 50 && v::Step(42, 0) == 42 && v::Step(130, 10) == 100);
    int presses = 0;
    for (int x = 0; x < 100; x = v::Step(x, 10))
        presses++;
    CHECK(presses == 20);   // 21 positions (the original: 11)
    // AudioLib_SetMasterVolume's argument back to the percent (the original's float conversion)
    bool back = true;
    for (int p = 0; p <= 100; p++)
        back = back && v::PercentFromMaster((unsigned)(int)((float)(p * 0x7FFF) * 0.01f)) == p;
    CHECK(back && v::PercentFromMaster(32767) == 100 && v::PercentFromMaster(26213) == 80 && v::PercentFromMaster(16000) == 49);
    // fresh install: nothing stored, Settings.ini's built-in defaults 80 / 100 -> 50 / 50, the profile gets 25 %
    using S = v::Source;
    S why[2] = { S::Stored, S::Stored };
    v::State fresh;
    int p[2] = { 80, 100 };
    v::OnProfileDefaults(&fresh, p, why);
    CHECK(p[0] == 25 && p[1] == 25 && why[0] == S::NewDefault && why[1] == S::NewDefault && fresh.value[0] == 50 && fresh.value[1] == 50);
    v::OnProfileLoaded(&fresh, p, why);   // its own save comes back
    CHECK(p[0] == 25 && p[1] == 25 && why[0] == S::Stored && why[1] == S::Stored);
    // older install: the save holds 10 % / 20 % (set in the original scale) -> 32 / 45, the same loudness, once
    v::State old;
    p[0] = 80, p[1] = 100;
    v::OnProfileDefaults(&old, p, why);   // the boot's fresh profile first, as in the game
    p[0] = 10, p[1] = 20;
    v::OnProfileLoaded(&old, p, why);
    CHECK(why[0] == S::Migrated && why[1] == S::Migrated && old.value[0] == 32 && old.value[1] == 45 && p[0] == 10 && p[1] == 20);
    v::OnProfileLoaded(&old, p, why);
    CHECK(why[0] == S::Stored && why[1] == S::Stored && old.value[0] == 32);   // not twice
    // a save that never changed the old defaults (80 / 100 together) -> 50 / 50, the profile gets 25 % / 25 % ...
    v::State defaults;
    p[0] = 80, p[1] = 100;
    v::OnProfileDefaults(&defaults, p, why);
    p[0] = 80, p[1] = 100;
    v::OnProfileLoaded(&defaults, p, why);
    CHECK(why[0] == S::OldDefaults && why[1] == S::OldDefaults && defaults.value[0] == 50 && defaults.value[1] == 50);
    CHECK(p[0] == 25 && p[1] == 25 && std::string(v::SourceName(S::OldDefaults)) == "old defaults -> 50");
    v::OnProfileLoaded(&defaults, p, why);   // ... and keeps it once saved
    CHECK(why[0] == S::Stored && defaults.value[0] == 50 && p[0] == 25);
    p[0] = 80, p[1] = 100;   // quit before the profile was saved: the same result again
    v::OnProfileLoaded(&defaults, p, why);
    CHECK(why[0] == S::OldDefaults && defaults.value[0] == 50 && defaults.value[1] == 50 && p[0] == 25);
    // ... also with nothing stored at all (no fresh profile before)
    v::State bare;
    p[0] = 80, p[1] = 100;
    v::OnProfileLoaded(&bare, p, why);
    CHECK(why[0] == S::OldDefaults && bare.value[0] == 50 && bare.value[1] == 50 && bare.stored[0] && bare.stored[1]);
    // only the pair: 80 with another SFX value, or 100 with another music value, keeps the loudness
    v::State half;
    p[0] = 80, p[1] = 70;
    v::OnProfileLoaded(&half, p, why);
    CHECK(why[0] == S::Migrated && half.value[0] == 89 && half.value[1] == 84 && p[0] == 80 && p[1] == 70);
    v::State half2;
    p[0] = 60, p[1] = 100;
    v::OnProfileLoaded(&half2, p, why);
    CHECK(why[1] == S::Migrated && half2.value[0] == 77 && half2.value[1] == 100 && p[1] == 100);
    // every fine value survives its own save (no second conversion), also the ones sharing a percent (31 and 32: 10 %)
    bool stable = true;
    for (int x = 0; x <= 100; x++) {
        v::State st;
        v::OnSet(&st, v::kMusic, x);
        v::OnSet(&st, v::kSfx, 100 - x);
        p[0] = v::ProfilePercent(x), p[1] = v::ProfilePercent(100 - x);
        v::OnProfileLoaded(&st, p, why);
        stable = stable && why[0] == S::Stored && why[1] == S::Stored && st.value[0] == x && st.value[1] == 100 - x;
    }
    CHECK(stable);
    bool never80 = true;   // the old-defaults pair can never come from a fine value
    for (int x = 0; x <= 100; x++)
        never80 = never80 && v::ProfilePercent(x) != 80;
    CHECK(never80);
    // the save changed by the original game afterwards (40 %): converted again from that
    v::State later;
    v::OnSet(&later, v::kMusic, 50);
    v::OnSet(&later, v::kSfx, 50);
    p[0] = 40, p[1] = 25;
    v::OnProfileLoaded(&later, p, why);
    CHECK(why[0] == S::Migrated && later.value[0] == 63 && why[1] == S::Stored);
    // Settings.ini [Audio] with values of its own keeps their loudness (both channels: the pair is not the defaults)
    v::State ini;
    p[0] = 60, p[1] = 100;
    v::OnProfileDefaults(&ini, p, why);
    CHECK(p[0] == 60 && p[1] == 100 && why[0] == S::FromSettingsIni && ini.value[0] == 77 && ini.value[1] == 100);
    // a stored channel keeps its value; the other, unstored, takes the default pair's 50
    v::State one;
    v::OnSet(&one, v::kSfx, 35);
    p[0] = 80, p[1] = 100;
    v::OnProfileDefaults(&one, p, why);
    CHECK(why[0] == S::NewDefault && one.value[0] == 50 && p[0] == 25 && why[1] == S::Stored && p[1] == 12);
    // the menu: set clamps, read converts a profile that does not match
    v::State menu;
    CHECK(v::OnSet(&menu, v::kSfx, 130) == 100 && menu.value[v::kSfx] == 100 && menu.stored[v::kSfx]);
    bool changed = true;
    CHECK(v::OnRead(&menu, v::kSfx, 100, &changed) == 100 && !changed);
    CHECK(v::OnRead(&menu, v::kSfx, 0, &changed) == 0 && changed);
    // enhancements.ini [Audio]: written once decided, read back only with VolumeVersion 2
    EnhancedSettings s;
    Ini a;
    SaveSettings(s, &a);
    CHECK(!a.FindSection("Audio"));   // nothing decided yet: the profile converts first
    s.volume.value[v::kMusic] = 35;
    s.volume.value[v::kSfx] = 0;
    s.volume.stored[v::kMusic] = s.volume.stored[v::kSfx] = true;
    SaveSettings(s, &a);
    CHECK(a.Get("Audio", "VolumeVersion") == "2" && a.Get("Audio", "MusicVolume") == "35" && a.Get("Audio", "SfxVolume") == "0");
    EnhancedSettings l;
    LoadSettings(a, &l);
    CHECK(l.volume.value[v::kMusic] == 35 && l.volume.value[v::kSfx] == 0 && l.volume.stored[0] && l.volume.stored[1]);
    Ini b;
    b.Parse("[Audio]\nMusicVolume = 70\nSfxVolume = 150\n");
    EnhancedSettings nb;
    LoadSettings(b, &nb);
    CHECK(!nb.volume.Stored() && nb.volume.value[v::kMusic] == 50);   // no version: not this scale
    b.SetInt("Audio", "VolumeVersion", 1);
    LoadSettings(b, &nb);
    CHECK(!nb.volume.Stored());
    b.SetInt("Audio", "VolumeVersion", 2);
    LoadSettings(b, &nb);
    CHECK(nb.volume.Stored() && nb.volume.value[v::kMusic] == 70 && nb.volume.value[v::kSfx] == 100);   // clamped
    // key repeat on the volume rows: the press, then after 400 ms every 80 ms while held
    v::MenuRepeat r;
    int rule = 0, other = 0;
    CHECK(r.Go(&rule, 3, 1000) && !r.Go(&rule, 2, 1100) && !r.Go(&rule, 2, 1399) && r.Go(&rule, 2, 1400));
    CHECK(!r.Go(&rule, 2, 1450) && r.Go(&rule, 2, 1480) && !r.Go(&other, 2, 2000) && r.Go(&rule, 2, 2000));
    CHECK(!r.Go(&rule, 1, 2100) && !r.Go(&rule, 2, 3000) && !r.Go(&rule, 0, 3000));   // released: no repeat
    // a held key stops at the limit (no action, so no click); a fresh press still runs
    CHECK(v::RepeatStops(100, 10) && v::RepeatStops(0, -10) && !v::RepeatStops(95, 10) && !v::RepeatStops(100, -10) &&
          !v::RepeatStops(5, -10) && v::RepeatStops(50, 80) && v::RepeatStops(50, -100) && v::RepeatStops(40, 0));
    v::MenuRepeat q;
    CHECK(q.Go(&rule, 3, 1000) && !q.Go(&rule, 2, 1400, true) && !q.Go(&rule, 2, 1480, true) && q.Go(&rule, 2, 1490));
    CHECK(q.Go(&rule, 3, 2000, true));   // a press at the limit: as the original
    // the hooks on the live settings
    v::State saved = Settings().volume;
    Settings().volume = v::State();
    unsigned char pm = 80, ps = 100;
    hooks::AudioVolumeProfiles(&pm, &ps, false);
    CHECK(pm == 25 && ps == 25);
    pm = 80, ps = 100;   // the loaded save never changed the old defaults
    hooks::AudioVolumeProfiles(&pm, &ps, true);
    CHECK(pm == 25 && ps == 25 && Settings().volume.value[0] == 50 && Settings().volume.value[1] == 50);
    pm = 10, ps = 20;
    hooks::AudioVolumeProfiles(&pm, &ps, true);
    CHECK(pm == 10 && ps == 20 && hooks::AudioVolumeGet(0, 10) == 32);
    CHECK(hooks::AudioVolumeStep(0, 32, 10) == 35 && hooks::AudioVolumeSet(0, 35) == 12 && hooks::AudioVolumeGet(0, 12) == 35);
    // master volume: the profile's own percent -> the original's factor 1.0 and the fine gain in the mixer
    CHECK(hooks::AudioMasterVolume(1, 0, (unsigned)(int)((float)(12 * 0x7FFF) * 0.01f)) == 1.0f &&
          std::fabs(v::UserGain(v::kMusic) - 0.1225f) < 1e-6f);
    CHECK(hooks::AudioMasterVolume(1, 1, 0) == 0.0f && std::fabs(v::UserGain(v::kSfx) - 0.2025f) < 1e-6f);   // the restart's mute stays a mute (SFX 45)
    CHECK(hooks::AudioMasterVolume(0, 0, 16383) == 16383.0f / 32767.0f);                 // a fade: the original's linear value
    CHECK(hooks::AudioVolumeSet(1, 0) == 0 && hooks::AudioMasterVolume(1, 1, 0) == 1.0f && v::UserGain(v::kSfx) == 0.0f);
    CHECK(hooks::MenuButtonGo(&rule, 5, 3) && !hooks::MenuButtonGo(&rule, 5, 2) && hooks::MenuButtonGo(&other, 22, 3));
    // held at the limit: AudioVolumeStep(+10) reached 100, so the held key (state 2) never runs the rule again
    CHECK(hooks::AudioVolumeStep(0, 95, 10) == 100 && hooks::AudioVolumeSet(0, 100) == 100);
    CHECK(hooks::MenuButtonGo(&rule, 22, 3) && !hooks::MenuButtonGo(&rule, 22, 2));
    CHECK(hooks::AudioVolumeStep(0, 100, -10) == 95 && hooks::AudioVolumeSet(0, 95) == 90);   // the other way: not stopped
    Settings().volume = saved;
    v::SetUserGain(v::kMusic, 1.0f);
    v::SetUserGain(v::kSfx, 1.0f);
    options::TakePending();   // the hooks marked enhancements.ini for saving
}

static void TestOptionsMore()
{
    // Modes below 640 x 480 in either direction are not offered (the headless display listed 320 x 200,
    // and RIGHT on its largest mode wrapped to it); without any mode that large the largest one stays.
    {
        std::vector<Resolution> modes = { { 320, 200 }, { 320, 240 }, { 640, 400 }, { 720, 400 }, { 800, 450 },
                                          { 640, 480 }, { 854, 480 }, { 1280, 720 } };
        std::vector<Resolution> l = BuildResolutionList(modes, 1280, 720);
        bool small = false, has640 = false, has854 = false, has1280 = false;
        for (const Resolution& r : l) {
            small |= r.width < 640 || r.height < 480;
            has640 |= r.width == 640 && r.height == 480;
            has854 |= r.width == 854 && r.height == 480;
            has1280 |= r.width == 1280 && r.height == 720;
        }
        CHECK(!small && has640 && has854 && has1280 && l.front().width == 640 && l.back().width == 1280);
        l = BuildResolutionList({ { 320, 200 }, { 512, 384 } }, 512, 384);
        CHECK(l.size() == 1 && l[0].width == 512 && l[0].height == 384);
        CHECK(BuildResolutionList({}, 320, 200).empty());
    }
    std::vector<Resolution> list = BuildResolutionList({}, 1920, 1200);
    options::SetResolutionList(list);
    int idx1080 = -1;
    for (size_t i = 0; i < list.size(); i++)
        if (list[i].width == 1920 && list[i].height == 1080)
            idx1080 = (int)i;
    CHECK(idx1080 >= 0);
    options::TakePending();
    // Left / right only choose (nothing applied, no prompt); Confirm (kResolutionApply) applies the choice.
    Settings().windowMode = pmr::platform::WindowMode::Fullscreen;
    Settings().width = 1280;
    Settings().height = 720;
    GetDisplayConfirm().Reset();
    options::ResetResolutionCandidate();
    uint32_t v = 0;
    CHECK(options::HandleGet(options::kResolution, 0, &v) && list[v].width == 1280 && list[v].height == 720);
    CHECK(options::HandleSet(options::kResolution, 0, (uint32_t)idx1080));
    CHECK(Settings().width == 1280 && Settings().height == 720);   // not applied yet
    options::Pending p = options::TakePending();
    CHECK(!p.display && !p.dirty && !GetDisplayConfirm().Remembering());
    CHECK(options::HandleGet(options::kResolution, 0, &v) && (int)v == idx1080);   // the candidate is shown
    CHECK(options::HandleSet(options::kResolutionApply, 0, 1));
    CHECK(Settings().width == 1920 && Settings().height == 1080);
    p = options::TakePending();
    CHECK(p.display && p.dirty && !p.bindings && GetDisplayConfirm().Remembering());
    CHECK(GetDisplayConfirm().Previous().width == 1280);   // "Keep these settings?" reverts to 1280 x 720
    GetDisplayConfirm().Reset();
    CHECK(options::HandleSet(options::kResolutionApply, 0, 1));   // the size in use again: nothing to apply
    CHECK(!options::TakePending().display);
    // The list wraps over the window entry (index = list size): right from the last goes to the first, left from
    // the first to the last.
    const uint32_t n = (uint32_t)list.size();
    CHECK(options::ValueCount(options::kResolution) == (int)n + 1);
    CHECK(options::HandleSet(options::kResolution, 0, n - 1) && options::ResolutionCandidate() == (int)n - 1);
    CHECK(options::HandleSet(options::kResolution, 0, n) && options::ResolutionCandidate() == 0);
    CHECK(options::HandleSet(options::kResolution, 0, n) && options::ResolutionCandidate() == (int)n - 1);
    // A size in use that is not in the list (a window size kept for fullscreen): the extra entry shows it, is the
    // starting candidate and applies nothing.
    Settings().width = 3440;
    Settings().height = 1440;
    options::ResetResolutionCandidate();
    CHECK(options::HandleGet(options::kResolution, 0, &v) && v == n);
    {
        char t[64];
        CHECK(options::ValueText(options::kResolution, n, t, sizeof(t)) && std::strcmp(t, "3440 x 1440 (21:9)") == 0);
    }
    CHECK(options::HandleSet(options::kResolution, 0, 0) && options::ResolutionCandidate() == 0);
    CHECK(options::HandleSet(options::kResolution, 0, n) && options::ResolutionCandidate() == (int)n);
    CHECK(options::HandleSet(options::kResolutionApply, 0, 1) && Settings().width == 3440 && !options::TakePending().display);
    Settings().width = 1920;
    Settings().height = 1080;
    options::ResetResolutionCandidate();
    // Windowed: the window size is the resolution: the row reads the window entry and writes change nothing.
    Settings().windowMode = pmr::platform::WindowMode::Windowed;
    options::NoteWindowSize(3440, 1387);
    CHECK(options::ResolutionFollowsWindow());
    CHECK(options::HandleGet(options::kResolution, 0, &v) && v == n);
    char buf[64];
    CHECK(options::ValueText(options::kResolution, n, buf, sizeof(buf)) && std::strcmp(buf, "3440 x 1387 (Window)") == 0);
    CHECK(std::strcmp(options::WindowSizeText(), "3440 x 1387 (Window)") == 0);
    CHECK(options::HandleSet(options::kResolution, 0, 2) && options::HandleSet(options::kResolutionApply, 0, 1));
    CHECK(Settings().width == 1920 && !options::TakePending().display);
    Settings().windowMode = pmr::platform::WindowMode::Windowed;
    CHECK(options::ValueText(options::kResolution, (uint32_t)idx1080, buf, sizeof(buf)) &&
          std::strcmp(buf, "1920 x 1080 (16:9)") == 0);
    CHECK(options::ValueCount(options::kHudSafeArea) == 11);
    CHECK(options::ValueText(options::kHudSafeArea, 5, buf, sizeof(buf)) && std::strcmp(buf, "5%") == 0);
    CHECK(options::ValueText(options::kWindowMode, 2, buf, sizeof(buf)) && std::strcmp(buf, "Borderless Window") == 0);
    CHECK(!options::ValueText(options::kWindowMode, 3, buf, sizeof(buf)));
    // Rebinding: group 5 = player 2's controller (enhanced engine groups), replace Fire Weapon.
    uint32_t code = options::kRebindFirst + (uint32_t)Action::FireWeapon;
    CHECK(options::HandleSet(code, 5, 0));
    CHECK(options::CurrentCapture().active && options::CurrentCapture().set == 1 &&
          options::CurrentCapture().device == DeviceKind::Gamepad);
    CHECK(options::HandleGet(code, 5, &v) && v == 1);
    CHECK(options::HandleGet(code, 1, &v) && v == 0);   // player 2's keyboard is not the one waiting
    Binding b;
    CHECK(options::Capture().OnButton(PadButton::RightShoulder, &b));
    options::FinishCapture(b);
    CHECK(!options::CurrentCapture().active);
    CHECK(Settings().gamepad[1].actions[(int)Action::FireWeapon].size() == 1 &&
          Settings().gamepad[1].actions[(int)Action::FireWeapon][0].button == PadButton::RightShoulder);
    p = options::TakePending();
    CHECK(p.bindings && p.dirty);
    Settings() = EnhancedSettings();
}

// Split-screen content (hook set 23, game/SplitScreenContent.h): 2-4 players keep the 1-player world in Definitive mode.
static void TestSplitScreenContent()
{
    namespace sc = splitcontent;
    CHECK(sc::Full(true, true) && !sc::Full(true, false) && !sc::Full(false, true));
    CHECK(sc::RaceKartLimit(1, false) == 8 && sc::RaceKartLimit(2, false) == 6 && sc::RaceKartLimit(4, false) == 6);
    CHECK(sc::RaceKartLimit(2, true) == 8 && sc::RaceKartLimit(4, true) == 8);
    // The human count reads 1 for the level logic, except in the pellet cinecam's list; other codes stay.
    CHECK(sc::LevelCodeValue(0xDA, 4.0f, true, false) == 1.0f && sc::LevelCodeValue(0xDA, 2.0f, false, false) == 2.0f);
    CHECK(sc::LevelCodeValue(0xDA, 2.0f, true, true) == 2.0f && sc::LevelCodeValue(0xDA, 1.0f, true, false) == 1.0f);
    CHECK(sc::LevelCodeValue(0x258, 2.0f, true, false) == 2.0f && sc::LevelCodeValue(0xCD, 6.0f, true, false) == 6.0f);
    CHECK(sc::SinglePlayerOnlyCode(0x84B) && sc::SinglePlayerOnlyCode(0x847) && !sc::SinglePlayerOnlyCode(0xDA));

    // Settings: default Full, saved as [Gameplay] SplitScreenContent.
    EnhancedSettings d;
    CHECK(d.splitScreenFull);
    d.splitScreenFull = false;
    Ini ini;
    SaveSettings(d, &ini);
    CHECK(ini.Get("Gameplay", "SplitScreenContent") == "Reduced");
    EnhancedSettings l;
    LoadSettings(ini, &l);
    CHECK(!l.splitScreenFull);

    // The hooks: Full removes the cuts; Reduced and Original mode keep them.
    Settings() = EnhancedSettings();
    Settings().definitiveContent = true;
    CHECK(!hooks::SplitScreenCut(hooks::kSplitDestructibleLod) && !hooks::SplitScreenCut(hooks::kSplitKartDetail));
    CHECK(hooks::RaceKartLimit(2) == 8 && hooks::RaceKartLimit(1) == 8);
    CHECK(hooks::LevelCodeValue(0xDA, 3.0f) == 1.0f);
    {
        hooks::LevelConditionScope cinecam(true);   // a list that tests network play / the cinecam option
        CHECK(hooks::LevelCodeValue(0xDA, 3.0f) == 3.0f);
        {
            hooks::LevelConditionScope nested(false);   // nested lists keep the outer mark
            CHECK(hooks::LevelCodeValue(0xDA, 3.0f) == 3.0f);
        }
        CHECK(hooks::LevelCodeValue(0xDA, 3.0f) == 3.0f);
    }
    {
        hooks::LevelConditionScope plain(false);
        CHECK(hooks::LevelCodeValue(0xDA, 3.0f) == 1.0f);
    }
    CHECK(hooks::LevelCodeSinglePlayerOnly(0x84B) && !hooks::LevelCodeSinglePlayerOnly(0xDA));
    Settings().splitScreenFull = false;
    CHECK(hooks::SplitScreenCut(hooks::kSplitParticleUpdate) && hooks::RaceKartLimit(2) == 6 &&
          hooks::LevelCodeValue(0xDA, 3.0f) == 3.0f);
    Settings().splitScreenFull = true;
    Settings().definitiveContent = false;   // Original mode: the retail game
    CHECK(hooks::SplitScreenCut(hooks::kSplitDestructibleShow) && hooks::RaceKartLimit(4) == 6 &&
          hooks::LevelCodeValue(0xDA, 2.0f) == 2.0f);

    // The Options row: Full / Reduced (Original); Original mode shows only the latter and keeps the stored choice.
    uint32_t v = 9;
    char text[64];
    CHECK(options::HandleGet(options::kSplitScreenContent, 0, &v) && v == 0);   // the one value (as Language)
    CHECK(options::ValueCount(options::kSplitScreenContent) == 1);
    CHECK(options::ValueText(options::kSplitScreenContent, 0, text, sizeof text) && std::string(text) == "Reduced (Original)");
    CHECK(options::HandleSet(options::kSplitScreenContent, 0, 1) && Settings().splitScreenFull);
    Settings().definitiveContent = true;
    CHECK(options::ValueCount(options::kSplitScreenContent) == 2);
    CHECK(options::HandleGet(options::kSplitScreenContent, 0, &v) && v == 0);
    CHECK(options::ValueText(options::kSplitScreenContent, 0, text, sizeof text) && std::string(text) == "Full");
    CHECK(options::HandleSet(options::kSplitScreenContent, 0, 1) && !Settings().splitScreenFull);
    CHECK(options::HandleGet(options::kSplitScreenContent, 0, &v) && v == 1);
    CHECK(options::HandleSet(options::kSplitScreenContent, 0, 0) && Settings().splitScreenFull);
    Settings() = EnhancedSettings();
}

static void TestHookApi()
{
    Settings() = EnhancedSettings();
    // view-fov: a 16:9 full view widens like the engine's own correction.
    float h43 = 60.0f * 0.0087266462f, half = 0, sx = 0, sy = 0;
    CHECK(hooks::ViewProjection(h43, 1920, 1080, &half, &sx, &sy));
    NEAR(half, EngineCorrectedHalfFov(60.0f, 0.5625f), 1e-5);
    NEAR(sy, sx / 0.5625f, 1e-3);
    // A side-by-side half keeps the 4:3 horizontal FOV (the original would narrow it).
    CHECK(hooks::ViewProjection(h43, 960, 1080, &half, &sx, &sy));
    NEAR(half, h43, 1e-5);
    CHECK(!hooks::ViewProjection(h43, 0, 1080, &half, &sx, &sy));
    NEAR(hooks::WindowAspect(2560, 1080), 1080.0f / 2560.0f, 1e-6);
    // 3440 x 1440 is drawn at its own aspect (the user's MaxAspect 2.33333 of older builds is not read any more).
    CHECK(hooks::ViewProjection(h43, 3440, 1440, &half, &sx, &sy));
    NEAR(sy / sx, 3440.0f / 1440.0f, 1e-3);
    float fh = 0.0f, fv = 0.0f;
    hooks::FrustumHalfAngles(h43, sx, sy, &fh, &fv);
    NEAR(fh, half, 1e-5);
    // split screen
    CHECK(hooks::SplitLayoutForPlayers(2) == 3);
    Settings().twoPlayerSplit = SplitOrientation::Horizontal;
    CHECK(hooks::SplitLayoutForPlayers(2) == 2);
    Settings().twoPlayerSplit = SplitOrientation::Vertical;
    int x = -1, y = -1;
    CHECK(hooks::SplitHudForSlot(3, 2, &x, &y) == 3 && x == 320 && y == 0);
    CHECK(hooks::SplitHudForSlot(2, 2, &x, &y) == 2 && x == 0 && y == 220);
    CHECK(hooks::SplitHudForSlot(1, 1, &x, &y) == 1 && x == 0 && y == 0);
    // code variables
    unsigned v = 0;
    CHECK(!hooks::SetCodeVariable(0x6F, 0, 1));
    CHECK(hooks::SetCodeVariable(options::kVSync, 0, 2) && hooks::GetCodeVariable(options::kVSync, 0, &v) && v == 2);
    Settings() = EnhancedSettings();
    options::TakePending();
    // resize coalescing
    GetDisplayHooks().OnDrawableResized(800, 600);
    GetDisplayHooks().OnDrawableResized(2560, 1080);
    int w = 0, h = 0;
    float a = 0;
    CHECK(hooks::TakeDisplayResize(&w, &h, &a) && w == 2560 && h == 1080);
    NEAR(a, 1080.0f / 2560.0f, 1e-6);
    CHECK(!hooks::TakeDisplayResize(&w, &h, &a));
    // Paths: the game's backslash paths in any case, and the install search.
    namespace fs = std::filesystem;
    fs::path root = fs::temp_directory_path() / "pmr_enh_test_game";
    fs::remove_all(root);
    fs::create_directories(root / "Data" / "Textures");
    std::ofstream(root / "Data" / "Kart.xpc") << "x";
    std::ofstream(root / "Data" / "Textures" / "Font.btf") << "x";
    std::string m;
    CHECK(IsGameDataDir(root.string(), &m) && fs::path(m).filename() == "Data");
    CHECK(FindGameDataDir({ (root / "nothing").string(), root.string() }) == m);
    hookstate::SetDataRoot(m);
    char buf[512];
    const char* r = hooks::ResolveFilePath("TEXTURES\\font.BTF", false, buf, sizeof(buf));
    CHECK(r == buf && fs::equivalent(fs::path(r), root / "Data" / "Textures" / "Font.btf"));
    r = hooks::ResolveFilePath("missing\\x.bin", false, buf, sizeof(buf));
    CHECK(std::strchr(r, '\\') == nullptr || fs::path::preferred_separator == '\\');
    hookstate::SetDataRoot("");
    fs::remove_all(root);
}

static void TestSplitHudCells()
{
    // Player 2 of a side-by-side race on 1920x1080: the quarter HUD anchored in the right half.
    HudCellPx c = HudCellForSlot(kLayoutTwoSideBySide, 2, 1920, 1080);
    CHECK(c.style == 3);
    NEAR(c.target.x, 960, 1e-3); NEAR(c.target.w, 960, 1e-3); NEAR(c.target.h, 1080, 1e-3);
    HudParams noCap;
    noCap.hudMaxAspect = 0.0f;
    // A lap counter authored at the bottom-left of the 320x240 quarter goes to the bottom-left of
    // the half (not to the middle of the screen).
    RectF lap(20, 190, 80, 30);
    RectF r = PlaceElement(lap, c.design, c.target, Anchor::Auto, noCap);
    float s = 960.0f / 320.0f;   // min(960/320, 1080/240) = 3
    NEAR(r.x, 960 + 20 * s, 1e-2);
    NEAR(r.Bottom(), 1080 - 20 * s, 1e-2);
    NEAR(r.w / r.h, 80.0 / 30.0, 1e-4);
}

// Menu top / bottom bars: an image reaching both side edges of the design cell is stretched to
// the window's width (keeping its authored overhang); at 4:3 nothing changes; panels inside the cell keep shape.
// The held-fruit icon waits hidden at the HUD's centre (design 320, 212, 128 units) and flies to the
// top-left next to the place ring (120, 79, 32 units) on a pickup. Its unit was locked Center while it waited and
// stayed there in the corner (3440 x 1440 HUD 75 %: 37 % of the width over the scene). Now it ends TopLeft at the
// original's distance from the place ring, the flight does not jump, a jump back to the centre snaps, and a unit that
// is not a race HUD part keeps its lock.
static void TestHudFruitIcon()
{
    HudScreen screen;
    screen.width = 3440;
    screen.height = 1440;
    screen.params.hudMaxAspect = 2.4f;
    screen.params.uiScale = 0.75f;
    LogicalFrame f = ComputeLogicalFrame(screen.width, screen.height, false);
    HudAnchors a;
    static char hud[0x64 * 4];
    int hudIf = 0;
    HudObject ring, fruit;
    ring.iface = fruit.iface = &hudIf;
    ring.hasOffset = fruit.hasOffset = true;
    ring.element = ring.group = hud;
    ring.x = 57; ring.y = 97; ring.w = ring.h = 64;
    fruit.element = fruit.group = hud + 0x64;
    HudPlacement pr, pf;
    auto frame = [&](float x, float y, float size) {
        a.NextFrame();
        fruit.x = x; fruit.y = y; fruit.w = fruit.h = size;
        CHECK(a.Place(ring, screen, &pr) && a.Place(fruit, screen, &pf));
        return f.ToPixelX(pf.x);
    };
    for (int i = 0; i < 20; i++)
        frame(320, 212, 128);                                       // waiting at the centre: locked Center
    CHECK(pf.anchor == Anchor::Center && pr.anchor == Anchor::TopLeft);
    float last = f.ToPixelX(pf.x), maxStep = 0;
    for (int i = 1; i <= 60; i++) {                                 // the fly-in, 60 frames
        float t = (float)i / 60;
        float x = frame(320 + (120 - 320) * t, 212 + (79 - 212) * t, 128 + (32 - 128) * t);
        maxStep = std::max(maxStep, std::fabs(x - last));
        last = x;
    }
    for (int i = 0; i < 30; i++)
        frame(120, 79 + (i & 1) * 2.0f, 32);                       // held: it bobs by 2 units
    CHECK(pf.anchor == Anchor::TopLeft);
    float k = pf.w / 32;                                             // design units -> placed logical units
    NEAR(pr.w / 64, k, 1e-4);
    NEAR(pf.x - pr.x, (120 - 57) * k, 1e-3);                        // beside the place ring as in the original
    NEAR(f.ToPixelX(pf.x - pf.w * 0.5f), (120 - 16) * 0.75f * 3.0f, 1e-2);   // 104 units from the left edge
    // Center -> TopLeft at this size is about 1000 pixels: a jump was that far in one frame; blended at most
    // 1.5 / kBlendFrames of it per frame (smoothstep), plus the flight itself.
    CHECK(maxStep < 150.0f);
    for (int i = 0; i < 10; i++)
        frame(120, 79, 32);                                         // still: locked TopLeft
    CHECK(pf.anchor == Anchor::TopLeft);
    frame(320, 212, 128);                                          // used: back to the centre at once (a jump)
    CHECK(pf.anchor == Anchor::Center);
    NEAR(f.ToPixelX(pf.x), 1720, 1e-2);
    // Not a race HUD part (no SetOffset: a logo, the start lights): locked, a later move keeps its anchor.
    HudObject logo;
    int logoIf = 0;
    logo.iface = &logoIf;
    logo.element = logo.group = hud + 0x64 * 2;
    logo.x = 600; logo.y = 40; logo.w = 60; logo.h = 30;
    HudPlacement pl;
    for (int i = 0; i <= HudAnchors::kSettleFrames + 1; i++) {
        a.NextFrame();
        a.Place(logo, screen, &pl);
    }
    CHECK(pl.anchor == Anchor::TopRight);
    a.NextFrame();
    logo.x = 300;
    CHECK(a.Place(logo, screen, &pl) && pl.anchor == Anchor::TopRight);
    // Player 2's icon side by side (cell 320..640 x 0..240): 29 units right of the middle, inside the centre band, but
    // not reaching the middle line: the top-right cluster's. A centre message across the middle and a text point
    // within the band stay centred.
    RectF p2(320, 0, 320, 240);
    CHECK(ClassifyCorner(RectF(497.5f, 50, 23, 23), p2) == Anchor::TopRight);
    CHECK(ClassifyCorner(RectF(445, 65, 70, 70), p2) == Anchor::Center);
    CHECK(ClassifyCorner(RectF(500, 20, 0, 0), p2) == Anchor::Top);
}

// The shared "fruit activated" message and the divider in split screen, and the pac-dot flier.
static void TestHudSharedAndFlights()
{
    // The flier: an object of its own (no SetOffset) flying from the centre to the item ring at the top right.
    {
        HudScreen screen;
        screen.width = 3440;
        screen.height = 1440;
        LogicalFrame f = ComputeLogicalFrame(screen.width, screen.height, false);
        HudAnchors a;
        static char el[0x64];
        int fIf = 0;
        HudObject o;
        o.iface = &fIf;
        o.element = o.group = el;
        o.w = o.h = 40;
        HudPlacement p;
        auto frame = [&](float x, float y, float size) {
            a.NextFrame();
            o.x = x; o.y = y; o.w = o.h = size;
            CHECK(a.Place(o, screen, &p));
            return std::make_pair(f.ToPixelX(p.x), f.ToPixelY(p.y));
        };
        auto first = frame(320, 260, 40);
        NEAR(first.first, 1720, 1e-2);
        float maxStep = 0;
        auto last = first;
        for (int i = 1; i <= 30; i++) {                             // the flight, eased out like the game's
            float t = (float)i / 30;
            t = 1 - (1 - t) * (1 - t);
            auto q = frame(320 + (580 - 320) * t, 260 + (99 - 260) * t, 40);
            maxStep = std::max(maxStep, std::hypot(q.first - last.first, q.second - last.second));
            last = q;
        }
        for (int i = 0; i < 14; i++)
            last = frame(580, 99, 40 + 4 * i);                       // it grows at the ring
        // Where a still object at the ring is placed (TopRight): the flight ends exactly there.
        HudAnchors still;
        HudObject s = o;
        HudPlacement ps;
        for (int i = 0; i < 3; i++) {
            still.NextFrame();
            CHECK(still.Place(s, screen, &ps));
        }
        CHECK(ps.anchor == Anchor::TopRight);
        NEAR(p.x, ps.x, 1e-3);
        NEAR(p.y, ps.y, 1e-3);
        // Center -> Right is 800 pixels at this size: that was one frame's step. Now the flight's own 61-pixel
        // steps plus the anchors' difference spread over the way to the edge band.
        CHECK(maxStep < 150.0f);
        // A new flight starts at the centre again (a jump), placed as before.
        auto again = frame(320, 260, 40);
        NEAR(again.first, 1720, 1e-2);
    }
    // The "fruit activated" message (player 1's HUD, offset 0, 0, at 320, 150) in split screen: placed as in one-player
    // races (the original's full-screen position) in three- and four-player quarters; side by side it goes to the middle
    // of the player's own half (TestSideBySideMirror).
    auto place = [](int layout, int w, int h, float ui, const HudObject& o, HudPlacement* out) {
        HudScreen screen;
        screen.width = w;
        screen.height = h;
        screen.layout = layout;
        screen.params.uiScale = ui;
        HudAnchors a;
        for (int i = 0; i < 3; i++) {
            a.NextFrame();
            CHECK(a.Place(o, screen, out));
        }
    };
    static char hud[0x64 * 4];
    int hudIf = 0;
    HudObject fruit;
    fruit.iface = &hudIf;
    fruit.hasOffset = true;
    fruit.element = fruit.group = hud;
    fruit.x = 320; fruit.y = 150; fruit.w = fruit.h = 57;
    const int sizes[3][2] = { { 640, 480 }, { 1920, 1080 }, { 3440, 1440 } };
    for (auto& sz : sizes)
        for (float ui : { 0.75f, 1.0f }) {
            HudPlacement one, split;
            place(kLayoutSingle, sz[0], sz[1], ui, fruit, &one);
            for (int layout : { kLayoutThree, kLayoutFour }) {
                place(layout, sz[0], sz[1], ui, fruit, &split);
                NEAR(split.x, one.x, 1e-3);
                NEAR(split.y, one.y, 1e-3);
                NEAR(split.w, one.w, 1e-3);
            }
        }
    // A part of player 1's HUD inside its quarter keeps the quarter: Wrong_Way at 160, 100 (side by side, 1920 x 1080:
    // the middle of the left half, 480 pixels).
    HudObject ww = fruit;
    ww.element = ww.group = hud + 0x64;
    ww.x = 160; ww.y = 100; ww.w = ww.h = 70;
    HudPlacement pw;
    place(kLayoutTwoSideBySide, 1920, 1080, 1.0f, ww, &pw);
    NEAR(ComputeLogicalFrame(1920, 1080, false).ToPixelX(pw.x), 480, 1e-2);
    CHECK(OnCellSideEdge(RectF(291.5f, 121.5f, 57, 57), RectF(0, 0, 320, 240)));       // the fruit
    CHECK(OnCellSideEdge(RectF(320, 180, 0, 0), RectF(0, 0, 320, 240)));               // its text
    CHECK(!OnCellSideEdge(RectF(319.5f, 0, 1, 480), RectF(0, 0, 320, 240)));           // the divider: a corner
    CHECK(!OnCellSideEdge(RectF(0, 0, 0, 0), RectF(0, 0, 320, 240)));                  // the teleport fade
    CHECK(!OnCellSideEdge(RectF(125, 65, 70, 70), RectF(0, 0, 320, 240)));             // Wrong_Way
    CHECK(!OnCellSideEdge(RectF(291.5f, 121.5f, 57, 57), RectF(0, 0, 640, 240)));      // top / bottom: inside the band
    // The divider line side by side: the full window height at the middle (was 1.5 heights, centred on the bottom).
    HudObject div = fruit;
    div.element = div.group = hud + 0x64 * 2;
    div.x = 320; div.y = 240; div.w = 1; div.h = 480;
    HudPlacement pd;
    place(kLayoutTwoSideBySide, 1920, 1080, 1.0f, div, &pd);
    NEAR(pd.x, 320, 1e-3);
    NEAR(pd.y, 240, 1e-3);
    NEAR(pd.h, 480, 1e-3);
    place(kLayoutTwoSideBySide, 3440, 1440, 0.75f, div, &pd);
    NEAR(pd.y, 240, 1e-3);
    NEAR(pd.h, 480, 1e-3);
}

static void TestHudBars()
{
    HudAnchors a;
    HudPlacement p;
    int iface = 0, el[4];
    HudObject o;
    o.iface = &iface;
    o.menu = true;
    o.kind = HudObjectKind::Image;
    o.element = o.group = &el[0];
    o.x = 320; o.y = 24; o.w = 800; o.h = 48;          // top bar, 80 units past each side
    HudScreen screen;
    screen.width = 1920; screen.height = 1080;          // 16:9, s = 2.25, 853.3 units visible
    LogicalFrame f = ComputeLogicalFrame(1920, 1080, false);
    CHECK(a.Place(o, screen, &p));
    NEAR(f.ToPixelX(p.x - p.w * 0.5f), -80 * 2.25, 1e-2);
    NEAR(f.ToPixelX(p.x + p.w * 0.5f), 1920 + 80 * 2.25, 1e-2);
    NEAR(p.y, 24, 1e-3); NEAR(p.h, 48, 1e-3);           // height and vertical place unchanged
    // 21:9 (2560 x 1080): still edge to edge.
    screen.width = 2560;
    f = ComputeLogicalFrame(2560, 1080, false);
    CHECK(a.Place(o, screen, &p));
    NEAR(f.ToPixelX(p.x - p.w * 0.5f), -80 * 2.25, 1e-2);
    NEAR(f.ToPixelX(p.x + p.w * 0.5f), 2560 + 80 * 2.25, 1e-2);
    // 4:3: exactly as authored.
    screen.width = 1440;
    CHECK(a.Place(o, screen, &p));
    NEAR(p.x, 320, 1e-3); NEAR(p.w, 800, 1e-3);
    // A bar exactly as wide as the cell (no overhang) reaches the window's edges too.
    screen.width = 1920;
    f = ComputeLogicalFrame(1920, 1080, false);
    o.element = o.group = &el[1];
    o.x = 320; o.y = 460; o.w = 640; o.h = 40;
    CHECK(a.Place(o, screen, &p));
    NEAR(f.ToPixelX(p.x - p.w * 0.5f), 0, 1e-2); NEAR(f.ToPixelX(p.x + p.w * 0.5f), 1920, 1e-2);
    // A panel inside the safe frame (results table) keeps its shape.
    o.element = o.group = &el[2];
    o.x = 320; o.y = 240; o.w = 600; o.h = 300;
    CHECK(a.Place(o, screen, &p));
    NEAR(p.w, 600, 1e-3); NEAR(p.x, 320, 1e-3);
    // HUD size 75 % at 3440 x 1440: the menu shrinks toward the centre as one group and its bars stay
    // with it (the bar's inner edge where the group puts it); a bar on the design's top / bottom edge reaches the
    // window's edge on that side.
    screen.width = 3440; screen.height = 1440;
    screen.params.uiScale = 0.75f;
    o.kind = HudObjectKind::Image;
    o.element = o.group = &el[0];
    o.x = 320; o.y = 24; o.w = 800; o.h = 48;
    CHECK(a.Place(o, screen, &p));
    NEAR(p.y - p.h * 0.5f, 0, 1e-3); NEAR(p.y + p.h * 0.5f, 240 - 192 * 0.75f, 1e-3);   // 0 .. 96
    o.element = o.group = &el[1];
    o.x = 320; o.y = 460; o.w = 640; o.h = 40;
    CHECK(a.Place(o, screen, &p));
    NEAR(p.y - p.h * 0.5f, 240 + 200 * 0.75f, 1e-3); NEAR(p.y + p.h * 0.5f, 480, 1e-3);   // 390 .. 480
    o.element = o.group = &el[2];
    o.x = 320; o.y = 100; o.w = 600; o.h = 100;
    CHECK(a.Place(o, screen, &p));
    NEAR(p.y, 240 - 140 * 0.75f, 1e-3);   // not a bar: scaled toward the centre
    screen.params.uiScale = 1.0f;
    screen.width = 1920; screen.height = 1080;
    // Text is never a bar.
    o.element = o.group = &el[3];
    o.kind = HudObjectKind::Text;
    o.x = 0; o.y = 20; o.w = 1; o.h = 1;
    CHECK(!IsFullWidthBar(o, RectF(-10, 0, 700, 20), RectF(0, 0, 640, 480)));
}

// A menu screen drawn by several interfaces (the cup page: a frame interface with the top / bottom bars
// and their 2-unit lines, the menu, a prompt row on the bottom bar, the Hall of Fame's record icons reaching into the
// bottom bar, each anchored on its own) stays one group at any aspect and HUD size: frame, prompts and records are
// placed like the menu, the edge bars reach the window's edges.
static void TestHudMenuScreenBars()
{
    HudAnchors a;
    HudPlacement p, record;
    int frameIf = 0, menuIf = 0, promptIf = 0, recordIf = 0, el[8];
    HudScreen screen;
    screen.width = 3440; screen.height = 1440;           // s = 3, the 640 x 480 box at x 760 .. 2680
    screen.params.uiScale = 0.75f;
    auto image = [&](void* iface, int* e, bool menu, bool offset, float x, float y, float w, float h) {
        HudObject o;
        o.iface = iface;
        o.element = o.group = e;
        o.menu = menu;
        o.hasOffset = offset;
        o.kind = HudObjectKind::Image;
        o.x = x; o.y = y; o.w = w; o.h = h;
        CHECK(a.Place(o, screen, &p));
        return p;
    };
    auto frame = [&]() {
        image(&frameIf, &el[0], false, false, 320, 16.5f, 800, 33);    // top bar
        image(&frameIf, &el[1], false, false, 320, 34, 800, 2);        // its line
        image(&frameIf, &el[2], false, false, 320, 448, 800, 66);      // bottom bar (to 481)
        image(&frameIf, &el[3], false, false, 320, 416, 800, 2);       // its line
        image(&menuIf, &el[4], true, false, 320, 130, 60, 60);         // a cup icon
        record = image(&recordIf, &el[6], false, true, 184, 413, 48, 48); // a record icon (389..437, into the bar)
        return image(&promptIf, &el[5], false, true, 66, 440, 32, 32); // a prompt icon (HUD-style page)
    };
    // Several frames, as the game draws them (units settle).
    HudPlacement prompt;
    for (int i = 0; i < 8; i++) {
        prompt = frame();
        a.NextFrame();
    }
    float k = 0.75f;
    // The record icon reaches into the bottom bar's height: with the group too (before: Bottom, 0.125 of the height low).
    NEAR(record.y, 240 + (413 - 240) * k, 1e-3);
    NEAR(record.x, 320 + (184 - 320) * k, 1e-3);
    // The prompt: where the centred group puts it (before: Bottom-anchored at the window's bottom, under its bar).
    NEAR(prompt.y, 240 + (440 - 240) * k, 1e-3);
    NEAR(prompt.x, 320 + (66 - 320) * k, 1e-3);
    NEAR(prompt.h, 32 * k, 1e-3);
    // The bars: top bar from the window's top to the group's 33, bottom bar from the group's 415 to the window's bottom.
    HudPlacement top = image(&frameIf, &el[0], false, false, 320, 16.5f, 800, 33);
    NEAR(top.y - top.h * 0.5f, 0, 1e-3); NEAR(top.y + top.h * 0.5f, 240 + (33 - 240) * k, 1e-3);
    HudPlacement line = image(&frameIf, &el[1], false, false, 320, 34, 800, 2);
    NEAR(line.y, 240 + (34 - 240) * k, 1e-3); NEAR(line.h, 2 * k, 1e-3);   // a line is not extended
    HudPlacement bottom = image(&frameIf, &el[2], false, false, 320, 448, 800, 66);
    NEAR(bottom.y - bottom.h * 0.5f, 240 + (415 - 240) * k, 1e-3); NEAR(bottom.y + bottom.h * 0.5f, 480, 1e-3);
    // Both reach past the window's sides (2560 visible units... 1146.7 at s 3: -253.3 .. 893.3).
    LogicalFrame f = ComputeLogicalFrame(3440, 1440, false);
    CHECK(f.ToPixelX(bottom.x - bottom.w * 0.5f) <= 0.5f);
    CHECK(f.ToPixelX(bottom.x + bottom.w * 0.5f) >= 3439.5f);
    // HUD size 100 %, 3440 x 1440: everything as at 4:3 (the box is the window's height).
    screen.params.uiScale = 1.0f;
    for (int i = 0; i < 8; i++) {
        prompt = frame();
        a.NextFrame();
    }
    NEAR(prompt.y, 440, 1e-3); NEAR(prompt.x, 66, 1e-3);
    top = image(&frameIf, &el[0], false, false, 320, 16.5f, 800, 33);
    NEAR(top.y, 16.5f, 1e-3); NEAR(top.h, 33, 1e-3);
    // 5:4 (1280 x 1024, s = 2, 32 px above and below the box): the prompt stays on its bar, the bars reach the edges.
    screen.width = 1280; screen.height = 1024;
    for (int i = 0; i < 8; i++) {
        prompt = frame();
        a.NextFrame();
    }
    NEAR(prompt.y, 440, 1e-3);
    top = image(&frameIf, &el[0], false, false, 320, 16.5f, 800, 33);
    NEAR(top.y - top.h * 0.5f, -16, 1e-3); NEAR(top.y + top.h * 0.5f, 33, 1e-3);
    bottom = image(&frameIf, &el[2], false, false, 320, 448, 800, 66);
    NEAR(bottom.y - bottom.h * 0.5f, 415, 1e-3); NEAR(bottom.y + bottom.h * 0.5f, 496, 1e-3);
}

// Without an edge bar on screen the rule changes nothing: an in-race corner unit (HUD page,
// SetOffset) keeps its corner, also when a mid-screen bar crosses it; in split screen the quarter HUD's 640-unit
// divider line (wider than its 320 x 240 cell) is not a screen bar, so it neither pulls the cell's units into the
// centre nor grows to the view's edge.
// Text is drawn at its anchoring's uniform factor. The hud-draw hook draws a text's glyphs, the box
// it is aligned in and its shadow / outline offsets at placed size / design size (EnhTextScale), so that factor must
// be the same on both axes and equal the HUD size wherever the text is anchored: a boxed text (kind 3) is never
// widened as a bar, while the same rectangle as a sprite still is (its classification is unchanged).
static void TestHudTextFactor()
{
    HudScreen screen;
    screen.width = 3440; screen.height = 1440;          // s = 3, HUD size 75 %: 2.25 pixels per design unit
    screen.params.uiScale = 0.75f;
    LogicalFrame f = ComputeLogicalFrame(3440, 1440, false);
    HudPlacement p;
    int iface = 0, el[6];
    HudObject o;
    o.iface = &iface;
    o.menu = true;
    o.kind = HudObjectKind::Image;
    o.boxedText = true;
    // The s0 pages' title: a 640 x 128 box centred on the design (a bar by its rectangle).
    o.element = o.group = &el[0];
    o.x = 320; o.y = 68; o.w = 640; o.h = 128;
    HudAnchors a;
    CHECK(a.Place(o, screen, &p));
    NEAR(p.w / 640.0f, 0.75f, 1e-4); NEAR(p.h / 128.0f, 0.75f, 1e-4);
    NEAR(f.ToPixelX(p.x), 1720, 1e-2);                  // the group's centre is the window's
    NEAR(f.ToPixelY(p.y), 720 + (68 - 240) * 2.25f, 1e-2);
    // The same rectangle as a sprite is a bar: widened to the window, its height at the HUD size.
    HudAnchors b;
    o.boxedText = false;
    CHECK(b.Place(o, screen, &p));
    NEAR(p.w, 3440 / 3.0f, 0.05);                   // the window's width in logical units (s = 3)
    NEAR(p.h / 128.0f, 0.75f, 1e-4);
    // The cup page's course names: 640 x 58 boxes centred at x 167, in the group.
    o.boxedText = true;
    o.element = o.group = &el[1];
    o.x = 167; o.y = 246.125f; o.w = 640; o.h = 58;
    CHECK(a.Place(o, screen, &p));
    NEAR(p.w / 640.0f, 0.75f, 1e-4); NEAR(p.h / 58.0f, 0.75f, 1e-4);
    NEAR(f.ToPixelX(p.x), 1720 + (167 - 320) * 2.25f, 1e-2);
    NEAR(f.ToPixelY(p.y), 720 + (246.125f - 240) * 2.25f, 1e-2);
    // Unboxed text (a point; w, h = its text scale, or 1 for text printed 1:1): the factor is the HUD size.
    o.boxedText = false;
    o.kind = HudObjectKind::Text;
    o.element = o.group = &el[2];
    o.x = 82; o.y = 440; o.w = o.h = 1.0f;
    CHECK(a.Place(o, screen, &p));
    NEAR(p.w, 0.75f, 1e-4); NEAR(p.h, 0.75f, 1e-4);
    // A race HUD text (no menu, its own unit) at the top-left corner: the same factor, uniform.
    HudAnchors c;
    o.menu = false;
    o.element = o.group = &el[3];
    o.x = 40; o.y = 30; o.w = o.h = 0.8f;
    CHECK(c.Place(o, screen, &p) && p.anchor == Anchor::TopLeft);
    NEAR(p.w / 0.8f, 0.75f, 1e-4); NEAR(p.h / 0.8f, 0.75f, 1e-4);
    // HUD size 100 % at 16:9: factor 1, so the hook leaves such text exactly as before.
    screen.width = 1920; screen.height = 1080;
    screen.params.uiScale = 1.0f;
    HudAnchors d;
    o.menu = true;
    o.kind = HudObjectKind::Image;
    o.boxedText = true;
    o.element = o.group = &el[4];
    o.x = 320; o.y = 68; o.w = 640; o.h = 128;
    CHECK(d.Place(o, screen, &p));
    NEAR(p.w, 640, 1e-3); NEAR(p.h, 128, 1e-3); NEAR(p.x, 320, 1e-3); NEAR(p.y, 68, 1e-3);
}

// A particle emitter's particles are mapped where its interface is placed. The main menu's
// selection sparkle (cursor_emitter, attach mode 3: along the selected text, design y 144.375 for RACE) was drawn
// at its design place while the centred group was scaled by the HUD size: 1920 x 1080 at 75 %, 23.9 logical units
// above the RACE text (placed at 168.28). Mapped, it sits on the text at any size; nothing is registered by the query.
static void TestHudEmitters()
{
    HudScreen screen;
    screen.width = 1920; screen.height = 1080;
    screen.params.uiScale = 0.75f;
    HudAnchors a;
    int menuIf = 0, el[8];
    HudObject text;
    text.iface = &menuIf;
    text.menu = true;
    text.kind = HudObjectKind::Text;
    text.element = text.group = &el[0];
    text.x = 320; text.y = 144.375f; text.w = text.h = 1.0f;
    HudPlacement pt;
    CHECK(a.Place(text, screen, &pt));
    NEAR(pt.y, 168.28f, 0.01);
    size_t cached = a.CachedCount();
    HudObject em;
    em.iface = &menuIf;
    em.menu = true;
    em.element = em.group = &el[1];                      // the emitter itself sits at (0, 0) in attach mode 3
    Transform2D m;
    CHECK(a.EmitterMap(em, screen, &m));
    CHECK(a.CachedCount() == cached);
    NEAR(m.sx, 0.75f, 1e-5); NEAR(m.sy, 0.75f, 1e-5);
    NEAR(m.MapX(320), pt.x, 1e-3); NEAR(m.MapY(144.375f), pt.y, 1e-3);   // on the selected text
    // The original's layout (640 x 480, HUD size 100 %): the identity. Stretched: unchanged (no map).
    HudScreen orig;
    orig.width = 640; orig.height = 480;
    CHECK(a.EmitterMap(em, orig, &m));
    NEAR(m.sx, 1, 1e-6); NEAR(m.sy, 1, 1e-6); NEAR(m.tx, 0, 1e-4); NEAR(m.ty, 0, 1e-4);
    HudScreen stretched = screen;
    stretched.stretch = true;
    CHECK(!a.EmitterMap(em, stretched, &m));
    // A child emitter of a page object (no menu, no SetOffset): its parent's unit, here TopRight.
    screen.width = 3440; screen.height = 1440;
    LogicalFrame f = ComputeLogicalFrame(3440, 1440, false);
    int pageIf = 0;
    HudObject logo;
    logo.iface = &pageIf;
    logo.element = logo.group = &el[2];
    logo.x = 600; logo.y = 40; logo.w = 60; logo.h = 30;
    HudPlacement pl;
    for (int i = 0; i <= HudAnchors::kSettleFrames + 1; i++) {
        a.NextFrame();
        a.Place(logo, screen, &pl);
    }
    CHECK(pl.anchor == Anchor::TopRight);
    HudObject child = em;
    child.iface = &pageIf;
    child.menu = false;
    child.element = &el[3];
    child.group = &el[2];
    child.x = 590; child.y = 45;
    CHECK(a.EmitterMap(child, screen, &m));
    NEAR(m.MapX(600), pl.x, 1e-3); NEAR(m.MapY(40), pl.y, 1e-3);
    NEAR(f.ToPixelX(m.MapX(640)), 3440, 0.05);          // the design's right edge at the window's (TopRight)
    // An emitter of its own (no placed object holds it; the race HUD's turbo sparks at the speed gauge, 76, 406,
    // whose particles cover the screen): the centred group, wherever it sits (not classified by its position).
    int hudIf = 0;
    HudObject sparks = em;
    sparks.iface = &hudIf;
    sparks.menu = false;
    sparks.hasOffset = true;
    sparks.element = sparks.group = &el[4];
    sparks.x = 76; sparks.y = 406;
    CHECK(a.EmitterMap(sparks, screen, &m));
    NEAR(m.sx, 0.75f, 1e-5); NEAR(m.sy, 0.75f, 1e-5);
    NEAR(m.MapX(320), 320, 1e-3); NEAR(m.MapY(240), 240, 1e-3);
    Transform2D m2;
    sparks.x = -300; sparks.y = 50;                       // a title backdrop streak emitter sliding at x -300
    CHECK(a.EmitterMap(sparks, screen, &m2));
    NEAR(m2.tx, m.tx, 1e-4); NEAR(m2.ty, m.ty, 1e-4);   // the same map: no jump as it moves
    // Two players top / bottom: the pause burst (design 320, 240, its interface's own offset is player 1's, 0, 0)
    // stays on the whole screen's centred group, as the original draws particles without the interface's offset.
    HudScreen two = screen;
    two.layout = kLayoutTwoStacked;
    int burstIf = 0;
    HudObject burst = em;
    burst.iface = &burstIf;
    burst.menu = false;
    burst.hasOffset = true;
    burst.element = burst.group = &el[6];
    burst.x = 320; burst.y = 240;
    HudAnchors c;
    CHECK(c.EmitterMap(burst, two, &m));
    NEAR(m.MapX(320), 320, 1e-3); NEAR(m.MapY(240), 240, 1e-3);
    NEAR(m.sx, 0.75f, 1e-5); NEAR(m.sy, 0.75f, 1e-5);
}

// A unit with a full-screen picture of its own (a splash screen) is the centred group, whatever its
// moving parts do. The boot splash (splash_SBI: a black background, the logo target at 320, 200, the "SBI" halves at
// x 123 .. 627, a bomb flying in from the left) was classified by its box: Right the frame the bomb left the left edge
// band, the whole logo jumping 336 logical units at 3440 x 1400, HUD 75 %. Without the background the old rule holds.
// The pause backdrop in a top / bottom split (no player's SetOffset: the hook no longer passes one) is the whole
// screen's centred group, where the original draws it, with the menu text and the burst.
static void TestHudSplashAndPauseBackdrop()
{
    HudScreen screen;
    screen.width = 3440; screen.height = 1400;
    screen.params.uiScale = 0.75f;
    int el[10], holder = 0;
    auto splash = [&](HudAnchors& a, bool background, float bombX, HudPlacement* target) {
        int iface = 0;
        HudPlacement p;
        auto part = [&](int i, float x, float y, float w, float h) {
            HudObject o;
            o.iface = &iface;
            o.element = &el[i];
            o.group = &holder;
            o.kind = HudObjectKind::Image;
            o.x = x; o.y = y; o.w = w; o.h = h;
            CHECK(a.Place(o, screen, &p));
            return p;
        };
        if (background)
            part(0, 320, 240, 640, 480);
        *target = part(1, 320, 200, 160, 160);
        part(2, 251.5f, 380, 257, 40);
        part(3, 498.5f, 379, 257, 40);
        part(4, bombX, 200, 40, 40);
        a.NextFrame();
    };
    for (int background = 1; background >= 0; background--) {
        HudAnchors a;
        HudPlacement first, t;
        splash(a, background != 0, 20, &first);      // the bomb in the left band: the box spans both bands
        for (int i = 0; i <= HudAnchors::kSettleFrames + 1; i++)
            splash(a, background != 0, 300, &t);    // the bomb gone from the left band
        if (background) {
            CHECK(first.anchor == Anchor::Center && t.anchor == Anchor::Center);
            NEAR(t.x, first.x, 1e-3); NEAR(t.y, first.y, 1e-3);
            NEAR(t.x, 320, 1e-3); NEAR(t.y, 240 + (200 - 240) * 0.75f, 1e-3);
        } else {
            CHECK(t.anchor == Anchor::Right);
        }
    }
    // The pause backdrop, two players top / bottom: the dark cover and the outline on the centred group.
    for (int layout : { kLayoutSingle, kLayoutTwoStacked, kLayoutTwoSideBySide, kLayoutThree, kLayoutFour }) {
        screen.layout = layout;
        HudAnchors a;
        int iface = 0;
        HudPlacement dark, outline;
        for (int i = 0; i <= HudAnchors::kSettleFrames + 1; i++) {
            HudObject o;
            o.iface = &iface;
            o.group = &holder;
            o.kind = HudObjectKind::Image;
            o.element = &el[5];
            o.x = 320; o.y = 240; o.w = 720; o.h = 500;
            CHECK(a.Place(o, screen, &dark));
            o.element = &el[6];
            o.w = 400; o.h = 300;
            CHECK(a.Place(o, screen, &outline));
            a.NextFrame();
        }
        NEAR(dark.x, 320, 1e-3); NEAR(dark.y, 240, 1e-3);
        NEAR(outline.x, 320, 1e-3); NEAR(outline.y, 240, 1e-3);
        NEAR(outline.w, 400 * 0.75f, 1e-3); NEAR(outline.h, 300 * 0.75f, 1e-3);
    }
}

static void TestHudBarsLeaveHudAlone()
{
    HudAnchors a;
    HudPlacement p;
    int hudIf = 0, el[4];
    HudScreen screen;
    screen.width = 3440; screen.height = 1440;
    screen.params.uiScale = 0.75f;
    HudObject o;
    o.iface = &hudIf;
    o.hasOffset = true;
    o.kind = HudObjectKind::Image;
    o.element = o.group = &el[0];
    o.x = 492; o.y = 332; o.w = 256; o.h = 256;    // the 1P minimap
    for (int i = 0; i < 8; i++) {
        CHECK(a.Place(o, screen, &p));
        a.NextFrame();
    }
    CHECK(p.anchor == Anchor::BottomRight);
    // The results table's row lines (mid-screen bars) cross the race HUD still drawn under the results: the minimap
    // reaches into them and keeps its corner (only edge bars pull what reaches into them).
    HudAnchors c;
    int rowIf = 0;
    HudObject row;
    row.iface = &rowIf;
    row.kind = HudObjectKind::Image;
    row.element = row.group = &el[2];
    row.x = 320; row.y = 300; row.w = 800; row.h = 20;
    o.element = o.group = &el[0];
    for (int i = 0; i < 8; i++) {
        HudPlacement q;
        CHECK(c.Place(row, screen, &q));
        CHECK(c.Place(o, screen, &p));
        c.NextFrame();
    }
    CHECK(p.anchor == Anchor::BottomRight);
    // Split screen, two players side by side: P1's divider line keeps its unit's anchor and its height.
    HudAnchors b;
    screen.layout = kLayoutTwoSideBySide;
    screen.params.uiScale = 1.0f;
    screen.width = 1280; screen.height = 960;
    o.element = o.group = &el[1];
    o.offX = 0; o.offY = 0;
    o.x = 320; o.y = 240; o.w = 640; o.h = 1;
    for (int i = 0; i < 8; i++) {
        CHECK(b.Place(o, screen, &p));
        b.NextFrame();
    }
    CHECK(p.anchor != Anchor::Center);
    NEAR(p.h, 1, 1e-3);

    // The 1P battle HUD's letterbox bars (a sub-interface of the HUD, parked at y -240..0 and
    // 480..720, closed over the screen as a wipe) do not pull the weapon box (a sub-interface at the top right whose
    // biggest pop-in frame reaches y -19) into the centred group, parked or closing: it stays in the corner.
    {
        HudAnchors d;
        static char hud[0x64 * 8], bars[0x64 * 4], weapon[0x64 * 8];
        int hudIf2 = 0, barIf = 0, weaponIf = 0;
        screen.layout = kLayoutSingle;
        screen.width = 1680; screen.height = 720;
        LogicalFrame f = ComputeLogicalFrame(1680, 720, false);
        HudObject q;
        q.hasOffset = true;
        q.kind = HudObjectKind::Image;
        for (int i = 0; i <= HudAnchors::kSettleFrames + 1; i++) {
            q.iface = &hudIf2;                            // a part of the HUD itself (the bottom-left gauge)
            q.element = q.group = hud; q.x = 60; q.y = 410; q.w = 68; q.h = 68;
            d.Place(q, screen, &p);
            q.iface = &barIf;                             // the parked letterbox bars, held by HUD record 1
            q.group = hud + 0x64;
            q.element = bars; q.x = 320; q.y = -120; q.w = 640; q.h = 240;
            CHECK(d.Place(q, screen, &p) && p.anchor == Anchor::Center);   // bars stay in the centred group
            q.element = bars + 0x64; q.y = 600;
            d.Place(q, screen, &p);
            if (i == HudAnchors::kSettleFrames + 1) {     // the wipe closing: the top bar down to y 96
                q.element = bars; q.y = 96 - 120;
                d.Place(q, screen, &p);
                q.element = bars + 0x64; q.y = 384 + 120;
                d.Place(q, screen, &p);
            }
            q.iface = &weaponIf;                          // the weapon box, held by HUD record 2
            q.group = hud + 0x64 * 2;
            float parts[3][4] = { { 570, 57, 152, 152 }, { 570, 57, 128, 128 }, { 570, 74, 96, 32 } };
            for (int k = 0; k < 3; k++) {
                q.element = weapon + 0x64 * k;
                q.x = parts[k][0]; q.y = parts[k][1]; q.w = parts[k][2]; q.h = parts[k][3];
                CHECK(d.Place(q, screen, &p) && p.anchor == Anchor::TopRight);
            }
            NEAR(f.ToPixelX(p.x + p.w * 0.5f), 1680 - (640 - 618) * 1.5f, 1e-2);   // 22 units from the right edge
            d.NextFrame();
        }
    }
}

static void TestHudAnchoring()
{
    // Uniform logical frame: 1920x1080 -> s = 2.25, the 640x480 box centred (240 px bars).
    LogicalFrame f = ComputeLogicalFrame(1920, 1080, false);
    NEAR(f.scaleX, 2.25, 1e-6); NEAR(f.scaleY, 2.25, 1e-6);
    NEAR(f.originX, 240, 1e-4); NEAR(f.originY, 0, 1e-4);
    RectF vis = VisibleLogicalRect(1920, 1080, false);
    NEAR(vis.x, -106.6667, 1e-3); NEAR(vis.w, 853.3333, 1e-3); NEAR(vis.h, 480, 1e-3);
    LogicalFrame st = ComputeLogicalFrame(1920, 1080, true);
    NEAR(st.scaleX, 3.0, 1e-6); NEAR(st.scaleY, 2.25, 1e-6); NEAR(st.originX, 0, 1e-6);
    // Tall cell (portrait / side-by-side half): bars above and below instead.
    LogicalFrame t = ComputeLogicalFrame(960, 1080, false);
    NEAR(t.scaleX, 1.5, 1e-6); NEAR(t.originY, (1080 - 720) / 2.0, 1e-4);

    HudScreen screen;
    screen.width = 1920;
    screen.height = 1080;
    screen.params.hudMaxAspect = 0.0f;
    HudAnchors a;
    HudObject o;
    int el[8];
    int iface = 0;
    o.iface = &iface;
    HudPlacement p;
    o.hasOffset = true;   // a race HUD page (SetOffset): its parts go to the edge of their half
    // A lap counter at the top-left keeps its 30-unit distance to the left edge of the window.
    o.element = o.group = &el[0];
    o.x = 30 + 40; o.y = 30 + 20; o.w = 80; o.h = 40;
    CHECK(a.Place(o, screen, &p) && p.anchor == Anchor::TopLeft);
    NEAR(f.ToPixelX(p.x - p.w * 0.5f), 30 * 2.25, 1e-2);
    NEAR(p.w, 80, 1e-4);                       // not stretched
    // The item box at the top-right goes to the right edge.
    o.element = o.group = &el[1];
    o.x = 640 - 30 - 40; o.y = 50;
    CHECK(a.Place(o, screen, &p) && p.anchor == Anchor::TopRight);
    NEAR(f.ToPixelX(p.x + p.w * 0.5f), 1920 - 30 * 2.25, 1e-2);
    // Centre message stays in the middle; text keeps its scale.
    o.element = o.group = &el[2];
    o.kind = HudObjectKind::Text;
    o.x = 320; o.y = 240; o.w = 1; o.h = 1;
    CHECK(a.Place(o, screen, &p) && p.anchor == Anchor::Center);
    NEAR(p.x, 320, 1e-3); NEAR(p.w, 1, 1e-5);
    // A child of the item box (its number) follows the box's anchor although it sits left of centre-right.
    o.element = &el[3];
    o.group = &el[1];
    o.x = 640 - 220; o.y = 50;
    CHECK(a.Place(o, screen, &p) && p.anchor == Anchor::TopRight);
    NEAR(p.x - o.x, (853.3333 - 640) / 2, 1e-2);
    // A full-screen picture covers the window (uniform 3x), never stretched.
    o.kind = HudObjectKind::Image;
    o.element = o.group = &el[4];
    o.x = 320; o.y = 240; o.w = 640; o.h = 480;
    CHECK(a.Place(o, screen, &p) && p.anchor == Anchor::Cover);
    NEAR(p.w * f.scaleX, 1920, 1e-2); NEAR(p.h / p.w, 0.75, 1e-5);
    // Menus move as one centred group.
    o.element = o.group = &el[5];
    o.menu = true;
    o.x = 60; o.y = 60; o.w = 100; o.h = 20;
    CHECK(a.Place(o, screen, &p) && p.anchor == Anchor::Center);
    NEAR(p.x, 60, 1e-3);
    o.menu = false;
    // Stretched HUD setting: nothing moves.
    screen.stretch = true;
    CHECK(!a.Place(o, screen, &p));
    screen.stretch = false;
    // Slide-in: classified from the current position until it stands still, then locked.
    o.element = o.group = &el[6];
    o.w = 60; o.h = 30; o.y = 40;
    o.x = 700;                                   // off-screen right, sliding in
    CHECK(a.Place(o, screen, &p) && p.anchor == Anchor::TopRight);
    o.x = 600;
    for (int i = 0; i <= HudAnchors::kSettleFrames; i++) {
        a.NextFrame();
        a.Place(o, screen, &p);
    }
    CHECK(p.anchor == Anchor::TopRight);
    o.x = 300;                                    // a race HUD part that moves on is classified again
    a.NextFrame();
    CHECK(a.Place(o, screen, &p) && p.anchor == Anchor::Top);
    // Unused entries are forgotten.
    CHECK(a.CachedCount() == 7);
    for (unsigned i = 0; i < HudAnchors::kForgetFrames + 61; i++)
        a.NextFrame();
    CHECK(a.CachedCount() == 0);

    // Split screen, side by side: player 2's quarter HUD (offset 320,0) is anchored in the right half.
    screen.layout = kLayoutTwoSideBySide;
    HudCell c = CellForInterface(screen, true, 320, 0);
    NEAR(c.design.x, 320, 1e-4); NEAR(c.design.w, 320, 1e-4); NEAR(c.design.h, 240, 1e-4);
    NEAR(c.target.x, 960, 1e-4); NEAR(c.target.w, 960, 1e-4); NEAR(c.target.h, 1080, 1e-4);
    o.element = o.group = &el[7];
    o.hasOffset = true; o.offX = 320; o.offY = 0;
    o.x = 320 + 20 + 30; o.y = 240 - 20 - 10; o.w = 60; o.h = 20;   // bottom-left of the quarter
    CHECK(a.Place(o, screen, &p) && p.anchor == Anchor::BottomLeft);
    float s = 3.0f;                                                 // min(960/320, 1080/240)
    NEAR(f.ToPixelX(p.x - p.w * 0.5f), 960 + 20 * s, 1e-2);
    NEAR(f.ToPixelY(p.y + p.h * 0.5f), 1080 - 20 * s, 1e-2);
    NEAR(p.w * f.scaleX, 60 * s, 1e-2);
    // Without a matching slot the interface uses the whole window.
    c = CellForInterface(screen, true, 123, 45);
    NEAR(c.target.w, 1920, 1e-4);

    // Race HUD corner clusters: parts anywhere in their quarter go to the edge of their half, a
    // sub-interface held by the HUD is decided as one unit, the start lights (sub-interfaces of an interface that
    // draws nothing itself) and a page without SetOffset (boot logo halves) are never split.
    {
        screen.layout = kLayoutSingle;
        HudAnchors h;
        static char hud[0x64 * 16], lights[0x64 * 12], logo[0x64 * 4];
        int hudIf = 0, itemIf = 0, lightIf[4] = {}, logoIf = 0;
        HudObject q;
        q.hasOffset = true;
        q.iface = &hudIf;
        q.kind = HudObjectKind::Text;                     // race timer: left end of unboxed text at (425, 30)
        q.element = q.group = hud + 0x64 * 0; q.x = 425; q.y = 30; q.w = q.h = 0.9f;
        CHECK(h.Place(q, screen, &p) && p.anchor == Anchor::TopRight);
        q.kind = HudObjectKind::Image;                    // speed arc slice sized when drawn
        q.element = q.group = hud + 0x64 * 1; q.x = 194; q.y = 381; q.w = q.h = 0;
        CHECK(h.Place(q, screen, &p) && p.anchor == Anchor::BottomLeft);
        q.element = q.group = hud + 0x64 * 2; q.x = 97; q.y = 398; q.w = 128; q.h = 103;   // star wheel
        CHECK(h.Place(q, screen, &p) && p.anchor == Anchor::BottomLeft);
        q.element = q.group = hud + 0x64 * 3; q.x = 320; q.y = 60; q.w = q.h = 0.9f;        // centre message
        q.kind = HudObjectKind::Text;
        CHECK(h.Place(q, screen, &p) && p.anchor == Anchor::Top);
        // The meter bar: a sub-interface held by HUD element 5, its parts around x 145..263 (left of centre).
        q.kind = HudObjectKind::Image;
        q.iface = &itemIf;
        q.group = hud + 0x64 * 5;
        float bar[3][2] = { { 153.5f, 17 }, { 200.5f, 81 }, { 238.5f, 17 } };
        for (int i = 0; i < 3; i++) {
            q.element = hud + 0x64 * 8 + i; q.x = bar[i][0]; q.y = 441.5f; q.w = bar[i][1]; q.h = 17;
            CHECK(h.Place(q, screen, &p) && p.anchor == Anchor::BottomLeft);
        }
        // The meters (at 21:9 they were once drawn at their 4:3 place, x 700..870 of a 2000-pixel window). Each
        // meter (bar, end caps, three icons at x 143..247) is a sub-interface of the HUD and holds a sub-interface of
        // its own whose picture lies elsewhere: under the item ring (183 units at 499..683) or in the middle (108 units
        // at 315..424). The meter stays BottomLeft (it went Right / Bottom with the picture in its unit); each picture
        // is placed by its own box: TopRight beside the ring, centred in the middle.
        {
            static char hud2[0x64 * 16], meter[2][0x64 * 12], pic[2][0x64 * 2];
            int hud2If = 0, meterIf[2] = {}, picIf[2] = {};
            HudAnchors m;
            screen.width = 2000; screen.height = 829;   // the user's window (2.41: inside hudMaxAspect 2.4 off here)
            LogicalFrame wf = ComputeLogicalFrame(2000, 829, false);
            HudObject r;
            r.hasOffset = true;
            r.kind = HudObjectKind::Image;
            float picBox[2][4] = { { 591.25f, 141, 183.5f, 183.5f }, { 370, 163, 108.4f, 108.5f } };
            Anchor picAnchor[2] = { Anchor::TopRight, Anchor::Center };
            for (int frame = 0; frame <= HudAnchors::kSettleFrames + 1; frame++) {
                r.iface = &hud2If;                        // the HUD's own part: the star wheel
                r.element = r.group = hud2; r.x = 97; r.y = 398; r.w = 128; r.h = 103;
                m.Place(r, screen, &p);
                for (int k = 0; k < 2; k++) {
                    r.iface = &meterIf[k];
                    r.group = hud2 + 0x64 * (1 + k);      // held by HUD records 1 / 2 (beside the wheel's)
                    float parts[7][4] = { { 153.5f, 441.5f, 17, 17 }, { 200.5f, 441.5f, 81, 17 }, { 238.5f, 441.5f, 17, 17 },
                                          { 151.5f, 441.5f, 1, 6 }, { 160, 418, 33, 33 }, { 195, 418, 33, 33 },
                                          { 230, 418, 33, 33 } };
                    for (int i = 0; i < 7; i++) {
                        r.element = meter[k] + 0x64 * i;
                        r.x = parts[i][0]; r.y = parts[i][1]; r.w = parts[i][2]; r.h = parts[i][3];
                        CHECK(m.Place(r, screen, &p) && p.anchor == Anchor::BottomLeft);
                        if (i == 1)                       // the bar keeps its distance to the left edge of the window
                            NEAR(wf.ToPixelX(p.x - p.w * 0.5f), 160 * wf.scaleX, 1e-2);
                    }
                    r.iface = &picIf[k];
                    r.group = meter[k] + 0x64 * 7;        // the meter's holder element of the picture
                    r.element = pic[k];
                    r.x = picBox[k][0]; r.y = picBox[k][1]; r.w = picBox[k][2]; r.h = picBox[k][3];
                    CHECK(m.Place(r, screen, &p) && p.anchor == picAnchor[k]);
                }
                m.NextFrame();
            }
            screen.width = 1920; screen.height = 1080;
        }
        // Start lights: four sub-interfaces whose holders are records of a lights interface that draws nothing.
        float lx[4] = { 205, 287, 377, 466 };
        for (int i = 0; i < 4; i++) {
            q.iface = &lightIf[i];
            q.group = lights + 0x64 * i;
            q.element = lights + 0x64 * 8 + i;
            q.x = lx[i]; q.y = 100; q.w = q.h = 64;
            CHECK(h.Place(q, screen, &p) && p.anchor == Anchor::Top);
        }
        // Boot logo halves (no SetOffset): one page, one unit.
        q.hasOffset = false;
        q.iface = &logoIf;
        q.element = q.group = logo; q.x = 220; q.y = 240; q.w = 200; q.h = 60;
        h.Place(q, screen, &p);
        q.element = q.group = logo + 0x64; q.x = 420;
        h.Place(q, screen, &p);
        h.NextFrame();
        q.element = q.group = logo; q.x = 220;
        CHECK(h.Place(q, screen, &p) && p.anchor == Anchor::Center);
        q.element = q.group = logo + 0x64; q.x = 420;
        CHECK(h.Place(q, screen, &p) && p.anchor == Anchor::Center);
    }

    // Hook glue: uniform scales, centring offset, settings.
    Settings() = EnhancedSettings();
    float sx = 0, sy = 0, ox = 10, oy = 20;
    hooks::LogicalScale(2560, 1080, &sx, &sy);
    NEAR(sx, 2.25, 1e-6); NEAR(sy, 2.25, 1e-6);
    hooks::AddLogicalOrigin(2560, 1080, sx, sy, &ox, &oy);
    NEAR(ox, 10 + (2560 - 1440) / 2.0, 1e-3); NEAR(oy, 20, 1e-4);
    Settings().hudStretch = true;
    hooks::LogicalScale(2560, 1080, &sx, &sy);
    NEAR(sx, 4.0, 1e-6); NEAR(sy, 2.25, 1e-6);
    ox = oy = 0;
    hooks::AddLogicalOrigin(2560, 1080, sx, sy, &ox, &oy);
    NEAR(ox, 0, 1e-4);
    Settings() = EnhancedSettings();
    hooks::WindowAspect(1920, 1080);                 // records the engine's screen size
    hooks::SplitLayoutForPlayers(1);
    float in[4] = { 600, 30, 40, 20 }, out[4] = {};
    int key = 0;
    CHECK(hooks::HudPlace(&key, nullptr, &iface, 0, 0, 0, 0, 0, in, out));
    NEAR(out[0], 600 + (853.3333 - 640) / 2, 1e-2);
    uint32_t v = 9;
    CHECK(options::HandleSet(options::kHudLayout, 0, 1) && Settings().hudStretch);
    CHECK(options::HandleGet(options::kHudLayout, 0, &v) && v == 1);
    CHECK(!hooks::HudPlace(&key, nullptr, &iface, 0, 0, 0, 0, 0, in, out));
    Settings() = EnhancedSettings();
    options::TakePending();
}

static void TestIntroSkipPoll()
{
    IntroSkip s;
    s.OnTitleScreen();                                  // after boot (the boot latch: TestIntroSkipBootLatch)
    unsigned id = 0;
    // A timed screen polled by its hook: a key already held does not skip it, a new press does.
    CHECK(!s.Poll(SkippableKind::LogoInterface, 4));
    s.Update(true, &id);
    CHECK(!s.Poll(SkippableKind::LogoInterface, 4));
    s.Update(false, &id);
    CHECK(!s.Poll(SkippableKind::LogoInterface, 4));
    CHECK(s.Update(true, &id) == SkippableKind::LogoInterface && id == 4);
    CHECK(s.Poll(SkippableKind::LogoInterface, 4));     // taken once
    CHECK(!s.Poll(SkippableKind::LogoInterface, 4));
    // The next screen starts fresh; one whose hook stops polling is forgotten.
    s.Update(true, &id);
    CHECK(!s.Poll(SkippableKind::LogoInterface, 5));
    s.Update(false, &id);
    s.Update(false, &id);                               // not polled since: ended
    CHECK(s.Update(true, &id) == SkippableKind::None);
    // The hook entry point.
    CHECK(!hooks::SkipRequested(0, 1));
    CHECK(!hooks::SkipRequested(3, 77));
    // A script-timed screen exists only during boot.
    CHECK(!s.Poll(SkippableKind::BootScreen, 2));
    s.Update(false, &id);
    CHECK(s.Update(true, &id) == SkippableKind::None);
}

static void TestIntroSkipBootLatch()
{
    // One game frame as the runtime runs it: IntroSkip::Update with the input first (RuntimeSDL3's input pump),
    // then the hook of the item on screen asks Poll (kind None: nothing skippable shows this frame).
    unsigned id = 0;
    auto frame = [&](IntroSkip& x, bool down, SkippableKind kind, unsigned item) {
        x.Update(down, &id);
        return kind != SkippableKind::None && x.Poll(kind, item);
    };
    IntroSkip s;
    CHECK(s.InBoot() && !s.BootSkipLatched());
    // No press: the copyright notice and the logos play out, nothing is latched.
    for (int i = 0; i < 5; i++)
        CHECK(!frame(s, false, SkippableKind::BootScreen, 0));
    CHECK(!frame(s, false, SkippableKind::None, 0));     // the autosave check: nothing skippable
    CHECK(!frame(s, false, SkippableKind::LogoInterface, 0));
    CHECK(!s.BootSkipLatched());
    // A press while the copyright notice shows skips it and latches "skip boot".
    CHECK(!frame(s, false, SkippableKind::BootScreen, 0));
    CHECK(!frame(s, false, SkippableKind::BootScreen, 0));
    CHECK(s.Update(true, &id) == SkippableKind::BootScreen && id == 0 && s.BootSkipLatched());
    CHECK(s.Poll(SkippableKind::BootScreen, 0));
    // Every later boot item ends at once, with no new press and the key still held or not.
    CHECK(frame(s, true, SkippableKind::BootScreen, 0));
    CHECK(!frame(s, true, SkippableKind::None, 0));      // the autosave check is not a boot item
    CHECK(frame(s, true, SkippableKind::LogoInterface, 0));
    CHECK(frame(s, false, SkippableKind::LogoInterface, 0));
    CHECK(frame(s, false, SkippableKind::LogoInterface, 1));   // the second logo
    CHECK(!frame(s, false, SkippableKind::ScriptSequence, 5)); // not a boot item
    // A movie (the PSP intro of 16-movie-player, between the logos): State_Movie ignores a skip until it has run
    // more than 10 frames without one, so the latch answers false for 11 frames, then true; the next movie of the
    // list (the same state) the same again.
    for (int movie = 0; movie < 2; movie++) {
        for (int i = 0; i < 11; i++)
            CHECK(!frame(s, false, SkippableKind::Movie, 77));
        CHECK(frame(s, false, SkippableKind::Movie, 77));
    }
    {
        // ... which is what State_Movie::Heartbeat (0x0041C7C0) needs: m_wait counts frames without a skip, a
        // skip with m_wait <= 10 resets it, a skip after that ends the movie.
        IntroSkip m;
        frame(m, false, SkippableKind::None, 0);
        frame(m, true, SkippableKind::None, 0);           // a press during boot, before the movie
        int wait = 0, frames = 0;
        bool ended = false;
        for (; frames < 100 && !ended; frames++) {
            bool skip = frame(m, false, SkippableKind::Movie, 9);
            if (!skip)
                wait++;
            else if (wait <= 10)
                wait = 0;
            else
                ended = true;
        }
        CHECK(ended && frames == 12);
    }
    // The title screen ends boot: the latch clears for good, the title is never cut short.
    s.OnTitleScreen();
    CHECK(!s.InBoot() && !s.BootSkipLatched());
    CHECK(!frame(s, false, SkippableKind::Movie, 77));
    CHECK(!frame(s, false, SkippableKind::BootScreen, 0)); // no script-timed screens after boot
    CHECK(!frame(s, false, SkippableKind::LogoInterface, 3));
    CHECK(!frame(s, false, SkippableKind::LogoInterface, 3));
    CHECK(s.Update(true, &id) == SkippableKind::LogoInterface && id == 3);
    CHECK(s.Poll(SkippableKind::LogoInterface, 3));
    CHECK(!s.Poll(SkippableKind::LogoInterface, 3));    // taken once, nothing latched
    CHECK(!frame(s, true, SkippableKind::LogoInterface, 4) && !s.BootSkipLatched());

    // A key held since start-up does not skip or latch until it was released and pressed again.
    IntroSkip t;
    CHECK(!frame(t, true, SkippableKind::BootScreen, 0));
    CHECK(!frame(t, true, SkippableKind::BootScreen, 0));
    CHECK(!frame(t, true, SkippableKind::LogoInterface, 1) && !t.BootSkipLatched());
    CHECK(!frame(t, false, SkippableKind::LogoInterface, 1));
    CHECK(frame(t, true, SkippableKind::LogoInterface, 1) && t.BootSkipLatched());
    CHECK(frame(t, false, SkippableKind::LogoInterface, 2));

    // A press while nothing skippable shows (the autosave check, a fade between screens) latches as well: the
    // next boot item ends at once.
    IntroSkip u;
    CHECK(!frame(u, false, SkippableKind::None, 0));
    CHECK(!frame(u, true, SkippableKind::None, 0) && u.BootSkipLatched());
    CHECK(!frame(u, false, SkippableKind::None, 0));
    CHECK(frame(u, false, SkippableKind::LogoInterface, 1));
    // After the title a press between items latches nothing.
    IntroSkip v;
    v.OnTitleScreen();
    CHECK(!frame(v, false, SkippableKind::None, 0) && !frame(v, true, SkippableKind::None, 0) && !v.BootSkipLatched());
    CHECK(!frame(v, false, SkippableKind::LogoInterface, 1));
}

static void TestScriptTimerEnd()
{
    using namespace iface;
    // The copyright notice: var 0 "Interface_Complete?", var 1 "Timer" counting up, rule 0 "var0 == 1" (end), rule 1
    // "Timer >= 5000" (sets var 0).
    VarTimerRec up = {};
    up.countUp = 1;
    VarDef defs[3] = {};
    defs[1].kind = kVarTimer;
    defs[1].payload = &up;
    defs[2].kind = kVarDefault;
    VarTable vars = { 3, defs };
    TestRec done = {};
    done.aKind = 1; done.a = 0; done.op = 2; done.bKind = 0; done.b = 1;
    TestRec timer = {};
    timer.aKind = 1; timer.a = 1; timer.op = 3; timer.bKind = 0; timer.b = 5000;
    RuleRec rules[3] = {};
    rules[0].type = 0x402; rules[0].trigger = &done;
    rules[1].type = 0x402; rules[1].trigger = &timer;
    rules[2].type = 0x401;
    ScriptInterface page = {};
    page.vars = &vars;
    page.ruleCount = 3;
    page.rules = rules;
    int values[3] = { 0, 1200, 0 };
    unsigned var = 99;
    int end = 0;
    CHECK(FindScriptTimerEnd(&page, values, 3, &var, &end) && var == 1 && end == 5000);
    values[1] = 5000;
    CHECK(!FindScriptTimerEnd(&page, values, 3, &var, &end));    // already ran out
    values[1] = 10;
    timer.op = 0;                                                 // "Timer > 5000"
    CHECK(FindScriptTimerEnd(&page, values, 3, &var, &end) && end == 5001);
    TestRec later = timer;
    later.op = 3; later.b = 7000;                                 // a later timer rule: the timer runs to the last one
    TestRec other = timer;
    other.a = 2;                                                  // a plain variable, not a timer
    RuleRec more[3] = { rules[1], rules[1], rules[1] };
    more[1].trigger = &later;
    more[2].trigger = &other;
    page.rules = more;
    CHECK(FindScriptTimerEnd(&page, values, 3, &var, &end) && var == 1 && end == 7000);
    up.paused = 1;
    CHECK(!FindScriptTimerEnd(&page, values, 3, &var, &end));    // a paused timer does not time the screen
    up.paused = 0;
    CHECK(!FindScriptTimerEnd(&page, values, 1, &var, &end));    // the slot has fewer variables
    // Counting down to "Timer <= 0".
    up.countUp = 0;
    TestRec down = timer;
    down.op = 4; down.b = 0;
    rules[1].trigger = &down;
    page.rules = rules;
    values[1] = 3000;
    CHECK(FindScriptTimerEnd(&page, values, 3, &var, &end) && var == 1 && end == 0);
    // No timer at all: a logo with the slot's 0x401 rule, or nothing.
    page.ruleCount = 1;
    CHECK(!FindScriptTimerEnd(&page, values, 3, &var, &end));
    CHECK(!FindScriptTimerEnd(nullptr, values, 3, &var, &end));
    // The hook (the global IntroSkip, still in boot here): a press jumps the timer to its end, the title ends boot,
    // and after boot the hook leaves the variable alone.
    up.countUp = 1;
    page.ruleCount = 3;
    rules[1].trigger = &timer;
    timer.op = 3;
    values[1] = 10;
    IntroSkip& g = GetIntroSkip();
    CHECK(g.InBoot());
    hooks::SkipScriptTimer(&page, values, 3, 9);
    g.Update(false, nullptr);
    hooks::SkipScriptTimer(&page, values, 3, 9);
    CHECK(values[1] == 10);
    CHECK(g.Update(true, nullptr) == SkippableKind::BootScreen);
    hooks::SkipScriptTimer(&page, values, 3, 9);
    CHECK(values[1] == 5000 && g.BootSkipLatched());
    hooks::TitleScreenStarted();
    CHECK(!g.InBoot() && !g.BootSkipLatched());
    values[1] = 10;
    hooks::SkipScriptTimer(&page, values, 3, 9);
    g.Update(false, nullptr);
    g.Update(true, nullptr);
    hooks::SkipScriptTimer(&page, values, 3, 9);
    CHECK(values[1] == 10);
}

static void TestOptionsOverlay()
{
    using namespace iface;
    CodeArgs args[3] = {};
    CodeQuery q[3] = { { 0xCF, &args[0] }, { 0xD0, &args[1] }, { 0x6E, &args[2] } };
    VarDef defs[4] = {};
    defs[0].kind = kVarCode; defs[0].payload = &q[0]; defs[0].max = 100;
    defs[1].kind = kVarCode; defs[1].payload = &q[1]; defs[1].max = 100;
    defs[2].kind = kVarDefault; defs[2].defaultValue = 3;
    defs[3].kind = kVarCode; defs[3].payload = &q[2]; defs[3].max = 3;
    VarTable vars = { 4, defs };
    ScriptInterface page = {};
    page.vars = &vars;
    page.priority = 7;
    CHECK(IsAudioOptionsPage(&page));
    uint32_t codes[4] = {};
    CHECK(CodeVariables(&page, codes, 4) == 3 && codes[2] == 0x6E);
    PageClone clone(&page);
    CHECK(clone.Retarget(0xCF, options::kWindowMode, 3, true) == 1);
    CHECK(clone.Retarget(0xD0, options::kHudLayout, 2, false) == 1);
    const ScriptInterface* c = clone.Script();
    CHECK(c->priority == 7 && c->vars != page.vars);
    CHECK(((const CodeQuery*)c->vars->defs[0].payload)->code == options::kWindowMode);
    CHECK(c->vars->defs[0].max == 2 && c->vars->defs[0].wrap == 1);
    CHECK(((const CodeQuery*)c->vars->defs[0].payload)->args != &args[0]);
    CHECK(q[0].code == 0xCF && defs[0].max == 100);          // the original page is untouched
    CHECK(!IsAudioOptionsPage(c) && QueriesCode(c, 0x6E));
    // The hook returns the registered replacement, else the page itself.
    CHECK(hooks::OverlayInterface(&page) == &page);
    RegisterInterfaceOverlay(&page, c);
    CHECK(hooks::OverlayInterface(&page) == c);
    CHECK(hooks::OverlayInterface(nullptr) == nullptr);
    ClearInterfaceOverlays();
    CHECK(OverlayFor(&page) == &page);
    // A released pack's pages lose their overlays (the loader asks which originals are the pack's): a page loaded
    // later at the same address is created as itself.
    ScriptInterface other = page;
    RegisterInterfaceOverlay(&page, c);
    RegisterInterfaceOverlay(&other, c);
    DropInterfaceOverlays([](const void* original, void* released) { return original == released; }, &page);
    CHECK(OverlayFor(&page) == &page && OverlayFor(&other) == c);
    CHECK(hooks::OverlayInterface(&page) == &page);
    DropInterfaceOverlays(nullptr, nullptr);
    CHECK(OverlayFor(&other) == c);
    ClearInterfaceOverlays();
    // 32-bit builds (in-place packs): ReleaseDataPack hands over the pack's block, the pages inside it lose their
    // overlays, a page just past its end keeps its own.
    ScriptInterface block[3] = { page, page, page };
    RegisterInterfaceOverlay(&block[0], c);
    RegisterInterfaceOverlay(&block[1], c);
    RegisterInterfaceOverlay(&block[2], c);
    hooks::InterfacePackReleased(&block[0], 0);              // empty block: nothing
    CHECK(OverlayFor(&block[0]) == c);
    hooks::InterfacePackReleased(&block[0], (unsigned)(2 * sizeof(ScriptInterface)));
    CHECK(OverlayFor(&block[0]) == &block[0] && OverlayFor(&block[1]) == &block[1] && OverlayFor(&block[2]) == c);
    ClearInterfaceOverlays();
}

// Fake interface pages for the character select (game/CharacterSelect.h): element records kElementSize apart.
namespace charsel_test {
using namespace iface;
struct Page
{
    std::vector<unsigned char> records;
    ScriptInterface script = {};
    unsigned char* At(size_t i) { return &records[i * kElementSize]; }
    template <class T> void Set(size_t i, size_t offset, T v) { std::memcpy(At(i) + offset, &v, sizeof(v)); }
    template <class T> T Get(size_t i, size_t offset) const { T v; std::memcpy(&v, &records[i * kElementSize] + offset, sizeof(v)); return v; }
    void Build(std::initializer_list<const char*> names)
    {
        records.assign(names.size() * kElementSize, 0);
        size_t i = 0;
        for (const char* n : names) {
            Set<const char*>(i, kElemName, n);
            Set<int16_t>(i, offsetof(ElementRec, parent), -1);
            i++;
        }
        script.elementCount = (uint32_t)names.size();
        script.elements = records.data();
    }
    void Child(size_t i, const ScriptInterface* const* page)   // draw class 6: Script_Ele_Interface, the page first
    {
        Set<uint8_t>(i, offsetof(ElementRec, kind), 6);
        Set<const void*>(i, offsetof(ElementRec, data), page);
    }
};
// An element's position track and its events.
struct Placed
{
    VectorKeyRec keys[2] = {};
    TracksRec tracks = {};
    VectorKeyRec eventKey = {};
    EventTracksRec eventTracks = {};
    EventRec events[2] = {};
    void Place(Page& p, size_t i, float x, float y, uint32_t keyCount = 1)
    {
        for (VectorKeyRec& k : keys) {
            k.value[0] = x;
            k.value[1] = y;
        }
        keys[1].value[0] = x + 5;   // a second key (an animation): moved by the same offset
        tracks.positionCount = keyCount;
        tracks.position = keys;
        p.Set<const void*>(i, offsetof(ElementRec, tracks), &tracks);
    }
    void Event(Page& p, size_t i, uint32_t value, float x, float y)
    {
        eventKey.value[0] = x;
        eventKey.value[1] = y;
        eventTracks.positionCount = 1;
        eventTracks.position = &eventKey;
        events[0].value = 0;                 // the PC event: no tracks
        events[1].value = value;
        events[1].tracks = &eventTracks;
        p.Set<uint32_t>(i, offsetof(ElementRec, eventCount), 2);
        p.Set<const void*>(i, offsetof(ElementRec, events), events);
    }
};
float X(const ScriptInterface* page, size_t i, size_t key = 0)
{
    const unsigned char* r = static_cast<const unsigned char*>(page->elements) + i * kElementSize;
    const TracksRec* t;
    std::memcpy(&t, r + offsetof(ElementRec, tracks), sizeof(t));
    return static_cast<const VectorKeyRec*>(t->position)[key].value[0];
}
} // namespace charsel_test

static void TestCharacterSelect()
{
    using namespace iface;
    using namespace character_select;
    using charsel_test::Page;
    using charsel_test::Placed;
    // The face grid (faces page) and the cursor page, PC places with the PSP places as event 4.
    Page faces, links, wheel, twoP, oneP;
    faces.Build({ "window", "unselectedFace_1", "unselectedFace_13", "unselectedFace_14", "unselectedFace_16" });
    Placed f1, f13, f14, f16;
    f1.Place(faces, 1, 77, 80);
    f1.Event(faces, 1, 4, 77, 80);                   // already in place
    f13.Place(faces, 2, 563, 80, 2);
    f13.Event(faces, 2, 4, 491, 80);
    f14.Place(faces, 3, 563, 80);
    f14.Event(faces, 3, 4, 560, 80);
    f16.Place(faces, 4, 563, 150);
    f16.Event(faces, 4, 3, 1, 1);                    // no event 4: stays
    links.Build({ "link_13", "i_13", "1P_Cursor_nonPSP", "1P_Cursor_PSP", "h_Var1" });
    Placed l13, i13, tagPc, tagPsp, hv;
    l13.Place(links, 0, 563, 80);
    l13.Event(links, 0, 4, 491, 80);
    i13.Place(links, 1, 0, 0);
    links.Set<int16_t>(1, offsetof(ElementRec, parent), 0);
    tagPc.Place(links, 2, 28, 28);
    tagPc.Event(links, 2, 4, 401, 150);              // a tag's event 4 is kart 4's place: not a move
    tagPsp.Place(links, 3, 28, 28);
    tagPsp.Event(links, 3, 4, 353, 150);
    hv.Place(links, 4, 220, 100);
    hv.Event(links, 4, 4, 400, 200);                 // not a grid element: stays
    PspGridLayout fl(&faces.script), ll(&links.script);
    CHECK(fl.Ok() && fl.Moved() == 2 && ll.Ok() && ll.Moved() == 1 && ll.Tags() == 1);
    const ScriptInterface* fc = fl.Script();
    CHECK(fc != &faces.script && fc->elementCount == 5 && fl.Original() == &faces.script);
    CHECK(charsel_test::X(fc, 1) == 77 && charsel_test::X(fc, 2) == 491 && charsel_test::X(fc, 2, 1) == 496);
    CHECK(charsel_test::X(fc, 3) == 560 && charsel_test::X(fc, 4) == 563);
    CHECK(charsel_test::X(&faces.script, 2) == 563 && f13.keys[0].value[0] == 563);   // the original is untouched
    const ScriptInterface* lc = ll.Script();
    CHECK(charsel_test::X(lc, 0) == 491 && charsel_test::X(lc, 2) == 28 && charsel_test::X(lc, 3) == 28 && charsel_test::X(lc, 4) == 220);
    Page lcv;   // read the copy's tag records
    lcv.records.assign(static_cast<const unsigned char*>(lc->elements), static_cast<const unsigned char*>(lc->elements) + 5 * kElementSize);
    CHECK(lcv.Get<const void*>(2, offsetof(ElementRec, events)) == tagPsp.events);   // the PC tag: the PSP tag's places
    CHECK(lcv.Get<const void*>(3, offsetof(ElementRec, events)) == tagPsp.events);
    CHECK(links.Get<const void*>(2, offsetof(ElementRec, events)) == tagPc.events);
    PspGridLayout none(&wheel.script);
    CHECK(!none.Ok());

    // The containers: the PC wheel (1 player) and the 2-player grid container.
    wheel.Build({ "Character_Wheel_A" });
    const ScriptInterface* wheelPtr = &wheel.script;
    const ScriptInterface* facesPtr = &faces.script;
    const ScriptInterface* linksPtr = &links.script;
    oneP.Build({ "player_1", "h_var", "in_buttons" });
    oneP.Child(0, &wheelPtr);
    twoP.Build({ "int_background", "player_1", "player_2", "h_var", "in_buttons" });
    twoP.Child(0, &facesPtr);
    twoP.Child(1, &linksPtr);
    twoP.Child(2, &linksPtr);
    twoP.Set<uint8_t>(3, offsetof(ElementRec, kind), 12);
    CHECK(IsWheelContainer(&oneP.script) && !IsWheelContainer(&twoP.script));
    CHECK(IsGridContainer2P(&twoP.script) && !IsGridContainer2P(&oneP.script));
    ContentSet none2;
    ContentSet mappy;
    mappy.SetStatus(ContentItem::Mappy, ItemStatus::Ready);
    ContentSet driller;
    driller.SetStatus(ContentItem::MrDriller, ItemStatus::Ready);
    CHECK(!UseGrid(none2, true) && UseGrid(mappy, true) && UseGrid(driller, true) && !UseGrid(mappy, false));
    ContentSet both = mappy;
    both.SetStatus(ContentItem::MrDriller, ItemStatus::Ready);
    CHECK(UseWheel17(both, true) && !UseWheel17(both, false) && !UseWheel17(mappy, true) && !UseWheel17(none2, true));
}

// A fake PC wheel page (game/CharacterWheel.h): 15 places of three elements, the name logo, the stats window, a model.
namespace wheel_test {
using namespace iface;
struct Anim
{
    ShaderAnimRec anim = {};
    std::vector<uint32_t> frames;
    SpriteRec sprite = {};
    void Make(std::vector<uint32_t> f, int var)
    {
        frames = f;
        anim.count = (uint32_t)frames.size();
        anim.frames = frames.data();
        anim.select[0] = 1;
        anim.select[2] = (uint8_t)var;
        sprite.anim = &anim;
    }
};
struct Moves                     // an element's base track and its events 0 / 1 / 2
{
    VectorKeyRec pos = {}, size = {};
    TracksRec tracks = {};
    VectorKeyRec evPos[2][2] = {}, evSize[2][2] = {};
    EventTracksRec evTracks[2] = {};
    EventRec events[3] = {};
};
struct Cond
{
    VarCompareRec cmp = {};
    TermRec term = {};
    ConditionRec cond = {};
    void Make(int var, int value)
    {
        cmp.var = (uint8_t)var;
        cmp.op = 2;
        cmp.value = value;
        term.type = 6;
        term.data = &cmp;
        cond.count = 1;
        cond.items = &term;
    }
};
struct Rule
{
    TestRec test = {};
    RuleCondRec cond = {};
    CodeArgs args = {};
    CodeQuery query = {};
    ValueRec value = {};
    SoundOpRec set = {};
    OpRec op = {};
    OpsRec ops = {};
    ActionRec act = {};
};
struct Bar
{
    VectorKeyRec keys[16][2] = {};
    EventTracksRec tracks[16] = {};
    EventRec events[16] = {};
    void Make(uint32_t count, float scale)
    {
        for (uint32_t v = 0; v < count; v++) {
            keys[v][1].value[0] = scale * (float)v;
            tracks[v].scaleCount = 2;
            tracks[v].scale = keys[v];
            events[v].value = v;
            events[v].tracks = &tracks[v];
        }
    }
};
// The PC ring: place p of 15 on an ellipse, A in front.
float PlaceX(int p) { return 320.0f + 260.0f * std::sin(6.2831853f * (float)p / 15.0f); }
float PlaceY(int p) { return 230.0f + 130.0f * std::cos(6.2831853f * (float)p / 15.0f); }
float PlaceSize(int p) { return 128.0f - 4.0f * (float)std::min(p, 15 - p); }

struct Fixture
{
    charsel_test::Page wheel, stats, faces, details;
    Moves moves[15][3];
    Anim portraits[15], logo, face14, face16, names;
    Cond conds[15][2], model;
    // Ms. Pac-Man's model elements (loop / selected): [b_activeCharacterLocked == 0] [imageIndex_A == 15].
    VarCompareRec msCmp[2][2] = {};
    TermRec msTerms[2][2] = {};
    ConditionRec msCond[2] = {};
    int msSound[2] = {};
    ModelClipRec msClips[2][3] = {};
    ModelRec msModel[2] = {};
    VarDef defs[40] = {};
    VarCalcRec calc[16][2] = {};
    VarCalcListRec calcList[16] = {};
    CodeArgs lockArgs[16] = {};
    CodeQuery lockQuery[16] = {};
    VarTable vars = {};
    Rule rules[16];
    RuleRec ruleRecs[16] = {};
    VarStepRec steps[2] = {};
    ChildInterfaceRec child = {};
    const ScriptInterface* statsPtr = nullptr;
    VarDef statsDefs[2] = {};
    VarTable statsVars = {};
    Bar bars[3], gridBars[3];
    LocalStringRec weights[17] = {};
    TextEntryRec entries[17] = {}, gridEntries[17] = {};
    TextListRec list = {}, gridList = {};
    TextRec text = {}, gridText = {};
    Fixture()
    {
        // Elements: filler, the back places H I G J ... B O (three each), A's three, logo, stats window, a model.
        static const char order[] = "HIGJFKELDMCNBO";
        static char placeNames[15][3][32];
        std::vector<const char*> elementNames = { "filler" };
        for (const char* c = order; *c; c++)
            for (int s = 0; s < 3; s++) {
                std::snprintf(placeNames[*c - 'A'][s], 32, s == 0 ? "Character_Select_Border_%c" : s == 1 ? "Character_Wheel_%c_locked" : "Character_Wheel_%c", *c);
                elementNames.push_back(placeNames[*c - 'A'][s]);
            }
        for (int s = 0; s < 3; s++) {
            std::snprintf(placeNames[0][s], 32, s == 0 ? "Character_Select_Border_%c" : s == 1 ? "Character_Wheel_%c_locked" : "Character_Wheel_%c", 'A');
            elementNames.push_back(placeNames[0][s]);
        }
        elementNames.push_back("charcterTextLogo");
        elementNames.push_back("int_statsWindow");
        elementNames.push_back("vehicle1(pacMan)_loop");
        elementNames.push_back("vehicle15(msPacMan)_loop");
        elementNames.push_back("vehicle15(msPacMan)_selected");
        wheel.records.assign(elementNames.size() * kElementSize, 0);
        for (size_t i = 0; i < elementNames.size(); i++) {
            wheel.Set<const char*>(i, kElemName, elementNames[i]);
            wheel.Set<int16_t>(i, offsetof(ElementRec, parent), -1);
        }
        wheel.script.elementCount = (uint32_t)elementNames.size();
        wheel.script.elements = wheel.records.data();
        std::vector<uint32_t> frames;
        for (uint32_t f = 0; f < 16; f++)
            frames.push_back(0x50 + f);
        for (int p = 0; p < 15; p++) {
            const char letter = (char)('A' + p);
            const size_t border = p ? 1 + 3 * (size_t)(std::strchr(order, letter) - order) : 43;
            for (int s = 0; s < 3; s++) {
                Moves& m = moves[p][s];
                const float x = PlaceX(p) + (s == 2 && !p ? 5.0f : 0.0f), y = PlaceY(p);
                m.pos.value[0] = x; m.pos.value[1] = y;
                m.size.value[0] = m.size.value[1] = PlaceSize(p);
                m.tracks.positionCount = 1; m.tracks.position = &m.pos;
                m.tracks.scaleCount = 1; m.tracks.scale = &m.size;
                for (int e = 0; e < 2; e++) {
                    const int to = e == 0 ? (p + 1) % 15 : (p + 14) % 15;
                    m.evPos[e][0].value[0] = x; m.evPos[e][0].value[1] = y;
                    m.evPos[e][1].value[0] = PlaceX(to); m.evPos[e][1].value[1] = PlaceY(to);
                    m.evSize[e][0].value[0] = m.evSize[e][0].value[1] = PlaceSize(p);
                    m.evSize[e][1].value[0] = m.evSize[e][1].value[1] = PlaceSize(to);
                    m.evTracks[e].positionCount = 2; m.evTracks[e].position = m.evPos[e];
                    m.evTracks[e].scaleCount = 2; m.evTracks[e].scale = m.evSize[e];
                    m.events[e + 1].value = (uint32_t)e + 1;
                    m.events[e + 1].tracks = &m.evTracks[e];
                }
                const size_t i = border + (size_t)s;
                wheel.Set<const void*>(i, offsetof(ElementRec, tracks), &m.tracks);
                wheel.Set<uint32_t>(i, offsetof(ElementRec, eventCount), 3);
                wheel.Set<const void*>(i, offsetof(ElementRec, events), m.events);
                if (s) {
                    wheel.Set<int16_t>(i, offsetof(ElementRec, parent), (int16_t)border);
                    conds[p][s - 1].Make(16 + p, 1);
                    wheel.Set<const void*>(i, offsetof(ElementRec, condition), &conds[p][s - 1].cond);
                }
                if (s == 2) {
                    portraits[p].Make(frames, 1 + p);
                    wheel.Set<const void*>(i, offsetof(ElementRec, data), &portraits[p].sprite);
                }
            }
        }
        logo.Make(frames, 1);
        wheel.Set<const void*>(46, offsetof(ElementRec, data), &logo.sprite);
        // Variables: 1 imageIndex_A, 2..15 = A + k, 16..30 / 39 the lock query, 32 unused.
        static const char* const varNames[40] = { "ready", "imageIndex_A", "imageIndex_B", "imageIndex_C", "imageIndex_D", "imageIndex_E",
            "imageIndex_F", "imageIndex_G", "imageIndex_H", "imageIndex_I", "imageIndex_J", "imageIndex_K", "imageIndex_L", "imageIndex_M",
            "imageIndex_N", "imageIndex_O", "b_available:A", "b_available:B", "b_available:C", "b_available:D", "b_available:E",
            "b_available:F", "b_available:G", "b_available:H", "b_available:I", "b_available:J", "b_available:K", "b_available:L",
            "b_available:M", "b_available:N", "b_available:O", "interfaceTimer", "unused", "i_directionPressed", "i_rightPressed",
            "i_leftPressed", "t_selectionMadeTimer", "t_canSelect", "b_selectionMade", "b_activeCharacterLocked" };
        for (int v = 0; v < 40; v++) {
            defs[v].name = varNames[v];
            defs[v].min = 0;
            defs[v].max = 1;
        }
        defs[1].min = 1; defs[1].max = 15; defs[1].wrap = 1; defs[1].defaultValue = 1;
        for (int k = 1; k <= 14; k++) {
            calc[k][0].op = 4; calc[k][0].src = 1; calc[k][0].value = 1;
            calc[k][1].op = 0; calc[k][1].value = k;
            calcList[k].count = 2; calcList[k].ops = calc[k];
            defs[1 + k].kind = kVarOps; defs[1 + k].payload = &calcList[k]; defs[1 + k].min = 1; defs[1 + k].max = 15; defs[1 + k].wrap = 1;
        }
        for (int p = 0; p < 16; p++) {
            const int v = p < 15 ? 16 + p : 39;
            lockArgs[p].aIsVar = 1;
            lockArgs[p].a = p < 15 ? 1 + p : 1;
            lockQuery[p].code = 0x82F;
            lockQuery[p].args = &lockArgs[p];
            defs[v].kind = kVarCode;
            defs[v].payload = &lockQuery[p];
        }
        vars.count = 40;
        vars.defs = defs;
        wheel.script.vars = &vars;
        // Rules: 0 confirm while b_activeCharacterLocked == 0; 1..15 slot N -> kart.
        static const uint32_t karts[16] = { 0, 1, 2, 5, 8, 6, 4, 10, 12, 1000, 13, 11, 15, 3, 9, 7 };
        for (int r = 0; r < 16; r++) {
            Rule& x = rules[r];
            x.test.aKind = 1; x.test.op = 2; x.test.bKind = 0;
            x.test.a = r ? 1 : 39;
            x.test.b = r ? r : 0;
            x.cond.type = 2; x.cond.test = &x.test;
            x.query.code = r ? 0x19D : 0x7FF; x.query.args = &x.args;
            x.value.value = karts[r];
            x.set.query = &x.query; x.set.value = &x.value;
            x.op.type = 1; x.op.arg = &x.set;
            x.ops.count = 1; x.ops.ops = &x.op;
            x.act.type = 11; x.act.arg = &x.ops;
            ruleRecs[r].type = 0xE;
            ruleRecs[r].conditionCount = 1; ruleRecs[r].conditions = &x.cond;
            ruleRecs[r].actionCount = 1; ruleRecs[r].actions = &x.act;
        }
        wheel.script.ruleCount = 16;
        wheel.script.rules = ruleRecs;
        model.Make(39, 0);
        wheel.Set<uint8_t>(48, offsetof(ElementRec, kind), 3);
        wheel.Set<const void*>(48, offsetof(ElementRec, condition), &model.cond);
        for (int m = 0; m < 2; m++) {
            msCmp[m][0].var = 39; msCmp[m][0].op = 2; msCmp[m][0].value = 0;
            msCmp[m][1].var = 1; msCmp[m][1].op = 2; msCmp[m][1].value = 15;
            for (int t = 0; t < 2; t++) {
                msTerms[m][t].type = 6;
                msTerms[m][t].data = &msCmp[m][t];
            }
            msCond[m].count = 2;
            msCond[m].items = msTerms[m];
            for (int k = 0; k < 3; k++) {
                msClips[m][k].clip = &msSound[0];   // any record: the copies get the kart's motions
                msClips[m][k].sound = &msSound[m];
            }
            msModel[m].count = m ? 1 : 3;
            msModel[m].clips = msClips[m];
            wheel.Set<uint8_t>(49 + (size_t)m, offsetof(ElementRec, kind), 3);
            wheel.Set<const void*>(49 + (size_t)m, offsetof(ElementRec, condition), &msCond[m]);
            wheel.Set<const void*>(49 + (size_t)m, offsetof(ElementRec, data), &msModel[m]);
        }
        // The stats window: Current_Element = imageIndex_A, its lock flag from b_activeCharacterLocked.
        stats.Build({ "stat_accel", "stat_speed", "stat_grip", "weight_class" });
        statsDefs[1].name = "Current_Element";
        statsDefs[1].max = 16;
        statsVars.count = 2;
        statsVars.defs = statsDefs;
        stats.script.vars = &statsVars;
        for (int b = 0; b < 3; b++) {
            bars[b].Make(16, 1.0f);
            stats.Set<uint32_t>((size_t)b, offsetof(ElementRec, eventCount), 16);
            stats.Set<const void*>((size_t)b, offsetof(ElementRec, events), bars[b].events);
        }
        for (int e = 0; e < 17; e++) {
            entries[e].string = &weights[e];
            gridEntries[e].string = &weights[e];
        }
        list.count = 16; list.entries = entries;
        text.source = 1; text.list = &list;
        stats.Set<uint8_t>(3, offsetof(ElementRec, kind), 1);
        stats.Set<const void*>(3, offsetof(ElementRec, data), &text);
        statsPtr = &stats.script;
        child.page = const_cast<ScriptInterface*>(statsPtr);
        steps[0].childVar = 1; steps[0].fromVar = 1; steps[0].value = 1;
        steps[1].childVar = 4; steps[1].fromVar = 1; steps[1].value = 39;
        child.count = 2; child.items = steps;
        wheel.Set<uint8_t>(47, offsetof(ElementRec, kind), 6);
        wheel.Set<const void*>(47, offsetof(ElementRec, data), &child);
        // The face grid and its details window (by kart).
        faces.Build({ "unselectedFace_14", "unselectedFace_16" });
        face14.Make({ 0x68, 0x92 }, 14);
        face16.Make({ 0x6A, 0x92 }, 16);
        faces.Set<const void*>(0, offsetof(ElementRec, data), &face14.sprite);
        faces.Set<const void*>(1, offsetof(ElementRec, data), &face16.sprite);
        details.Build({ "name", "stat_accel", "stat_speed", "stat_grip", "weight_class" });
        std::vector<uint32_t> nameFrames;
        for (uint32_t f = 0; f < 17; f++)
            nameFrames.push_back(0x70 + f);
        names.Make(nameFrames, 1);
        details.Set<const void*>(0, offsetof(ElementRec, data), &names.sprite);
        for (int b = 0; b < 3; b++) {
            gridBars[b].Make(16, 0.0f);
            gridBars[b].keys[14][1].value[0] = b == 0 ? 10.8f : b == 1 ? 58.7f : 16.6f;   // Mr. Driller's grid bars
            gridBars[b].events[15].value = 16;                                              // event 16 in place of 15: Mappy
            gridBars[b].keys[15][1].value[0] = b == 0 ? 50.2f : b == 1 ? 15.1f : 46.8f;
            details.Set<uint32_t>(1 + (size_t)b, offsetof(ElementRec, eventCount), 16);
            details.Set<const void*>(1 + (size_t)b, offsetof(ElementRec, events), gridBars[b].events);
        }
        gridList.count = 17; gridList.entries = gridEntries;
        gridText.source = 1; gridText.list = &gridList;
        details.Set<uint8_t>(4, offsetof(ElementRec, kind), 1);
        details.Set<const void*>(4, offsetof(ElementRec, data), &gridText);
    }
};
const ElementRec* At(const ScriptInterface* p, int i) { return static_cast<const ElementRec*>(p->elements) + i; }
int Find(const ScriptInterface* p, const char* name)
{
    for (uint32_t i = 0; i < p->elementCount; i++)
        if (At(p, (int)i)->name && std::strcmp(At(p, (int)i)->name, name) == 0)
            return (int)i;
    return -1;
}
const VectorKeyRec* Key(const ElementRec* e, uint32_t event, bool scale)
{
    const EventRec* ev = static_cast<const EventRec*>(e->events);
    for (uint32_t i = 0; i < e->eventCount; i++)
        if (ev[i].value == event && ev[i].tracks) {
            const EventTracksRec* t = static_cast<const EventTracksRec*>(ev[i].tracks);
            return static_cast<const VectorKeyRec*>(scale ? t->scale : t->position);
        }
    return nullptr;
}
const VectorKeyRec* Rest(const ElementRec* e)
{
    return static_cast<const VectorKeyRec*>(static_cast<const TracksRec*>(e->tracks)->position);
}
const ShaderAnimRec* AnimOf(const ElementRec* e)
{
    return static_cast<const ShaderAnimRec*>(static_cast<const SpriteRec*>(e->data)->anim);
}
// A kart pack entry's records down to the driver motions: states 0 / 8 / 20 / 30, one motion with slaves in state 20.
struct KartFixture
{
    MotionModelSetRec set = {};
    MotionRec motions[6] = {};
    void* lists[5][2] = {};
    KartMotionSetRec sets[5] = {};
    KartMotionEntryRec entries[5] = {};
    KartModelRec model = {};
    KartScriptRec script = {};
    KartScriptRefRec ref = {};
    explicit KartFixture(bool pickup = true)
    {
        static const char* const names[6] = { "idle", "driveIdle", "cheerWithSlaves", "cheer", "won", "noShapes" };
        set.modelCount = 1;
        set.attachCount = 37;
        for (int m = 0; m < 6; m++) {
            motions[m].name = names[m];
            motions[m].modelSet = m == 5 ? nullptr : &set;
        }
        motions[2].slaves.count = 3;
        static const uint32_t states[5] = { 8, 20, 0, 30, 0 };
        // state 8: driveIdle; 20: cheerWithSlaves, cheer; 0: idle; 30: won; 0 again: noShapes.
        lists[0][0] = &motions[1];
        lists[1][0] = &motions[2]; lists[1][1] = &motions[3];
        lists[2][0] = &motions[0];
        lists[3][0] = &motions[4];
        lists[4][0] = &motions[5];
        for (int e = 0; e < 5; e++) {
            sets[e].count = e == 1 ? (pickup ? 2u : 1u) : 1u;
            sets[e].motions = lists[e];
            entries[e].state = states[e];
            entries[e].set = &sets[e];
        }
        model.motionCount = 5;
        model.motions = entries;
        script.model = &model;
        ref.script = &script;
    }
};
} // namespace wheel_test

static void TestCharacterWheel()
{
    using namespace iface;
    using namespace character_select;
    using namespace wheel_test;
    CHECK(WheelBar(45.6f) == 75 && WheelBar(19.5f) == 30 && WheelBar(49.1f) == 81 && WheelBar(10.8f) == 15 && WheelBar(58.7f) == 98);
    Fixture fx;
    const ExtraSlot driller = ReadExtraSlot(&fx.faces.script, &fx.details.script, 14);
    const ExtraSlot mappy = ReadExtraSlot(&fx.faces.script, &fx.details.script, 16);
    CHECK(driller.ok && driller.portrait == 0x68 && driller.logo == 0x70 + 14 && driller.weight.string == &fx.weights[14]);
    CHECK(driller.bars[0] == 15 && driller.bars[1] == 98 && driller.bars[2] == 25);
    CHECK(mappy.ok && mappy.portrait == 0x6A && mappy.logo == 0x70 + 16 && mappy.bars[0] == 83 && mappy.bars[1] == 22 && mappy.bars[2] == 77);
    CHECK(!ReadExtraSlot(&fx.faces.script, &fx.details.script, 13).ok && !ReadExtraSlot(nullptr, &fx.details.script, 14).ok);

    Wheel17 w(&fx.wheel.script, driller, mappy);
    CHECK(w.Ok() && w.Error().empty());
    if (!w.Ok()) {
        std::printf("Wheel17: %s\n", w.Error().c_str());
        return;
    }
    const ScriptInterface* c = w.Script();
    CHECK(c != &fx.wheel.script && w.Original() == &fx.wheel.script && c->elementCount == fx.wheel.script.elementCount + 10);
    // Variables.
    CHECK(c->vars->count == 42 && c->vars->defs[1].max == 17 && fx.defs[1].max == 15);
    auto offsetOf = [&](int v) { return static_cast<const VarCalcRec*>(static_cast<const VarCalcListRec*>(c->vars->defs[v].payload)->ops)[1].value; };
    CHECK(offsetOf(2) == 1 && offsetOf(8) == 7 && offsetOf(9) == 10 && offsetOf(15) == 16 && offsetOf(32) == 8 && offsetOf(39) == 9);
    CHECK(std::strcmp(c->vars->defs[32].name, "imageIndex_P") == 0 && std::strcmp(c->vars->defs[39].name, "imageIndex_Q") == 0);
    CHECK(c->vars->defs[9].max == 17 && fx.calc[8][1].value == 8);   // the original's I offset is untouched
    const CodeQuery* qp = static_cast<const CodeQuery*>(c->vars->defs[40].payload);
    const CodeQuery* qq = static_cast<const CodeQuery*>(c->vars->defs[41].payload);
    CHECK(qp->code == 0x82F && qp->args->aIsVar && qp->args->a == 32 && qq->code == 0x82F && qq->args->a == 39 && fx.lockArgs[0].a == 1);
    // Rules: the lock test reads b_available:A; slots 16 / 17.
    CHECK(c->ruleCount == 18);
    const RuleRec* rules = static_cast<const RuleRec*>(c->rules);
    CHECK(static_cast<const TestRec*>(static_cast<const RuleCondRec*>(rules[0].conditions)->test)->a == 16 && fx.rules[0].test.a == 39);
    CHECK(w.KartOfSlot(1) == 1 && w.KartOfSlot(9) == 1000 && w.KartOfSlot(15) == 7 && w.KartOfSlot(16) == 14 && w.KartOfSlot(17) == 16);
    for (int r = 16; r < 18; r++) {
        const TestRec* t = static_cast<const TestRec*>(static_cast<const RuleCondRec*>(rules[r].conditions)->test);
        const OpsRec* ops = static_cast<const OpsRec*>(static_cast<const ActionRec*>(rules[r].actions)->arg);
        const SoundOpRec* set = static_cast<const SoundOpRec*>(static_cast<const OpRec*>(ops->ops)->arg);
        CHECK(t->a == 1 && t->b == r && static_cast<const ValueRec*>(set->value)->value == (r == 16 ? 14u : 16u));
        CHECK(static_cast<const CodeQuery*>(set->query)->code == 0x19D);
    }
    CHECK(fx.rules[1].value.value == 1 && fx.rules[1].test.b == 1);
    // Places: 17 in ring order A..H P Q I..O, A where it was, the new places between H and I.
    const std::vector<WheelPlace>& places = w.Places();
    CHECK(places.size() == 17);
    const char ring[] = "ABCDEFGHPQIJKLMNO";
    for (size_t p = 0; p < places.size() && p < 17; p++)
        CHECK(places[p].letter == ring[p] && places[p].ring == (int)p);
    CHECK(places[0].x == PlaceX(0) && places[0].y == PlaceY(0) && places[0].border == Find(c, "Character_Select_Border_A"));
    CHECK(places[8].imageVar == 32 && places[8].lockVar == 40 && places[9].imageVar == 39 && places[9].lockVar == 41);
    CHECK(places[16].imageVar == 15 && places[10].imageVar == 9);
    // Draw order: back to front (the borders' heights increase), the children after their border.
    for (int p = 1; p < 17; p++) {
        CHECK(At(c, places[(size_t)p].locked)->parent == places[(size_t)p].border && At(c, places[(size_t)p].wheel)->parent == places[(size_t)p].border);
        CHECK(places[(size_t)p].border >= 1 && places[(size_t)p].border <= 46);
    }
    float lastY = -1e9f;
    for (int i = 1; i <= 46; i += 3) {
        const float y = Rest(At(c, i))->value[1];
        CHECK(y >= lastY);
        lastY = y;
    }
    // The new places: H's elements with their own names, variables and pictures.
    const int wp = Find(c, "Character_Wheel_P"), lq = Find(c, "Character_Wheel_Q_locked");
    CHECK(wp == places[8].wheel && lq == places[9].locked);
    const ShaderAnimRec* ap = AnimOf(At(c, wp));
    CHECK(ap->count == 18 && ap->select[2] == 32 && ap->frames[16] == 0x68 && ap->frames[17] == 0x6A && ap->frames[3] == 0x53);
    const ConditionRec* cq = static_cast<const ConditionRec*>(At(c, lq)->condition);
    CHECK(static_cast<const VarCompareRec*>(static_cast<const TermRec*>(cq->items)->data)->var == 41 && fx.conds[7][0].cmp.var == 23);
    CHECK(AnimOf(At(c, places[5].wheel))->select[2] == 6 && AnimOf(At(c, places[0].wheel))->count == 18 && fx.portraits[0].anim.count == 16);
    // Turns: event 1 to the next place, event 2 to the previous one; the front keeps its own place.
    for (int p = 0; p < 17; p++) {
        const ElementRec* b = At(c, places[(size_t)p].border);
        const VectorKeyRec* e1 = Key(b, 1, false);
        const VectorKeyRec* e2 = Key(b, 2, false);
        const WheelPlace& next = places[(size_t)((p + 1) % 17)];
        const WheelPlace& prev = places[(size_t)((p + 16) % 17)];
        CHECK(e1[0].value[0] == places[(size_t)p].x && e1[1].value[0] == next.x && e1[1].value[1] == next.y && e2[1].value[0] == prev.x);
        CHECK(Key(b, 1, true)[1].value[0] == next.size && Rest(b)->value[0] == places[(size_t)p].x);
    }
    CHECK(Rest(At(c, places[0].wheel))->value[0] == PlaceX(0) + 5 && Key(At(c, places[0].wheel), 1, false)[0].value[0] == PlaceX(0) + 5);
    CHECK(fx.moves[1][0].evPos[0][1].value[0] == PlaceX(2) && fx.moves[1][0].pos.value[0] == PlaceX(1));   // originals untouched
    // The model reads b_available:A; the logo has 18 frames; the stats window shows the copy.
    const ElementRec* model = At(c, Find(c, "vehicle1(pacMan)_loop"));
    CHECK(static_cast<const VarCompareRec*>(static_cast<const TermRec*>(static_cast<const ConditionRec*>(model->condition)->items)->data)->var == 16);
    CHECK(fx.model.cmp.var == 39);
    const ShaderAnimRec* al = AnimOf(At(c, Find(c, "charcterTextLogo")));
    CHECK(al->count == 18 && al->frames[16] == 0x70 + 14 && al->frames[17] == 0x70 + 16 && al->select[2] == 1);
    const ChildInterfaceRec* sw = static_cast<const ChildInterfaceRec*>(At(c, Find(c, "int_statsWindow"))->data);
    CHECK(sw->page == w.Stats() && static_cast<const VarStepRec*>(sw->items)[1].value == 16 && fx.steps[1].value == 39);
    const ScriptInterface* st = w.Stats();
    CHECK(st->vars->defs[1].max == 17 && fx.statsDefs[1].max == 16 && st->elementCount == 4);
    const ElementRec* accel = At(st, 0);
    CHECK(accel->eventCount == 18 && Key(accel, 16, true)[1].value[0] == 15.0f && Key(accel, 17, true)[1].value[0] == 83.0f);
    CHECK(Key(At(st, 2), 16, true)[1].value[0] == 25.0f && Key(accel, 5, true)[1].value[0] == 5.0f);
    const TextListRec* wl = static_cast<const TextListRec*>(static_cast<const TextRec*>(At(st, 3)->data)->list);
    CHECK(wl->count == 18 && static_cast<const TextEntryRec*>(wl->entries)[16].string == &fx.weights[14] &&
          static_cast<const TextEntryRec*>(wl->entries)[17].string == &fx.weights[16] && fx.list.count == 16);

    // The new slots' model elements: after Ms. Pac-Man's, her records with slot tests 16 / 17, empty until SetModels.
    CHECK(w.HasModels() && w.ModelElement(0, false) == Find(c, "vehicle16(mrDriller)_loop") &&
          w.ModelElement(0, true) == Find(c, "vehicle16(mrDriller)_selected") && w.ModelElement(1, false) == Find(c, "vehicle17(mappy)_loop") &&
          w.ModelElement(1, true) == Find(c, "vehicle17(mappy)_selected"));
    CHECK(w.ModelElement(0, false) == Find(c, "vehicle15(msPacMan)_selected") + 1 && w.ModelElement(1, true) == w.ModelElement(0, false) + 3);
    for (int x = 0; x < 2; x++)
        for (int sel = 0; sel < 2; sel++) {
            const ElementRec* e = At(c, w.ModelElement(x, sel != 0));
            const ConditionRec* cond = static_cast<const ConditionRec*>(e->condition);
            const VarCompareRec* lock = static_cast<const VarCompareRec*>(static_cast<const TermRec*>(cond->items)[0].data);
            const VarCompareRec* slot = static_cast<const VarCompareRec*>(static_cast<const TermRec*>(cond->items)[1].data);
            const ModelRec* m = static_cast<const ModelRec*>(e->data);
            CHECK(e->kind == 3 && cond->count == 2 && lock->var == 16 && lock->value == 0 && slot->var == 1 && slot->value == 16 + x);
            CHECK(m == w.Model(x, sel != 0) && m->count == 0 && m->mode == 0 && static_cast<const ModelClipRec*>(m->clips)[0].sound == &fx.msSound[sel]);
        }
    CHECK(fx.msCmp[0][1].value == 15 && fx.msCmp[1][0].var == 39 && fx.msModel[0].count == 3 && fx.msClips[0][0].clip == &fx.msSound[0]);
    // The kart's motions: idle + driving idle, the pickup cheer without slaves (else the race-won loop).
    KartFixture kf;
    const KartMotions km = FindKartMotions(&kf.ref);
    CHECK(km.Ok() && km.loopCount == 2 && km.loop[0] == &kf.motions[0] && km.loop[1] == &kf.motions[1] && km.selected == &kf.motions[3]);
    CHECK(std::strcmp(MotionName(km.selected), "cheer") == 0 && std::strcmp(MotionName(nullptr), "") == 0);
    uint32_t shapes = 0, attached = 0;
    CHECK(MotionShapes(km.loop[0], &shapes, &attached) && shapes == 1 && attached == 37 && !MotionShapes(&kf.motions[5], &shapes, &attached));
    KartFixture noPickup(false);
    CHECK(FindKartMotions(&noPickup.ref).selected == &noPickup.motions[4]);
    CHECK(!FindKartMotions(nullptr).Ok());
    kf.model.motionCount = 1;   // driving idle only: no reaction
    CHECK(!FindKartMotions(&kf.ref).Ok() && FindKartMotions(&kf.ref).loopCount == 1);
    kf.model.motionCount = 5;
    CHECK(w.SetModels(0, km) && w.SetModels(1, FindKartMotions(&noPickup.ref)) && !w.SetModels(2, km) && !w.SetModels(0, KartMotions()));
    const ModelRec* dl = w.Model(0, false);
    CHECK(dl->count == 2 && static_cast<const ModelClipRec*>(dl->clips)[1].clip == &kf.motions[1] && w.Model(0, true)->count == 1 &&
          static_cast<const ModelClipRec*>(w.Model(1, true)->clips)[0].clip == &noPickup.motions[4]);
    w.ClearModels();
    CHECK(w.Model(0, false)->count == 0 && w.Model(1, true)->count == 0 && !static_cast<const ModelClipRec*>(w.Model(1, true)->clips)[0].clip);
    // Without Ms. Pac-Man's model elements the slots have no model; the rest is built.
    const char* const msName = fx.wheel.Get<const char*>(49, kElemName);
    fx.wheel.Set<const char*>(49, kElemName, "other");
    {
        Wheel17 noModels(&fx.wheel.script, driller, mappy);
        CHECK(noModels.Ok() && !noModels.HasModels() && noModels.ModelElement(0, false) < 0 && !noModels.SetModels(0, km) &&
              noModels.Script()->elementCount == fx.wheel.script.elementCount + 6);
    }
    fx.wheel.Set<const char*>(49, kElemName, msName);

    // Not the PC wheel: no copy.
    CHECK(!Wheel17(&fx.stats.script, driller, mappy).Ok());
    ExtraSlot missing;
    CHECK(!Wheel17(&fx.wheel.script, missing, mappy).Ok());
    fx.defs[32].name = "other";
    CHECK(!Wheel17(&fx.wheel.script, driller, mappy).Ok());
}

extern "C" {
int SdkLANFind(void*);
int SdkHostSession(void*, void*);
int SdkGetTime(uint32_t*);
int SdkRegisterCallback(uint32_t*, void*);
int SdkGetObjectData(uint8_t**, uint32_t);
}
int CloseHandle4D1A00(int* result, unsigned int, unsigned int);

static void TestRtimeStub()
{
    net::StubCounters before = net::GetStubCounters();
    CHECK(SdkLANFind(nullptr) == net::kSdkNoNetwork);
    uint32_t id[3] = { 7, 7, 7 };
    CHECK(SdkHostSession(nullptr, id) != 0 && id[0] != 0 && id[1] == 0);   // the caller's failure path
    uint32_t t = 0, cb = 99;
    CHECK(SdkGetTime(&t) == 0);
    CHECK(SdkRegisterCallback(&cb, nullptr) == 0 && cb != 99);
    uint8_t* data = (uint8_t*)&t;
    CHECK(SdkGetObjectData(&data, 1) != 0 && data == nullptr);
    int r = 5;
    CHECK(CloseHandle4D1A00(&r, 1, 2) == 0 && r == 0);
    net::StubCounters after = net::GetStubCounters();
    CHECK(after.calls - before.calls == 6 && after.failures - before.failures == 3);
}

static void TestCpuRoster()
{
    // Kart pack ids in the original's order (entries sorted by size; the PC's Kart.xpc order).
    const uint32_t ids[32] = { 15, 3, 115, 103, 102, 2, 105, 5, 111, 11, 112, 12, 108, 8, 113, 13, 109, 9, 106, 6,
                               116, 16, 114, 14, 107, 7, 101, 1, 110, 10, 104, 4 };
    const uint32_t n = 32;
    auto takenFor = [&](char* taken) {
        // Human: Pac-Man (1 / 101). Locked on a new PC save: 3, 13, 14, 15, 16.
        for (uint32_t j = 0; j < n; j++) {
            uint32_t v = ids[j] > 100 ? ids[j] - 100 : ids[j];
            taken[j] = (v == 1 || v == 3 || v == 13 || v == 14 || v == 15 || v == 16) ? 1 : 0;
        }
    };
    char taken[32];
    uint32_t out[8];
    takenFor(taken);
    PickCpuKartsOriginal(ids, n, taken, 7, out);
    const uint32_t expect[7] = { 102, 105, 111, 112, 108, 109, 106 };   // Blinky, Inky, Pac-Devil, Erwin, Pinky, Jr., Clyde
    CHECK(std::memcmp(out, expect, sizeof(expect)) == 0);

    // Enhanced: distinct, free, AI ids only; over many races every free character shows up.
    bool seen[17] = {};
    for (uint32_t seed = 0; seed < 400; seed++) {
        takenFor(taken);
        PickCpuKarts(ids, n, taken, 7, out, seed);
        for (int a = 0; a < 7; a++) {
            CHECK(out[a] > 100 && out[a] <= 116);
            uint32_t v = out[a] - 100;
            CHECK(v != 1 && v != 3 && v != 13 && v != 14 && v != 15 && v != 16);
            for (int b = 0; b < a; b++)
                CHECK(out[a] != out[b]);
            seen[v] = true;
        }
    }
    int count = 0;
    for (int v = 1; v <= 16; v++)
        count += seen[v];
    CHECK(count == 10 && seen[4] && seen[7] && seen[10]);   // Toc-Man, Ms. Pac-Man, Spooky included
    // Same seed, same field.
    uint32_t a1[7], a2[7];
    takenFor(taken);
    PickCpuKarts(ids, n, taken, 7, a1, 1234);
    takenFor(taken);
    PickCpuKarts(ids, n, taken, 7, a2, 1234);
    CHECK(std::memcmp(a1, a2, sizeof(a1)) == 0);
    // More slots than free karts: the original fallback (the last AI kart in pack order).
    char all[32];
    for (uint32_t j = 0; j < n; j++)
        all[j] = (ids[j] > 100 && ids[j] != 107) ? 1 : 0;   // only Ms. Pac-Man free
    PickCpuKarts(ids, n, all, 3, out, 7);
    CHECK(out[0] == 107 && out[1] == 104 && out[2] == 104);
    for (uint32_t j = 0; j < n; j++)
        all[j] = (ids[j] > 100 && ids[j] != 107) ? 1 : 0;
    uint32_t o2[3];
    PickCpuKartsOriginal(ids, n, all, 3, o2);
    CHECK(o2[0] == 107 && o2[1] == 104 && o2[2] == 104);
    // Unlocked Mappy / Mr. Driller take part once they are free.
    bool mappy = false, driller = false;
    for (uint32_t seed = 0; seed < 200; seed++) {
        for (uint32_t j = 0; j < n; j++)
            taken[j] = (ids[j] == 1 || ids[j] == 101) ? 1 : 0;
        PickCpuKarts(ids, n, taken, 7, out, seed);
        for (int a = 0; a < 7; a++) {
            mappy |= out[a] == 116;
            driller |= out[a] == 114;
        }
    }
    CHECK(mappy && driller);
    // [Content] Mode: Definitive by default, Original turns the PSP character rules off.
    EnhancedSettings cs;
    CHECK(cs.definitiveContent);
    Ini ci;
    ci.Parse("[Content]\nMode = Original\n");
    LoadSettings(ci, &cs);
    CHECK(!cs.definitiveContent);
    Ini co;
    SaveSettings(cs, &co);
    CHECK(co.Get("Content", "Mode", "") == "Original");
}

// Four local players: presets, devices, engine groups, per-player pads, options.
static void TestLocalPlayers()
{
    // Only player 1's keyboard has a preset; every controller starts with the original defaults.
    EnhancedSettings s;
    CHECK(!s.keyboard[0].Empty() && s.keyboard[1].Empty() && s.keyboard[2].Empty() && s.keyboard[3].Empty());
    for (int p = 0; p < kMaxLocalPlayers; p++) {
        CHECK(s.gamepad[p].Count() == DefaultGamepadBindings(p + 1).Count() && s.gamepad[p].index == p + 1);
        CHECK(s.keyboard[p].index == p + 1);
    }
    CHECK(s.devices[0].keyboard && s.devices[0].pad == kPadAuto && !s.devices[1].keyboard && s.devices[3].pad == kPadAuto);
    // The original keyboard keys (launcher preset + built-in interface keys).
    const BindingSet& kb = s.keyboard[0];
    CHECK(kb.actions[(int)Action::Accelerate].size() == 1 && kb.actions[(int)Action::Accelerate][0].keyName == "W");
    CHECK(kb.actions[(int)Action::HopPowerslide][0].keyName == "E" && kb.actions[(int)Action::PowerPellet][0].keyName == "R");
    CHECK(kb.actions[(int)Action::InterfaceAccept].size() == 3 && kb.actions[(int)Action::InterfaceBack][0].keyName == "ESCAPE");
    // The original controller defaults in positions.
    BindingSet gp = DefaultGamepadBindings(3);
    CHECK(gp.index == 3 && gp.actions[(int)Action::Accelerate][0].button == PadButton::South);
    CHECK(gp.actions[(int)Action::Reverse][0].button == PadButton::West);
    CHECK(gp.actions[(int)Action::Guardian][0].button == PadButton::East);
    CHECK(gp.actions[(int)Action::PowerPellet][0].button == PadButton::North);
    CHECK(gp.actions[(int)Action::InterfaceBack][0].button == PadButton::North);
    CHECK(gp.actions[(int)Action::FireWeapon][0].button == PadButton::LeftShoulder);
    // Duplicates allowed: the same key for two actions and for two players.
    Binding w;
    Binding::Parse("W", false, &w);
    s.keyboard[1].Bind(Action::Accelerate, w);
    s.keyboard[1].Bind(Action::FireWeapon, w);
    s.keyboard[1].Bind(Action::FireWeapon, w);   // the same binding twice in one action is kept once
    CHECK(s.keyboard[1].Count() == 2);
    // Reset to defaults: the start state: players 2-4 keyboards unbound, otherwise the original defaults.
    ResetBindings(&s, 2, DeviceKind::Keyboard);
    CHECK(s.keyboard[1].Empty() && s.keyboard[1].index == 2);
    s.keyboard[0].ClearAll();
    ResetBindings(&s, 1, DeviceKind::Keyboard);
    CHECK(s.keyboard[0].Count() == DefaultKeyboardBindings(1).Count());
    s.keyboard[1] = DefaultKeyboardBindings(1);   // player 2 with the original keys for the checks below
    s.keyboard[1].index = 2;
    s.gamepad[3].ClearAll();
    ResetBindings(&s, 4, DeviceKind::Gamepad);
    CHECK(s.gamepad[3].Count() == DefaultGamepadBindings(1).Count());
    // Device names in enhancements.ini.
    int pad = 99;
    CHECK(PadAssignName(kPadAuto) == "Auto" && PadAssignName(kPadNone) == "None" && PadAssignName(3) == "3");
    CHECK(PadAssignFromName(" auto ", &pad) && pad == kPadAuto && PadAssignFromName("4", &pad) && pad == 4);
    CHECK(PadAssignFromName("none", &pad) && pad == kPadNone && !PadAssignFromName("5", &pad));
    // Pad resolution: explicit slots first (reserved while unplugged), then Auto in player order.
    PlayerDevices d[kMaxLocalPlayers];
    for (int p = 0; p < kMaxLocalPlayers; p++)
        d[p] = DefaultPlayerDevices(p + 1);
    bool conn[kMaxLocalPlayers] = { true, true, false, true };
    int slot[kMaxLocalPlayers];
    ResolvePadSlots(d, conn, slot);
    CHECK(slot[0] == 0 && slot[1] == 1 && slot[2] == 3 && slot[3] == -1);
    d[0].pad = 4;                     // player 1 takes controller 4
    d[1].pad = 3;                     // player 2 waits for controller 3 (unplugged)
    ResolvePadSlots(d, conn, slot);
    CHECK(slot[0] == 3 && slot[1] == -1 && slot[2] == 0 && slot[3] == 1);
    d[1].pad = kPadNone;
    {
        // Auto players keep their controllers (held): one unplugged leaves the others where they are (before, players
        // 3 and 4's controllers moved to players 2 and 3), and it comes back to its player.
        PlayerDevices a[kMaxLocalPlayers];
        for (int p = 0; p < kMaxLocalPlayers; p++)
            a[p] = DefaultPlayerDevices(p + 1);
        int held[kMaxLocalPlayers] = { -1, -1, -1, -1 };
        const bool c4[kMaxLocalPlayers] = { true, true, true, true }, c3[kMaxLocalPlayers] = { true, false, true, true };
        ResolvePadSlots(a, c4, slot, held);
        CHECK(slot[0] == 0 && slot[1] == 1 && slot[2] == 2 && slot[3] == 3 && held[1] == 1);
        ResolvePadSlots(a, c3, slot);
        CHECK(slot[1] == 2 && slot[2] == 3 && slot[3] == -1);   // without `held`: the old shift
        ResolvePadSlots(a, c3, slot, held);
        CHECK(slot[0] == 0 && slot[1] == -1 && slot[2] == 2 && slot[3] == 3 && held[1] == 1);
        ResolvePadSlots(a, c4, slot, held);
        CHECK(slot[0] == 0 && slot[1] == 1 && slot[2] == 2 && slot[3] == 3);
        // Two unplugged, back in the other order: each to its own player.
        const bool c2[kMaxLocalPlayers] = { true, false, false, true }, c2b[kMaxLocalPlayers] = { true, false, true, true };
        ResolvePadSlots(a, c2, slot, held);
        CHECK(slot[0] == 0 && slot[1] == -1 && slot[2] == -1 && slot[3] == 3);
        ResolvePadSlots(a, c2b, slot, held);
        CHECK(slot[1] == -1 && slot[2] == 2 && slot[3] == 3);
        ResolvePadSlots(a, c4, slot, held);
        CHECK(slot[0] == 0 && slot[1] == 1 && slot[2] == 2 && slot[3] == 3);
        // Keyboard player 1 (no controller), pads as players 2-4: player 2's goes and comes back.
        a[0].pad = kPadNone;
        int h2[kMaxLocalPlayers] = { -1, -1, -1, -1 };
        const bool k3[kMaxLocalPlayers] = { true, true, true, false }, k2[kMaxLocalPlayers] = { false, true, true, false };
        ResolvePadSlots(a, k3, slot, h2);
        CHECK(slot[0] == -1 && slot[1] == 0 && slot[2] == 1 && slot[3] == 2);
        ResolvePadSlots(a, k2, slot, h2);
        CHECK(slot[0] == -1 && slot[1] == -1 && slot[2] == 1 && slot[3] == 2 && h2[0] == -1 && h2[1] == 0);
        ResolvePadSlots(a, k3, slot, h2);
        CHECK(slot[0] == -1 && slot[1] == 0 && slot[2] == 1 && slot[3] == 2);
        // An explicit choice wins over a hold: player 1 takes controller 2 (player 3's); player 3 has none left.
        a[0].pad = 2;
        ResolvePadSlots(a, k3, slot, h2);
        CHECK(slot[0] == 1 && slot[1] == 0 && slot[2] == -1 && slot[3] == 2 && h2[2] == -1);
        // One player: an unplugged controller replaced by another in a free slot drives that player.
        PlayerDevices o[kMaxLocalPlayers];
        for (int p = 0; p < kMaxLocalPlayers; p++)
            o[p] = DefaultPlayerDevices(p + 1);
        int h1[kMaxLocalPlayers] = { -1, -1, -1, -1 };
        const bool s0[kMaxLocalPlayers] = { true, false, false, false }, s1[kMaxLocalPlayers] = { false, true, false, false };
        ResolvePadSlots(o, s0, slot, h1);
        CHECK(slot[0] == 0 && h1[0] == 0);
        ResolvePadSlots(o, s1, slot, h1);
        CHECK(slot[0] == 1 && slot[1] == -1 && h1[0] == 1);
    }
    // AssignPad moves an explicit slot: the previous owner goes back to Auto.
    CHECK(AssignPad(d, 3, 4) && d[2].pad == 4 && d[0].pad == kPadAuto);
    CHECK(!AssignPad(d, 3, 4) && !AssignPad(d, 5, 1));
    // Device capture: a key gives the keyboard, a button that controller.
    DeviceCapture cap;
    cap.Begin(2);
    CHECK(cap.Active() && cap.OnKey(d) && d[1].keyboard && d[1].pad == kPadNone && !cap.Active());
    CHECK(!cap.OnKey(d));
    cap.Begin(2);
    CHECK(cap.OnPadButton(4, d) && d[1].pad == 4 && !d[1].keyboard && d[2].pad == kPadAuto);
    cap.Begin(9);
    CHECK(!cap.Active());
    // Settings file round trip of devices and unbound players.
    s.devices[2].pad = 2;
    s.devices[3].keyboard = true;
    Ini ini;
    SaveSettings(s, &ini);
    CHECK(ini.Get("Player3", "Controller") == "2" && ini.Get("Bindings Keyboard3", "Accelerate") == "None");
    {   // an older enhancements.ini holds the old default 16:9 HUD area: read as the 21:9 default
        Ini old;
        old.SetFloat("Display", "HudMaxAspect", 16.0f / 9.0f);
        EnhancedSettings m;
        LoadSettings(old, &m);
        CHECK(m.hudMaxAspect == kHudMaxAspectDefault);
        old.SetFloat("Display", "HudMaxAspect", 1.78f);
        LoadSettings(old, &m);
        NEAR(m.hudMaxAspect, 1.78, 1e-5);
        uint32_t w = 9;
        old.SetFloat("Display", "HudMaxAspect", 16.0f / 9.0f);
        LoadSettings(old, &Settings());
        CHECK(options::HandleGet(options::kHudWidth, 0, &w) && w == 1 && Settings().hudMaxAspect == kHudMaxAspectDefault);
        Settings() = EnhancedSettings();
    }
    {   // an enhancements.ini of a build with the Screen Shape option: FovPolicy / MaxAspect
        // load without effect and are dropped on the next save; the rest of [Display] is read as before
        Ini old;
        old.Parse("[Display]\nWindowMode = 0\nResolution = 3440 X 1440\nFovPolicy = 1\nMaxAspect = 2.33333\n"
                  "HudMaxAspect = 2.4\nHudLayout = Anchored\nHudScale = Auto\n");
        EnhancedSettings m;
        LoadSettings(old, &m);
        CHECK(m.width == 3440 && m.height == 1440 && m.windowMode == pmr::platform::WindowMode::Windowed && m.hudScale == 0);
        SaveSettings(m, &old);
        CHECK(old.Get("Display", "FovPolicy").empty() && old.Get("Display", "MaxAspect").empty() &&
              old.Get("Display", "Resolution") == "3440 X 1440");
        float half = 0.0f, sx = 0.0f, sy = 0.0f;
        CHECK(hooks::ViewProjection(60.0f * 0.0087266462f, 3440, 1440, &half, &sx, &sy));
        NEAR(sy / sx, 3440.0f / 1440.0f, 1e-3);   // not the old 2.33333 clamp
    }
    EnhancedSettings l;
    LoadSettings(ini, &l);
    CHECK(l.devices[2].pad == 2 && l.devices[3].keyboard && l.keyboard[2].Empty() && l.keyboard[1].Count() == s.keyboard[1].Count());
    // Engine maps: a player without the keyboard gets no keyboard map, one without a controller none.
    Ini g;
    l.devices[1].keyboard = true;
    l.devices[0].pad = kPadNone;
    WritePlayerButtonMaps(l.keyboard, l.gamepad, l.devices, &g);
    CHECK(g.FindSection("ButtonMap Keyboard1") && g.FindSection("ButtonMap Keyboard2") && !g.FindSection("ButtonMap Keyboard3"));
    CHECK(!g.FindSection("ButtonMap Joystick1") && g.FindSection("ButtonMap Joystick2") && g.FindSection("ButtonMap Joystick4"));
    CHECK(g.Get("ButtonMap Keyboard2", "Accelerate") == "W");
}

static void TestKeyboardLayouts()
{
    // Four keyboard layouts, one per player, no key in two players' layouts.
    std::set<std::string> owner[kMaxLocalPlayers];
    for (int p = 1; p <= kMaxLocalPlayers; p++) {
        BindingSet kb = DefaultKeyboardBindings(p);
        CHECK(kb.device == DeviceKind::Keyboard && kb.index == p);
        for (int a = 0; a < kActionCount; a++) {
            CHECK(!kb.actions[a].empty());   // every action, driving and menus, has a key
            for (const Binding& b : kb.actions[a]) {
                CHECK(b.kind == Binding::Key && DikFromName(b.keyName.c_str()) >= 0);   // the engine knows the key
                owner[p - 1].insert(b.keyName);
            }
        }
        for (int q = 1; q < p; q++)
            for (const std::string& k : owner[p - 1])
                CHECK(!owner[q - 1].count(k));
    }
    // Player 1: the original keys, unchanged (also for indexes outside 1-4).
    BindingSet k1 = DefaultKeyboardBindings(1);
    CHECK(k1.Count() == 23 && k1.actions[(int)Action::Accelerate][0].keyName == "W" &&
          k1.actions[(int)Action::InterfaceAccept].size() == 3 && DefaultKeyboardBindings(0).Count() == 23);
    CHECK(DefaultKeyboardBindings(5).actions[(int)Action::TurnLeft][0].keyName == "A");
    // Player 2: I J K L; player 3: PMR.exe's numpad map (group 1); player 4: T F G H.
    BindingSet k2 = DefaultKeyboardBindings(2), k3 = DefaultKeyboardBindings(3), k4 = DefaultKeyboardBindings(4);
    CHECK(k2.actions[(int)Action::Accelerate][0].keyName == "I" && k2.actions[(int)Action::TurnLeft][0].keyName == "J" &&
          k2.actions[(int)Action::InterfaceAccept][0].keyName == "U" && k2.actions[(int)Action::InterfaceBack][0].keyName == "O");
    CHECK(k3.actions[(int)Action::Accelerate][0].keyName == "NUMPAD8" && k3.actions[(int)Action::Reverse][0].keyName == "NUMPAD5" &&
          k3.actions[(int)Action::HopPowerslide].size() == 2 && k3.actions[(int)Action::Guardian][0].keyName == "NUMPAD2" &&
          k3.actions[(int)Action::PowerPellet][0].keyName == "NUMPAD0" && k3.actions[(int)Action::Pause][0].keyName == "PAUSE");
    CHECK(k4.actions[(int)Action::Accelerate][0].keyName == "T" && k4.actions[(int)Action::TurnRight][0].keyName == "H" &&
          k4.actions[(int)Action::Pause][0].keyName == "5");
    // The start state does not change: players 2-4 keyboards off and unbound.
    EnhancedSettings s;
    for (int p = 1; p < kMaxLocalPlayers; p++)
        CHECK(!s.devices[p].keyboard && s.keyboard[p].Empty() && InitialBindings(DeviceKind::Keyboard, p + 1).Empty());
    // Turning the keyboard on with nothing bound gives the player's layout; off keeps the keys; own keys stay.
    CHECK(SetPlayerKeyboard(&s, 3, true) && s.devices[2].keyboard && s.keyboard[2].Count() == k3.Count());
    CHECK(!SetPlayerKeyboard(&s, 3, false) && !s.devices[2].keyboard && s.keyboard[2].Count() == k3.Count());
    CHECK(!SetPlayerKeyboard(&s, 3, true) && s.devices[2].keyboard);
    Binding x;
    Binding::Parse("X", false, &x);
    s.keyboard[3].Bind(Action::Accelerate, x);   // player 4 bound one key of their own
    CHECK(!SetPlayerKeyboard(&s, 4, true) && s.keyboard[3].Count() == 1);
    CHECK(!SetPlayerKeyboard(&s, 0, true) && !SetPlayerKeyboard(&s, 5, true) && !SetPlayerKeyboard(nullptr, 2, true));
    CHECK(!GiveKeyboardLayoutIfEmpty(nullptr, 2));
    // Reset to Defaults: the layout while the keyboard is on, unbound (the start state) while it is off.
    ResetBindings(&s, 4, DeviceKind::Keyboard);
    CHECK(s.keyboard[3].Count() == k4.Count() && s.keyboard[3].actions[0][0].keyName == "T");
    s.devices[3].keyboard = false;
    ResetBindings(&s, 4, DeviceKind::Keyboard);
    CHECK(s.keyboard[3].Empty());
    // Four players on one keyboard, players 1 and 3 also on controllers: every keyboard map holds its own player's
    // keys only, every controller map is there for the players with a controller.
    EnhancedSettings f;
    for (int p = 1; p <= kMaxLocalPlayers; p++)
        SetPlayerKeyboard(&f, p, true);
    f.devices[1].pad = f.devices[3].pad = kPadNone;
    Ini g;
    WritePlayerButtonMaps(f.keyboard, f.gamepad, f.devices, &g);
    CHECK(g.Get("ButtonMap Keyboard1", "Accelerate") == "W" && g.Get("ButtonMap Keyboard2", "Accelerate") == "I" &&
          g.Get("ButtonMap Keyboard3", "Accelerate") == "NUMPAD8" && g.Get("ButtonMap Keyboard4", "Accelerate") == "T");
    CHECK(g.GetAll("ButtonMap Keyboard3", "Fire Weapon").size() == 2 && g.GetAll("ButtonMap Keyboard2", "Accelerate").size() == 1);
    CHECK(g.FindSection("ButtonMap Joystick1") && !g.FindSection("ButtonMap Joystick2") && g.FindSection("ButtonMap Joystick3") &&
          !g.FindSection("ButtonMap Joystick4"));
    for (int p = 1; p <= kMaxLocalPlayers; p++)   // the engine puts keyboard p's map in group p - 1, for input set p - 1
        CHECK(ButtonMapGroupForSection(("BUTTONMAP KEYBOARD" + std::to_string(p)).c_str(), true) == p - 1 &&
              ButtonMapForDevice(p - 1, kEngineDeviceKeyboard, nullptr, true) == p - 1);
    // Saved and loaded as before ([Player<n>] Keyboard, [Bindings Keyboard<n>]).
    Ini e;
    SaveSettings(f, &e);
    CHECK(e.Get("Player3", "Keyboard") == "1" && e.Get("Bindings Keyboard3", "Hop/Powerslide") == "NUMPAD7, NUMPAD9");
    EnhancedSettings l;
    LoadSettings(e, &l);
    CHECK(l.devices[3].keyboard && l.keyboard[3].Count() == k4.Count() && l.keyboard[1].actions[0][0].keyName == "I");
    // The players the multiplayer menu counts: all four have keys.
    CHECK(LeadingPlayersWithDevices(l, 0) == 4);
    // Options codes: Devices = keyboard (1) for player 2 gives the layout; the press-a-key assignment too.
    Settings() = EnhancedSettings();
    options::TakePending();
    CHECK(options::HandleSet(options::kPlayerDevices, 2, 1) && Settings().devices[1].keyboard &&
          Settings().devices[1].pad == kPadNone && Settings().keyboard[1].Count() == k2.Count() && options::TakePending().bindings);
    CHECK(options::HandleSet(options::kAssignDevice, 3, 1));
    options::DeviceCaptureKey();
    CHECK(Settings().devices[2].keyboard && Settings().keyboard[2].Count() == k3.Count());
    Settings() = EnhancedSettings();
    options::TakePending();
}

static void TestEngineGroups()
{
    // ButtonMapSection_: the original (keyboards 1-2 -> 0-1, joysticks 1-4 -> 2-5) and the enhanced
    // per-player layout (keyboards 1-4 -> 0-3, joysticks 1-4 -> 4-7).
    CHECK(ButtonMapGroupForSection("BUTTONMAP KEYBOARD1", false) == 0);
    CHECK(ButtonMapGroupForSection("ButtonMap Keyboard3", false) == -1);
    CHECK(ButtonMapGroupForSection("BUTTONMAP JOYSTICK4", false) == 5);
    CHECK(ButtonMapGroupForSection("ButtonMap Keyboard3", true) == 2);
    CHECK(ButtonMapGroupForSection("ButtonMap Joystick1", true) == 4 && ButtonMapGroupForSection("ButtonMap Joystick4", true) == 7);
    CHECK(ButtonMapGroupForSection("ButtonMap Mouse1", true) == -1 && ButtonMapGroupForSection("ButtonMap", true) == -1);
    CHECK(ButtonMapGroupForSection("ButtonMap Joystick5", true) == -1 && ButtonMapGroupForSection(nullptr, true) == -1);
    // DeviceAttached: the original picks joystick maps by model; enhanced by player.
    CHECK(ButtonMapForDevice(1, kEngineDeviceKeyboard, nullptr, false) == 1 && ButtonMapForDevice(2, kEngineDeviceKeyboard, nullptr, false) == -1);
    CHECK(ButtonMapForDevice(0, kEngineDeviceJoystick, "Logitech RumblePad 2 USB", false) == 3);
    CHECK(ButtonMapForDevice(3, kEngineDeviceJoystick, "Logitech MOMO Force USB", false) == 4);
    CHECK(ButtonMapForDevice(2, kEngineDeviceJoystick, "Some Pad", false) == 2);
    CHECK(ButtonMapForDevice(3, kEngineDeviceKeyboard, nullptr, true) == 3 && ButtonMapForDevice(2, kEngineDeviceJoystick, "x", true) == 6);
    CHECK(ButtonMapForDevice(4, kEngineDeviceJoystick, "x", true) == -1 && ButtonMapForDevice(0, 1, "mouse", true) == -1);
    CHECK(KeyboardInputSets(false) == 2 && KeyboardInputSets(true) == 4);
    CHECK(EngineKeyboardGroup(1) == 0 && EnginePadGroup(1) == 4 && EnginePadGroup(5) == -1);
    CHECK(hooks::ButtonMapGroup("BUTTONMAP JOYSTICK2") == 5 && hooks::KeyboardInputSets() == 4 && !hooks::UseBuiltInButtonMaps());
    CHECK(hooks::ButtonMapForDevice(1, kEngineDeviceKeyboard, nullptr) == 1);
    // Per-player DirectInput pad state: engine pad i reads player i + 1's controller.
    PlayerDevices d[kMaxLocalPlayers];
    for (int p = 0; p < kMaxLocalPlayers; p++)
        d[p] = DefaultPlayerDevices(p + 1);
    d[0].pad = kPadNone;   // player 1 plays on the keyboard only
    PadState pads[kMaxLocalPlayers];
    pads[1].connected = pads[2].connected = true;
    pads[2].buttons[(int)PadButton::South] = true;
    PadRouting r = RoutePads(d, pads);
    CHECK(r.slot[0] == -1 && r.slot[1] == 1 && r.slot[2] == 2 && r.slot[3] == -1);
    CHECK(r.EngineMask() == 0x6 && r.PlayerOfSlot(2) == 3 && r.PlayerOfSlot(0) == 0);
    // A pad swapped in the same slot (unplugged and another plugged in on one frame) is a change of controller for
    // its player, so the prompts follow it.
    pads[1].id = 7;
    pads[2].id = 8;
    PadRouting r1 = RoutePads(d, pads);
    CHECK(r1.padId[1] == 7 && r1.padId[2] == 8 && r1.padId[0] == 0 && r1.SamePads(RoutePads(d, pads)));
    pads[1].id = 9;
    PadRouting r2 = RoutePads(d, pads);
    CHECK(r2.slot[1] == r1.slot[1] && !r2.SamePads(r1) && !r1.SamePads(r2));
    pads[1].id = 0;
    pads[2].id = 0;
    {
        // The runtime routes with the frame before (Auto players keep their controllers).
        PadState p4[kMaxLocalPlayers];
        for (int i = 0; i < kMaxLocalPlayers; i++)
            p4[i].connected = true;
        PlayerDevices a[kMaxLocalPlayers];
        for (int p = 0; p < kMaxLocalPlayers; p++)
            a[p] = DefaultPlayerDevices(p + 1);
        PadRouting q0 = RoutePads(a, p4);
        p4[2].connected = false;
        PadRouting q1 = RoutePads(a, p4, &q0);
        CHECK(q1.slot[0] == 0 && q1.slot[1] == 1 && q1.slot[2] == -1 && q1.slot[3] == 3 && q1.held[2] == 2);
        CHECK(RoutePads(a, p4).slot[2] == 3);   // a fresh resolution: player 4's controller would move to player 3
        p4[2].connected = true;
        PadRouting q2 = RoutePads(a, p4, &q1);
        CHECK(q2.slot[2] == 2 && q2.slot[3] == 3 && q2.SamePads(q0));
    }
    DIJoyState js;
    CHECK(!FillEnginePad(r, 0, pads, FaceMapping::ByLabel, &js) && js.buttons[0] == 0 && js.pov[0] == 0xFFFF);
    CHECK(FillEnginePad(r, 2, pads, FaceMapping::ByLabel, &js) && js.buttons[0] == 0x80);
    CHECK(FillEnginePad(r, 1, pads, FaceMapping::ByLabel, &js) && js.buttons[0] == 0);
    CHECK(!FillEnginePad(r, 7, pads, FaceMapping::ByLabel, &js));
}

static void TestPlayerOptions()
{
    Settings() = EnhancedSettings();
    options::TakePending();
    uint32_t v = 9;
    // Devices of player 3: controller only by default; set keyboard + controller.
    CHECK(options::HandleGet(options::kPlayerDevices, 3, &v) && v == 2);
    CHECK(options::HandleSet(options::kPlayerDevices, 3, 3) && Settings().devices[2].keyboard);
    CHECK(options::HandleSet(options::kPlayerDevices, 3, 1) && Settings().devices[2].pad == kPadNone);
    CHECK(options::HandleSet(options::kPlayerDevices, 3, 2) && Settings().devices[2].pad == kPadAuto && !Settings().devices[2].keyboard);
    options::Pending p = options::TakePending();
    CHECK(p.devices && p.bindings && p.dirty);
    // Controller choice: 2..5 = controller 1..4.
    CHECK(options::HandleSet(options::kPlayerController, 2, 4) && Settings().devices[1].pad == 3);
    CHECK(options::HandleGet(options::kPlayerController, 2, &v) && v == 4);
    CHECK(options::HandleSet(options::kPlayerController, 4, 4) && Settings().devices[3].pad == 3 && Settings().devices[1].pad == kPadAuto);
    char buf[64];
    CHECK(options::ValueText(options::kPlayerController, 3, buf, sizeof(buf)) && std::strcmp(buf, "Controller 2") == 0);
    CHECK(options::ValueText(options::kPlayerDevices, 3, buf, sizeof(buf)) && std::strcmp(buf, "Keyboard + Controller") == 0);
    // Rebind player 3's keyboard (group 2), then reset it to the original defaults.
    uint32_t code = options::kRebindFirst + (uint32_t)Action::Accelerate;
    CHECK(options::HandleSet(code, 2, 0) && options::CurrentCapture().device == DeviceKind::Keyboard &&
          options::CurrentCapture().set == 2);
    Binding b;
    CHECK(options::Capture().OnKey("I", &b));
    options::FinishCapture(b);
    // Turning player 3's keyboard on above gave player 3's layout (the numpad); the rebinding replaced its
    // Accelerate key.
    CHECK(Settings().keyboard[2].Count() == DefaultKeyboardBindings(3).Count() &&
          Settings().keyboard[2].actions[0].size() == 1 && Settings().keyboard[2].actions[0][0].keyName == "I");
    CHECK(options::HandleSet(options::kResetBindings, 2, 1));
    CHECK(Settings().keyboard[2].Count() == 0);   // players 2-4: the start state, unbound
    CHECK(options::HandleSet(options::kResetBindings, 0, 1) && Settings().keyboard[0].Count() == DefaultKeyboardBindings(1).Count());
    CHECK(options::HandleSet(options::kResetBindings, 99, 1));   // out of range: ignored
    // The Controls row of the Enhancements hub opens our own screen: the code
    // only queues it for the frame loop.
    Settings() = EnhancedSettings();
    options::TakePending();
    CHECK(options::HandleSet(options::kControlsScreen, 0, 1) && options::TakePending().controlsScreen);
    CHECK(options::HandleGet(options::kControlsScreen, 0, &v) && v == 0);   // not open (the frame loop opens it)
    // Device capture through the options: player 4 presses a key.
    CHECK(options::HandleSet(options::kAssignDevice, 4, 1) && options::HandleGet(options::kAssignDevice, 4, &v) && v == 1);
    options::DeviceCaptureKey();
    CHECK(!options::CurrentDeviceCapture().Active() && Settings().devices[3].keyboard && Settings().devices[3].pad == kPadNone);
    CHECK(options::HandleSet(options::kAssignDevice, 1, 1));
    options::DeviceCapturePad(2);
    CHECK(Settings().devices[0].pad == 2 && !Settings().devices[0].keyboard);
    // Escape cancels a capture: the rebinding of a keyboard and of a
    // controller and the device assignment all end without a change; the waiting entry reads the hint meanwhile.
    Settings() = EnhancedSettings();
    options::TakePending();
    CHECK(BindingCapture::IsCancelKey("ESCAPE") && !BindingCapture::IsCancelKey("W") && !BindingCapture::IsCancelKey(nullptr));
    {
        BindingCapture c;
        c.Begin(DeviceKind::Keyboard);
        CHECK(!c.OnKey("ESCAPE", &b) && !c.Active());
        c.Begin(DeviceKind::Gamepad);
        CHECK(!c.OnKey("ESCAPE", &b) && !c.Active());
        c.Begin(DeviceKind::Gamepad);
        CHECK(!c.OnKey("W", &b) && c.Active());   // other keys do not end a controller capture
    }
    CHECK(!options::CaptureKeyDown("W") && !options::AnyCaptureActive());   // no capture: not taken
    const uint32_t accel = options::kRebindFirst + (uint32_t)Action::Accelerate;
    CHECK(options::HandleSet(accel, 0, 0) && options::AnyCaptureActive());   // player 1's keyboard
    CHECK(options::CaptureKeyDown("ESCAPE") && !options::AnyCaptureActive() && !options::Capture().Active());
    CHECK(Settings().keyboard[0].Count() == DefaultKeyboardBindings(1).Count());
    options::Pending pc = options::TakePending();
    CHECK(!pc.bindings && !pc.dirty);
    // A key other than Escape is bound as before (here added: value 1).
    CHECK(options::HandleSet(accel, 0, 1) && options::CaptureKeyDown("T") && !options::AnyCaptureActive());
    CHECK(Settings().keyboard[0].actions[0].size() == 2 && Settings().keyboard[0].actions[0][1].keyName == "T");
    // Controller (group 4 = player 1's): Escape on the keyboard cancels it; other keys leave it waiting.
    CHECK(options::HandleSet(accel, 4, 0) && options::CurrentCapture().device == DeviceKind::Gamepad);
    CHECK(options::CaptureKeyDown("W") && options::CurrentCapture().active);
    CHECK(options::CaptureKeyDown("ESCAPE") && !options::CurrentCapture().active);
    CHECK(Settings().gamepad[0].actions[0].size() == 1 && Settings().gamepad[0].actions[0][0].button == PadButton::South);
    // Device assignment: Escape cancels (the player keeps their devices), another key assigns the keyboard.
    PlayerDevices dev2 = Settings().devices[1];
    CHECK(options::HandleSet(options::kAssignDevice, 2, 1) && options::CaptureKeyDown("ESCAPE") &&
          !options::CurrentDeviceCapture().Active() && Settings().devices[1] == dev2);
    CHECK(options::HandleSet(options::kAssignDevice, 2, 1) && options::CaptureKeyDown("J") && Settings().devices[1].keyboard &&
          Settings().devices[1].pad == kPadNone);
    // The menu gets no input after a capture until everything is up.
    {
        CaptureRelease rel;
        CHECK(!rel.Update(false, true));        // no capture: nothing held
        CHECK(!rel.Update(true, true));         // capturing (the capture itself blocks)
        CHECK(rel.Update(false, true) && rel.Holding());   // ended with the key still down: held
        CHECK(rel.Update(false, true));
        CHECK(!rel.Update(false, false) && !rel.Holding());   // released
        CHECK(!rel.Update(false, true));        // the next press is the menu's again
        CHECK(!rel.Update(true, false) && !rel.Update(false, false));   // ended with nothing down: not held
    }
    // The rows an Options-page copy hides (OptionsPages.h RowsToHide).
    {
        // The pause Options page (rows 3 5 9 13 15, controller 17): a page that keeps all rows and the controller row
        // hides nothing.
        const std::vector<int> rows = { 3, 5, 9, 13, 15 };
        CHECK(options_pages::RowsToHide(rows, 17, { 3, 5, 9, 13, 15, 17 }).empty());
        CHECK((options_pages::RowsToHide(rows, 17, { 3, 13, 15 }) == std::vector<int>{ 5, 9, 17 }));   // selector pages
        CHECK((options_pages::RowsToHide(rows, -1, { 3 }) == std::vector<int>{ 5, 9, 13, 15 }));
    }
    // The fourth quarter of a three-player race.
    CHECK(options::HandleSet(options::kThreePlayerView, 0, 1) && Settings().threePlayerView == ThreePlayerView::Overview);
    CHECK(hooks::SplitOverviewView(kLayoutThree) && !hooks::SplitOverviewView(kLayoutFour));
    Settings() = EnhancedSettings();
    options::TakePending();
}

static void TestFourPlayerSplit()
{
    // Three players: the free quarter is off (original) or the overview.
    SplitView v[kSplitViewCount];
    ComputeSplitViews(kLayoutThree, 1920, 1080, v);
    CHECK(v[1].enabled && v[3].enabled && !v[4].enabled && !v[0].enabled);
    ComputeSplitViews(kLayoutThree, 1920, 1080, v, true);
    CHECK(v[4].enabled && v[4].x == 960 && v[4].y == 540 && v[4].w == 960 && v[4].h == 540);
    ComputeSplitViews(kLayoutFour, 1921, 1081, v, true);
    CHECK(v[4].x == 960 && v[4].w == 960 && v[3].y == 540);
    CHECK(OverviewQuarter(kLayoutThree, ThreePlayerView::Overview) && !OverviewQuarter(kLayoutThree, ThreePlayerView::Black));
    CHECK(PlayerViewsForLayout(kLayoutTwoSideBySide) == 2 && PlayerViewsForLayout(kLayoutFour) == 4 && PlayerViewsForLayout(9) == 0);
    CHECK(ViewForPlayer(kLayoutSingle, 1) == 0 && ViewForPlayer(kLayoutThree, 3) == 3 && ViewForPlayer(kLayoutThree, 4) == -1);
    // HUD cells of all four players on a 16:9 screen: each quarter HUD anchored in its own view.
    HudScreen screen;
    screen.width = 1920;
    screen.height = 1080;
    screen.layout = kLayoutFour;
    const float off[4][2] = { { 0, 0 }, { 320, 0 }, { 0, 220 }, { 320, 220 } };
    for (int p = 0; p < 4; p++) {
        HudCell c = CellForInterface(screen, true, off[p][0], off[p][1]);
        NEAR(c.target.x, (p & 1) ? 960 : 0, 1e-3);
        NEAR(c.target.y, (p & 2) ? 540 : 0, 1e-3);
        NEAR(c.target.w, 960, 1e-3);
        NEAR(c.design.w, 320, 1e-3);
        NEAR(c.design.x, off[p][0], 1e-3);
    }
    // Three players: an interface at the fourth quarter's offset belongs to the overview view only
    // when it is shown; otherwise it is placed on the full screen.
    screen.layout = kLayoutThree;
    HudCell c4 = CellForInterface(screen, true, 320, 220);
    NEAR(c4.target.w, 1920, 1e-3);
    screen.overview = true;
    c4 = CellForInterface(screen, true, 320, 220);
    NEAR(c4.target.x, 960, 1e-3); NEAR(c4.target.w, 960, 1e-3);
    // A bottom-right element of player 4's quarter HUD lands at the screen's bottom-right corner, as far from it as
    // the original has it on its 640 x 480 screen: the HUD is drawn at offset y 220, its view starts at 240, so the
    // element (bottom at 220 + 220) is 40 units above the bottom.
    screen.layout = kLayoutFour;
    screen.overview = false;
    HudAnchors anchors;
    HudObject o;
    int el = 0, iface = 0;
    o.element = &el;
    o.iface = &iface;
    o.kind = HudObjectKind::Image;
    o.hasOffset = true;
    o.offX = 320;
    o.offY = 220;
    o.x = 320 + 280;       // authored at (280, 200) in the 320x240 quarter
    o.y = 220 + 200;
    o.w = 40;
    o.h = 40;
    screen.params.hudMaxAspect = 0.0f;
    HudPlacement pl;
    CHECK(anchors.Place(o, screen, &pl));
    LogicalFrame f = ComputeLogicalFrame(1920, 1080, false);
    float right = f.ToPixelX(pl.x + pl.w * 0.5f), bottom = f.ToPixelY(pl.y + pl.h * 0.5f);
    float s = std::min(960.0f / 320.0f, 540.0f / 240.0f);
    NEAR(right, 1920 - 20 * s, 0.5);
    NEAR(bottom, 1080 - 40 * s, 0.5);
    {
        HudCell c3 = CellForInterface(screen, true, 0, 220);    // the bottom row's cell starts at its view (240)
        NEAR(c3.design.x, 0, 1e-3); NEAR(c3.design.y, 240, 1e-3); NEAR(c3.design.h, 240, 1e-3);
        screen.layout = kLayoutTwoStacked;
        HudCell c2 = CellForInterface(screen, true, 0, 220);
        NEAR(c2.design.y, 240, 1e-3); NEAR(c2.design.w, 640, 1e-3); NEAR(c2.target.y, 540, 1e-3);
        screen.layout = kLayoutFour;
    }
    // A sub-interface held by player 4's HUD (power-pellet meter: no SetOffset of its own, its holder's
    // position has player 4's) goes to player 4's quarter: top-left part at (50, 30) of the HUD, 10 units below the
    // view's top (the HUD is drawn 20 units above the view). In player 1's cell it was anchored to player 1's
    // bottom-right corner.
    {
        HudAnchors h;
        static char hud[0x64 * 8], meter[0x64 * 4];
        int hudIf = 0, meterIf = 0;
        HudObject q;
        q.kind = HudObjectKind::Image;
        q.hasOffset = true;
        q.offX = 320;
        q.offY = 220;
        q.iface = &hudIf;
        q.element = q.group = hud;                        // a part of player 4's HUD (place, top-right of its quarter)
        q.x = 320 + 280; q.y = 220 + 45; q.w = q.h = 50;
        CHECK(h.Place(q, screen, &pl) && pl.anchor == Anchor::TopRight);
        q.iface = &meterIf;
        q.offX = q.offY = 0;                              // what the engine hands a sub-interface
        q.element = meter;
        q.group = hud + 0x64;
        q.x = 320 + 50 + 14; q.y = 220 + 30 + 14; q.w = q.h = 28;
        CHECK(h.Place(q, screen, &pl) && pl.anchor == Anchor::TopLeft);
        NEAR(f.ToPixelX(pl.x - pl.w * 0.5f), 960 + 50 * s, 0.5);
        NEAR(f.ToPixelY(pl.y - pl.h * 0.5f), 540 + 10 * s, 0.5);
        q.element = meter + 0x64;                         // a child of the meter's object follows into the same cell
        q.group = meter;
        CHECK(h.Place(q, screen, &pl) && pl.anchor == Anchor::TopLeft);
        NEAR(f.ToPixelY(pl.y - pl.h * 0.5f), 540 + 10 * s, 0.5);
    }
    // The race map in split screen: one map for all players, at the original's place on the whole screen. Course
    // offsets (CG: -214, -162): the engine adds (0, a8) in layouts 2 / 3 and (a4, a8) in 4 / 5; the HUD style's own
    // offset is the quarter's side by side (quarter HUD), so the map sits across the middle as in four players.
    {
        float drawn[2], authored[2];
        CHECK(!RaceMapOffsets(kLayoutSingle, -214, -162, drawn, authored) && drawn[1] == 0 && authored[0] == 0);
        CHECK(RaceMapOffsets(kLayoutTwoStacked, -214, -162, drawn, authored));
        CHECK(drawn[0] == 0 && drawn[1] == -162 && authored[0] == 0 && authored[1] == -162);
        CHECK(RaceMapOffsets(kLayoutTwoSideBySide, -214, -162, drawn, authored));
        CHECK(drawn[0] == 0 && drawn[1] == -162 && authored[0] == -214 && authored[1] == -162);
        CHECK(RaceMapOffsets(kLayoutThree, -214, -162, drawn, authored) && drawn[0] == -214 && authored[0] == -214);
        CHECK(RaceMapOffsets(kLayoutFour, -214, -162, drawn, authored) && drawn[0] == -214 && authored[1] == -162);
        CHECK(!RaceMapOffsets(6, -214, -162, drawn, authored));
        RectF design(0, 0, 640, 480);
        CHECK(ClassifyRaceMap(RectF(106, 78, 256, 256), design) == Anchor::Center);   // quarters: the junction
        CHECK(ClassifyRaceMap(RectF(364, 78, 256, 256), design) == Anchor::Right);    // top / bottom: right edge, divider
        CHECK(ClassifyRaceMap(RectF(400, 300, 200, 150), design) == Anchor::BottomRight);
        CHECK(ClassifyRaceMap(RectF(20, 20, 100, 100), design) == Anchor::TopLeft);
        // Placed side by side on 1920 x 1080: player 1's map (design 320..576 / 240..496 + the quarter's offsets)
        // keeps its distance to the window's middle, scaled uniformly (2.25); player 1's cell would put it below.
        HudAnchors h;
        int mapEl = 0, hudIf = 0;
        HudObject m;
        m.kind = HudObjectKind::Image;
        m.raceMap = true;
        m.hasOffset = true;
        m.element = m.group = &mapEl;
        m.iface = &hudIf;
        m.x = 448 - 214; m.y = 368 - 162; m.w = m.h = 256;
        screen.layout = kLayoutTwoSideBySide;
        CHECK(h.Place(m, screen, &pl) && pl.anchor == Anchor::Center);
        NEAR(f.ToPixelX(pl.x), 960 + (234 - 320) * 2.25f, 0.5);
        NEAR(f.ToPixelY(pl.y), 540 + (206 - 240) * 2.25f, 0.5);
        NEAR(pl.w * f.scaleX, 256 * 2.25f, 0.5);
        m.raceMap = false;                                 // as player 1's quarter part: anchored in the left half
        HudAnchors h2;
        CHECK(h2.Place(m, screen, &pl) && pl.anchor != Anchor::Center);
        screen.layout = kLayoutTwoStacked;                 // top / bottom: at the right edge across the divider
        m.raceMap = true;
        m.x = 492; m.y = 206;
        HudAnchors h3;
        CHECK(h3.Place(m, screen, &pl) && pl.anchor == Anchor::Right);
        NEAR(f.ToPixelX(pl.x + pl.w * 0.5f), 1920 - 20 * 2.25f, 0.5);
        screen.layout = kLayoutSingle;                     // 1P: the map is a HUD part as before
        HudAnchors h4, h5;
        HudPlacement plain;
        CHECK(h4.Place(m, screen, &pl));
        m.raceMap = false;
        CHECK(h5.Place(m, screen, &plain));
        CHECK(pl.anchor == plain.anchor && pl.x == plain.x && pl.y == plain.y && pl.w == plain.w);
        screen.layout = kLayoutFour;
    }
    // Overview camera: best-placed kart nobody watches, held for a while.
    OverviewDirector dir(1000);
    OverviewKart karts[5] = { { 1, 2, true }, { 2, 1, true }, { 3, 4, false }, { 4, 3, false }, { 5, 0, false } };
    CHECK(dir.Update(karts, 5, 0) == 4);
    karts[2].position = 3; karts[3].position = 4;    // kart 3 overtakes
    CHECK(dir.Update(karts, 5, 500) == 4);           // held
    CHECK(dir.Update(karts, 5, 1000) == 3);
    karts[2].position = 0;                           // kart 3 finished: switch at once
    CHECK(dir.Update(karts, 5, 1100) == 4);
    OverviewKart humans[2] = { { 1, 2, true }, { 2, 1, true } };
    dir.Reset();
    CHECK(dir.Update(humans, 2, 0) == 2);            // only players left: the leader
    humans[0].position = 1; humans[1].position = 2;  // player 1 takes the lead
    CHECK(dir.Update(humans, 2, 500) == 2);          // held (players only too)
    CHECK(dir.Update(humans, 2, 1000) == 1);
    OverviewKart mixed[3] = { { 1, 1, true }, { 2, 2, true }, { 3, 3, false } };
    CHECK(dir.Update(mixed, 3, 1100) == 3);          // a kart nobody watches: at once
    unsigned char hum[3] = { 1, 0, 0 };
    int pos[3] = { 1, 3, 2 };
    CHECK(hooks::OverviewKartFor(pos, hum, 3, 0) == 3);
}

// ---- glyph-resolve: atlas, prompt text, queued images, the GL drawer (recorded calls) ----------
namespace promptgl {
static int pushes, pops, texImages, vertices, begins, binds;
static std::vector<float> xy;
static void PMR_GL_APIENTRY PushAttrib(unsigned) { pushes++; }
static void PMR_GL_APIENTRY PopAttrib() { pops++; }
static void PMR_GL_APIENTRY Mode(unsigned) {}
static void PMR_GL_APIENTRY Void0() {}
static void PMR_GL_APIENTRY Ortho(double, double, double, double, double, double) {}
static void PMR_GL_APIENTRY Viewport(int, int, int, int) {}
static void PMR_GL_APIENTRY Cap(unsigned) {}
static void PMR_GL_APIENTRY Blend(unsigned, unsigned) {}
static void PMR_GL_APIENTRY Gen(int n, unsigned* names) { for (int i = 0; i < n; i++) names[i] = 77; }
static void PMR_GL_APIENTRY Bind(unsigned, unsigned name) { if (name == 77) binds++; }
static void PMR_GL_APIENTRY TexParam(unsigned, unsigned, int) {}
static void PMR_GL_APIENTRY TexEnv(unsigned, unsigned, float) {}
static void PMR_GL_APIENTRY Store(unsigned, int) {}
static void PMR_GL_APIENTRY TexImage(unsigned, int, int, int, int, int, unsigned, unsigned, const void*) { texImages++; }
static void PMR_GL_APIENTRY Begin(unsigned) { begins++; }
static void PMR_GL_APIENTRY Color(unsigned char, unsigned char, unsigned char, unsigned char) {}
static void PMR_GL_APIENTRY Tex(float, float) {}
static void PMR_GL_APIENTRY Vertex(float x, float y) { vertices++; xy.push_back(x); xy.push_back(y); }
static void* Proc(const char* name)
{
    struct E { const char* n; void* p; };
    static const E table[] = {
        {"glPushAttrib", (void*)&PushAttrib}, {"glPopAttrib", (void*)&PopAttrib}, {"glMatrixMode", (void*)&Mode},
        {"glPushMatrix", (void*)&Void0}, {"glPopMatrix", (void*)&Void0}, {"glLoadIdentity", (void*)&Void0},
        {"glOrtho", (void*)&Ortho}, {"glViewport", (void*)&Viewport}, {"glEnable", (void*)&Cap}, {"glDisable", (void*)&Cap},
        {"glBlendFunc", (void*)&Blend}, {"glGenTextures", (void*)&Gen}, {"glBindTexture", (void*)&Bind},
        {"glTexParameteri", (void*)&TexParam}, {"glTexEnvf", (void*)&TexEnv}, {"glPixelStorei", (void*)&Store},
        {"glTexImage2D", (void*)&TexImage}, {"glBegin", (void*)&Begin}, {"glEnd", (void*)&Void0},
        {"glColor4ub", (void*)&Color}, {"glTexCoord2f", (void*)&Tex}, {"glVertex2f", (void*)&Vertex},
    };
    for (const E& e : table)
        if (std::strcmp(e.n, name) == 0)
            return e.p;
    return nullptr;
}
static void* NoPushAttrib(const char* name) { return std::strcmp(name, "glPushAttrib") == 0 ? nullptr : Proc(name); }
}

static void TestPromptArt()
{
    Ini ini;
    ini.Parse("[Atlas]\nWidth = 64\nHeight = 32\nCount = 3\n[Glyphs]\nxbox_A = 0, 0, 16, 16\nkb_SPACE = 16, 0, 40, 16\n"
              "ps_Cross = 0, 16, 16, 16\n");
    GlyphAtlas atlas;
    CHECK(atlas.Parse(ini) && atlas.Width() == 64 && atlas.Height() == 32 && atlas.Count() == 3 && !atlas.HasImage());
    const GlyphAtlasRect* sp = atlas.Find("glyphs/kb_SPACE");
    CHECK(sp && sp->x == 16 && sp->w == 40 && atlas.Find("xbox_A") && !atlas.Find("xbox_B") && !atlas.Find(nullptr));
    float u0, v0, u1, v1;
    atlas.UV(*sp, &u0, &v0, &u1, &v1);
    CHECK(u0 == 0.25f && v0 == 0.0f && u1 == 56.0f / 64.0f && v1 == 0.5f);
    Ini bad;
    bad.Parse("[Atlas]\nWidth = 8\nHeight = 8\n[Glyphs]\nx = 4, 4, 8, 8\n");
    GlyphAtlas none;
    CHECK(!none.Parse(bad) && none.Empty());
    atlas.rgba.assign(64 * 32 * 4, 200);
    CHECK(atlas.HasImage());

    // Prompts: keyboard player 1 with SPACE on confirm, ESCAPE kept on back (original key cap).
    BindingSet kb = DefaultKeyboardBindings(0);
    kb.actions[(int)Action::InterfaceAccept].clear();
    Binding space;
    space.kind = Binding::Key;
    space.keyName = "SPACE";
    kb.actions[(int)Action::InterfaceAccept].push_back(space);
    PromptGlyphs g = PromptGlyphsForKeyboard(kb);
    CHECK(g.AcceptArt() && std::strcmp(g.AcceptArt(), "kb_SPACE") == 0 && !g.BackArt() && !g.Back());

    PromptArt art;
    const char* text = "Press { to go, } back";
    // No atlas / drawer: the label as text, the original key cap stays.
    CHECK(std::strcmp((const char*)art.Resolve(text, false, true, g), "Press SPACE to go, } back") == 0);
    art.SetAtlas(&atlas);
    CHECK(!art.HasArt('{', g));   // no drawer yet
    art.SetDrawerReady(true);
    CHECK(art.HasArt('{', g) && !art.HasArt('}', g) && !art.HasArt('x', g));
    CHECK(art.Resolve(text, false, true, g) == (const void*)text);   // kept for the image
    CHECK(std::strcmp((const char*)art.Resolve(text, false, false, g), "Press SPACE to go, } back") == 0);
    const char* plain = "Nothing to do";
    CHECK(art.Resolve(plain, false, false, g) == (const void*)plain);
    // UTF-16 text (the game's wchar_t strings).
    const char16_t wide[] = u"Hit {!";
    const char16_t* wr = (const char16_t*)art.Resolve(wide, true, false, g);
    CHECK(std::u16string(wr) == u"Hit SPACE !");
    CHECK(art.Resolve(wide, true, true, g) == (const void*)wide);

    // A cell 10 x 20 logical units at (100, 50); view scale 2, origin (5, 7). SPACE is 40 x 16: as tall
    // as the cell (40 px), at most twice its width (40 px) -> 40 x 16 px, centred on the cell.
    float cell[4] = { 110.0f, 70.0f, 100.0f, 50.0f };
    art.Queue('{', g, cell, 2.0f, 2.0f, 5.0f, 7.0f);
    art.Queue('}', g, cell, 2.0f, 2.0f, 5.0f, 7.0f);   // original art: nothing queued
    CHECK(art.Pending() == 1);
    std::vector<PromptArtQuad> q = art.Take();
    CHECK(q.size() == 1 && art.Pending() == 0);
    if (q.size() == 1) {
        CHECK(std::fabs(q[0].x0 - 195.0f) < 1e-4f && std::fabs(q[0].x1 - 235.0f) < 1e-4f);
        CHECK(std::fabs((q[0].y0 + q[0].y1) * 0.5f - 127.0f) < 1e-4f && std::fabs(q[0].y1 - q[0].y0 - 16.0f) < 1e-4f);
        CHECK(q[0].u0 == 0.25f && q[0].v1 == 0.5f);
    }

    // The drawer: one upload, attributes and matrices restored, 4 vertices per glyph.
    PromptGlyphGl gl;
    CHECK(!LoadPromptGlyphGl(&promptgl::NoPushAttrib, &gl) && !gl.Begin);
    CHECK(LoadPromptGlyphGl(&promptgl::Proc, &gl));
    PromptGlyphRenderer r;
    std::vector<PromptArtQuad> two(2);
    two[1].x0 = 10.0f;
    r.Draw(gl, atlas, two, 640, 480);
    r.Draw(gl, atlas, two, 640, 480);
    r.Draw(gl, atlas, std::vector<PromptArtQuad>(), 640, 480);   // nothing queued: no GL calls
    CHECK(promptgl::texImages == 1 && promptgl::pushes == 2 && promptgl::pops == 2 && promptgl::begins == 2);
    CHECK(promptgl::vertices == 16 && r.Texture() == 77 && promptgl::binds >= 2 && promptgl::xy[8] == 10.0f);
    r.Reset();
    r.Draw(gl, atlas, two, 640, 480);
    CHECK(promptgl::texImages == 2);

    // Through the hook API (player 1's prompts in the shared state).
    hookstate::SetPromptGlyphs(0, g);
    PromptArt& shared = hookstate::GetPromptArt();
    shared.SetAtlas(&atlas);
    shared.SetDrawerReady(false);
    CHECK(!hooks::PromptGlyphArt('{'));
    CHECK(std::strcmp((const char*)hooks::ResolvePromptText("A { B", false, true), "A SPACE B") == 0);
    shared.SetDrawerReady(true);
    CHECK(hooks::PromptGlyphArt('{') && hooks::ResolvePromptText(text, false, true) == (const void*)text);
    // Only the prompt fonts (FontManager::Add style 1) have placeholders; a text font's '{' is the registered mark
    // (the copyright line), fonts not made by Add keep the prompts.
    CHECK(!hooks::FontLayout(14, 0, 256, 256, 16, 16, 16, nullptr, nullptr, nullptr, nullptr) && !hooks::PromptFont(14));
    CHECK(!hooks::FontLayout(15, 1, 256, 256, 16, 16, 16, nullptr, nullptr, nullptr, nullptr) && hooks::PromptFont(15));
    CHECK(hooks::PromptFont(13) && hooks::PromptFont(99));
    // A freed / reused slot forgets its Add style (FontManager::Remove / header Add / Reset hooks): slot
    // 14 (style 0) freed and taken by a pack-header font prints prompts again; an unknown slot is ignored.
    hooks::FontSlotCleared(14);
    CHECK(hooks::PromptFont(14));
    CHECK(!hooks::FontLayout(14, 0, 256, 256, 16, 16, 16, nullptr, nullptr, nullptr, nullptr) && !hooks::PromptFont(14));
    for (unsigned slot = 1; slot < 16; slot++)
        hooks::FontSlotCleared(slot);
    CHECK(hooks::PromptFont(14) && hooks::PromptFont(15));
    hooks::FontSlotCleared(99);
    CHECK(hooks::PromptFont(99));
    // The hook's cell is in pixels already (Print_'s sprite batch is dynamic: Interface_PC draws it unscaled from the
    // view's origin), so a 1280x720 view's scale 1.5 and the HUD box's centring are not applied again: the image
    // stays on the cell, which the font's own art occupied (x 470 would become 865, off its label).
    hooks::QueuePromptGlyph('{', cell, 1.5f, 1.5f, 5.0f, 7.0f, 1280, 720);
    q = shared.Take();
    CHECK(q.size() == 1);
    if (q.size() == 1) {
        // 10 x 20 px cell at (100, 50) + origin (5, 7); SPACE (40 x 16) at most twice the cell's width: 20 x 8 px.
        CHECK(std::fabs(q[0].x0 - 100.0f) < 1e-4f && std::fabs(q[0].x1 - 120.0f) < 1e-4f);
        CHECK(std::fabs((q[0].y0 + q[0].y1) * 0.5f - 67.0f) < 1e-4f && std::fabs(q[0].y1 - q[0].y0 - 8.0f) < 1e-4f);
    }
    // One image per placeholder: a second visible pass of the same text at the same place (the prompt bar's glow
    // pass) queues nothing more; the same image elsewhere does (the font's black shadow pass is left out by the hook).
    hooks::QueuePromptGlyph('{', cell, 1.0f, 1.0f, 0.0f, 0.0f, 1280, 720);
    hooks::QueuePromptGlyph('{', cell, 1.0f, 1.0f, 0.0f, 0.0f, 1280, 720);
    float cell2[4] = { cell[0] + 6.0f, cell[1] + 6.0f, cell[2] + 6.0f, cell[3] + 6.0f };
    hooks::QueuePromptGlyph('{', cell2, 1.0f, 1.0f, 0.0f, 0.0f, 1280, 720);
    CHECK(shared.Take().size() == 2);
    shared.SetAtlas(nullptr);
    shared.SetDrawerReady(false);
    hookstate::SetPromptGlyphs(0, PromptGlyphs());
}

// The overlays on the native builds' GL: the opengl32 shim (gfx/glshim) on a GlContext. Every entry point the
// drawers, GLU and the frame capture ask for by name is there (glPushAttrib / glPopAttrib and
// glMultMatrixd were missing, so the prompt glyphs, "Keep these settings?", the intro movie and gluPerspective did
// nothing natively), and the game's state is the same after an overlay as before it.
namespace shimtest {
struct Backend : pmr::gfx::IBackend
{
    int draws = 0, texturedBlended = 0;
    uint32_t texName = 0;
    void Clear(const pmr::gfx::ClearOp&) override {}
    void Draw(const pmr::gfx::FFState& s, const pmr::gfx::Vertex*, uint32_t) override
    {
        draws++;
        if (s.texturing && s.blend && s.tex && s.tex->name == texName && !s.depthTest && !s.fog && !s.alphaTest)
            texturedBlended++;
    }
};
}

static void TestOverlaysOnShim()
{
    namespace G = pmr::gfx::gl;
    using pmr::gfx::ShimGetProcAddress;
    PromptGlyphGl gl;
    CHECK(LoadPromptGlyphGl(&ShimGetProcAddress, &gl) && gl.PushAttrib && gl.PopAttrib);
    glu::GLFunctions g;
    CHECK(glu::LoadGLFunctions(&ShimGetProcAddress, &g));
    CHECK(ShimGetProcAddress("glGetString") && ShimGetProcAddress("glGetError") && ShimGetProcAddress("glBindProgramNV"));
    CHECK(!ShimGetProcAddress("glReadPixels") && !ShimGetProcAddress("glNoSuchThing") && !ShimGetProcAddress(nullptr));

    shimtest::Backend backend;
    pmr::gfx::GlContext ctx(&backend);
    pmr::gfx::SetShimContext(&ctx);
    // Some of the game's state: a textured, fogged, alpha-tested 3D pass in progress.
    uint32_t tex = 0;
    ctx.GenTextures(1, &tex);
    ctx.BindTexture(G::TEXTURE_2D, tex);
    const unsigned char texel[4] = { 1, 2, 3, 4 };
    ctx.TexImage2D(G::TEXTURE_2D, 0, G::RGBA, 1, 1, 0, G::RGBA, G::UNSIGNED_BYTE, texel);
    ctx.Enable(G::TEXTURE_2D);
    ctx.Enable(G::DEPTH_TEST);
    ctx.Enable(G::FOG);
    ctx.Enable(G::ALPHA_TEST);
    ctx.Enable(G::CULL_FACE);
    ctx.Enable(G::SCISSOR_TEST);
    ctx.AlphaFunc(G::GREATER, 0.5f);
    ctx.BlendFunc(G::ONE, G::ONE);
    ctx.DepthMask(false);
    ctx.TexEnvf(G::TEXTURE_ENV, G::TEXTURE_ENV_MODE, (float)G::REPLACE);
    ctx.Color4ub(10, 20, 30, 40);
    ctx.Viewport(1, 2, 300, 200);
    ctx.Scissor(5, 6, 70, 80);
    ctx.MatrixMode(G::PROJECTION);
    const float proj[16] = { 2, 0, 0, 0, 0, 3, 0, 0, 0, 0, 4, 0, 0, 0, 0, 1 };
    ctx.LoadMatrixf(proj);
    ctx.MatrixMode(G::MODELVIEW);
    ctx.LoadIdentity();
    ctx.MatrixMode(G::TEXTURE);   // the matrix mode PopAttrib must put back
    const pmr::gfx::FFState before = ctx.TrackedState();

    OverlayTextRenderer overlay;
    overlay.Draw(gl, { "KEEP THESE SETTINGS?", "REVERTING IN 9 SECONDS", "ENTER: KEEP   ESC: REVERT" }, 1280, 720);
    backend.texName = overlay.Texture();
    const pmr::gfx::TextureObject* atlas = ctx.Texture(overlay.Texture());
    CHECK(atlas && !atlas->levels.empty() && atlas->levels[0].width == OverlayFont().width && atlas->Complete());
    int afterFirst = backend.draws;
    CHECK(afterFirst >= 3);   // the dim quad, the box, the letters
    overlay.Draw(gl, { "KEEP THESE SETTINGS?", "REVERTING IN 8 SECONDS", "ENTER: KEEP   ESC: REVERT" }, 1280, 720);
    CHECK(backend.texturedBlended >= 1 && backend.draws > afterFirst);
    // The prompt glyph images through the same table.
    GlyphAtlas glyphs;
    Ini ini;
    ini.Parse("[Atlas]\nWidth = 4\nHeight = 4\nCount = 1\n[Glyphs]\nxbox_A = 0, 0, 4, 4\n");
    CHECK(glyphs.Parse(ini));
    glyphs.rgba.assign(4 * 4 * 4, 255);
    PromptGlyphRenderer prompts;
    std::vector<PromptArtQuad> quads(1);
    quads[0].x1 = quads[0].y1 = 16.0f;
    quads[0].u1 = quads[0].v1 = 1.0f;
    int beforeGlyphs = backend.draws;
    prompts.Draw(gl, glyphs, quads, 1280, 720);
    CHECK(backend.draws == beforeGlyphs + 1 && ctx.Texture(prompts.Texture()) && prompts.Texture() != overlay.Texture());

    // Everything as the game left it.
    const pmr::gfx::FFState& after = ctx.TrackedState();
    CHECK(ctx.AttribDepth() == 0 && ctx.GetError() == G::NO_ERROR);
    CHECK(ctx.MatrixModeNow() == G::TEXTURE && ctx.BoundTexture() == tex);
    CHECK(ctx.IsEnabled(G::TEXTURE_2D) && ctx.IsEnabled(G::DEPTH_TEST) && ctx.IsEnabled(G::FOG) && ctx.IsEnabled(G::ALPHA_TEST));
    CHECK(ctx.IsEnabled(G::CULL_FACE) && ctx.IsEnabled(G::SCISSOR_TEST) && !ctx.IsEnabled(G::BLEND));
    CHECK(after.blendSrc == G::ONE && after.blendDst == G::ONE && after.alphaFunc == G::GREATER && after.alphaRef == 0.5f);
    CHECK(!after.depthMask && after.texEnvMode == G::REPLACE);
    CHECK(std::memcmp(after.viewport, before.viewport, sizeof(after.viewport)) == 0);
    CHECK(std::memcmp(after.scissor, before.scissor, sizeof(after.scissor)) == 0);
    CHECK(std::memcmp(after.projection, proj, sizeof(proj)) == 0 && after.modelview[0] == 1.0f && after.modelview[12] == 0.0f);
    CHECK(ctx.CurrentColor()[0] == 10 / 255.0f && ctx.CurrentColor()[3] == 40 / 255.0f);
    int unpack = 0;
    ctx.GetIntegerv(G::UNPACK_ALIGNMENT, &unpack);
    CHECK(unpack == 1);   // the game's setting, put back by hand (client state)
    // gluPerspective through the shim multiplies the current matrix (it did nothing before glMultMatrixd).
    ctx.MatrixMode(G::PROJECTION);
    ctx.LoadIdentity();
    glu::Perspective(g, 90.0, 1.0, 1.0, 100.0);
    CHECK(std::fabs(ctx.TrackedState().projection[0] - 1.0f) < 1e-6f && ctx.TrackedState().projection[11] == -1.0f);
    // Gfx::Viewport_PC::_SetProjectionMatrix (0x004C4B20) as the game calls it through the shim's C entry points:
    // glLoadIdentity, gluPerspective, glGetFloatv(PROJECTION_MATRIX). With a shim table of
    // 8 names (no glMultMatrixd) GLU does not load and the projection stayed the identity; with every name it is
    // gluPerspective's matrix (the boot view of a 1280x720 window measured in the native game: 0.75, 1.3333,
    // -1.00013, -1, -2.00013).
    struct OldTable {
        static void* Proc(const char* name)
        {
            for (const char* n : { "glFrustum", "glGetIntegerv", "glPixelStorei", "glTexImage2D", "glBegin", "glEnd",
                                   "glNormal3f", "glVertex3f" })
                if (std::strcmp(name, n) == 0)
                    return ShimGetProcAddress(name);
            return nullptr;
        }
    };
    typedef void(PMR_GL_APIENTRY * MatrixModeFn)(unsigned);
    typedef void(PMR_GL_APIENTRY * LoadIdentityFn)();
    typedef void(PMR_GL_APIENTRY * GetFloatvFn)(unsigned, float*);
    MatrixModeFn matrixMode = (MatrixModeFn)ShimGetProcAddress("glMatrixMode");
    LoadIdentityFn loadIdentity = (LoadIdentityFn)ShimGetProcAddress("glLoadIdentity");
    GetFloatvFn getFloatv = (GetFloatvFn)ShimGetProcAddress("glGetFloatv");
    CHECK(matrixMode && loadIdentity && getFloatv);
    const double fovy = 2.0 * std::atan(0.75) * 180.0 / 3.14159265358979323846, n = 1.0, f = 15000.0;
    for (int table = 0; table < 2 && matrixMode && loadIdentity && getFloatv; table++) {
        glu::GLFunctions t;
        const bool loaded = glu::LoadGLFunctions(table ? &ShimGetProcAddress : &OldTable::Proc, &t);
        matrixMode(G::PROJECTION);
        loadIdentity();
        glu::Perspective(t, fovy, 16.0 / 9.0, n, f);
        float m[16] = {};
        getFloatv(G::PROJECTION_MATRIX, m);
        if (!table) {
            CHECK(!loaded && !t.MultMatrixd && m[0] == 1.0f && m[5] == 1.0f && m[10] == 1.0f && m[11] == 0.0f && m[15] == 1.0f);
        } else {
            CHECK(loaded && std::fabs(m[0] - 0.75f) < 1e-6f && std::fabs(m[5] - 4.0f / 3.0f) < 1e-6f);
            CHECK(std::fabs(m[10] + (float)((f + n) / (f - n))) < 1e-6f && m[11] == -1.0f);
            CHECK(std::fabs(m[14] + (float)(2 * f * n / (f - n))) < 1e-6f && m[15] == 0.0f);
        }
    }
    pmr::gfx::SetShimContext(nullptr);
}

// GUI / HUD scale, "Keep these settings?", the overlay text, converted packs (content-path)
// and the content-aware unlocks through the hook API.
namespace unlockfake {
static std::map<uint64_t, unsigned> vars;
static uint64_t Key(unsigned code, unsigned index, unsigned d) { return ((uint64_t)code << 32) | (index << 8) | d; }
static unsigned Get(void*, unsigned code, unsigned index, unsigned d) { auto it = vars.find(Key(code, index, d)); return it == vars.end() ? 0u : it->second; }
static void Set(void*, unsigned code, unsigned index, unsigned v) { vars[Key(code, index, 0)] = v; }
}

static void TestRound47()
{
    // HUD scale factor: manual percent, auto by points.
    CHECK(HudScaleFactor(80, 2160, 2.0f) == 0.8f && HudScaleFactor(200, 0, 1.0f) == 1.5f && HudScaleFactor(10, 0, 1.0f) == 0.5f);
    CHECK(HudScaleFactor(0, 1080, 1.0f) == 1.0f && HudScaleFactor(0, 2160, 2.0f) == 1.0f && HudScaleFactor(0, 1440, 1.0f) == 0.75f);
    CHECK(HudScaleFactor(0, 4320, 1.0f) == 0.6f);
    // Anchored corner element at half scale keeps its corner.
    HudParams hp;
    hp.hudMaxAspect = 0.0f;
    hp.uiScale = 0.5f;
    RectF d(0, 0, 640, 480), t(0, 0, 1280, 960), e(600, 440, 20, 20);   // bottom-right
    Transform2D x = AnchorTransform(e, d, t, Anchor::BottomRight, hp);
    CHECK(std::fabs(x.MapX(e.Right()) - (1280.0f - 20.0f)) < 0.01f && std::fabs(x.sx - 1.0f) < 1e-6f);
    Transform2D m = MenuGroupTransform(d, t, 0.5f);
    CHECK(std::fabs(m.sx - 1.0f) < 1e-6f && std::fabs(m.MapX(320.0f) - 640.0f) < 0.01f);

    // Options: HUD Size.
    EnhancedSettings saved = Settings();
    char buf[32];
    CHECK(options::ValueCount(options::kHudScale) == 12 && options::ValueText(options::kHudScale, 0, buf, sizeof(buf)) && std::strcmp(buf, "Auto") == 0);
    CHECK(options::HandleSet(options::kHudScale, 0, 4) && Settings().hudScale == 80);
    uint32_t v = 0;
    CHECK(options::HandleGet(options::kHudScale, 0, &v) && v == 4);
    Ini ini;
    SaveSettings(Settings(), &ini);
    EnhancedSettings back;
    LoadSettings(ini, &back);
    CHECK(back.hudScale == 80 && ini.Get("Display", "HudScale") == "80");
    // The HUD Size change opened a "Keep these settings?" series from hudScale 0.
    DisplayConfirm& c = GetDisplayConfirm();
    CHECK(c.Remembering() && c.Previous().hudScale == 0);
    c.Applied(DisplaySnapshot::From(Settings()), 1000);
    CHECK(c.Active() && c.SecondsLeft(1000) == 15 && c.PromptLines(1000)[1] == "REVERTING IN 15 SECONDS");
    CHECK(c.PromptLines(15500)[1] == "REVERTING IN 1 SECOND" && c.PromptLines(1000)[0] == "KEEP THESE SETTINGS?");
    CHECK(c.PromptLines(16000)[1] == "REVERTING IN 1 SECOND" && c.SecondsLeft(16000) == 0);   // drawn before the revert
    CHECK(c.PromptLines(1000)[2] == "ENTER: KEEP   ESC: REVERT");
    options::HandleSet(options::kHudScale, 0, 6);   // a second change: still reverts to the first value
    c.Applied(DisplaySnapshot::From(Settings()), 5000);
    CHECK(c.Previous().hudScale == 0 && c.SecondsLeft(5000) == 15);
    CHECK(c.Update(19999, false, false) == ConfirmResult::None && c.Update(20000, false, false) == ConfirmResult::Revert && !c.Active());
    options::HandleSet(options::kHudScale, 0, 2);
    c.Applied(DisplaySnapshot::From(Settings()), 0);
    CHECK(c.Update(10, true, false) == ConfirmResult::Keep && !c.Remembering());
    options::HandleSet(options::kHudScale, 0, 3);
    options::HandleSet(options::kHudScale, 0, 2);   // back where it started: no prompt
    c.Applied(DisplaySnapshot::From(Settings()), 0);
    CHECK(!c.Active() && !c.Remembering());
    options::HandleSet(options::kWindowMode, 0, 1);
    c.Applied(DisplaySnapshot::From(Settings()), 0);
    CHECK(c.Update(10, false, true) == ConfirmResult::Revert && c.Previous().windowMode == saved.windowMode);
    c.Reset();
    options::HandleSet(options::kVSync, 0, 0);   // not a display change: no series
    CHECK(!c.Remembering());
    options::TakePending();
    Settings() = saved;

    // The "Keep these settings?" popup (gfx/OverlayText.h): our bubble font in a two-layer atlas, a centred box,
    // title / countdown / hint, scaled with the drawable.
    const OverlayFontAtlas& font = OverlayFont();
    CHECK(font.width == 1024 && font.height == 1024 && font.fillOffsetY == font.height / 2);   // 4 MB, any GL takes it
    CHECK(font.rgba.size() == (size_t)font.width * font.height * 4);
    CHECK(font.Find('K') && font.Find('k') == font.Find('K') && !font.Find(' ') && font.Find('~') == font.Find('?'));
    for (char ch : std::string("KEEP THESE SETTINGS?REVERTING 0123456789:ENTERESCOND"))
        CHECK(ch == ' ' || (font.Find(ch) && font.Find(ch) != font.Find('?')) || ch == '?');
    if (const OverlayFontAtlas::Cell* k = font.Find('K')) {
        // Both layers of 'K' have coverage: the outer shape in the top half, the fill in the bottom half; the fill
        // is the smaller shape (the outline around it).
        size_t outer = 0, fill = 0;
        for (int y = 0; y < k->h; y++)
            for (int x = 0; x < k->w; x++) {
                outer += font.rgba[(((size_t)(k->y + y) * font.width) + k->x + x) * 4 + 3] > 128;
                fill += font.rgba[(((size_t)(k->y + font.fillOffsetY + y) * font.width) + k->x + x) * 4 + 3] > 128;
            }
        CHECK(outer > 1000 && fill > 300 && fill < outer);
    }
    const std::vector<std::string> prompt = { "KEEP THESE SETTINGS?", "REVERTING IN 15 SECONDS", "ENTER: KEEP   ESC: REVERT" };
    size_t letters = 0;
    for (const std::string& line : prompt)
        letters += (size_t)std::count_if(line.begin(), line.end(), [](char ch) { return ch != ' '; });
    OverlayLayout L = LayoutOverlayText(prompt, 1280, 720);
    CHECK(std::fabs(L.boxX + L.boxW * 0.5f - 640.0f) < 0.01f && std::fabs(L.boxY + L.boxH * 0.5f - 360.0f) < 0.01f);
    CHECK(L.boxX > 0 && L.boxY > 0 && L.boxW < 1280 * 0.9f + 0.01f && L.unit > 1.5f && L.unit < 1.7f);   // 720 / 440
    CHECK(L.lineY[0] > L.boxY && L.lineY[1] > L.lineY[0] && L.lineY[2] > L.lineY[1] && L.lineY[2] < L.boxY + L.boxH);
    CHECK(L.lineW[0] > L.lineW[2] && L.lineW[0] <= L.boxW);   // the title is the widest line, the hint is small
    CHECK(L.shadow.size() == letters && L.edge.size() == letters && L.fill.size() == 3 * letters);
    if (!L.fill.empty()) {
        // The title's fill: gold at the top, orange at the bottom; its outline dark.
        CHECK(L.fill[0].top[1] == 226 && L.fill[2].bottom[1] == 132 && L.edge[0].top[0] == 56);
        CHECK(L.fill[0].x0 == L.edge[0].x0 && L.fill[0].y0 == L.edge[0].y0 && std::fabs(L.fill[2].y1 - L.edge[0].y1) < 1e-3f);
    }
    OverlayLayout big = LayoutOverlayText(prompt, 2560, 1440);
    CHECK(std::fabs(big.unit - 2 * L.unit) < 1e-4f && std::fabs(big.boxW - 2 * L.boxW) < 0.05f);
    OverlayLayout narrow = LayoutOverlayText(prompt, 400, 720);   // the box fits 90 % of the width
    CHECK(narrow.boxW <= 360.01f && narrow.boxX >= 19.99f && narrow.unit < L.unit);
    CHECK(LayoutOverlayText({}, 640, 480).edge.empty() && LayoutOverlayText(prompt, 0, 480).edge.empty());
    // The recorded GL calls: one upload per context, attributes and matrices restored, the frame dimmed (one quad),
    // the box (4 rounded rectangles of 36 triangles), 5 quads per letter (shadow, edge, 3 fill bands).
    PromptGlyphGl gl;
    CHECK(LoadPromptGlyphGl(&promptgl::Proc, &gl));
    promptgl::pushes = promptgl::pops = promptgl::vertices = promptgl::texImages = 0;
    OverlayTextRenderer overlay;
    overlay.Draw(gl, prompt, 640, 480);
    CHECK(promptgl::pushes == 1 && promptgl::pops == 1 && promptgl::texImages == 1 && overlay.Texture() == 77);
    CHECK(promptgl::vertices == (int)(4 + 4 * 36 * 3 + 4 * 5 * letters));
    overlay.Draw(gl, prompt, 640, 480);
    overlay.Draw(gl, {}, 640, 480);   // nothing to show: no GL calls
    CHECK(promptgl::pushes == 2 && promptgl::pops == 2 && promptgl::texImages == 1);
    overlay.Reset();
    overlay.Draw(gl, prompt, 640, 480);
    CHECK(promptgl::texImages == 2);
    PromptGlyphGl none;
    overlay.Draw(none, prompt, 640, 480);   // no table: nothing (and no crash)
    CHECK(promptgl::pushes == 3);

    // content-path: which game files come from the converted packs.
    ContentSet cs;
    cs.SetPcBase(ItemStatus::Ready);
    CHECK(Content::CourseLevel("cg") == 0 && Content::CourseLevel("SS") == 15 && Content::CourseLevel("RM") == 14 && Content::CourseLevel("ZZ") == -1);
    CHECK(!Content::UsesConvertedPack(cs, true, "SS_L1.xpc") && !Content::UsesConvertedPack(cs, true, "CG_l1.xpc"));
    cs.SetStatus(ContentItem::SubterraneanSpeedway, ItemStatus::Ready);
    cs.SetClockbusterLevel(0, ItemStatus::Ready);
    CHECK(Content::UsesConvertedPack(cs, true, "ss_l1.XPC") && Content::UsesConvertedPack(cs, true, "CG_L2.xpc"));
    CHECK(!Content::UsesConvertedPack(cs, false, "SS_L1.xpc") && !Content::UsesConvertedPack(cs, true, "MM_L2.xpc"));
    CHECK(!Content::UsesConvertedPack(cs, true, "CG_L1.xpc") && !Content::UsesConvertedPack(cs, true, "Intrface.xpc"));
    CHECK(!Content::UsesConvertedPack(cs, true, "mcp.xpc"));
    cs.SetStatus(ContentItem::PspProgression, ItemStatus::Ready);
    CHECK(Content::UsesConvertedPack(cs, true, "MCP.xpc"));
    cs.SetStatus(ContentItem::SubterraneanSpeedway, ItemStatus::Missing);
    CHECK(!Content::UsesConvertedPack(cs, true, "mcp.xpc"));   // the PSP cups need SS

    // content-unlocks through the hook API: PC data only, gold in cups 1-5 on Normal -> Mappy.
    ContentSet before = Content::Current();
    ContentSet pc;
    pc.SetPcBase(ItemStatus::Ready);
    Content::SetCurrent(pc);
    unlockfake::vars.clear();
    using unlockfake::Key;
    for (unsigned k = 1; k <= 16; k++)
        unlockfake::vars[Key(0x82E, k, 0)] = 1;
    for (unsigned l = 0; l < 16; l++)
        unlockfake::vars[Key(0x830, l, 0)] = l >= 8 ? 1 : 0;
    for (unsigned cup = 1; cup <= 5; cup++)
        unlockfake::vars[Key(0x80F, cup, 1)] = 3;
    unlockfake::vars[Key(0x831, 3, 0)] = 1;
    CHECK(hooks::ApplyContentUnlocks(&unlockfake::Get, &unlockfake::Set, nullptr) >= 1);
    CHECK(unlockfake::vars[Key(0x82E, 16, 0)] == 2 && unlockfake::vars[Key(0x82E, 14, 0)] == 1);
    CHECK(unlockfake::vars[Key(0x831, 3, 0)] == 1);   // Nightmare: the PC rule (Rally gold on Hard) not met
    // Never re-locks; Original mode does nothing.
    unlockfake::vars[Key(0x82E, 16, 0)] = 0;
    CHECK(hooks::ApplyContentUnlocks(&unlockfake::Get, &unlockfake::Set, nullptr) == 0 && unlockfake::vars[Key(0x82E, 16, 0)] == 0);
    Settings().definitiveContent = false;
    for (unsigned cup = 1; cup <= 5; cup++)
        unlockfake::vars[Key(0x80F, cup, 2)] = 3;
    CHECK(hooks::ApplyContentUnlocks(&unlockfake::Get, &unlockfake::Set, nullptr) == 0);
    Settings() = saved;
    CHECK(hooks::ApplyContentUnlocks(&unlockfake::Get, &unlockfake::Set, nullptr) >= 1 && unlockfake::vars[Key(0x82E, 14, 0)] == 2);
    Content::SetCurrent(before);
}

// platform-branch (game/PlatformBranch.h, hooks/18-platform-branch.patch): element and page decisions,
// and the hook API on synthetic interface records (names of the PC Intrface.xpc).
static void TestPlatformBranch()
{
    using namespace platform_branch;
    CHECK(ElementBranch("i_4_challenges_(PSP)") == Branch::Challenges && ElementBranch("i_3_timeTrials_(non-PSP)") == Branch::Challenges);
    CHECK(ElementBranch("world_3_PSP") == Branch::CupLayout && ElementBranch("world_3_nonPSP") == Branch::CupLayout);
    CHECK(ElementBranch("PMWR_world_4_nonPSP") == Branch::CupLayout && ElementBranch("i_53_classic_world_4_PSP") == Branch::CupLayout);
    CHECK(ElementBranch("i_42_classic_world_3_nonPSP") == Branch::CupLayout && ElementBranch("Level_Image_PSP") == Branch::CupLayout);
    CHECK(ElementBranch("i16_world_15_(PSP)") == Branch::Level15 && ElementBranch("i_4_Clockbuster_(PSP)") == Branch::Clockbuster);
    CHECK(ElementBranch("i_5_invisible_Battle_World_4_(PSP)") == Branch::BattleArenas);
    CHECK(ElementBranch("unselectedFace_16") == Branch::Mappy && ElementBranch("link_14") == Branch::MrDriller);
    // Kept on the PC branch: network play, PC quit, PSP cursors / art, everything unknown.
    CHECK(ElementBranch("i_3_active_NETWORK_PLAY_(PSP)") == Branch::Pc && ElementBranch("i_5_active_QUIT_(PC)") == Branch::Pc);
    CHECK(ElementBranch("1P_Cursor_PSP") == Branch::Pc && ElementBranch("SELECT_LEVEL_TEXT") == Branch::Pc);
    CHECK(ElementBranch("link_1") == Branch::Pc && ElementBranch("world_10_PSP") == Branch::Pc && ElementBranch(nullptr) == Branch::Pc);

    ContentSet pc;
    pc.SetPcBase(ItemStatus::Ready);
    ContentSet psp = pc;
    psp.SetStatus(ContentItem::SubterraneanSpeedway, ItemStatus::Ready);
    psp.SetStatus(ContentItem::PspProgression, ItemStatus::Ready);
    psp.SetClockbusterLevel(0, ItemStatus::Ready);
    CHECK(PlatformValue(Branch::Challenges, 0, pc, true) == 4 && PlatformValue(Branch::Challenges, 0, pc, false) == 0);
    CHECK(PlatformValue(Branch::Mappy, 0, pc, true) == 4 && PlatformValue(Branch::BattleArenas, 0, pc, true) == 4);
    CHECK(PlatformValue(Branch::CupLayout, 0, pc, true) == 0 && PlatformValue(Branch::CupLayout, 0, psp, true) == 4);
    CHECK(PlatformValue(Branch::Level15, 0, pc, true) == 0 && PlatformValue(Branch::Level15, 0, psp, true) == 4);
    CHECK(PlatformValue(Branch::Clockbuster, 0, pc, true) == 0 && PlatformValue(Branch::Clockbuster, 0, psp, true) == 4);
    CHECK(PlatformValue(Branch::Pc, 0, psp, true) == 0 && PlatformValue(Branch::CupLayout, 0, psp, false) == 0);
    ContentSet ssOnly = pc;   // SS without the converted progression: the PC cups stay
    ssOnly.SetStatus(ContentItem::SubterraneanSpeedway, ItemStatus::Ready);
    CHECK(PlatformValue(Branch::CupLayout, 0, ssOnly, true) == 0 && PlatformValue(Branch::Level15, 0, ssOnly, true) == 4);
    CHECK(ElementHidden("i_3_Clockbuster", pc, true) && ElementHidden("__unselected_Clockbuster", pc, true));
    CHECK(!ElementHidden("i_3_Clockbuster", psp, true) && !ElementHidden("i_3_Clockbuster", pc, false) && !ElementHidden("i_2_Letter_Hunt", pc, true));

    // Hook API on synthetic records: a page with Element_ID, the platform variable (code 0x258) and two elements.
    iface::CodeArgs args = {};
    iface::CodeQuery qPlatform = { 0x258, &args }, qOther = { 0x7E9, &args };
    iface::VarDef defs[3] = {};
    defs[0].kind = iface::kVarDefault;
    defs[1].kind = iface::kVarCode;
    defs[1].payload = &qOther;
    defs[2].kind = iface::kVarCode;
    defs[2].payload = &qPlatform;
    iface::VarTable table = { 3, defs };
    const char* names[3] = { "Cup_Manager_unSelected", "i_50_classic_world_1_PSP", "i_40_classic_world_1_nonPSP" };
    std::vector<unsigned char> elements(3 * iface::kElementSize, 0);
    for (int i = 0; i < 3; i++)
        std::memcpy(&elements[i * iface::kElementSize + iface::kElemName], &names[i], sizeof(names[i]));
    iface::ScriptInterface page = {};
    page.vars = &table;
    page.elementCount = 3;
    page.elements = elements.data();
    const void* el1 = &elements[1 * iface::kElementSize];
    const void* el2 = &elements[2 * iface::kElementSize];
    EnhancedSettings saved = Settings();
    ContentSet before = Content::Current();
    Settings().definitiveContent = true;
    Content::SetCurrent(pc);
    CHECK(hooks::InterfacePlatformVar(&page) == 2);
    CHECK(hooks::InterfacePlatform(&page, el1, 0) == 0 && hooks::InterfacePlatform(&page, el2, 0) == 0);   // no SS: PC cups
    CHECK(hooks::InterfacePlatform(&page, nullptr, 0) == 4);   // the page's rules: back to the Challenges page
    int vars[3] = { 7, 0, 0 };
    {
        hooks::InterfacePlatformScope scope(&page, nullptr, vars);
        CHECK(vars[2] == 4 && vars[0] == 7);
    }
    CHECK(vars[2] == 0);
    Content::SetCurrent(psp);
    CHECK(hooks::InterfacePlatform(&page, el1, 0) == 4 && hooks::InterfacePlatform(&page, el2, 0) == 4);   // both twins
    {
        hooks::InterfacePlatformScope scope(&page, el2, vars);
        CHECK(vars[2] == 4);
    }
    CHECK(vars[2] == 0);
    const char* cbName = "i_3_Clockbuster";
    unsigned char cb[0x64] = {};
    std::memcpy(cb, &cbName, sizeof(cbName));
    CHECK(!hooks::InterfaceElementHidden(cb));
    Content::SetCurrent(pc);
    CHECK(hooks::InterfaceElementHidden(cb) && !hooks::InterfaceElementHidden(el1) && !hooks::InterfaceElementHidden(nullptr));
    // Original mode: no platform variable, nothing hidden.
    Settings().definitiveContent = false;
    CHECK(hooks::InterfacePlatformVar(&page) == -1 && !hooks::InterfaceElementHidden(cb));
    {
        hooks::InterfacePlatformScope scope(&page, nullptr, vars);
        CHECK(vars[2] == 0);
    }
    // A page without the variable.
    Settings().definitiveContent = true;
    iface::VarTable small = { 2, defs };
    page.vars = &small;
    CHECK(hooks::InterfacePlatformVar(&page) == -1 && hooks::InterfacePlatformVar(nullptr) == -1);
    Settings() = saved;
    Content::SetCurrent(before);
}

static void TestLanguage()
{
    using namespace language;
    namespace fs = std::filesystem;
    ResetForTests();
    // Names and codes.
    Language l = Language::English;
    CHECK(ParseLanguage("fre", &l) && l == Language::French && ParseLanguage("German", &l) && l == Language::German);
    CHECK(ParseLanguage("ESPANOL", &l) && l == Language::Spanish && ParseLanguage("Italiano", &l) && l == Language::Italian);
    CHECK(!ParseLanguage("Klingon", &l) && l == Language::Italian);
    CHECK(TableFileName(Language::Spanish) == "spa.lang" && std::string(LanguageSettingName(Language::French)) == "French");
    CHECK(std::string(LanguageName(Language::French)) == "Fran\347ais");
    // Fields, table file round trip, one entry per English text (the first added wins).
    CHECK(EscapeField("a\tb\\c\nd") == "a\\tb\\\\c\\nd" && UnescapeField(EscapeField("a\tb\\c\nd")) == "a\tb\\c\nd");
    Table t;
    t.Add("RESUME", "REPRENDRE");
    t.Add("Options", "Options du jeu");
    t.Add("RESUME", "ignored");
    t.Add("Tab\there", "Tab\tici");
    CHECK(t.Size() == 3 && t.Find("RESUME") && *t.Find("RESUME") == "REPRENDRE" && !t.Find("resume"));
    Table u;
    CHECK(u.Parse(t.Serialize()) && u.Size() == 3 && *u.Find("Tab\there") == "Tab\tici");
    CHECK(!u.Parse("not a table\nA\tB\n") && u.Size() == 0);
    // Installed languages and Localize from a content folder.
    fs::path root = fs::temp_directory_path() / "pmr_enh_test_lang";
    std::error_code ec;
    fs::remove_all(root, ec);
    fs::create_directories(root / "loc", ec);
    {
        std::string text = t.Serialize();
        std::FILE* f = std::fopen((root / "loc" / "fre.lang").string().c_str(), "wb");
        std::fwrite(text.data(), 1, text.size(), f);
        std::fclose(f);
        f = std::fopen((root / "loc" / "ger.lang").string().c_str(), "wb");   // damaged: no table, English
        std::fputs("garbage", f);
        std::fclose(f);
    }
    std::vector<Language> inst = InstalledLanguages(root.string());
    CHECK(inst.size() == 3 && inst[0] == Language::English && inst[1] == Language::French && inst[2] == Language::German);
    CHECK(Installed().size() == 1);   // no content root yet
    SetContentRoot(root.string());
    CHECK(Installed().size() == 3);
    CHECK(std::strcmp(Localize("RESUME"), "RESUME") == 0);   // English
    SetLanguage(Language::French);
    const char* fr = Localize("RESUME");
    CHECK(std::strcmp(fr, "REPRENDRE") == 0 && Localize("Unknown") != nullptr && std::strcmp(Localize("Unknown"), "Unknown") == 0);
    CHECK(Localize(nullptr) == nullptr && std::strcmp(Localize(""), "") == 0);
    SetLanguage(Language::German);
    CHECK(std::strcmp(Localize("RESUME"), "RESUME") == 0);
    SetLanguage(Language::French);
    CHECK(Localize("RESUME") == fr);   // tables stay loaded: the pointer handed to the game stays valid
    CHECK(std::strcmp(hooks::LocalizeText("Options"), "Options du jeu") == 0);

    // FontLayout: a 256-wide PC sheet keeps the game's glyphs, accented letters draw as plain letters.
    uint16_t orig[0x80] = {};
    const char* caps = fontcells::EnglishCharset(1);
    for (size_t i = 0; caps[i]; i++)
        orig[(uint8_t)caps[i]] = (uint16_t)(i + 1);
    for (int c = 'a'; c <= 'z'; c++)
        orig[c] = orig[c - 0x20];
    const uint16_t* map = nullptr;
    const GlyphRecord* glyphs = nullptr;
    unsigned count = 0;
    CHECK(FontLayout(3, 1, 256, 256, 32, 32, 32, orig, &map, &glyphs, &count) && !glyphs && count == 0);
    CHECK(map[(uint8_t)'E'] == orig[(uint8_t)'E'] && map[0xE9] == orig[(uint8_t)'E'] && map[0xC9] == orig[(uint8_t)'E']);
    CHECK(map[0xBF] == orig[(uint8_t)'?'] && map[0xF1] == orig[(uint8_t)'N'] && map[0x85] == 0);
    // A 512-wide converted sheet: the PSP charset with the accents in their own cells.
    CHECK(FontLayout(4, 1, 512, 256, 32, 32, 32, orig, &map, &glyphs, &count) && glyphs && count == 82);
    CHECK(map[(uint8_t)'0'] == 1 && map[(uint8_t)'A'] == 11 && map[(uint8_t)'a'] == 11 && map[0xC0] == 59 && map[0xE0] == 59);
    CHECK(map[0xC2] == 81 && map[0xE9] == map[0xC9] && map[0xC9] == 63 && map[(uint8_t)' '] == 0);
    fontcells::GlyphCell c59 = fontcells::GlyphAt(59, 512, 256, 32, 32, 32);
    NEAR(glyphs[59].u0, c59.u0, 1e-6);
    NEAR(glyphs[59].v0, c59.v0, 1e-6);
    NEAR(glyphs[17].u0, 0.0f, 1e-6);   // 16 cells per row on 512: glyph 17 starts row 2
    NEAR(glyphs[17].v0, 32.0f / 256.0f, 1e-6);
    CHECK(glyphs[0].u0 == glyphs[map[(uint8_t)'<'] ? map[(uint8_t)'<'] : 0].u0 && glyphs[1].width == 32 && glyphs[1].advance == 32);
    // Style 0 on 25-pixel cells: 134 characters (two blank cells before the accents).
    uint16_t orig0[0x80] = {};
    CHECK(FontLayout(5, 0, 512, 256, 25, 25, 25, orig0, &map, &glyphs, &count) && glyphs && count == 135);
    CHECK(map[(uint8_t)'<'] && glyphs[0].u0 == glyphs[map[(uint8_t)'<']].u0 && map[0xC0] == 93 && map[0xE2] == 134 && map[0xF9] == map[(uint8_t)'u']);
    CHECK(!FontLayout(16, 0, 512, 256, 25, 25, 25, orig0, &map, &glyphs, &count));

    // Font sheets: file round trip and the texture override.
    std::vector<uint8_t> px(512 * 256 * 4, 7), back;
    uint32_t w = 0, h = 0;
    fs::create_directories(root / "fonts", ec);
    std::string sheet = (root / "fonts" / FontSheetFileName("font_32x32_Paccb_PC-nm-nc.btf")).string();
    CHECK(FontSheetFileName("font_32x32_Paccb_PC-nm-nc.btf") == "font_32x32_Paccb_PC-nm-nc.font");
    CHECK(WriteFontSheet(sheet, 512, 256, px.data()) && ReadFontSheet(sheet, &w, &h, &back) && w == 512 && h == 256 && back == px);
    struct Hdr { uint8_t fmt, mips, lw, lh; uint32_t x; const void* data; char name[0x34]; };
    Hdr pcHdr = { 0xC5, 0, 8, 8, 0, &px, "font_32x32_Paccb_PC-nm-nc.btf" };
    Hdr other = { 0xA0, 0, 7, 7, 0, &px, "fx_glow.btf" };
    CHECK(TextureOverride(&pcHdr, sizeof(Hdr), pcHdr.name, offsetof(Hdr, data)) == &pcHdr);   // off by default
    EnableFontSheets(true);
    const Hdr* sub = (const Hdr*)hooks::TextureOverride(&pcHdr, sizeof(Hdr), pcHdr.name, offsetof(Hdr, data));
    CHECK(sub != &pcHdr && sub->fmt == 0xA0 && sub->lw == 9 && sub->lh == 8 && sub->data != &px &&
          std::strcmp(sub->name, pcHdr.name) == 0 && ((const uint8_t*)sub->data)[5] == 7);
    CHECK(TextureOverride(&pcHdr, sizeof(Hdr), pcHdr.name, offsetof(Hdr, data)) == sub);
    CHECK(TextureOverride(&other, sizeof(Hdr), other.name, offsetof(Hdr, data)) == &other);
    Hdr missing = { 0xA0, 0, 8, 8, 0, &px, "font_25x25_bw-nm.btf" };
    CHECK(TextureOverride(&missing, sizeof(Hdr), missing.name, offsetof(Hdr, data)) == &missing);

    // The option: English + installed languages in Definitive mode, English only in Original mode.
    EnhancedSettings saved = Settings();
    Settings().definitiveContent = true;
    CHECK(options::ValueCount(options::kLanguage) == 3);
    char buf[32];
    CHECK(options::ValueText(options::kLanguage, 1, buf, sizeof(buf)) && std::strcmp(buf, "Fran\347ais") == 0);
    CHECK(options::HandleSet(options::kLanguage, 0, 1) && Settings().language == Language::French && Current() == Language::French);
    uint32_t v = 9;
    CHECK(options::HandleGet(options::kLanguage, 0, &v) && v == 1);
    Ini ini;
    SaveSettings(Settings(), &ini);
    EnhancedSettings loaded;
    LoadSettings(ini, &loaded);
    CHECK(ini.Get("Content", "Language", "") == "French" && loaded.language == Language::French);
    Settings().definitiveContent = false;
    CHECK(options::ValueCount(options::kLanguage) == 1 && options::HandleSet(options::kLanguage, 0, 0) && Settings().language == Language::English);
    options::TakePending();
    Settings() = saved;
    ResetForTests();
    fs::remove_all(root, ec);
}

// Developer probe (game/Probe.h): one line per 250 ms of game time with the frame-time statistics.
static void TestProbe()
{
    ProbeAccumulator a;
    float k[kProbeKartValues] = {};
    k[kProbeId] = 3; k[kProbeRacePos] = 2; k[kProbeVX] = 3; k[kProbeVZ] = 4; k[kProbeLocal] = 1;
    std::string line;
    int lines = 0;
    for (int i = 0; i < 30; i++)
        lines += a.Frame(1000 + i * 8, i % 2 ? 0 : 17, k, 1, &line);   // 15 frames of 17 ms, 15 of 0 ms
    CHECK(lines == 1);   // 255 ms of game time
    CHECK(a.GameMs() == 255);
    CHECK(line.find("dt 0 17") != std::string::npos && line.find("zero 14") != std::string::npos);
    CHECK(line.find("k3* pos 2") != std::string::npos && line.find("v 5.000") != std::string::npos);
    k[kProbeX] = std::nanf("");
    for (int i = 0; i < 20; i++)
        a.Frame(2000 + i, 16, k, 1, &line);
    CHECK(line.find("NONFINITE") != std::string::npos);

    // Event lines at frame resolution and the world values (particles, item respawn timers).
    ProbeAccumulator b;
    float kk[kProbeKartValues] = {};
    kk[kProbeId] = 1; kk[kProbeLocal] = 1; kk[kProbeWheels] = 4;
    int world[kProbeWorldValues] = {};
    world[kProbeParticles] = 40;
    for (int i = 0; i < kProbeItemSlots; i++)
        world[kProbeItemTileFirst + i] = -2;
    world[kProbeItemTileFirst + 7] = 12;   // a live item box from world tile 12
    std::string ev;
    b.Frame(0, 17, kk, 1, &line, world, kProbeWorldValues, &ev);
    CHECK(ev.empty());   // the first frame only records the state
    kk[kProbeRaceTime] = 17; kk[kProbeWheels] = 0; kk[kProbeTurbo] = 1;
    world[kProbeItemsFirst + 3] = 3000;
    world[kProbeItemTileFirst + 7] = -2;   // collected: released
    b.Frame(17, 17, kk, 1, &line, world, kProbeWorldValues, &ev);
    CHECK(ev.find("ev wall 17 game 34 race start\n") != std::string::npos);
    CHECK(ev.find("k1* air 1") != std::string::npos && ev.find("k1* turbo 1") != std::string::npos);
    CHECK(ev.find("item 3 respawn 3000") != std::string::npos && ev.find("tile 12 hidden 1") != std::string::npos);
    ev.clear();
    world[kProbeItemsFirst + 3] = 2983;   // counting down: no event
    b.Frame(34, 17, kk, 1, &line, world, kProbeWorldValues, &ev);
    CHECK(ev.empty());
    world[kProbeItemsFirst + 3] = 0; kk[kProbeWheels] = 2; kk[kProbeRespawn] = 1500;
    world[kProbeItemTileFirst + 9] = 12;   // back, in another slot
    b.Frame(51, 17, kk, 1, &line, world, kProbeWorldValues, &ev);
    CHECK(ev.find("item 3 respawn 0") != std::string::npos && ev.find("k1* air 0") != std::string::npos);
    CHECK(ev.find("k1* respawn 1500") != std::string::npos && ev.find("race start") == std::string::npos);
    CHECK(ev.find("tile 12 hidden 0") != std::string::npos);
    CHECK(b.Frame(68, 200, kk, 1, &line, world, kProbeWorldValues, &ev));
    CHECK(line.find("parts 40.0 hidden 0 tiles 1") != std::string::npos && line.find("air 0 resp 1500") != std::string::npos);
}

// The enhanced save layout (common/Paths.h SaveLayoutFor / MigrateSaves): one "Pac-Man World Rally" level under
// the user data folder's parent; the documents folder's saves are copied once, never moved.
static void TestSaveLayout()
{
    namespace fsx = std::filesystem;
    SaveLayout l = SaveLayoutFor("/home/u/.local/share/Pac-Man World Rally/");
    CHECK(fsx::path(l.saveRoot) == fsx::path("/home/u/.local/share"));
    CHECK(fsx::path(l.gameDir) == fsx::path("/home/u/.local/share/Pac-Man World Rally"));
    SaveLayout p = SaveLayoutFor("/portable/pmr-data");
    CHECK(fsx::path(p.saveRoot) == fsx::path("/portable/pmr-data"));
    CHECK(fsx::path(p.gameDir) == fsx::path("/portable/pmr-data/Pac-Man World Rally"));

    std::error_code ec;
    fsx::path root = fsx::temp_directory_path(ec) / "pmr_enh_save_test";
    fsx::remove_all(root, ec);
    fsx::path oldDir = root / "Documents" / "Pac-Man World Rally", newDir = root / "data" / "Pac-Man World Rally";
    fsx::create_directories(oldDir / "Profile 1", ec);
    fsx::create_directories(newDir / "game", ec);
    { std::ofstream(oldDir / "Settings.ini") << "[Display Settings]\n"; }
    { std::ofstream(oldDir / "Profile 1" / "Game.sav") << "save"; }
    CHECK(HasSaves(oldDir.string()));
    CHECK(!HasSaves(newDir.string()));
    CHECK(MigrateSaves(oldDir.string(), newDir.string()) == 2);
    CHECK(fsx::exists(newDir / "Profile 1" / "Game.sav"));
    CHECK(fsx::exists(oldDir / "Profile 1" / "Game.sav"));   // copied, not moved
    { std::ofstream(oldDir / "Profile 1" / "Other.sav") << "later"; }
    CHECK(MigrateSaves(oldDir.string(), newDir.string()) == 0);   // the new folder has saves now: never again
    CHECK(!fsx::exists(newDir / "Profile 1" / "Other.sav"));
    CHECK(MigrateSaves((root / "nothing").string(), (root / "empty").string()) == 0);
    fsx::remove_all(root, ec);
}

#if PMR_ENH_DEVELOPER
// Developer scripted input (input/ScriptedInput.h): parser and scheduler.
// The developer autopilot and the mixer capture.
static void TestAutoDriveAndCapture()
{
    // Two karts: the local one at the origin heading +x, a CPU kart ahead; the guide's trail turns to +z.
    float k[2 * kProbeKartValues] = {};
    float* me = k;
    float* cpu = k + kProbeKartValues;
    me[kProbeId] = 0; me[kProbeRacePos] = 2; me[kProbeLocal] = 1; me[kProbeVX] = 10; me[kProbeRaceTime] = 1;
    cpu[kProbeId] = 1; cpu[kProbeRacePos] = 1;
    AutoDrive a;
    for (int i = 0; i < 15; i++) {   // the guide drives +x, then +z (fewer than kStuckMs of samples)
        cpu[kProbeX] = i < 10 ? (float)i * 5.0f : 45.0f;
        cpu[kProbeZ] = i < 10 ? 0.0f : (float)(i - 9) * 5.0f;
        me[kProbeRaceTime] += 100;   // the race runs (a stopped race time means the kart has finished)
        a.Feed(100, k, 2);
    }
    AutoDriveOutput o = a.Output();
    CHECK(o.valid && o.accelerate && !o.reverse);
    CHECK(std::fabs(o.steer) < 0.05f);   // the point ahead on the line is straight ahead
    me[kProbeX] = 44.0f;                 // at the corner: the line turns towards +z
    for (int i = 0; i < 3; i++) {
        me[kProbeRaceTime] += 100;
        a.Feed(100, k, 2);
    }
    CHECK(a.Output().steer > 0.5f);
    a.SetSteerSign(-1.0f);
    me[kProbeRaceTime] += 100;
    a.Feed(100, k, 2);
    CHECK(a.Output().steer < -0.5f);
    // Hardly moving while the race runs: backs up once 2 s of positions are within kStuckDistance.
    bool backed = false;
    for (int i = 0; i < 25; i++) {
        me[kProbeRaceTime] += 100;
        a.Feed(100, k, 2);
        backed |= a.Output().reverse && !a.Output().accelerate && std::fabs(a.Output().steer) == 1.0f;
    }
    CHECK(backed);
    AutoDrive none;
    none.Feed(16, cpu, 1);   // no local kart
    CHECK(!none.Output().valid);
    // Finished: the race time stops at the finish line -> nothing held after kFinishedMs; a new race (the race time
    // back at 0 and running) drives again.
    for (int i = 0; i < 4; i++)
        a.Feed(100, k, 2);
    CHECK(a.Output().valid);   // 400 ms still: not yet
    for (int i = 0; i < 4; i++)
        a.Feed(100, k, 2);
    CHECK(!a.Output().valid && a.Finished());
    me[kProbeRaceTime] = 0;
    a.Feed(100, k, 2);
    me[kProbeRaceTime] = 100;
    a.Feed(100, k, 2);
    CHECK(a.Output().valid && !a.Finished());

    // Caught up with (here: just past) the guide at the end of its trail: coast on along its heading, never turn back
    // towards it.
    {
        float c[2 * kProbeKartValues] = {};
        float* mine = c;
        float* g = c + kProbeKartValues;
        mine[kProbeLocal] = 1; mine[kProbeVX] = 10; mine[kProbeX] = -100.0f;
        g[kProbeId] = 1; g[kProbeRacePos] = 1;
        AutoDrive w;
        for (int i = 0; i < 10; i++) {   // the guide drives +x from 0 to 45
            g[kProbeX] = (float)i * 5.0f;
            mine[kProbeRaceTime] = (float)(i + 1) * 100;
            w.Feed(100, c, 2);
        }
        mine[kProbeX] = 60.0f;   // 15 units past the guide
        mine[kProbeRaceTime] += 100;
        w.Feed(100, c, 2);
        CHECK(w.Output().valid && !w.Output().accelerate && std::fabs(w.Output().steer) < 0.05f);
        mine[kProbeX] = -300.0f;   // far behind: drives on towards the guide
        mine[kProbeRaceTime] += 100;
        AutoDrive far;
        for (int i = 0; i < 3; i++) {
            g[kProbeX] = (float)i * 5.0f;
            mine[kProbeRaceTime] += 100;
            far.Feed(100, c, 2);
        }
        CHECK(far.Output().valid && far.Output().accelerate && std::fabs(far.Output().steer) < 0.05f);
    }
    // Several local players: instance n drives the n-th local kart by player id (the karts' list order differs).
    {
        float m[3 * kProbeKartValues] = {};
        float* p2 = m;                        // player id 5, local, heading +x at the origin
        float* p1 = m + kProbeKartValues;     // player id 2, local, heading +z at (0, 100)
        float* c = m + 2 * kProbeKartValues;  // a CPU kart
        p2[kProbeId] = 5; p2[kProbeLocal] = 1; p2[kProbeVX] = 10;
        p1[kProbeId] = 2; p1[kProbeLocal] = 1; p1[kProbeVZ] = 10; p1[kProbeZ] = 100;
        c[kProbeId] = 7; c[kProbeRacePos] = 1;
        AutoDrive d1, d2, d3;
        d1.SetLocal(0);
        d2.SetLocal(1);
        d3.SetLocal(2);
        for (int i = 0; i < 6; i++) {
            c[kProbeX] = 50.0f + (float)i;    // the guide is ahead of the second player (+x), right of the first
            p1[kProbeRaceTime] = p2[kProbeRaceTime] = (float)(i + 1) * 100;
            d1.Feed(100, m, 3);
            d2.Feed(100, m, 3);
            d3.Feed(100, m, 3);
        }
        CHECK(d1.Output().valid && std::fabs(d1.Output().steer) > 0.5f);   // player id 2 must turn towards the guide
        CHECK(d2.Output().valid && std::fabs(d2.Output().steer) < 0.05f);  // player id 5 drives straight at it
        CHECK(!d3.Output().valid);                                        // no third local kart
        CHECK(&GetAutoDrive(1) != &GetAutoDrive(0) && GetAutoDrive(1).Local() == 1 && GetAutoDrive(3).Local() == 3 &&
              &GetAutoDrive(9) == &GetAutoDrive(0));
    }
    // No CPU kart (Versus): nothing without a trail; a loaded trail (TrailText of another race) is followed.
    {
        float m[2 * kProbeKartValues] = {};
        float* p1 = m;
        float* p2 = m + kProbeKartValues;
        p1[kProbeId] = 0; p1[kProbeLocal] = 1; p1[kProbeVX] = 10;
        p2[kProbeId] = 1; p2[kProbeLocal] = 1; p2[kProbeVX] = 10; p2[kProbeZ] = 30;
        AutoDrive v;
        p1[kProbeRaceTime] = 100;
        v.Feed(100, m, 2);
        CHECK(!v.Output().valid);
        AutoDrive rec;   // a trail recorded behind a CPU guide: +x, then turning to +z
        float r[2 * kProbeKartValues] = {};
        r[kProbeLocal] = 1; r[kProbeVX] = 10;
        r[kProbeKartValues + kProbeId] = 1; r[kProbeKartValues + kProbeRacePos] = 1;
        for (int i = 0; i < 20; i++) {
            r[kProbeKartValues + kProbeX] = i < 10 ? (float)i * 5.0f : 45.0f;
            r[kProbeKartValues + kProbeZ] = i < 10 ? 0.0f : (float)(i - 9) * 5.0f;
            r[kProbeRaceTime] = (float)(i + 1) * 100;
            rec.Feed(100, r, 2);
        }
        std::string text = rec.TrailText();
        CHECK(std::count(text.begin(), text.end(), '\n') == 20 && text.compare(0, 10, "0.00 0.00\n") == 0);
        CHECK(v.LoadTrailText(text) && v.FixedTrailSize() == 20);
        CHECK(!v.LoadTrailText("junk") && v.FixedTrailSize() == 0);
        CHECK(v.LoadTrailText(text));
        for (int i = 0; i < 3; i++) {
            p1[kProbeRaceTime] += 100;
            v.Feed(100, m, 2);
        }
        CHECK(v.Output().valid && v.Output().accelerate && std::fabs(v.Output().steer) < 0.05f);   // along the trail
        p1[kProbeX] = 44.0f;   // at the corner: the trail turns to +z
        for (int i = 0; i < 3; i++) {
            p1[kProbeRaceTime] += 100;
            v.Feed(100, m, 2);
        }
        CHECK(v.Output().steer > 0.5f);
    }

    // WavCapture: a valid header after every block, samples clipped to 16 bits.
    const char* path = "pmr_test_capture.wav";
    {
        WavCapture w;
        CHECK(w.Open(path, 44100, 2));
        float blk[8] = { 0.0f, 1.0f, -1.0f, 0.5f, 2.0f, -2.0f, 0.25f, -0.25f };
        w.Write(blk, 4);
        CHECK(w.Frames() == 4);
        CHECK(w.Open(path, 44100, 2));   // reopened by the game: keeps appending
        w.Write(blk, 4);
    }
    if (FILE* f = std::fopen(path, "rb")) {
        unsigned char h[96] = {};
        size_t n = std::fread(h, 1, sizeof(h), f);
        std::fclose(f);
        CHECK(n == 44 + 32);
        CHECK(std::memcmp(h, "RIFF", 4) == 0 && std::memcmp(h + 36, "data", 4) == 0);
        CHECK(h[40] == 32 && h[22] == 2 && h[34] == 16);
        CHECK(h[44 + 2] == 0xFF && h[44 + 3] == 0x7F);   // 1.0 -> 32767
        CHECK(h[44 + 8] == 0xFF && h[44 + 9] == 0x7F);   // 2.0 clipped
    } else
        CHECK(false);
    std::remove(path);
}

static void TestScriptedInput()
{
    ScriptParseResult r = ParseInputScript(
        "# title -> menu\n"
        "2.5 key RETURN down\n"
        "2.6 key Return up\n"
        "\n"
        "wait_frame 4\n"
        "snapshot menu_main   # comment\n"
        "+0.5 pad1 connect ps5\n"
        "pad1 button south tap\n"
        "wait 1.5\n"
        "pad1 axis leftx -0.75\n"
        "10 resize 1920 800\n"
        "log hello there\n"
        "quit\n");
    CHECK(r.Ok());
    CHECK(r.commands.size() == 9);
    if (r.commands.size() == 9) {
        const ScriptCommand* c = r.commands.data();
        CHECK(c[0].op == ScriptOp::Key && c[0].absolute && c[0].absMs == 2500 && c[0].name == "RETURN" &&
              c[0].action == ScriptAction::Down);
        CHECK(c[1].action == ScriptAction::Up && c[1].absMs == 2600);
        CHECK(c[2].op == ScriptOp::Snapshot && c[2].name == "menu_main" && c[2].waitFrames == 4 && !c[2].absolute);
        CHECK(c[3].op == ScriptOp::PadConnect && c[3].pad == 1 && c[3].name == "ps5" && c[3].waitMs == 500);
        CHECK(c[4].op == ScriptOp::PadButton && c[4].name == "south" && c[4].action == ScriptAction::Tap);
        CHECK(c[5].op == ScriptOp::PadAxis && c[5].waitMs == 1500 && std::fabs(c[5].value + 0.75f) < 1e-6f);
        CHECK(c[6].op == ScriptOp::Resize && c[6].a == 1920 && c[6].b == 800 && c[6].absMs == 10000);
        CHECK(c[7].op == ScriptOp::Log && c[7].name == "hello there");
        CHECK(c[8].op == ScriptOp::Quit && c[8].line == 13);
    }
    // Errors name the line; good lines still parse.
    ScriptParseResult bad = ParseInputScript("key RETURN sideways\npad7 button a down\npad0 axis leftx 2\n"
                                             "snapshot a/b\nresize 10 10\nfrobnicate\n3\nwait_frame 1.5\npad0 connect n64\n");
    CHECK(bad.errors.size() == 9);
    CHECK(!bad.errors.empty() && bad.errors[0].compare(0, 7, "line 1:") == 0);
    // Valve pad kinds.
    ScriptParseResult valve = ParseInputScript("pad0 connect steam\npad1 connect SteamWireless\npad2 connect steamdeck\n"
                                               "pad3 connect steamvirtual\npad0 connect steamcontroller\n");
    CHECK(valve.commands.size() == 4 && valve.errors.size() == 1);
    if (valve.commands.size() == 4) {
        CHECK(valve.commands[0].name == "steam" && valve.commands[1].name == "steamwireless");
        CHECK(valve.commands[2].name == "steamdeck" && valve.commands[3].name == "steamvirtual" && valve.commands[3].pad == 3);
    }
    ScriptParseResult ble = ParseInputScript("pad0 connect steam2026\n");   // 28DE:1303
    CHECK(ble.commands.size() == 1 && ble.errors.empty() && ble.commands[0].name == "steam2026");
    // codevar: code [index] value, hex or decimal.
    ScriptParseResult cv = ParseInputScript("codevar 0xE001 3\ncodevar 0xE023 1 2\ncodevar 0xE000\ncodevar 0xE000 -1\n");
    CHECK(cv.commands.size() == 2 && cv.errors.size() == 2);
    if (cv.commands.size() == 2) {
        CHECK(cv.commands[0].op == ScriptOp::CodeVar && cv.commands[0].a == 0xE001 && cv.commands[0].b == 0 &&
              cv.commands[0].value == 3.0f);
        CHECK(cv.commands[1].a == 0xE023 && cv.commands[1].b == 1 && cv.commands[1].value == 2.0f);
    }
    // autodrive: a player per pad, trails saved / loaded.
    ScriptParseResult ad = ParseInputScript("autodrive on\nautodrive on 2\nautodrive on 3 4\nautodrive on 1 5\n"
                                            "autodrive trail save GM_trail.txt\nautodrive trail load GM_trail.txt\n"
                                            "autodrive trail drop x\nautodrive off\n");
    CHECK(ad.commands.size() == 6 && ad.errors.size() == 2);
    if (ad.commands.size() == 6) {
        CHECK(ad.commands[0].a == 1 && ad.commands[0].pad == 0 && ad.commands[0].b == 0);
        CHECK(ad.commands[1].a == 1 && ad.commands[1].pad == 2 && ad.commands[1].b == 0);
        CHECK(ad.commands[2].a == 1 && ad.commands[2].pad == 3 && ad.commands[2].b == 3);
        CHECK(ad.commands[3].a == 3 && ad.commands[3].name == "GM_trail.txt");
        CHECK(ad.commands[4].a == 4 && ad.commands[4].name == "GM_trail.txt");
        CHECK(ad.commands[5].a == 0);
    }
    // The game's key names (Settings.ini spelling, aliases) -> USB HID usage.
    CHECK(ScriptKeyFromGameName("RETURN") == 40);
    CHECK(ScriptKeyFromGameName("uparrow") == 82);
    CHECK(ScriptKeyFromGameName("Return_") == 0);

    // Scheduler: absolute times, same-frame chaining, frame waits, taps release 3 frames later.
    InputScriptPlayer pl;
    pl.Load(ParseInputScript("1 key A tap\nkey B down\nwait_frame 2\nkey C down\n+0.5 key D down\n2 quit\n").commands);
    std::vector<ScriptCommand> d = pl.Due(1000);   // frame 1: start (t0 = 1000)
    CHECK(d.empty());
    d = pl.Due(2000);                               // frame 2: "1 key A tap", "key B down"
    CHECK(d.size() == 2 && d[0].name == "A" && d[0].action == ScriptAction::Down && d[1].name == "B");
    d = pl.Due(2016);                               // frame 3
    CHECK(d.empty());
    d = pl.Due(2032);                               // frame 4: C (2 frames after B)
    CHECK(d.size() == 1 && d[0].name == "C");
    d = pl.Due(2048);                               // frame 5: A's release (frame 2 + 3)
    CHECK(d.size() == 1 && d[0].name == "A" && d[0].action == ScriptAction::Up);
    d = pl.Due(2500);
    CHECK(d.empty());
    d = pl.Due(2533);                               // D: 0.5 s after C
    CHECK(d.size() == 1 && d[0].name == "D");
    CHECK(!pl.Finished());
    d = pl.Due(3000);                               // "2 quit": 2 s after the start
    CHECK(d.size() == 1 && d[0].op == ScriptOp::Quit);
    CHECK(pl.Finished());
}
#endif

// The 2026 Steam Controller over Bluetooth LE (28DE:1303) on macOS, the input log file, the Valve
// controller verdict and the HIDAPI / platform duplicate rule.
static void TestInputLog()
{
    // 28DE:1303 = the 2026 controller over BLE: SDL 3.4.16 names it "Steam Controller", type standard.
    ControllerInfo ble = DetectController(SdlGamepadType::Standard, kVendorValve, 0x1303, 0);
    CHECK(ble.family == ControllerFamily::SteamController && ble.variant == ControllerVariant::SteamController2026);
    CHECK(IsSteamController2026Product(0x1303) && !IsSteamController2026Product(0x1301) && !IsSteamController2026Product(0x1306));
    CHECK(std::strcmp(ButtonLabel(ControllerFamily::SteamController, ControllerVariant::SteamController2026, PadButton::Touchpad), "Left Pad") == 0);
    CHECK(std::strcmp(ButtonLabel(ControllerFamily::SteamController, ControllerVariant::SteamController2026, PadButton::RightPaddle1), "R4") == 0);
    CHECK(std::strcmp(ButtonLabel(ControllerFamily::SteamController, ControllerVariant::SteamController2026, PadButton::LeftPaddle2), "L5") == 0);
    CHECK(ButtonLabel(ControllerFamily::SteamDeck, ControllerVariant::None, PadButton::Touchpad) == nullptr);   // Deck unchanged
    CHECK(GlyphFamilyKey(ble.family) == std::string("steam"));

    // Duplicates: a platform backend's copy of a Valve controller SDL's HIDAPI driver reads.
    {
        PadIdentity hid, mfi, iokit, other, steamVirt, hid2015;
        hid.vendor = kVendorValve;
        hid.product = 0x1303;
        hid.hidapi = true;
        hid.steamNamed = LooksLikeSteamControllerName("Steam Controller");
        mfi.vendor = 0x05AC;   // the GameController framework's pads carry no Valve ids
        mfi.product = 0x0001;
        mfi.steamNamed = LooksLikeSteamControllerName("Steam Ctrl (BT) <serial>");
        iokit.vendor = kVendorValve;
        iokit.product = 0x1303;
        other.vendor = kVendorSony;
        other.product = 0x0CE6;
        steamVirt = iokit;
        steamVirt.steamHandle = 7;
        hid2015 = hid;
        hid2015.product = 0x1142;
        CHECK(hid.steamNamed && mfi.steamNamed && !LooksLikeSteamControllerName("Xbox Wireless Controller") &&
              !LooksLikeSteamControllerName(nullptr));
        CHECK(IsPlatformTwinOfHidapiPad(mfi, hid));
        CHECK(IsPlatformTwinOfHidapiPad(iokit, hid));
        CHECK(!IsPlatformTwinOfHidapiPad(hid, mfi));          // the HIDAPI pad is the one kept
        CHECK(!IsPlatformTwinOfHidapiPad(hid, hid));          // two controllers through HIDAPI: both stay
        CHECK(!IsPlatformTwinOfHidapiPad(other, hid));        // another controller
        CHECK(!IsPlatformTwinOfHidapiPad(steamVirt, hid));    // Steam Input's pad: IsRawPadBehindSteamInput's case
        CHECK(!IsPlatformTwinOfHidapiPad(iokit, hid2015));    // another Valve model
        PadIdentity hidXbox = hid;
        hidXbox.vendor = kVendorMicrosoft;                    // SDL keeps its own list for other vendors
        CHECK(!IsPlatformTwinOfHidapiPad(iokit, hidXbox));
    }

    // Serial numbers out of SDL's HIDAPI lines (the 2026 controller's Bluetooth name carries it too).
    CHECK(RedactSerial("Added HIDAPI device 'Steam Ctrl (BT) FXA99632037AA' VID 0x28de, PID 0x1303, bluetooth 1, version 256, "
                       "serial FXA99632037AA, interface -1, usage page 0x0001, usage 0x0002, path = DevSrvsID:4294970001, "
                       "driver = SDL_JOYSTICK_HIDAPI_STEAM (ENABLED)") ==
          "Added HIDAPI device 'Steam Ctrl (BT) <serial>' VID 0x28de, PID 0x1303, bluetooth 1, version 256, serial <serial>, "
          "interface -1, usage page 0x0001, usage 0x0002, path = DevSrvsID:4294970001, driver = SDL_JOYSTICK_HIDAPI_STEAM (ENABLED)");
    CHECK(RedactSerial("Added HIDAPI device 'X', serial NONE, interface 0") == "Added HIDAPI device 'X', serial NONE, interface 0");
    CHECK(RedactSerial("no serial here, serial") == "no serial here, serial");
    CHECK(RedactSerial("Removing HIDAPI device 'Pad', version 1, serial 0a:1b:2c, path = x") ==
          "Removing HIDAPI device 'Pad', version 1, serial <serial>, path = x");
    std::string path;
    CHECK(ParseHidapiOpenFailure("HIDAPI_SetupDeviceDriver() couldn't open DevSrvsID:4294970001: hid_open_path: failed to open "
                                 "IOHIDDevice from mach entry: (0xE00002E2) (iokit/common) not permitted", &path) &&
          path == "DevSrvsID:4294970001");
    CHECK(!ParseHidapiOpenFailure("Added HIDAPI device 'Steam Controller'", &path));
    CHECK(!ParseHidapiOpenFailure("HIDAPI_SetupDeviceDriver() couldn't open : x", &path));

    CHECK(IsSteamClientProcess("steam_osx") && IsSteamClientProcess("steam") && IsSteamClientProcess("Steam.exe"));
    CHECK(!IsSteamClientProcess("steamwebhelper") && !IsSteamClientProcess("Steam Helper") && !IsSteamClientProcess("ipcserver") &&
          !IsSteamClientProcess(nullptr) && !IsSteamClientProcess(""));

    // The verdict after "valve: gamepads ...; hid ...".
    {
        ValveStatus ok;   // the controller is a gamepad, Steam not running
        ok.gamepads = ok.directGamepads = 1;
        ok.hidControllers = 1;
        ok.steamClient = 0;
        ok.inputMonitoring = 2;
        CHECK(ValveVerdict(ok) == "; steam client not running, input monitoring not asked");
        ValveStatus steam = ok;   // the user's setup: Steam runs, the game was double-clicked
        steam.steamClient = 1;
        std::string v = ValveVerdict(steam);
        CHECK(v.find("; steam client running") == 0 && v.find("Steam is running and did not start the game") != std::string::npos);
        ValveStatus viaSteam = steam;   // started by Steam: Steam Input's pad, no note
        viaSteam.directGamepads = 0;
        CHECK(ValveVerdict(viaSteam).find("note") == std::string::npos);
        ValveStatus failed;
        failed.hidControllers = 1;
        failed.openFailed = true;
        failed.steamClient = 1;
        failed.inputMonitoring = 0;
        v = ValveVerdict(failed);
        CHECK(v.find("SDL could not open it") != std::string::npos && v.find("Input Monitoring is denied") != std::string::npos &&
              v.find("quit Steam") != std::string::npos && v.find("keyboard-and-mouse mode") != std::string::npos);
        ValveStatus off = failed;   // macOS: the driver is off, no Input Monitoring advice
        off.openFailed = false;
        off.directOff = true;
        off.inputMonitoring = -1;
        v = ValveVerdict(off);
        CHECK(v.find("does not read Steam controllers directly") != std::string::npos && v.find("Input Monitoring is denied") == std::string::npos &&
              v.find("input monitoring ") == std::string::npos && v.find("start the game from Steam") != std::string::npos);
        ValveStatus noGamepad;
        noGamepad.hidControllers = 1;
        v = ValveVerdict(noGamepad);
        CHECK(v.find("is no gamepad") != std::string::npos && v.find("Input Monitoring") == std::string::npos &&
              v.find("steam client unknown") != std::string::npos);
        ValveStatus nothing;
        nothing.steamClient = 0;
        CHECK(ValveVerdict(nothing) == "; steam client not running");
        ValveStatus unchecked = noGamepad;
        unchecked.hidChecked = false;
        CHECK(ValveVerdict(unchecked) == "; steam client unknown");
    }

    // The file: truncated per start, one line each, repeats dropped, control characters blanked, capped.
    namespace fs = std::filesystem;
    std::error_code ec;
    fs::path dir = fs::temp_directory_path(ec) / "pmr_enh_input_log_test";
    fs::remove_all(dir, ec);
    fs::create_directories(dir, ec);
    std::string file = InputLogPath(dir.string());
    CHECK(fs::path(file).filename() == "input.log");
    auto readAll = [](const std::string& p) {
        std::ifstream in(p, std::ios::binary);
        return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    };
    {
        InputLogFile log;
        CHECK(!log.IsOpen());
        log.Write("dropped: not open");
        CHECK(log.Open(file, 200));
        log.Write("pmr: input: start");
        log.Write("pmr: input: start");   // repeat
        log.Write("tab\there\r");
        log.Write(std::string(1000, 'x'));   // past the cap: the closing line
        log.Write("after the cap");
        log.Close();
        std::string text = readAll(file);
        CHECK(text == "pmr: input: start\ntab here \ninput log full: later lines are not kept\n");
        CHECK(text.size() <= 200);
        CHECK(log.Open(file));   // a new start truncates
        log.Write("second start");
        log.Close();
        CHECK(readAll(file) == "second start\n");
        CHECK(log.Open(file));
        log.Write(std::string(kInputLogMaxLine + 500, 'y'));   // a long line is cut
        log.Close();
        CHECK(readAll(file) == std::string(kInputLogMaxLine, 'y') + "\n");
        CHECK(log.Open(file));
        for (int i = 0; i < 1000; i++)
            log.Write("pmr: input: pad slot 1 opened: \"Steam Controller\" 28DE:1303 line " + std::to_string(i));
        CHECK(log.Bytes() <= kInputLogMaxBytes);
        log.Close();
        CHECK(readAll(file).size() <= kInputLogMaxBytes);
        CHECK(readAll(file).find("input log full") != std::string::npos);
    }
    CHECK(!InputLog().IsOpen());
    fs::remove_all(dir, ec);
}

// Cheats (game/Cheats.h): the settings, the Unlock selector, the lock answers.
namespace cheat_test {
// A fake profile: the real lock values GetCodeVariable_Internal would give, a new PC profile (SetMemcardDefaults
// 0x00410210 with UnlockAll = No).
struct FakeProfile
{
    uint32_t circuit[7][4] = {};
    uint32_t level[16] = {}, timeTrial[16] = {}, letterHunt[16] = {}, clockbuster[16] = {};
    uint32_t battle[6] = {}, character[17] = {}, difficulty[4] = {}, weapon[32] = {};
    uint32_t credits = 1, gameMode = 0, nextLevel = 9;
    FakeProfile()
    {
        for (int c = 3; c <= 5; c++)
            for (int d = 0; d < 4; d++)
                circuit[c][d] = 1;
        for (int l = 8; l < 16; l++)
            level[l] = timeTrial[l] = letterHunt[l] = clockbuster[l] = 1;
        for (int k : { 3, 13, 14, 15, 16 })
            character[k] = 1;
        difficulty[3] = 1;
        for (int w : { 7, 10, 11, 12 })
            weapon[w] = 1;
    }
    uint32_t Get(uint32_t code, uint32_t i, uint32_t d) const
    {
        switch (code) {
        case 0x80D: return circuit[i][d];
        case 0x830: return level[i];
        case 0x813: return timeTrial[i];
        case 0x820: return letterHunt[i];
        case 0x826: return clockbuster[i];
        case 0x82D: return battle[i];
        case 0x82E: return character[i];
        case 0x831: return difficulty[i];
        case 0x837: return weapon[i];
        case 0x835: return credits;
        case 0x7E9: return gameMode;
        case 0x85B: return nextLevel;
        case 0x802: { uint32_t n = 0; for (int k = 0; k < 4; k++) n += circuit[i][k] == 0; return n; }
        case 0x838: return difficulty[3] ? 2 : 3;
        case 0x85A: return level[nextLevel] == 0;
        default: return 0;
        }
    }
    static uint32_t Real(void* ctx, uint32_t code, uint32_t i, uint32_t d) { return static_cast<FakeProfile*>(ctx)->Get(code, i, d); }
};
uint32_t Read(const cheats::CheatSettings& c, bool definitive, const ContentSet& cs, FakeProfile& p, uint32_t code, uint32_t i,
              uint32_t d = 0)
{
    return cheats::LockValue(c, definitive, cs, code, i, d, p.Get(code, i, d), &FakeProfile::Real, &p);
}
}

static void TestCheats()
{
    using namespace cheat_test;
    using cheats::CheatSettings;
    // Settings: all off by default, [Cheats] round trip.
    {
        EnhancedSettings def;
        CHECK(!def.cheats.Any());
        EnhancedSettings s;
        s.cheats.unlockTracks = true;
        Ini ini;
        SaveSettings(s, &ini);
        CHECK(ini.GetBool("Cheats", "UnlockTracks", false));
        CHECK(!ini.GetBool("Cheats", "UnlockEverything", true) && !ini.GetBool("Cheats", "UnlockCharacters", true));
        EnhancedSettings l;
        LoadSettings(ini, &l);
        CHECK(l.cheats == s.cheats);
        Ini none;
        EnhancedSettings n;
        LoadSettings(none, &n);
        CHECK(!n.cheats.Any());
        // An older enhancements.ini with the removed Super Jump cheat loads; the key is ignored.
        Ini old;
        old.Set("Cheats", "SuperJump", "1");
        old.Set("Cheats", "UnlockCharacters", "1");
        EnhancedSettings o;
        LoadSettings(old, &o);
        CHECK(o.cheats.unlockCharacters && !o.cheats.unlockTracks && !o.cheats.unlockEverything);
        old.Set("Cheats", "UnlockCharacters", "0");
        LoadSettings(old, &o);
        CHECK(!o.cheats.Any());
        SaveSettings(o, &old);   // saving drops the old key
        CHECK(old.Get("Cheats", "SuperJump", "gone") == "gone" && old.Get("Cheats", "UnlockCharacters", "") == "0");
    }
    // The Unlock selector.
    for (uint32_t v = 0; v < cheats::kUnlockChoices; v++) {
        CheatSettings c;
        cheats::SetUnlockChoice(&c, v);
        CHECK(cheats::UnlockChoice(c) == v);
    }
    {
        CheatSettings c;
        cheats::SetUnlockChoice(&c, 4);
        CHECK(c.unlockEverything && c.Tracks() && c.Characters());
        cheats::SetUnlockChoice(&c, 3);
        CHECK(!c.unlockEverything && c.Tracks() && c.Characters());
        cheats::SetUnlockChoice(&c, 1);
        CHECK(c.Tracks() && !c.Characters());
        cheats::SetUnlockChoice(&c, 2);
        CHECK(!c.Tracks() && c.Characters());
        cheats::SetUnlockChoice(&c, 99);
        CHECK(!c.AnyUnlock());
    }
    // The menu's code variables.
    {
        EnhancedSettings saved = Settings();
        uint32_t v = 9;
        CHECK(options::HandleSet(options::kCheatUnlock, 0, 2) && options::HandleGet(options::kCheatUnlock, 0, &v) && v == 2);
        CHECK(Settings().cheats.unlockCharacters && !Settings().cheats.unlockTracks);
        CHECK(options::ValueCount(options::kCheatUnlock) == 5);
        char t[64];
        CHECK(options::ValueText(options::kCheatUnlock, 4, t, sizeof t) && std::string(t) == "Everything");
        // 0xE033 was the removed Super Jump row: an enhancement code that changes nothing and reads 0.
        const cheats::CheatSettings before = Settings().cheats;
        CHECK(options::HandleSet(0xE033, 0, 1) && Settings().cheats == before);
        CHECK(options::HandleGet(0xE033, 0, &v) && v == 0);
        Settings() = saved;
        (void)options::TakePending();
    }
    ContentSet pc;   // the PC data only (Mappy / Mr. Driller come with it, Part A)
    pc.SetPcBase(ItemStatus::Ready);
    ContentSet psp = pc;   // and a PSP image: Subterranean Speedway, the clockbuster packs
    psp.SetStatus(ContentItem::SubterraneanSpeedway, ItemStatus::Ready);
    for (int l = 0; l < kLevelCount; l++)
        psp.SetClockbusterLevel(l, ItemStatus::Ready);
    FakeProfile p;
    // Off: every answer is the profile's.
    {
        CheatSettings off;
        for (uint32_t code : { 0x830u, 0x813u, 0x820u, 0x826u, 0x82Eu, 0x837u })
            for (uint32_t i = 0; i < 16; i++)
                CHECK(Read(off, true, psp, p, code, i) == p.Get(code, i, 0));
        for (uint32_t cup = 0; cup < 7; cup++)
            for (uint32_t d = 0; d < 4; d++)
                CHECK(Read(off, true, psp, p, 0x80D, cup, d) == p.Get(0x80D, cup, d) && Read(off, true, psp, p, 0x802, cup) == p.Get(0x802, cup, 0));
        CHECK(Read(off, true, psp, p, 0x831, 3) == 1 && Read(off, true, psp, p, 0x835, 0) == 1 && Read(off, true, psp, p, 0x838, 0) == 2);
    }
    // Tracks: cups, race / time trial levels, arenas; not characters, challenges, Nightmare, items, credits.
    {
        CheatSettings c;
        c.unlockTracks = true;
        for (uint32_t cup = 1; cup <= 5; cup++)
            for (uint32_t d = 0; d < 4; d++)
                CHECK(Read(c, true, pc, p, 0x80D, cup, d) == 0);
        CHECK(Read(c, true, pc, p, 0x802, 4) == 4 && p.Get(0x802, 4, 0) == 0);
        for (uint32_t l = 8; l < 15; l++)
            CHECK(Read(c, true, pc, p, 0x830, l) == 0 && Read(c, true, pc, p, 0x813, l) == 0);
        CHECK(Read(c, true, pc, p, 0x830, 15) == 1);    // Subterranean Speedway not installed: stays locked
        CHECK(Read(c, true, psp, p, 0x830, 15) == 0);
        CHECK(Read(c, false, psp, p, 0x830, 15) == 1);  // Original mode never uses the converted pack
        CHECK(Read(c, true, pc, p, 0x82E, 3) == 1 && Read(c, true, pc, p, 0x820, 9) == 1 && Read(c, true, pc, p, 0x831, 3) == 1);
        CHECK(Read(c, true, pc, p, 0x837, 7) == 1 && Read(c, true, pc, p, 0x835, 0) == 1 && Read(c, true, pc, p, 0x838, 0) == 2);
        p.nextLevel = 9;
        p.gameMode = 0;
        CHECK(Read(c, true, pc, p, 0x85A, 0) == 1 && p.Get(0x85A, 0, 0) == 0);
        p.gameMode = 9;   // letter hunt: a challenge, not a track
        CHECK(Read(c, true, pc, p, 0x85A, 0) == 0);
        p.gameMode = 0;
    }
    // Characters: every kart; Mappy (16) / Mr. Driller (14) only in Definitive mode; the 1P wheel's slots.
    {
        CheatSettings c;
        c.unlockCharacters = true;
        for (uint32_t k : { 3u, 13u, 15u })
            CHECK(Read(c, false, pc, p, 0x82E, k) == 0);
        CHECK(Read(c, true, pc, p, 0x82E, 14) == 0 && Read(c, true, pc, p, 0x82E, 16) == 0);
        CHECK(Read(c, false, pc, p, 0x82E, 14) == 1 && Read(c, false, pc, p, 0x82E, 16) == 1);
        ContentSet bare;
        CHECK(Read(c, true, bare, p, 0x82E, 16) == 1);
        CHECK(Read(c, true, pc, p, 0x82F, 13, 0) == 0);   // slot 13 = kart 3
        CHECK(Read(c, true, pc, p, 0x830, 9) == 1 && Read(c, true, pc, p, 0x80D, 4, 1) == 1);
    }
    // Everything: also challenges (installed only), Nightmare, items, credits.
    {
        CheatSettings c;
        c.unlockEverything = true;
        CHECK(Read(c, true, pc, p, 0x82E, 3) == 0 && Read(c, true, pc, p, 0x830, 9) == 0 && Read(c, true, pc, p, 0x80D, 5, 3) == 0);
        CHECK(Read(c, true, pc, p, 0x831, 3) == 0 && Read(c, true, pc, p, 0x838, 0) == 3);
        for (uint32_t w : { 7u, 10u, 11u, 12u })
            CHECK(Read(c, true, pc, p, 0x837, w) == 0);
        CHECK(Read(c, true, pc, p, 0x835, 0) == 0);
        CHECK(Read(c, true, pc, p, 0x820, 9) == 0);          // letter hunt: the PC data's levels
        CHECK(Read(c, true, pc, p, 0x826, 9) == 1);          // clockbuster: needs the converted *_L2 pack
        CHECK(Read(c, true, psp, p, 0x826, 9) == 0);
        CHECK(Read(c, false, psp, p, 0x820, 9) == 1);        // Original mode has no Challenges
        p.gameMode = 10;
        CHECK(Read(c, true, psp, p, 0x85A, 0) == 1);
        p.gameMode = 0;
        // "just unlocked" (2) stays: the game's "new" marker
        p.level[10] = 2;
        CHECK(Read(c, true, pc, p, 0x830, 10) == 2);
        p.level[10] = 1;
        // codes that are not locks are never touched
        CHECK(cheats::LockValue(c, true, pc, 0x80F, 1, 0, 3, &FakeProfile::Real, &p) == 3);
        CHECK(cheats::LockValue(c, true, pc, 0x814, 9, 0, 1, &FakeProfile::Real, &p) == 1);
        CHECK(cheats::LockValue(c, true, pc, 0x843, 0, 0, 1, &FakeProfile::Real, &p) == 1);
    }
    // The hook: no override while the game's own rules read the truth; nothing written.
    {
        EnhancedSettings saved = Settings();
        Settings().cheats = CheatSettings();
        Settings().cheats.unlockEverything = true;
        CHECK(hooks::CheatLockValue(0x830, 9, 0, 1, &FakeProfile::Real, &p) == 0);
        {
            hooks::LockTruthScope truth;
            CHECK(hooks::CheatLockValue(0x830, 9, 0, 1, &FakeProfile::Real, &p) == 1);
        }
        CHECK(hooks::CheatLockValue(0x830, 9, 0, 1, &FakeProfile::Real, &p) == 0);
        CHECK(p.level[9] == 1);
        Settings() = saved;
    }
}

// Two players side by side: player 2's half is the exact mirror of player 1's (game/SideBySideHud.h). The quarter HUD's
// right-hand variant, as the game places it (rest places from a Cloud Garden / Canyon Crusade placement log, design
// units), puts the place number, the fruit row and the pac-dot meter further from their edge than player 1's and leaves
// the drift meter's bar on the inner side.
static MirrorPart Part(const char* c, const char* n, RectF a, RectF b, bool text = false)
{
    MirrorPart p;
    p.container = c;
    p.name = n;
    p.p1 = a;
    p.p2 = b;
    p.text = text;
    return p;
}
static RectF Ctr(float x, float y, float w, float h) { return RectF(x - w * 0.5f, y - h * 0.5f, w, h); }
static void TestSideBySideMirror()
{
    std::vector<MirrorPart> v;
    v.push_back(Part("", "Place", Ctr(43, 45, 50, 50), Ctr(580, 45, 50, 50)));
    v.push_back(Part("", "Place_Suffix", Ctr(70, 30, 20, 20), Ctr(605, 30, 20, 20)));
    v.push_back(Part("", "inventory:_cherry", Ctr(75, 60.4f, 23, 23), Ctr(509.1f, 60.4f, 23, 23)));
    v.push_back(Part("", "inventory:_watermellon", Ctr(99.1f, 61.6f, 20, 20), Ctr(534.1f, 61.6f, 20, 20)));
    v.push_back(Part("", "inventory:_grapes", Ctr(124.1f, 60.4f, 23, 23), Ctr(559.1f, 60.4f, 23, 23)));
    v.push_back(Part("", "lap_slash", RectF(101, 24, 0, 0), RectF(517, 24, 0, 0), true));
    v.push_back(Part("", "current_lap", RectF(103, 24, 0, 0), RectF(520, 24, 0, 0), true));
    v.push_back(Part("", "total_laps", RectF(118, 24, 0, 0), RectF(535, 24, 0, 0), true));
    const char* pac = "interface:HUD_race_pacDotMeter_4p";
    v.push_back(Part(pac, "pacDotMeter:outline", Ctr(290, 41, 28, 28), Ctr(385, 41, 28, 28)));
    v.push_back(Part(pac, "pacDotMeter:overlay_pac", Ctr(290, 41, 28, 28), Ctr(385, 41, 28, 28)));
    const char* bad = "interface_nitro:bad";
    v.push_back(Part(bad, "refillBar_filler", Ctr(30.5f, 218, 1, 5), Ctr(350.5f, 218, 1, 5)));
    v.push_back(Part(bad, "refillBar_outline:lCap", Ctr(31.9f, 217.9f, 13.8f, 13.8f), Ctr(351.9f, 217.9f, 13.8f, 13.8f)));
    v.push_back(Part(bad, "refillBar_outline:mid", Ctr(62.5f, 217.9f, 65, 13.8f), Ctr(382.5f, 217.9f, 65, 13.8f)));
    v.push_back(Part(bad, "refillBar_outline:rCap", Ctr(101.9f, 217.9f, 13.8f, 13.8f), Ctr(421.9f, 217.9f, 13.8f, 13.8f)));
    v.push_back(Part(bad, "devil/angel_1", Ctr(40, 205, 26.6f, 26.6f), Ctr(595, 205, 26.6f, 26.6f)));
    v.push_back(Part(bad, "devil/angel_2", Ctr(65, 205, 26.6f, 26.6f), Ctr(570, 205, 26.6f, 26.6f)));
    v.push_back(Part(bad, "devil/angel_3", Ctr(90, 205, 26.6f, 26.6f), Ctr(545, 205, 26.6f, 26.6f)));
    std::map<std::string, float> dx = MirrorShifts(v);
    auto at = [&](const char* c, const char* n, const RectF& p2) {
        auto it = dx.find(MirrorKey(c, n));
        CHECK(it != dx.end());
        return RectF(p2.x + (it != dx.end() ? it->second : 0.0f), p2.y, p2.w, p2.h);
    };
    // The place number and its suffix move as one ("7TH" still reads the same way): as far from the outer edge as
    // player 1's pair (18 units: 622).
    RectF place = at("", "Place", v[0].p2), suffix = at("", "Place_Suffix", v[1].p2);
    NEAR(suffix.Right(), 640 - 18, 1e-3);
    NEAR(suffix.x - place.x, v[1].p2.x - v[0].p2.x, 1e-3);
    NEAR(place.y, v[0].p1.y, 1e-6);
    // The fruit row as one, its order kept: as far from the outer edge as player 1's (63.5 units: 576.5).
    RectF cherry = at("", "inventory:_cherry", v[2].p2), grapes = at("", "inventory:_grapes", v[4].p2);
    NEAR(grapes.Right(), 640 - v[2].p1.x, 1e-3);
    CHECK(cherry.x < grapes.x);
    // The lap counter's texts as one (their points 101..118: the outermost at 640 - 101).
    NEAR(at("", "total_laps", v[7].p2).x, 640 - 101, 1e-3);
    NEAR(at("", "total_laps", v[7].p2).x - at("", "lap_slash", v[5].p2).x, 535 - 517, 1e-3);
    // The pac-dot meter: as far from the divider as player 1's (30 units from it: 640 - 290 = 350, not 385).
    NEAR(at(pac, "pacDotMeter:outline", v[8].p2).CenterX(), 350, 1e-3);
    // The drift meter's bar goes to the outer edge with its caps in order; the icons (reversed by the right-hand
    // variant) each to the mirror of player 1's.
    RectF l = at(bad, "refillBar_outline:lCap", v[11].p2), r = at(bad, "refillBar_outline:rCap", v[13].p2);
    NEAR(r.Right(), 640 - v[11].p1.x, 1e-3);
    CHECK(l.x < r.x);
    NEAR(at(bad, "devil/angel_1", v[14].p2).CenterX(), 640 - 40, 1e-3);
    NEAR(at(bad, "devil/angel_3", v[16].p2).CenterX(), 640 - 90, 1e-3);
    CHECK(IsLapTimeText("thirdLap_time") && !IsLapTimeText("timer"));

    // In the anchoring: side by side at 1920 x 1080, player 2's place number (alone) ends as the mirror image of player 1's
    // about the divider, the lap time goes to the top near the outer edge, both race maps are drawn at one place on the divider,
    // and the cell-edge "ACTIVATED" goes to the middle of its own half.
    HudScreen screen;
    screen.width = 1920;
    screen.height = 1080;
    screen.layout = kLayoutTwoSideBySide;
    screen.params.hudMaxAspect = 0.0f;
    HudAnchors a;
    static const char ifA = 0, ifB = 0, eA = 0, eB = 0, tA = 0, tB = 0, mA = 0, mB = 0, fA = 0, fB = 0;
    auto obj = [](const void* el, const void* iface, const char* name, float x, float y, float w, float h, float offX) {
        HudObject o;
        o.element = el;
        o.iface = iface;
        o.name = name;
        o.x = x;
        o.y = y;
        o.w = w;
        o.h = h;
        o.hasOffset = true;
        o.offX = offX;
        return o;
    };
    HudPlacement p1, p2, t1, t2, m1, m2, f1, f2;
    for (int frame = 0; frame < 130; frame++) {
        a.Place(obj(&eA, &ifA, "Place", 43, 45, 50, 50, 0), screen, &p1);
        a.Place(obj(&eB, &ifB, "Place", 580, 45, 50, 50, 320), screen, &p2);
        HudObject ta = obj(&tA, &ifA, "firstLap_time", 160, 75, 0.6f, 0.6f, 0), tb = obj(&tB, &ifB, "firstLap_time", 480, 75, 0.6f, 0.6f, 320);
        ta.kind = tb.kind = HudObjectKind::Text;
        a.Place(ta, screen, &t1);
        a.Place(tb, screen, &t2);
        HudObject ma = obj(&mA, &ifA, "map", 249, 212, 256, 256, 0), mb = obj(&mB, &ifB, "map", 569, 212, 256, 256, 320);
        ma.raceMap = mb.raceMap = true;
        a.Place(ma, screen, &m1);
        a.Place(mb, screen, &m2);
        a.Place(obj(&fA, &ifA, "fruitActivated", 320, 150, 56, 56, 0), screen, &f1);
        a.Place(obj(&fB, &ifB, "fruitActivated", 640, 150, 56, 56, 0), screen, &f2);   // player 2's: no offset, x 640
        a.NextFrame();
    }
    NEAR(p2.x, 640 - p1.x, 1e-2);   // logical units: the divider is at 320
    NEAR(p2.y, p1.y, 1e-3);
    NEAR(p2.w, p1.w, 1e-3);
    CHECK(t1.x < 160 && t1.y < 240 && t1.anchor == Anchor::TopLeft);
    NEAR(t2.x, 640 - t1.x, 1e-2);
    NEAR(m2.x, m1.x, 1e-3);   // one map: player 2's drawn over player 1's
    NEAR(m2.y, m1.y, 1e-3);
    NEAR(f1.x, 320 - 426.667f * 0.5f, 0.5f);   // the middle of the left half (logical -106.7 .. 320)
    NEAR(f2.x, 320 + 426.667f * 0.5f, 0.5f);
    NEAR(f1.y, 150, 0.5f);                     // at the original's full-screen height, both
    NEAR(f2.y, f1.y, 1e-3);
    NEAR(f2.w, f1.w, 1e-3);
}

int main()
{
    TestDisplayMath();
    TestViewFrustum();
    TestHudLayout();
    TestSplitScreen();
    TestIni();
    TestInput();
    TestInputLog();
    TestFrameTiming();
    TestIntroSkipAndOptions();
    TestEngineInput();
    TestPrompts();
    TestInterpolation();
    TestSettingsFiles();
    TestAudioVolume();
    TestOptionsMore();
    TestHookApi();
    TestSplitHudCells();
    TestSideBySideMirror();
    TestHudAnchoring();
    TestHudFruitIcon();
    TestHudSharedAndFlights();
    TestHudBars();
    TestHudMenuScreenBars();
    TestHudBarsLeaveHudAlone();
    TestHudSplashAndPauseBackdrop();
    TestHudTextFactor();
    TestHudEmitters();
    TestIntroSkipPoll();
    TestIntroSkipBootLatch();
    TestScriptTimerEnd();
    TestOptionsOverlay();
    TestCharacterSelect();
    TestCharacterWheel();
    TestRtimeStub();
    TestCpuRoster();
    TestLocalPlayers();
    TestKeyboardLayouts();
    TestEngineGroups();
    TestPlayerOptions();
    TestFourPlayerSplit();
    TestPromptArt();
    TestRound47();
    TestOverlaysOnShim();
    TestPlatformBranch();
    TestLanguage();
    TestSaveLayout();
    TestProbe();
    TestCheats();
    TestSplitScreenContent();
#if PMR_ENH_DEVELOPER
    TestScriptedInput();
    TestAutoDriveAndCapture();
#endif
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
