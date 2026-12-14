// Tests for the glyph generator (input/GlyphGen.h) on synthetic button shapes and a synthetic
// font sheet only: no game data.
#include "common/Ini.h"
#include "content/Pack.h"
#include "input/EngineInput.h"
#include "input/GlyphAtlasLoad.h"
#include "input/GlyphGen.h"
#include "input/Glyphs.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <set>

using namespace pmr::enh;
using namespace pmr::enh::glyphgen;
namespace fs = std::filesystem;

static int g_failed = 0;
static int g_checks = 0;

#define CHECK(cond) do { g_checks++; if (!(cond)) { g_failed++; std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); } } while (0)

namespace {

const uint8_t* At(const Image& im, int x, int y) { return &im.rgba[((size_t)y * im.w + (size_t)x) * 4]; }
float Lum(const uint8_t* p) { return 0.299f * p[0] + 0.587f * p[1] + 0.114f * p[2]; }

void Set(Image& im, int x, int y, int r, int g, int b, int a = 255)
{
    uint8_t* p = &im.rgba[((size_t)y * im.w + (size_t)x) * 4];
    p[0] = (uint8_t)r; p[1] = (uint8_t)g; p[2] = (uint8_t)b; p[3] = (uint8_t)a;
}

Image Blank(uint32_t w, uint32_t h)
{
    Image im;
    im.w = w;
    im.h = h;
    im.rgba.assign((size_t)w * h * 4, 0);
    return im;
}

// The body shading of the synthetic buttons: light at the top, dark at the bottom (a gloss).
int Shade(int y, int h) { return 200 - 170 * y / (h - 1); }

// A round glossy button (radius 14) or a pill (rounded 62 x 28), grey, dark rim.
Image Button(bool pill)
{
    int w = pill ? 64 : 32, h = 32;
    Image im = Blank((uint32_t)w, (uint32_t)h);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            float d;
            if (pill) {
                float cx = std::min(std::max((float)x + 0.5f, 16.0f), 48.0f);
                d = 14.0f - std::sqrt((x + 0.5f - cx) * (x + 0.5f - cx) + (y + 0.5f - 16.0f) * (y + 0.5f - 16.0f));
            } else {
                d = 14.0f - std::sqrt((x + 0.5f - 16.0f) * (x + 0.5f - 16.0f) + (y + 0.5f - 16.0f) * (y + 0.5f - 16.0f));
            }
            if (d <= 0.0f)
                continue;
            int l = d < 1.5f ? 15 : Shade(y, h);
            Set(im, x, y, l, l, l);
        }
    return im;
}

// An X (diagonal strokes 3 px) with a dark outline, like the game's Cross.
Image CrossButton(int r, int g, int b)
{
    Image im = Button(false);
    for (int y = 0; y < 32; y++)
        for (int x = 0; x < 32; x++) {
            float fx = x + 0.5f - 16.0f, fy = y + 0.5f - 16.0f;
            if (std::fabs(fx) > 8.0f || std::fabs(fy) > 8.0f)
                continue;
            float d = std::min(std::fabs(fx - fy), std::fabs(fx + fy)) / 1.4142f;
            if (d <= 1.5f)
                Set(im, x, y, r, g, b);
            else if (d <= 2.5f)
                Set(im, x, y, 20, 20, 30);
        }
    return im;
}

Image SquareButton()
{
    Image im = Button(false);
    for (int y = 9; y < 23; y++)
        for (int x = 9; x < 23; x++) {
            bool outer = x < 11 || x > 20 || y < 11 || y > 20;
            if (outer)
                Set(im, x, y, 230, 160, 240);
            else if (x < 12 || x > 19 || y < 12 || y > 19)
                Set(im, x, y, 10, 10, 10);
        }
    return im;
}

