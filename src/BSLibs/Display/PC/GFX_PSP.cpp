#include "pmr/types.h"
#include "pmr/VSlots.h"
#include "pmr/GFX_Base.h"
#include "pmr/ViewSize.h"
#include "pmr/Color.h"
#include "PMR/agents/w8_gfx_display.h"   // Gfx::Gfx_Event, Gfx::Display
#include "BSLibs/Display/PC/GLExtensions.h"
// FUNCTION: PMR 0x004B56C0
inline void GLExtensions::Create() throw()
{
    m_32bit = 0;
    m_multisample = 0;
    m_ok = 0;
    m_cubeMap = 0;
    m_vertexPrograms = 0;
    m_nvPrograms = 0;
    m_swPrograms = 0;
    m_pbuffer = 0;
    m_nvMultisampleHint = 0;
    m_texUnits = 0;
    m_s3tc = 0;
    m_executeProgramNV = 0;
    m_genProgramsNV = 0;
    m_loadProgramNV = 0;
    m_bindProgramNV = 0;
    m_programParameter4fNV = 0;
    m_trackMatrixNV = 0;
    m_multiTexCoord2fARB = 0;
    m_vertexAttribPointerNV = 0;
    m_combinerParameterfvNV = 0;
    m_combinerParameteriNV = 0;
    m_combinerInputNV = 0;
    m_combinerOutputNV = 0;
    m_finalCombinerInputNV = 0;
    m_activeTextureARB = 0;
    m_getPixelFormatAttribivARB = 0;
    m_getPixelFormatAttribfvARB = 0;
    m_choosePixelFormatARB = 0;
    m_compressedTexImage2DARB = 0;
    m_60 = 0;
    m_64 = 0;
    m_clientActiveTextureARB = 0;
    m_sampleCoverageARB = 0;
}

class State4C2D30 { public: u8 pad[PMR_SIZEOF_RenderStateManager_PC]; State4C2D30(); };
class Gfx4C0600 { public: u8 pad[PMR_SIZEOF_ShaderManager_GL]; Gfx4C0600(); };
class Gfx4C2020 { public: u8 pad[PMR_SIZEOF_ShaderManager_GL_EXT]; Gfx4C2020(); };
class Gfx4C24F0 { public: u8 pad[PMR_SIZEOF_ShaderManager_GL_NV]; Gfx4C24F0(); };
class Tex4C0090 { public: u8 pad[PMR_SIZEOF_TextureManager_GL]; Tex4C0090(); void Reset(); };
class Prim4BC1C0 { public: virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void V3(); virtual void V4(); virtual void Start(); u8 pad[PMR_SIZEOF_SceneManager - sizeof(void*)]; Prim4BC1C0(); };
class C4BA850 { public: u8 pad[0x18020]; C4BA850(); };
class C4B6440 { public: u8 pad[PMR_SIZEOF_DrawCmdManager]; C4B6440(); };
class C4BE5C0 { public: u8 pad[PMR_SIZEOF_FontManager]; C4BE5C0(); };
class C4C0030 { public: u8 pad[PMR_SIZEOF_ColorPicker]; C4C0030(); };
namespace Gfx {
namespace Flat { struct Info; struct Line; struct BitBlt; struct SpriteA; struct SpriteR; struct QuadF; struct QuadS; struct VertexF; }
class Interface : public Gfx_Event
{
public:
    Interface() : Gfx_Event(0) {}
    virtual void Event_Initialize();
    virtual void DrawLine(const Flat::Info& info, const Flat::Line* l) const = 0;
    virtual void DrawBitBlt(const Flat::Info& info, const Flat::BitBlt* b) const;
    virtual void DrawSpriteA(const Flat::Info& info, const Flat::SpriteA* s) const;
    virtual void DrawSpriteR(const Flat::Info& info, const Flat::SpriteR* s) const;
    virtual void DrawQuadF(const Flat::Info& info, const Flat::QuadF* q) const;
    virtual void DrawQuadS(const Flat::Info& info, const Flat::QuadS* q) const = 0;
    virtual void DrawTriFan(const Flat::Info& info, const Flat::VertexF* v) const;
    virtual void Reset();
#if defined(_MSC_VER)
    u8 pad4[0x1021C];
#else
    u8 pad4[PMR_SIZEOF_Interface - sizeof(void*)];
#endif
};
class Interface_PC : public Interface
{
public:
    virtual void DrawLine(const Flat::Info& info, const Flat::Line* l) const;
    virtual void DrawBitBlt(const Flat::Info& info, const Flat::BitBlt* b) const;
    virtual void DrawQuadS(const Flat::Info& info, const Flat::QuadS* q) const;
    virtual void DrawTriFan(const Flat::Info& info, const Flat::VertexF* v) const;
};
PMR_VIEW_SIZE_CHECK(Interface_PC, PMR_SIZEOF_Interface)
class GFX_PC : public GFX_Base
{
public:
    GFX_PC();
    virtual ~GFX_PC();
};
class GFX_PSP : public GFX_PC
{
public:
    GFX_PSP();
    virtual ~GFX_PSP();
    virtual bool CanCreateNewDisplay() const;
    virtual bool SetCurrentDisplay(u32 index);
    virtual u32 GetCurrentDisplay();
    virtual void DestroyDisplay(u32 index);
#if defined(_MSC_VER)
    u32 CreateDisplay(int x, int y, int w, int h, int fullscreen, const char* cls, void** wnd);
#else
    u32 CreateDisplay(int x, int y, float w, int h, int fullscreen, const char* cls, void** wnd);
#endif
    Display* m_displays[0x40];
    u32 m_current;
    GLExtensions* m_caps;
};
}

