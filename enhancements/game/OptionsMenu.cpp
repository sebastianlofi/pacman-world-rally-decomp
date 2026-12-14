#include "game/OptionsMenu.h"
#include "game/ControlsScreen.h"
#include "game/DisplayConfirm.h"
#include "game/Language.h"
#include "game/OptionsPages.h"
#include "game/Settings.h"

#include <cstdio>
#include <cstring>
#include <string>

namespace pmr { namespace enh { namespace options {

// Menu text written for this project (short, title case, like the original menus).
static const char* const kWindowModes[] = { "Window", "Fullscreen", "Borderless Window" };
static const char* const kVSyncModes[] = { "Off", "On", "Adaptive" };
// Off and the caps above 60 draw at that rate while the game runs exactly as at 60, every drawn frame blended
// between the last two game steps (FrameTiming.h LogicClock, Interpolation.h).
static const char* const kFrameCaps[] = { "Off", "30", "60", "120", "144", "240" };
static const char* const kHudWidths[] = { "Full Width", "21:9 Area" };
static const char* const kHudLayouts[] = { "Anchored", "Stretched (Original)" };
static const char* const kHudScales[] = { "Auto", "50%", "60%", "70%", "80%", "90%", "100%", "110%", "120%", "130%", "140%", "150%" };
static const char* const kSplits[] = { "Side by Side", "Top and Bottom" };
static const char* const kThreeViews[] = { "Black", "Race Overview" };
static const char* const kSplitContents[] = { "Full", "Reduced (Original)" };
static const char* const kDeviceSets[] = { "None", "Keyboard", "Controller", "Keyboard + Controller" };
static const char* const kControllers[] = { "Auto", "None", "Controller 1", "Controller 2", "Controller 3", "Controller 4" };
static const char* const kLayouts[] = { "As Labelled", "By Position" };

const int kFrameCapValues[] = { 0, 30, 60, 120, 144, 240 };
const int kFrameCapCount = 6;

static const OptionDef kDefs[] = {
    { kWindowMode, OptionPage::Display, "Window Mode", kWindowModes, 3 },
    { kResolution, OptionPage::Display, "Resolution", nullptr, 0 },   // list built at run time
    { kVSync, OptionPage::Display, "V-Sync", kVSyncModes, 3 },
    { kFrameCap, OptionPage::Display, "Frame Rate Limit", kFrameCaps, 6 },
    { kHudSafeArea, OptionPage::Display, "HUD Border", nullptr, 10 },
    { kHudWidth, OptionPage::Display, "HUD Width", kHudWidths, 2 },
    { kHudLayout, OptionPage::Display, "HUD Layout", kHudLayouts, 2 },
    { kHudScale, OptionPage::Display, "HUD Size", kHudScales, 12 },
    { kTwoPlayerSplit, OptionPage::Gameplay, "2 Player Split", kSplits, 2 },
    { kThreePlayerView, OptionPage::Gameplay, "3 Player Fourth Screen", kThreeViews, 2 },
    { kSplitScreenContent, OptionPage::Gameplay, "Split-Screen Content", kSplitContents, 2 },   // one value in Original mode
    { kLanguage, OptionPage::Gameplay, "Language", nullptr, 0 },   // list built at run time (SelectableLanguages)
    { kPlayerDevices, OptionPage::Controls, "Devices", kDeviceSets, 4 },
    { kPlayerController, OptionPage::Controls, "Controller", kControllers, 6 },
    { kNintendoLayout, OptionPage::Controls, "Nintendo Buttons", kLayouts, 2 },
    { kRumble, OptionPage::Controls, "Rumble", nullptr, 10 },
    { kCheatUnlock, OptionPage::Cheats, "Unlock", cheats::kUnlockChoiceNames, (int)cheats::kUnlockChoices },
};

namespace {
std::vector<Resolution> g_resolutions;
int g_resCandidate = -1;          // kResolution: the entry left / right moved to (not applied yet)
char g_windowSizeText[48] = "Window";   // the extra entry (index = list size): RefreshExtraEntry()
int g_windowW = 0, g_windowH = 0;       // the drawable size NoteWindowSize saw last
Pending g_pending;
CaptureTarget g_capture;
BindingCapture g_bindingCapture;
DeviceCapture g_deviceCapture;


const OptionDef* Find(uint32_t code)
{
    for (const OptionDef& d : kDefs)
        if (d.code == code)
            return &d;
    return nullptr;
}

uint32_t Clamp(uint32_t v, uint32_t hi)
{
    return v > hi ? hi : v;
}

// English, then the installed PSP languages (Definitive mode only).
std::vector<language::Language> SelectableLanguages()
{
    if (!Settings().definitiveContent)
        return std::vector<language::Language>{ language::Language::English };
    return language::Installed();
}

int CurrentResolutionIndex()
{
    const EnhancedSettings& s = Settings();
    for (size_t i = 0; i < g_resolutions.size(); i++)
        if (g_resolutions[i].width == s.width && g_resolutions[i].height == s.height)
            return (int)i;
    return -1;
}
}

void ResetResolutionCandidate()
{
    g_resCandidate = CurrentResolutionIndex();
}

int ResolutionCandidate()
{
    return g_resCandidate;
}

// The extra entry after the list: windowed, the window's size ("W x H (Window)"); fullscreen / borderless, the size in
// use ("W x H (aspect)"), which is the shown entry only when that size is not in the list.
static void RefreshExtraEntry()
{
    const EnhancedSettings& s = Settings();
    if (ResolutionFollowsWindow()) {
        const int w = g_windowW > 0 ? g_windowW : s.width, h = g_windowH > 0 ? g_windowH : s.height;
        std::snprintf(g_windowSizeText, sizeof g_windowSizeText, "%d x %d (Window)", w, h);
    } else
        std::snprintf(g_windowSizeText, sizeof g_windowSizeText, "%d x %d (%s)", s.width, s.height,
                      AspectLabel(s.width, s.height).c_str());
}

void NoteWindowSize(int width, int height)
{
    if (width > 0 && height > 0) {
        g_windowW = width;
        g_windowH = height;
    }
    RefreshExtraEntry();
}

const char* WindowSizeText()
{
    RefreshExtraEntry();
    return g_windowSizeText;
}

bool ResolutionFollowsWindow()
{
    return Settings().windowMode == platform::WindowMode::Windowed;
}

const OptionDef* Definitions(int* count)
{
    *count = (int)(sizeof(kDefs) / sizeof(kDefs[0]));
    return kDefs;
}

const char* PageTitle(OptionPage p)
{
    switch (p) {
    case OptionPage::Display: return "Display";
    case OptionPage::Controls: return "Controls";
    case OptionPage::Cheats: return "Cheats";
    default: return "Gameplay";
    }
}

bool IsEnhancedCode(uint32_t code)
{
    return code >= kFirstCode && code <= kLastCode;
}

void SetResolutionList(const std::vector<Resolution>& list)
{
    g_resolutions = list;
    if (!options_pages::MenuLogEnabled())
        return;
    std::string sizes;
    for (const Resolution& r : list)
        sizes += " " + std::to_string(r.width) + "x" + std::to_string(r.height);
    options_pages::MenuLog("resolution list (%d):%s", (int)list.size(), sizes.c_str());
}

const std::vector<Resolution>& ResolutionList()
{
    return g_resolutions;
}

bool HandleSet(uint32_t code, uint32_t index, uint32_t value)
{
    if (!IsEnhancedCode(code))
        return false;
    EnhancedSettings& s = Settings();
    if (code == kWindowMode || code == kHudScale)
        GetDisplayConfirm().BeforeChange(DisplaySnapshot::From(s));   // "Keep these settings?" reverts to this
    switch (code) {
    case kWindowMode:
        // Order in the menu: Window, Fullscreen, Borderless (same as platform::WindowMode).
        s.windowMode = (platform::WindowMode)Clamp(value, 2);
        g_pending.display = true;
        break;
    case kResolution: {
        // Left / right only move the candidate (shown, not applied); Confirm applies it (kResolutionApply). Windowed,
        // the row is the window's size: writes change nothing.
        const int n = (int)g_resolutions.size();
        if (ResolutionFollowsWindow() || n == 0)
            return true;
        if ((int)value < n)
            g_resCandidate = (int)value;
        else if (CurrentResolutionIndex() < 0)
            g_resCandidate = n;   // the size in use, not in the list: its own entry
        else   // the extra entry (index n) is stepped over: from the first entry left wraps to the last
            g_resCandidate = g_resCandidate == 0 ? n - 1 : 0;
        return true;   // nothing to save
    }
    case kResolutionApply: {
        const int i = g_resCandidate;
        if (ResolutionFollowsWindow() || i < 0 || i >= (int)g_resolutions.size())
            return true;
        if (g_resolutions[i].width == s.width && g_resolutions[i].height == s.height)
            return true;   // already in use: nothing to confirm
        GetDisplayConfirm().BeforeChange(DisplaySnapshot::From(s));
        s.width = g_resolutions[i].width;
        s.height = g_resolutions[i].height;
        g_pending.display = true;
        break;
    }
    case kVSync:
        s.vsync = value == 2 ? -1 : (int)Clamp(value, 1);
        g_pending.vsync = true;
        break;
    case kFrameCap:
        s.frameCap = kFrameCapValues[Clamp(value, kFrameCapCount - 1)];
        g_pending.frameCap = true;
        break;
    case kHudSafeArea: s.hudSafeArea = (float)Clamp(value, 10); break;
    case kHudWidth: s.hudMaxAspect = value ? kHudMaxAspectDefault : 0.0f; break;
    case kHudLayout:
        s.hudStretch = value != 0;
        g_pending.display = true;   // the views' 2D scales are set again (Cam4B9470::SetRect)
        break;
    case kHudScale:
        s.hudScale = value == 0 ? 0 : 40 + 10 * (int)Clamp(value, 11);
        g_pending.display = true;   // a display change: kept only when confirmed (game/DisplayConfirm.h)
        break;
    case kTwoPlayerSplit: s.twoPlayerSplit = value ? SplitOrientation::Horizontal : SplitOrientation::Vertical; break;
    case kThreePlayerView: s.threePlayerView = value ? ThreePlayerView::Overview : ThreePlayerView::Black; break;
    case kSplitScreenContent:
        if (!s.definitiveContent)
            return true;   // Original mode: always reduced (the retail PC game); the stored choice stays for Definitive
        s.splitScreenFull = value == 0;
        break;
    case kResetBindings: {
        int player = 0;
        DeviceKind device = DeviceKind::Keyboard;
        if (!GroupToPlayer(index, &player, &device))
            return true;
        ResetBindings(&s, player, device);
        g_pending.bindings = true;
        break;
    }
    case kPlayerDevices:
        if (index < 1 || index > (uint32_t)kMaxLocalPlayers)
            return true;
        value = Clamp(value, 3);
        SetPlayerKeyboard(&s, (int)index, (value & 1) != 0);   // on with nothing bound: the player's layout
        if (!(value & 2))
            s.devices[index - 1].pad = kPadNone;
        else if (s.devices[index - 1].pad == kPadNone)
            s.devices[index - 1].pad = kPadAuto;
        g_pending.devices = g_pending.bindings = true;
        break;
    case kPlayerController:
        if (index < 1 || index > (uint32_t)kMaxLocalPlayers)
            return true;
        value = Clamp(value, 5);
        if (value >= 2)
            AssignPad(s.devices, (int)index, (int)value - 1);
        else
            s.devices[index - 1].pad = value == 0 ? kPadAuto : kPadNone;
        g_pending.devices = g_pending.bindings = true;
        break;
    case kAssignDevice:
        if (index >= 1 && index <= (uint32_t)kMaxLocalPlayers)
            g_deviceCapture.Begin((int)index);
        return true;   // nothing saved until the capture finishes
    case kControlsScreen:
        g_pending.controlsScreen = true;   // the frame loop opens it (our own overlay, game/ControlsScreen.h)
        return true;
    case kNintendoLayout:
        s.nintendoLayout = value ? FaceMapping::ByPosition : FaceMapping::ByLabel;
        break;
    case kRumble: s.rumble = (float)Clamp(value, 10) / 10.0f; break;
    case kLanguage: {
        std::vector<language::Language> list = SelectableLanguages();
        if (value >= list.size())
            return true;
        s.language = list[value];
        language::SetLanguage(s.language);   // text set from now on (pages open again in the new language)
        break;
    }
    case kCheatUnlock:
        cheats::SetUnlockChoice(&s.cheats, Clamp(value, cheats::kUnlockChoices - 1));
        break;
    case kManageContent:
        g_pending.manageContent = true;   // the frame loop opens the screen (it runs its own window and loop)
        return true;
    default:
        if (code >= kRebindFirst && code < kRebindFirst + (uint32_t)kActionCount) {
            int player = 0;
            DeviceKind device = DeviceKind::Keyboard;
            if (!GroupToPlayer(index, &player, &device))
                return true;
            g_capture.active = true;
            g_capture.action = (Action)(code - kRebindFirst);
            g_capture.device = device;
            g_capture.set = player - 1;
            g_capture.add = value != 0;
            g_bindingCapture.Begin(g_capture.device);
            return true;   // nothing saved until the capture finishes
        }
        return true;
    }
    g_pending.dirty = true;
    return true;
}

bool HandleGet(uint32_t code, uint32_t index, uint32_t* out)
{
    if (!IsEnhancedCode(code))
        return false;
    const EnhancedSettings& s = Settings();
    uint32_t v = 0;
    switch (code) {
    case kWindowMode: v = (uint32_t)s.windowMode; break;
    case kResolution: {
        options_pages::SyncResolutionRows();   // windowed: the row is not selectable and dimmed
        if (ResolutionFollowsWindow()) {
            v = (uint32_t)g_resolutions.size();   // the window entry: WindowSizeText()
            break;
        }
        const int n = (int)g_resolutions.size();
        if (g_resCandidate < 0 || g_resCandidate > n || (g_resCandidate == n && CurrentResolutionIndex() >= 0))
            g_resCandidate = CurrentResolutionIndex();
        if (g_resCandidate < 0)
            g_resCandidate = n;   // the size in use is not in the list: the extra entry shows it
        RefreshExtraEntry();
        v = (uint32_t)g_resCandidate;
        break;
    }
    case kResolutionApply: v = 0; break;
    case kVSync: v = s.vsync < 0 ? 2u : (uint32_t)s.vsync; break;
    case kFrameCap:
        for (int i = 0; i < kFrameCapCount; i++)
            if (kFrameCapValues[i] == s.frameCap)
                v = (uint32_t)i;
        break;
    case kHudSafeArea: v = (uint32_t)s.hudSafeArea; break;
    case kHudWidth: v = s.hudMaxAspect > 0.0f ? 1u : 0u; break;
    case kHudLayout: v = s.hudStretch ? 1u : 0u; break;
    case kHudScale: v = s.hudScale <= 0 ? 0u : Clamp((uint32_t)((s.hudScale - 40) / 10), 11); break;
    case kTwoPlayerSplit: v = s.twoPlayerSplit == SplitOrientation::Horizontal ? 1u : 0u; break;
    case kThreePlayerView: v = s.threePlayerView == ThreePlayerView::Overview ? 1u : 0u; break;
    case kSplitScreenContent: v = s.definitiveContent && !s.splitScreenFull ? 1u : 0u; break;   // Original: its one value (0)
    case kResetBindings: v = 0; break;
    case kPlayerDevices:
        if (index >= 1 && index <= (uint32_t)kMaxLocalPlayers)
            v = (s.devices[index - 1].keyboard ? 1u : 0u) | (s.devices[index - 1].pad != kPadNone ? 2u : 0u);
        break;
    case kPlayerController:
        if (index >= 1 && index <= (uint32_t)kMaxLocalPlayers) {
            int pad = s.devices[index - 1].pad;
            v = pad == kPadAuto ? 0u : (pad == kPadNone ? 1u : (uint32_t)pad + 1u);
        }
        break;
    case kAssignDevice:
        v = g_deviceCapture.Active() && (uint32_t)g_deviceCapture.Player() == index ? 1u : 0u;
        break;
    case kControlsScreen: v = controls::Screen().IsOpen() ? 1u : 0u; break;
    case kNintendoLayout: v = s.nintendoLayout == FaceMapping::ByPosition ? 1u : 0u; break;
    case kRumble: v = (uint32_t)(s.rumble * 10.0f + 0.5f); break;
    case kCheatUnlock: v = cheats::UnlockChoice(s.cheats); break;
    case kLanguage: {
        std::vector<language::Language> list = SelectableLanguages();
        for (size_t i = 0; i < list.size(); i++)
            if (list[i] == language::Current())
                v = (uint32_t)i;
        break;
    }
    default:
        // Rebind entries read 1 while their capture is waiting for input.
        if (code >= kRebindFirst && code < kRebindFirst + (uint32_t)kActionCount) {
            int player = 0;
            DeviceKind device = DeviceKind::Keyboard;
            v = (g_capture.active && (uint32_t)g_capture.action == code - kRebindFirst && GroupToPlayer(index, &player, &device) &&
                 device == g_capture.device && player - 1 == g_capture.set) ? 1u : 0u;
        }
        break;
    }
    *out = v;
    return true;
}

int ValueCount(uint32_t code)
{
    if (code == kResolution)
        return (int)g_resolutions.size() + 1;   // and the window entry
    if (code == kLanguage)
        return (int)SelectableLanguages().size();
    if (code == kSplitScreenContent)
        return Settings().definitiveContent ? 2 : 1;   // Original mode: "Reduced (Original)" only
    const OptionDef* d = Find(code);
    if (!d)
        return 0;
    return d->values ? d->valueCount : d->valueCount + 1;   // numeric range 0..max
}

bool ValueText(uint32_t code, uint32_t value, char* buf, int size)
{
    if (!buf || size <= 0)
        return false;
    if (code == kResolution) {
        if (value == g_resolutions.size()) {
            RefreshExtraEntry();
            std::snprintf(buf, (size_t)size, "%s", g_windowSizeText);
            return true;
        }
        if (value > g_resolutions.size())
            return false;
        const Resolution& r = g_resolutions[value];
        std::snprintf(buf, (size_t)size, "%d x %d (%s)", r.width, r.height, AspectLabel(r.width, r.height).c_str());
        return true;
    }
    if (code == kLanguage) {
        std::vector<language::Language> list = SelectableLanguages();
        if (value >= list.size())
            return false;
        std::snprintf(buf, (size_t)size, "%s", language::LanguageName(list[value]));   // its own name, 8-bit
        return true;
    }
    if (code == kSplitScreenContent) {
        if ((int)value >= ValueCount(code))
            return false;
        std::snprintf(buf, (size_t)size, "%s", kSplitContents[Settings().definitiveContent ? value : 1]);
        return true;
    }
    const OptionDef* d = Find(code);
    if (!d || (int)value >= ValueCount(code))
        return false;
    if (d->values)
        std::snprintf(buf, (size_t)size, "%s", d->values[value]);
    else if (code == kHudSafeArea)
        std::snprintf(buf, (size_t)size, "%u%%", value);
    else
        std::snprintf(buf, (size_t)size, "%u", value);
    return true;
}

void MarkSettingsDirty()
{
    g_pending.dirty = true;
}

Pending TakePending()
{
    Pending p = g_pending;
    g_pending = Pending();
    return p;
}

const CaptureTarget& CurrentCapture()
{
    return g_capture;
}

BindingCapture& Capture()
{
    return g_bindingCapture;
}

void FinishCapture(const Binding& b)
{
    if (!g_capture.active)
        return;
    EnhancedSettings& s = Settings();
    BindingSet& set = g_capture.device == DeviceKind::Keyboard ? s.keyboard[g_capture.set] : s.gamepad[g_capture.set];
    if (!g_capture.add)
        set.Clear(g_capture.action);
    set.Bind(g_capture.action, b);
    g_capture.active = false;
    g_bindingCapture.Cancel();
    g_pending.bindings = true;
    g_pending.dirty = true;
}

void CancelCapture()
{
    g_capture.active = false;
    g_bindingCapture.Cancel();
}

bool AnyCaptureActive()
{
    return g_capture.active || g_deviceCapture.Active();
}

bool CaptureKeyDown(const char* dikName)
{
    if (!AnyCaptureActive())
        return false;
    if (BindingCapture::IsCancelKey(dikName)) {
        if (g_capture.active)
            CancelCapture();
        g_deviceCapture.Cancel();
        return true;
    }
    if (g_deviceCapture.Active()) {
        DeviceCaptureKey();
        return true;
    }
    Binding b;
    if (g_capture.device == DeviceKind::Keyboard && dikName && g_bindingCapture.OnKey(dikName, &b))
        FinishCapture(b);
    else if (g_capture.device == DeviceKind::Keyboard && !g_bindingCapture.Active())
        CancelCapture();   // a key the engine has no name for: nothing bound
    return true;
}

bool GroupToPlayer(uint32_t group, int* player, DeviceKind* device)
{
    if (group >= (uint32_t)(2 * kMaxLocalPlayers))
        return false;
    *device = group < (uint32_t)kMaxLocalPlayers ? DeviceKind::Keyboard : DeviceKind::Gamepad;
    *player = (int)(group % (uint32_t)kMaxLocalPlayers) + 1;
    return true;
}

const DeviceCapture& CurrentDeviceCapture()
{
    return g_deviceCapture;
}

void DeviceCaptureKey()
{
    if (!g_deviceCapture.Active())
        return;
    const int player = g_deviceCapture.Player();
    g_deviceCapture.OnKey(Settings().devices);
    SetPlayerKeyboard(&Settings(), player, true);   // a key gave the player the keyboard: their layout if unbound
    g_pending.devices = g_pending.bindings = g_pending.dirty = true;
}

void DeviceCapturePad(int slot)
{
    if (!g_deviceCapture.Active())
        return;
    g_deviceCapture.OnPadButton(slot, Settings().devices);
    g_pending.devices = g_pending.bindings = g_pending.dirty = true;
}

void CancelDeviceCapture()
{
    g_deviceCapture.Cancel();
}

} } }