// A pill with two white bars standing for the "R1" text.
Image R1Button()
{
    Image im = Button(true);
    for (int y = 9; y < 23; y++)
        for (int x = 22; x < 42; x++) {
            bool bar = (x >= 23 && x < 29) || (x >= 35 && x < 41);
            if (bar && y >= 10 && y < 22)
                Set(im, x, y, 240, 240, 240);
            else if (bar || x == 22 || x == 29 || x == 34 || x == 41)
                Set(im, x, y, 12, 12, 12);
        }
    return im;
}

// A synthetic prompt-font sheet: every character a block with a black outline, a light line and a
// gradient body, with a light counter line in the middle; '{' / '}' are key caps with a white mark.
Image FontSheet()
{
    Image im = Blank(256, 256);
    int n = (int)std::strlen(kFontCharset);
    for (int i = 0; i < n; i++) {
        char c = kFontCharset[i];
        int ox = (i % 8) * 32, oy = (i / 8) * 32;
        if (c == '{' || c == '}') {
            for (int y = 2; y < 29; y++)
                for (int x = 1; x < 31; x++) {
                    int d = std::min(std::min(x - 1, 30 - x), std::min(y - 2, 28 - y));
                    if (d == 0)
                        Set(im, ox + x, oy + y, 0, 0, 0);
                    else if (d <= 3)
                        Set(im, ox + x, oy + y, 200, 200, 200);
                    else
                        Set(im, ox + x, oy + y, 30, 30, 34);
                }
            for (int y = 11; y < 20; y++)
                for (int x = c == '{' ? 9 : 11; x < 21; x++)
                    Set(im, ox + x, oy + y, 240, 240, 240);
            continue;
        }
        int w = (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') ? 20 : 10;
        int x0 = 16 - w / 2, x1 = x0 + w;
        for (int y = 3; y <= 28; y++)
            for (int x = x0; x < x1; x++) {
                int d = std::min(std::min(x - x0, x1 - 1 - x), std::min(y - 3, 28 - y));
                if (d < 2)
                    Set(im, ox + x, oy + y, 0, 0, 0);
                else if (d < 3 || (y == 15 && x > x0 + 5 && x < x1 - 5))
                    Set(im, ox + x, oy + y, 238, 230, 106);
                else
                    Set(im, ox + x, oy + y, 8 + 7 * (y - 3), 49, 74);
            }
    }
    return im;
}

Sources PcSources()
{
    Sources s;
    s.cross = CrossButton(90, 150, 250);
    s.square = SquareButton();
    s.r1 = R1Button();
    s.font = FontSheet();
    return s;
}

bool Same(const Image& a, const Image& b)
{
    return a.w == b.w && a.h == b.h && a.rgba == b.rgba;
}

bool HasPixel(const Image& im, bool (*pred)(const uint8_t*))
{
    for (size_t i = 0; i < (size_t)im.w * im.h; i++)
        if (pred(&im.rgba[i * 4]))
            return true;
    return false;
}

std::string TempDir(const char* name)
{
    fs::path p = fs::temp_directory_path() / name;
    std::error_code ec;
    fs::remove_all(p, ec);
    fs::create_directories(p, ec);
    return p.string();
}

// A PC pack with RGBA textures (format 0xA0), written to `path`.
bool WritePcPack(const std::string& path, const std::vector<std::pair<std::string, const Image*>>& textures)
{
    using namespace pmr::enh::content;
    PackFile p;
    p.platform = PackPlatform::PC;
    PackFile::Entry e;
    e.group = 1;
    e.header.assign(0x1E, 0);
    const uint32_t table = 0x40;
    uint32_t data = table + 0x40 * (uint32_t)textures.size();
    for (const auto& t : textures)
        data += (uint32_t)t.second->rgba.size();
    e.data.assign(data, 0);
    e.header[kH_TexTable] = table;
    e.header[kH_TexCount] = (uint32_t)textures.size();
    uint32_t at = table + 0x40 * (uint32_t)textures.size();
    for (size_t i = 0; i < textures.size(); i++) {
        uint8_t* d = &e.data[table + 0x40 * i];
        const Image& im = *textures[i].second;
        d[0] = 0xA0;
        d[2] = (uint8_t)std::lround(std::log2((double)im.w));
        d[3] = (uint8_t)std::lround(std::log2((double)im.h));
        d[8] = (uint8_t)at; d[9] = (uint8_t)(at >> 8); d[10] = (uint8_t)(at >> 16); d[11] = (uint8_t)(at >> 24);
        std::memcpy(d + 12, textures[i].first.c_str(), textures[i].first.size());
        e.relocs.push_back(table + 0x40 * (uint32_t)i + 8);
        std::memcpy(&e.data[at], im.rgba.data(), im.rgba.size());
        at += (uint32_t)im.rgba.size();
    }
    p.entries.push_back(e);
    p.trailer.assign(0x80, ' ');
    Bytes out;
    return p.Write(out) && WriteFileBytes(path, out);
}

} // namespace