// FUNCTION: PMR 0x004B5730 // PSP: Gfx::GFX_PSP::~GFX_PSP()
Gfx::GFX_PSP::~GFX_PSP()
{
    for (u32 i = 0; i < 0x40; i++)
        delete m_displays[i];
    delete m_caps;
    m_caps = 0;
    m_pDisplay = 0;
    m_current = 0;
}

// FUNCTION: PMR 0x004B57C0 // PSP: Gfx::GFX_PSP::CanCreateNewDisplay() const
bool Gfx::GFX_PSP::CanCreateNewDisplay() const
{
    for (u32 i = 0; i < 0x40; i++)
        if (!m_displays[i])
            return true;
    return false;
}

// FUNCTION: PMR 0x004B57E0 // PSP: Gfx::GFX_PSP::CreateDisplay()
#ifdef _MSC_VER
u32 Gfx::GFX_PSP::CreateDisplay(int x, int y, int w, int h, int fullscreen, const char* cls, void** wnd)
#else
u32 Gfx::GFX_PSP::CreateDisplay(int x, int y, float w, int h, int fullscreen, const char* cls, void** wnd)
#endif
{
    Display_GL* d = new Display_GL;
    for (u32 i = 0; i < 0x40; i++) {
        if (!m_displays[i]) {
            m_displays[i] = d;
            m_pDisplay = d;
            if (!d->Init(x, y, w, h, fullscreen, cls, wnd))
                return 0xFFFFFFFF;
            SetCurrentDisplay(i);
            return i;
        }
    }
    return 0xFFFFFFFF;
}

// FUNCTION: PMR 0x004B58B0 // PSP: Gfx::GFX_PSP::DestroyDisplay(unsigned int)
void Gfx::GFX_PSP::DestroyDisplay(u32 index)
{
    if (m_displays[index]) {
        delete m_displays[index];
        m_displays[index] = 0;
        for (u32 i = 0; i < 0x40; i++) {
            if (m_displays[i]) {
                SetCurrentDisplay(i);
                return;
            }
        }
    }
}

// FUNCTION: PMR 0x004B5900 // PSP: Gfx::GFX_PSP::GetCurrentDisplay()
u32 Gfx::GFX_PSP::GetCurrentDisplay() { return m_current; }

// FUNCTION: PMR 0x004B5910
void Gfx::GFX_Base::SetFullScreen(bool on)
{
    if (m_pDisplay)
        ((Display_GL*)m_pDisplay)->SetFullScreen(on);
}

// FUNCTION: PMR 0x004B5930 // PSP: Gfx::GFX_PSP::SetCurrentDisplay(unsigned int)
bool Gfx::GFX_PSP::SetCurrentDisplay(u32 index)
{
    if (m_displays[index]) {
        m_pDisplay = m_displays[index];
        GFX_Base::SetCurrentDisplay(index);
        return true;
    }
    return false;
}

// FUNCTION: PMR 0x004B5960 // PSP: Gfx::GFX_PSP::GFX_PSP()
// FUNCTION: PMR 0x004B5C90 sym=??_GGFX_PSP@Gfx@@UAEPAXI@Z
// FUNCTION: PMR 0x004B5CB0 sym=??_GInterface_PC@Gfx@@UAEPAXI@Z
Gfx::GFX_PSP::GFX_PSP()
{
    int mode = 0;
    m_caps = new GLExtensions;
    m_caps->Probe();
    if (m_caps->m_nvPrograms)
        mode = 2;
    else if (m_caps->m_swPrograms)
        mode = 1;
    for (int i = 0; i < 0x40; i++)
        m_displays[i] = 0;
    ((void*&)Gfx::GFX_Base::m_pDisplay) = 0;
    m_current = 0;
    ((State4C2D30*&)Gfx::GFX_Base::m_pRenderStateManager) = new State4C2D30;
    switch (mode) {
    case 0: ((void*&)Gfx::GFX_Base::m_pShaderManager) = new Gfx4C0600; break;
    case 1: ((void*&)Gfx::GFX_Base::m_pShaderManager) = new Gfx4C2020; break;
    case 2: ((void*&)Gfx::GFX_Base::m_pShaderManager) = new Gfx4C24F0; break;
    }
    ((Tex4C0090*&)Gfx::GFX_Base::m_pTextureManager) = new Tex4C0090;
    ((Tex4C0090*&)Gfx::GFX_Base::m_pTextureManager)->Reset();
    ((Prim4BC1C0*&)Gfx::GFX_Base::m_pSceneManager) = new Prim4BC1C0;
    ((Prim4BC1C0*&)Gfx::GFX_Base::m_pSceneManager)->Start();
    Gfx::GFX_Base::m_pInterface = new Interface_PC;
    ((C4BA850*&)Gfx::GFX_Base::m_pLightManager) = new C4BA850;
    ((C4B6440*&)Gfx::GFX_Base::m_pDrawCmdManager) = new C4B6440;
    ((C4BE5C0*&)Gfx::GFX_Base::m_pFontManager) = new C4BE5C0;
    ((C4C0030*&)Gfx::GFX_Base::m_pColorPicker) = new C4C0030;
}

// FUNCTION: PMR 0x004B5C30 // PSP: static Gfx::GFX_Base::CreateGFX()
bool Gfx::GFX_Base::CreateGFX()
{
    new GFX_PSP;
    return Singleton<GFX_Base>::pSingleton != 0;
}
