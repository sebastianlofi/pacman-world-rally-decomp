#include "pmr/types.h"
#include "pmr/Color.h"
#include "pmr/Vector.h"
#include <string.h>

#if defined(_MSC_VER) && !defined(__clang__)
typedef unsigned short wchar_t;
#else
#define wchar_t wchar16
#endif

int RoundToInt_479460(float f);
void SinCos_479420(float angle, float* s, float* c);

struct BltVec2
{
    float x, y;
    BltVec2& operator=(const BltVec2& o) { x = o.x; y = o.y; return *this; }
};
// 2-D point of a sprite vertex.
struct FlatVec2
{
    float x, y;
    void Set(float x_, float y_) { x = x_; y = y_; }
};

namespace Gfx {
namespace Flat {
struct BitBlt
{
    BltVec2 m_pos;
    int m_w;
    int m_h;
    BltVec2 m_uv;
};
struct VertexF
{
    FlatVec2 m_pos;
    FlatVec2 m_uv;
};
} // namespace Flat

class Display;
class FontManager;
class Interface;
class Viewport;
class GFX_Base
{
public:
    static FontManager* m_pFontManager;
    static Viewport* m_pView;
    static Display* m_pDisplay;
    static Interface* m_pInterface;
};

class Viewport
{
public:
    u8 pad000[0x248];
    Vector2 m_screenScale;
    Vector2 m_logicalScale;
};
class Display
{
public:
    void* m_vptr;
    u8 pad04[0x10];
    int m_width;
    int m_height;
};

struct TextSpacing
{
    int x, y;
    TextSpacing() : x(0), y(0) {}
    void Reset() { x = 0; y = 0; }
    TextSpacing& operator=(const TextSpacing& o) { x = o.x; y = o.y; return *this; }
};
struct TextAlign
{
    int h, v;                   // 1 / 3 centre, 2 far side
    TextAlign& operator=(const TextAlign& o) { h = o.h; v = o.v; return *this; }
};
struct TextValue { u32 v; TextValue& operator=(TextValue o) { v = o.v; return *this; } };

class Text
{
public:
    Text(bool screen);
    Text(const Text& src);
    float PrintBlt_(const void* text, bool wide) const;
    void GetPrintSize_(const void* text, bool wide, Vector2* size, u32* visible) const;
    float Print_(const void* text, bool wide) const;
    Vector2 GetPrintSize(const char* text, u32* visible) const;
    Vector2 GetPrintSize(const wchar_t* text, u32* visible) const;
    float Print(const char* text) const;
    float Print(const wchar_t* text) const;
    float Print(const char* text, u32 count) const;

    bool TestFlag(int bit) const { return (m_flags >> bit) & 1; }
    bool IsLinear() const { return (m_flags & 1) != 0; }
    bool IsScaled() const { return ((m_flags >> 1) & 1) != 0; }
    bool Vertical() const { return TestFlag(2); }
    // Turns the paragraph's quads about the box centre.
    template <class T> __forceinline void Rotate(T* b) const;