static void TestExtractShape()
{
    Image cross = CrossButton(90, 150, 250);
    ButtonShape s = ExtractShape(cross);
    CHECK(s.symbolPixels > 20);
    CHECK(s.symbolColour.b > 200 && s.symbolColour.r < 150);
    CHECK(s.symbolEdge.r < 60 && s.symbolEdge.g < 60);
    CHECK(s.stroke >= 1.5f && s.stroke <= 5.0f);
    CHECK(s.rim == 2 && s.inner.w > 20 && s.inner.x >= 2 && s.inner.x + s.inner.w <= 30);
    // The symbol is gone: every inside pixel is grey and close to the body's shading of its row.
    bool clean = true, alphaKept = true;
    for (int y = 0; y < 32; y++)
        for (int x = 0; x < 32; x++) {
            const uint8_t* p = At(s.body, x, y);
            alphaKept &= p[3] == At(cross, x, y)[3];
            float fx = x + 0.5f - 16.0f, fy = y + 0.5f - 16.0f;
            if (fx * fx + fy * fy > 11.0f * 11.0f)
                continue;
            int sat = std::max(p[0], std::max(p[1], p[2])) - std::min(p[0], std::min(p[1], p[2]));
            clean &= sat < 20 && std::fabs(Lum(p) - Shade(y, 32)) < 28.0f;
        }
    CHECK(clean && alphaKept);
    // Without a symbol nothing is taken.
    ButtonShape plain = ExtractShape(Button(false));
    CHECK(plain.symbolPixels < 4 && Same(plain.body, Button(false)));
    // White bars on a pill; a key cap with a protected frame.
    ButtonShape pill = ExtractShape(R1Button());
    CHECK(pill.symbolColour.r > 220 && pill.symbolPixels > 60);
    CHECK(std::fabs(Lum(At(pill.body, 25, 15)) - Shade(15, 32)) < 28.0f);
    GameFont font(FontSheet());
    ButtonShape cap = ExtractShape(font.Cell('}'), 5);
    CHECK(cap.symbolColour.r > 220 && Lum(At(cap.body, 15, 15)) < 60.0f);
    CHECK(Lum(At(cap.body, 2, 15)) > 150.0f);   // the frame stays
    // Tint: the shading moves to the target colour.
    Image green = TintBody(s, Rgb(0, 200, 0));
    const uint8_t* c = At(green, 16, 18);
    CHECK(c[1] > c[0] + 30 && c[1] > c[2] + 30);
    // Stretch: the end caps stay, the middle column repeats.
    Image wide = StretchWidth(pill.body, 96);
    CHECK(wide.w == 96 && wide.h == 32 && std::memcmp(At(wide, 0, 16), At(pill.body, 0, 16), 4) == 0 &&
          std::memcmp(At(wide, 95, 16), At(pill.body, 63, 16), 4) == 0 && std::memcmp(At(wide, 50, 16), At(pill.body, 32, 16), 4) == 0);
}

