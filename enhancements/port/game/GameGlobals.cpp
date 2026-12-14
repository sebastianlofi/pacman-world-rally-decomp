// Game-side definitions for the native game link (pmr_game) that no decomp unit gives
// outside cl / clang-cl: the Windows link takes them from a blob (the ATI GL extension loader) or from a declaration
// only cl compiles. Found by port/game_link_report.py (class cl-only / signature).
#include <cstddef>

// ---- The ATI GL extension loader (third-party code in PMR.exe at 0x004EEA50 - 0x004F365E): InitSoftwareShaders
// (0x004F3650) and the EXT_vertex_array / EXT_vertex_shader procedures it fills (0x008693E8 - 0x00869548). The
// Windows build has port/win32/GlExtLoader.cpp (wglGetProcAddress). The native build draws through the GL 1.x
// shim on SDL_GPU (gfx/glshim), which has no EXT_vertex_shader: the game then keeps the path it takes on a driver
// without it (GLCaps4B8200::Probe, GLExtensions.cpp; ShaderManager_GL_EXT is not used). Namespace-scope variables
// carry no type in their Itanium names, so plain pointers here link with the decomp's typed declarations
// (ShaderManager_GL_EXT.cpp, GLExtensions.cpp).
void* g_8693E8;          // glDrawArraysEXT
void* g_8693EC;          // glVertexPointerEXT
void* g_8693F0;          // glNormalPointerEXT
unsigned char g_8694CC;  // GL_EXT_vertex_shader usable
void* g_8694D0;          // glBeginVertexShaderEXT
void* g_8694D4;          // glEndVertexShaderEXT
void* g_8694D8;          // glBindVertexShaderEXT
void* g_8694DC;          // glGenVertexShadersEXT
void* g_8694E4;          // glShaderOp1EXT
void* g_8694E8;          // glShaderOp2EXT
void* g_8694F0;          // glSwizzleEXT
void* g_869500;          // glGenSymbolsEXT
void* g_869504;          // glSetInvariantEXT
void* g_869508;          // glSetLocalConstantEXT
void* g_869548;          // glBindParameterEXT

void InitSoftwareShaders()
{
    g_8694CC = 0;
}

// ---- pmr_strlcpy: the game's BSLibs strlcpy (0x0047DAB0, src/BSLibs/Core/strlcpy.cpp), renamed by pmr/port.h.
// strlcpy.cpp defines it with a u32 size; three units declare it with an int size, one of them extern "C"
// (unit_00440000). The matching link resolves all three by address; natively they are three names. Same registers
// on x86_64 / arm64 (a 32-bit size; no caller reads the result).
// One declaration in a decomp header would make these forwarders unnecessary.
size_t pmr_strlcpy(char* dst, const char* src, unsigned int size);
size_t pmr_strlcpy(char* dst, const char* src, int size)
{
    return pmr_strlcpy(dst, src, static_cast<unsigned int>(size));
}
extern "C" char* pmr_strlcpy_c(char* dst, const char* src, int size) __asm__(
#if defined(__APPLE__)
    "_pmr_strlcpy"
#else
    "pmr_strlcpy"
#endif
);
extern "C" char* pmr_strlcpy_c(char* dst, const char* src, int size)
{
    pmr_strlcpy(dst, src, static_cast<unsigned int>(size));
    return dst;
}

// ---- The array form of the engine's debug new (pmr/port.h: cl 13.10 uses the scalar form for `new (__FILE__,
// __LINE__) T[n]`; standard C++ needs operator new[] with the same placement arguments). The engine's scalar forms
// are defined by unit_00470000 (0x004793C0 and its delete).
void* operator new(size_t size, const char* file, int line);
void operator delete(void* p, const char* file, int line);
void* operator new[](size_t size, const char* file, int line)
{
    return operator new(size, file, line);
}
void operator delete[](void* p, const char* file, int line)
{
    operator delete(p, file, line);
}
