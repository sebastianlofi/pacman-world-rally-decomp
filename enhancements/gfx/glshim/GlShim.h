// The OpenGL / WGL entry points PMR.exe imports, defined with C linkage on top of a GlContext. The enhanced
// build links this library instead of opengl32: the game's draw code (Gfx classes, the 2D routines, the
// batch renderer) stays as it is and calls these functions unchanged. Covered: all 67 opengl32 names of
// PMR.exe's import table (config/import_hints.tsv in the decomp) and the NV_vertex_program procs the caps
// probe (0x004B8200) fetches with wglGetProcAddress. The 5 glu32 names come from the shared GLU
// replacement (gfx/Glu.h, library pmr_enh_glu), which draws through these functions (plus glMultMatrixd,
// gluPerspective's call). Beyond the game's imports: glPushAttrib / glPopAttrib (the overlays drawn over the
// finished frame) and glGetError.
//
// On 32-bit Windows the functions are __stdcall like the originals; the decomp declares them
// __declspec(dllimport), so the enhanced Windows build either drops the dllimport (compat header, as on
// macOS / Linux) or defines __imp__glEnable@4-style pointers to these functions (gfx/README.md, Hooking).
#pragma once

namespace pmr::gfx {
class GlContext;
// The context every shim call goes to (the game is single-threaded and has one GL context).
void SetShimContext(GlContext* ctx);
GlContext* ShimContext();
// gl* entry points by name (glu::LoadGLFunctions, LoadPromptGlyphGl, the runtime's frame capture): every gl*
// function of the shim, then the wglGetProcAddress set (the NV procs); nullptr for anything else.
void* ShimGetProcAddress(const char* name);
}  // namespace pmr::gfx

#if defined(_WIN32) && !defined(_WIN64)
#define PMR_GLAPI __stdcall
#else
#define PMR_GLAPI
#endif