static void TestFont()
{
    Image sheet = FontSheet();
    GameFont f(sheet);
    CHECK(f.Valid());
    CHECK(f.Has('A') && f.Has('a') && f.Has('7') && f.Has(' ') && f.Has('['));   // '[' from the built-in outlines
    CHECK(!f.Has('@') && !f.Has('{') && !f.Has('#'));
    CHECK(f.Measure("AB", 16.0f) > f.Measure("A", 16.0f) && f.Measure("A", 32.0f) > f.Measure("A", 16.0f));
    Image dst = Blank(64, 32);
    f.Draw(dst, "AB", 32.0f, 16.0f, 16.0f, 0.0f, Rgb(255, 255, 255), Rgb(0, 0, 0));
    CHECK(HasPixel(dst, [](const uint8_t* p) { return p[3] > 200 && p[0] > 220; }));
    CHECK(HasPixel(dst, [](const uint8_t* p) { return p[3] > 200 && p[0] < 30; }));
    // The light counter line of the synthetic letters stays dark in the drawn text.
    Image big = Blank(64, 64);
    f.Draw(big, "A", 32.0f, 32.0f, 52.0f, 0.0f, Rgb(255, 255, 255), Rgb(0, 0, 0));
    CHECK(Lum(At(big, 32, 31)) < 100.0f && Lum(At(big, 32, 22)) > 200.0f);
    // Fitting: a long text is shrunk into maxW.
    Image narrow = Blank(64, 32);
    f.Draw(narrow, "WWWWWWWW", 32.0f, 16.0f, 20.0f, 30.0f, Rgb(255, 255, 255), Rgb(0, 0, 0));
    bool outside = false;
    for (int y = 0; y < 32; y++)
        for (int x = 0; x < 64; x++)
            outside |= (x < 15 || x > 48) && At(narrow, x, y)[3] > 0;
    CHECK(!outside);
    Image cell = f.Cell('{');
    CHECK(cell.w == 32 && std::memcmp(At(cell, 10, 15), At(sheet, 10, 224 + 15), 4) == 0);
    CHECK(f.Cell('~').w == 0);
}

