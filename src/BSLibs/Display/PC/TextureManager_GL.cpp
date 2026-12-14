#include "pmr/types.h"
#include "pmr/Memory.h"
#include "PMR/agents/d3v_gfx_pc.h"
#include "pmr/ViewSize.h"
#include <string.h>

typedef unsigned int GLenum;
typedef unsigned int GLuint;
extern "C" __declspec(dllimport) void __stdcall glEnable(GLenum cap);
extern "C" __declspec(dllimport) void __stdcall glDisable(GLenum cap);
extern "C" __declspec(dllimport) void __stdcall glBindTexture(GLenum target, GLuint texture);
extern "C" __declspec(dllimport) void __stdcall glDeleteTextures(int n, const GLuint* textures);
extern "C" __declspec(dllimport) void __stdcall glGenTextures(int n, u32* textures);
extern "C" __declspec(dllimport) void __stdcall glTexParameteri(GLenum target, GLenum pname, int param);
extern "C" __declspec(dllimport) void __stdcall glTexImage2D(GLenum target, int level, int components,
                                                             int width, int height, int border,
                                                             GLenum format, GLenum type, const void* pixels);
extern "C" __declspec(dllimport) void __stdcall glTexEnvf(GLenum target, GLenum pname, float param);
extern "C" int __stdcall gluBuild2DMipmaps(GLenum target, int components, int width, int height,
                                           GLenum format, GLenum type, const void* data);

struct DXTCImage {
    u8* m_compBytes;
    u32* m_pixels;
    int m_width;
    int m_height;
};
int AllocPixels(DXTCImage* img);
void DecompressDXT1(DXTCImage* img);
void DecompressDXT5(DXTCImage* img);

// Texture as loaded from a pack.
struct Gfx::TexHeader {
    u8 m_format;
    u8 m_mipCount;
    u8 m_log2W;
    u8 m_log2H;
    u32 m_4;
    u8* m_data;
};

PMR_VIEW_SIZE_CHECK(Gfx::TextureManager_GL, PMR_SIZEOF_TextureManager_GL)

// FUNCTION: PMR 0x004C0090 // PSP: Gfx::TextureManager_PSP::TextureManager_PSP() (the GL counterpart)
Gfx::TextureManager_GL::TextureManager_GL()
{
    m_b24 = 0x2703;     // GL_LINEAR_MIPMAP_LINEAR
}

// FUNCTION: PMR 0x004C00B0
Gfx::TextureManager_GL::~TextureManager_GL()
{
}
// FUNCTION: PMR 0x004C05E0 sym=??_GTextureManager_GL@Gfx@@UAEPAXI@Z

// FUNCTION: PMR 0x004C00C0 // PSP: Gfx::TextureManager_PSP::IsTypeSupported(Gfx::PixelType)
bool Gfx::TextureManager_GL::IsTypeSupported(PixelType type)
{
    switch (type) {
    case 0x18:
    case 0x41:
    case 0x90:
    case 0xA0:
    case 0xC3:
    case 0xC5:
        return true;
    }
    return false;
}

// FUNCTION: PMR 0x004C01A0 // PSP: Gfx::TextureManager_PSP::IsSizeSupported(unsigned int, unsigned int, Gfx::PixelType)
int Gfx::TextureManager_GL::IsSizeSupported(u32 w, u32 h, PixelType type)
{
    if (w < 8 || h < 8)
        return -1;
    if (w > 0x400 || h > 0x400)
        return 1;
    return 0;
}

// FUNCTION: PMR 0x004C01E0 // PSP: Gfx::TextureManager_PSP::_AllocTextureHeader(unsigned int)
void Gfx::TextureManager_GL::_AllocTextureHeader(u32 id)
{
    memset(m_names, 0, sizeof(m_names));
}

