#include "pmr/types.h"
#include "pmr/Color.h"
#include <string.h>

class Vector2
{
public:
    Vector2() {}
    Vector2(const float x_, const float y_) : x(x_), y(y_) {}
#if defined(_MSC_VER)
    Vector2(const Vector2& o) { *this = o; }
#endif
    float x, y;
    void Add(const Vector2& a, const Vector2& b);
    static Vector2 m_zero;
};
inline void SetXY(Vector2& v, float x, float y) { v.x = x; v.y = y; }

extern "C" void SinCosRad(float a, float* s, float* c);
extern "C" size_t __cdecl strlen(const char*);
#pragma intrinsic(strlen)

#include "PMR/agents/d3v_gfx_pc.h"      // Gfx_Event, Gfx::TextureManager
#include "pmr/ViewSize.h"

namespace Gfx {

struct FontGlyph
{
    Vector2 m_uv0;
    Vector2 m_uv1;
    s16 m_ofsX;
    s16 m_ofsY;
    s16 m_width;
    s16 m_advance;
};
struct FontHeader
{
    u32 m_flags;
    float m_size;
    float m_lineHeight;
    u32 m_c;
    u32 m_10;
    u32 m_mapSize;
    const u16* m_map;
    u32 m_glyphCount;
    FontGlyph* m_glyphs;
    u8 pad24[4];
};
struct FontSlot
{
    const FontHeader* m_header;
    u16 m_tex;
    u8 m_refs;
    u8 m_owned;
    bool IsOwned() const { return m_header && m_owned; }
};

namespace Flat {
struct Vertex { Vector2 pos; Vector2 uv; Vertex() {} };
struct QuadF { Vertex v[4]; QuadF() {} };
}
namespace Text {
struct Justify
{
    u32 m_horizontal;           // 1 centre, 2 right
    u32 m_vertical;             // 0 top, 1 centre, 2 bottom
};
}

class Interface {
public:
    void* CreateQuadFlat(u32 count, u32 tex, Color color, BlendMode blend, u32 bucket, bool dynamic);
    Interface& operator<<(const Flat::QuadF& q);
};
class Display { public: u8 pad[PMR_VIEW_SIZE(0x1024, 0x103D)]; Color m_color; };

class GFX_Base {
public:
    static Display* m_pDisplay;
    static Interface* m_pInterface;
    static TextureManager* m_pTextureManager;
#if !defined(_MSC_VER)
    __attribute__((always_inline))
#endif
    static void* CreateQuadFlat(u32 count, u32 tex, Color color, BlendMode blend, u32 bucket, bool dynamic)
    {
        return m_pInterface->CreateQuadFlat(count, tex, color, blend, bucket, dynamic);
    }
};

class FontManager : public Gfx_Event
{
public:
    enum Style { STYLE_0 };

    struct HeaderCache
    {
        HeaderCache() { memset(this, 0, sizeof(HeaderCache)); }
        FontHeader m_header;
        u16 m_map[0x80];
        FontGlyph m_glyphs[96];
        u8 m_used;
        u8 padA29[7];
    };
    static HeaderCache mHeaderCache[16];

    FontManager();
    virtual ~FontManager();
    virtual void Event_Initialize();
    virtual int PrintDebug(const char* text, int line) { return 0; }

    static FontHeader* GetFontHeader();
    void FreeFontHeader(const FontHeader* h);
    void Reset();
    int Add(u16 tex, float charWidth, float charHeight, Style charCase, float glyphWidth, int charset);
    int Add(const FontHeader& h, u16 tex);
    bool Remove(unsigned int font);
    void SetCharacterSpacing(unsigned int font, u8 ch, float width, float advance);
    Vector2 GetPrintRect(const char* text, unsigned int font, float spacing);
    void HandleInvalidCharacters(const char* src, char* dst, unsigned int size);
    void PrintScale_Rotate(const char* text, Vector2 pos, u32 font, float spacing, Vector2 scale, BlendMode blend,
                           float angle, Vector2 origin, ViewIndex view);
    int Print_Rotate(const char* text, Vector2 pos, u32 font, float spacing, BlendMode blend, float angle,
                     Vector2 origin, ViewIndex view);
    int PrintParagraph_Rotate(const char* text, u32 maxChars, Vector2 pos, u32 font, BlendMode blend,
                              Text::Justify justify, Vector2 size, Vector2 spacing, Vector2 scale, Vector2 origin,
                              float angle);
    bool IsOwned(unsigned int font) { return font && m_fonts[font].IsOwned(); }

    FontSlot m_fonts[16];
};

} // namespace Gfx

// FUNCTION: PMR 0x004BDF80 // PSP: Gfx::FontManager::~FontManager()
Gfx::FontManager::~FontManager()
{
}

// FUNCTION: PMR 0x004BDF90 // PSP: Gfx::FontManager::GetFontHeader()
Gfx::FontHeader* Gfx::FontManager::GetFontHeader()
{
    for (u32 i = 0; i < 16; i++) {
        if (!mHeaderCache[i].m_used) {
            mHeaderCache[i].m_used = 1;
            return &mHeaderCache[i].m_header;
        }
    }
    return 0;
}

