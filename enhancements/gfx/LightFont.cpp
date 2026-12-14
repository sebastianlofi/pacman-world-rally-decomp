#include "gfx/LightFont.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>

namespace pmr { namespace enh { namespace light {

namespace {

// The skeletons. Units: a capital is 100 tall, y down (0 = cap top, 100 = baseline), x from the glyph's left edge.
//   M x y            start a stroke
//   L x y            straight on to x y
//   A cx cy rx ry a0 a1   on along an elliptic arc from angle a0 to a1 (degrees, counter-clockwise, 0 = right,
//                    90 = up: the point is cx + rx cos a, cy - ry sin a); starts a stroke if none is open
//   E cx cy rx ry    a whole ellipse
//   D x y r          a dot (a disc, at least 1.6 pens wide)
// Accented capitals are the base letter plus a mark (MarkPath), placed in pixels at render time (Geometry).
struct Def
{
    uint32_t cp;
    float w;            // the skeleton's width (the advance adds the pen and the letter spacing)
    const char* path;
};

const Def kDefs[] = {
    { 'A', 62, "M0 100 L31 0 L62 100 M12 64 L50 64" },
    { 'B', 60, "M0 48 L30 48 A30 24 24 24 -90 90 L0 0 L0 100 L34 100 A34 74 26 26 -90 90 L0 48" },
    { 'C', 64, "A32 50 32 50 50 310" },
    { 'D', 62, "M0 0 L0 100 L24 100 A24 50 38 50 -90 90 L0 0" },
    { 'E', 54, "M54 0 L0 0 L0 100 L54 100 M0 50 L44 50" },
    { 'F', 52, "M52 0 L0 0 L0 100 M0 50 L42 50" },
    { 'G', 66, "A33 50 33 50 45 360 L38 50" },
    { 'H', 58, "M0 0 L0 100 M58 0 L58 100 M0 50 L58 50" },
    { 'I', 26, "M13 0 L13 100 M0 0 L26 0 M0 100 L26 100" },
    { 'J', 48, "M48 0 L48 72 A24 72 24 28 0 -180" },
    { 'K', 58, "M0 0 L0 100 M54 0 L0 62 M20 44 L58 100" },
    { 'L', 50, "M0 0 L0 100 L50 100" },
    { 'M', 76, "M0 100 L0 0 L38 64 L76 0 L76 100" },
    { 'N', 60, "M0 100 L0 0 L60 100 L60 0" },
    { 'O', 72, "E36 50 36 50" },
    { 'P', 56, "M0 100 L0 0 L30 0 A30 26 26 26 90 -90 L0 52" },
    { 'Q', 80, "E36 50 36 50 M50 86 L84 130" },   // the tail outside the ring: the counter stays open
    { 'R', 58, "M0 100 L0 0 L30 0 A30 26 26 26 90 -90 L0 52 M26 52 L58 100" },
    { 'S', 58, "A29 25 27 25 25 270 A29 75 29 25 90 -155" },
    { 'T', 60, "M0 0 L60 0 M30 0 L30 100" },
    { 'U', 60, "M0 0 L0 68 A30 68 30 32 180 360 L60 0" },
    { 'V', 62, "M0 0 L31 100 L62 0" },
    { 'W', 84, "M0 0 L21 100 L42 32 L63 100 L84 0" },
    { 'X', 58, "M0 0 L58 100 M58 0 L0 100" },
    { 'Y', 60, "M0 0 L30 52 L60 0 M30 52 L30 100" },
    { 'Z', 58, "M2 0 L58 0 L0 100 L58 100" },
    { '0', 54, "E27 50 27 50 M7 84 L47 16" },   // slashed, ring to ring: never an O
    { '1', 30, "M4 22 L30 0 L30 100" },
    { '2', 56, "A28 28 26 28 155 -35 L0 100 L56 100" },
    { '3', 54, "A27 25 25 25 155 -90 A27 74 27 26 90 -158" },
    { '4', 60, "M44 100 L44 0 L0 70 L60 70" },
    { '5', 56, "M52 0 L8 0 L5 46 A28 70 28 30 127 -150" },
    { '6', 58, "M46 2 L6 54 E29 71 29 29" },
    { '7', 56, "M0 0 L56 0 L18 100" },
    { '8', 50, "E25 24 19 24 E25 74 24 26" },   // narrower than B, round both sides
    { '9', 58, "E29 29 29 29 M52 46 L12 98" },
    { '.', 10, "D5 94 6" },
    { ',', 10, "D5 92 6 M7 94 L1 112" },
    { ':', 10, "D5 36 6 D5 94 6" },
    { ';', 10, "D5 36 6 D5 92 6 M7 94 L1 112" },
    { '!', 10, "M5 0 L5 60 D5 94 6" },
    { '?', 50, "A25 24 25 24 160 -62 L28 54 L28 62 D28 94 6" },
    { '+', 46, "M0 54 L46 54 M23 31 L23 77" },
    { '-', 34, "M0 56 L34 56" },
    { '*', 40, "M20 8 L20 52 M2 19 L38 41 M38 19 L2 41" },
    { '/', 38, "M0 106 L38 -6" },
    { '\\', 38, "M0 -6 L38 106" },
    { '=', 46, "M0 30 L46 30 M0 76 L46 76" },
    { '%', 90, "E13 17 13 17 E77 83 13 17 M90 0 L0 100" },
    { '"', 36, "M3 0 L3 26 M33 0 L33 26" },
    { '\'', 6, "M3 0 L3 26" },
    { '(', 20, "A40 50 38 64 128 232" },
    { ')', 20, "A-20 50 38 64 52 -52" },
    { 0xA1, 10, "D5 6 6 M5 40 L5 100" },                                         // inverted !
    { 0xBF, 50, "D22 6 6 M22 38 L22 46 L13 56 A25 76 25 24 118 340" },             // inverted ?
    { 0xDF, 56, "M0 100 L0 24 A24 24 24 24 180 -60 L22 50 A26 75 28 25 98 -140" }, // sharp s
    { 0x152, 96, "A40 50 40 50 90 270 L96 100 M40 0 L96 0 M56 0 L56 100 M56 50 L90 50" },   // OE
};

enum Mark { kAcute, kGrave, kCircumflex, kDiaeresis, kTilde, kCedilla };
struct Accented
{
    uint32_t cp;
    char base;
    Mark mark;
};
const Accented kAccented[] = {
    { 0xC0, 'A', kGrave }, { 0xC1, 'A', kAcute }, { 0xC2, 'A', kCircumflex }, { 0xC4, 'A', kDiaeresis },
    { 0xC7, 'C', kCedilla },
    { 0xC8, 'E', kGrave }, { 0xC9, 'E', kAcute }, { 0xCA, 'E', kCircumflex }, { 0xCB, 'E', kDiaeresis },
    { 0xCC, 'I', kGrave }, { 0xCD, 'I', kAcute }, { 0xCE, 'I', kCircumflex }, { 0xCF, 'I', kDiaeresis },
    { 0xD1, 'N', kTilde },
    { 0xD2, 'O', kGrave }, { 0xD3, 'O', kAcute }, { 0xD4, 'O', kCircumflex }, { 0xD6, 'O', kDiaeresis },
    { 0xD9, 'U', kGrave }, { 0xDA, 'U', kAcute }, { 0xDB, 'U', kCircumflex }, { 0xDC, 'U', kDiaeresis },
    { 0x178, 'Y', kDiaeresis },
};

std::string MarkPath(Mark m, float cx)
{
    char b[160];
    switch (m) {
    case kAcute: std::snprintf(b, sizeof b, "M%g -14 L%g -30", cx - 5, cx + 7); break;
    case kGrave: std::snprintf(b, sizeof b, "M%g -14 L%g -30", cx + 5, cx - 7); break;
    case kCircumflex: std::snprintf(b, sizeof b, "M%g -14 L%g -28 L%g -14", cx - 12, cx, cx + 12); break;
    case kDiaeresis: std::snprintf(b, sizeof b, "D%g -20 6 D%g -20 6", cx - 11, cx + 11); break;
    case kTilde: std::snprintf(b, sizeof b, "M%g -15 L%g -24 L%g -16 L%g -25", cx - 15, cx - 8, cx + 6, cx + 14); break;
    case kCedilla: std::snprintf(b, sizeof b, "M%g 100 L%g 108 L%g 118", cx, cx + 4, cx - 5); break;
    }
    return b;
}

// Everything below is integer arithmetic, so a glyph's pixels are the same on every CPU and compiler (no float
// contraction, no x87 excess precision, no libm): skeleton coordinates in half units, the snapping in 1/20000 px,
// the hinted geometry and the coverage in 1/64 px (Q6), sines from a table.
using i64 = long long;

i64 FloorDiv(i64 a, i64 b)   // b > 0
{
    const i64 q = a / b;
    return (a % b != 0 && a < 0) ? q - 1 : q;
}
i64 CeilDiv(i64 a, i64 b)    // b > 0
{
    return -FloorDiv(-a, b);
}
// Rounds a / b to the nearest integer, halves up (b > 0).
i64 RoundDiv(i64 a, i64 b)
{
    return FloorDiv(2 * a + b, 2 * b);
}
// floor(sqrt(v)), v >= 0.
i64 ISqrt(i64 v)
{
    if (v <= 0)
        return 0;
    i64 x = 0, bit = (i64)1 << 62;
    while (bit > v)
        bit >>= 2;
    while (bit) {
        if (v >= x + bit) {
            v -= x + bit;
            x = (x >> 1) + bit;
        } else
            x >>= 1;
        bit >>= 2;
    }
    return x;
}

// sin(d degrees) * 2^30 for d = 0..90.
const int kSinQ30[91] = {
    0, 18739379, 37473049, 56195305, 74900443, 93582766,
    112236583, 130856211, 149435979, 167970228, 186453311, 204879599,
    223243478, 241539355, 259761657, 277904834, 295963357, 313931728,
    331804471, 349576144, 367241333, 384794656, 402230767, 419544355,
    436730145, 453782903, 470697435, 487468587, 504091252, 520560366,
    536870912, 553017922, 568996477, 584801711, 600428808, 615873009,
    631129609, 646193961, 661061475, 675727625, 690187940, 704438018,
    718473518, 732290163, 745883746, 759250125, 772385229, 785285058,
    797945680, 810363241, 822533958, 834454122, 846120104, 857528349,
    868675383, 879557810, 890172315, 900515665, 910584710, 920376381,
    929887697, 939115760, 948057759, 956710970, 965072759, 973140576,
    980911966, 988384560, 995556083, 1002424350, 1008987269, 1015242840,
    1021189159, 1026824413, 1032146887, 1037154959, 1041847103, 1046221891,
    1050277989, 1054014162, 1057429273, 1060522280, 1063292242, 1065738315,
    1067859754, 1069655912, 1071126243, 1072270298, 1073087729, 1073578288,
    1073741824,
};
i64 SinQ30(int deg)
{
    deg %= 360;
    if (deg < 0)
        deg += 360;
    if (deg <= 90)
        return kSinQ30[deg];
    if (deg <= 180)
        return kSinQ30[180 - deg];
    if (deg <= 270)
        return -kSinQ30[deg - 180];
    return -kSinQ30[360 - deg];
}
i64 CosQ30(int deg)
{
    return SinQ30(deg + 90);
}

struct Pt
{
    i64 x, y;   // Q6 pixels from the glyph's origin (its left edge, the cap top)
};
// One piece of a stroke: a point (M, L) or an elliptic arc (A, E). Coordinates in half units, angles in degrees.
struct Piece
{
    bool arc = false;
    int x = 0, y = 0;   // the point; the arc's centre
    int rx = 0, ry = 0, a0 = 0, a1 = 0;
};
struct Glyph
{
    uint32_t cp = 0;
    int w = 0;   // half units
    std::vector<std::vector<Piece>> strokes;
    std::vector<Piece> dots;   // x, y, rx = the radius
    int mark = -1;   // Mark, -1 = none
    size_t markStroke = 0, markDot = 0;   // the mark's strokes and dots start here
};

void Parse(const std::string& path, Glyph* g)
{
    const char* p = path.c_str();
    auto num = [&p]() {   // in half units (the paths use whole and half units only)
        while (*p == ' ')
            p++;
        char* end = nullptr;
        const double v = std::strtod(p, &end);
        p = end;
        return (int)std::lround(v * 2.0);
    };
    while (*p) {
        while (*p == ' ')
            p++;
        if (!*p)
            break;
        const char cmd = *p++;
        if (cmd == 'M' || cmd == 'L') {
            Piece pc;
            pc.x = num();
            pc.y = num();
            if (cmd == 'M' || g->strokes.empty())
                g->strokes.push_back({});
            g->strokes.back().push_back(pc);
        } else if (cmd == 'A' || cmd == 'E') {
            Piece pc;
            pc.arc = true;
            pc.x = num();
            pc.y = num();
            pc.rx = num();
            pc.ry = num();
            pc.a1 = 360;
            if (cmd == 'A') {
                pc.a0 = num() / 2;
                pc.a1 = num() / 2;
            }
            if (cmd == 'E' || g->strokes.empty())
                g->strokes.push_back({});
            g->strokes.back().push_back(pc);
        } else if (cmd == 'D') {
            Piece pc;
            pc.x = num();
            pc.y = num();
            pc.rx = num();
            g->dots.push_back(pc);
        }
    }
}

const std::vector<Glyph>& Glyphs()
{
    static const std::vector<Glyph> t = [] {
        std::vector<Glyph> v;
        for (const Def& d : kDefs) {
            Glyph g;
            g.cp = d.cp;
            g.w = (int)std::lround(d.w * 2.0f);
            Parse(d.path, &g);
            v.push_back(g);
        }
        for (const Accented& a : kAccented) {
            const Def* base = nullptr;
            for (const Def& d : kDefs)
                if (d.cp == (uint32_t)a.base)
                    base = &d;
            Glyph g;
            g.cp = a.cp;
            g.w = (int)std::lround(base->w * 2.0f);
            Parse(base->path, &g);
            g.mark = a.mark;
            g.markStroke = g.strokes.size();
            g.markDot = g.dots.size();
            Parse(MarkPath(a.mark, base->w * 0.5f), &g);
            v.push_back(g);
        }
        return v;
    }();
    return t;
}

const Glyph* FindGlyph(uint32_t cp)
{
    cp = Canonical(cp);
    for (const Glyph& g : Glyphs())
        if (g.cp == cp)
            return &g;
    return nullptr;
}

// The pen in 1/100 px: 12 % of the capital height, at least 1.15 px, whole pixels from 1.5 px up.
int PenH(int cap)
{
    const int w = 12 * cap;
    if (w < 115)
        return 115;
    if (w >= 150)
        return (w + 50) / 100 * 100;
    return w;
}
// Where unit 0 lands inside a pixel, Q6: the centre (32) for thin and odd pens, the edge (0) for even pens.
int Off64(int penH)
{
    return (penH < 150 || (penH / 100) % 2 == 1) ? 32 : 0;
}

// Distance from p to the segment ab, Q6 (floor). Coordinates stay under 2^15 Q6 (CapPx is at most 128), so the
// squares fit 64 bits.
i64 SegDist(Pt p, Pt a, Pt b)
{
    const i64 dx = b.x - a.x, dy = b.y - a.y, px = p.x - a.x, py = p.y - a.y;
    const i64 l2 = dx * dx + dy * dy, dot = px * dx + py * dy;
    if (l2 == 0 || dot <= 0)
        return ISqrt(px * px + py * py);
    if (dot >= l2) {
        const i64 qx = p.x - b.x, qy = p.y - b.y;
        return ISqrt(qx * qx + qy * qy);
    }
    const i64 cross = px * dy - py * dx;
    return ISqrt(cross * cross / l2);
}

// A glyph's ink, Q6 pixels from its origin: segments drawn with the pen (half width r) and discs.
struct Geo
{
    std::vector<std::pair<Pt, Pt>> segs;
    std::vector<Pt> dots;
    std::vector<i64> dotR;
    i64 r = 0;
    // The ink's extent, pen and discs included.
    i64 Left() const;
    i64 Right() const;
    i64 Top() const;
    i64 Bottom() const;
};

i64 Geo::Left() const
{
    i64 v = (i64)1 << 40;
    for (const auto& sg : segs)
        v = std::min(v, std::min(sg.first.x, sg.second.x) - r);
    for (size_t i = 0; i < dots.size(); i++)
        v = std::min(v, dots[i].x - dotR[i]);
    return v;
}
i64 Geo::Right() const
{
    i64 v = -((i64)1 << 40);
    for (const auto& sg : segs)
        v = std::max(v, std::max(sg.first.x, sg.second.x) + r);
    for (size_t i = 0; i < dots.size(); i++)
        v = std::max(v, dots[i].x + dotR[i]);
    return v;
}
i64 Geo::Top() const
{
    i64 v = (i64)1 << 40;
    for (const auto& sg : segs)
        v = std::min(v, std::min(sg.first.y, sg.second.y) - r);
    for (size_t i = 0; i < dots.size(); i++)
        v = std::min(v, dots[i].y - dotR[i]);
    return v;
}
i64 Geo::Bottom() const
{
    i64 v = -((i64)1 << 40);
    for (const auto& sg : segs)
        v = std::max(v, std::max(sg.first.y, sg.second.y) + r);
    for (size_t i = 0; i < dots.size(); i++)
        v = std::max(v, dots[i].y + dotR[i]);
    return v;
}

// Glyph `g` at capital height `cap`, relative to its origin (the cap top-left), computed once and only translated by
// whole pixels for drawing, so the cell sizes and the pixels always agree.
// The skeleton is cap - pen tall, so the ink of a capital (pen included) spans exactly `cap` pixel rows.
// Hinting: every point, dot centre and arc extreme (the ellipse's bounding box) is moved to the pen's grid (pixel
// centres for odd and thin pens, pixel edges for even pens; an exact half rounds up), so stems, bars and bowls are
// whole pixels at full coverage instead of grey two-pixel smears, and gaps (a counter, the space above a dot) stay
// whole pixels. Accents are then placed in pixels: a diaeresis' dots at least one clear pixel apart, and a mark above
// the letter raised until one clear pixel row separates it from the cap top (at small sizes the design's spacing
// would be less).
Geo Geometry(const Glyph& g, int cap)
{
    const i64 penH = PenH(cap), off64 = Off64((int)penH), off20 = off64 * 20000 / 64;
    // A position in units maps to V = 100 penH + u2 * S (1/20000 px; u2 = half units), snapped to the grid.
    const i64 S = (i64)cap * 100 - penH;
    auto snapV = [&](i64 V) { return FloorDiv(V - off20 + 10000, 20000) * 64 + off64; };
    auto snap = [&](i64 u2) { return snapV(100 * penH + u2 * S); };
    // I (and its accented forms): the stem exactly between the serif ends, whatever the rounding.
    const bool isI = BaseLetter(g.cp) == 'I';
    const i64 halfI = std::max((i64)1, FloorDiv(26 * S + 10000, 20000)) * 64;
    auto snapX = [&](i64 u2) {
        if (isI)
            return snap(0) + (u2 < 13 ? 0 : u2 < 39 ? halfI : 2 * halfI);
        return snap(u2);
    };
    auto snapY = [&](i64 u2) { return snap(u2); };
    // Marks keep a legible size at small capitals (an acute at least two rows tall, a tilde a wave): their own scale,
    // never under 0.1 px per unit, around the letter's centre (above) or the baseline (the cedilla).
    const i64 SM = std::max(S, (i64)1000), mcx = g.w / 2;   // mcx in half units
    auto markX = [&](i64 u2) {
        const i64 c = isI ? (snapX(26) - off64) * 20000 / 64 - 100 * penH : mcx * S;
        return snapV(100 * penH + c + (u2 - mcx) * SM);
    };
    auto markY = [&](i64 u2) {
        return u2 >= 200 ? snapV(100 * penH + 200 * S + (u2 - 200) * SM) : snapV(100 * penH + u2 * SM);
    };
    Geo geo;
    geo.r = RoundDiv(penH * 32, 100);
    const i64 r = geo.r;
    size_t markSeg = 0;
    for (size_t k = 0; k < g.strokes.size(); k++) {
        if (k == g.markStroke && g.mark >= 0)
            markSeg = geo.segs.size();
        std::vector<Pt> line;
        const bool mark = g.mark >= 0 && k >= g.markStroke;
        for (const Piece& pc : g.strokes[k]) {
            if (!pc.arc) {
                line.push_back(mark ? Pt{ markX(pc.x), markY(pc.y) } : Pt{ snapX(pc.x), snapY(pc.y) });
                continue;
            }
            const i64 x0 = snapX(pc.x - pc.rx), x1 = snapX(pc.x + pc.rx);
            const i64 y0 = snapY(pc.y - pc.ry), y1 = snapY(pc.y + pc.ry);
            const i64 cx = (x0 + x1) / 2, cy = (y0 + y1) / 2, rx = (x1 - x0) / 2, ry = (y1 - y0) / 2;
            // Whole degrees, 6 at a time, ending exactly at a1.
            const int dir = pc.a1 >= pc.a0 ? 1 : -1;
            for (int a = pc.a0;; a += dir * std::min(6, std::abs(pc.a1 - a))) {
                line.push_back({ cx + RoundDiv(rx * CosQ30(a), (i64)1 << 30), cy - RoundDiv(ry * SinQ30(a), (i64)1 << 30) });
                if (a == pc.a1)
                    break;
            }
        }
        if (line.size() == 1)
            geo.segs.push_back({ line[0], line[0] });
        for (size_t i = 1; i < line.size(); i++)
            geo.segs.push_back({ line[i - 1], line[i] });
    }
    if (g.mark >= 0 && g.markStroke >= g.strokes.size())
        markSeg = geo.segs.size();
    for (size_t i = 0; i < g.dots.size(); i++) {
        const Piece& d = g.dots[i];
        const bool mark = g.mark >= 0 && i >= g.markDot;
        geo.dots.push_back(mark ? Pt{ markX(d.x), markY(d.y) } : Pt{ snapX(d.x), snapY(d.y) });
        // At least 0.8 pens: Q6 = penH * 64 * 0.8 / 100.
        geo.dotR.push_back(std::max(RoundDiv((i64)d.rx * S * 64, 20000), RoundDiv(penH * 512, 1000)));
    }
    // A dot of the letter itself (! ? : ; and the inverted marks) keeps one clear pixel from the strokes: it shrinks,
    // down to the stroke's width, where the rounding put it close.
    const size_t baseDots = g.mark >= 0 ? g.markDot : geo.dots.size(), baseSegs = g.mark >= 0 ? markSeg : geo.segs.size();
    for (size_t i = 0; i < baseDots; i++) {
        i64 d = (i64)1 << 40;
        for (size_t k = 0; k < baseSegs; k++)
            d = std::min(d, SegDist(geo.dots[i], geo.segs[k].first, geo.segs[k].second));
        geo.dotR[i] = std::max(r, std::min(geo.dotR[i], d - r - 64));
    }
    if (g.mark == kDiaeresis) {
        const i64 cx = markX(mcx), R = geo.dotR[g.markDot];
        const i64 dx = std::max(FloorDiv(22 * SM + 10000, 20000) * 64, CeilDiv(R + 32, 64) * 64);
        geo.dots[g.markDot].x = cx - dx;
        geo.dots[g.markDot + 1].x = cx + dx;
    }
    if (g.mark >= 0 && g.mark != kCedilla) {
        i64 bottom = -((i64)1 << 40);
        for (size_t i = markSeg; i < geo.segs.size(); i++)
            bottom = std::max(bottom, std::max(geo.segs[i].first.y, geo.segs[i].second.y) + r);
        for (size_t i = g.markDot; i < geo.dots.size(); i++)
            bottom = std::max(bottom, geo.dots[i].y + geo.dotR[i]);
        const i64 capTop = snapY(0) - r;
        const i64 shift = std::max((i64)0, CeilDiv(bottom - (capTop - 64), 64)) * 64;
        for (size_t i = markSeg; i < geo.segs.size(); i++) {
            geo.segs[i].first.y -= shift;
            geo.segs[i].second.y -= shift;
        }
        for (size_t i = g.markDot; i < geo.dots.size(); i++)
            geo.dots[i].y -= shift;
    }
    return geo;
}

// Renders glyph `g` into `cov` (w x h, stride w) with its origin at pixel (ox, oy). Coverage: the pen's half width
// plus half a pixel minus the distance from the pixel centre, in 1/64 px, clamped to 0..1.
void Render(const Glyph& g, int cap, int ox, int oy, int w, int h, float* cov)
{
    const Geo geo = Geometry(g, cap);
    const i64 reach = geo.r + 32;   // beyond this distance a segment adds nothing
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            const Pt p{ (i64)(x - ox) * 64 + 32, (i64)(y - oy) * 64 + 32 };
            i64 c = 0;
            for (const auto& sg : geo.segs) {
                if (p.x < std::min(sg.first.x, sg.second.x) - reach || p.x > std::max(sg.first.x, sg.second.x) + reach ||
                    p.y < std::min(sg.first.y, sg.second.y) - reach || p.y > std::max(sg.first.y, sg.second.y) + reach)
                    continue;
                c = std::max(c, reach - SegDist(p, sg.first, sg.second));
                if (c >= 64)
                    break;
            }
            for (size_t i = 0; i < geo.dots.size() && c < 64; i++)
                c = std::max(c, geo.dotR[i] + 32 - SegDist(p, geo.dots[i], geo.dots[i]));
            c = std::max((i64)0, std::min((i64)64, c));
            float& o = cov[(size_t)y * w + x];
            o = std::max(o, (float)c / 64.0f);   // exact: c / 64
        }
}

// A glyph's cell: the ink extent around the origin plus one empty pixel all round (coverage reaches half a pixel past
// the pen's edge).
struct Cell
{
    int left = 0, right = 0, above = 0, below = 0;   // pixels left of / right of / above / below the origin
};
Cell CellOf(const Glyph& g, int cap)
{
    const Geo geo = Geometry(g, cap);
    Cell c;
    c.left = (int)std::max((i64)0, CeilDiv(32 - geo.Left(), 64)) + 1;
    c.right = (int)CeilDiv(geo.Right() + 32, 64) + 1;
    c.above = (int)std::max((i64)0, CeilDiv(32 - geo.Top(), 64)) + 1;
    c.below = (int)CeilDiv(geo.Bottom() + 32, 64) + 1;
    return c;
}

int ClampCap(int cap)
{
    return std::max(6, std::min(128, cap));
}

int PowerOfTwo(int n)
{
    int p = 1;
    while (p < n)
        p <<= 1;
    return p;
}

}

std::vector<uint32_t> DecodeUtf8(const std::string& s)
{
    std::vector<uint32_t> out;
    for (size_t i = 0; i < s.size();) {
        const unsigned char c = (unsigned char)s[i];
        int n = c < 0x80 ? 0 : (c >> 5) == 6 ? 1 : (c >> 4) == 14 ? 2 : (c >> 3) == 30 ? 3 : -1;
        if (n < 0) {
            out.push_back('?');
            i++;
            continue;
        }
        uint32_t cp = n == 0 ? c : n == 1 ? (c & 0x1F) : n == 2 ? (c & 0x0F) : (c & 0x07);
        bool ok = true;
        for (int k = 1; k <= n; k++) {
            if (i + k >= s.size() || ((unsigned char)s[i + k] >> 6) != 2) {
                ok = false;
                break;
            }
            cp = (cp << 6) | ((unsigned char)s[i + k] & 0x3F);
        }
        if (!ok) {
            out.push_back('?');
            i++;
            continue;
        }
        out.push_back(cp);
        i += (size_t)n + 1;
    }
    return out;
}

std::string EncodeUtf8(const std::vector<uint32_t>& cps)
{
    std::string s;
    for (uint32_t cp : cps) {
        if (cp < 0x80)
            s += (char)cp;
        else if (cp < 0x800) {
            s += (char)(0xC0 | (cp >> 6));
            s += (char)(0x80 | (cp & 0x3F));
        } else {
            s += (char)(0xE0 | (cp >> 12));
            s += (char)(0x80 | ((cp >> 6) & 0x3F));
            s += (char)(0x80 | (cp & 0x3F));
        }
    }
    return s;
}

uint32_t Canonical(uint32_t cp)
{
    if (cp >= 'a' && cp <= 'z')
        cp -= 32;
    else if (cp >= 0xE0 && cp <= 0xFE && cp != 0xF7)
        cp -= 32;
    else if (cp == 0xFF)
        cp = 0x178;
    else if (cp == 0x153)
        cp = 0x152;
    for (const Def& d : kDefs)
        if (d.cp == cp)
            return cp;
    for (const Accented& a : kAccented)
        if (a.cp == cp)
            return cp;
    return 0;
}

uint32_t BaseLetter(uint32_t cp)
{
    const uint32_t c = Canonical(cp);
    for (const Accented& a : kAccented)
        if (a.cp == c)
            return (uint32_t)a.base;
    if (c == 0xDF)
        return 'S';
    if (c == 0x152)
        return 'O';
    if (c == 0xA1)
        return '!';
    if (c == 0xBF)
        return '?';
    return c ? c : cp;
}

const std::vector<uint32_t>& CodePoints()
{
    static const std::vector<uint32_t> v = [] {
        std::vector<uint32_t> r;
        for (const Glyph& g : Glyphs())
            r.push_back(g.cp);
        return r;
    }();
    return v;
}

float StrokePx(float capPx)
{
    return (float)PenH(CapPx(capPx)) / 100.0f;
}

int CapPx(float sizePx)
{
    return ClampCap((int)std::lround(sizePx));
}

float AdvancePx(uint32_t cp, int cap)
{
    cap = ClampCap(cap);
    if (cp == ' ')
        return (float)RoundDiv(42 * (i64)cap, 100);
    const Glyph* g = FindGlyph(cp);
    if (!g)
        g = FindGlyph('?');
    // The skeleton's width, the pen and 0.16 caps of spacing, in 1/20000 px.
    const i64 penH = PenH(cap), S = (i64)cap * 100 - penH;
    i64 adv = RoundDiv((i64)g->w * S + 200 * penH + 3200 * (i64)cap, 20000);
    if (g->mark >= 0)   // a mark placed in pixels can be wider than a narrow letter (I-diaeresis at small sizes)
        adv = std::max(adv, CeilDiv(Geometry(*g, cap).Right(), 64) + 1);
    return (float)adv;
}

float WidthPx(const std::string& utf8, int cap)
{
    float w = 0;
    for (uint32_t cp : DecodeUtf8(utf8))
        w += AdvancePx(cp, cap);
    return w;
}

const Atlas::Cell* Atlas::Find(uint32_t cp) const
{
    cp = Canonical(cp);
    for (size_t i = 0; i < cps.size(); i++)
        if (cps[i] == cp)
            return &cells[i];
    return nullptr;
}

Atlas BuildAtlas(int cap)
{
    Atlas a;
    a.cap = cap = ClampCap(cap);
    // One row height for the whole size: the highest accent to the lowest descender.
    int above = 0, below = 0, total = 0;
    std::vector<Cell> cells;
    for (const Glyph& g : Glyphs()) {
        cells.push_back(CellOf(g, cap));
        above = std::max(above, cells.back().above);
        below = std::max(below, cells.back().below);
        total += cells.back().left + cells.back().right;
    }
    const int cellH = above + below;
    a.width = std::min(2048, std::max(64, PowerOfTwo((int)ISqrt((i64)total * cellH) + 1)));
    int x = 0, y = 0;
    for (size_t i = 0; i < cells.size(); i++) {
        const int w = cells[i].left + cells[i].right;
        if (x + w > a.width) {
            x = 0;
            y += cellH;
        }
        Atlas::Cell c;
        c.x = x;
        c.y = y;
        c.w = w;
        c.h = cellH;
        c.originX = cells[i].left;
        c.originY = above;
        a.cps.push_back(Glyphs()[i].cp);
        a.cells.push_back(c);
        x += w;
    }
    a.height = PowerOfTwo(y + cellH);
    std::vector<float> cov((size_t)a.width * a.height, 0.0f);
    for (size_t i = 0; i < a.cells.size(); i++) {
        Atlas::Cell& c = a.cells[i];
        std::vector<float> one((size_t)c.w * c.h, 0.0f);
        Render(Glyphs()[i], cap, c.originX, c.originY, c.w, c.h, one.data());
        for (int yy = 0; yy < c.h; yy++)
            for (int xx = 0; xx < c.w; xx++) {
                const float v = one[(size_t)yy * c.w + xx];
                cov[(size_t)(c.y + yy) * a.width + c.x + xx] = v;
                c.inked |= v > 0.5f;
            }
    }
    a.alpha.resize(cov.size());
    for (size_t i = 0; i < cov.size(); i++)   // cov is a multiple of 1/64: exact in integers
        a.alpha[i] = (unsigned char)RoundDiv((i64)(cov[i] * 64.0f) * 255, 64);
    return a;
}

Bitmap Rasterize(uint32_t cp, int cap)
{
    Bitmap b;
    const Glyph* g = FindGlyph(cp);
    if (!g)
        return b;
    cap = ClampCap(cap);
    const Cell c = CellOf(*g, cap);
    b.w = c.left + c.right;
    b.h = c.above + c.below;
    b.originX = c.left;
    b.originY = c.above;
    b.cov.assign((size_t)b.w * b.h, 0.0f);
    Render(*g, cap, b.originX, b.originY, b.w, b.h, b.cov.data());
    return b;
}

} } }
