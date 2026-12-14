#include "pmr/types.h"
#include "pmr/Singleton.h"
#include "pmr/Vector.h"
#include "PMR/agents/d3v_gfx_pc.h"
#include "pmr/ViewSize.h"

PMR_VIEW_SIZE_CHECK(Gfx::ShaderManager_GL_NV, PMR_SIZEOF_ShaderManager_GL_NV)

typedef unsigned int GLenum;
typedef unsigned int GLuint;
typedef int GLsizei;
typedef float GLfloat;
typedef unsigned char GLubyte;
extern "C" __declspec(dllimport) void __stdcall glEnable(GLenum cap);
extern "C" __declspec(dllimport) void __stdcall glDisable(GLenum cap);
extern "C" __declspec(dllimport) void __stdcall glEnableClientState(GLenum a);
extern "C" __declspec(dllimport) void __stdcall glDisableClientState(GLenum a);
extern "C" __declspec(dllimport) void __stdcall glDrawArrays(GLenum mode, int first, int count);

struct GLExtensions
{
    u8 pad00[0x14];
    GLuint m_shadowProgram;
    u8 pad18[4];
    void (__stdcall* GenProgramsNV)(GLsizei n, GLuint* programs);
    void (__stdcall* LoadProgramNV)(GLenum target, GLuint id, GLsizei len, const GLubyte* program);
    void (__stdcall* BindProgramNV)(GLenum target, GLuint id);
    void (__stdcall* ProgramParameter4fNV)(GLenum target, GLuint index, GLfloat x, GLfloat y, GLfloat z, GLfloat w);
    void (__stdcall* TrackMatrixNV)(GLenum target, GLuint address, GLenum matrix, GLenum transform);
    u8 pad30[4];
    void (__stdcall* VertexAttribPointerNV)(GLuint index, int size, GLenum type, int stride, const void* p);
};
#if defined(_MSC_VER)
namespace Gfx { class GFX_PC { public: u8 pad000[0x110]; GLExtensions* m_glExt;  }; }
#else
namespace Gfx { class GFX_PC { public: u8 pad000[sizeof(void*) == 8 ? 0x220 : 0x110];  GLExtensions* m_glExt;  }; }
#endif
static inline GLExtensions* GLExt() { return ((Gfx::GFX_PC*&)Singleton<Gfx::GFX_Base>::pSingleton)->m_glExt; }

#if defined(__LP64__) || defined(_WIN64)
static inline Vector ShadowLightPos(const Gfx::ShaderManager* m) { return PMR_LOAD_VEC(m->m_shadowLight); }
#else
static inline const Vector& ShadowLightPos(const Gfx::ShaderManager* m) { return *(const Vector*)m->m_shadowLight; }
#endif

static const char s_shadowProgram[] =
    "!!VP1.0\n"
    "MOV R4, v[1];\t\t\t\t\n"
    "MOV R1, v[0];\t\t\t\t\n"
    "ADD R0, -c[30], R1;\t\t\t\n"
    "DP3 R0.w, R0, R0;\t\t\t\t\n"
    "RSQ R0.w, R0.w;\t\t\t\t\n"
    "MUL R0, R0, R0.w;\t\t\t\t\n"
    "DP3 R1.x, R4, R0;\t\t\t\t\n"
    "SGE R2,   R1.x, c[31].y;\t\t\n"
    "MUL R2.w, R2.x, c[31].x;\t\t\n"
    "MUL R3, R2.w, R0;\t\t\t\t\n"
    "MUL R3, R3, R2;\t\t\t\t\n"
    "MOV R3.w, c[31].y;\t\t\t\t\n"
    "ADD R1, R3, v[0];\t\t\t\n"
    "DP4 o[HPOS].x, R1, c[4];\t\t\n"
    "DP4 o[HPOS].y, R1, c[5];\t\t\n"
    "DP4 o[HPOS].z, R1, c[6];\t\t\n"
    "DP4 o[HPOS].w, R1, c[7];\t\t\n"
    "END";

// FUNCTION: PMR 0x004C24F0
Gfx::ShaderManager_GL_NV::ShaderManager_GL_NV()
{
}
// FUNCTION: PMR 0x004C2510
Gfx::ShaderManager_GL_NV::~ShaderManager_GL_NV()
{
}

