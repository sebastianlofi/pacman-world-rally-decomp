#include "pmr/types.h"
#include "pmr/GfxTypes.h"   // Gfx::BlendMode
#include "pmr/ViewSize.h"

extern "C" __declspec(dllimport) void __stdcall glFogfv(u32 pname, const float* params);
extern "C" __declspec(dllimport) void __stdcall glBlendFunc(u32 sfactor, u32 dfactor);
extern "C" __declspec(dllimport) void __stdcall glPopMatrix();
extern "C" __declspec(dllimport) void __stdcall glPushMatrix();
extern "C" __declspec(dllimport) void __stdcall glLoadMatrixf(const float* m);
extern "C" __declspec(dllimport) void __stdcall glLightfv(u32 light, u32 pname, const float* params);
extern "C" __declspec(dllimport) void __stdcall glLightModelfv(u32 pname, const float* params);

typedef unsigned int GLenum;
typedef unsigned char GLboolean;
extern "C" __declspec(dllimport) void __stdcall glEnable(GLenum cap);
extern "C" __declspec(dllimport) void __stdcall glDisable(GLenum cap);
extern "C" __declspec(dllimport) void __stdcall glDepthFunc(GLenum func);
extern "C" __declspec(dllimport) void __stdcall glDepthMask(GLboolean flag);
extern "C" __declspec(dllimport) void __stdcall glColorMask(GLboolean r, GLboolean g, GLboolean b, GLboolean a);
extern "C" __declspec(dllimport) void __stdcall glCullFace(GLenum mode);
extern "C" __declspec(dllimport) void __stdcall glClear(u32 mask);

namespace Gfx {

enum ZCompare { ZCMP_ALWAYS, ZCMP_LESS, ZCMP_LEQUAL, ZCMP_EQUAL, ZCMP_GEQUAL, ZCMP_GREATER, ZCMP_NOTEQUAL };
enum CullOrder { CULL_NONE, CULL_CW, CULL_CCW };
struct Light;
class Viewport;

class TextureManager
{
public:
    void SetTexture(u32 handle);
};

class Gfx_Event
{
public:
    Gfx_Event(int priority) { Add_(priority); }
    void Add_(int priority);
    virtual ~Gfx_Event();
    virtual void Event_Initialize();
    virtual void Event_BeginScene();
    virtual void Event_DrawScene();
    virtual void Event_EndScene();
};

class RenderStateManager : public Gfx_Event
{
public:
    virtual void Event_BeginScene();
    virtual void _EnableAlphaBlend(bool on) = 0;
    virtual void _SetBlendMode(BlendMode mode) = 0;
    virtual void _SetAlphaLevel(int level) {}
    virtual void _EnableLighting(bool on) = 0;
    virtual void _EnableZBuffer(bool on) = 0;
    virtual void _SetZBufferCmp(ZCompare cmp) = 0;
    virtual void _EnableZBufferWrite(bool on) = 0;
    virtual void _EnableColorWrite(bool on) = 0;
    virtual void _SetCullMode(CullOrder mode) {}
    virtual void _EnableFog(bool on) {}
    virtual void _SetLightStates(const Light* lights, u32 count) = 0;
    virtual void _SetEnviroState(u32 state) = 0;
    virtual void _SetShader(u32 shader) = 0;
    virtual void SetAlphaReference(u8 ref);

    void SetBlendMode(BlendMode mode);
    void EnableAlphaBlend(bool on);
    void EnableLighting(bool on);
    void EnableColorWrite(bool on);
    void SetZBufferCmp(ZCompare cmp);
    void EnableZBufferWrite(bool on);
    void EnableZBuffer(bool on);
    void SetCullMode(CullOrder mode);
    void EnableFog(bool on);
    void SetLightStates(Light* lights, u32 count);
    void SetTextureHandle(u32 handle);
    void SetAlphaLevel(int level);
    void SetShader(u32 shader);

    bool m_alphaBlend;
    BlendMode m_blendMode;
    u8 m_alphaRef;
    bool m_lighting;
    ZCompare m_zCmp;
    bool m_zBuffer;
    bool m_zBufferWrite;
    bool m_colorWrite;
    CullOrder m_cullMode;
    bool m_fog;
    u32 m_shader;
protected:
    RenderStateManager() : Gfx_Event(0) {}
};

class RenderStateManager_PC : public RenderStateManager
{
public:
    RenderStateManager_PC();
    virtual ~RenderStateManager_PC();
    virtual void _EnableAlphaBlend(bool on);
    virtual void _SetBlendMode(BlendMode mode);
    virtual void _EnableLighting(bool on);
    virtual void _EnableZBuffer(bool on);
    virtual void _SetZBufferCmp(ZCompare cmp);
    virtual void _EnableZBufferWrite(bool on);
    virtual void _EnableColorWrite(bool on);
    virtual void _SetCullMode(CullOrder mode);
    virtual void _EnableFog(bool on);
    virtual void _SetLightStates(const Light* lights, u32 count);
    virtual void _SetEnviroState(u32 state);
    virtual void _SetShader(u32 shader) {}
    const Light* m_lights;
    u32 m_count;
    int m_enabled;
};

class GFX_Base
{
public:
    static TextureManager* m_pTextureManager;
    static RenderStateManager* m_pRenderStateManager;
    static Viewport* m_pView;
};

} // namespace Gfx

