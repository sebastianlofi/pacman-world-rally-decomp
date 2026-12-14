// HUD and menu anchoring in the engine's own 2D space: the logic behind the hud-scale, hud-origin
// and hud-draw hooks (enhancements/hooks/08-hud-anchoring.patch).
//
// How the original draws 2D (traced in the decomp):
//  - Interfaces (HUD and menus) are lists of InterfaceObjects, one per Script_Elements record of the
//    interface's Script_Interface. InterfaceManager_Process::Render (PSP name, PC 0x00456A60) calls
//    RenderInterface (0x00456680) for every active interface slot (InterfaceData), which calls
//    InterfaceObject::Render (0x00474780) for each object: it adds the slot's SetOffset
//    (InterfaceData +0x60, flag +0x92; InterfaceManager_Process::SetOffset 0x00453A30) to the
//    object's position for the duration of InterfaceObject::InternRender (0x00473D30), which adds
//    the parent object's position and size (InterfaceObject +0x238) and draws by kind:
//    DrawStandardImage (0x0046EE80, sprites), RenderText (0x0046D960 -> Gfx::Text::Print), radar /
//    map parts, sub-interfaces, emitters, 3D models (an attached Thing, +0x24C) and
//    DrawStandardGeometry (0x0046F5D0, 3D).
//  - Positions (+0x300), rotation (+0x330) and size / scale (+0x2D0) are evaluated every frame from
//    the element's animation tracks (InterfaceObject::Initialize 0x00471200), in "logical" units:
//    the 640x480 authoring space (PSP Gfx::GFX_Base::LogicalToScreen / ScreenToLogical).
//  - 2D primitives (Gfx::Interface::CreateQuadFlat 0x004BACC0 and friends) are queued per view and
//    bucket and drawn by the GL 2D routines in src/PMR/range4/unit_004C0000.cpp (0x004BF8C0 lines,
//    0x004BF9E0 integer rects / bitmap glyphs, 0x004BFC90 quads, 0x004BFF30 fans):
//    pixel = logical * view->m_screenScale + view origin (+0x228 x, +0x224 y), unless the primitive
//    is flagged screen-space (flag bit 0, GFX_Base::SetUseScreenSpace 0x004B5210).
//  - m_screenScale / m_logicalScale (Viewport +0x248 / +0x250) are set per view by
//    Cam4B9470::SetRect (0x004B9470) as (w / 640, h / 480) and its inverse: the per-axis stretch.
//
// Enhanced (this file):
//  - hud-scale: SetRect uses one uniform scale s = min(w / 640, h / 480) for both axes;
//  - hud-origin: the 2D routines add ((w - 640 s) / 2, (h - 480 s) / 2), so the 640x480 box sits
//    centred in the view; anything drawn by code (not by an interface) keeps its shape, centred;
//  - hud-draw: each interface object is moved (and, for full-screen backgrounds, scaled) in logical
//    units by HudAnchors::Place, so it lands where display/HudLayout's anchoring rule puts it.
//    The visible logical area of a w x h view is (-(w/s - 640)/2, -(h/s - 480)/2, w/s, h/s).
//  - "Stretched (Original)" HUD setting: s = (w / 640, h / 480) again and Place does nothing.
#pragma once

#include "display/HudLayout.h"

#include <cstdint>
#include <map>
#include <string>
#include <utility>

