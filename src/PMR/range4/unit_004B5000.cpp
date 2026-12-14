#include "pmr/types.h"
#include "pmr/Memory.h"
#include "pmr/Vector.h"
#include <string.h>
#include "pmr/Singleton.h"

namespace Gfx { class TextureManager { public: virtual ~TextureManager(); void GetSize(u32 id, int* w, int* h); }; }
namespace Gfx { class ColorPicker; class Display; class DrawCmdManager; class FontManager; class Interface; class LightStateManager; class RenderStateManager; class SceneManager; class ShaderManager; class TextureManager; class GFX_Base { public: static ColorPicker* m_pColorPicker; static Display* m_pDisplay; static DrawCmdManager* m_pDrawCmdManager; static FontManager* m_pFontManager; static Interface* m_pInterface; static LightStateManager* m_pLightManager; static RenderStateManager* m_pRenderStateManager; static SceneManager* m_pSceneManager; static ShaderManager* m_pShaderManager; static TextureManager* m_pTextureManager; }; }

Vector2 Vector2::m_zero;

// FUNCTION: PMR 0x004B38D0 // PSP: Wrap_f32(float, float, float)
float Wrap_f32(float v, float lo, float hi)
{
    if (v < lo) {
        float range = hi - lo;
        float d = lo - v;
        while (d > range)
            d -= range;
        return hi - d;
    }
    if (v > hi) {
        float range = hi - lo;
        float d = v - hi;
        while (d > range)
            d -= range;
        return d + lo;
    }
    return v;
}