    u32 m_flags;
    u32 m_font;
    TextValue m_color;
    u32 m_blend;
    u32 m_10;
    int m_layer;
    float m_angle;
    u32 m_1c;
    TextSpacing m_spacing;
    Vector2 m_scale;
    TextAlign m_align;
    Vector2 m_size;
    Vector2 m_pos;
    Vector2 m_offset;
};

template <class T> class AlignLine
{
public:
    T* m_first;
    int m_count;
    float m_size;
    __forceinline void Shift(T*& v, int axis, float size, float f, u32 n) const
    {
        float d = (float)(int)((size - m_size) * f);
        for (int i = m_count * n; i != 0; i--) {
            (&v->m_pos.x)[axis] += d;
            v++;
        }
    }
    void Align(const Text& text, u32 n) const;
};
template <class T> class AlignPara
{
public:
    T* m_first;
    int m_count;
    float m_size;
    __forceinline void Shift(T*& v, int axis, float size, float f, u32 n) const
    {
        float d = (float)(int)((size - m_size) * f);
        for (int i = m_count * n; i != 0; i--) {
            (&v->m_pos.x)[axis] += d;
            v++;
        }
    }
    void Align(const Text& text, u32 n) const;
};

template <class T> void AlignLine<T>::Align(const Text& text, u32 n) const
{
    T* v = m_first;
    if (!text.TestFlag(2)) {
        switch (text.m_align.h) {
        case 1:
        case 3:
            Shift(v, 0, text.m_size.x, !text.TestFlag(3) ? 0.5f : -0.5f, n);
            break;
        case 2:
            Shift(v, 0, text.m_size.x, !text.TestFlag(3) ? 1.0f : -1.0f, n);
            break;
        }
    } else {
        switch (text.m_align.h) {
        case 1:
        case 3:
            Shift(v, 1, text.m_size.y, !text.TestFlag(3) ? 0.5f : -0.5f, n);
            break;
        case 2:
            Shift(v, 1, text.m_size.y, !text.TestFlag(3) ? 1.0f : -1.0f, n);
            break;
        }
    }
}

template <class T> void AlignPara<T>::Align(const Text& text, u32 n) const
{
    T* v = m_first;
    if (!text.TestFlag(2)) {
        switch (text.m_align.v) {
        case 1:
        case 3:
            Shift(v, 1, text.m_size.y, !text.TestFlag(4) ? 0.5f : -0.5f, n);
            break;
        case 2:
            Shift(v, 1, text.m_size.y, !text.TestFlag(4) ? 1.0f : -1.0f, n);
            break;
        }
    } else {
        switch (text.m_align.v) {
        case 1:
        case 3:
            Shift(v, 0, text.m_size.x, !text.TestFlag(4) ? 0.5f : -0.5f, n);
            break;
        case 2:
            Shift(v, 0, text.m_size.x, !text.TestFlag(4) ? 1.0f : -1.0f, n);
            break;
        }
    }
}

template <class T> __forceinline void Text::Rotate(T* b) const
{
    Flat::VertexF* v = b->m_first;
    FlatVec2 centre;
    centre.x = m_size.x * 0.5f + m_pos.x;
    centre.y = m_size.y * 0.5f + m_pos.y;
    float s;
    float c;
    SinCos_479420(m_angle, &s, &c);
    int k;
    for (k = b->m_count * 4; k != 0; k--)
    {
        float x = v->m_pos.x;
        float y = v->m_pos.y;
        v->m_pos.x = x * c - y * s + centre.x;
        v->m_pos.y = x * s + y * c + centre.y;
        v++;
    }
}

} // namespace Gfx

inline u16 PeekChar8(const void* text) { return *(const char*)text; }
inline u16 PeekChar16(const void* text) { return *(const u16*)text; }
inline u16 NextChar8(const void*& text)
{
    const char* p = (const char*)text;
    u16 c = *p++;
    text = p;
    return c;
}
inline u16 NextChar16(const void*& text)
{
    const u16* p = (const u16*)text;
    u16 c = *p++;
    text = p;
    return c;
}

struct R6Glyph
{
    BltVec2 m_uv;
    u8 pad8[8];
    s16 m_ofsX;
    u8 pad12[2];
    s16 m_width;
    s16 m_advance;
};
struct R6Font
{
    u32 m_0;
    float m_size;
    float m_lineHeight;
    u8 padc[8];
    u32 m_glyphCount;
    u16* m_map;
    u32 m_1c;
    R6Glyph* m_glyphs;
};
struct R6FontEntry { R6Font* m_font; u16 m_texture; u8 pad6[2]; };
struct R6FontTable { u32 m_0; R6FontEntry m_entries[1]; };
struct R6Display { u8 pad[0x250]; BltVec2 m_textScale; };     // the viewport's m_logicalScale

