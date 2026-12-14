#include "display/HudLayout.h"

#include <cmath>

#include <algorithm>
#include <cctype>
#include <cstring>

namespace pmr { namespace enh {

Transform2D StretchTransform(const RectF& d, const RectF& t)
{
    Transform2D x;
    x.sx = d.w > 0.0f ? t.w / d.w : 1.0f;
    x.sy = d.h > 0.0f ? t.h / d.h : 1.0f;
    x.tx = t.x - d.x * x.sx;
    x.ty = t.y - d.y * x.sy;
    return x;
}

Anchor ClassifyAnchor(const RectF& e, const RectF& d, bool byThirds)
{
    if (d.w <= 0.0f || d.h <= 0.0f)
        return Anchor::Center;
    // Covers (nearly) the whole cell: a background or fade.
    if (e.w >= d.w * 0.95f && e.h >= d.h * 0.95f)
        return Anchor::StretchFill;
    // An element is anchored to an edge only when it lies near that edge (within kEdgeBand of the cell):
    // the parts of a composition placed around the middle (a logo built of pieces, a row of start lights,
    // centred text lines) keep their places relative to each other and move as the centre does. Classifying
    // by thirds split such compositions on wide screens.
    float band = byThirds ? 1.0f / 3.0f : kEdgeBand;
    float bandX = d.w * band, bandY = d.h * band;
    bool nearL = e.x - d.x < bandX, nearR = d.Right() - e.Right() < bandX;
    bool nearT = e.y - d.y < bandY, nearB = d.Bottom() - e.Bottom() < bandY;
    int col = nearL == nearR ? 1 : (nearL ? 0 : 2);   // both: as wide as the cell, centred
    int row = nearT == nearB ? 1 : (nearT ? 0 : 2);
    static const Anchor table[3][3] = {
        { Anchor::TopLeft, Anchor::Top, Anchor::TopRight },
        { Anchor::Left, Anchor::Center, Anchor::Right },
        { Anchor::BottomLeft, Anchor::Bottom, Anchor::BottomRight },
    };
    return table[row][col];
}

Anchor ClassifyCorner(const RectF& e, const RectF& d)
{
    if (d.w <= 0.0f || d.h <= 0.0f)
        return Anchor::Center;
    if (e.w >= d.w * 0.95f && e.h >= d.h * 0.95f)
        return Anchor::StretchFill;
    float dx = e.CenterX() - d.CenterX(), dy = e.CenterY() - d.CenterY();
    // A sized box is centred only when it also reaches the middle line; a point (unboxed text) by
    // the band alone. Player 2's held-fruit icon (side by side, cell 320..640) is authored at x 497..521, the left end
    // of its top-right cluster 71 units left of the place number: its centre lies 29 units right of the cell's middle,
    // inside the 32-unit band, and it was centred, 1/4 of a 3440-pixel window away from the cluster.
    bool reaches = e.w <= 0.0f || (e.x <= d.CenterX() && e.Right() >= d.CenterX());
    if (std::fabs(dx) <= d.w * kCentreBand && reaches) {
        Anchor a = ClassifyAnchor(e, d);       // centred horizontally: vertical by the edge band
        return a == Anchor::TopLeft || a == Anchor::TopRight ? Anchor::Top
             : a == Anchor::BottomLeft || a == Anchor::BottomRight ? Anchor::Bottom
             : a == Anchor::Left || a == Anchor::Right ? Anchor::Center : a;
    }
    int col = dx < 0.0f ? 0 : 2;
    int row = std::fabs(dy) <= d.h * kCentreBand ? 1 : (dy < 0.0f ? 0 : 2);
    static const Anchor table[3][3] = {
        { Anchor::TopLeft, Anchor::Top, Anchor::TopRight },
        { Anchor::Left, Anchor::Center, Anchor::Right },
        { Anchor::BottomLeft, Anchor::Bottom, Anchor::BottomRight },
    };
    return table[row][col];
}

// Region that corner/edge anchors use: the target cell, narrowed to hudMaxAspect on very wide
// cells, then inset by the safe-area percentage.
static RectF AnchorRegion(const RectF& t, const HudParams& p)
{
    RectF r = t;
    if (p.hudMaxAspect > 0.0f && t.h > 0.0f && t.w / t.h > p.hudMaxAspect) {
        r.w = t.h * p.hudMaxAspect;
        r.x = t.x + (t.w - r.w) * 0.5f;
    }
    if (p.safeAreaPercent > 0.0f) {
        float ix = r.w * p.safeAreaPercent / 100.0f;
        float iy = r.h * p.safeAreaPercent / 100.0f;
        r.x += ix;
        r.y += iy;
        r.w -= 2.0f * ix;
        r.h -= 2.0f * iy;
    }
    return r;
}

static float UniformScale(const RectF& d, const RectF& t)
{
    if (d.w <= 0.0f || d.h <= 0.0f)
        return 1.0f;
    return std::min(t.w / d.w, t.h / d.h);
}

float HudScaleFactor(int percent, int windowHeightPx, float displayScale)
{
    if (percent > 0)
        return (float)std::min(150, std::max(50, percent)) / 100.0f;
    if (windowHeightPx <= 0)
        return 1.0f;
    float points = (float)windowHeightPx / (displayScale > 0.0f ? displayScale : 1.0f);
    return points <= 1080.0f ? 1.0f : std::max(0.6f, 1080.0f / points);
}

Transform2D MenuGroupTransform(const RectF& d, const RectF& t, float uiScale)
{
    Transform2D x;
    float s = UniformScale(d, t) * uiScale;
    x.sx = x.sy = s;
    x.tx = t.CenterX() - d.CenterX() * s;
    x.ty = t.CenterY() - d.CenterY() * s;
    return x;
}

Transform2D AnchorTransform(const RectF& e, const RectF& d, const RectF& t, Anchor anchor,
                            const HudParams& params)
{
    if (anchor == Anchor::StretchFill || anchor == Anchor::Projected3D)
        return StretchTransform(d, t);
    if (anchor == Anchor::Cover) {
        Transform2D x;
        float s = (d.w > 0.0f && d.h > 0.0f) ? std::max(t.w / d.w, t.h / d.h) : 1.0f;
        x.sx = x.sy = s;
        x.tx = t.CenterX() - d.CenterX() * s;
        x.ty = t.CenterY() - d.CenterY() * s;
        return x;
    }
    if (anchor == Anchor::Center || anchor == Anchor::Auto)
        return MenuGroupTransform(d, t, params.uiScale);

    float s = UniformScale(d, t) * params.uiScale;
    RectF r = AnchorRegion(t, params);
    int col, row;
    switch (anchor) {
    case Anchor::TopLeft: col = 0; row = 0; break;
    case Anchor::Top: col = 1; row = 0; break;
    case Anchor::TopRight: col = 2; row = 0; break;
    case Anchor::Left: col = 0; row = 1; break;
    case Anchor::Right: col = 2; row = 1; break;
    case Anchor::BottomLeft: col = 0; row = 2; break;
    case Anchor::Bottom: col = 1; row = 2; break;
    default: col = 2; row = 2; break;   // BottomRight
    }

    // Place the element's new top-left corner, then express it as a transform of design points.
    float nx, ny;
    if (col == 0)
        nx = r.x + (e.x - d.x) * s;                         // keep distance to the left edge
    else if (col == 2)
        nx = r.Right() - (d.Right() - e.Right()) * s - e.w * s;   // keep distance to the right edge
    else
        nx = r.CenterX() + (e.CenterX() - d.CenterX()) * s - e.w * s * 0.5f;
    if (row == 0)
        ny = r.y + (e.y - d.y) * s;
    else if (row == 2)
        ny = r.Bottom() - (d.Bottom() - e.Bottom()) * s - e.h * s;
    else
        ny = r.CenterY() + (e.CenterY() - d.CenterY()) * s - e.h * s * 0.5f;

    Transform2D x;
    x.sx = x.sy = s;
    x.tx = nx - e.x * s;
    x.ty = ny - e.y * s;
    return x;
}

RectF PlaceElement(const RectF& e, const RectF& d, const RectF& t, Anchor anchor, const HudParams& p)
{
    if (anchor == Anchor::Auto)
        anchor = ClassifyAnchor(e, d);
    return AnchorTransform(e, d, t, anchor, p).Map(e);
}

namespace {
struct NameRule
{
    const char* prefix;
    Anchor anchor;
};

// Element identifiers seen in the PC interface pack (internal names, not display text).
// Most HUD elements use Auto: their authored corner decides. Entries here are the ones whose
// behaviour must differ from the automatic classification.
const NameRule kRules[] = {
    // Full-screen backgrounds and fades.
    { "black_fade_in", Anchor::StretchFill },
    { "Fade_In", Anchor::StretchFill },
    { "Darken_background", Anchor::StretchFill },
    { "corner_fades", Anchor::StretchFill },
    { "solid_background", Anchor::StretchFill },
    { "black_background", Anchor::StretchFill },
    { "int_background", Anchor::Cover },
    { "statsBackground", Anchor::Cover },
    { "background", Anchor::Cover },
    // Position arrows follow the karts in 3D.
    { "Place_position_arrow", Anchor::Projected3D },
    // Centre messages.
    { "ready", Anchor::Center },
    { "p1_ready", Anchor::Center },
    { "p2_ready", Anchor::Center },
    { "p3_ready", Anchor::Center },
    { "p4_ready", Anchor::Center },
    { "POWERSLIDE", Anchor::Center },
    // Boot logos and menu groups: centred as a whole.
    { "NAMCO_Logo", Anchor::Center },
    { "SB_Logo", Anchor::Center },
    { "Pac_logo", Anchor::Center },
    { "Logo_Base", Anchor::Center },
    { "elementManager", Anchor::Center },
    { "Title_Manager", Anchor::Center },
};

bool StartsWithNoCase(const char* s, const char* prefix)
{
    for (; *prefix; s++, prefix++)
        if (!*s || std::tolower((unsigned char)*s) != std::tolower((unsigned char)*prefix))
            return false;
    return true;
}
}

Anchor AnchorForElement(const char* name)
{
    if (!name)
        return Anchor::Auto;
    // Longest matching prefix wins ("p1_ready" over "ready" is irrelevant; "black_background"
    // over "background" is not, since prefixes are compared from the start of the name).
    const NameRule* best = nullptr;
    size_t bestLen = 0;
    for (const NameRule& r : kRules) {
        size_t len = std::strlen(r.prefix);
        if (len > bestLen && StartsWithNoCase(name, r.prefix)) {
            best = &r;
            bestLen = len;
        }
    }
    return best ? best->anchor : Anchor::Auto;
}

} }