namespace pmr { namespace enh {

// pixel = logical * scale + origin (relative to the view's top-left).
struct LogicalFrame
{
    float scaleX = 1.0f, scaleY = 1.0f;
    float originX = 0.0f, originY = 0.0f;
    float ToPixelX(float x) const { return x * scaleX + originX; }
    float ToPixelY(float y) const { return y * scaleY + originY; }
    float ToLogicalX(float px) const { return (px - originX) / scaleX; }
    float ToLogicalY(float py) const { return (py - originY) / scaleY; }
};

// The mapping the hooked engine uses for a view of w x h pixels: uniform and centred, or the
// original per-axis stretch (`stretch`).
LogicalFrame ComputeLogicalFrame(int viewW, int viewH, bool stretch);
// The part of the logical space that is visible in that view.
RectF VisibleLogicalRect(int viewW, int viewH, bool stretch);

enum class HudObjectKind
{
    Image,       // sprite / window / radar: (w, h) is a size in logical units
    Text,        // (w, h) is a text scale: classified as a point, never stretched
};

struct HudObject
{
    const void* element = nullptr;  // the object's Script_Elements record: cache key
    const void* group = nullptr;    // the group root's record (the parent's, else the element's own)
    const void* iface = nullptr;    // the InterfaceData slot: cache key (two players' HUDs share records)
    bool menu = false;              // the interface has selectable parts: one centred group
    HudObjectKind kind = HudObjectKind::Image;
    float x = 0.0f, y = 0.0f;       // absolute logical position this frame (parent and SetOffset included)
    float w = 0.0f, h = 0.0f;
    bool hasOffset = false;         // SetOffset was used: a per-player interface
    float offX = 0.0f, offY = 0.0f;
    bool raceMap = false;           // the race map image (Script_Elements type 0x25), its split-screen offset included
    bool boxedText = false;         // a boxed text (Image kind, w / h = its box): see HudAnchors::Place
    const char* name = nullptr;     // the element's name (Script_Elements +0), the group root's: side by side, player
    const char* groupName = nullptr;// 2's parts are paired with player 1's by name (game/SideBySideHud.h)
};

struct HudScreen
{
    int width = 640, height = 480;  // the full-screen view (drawable pixels as the engine knows them)
    bool stretch = false;           // HUD setting "Stretched (Original)"
    int layout = 1;                 // split-screen layout (+0x504 of the view manager, game/SplitScreen.h)
    bool overview = false;          // three players: view 4 shows the race overview (ThreePlayerView)
    HudParams params;
};

struct HudPlacement
{
    float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;   // absolute logical values to draw with
    Anchor anchor = Anchor::Center;
};

// The cell an interface is anchored in: its authored area in logical units and the target
// rectangle in pixels. Per-player interfaces (SetOffset) are matched to the split-screen slot whose
// HUD offset they use (game/SplitScreen.h HudForSlot) and get that player's view.
struct HudCell
{
    RectF design;     // logical
    RectF target;     // pixels
};
HudCell CellForInterface(const HudScreen& screen, bool hasOffset, float offX, float offY);

// An object of a player's HUD drawn for the whole screen. The quarter HUD (three / four players,
// and two players side by side) is authored in a 320 x 240 cell, but player 1's HUD also holds the "fruit activated"
// message (sub-interface interface:fruitActivated: the fruit at 320, 150, its text at 320, 180), drawn once for all
// players (no other player's HUD holds it; it shows the same with only player 2 holding fruit) at the original's
// full-screen position: on the line between player 1's and player 2's views. Placed in player 1's cell it went to
// that cell's corner (side by side at 1920 x 1080: design 320, 400, three quarters down player 1's half). An object
// whose centre lies on its cell's left or right edge while inside it vertically is such an object; it is
// placed in the full-screen cell, as in one-player races. Per-player parts lie inside their cells; the dividers (lines
// longer than the cell, centres on a corner or edge) and the teleport fade (a point on a corner) keep their cells.
bool OnCellSideEdge(const RectF& rect, const RectF& designCell);

// Two players side by side use the quarter HUD stretched to each half's full height, so the divider
// line its HUD draws (divider_vert: 1 x 480 units at 320, 240, a line of the full design height) came out 1.5 times
// the window's height, centred on the bottom edge (side by side at 1920 x 1080: from 1/3 of the height down). A line
// of the full design height spans its cell's target height instead.
bool IsFullHeightLine(const HudObject& o, const RectF& rect);
Transform2D FillHeight(const Transform2D& t, const RectF& rect, const RectF& targetCell);

// A flight. An object of its own (a page without SetOffset with one object) that moves before it
// ever stood still, so its anchor was never locked: the pac-dot flier powerPellet:pacDotflier flies from the centre
// (320, 260) to the item ring (580, 99) in 30 frames. Crossing the edge band it changed anchor in flight (Center,
// Right, TopRight) and jumped by the anchors' difference (3440 x 1440: 800 pixels in one frame at design x 515).
// Once such a unit moves in small steps it is placed by FlightTransform: per axis a weight goes from its anchor
// where it started (0 = centred, or its edge) to the edge it moves to, reaching that edge's anchor when it enters
// the edge band, so its start and its end (in the band: the ring) are placed exactly as before and the flight
// between them is continuous. Units that had settled keep their locked anchor (they move on continuously with it).
// `box` is the unit's box this frame, `start` its box when it began to move.
Transform2D FlightTransform(const RectF& rect, const RectF& box, const RectF& start, const RectF& designCell,
                            const RectF& targetCell, const HudParams& params);

// The race map in split screen. The original draws ONE map for all players: only player 1's HUD
// draws its map image and radar blips (every kart's blip), and DrawStandardImage moves it by the course's
// split-screen offset (World data +0xA4 / +0xA8, game/SplitScreen.h RaceMapOffsets) to a place on the whole screen:
// across the middle of the window in three / four players (the quarters' junction), at the right edge across the
// divider in two players top / bottom. It is placed in the full-screen cell like a 1P part, its anchor from that
// rectangle by ClassifyRaceMap: on an axis where it crosses the cell's middle line (a divider) it stays centred on
// it, otherwise it goes to the edge it lies near (the edge band, as ClassifyAnchor).
Anchor ClassifyRaceMap(const RectF& rect, const RectF& designCell);

// A bar: an image that reaches both side edges of the interface's design cell but is not as tall (the menus' top
// and bottom bars, authored 800 units wide for the 640-unit cell; panels inside the safe frame do not count). Uniform scaling leaves such a bar short of the edges of a
// wider window (800 < 853 visible units at 16:9); a bar has no visible aspect, so it is stretched horizontally
// instead (README rule 4, "StretchWidth"): FillWidth widens the anchor transform `t` so that the bar spans the
// target cell plus the part it was authored to reach past the design cell's edges. Height and vertical place
// stay as the anchor puts them.
bool IsFullWidthBar(const HudObject& o, const RectF& rect, const RectF& designCell);
Transform2D FillWidth(const Transform2D& t, const RectF& rect, const RectF& designCell, const RectF& targetCell);
// A bar authored against the design cell's top or bottom edge reaches the target cell's edge on that
// side (the transform `t` stretched vertically, the bar's other edge kept where `t` puts it): with the centred group
// smaller than the cell (HUD size below 100 %, windows taller than 4:3) the top / bottom bar fills the gap and still
// backs its content. Bars not touching those edges are unchanged.
// Lines thinner than kMinEdgeBarHeight units are not extended.
const float kMinEdgeBarHeight = 16.0f;
Transform2D ExtendBarToEdge(const Transform2D& t, const RectF& rect, const RectF& designCell, const RectF& targetCell);

// Classification and placement with a small per-object cache.
//
// Objects are anchored by UNIT, never one by one: every part of a composite takes the anchor decided for the
// composite's bounding box (the union of its parts' rectangles), so a composite is never torn apart:
//  - a page without SetOffset (boot logos, title, legal text, loading screens): the whole interface is one unit,
//    classified by the edge band (the "SMART BOMB INTERACTIVE" logo halves, the title letters stay together);
//  - an in-race HUD page (SetOffset): each part drawn directly by the HUD interface is a unit, and so is each
//    sub-interface the HUD holds (item icon, drift / shield meter): its holder element lies among the HUD's own
//    elements (records 0x64 apart). HUD units are classified by ClassifyCorner (edge of their half), so the
//    four corner clusters keep the original's internal layout and distance to their corner at any aspect; a
//    sub-interface held by one of those sub-interfaces (the meters' pictures under the item ring and in the middle)
//    is a unit of its own too, so it cannot pull its holder's box across the middle;
//  - in split screen a sub-interface held by a player's HUD is placed in that player's cell: its objects carry no
//    SetOffset of their own (the holder's position has it), so they take their holder interface's;
//  - a sub-interface whose holder is not among the parts of a HUD page (the start lights: four sub-interfaces of
//    a lights interface that draws nothing itself) is a unit of its own, classified by the edge band;
//  - children of an object drawn in the same interface follow their parent's unit; full-screen images Cover;
//    menus are one centred group;
//  - bars (IsFullWidthBar) are placed with the centred group (widened by FillWidth, the top / bottom ones extended
//    by ExtendBarToEdge), and so is every unit (or object) in the full-screen cell that holds a bar, lies within a
//    bar's height or reaches into an edge bar: a menu screen is drawn by several interfaces (background, frame with
//    the bars, menu, prompt row, record icons), and anchored apart they separated as soon as the group was not the
//    full height.
class HudAnchors
{
public:
    // False = draw the object unchanged (stretched HUD, degenerate screen).
    bool Place(const HudObject& o, const HudScreen& screen, HudPlacement* out);
    // The map from design units to logical units (x' = sx x + tx, y' = sy y + ty) that the unit of
    // a particle emitter (InterfaceObject kind 4, InterfaceManager_Process::DrawEmitter) is placed with this frame:
    // the centred group for a menu, else the anchor its unit (its parent's, its page's) was given by Place, or, for
    // an emitter that is a unit of its own (no placed object holds it), the centred group. `o` is the
    // emitter as a point (kind Image, size 0). Nothing is registered: the emitter neither joins nor moves any unit.
    // Its particles are emitted and move in the original's design units (InterfaceObject::AddParticle: from the
    // emitter's position or, attach mode 3, along the interface's selected text); drawn unmapped they kept the
    // 640x480 box's place while everything else of the interface was anchored and sized by the HUD size: on the
    // main menu at HUD size 75 % the selection sparkle sat 23.9 logical units (0.6 of a drawn row) above the selected row.
    // The player cell: a menu's is its text's; any other emitter's only its holder's (a sub-interface), as the original
    // never adds an interface's own SetOffset to particles.
    // False = draw the particles unchanged (stretched HUD, degenerate screen).
    bool EmitterMap(const HudObject& o, const HudScreen& screen, Transform2D* map);
    // Once per frame: forgets objects not drawn for a while (interfaces released, packs reloaded).
    void NextFrame();
    void Clear() { m_entries.clear(); m_units.clear(); m_spans.clear(); m_rest[0].clear(); m_rest[1].clear(); m_mirror.clear(); }
    size_t CachedCount() const { return m_entries.size(); }
    unsigned Frame() const { return m_frame; }

