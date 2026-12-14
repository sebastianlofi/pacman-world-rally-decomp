#include "pmr/types.h"
#include <string.h>
#include "BSLibs/Display/PC/GLExtensions.h"

struct PIXELFORMATDESCRIPTOR {
    u16 nSize; u16 nVersion; u32 dwFlags;
    u8 iPixelType, cColorBits, cRedBits, cRedShift, cGreenBits, cGreenShift, cBlueBits, cBlueShift;
    u8 cAlphaBits, cAlphaShift, cAccumBits, cAccumRedBits, cAccumGreenBits, cAccumBlueBits, cAccumAlphaBits;
    u8 cDepthBits, cStencilBits, cAuxBuffers, iLayerType, bReserved;
    u32 dwLayerMask, dwVisibleMask, dwDamageMask;
};
PMR_SIZE(PIXELFORMATDESCRIPTOR, 0x28);
struct MSG { char raw[0x1C]; };

extern "C" __declspec(dllimport) int __stdcall MessageBoxA(void* wnd, const char* text, const char* caption, u32 type);
extern "C" __declspec(dllimport) void* __stdcall CreateWindowExA(u32 exStyle, const char* cls, const char* name, u32 style,
                                                                int x, int y, int w, int h, void* parent, void* menu,
                                                                void* inst, void* param);
extern "C" __declspec(dllimport) void* __stdcall GetDC(void* wnd);
extern "C" __declspec(dllimport) int __stdcall ReleaseDC(void* wnd, void* dc);
extern "C" __declspec(dllimport) int __stdcall ChoosePixelFormat(void* dc, const PIXELFORMATDESCRIPTOR* pfd);
extern "C" __declspec(dllimport) int __stdcall SetPixelFormat(void* dc, int fmt, const PIXELFORMATDESCRIPTOR* pfd);
extern "C" __declspec(dllimport) void* __stdcall wglCreateContext(void* dc);
extern "C" __declspec(dllimport) int __stdcall wglMakeCurrent(void* dc, void* rc);
extern "C" __declspec(dllimport) void* __stdcall GetDesktopWindow();
extern "C" __declspec(dllimport) int __stdcall GetDeviceCaps(void* dc, int index);
extern "C" __declspec(dllimport) int __stdcall DestroyWindow(void* wnd);
extern "C" __declspec(dllimport) void __stdcall Sleep(u32 ms);
extern "C" __declspec(dllimport) int __stdcall PeekMessageA(MSG* msg, void* wnd, u32 min, u32 max, u32 remove);
extern "C" __declspec(dllimport) int __stdcall wglDeleteContext(void* rc);
extern "C" __declspec(dllimport) WglProc __stdcall wglGetProcAddress(const char* name);
extern "C" __declspec(dllimport) const u8* __stdcall glGetString(u32 name);
extern "C" __declspec(dllimport) void __stdcall glGetFloatv(u32 pname, float* v);
extern "C" __declspec(dllimport) void __stdcall glGetIntegerv(u32 pname, int* v);

void InitSoftwareShaders();
extern u8 g_8694CC;

typedef const char* (__stdcall *GetExtStringARB)(void* dc);
typedef const char* (__stdcall *GetExtStringEXT)();

// GLOBAL: PMR 0x0081F3C8
char g_windowClassName[0x40];

// FUNCTION: PMR 0x004B80D0
int SetName4B80D0(const char* name)
{
    strcpy(g_windowClassName, name);
    return 1;
}

// FUNCTION: PMR 0x004B8100
int HasGlExtension(const char* ext, const char* list)
{
    if (strchr(ext, ' ') || *ext == '\0')
        return 0;
    const char* start = list;
    const char* where = strstr(start, ext);
    while (where) {
        const char* term = where + strlen(ext);
        if (where == start || where[-1] == ' ') {
            if (*term == ' ' || *term == '\0')
                return 1;
        }
        start = term;
        where = strstr(start, ext);
    }
    return 0;
}

// FUNCTION: PMR 0x004B8180
int HasWglExtension(const char* ext, const char* list)
{
    if (strchr(ext, ' ') || *ext == '\0')
        return 0;
    const char* start = list;
    const char* where = strstr(start, ext);
    while (where) {
        const char* term = where + strlen(ext);
        if (where == start || where[-1] == ' ') {
            if (*term == ' ' || *term == '\0')
                return 1;
        }
        start = term;
        where = strstr(start, ext);
    }
    return 0;
}

