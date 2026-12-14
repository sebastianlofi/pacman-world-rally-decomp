#include "pmr/types.h"
#include "pmr/Singleton.h"
#include "pmr/Vector.h"
#include "PMR/agents/d3v_gfx_pc.h"
#include "pmr/ViewSize.h"

PMR_VIEW_SIZE_CHECK(Gfx::ShaderManager_GL_EXT, PMR_SIZEOF_ShaderManager_GL_EXT)

typedef unsigned int GLenum;
typedef unsigned int GLuint;
extern "C" __declspec(dllimport) void __stdcall glEnable(GLenum cap);
extern "C" __declspec(dllimport) void __stdcall glDisable(GLenum cap);
extern "C" __declspec(dllimport) void __stdcall glEnableClientState(GLenum a);
extern "C" __declspec(dllimport) void __stdcall glDisableClientState(GLenum a);

typedef u32 (__stdcall* PfnGenSymbols)(u32 dataType, u32 storageType, u32 range, u32 components);
typedef u32 (__stdcall* PfnBindParameter)(u32 value);
typedef u32 (__stdcall* PfnGenVertexShaders)(u32 range);
typedef void (__stdcall* PfnBindVertexShader)(u32 id);
typedef void (__stdcall* PfnVoid)();
typedef void (__stdcall* PfnSetConstant)(u32 id, u32 type, const void* addr);
typedef void (__stdcall* PfnShaderOp1)(u32 op, u32 res, u32 a1);
typedef void (__stdcall* PfnShaderOp2)(u32 op, u32 res, u32 a1, u32 a2);
typedef void (__stdcall* PfnSwizzle)(u32 res, u32 in, u32 x, u32 y, u32 z, u32 w);
typedef void (__stdcall* PfnPointer4)(u32 type, int stride, int count, const void* p);
typedef void (__stdcall* PfnPointer5)(int size, u32 type, int stride, int count, const void* p);
typedef void (__stdcall* PfnDrawArrays)(u32 mode, int first, int count);
extern PfnGenSymbols g_869500;              // glGenSymbolsEXT
extern PfnBindParameter g_869548;           // glBindParameterEXT
extern PfnGenVertexShaders g_8694DC;        // glGenVertexShadersEXT
extern PfnBindVertexShader g_8694D8;        // glBindVertexShaderEXT
extern PfnVoid g_8694D0;                    // glBeginVertexShaderEXT
extern PfnVoid g_8694D4;                    // glEndVertexShaderEXT
extern PfnSetConstant g_869504;
extern PfnSetConstant g_869508;             // glSetLocalConstantEXT
extern PfnShaderOp1 g_8694E4;               // glShaderOp1EXT
extern PfnShaderOp2 g_8694E8;               // glShaderOp2EXT
extern PfnSwizzle g_8694F0;                 // glSwizzleEXT
extern PfnPointer4 g_8693F0;                // glNormalPointerEXT
extern PfnPointer5 g_8693EC;                // glVertexPointerEXT
extern PfnDrawArrays g_8693E8;              // glDrawArraysEXT