class __declspec(align(16)) CVec4A_4C2A20
{
public:
    float x, y, z, w;
    CVec4A_4C2A20() {}
    CVec4A_4C2A20(float x_, float y_, float z_, float w_);
    CVec4A_4C2A20& operator=(const CVec4A_4C2A20& o);
};
struct Rgba4C2A20 { u8 r, g, b, a; };
struct Renderer4C2A20
{
    u8 pad[0x270];
    Rgba4C2A20 m_fogColor;
};
struct ColorF4C2B30 { float r, g, b, a; };
struct Gfx::Light
{
    u32 m_type;
    u8 r, g, b;
    u8 pad7[9];
    CVec4A_4C2A20 m_pos;
    CVec4A_4C2A20 m_dir;
};
struct View4C2B30
{
    u8 pad[0x50];
    float m_view[16];
};

// FUNCTION: PMR 0x004C2870
Gfx::RenderStateManager_PC::~RenderStateManager_PC()
{
}

// FUNCTION: PMR 0x004C2880 // PSP: Gfx::RenderStateManager_PSP::_EnableAlphaBlend(bool)
void Gfx::RenderStateManager_PC::_EnableAlphaBlend(bool on)
{
    if (on)
        glEnable(0x0BE2);           // GL_BLEND
    else
        glDisable(0x0BE2);
}

// FUNCTION: PMR 0x004C28A0 // PSP: Gfx::RenderStateManager_PSP::_EnableLighting(bool)
void Gfx::RenderStateManager_PC::_EnableLighting(bool on)
{
    if (on)
        glEnable(0x0B50);           // GL_LIGHTING
    else
        glDisable(0x0B50);
}

// FUNCTION: PMR 0x004C28C0 // PSP: Gfx::RenderStateManager_PSP::_EnableZBuffer(bool)
void Gfx::RenderStateManager_PC::_EnableZBuffer(bool on)
{
    if (on)
        glEnable(0x0B71);           // GL_DEPTH_TEST
    else
        glDisable(0x0B71);
}

// FUNCTION: PMR 0x004C28E0 // PSP: Gfx::RenderStateManager_PSP::_SetZBufferCmp(Gfx::ZCompare)
void Gfx::RenderStateManager_PC::_SetZBufferCmp(ZCompare cmp)
{
    GLenum func;
    switch (cmp) {
    case ZCMP_LESS:     func = 0x0203; break;   // GL_LEQUAL
    case ZCMP_LEQUAL:   func = 0x0202; break;   // GL_EQUAL
    case ZCMP_EQUAL:    func = 0x0204; break;   // GL_GREATER
    case ZCMP_GEQUAL:   func = 0x0206; break;   // GL_GEQUAL
    case ZCMP_GREATER:  func = 0x0205; break;   // GL_NOTEQUAL
    case ZCMP_NOTEQUAL: func = 0x0200; break;   // GL_NEVER
    default:            func = 0x0201; break;   // GL_LESS
    }
    glDepthFunc(func);
}

// FUNCTION: PMR 0x004C2950 // PSP: Gfx::RenderStateManager_PSP::_EnableZBufferWrite(bool)
void Gfx::RenderStateManager_PC::_EnableZBufferWrite(bool on)
{
    glDepthMask(on);
}

// FUNCTION: PMR 0x004C2960 // PSP: Gfx::RenderStateManager_PSP::_EnableColorWrite(bool)
void Gfx::RenderStateManager_PC::_EnableColorWrite(bool on)
{
    if (on)
        glColorMask(1, 1, 1, 1);
    else
        glColorMask(0, 0, 0, 0);
}

// FUNCTION: PMR 0x004C2990 // PSP: Gfx::RenderStateManager_PSP::_SetCullMode(Gfx::CullOrder)
void Gfx::RenderStateManager_PC::_SetCullMode(CullOrder mode)
{
    switch (mode) {
    case CULL_NONE:
        glDisable(0x0B44);          // GL_CULL_FACE
        break;
    case CULL_CW:
        glCullFace(0x0405);         // GL_BACK
        glEnable(0x0B44);
        break;
    case CULL_CCW:
        glCullFace(0x0404);         // GL_FRONT
        glEnable(0x0B44);
        break;
    }
}

// FUNCTION: PMR 0x004C29F0 // PSP: Gfx::RenderStateManager_PSP::_EnableFog(bool)
void Gfx::RenderStateManager_PC::_EnableFog(bool on)
{
    if (on)
        glEnable(0x0B60);           // GL_FOG
    else
        glDisable(0x0B60);
}