// FUNCTION: PMR 0x004BDFD0 // PSP: Gfx::FontManager::FreeFontHeader(const Gfx::FontHeader*)
void Gfx::FontManager::FreeFontHeader(const FontHeader* h)
{
    for (u32 i = 0; i < 16; i++) {
        if (&mHeaderCache[i].m_header == h) {
            mHeaderCache[i].m_used = 0;
            return;
        }
    }
}

// FUNCTION: PMR 0x004BE010 // PSP: Gfx::FontManager::Reset()
void Gfx::FontManager::Reset()
{
    memset(mHeaderCache, 0, sizeof(mHeaderCache));
    for (u32 i = 1; i < 16; i++)
        memset(&m_fonts[i], 0, sizeof(m_fonts[i]));
}

namespace Gfx { namespace Debug {
extern const u16 Letters[133];
extern FontGlyph Glyphs[103];
extern const FontHeader Font;
} }
const u16 Gfx::Debug::Letters[133] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16,
    17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32,
    33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48,
    49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64,
    65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 80,
    81, 82, 83, 84, 85, 86, 87, 88, 89, 90, 91, 92, 93, 94, 95, 96,
    97, 98, 99, 100, 101,
};
Gfx::FontGlyph Gfx::Debug::Glyphs[103] = {
    { Vector2(0.0078125f, 0.0078125f), Vector2(0.03125f, 0.109375f), 0, 0, 3, 3 },
    { Vector2(0.0390625f, 0.0078125f), Vector2(0.0625f, 0.109375f), 0, 0, 3, 3 },
    { Vector2(0.0703125f, 0.0078125f), Vector2(0.09375f, 0.109375f), 0, 0, 3, 3 },
    { Vector2(0.1015625f, 0.0078125f), Vector2(0.140625f, 0.109375f), 0, 0, 5, 5 },
    { Vector2(0.1484375f, 0.0078125f), Vector2(0.203125f, 0.109375f), 0, 0, 7, 7 },
    { Vector2(0.2109375f, 0.0078125f), Vector2(0.2578125f, 0.109375f), 0, 0, 6, 6 },
    { Vector2(0.265625f, 0.0078125f), Vector2(0.328125f, 0.109375f), 0, 0, 8, 8 },
    { Vector2(0.3359375f, 0.0078125f), Vector2(0.3828125f, 0.109375f), 0, 0, 6, 6 },
    { Vector2(0.390625f, 0.0078125f), Vector2(0.40625f, 0.109375f), 0, 0, 2, 2 },
    { Vector2(0.4140625f, 0.0078125f), Vector2(0.4375f, 0.109375f), 0, 0, 3, 3 },
    { Vector2(0.4453125f, 0.0078125f), Vector2(0.46875f, 0.109375f), 0, 0, 3, 3 },
    { Vector2(0.4765625f, 0.0078125f), Vector2(0.5078125f, 0.109375f), 0, 0, 4, 4 },
    { Vector2(0.515625f, 0.0078125f), Vector2(0.5625f, 0.109375f), 0, 0, 6, 6 },
    { Vector2(0.5703125f, 0.0078125f), Vector2(0.59375f, 0.109375f), 0, 0, 3, 3 },
    { Vector2(0.6015625f, 0.0078125f), Vector2(0.625f, 0.109375f), 0, 0, 3, 3 },
    { Vector2(0.6328125f, 0.0078125f), Vector2(0.65625f, 0.109375f), 0, 0, 3, 3 },
    { Vector2(0.6640625f, 0.0078125f), Vector2(0.703125f, 0.109375f), 0, 0, 5, 5 },
    { Vector2(0.7109375f, 0.0078125f), Vector2(0.7578125f, 0.109375f), 0, 0, 6, 6 },
    { Vector2(0.765625f, 0.0078125f), Vector2(0.8125f, 0.109375f), 0, 0, 6, 6 },
    { Vector2(0.8203125f, 0.0078125f), Vector2(0.8671875f, 0.109375f), 0, 0, 6, 6 },
    { Vector2(0.875f, 0.0078125f), Vector2(0.921875f, 0.109375f), 0, 0, 6, 6 },
    { Vector2(0.9296875f, 0.0078125f), Vector2(0.9765625f, 0.109375f), 0, 0, 6, 6 },
    { Vector2(0.0078125f, 0.1171875f), Vector2(0.0546875f, 0.21875f), 0, 0, 6, 6 },
    { Vector2(0.0625f, 0.1171875f), Vector2(0.109375f, 0.21875f), 0, 0, 6, 6 },
    { Vector2(0.1171875f, 0.1171875f), Vector2(0.1640625f, 0.21875f), 0, 0, 6, 6 },
    { Vector2(0.171875f, 0.1171875f), Vector2(0.21875f, 0.21875f), 0, 0, 6, 6 },
    { Vector2(0.2265625f, 0.1171875f), Vector2(0.2734375f, 0.21875f), 0, 0, 6, 6 },
    { Vector2(0.28125f, 0.1171875f), Vector2(0.3046875f, 0.21875f), 0, 0, 3, 3 },
    { Vector2(0.3125f, 0.1171875f), Vector2(0.3359375f, 0.21875f), 0, 0, 3, 3 },
    { Vector2(0.34375f, 0.1171875f), Vector2(0.390625f, 0.21875f), 0, 0, 6, 6 },
    { Vector2(0.3984375f, 0.1171875f), Vector2(0.4453125f, 0.21875f), 0, 0, 6, 6 },
    { Vector2(0.453125f, 0.1171875f), Vector2(0.5f, 0.21875f), 0, 0, 6, 6 },
    { Vector2(0.5078125f, 0.1171875f), Vector2(0.5546875f, 0.21875f), 0, 0, 6, 6 },
    { Vector2(0.5625f, 0.1171875f), Vector2(0.6484375f, 0.21875f), 0, 0, 11, 11 },
    { Vector2(0.65625f, 0.1171875f), Vector2(0.7109375f, 0.21875f), 0, 0, 7, 7 },
    { Vector2(0.71875f, 0.1171875f), Vector2(0.7734375f, 0.21875f), 0, 0, 7, 7 },
    { Vector2(0.78125f, 0.1171875f), Vector2(0.8359375f, 0.21875f), 0, 0, 7, 7 },
    { Vector2(0.84375f, 0.1171875f), Vector2(0.90625f, 0.21875f), 0, 0, 8, 8 },
    { Vector2(0.9140625f, 0.1171875f), Vector2(0.96875f, 0.21875f), 0, 0, 7, 7 },
    { Vector2(0.0078125f, 0.2265625f), Vector2(0.0546875f, 0.328125f), 0, 0, 6, 6 },
    { Vector2(0.0625f, 0.2265625f), Vector2(0.125f, 0.328125f), 0, 0, 8, 8 },
    { Vector2(0.1328125f, 0.2265625f), Vector2(0.1953125f, 0.328125f), 0, 0, 8, 8 },
    { Vector2(0.203125f, 0.2265625f), Vector2(0.2265625f, 0.328125f), 0, 0, 3, 3 },
    { Vector2(0.234375f, 0.2265625f), Vector2(0.2734375f, 0.328125f), 0, 0, 5, 5 },
    { Vector2(0.28125f, 0.2265625f), Vector2(0.3359375f, 0.328125f), 0, 0, 7, 7 },
    { Vector2(0.34375f, 0.2265625f), Vector2(0.390625f, 0.328125f), 0, 0, 6, 6 },
    { Vector2(0.3984375f, 0.2265625f), Vector2(0.46875f, 0.328125f), 0, 0, 9, 9 },
    { Vector2(0.4765625f, 0.2265625f), Vector2(0.5390625f, 0.328125f), 0, 0, 8, 8 },
    { Vector2(0.546875f, 0.2265625f), Vector2(0.609375f, 0.328125f), 0, 0, 8, 8 },
    { Vector2(0.6171875f, 0.2265625f), Vector2(0.671875f, 0.328125f), 0, 0, 7, 7 },
    { Vector2(0.6796875f, 0.2265625f), Vector2(0.7421875f, 0.328125f), 0, 0, 8, 8 },
    { Vector2(0.75f, 0.2265625f), Vector2(0.8125f, 0.328125f), 0, 0, 8, 8 },
    { Vector2(0.8203125f, 0.2265625f), Vector2(0.875f, 0.328125f), 0, 0, 7, 7 },
    { Vector2(0.8828125f, 0.2265625f), Vector2(0.9375f, 0.328125f), 0, 0, 7, 7 },
    { Vector2(0.0078125f, 0.3359375f), Vector2(0.0703125f, 0.4375f), 0, 0, 8, 8 },
    { Vector2(0.078125f, 0.3359375f), Vector2(0.1328125f, 0.4375f), 0, 0, 7, 7 },
    { Vector2(0.140625f, 0.3359375f), Vector2(0.2265625f, 0.4375f), 0, 0, 11, 11 },
    { Vector2(0.234375f, 0.3359375f), Vector2(0.2890625f, 0.4375f), 0, 0, 7, 7 },
    { Vector2(0.296875f, 0.3359375f), Vector2(0.3515625f, 0.4375f), 0, 0, 7, 7 },
    { Vector2(0.359375f, 0.3359375f), Vector2(0.4140625f, 0.4375f), 0, 0, 7, 7 },
    { Vector2(0.421875f, 0.3359375f), Vector2(0.4453125f, 0.4375f), 0, 0, 3, 3 },
    { Vector2(0.453125f, 0.3359375f), Vector2(0.4921875f, 0.4375f), 0, 0, 5, 5 },
    { Vector2(0.5f, 0.3359375f), Vector2(0.5234375f, 0.4375f), 0, 0, 3, 3 },
    { Vector2(0.53125f, 0.3359375f), Vector2(0.578125f, 0.4375f), 0, 0, 6, 6 },
    { Vector2(0.5859375f, 0.3359375f), Vector2(0.6328125f, 0.4375f), 0, 0, 6, 6 },
    { Vector2(0.640625f, 0.3359375f), Vector2(0.6640625f, 0.4375f), 0, 0, 3, 3 },
    { Vector2(0.671875f, 0.3359375f), Vector2(0.71875f, 0.4375f), 0, 0, 6, 6 },
    { Vector2(0.7265625f, 0.3359375f), Vector2(0.7734375f, 0.4375f), 0, 0, 6, 6 },
    { Vector2(0.78125f, 0.3359375f), Vector2(0.828125f, 0.4375f), 0, 0, 6, 6 },
    { Vector2(0.8359375f, 0.3359375f), Vector2(0.8828125f, 0.4375f), 0, 0, 6, 6 },
    { Vector2(0.890625f, 0.3359375f), Vector2(0.9375f, 0.4375f), 0, 0, 6, 6 },
    { Vector2(0.9453125f, 0.3359375f), Vector2(0.96875f, 0.4375f), 0, 0, 3, 3 },
    { Vector2(0.0078125f, 0.4453125f), Vector2(0.0546875f, 0.546875f), 0, 0, 6, 6 },
    { Vector2(0.0625f, 0.4453125f), Vector2(0.109375f, 0.546875f), 0, 0, 6, 6 },
    { Vector2(0.1171875f, 0.4453125f), Vector2(0.1328125f, 0.546875f), 0, 0, 2, 2 },
    { Vector2(0.140625f, 0.4453125f), Vector2(0.15625f, 0.546875f), 0, 0, 2, 2 },
    { Vector2(0.1640625f, 0.4453125f), Vector2(0.2109375f, 0.546875f), 0, 0, 6, 6 },
    { Vector2(0.21875f, 0.4453125f), Vector2(0.234375f, 0.546875f), 0, 0, 2, 2 },
    { Vector2(0.2421875f, 0.4453125f), Vector2(0.3046875f, 0.546875f), 0, 0, 8, 8 },
    { Vector2(0.3125f, 0.4453125f), Vector2(0.359375f, 0.546875f), 0, 0, 6, 6 },
    { Vector2(0.3671875f, 0.4453125f), Vector2(0.4140625f, 0.546875f), 0, 0, 6, 6 },
    { Vector2(0.421875f, 0.4453125f), Vector2(0.46875f, 0.546875f), 0, 0, 6, 6 },
    { Vector2(0.4765625f, 0.4453125f), Vector2(0.5234375f, 0.546875f), 0, 0, 6, 6 },
    { Vector2(0.53125f, 0.4453125f), Vector2(0.5546875f, 0.546875f), 0, 0, 3, 3 },
    { Vector2(0.5625f, 0.4453125f), Vector2(0.6015625f, 0.546875f), 0, 0, 5, 5 },
    { Vector2(0.609375f, 0.4453125f), Vector2(0.6328125f, 0.546875f), 0, 0, 3, 3 },
    { Vector2(0.640625f, 0.4453125f), Vector2(0.6875f, 0.546875f), 0, 0, 6, 6 },
    { Vector2(0.6953125f, 0.4453125f), Vector2(0.7421875f, 0.546875f), 0, 0, 6, 6 },
    { Vector2(0.75f, 0.4453125f), Vector2(0.8125f, 0.546875f), 0, 0, 8, 8 },
    { Vector2(0.8203125f, 0.4453125f), Vector2(0.859375f, 0.546875f), 0, 0, 5, 5 },
    { Vector2(0.8671875f, 0.4453125f), Vector2(0.90625f, 0.546875f), 0, 0, 5, 5 },
    { Vector2(0.9140625f, 0.4453125f), Vector2(0.953125f, 0.546875f), 0, 0, 5, 5 },
    { Vector2(0.0078125f, 0.5546875f), Vector2(0.0390625f, 0.65625f), 0, 0, 4, 4 },
    { Vector2(0.046875f, 0.5546875f), Vector2(0.0625f, 0.65625f), 0, 0, 2, 2 },
    { Vector2(0.0703125f, 0.5546875f), Vector2(0.1015625f, 0.65625f), 0, 0, 4, 4 },
    { Vector2(0.109375f, 0.5546875f), Vector2(0.1640625f, 0.65625f), 0, 0, 7, 7 },
    { Vector2(0.171875f, 0.5546875f), Vector2(0.2734375f, 0.65625f), 0, 0, 13, 13 },
    { Vector2(0.28125f, 0.5546875f), Vector2(0.3828125f, 0.65625f), 0, 0, 13, 13 },
    { Vector2(0.390625f, 0.5546875f), Vector2(0.4921875f, 0.65625f), 0, 0, 13, 13 },
    { Vector2(0.5f, 0.5546875f), Vector2(0.6015625f, 0.65625f), 0, 0, 13, 13 },
    { Vector2(0.609375f, 0.5546875f), Vector2(0.7109375f, 0.65625f), 0, 0, 13, 13 },
    { Vector2(0.71875f, 0.5546875f), Vector2(0.8203125f, 0.65625f), 0, 0, 13, 13 },
    { Vector2(0.828125f, 0.5546875f), Vector2(0.9296875f, 0.65625f), 0, 0, 13, 13 },
};
const Gfx::FontHeader Gfx::Debug::Font = { 0x00010005, 13.0f, 13.0f, 0, 0, 133, Gfx::Debug::Letters, 103, Gfx::Debug::Glyphs };

