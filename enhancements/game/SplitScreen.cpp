#include "game/SplitScreen.h"

#include "common/Ini.h"
#include "game/HookApi.h"
#include "game/InterfaceRecords.h"
#include "input/Bindings.h"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <vector>

namespace pmr { namespace enh {

int OriginalLayoutForPlayers(int humans)
{
    switch (humans) {
    case 1: return kLayoutSingle;
    case 2: return kLayoutTwoStacked;
    case 3: return kLayoutThree;
    case 4: return kLayoutFour;
    default: return 0;   // the original leaves the layout unchanged
    }
}

int SplitLayoutForPlayers(int humans, SplitOrientation twoPlayer)
{
    if (humans == 2 && twoPlayer == SplitOrientation::Vertical)
        return kLayoutTwoSideBySide;
    return OriginalLayoutForPlayers(humans);
}

static void Set(SplitView& v, int x, int y, int w, int h, int mode)
{
    v.enabled = true;
    v.x = x;
    v.y = y;
    v.w = w;
    v.h = h;
    v.scaleMode = mode;
}

void ComputeSplitViews(int layout, int w, int h, SplitView out[kSplitViewCount], bool overview)
{
    for (int i = 0; i < kSplitViewCount; i++)
        out[i] = SplitView();
    int hw = w / 2;
    int hh = h / 2;
    switch (layout) {
    case kLayoutSingle:
        Set(out[0], 0, 0, w, h, 0);
        break;
    case kLayoutTwoStacked:
        Set(out[1], 0, 0, w, hh, 2);
        Set(out[2], 0, hh, w, hh, 2);
        break;
    case kLayoutTwoSideBySide:
        Set(out[1], 0, 0, hw, h, 1);
        Set(out[2], hw, 0, hw, h, 1);
        break;
    case kLayoutThree:
        Set(out[1], 0, 0, hw, hh, 0);
        Set(out[2], hw, 0, hw, hh, 0);
        Set(out[3], 0, hh, hw, hh, 0);
        if (overview)
            Set(out[4], hw, hh, hw, hh, 0);   // the race overview (the original leaves it off: black)
        break;
    case kLayoutFour:
        Set(out[1], 0, 0, hw, hh, 0);
        Set(out[2], hw, 0, hw, hh, 0);
        Set(out[3], 0, hh, hw, hh, 0);
        Set(out[4], hw, hh, hw, hh, 0);
        break;
    default:
        break;
    }
}

bool OverviewQuarter(int layout, ThreePlayerView view)
{
    return layout == kLayoutThree && view == ThreePlayerView::Overview;
}

int PlayerViewsForLayout(int layout)
{
    switch (layout) {
    case kLayoutSingle: return 1;
    case kLayoutTwoStacked:
    case kLayoutTwoSideBySide: return 2;
    case kLayoutThree: return 3;
    case kLayoutFour: return 4;
    default: return 0;
    }
}

int ViewForPlayer(int layout, int player)
{
    if (layout == kLayoutSingle)
        return player == 1 ? 0 : -1;
    return player >= 1 && player <= PlayerViewsForLayout(layout) ? player : -1;
}

int OverviewDirector::Update(const OverviewKart* karts, int count, uint64_t nowMs)
{
    // Best-placed kart nobody is watching; the leader when every kart is a player's.
    int best = 0, bestPos = 0, leader = 0, leaderPos = 0;
    bool targetAlive = false, targetHuman = false;
    for (int i = 0; i < count; i++) {
        const OverviewKart& k = karts[i];
        if (k.id == m_target && k.position > 0) {
            targetAlive = true;
            targetHuman = k.human;
        }
        if (k.position <= 0)
            continue;
        if (!leader || k.position < leaderPos) {
            leader = k.id;
            leaderPos = k.position;
        }
        if (!k.human && (!best || k.position < bestPos)) {
            best = k.id;
            bestPos = k.position;
        }
    }
    int want = best ? best : leader;
    // A kart nobody watches replaces a player's kart at once; otherwise the target is held (players only too).
    if (want != m_target && (!m_target || !targetAlive || (targetHuman && best) || nowMs - m_since >= m_holdMs)) {
        m_target = want;
        m_since = nowMs;
    }
    return m_target;
}

HudSlot OriginalHudForSlot(int layout, int slot)
{
    HudSlot r;
    int style = 1;
    switch (layout) {
    case 1: style = 1; break;
    case 2: case 3: style = 2; break;
    case 4: style = 3; break;
    case 5: style = 4; break;
    }
    r.style = style;
    if (style == 2) {
        r.offsetX = 0;
        r.offsetY = slot != 1 ? 0xDC : 0;
    } else if (style > 2) {
        r.offsetX = (slot == 2 || slot == 4) ? 0x140 : 0;
        r.offsetY = (slot == 3 || slot == 4) ? 0xDC : 0;
        if (slot < 1 || slot > 4) {   // "else" branch of the original: slot 4 and anything above
            r.offsetX = 0x140;
            r.offsetY = 0xDC;
        }
    }
    // Authored areas (640x480 units): full screen, a 640-wide band, a 320x240 quarter.
    float dw = style == 1 ? 640.0f : (style == 2 ? 640.0f : 320.0f);
    float dh = style == 1 ? 480.0f : 240.0f;
    r.designCell = RectF(0.0f, 0.0f, dw, dh);
    r.targetCell = RectF((float)r.offsetX, (float)r.offsetY, dw, dh);
    return r;
}

HudSlot HudForSlot(int layout, int slot)
{
    if (layout != kLayoutTwoSideBySide)
        return OriginalHudForSlot(layout, slot);
    // Left/right halves: the quarter HUD (authored for a 320-wide cell) fits the half's width; the
    // anchoring rule stretches its layout to the half's full height (top elements stay at the
    // top, bottom elements go to the bottom of the half).
    HudSlot r;
    r.style = 3;
    r.offsetX = slot == 2 ? 320 : 0;
    r.offsetY = 0;
    r.designCell = RectF(0.0f, 0.0f, 320.0f, 240.0f);
    r.targetCell = RectF((float)r.offsetX, 0.0f, 320.0f, 480.0f);
    return r;
}

HudCellPx HudCellForSlot(int layout, int slot, int screenW, int screenH)
{
    HudSlot h = HudForSlot(layout, slot);
    HudCellPx c;
    c.style = h.style;
    c.design = h.designCell;
    float sx = (float)screenW / kDesignW, sy = (float)screenH / kDesignH;
    c.target = RectF(h.targetCell.x * sx, h.targetCell.y * sy, h.targetCell.w * sx, h.targetCell.h * sy);
    return c;
}

bool RaceMapOffsets(int layout, float a4, float a8, float drawn[2], float authored[2])
{
    drawn[0] = drawn[1] = authored[0] = authored[1] = 0.0f;
    if (layout < kLayoutTwoStacked || layout > kLayoutFour)
        return false;
    drawn[0] = layout >= kLayoutThree ? a4 : 0.0f;   // the engine's own switch on the mode
    drawn[1] = a8;
    authored[0] = HudForSlot(layout, 1).style >= 3 ? a4 : 0.0f;
    authored[1] = a8;
    return true;
}

Projection ProjectionForView(const SplitView& v, float designHalfFovX43)
{
    return ComputeProjection(v.x, v.y, v.w, v.h, designHalfFovX43, true);
}

int LeadingPlayersWithDevices(const EnhancedSettings& s, unsigned padMask)
{
    int n = 1;   // player 1: the keyboard (attached to every input set) and the first controller
    for (int p = 1; p < kMaxLocalPlayers; p++) {
        bool keys = s.devices[p].keyboard && !s.keyboard[p].Empty();
        bool pad = (padMask >> p) & 1u;
        if (!keys && !pad)
            break;
        n++;
    }
    return n;
}

bool MultiplayerMenuOffered(int playersWithDevices)
{
    return playersWithDevices >= 2;
}

std::string FormatViewProbe(int playerMode, int cameras, const int* views, int viewCount, bool changesOnly)
{
    char buf[160];
    std::snprintf(buf, sizeof buf, "views mode %d cams %d", playerMode, cameras);
    std::string out = buf;
    for (int i = 0; views && i < viewCount; i++) {
        const int* v = views + (size_t)i * kViewProbeValues;
        if (!v[kViewOn])
            continue;
        std::snprintf(buf, sizeof buf, " | v%d %d,%d %dx%d p %d set %d", i, v[kViewX], v[kViewY], v[kViewW], v[kViewH],
                      v[kViewPlayer], v[kViewInputSet]);
        out += buf;
        if (!changesOnly) {
            if (v[kViewThing] == 1) {
                double x = v[kViewVelX] / 100.0, y = v[kViewVelY] / 100.0, z = v[kViewVelZ] / 100.0;
                std::snprintf(buf, sizeof buf, " speed %.1f", std::sqrt(x * x + y * y + z * z));
            } else {
                std::snprintf(buf, sizeof buf, " speed -");
            }
            out += buf;
            std::snprintf(buf, sizeof buf, " acc %d", v[kViewAccel]);
            out += buf;
        }
    }
    return out;
}

namespace {
unsigned (*s_padMask)() = nullptr;
unsigned PadMask()
{
    return s_padMask ? s_padMask() : 0u;
}
}

void SetPadMaskSource(unsigned (*source)())
{
    s_padMask = source;
}

namespace hooks {

unsigned LocalPlayersWithDevices()
{
    return (unsigned)LeadingPlayersWithDevices(Settings(), PadMask());
}

namespace {
// Developer log time: milliseconds since the first call (the view probe calls it from the first frame on).
long long ProbeMs()
{
    static const auto s_start = std::chrono::steady_clock::now();
    return (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - s_start).count();
}

// Developer builds (PMR_ENH_VIEW_LOG): a page trace for the scripted menu runs. A page is logged with its first element
// names when its rules are evaluated again after half a second or more without (the menus evaluate the shown pages'
// rules every frame).
void NotePage(const void* script)
{
#if PMR_ENH_DEVELOPER
    static const char* path = std::getenv("PMR_ENH_VIEW_LOG");
    if (!path || !*path || !script)
        return;
    static std::map<const void*, std::chrono::steady_clock::time_point> s_seen;
    auto now = std::chrono::steady_clock::now();
    auto it = s_seen.find(script);
    bool enter = it == s_seen.end() || now - it->second > std::chrono::milliseconds(500);
    s_seen[script] = now;
    if (!enter)
        return;
    const iface::ScriptInterface* sc = static_cast<const iface::ScriptInterface*>(script);
    std::string names;
    for (uint32_t i = 0; sc->elements && i < sc->elementCount && i < 6; i++) {
        const char* name;
        std::memcpy(&name, static_cast<const char*>(sc->elements) + i * iface::kElementSize + iface::kElemName, sizeof(name));
        names += " ";
        names += name ? name : "?";
    }
    if (FILE* f = std::fopen(path, "a")) {
        std::fprintf(f, "ms %lld page %p (%u elements):%s\n", ProbeMs(), script, (unsigned)sc->elementCount, names.c_str());
        std::fclose(f);
    }
#else
    (void)script;
#endif
}
}

int InterfaceMultiplayerVar(const void* script)
{
    NotePage(script);
    // Pages are records of the interface pack: look each one up once (the main menu is one page of entry 2). The pack
    // is freed and loaded again, so a later page can get an earlier page's address: an entry counts only while the
    // page's element array, element count and variable table are the ones it was made from (otherwise the main
    // menu took the splash page's address, read its -1 and skipped the number-of-players page).
    struct Entry { const void* elements; uint32_t elementCount; const void* vars; int var; };
    static std::map<const void*, Entry> s_cache;
    if (!script)
        return -1;
    const iface::ScriptInterface* sc = static_cast<const iface::ScriptInterface*>(script);
    auto it = s_cache.find(script);
    if (it != s_cache.end() && it->second.elements == sc->elements && it->second.elementCount == sc->elementCount
        && it->second.vars == static_cast<const void*>(sc->vars))
        return it->second.var;
    int var = -1;
    bool race = false;
    for (uint32_t i = 0; sc->elements && i < sc->elementCount && i < 256 && !race; i++) {
        const char* name;   // Script_Elements are 0x64 bytes apart: the pointer need not be aligned
        std::memcpy(&name, static_cast<const char*>(sc->elements) + i * iface::kElementSize + iface::kElemName, sizeof(name));
        race = name && std::strcmp(name, kMainMenuRaceElement) == 0;
    }
    const iface::VarTable* t = sc->vars;
    for (uint32_t i = 0; race && t && t->defs && i < t->count && i < 64; i++) {
        const iface::VarDef& d = t->defs[i];
        if (d.kind == iface::kVarCode && d.payload && static_cast<const iface::CodeQuery*>(d.payload)->code == kBuildTypeCode) {
            var = (int)i;
            break;
        }
    }
    s_cache[script] = Entry{sc->elements, sc->elementCount, sc->vars, var};
    return var;
}

int InterfaceMultiplayerValue(int value)
{
    int players = (int)LocalPlayersWithDevices();
    int v = MultiplayerMenuOffered(players) ? kBuildTypeRelease : value;
#if PMR_ENH_DEVELOPER
    static int s_logged = -1;
    static const char* path = std::getenv("PMR_ENH_VIEW_LOG");
    if (path && *path && players != s_logged) {
        s_logged = players;
        if (FILE* f = std::fopen(path, "a")) {
            std::fprintf(f, "main menu: players with devices %d -> build type reads %d (data %d)\n", players, v, value);
            std::fclose(f);
        }
    }
#endif
    return v;
}

namespace {

struct MapReload
{
    std::string signature;      // the engine maps the game has (Settings.ini at start-up, then each reload)
    bool started = false;
    int frame = 0;
    std::vector<std::string> sections, keys, values;   // the lines ButtonMapLine hands out (key empty: section)
};

MapReload& Reload()
{
    static MapReload r;
    return r;
}

Ini EngineMaps()
{
    Ini ini;
    const EnhancedSettings& s = Settings();
    WritePlayerButtonMaps(s.keyboard, s.gamepad, s.devices, &ini);
    return ini;
}

}

bool TakeButtonMapReload()
{
    MapReload& r = Reload();
    if (r.started && ++r.frame < 15)   // about four checks a second
        return false;
    r.frame = 0;
    Ini ini = EngineMaps();
    std::string sig = ini.ToString();
    if (!r.started) {   // Game::Init read Settings.ini, written from these settings by Startup
        r.started = true;
        r.signature = sig;
        return false;
    }
    if (sig == r.signature)
        return false;
    r.signature = sig;
    r.sections.clear();
    r.keys.clear();
    r.values.clear();
    // Every map the engine has (keyboards 1-4, joysticks 1-4), also the empty ones: WriteEngineButtonMap leaves out a
    // section without bindings, and the reload must clear that map. Upper case like the engine's INI reader.
    auto upper = [](std::string t) {
        for (char& c : t)
            if (c >= 'a' && c <= 'z')
                c = (char)(c - 'a' + 'A');
        return t;
    };
    for (int kind = 0; kind < 2; kind++)
        for (int p = 1; p <= kMaxLocalPlayers; p++) {
            std::string name = upper(std::string("ButtonMap ") + (kind ? "Joystick" : "Keyboard") + std::to_string(p));
            r.sections.push_back(name);
            r.keys.push_back(std::string());
            r.values.push_back(std::string());
            for (const Ini::Section& sec : ini.Sections()) {
                if (upper(sec.name) != name)
                    continue;
                for (const Ini::Entry& e : sec.entries) {
                    if (e.key.empty())
                        continue;
                    r.sections.push_back(name);
                    r.keys.push_back(upper(e.key));
                    r.values.push_back(upper(e.value));
                }
            }
        }
#if PMR_ENH_DEVELOPER
    if (const char* log = std::getenv("PMR_ENH_VIEW_LOG"))
        if (FILE* f = *log ? std::fopen(log, "a") : nullptr) {
            std::fprintf(f, "buttonmaps reload: %d lines\n", (int)r.sections.size());
            for (size_t i = 0; i < r.sections.size(); i++)
                if (!r.keys[i].empty())
                    std::fprintf(f, "  [%s] %s = %s\n", r.sections[i].c_str(), r.keys[i].c_str(), r.values[i].c_str());
            std::fclose(f);
        }
#endif
    return true;
}

bool ButtonMapLine(int i, const char** section, const char** key, const char** value)
{
    MapReload& r = Reload();
    if (i < 0 || (size_t)i >= r.sections.size())
        return false;
    *section = r.sections[(size_t)i].c_str();
    *key = r.keys[(size_t)i].empty() ? nullptr : r.keys[(size_t)i].c_str();
    *value = r.values[(size_t)i].c_str();
    return true;
}

void ProbeViews(int playerMode, int cameras, const int* views, int viewCount)
{
#if PMR_ENH_DEVELOPER
    static const char* path = std::getenv("PMR_ENH_VIEW_LOG");
    if (!path || !*path)
        return;
    static unsigned long long s_frame = 0;
    static std::string s_last;
    s_frame++;
    std::string key = FormatViewProbe(playerMode, cameras, views, viewCount, true);
    bool changed = key != s_last;
    if (!changed && s_frame % 30)   // the speeds twice a second, the layout and camera owners on every change
        return;
    s_last = key;
    if (FILE* f = std::fopen(path, "a")) {
        long long ms = ProbeMs();
        std::fprintf(f, "frame %llu ms %lld players-with-devices %u pads 0x%X%s %s\n", s_frame, ms, LocalPlayersWithDevices(),
                     PadMask(), changed ? " CHANGE" : "", FormatViewProbe(playerMode, cameras, views, viewCount, false).c_str());
        std::fclose(f);
    }
#else
    (void)playerMode;
    (void)cameras;
    (void)views;
    (void)viewCount;
#endif
}

}

} }
