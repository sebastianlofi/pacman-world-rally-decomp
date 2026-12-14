// Unit tests for the light overlay face (gfx/LightFont.h) and where the overlay uses it (gfx/OverlayCanvas.h
// SetLightBelow, game/ControlsScreen.h kLightBelow, game/PadJoin.h kMinTextPx).
#include "game/ControlsScreen.h"
#include "game/PadJoin.h"
#include "game/Settings.h"
#include "gfx/LightFont.h"
#include "gfx/OverlayCanvas.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

using namespace pmr::enh;

static int g_failed = 0;
static int g_checks = 0;

#define CHECK(cond) do { g_checks++; if (!(cond)) { g_failed++; std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); } } while (0)
#define CHECKF(cond, ...) do { g_checks++; if (!(cond)) { g_failed++; std::printf("FAIL %s:%d: %s: ", __FILE__, __LINE__, #cond); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

namespace {

// Ink: coverage of at least one half.
int Components(const light::Bitmap& b)
{
    std::vector<int> seen((size_t)b.w * b.h, 0);
    int n = 0;
    std::vector<int> stack;
    for (int i = 0; i < b.w * b.h; i++) {
        if (seen[(size_t)i] || b.cov[(size_t)i] < 0.5f)
            continue;
        n++;
        stack.assign(1, i);
        seen[(size_t)i] = 1;
        while (!stack.empty()) {
            const int k = stack.back();
            stack.pop_back();
            const int x = k % b.w, y = k / b.w;
            for (int dy = -1; dy <= 1; dy++)
                for (int dx = -1; dx <= 1; dx++) {
                    const int nx = x + dx, ny = y + dy;
                    if (nx < 0 || ny < 0 || nx >= b.w || ny >= b.h)
                        continue;
                    const int j = ny * b.w + nx;
                    if (!seen[(size_t)j] && b.cov[(size_t)j] >= 0.5f) {
                        seen[(size_t)j] = 1;
                        stack.push_back(j);
                    }
                }
        }
    }
    return n;
}

// The share of ink pixels two glyphs do not have in common (aligned at their origin).
float Difference(const light::Bitmap& a, const light::Bitmap& b)
{
    int diff = 0, uni = 0;
    const int w = std::max(a.w, b.w), h = std::max(a.h, b.h);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            auto ink = [](const light::Bitmap& m, int xx, int yy) {
                return xx < m.w && yy < m.h && m.cov[(size_t)yy * m.w + xx] >= 0.5f;
            };
            const bool p = ink(a, x, y), q = ink(b, x, y);
            diff += p != q;
            uni += p || q;
        }
    return uni ? (float)diff / (float)uni : 0.0f;
}

// The separate pieces a glyph is drawn in: a mark, a dot, a second stroke of '"' or '='.
int Pieces(uint32_t cp)
{
    switch (cp) {
    case '%': return 3;
    case '"': case ':': case ';': case '!': case '?': case '=': case 0xA1: case 0xBF: return 2;
    case 0xC4: case 0xCB: case 0xCF: case 0xD6: case 0xDC: case 0x178: return 3;   // diaeresis
    case 0xC7: return 1;                                                           // the cedilla hangs from the C
    default: return light::BaseLetter(cp) != cp && cp >= 0xC0 && cp != 0xDF && cp != 0x152 ? 2 : 1;
    }
}

std::string Name(uint32_t cp)
{
    char b[16];
    if (cp < 128)
        std::snprintf(b, sizeof b, "'%c'", (char)cp);
    else
        std::snprintf(b, sizeof b, "U+%04X", (unsigned)cp);
    return b;
}

}