static const char* const s_fontCharsEnglish[5] = {
    "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ.,!?abcdefghijklmnopqrstuvwxyz;:+-*/=%\"()&#'^_{}<>[]@\\",
    "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ.,!?;:+-*/=%\"'()@#$^{}",
    "ABCDEFGHIJKLMNOPQRSTUVWXYZ.,!?abcdefghijklmnopqrstuvwxyz;:+-*/=%\"()&#'",
    "ABCDEFGHIJKLMNOPQRSTUVWXYZ.,!?:-'/%\";+=()&#",
    "0123456789.:/+x-",
};
static const char* const s_fontCharsFrench[5] = {
    "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ.,!?abcdefghijklmnopqrstuvwxyz;:+-*/=%\"()&#'      \xc9\xe9\xc8\xe8\xca\x81" "E\xf4\xb0",
    "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ.'!?;:+-*/=%\xc9\xc8,\"()&#'",
    "ABCDEFGHIJKLMNOPQRSTUVWXYZ.,!?abcdefghijklmnopqrstuvwxyz;:+-*/=%\"()&#'",
    "ABCDEFGHIJKLMNOPQRSTUVWXYZ.,!?:-'/%\"\xc9\xca\xc7\xc8\xd4\xc2\xc0;+=()&#",
    "0123456789.:/+x-",
};
static const char* const s_fontCharsGerman[5] = {
    "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ.,!?abcdefghijklmnopqrstuvwxyz;:+-*/=%\"()&#'      \xc4\xe4\xd6\xf6\xdc\x81" "E",
    "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ.'!?;:+-*/=%\xc4\xd6\xdc\xdf,\"()&#'",
    "ABCDEFGHIJKLMNOPQRSTUVWXYZ.,!?abcdefghijklmnopqrstuvwxyz;:+-*/=%\"()&#'",
    "ABCDEFGHIJKLMNOPQRSTUVWXYZ.,!?:-'/%\"\xc4\xd6\xdc\xdf;+=()&#",
    "0123456789.:/+x-",
};

