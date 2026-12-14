#include "pmr/types.h"
#include "pmr/VSlots.h"
#include "pmr/Color.h"
#include <string.h>
#include "pmr/Singleton.h"
#include "PMR/agents/w8_gfx_display.h"

#if defined(_MSC_VER)
struct RECT { long left, top, right, bottom; };
#else
struct RECT { int left, top, right, bottom; };
#endif
struct DEVMODEA {
    char dmDeviceName[32];
    u16 dmSpecVersion;
    u16 dmDriverVersion;
    u16 dmSize;
    u16 dmDriverExtra;
    u32 dmFields;
    u8 pad2c[0x10];
    char dmFormName[32];
    u8 pad5c[0x0C];
    u32 dmBitsPerPel;
    u32 dmPelsWidth;
    u32 dmPelsHeight;
    u32 dmDisplayFlags;
    u32 dmDisplayFrequency;
    u8 pad7c[0x20];
};
struct PIXELFORMATDESCRIPTOR {
    u16 nSize; u16 nVersion; u32 dwFlags;
    u8 iPixelType, cColorBits, cRedBits, cRedShift, cGreenBits, cGreenShift, cBlueBits, cBlueShift;
    u8 cAlphaBits, cAlphaShift, cAccumBits, cAccumRedBits, cAccumGreenBits, cAccumBlueBits, cAccumAlphaBits;
    u8 cDepthBits, cStencilBits, cAuxBuffers, iLayerType, bReserved;
    u32 dwLayerMask, dwVisibleMask, dwDamageMask;
};
PMR_SIZE(DEVMODEA, 0x9C);
PMR_SIZE(PIXELFORMATDESCRIPTOR, 0x28);

extern "C" __declspec(dllimport) int __stdcall EnumDisplaySettingsA(const char* dev, u32 mode, DEVMODEA* dm);
extern "C" __declspec(dllimport) long __stdcall ChangeDisplaySettingsA(DEVMODEA* mode, u32 flags);
extern "C" __declspec(dllimport) int __stdcall MessageBoxA(void* wnd, const char* text, const char* caption, u32 type);
extern "C" __declspec(dllimport) int __stdcall SetRect(RECT* r, int l, int t, int ri, int b);
extern "C" __declspec(dllimport) int __stdcall AdjustWindowRect(RECT* r, u32 style, int menu);
extern "C" __declspec(dllimport) void* __stdcall CreateWindowExA(u32 exStyle, const char* cls, const char* name, u32 style,
                                                                int x, int y, int w, int h, void* parent, void* menu,
                                                                void* inst, void* param);
extern "C" __declspec(dllimport) void* __stdcall GetDC(void* wnd);
extern "C" __declspec(dllimport) int __stdcall ReleaseDC(void* wnd, void* dc);
extern "C" __declspec(dllimport) int __stdcall ChoosePixelFormat(void* dc, const PIXELFORMATDESCRIPTOR* pfd);
extern "C" __declspec(dllimport) int __stdcall SetPixelFormat(void* dc, int fmt, const PIXELFORMATDESCRIPTOR* pfd);
extern "C" __declspec(dllimport) void* __stdcall wglCreateContext(void* dc);
extern "C" __declspec(dllimport) int __stdcall wglMakeCurrent(void* dc, void* rc);
extern "C" __declspec(dllimport) void __stdcall glShadeModel(u32 mode);
extern "C" __declspec(dllimport) void __stdcall glClearColor(float r, float g, float b, float a);
extern "C" __declspec(dllimport) void __stdcall glClearDepth(double d);
extern "C" __declspec(dllimport) void __stdcall glEnable(u32 cap);
extern "C" __declspec(dllimport) void __stdcall glDepthFunc(u32 f);
extern "C" __declspec(dllimport) void __stdcall glMatrixMode(u32 m);
extern "C" __declspec(dllimport) void __stdcall glPixelStorei(u32 p, int v);
extern "C" __declspec(dllimport) void __stdcall glHint(u32 t, u32 m);
extern "C" __declspec(dllimport) void __stdcall glViewport(int x, int y, int w, int h);
extern "C" __declspec(dllimport) void __stdcall glClear(u32 mask);
extern "C" __declspec(dllimport) int __stdcall SwapBuffers(void* dc);
extern "C" __declspec(dllimport) int __stdcall wglDeleteContext(void* rc);
extern "C" __declspec(dllimport) int __stdcall DestroyWindow(void* wnd);

