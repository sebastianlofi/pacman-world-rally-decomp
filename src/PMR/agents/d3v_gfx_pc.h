#ifndef D3V_GFX_PC_H
#define D3V_GFX_PC_H
#include "pmr/types.h"
#include "pmr/GfxTypes.h"

class Vector;
struct Color;
class Matrix;

namespace Gfx {

struct Prim;
struct DrawCmd;
struct Line3D;
struct Line3DFX;
struct DebugSphere;
struct DebugAABB;
struct Sprite;
struct TriFlat;
struct TriShaded;
struct QuadFlat;

class Gfx_Event
{
public:
    Gfx_Event(int priority) { Add_(priority); }
    virtual ~Gfx_Event();
    virtual void Event_Initialize();
    virtual void Event_BeginScene();
    virtual void Event_DrawScene();
    virtual void Event_EndScene();
    void Add_(int priority);
    void Remove_(EventType type);
    static void Init_();
    static void Callback_(EventType type);

    static Gfx_Event* mObject[4][10];
};

class ShaderManager : public Gfx_Event
{
public:
    struct Entry
    {
        const void* m_state;
        const Prim* m_prim;
        u32 m_flags;
        const DrawCmd* m_cmd;
        u32 m_view;
        Entry* m_next;
    };
    ShaderManager();
    void SetWorldMatrix(const Matrix* m);
    virtual void Event_BeginScene();
    virtual void Event_DrawScene();
    virtual void _DrawScene();
    virtual void _DrawEntry(const Entry& e);
    virtual void _Draw_WireFrame(const Entry& e) {}
    virtual void _Draw_Base(const Entry& e) = 0;
    virtual void _Draw_Light(const Entry& e) = 0;
    virtual void _Draw_SphereMap(const Entry& e) = 0;
    virtual void _Draw_Skin(const Entry& e) = 0;
    virtual void _Draw_MorphTarget(const Entry& e) = 0;
    virtual void _Draw_Shadow(const Entry& e) = 0;
    virtual void _Begin_Shadow() {}
    virtual void _End_Shadow() {}
    virtual void _SetShadowProjectionDistance() {}
    virtual void _Draw3DLines(const Line3D* lines, u32 count) {}
    virtual void _Draw3DFXLines(const Line3DFX* lines, u32 count) {}
    virtual void _DrawSpheres(const DebugSphere* spheres, u32 count) {}
    virtual void _DrawBoundingBoxes(const DebugAABB* boxes, u32 count) {}
    virtual void _Draw3DSprites(const u16* textures, const Sprite* sprites, u32 count) {}
    virtual void _DrawGroupTriFlat(const TriFlat* tris, u32 count) {}
    virtual void _DrawGroupTriShaded(const TriShaded* tris, u32 count) {}
    virtual void _DrawGroupQuadFlat(const QuadFlat* quads, u32 count) {}
    virtual u16 ShapeVersion() const = 0;
    virtual void DrawTriangles(const Vector* verts, const u16* indices, u32 count, Color c, bool flag);
    u8 m_data[sizeof(void*) == 8 ? 0x51EDC - 8 : 0x28FA0 - 4];
    float m_shadowLight[3];
    float m_shadowLightW;
    float m_shadowStrength;
    u8 pad28fb4[4];
};

class ShaderManager_PC : public ShaderManager
{
public:
    ShaderManager_PC();
    virtual ~ShaderManager_PC();
};

class ShaderManager_GL : public ShaderManager_PC
{
public:
    ShaderManager_GL();
    virtual ~ShaderManager_GL();
    virtual void _Draw_WireFrame(const Entry& e);
    virtual void _Draw_Base(const Entry& e);
    virtual void _Draw_Light(const Entry& e);
    virtual void _Draw_SphereMap(const Entry& e);
    virtual void _Draw_Skin(const Entry& e);
    virtual void _Draw_MorphTarget(const Entry& e);
    virtual void _Draw_Shadow(const Entry& e);
    virtual void _Begin_Shadow();
    virtual void _End_Shadow();
    virtual void _Draw3DLines(const Line3D* lines, u32 count);
    virtual void _Draw3DFXLines(const Line3DFX* lines, u32 count);
    virtual void _DrawSpheres(const DebugSphere* spheres, u32 count);
    virtual void _DrawBoundingBoxes(const DebugAABB* boxes, u32 count);
    virtual void _Draw3DSprites(const u16* textures, const Sprite* sprites, u32 count);
    virtual void _DrawGroupTriFlat(const TriFlat* tris, u32 count);
    virtual void _DrawGroupTriShaded(const TriShaded* tris, u32 count);
    virtual void _DrawGroupQuadFlat(const QuadFlat* quads, u32 count);
    virtual u16 ShapeVersion() const;
    virtual void DrawTriangles(const Vector* verts, const u16* indices, u32 count, Color c, bool flag);
    virtual void _DrawShadowVolume(const void* world, const float* positions, const float* normals, u32 count);
    virtual void _InitShadowShader() {}