static void TestCharacterSet()
{
    const std::vector<uint32_t>& cps = light::CodePoints();
    // Every character the heavy face has, and the accented capitals of French, German, Italian, Spanish.
    const char* ascii = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.,:;!?+-*/\\=%\"'()";
    for (const char* p = ascii; *p; p++)
        CHECKF(light::Canonical((uint32_t)(unsigned char)*p) == (uint32_t)(unsigned char)*p, "%c", *p);
    const uint32_t accented[] = { 0xC0, 0xC1, 0xC2, 0xC4, 0xC7, 0xC8, 0xC9, 0xCA, 0xCB, 0xCC, 0xCD, 0xCE, 0xCF, 0xD1, 0xD2,
                                  0xD3, 0xD4, 0xD6, 0xD9, 0xDA, 0xDB, 0xDC, 0xDF, 0x152, 0x178, 0xA1, 0xBF };
    for (uint32_t cp : accented)
        CHECKF(light::Canonical(cp) == cp, "U+%04X", (unsigned)cp);
    CHECK(cps.size() == std::strlen(ascii) + sizeof accented / sizeof accented[0]);
    // Lower case input draws upper case.
    CHECK(light::Canonical('a') == 'A' && light::Canonical(0xE9) == 0xC9 && light::Canonical(0xFC) == 0xDC &&
          light::Canonical(0xFF) == 0x178 && light::Canonical(0x153) == 0x152 && light::Canonical(0xDF) == 0xDF);
    CHECK(light::Canonical(0x263A) == 0 && light::Canonical('#') == 0);
    CHECK(light::BaseLetter(0xC9) == 'E' && light::BaseLetter(0xE7) == 'C' && light::BaseLetter('Q') == 'Q');
    // UTF-8 both ways, bad bytes as '?'.
    const std::string s = "Sch\xC3\xBCtze \xC2\xBF" "Ma\xC3\xB1" "ana?";
    const std::vector<uint32_t> d = light::DecodeUtf8(s);
    CHECK(d.size() == 16 && d[3] == 0xFC && d[8] == 0xBF && d[11] == 0xF1);
    CHECK(light::EncodeUtf8(d) == s);
    CHECK(light::DecodeUtf8("A\xFF" "B") == (std::vector<uint32_t>{ 'A', '?', 'B' }));
    CHECK(SanitizeOverlayText("caf\xC3\xA9 #1_x") == "CAF\xC3\x89 1 X");
}