// Print_'s glyph (both texture corners).
struct R7Glyph
{
    FlatVec2 m_uv0;
    FlatVec2 m_uv1;
    s16 m_ofsX;
    s16 m_ofsY;
    s16 m_width;
    s16 m_advance;
};
struct R7Font
{
    u32 m_0;
    float m_size;
    float m_lineHeight;
    u8 padc[8];
    u32 m_glyphCount;
    u16* m_map;
    u32 m_1c;
    R7Glyph* m_glyphs;
};
struct R7FontEntry { R7Font* m_font; u16 m_texture; u8 pad6[2]; };
struct R7FontTable { u32 m_0; R7FontEntry m_entries[1]; };

struct Glyph4B6A20 { u8 pad[0x16]; s16 m_advance; };
struct Font4B6A20
{
    u8 pad[8];
    float m_lineHeight;
    u8 padc[8];
    u32 m_mapSize;
    u16* m_map;
    u8 pad1c[4];
    Glyph4B6A20* m_glyphs;
};
struct FontSlot4B6A20 { Font4B6A20* m_data; u32 m_4; };
struct Fonts4B6A20 { u32 m_0; FontSlot4B6A20 m_fonts[1]; };

namespace Gfx {
namespace Flat {
struct SpriteA { VertexF v[2]; };
struct QuadF { VertexF v[4]; };
}
class Interface
{
public:
    void* CreateBitBlt(int count, int texture, int color, int blend, int layer, bool dynamic, bool b);
    void* CreateSpriteAligned(int count, int texture, int color, int blend, int layer, bool dynamic);
    void* CreateQuadFlat(int count, int texture, int color, int blend, int layer, bool dynamic);
    bool operator<<(const Flat::SpriteA& p);
    bool operator<<(const Flat::QuadF& p);
    void* Cursor() { return m_data + m_used; }

    u8 pad0[sizeof(void*) == 8 ? 0x420 : 0x210];
    int m_used;
    u8 pad214[0xc];
    u8 m_data[1];
};
}

// Character iterator over an 8-bit or 16-bit string (a local object of Print_).
struct R7TextIter
{
    const void* m_p;
    bool m_wide;
    u16 (*m_peek)(const void*);
    u16 (*m_next)(const void*&);
    R7TextIter(const void* text, bool wide)
    {
        m_p = text;
        m_wide = wide;
        if (m_wide)
        {
            m_peek = PeekChar16;
            m_next = NextChar16;
        }
        else
        {
            m_peek = PeekChar8;
            m_next = NextChar8;
        }
    }
    u16 Peek() const { return m_peek(m_p); }
    u16 Next() { return m_next(m_p); }
    const void* Pos() const { return m_p; }
    const void* Prev() const { return (const u8*)m_p - (1 << m_wide); }
};

inline void SetVec2(Vector2& v, float x, float y) { v.x = x; v.y = y; }

using namespace Gfx;

// FUNCTION: PMR 0x004B65B0
static int WideLen(const wchar_t* s)
{
#if defined(_MSC_VER) && !defined(__clang__)
    return wcslen(s);
#elif defined(_MSC_VER)
    const wchar_t* p = s;
    while (*p)
        p++;                                          // built-in type otherwise)
    return (int)(p - s);
#else
    return (int)pmr_wcslen16((const wchar16*)s);
#endif
}

// FUNCTION: PMR 0x004B65C0 // STANDIN: emitted through a dead if (0) reference in Gfx::Text::PrintBlt_; name unknown
static const void* Advance(const void* p, int n)
{
    return (const u8*)p + n;
}

// FUNCTION: PMR 0x004B65D0 // STANDIN: emitted through a dead if (0) reference in Gfx::Text::PrintBlt_; name unknown
static int Add(int a, int b)
{
    return a + b;
}

// FUNCTION: PMR 0x004B65E0
static float Max(float a, float b)
{
    return a > b ? a : b;
}

// FUNCTION: PMR 0x004B6600
static u32 Max(u32 a, u32 b)
{
    return a > b ? a : b;
}

