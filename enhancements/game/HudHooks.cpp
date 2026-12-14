#include "game/HudHooks.h"
#include "game/SideBySideHud.h"
#include "game/SplitScreen.h"

#include <algorithm>
#include <cmath>

namespace pmr { namespace enh {

LogicalFrame ComputeLogicalFrame(int viewW, int viewH, bool stretch)
{
    LogicalFrame f;
    if (viewW <= 0 || viewH <= 0)
        return f;
    float sx = (float)viewW / kDesignW;
    float sy = (float)viewH / kDesignH;
    if (stretch) {
        f.scaleX = sx;
        f.scaleY = sy;
        return f;
    }
    float s = std::min(sx, sy);
    f.scaleX = f.scaleY = s;
    f.originX = ((float)viewW - kDesignW * s) * 0.5f;
    f.originY = ((float)viewH - kDesignH * s) * 0.5f;
    return f;
}

RectF VisibleLogicalRect(int viewW, int viewH, bool stretch)
{
    LogicalFrame f = ComputeLogicalFrame(viewW, viewH, stretch);
    float x0 = f.ToLogicalX(0.0f), y0 = f.ToLogicalY(0.0f);
    return RectF(x0, y0, f.ToLogicalX((float)viewW) - x0, f.ToLogicalY((float)viewH) - y0);
}

HudCell CellForInterface(const HudScreen& screen, bool hasOffset, float offX, float offY)
{
    HudCell c;
    c.design = RectF(0.0f, 0.0f, kDesignW, kDesignH);
    c.target = RectF(0.0f, 0.0f, (float)screen.width, (float)screen.height);
    if (!hasOffset || screen.layout <= kLayoutSingle)
        return c;
    SplitView views[kSplitViewCount], views43[kSplitViewCount];
    ComputeSplitViews(screen.layout, screen.width, screen.height, views, screen.overview);
    ComputeSplitViews(screen.layout, (int)kDesignW, (int)kDesignH, views43, screen.overview);
    for (int slot = 1; slot <= 4; slot++) {
        HudSlot h = HudForSlot(screen.layout, slot);
        if (std::fabs((float)h.offsetX - offX) > 0.5f || std::fabs((float)h.offsetY - offY) > 0.5f)
            continue;
        if (slot >= kSplitViewCount || !views[slot].enabled)
            break;
        // The HUD style's authored area, at the player's view as the original draws it on its 640 x 480 screen.
        // The view's origin, not the offset. The bottom row's HUDs have offset y 220 while their view
        // starts at 240: the original draws them 20 units above their view. With the cell at the offset they were
        // placed 20 units (times the scale) lower than the original has them in their view: player 2's speed
        // gauge (top / bottom, design y 377.5..462.5 + 20) reached 2.5 units below the window.
        c.design = RectF((float)views43[slot].x, (float)views43[slot].y, h.designCell.w, h.designCell.h);
        c.target = RectF((float)views[slot].x, (float)views[slot].y, (float)views[slot].w, (float)views[slot].h);
        return c;
    }
    return c;
}

static RectF ElementRect(const HudObject& o)
{
    if (o.kind == HudObjectKind::Image)
        return RectF(o.x - o.w * 0.5f, o.y - o.h * 0.5f, o.w, o.h);
    return RectF(o.x, o.y, 0.0f, 0.0f);
}

void HudAnchors::ResolveUnit(const HudObject& o, Key* unit, bool* hudPart, const void** holderIface)
{
    *holderIface = nullptr;
    bool hud = o.hasOffset && !o.menu;
    const void* holder = o.group && o.group != o.element ? o.group : nullptr;
    if (!holder) {
        // A part drawn directly by its interface: a HUD page's parts are units of their own, any other page is one unit.
        *unit = hud ? Key(o.element, o.iface) : Key(o.iface, o.iface);
        *hudPart = hud;
        return;
    }
    // A child of an object of the same interface follows its parent.
    auto parent = m_entries.find(Key(holder, o.iface));
    if (parent != m_entries.end()) {
        *unit = parent->second.unit;
        *hudPart = parent->second.hudPart;
        return;
    }
    // A sub-interface: its holder is an element of the interface that holds it.
    uintptr_t h = (uintptr_t)holder;
    for (auto& s : m_spans) {
        const Span& sp = s.second;
        if (s.first == o.iface || h + kRecordSpan < sp.lo || h > sp.hi + kRecordSpan)
            continue;
        *holderIface = s.first;
        if (sp.direct) {
            *unit = Key(sp.hudPart ? holder : s.first, s.first);
            *hudPart = sp.hudPart;
        } else if (sp.hudPart) {
            // A sub-interface held by one of the race HUD's sub-interfaces is a unit of its own, like
            // the HUD's own sub-interfaces. The drift / shield meters (a bar, its end caps, three 33-unit icons at
            // x 143..247, y 401..450) each hold a sub-interface whose picture lies elsewhere (183 units at 499..683,
            // 49..233 under the item ring; 108 units at 315..424, 108..217 in the middle): in the meter's unit it
            // widened the meter's box past the middle, so the meter was anchored Right or Bottom (centred) instead of
            // BottomLeft and stayed at its 4:3 place while its cluster went to the left edge (21:9).
            *unit = Key(holder, s.first);
            *hudPart = true;
        } else {
            *unit = sp.unit;
            *hudPart = sp.hudPart;
        }
        return;
    }
    *unit = Key(holder, o.iface);
    *hudPart = false;
}

Anchor HudAnchors::UnitAnchor(const Key& key, bool hudPart, const HudCell& cell, const HudParams& params)
{
    Unit& u = m_units[key];
    bool fresh = u.lastSeen != m_frame || !u.hasLast;
    u.lastSeen = m_frame;
    if (u.locked && !hudPart && !u.flight)
        return u.anchor;
    // The unit's box: its members drawn this frame or the last few (members drawn on alternate frames still count).
    // Sized members and text points count; images without a size (pie slices and bars sized when drawn, unused
    // parts parked at 0,0) count as points only when the unit has nothing else.
    RectF box;
    bool any = false, screen = false;
    int members = 0;
    for (int pass = 0; pass < 2 && !any; pass++)
        for (auto& e : m_entries) {
            const Entry& m = e.second;
            if (m.unit != key || m_frame - m.lastSeen > 2)
                continue;
            if (m.cover) {
                screen = true;
                continue;
            }
            if (pass == 0 && !m.text && !(m.rect.w > 0.0f && m.rect.h > 0.0f))
                continue;
            members++;
            if (!any) {
                box = m.rect;
                any = true;
                continue;
            }
            float x0 = std::min(box.x, m.rect.x), y0 = std::min(box.y, m.rect.y);
            float x1 = std::max(box.Right(), m.rect.Right()), y1 = std::max(box.Bottom(), m.rect.Bottom());
            box = RectF(x0, y0, x1 - x0, y1 - y0);
        }
    if (!any)
        return u.anchor;
    bool moved = !u.hasLast || std::fabs(box.x - u.last.x) > 0.01f || std::fabs(box.y - u.last.y) > 0.01f ||
                 std::fabs(box.w - u.last.w) > 0.01f || std::fabs(box.h - u.last.h) > 0.01f;
    bool sameMembers = members == u.members;
    RectF prev = u.last;                    // last frame's box (the step test below)
    bool hadPrev = u.hasLast;
    if (fresh)
        u.members = members;
    if (!hudPart && fresh && hadPrev && moved && sameMembers && members == 1) {
        // An object of its own that moves in small steps (less than its own size a frame) before it
        // ever stood still flies: placed by FlightTransform from where it began. A jump starts a new flight there.
        // A unit that had settled keeps its locked anchor (it moves on continuously with it: a loading screen's
        // Pac-Man dropping in, the speed text).
        bool step = std::fabs(box.CenterX() - prev.CenterX()) <= std::max(std::max(box.w, prev.w), 1.0f) &&
                    std::fabs(box.CenterY() - prev.CenterY()) <= std::max(std::max(box.h, prev.h), 1.0f);
        if (step && !u.flight && !u.settled) {
            u.flight = true;
            u.flightStart = prev;
        } else if (!step && u.flight) {
            u.flightStart = box;
        }
    }
    if (u.locked) {
        // A race HUD part of one object (only those and flights get here locked) whose box moves is classified again
        // (see kSettleFrames), counted once per frame like the lock. Units of several objects keep the lock: their
        // box also changes when members come or go (a page drawn again, pieces appearing) or one part animates across
        // the middle (the split-screen pac-dot meters' parts: unlocked, they went from their player's corner to the
        // centre).
        if (fresh)
            u.last = box;
        if (!fresh || !moved || !sameMembers || members != 1)
            return u.anchor;
        u.locked = false;
    }
    Anchor a = hudPart ? ClassifyCorner(box, cell.design) : ClassifyAnchor(box, cell.design);
    a = a == Anchor::StretchFill ? Anchor::Center : a;
    // A unit that holds a full-screen picture of its own (a Cover member: a splash screen's
    // background, glow and fade) is a whole screen's composition, authored around the 4:3 middle: the centred group.
    // Classified by its box, the boot splash (splash_SBI: logo target, "SBI" halves at x 123..627, a bomb flying in
    // from 100, -200) went from Center to Right the frame its bomb left the left edge band (frame 491 of the boot):
    // the whole logo jumped 336 logical units (980 px at 3440 x 1400, HUD 75 %), and on its first frame, before its
    // members came together, its parts were drawn apart (target Center, halves Bottom / BottomRight).
    if (screen && !hudPart)
        a = Anchor::Center;
    if (hudPart && u.hasAnchor && a != u.anchor) {
        // A part that had settled and moves on (less than its own size since the last frame): blend
        // from where it was drawn. Not while a unit is still coming together (its first anchors stay instant).
        bool step = u.settled && hadPrev && std::fabs(box.CenterX() - prev.CenterX()) <= std::max(std::max(box.w, prev.w), 1.0f) &&
                    std::fabs(box.CenterY() - prev.CenterY()) <= std::max(std::max(box.h, prev.h), 1.0f);
        if (step) {
            u.from = UnitTransform(u, AnchorTransform(box, cell.design, cell.target, u.anchor, params));
            u.blendStart = m_frame;
        }
        u.blending = step;
    }
    u.anchor = a;
    u.hasAnchor = true;
    // Lock once the box has stood still for a while (counted once per frame).
    if (fresh) {
        u.still = moved ? 0 : u.still + 1;
        u.last = box;
        u.hasLast = true;
        if (u.still >= kSettleFrames)
            u.locked = u.settled = true;
    }
    return u.anchor;
}

Transform2D HudAnchors::UnitTransform(Unit& u, const Transform2D& t)
{
    if (!u.blending)
        return t;
    unsigned n = m_frame - u.blendStart;
    if (n >= kBlendFrames) {
        u.blending = false;
        return t;
    }
    float s = (float)n / (float)kBlendFrames;
    s = s * s * (3.0f - 2.0f * s);
    Transform2D x;
    x.sx = u.from.sx + (t.sx - u.from.sx) * s;
    x.sy = u.from.sy + (t.sy - u.from.sy) * s;
    x.tx = u.from.tx + (t.tx - u.from.tx) * s;
    x.ty = u.from.ty + (t.ty - u.from.ty) * s;
    return x;
}

Anchor ClassifyRaceMap(const RectF& e, const RectF& d)
{
    if (d.w <= 0.0f || d.h <= 0.0f)
        return Anchor::Center;
    float bandX = d.w * kEdgeBand, bandY = d.h * kEdgeBand;
    bool crossX = e.x < d.CenterX() && e.Right() > d.CenterX();
    bool crossY = e.y < d.CenterY() && e.Bottom() > d.CenterY();
    bool nearL = e.x - d.x < bandX, nearR = d.Right() - e.Right() < bandX;
    bool nearT = e.y - d.y < bandY, nearB = d.Bottom() - e.Bottom() < bandY;
    int col = crossX || nearL == nearR ? 1 : (nearL ? 0 : 2);
    int row = crossY || nearT == nearB ? 1 : (nearT ? 0 : 2);
    static const Anchor table[3][3] = {
        { Anchor::TopLeft, Anchor::Top, Anchor::TopRight },
        { Anchor::Left, Anchor::Center, Anchor::Right },
        { Anchor::BottomLeft, Anchor::Bottom, Anchor::BottomRight },
    };
    return table[row][col];
}

bool OnCellSideEdge(const RectF& r, const RectF& d)
{
    float cx = r.CenterX(), cy = r.CenterY();
    // Lines longer than the cell (the dividers, 640 / 480 units) keep their cells: their placement there is the
    // original's line between the views.
    if (r.w > d.w || r.h > d.h)
        return false;
    return cy > d.y + 0.5f && cy < d.Bottom() - 0.5f && (std::fabs(cx - d.x) <= 0.5f || std::fabs(cx - d.Right()) <= 0.5f);
}

bool IsFullHeightLine(const HudObject& o, const RectF& r)
{
    return o.kind == HudObjectKind::Image && r.w > 0.0f && r.w < kMinEdgeBarHeight && r.h >= kDesignH - 0.5f;
}

Transform2D FillHeight(const Transform2D& t, const RectF& r, const RectF& target)
{
    Transform2D x = t;
    if (r.h <= 0.0f)
        return x;
    x.sy = target.h / r.h;
    x.ty = target.y - r.y * x.sy;
    return x;
}

// The anchor column (row) of a box on one axis, as ClassifyAnchor decides it: -1 low edge, 0 centred, 1 high edge.
static int EdgeSide(float lo, float hi, float dlo, float dhi, float band)
{
    bool nearLo = lo - dlo < band, nearHi = dhi - hi < band;
    return nearLo == nearHi ? 0 : (nearLo ? -1 : 1);
}

// The flight weight on one axis: the edge side in the edge band (as EdgeSide), 0 at `knot` (the centre of the box
// where it began to move, or the cell's middle when it began at an edge), linear in the box centre between them.
static float FlightWeight(float lo, float hi, float dlo, float dhi, float band, float knot)
{
    int side = EdgeSide(lo, hi, dlo, dhi, band);
    if (side != 0 || (lo - dlo < band && dhi - hi < band))
        return (float)side;
    float c = (lo + hi) * 0.5f, half = (hi - lo) * 0.5f;
    float cHi = dhi - band - half, cLo = dlo + band + half;   // centres where the box reaches the edge bands
    if (c >= knot)
        return cHi > knot ? std::min(1.0f, (c - knot) / (cHi - knot)) : 1.0f;
    return cLo < knot ? -std::min(1.0f, (knot - c) / (knot - cLo)) : -1.0f;
}

Transform2D FlightTransform(const RectF& r, const RectF& box, const RectF& start, const RectF& d, const RectF& t,
                            const HudParams& params)
{
    float bandX = d.w * kEdgeBand, bandY = d.h * kEdgeBand;
    float kx = EdgeSide(start.x, start.Right(), d.x, d.Right(), bandX) == 0 ? start.CenterX() : d.CenterX();
    float ky = EdgeSide(start.y, start.Bottom(), d.y, d.Bottom(), bandY) == 0 ? start.CenterY() : d.CenterY();
    float wx = FlightWeight(box.x, box.Right(), d.x, d.Right(), bandX, kx);
    float wy = FlightWeight(box.y, box.Bottom(), d.y, d.Bottom(), bandY, ky);
    static const Anchor table[3][3] = {
        { Anchor::TopLeft, Anchor::Top, Anchor::TopRight },
        { Anchor::Left, Anchor::Center, Anchor::Right },
        { Anchor::BottomLeft, Anchor::Bottom, Anchor::BottomRight },
    };
    int col = wx < 0.0f ? 0 : 2, row = wy < 0.0f ? 0 : 2;
    float ax = std::fabs(wx), ay = std::fabs(wy);
    // The anchors' transforms at the four corners of the weights, mixed bilinearly (each is exact at its corner).
    Transform2D c = AnchorTransform(r, d, t, table[1][1], params);
    Transform2D h = ax > 0.0f ? AnchorTransform(r, d, t, table[1][col], params) : c;
    Transform2D v = ay > 0.0f ? AnchorTransform(r, d, t, table[row][1], params) : c;
    Transform2D hv = ax > 0.0f && ay > 0.0f ? AnchorTransform(r, d, t, table[row][col], params) : (ax > 0.0f ? h : v);
    float k0 = (1.0f - ax) * (1.0f - ay), k1 = ax * (1.0f - ay), k2 = (1.0f - ax) * ay, k3 = ax * ay;
    Transform2D x;
    x.sx = c.sx * k0 + h.sx * k1 + v.sx * k2 + hv.sx * k3;
    x.sy = c.sy * k0 + h.sy * k1 + v.sy * k2 + hv.sy * k3;
    x.tx = c.tx * k0 + h.tx * k1 + v.tx * k2 + hv.tx * k3;
    x.ty = c.ty * k0 + h.ty * k1 + v.ty * k2 + hv.ty * k3;
    return x;
}

bool IsFullWidthBar(const HudObject& o, const RectF& r, const RectF& design)
{
    return o.kind == HudObjectKind::Image && r.h > 0.0f && r.h < design.h * 0.95f && r.x <= design.x + 0.5f &&
           r.Right() >= design.Right() - 0.5f;
}

Transform2D FillWidth(const Transform2D& t, const RectF& r, const RectF& design, const RectF& target)
{
    // The bar's place on screen as its anchor puts it (uniform scale), then widened so that it reaches both
    // edges of the target cell, keeping the part it was authored to reach past the design cell's edges.
    float s = t.sx;
    float left = std::min(t.MapX(r.x), target.x - std::max(0.0f, design.x - r.x) * s);
    float right = std::max(t.MapX(r.Right()), target.Right() + std::max(0.0f, r.Right() - design.Right()) * s);
    Transform2D x = t;
    if (r.w <= 0.0f || right <= left)
        return x;
    x.sx = (right - left) / r.w;
    x.tx = left - r.x * x.sx;
    return x;
}

Transform2D ExtendBarToEdge(const Transform2D& t, const RectF& r, const RectF& design, const RectF& target)
{
    // A bar authored against the design cell's top (bottom) edge: its top (bottom) goes to the target cell's edge when
    // the centred group leaves a gap there (HUD size below 100 %, windows taller than 4:3); the other edge stays where
    // the group puts it, so the bar stays with the content it backs. Never moved inward.
    if (r.h < kMinEdgeBarHeight)
        return t;   // a line (separator, divider) stays a line
    float top = t.MapY(r.y), bottom = t.MapY(r.Bottom());
    if (r.y <= design.y + 0.5f)
        top = std::min(top, target.y);
    if (r.Bottom() >= design.Bottom() - 0.5f)
        bottom = std::max(bottom, target.Bottom());
    Transform2D x = t;
    x.sy = (bottom - top) / r.h;
    x.ty = top - r.y * x.sy;
    return x;
}

bool HudAnchors::UnitOnBar(const Key& key, bool hudPart, const RectF& design) const
{
    // The unit's box (its members drawn this frame or the last two, full-screen pictures left out) and the bars drawn
    // in the same design cell in that time: the unit holds a bar, or lies on one (RectOnBar: a prompt row on the
    // bottom bar, a cursor on a loading line).
    RectF box;
    bool any = false;
    for (auto& e : m_entries) {
        const Entry& m = e.second;
        if (m.cover || m.unit != key || m_frame - m.lastSeen > 2)
            continue;
        if (m.bar)
            return true;
        if (!any) {
            box = m.rect;
            any = true;
            continue;
        }
        float x0 = std::min(box.x, m.rect.x), y0 = std::min(box.y, m.rect.y);
        float x1 = std::max(box.Right(), m.rect.Right()), y1 = std::max(box.Bottom(), m.rect.Bottom());
        box = RectF(x0, y0, x1 - x0, y1 - y0);
    }
    // A HUD part never lies on its own HUD's bars: its corner cluster keeps its corner. The 1P battle
    // HUD's letterbox bars (a sub-interface of the HUD, parked at y -240..0 and 480..720, closed over the screen as a
    // wipe) pulled the weapon box (its pop-in frames reach up to y -19: on the parked top bar) into the centred group
    // for good, at its 4:3 place while the rest of its top-right cluster went to the corner, and during each wipe both
    // corner clusters slid to their 4:3 places and back (1P battle, 16:9 and wider). A menu page's own bars (another
    // interface) still hold the prompts and records that lie on them.
    return any && RectOnBar(box, design, hudPart ? key.second : nullptr);
}

bool HudAnchors::RectOnBar(const RectF& box, const RectF& design, const void* ownHud) const
{
    for (auto& e : m_entries) {
        const Entry& b = e.second;
        if (!b.bar || m_frame - b.lastSeen > 2 || b.design.x != design.x || b.design.y != design.y ||
            b.design.w != design.w || b.design.h != design.h || (ownHud && b.unit.second == ownHud))
            continue;
        if (box.y >= b.rect.y - 0.5f && box.Bottom() <= b.rect.Bottom() + 0.5f)
            return true;    // within the bar's height
        // Reaching into an edge bar's height (the Hall of Fame's record icons). Only edge bars: the results table's
        // row lines run across the race HUD still drawn under the results, whose minimap reaches into them.
        if (b.edgeBar && box.y < b.rect.Bottom() && box.Bottom() > b.rect.y)
            return true;
    }
    return false;
}

void HudAnchors::ResolveOffset(const HudObject& o, const void* holderIface, bool* hasOffset, float* offX, float* offY) const
{
    // The SetOffset the object is placed with. A sub-interface held by a player's HUD (item box,
    // meters, the eaten-ghost picture) has none of its own: its holder's position, the player's offset included,
    // is in its objects' positions. Its objects go to the holder interface's player cell; with their own (zero)
    // offset player 2-4's parts were placed in player 1's cell (side by side: player 2's power-pellet meter at
    // design x 385 anchored to the right edge of player 1's 320-unit cell).
    *hasOffset = o.hasOffset;
    *offX = o.offX;
    *offY = o.offY;
    if (o.offX != 0.0f || o.offY != 0.0f)
        return;
    auto own = m_spans.find(o.iface);
    auto held = holderIface ? m_spans.find(holderIface) : m_spans.end();
    if (held != m_spans.end() && held->second.offset) {
        *hasOffset = true;
        *offX = held->second.offX;
        *offY = held->second.offY;
    } else if (!holderIface && own != m_spans.end() && own->second.offset && !own->second.direct) {
        *hasOffset = true;                     // a child of a sub-interface's object: its interface's offset
        *offX = own->second.offX;
        *offY = own->second.offY;
    }
}

HudObject HudAnchors::SideBySide(const HudObject& o, int player, bool raceMap, bool cellEdge) const
{
    HudObject m = o;
    if (raceMap) {
        // One race map on the divider: player 2's copy (its HUD's offset, 320, in it) is drawn exactly over player
        // 1's, which the course's offsets put with the track across the middle as in four players (RaceMapOffsets).
        if (player == 2)
            m.x -= kSideBySideMirror * 0.5f;
        return m;
    }
    float cellX = player == 2 ? kSideBySideMirror * 0.5f : 0.0f;
    if (cellEdge)
        return m;   // moved by Place: the middle of the own half
    if (o.kind == HudObjectKind::Text && IsLapTimeText(o.name) && std::fabs(o.x - cellX - 160.0f) < 0.5f) {
        m.x = player == 2 ? kSideBySideMirror - kLapTimeX : kLapTimeX;
        m.y = kLapTimeY + (o.y - 75.0f);
        return m;
    }
    if (player == 2) {
        auto it = m_mirror.find(MirrorKey(o.groupName, o.name));
        if (it != m_mirror.end())
            m.x += it->second;
    }
    return m;
}

bool HudAnchors::Place(const HudObject& in, const HudScreen& screen, HudPlacement* out)
{
    if (screen.stretch || screen.width <= 0 || screen.height <= 0 || !out)
        return false;
    HudObject o = in;
    RectF r = ElementRect(o);
    Key unit;
    bool hudPart = false;
    const void* holderIface = nullptr;
    ResolveUnit(o, &unit, &hudPart, &holderIface);

    bool hasOffset;
    float offX, offY;
    ResolveOffset(o, holderIface, &hasOffset, &offX, &offY);
    // Split screen's race map (see ClassifyRaceMap): one map for all players, on the whole screen.
    bool raceMap = o.raceMap && screen.layout > kLayoutSingle;
    HudCell cell = CellForInterface(screen, hasOffset && !raceMap, offX, offY);
    // A player's HUD object on its cell's side edge is drawn for the whole screen (OnCellSideEdge); side by side in
    // the middle of its own half (game/SideBySideHud.h).
    bool cellEdge = !raceMap && hasOffset && screen.layout > kLayoutSingle && !o.menu && OnCellSideEdge(r, cell.design) &&
                    (cell.design.w < kDesignW || cell.design.h < kDesignH);
    // Side by side, player 2's message comes in a sub-interface without the offset, at the whole screen's right
    // edge (640 = its quarter's right edge plus 320): a cell-edge part of player 2's half.
    if (!cellEdge && !raceMap && hasOffset && screen.layout == kLayoutTwoSideBySide && !o.menu && offX == 0.0f && offY == 0.0f &&
        OnCellSideEdge(RectF(r.x - kSideBySideMirror * 0.5f, r.y, r.w, r.h), cell.design))
        cellEdge = true;
    // Side by side: player 2's half as the mirror of player 1's (game/SideBySideHud.h).
    int player = 0;
    RectF rest = r;
    if (screen.layout == kLayoutTwoSideBySide && hasOffset && !o.menu && offY == 0.0f) {
        player = offX == 0.0f ? 1 : (std::fabs(offX - kSideBySideMirror * 0.5f) < 0.5f ? 2 : 0);
        if (cellEdge) {
            // As the original's full-screen message (the whole screen's cell, its height), in the middle of its half
            // (left: player 1's at x 320; right: player 2's at 640): the visible logical width's half beside the
            // divider (logical 320). Centred there (Place's anchor), so both halves show it alike.
            cell = CellForInterface(screen, false, 0.0f, 0.0f);
            RectF vis = VisibleLogicalRect(screen.width, screen.height, false);
            float mid = kSideBySideMirror * 0.5f, cx = r.CenterX();
            o.x += (cx > mid + 0.5f ? (mid + vis.Right()) * 0.5f : (vis.x + mid) * 0.5f) - cx;
            r = ElementRect(o);
        }
        if (player) {
            o = SideBySide(o, player, raceMap, cellEdge);
            r = ElementRect(o);
            if (!raceMap && !cellEdge && player == 1)
                rest = r;   // player 1's rest place with its lap-time move (the mirror pairs it with player 2's)
        }
    } else if (cellEdge) {
        cell = CellForInterface(screen, false, 0.0f, 0.0f);
    }
    Entry& e = m_entries[Key(o.element, o.iface)];
    e.unit = unit;
    e.hudPart = hudPart;
    e.rect = r;
    e.lastSeen = m_frame;
    bool cover = o.kind == HudObjectKind::Image && r.w >= cell.design.w * 0.95f && r.h >= cell.design.h * 0.95f;
    // Bars of the full screen (not of a player's cell in split screen: the quarter HUD's 640-unit divider line is
    // wider than its 320 x 240 cell and keeps the rule of its unit).
    bool fullCell = cell.design.x == 0.0f && cell.design.y == 0.0f && cell.design.w == kDesignW && cell.design.h == kDesignH;
    bool bar = !cover && IsFullWidthBar(o, r, cell.design);
    bool screenBar = bar && fullCell;
    e.cover = cover;
    e.bar = screenBar;
    e.edgeBar = screenBar && r.h >= kMinEdgeBarHeight &&
                (r.y <= cell.design.y + 0.5f || r.Bottom() >= cell.design.Bottom() - 0.5f);
    e.design = cell.design;
    e.text = o.kind == HudObjectKind::Text;

    // The interface's element records: sub-interfaces it holds are found by their holder.
    Span& sp = m_spans[o.iface];
    uintptr_t el = (uintptr_t)o.element;
    bool direct = !o.group || o.group == o.element;
    if (sp.lastSeen + kForgetFrames < m_frame || sp.lo == 0 || el + 0x10000 < sp.lo || el > sp.hi + 0x10000) {
        sp = Span();
        sp.lo = sp.hi = el;
    }
    sp.lo = std::min(sp.lo, el);
    sp.hi = std::max(sp.hi, el);
    if (!raceMap) {
        sp.offset = hasOffset;
        sp.offX = offX;
        sp.offY = offY;
    }
    if (direct) {
        sp.direct = true;                 // the interface draws parts of its own
        sp.hudPart = hudPart;
    } else if (!sp.direct) {
        sp.unit = unit;                   // a sub-interface: its objects (and what it holds) belong to its unit
        sp.hudPart = hudPart;
    }
    sp.lastSeen = m_frame;

    Anchor anchor;
    bool unitAnchored = false;
    if (raceMap)
        anchor = ClassifyRaceMap(r, cell.design);
    else if (cover)
        anchor = Anchor::Cover;       // full-screen picture, fade or fill: covers the cell, never stretched
    else if (o.menu || screenBar || (player && cellEdge))
        anchor = Anchor::Center;      // menus move as one centred group, and so do the bars of the screen (and side by
                                      // side the cell-edge message, put in the middle of its half)
    else {
        anchor = UnitAnchor(unit, hudPart, cell, screen.params);
        unitAnchored = true;
        // A unit that holds a bar or lies on one (a menu screen's frame, its prompt row, the loading
        // screen's cursor) stays with the bars, in the centred group: anchored on its own it came apart from its bar
        // (frame locked Top, prompt row Bottom: with HUD size 75 % at 3440 x 1440 the bars at 0.000-0.052 and
        // 0.125-0.177 of the height, the prompts at 0.912-0.963 below their bar at 0.773-0.877).
        // On a bar: within a bar's height, or reaching into an edge bar's (the Hall of Fame's record icons, design
        // y 389..442 against the bottom bar's 415..481, were Bottom-anchored 0.125 of the height below the rows they
        // belong to; its prompt texts share a unit with the page's trophy picture, y 42..550). The unit's box, not
        // the object: a race HUD text under the results screen lies within one of the table's row bars.
        if (fullCell && anchor != Anchor::Center && UnitOnBar(unit, hudPart, cell.design)) {
            anchor = Anchor::Center;
            unitAnchored = false;
        }
    }
    e.anchor = anchor;
    // Side by side: a part at rest at an edge (its unit settled, not centred, not flying) is paired by name.
    if (player && unitAnchored && !raceMap && !cellEdge && !cover && !bar && o.name && anchor != Anchor::Center &&
        !IsFullHeightLine(o, rest) && (o.kind == HudObjectKind::Text || (rest.w > 0.0f && rest.h > 0.0f))) {
        const Unit& u = m_units[unit];
        if (u.locked && !u.flight && !u.blending) {
            Rest& rs = m_rest[player - 1][MirrorKey(o.groupName, o.name)];
            rs.rect = rest;
            rs.text = o.kind == HudObjectKind::Text;
            rs.container = o.groupName ? o.groupName : "";
            rs.name = o.name;
        }
    }

    LogicalFrame f = ComputeLogicalFrame(screen.width, screen.height, false);
    Transform2D t = AnchorTransform(r, cell.design, cell.target, anchor, screen.params);
    if (unitAnchored) {
        Unit& u = m_units[unit];
        t = UnitTransform(u, t);   // an anchor change of a moving HUD part, blended
        if (!hudPart && u.flight && u.hasLast)
            t = FlightTransform(r, u.last, u.flightStart, cell.design, cell.target, screen.params);
    }
    if (screen.layout == kLayoutTwoSideBySide && hasOffset && !raceMap && IsFullHeightLine(o, r))
        t = FillHeight(t, r, cell.target);     // the divider of the quarter HUD stretched to a half
    // A boxed text is drawn at its anchoring's uniform factor (glyphs, box, alignment: the hud-draw
    // hook's EnhTextScale), so it is never widened: a title box as wide as the design (the s0 pages' 640-unit title)
    // classifies as a bar like before (the units that lie on it keep their anchors), but FillWidth's horizontal
    // stretch would make its glyphs wider than tall.
    if (bar && !o.boxedText)
        t = FillWidth(t, r, cell.design, cell.target);
    if (screenBar && !o.boxedText)
        t = ExtendBarToEdge(t, r, cell.design, cell.target);
    out->x = f.ToLogicalX(t.MapX(o.x));
    out->y = f.ToLogicalY(t.MapY(o.y));
    out->w = o.w * t.sx / f.scaleX;
    out->h = o.h * t.sy / f.scaleY;
    out->anchor = anchor;
    return true;
}

bool HudAnchors::EmitterMap(const HudObject& o, const HudScreen& screen, Transform2D* map)
{
    if (screen.stretch || screen.width <= 0 || screen.height <= 0 || !map)
        return false;
    RectF r = ElementRect(o);
    Key unit;
    bool hudPart = false;
    const void* holderIface = nullptr;
    ResolveUnit(o, &unit, &hudPart, &holderIface);
    bool hasOffset = false;
    float offX = 0.0f, offY = 0.0f;
    if (o.menu) {
        ResolveOffset(o, holderIface, &hasOffset, &offX, &offY);   // the cell its selected text is placed in
    } else if (holderIface) {
        // Neither AddParticle nor DrawEmitter adds the interface's own SetOffset: the original draws a particle at
        // its design point on the whole screen. Only a sub-interface's particles carry a player's offset (their
        // holder's position is in them), so only those go to the holder's player cell. With the own offset the
        // pause burst (design 320, 240, player 1's offset 0, 0) went to player 1's top / bottom cell in two-player
        // top / bottom: drawn at y 480 (the window's bottom edge) where the original has it at the centre.
        auto held = m_spans.find(holderIface);
        if (held != m_spans.end() && held->second.offset) {
            hasOffset = true;
            offX = held->second.offX;
            offY = held->second.offY;
        }
    }
    HudCell cell = CellForInterface(screen, hasOffset, offX, offY);
    bool fullCell = cell.design.x == 0.0f && cell.design.y == 0.0f && cell.design.w == kDesignW && cell.design.h == kDesignH;
    Transform2D t;
    auto u = m_units.find(unit);
    if (o.menu) {
        t = AnchorTransform(r, cell.design, cell.target, Anchor::Center, screen.params);   // the centred group
    } else if (u != m_units.end() && u->second.hasAnchor && m_frame - u->second.lastSeen <= 2) {
        // The anchor Place gave the unit's members (a unit on a bar or holding one: the centred group).
        Anchor a = u->second.anchor;
        bool onBar = fullCell && a != Anchor::Center && UnitOnBar(unit, hudPart, cell.design);
        t = AnchorTransform(r, cell.design, cell.target, onBar ? Anchor::Center : a, screen.params);
        if (!onBar) {
            t = UnitTransform(u->second, t);
            if (!hudPart && u->second.flight && u->second.hasLast)
                t = FlightTransform(r, u->second.last, u->second.flightStart, cell.design, cell.target, screen.params);
        }
    } else {
        // A unit of its own (no placed object holds it): the centred group. Not classified by its own position: the
        // emitters without a unit move or spread over the screen (the title backdrop's star / streak emitters slide
        // down at design x -300, the boot burst sits at the centre, the turbo sparks' particles, emitted at the speed
        // gauge, cover the screen), and classified each frame they jumped between anchors as they moved (3440 x 1400:
        // the streaks between TopLeft / Left / BottomLeft, the burst between Center and Right, 256 units apart).
        t = AnchorTransform(r, cell.design, cell.target, Anchor::Center, screen.params);
    }
    LogicalFrame f = ComputeLogicalFrame(screen.width, screen.height, false);
    if (f.scaleX <= 0.0f || f.scaleY <= 0.0f)
        return false;
    map->sx = t.sx / f.scaleX;
    map->sy = t.sy / f.scaleY;
    map->tx = (t.tx - f.originX) / f.scaleX;
    map->ty = (t.ty - f.originY) / f.scaleY;
    return true;
}

void HudAnchors::NextFrame()
{
    m_frame++;
    if (m_frame % 60)
        return;
    // Side by side: player 2's mirror shifts from both players' parts at rest (game/SideBySideHud.h).
    if (!m_rest[1].empty()) {
        std::vector<MirrorPart> parts;
        for (auto& r2 : m_rest[1]) {
            auto r1 = m_rest[0].find(r2.first);
            if (r1 == m_rest[0].end() || r1->second.text != r2.second.text)
                continue;
            MirrorPart p;
            p.container = r2.second.container;
            p.name = r2.second.name;
            p.p1 = r1->second.rect;
            p.p2 = r2.second.rect;
            p.text = r2.second.text;
            parts.push_back(p);
        }
        std::map<std::string, float> shifts = MirrorShifts(parts);
        for (auto& sh : shifts)
            m_mirror[sh.first] = sh.second;
    }
    for (auto it = m_entries.begin(); it != m_entries.end();)
        it = m_frame - it->second.lastSeen > kForgetFrames ? m_entries.erase(it) : std::next(it);
    for (auto it = m_units.begin(); it != m_units.end();)
        it = m_frame - it->second.lastSeen > kForgetFrames ? m_units.erase(it) : std::next(it);
    for (auto it = m_spans.begin(); it != m_spans.end();)
        it = m_frame - it->second.lastSeen > kForgetFrames ? m_spans.erase(it) : std::next(it);
}

HudAnchors& GetHudAnchors()
{
    static HudAnchors a;
    return a;
}

} }