static void TestGlyphs()
{
    // Every glyph at every size: full-strength ink, an advance wider than the ink, the ink inside the cell; no stroke
    // broken and no dot or accent lost or run into the letter (exactly the pieces the design has); the look-alikes
    // apart.
    const std::vector<uint32_t>& cps = light::CodePoints();
    for (int cap = 6; cap <= 48; cap++) {   // drawn from 6 px (CapPx)
        // In hundredths of a pixel: with x87 excess precision (i686 gcc) 1.15f compares as 1.15, above the float
        // StrokePx returns for 115 / 100.
        const long stroke100 = std::lround(light::StrokePx((float)cap) * 100.0f);
        CHECK(stroke100 >= 115 && stroke100 <= std::max(150L, 12L * cap + 50L));
        for (size_t i = 0; i < cps.size(); i++) {
            const light::Bitmap b = light::Rasterize(cps[i], cap);
            float peak = 0;
            int right = -1;
            for (int y = 0; y < b.h; y++)
                for (int x = 0; x < b.w; x++) {
                    const float v = b.cov[(size_t)y * b.w + x];
                    peak = std::max(peak, v);
                    if (v >= 0.5f)
                        right = std::max(right, x);
                    if (x == 0 || y == 0 || x == b.w - 1 || y == b.h - 1)
                        CHECKF(v == 0.0f, "%s cap %d ink on the cell edge", Name(cps[i]).c_str(), cap);
                }
            CHECKF(peak >= 0.99f, "%s cap %d peak %.2f", Name(cps[i]).c_str(), cap, peak);
            const float adv = light::AdvancePx(cps[i], cap);
            CHECKF(adv > 0 && (float)(right - b.originX) < adv, "%s cap %d ink to %d, advance %.0f", Name(cps[i]).c_str(), cap,
                   right - b.originX, adv);
            const int n = Components(b);
            if (cps[i] == '%' && cap < 10)   // two rings and a slash under 10 px: the rings touch the slash corner to corner
                continue;
            CHECKF(n == Pieces(cps[i]), "%s cap %d: %d pieces, %d by design", Name(cps[i]).c_str(), cap, n, Pieces(cps[i]));
        }
        // A capital's ink is exactly `cap` rows tall, from the origin row (the size the layout reserves).
        {
            const light::Bitmap h = light::Rasterize('H', cap);
            int top = -1, bottom = -1;
            for (int y = 0; y < h.h; y++)
                for (int x = 0; x < h.w; x++)
                    if (h.cov[(size_t)y * h.w + x] >= 0.5f) {
                        top = top < 0 ? y : top;
                        bottom = y;
                    }
            CHECKF(top == h.originY && bottom == h.originY + cap - 1, "cap %d: H rows %d..%d, origin %d", cap, top, bottom, h.originY);
        }
        // Look-alikes: the pairs the brief names differ in at least 12 % of their ink, the other near pairs in at
        // least 10 % (P / R differ by R's leg only).
        const uint32_t named[][2] = { { 'I', '1' }, { 'I', 'L' }, { 'L', '1' }, { 'O', '0' }, { '0', 'Q' }, { 'B', '8' },
                                      { 'S', '5' } };
        for (const auto& p : named) {
            const float d = Difference(light::Rasterize(p[0], cap), light::Rasterize(p[1], cap));
            CHECKF(d >= 0.12f, "%s / %s cap %d differ by %.2f", Name(p[0]).c_str(), Name(p[1]).c_str(), cap, d);
        }
        // O / Q: Q's tail reaches below the baseline (two pixels from 7 px up, one at 6), where O and 0 have no ink.
        auto below = [cap](uint32_t cp) {
            const light::Bitmap b = light::Rasterize(cp, cap);
            int n = 0;
            for (int y = b.originY + cap; y < b.h; y++)   // a capital's ink is rows originY .. originY + cap - 1
                for (int x = 0; x < b.w; x++)
                    n += b.cov[(size_t)y * b.w + x] >= 0.5f;
            return n;
        };
        CHECKF(below('Q') >= (cap >= 7 ? 2 : 1) && below('O') == 0 && below('0') == 0, "cap %d", cap);
        const uint32_t near[][2] = { { 'Z', '2' }, { 'G', '6' }, { 'D', 'O' }, { 'C', 'G' }, { 'E', 'F' }, { 'P', 'R' },
                                     { 'U', 'V' }, { 'M', 'N' }, { 'H', 'N' }, { '3', '8' }, { '6', '8' }, { '9', '8' } };
        for (const auto& p : near) {
            const float d = Difference(light::Rasterize(p[0], cap), light::Rasterize(p[1], cap));
            CHECKF(d >= 0.1f, "%s / %s cap %d differ by %.2f", Name(p[0]).c_str(), Name(p[1]).c_str(), cap, d);
        }
    }
    std::printf("glyphs: %zu\n", cps.size());
    // Advances: a space, '?' for unknown characters, the text width is the sum.
    CHECK(light::AdvancePx(' ', 10) == 4.0f);
    CHECK(light::AdvancePx(0x263A, 10) == light::AdvancePx('?', 10));
    CHECK(light::WidthPx("AB", 12) == light::AdvancePx('A', 12) + light::AdvancePx('B', 12));
    CHECK(light::CapPx(4.2f) == 6 && light::CapPx(8.4f) == 8 && light::CapPx(8.6f) == 9);
    // The atlas holds every glyph, inked, inside the image.
    for (int cap : { 6, 8, 11, 16, 24 }) {
        const light::Atlas a = light::BuildAtlas(cap);
        CHECK(a.cap == cap && a.alpha.size() == (size_t)a.width * a.height && a.cells.size() == cps.size());
        for (size_t i = 0; i < cps.size(); i++) {
            const light::Atlas::Cell* c = a.Find(cps[i]);
            CHECKF(c && c->inked && c->x + c->w <= a.width && c->y + c->h <= a.height, "%s cap %d", Name(cps[i]).c_str(), cap);
        }
        CHECK(a.Find('e') == a.Find('E') && a.Find(0x263A) == nullptr);
    }
}

