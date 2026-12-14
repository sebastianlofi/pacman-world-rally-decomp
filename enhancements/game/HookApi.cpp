// Pure-logic part of game/HookApi.h (no SDL). The platform part is platform/sdl3/RuntimeSDL3.cpp.
#include "game/HookApi.h"
#include "input/EngineInput.h"
#include "game/Content.h"
#include "game/CharacterSelect.h"
#include "game/Cheats.h"
#include "game/CpuRoster.h"
#include "game/DevLog.h"
#include "common/Paths.h"
#include "display/DisplayMath.h"
#include "game/AudioVolume.h"
#include "game/AutoDrive.h"
#include "game/DisplayHooks.h"
#include "game/FrameTiming.h"
#include "game/HookState.h"
#include "game/HudHooks.h"
#include "game/IntroSkip.h"
#include "game/OptionsOverlay.h"
#include "game/OptionsPages.h"
#include "game/OptionsMenu.h"
#include "game/PadJoin.h"
#include "game/InterfaceRecords.h"
#include "game/Language.h"
#include "game/PlatformBranch.h"
#include "game/Probe.h"
#include "game/Settings.h"
#include "game/SplitScreen.h"
#include "game/SplitScreenContent.h"
#include "game/Unlocks.h"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>
#include <tuple>
#include <cstring>
#include <filesystem>