// FUNCTION: PMR 0x004B6610 // PSP: Gfx::Text::Text(bool)
Gfx::Text::Text(bool screen)
{
    m_flags = 0;
    m_font = 0;
    m_color.v = (u32&)Color::white;
    m_blend = 5;
    m_10 = 0;
    m_layer = 10;
    m_align.h = 0;
    m_align.v = 0;
    *(u32*)&m_angle = 0;
    m_spacing.Reset();
    m_scale.x = 1.0f;
    m_scale.y = 1.0f;
    if (screen) {
        SetVec2(m_size, (float)GFX_Base::m_pDisplay->m_width, (float)GFX_Base::m_pDisplay->m_height);
        m_flags |= 2;
    } else {
        m_size.x = 640.0f;
        m_size.y = 480.0f;
    }
    m_offset.x = 0;
    m_offset.y = 0;
    m_pos.x = 0;
    m_pos.y = 0;
}

// FUNCTION: PMR 0x004B66A0 // PSP: Gfx::Text::Text(const Gfx::Text&)
Gfx::Text::Text(const Text& src) : m_flags(0)
{
    m_flags = src.m_flags;
    m_flags |= 2;
    m_font = src.m_font;
    m_color = src.m_color;
    m_blend = src.m_blend;
    m_10 = src.m_10;
    m_layer = src.m_layer;
    m_angle = src.m_angle;
    m_spacing = src.m_spacing;
    m_scale.Mul(GFX_Base::m_pView->m_screenScale, src.m_scale);
    m_align = src.m_align;
    m_size.Mul(GFX_Base::m_pView->m_screenScale, src.m_size);
    m_pos.Mul(GFX_Base::m_pView->m_screenScale, src.m_pos);
    m_offset.Mul(GFX_Base::m_pView->m_screenScale, src.m_offset);
}

// FUNCTION: PMR 0x004B6760 // PSP: Gfx::Text::PrintBlt_(const void*, bool) const
float Gfx::Text::PrintBlt_(const void* text, bool wide) const
{
    R6FontEntry* e = &((R6FontTable*&)GFX_Base::m_pFontManager)->m_entries[m_font];
    R6Font* font = e->m_font;
    if (!font)
        return 0.0f;
    int n = 0;
    const u8* p8 = (const u8*)text;
    const u16* p16 = (const u16*)text;
    u16* map = font->m_map;
    u32 limit = font->m_glyphCount;
    int len;
    if (0) {
        Advance(0, 0);
        Add(0, 0);
    }
    if (wide)
        len = WideLen((const wchar_t*)text);
    else
#if defined(_MSC_VER)
        len = strlen((const char*)text);
#else
        len = (int)strlen((const char*)text);
#endif
    int i;
    for (i = len; i != 0; i--)
    {
        u32 c;
        if (wide)
            c = *p16++;
        else
            c = *p8++;
        c = c < limit ? c : 0;
        if (map[c] && c != ' ')
            n++;
    }
    p8 -= len;
    p16 -= len;
    Flat::BitBlt* verts = (Flat::BitBlt*)GFX_Base::m_pInterface->CreateBitBlt(n, e->m_texture, m_color.v, m_blend, m_layer, TestFlag(1), false);
    int k = 0;
    if (!verts)
        len = 0;
    BltVec2 scale;
    if (TestFlag(1))
    {
        scale.x = 1.0f;
        scale.y = 1.0f;
    }
    else
        scale = ((R6Display*&)GFX_Base::m_pView)->m_textScale;
    float x = m_pos.x;
    float y = m_pos.y;
    float lineHeight = scale.y * e->m_font->m_lineHeight;
    AlignLine<Flat::BitBlt> line;
    line.m_first = verts;
    line.m_count = 0;
    line.m_size = 0.0f;
    AlignPara<Flat::BitBlt> all;
    all.m_first = verts;
    all.m_count = 0;
    all.m_size = lineHeight;
    for (; len != 0; len--)
    {
        u32 c;
        if (wide)
            c = *p16++;
        else
            c = *p8++;
        u32 g = map[c < limit ? c : 0];
        R6Glyph* glyph = &e->m_font->m_glyphs[g];
        if (g && c != ' ')
        {
            int ofs = glyph->m_ofsX;
            verts[k].m_pos.y = y;
            line.m_count++;
            verts[k].m_pos.x = (float)ofs + x;
            int size = (int)e->m_font->m_size;
            verts[k].m_w = glyph->m_width;
            verts[k].m_h = size;
            verts[k].m_uv = glyph->m_uv;
            k++;
            all.m_count++;
        }
        float advance = (float)glyph->m_advance * scale.x;
        line.m_size += advance;
        x += advance;
        if (c == '\n')
        {
            line.Align(*this, 1);
            x = m_pos.x;
            line.m_first = &verts[k];
            line.m_count = 0;
            line.m_size = 0.0f;
            y = y + lineHeight;
            all.m_size = all.m_size + lineHeight;
        }
    }
    line.Align(*this, 1);
    all.Align(*this, 1);
    return y + lineHeight - m_pos.y;
}