static void TestGlyphSet()
{
    Sources src = PcSources();
    CHECK(src.HasPc() && !src.HasPsp());
    std::vector<GlyphImage> glyphs = GenerateGlyphs(src);
    std::vector<std::string> names = GlyphNames();
    CHECK(glyphs.size() == names.size() && glyphs.size() > 150);
    std::set<std::string> have;
    for (size_t i = 0; i < glyphs.size(); i++) {
        have.insert(glyphs[i].name);
        CHECK(i < names.size() && glyphs[i].name == names[i]);
        CHECK(glyphs[i].image.w >= 16 && glyphs[i].image.h == 32);
    }
    const char* const expect[] = { "xbox_A", "xbox_B", "xbox_X", "xbox_Y", "xbox_View", "xbox_Menu", "xbox_Back", "xbox_Start",
        "xbox_LB", "xbox_RT", "xbox_LS", "xbox_RS", "ps_Cross", "ps_Circle", "ps_Square", "ps_Triangle", "ps_L1", "ps_R1",
        "ps_L2", "ps_R2", "ps_L3", "ps_Options", "ps_Create", "ps_Share", "ps_Select", "switch_A", "switch_Plus", "switch_Minus",
        "switch_ZL", "switch_ZR", "gc_A", "gc_Z", "steam_A", "steam_L4", "steam_Stick", "pad_Dpad", "pad_DpadUp", "pad_DpadLeft",
        "pad_LStick", "pad_LStick_Left", "pad_RStick_Down", "kb_W", "kb_ESCAPE", "kb_RETURN", "kb_NUMPAD8", "kb_NUMPADENTER",
        "kb_UP", "kb_LSHIFT", "kb_SPACE", "kb_F12", "kb_LBRACKET" };
    for (const char* e : expect)
        CHECK(have.count(e) == 1);
    auto find = [&](const char* n) -> const Image& {
        for (const GlyphImage& g : glyphs)
            if (g.name == n)
                return g.image;
        static Image none;
        return none;
    };
    // PlayStation keeps the game's shapes; the R1 pill is the game's own.
    CHECK(Same(find("ps_Cross"), src.cross) && Same(find("ps_Square"), src.square) && Same(find("ps_R1"), src.r1));
    CHECK(HasPixel(find("ps_Circle"), [](const uint8_t* p) { return p[0] > 200 && p[1] < 120 && p[3] > 200; }));     // red ring
    CHECK(HasPixel(find("ps_Triangle"), [](const uint8_t* p) { return p[1] > 180 && p[0] < 120 && p[3] > 200; }));   // green
    // Xbox letters in the family colours, Switch on grey with white letters.
    CHECK(HasPixel(find("xbox_A"), [](const uint8_t* p) { return p[1] > 160 && p[0] < 140 && p[2] < 120; }));
    CHECK(HasPixel(find("xbox_B"), [](const uint8_t* p) { return p[0] > 200 && p[1] < 100; }));
    CHECK(HasPixel(find("xbox_X"), [](const uint8_t* p) { return p[2] > 200 && p[0] < 100; }));
    CHECK(!HasPixel(find("switch_A"), [](const uint8_t* p) { return std::abs(p[0] - p[1]) > 30 || std::abs(p[1] - p[2]) > 30; }));
    CHECK(HasPixel(find("switch_A"), [](const uint8_t* p) { return p[0] > 230 && p[3] > 200; }));
    // Key caps: the original Enter / Esc, wider caps for long labels and tags.
    GameFont font(src.font);
    CHECK(Same(find("kb_RETURN"), font.Cell('{')) && Same(find("kb_ESCAPE"), font.Cell('}')));
    CHECK(find("kb_W").w == 32 && find("kb_NUMPAD8").w > 32 && find("kb_SPACE").w > 32 && find("kb_LSHIFT").w > find("kb_W").w);
    // Shoulders and long system names stretch the pill.
    CHECK(find("xbox_LB").w == 64 && find("ps_Options").w >= 64);

    // Every name the glyph lookup can produce exists: all buttons and stick directions of every
    // family, and every bindable key.
    const ControllerFamily fams[] = { ControllerFamily::Generic, ControllerFamily::Xbox, ControllerFamily::PlayStation,
                                      ControllerFamily::Nintendo, ControllerFamily::GameCube, ControllerFamily::SteamController,
                                      ControllerFamily::SteamDeck };
    const ControllerVariant vars[] = { ControllerVariant::None, ControllerVariant::Xbox360, ControllerVariant::XboxOne,
                                       ControllerVariant::PS3, ControllerVariant::PS4, ControllerVariant::PS5, ControllerVariant::SwitchPro };
    bool all = true;
    for (ControllerFamily f : fams)
        for (ControllerVariant v : vars) {
            for (int b = 0; b < kPadButtonCount; b++) {
                std::string n = PadButtonGlyphName(f, v, (PadButton)b, nullptr);
                if (!n.empty() && !have.count(n.substr(7))) {
                    all = false;
                    std::printf("missing %s\n", n.c_str());
                }
            }
            for (int a = 0; a < kPadAxisCount; a++)
                for (int sign = 0; sign < 2; sign++) {
                    Binding bd;
                    bd.kind = sign ? Binding::AxisPositive : Binding::AxisNegative;
                    bd.axis = (PadAxis)a;
                    std::string n = PadGlyphName(f, v, bd, FaceMapping::ByLabel, nullptr);
                    if (!n.empty() && !have.count(n.substr(7))) {
                        all = false;
                        std::printf("missing %s\n", n.c_str());
                    }
                }
        }
    for (int dik = 1; dik < 256; dik++)
        if (DikName(dik) && ScancodeFromDik(dik) && !have.count(KeyGlyphName(DikName(dik)).substr(7))) {
            all = false;
            std::printf("missing key %s\n", DikName(dik));
        }
    CHECK(all);
    // The original defaults show generated glyphs on every family.
    BindingSet gp = DefaultGamepadBindings(1), kb = DefaultKeyboardBindings(1);
    struct Lookup { static bool In(const char* t, void* u) { return ((std::set<std::string>*)u)->count(std::string(t).substr(7)) == 1; } };
    bool shown = true;
    for (int i = 0; i < kActionCount; i++) {
        for (const Binding& b : gp.actions[i])
            for (ControllerFamily f : fams)   // (a GameCube pad has no LB: that binding stays text)
                if (!PadGlyphName(f, ControllerVariant::None, b, FaceMapping::ByLabel, nullptr).empty())
                    shown &= ResolvePadGlyph(f, ControllerVariant::None, b, FaceMapping::ByLabel, nullptr, &Lookup::In, &have).source ==
                             GlyphSource::OriginalArt;
        for (const Binding& b : kb.actions[i])
            shown &= ResolveKeyGlyph(b.keyName.c_str(), &Lookup::In, &have).source == GlyphSource::OriginalArt;
    }
    CHECK(shown);

    // With the PSP art: the PSP's three shapes, the Square in their colour.
    Sources psp = src;
    psp.pspCross = CrossButton(240, 240, 240);
    psp.pspCircle = Button(false);
    psp.pspTriangle = Button(false);
    CHECK(psp.HasPsp());
    std::vector<GlyphImage> withPsp = GenerateGlyphs(psp);
    CHECK(withPsp.size() == glyphs.size());
    for (const GlyphImage& g : withPsp) {
        if (g.name == "ps_Cross")
            CHECK(Same(g.image, psp.pspCross));
        if (g.name == "ps_Circle")
            CHECK(Same(g.image, psp.pspCircle));
        if (g.name == "ps_Square") {
            CHECK(!Same(g.image, src.square));
            CHECK(HasPixel(g.image, [](const uint8_t* p) { return p[0] > 200 && p[1] > 200 && p[2] > 200 && p[3] > 200; }));
            CHECK(!HasPixel(g.image, [](const uint8_t* p) { return p[0] > 200 && p[1] < 190 && p[2] > 200; }));   // no pink left
        }
    }
    // No PC art, no glyphs.
    Sources none;
    CHECK(GenerateGlyphs(none).empty());
}

