#include "pmr/types.h"
#include "pmr/Memory.h"
#include "../../PMR/agents/d3v_gfx_pc.h"   // Gfx_Event, Gfx::TextureManager (+ the PC / GL subclasses)

#include <string.h>
#line 7 "C:\\Projects_PMR\\BSLibs\\Display\\TextureManager.cpp"

void* operator new(size_t size, const char* file, int line);

namespace Gfx { class FontManager { public: void Reset(); };
                class GFX_Base { public: static FontManager* m_pFontManager; }; }

enum { kFirstFreeSearch = 0x2B9 };

namespace Gfx { struct TexHeader {
    u8 m_format;
    u8 m_mipCount;
    u8 m_log2W;
    u8 m_log2H;
    u32 m_4; const void* m_data; char m_name[0x34];   }; }

namespace Gfx { namespace Debug {
extern u32 Texels[128 * 128];
extern const TexHeader Texture;
} }
u32 Gfx::Debug::Texels[128 * 128] = {
#include "DebugTexels.inc"
};
const Gfx::TexHeader Gfx::Debug::Texture = { 0xA0, 0, 7, 7, 0, Gfx::Debug::Texels, "DTK Texture" };

// FUNCTION: PMR 0x004BA0B0 // PSP: Gfx::TextureManager::~TextureManager()
Gfx::TextureManager::~TextureManager()
{
}

// FUNCTION: PMR 0x004BA4A0 sym=??_GTextureManager@Gfx@@UAEPAXI@Z

// FUNCTION: PMR 0x004BA0C0 // PSP: Gfx::TextureManager::Init()
void Gfx::TextureManager::Init()
{
    for (u32 i = 0; i < kFirstFreeSearch; i++) {
        if (m_tex[i])
            _DestroyTexture(i);
    }
    if (GFX_Base::m_pFontManager)
        GFX_Base::m_pFontManager->Reset();
}

// FUNCTION: PMR 0x004BA100 // PSP: Gfx::TextureManager::GetHeader(unsigned int)
const Gfx::TexHeader* Gfx::TextureManager::GetHeader(u32 id)
{
    return m_tex[id];
}

// FUNCTION: PMR 0x004BA110 sym=?GetSize@TextureManager@Gfx@@QAEXIPAG0@Z
void Gfx::TextureManager::GetSize(u32 id, u16* w, u16* h)
{
    if (id != 0xFFFF && id < kMaxTextures && m_tex[id]) {
        *w = 1 << m_tex[id]->m_log2W;
        *h = 1 << m_tex[id]->m_log2H;
        return;
    }
    *h = 0;
    *w = 0;
}

// FUNCTION: PMR 0x004BA180 sym=?GetSize@TextureManager@Gfx@@QAEXIPAH0@Z
void Gfx::TextureManager::GetSize(u32 id, int* w, int* h)
{
    if (id < kMaxTextures) {
        *w = 1 << m_tex[id]->m_log2W;
        *h = 1 << m_tex[id]->m_log2H;
        return;
    }
    if (id == 0xFFFF) {
        *h = 1;
        *w = 1;
    }
    *h = 0;
    *w = 0;
}

// FUNCTION: PMR 0x004BA1F0 // PSP: Gfx::TextureManager::Reload(unsigned int)
void Gfx::TextureManager::Reload(u32 id) {}

// FUNCTION: PMR 0x004BA200 // PSP: Gfx::TextureManager::Unload(unsigned int)
void Gfx::TextureManager::Unload(u32 id)
{
    if (m_tex[id]) {
        _DestroyTexture(id);
        m_tex[id] = 0;
        if (m_nextFree > id)
            m_nextFree = id;
    }
}

// FUNCTION: PMR 0x004BA230 // PSP: Gfx::TextureManager::SetClampMode(bool, bool)
void Gfx::TextureManager::SetClampMode(bool clampS, bool clampT)
{
    if (m_clampS != clampS || m_clampT != clampT) {
        m_clampS = clampS;
        m_clampT = clampT;
        _SetClampMode();
    }
}

// FUNCTION: PMR 0x004BA250 // PSP: Gfx::TextureManager::FindFreeTexture()
u32 Gfx::TextureManager::FindFreeTexture()
{
    u32 i = m_nextFree;
    for (u32 n = 0; n < kFirstFreeSearch; n++, i++) {
        if (i >= kFirstFreeSearch)
            i = 1;
        if (!m_tex[i]) {
            m_nextFree = i + 1;
            return i;
        }
    }
    return 0x2B8;
}

// FUNCTION: PMR 0x004BA290 // PSP: Gfx::TextureManager::SetTexture(unsigned int)
void Gfx::TextureManager::SetTexture(u32 id)
{
    _SetTexture(id);
}

// FUNCTION: PMR 0x004BA2A0 // PSP: Gfx::TextureManager::SetFilter(Gfx::TextureFilter)
Gfx::TextureFilter Gfx::TextureManager::SetFilter(TextureFilter filter)
{
    TextureFilter old = m_filter;
    if (filter != old) {
        m_filter = filter;
        _SetFilter();
    }
    return old;
}

// FUNCTION: PMR 0x004BA2C0 // PSP: Gfx::TextureManager::SetFunction(Gfx::TextureFunction)
Gfx::TextureFunction Gfx::TextureManager::SetFunction(TextureFunction function)
{
    TextureFunction old = m_function;
    if (function != old) {
        m_function = function;
        _SetFunction(function);
    }
    return old;
}

// FUNCTION: PMR 0x004BA2F0 // PSP: Gfx::TextureManager::FlipTGA(unsigned int, unsigned int, unsigned int, unsigned char*)
void Gfx::TextureManager::FlipTGA(u32 width, u32 height, u32 bpp, u8* pixels)
{
    u32 rowSize = width * bpp;
    u8* tmp = (u8*)operator new(rowSize, __FILE__, 0x181);
    u8* top = pixels;
    u8* bottom = pixels + (height - 1) * width * bpp;
    for (u32 n = height >> 1; n != 0; n--) {
        memcpy(tmp, top, rowSize);
        memcpy(top, bottom, rowSize);
        memcpy(bottom, tmp, rowSize);
        top += rowSize;
        bottom -= rowSize;
    }
    operator delete[](tmp);
}

// FUNCTION: PMR 0x004BA390 // PSP: Gfx::TextureManager::Create()
bool Gfx::TextureManager::Create()
{
    m_nextFree = 1;
    for (int s = 0; s < 8; s++)
        m_current[s] = 0xFFFF;
    _AllocTextureHeader(kMaxTextures);
    memset(m_tex, 0, sizeof(m_tex));
    for (u32 i = 0; i < kFirstFreeSearch; i++) {
        if (m_tex[i])
            _DestroyTexture(i);
    }
    if (GFX_Base::m_pFontManager)
        GFX_Base::m_pFontManager->Reset();
    return true;
}

// FUNCTION: PMR 0x004BA420 // PSP: Gfx::TextureManager::Load(const Gfx::TexHeader&, unsigned short)
u16 Gfx::TextureManager::Load(const TexHeader& tex, u16 id)
{
    if (id == 0xFFFF)
        id = FindFreeTexture();
    else if (id >= kMaxTextures)
        return 0xFFFF;
    if (id != 0xFFFF) {
        m_tex[id] = &tex;
        _Load(id);
    }
    return id;
}

// FUNCTION: PMR 0x004BA470 // PSP: Gfx::TextureManager::Event_Initialize()
void Gfx::TextureManager::Event_Initialize()
{
    PostProcess(Debug::Texture);
    Load(Debug::Texture, kMaxTextures - 1);
}