#include "BSLibs/Display/PC/GLExtensions.h"
struct QuadVtx { float x, y, u, v; };
namespace Gfx { class ShaderManager; class GFX_Base
{
public:
#if defined(_MSC_VER)
    static ShaderManager* m_pShaderManager;
    u8 pad[0x110];
#else
    static ShaderManager* m_pShaderManager;
    u8 pad[sizeof(void*) == 8 ? 0x220 : 0x110];
#endif
    GLExtensions* m_caps;
    QuadVtx* CreateQuadFlat(u32 a, u32 tex, u32 c, u32 d, u32 e, u32 f);
}; }
#if defined(_MSC_VER)
class Renderer81F168 {
public:
    virtual void V00(); virtual void V01(); virtual void V02(); virtual void V03(); virtual void V04();
#else
class Renderer81F168 {
public:
    virtual ~Renderer81F168();    virtual void V01(); virtual void V02(); virtual void V03(); virtual void V04();
#endif
    virtual void V05(); virtual void V06(); virtual void V07(); virtual void V08(); virtual void V09();
    virtual void V10(); virtual void V11(); virtual void V12(); virtual void V13(); virtual void V14();
    virtual void V15(); virtual void V16(); virtual void V17(); virtual void V18(); virtual void V19();
    virtual void V20(); virtual void V21(); virtual void V22(); virtual void V23(); virtual void V24(); virtual void V25();
    virtual void V26(); virtual void V27();
    virtual void Reset();
};

#if defined(_MSC_VER)
typedef int InitRatio4BF480;
#else
typedef float InitRatio4BF480;
#endif

class Base4C3180 { public: Base4C3180(); virtual ~Base4C3180(); u8 pad[0x27C]; };
class View4C3180 : public Base4C3180 { public: u32 m_280; u8 pad[0xBC]; View4C3180(); };

class Display4BF480
{
public:
    virtual void V00(); PMR_VDTOR_2ND virtual void V01(); virtual void V02(); virtual void V03(); virtual void V04();
    virtual void V05(); virtual void V06(); virtual void V07(); virtual void V08(); virtual void V09();
    virtual void V10(); virtual void V11(); virtual void V12(); virtual void V13(); virtual void V14();
    virtual void V15(); virtual void V16(); virtual void V17(); virtual void V18(); virtual void V19();
    virtual void V20(); virtual void V21(); virtual void V22(); virtual void V23();
    virtual void SetMode(int m);
    u32 m_4;
    u32 m_8;
    int m_bpp;
    u32 m_10;
    int m_viewW;
    int m_viewH;
    u8 pad1c[0x4C - 0x1C];
    View4C3180* m_views[5];
    s16 m_width;
    s16 m_height;
    u8 pad64[4];
    s16 m_ownsWindow;
    u8 pad6a[0x74 - 0x6A];
    void* m_wnd74;
    u8 pad78[0x1028 - 0x78];
    u8 m_fullscreen;
    u8 pad1029[3];
    DEVMODEA m_mode;
    void* m_wnd;
    void* m_rc;
    void* m_dc;
#if defined(_MSC_VER)
    void BaseInit(int a, int b, int c, int d);
#else
    void BaseInit(int a, int b, float c, int d);
#endif
    void Activate();
    int Init(int a, int b, InitRatio4BF480 c, int d, int fullscreen, const char* cls, void** wndOut);
};
PMR_OFFSET(Display4BF480, m_views, 0x4C);
PMR_OFFSET(Display4BF480, m_mode, 0x102C);
PMR_OFFSET(Display4BF480, m_dc, 0x10D0);
PMR_SIZE(View4C3180, 0x340);

// FUNCTION: PMR 0x004BF290 // PSP: Gfx::Display::_Resize() (override)
void Gfx::Display_GL::_Resize()
{
    SetFocus();
    Display::SetCurrentViewport(VIEW_0);
    if (!m_fullscreen) {
        s16 w = (s16)m_width;
        s16 h = (s16)m_height;
        m_size[0] = w;
        m_halfSize[0] = w / 2;
        m_size[1] = h;
        m_halfSize[1] = h / 2;
    }
}

// FUNCTION: PMR 0x004BF2E0 // PSP: Gfx::Display_PSP::_SwapBuffers(bool) (counterpart)
void Gfx::Display_GL::_SwapBuffers(bool wait)
{
    ::SwapBuffers(m_dc);   // (Win32; Display::SwapBuffers(bool) hides it)
    if (wait)
        _ClearBuffer();
}

// FUNCTION: PMR 0x004BF310
Gfx::Display_GL::Display_GL()
{
    m_rc = 0;
    m_dc = 0;
    m_fullscreen = false;
    m_4 = 0;
    m_wnd = 0;
    m_20 = 4;
}

// FUNCTION: PMR 0x004BF350
Gfx::Display_GL::~Display_GL()
{
    if (m_wnd) {
        // clear both buffers before tearing down
        glClear(0x4100);
        ::SwapBuffers(m_dc);   // (Win32; Display::SwapBuffers(bool) hides it)
        glClear(0x4100);
        ::SwapBuffers(m_dc);   // (Win32; Display::SwapBuffers(bool) hides it)
    }
    if (m_dc)
        ReleaseDC(m_wnd, m_dc);
    if (m_rc)
        wglDeleteContext(m_rc);
    if (m_ownsWindow && m_wnd)
        DestroyWindow(m_wnd);
    wglMakeCurrent(0, 0);
    if (m_fullscreen)
        ChangeDisplaySettingsA(0, 0);
}

// FUNCTION: PMR 0x004BF480
int Display4BF480::Init(int a, int b, InitRatio4BF480 c, int d, int fullscreen, const char* cls, void** wndOut)
{
    BaseInit(a, b, c, d);
    bool full = fullscreen != 0;
    if (!Singleton<Gfx::GFX_Base>::GetSingletonPtr()->m_caps->m_ok)
        return 0;
    void* wnd = *wndOut;
    if (!wnd) {
        m_ownsWindow = 1;
        if (full) {
            DEVMODEA dm;
            EnumDisplaySettingsA(0, 0, &dm);
            dm.dmPelsWidth = m_width;
            dm.dmPelsHeight = m_height;
            dm.dmSize = sizeof(DEVMODEA);
            dm.dmBitsPerPel = m_bpp;
            dm.dmDisplayFrequency = 1;
            dm.dmFields = 0x1C0000;
            m_mode = dm;
            if (ChangeDisplaySettingsA(&dm, 4) != 0) {
                MessageBoxA(0, "The requested screen resolution\nis not supported by your video card.\n\n   Please restart and select a different resolution.\n", 0, 0x10);
                return 0;
            }
            m_fullscreen = 1;
            wnd = CreateWindowExA(0, cls, cls, 0x90000008, 0, 0, m_width, m_height, 0, 0, 0, 0);
        } else {
            RECT rc;
            SetRect(&rc, 0, 0, m_width, m_height);
            AdjustWindowRect(&rc, 0x10CF0000, 1);
            rc.bottom -= 0x13;
            wnd = CreateWindowExA(0, cls, cls, 0x10CF0000, 0, 0, rc.right - rc.left, rc.bottom - rc.top, 0, 0, 0, 0);
        }
        if (!wnd) {
            MessageBoxA(0, "Create Window Failed\n\n", 0, 0x10);
            return 0;
        }
        *wndOut = wnd;
    } else
        m_ownsWindow = 0;
    m_wnd = wnd;
    void* dc = GetDC(wnd);
    m_dc = dc;
    PIXELFORMATDESCRIPTOR pfd;
    memset(&pfd, 0, sizeof(pfd));
    pfd.iPixelType = 0;
    pfd.nVersion = 1;
    pfd.nSize = sizeof(pfd);
    pfd.dwFlags = 0x25;
    u8 alpha = m_bpp == 32 ? 8 : 0;
    u8 color = m_bpp == 32 ? 24 : 16;
    pfd.cStencilBits = pfd.cAlphaBits = alpha;
    pfd.cDepthBits = pfd.cColorBits = color;
    pfd.iLayerType = 0;
    s16 fmt = ChoosePixelFormat(dc, &pfd);
    if (!fmt) {
        pfd.cAlphaBits = 0;
        pfd.cColorBits = 16;
        pfd.cDepthBits = 16;
        pfd.cStencilBits = 0;
        fmt = ChoosePixelFormat(dc, &pfd);
        if (!fmt) {
            MessageBoxA(0, "Unsupported Pixel Format", 0, 0x10);
            return 0;
        }
        m_bpp = 16;
    }
    Singleton<Gfx::GFX_Base>::GetSingletonPtr()->m_caps->m_32bit = m_bpp == 32;
    void* rc;
    if (!SetPixelFormat(dc, fmt, &pfd) || !(rc = wglCreateContext(dc)) || !wglMakeCurrent(dc, rc)) {
        ReleaseDC(wnd, dc);
        return 0;
    }
    m_rc = rc;
    glShadeModel(0x1D01);
    glClearColor(0, 0, 0, 0);
    glClearDepth(1.0);
    glEnable(0xB71);
    glDepthFunc(0x203);
    glMatrixMode(0x1700);
    glPixelStorei(0xCF5, 1);
    glHint(0xC50, 0x1102);
    glViewport(0, 0, m_viewW, m_viewH);
    ((Renderer81F168*&)Gfx::GFX_Base::m_pShaderManager)->Reset();
    m_wnd74 = m_wnd;
    for (u32 i = 0; i < 5; i++) {
        View4C3180* v = new View4C3180;
        v->m_280 = i;
        m_views[i] = v;
    }
    SetMode(0);
    Activate();
#if defined(_MSC_VER)
    return (int)m_wnd;
#else
    return m_wnd != 0;
#endif
}

// FUNCTION: PMR 0x004BF400
void Gfx::Display_GL::SetFullScreen(bool on)
{
    if (m_fullscreen) {
        if (!on) {
            ChangeDisplaySettingsA(0, 4); // CDS_FULLSCREEN
            return;
        }
        if (ChangeDisplaySettingsA((DEVMODEA*)m_devmode, 4) != 0)
            MessageBoxA(0, "The Requested Fullscreen Mode Is Not Supported By\nYour Video Card.\n", 0, 0x10);
        if (m_wnd)
            SetFocus();
    }
}

// FUNCTION: PMR 0x004BF460 // PSP: Gfx::Display::SetFocus() (override)
void Gfx::Display_GL::SetFocus()
{
    wglMakeCurrent(m_dc, m_rc);
}

// FUNCTION: PMR 0x004BF8A0 sym=??_GDisplay_GL@Gfx@@UAEPAXI@Z