namespace pmr { namespace enh {

namespace hookstate {
static PromptGlyphs g_prompts[kMaxPromptPlayers];
static std::string g_dataRoot;
static std::string g_contentRoot;

void SetPromptGlyphs(int player, const PromptGlyphs& g)
{
    if (player < 0 || player >= kMaxPromptPlayers)
        return;
    g_prompts[player] = g;
}

const PromptGlyphs& GetPromptGlyphs(int player)
{
    static const PromptGlyphs none;
    return (player >= 0 && player < kMaxPromptPlayers) ? g_prompts[player] : none;
}

PromptArt& GetPromptArt()
{
    static PromptArt art;
    return art;
}

static int g_screenW = 640, g_screenH = 480, g_layout = 1;

void SetScreenSize(int width, int height)
{
    if (width > 0 && height > 0) {
        g_screenW = width;
        g_screenH = height;
    }
}

void GetScreenSize(int* width, int* height)
{
    *width = g_screenW;
    *height = g_screenH;
}

static float g_displayScale = 1.0f;

void SetDisplayScale(float scale)
{
    g_displayScale = scale > 0.0f ? scale : 1.0f;
}

float DisplayScale()
{
    return g_displayScale;
}

void SetSplitLayout(int layout)
{
    if (layout >= 1 && layout <= 5)
        g_layout = layout;
}

int SplitLayout()
{
    return g_layout;
}

void SetDataRoot(const std::string& dir)
{
    g_dataRoot = dir;
}

const std::string& DataRoot()
{
    return g_dataRoot;
}

void SetContentRoot(const std::string& dir)
{
    g_contentRoot = dir;
    // PSP languages (game/Language.h): the text tables and converted font sheets the importer wrote
    // there; Definitive mode only (Original mode = the PC's English and fonts). The saved language
    // comes back whenever its table is installed, the same list the Language page offers (it used to
    // need the PspLanguages item as well, so a saved French with only content/loc/fre.lang came back
    // as English after a restart). Font sheets still need the item.
    // Start-up sets the content root after the settings and the content set are loaded.
    language::SetContentRoot(dir);
    bool definitive = !dir.empty() && Settings().definitiveContent;
    language::EnableFontSheets(definitive && Content::Has(ContentItem::PspLanguages));
    language::SetLanguage(language::StartupLanguage(Settings().language, definitive));
}

const std::string& ContentRoot()
{
    return g_contentRoot;
}
}

namespace hooks {

static bool CopyOut(const std::string& s, char* buf, int size)
{
    if (!buf || size <= 0 || (int)s.size() >= size)
        return false;
    std::memcpy(buf, s.c_str(), s.size() + 1);
    return true;
}

const char* CommandLine(int argc, char** argv)
{
    static std::string s_cmd;
    s_cmd.clear();
    for (int i = 1; i < argc && argv; i++) {
        if (!argv[i])
            continue;
        if (!s_cmd.empty())
            s_cmd += ' ';
        s_cmd += argv[i];
    }
    return s_cmd.c_str();
}

const char* LocalizeText(const char* text)
{
    return language::Localize(text);
}

namespace {
signed char g_fontStyle[16] = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };   // FontManager slots
}

bool PromptFont(unsigned font)
{
    if (font >= 16 || g_fontStyle[font] < 0 || g_fontStyle[font] == 1)
        return true;
    static bool s_logged[16][8];
    int style = g_fontStyle[font] & 7;
    if (!s_logged[font][style]) {
        s_logged[font][style] = true;
        devlog::Printf("font slot %u style %d: text printed without prompt placeholders", font, (int)g_fontStyle[font]);
    }
    return false;
}

void FontSlotCleared(unsigned slot)
{
    if (slot < 16 && g_fontStyle[slot] >= 0) {
        devlog::Printf("font slot %u freed (style %d forgotten)", slot, (int)g_fontStyle[slot]);
        g_fontStyle[slot] = -1;
    }
}

bool FontLayout(unsigned slot, int style, int texW, int texH, float charW, float charH, float glyphW,
                const unsigned short* originalMap, const unsigned short** map, const void** glyphs, unsigned* glyphCount)
{
    if (slot < 16 && g_fontStyle[slot] != (signed char)style) {
        g_fontStyle[slot] = (signed char)style;
        devlog::Printf("font slot %u style %d (%s)", slot, style, style == 1 ? "prompt placeholders" : "'{' '}' are plain marks");
    }
    static_assert(sizeof(language::GlyphRecord) == 0x18, "Gfx::FontGlyph is 0x18 bytes");
    const language::GlyphRecord* g = nullptr;
    if (!glyphs || !language::FontLayout(slot, style, texW, texH, charW, charH, glyphW, originalMap, map, &g, glyphCount))
        return false;
    *glyphs = g;
    return true;
}

const void* TextureOverride(const void* header, unsigned headerSize, const char* name, unsigned dataOffset)
{
    return language::TextureOverride(header, headerSize, name, dataOffset);
}

const char* ResolveFilePath(const char* name, bool forWrite, char* buf, int bufSize)
{
    if (!name)
        return name;
    std::string native = ToNativeSeparators(name);
    std::error_code ec;
    // content-path: a converted pack of an installed item (SS_L1, *_L2, the PSP progression in
    // Definitive mode) from <user data>/content/packs, any case, before the game's own files.
    if (!forWrite && !hookstate::ContentRoot().empty()) {
        std::string base = std::filesystem::path(native).filename().string();
        if (Content::UsesConvertedPack(Content::Current(), Settings().definitiveContent, base)) {
            std::string conv = ResolveGamePath(JoinPath(hookstate::ContentRoot(), "packs"), base);
            if (!conv.empty())
                return CopyOut(conv, buf, bufSize) ? buf : name;
        }
    }
    if (forWrite || std::filesystem::exists(native, ec))
        return CopyOut(native, buf, bufSize) ? buf : name;
    // Case-insensitive lookup, relative paths against the data root (or the working folder).
    std::filesystem::path p(native);
    std::string root, rel;
    if (p.is_absolute()) {
        root = p.root_path().string();
        rel = p.relative_path().string();
    } else {
        root = hookstate::DataRoot().empty() ? std::string(".") : hookstate::DataRoot();
        rel = native;
    }
    std::string found = ResolveGamePath(root, rel);
    if (found.empty())
        return CopyOut(native, buf, bufSize) ? buf : name;
    return CopyOut(found, buf, bufSize) ? buf : name;
}

float WindowAspect(int width, int height)
{
    hookstate::SetScreenSize(width, height);
    return EngineAspect(width, height);   // the window's own shape (there is no aspect setting)
}

bool TakeDisplayResize(int* width, int* height, float* engineAspect)
{
    DisplayChange c;
    if (!GetDisplayHooks().TakePending(&c))
        return false;
    *width = c.width;
    *height = c.height;
    *engineAspect = WindowAspect(c.width, c.height);   // also records the size for HUD anchoring
    options_pages::NoteDisplayResize(c.width, c.height);   // developer log (PMR_ENH_MENU_LOG)
    return true;
}

bool KeepWindowAspect()
{
    return true;
}

bool ViewProjection(float designHalfFov43, int viewW, int viewH, float* halfFovX, float* scaleX, float* scaleY)
{
    if (viewW <= 0 || viewH <= 0 || !(designHalfFov43 > 0.0f))
        return false;
    Projection p = ComputeProjection(0, 0, viewW, viewH, designHalfFov43, true);
    *halfFovX = p.halfFovX;
    *scaleX = p.scaleX;
    *scaleY = p.scaleY;
    return true;
}

void FrustumHalfAngles(float designHalf, float scaleX, float scaleY, float* halfX, float* halfY)
{
    pmr::enh::FrustumHalfAngles(designHalf, scaleX, scaleY, halfX, halfY);
}

void ScreenProjectionScales(float scaleX, float scaleY, int viewW, int viewH, float pixelsPerUnitX, float pixelsPerUnitY,
                            float* rowX, float* rowY)
{
    pmr::enh::ScreenProjectionScales(scaleX, scaleY, viewW, viewH, pixelsPerUnitX, pixelsPerUnitY, rowX, rowY);
}

namespace {
float g_screen2DHalf[2] = { 320.0f, 240.0f };   // of the view that projected last (NoteScreen2DView)
}

void NoteScreen2DView(int viewW, int viewH, float pixelsPerUnitX, float pixelsPerUnitY)
{
    pmr::enh::ScreenExtent2D(viewW, viewH, pixelsPerUnitX, pixelsPerUnitY, &g_screen2DHalf[0], &g_screen2DHalf[1]);
}

void Screen2DBounds(float* bounds)
{
    bounds[0] = 320.0f - g_screen2DHalf[0];
    bounds[1] = 240.0f - g_screen2DHalf[1];
    bounds[2] = 320.0f + g_screen2DHalf[0];
    bounds[3] = 240.0f + g_screen2DHalf[1];
}

int SplitLayoutForPlayers(int humans)
{
    int layout = pmr::enh::SplitLayoutForPlayers(humans, Settings().twoPlayerSplit);
    hookstate::SetSplitLayout(layout);
    return layout;
}

int SplitHudForSlot(int storedLayout, int slot, int* offsetX, int* offsetY)
{
    hookstate::SetSplitLayout(storedLayout);
    HudSlot h = HudForSlot(storedLayout, slot);
    *offsetX = h.offsetX;
    *offsetY = h.offsetY;
    return h.style;
}

bool SplitOverviewView(int layout)
{
    return OverviewQuarter(layout, Settings().threePlayerView);
}

int OverviewKartFor(const int* positions, const unsigned char* human, int count, unsigned nowMs)
{
    static OverviewDirector director;
    OverviewKart karts[16];
    int n = count < 16 ? count : 16;
    for (int i = 0; i < n; i++) {
        karts[i].id = i + 1;
        karts[i].position = positions ? positions[i] : 0;
        karts[i].human = human && human[i] != 0;
    }
    return director.Update(karts, n, nowMs);
}

int ButtonMapGroup(const char* section)
{
    return ButtonMapGroupForSection(section, true);
}

int ButtonMapForDevice(int set, int deviceType, const char* deviceName)
{
    return pmr::enh::ButtonMapForDevice(set, deviceType, deviceName, true);
}

int KeyboardInputSets()
{
    return pmr::enh::KeyboardInputSets(true);
}

bool UseBuiltInButtonMaps()
{
    return false;   // the enhanced maps are complete: "unbound" stays unbound (input/Bindings.h)
}

bool SetCodeVariable(unsigned code, unsigned index, unsigned value)
{
    if (options_pages::Unchanged(code, index, value))
        return true;   // the menu's re-write of an unchanged selector value (game/OptionsPages.h)
    bool handled = options::HandleSet(code, index, value);
    options_pages::NoteSetCodeVariable(code, index, value, handled);   // developer log (PMR_ENH_MENU_LOG)
    return handled;
}

bool GetCodeVariable(unsigned code, unsigned index, unsigned* out)
{
    uint32_t v = 0;
    if (!options::HandleGet(code, index, &v))
        return false;
    *out = v;
    return true;
}

namespace {
const char* const kVolumeName[2] = { "Music", "SFX" };

int g_volumeLastDelta[2] = { 0, 0 };

uint64_t SteadyMs()
{
    return (uint64_t)std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now().time_since_epoch()).count();
}
}

unsigned AudioVolumeSet(int channel, unsigned value)
{
    volume::State& st = Settings().volume;
    int c = channel == volume::kSfx ? volume::kSfx : volume::kMusic;
    int old = st.value[c];
    int percent = volume::OnSet(&st, c, value > 1000u ? 1000 : (int)value);
    options::MarkSettingsDirty();
    options_pages::MenuLog("volume %s: set %u -> %d (was %d) | profile %d %% (original scale), gain %.4f (%.1f dB)",
                           kVolumeName[c], value, st.value[c], old, percent, volume::Gain(st.value[c]),
                           st.value[c] ? 20.0 * std::log10((double)volume::Gain(st.value[c])) : -(double)INFINITY);
    return (unsigned)percent;
}

unsigned AudioVolumeGet(int channel, unsigned percent)
{
    static int shown[2] = { -1, -1 };
    volume::State& st = Settings().volume;
    int c = channel == volume::kSfx ? volume::kSfx : volume::kMusic;
    bool changed = false;
    int v = volume::OnRead(&st, c, percent > 100u ? 100 : (int)percent, &changed);
    if (changed) {
        options::MarkSettingsDirty();
        options_pages::MenuLog("volume %s: the profile's %u %% is not this build's value: converted to %d", kVolumeName[c], percent, v);
    }
    if (v != shown[c]) {   // developer log: what the row shows (number and bar), once per change
        shown[c] = v;
        options_pages::MenuLog("volume %s: row shows \"%d\" (bar %d / 100)", kVolumeName[c], v, v);
    }
    return (unsigned)v;
}

void AudioVolumeProfiles(unsigned char* music, unsigned char* sfx, bool loaded)
{
    volume::State& st = Settings().volume;
    unsigned char* field[2] = { music, sfx };
    int in[2], percent[2];
    for (int c = 0; c < 2; c++)
        in[c] = percent[c] = *field[c] > 100 ? 100 : (int)*field[c];
    volume::Source why[2] = { volume::Source::Stored, volume::Source::Stored };
    if (loaded)
        volume::OnProfileLoaded(&st, percent, why);
    else
        volume::OnProfileDefaults(&st, percent, why);
    for (int c = 0; c < 2; c++) {
        if (why[c] != volume::Source::Stored)
            options::MarkSettingsDirty();
        if (percent[c] != in[c])
            *field[c] = (unsigned char)percent[c];
        options_pages::MenuLog("volume %s: %s %d %% -> %d (%s), profile %s %d %%", kVolumeName[c],
                               loaded ? "loaded profile" : "fresh profile, Settings.ini", in[c], st.value[c],
                               volume::SourceName(why[c]), percent[c] != in[c] ? "now" : "keeps", percent[c]);
    }
}

int AudioVolumeStep(int channel, int value, int delta)
{
    int c = channel == volume::kSfx ? volume::kSfx : volume::kMusic;
    int v = volume::Step(value, delta);
    g_volumeLastDelta[c] = delta;   // MenuButtonGo: a held key stops at the limit
    options_pages::MenuLog("volume %s: step %+d from %d -> %d", kVolumeName[c], delta, value, v);
    return v;
}

float AudioMasterVolume(int fromProfile, int channel, unsigned volumeArg)
{
    volume::State& st = Settings().volume;
    int c = channel == 0 ? volume::kMusic : volume::kSfx;
    int percent = volume::PercentFromMaster(volumeArg);
    float gain = volume::Gain(st.value[c]);
    volume::SetUserGain(c, gain);
    bool ours = fromProfile && volume::Matches(percent, st.value[c]);
    float legacy = ours ? 1.0f : (float)volumeArg / 32767.0f;   // the original's linear factor otherwise (a fade, the mute)
    options_pages::MenuLog("audio master %s: %s %u (%d %%) -> fine %d: mixer gain %.4f, linear factor %.4f",
                           kVolumeName[c], fromProfile ? "profile" : "fade", volumeArg, percent, st.value[c], gain, legacy);
    return legacy;
}

bool MenuButtonGo(const void* rule, int firstAction, int state)
{
    if (firstAction != 22 && firstAction != 23)
        return state == 3;
    static volume::MenuRepeat repeat;
    static bool stopLogged = false;
    int c = firstAction == 22 ? volume::kMusic : volume::kSfx;
    int value = Settings().volume.value[c];
    bool stop = state == 2 && volume::RepeatStops(value, g_volumeLastDelta[c]);
    bool go = repeat.Go(rule, state, SteadyMs(), stop);
    if (state == 3)
        stopLogged = false;
    if (go && state == 2)
        options_pages::MenuLog("menu repeat: held key repeats %s rule %p", kVolumeName[c], rule);
    if (stop && !stopLogged) {
        stopLogged = true;
        options_pages::MenuLog("menu repeat: held key stops, %s at %d (no action, no sound)", kVolumeName[c], value);
    }
    return go;
}

void LogicalScale(int viewW, int viewH, float* scaleX, float* scaleY)
{
    LogicalFrame f = ComputeLogicalFrame(viewW, viewH, Settings().hudStretch);
    *scaleX = f.scaleX;
    *scaleY = f.scaleY;
}

void AddLogicalOrigin(int viewW, int viewH, float scaleX, float scaleY, float* originX, float* originY)
{
    *originX += ((float)viewW - kDesignW * scaleX) * 0.5f;
    *originY += ((float)viewH - kDesignH * scaleY) * 0.5f;
}

namespace {
// The screen the HUD anchoring places for: the full-screen view, the split layout and the HUD settings.
HudScreen CurrentHudScreen()
{
    const EnhancedSettings& s = Settings();
    HudScreen screen;
    hookstate::GetScreenSize(&screen.width, &screen.height);
    screen.stretch = s.hudStretch;
    screen.layout = hookstate::SplitLayout();
    screen.overview = OverviewQuarter(screen.layout, s.threePlayerView);
    screen.params.safeAreaPercent = s.hudSafeArea;
    screen.params.hudMaxAspect = s.hudMaxAspect;
    screen.params.uiScale = HudScaleFactor(s.hudScale, screen.height, hookstate::DisplayScale());
    return screen;
}
}

bool HudPlace(const void* element, const void* groupElement, const void* iface, int kind, int menu,
              int hasOffset, float offX, float offY, const float in[4], float out[4])
{
    HudScreen screen = CurrentHudScreen();
    options_pages::NoteHudScale(screen.params.uiScale, screen.height);   // developer log (PMR_ENH_MENU_LOG)
    HudObject o;
    o.element = element;
    o.group = groupElement ? groupElement : element;
    o.iface = iface;
    o.menu = menu != 0;
    o.kind = kind == 1 ? HudObjectKind::Text : HudObjectKind::Image;
    o.raceMap = kind == 2;
    o.boxedText = kind == 3;
    // Script_Elements records start with their name (game/InterfaceRecords.h ElementRec).
    o.name = element ? ((const iface::ElementRec*)element)->name : nullptr;
    o.groupName = groupElement ? ((const iface::ElementRec*)groupElement)->name : nullptr;
    o.x = in[0];
    o.y = in[1];
    o.w = in[2];
    o.h = in[3];
    o.hasOffset = hasOffset != 0;
    o.offX = offX;
    o.offY = offY;
    HudPlacement p;
    if (!GetHudAnchors().Place(o, screen, &p))
        return false;
#if PMR_ENH_DEVELOPER
    // Developer: PMR_ENH_HUD_LOG=<file> lists every object the anchoring places, once per anchor and screen size
    // (element / group / interface pointers, flags, absolute logical rect in and out).
    static const char* hudLog = std::getenv("PMR_ENH_HUD_LOG");
    if (hudLog && *hudLog) {
        static std::set<std::tuple<const void*, const void*, int, int, int>> seen;
        if (seen.insert(std::make_tuple(element, iface, (int)p.anchor, screen.width, screen.height)).second)
            if (FILE* f = std::fopen(hudLog, "a")) {
                std::fprintf(f, "el %p grp %p if %p text %d menu %d off %d (%.1f %.1f) in %.1f %.1f %.1f %.1f anchor %d out %.1f %.1f %.1f %.1f screen %dx%d\n",
                             element, groupElement, iface, kind, menu, hasOffset, offX, offY, in[0], in[1], in[2], in[3],
                             (int)p.anchor, p.x, p.y, p.w, p.h, screen.width, screen.height);
                std::fclose(f);
            }
    }
    // Developer: PMR_ENH_HUD_FRAMES=<file> lists every object placed in every PMR_ENH_HUD_EVERY-th frame (default 60),
    // with the frame number: the placement as drawn that frame (PMR_ENH_HUD_LOG keeps only each first anchor).
    static const char* hudFrames = std::getenv("PMR_ENH_HUD_FRAMES");
    static const unsigned hudEvery = std::getenv("PMR_ENH_HUD_EVERY") ? (unsigned)std::atoi(std::getenv("PMR_ENH_HUD_EVERY")) : 60u;
    if (hudFrames && *hudFrames && hudEvery && GetHudAnchors().Frame() % hudEvery == 0)
        if (FILE* f = std::fopen(hudFrames, "a")) {
            const char* en = element ? *(const char* const*)element : 0;
            const char* gn = groupElement ? *(const char* const*)groupElement : 0;
            std::fprintf(f, "F %u el %p grp %p if %p text %d menu %d off %d (%.1f %.1f) in %.1f %.1f %.1f %.1f anchor %d out %.1f %.1f %.1f %.1f screen %dx%d name %s grpname %s\n",
                         GetHudAnchors().Frame(), element, groupElement, iface, kind, menu, hasOffset, offX, offY, in[0], in[1], in[2], in[3],
                         (int)p.anchor, p.x, p.y, p.w, p.h, screen.width, screen.height, en ? en : "-", gn ? gn : "-");
            std::fclose(f);
        }
#endif
    out[0] = p.x;
    out[1] = p.y;
    out[2] = p.w;
    out[3] = p.h;
    return true;
}

namespace {
// The emitter being drawn (HudEmitterBegin .. HudEmitterEnd) and its design -> logical map.
struct EmitterDraw { bool on = false; Transform2D map; };
EmitterDraw g_emitterDraw;
}

bool HudEmitterBegin(const void* element, const void* groupElement, const void* iface, int menu, int hasOffset,
                     float offX, float offY, float x, float y)
{
    g_emitterDraw.on = false;
    HudScreen screen = CurrentHudScreen();
    HudObject o;
    o.element = element;
    o.group = groupElement ? groupElement : element;
    o.iface = iface;
    o.menu = menu != 0;
    o.kind = HudObjectKind::Image;
    o.x = x;
    o.y = y;
    o.hasOffset = hasOffset != 0;
    o.offX = offX;
    o.offY = offY;
    g_emitterDraw.on = GetHudAnchors().EmitterMap(o, screen, &g_emitterDraw.map);
    return g_emitterDraw.on;
}

void HudEmitterEnd()
{
    g_emitterDraw.on = false;
}

void HudEmitterPoint(float* x, float* y)
{
    if (!g_emitterDraw.on)
        return;
    *x = g_emitterDraw.map.MapX(*x);
    *y = g_emitterDraw.map.MapY(*y);
}

bool MenuElementDimmed(const void* element)
{
    return options_pages::MenuElementDimmed(element);
}

bool RaceMapOffsets(int mode, float a4, float a8, float drawn[2], float authored[2])
{
    return pmr::enh::RaceMapOffsets(mode, a4, a8, drawn, authored);
}

bool SkipRequested(int kind, unsigned id)
{
    if (kind != (int)SkippableKind::LogoInterface && kind != (int)SkippableKind::ScriptSequence &&
        kind != (int)SkippableKind::Movie)
        return false;
    return GetIntroSkip().Poll((SkippableKind)kind, id);
}

void SkipScriptTimer(const void* script, int* vars, unsigned varCount, unsigned id)
{
    IntroSkip& skip = GetIntroSkip();
    unsigned var = 0;
    int end = 0;
    if (skip.InBoot() && FindScriptTimerEnd(script, vars, varCount, &var, &end) && skip.Poll(SkippableKind::BootScreen, id))
        vars[var] = end;   // the script's own timer rules fire this frame (ProcessInput, later in MoveInterface)
}

void TitleScreenStarted()
{
    GetIntroSkip().OnTitleScreen();
}

const void* OverlayInterface(const void* script)
{
    options_pages::OnCreateInterface(script);   // builds / registers the enhancement pages (game/OptionsPages.h)
    character_select::OnCreateInterface(script);   // Definitive character select: the 17-slot wheel, the PSP grid layout (game/CharacterSelect.h)
    const void* created = script ? OverlayFor(script) : script;
    // Controller join offers show only in menus (game/PadJoin.h): the live pages with a selectable element.
    join::Menus().Created(created, created && iface::HasSelectableElement(static_cast<const iface::ScriptInterface*>(created)));
    return created;
}

void InterfacePackReleased(const void* begin, unsigned size)
{
    struct Range { uintptr_t b, e; } r = { (uintptr_t)begin, (uintptr_t)begin + size };
    if (begin && size)
        DropInterfaceOverlays([](const void* page, void* ctx) {
            const Range* rr = static_cast<const Range*>(ctx);
            return (uintptr_t)page >= rr->b && (uintptr_t)page < rr->e;
        }, &r);
}

void SetKartPacks(KartPackLoadFn load, KartPackScriptFn script, KartPackReleaseFn release)
{
    character_select::SetKartPacks(load, script, release);
}

void InterfaceReleased(const void* script)
{
    character_select::OnReleaseInterface(script);
    join::Menus().Released(script);
}

static_assert(sizeof(unsigned) == sizeof(uint32_t), "the hook API passes 32-bit ids as unsigned");

void PickCpuKarts(const unsigned* ids, unsigned count, char* taken, unsigned slots, unsigned* out, unsigned seed)
{
    pmr::enh::PickCpuKarts(reinterpret_cast<const uint32_t*>(ids), count, taken, slots, reinterpret_cast<uint32_t*>(out), seed);
}

bool DefinitiveContent()
{
    return Settings().definitiveContent;
}

int ApplyContentUnlocks(CodeVariableGet get, CodeVariableSet set, void* settings)
{
    if (!get || !set || !Settings().definitiveContent)
        return 0;
    LockTruthScope truth;   // the rules read the profile's own lock state, not the cheats' answer (game/Cheats.h)
    using namespace Unlocks;
    Profile p;
    for (int cup = 1; cup < kCups; cup++)
        for (int d = 0; d < kDifficulties; d++)
            p.cupAward[cup][d] = (uint8_t)get(settings, 0x80F, (unsigned)cup, (unsigned)d);
    for (int k = 1; k < kCharacters; k++)
        p.characterLock[k] = (uint8_t)get(settings, kCvCharacterLock, (unsigned)k, 0);
    for (int l = 0; l < kLevelCount; l++) {
        p.raceLevelLock[l] = (uint8_t)get(settings, kCvRaceLevelLock, (unsigned)l, 0);
        p.timeTrialLock[l] = (uint8_t)get(settings, kCvTimeTrialLock, (unsigned)l, 0);
        p.letterHuntLock[l] = (uint8_t)get(settings, kCvLetterHuntLock, (unsigned)l, 0);
        p.clockbusterLock[l] = (uint8_t)get(settings, kCvClockbusterLock, (unsigned)l, 0);
    }
    for (int d = 0; d < kDifficulties; d++)
        p.difficultyLock[d] = (uint8_t)get(settings, kCvDifficultyLock, (unsigned)d, 0);
    // Only locked -> just unlocked: nothing is ever locked again, whatever content is installed.
    std::vector<Unlocks::Action> actions = Evaluate(p, Content::Current(), true);
    for (const Unlocks::Action& a : actions)
        set(settings, a.codeVar, a.index, kJustUnlocked);
    return (int)actions.size();
}

// ---- cheats ------------------------------------------------------------------------------------------

namespace {
int g_lockTruth = 0;

// Developer log (PMR_ENH_MENU_LOG): every lock entry the game asks about, once per change of what it reads.
void NoteLock(unsigned code, unsigned index, unsigned difficulty, unsigned real, unsigned shown, CodeVariableGet get, void* settings)
{
#if PMR_ENH_DEVELOPER
    if (!options_pages::MenuLogEnabled())
        return;
    const uint32_t mode = code == 0x85A && get ? get(settings, 0x7E9, 0, 0) : 0;
    const cheats::LockGroup g = cheats::GroupOf(code, mode);
    if (g == cheats::LockGroup::None)
        return;
    static std::map<std::tuple<unsigned, unsigned, unsigned>, std::pair<unsigned, unsigned>> seen;
    auto key = std::make_tuple(code, index, difficulty);
    auto it = seen.find(key);
    if (it != seen.end() && it->second == std::make_pair(real, shown))
        return;
    seen[key] = std::make_pair(real, shown);
    static const char* const kGroup[] = { "-", "tracks", "characters", "everything" };
    options_pages::MenuLog("lock 0x%X[%u] d%u (%s): profile %u, reads %u%s", code, index, difficulty, kGroup[(int)g], real, shown,
                           shown != real ? " (cheat)" : "");
#else
    (void)code; (void)index; (void)difficulty; (void)real; (void)shown; (void)get; (void)settings;
#endif
}
}

unsigned CheatLockValue(unsigned code, unsigned index, unsigned difficulty, unsigned value, CodeVariableGet get, void* settings)
{
    if (g_lockTruth > 0)
        return value;
    const EnhancedSettings& s = Settings();
    unsigned shown = s.cheats.AnyUnlock()
                         ? cheats::LockValue(s.cheats, s.definitiveContent, Content::Current(), code, index, difficulty, value, get, settings)
                         : value;
    NoteLock(code, index, difficulty, value, shown, get, settings);
    return shown;
}

void BeginLockTruth()
{
    g_lockTruth++;
}

void EndLockTruth()
{
    if (g_lockTruth > 0)
        g_lockTruth--;
}

// ---- split-screen-content ------------------------------------------------------------------------

static_assert(kSplitDestructibleLod == splitcontent::kSplitDestructibleLod && kSplitDestructibleShow == splitcontent::kSplitDestructibleShow
              && kSplitParticleUpdate == splitcontent::kSplitParticleUpdate && kSplitKartDetail == splitcontent::kSplitKartDetail,
              "HookApi.h SplitScreenSite = game/SplitScreenContent.h Site");

namespace {
int g_levelConditions = 0;          // TestConditions depth
int g_singlePlayerOnlyDepth = 0;    // depth of the outermost single-player-only list (0 = none open)
uint64_t g_splitAsked[splitcontent::kSiteCount] = {};
uint64_t g_splitApplied[splitcontent::kSiteCount] = {};

bool FullSplitScreenContent()
{
    const EnhancedSettings& s = Settings();
    return splitcontent::Full(s.splitScreenFull, s.definitiveContent);
}

void CountSplit(int site, bool applied)
{
    if (site < 0 || site >= splitcontent::kSiteCount)
        return;
    g_splitAsked[site]++;
    if (applied)
        g_splitApplied[site]++;
}
}

bool SplitScreenCut(int site)
{
    const bool cut = !FullSplitScreenContent();
    CountSplit(site, cut);
    return cut;
}

unsigned RaceKartLimit(unsigned humans)
{
    NoteSplitScreenContent("race load (the previous level's counts)");
    const bool full = FullSplitScreenContent();
    const uint32_t limit = splitcontent::RaceKartLimit(humans, full);
    if (humans > 1)
        CountSplit(splitcontent::kSplitRaceKarts, !full);
    devlog::Printf("split-screen content: %u human(s), kart limit %u (original %u; %s)", humans, limit,
                   splitcontent::RaceKartLimit(humans, false), full ? "Full" : "Reduced");
    return limit;
}

void BeginLevelConditions(bool singlePlayerOnly)
{
    g_levelConditions++;
    if (singlePlayerOnly && !g_singlePlayerOnlyDepth)
        g_singlePlayerOnlyDepth = g_levelConditions;
}

void EndLevelConditions()
{
    if (g_singlePlayerOnlyDepth == g_levelConditions)
        g_singlePlayerOnlyDepth = 0;
    if (g_levelConditions > 0)
        g_levelConditions--;
}

float LevelCodeValue(unsigned code, float value)
{
    if (code != splitcontent::kCodeHumanPlayers || value <= 1.0f)
        return value;
    const bool singlePlayerOnly = g_singlePlayerOnlyDepth != 0;
    const float v = splitcontent::LevelCodeValue(code, value, FullSplitScreenContent(), singlePlayerOnly);
    if (!singlePlayerOnly)
        CountSplit(splitcontent::kSplitLevelPlayerCount, v == value);
    return v;
}

bool LevelCodeSinglePlayerOnly(unsigned code)
{
    return splitcontent::SinglePlayerOnlyCode(code);
}

void NoteSplitScreenContent(const char* when)
{
#if PMR_ENH_DEVELOPER
    std::string line;
    bool any = false;
    for (int i = 0; i < splitcontent::kSiteCount; i++) {
        char item[96];
        std::snprintf(item, sizeof item, "%s%s %llu/%llu", i ? ", " : "", splitcontent::SiteName(i),
                      (unsigned long long)g_splitApplied[i], (unsigned long long)g_splitAsked[i]);
        line += item;
        any = any || g_splitAsked[i];
        g_splitAsked[i] = g_splitApplied[i] = 0;
    }
    if (any)
        devlog::Printf("split-screen content at %s: reductions applied / due: %s (%s)", when, line.c_str(),
                       FullSplitScreenContent() ? "Full" : "Reduced");
#else
    (void)when;
#endif
}

// ---- platform-branch ----------------------------------------------------------------------------

namespace {

const iface::ScriptInterface* AsScript(const void* script)
{
    return static_cast<const iface::ScriptInterface*>(script);
}

const char* ElementNameOf(const void* element)
{
    const char* name;   // Script_Elements are 0x64 bytes apart: the pointer need not be aligned
    std::memcpy(&name, static_cast<const char*>(element) + iface::kElemName, sizeof(name));
    return name;
}

const char* ElementNameAt(size_t i, const void* user)
{
    return ElementNameOf(static_cast<const char*>(AsScript(user)->elements) + i * iface::kElementSize);
}

}

int InterfacePlatformVar(const void* script)
{
    if (!script || !Settings().definitiveContent)
        return -1;
    const iface::VarTable* t = AsScript(script)->vars;
    if (!t || !t->defs)
        return -1;
    for (uint32_t i = 0; i < t->count && i < 64; i++) {
        const iface::VarDef& d = t->defs[i];
        if (d.kind != iface::kVarCode || !d.payload)
            continue;
        if (static_cast<const iface::CodeQuery*>(d.payload)->code == platform_branch::kPlatformCode)
            return (int)i;
    }
    return -1;
}

int InterfacePlatform(const void* script, const void* element, int pcValue)
{
    const bool definitive = Settings().definitiveContent;
    if (!definitive)
        return pcValue;
    platform_branch::Branch b = platform_branch::Branch::Pc;
    if (element) {
        b = platform_branch::ElementBranch(ElementNameOf(element));
    } else if (script && AsScript(script)->elements) {
        b = platform_branch::PageRuleBranch(&ElementNameAt, AsScript(script)->elementCount, script);
    }
    return platform_branch::PlatformValue(b, pcValue, Content::Current(), definitive);
}

bool InterfaceElementHidden(const void* element)
{
    if (!element)
        return false;
    return platform_branch::ElementHidden(ElementNameOf(element), Content::Current(), Settings().definitiveContent);
}

const char* ExpandPromptText(const char* text, int player)
{
    static std::string s_out;
    if (!HasPrompt(text))
        return text;
    const PromptGlyphs& g = hookstate::GetPromptGlyphs(player);
    if (!g.Accept() && !g.Back())
        return text;   // original art (keyboard defaults)
    s_out = ExpandPrompts(text, g);
    return s_out.c_str();
}

const void* ResolvePromptText(const void* text, bool wide, bool keepArt)
{
    return hookstate::GetPromptArt().Resolve(text, wide, keepArt, hookstate::GetPromptGlyphs(0));
}

bool PromptGlyphArt(unsigned c)
{
    return hookstate::GetPromptArt().HasArt(c, hookstate::GetPromptGlyphs(0));
}

void QueuePromptGlyph(unsigned c, const float cell[4], float scaleX, float scaleY, float originX, float originY,
                      int viewW, int viewH)
{
    // Print_ puts its quads in a dynamic sprite batch (CreateSpriteAligned(..., dynamic = true): Flat::Info flag 1),
    // which Interface_PC draws at scale 1 from the view's origin: the cell is in pixels already (the text was
    // scaled by m_screenScale and placed in the HUD's box when it was laid out). Scaling it again put the images
    // off screen in any window but 640x480 (a 1280x720 main menu: cell x 470 -> 865).
    (void)scaleX;
    (void)scaleY;
    (void)viewW;
    (void)viewH;
    hookstate::GetPromptArt().Queue(c, hookstate::GetPromptGlyphs(0), cell, 1.0f, 1.0f, originX, originY);
}

unsigned RandomSeed(unsigned timeSeed)
{
#if PMR_ENH_DEVELOPER
    if (const char* e = std::getenv("PMR_ENH_SEED"))
        if (*e)
            return (unsigned)std::strtoul(e, nullptr, 0);
#endif
    return timeSeed;
}

void ProbeRace(int deltaMs, const float* karts, int count, const int* world, int worldCount)
{
#if PMR_ENH_DEVELOPER
    FeedAutoDrives(deltaMs, karts, count);   // the scripted autopilots (input script "autodrive")
    static const char* path = std::getenv("PMR_ENH_PROBE");
    if (!path || !*path)
        return;
    static ProbeAccumulator acc;
    static const auto t0 = std::chrono::steady_clock::now();
    uint64_t wall = (uint64_t)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
    std::string line, events;
    bool full = acc.Frame(wall, deltaMs, karts, count, &line, world, worldCount, &events);
    if (full || !events.empty())
        if (FILE* f = std::fopen(path, "a")) {
            std::fputs(events.c_str(), f);
            if (full)
                std::fprintf(f, "%s\n", line.c_str());
            std::fclose(f);
        }
#else
    (void)deltaMs; (void)karts; (void)count; (void)world; (void)worldCount;
#endif
}

} } }