static void TestThreshold()
{
    // The canvas rule.
    OverlayCanvas c;
    c.SetLightBelow(10.0f);
    c.Text(0, 0, 9.9f, "SMALL", OverlayColor());
    c.Text(0, 0, 10.0f, "BIG", OverlayColor());
    c.Text(0, 0, 8.0f, "TITLE", OverlayColor(), OverlayColor(), OverlayFontStyle::Outlined);
    CHECK(c.Commands().size() == 3 && c.Commands()[0].style == OverlayFontStyle::Light &&
          c.Commands()[1].style == OverlayFontStyle::Plain && c.Commands()[2].style == OverlayFontStyle::Outlined);
    CHECK(c.Commands()[0].rect.w == c.TextWidth("SMALL", 9.9f) && c.TextWidth("SMALL", 9.9f) == light::WidthPx("SMALL", 10));
    CHECK(c.Commands()[1].rect.w == OverlayTextWidth("BIG", 10.0f));
    const std::string fit = c.Fit("A VERY LONG CONTROLLER NAME", 8.0f, 60.0f);
    CHECK(fit.size() > 3 && fit.compare(fit.size() - 3, 3, "...") == 0 && c.TextWidth(fit, 8.0f) <= 60.0f);
    OverlayCanvas never;
    never.Text(0, 0, 3.0f, "X", OverlayColor());
    CHECK(never.Commands()[0].style == OverlayFontStyle::Plain);

    // The Controls screen: every plain text under 10 units is light, the rest heavy; all inside the panel.
    EnhancedSettings s;
    controls::ControlsScreen m;
    m.Open(0);
    controls::DeviceView dv;
    dv.pads[0].connected = true;
    dv.pads[0].name = "Scripted Xbox 360 Controller";
    dv.routed[0] = 0;
    const int sizes[][2] = { { 640, 480 }, { 1280, 720 }, { 1920, 1080 }, { 3440, 1440 } };
    for (const auto& sz : sizes)
        for (float hud : { 0.75f, 1.0f }) {
            OverlayCanvas canvas;
            const controls::ControlsLayout L = controls::BuildControlsScreen(m, s, dv, nullptr, sz[0], sz[1], hud, 0, &canvas);
            int light = 0, heavy = 0;
            for (const OverlayCmd& cmd : canvas.Commands()) {
                if (cmd.kind != OverlayCmd::Text)
                    continue;
                const bool small = cmd.size < controls::kLightBelow * L.unit - 1e-3f;
                CHECKF((cmd.style == OverlayFontStyle::Light) == small, "%dx%d %.2f '%s' size %.1f", sz[0], sz[1], hud,
                       cmd.text.c_str(), cmd.size);
                (cmd.style == OverlayFontStyle::Light ? light : heavy)++;
            }
            CHECK(heavy == 5 && light > 40);   // the title and the four player names
            CHECK(L.insideWindow && L.insidePanel);
            // The player tab's device text is not cut ("KEYBOARD + SCRIP..."): all of it, on one line or two. Only at
            // 640x480 with the HUD at 75 % (tabs 105 px wide) does this long name still need the "..." on line two.
            std::string all;
            bool cut = false;
            for (const OverlayCmd& cmd : canvas.Commands())
                if (cmd.kind == OverlayCmd::Text && L.tabs[0].Contains(cmd.rect) && cmd.text != "PLAYER 1") {
                    all += (all.empty() ? "" : " ") + cmd.text;
                    cut |= cmd.text.find("...") != std::string::npos;
                }
            const bool tiny = sz[0] == 640 && hud < 1.0f;
            CHECKF(all.find("KEYBOARD + SCRIPTED XBOX") == 0 && (tiny || (!cut && all.find("CONTROLLER") != std::string::npos)), "%dx%d %.2f: %s",
                   sz[0], sz[1], hud, all.c_str());
        }

    // The controller cards: light small text, never under kMinTextPx (logical) at any size.
    join::PadJoin j;
    join::SlotView pads[kMaxLocalPlayers];
    pads[0].connected = true;
    pads[0].name = "Scripted Xbox 360 Controller";
    int routed[kMaxLocalPlayers] = { 0, -1, -1, -1 };
    j.Update(0, pads, s, routed, true);
    for (const auto& sz : sizes)
        for (float hud : { 0.75f, 1.0f })
            for (float scale : { 1.0f, 2.0f }) {
                OverlayCanvas canvas;
                std::vector<OverlayRect> boxes;
                CHECK(join::BuildToasts(j, dv, nullptr, sz[0], sz[1], hud, 1000, &canvas, &boxes, scale) == 1);
                float smallest = 1e9f;
                for (const OverlayCmd& cmd : canvas.Commands())
                    if (cmd.kind == OverlayCmd::Text) {
                        smallest = std::min(smallest, cmd.size);
                        CHECK(cmd.style == OverlayFontStyle::Light);
                        CHECKF(boxes[0].Contains(cmd.rect), "%dx%d '%s'", sz[0], sz[1], cmd.text.c_str());
                    }
                // At least kMinTextPx logical pixels, unless the window is too narrow for a card that size.
                const float want = std::min(join::kMinTextPx * scale, 7.0f * (float)sz[0] / 290.0f);
                CHECKF(smallest >= want - 0.01f, "%dx%d hud %.2f scale %.0f: %.1f", sz[0], sz[1], hud, scale, smallest);
                CHECK(boxes[0].x >= 0 && boxes[0].Right() <= (float)sz[0]);
            }
}