// FUNCTION: PMR 0x004C2A10 // PSP: Gfx::RenderStateManager_PSP::_SetEnviroState(unsigned int)
void Gfx::RenderStateManager_PC::_SetEnviroState(u32 state) {}

// FUNCTION: PMR 0x004C2A20 // PSP: Gfx::RenderStateManager_PSP::_SetBlendMode(Gfx::BlendMode) (PC level)
void Gfx::RenderStateManager_PC::_SetBlendMode(BlendMode mode)
{
    m_blendMode = mode;
    Rgba4C2A20 c = ((Renderer4C2A20*&)Gfx::GFX_Base::m_pView)->m_fogColor;
    CVec4A_4C2A20 col(c.r * (1.0f / 255.0f), c.g * (1.0f / 255.0f), c.b * (1.0f / 255.0f), 1.0f);
    CVec4A_4C2A20 black(0.0f, 0.0f, 0.0f, 1.0f);
    u32 src, dst;
    switch (mode) {
    case 0:
        src = 1;
        dst = 0;
        glFogfv(0xb66, &col.x);
        break;
    case 2:
        src = 0x302;
        dst = 1;
        glFogfv(0xb66, &black.x);
        break;
    case 3:
        src = 0;
        dst = 0x301;
        glFogfv(0xb66, &black.x);
        break;
    case 5:
    case 6:
        src = 0x302;
        dst = 0x303;
        glFogfv(0xb66, &col.x);
        break;
    default:
        src = 1;
        dst = 0;
        glFogfv(0xb66, &col.x);
        break;
    }
    glBlendFunc(src, dst);
}

// FUNCTION: PMR 0x004C2B30 // PSP: Gfx::RenderStateManager_PSP::_SetLightStates(const Gfx::Light*, unsigned int) (PC level)
void Gfx::RenderStateManager_PC::_SetLightStates(const Light* lights, u32 count)
{
    CVec4A_4C2A20 black(0.0f, 0.0f, 0.0f, 1.0f);
    u32 light = 0x4000;         // GL_LIGHT0
    m_enabled = 0;
    if (lights && count > 0) {
        m_lights = lights;
        m_count = count;
        glPushMatrix();
        glLoadMatrixf(((View4C2B30*&)Gfx::GFX_Base::m_pView)->m_view);
        EnableLighting(1);
        for (u32 i = 0; i < count; i++) {
            const Light* l = &lights[i];
            ColorF4C2B30 c;
            float r = l->r;
            float g = l->g;
            float b = l->b;
            c.r = r * (1.0f / 255.0f);
            c.g = g * (1.0f / 255.0f);
            c.b = b * (1.0f / 255.0f);
            c.a = 1.0f;
            switch (l->m_type) {
            case 0: {
                CVec4A_4C2A20 dir;
                dir = l->m_dir;
                dir.w = 0.0f;
                glLightfv(light, 0x1201, &c.r);         // GL_DIFFUSE
                glLightfv(light, 0x1203, &dir.x);       // GL_POSITION
                m_enabled++;
                glEnable(light);
                break;
            }
            case 1: {
                CVec4A_4C2A20 pos;
                pos = l->m_pos;
                pos.w = 1.0f;
                float att[2];
                att[0] = 0.0f;
                att[1] = 0.25f;
                glLightfv(light, 0x1200, &black.x);     // GL_AMBIENT
                glLightfv(light, 0x1201, &c.r);
                glLightfv(light, 0x1203, &pos.x);
                glLightfv(light, 0x1208, att);          // GL_LINEAR_ATTENUATION
                m_enabled++;
                glEnable(light);
                break;
            }
            case 3:
                glLightModelfv(0xB53, &c.r);            // GL_LIGHT_MODEL_AMBIENT
            case 2:
                glDisable(light);
                break;
            default:
                continue;
            }
            light++;
        }
        glPopMatrix();
    } else {
        EnableLighting(0);
        m_lights = 0;
        m_count = 0;
    }
    while (light <= 0x4007)
        glDisable(light++);
}

PMR_VIEW_SIZE_CHECK(Gfx::RenderStateManager_PC, PMR_SIZEOF_RenderStateManager_PC)

// FUNCTION: PMR 0x004C2D30 // PSP: Gfx::RenderStateManager_PSP::RenderStateManager_PSP()
Gfx::RenderStateManager_PC::RenderStateManager_PC()
{
    m_count = 0;
    m_enabled = 0;
}

// FUNCTION: PMR 0x004C2D60 // PSP: Gfx::RenderStateManager::SetAlphaReference(unsigned char)
void Gfx::RenderStateManager::SetAlphaReference(u8 ref)
{
    m_alphaRef = ref;
}

// FUNCTION: PMR 0x004C2D70 sym=??_GRenderStateManager_PC@Gfx@@UAEPAXI@Z