// FUNCTION: PMR 0x004C2520 // PSP: Gfx::ShaderManager_PSP::_Begin_Shadow()
void Gfx::ShaderManager_GL_NV::_Begin_Shadow()
{
    ShaderManager_GL::_Begin_Shadow();
}

// FUNCTION: PMR 0x004C2530 // PSP: Gfx::ShaderManager_PSP::_End_Shadow()
void Gfx::ShaderManager_GL_NV::_End_Shadow()
{
    ShaderManager_GL::_End_Shadow();
}

// FUNCTION: PMR 0x004C2540
void Gfx::ShaderManager_GL_NV::_InitShadowShader()
{
    glEnable(0x8620);                       // GL_VERTEX_PROGRAM_NV
    GLExt()->GenProgramsNV(1, &GLExt()->m_shadowProgram);
    GLExt()->LoadProgramNV(0x8620, GLExt()->m_shadowProgram, sizeof(s_shadowProgram) - 1, (const GLubyte*)s_shadowProgram);
    GLExt()->TrackMatrixNV(0x8620, 0, 0x1700, 0x862A);      // c[0]: modelview, GL_IDENTITY_NV
    GLExt()->TrackMatrixNV(0x8620, 4, 0x8629, 0x862A);      // c[4]: GL_MODELVIEW_PROJECTION_NV
    GLExt()->TrackMatrixNV(0x8620, 8, 0x1700, 0x862D);      // c[8]: modelview, GL_INVERSE_TRANSPOSE_NV
    GLExt()->TrackMatrixNV(0x8620, 0xC, 0x1700, 0x862B);    // c[12]: modelview, GL_INVERSE_NV
    GLExt()->TrackMatrixNV(0x8620, 0x10, 0x1700, 0x862C);   // c[16]: modelview, GL_TRANSPOSE_NV
    GLExt()->ProgramParameter4fNV(0x8620, 0x18, 0.5f, 0.0f, 0.0f, 0.0f);
    GLExt()->ProgramParameter4fNV(0x8620, 0x19, 0.5f, 0.5f, 0.5f, 0.5f);
    GLExt()->ProgramParameter4fNV(0x8620, 0x1A, -1.0f, 0.5f, 0.5f, 0.5f);
    GLExt()->ProgramParameter4fNV(0x8620, 0x1B, 1.0f, 0.0f, 0.0f, 0.0f);
    GLExt()->ProgramParameter4fNV(0x8620, 0x1C, 0.0f, 1.0f, 0.0f, 0.0f);
    GLExt()->ProgramParameter4fNV(0x8620, 0x1D, 10.0f, 10.0f, 1.0f, 1.0f);
    GLExt()->ProgramParameter4fNV(0x8620, 0x1F, 100.0f, 0.00001f, 1.0f, 1.0f);
    glDisable(0x8620);
}

// FUNCTION: PMR 0x004C2740
void Gfx::ShaderManager_GL_NV::_DrawShadowVolume(const void* world, const float* positions, const float* normals, u32 count)
{
    Vector light;
    light.InvTransform(ShadowLightPos(this), *(const Matrix*)world);
    GLExt()->ProgramParameter4fNV(0x8620, 0x1E, light.x, light.y, light.z, light.w);
    glEnable(0x8620);                       // GL_VERTEX_PROGRAM_NV
    GLExt()->BindProgramNV(0x8620, GLExt()->m_shadowProgram);
    glDisableClientState(0x8078);           // GL_TEXTURE_COORD_ARRAY
    glDisableClientState(0x8076);           // GL_COLOR_ARRAY
    glDisableClientState(0x8074);           // GL_VERTEX_ARRAY
    glDisableClientState(0x8075);           // GL_NORMAL_ARRAY
    glEnableClientState(0x8650);            // GL_VERTEX_ATTRIB_ARRAY0_NV
    glEnableClientState(0x8651);            // GL_VERTEX_ATTRIB_ARRAY1_NV
    GLExt()->VertexAttribPointerNV(0, 3, 0x1406, 0xC, positions);
    GLExt()->VertexAttribPointerNV(1, 3, 0x1406, 0xC, normals);
    glDrawArrays(4, 0, count);
    glDisableClientState(0x8650);
    glDisableClientState(0x8651);
    glDisable(0x8620);
}

// FUNCTION: PMR 0x004C2850 sym=??_GShaderManager_GL_NV@Gfx@@UAEPAXI@Z