// FUNCTION: PMR 0x004B6A20 // PSP: Gfx::Text::GetPrintSize_(const void*, bool, Vector2*, unsigned int*) const
void Gfx::Text::GetPrintSize_(const void* text, bool wide, Vector2* out, u32* visible) const
{
    Font4B6A20* d = ((Fonts4B6A20*&)GFX_Base::m_pFontManager)->m_fonts[m_font].m_data;
    u32 chars = 0;
    if (!d) {
        out->x = 0;
        out->y = 0;
        if (visible)
            *visible = 0;
        return;
    }
    const u16* wp = (const u16*)text;
    const u8* bp = (const u8*)text;
    u16* map = d->m_map;
    u32 mapSize = d->m_mapSize;
    u32 maxChars = 0;
    Vector2 size;
    size.x = 0.0f;
    int count = 0;
    u32 lines = 1;
    size.y = d->m_lineHeight;
    float lineW = 0.0f;
    for (;;) {
        u32 c;
        if (wide)
            c = *wp++;
        else
            c = *bp++;
        if (!c)
            break;
        u32 g = map[c < mapSize ? c : 0];
        if (c == '|' || c == '\n') {
            size.x = Max(size.x, lineW);
            lineW = 0.0f;
            maxChars = Max(maxChars, chars);
            chars = 0;
            size.y += d->m_lineHeight;
            lines++;
        } else {
            lineW += d->m_glyphs[g].m_advance;
            chars++;
            if (g && c != ' ')
                count++;
        }
    }
    size.x = Max(size.x, lineW);
    maxChars = Max(maxChars, chars);
    if (maxChars == 0 && lines == 0) {
        out->x = 0;
        out->y = 0;
        if (visible)
            *visible = 0;
    }
    if (!IsLinear()) {
        if (maxChars) {
            size.x += (float)((maxChars - 1) * m_spacing.x);
            size.y += (float)((lines - 1) * m_spacing.y);
        }
        size *= m_scale;
    }
    if (!IsScaled())
        size *= GFX_Base::m_pView->m_logicalScale;
    if (visible)
        *visible = count;
    *out = size;
}

namespace Gfx {
struct TextLineBatch
{
    Flat::VertexF* m_first;
    int m_count;
    float m_size;
    void Align(const Text& text, u32 n) const;
};
}
#pragma comment(linker, "/alternatename:?Align@TextLineBatch@Gfx@@QBEXABVText@2@I@Z=?Align@?$AlignLine@UVertexF@Flat@Gfx@@@Gfx@@QBEXABVText@2@I@Z")