static void TestAtlas()
{
    std::vector<GlyphImage> glyphs = GenerateGlyphs(PcSources());
    Atlas a = BuildAtlas(glyphs);
    CHECK(a.entries.size() == glyphs.size());
    CHECK((a.image.w & (a.image.w - 1)) == 0 && (a.image.h & (a.image.h - 1)) == 0);
    bool inside = true, overlap = false, pixels = true;
    for (size_t i = 0; i < a.entries.size(); i++) {
        const AtlasEntry& e = a.entries[i];
        inside &= e.x >= 0 && e.y >= 0 && e.x + e.w <= (int)a.image.w && e.y + e.h <= (int)a.image.h && e.name == glyphs[i].name;
        for (size_t j = i + 1; j < a.entries.size(); j++) {
            const AtlasEntry& f = a.entries[j];
            overlap |= e.x < f.x + f.w && f.x < e.x + e.w && e.y < f.y + f.h && f.y < e.y + e.h;
        }
        pixels &= std::memcmp(At(a.image, e.x + e.w / 2, e.y + e.h / 2), At(glyphs[i].image, e.w / 2, e.h / 2), 4) == 0;
    }
    CHECK(inside && !overlap && pixels);
}

static void TestFolderAndSources()
{
    // Synthetic packs in a fake install: Intrface.xpc (case of the name differs), gShared.xpc.
    std::string game = TempDir("pmr_glyphgen_game");
    Sources src = PcSources();
    CHECK(WritePcPack((fs::path(game) / "INTRFACE.XPC").string(),
                      { { "other.btf", &src.square }, { kTexCross, &src.cross }, { kTexSquare, &src.square }, { kTexR1, &src.r1 } }));
    Sources loaded;
    std::string err;
    CHECK(!LoadSources(game, "", &loaded, &err) && err.find("gShared") != std::string::npos);
    CHECK(WritePcPack((fs::path(game) / "gShared.xpc").string(), { { kTexFont, &src.font } }));
    CHECK(LoadSources(game, (fs::path(game) / "missing.xpp").string(), &loaded, &err));
    CHECK(Same(loaded.cross, src.cross) && Same(loaded.r1, src.r1) && Same(loaded.font, src.font) && !loaded.HasPsp());

    std::string out = (fs::path(TempDir("pmr_glyphgen_out")) / "glyphs").string();
    GenerateReport rep;
    CHECK(GenerateGlyphFolder(game, "", out, &rep, &err));
    CHECK(rep.glyphs == (int)GlyphNames().size() && !rep.psp && rep.outDir == out);
    CHECK(fs::exists(fs::path(out) / "xbox_A.png") && fs::exists(fs::path(out) / "kb_NUMPAD8.png") && fs::exists(fs::path(out) / "atlas.png"));
    CHECK(!fs::exists(out + ".partial"));
    Ini atlas, info;
    CHECK(atlas.Load((fs::path(out) / "atlas.ini").string()) && atlas.GetInt("Atlas", "Count", 0) == rep.glyphs);
    CHECK(!atlas.Get("Glyphs", "pad_DpadUp").empty());
    CHECK(info.Load((fs::path(out) / "glyphs.ini").string()) && info.Get("Glyphs", "PspSource") == "none" &&
          info.GetInt("Glyphs", "GeneratorVersion", 0) == kGeneratorVersion);
    // PNG signature.
    pmr::enh::content::Bytes png;
    CHECK(pmr::enh::content::ReadFileBytes((fs::path(out) / "ps_Circle.png").string(), png) && png.size() > 8 && png[1] == 'P' && png[2] == 'N');
    // The runtime's atlas loader reads the folder back (glyph-resolve).
    GlyphAtlas atlasBack;
    std::string lerr;
    CHECK(LoadGlyphAtlas(out, &atlasBack, &lerr) && atlasBack.HasImage() && (int)atlasBack.Count() == rep.glyphs);
    const GlyphAtlasRect* ga = atlasBack.Find("glyphs/xbox_A");
    CHECK(ga && ga->w > 4 && ga->h > 4 && atlasBack.Find("kb_NUMPAD8") && !atlasBack.Find("xbox_Nothing"));
    if (ga) {   // the atlas pixels of a glyph are its PNG's
        pmr::enh::content::Bytes one;
        pmr::enh::content::Image gi;
        CHECK(pmr::enh::content::ReadFileBytes((fs::path(out) / "xbox_A.png").string(), one) &&
              pmr::enh::content::DecodePng(one.data(), one.size(), &gi) && (int)gi.w == ga->w && (int)gi.h == ga->h);
        bool same = gi.rgba.size() == (size_t)ga->w * ga->h * 4;
        for (int y = 0; y < ga->h && same; y++)
            same = std::memcmp(&gi.rgba[(size_t)y * ga->w * 4], &atlasBack.rgba[((size_t)(ga->y + y) * atlasBack.Width() + ga->x) * 4],
                               (size_t)ga->w * 4) == 0;
        CHECK(same);
    }
    CHECK(!LoadGlyphAtlas(out + "-missing", &atlasBack, &lerr) && atlasBack.Empty() && !lerr.empty());
    // Regenerating replaces the folder.
    CHECK(WriteGlyphFolder(src, out, &rep, &err) && fs::exists(fs::path(out) / "xbox_A.png"));
    // A broken install: no glyphs, a reason.
    fs::remove(fs::path(game) / "INTRFACE.XPC");
    CHECK(!GenerateGlyphFolder(game, "", out + "2", &rep, &err) && !err.empty() && !fs::exists(out + "2"));
    std::error_code ec;
    fs::remove_all(game, ec);
    fs::remove_all(fs::path(out).parent_path(), ec);
}

int main()
{
    TestExtractShape();
    TestFont();
    TestGlyphSet();
    TestAtlas();
    TestFolderAndSources();
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