// FUNCTION: PMR 0x004C0200 // PSP: Gfx::TextureManager_PSP::_CreateTexture(unsigned int) (the GL counterpart)
void Gfx::TextureManager_GL::_CreateTexture(u32 index)
{
    bool mipmaps = true;
    u32 tex = m_names[index];
    char unused[8];
    if (m_b24 == 0x2600)   // GL_NEAREST
        mipmaps = false;

    if (tex == 0) {
        glGenTextures(1, &tex);
        m_names[index] = tex;
    }
    const TexHeader* hdr = m_tex[index];
    if (!hdr)
        return;

    glBindTexture(0x0DE1, tex);   // GL_TEXTURE_2D
    u8* data = hdr->m_data;
    int width = 1 << hdr->m_log2W;
    int height = 1 << hdr->m_log2H;
    glTexParameteri(0x0DE1, 0x2800, 0x2601);   // MAG_FILTER = LINEAR

    if (hdr->m_format & 0x40) {
        DXTCImage img;
        memset(&img, 0, sizeof(img));
        img.m_height = height;
        img.m_width = width;
        img.m_compBytes = data;
        if (AllocPixels(&img)) {
            if (hdr->m_format == 0xC5)
                DecompressDXT5(&img);
            else
                DecompressDXT1(&img);
            if (mipmaps) {
                glTexParameteri(0x0DE1, 0x2801, m_b24);
                gluBuild2DMipmaps(0x0DE1, 4, width, height, 0x1908, 0x1401, img.m_pixels);
            } else {
                glTexParameteri(0x0DE1, 0x2801, 0x2600);
                glTexImage2D(0x0DE1, 0, 4, width, height, 0, 0x1908, 0x1401, img.m_pixels);
            }
            operator delete[](img.m_pixels);
        }
    } else {
        int components;
        GLenum format;
        if (hdr->m_format == 0x18) {
            components = 3;
            format = 0x1907;   // GL_RGB
        } else {
            components = 4;
            format = 0x1908;   // GL_RGBA
        }
        bool again;
        do {
            again = false;
            if (mipmaps) {
                glTexParameteri(0x0DE1, 0x2801, m_b24);
                if (data) {
                    if (hdr->m_mipCount) {
                        u8 level = 0;
                        do {
                            glTexImage2D(0x0DE1, level, components, width, height, 0, format, 0x1401, data);
                            data += components * height * width;
                            if (width > 1)
                                width >>= 1;
                            if (height > 1)
                                height >>= 1;
                            level++;
                        } while (level <= hdr->m_mipCount);
                    } else {
                        gluBuild2DMipmaps(0x0DE1, components, width, height, format, 0x1401, data);
                    }
                }
            } else {
                glTexParameteri(0x0DE1, 0x2801, 0x2600);
                glTexImage2D(0x0DE1, 0, components, width, height, 0, format, 0x1401, data);
            }
        } while (again);
    }

    switch (m_b28) {
    case 2:
        glTexEnvf(0x2300, 0x2200, 0x2101);   // GL_DECAL
        break;
    case 0:
        glTexEnvf(0x2300, 0x2200, 0x2100);   // GL_MODULATE
        break;
    case 1:
        glTexEnvf(0x2300, 0x2200, 0x1E01);   // GL_REPLACE
        break;
    case 3:
        glTexEnvf(0x2300, 0x2200, 0x0BE2);   // GL_BLEND
        break;
    }
    glEnable(0x0DE1);
}

// FUNCTION: PMR 0x004C0510 // PSP: Gfx::TextureManager_PSP::_DestroyTexture(unsigned int)
void Gfx::TextureManager_GL::_DestroyTexture(u32 id)
{
    if (m_names[id]) {
        glDeleteTextures(1, &m_names[id]);
        m_names[id] = 0;
    }
}

// FUNCTION: PMR 0x004C0540 // PSP: Gfx::TextureManager_PSP::_Reload(unsigned int)
void Gfx::TextureManager_GL::_Reload(u32 id)
{
    _DestroyTexture(id);
    m_current[0] = 0xFFFF;
}

// FUNCTION: PMR 0x004C0560 // PSP: Gfx::TextureManager_PSP::_SetTexture(unsigned int)
void Gfx::TextureManager_GL::_SetTexture(u32 id)
{
    if (id == m_current[0])
        return;
    if (id >= 0xFFFE) {
        glDisable(0x0DE1);              // GL_TEXTURE_2D
        m_current[0] = 0xFFFF;
        return;
    }
    if (!m_names[id]) {
        _CreateTexture(id);
        m_current[0] = id;
        return;
    }
    glBindTexture(0x0DE1, m_names[id]);
    glEnable(0x0DE1);
    m_current[0] = id;
}