// FUNCTION: PMR 0x004BE030 // STANDIN: volatile casts on glyph-0 zero stores // PSP: Gfx::FontManager::Add(unsigned short, float, float, Gfx::FontManager::Style, float, int)
int Gfx::FontManager::Add(u16 tex, float charWidth, float charHeight, Style charCase, float glyphWidth, int charset)
{
    FontSlot* s = &m_fonts[1];
    u32 slot = (u32)-1;
    for (u32 i = 1; i < 16; i++, s++) {
        if (s->m_header) {
            if (s->m_tex == tex) {
                s->m_refs++;
                return i;
            }
        } else if (slot == (u32)-1) {
            slot = i;
        }
    }
    if (slot == (u32)-1)
        return 0;
    m_fonts[slot].m_tex = tex;
    m_fonts[slot].m_refs = 1;
    m_fonts[slot].m_owned = 1;
    const char* const* sets;
    switch (charset) {
    case 1: sets = s_fontCharsFrench; break;
    case 3: sets = s_fontCharsGerman; break;
    default: sets = s_fontCharsEnglish; break;
    }
    const char* chars;
    switch (charCase) {
    case 1: chars = sets[1]; break;
    case 2: chars = sets[2]; break;
    case 3: chars = sets[3]; break;
    case 4: chars = sets[4]; break;
    default: chars = sets[0]; break;
    }
#if defined(_MSC_VER) && !defined(__clang__)
    u32 len = strlen(chars);
#else
    u32 len = (u32)strlen(chars);
#endif
    HeaderCache* f = (HeaderCache*)GetFontHeader();
    m_fonts[slot].m_header = &f->m_header;
    f->m_header.m_c = 0;
    f->m_header.m_10 = 0;
    f->m_header.m_size = charHeight;
    f->m_header.m_lineHeight = charHeight;
    f->m_header.m_flags = 0x10005;
    f->m_header.m_map = f->m_map;
    f->m_header.m_mapSize = 0x80;
    u16* map = f->m_map;
    for (int k = 0; k < 0x40; k++)
        ((u32*)map)[k] = 0;
    for (u32 c = 0; c < len; c++)
        map[(u8)chars[c]] = (u16)(c + 1);
    f->m_header.m_glyphCount = len + 1;
    FontGlyph* g = f->m_glyphs;
    f->m_header.m_glyphs = g;
    int w, h;
    GFX_Base::m_pTextureManager->GetSize(tex, &w, &h);
    Vector2 cur(0.0f, 0.0f);
    *(volatile float*)&g->m_uv0.x = 0;
    *(volatile float*)&g->m_uv0.y = 0;
    *(volatile float*)&g->m_uv1.x = 0;
    *(volatile float*)&g->m_uv1.y = 0;
    float invW = 1.0f / (float)w;
    g->m_ofsX = 0;
    *(volatile s16*)&g->m_ofsY = 0;
    Vector2 step;
    step.x = charWidth * invW;
    step.y = charHeight / (float)h;
    Vector2 size;
    size.x = invW * glyphWidth;
    size.y = (charHeight - 1.0f) / (float)h;
    g->m_advance = g->m_width = (u16)glyphWidth;
    u16 gw = g->m_width;
    for (u32 n = len; n != 0; n--) {
        g++;
        g->m_uv0 = cur;
        g->m_uv1.Add(cur, size);
        cur.x += step.x;
        g->m_ofsX = 0;
        g->m_ofsY = 0;
        g->m_width = gw;
        g->m_advance = gw;
        if (cur.x > 1.0f) {
            cur.x = 0;
            cur.y += step.y;
            g->m_uv0 = cur;
            g->m_uv1.Add(cur, size);
            cur.x = step.x;
        }
    }
    u16 idx = f->m_header.m_map['<'];
    if (idx)
        g[-(int)len] = f->m_header.m_glyphs[idx];
    if (charCase == 1 || charCase == 3) {
        for (int k = 0; k < 26; k++)
            map['a' + k] = map['A' + k];
    }
    return slot;
}