// FUNCTION: PMR 0x004B6C30 // STANDIN: identical-arm ifs (merged after allocation) for hidden c / rest / it references; line batch without the AlignLine body
float Gfx::Text::Print_(const void* text, bool wide) const
{
    R7TextIter it(text, wide);
    const void* rest;
    R7FontEntry* e = &((R7FontTable*&)GFX_Base::m_pFontManager)->m_entries[m_font];
    R7Font* font = e->m_font;
    if (!font)
    {
        if (rest)
            return 0.0f;
        else
            return 0.0f;
    }
    R7Glyph* glyphs = font->m_glyphs;
    u16* map = font->m_map;
    u32 limit = font->m_glyphCount;
    float lineH = ((float)(Vertical() ? m_spacing.x : m_spacing.y) + font->m_lineHeight) * m_scale.y;
    float room = Vertical() ? m_size.x : m_size.y;
    int dir;
    if ((Vertical() && !TestFlag(4)) || (!Vertical() && !TestFlag(3)))
        dir = 1;
    else
        dir = 0;
    if (lineH > m_size.y)
        return 0.0f;
    AlignPara<Flat::VertexF> all;
    if (m_angle == 0.0f)
        all.m_first = (Flat::VertexF*)GFX_Base::m_pInterface->CreateSpriteAligned(0, e->m_texture, m_color.v, m_blend, m_layer, true);
    else
        all.m_first = (Flat::VertexF*)GFX_Base::m_pInterface->CreateQuadFlat(0, e->m_texture, m_color.v, m_blend, m_layer, true);
    if (!all.m_first)
    {
        if (rest && it.m_p && it.m_wide)
            return 0.0f;
        else
            return 0.0f;
    }
    all.m_size = lineH;
    all.m_count = 0;
    bool flipA;
    if (Vertical())
        flipA = TestFlag(4);
    else
        flipA = TestFlag(3);
    bool flipB = Vertical() ? TestFlag(3) : TestFlag(4);
    float sgnB = -1.0f;
    if (!flipB)
        sgnB = 1.0f;
    float sgnA = -1.0f;
    if (!flipA)
        sgnA = 1.0f;
    float sgnDir = 1.0f;
    if (!dir)
        sgnDir = -1.0f;
    Vector2 pos;
    pos.x = m_offset.x;
    pos.y = -m_offset.y;
    if (m_angle == 0.0f)
        pos += m_pos;
    else
    {
        pos.x -= (float)RoundToInt_479460(m_size.x * 0.5f);
        pos.y -= (float)RoundToInt_479460(m_size.y * 0.5f);
    }
    if (flipA)
        pos.x += m_size.x;
    if (flipB)
        pos.y = m_size.y - e->m_font->m_lineHeight * m_scale.y + pos.y;
    while (it.Peek() != 0 && all.m_size <= room)
    {
        const void* start = it.m_p;
        rest = start;
        const void* next;
        int n = 0;
        int word = 0;
        float w = (float)-m_spacing.x * m_scale.x;
        int spaces = 0;
        float h = (float)-m_spacing.y * m_scale.y;
        for (;;)
        {
            u16 c = it.Next();
            u32 gi = c < limit ? c : 0;
            if (c != 0 && c != '|' && c != '\n')
            {
                if (!Vertical())
                    w += (float)(glyphs[map[gi]].m_advance + m_spacing.x) * m_scale.x;
                else
                    h += lineH;
            }
            if (w > m_size.x || h > m_size.y)
            {
                if (c == ' ')
                {
                    while (it.Next() == ' ')
                        ;
                    goto back;
                }
                if (n != 0)
                    goto draw;
                n = word;
                rest = it.Prev();
                goto draw;
            }
            switch (c)
            {
            case 0:
            back:
                next = it.Prev();
                if ((u16)word != c)
                    n += word;
                else
                    n += word;
                goto store;
            default:
                word = word + 1 + spaces;
                spaces = 0;
                continue;
            case '\n':
            case '|':
                n += word;
                next = it.m_p;
                goto store;
            case ' ':
                n += word;
                word = 0;
                spaces++;
                rest = it.m_p;
                continue;
            }
        }
    store:
        rest = next;
    draw:
        it.m_p = start;
        if (m_angle == 0.0f)
        {
            TextLineBatch line;
            line.m_size = 0.0f;
            line.m_first = (Flat::VertexF*)GFX_Base::m_pInterface->Cursor();
            line.m_count = 0;
            Flat::SpriteA s;
            Vector2 at = pos;
            for (int i = n; i != 0; )
            {
                i--;
                u16 c = it.Next();
                R7Glyph* g = &glyphs[map[c < limit ? c : 0]];
                if (c != ' ')
                {
                    s.v[1].m_pos.Set((float)g->m_ofsX * m_scale.x * sgnDir + at.x,
                                 (float)g->m_ofsY * m_scale.y + at.y);
                    s.v[0].m_pos = s.v[1].m_pos;
                    s.v[dir].m_pos.x += (float)g->m_width * m_scale.x * sgnDir;
                    s.v[1].m_pos.y = e->m_font->m_size * m_scale.y + s.v[1].m_pos.y;
                    s.v[0].m_uv = g->m_uv0;
                    s.v[1].m_uv = g->m_uv1;
                    if (!(*GFX_Base::m_pInterface << s))
                        break;
                    all.m_count++;
                    line.m_count++;
                }
                if (!Vertical())
                {
                    float adv = (float)(g->m_advance + m_spacing.x) * m_scale.x;
                    at.x += sgnA * adv;
                    line.m_size += adv;
                }
                else
                {
                    at.y += sgnB * lineH;
                    line.m_size += lineH;
                }
            }
            line.Align(*this, 2);
            if (!Vertical())
                pos.y += sgnB * lineH;
            else
                pos.x += ((float)m_spacing.y + e->m_font->m_lineHeight) * m_scale.x * sgnA;
        }
        else
        {
            TextLineBatch line;
            line.m_size = 0.0f;
            line.m_first = (Flat::VertexF*)GFX_Base::m_pInterface->Cursor();
            line.m_count = 0;
            Flat::QuadF q;
            Vector2 at = pos;
            for (int i = n; i != 0; )
            {
                i--;
                u16 c = it.Next();
                R7Glyph* g = &glyphs[map[c < limit ? c : 0]];
                if (c != ' ')
                {
                    q.v[2].m_pos.Set((float)g->m_ofsX * m_scale.x * sgnDir + at.x,
                                 (float)g->m_ofsY * m_scale.y + at.y);
                    q.v[0].m_pos = q.v[2].m_pos;
                    q.v[dir * 2].m_pos.x += (float)g->m_width * m_scale.x * sgnDir;
                    q.v[2].m_pos.y = e->m_font->m_size * m_scale.y + q.v[2].m_pos.y;
                    q.v[0].m_uv = g->m_uv0;
                    q.v[2].m_uv = g->m_uv1;
                    q.v[1].m_pos.x = q.v[2].m_pos.x;
                    q.v[1].m_pos.y = q.v[0].m_pos.y;
                    q.v[1].m_uv.x = q.v[2].m_uv.x;
                    q.v[1].m_uv.y = q.v[0].m_uv.y;
                    q.v[3].m_pos.x = q.v[0].m_pos.x;
                    q.v[3].m_pos.y = q.v[2].m_pos.y;
                    q.v[3].m_uv.x = q.v[0].m_uv.x;
                    q.v[3].m_uv.y = q.v[2].m_uv.y;
                    if (!(*GFX_Base::m_pInterface << q))
                        break;
                    all.m_count++;
                    line.m_count++;
                }
                if (!Vertical())
                {
                    float adv = (float)(g->m_advance + m_spacing.x) * m_scale.x;
                    at.x += sgnA * adv;
                    line.m_size += adv;
                }
                else
                {
                    at.y += sgnB * lineH;
                    line.m_size += lineH;
                }
            }
            line.Align(*this, 4);
            if (!Vertical())
                pos.y += sgnB * lineH;
            else
                pos.x += ((float)m_spacing.y + e->m_font->m_lineHeight) * m_scale.x * sgnA;
        }
        all.m_size += lineH;
        it.m_p = rest;
    }
    all.m_size -= lineH;
    if (m_angle == 0.0f)
        all.Align(*this, 2);
    else
    {
        all.Align(*this, 4);
        Rotate(&all);
    }
    return all.m_size;
}