// The pixels pinned: an FNV-1a hash per capital height 6..48 over every glyph's cell (size, origin), its coverage
// (multiples of 1/64, as integers) and its advance. The rasteriser is integer-only, so these are the same on every
// CPU and compiler (arm64, x86_64, i686; clang, gcc, MSVC); a change here is a change of the face, or a platform
// drift, and must be looked at, not re-pinned blindly.
static uint64_t SizeHash(int cap)
{
    uint64_t h = 1469598103934665603ULL;
    auto add = [&h](uint32_t v) {
        for (int i = 0; i < 4; i++) {
            h ^= (v >> (8 * i)) & 0xFF;
            h *= 1099511628211ULL;
        }
    };
    for (uint32_t cp : light::CodePoints()) {
        const light::Bitmap b = light::Rasterize(cp, cap);
        add(cp);
        add((uint32_t)b.w);
        add((uint32_t)b.h);
        add((uint32_t)b.originX);
        add((uint32_t)b.originY);
        for (float v : b.cov)
            add((uint32_t)(v * 64.0f));
        add((uint32_t)light::AdvancePx(cp, cap));
    }
    return h;
}

static void TestPinnedPixels()
{
    static const uint64_t kPinned[43] = {
        0x815de8f2acc7b0daULL,   // 6 px
        0x2ab0d3ff4ae09dcaULL,   // 7 px
        0x0e1647bd4d7e06cdULL,   // 8 px
        0xf5f871ec00ea6070ULL,   // 9 px
        0xc5435c6afa9fc8d2ULL,   // 10 px
        0x6562db2d9ef2bd4bULL,   // 11 px
        0x06c9d292e8b5b81eULL,   // 12 px
        0xbbb6f109385d19c5ULL,   // 13 px
        0x05650173d439292dULL,   // 14 px
        0xc5eae3e01f4a8977ULL,   // 15 px
        0x17e34f12adf4357fULL,   // 16 px
        0xd4328d49f576b63aULL,   // 17 px
        0x444273b4f0d42c07ULL,   // 18 px
        0x65e71d00ae5238fbULL,   // 19 px
        0x2f61a6ae883557aeULL,   // 20 px
        0x2a2bf667b07d93d9ULL,   // 21 px
        0x8a8c7ec7566ee9dbULL,   // 22 px
        0xbfae46f54be3c3e6ULL,   // 23 px
        0x1ac32a38f3d97306ULL,   // 24 px
        0x83ea2ac5db696171ULL,   // 25 px
        0xcf83fb3e61183e62ULL,   // 26 px
        0xff1dee97ccbfe75eULL,   // 27 px
        0x9918aed372e4e9d4ULL,   // 28 px
        0x44e1b1e31099fc50ULL,   // 29 px
        0xf4a5f7338e94166bULL,   // 30 px
        0xf5fb338abd533d82ULL,   // 31 px
        0x44eadde4c92c7110ULL,   // 32 px
        0x16ecfa334a0b2a9eULL,   // 33 px
        0x691c5dd7a31bf61dULL,   // 34 px
        0x8a60cb6954bfa092ULL,   // 35 px
        0x0795faf59f6b78d0ULL,   // 36 px
        0x725de82b65928635ULL,   // 37 px
        0x8ae1b221113c0ccbULL,   // 38 px
        0xcf847814b519da30ULL,   // 39 px
        0x51c69e92a1e8a0e3ULL,   // 40 px
        0x4f2b76f5cb80eadeULL,   // 41 px
        0x0bd0ac0e2a0c78dfULL,   // 42 px
        0xb4d28052d584d52eULL,   // 43 px
        0x5b94393b75f80d1aULL,   // 44 px
        0xcb0f21d36456f21bULL,   // 45 px
        0x0ceb4a4f43c973e6ULL,   // 46 px
        0xba086a03377cd099ULL,   // 47 px
        0x6988c316413e9fe2ULL,   // 48 px
    };
    uint64_t all = 1469598103934665603ULL;
    for (int cap = 6; cap <= 48; cap++) {
        const uint64_t h = SizeHash(cap);
        all = (all ^ h) * 1099511628211ULL;
        CHECKF(h == kPinned[cap - 6], "cap %d: pixels hash 0x%016llx, pinned 0x%016llx", cap, (unsigned long long)h,
               (unsigned long long)kPinned[cap - 6]);
    }
    std::printf("pixels hash (all sizes 6..48): 0x%016llx\n", (unsigned long long)all);
    if (std::getenv("PMR_FONT_PRINT_HASHES"))
        for (int cap = 6; cap <= 48; cap++)
            std::printf("        0x%016llxULL,   // %d px\n", (unsigned long long)SizeHash(cap), cap);
}

int main()
{
    TestCharacterSet();
    TestGlyphs();
    TestThreshold();
    TestPinnedPixels();
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