// FUNCTION: PMR 0x004BE380 // PSP: Gfx::FontManager::Add(const Gfx::FontHeader&, unsigned short)
int Gfx::FontManager::Add(const FontHeader& h, u16 tex)
{
    int found = -1;
    FontSlot* s = m_fonts;
    for (u32 i = 0; i < 16; i++, s++) {
        if (s->m_header != 0) {
            if (s->m_tex == tex) {
                s->m_refs++;
                return i;
            }
        } else if (found == -1) {
            found = i;
        }
    }
    if (found == -1)
        return 0;
    m_fonts[found].m_refs++;
    m_fonts[found].m_tex = tex;
    m_fonts[found].m_header = &h;
    m_fonts[found].m_owned = 0;
    return found;
}

// FUNCTION: PMR 0x004BE3E0 // PSP: Gfx::FontManager::Remove(unsigned int)
bool Gfx::FontManager::Remove(unsigned int font)
{
    if (!font)
        return false;
    FontSlot* s = &m_fonts[font];
    if (s->m_header && --s->m_refs == 0)
    {
        if (s->m_owned)
            FreeFontHeader(s->m_header);
        memset(s, 0, 8);
        return true;
    }
    return false;
}

// FUNCTION: PMR 0x004BE420 // PSP: Gfx::FontManager::SetCharacterSpacing(unsigned int, unsigned char, float, float)
void Gfx::FontManager::SetCharacterSpacing(unsigned int font, u8 ch, float width, float advance)
{
    if (IsOwned(font)) {
        const FontHeader* d = m_fonts[font].m_header;
        u32 g = d->m_map[ch < d->m_mapSize ? ch : 0];
        if (g) {
            FontGlyph* gl = &d->m_glyphs[g];
            gl->m_ofsY = (u16)advance;
            gl->m_advance = gl->m_width = (u16)width;
            int w, h;
            GFX_Base::m_pTextureManager->GetSize(m_fonts[font].m_tex, &w, &h);
            gl->m_uv1.x = width / (float)w + gl->m_uv0.x;
        }
    }
}