    // Frames a unit's box must stay still before its anchor is locked (until then it is classified
    // from its current box each frame, so slide-in animations settle on the right edge).
    // A race HUD part (hudPart) of one object is unlocked again when it moves, and classified from
    // its box until it stands still again (units of several objects keep their lock). The held-fruit icons (inventory:_cherry / _watermellon / _grapes) wait hidden at
    // the HUD's centre (design 320, 212, 128 units) from the race start and fly to the top-left, next to the place
    // ring (120, 79, 32 units), when a fruit is picked up: locked at the centre, the cherry stayed Center-anchored
    // in the corner and on a wide window sat over the scene (3440 x 1440 HUD 75 %: 37 % of the width, 25 % of the
    // height instead of beside the place ring). Other units keep their lock (start lights, logos, menus).
    static const int kSettleFrames = 4;
    // When a settled race HUD part's anchor changes while it moves (a fly-in crossing from the centre into a corner),
    // its transform goes from the old anchor's to the new one's over this many frames (smoothstep), so the icon
    // keeps flying instead of jumping across a wide window. A part that jumps (moved further than its own size in
    // one frame: a new fly-in starting at the centre) takes the new anchor at once.
    static const unsigned kBlendFrames = 30;
    static const unsigned kForgetFrames = 120;
    // Interface element records (Script_Elements) are this far apart; a holder within two records of an
    // interface's drawn elements belongs to that interface.
    static const uintptr_t kRecordSpan = 0x64 * 2;

private:
    typedef std::pair<const void*, const void*> Key;   // (unit or element, root interface)
    struct Entry
    {
        Anchor anchor = Anchor::Center;     // the object's own class (Cover) or its unit's anchor
        Key unit;
        bool hudPart = false;
        RectF rect;                         // this frame's rectangle (unit box member)
        bool cover = false;                 // full-screen image: not part of the unit's box
        bool bar = false;                   // IsFullWidthBar
        bool edgeBar = false;               // a bar (not a line) on the design cell's top or bottom edge
        RectF design;                       // its cell's design rect (bars back units of the same cell)
        bool text = false;                  // unboxed text: a point
        unsigned lastSeen = 0;
    };
    struct Unit
    {
        Anchor anchor = Anchor::Center;
        bool locked = false;
        int still = 0;
        RectF last;
        bool hasLast = false;
        unsigned lastSeen = 0;
        bool hasAnchor = false;             // classified at least once
        bool settled = false;               // locked at least once (a later anchor change while moving blends)
        int members = 0;                    // members in the box at the last frame's first call
        bool blending = false;              // from `from` to the anchor's transform
        unsigned blendStart = 0;
        Transform2D from;
        bool flight = false;                // an object of its own that moved (FlightTransform)
        RectF flightStart;                  // its box where it began to move
    };
    struct Span                             // the element records an interface (InterfaceData slot) draws
    {
        uintptr_t lo = 0, hi = 0;
        bool direct = false;                // its objects are its own parts (no holder)
        Key unit;                           // else: the unit its objects belong to
        bool hudPart = false;
        bool offset = false;                // the SetOffset its objects are placed with (a sub-interface: its
        float offX = 0.0f, offY = 0.0f;     // holder's)
        unsigned lastSeen = 0;
    };
    // `holderIface`: the interface whose span holds the object's holder (a sub-interface), else null.
    void ResolveUnit(const HudObject& o, Key* unit, bool* hudPart, const void** holderIface);
    // The SetOffset the object is placed with (its own, or for a sub-interface its holder interface's).
    void ResolveOffset(const HudObject& o, const void* holderIface, bool* hasOffset, float* offX, float* offY) const;
    Anchor UnitAnchor(const Key& unit, bool hudPart, const HudCell& cell, const HudParams& params);
    // The unit's transform for its anchor `t`, part-way from the transform it had before its anchor changed.
    Transform2D UnitTransform(Unit& u, const Transform2D& t);
    bool UnitOnBar(const Key& unit, bool hudPart, const RectF& designCell) const;
    // ownHud: a HUD part's HUD interface, whose own bars (letterbox, wipe) it never lies on.
    bool RectOnBar(const RectF& rect, const RectF& designCell, const void* ownHud = nullptr) const;

    std::map<Key, Entry> m_entries;
    std::map<Key, Unit> m_units;
    std::map<const void*, Span> m_spans;
    // Side by side (game/SideBySideHud.h): each player's parts at rest (settled at an edge, design units, player 2's
    // without its mirror shift), by MirrorKey; player 2's shifts, worked out from them once a second.
    struct Rest { RectF rect; bool text = false; std::string container, name; };
    std::map<std::string, Rest> m_rest[2];
    std::map<std::string, float> m_mirror;
    // Side by side: the object as player 2's mirror, the lap times at the top, cell-edge parts in the own half.
    HudObject SideBySide(const HudObject& o, int player, bool raceMap, bool cellEdge) const;
    unsigned m_frame = 0;
};

HudAnchors& GetHudAnchors();

} }