    void _SetArrays(const Entry& e, u8 flags);
    void _DrawPrim(const Entry& e);
    void _PushTextureMatrix(const void* material);
    void _PopTextureMatrix();
    void DrawWithAlphaTest(const Entry& e);
    void _EnableAlphaTest(bool on);

    u8 pad28fb8[sizeof(void*) == 8 ? 4 : 0x28FC0 - 0x28FB8];
    void* m_quadric;
    u8 pad28fc4[sizeof(void*) == 8 ? 0x10 : 0xC];
};

class ShaderManager_GL_EXT : public ShaderManager_GL
{
public:
    ShaderManager_GL_EXT();
    virtual ~ShaderManager_GL_EXT();
    virtual void _Begin_Shadow();
    virtual void _End_Shadow();
    virtual void _DrawShadowVolume(const void* world, const float* positions, const float* normals, u32 count);
    virtual void _InitShadowShader();

    u8 m_28fd0[0x10];
};

class ShaderManager_GL_NV : public ShaderManager_GL
{
public:
    ShaderManager_GL_NV();
    virtual ~ShaderManager_GL_NV();
    virtual void _Begin_Shadow();
    virtual void _End_Shadow();
    virtual void _DrawShadowVolume(const void* world, const float* positions, const float* normals, u32 count);
    virtual void _InitShadowShader();
};

enum { kMaxTextures = 0x2BC };

class TextureManager : public Gfx_Event
{
public:
    TextureManager() : Gfx_Event(0) {}
    virtual ~TextureManager();
    virtual void Event_Initialize();
    virtual void _AllocTextureHeader(u32 id) {}
    virtual void _CreateTexture(u32 id) {}
    virtual void _DestroyTexture(u32 id) {}
    virtual void _Reload(u32 id) {}
    virtual void _Unload(u32 id) {}
    virtual void _SetTexture(u32 id) {}
    virtual void _SetClampMode() {}
    virtual void _SetFilter() {}
    virtual void _SetFunction(TextureFunction f) {}
    virtual void _Load(u32 id) {}
    virtual bool IsTypeSupported(PixelType type) = 0;
    virtual int IsSizeSupported(u32 w, u32 h, PixelType type) = 0;
    virtual void PostProcess(const TexHeader& h) {}

    void Init();
    bool Create();
    const TexHeader* GetHeader(u32 id);
    void GetSize(u32 id, u16* w, u16* h);
    void GetSize(u32 id, int* w, int* h);
    void Reload(u32 id);
    void Unload(u32 id);
    void SetClampMode(bool clampS, bool clampT);
    void SetTexture(u32 id);
    __declspec(noinline) u32 FindFreeTexture();
    TextureFilter SetFilter(TextureFilter filter);
    TextureFunction SetFunction(TextureFunction function);
    void FlipTGA(u32 width, u32 height, u32 bpp, u8* pixels);
    u16 Load(const TexHeader& tex, u16 id);

    bool m_clampS;
    bool m_clampT;
    const TexHeader* m_tex[kMaxTextures];
    u32 m_nextFree;
    TextureFilter m_filter;
    TextureFunction m_function;
    u32 m_current[8];
};

class TextureManager_PC : public TextureManager
{
public:
    TextureManager_PC();
    virtual ~TextureManager_PC();
    virtual void _SetClampMode();
    virtual void _SetFilter();

    int GetCompressedSize(int w, int h, u32 format);

    u32 m_b24;
    u32 m_b28;
    u32 m_magFilter;
    u32 m_minFilter;
    u32 m_b34;
};

class TextureManager_GL : public TextureManager_PC
{
public:
    TextureManager_GL();
    virtual ~TextureManager_GL();
    virtual void _AllocTextureHeader(u32 id);
    virtual void _CreateTexture(u32 id);
    virtual void _DestroyTexture(u32 id);
    virtual void _Reload(u32 id);
    virtual void _SetTexture(u32 id);
    virtual bool IsTypeSupported(PixelType type);
    virtual int IsSizeSupported(u32 w, u32 h, PixelType type);

    u32 m_names[kMaxTextures];
};

} // namespace Gfx

#endif