// FUNCTION: PMR 0x004B8200
void GLExtensions::Probe()
{
    const char* wext = 0;
    void* desk = GetDC(GetDesktopWindow());
    int bpp = GetDeviceCaps(desk, 12);
    ReleaseDC(GetDesktopWindow(), desk);
    void* wnd = CreateWindowExA(0, g_windowClassName, "FakeWindow", 0xCF0000, 0, 0, 10, 10, 0, 0, 0, 0);
    if (!wnd) {
        m_ok = 0;
        return;
    }
    m_vertexPrograms = 0;
    m_s3tc = 0;
    m_cubeMap = 0;
#if defined(_MSC_VER)
    PIXELFORMATDESCRIPTOR pfd = {
        sizeof(PIXELFORMATDESCRIPTOR), 1, 0x25, 0, bpp == 32 ? 24 : 16, 0, 0, 0, 0, 0, 0,
        bpp == 32 ? 8 : 0, 0, 0, 0, 0, 0, 0, bpp == 32 ? 24 : 16, bpp == 32 ? 8 : 0, 0, 0, 0, 0, 0, 0 };
#else
    PIXELFORMATDESCRIPTOR pfd = {
        sizeof(PIXELFORMATDESCRIPTOR), 1, 0x25, 0, (u8)(bpp == 32 ? 24 : 16), 0, 0, 0, 0, 0, 0,
        (u8)(bpp == 32 ? 8 : 0), 0, 0, 0, 0, 0, 0, (u8)(bpp == 32 ? 24 : 16), (u8)(bpp == 32 ? 8 : 0), 0, 0, 0, 0, 0, 0 };
#endif
    void* dc = GetDC(wnd);
    int fmt = ChoosePixelFormat(dc, &pfd);
    if (!SetPixelFormat(dc, fmt, &pfd)) {
        MessageBoxA(0, "SetPixelFormat failed!", "Setup Error", 0x10);
        return;
    }
    void* rc = wglCreateContext(dc);
    wglMakeCurrent(dc, rc);
    const char* glext = (const char*)glGetString(0x1F03);
    strcpy(m_name, (const char*)glGetString(0x1F01));
    strcat(m_name, "\nVendor: ");
    strcat(m_name, (const char*)glGetString(0x1F00));
    strcat(m_name, "\nVersion: ");
    strcat(m_name, (const char*)glGetString(0x1F02));
    GetExtStringARB getARB = (GetExtStringARB)wglGetProcAddress("wglGetExtensionsStringARB");
    GetExtStringEXT getEXT = (GetExtStringEXT)wglGetProcAddress("wglGetExtensionsStringEXT");
    if (getARB)
        wext = getARB(dc);
    else if (getEXT)
        wext = getEXT();
    if (!(wext && HasWglExtension("WGL_ARB_extensions_string", wext)) && glext)
        HasGlExtension("WGL_EXT_extensions_string", glext);
    if (wext) {
        if (HasGlExtension("GL_EXT_texture_cube_map", glext))
            m_cubeMap = 1;
        HasGlExtension("GL_ARB_multisample", glext);
        if (HasWglExtension("WGL_ARB_multisample", wext)) {
            m_multisample = 1;
            m_sampleCoverageARB = wglGetProcAddress("glSampleCoverageARB");
        } else
            m_multisample = 0;
        if (HasWglExtension("WGL_ARB_pixel_format", wext)) {
            m_getPixelFormatAttribivARB = wglGetProcAddress("wglGetPixelFormatAttribivARB");
            m_getPixelFormatAttribfvARB = wglGetProcAddress("wglGetPixelFormatAttribfvARB");
            m_choosePixelFormatARB = wglGetProcAddress("wglChoosePixelFormatARB");
        }
        if (HasGlExtension("GL_ARB_texture_compression", glext)
            && HasGlExtension("GL_EXT_texture_compression_s3tc", glext)) {
            m_compressedTexImage2DARB = wglGetProcAddress("glCompressedTexImage2DARB");
            if (m_compressedTexImage2DARB)
                m_s3tc = 1;
        }
        m_nvMultisampleHint = HasGlExtension("GL_NV_multisample_filter_hint", glext) != 0;
        m_pbuffer = HasWglExtension("WGL_ARB_pbuffer", wext) != 0;
    }
    glGetFloatv(0x84FF, &m_maxAniso);
    m_vertexPrograms = 1;
    m_nvPrograms = 1;
    m_bindProgramNV = wglGetProcAddress("glBindProgramNV");
    if (!m_bindProgramNV) {
        m_nvPrograms = 0;
        m_swPrograms = 1;
        InitSoftwareShaders();
        if (!g_8694CC) {
            m_swPrograms = 0;
            m_vertexPrograms = 0;
        }
    } else {
        m_executeProgramNV = wglGetProcAddress("glExecuteProgramNV");
        m_genProgramsNV = wglGetProcAddress("glGenProgramsNV");
        m_loadProgramNV = wglGetProcAddress("glLoadProgramNV");
        m_programParameter4fNV = wglGetProcAddress("glProgramParameter4fNV");
        m_trackMatrixNV = wglGetProcAddress("glTrackMatrixNV");
        m_vertexAttribPointerNV = wglGetProcAddress("glVertexAttribPointerNV");
        m_combinerParameterfvNV = wglGetProcAddress("glCombinerParameterfvNV");
        m_combinerParameteriNV = wglGetProcAddress("glCombinerParameteriNV");
        m_combinerInputNV = wglGetProcAddress("glCombinerInputNV");
        m_combinerOutputNV = wglGetProcAddress("glCombinerOutputNV");
        m_finalCombinerInputNV = wglGetProcAddress("glFinalCombinerInputNV");
    }
    m_activeTextureARB = wglGetProcAddress("glActiveTextureARB");
    m_multiTexCoord2fARB = wglGetProcAddress("glMultiTexCoord2fARB");
    m_clientActiveTextureARB = wglGetProcAddress("glClientActiveTextureARB");
    glGetIntegerv(0x84E2, &m_texUnits);
    wglMakeCurrent(0, 0);
    wglDeleteContext(rc);
    ReleaseDC(wnd, dc);
    DestroyWindow(wnd);
    Sleep(1);
    m_ok = 1;
    MSG msg;
    while (PeekMessageA(&msg, 0, 0, 0, 1))
        ;
}