// FUNCTION: PMR 0x004BE4B0 // PSP: Gfx::FontManager::GetPrintRect(const char*, unsigned int, float)
Vector2 Gfx::FontManager::GetPrintRect(const char* text, unsigned int font, float spacing)
{
    const FontHeader* d = m_fonts[font].m_header;
    if (!d)
        return Vector2::m_zero;
    const u16* map = d->m_map;
    u32 mapSize = d->m_mapSize;
    u32 len = strlen(text);
    float w = (float)(len - 1) * spacing;
    for (u32 n = len; n != 0; n--) {
        int c = *text++;
        w += d->m_glyphs[map[(u32)c < mapSize ? c : 0]].m_advance;
    }
    return Vector2(w, d->m_lineHeight);
}

// FUNCTION: PMR 0x004BE560 // PSP: Gfx::FontManager::HandleInvalidCharacters(const char*, char*, unsigned int)
void Gfx::FontManager::HandleInvalidCharacters(const char* src, char* dst, unsigned int size)
{
    if (!src || !size)
        return;
    const u16* map = m_fonts[0].m_header->m_map;
    size--;
    while (*src && size) {
        if (*src != ' ' && !map[*src])
            *dst = '<';
        else
            *dst = *src;
        src++;
        dst++;
        size--;
    }
    *dst = 0;
}

PMR_VIEW_SIZE_CHECK(Gfx::FontManager, PMR_SIZEOF_FontManager)

// FUNCTION: PMR 0x004BE5C0 // PSP: Gfx::FontManager::FontManager()
Gfx::FontManager::FontManager() : Gfx_Event(0)
{
    memset(m_fonts, 0, sizeof(m_fonts));
}

// FUNCTION: PMR 0x004BE5F0 // PSP: Gfx::FontManager::Event_Initialize()
void Gfx::FontManager::Event_Initialize()
{
    Add(Gfx::Debug::Font, 0x2BB);
}

