#include "pmr/types.h"
#include "pmr/Singleton.h"

struct HWND__;
struct POINT47CBC0 { long x, y; };
extern "C" __declspec(dllimport) long __stdcall DefWindowProcA(HWND__* wnd, u32 msg, u32 wParam, long lParam);
extern "C" __declspec(dllimport) int __stdcall ClientToScreen(HWND__* wnd, POINT47CBC0* pt);
extern "C" __declspec(dllimport) void __stdcall PostQuitMessage(int code);
extern "C" __declspec(dllimport) int __stdcall ShowWindow(HWND__* wnd, int cmd);
extern "C" __declspec(dllimport) HWND__* __stdcall GetActiveWindow();
extern "C" __declspec(dllimport) int __stdcall IsIconic(HWND__* wnd);
extern "C" __declspec(dllimport) int __stdcall ShowCursor(int show);

namespace Gfx {
class GFX_Base
{
public:
    virtual ~GFX_Base();
    virtual void Init(void* time);
    virtual void BeginScene();
    virtual void DrawScene();
    virtual void EndScene();
    virtual bool CanCreateNewDisplay() const;
    virtual void SetCurrentDisplay(unsigned int display);
    virtual void GetCurrentDisplay();
    virtual void DestroyDisplay(unsigned int display);
    virtual void SetDisplaySize(unsigned int display, unsigned int width, unsigned int height, float aspect,
                                unsigned int flags);
    void Call4B5910(bool active);
};
}

extern bool g_runWhenInactive;
extern int g_openResult;
extern bool g_cfgFullscreen;
extern void* g_renderHwnd;
void Fn_00414400(u8 v);

// FUNCTION: PMR 0x0047CBC0
long __stdcall WndProc_47CBC0(HWND__* wnd, u32 msg, u32 wParam, long lParam)
{
    switch (msg)
    {
    case 0x0F:      // WM_PAINT
        return DefWindowProcA(wnd, msg, wParam, lParam);
    case 0x05:      // WM_SIZE
        if (g_openResult >= 0)
        {
            u32 width = (u16)lParam;
            u32 height = (u16)((u32)lParam >> 16);
            Singleton<Gfx::GFX_Base>::pSingleton->SetDisplaySize(g_openResult, width, height, (float)height / (float)width, 0);
        }
        break;
    case 0x20:      // WM_SETCURSOR
        break;
    case 0x03:      // WM_MOVE
    {
        POINT47CBC0 pt;
        pt.x = 0;
        pt.y = 0;
        ClientToScreen(wnd, &pt);
        break;
    }
    case 0x02:      // WM_DESTROY
        PostQuitMessage(0);
        break;
    case 0x1C:      // WM_ACTIVATEAPP
        g_runWhenInactive = wParam != 0;
        ShowCursor(g_runWhenInactive);
        Fn_00414400(!g_runWhenInactive);
        if (g_cfgFullscreen && g_openResult != -1)
        {
            Singleton<Gfx::GFX_Base>::pSingleton->Call4B5910(g_runWhenInactive);
            ShowWindow((HWND__*)g_renderHwnd, g_runWhenInactive ? 5 : 6);     // SW_SHOW : SW_MINIMIZE
            Singleton<Gfx::GFX_Base>::pSingleton->SetCurrentDisplay(g_openResult);
        }
        break;
    case 0x112:     // WM_SYSCOMMAND
        switch (wParam)
        {
        case 0xF100:    // SC_KEYMENU
        case 0xF140:    // SC_SCREENSAVE
        case 0xF170:    // SC_MONITORPOWER
            return 0;
        }
        return DefWindowProcA(wnd, 0x112, wParam, lParam);
    case 0x211:     // WM_ENTERMENULOOP
    case 0x231:     // WM_ENTERSIZEMOVE
        g_runWhenInactive = false;
        Fn_00414400(1);
        return 1;
    case 0x212:     // WM_EXITMENULOOP
        if (!wParam)
            return 1;
    case 0x232:     // WM_EXITSIZEMOVE
    {
        bool active = GetActiveWindow() == wnd || !IsIconic(wnd);
        g_runWhenInactive = active;
        Fn_00414400(!active);
        return 1;
    }
    case 0x214:     // WM_SIZING
        break;
    default:
        return DefWindowProcA(wnd, msg, wParam, lParam);
    }
    return 0;
}
