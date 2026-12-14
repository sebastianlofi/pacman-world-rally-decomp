#include "pmr/types.h"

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

enum BlendMode { BLEND_NONE };
enum ZCompare { ZCMP_ALWAYS, ZCMP_LESS, ZCMP_LEQUAL, ZCMP_EQUAL, ZCMP_GEQUAL, ZCMP_GREATER, ZCMP_NOTEQUAL };
enum CullOrder { CULL_NONE, CULL_CW, CULL_CCW };
struct Light;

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
    void SetEnviroState(u32 state);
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

class GFX_Base
{
public:
    static TextureManager* m_pTextureManager;
    static RenderStateManager* m_pRenderStateManager;
};

} // namespace Gfx

// FUNCTION: PMR 0x004C2D90 // PSP: Gfx::RenderStateManager::EnableAlphaBlend(bool)
void Gfx::RenderStateManager::EnableAlphaBlend(bool on)
{
    if (m_alphaBlend != on) {
        _EnableAlphaBlend(on);
        m_alphaBlend = on;
    }
}

// FUNCTION: PMR 0x004C2DB0 // PSP: Gfx::RenderStateManager::SetBlendMode(Gfx::BlendMode)
void Gfx::RenderStateManager::SetBlendMode(BlendMode mode)
{
    if (m_blendMode != mode) {
        _SetBlendMode(mode);
        m_blendMode = mode;
    }
}

// FUNCTION: PMR 0x004C2DD0 // PSP: Gfx::RenderStateManager::EnableLighting(bool)
void Gfx::RenderStateManager::EnableLighting(bool on)
{
    if (m_lighting != on) {
        _EnableLighting(on);
        m_lighting = on;
    }
}

// FUNCTION: PMR 0x004C2DF0 // PSP: Gfx::RenderStateManager::SetZBufferCmp(Gfx::ZCompare)
void Gfx::RenderStateManager::SetZBufferCmp(ZCompare cmp)
{
    if (m_zCmp != cmp) {
        _SetZBufferCmp(cmp);
        m_zCmp = cmp;
    }
}

// FUNCTION: PMR 0x004C2E10 // PSP: Gfx::RenderStateManager::EnableZBufferWrite(bool)
void Gfx::RenderStateManager::EnableZBufferWrite(bool on)
{
    if (m_zBufferWrite != on) {
        _EnableZBufferWrite(on);
        m_zBufferWrite = on;
    }
}

// FUNCTION: PMR 0x004C2E30 // PSP: Gfx::RenderStateManager::EnableZBuffer(bool)
void Gfx::RenderStateManager::EnableZBuffer(bool on)
{
    if (m_zBuffer != on) {
        _EnableZBuffer(on);
        m_zBuffer = on;
    }
}

// FUNCTION: PMR 0x004C2E50 // PSP: Gfx::RenderStateManager::EnableColorWrite(bool)
void Gfx::RenderStateManager::EnableColorWrite(bool on)
{
    if (m_colorWrite != on) {
        _EnableColorWrite(on);
        m_colorWrite = on;
    }
}

// FUNCTION: PMR 0x004C2E70 // PSP: Gfx::RenderStateManager::SetCullMode(Gfx::CullOrder)
void Gfx::RenderStateManager::SetCullMode(CullOrder mode)
{
    if (m_cullMode != mode) {
        _SetCullMode(mode);
        m_cullMode = mode;
    }
}

// FUNCTION: PMR 0x004C2E90 // PSP: Gfx::RenderStateManager::EnableFog(bool)
void Gfx::RenderStateManager::EnableFog(bool on)
{
    if (m_fog != on) {
        _EnableFog(on);
        m_fog = on;
    }
}

// FUNCTION: PMR 0x004C2EB0 // PSP: Gfx::RenderStateManager::SetLightStates(Gfx::Light*, unsigned int)
void Gfx::RenderStateManager::SetLightStates(Light* lights, u32 count)
{
    _SetLightStates(lights, count);
}

// FUNCTION: PMR 0x004C2EC0 // PSP: Gfx::RenderStateManager::SetTextureHandle(unsigned int)
void Gfx::RenderStateManager::SetTextureHandle(u32 handle)
{
    if (handle != 0x2BC)
        GFX_Base::m_pTextureManager->SetTexture(handle);
    else
        GFX_Base::m_pTextureManager->SetTexture(0xFFFF);
}

// FUNCTION: PMR 0x004C2EF0 // PSP: Gfx::RenderStateManager::SetEnviroState(unsigned int)
void Gfx::RenderStateManager::SetEnviroState(u32 state)
{
}

// FUNCTION: PMR 0x004C2F00 // PSP: Gfx::RenderStateManager::SetShader(unsigned int)
void Gfx::RenderStateManager::SetShader(u32 shader)
{
    if (m_shader != shader) {
        _SetShader(shader);
        m_shader = shader;
    }
}

// FUNCTION: PMR 0x004C2F20
static int Min(int a, int b)
{
    return a < b ? a : b;
}

// FUNCTION: PMR 0x004C2F30
static int Max(int a, int b)
{
    return a > b ? a : b;
}

// FUNCTION: PMR 0x004C2F40 // PSP: Gfx::RenderStateManager::Event_BeginScene()
void Gfx::RenderStateManager::Event_BeginScene()
{
    m_blendMode = (Gfx::BlendMode)-1;
    m_alphaBlend = true;
    m_lighting = true;
    m_colorWrite = false;
    m_zCmp = (Gfx::ZCompare)-1;
    m_zBufferWrite = false;
    m_zBuffer = false;
    m_cullMode = (Gfx::CullOrder)-1;
    m_fog = true;
    SetAlphaReference(0x80);
    SetBlendMode(BLEND_NONE);
    EnableAlphaBlend(false);
    EnableLighting(false);
    EnableColorWrite(true);
    SetZBufferCmp(ZCMP_ALWAYS);
    EnableZBufferWrite(true);
    EnableZBuffer(true);
    SetCullMode(CULL_CW);
    EnableFog(false);
    SetLightStates(0, 0);
    SetTextureHandle(0xFFFF);
}

// FUNCTION: PMR 0x004C3040 // PSP: Gfx::RenderStateManager::SetAlphaLevel(int)
void Gfx::RenderStateManager::SetAlphaLevel(int level)
{
    level = Max(Min(level, 8), -7);
    _SetAlphaLevel(level);
}