// FUNCTION: PMR 0x004BE600 // PSP: Gfx::FontManager::PrintScale_Rotate(const char*, Vector2, unsigned int, float, Vector2, Gfx::BlendMode, float, Vector2, Gfx::ViewIndex)
void Gfx::FontManager::PrintScale_Rotate(const char* text, Vector2 pos, u32 font, float spacing, Vector2 scale,
                                         BlendMode blend, float angle, Vector2 origin, ViewIndex view)
{
    const FontSlot& slot = m_fonts[font];
    if (!slot.m_header)
        return;
    float s, c;
    if (angle == 0.0f && origin.x == 0.0f && origin.y == 0.0f) {
        c = 1.0f;
        s = 0.0f;
    } else {
        SinCosRad(angle, &s, &c);
        if (origin.x != 0.0f || origin.y != 0.0f) {
            Vector2 rect = GetPrintRect(text, font, spacing);
            rect.x = -(rect.x * origin.x * scale.x);
            rect.y = rect.y * origin.y * scale.y;
            origin.x = rect.x * c;
            origin.y = rect.y * c - rect.x * s;
            rect.x = origin.x - rect.x;
            rect.y = origin.y - rect.y;
        }
    }
    const FontHeader* h = slot.m_header;
    const u16* map = h->m_map;
    u32 mapSize = h->m_mapSize;
    float halfH = (h->m_size * scale.y) * 0.5f;
    size_t len = strlen(text);
    GFX_Base::CreateQuadFlat(0, slot.m_tex, GFX_Base::m_pDisplay->m_color, blend, 10, false);
    while (len--) {
        int chr = *text++;
        u32 idx = map[(u32)chr < mapSize ? chr : 0];
        const FontGlyph* g = &slot.m_header->m_glyphs[idx];
        if (idx != 0 && chr != ' ') {
            Flat::QuadF q;
            Flat::Vertex* v = q.v;
            float y = pos.y + (g->m_ofsY * scale.y);
            float hw = (g->m_width * scale.x) * 0.5f;
            v[0].uv = g->m_uv0;
            v[1].uv.x = g->m_uv0.x;
            v[1].uv.y = g->m_uv1.y;
            v[2].uv.x = g->m_uv1.x;
            v[2].uv.y = g->m_uv1.y;
            v[3].uv.x = g->m_uv1.x;
            v[3].uv.y = g->m_uv0.y;
            v[0].pos.x = halfH * s - c * hw;
            v[0].pos.y = -(s * hw) - c * halfH;
            SetXY(v[1].pos, -(c * hw + halfH * s) - v[0].pos.x + pos.x, c * halfH - s * hw - v[0].pos.y + y);
            SetXY(v[2].pos, c * hw - halfH * s - v[0].pos.x + pos.x, c * halfH + s * hw - v[0].pos.y + y);
            SetXY(v[3].pos, c * hw + halfH * s - v[0].pos.x + pos.x, s * hw - c * halfH - v[0].pos.y + y);
            v[0].pos.x = pos.x;
            v[0].pos.y = y;
            *GFX_Base::m_pInterface << q;
        }
        pos.x = pos.x + ((g->m_advance + spacing) * scale.x) * c;
        pos.y = pos.y + ((g->m_advance + spacing) * scale.x) * s;
    }
}

// FUNCTION: PMR 0x004BE8F0 // PSP: Gfx::FontManager::Print_Rotate(const char*, Vector2, unsigned int, float, Gfx::BlendMode, float, Vector2, Gfx::ViewIndex)
int Gfx::FontManager::Print_Rotate(const char* text, Vector2 pos, u32 font, float spacing, BlendMode blend,
                                   float angle, Vector2 origin, ViewIndex view)
{
    const FontSlot& slot = m_fonts[font];
    float s, c;
    if (angle == 0.0f && origin.x == 0.0f && origin.y == 0.0f) {
        c = 1.0f;
        s = 0.0f;
    } else {
        SinCosRad(angle, &s, &c);
        if (origin.x != 0.0f || origin.y != 0.0f) {
            Vector2 rect = GetPrintRect(text, font, spacing);
            rect.x = -(rect.x * origin.x);
            rect.y = rect.y * origin.y;
            origin.x = rect.x * c;
            origin.y = rect.y * c;
            rect.x = origin.x - rect.x;
            rect.y = origin.y - rect.y;
        }
    }
    const FontHeader* h = slot.m_header;
    const u16* map = h->m_map;
    u32 mapSize = h->m_mapSize;
    float halfH = h->m_size * 0.5f;
    size_t len = strlen(text);
    GFX_Base::CreateQuadFlat(0, slot.m_tex, GFX_Base::m_pDisplay->m_color, blend, 10, false);
    while (len--) {
        int chr = *text++;
        u32 idx = map[(u32)chr < mapSize ? chr : 0];
        const FontGlyph* g = &slot.m_header->m_glyphs[idx];
        if (idx != 0 && chr != ' ') {
            Flat::QuadF q;
            float y = pos.y + g->m_ofsY;
            float hw = g->m_width * 0.5f;
            q.v[0].uv.x = g->m_uv0.x;
            q.v[0].uv.y = g->m_uv0.y;
            q.v[1].uv.x = g->m_uv0.x;
            q.v[1].uv.y = g->m_uv1.y;
            q.v[2].uv.x = g->m_uv1.x;
            q.v[2].uv.y = g->m_uv1.y;
            q.v[3].uv.x = g->m_uv1.x;
            q.v[3].uv.y = g->m_uv0.y;
            q.v[0].pos.x = halfH * s - c * hw;
            q.v[0].pos.y = -(s * hw) - c * halfH;
            q.v[1].pos.x = -(c * hw + halfH * s) - q.v[0].pos.x + pos.x;
            q.v[1].pos.y = c * halfH - s * hw - q.v[0].pos.y + y;
            q.v[2].pos.x = c * hw - halfH * s - q.v[0].pos.x + pos.x;
            q.v[2].pos.y = c * halfH + s * hw - q.v[0].pos.y + y;
            q.v[3].pos.x = c * hw + halfH * s - q.v[0].pos.x + pos.x;
            q.v[3].pos.y = s * hw - c * halfH - q.v[0].pos.y + y;
            q.v[0].pos.x = pos.x;
            q.v[0].pos.y = y;
            *GFX_Base::m_pInterface << q;
        }
        pos.x = pos.x + (g->m_advance + spacing) * c;
        pos.y = pos.y + (g->m_advance + spacing) * s;
    }
    return (int)slot.m_header->m_lineHeight;
}

