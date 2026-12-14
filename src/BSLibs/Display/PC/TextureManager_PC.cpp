#include "pmr/types.h"
#include "PMR/agents/d3v_gfx_pc.h"

extern "C" __declspec(dllimport) void __stdcall glTexParameteri(u32 target, u32 pname, int param);

// FUNCTION: PMR 0x004C3210 // PSP: Gfx::TextureManager_PSP::~TextureManager_PSP() (counterpart)
Gfx::TextureManager_PC::~TextureManager_PC()
{
}

// FUNCTION: PMR 0x004C3220 // PSP: Gfx::TextureManager::_SetClampMode() (override)
void Gfx::TextureManager_PC::_SetClampMode()
{
    glTexParameteri(0x0DE1, 0x2802, m_clampS ? 0x2900 : 0x2901);   // GL_TEXTURE_2D, WRAP_S, CLAMP / REPEAT
    glTexParameteri(0x0DE1, 0x2803, m_clampT ? 0x2900 : 0x2901);   // WRAP_T
}

// FUNCTION: PMR 0x004C3260 // PSP: Gfx::TextureManager::_SetFilter() (override)
void Gfx::TextureManager_PC::_SetFilter()
{
    switch (m_filter) {
    case 0:
        m_magFilter = 0x2600;           // GL_NEAREST
        m_minFilter = 0x2600;
        break;
    case 1:
        m_magFilter = 0x2600;
        m_minFilter = 0x2700;           // GL_NEAREST_MIPMAP_NEAREST
        break;
    case 2:
        m_magFilter = 0x2600;
        m_minFilter = 0x2702;           // GL_NEAREST_MIPMAP_LINEAR
        break;
    case 3:
        m_magFilter = 0x2601;           // GL_LINEAR
        m_minFilter = 0x2601;
    case 4:
        m_magFilter = 0x2601;
        m_minFilter = 0x2701;           // GL_LINEAR_MIPMAP_NEAREST
        break;
    case 5:
        m_magFilter = 0x2601;
        m_minFilter = 0x2703;           // GL_LINEAR_MIPMAP_LINEAR
        break;
    }
}

// FUNCTION: PMR 0x004C3300
int Gfx::TextureManager_PC::GetCompressedSize(int w, int h, u32 format)
{
    int size = ((w + 3) & ~3) * ((h + 3) & ~3);
    if (format >= 0x83F0 && format <= 0x83F1)   // GL_COMPRESSED_RGB(A)_S3TC_DXT1
        size >>= 1;
    return size;
}

// FUNCTION: PMR 0x004C3330 // PSP: Gfx::TextureManager_PSP::TextureManager_PSP() (counterpart)
Gfx::TextureManager_PC::TextureManager_PC()
{
    SetFilter((TextureFilter)5);
}

// FUNCTION: PMR 0x004C3390 sym=??_GTextureManager_PC@Gfx@@UAEPAXI@Z