struct GLExtensions
{
    u8 pad00[7];
    u8 m_vertexShader;
    u8 pad08[0xC];
    GLuint m_shadowProgram;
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
static inline u32& ShadowLightSymbol(Gfx::ShaderManager_GL_EXT* m) { return *(u32*)m->m_28fd0; }

// GLOBAL: PMR 0x0051C2D0
float g_shaderClampHigh = 100.0f;
// GLOBAL: PMR 0x0051C2D4
float g_shaderClampLow = 1e-05f;

// FUNCTION: PMR 0x004C2020
Gfx::ShaderManager_GL_EXT::ShaderManager_GL_EXT()
{
}
// FUNCTION: PMR 0x004C2040
Gfx::ShaderManager_GL_EXT::~ShaderManager_GL_EXT()
{
}

// FUNCTION: PMR 0x004C2050 // PSP: Gfx::ShaderManager_PSP::_End_Shadow()
void Gfx::ShaderManager_GL_EXT::_End_Shadow()
{
    glDisableClientState(0x8074);           // GL_VERTEX_ARRAY
    glDisableClientState(0x8075);           // GL_NORMAL_ARRAY
    glDisable(0x8780);                      // GL_VERTEX_SHADER_EXT
    glEnableClientState(0x8078);            // GL_TEXTURE_COORD_ARRAY
    glEnableClientState(0x8076);            // GL_COLOR_ARRAY
    glEnableClientState(0x8074);
    glEnableClientState(0x8075);
    ShaderManager_GL::_End_Shadow();
}

// FUNCTION: PMR 0x004C20A0
void Gfx::ShaderManager_GL_EXT::_InitShadowShader()
{
    if (!GLExt()->m_vertexShader)
        return;
    ShadowLightSymbol(this) = g_869500(0x87BF, 0x87C2, 0x87E1, 1);
    u32 mvp = g_869548(0x87E3);
    u32 vertex = g_869548(0x87E2);
    u32 normal = g_869548(0xB02);
    Gfx::GFX_PC* gfx = (Gfx::GFX_PC*&)Singleton<Gfx::GFX_Base>::pSingleton;
    gfx->m_glExt->m_shadowProgram = g_8694DC(1);
    g_8694D8(GLExt()->m_shadowProgram);
    g_8694D0();
    u32 v0 = g_869500(0x87BF, 0x87C4, 0x87E1, 1);
    u32 v1 = g_869500(0x87BF, 0x87C4, 0x87E1, 1);
    u32 v2 = g_869500(0x87BF, 0x87C4, 0x87E1, 1);
    u32 v3 = g_869500(0x87BF, 0x87C4, 0x87E1, 1);
    u32 v4 = g_869500(0x87BF, 0x87C4, 0x87E1, 1);
    u32 s0 = g_869500(0x87BE, 0x87C4, 0x87E1, 1);
    u32 s1 = g_869500(0x87BE, 0x87C4, 0x87E1, 1);
    u32 s2 = g_869500(0x87BE, 0x87C4, 0x87E1, 1);
    u32 s3 = g_869500(0x87BE, 0x87C4, 0x87E1, 1);
    u32 s4 = g_869500(0x87BE, 0x87C4, 0x87E1, 1);
    u32 c0 = g_869500(0x87BE, 0x87C3, 0x87E1, 1);
    u32 c1 = g_869500(0x87BE, 0x87C3, 0x87E1, 1);
    g_869508(c0, 0x1406, &g_shaderClampHigh);
    g_869508(c1, 0x1406, &g_shaderClampLow);
    g_8694E4(0x8799, v4, normal);
    g_8694E4(0x8799, v1, vertex);
    g_8694E8(0x8796, v0, v1, ShadowLightSymbol(this));
    g_8694E8(0x8784, s0, v0, v0);
    g_8694E4(0x8795, s0, s0);
    g_8694E8(0x8786, v0, v0, s0);
    g_8694F0(v0, v0, 0x87D5, 0x87D6, 0x87D7, 1);
    g_8694E8(0x8784, s1, v4, v0);
    g_8694E8(0x878C, v2, s1, c1);
    g_8694E8(0x878C, s2, s1, c1);
    g_8694E8(0x8786, s3, s2, c0);
    g_8694E8(0x8786, v3, s3, v0);
    g_8694E8(0x8786, v3, v3, v2);
    g_8694F0(v3, v3, 0x87D5, 0x87D6, 0x87D7, 1);
    g_8694E8(0x8787, v1, v3, vertex);
    g_8694E8(0x8798, 0x879A, mvp, v1);
    g_8694D4();
}

// FUNCTION: PMR 0x004C23F0 // PSP: Gfx::ShaderManager_PSP::_Begin_Shadow()
void Gfx::ShaderManager_GL_EXT::_Begin_Shadow()
{
    ShaderManager_GL::_Begin_Shadow();
    g_8694D8(GLExt()->m_shadowProgram);
    glEnable(0x8780);                       // GL_VERTEX_SHADER_EXT
    glDisableClientState(0x8078);
    glDisableClientState(0x8076);
    glDisableClientState(0x8074);
    glDisableClientState(0x8075);
    glEnableClientState(0x8074);
    glEnableClientState(0x8075);
}

// FUNCTION: PMR 0x004C2450
void Gfx::ShaderManager_GL_EXT::_DrawShadowVolume(const void* world, const float* positions, const float* normals, u32 count)
{
    Vector light;
    light.InvTransform(ShadowLightPos(this), *(const Matrix*)world);
    light.w = 1.0f;
    g_869504(ShadowLightSymbol(this), 0x1406, &light);
    g_8693F0(0x1406, 12, count, normals);
    g_8693EC(3, 0x1406, 12, count, positions);
    g_8693E8(4, 0, count);
}

// FUNCTION: PMR 0x004C24D0 sym=??_GShaderManager_GL_EXT@Gfx@@UAEPAXI@Z
