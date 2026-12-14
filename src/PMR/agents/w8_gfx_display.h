#ifndef W8_GFX_DISPLAY_H
#define W8_GFX_DISPLAY_H
#include "d3v_gfx_pc.h"
#include "pmr/Set.h"

struct Vector2i;

namespace Gfx {

enum ResizeFlag { RESIZE_WIDTH = 1 };

class Display : public Gfx_Event
{
public:
    typedef void (*SaveFn)(const void*, u32, u32, PixelType, float);

    Display();
    virtual void Event_BeginScene();
    virtual void Event_DrawScene();
    virtual void Event_EndScene();
    virtual void SetFocus() {}
    virtual void _SwapBuffers(bool wait) = 0;
    virtual void _ClearBuffer() = 0;
    virtual void _LoadBuffer(const void* data, PixelType type, Vector2i size, Vector2i src, Vector2i dst);
    virtual void _Resize() {}
    virtual u32 DeviceType() = 0;
    virtual void SetOutputFormat(OutputFormat f) {}
    virtual void SetPosition(int x, int y) {}
    virtual void ActivateFullScreen(u32 mode) {}
    virtual void SetFrameLock(u32 ms) {}
    virtual u32 GetTargetFrameRate();
    virtual u32 GetVSyncCount() { return 0; }
    virtual void WaitVSync(u32 count) {}
    virtual void SetBackgroundColor(Color c) {}
    virtual void PrintMessage(const char* msg);
    virtual void HideMessage() {}
    virtual void RevertBuffer() {}
    virtual bool IsViewMultiRendering(ViewIndex view) { return true; }
    virtual void CopyMultiBufferTexture() {}
    virtual void SetCurrentViewport(ViewIndex view);

    u32 m_4;
    int m_viewCount;
    int m_mode;
    bool m_clearBuffer;
    u8 pad011[3];
    int m_width;
    int m_height;
    float m_ratio;
    int m_20;
    u8 pad024[4];
    float m_toVirt[2];
    float m_fromVirt[2];
    int m_newWidth;
    int m_newHeight;
    float m_newRatio;
    int m_newC;
    Set<ResizeFlag> m_resize;
    Viewport* m_views[5];
    s16 m_size[2];
    s16 m_halfSize[2];
    s16 m_ownsWindow;
    u8 pad06a[2];
    Set<ViewIndex> m_viewportStates;
    u8 pad070[4];
    u32 m_74;
    SaveFn m_saveBuffer;
    u8 m_7c;

    void SwapBuffers(bool wait);
    void ClearBuffer();
    void SetViewportSize(ViewIndex view, u32 x0, u32 y0, u32 x1, u32 y1, ViewScale mode);
    void GetViewportSize(ViewIndex view, int& x0, int& y0, int& x1, int& y1);
    Viewport* GetViewport(ViewIndex view);
    void GetCurrentView_Frame(float& w, float& h);
    void Create(u32 w, u32 h, float ratio, u32 mode);
    void Resize(int w, int h, float ratio, u32 c);
    void UpdateScale();
    void LoadBuffer(const void* data, u32 w, u32 h, PixelType type, float scale, DisplayScale mode);
    bool IsFogEnabled();
    void SetViewportState(ViewIndex view, bool on);
};

class Display_PC : public Display
{
public:
    Display_PC();
    virtual ~Display_PC();
    virtual void _ClearBuffer();
    virtual u32 DeviceType() { return 0; }
    virtual void SetBackgroundColor(Color c);
};

class Display_GL : public Display_PC
{
public:
    Display_GL();
    virtual ~Display_GL();
    virtual void SetFocus();
    virtual void _SwapBuffers(bool wait);
    virtual void _Resize();

    void SetFullScreen(bool on);
#if defined(_MSC_VER)
    int Init(int x, int y, int w, int h, int fullscreen, const char* cls, void** wnd);
#else
    int Init(int x, int y, float w, int h, int fullscreen, const char* cls, void** wnd);
#endif

    u8 pad080[0x1024 - 0x80];
    Color m_textColor;
    bool m_fullscreen;
    u8 pad1029[3];
    u8 m_devmode[0x9C];
    void* m_wnd;
    void* m_rc;
    void* m_dc;
    u32 m_10d4;
};

} // namespace Gfx

#endif