// FUNCTION: PMR 0x004B7640 // PSP: Gfx::Text::GetPrintSize(const char*, unsigned int*) const
Vector2 Gfx::Text::GetPrintSize(const char* text, u32* visible) const
{
    Vector2 size;
    GetPrintSize_(text, false, &size, visible);
    return size;
}

// FUNCTION: PMR 0x004B7670 // PSP: Gfx::Text::GetPrintSize(const wchar_t*, unsigned int*) const
Vector2 Gfx::Text::GetPrintSize(const wchar_t* text, u32* visible) const
{
    Vector2 size;
    GetPrintSize_(text, true, &size, visible);
    return size;
}

// FUNCTION: PMR 0x004B76A0 // PSP: Gfx::Text::Print(const char*) const
float Gfx::Text::Print(const char* text) const
{
    if (!IsLinear()) {
        if (!IsScaled()) {
            Text c(*this);
            const Vector2* scale = &GFX_Base::m_pView->m_logicalScale;
            return c.Print_(text, false) * scale->y;
        }
        return Print_(text, false);
    }
    return PrintBlt_(text, false);
}

// FUNCTION: PMR 0x004B7710 // PSP: Gfx::Text::Print(const wchar_t*) const
float Gfx::Text::Print(const wchar_t* text) const
{
    if (!IsLinear()) {
        if (!IsScaled()) {
            Text c(*this);
            const Vector2* scale = &GFX_Base::m_pView->m_logicalScale;
            return c.Print_(text, true) * scale->y;
        }
        return Print_(text, true);
    }
    return PrintBlt_(text, true);
}