// FUNCTION: PMR 0x004BEBE0 // PSP: Gfx::FontManager::PrintParagraph_Rotate(const char*, unsigned int, Vector2, unsigned int, Gfx::BlendMode, Gfx::Text::Justify, Vector2, Vector2, Vector2, Vector2, float)
int Gfx::FontManager::PrintParagraph_Rotate(const char* text, u32 maxChars, Vector2 pos, u32 font, BlendMode blend,
                                            Text::Justify justify, Vector2 size, Vector2 spacing, Vector2 scale,
                                            Vector2 origin, float angle)
{
    const FontSlot& slot = m_fonts[font];
    char line[256];
    float startX = pos.x;
    u32 i = 0;
    size_t len = strlen(text);
    if (scale.x == 0.0f)
        scale.x = 1.0f;
    if (scale.y == 0.0f)
        scale.y = 1.0f;
    if (maxChars == 0)
        return 0;
    const FontHeader* h = slot.m_header;
    const u16* map = h->m_map;
    u32 mapSize = h->m_mapSize;
    if (justify.m_vertical != 0) {
        // first pass: count the lines
        u32 lines = 0;
        while (i < len) {
            float w = 0.0f;
            u32 n = 0;
            u32 lastSpace = (u32)-1;
            while (text[i] == ' ' && i < len)
                i++;
            bool done = false;
            while (!done) {
                int c = text[i + n];
                const FontGlyph* g = &h->m_glyphs[map[(u32)c < mapSize ? c : 0]];
                if (c == '|') {
                    i++;
                    done = true;
                } else {
                    if (c == ' ')
                        lastSpace = n;
                    w += (g->m_width + spacing.x) * scale.x;
                    if (w > size.x) {
                        if (lastSpace < (u32)-1)
                            n = lastSpace;
                        done = true;
                    } else if (i + n >= len) {
                        done = true;
                    } else {
                        n++;
                    }
                }
            }
            lines++;
            i += n;
        }
        u32 height = (int)(lines * (h->m_size + spacing.y) * scale.y);
        if (height < size.y) {
            switch (justify.m_vertical) {
            case 1:
                pos.y += size.y * 0.5f - height * 0.5f;
                break;
            case 2:
                pos.y += size.y - height;
                break;
            }
        }
    }
    float y = 0.0f;
    len = strlen(text);
    bool more = true;
    i = 0;
    do {
        float w = 0.0f;
        u32 lastSpace = (u32)-1;
        float lastSpaceW = 0.0f;
        u32 n = 0;
        while (text[i] == ' ' && i < len)
            i++;
        const FontGlyph* glyphs = h->m_glyphs;
        bool done = false;
        while (!done) {
            int c = text[i + n];
            const FontGlyph* g = &glyphs[map[(u32)c < mapSize ? c : 0]];
            if (c == '|') {
                i++;
                done = true;
            } else {
                if (c == ' ') {
                    lastSpace = n;
                    lastSpaceW = w;
                }
                float w2 = w + (g->m_width + spacing.x) * scale.x;
                if (w2 > size.x) {
                    if (lastSpace < (u32)-1) {
                        n = lastSpace;
                        w = lastSpaceW;
                    }
                    done = true;
                } else if (i + n >= len) {
                    done = true;
                } else {
                    line[n] = c;
                    w = w2;
                    n++;
                }
            }
        }
        // drop trailing spaces
        while (n > 0 && line[n - 1] == ' ') {
            w -= (glyphs[map[' ']].m_width + spacing.x) * scale.x;
            n--;
        }
        if (i + n > maxChars) {
            more = false;
            while (i + n > maxChars && n > 0) {
                n--;
                char c = line[n];
                u32 idx = map[(u8)c < mapSize ? c : 0];
                w -= (glyphs[idx].m_width + spacing.x) * scale.x;
                line[n] = 0;
            }
        }
        w -= -spacing.x * scale.x;
        i += n;
        line[n] = 0;
        switch (justify.m_horizontal) {
        case 1:
            pos.x = size.x * 0.5f + startX - w * 0.5f;
            break;
        case 2:
            pos.x = size.x + startX - w;
            break;
        }
        if (scale.x == 0.0f || scale.y == 0.0f)
            Print_Rotate(line, pos, font, spacing.x, blend, angle, origin, (ViewIndex)0);
        else
            PrintScale_Rotate(line, pos, font, spacing.x, scale, blend, angle, origin, (ViewIndex)0);
        h = slot.m_header;
        float lineH = spacing.y + h->m_size;
        float dy = scale.y * lineH;
        pos.y += dy;
        y += dy;
        if (y + lineH > size.y)
            break;
    } while (more);
    return (int)slot.m_header->m_lineHeight;
}

// FUNCTION: PMR 0x004BF220 sym=??_GFontManager@Gfx@@UAEPAXI@Z

// DYNINIT: PMR 0x004F7160
Gfx::FontManager::HeaderCache Gfx::FontManager::mHeaderCache[16];