// FUNCTION: PMR 0x004B7780 // PSP: Gfx::Text::Print(const char*, unsigned int) const
float Gfx::Text::Print(const char* text, u32 count) const
{
    if (!IsLinear()) {
        if (!IsScaled()) {
            Text c(*this);
            const Vector2* scale = &GFX_Base::m_pView->m_logicalScale;
            return c.Print_(text, false) * scale->y;
        }
        return Print_(text, false);
    }
    return PrintBlt_(text, false);
}

template class Gfx::AlignLine<Gfx::Flat::VertexF>;

// FUNCTION: PMR 0x004B77F0 sym=?PeekChar8@@YAGPBX@Z
// FUNCTION: PMR 0x004B7800 sym=?PeekChar16@@YAGPBX@Z
// FUNCTION: PMR 0x004B7810 sym=?Align@?$AlignLine@UBitBlt@Flat@Gfx@@@Gfx@@QBEXABVText@2@I@Z // PSP: void Gfx::AlignLine<Gfx::Flat::BitBlt>::Align(const Gfx::Text&, unsigned int) const
// FUNCTION: PMR 0x004B7A40 sym=?Align@?$AlignPara@UBitBlt@Flat@Gfx@@@Gfx@@QBEXABVText@2@I@Z // PSP: void Gfx::AlignPara<Gfx::Flat::BitBlt>::Align(const Gfx::Text&, unsigned int) const
// FUNCTION: PMR 0x004B7C60 sym=?Align@?$AlignPara@UVertexF@Flat@Gfx@@@Gfx@@QBEXABVText@2@I@Z // PSP: void Gfx::AlignPara<Gfx::Flat::VertexF>::Align(const Gfx::Text&, unsigned int) const
// FUNCTION: PMR 0x004B7E80 sym=?Align@?$AlignLine@UVertexF@Flat@Gfx@@@Gfx@@QBEXABVText@2@I@Z // PSP: void Gfx::AlignLine<Gfx::Flat::VertexF>::Align(const Gfx::Text&, unsigned int) const
// FUNCTION: PMR 0x004B80B0 sym=?NextChar8@@YAGAAPBX@Z
// FUNCTION: PMR 0x004B80C0 sym=?NextChar16@@YAGAAPBX@Z
