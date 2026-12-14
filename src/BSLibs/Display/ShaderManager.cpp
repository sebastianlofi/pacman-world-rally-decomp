#include "pmr/types.h"
#include "pmr/VSlots.h"
#include "pmr/Color.h"
#include <string.h>
#include "pmr/ViewSize.h"

void operator delete(void* p);

struct __declspec(align(16)) Vector
{
    float x, y, z, w;
    Vector() {}
    Vector(float x_, float y_, float z_, float w_);
    Vector& operator=(const Vector& o);
    void SetDiff(const Vector& a, const Vector& b);
    void Min(const Vector& o);
    void Max(const Vector& o);
    float Length() const;
};
class __declspec(align(16)) Matrix
{
public:
    float m[4][4];
    void Scale(const Matrix& src, const Vector& s);
    void Mul(const Matrix& o);
};
namespace sbi { namespace Shape {
struct Header;
} }

namespace Gfx {

enum ViewIndex { VIEW_0 };
enum CullOrder { CULL_NONE, CULL_CW };
enum BlendMode { BLEND_NONE, BLEND_5 = 5 };

struct DrawCmd
{
    u32 m_0;
    union {
        u32 m_flags;
        struct {
            u32 m_bit0 : 1;
            u32 m_bit1_3 : 3;
            u32 m_lit : 1;          // bit 4
            u32 m_bit5_6 : 2;
            u32 m_alpha : 1;        // bit 7: sorted into the alpha layers
            u32 m_bit8 : 1;
            u32 m_bit9 : 1;
            u32 m_bit10 : 1;
            u32 m_noFog : 1;        // bit 11
        };
    };
    u32 m_8;
    u32 m_c;
    u32 m_texture;
    u32 m_14;
    s8 m_layer;
    s8 m_blend;
    u8 m_1a[5];
    u8 m_1f;

    DrawCmd(const DrawCmd& o);
    bool Merge(const DrawCmd& o);
    bool operator!=(const DrawCmd& o) const;

    static u32 mask[];
    bool IsLit() const { return m_lit; }
    bool IsBit9() const { return m_bit9; }
    bool IsAlpha() const { return m_alpha; }
    bool UseFog() const { return !m_noFog; }
};

class DrawCmdManager
{
public:
    const DrawCmd* GetCurrentDrawCmd() const;
    const DrawCmd* AddDrawCmd(const DrawCmd& cmd);
};

// Shader configuration bits of a primitive (also OR-ed into the entry's flags as a whole).
struct ShaderCfg
{
    union {
        u32 m_value;
        struct {
            u32 m_b0 : 1;
            u32 m_b1 : 1;
            u32 m_b2 : 1;
        };
    };
    void operator|=(u32 v) { m_value |= v; }
    bool B0() const { return m_b0; }
    bool B1() const { return m_b1; }
    bool B2() const { return m_b2; }
};

// A shape primitive: its type, the shader config bits and its draw command.
struct Prim
{
    u32 m_type;
    ShaderCfg m_cfg;
    u8 pad08[0x10];
    DrawCmd m_cmd;
};
struct PrimGroup { u32 m_count; Prim** m_prims; };

struct AnimFrame { Matrix* m_matrices; };
struct ShapeHeader { u32 m_0; PrimGroup* m_groups; const char* m_name; float* m_lodDistances; float m_bounds[3]; float m_radius; };
inline float ScaleFor(float len, float radius) { return (len * 0.5f + radius) / radius; }

struct State
{
    const ShapeHeader* m_shape;
    const DrawCmd* m_cmd;
    const AnimFrame* m_anim;
    const Matrix* m_matrix;
    u8 pad10[6];
    u8 m_animCount;
    s8 m_flags;
    u8 pad18[4];
    u32 m_viewMask;
};

struct Sprite { u8 data[0x20]; };
struct Line3D { u8 data[0x20]; };
struct Line3DFX { u8 data[0x30]; };
struct DebugSphere;
struct DebugAABB;
struct TriFlat { u8 data[0x40]; };
struct TriShaded { u8 data[0x50]; };
struct QuadFlat { u8 data[0x40]; };
struct DrawGroup { u32 m_type; BlendMode m_blend; u32 m_texture; u32 m_first; u32 m_count; };

class SceneManager
{
public:
    void* m_vptr;
    Sprite m_sprites[0x800];
    u8 pad010004[0xF0014];
    Line3D m_lines[0x100];
    Line3DFX m_fxLines[0x100];
    u8 pad105018[0x92800];          // (the group, triangle and quad buffers)
    State m_states[0x800];
    u8 pad1a7818[PMR_VIEW_SIZE(8, 0x10) + 0x600 * 0x40];
    u8 pad1bf820[2];
    u16 m_spriteTextures[0x2BC];
    u8 pad1bfd9a[6];
    u32 m_spriteCount;
    u8 pad1bfda4[0xC];
    u32 m_lineCount;
    u32 m_fxLineCount;
    u32 m_groupCount;
    u8 pad1bfdbc[0xC];
    u32 m_stateCount;
    u8 pad1bfdcc[4];
    DrawGroup* m_groups;
    TriFlat* m_triFlats;
    TriShaded* m_triShadeds;
    QuadFlat* m_quadFlats;
};

class Viewport
{
public:
    virtual void V00(); virtual void V01(); virtual void V02(); virtual void V03(); virtual void V04();
    virtual void V05(); virtual void V06(); virtual void V07(); virtual void V08(); virtual void V09(); PMR_VDTOR_2ND
    virtual void DrawOverlay(bool front);
    virtual void DrawEdgeBlur();

    void SetWorldMatrix(const Matrix& m);
    void EnableOrthoMode(bool on);
    int GetCullLODShape(const ShapeHeader* shape, const Matrix& m, char* cull);

    u8 pad004[0x280 - sizeof(void*)];
    ViewIndex m_viewIndex;
    u8 pad284[0x34];
    const Matrix* m_worldMatrix;
};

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
};

class Display
{
public:
    virtual void V00(); PMR_VDTOR_2ND virtual void V01(); virtual void V02(); virtual void V03(); virtual void V04();
    virtual void V05(); virtual void V06(); virtual void V07(); virtual void V08(); virtual void V09();
    virtual void V10(); virtual void V11(); virtual void V12(); virtual void V13(); virtual void V14();
    virtual void V15(); virtual void V16(); virtual void V17(); virtual void V18(); virtual void V19();
    virtual void V20(); virtual void V21(); virtual void V22(); virtual void V23();
    virtual void SetCurrentViewport(ViewIndex view);

    u32 m_currentView;
    u8 pad08[0x44];
    void* m_views[5];
    u8 pad60[0xC];
    u32 m_viewportStates;
};

class RenderStateManager
{
public:
    void EnableFog(bool on);
    void EnableAlphaBlend(bool on);
    void SetBlendMode(BlendMode mode);
    void EnableZBuffer(bool on);
    void SetTextureHandle(u32 handle);
    void EnableZBufferWrite(bool on);
    void SetCullMode(CullOrder mode);

    void* m_vptr;
    bool m_alphaBlend;
    u8 pad05[0x13];
    CullOrder m_cullMode;
    bool m_fog;
};

class Interface
{
public:
    void Draw(int first, int last) const;
};

class ShaderManager : public Gfx_Event
{
public:
    struct Entry
    {
        const State* m_state;
        const Prim* m_prim;
        ShaderCfg m_cfg;
        const DrawCmd* m_cmd;
        ViewIndex m_view;
        Entry* m_next;
        Entry() { m_cfg.m_value = 0; }
    };

    ShaderManager();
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
    virtual void DrawTriangles(const Vector* verts, const u16* indices, u32 count, Color c, bool flag) {}

    void CreateCfg(Entry* e);
    void AddEntry(const State& state, u32 index, ViewIndex view, char flags);

    static bool IsSelected(const u32* list, u32 value);
    void _DrawMiscItems_Pre();
    void SetWorldMatrix(const Matrix* m);
    void _DrawSceneSky();
    void _DrawSceneOpaque();
    void _DrawSceneShadows();
    void _DrawSceneAlpha();
    void _DrawPrimGroupsView(ViewIndex view);
    void _DrawPrimGroups();
    void _DrawMiscItems_Post();

    u32 m_count;
    u32 m_8;
    Entry m_entries[0x1388];
    Entry* m_opaque[0x2BD];
    Entry* m_alpha[16][0x2BD];
    Entry* m_sky[16];
    u8 m_layerUsed[5][16];
    Entry* m_special;
    u8 pad28f94[0x1C];
    float m_28fb0;
    u8 m_28fb4;
    u8 m_28fb5;
    u8 m_28fb6;
};
PMR_VIEW_SIZE_CHECK(ShaderManager, PMR_SIZEOF_ShaderManager)

class ShaderManager_PC : public ShaderManager
{
public:
    ShaderManager_PC();
    virtual ~ShaderManager_PC();
};

class GFX_Base
{
public:
    static Display* m_pDisplay;
    static RenderStateManager* m_pRenderStateManager;
    static Interface* m_pInterface;
    static DrawCmdManager* m_pDrawCmdManager;
    static SceneManager* m_pSceneManager;
    static Viewport* m_pView;
};

} // namespace Gfx

class Matrix_Base { public: static Matrix m_identity; };

// FUNCTION: PMR 0x004C3BA0 // PSP: Gfx::ShaderManager::Event_BeginScene()
void Gfx::ShaderManager::Event_BeginScene()
{
    m_count = 0;
    m_8 = 0;
    memset(m_opaque, 0, sizeof(m_opaque));
    memset(m_alpha, 0, sizeof(m_alpha));
    memset(m_sky, 0, sizeof(m_sky));
    memset(m_layerUsed, 0, sizeof(m_layerUsed));
    m_special = 0;
}

// FUNCTION: PMR 0x004C3BF0 // PSP: static Gfx::ShaderManager::IsSelected(const unsigned int*, unsigned int)
bool Gfx::ShaderManager::IsSelected(const u32* list, u32 value)
{
    for (; *list != 0xFFFFFFFF; list++) {
        if (*list == value)
            return true;
    }
    return false;
}

// FUNCTION: PMR 0x004C3C20 // PSP: Gfx::ShaderManager::_DrawMiscItems_Pre()
void Gfx::ShaderManager::_DrawMiscItems_Pre()
{
    GFX_Base::m_pInterface->Draw(0, 1);
}

// FUNCTION: PMR 0x004C3C30 // PSP: Gfx::ShaderManager::SetWorldMatrix(const Matrix*)
void Gfx::ShaderManager::SetWorldMatrix(const Matrix* m)
{
    if (GFX_Base::m_pView->m_worldMatrix != m) {
        GFX_Base::m_pView->m_worldMatrix = m;
        GFX_Base::m_pView->SetWorldMatrix(*m);
    }
}

// FUNCTION: PMR 0x004C3C60
static u32 Min(u32 a, u32 b)
{
    return a < b ? a : b;
}

// FUNCTION: PMR 0x004C3C70 // PSP: Gfx::ShaderManager::_DrawSceneSky()
void Gfx::ShaderManager::_DrawSceneSky()
{
    u32 mask = GFX_Base::m_pDisplay->m_viewportStates;
    int cur = 0;
    GFX_Base::m_pDisplay->SetCurrentViewport((ViewIndex)cur);
    GFX_Base::m_pRenderStateManager->EnableAlphaBlend(true);
    GFX_Base::m_pRenderStateManager->SetCullMode(CULL_NONE);
    GFX_Base::m_pRenderStateManager->EnableZBuffer(false);
    GFX_Base::m_pRenderStateManager->EnableZBufferWrite(false);
    Entry** p = m_sky;
    for (int n = 16; n != 0; n--) {
        Entry* e = *p++;
        for (; e; e = e->m_next) {
            GFX_Base::m_pRenderStateManager->SetTextureHandle(e->m_prim->m_cmd.m_texture);
            if ((1 << e->m_view) & mask) {
                if (e->m_view != cur) {
                    cur = e->m_view;
                    GFX_Base::m_pDisplay->SetCurrentViewport((ViewIndex)cur);
                }
                SetWorldMatrix(e->m_state->m_matrix);
                GFX_Base::m_pRenderStateManager->SetBlendMode((BlendMode)e->m_cmd->m_blend);
                _DrawEntry(*e);
            }
        }
    }
    GFX_Base::m_pDisplay->SetCurrentViewport(VIEW_0);
    GFX_Base::m_pRenderStateManager->EnableZBufferWrite(true);
    GFX_Base::m_pRenderStateManager->EnableZBuffer(true);
    GFX_Base::m_pRenderStateManager->EnableAlphaBlend(false);
    GFX_Base::m_pRenderStateManager->SetCullMode(CULL_CW);
    GFX_Base::m_pRenderStateManager->SetBlendMode(BLEND_NONE);
}

// FUNCTION: PMR 0x004C3DC0 // PSP: Gfx::ShaderManager::_DrawSceneOpaque()
void Gfx::ShaderManager::_DrawSceneOpaque()
{
    ViewIndex view = GFX_Base::m_pView->m_viewIndex;
    for (u32 i = 0; i <= 0x2BC; i++) {
        Entry* e = m_opaque[i];
        if (e) {
            GFX_Base::m_pRenderStateManager->SetTextureHandle(i);
            for (; e; e = e->m_next) {
                if (e->m_view == view) {
                    SetWorldMatrix(e->m_state->m_matrix);
                    _DrawEntry(*e);
                }
            }
        }
    }
}

// FUNCTION: PMR 0x004C3E50 // PSP: Gfx::ShaderManager::_DrawSceneShadows()
void Gfx::ShaderManager::_DrawSceneShadows()
{
    ViewIndex view = (ViewIndex)GFX_Base::m_pDisplay->m_currentView;
    if (m_special) {
        _Begin_Shadow();
        for (Entry* e = m_special; e; e = e->m_next) {
            if (e->m_view == view) {
                SetWorldMatrix(e->m_state->m_matrix);
                _Draw_Shadow(*e);
            }
        }
        _End_Shadow();
    }
    GFX_Base::m_pDisplay->SetCurrentViewport(view);
}

// FUNCTION: PMR 0x004C3ED0 // PSP: Gfx::ShaderManager::_DrawSceneAlpha()
void Gfx::ShaderManager::_DrawSceneAlpha()
{
    ViewIndex view = GFX_Base::m_pView->m_viewIndex;
    GFX_Base::m_pRenderStateManager->EnableAlphaBlend(true);
    GFX_Base::m_pRenderStateManager->SetCullMode(CULL_NONE);
    for (u32 layer = 0; layer < 16; layer++) {
        if (m_layerUsed[view][layer]) {
            Entry** row = m_alpha[layer];
            for (u32 i = 0; i <= 0x2BC; i++) {
                Entry* e = row[i];
                if (e) {
                    GFX_Base::m_pRenderStateManager->SetTextureHandle(i);
                    for (; e; e = e->m_next) {
                        if (e->m_view == view) {
                            SetWorldMatrix(e->m_state->m_matrix);
                            GFX_Base::m_pRenderStateManager->SetBlendMode((BlendMode)e->m_cmd->m_blend);
                            _DrawEntry(*e);
                        }
                    }
                }
            }
        }
    }
    GFX_Base::m_pRenderStateManager->SetCullMode(CULL_CW);
    GFX_Base::m_pRenderStateManager->EnableAlphaBlend(false);
}

// FUNCTION: PMR 0x004C3FE0 // PSP: Gfx::ShaderManager::_DrawPrimGroupsView(Gfx::ViewIndex)
void Gfx::ShaderManager::_DrawPrimGroupsView(ViewIndex view)
{
    if (GFX_Base::m_pDisplay->m_viewportStates & (1 << view)) {
        GFX_Base::m_pDisplay->SetCurrentViewport(view);
        GFX_Base::m_pView->SetWorldMatrix(Matrix_Base::m_identity);
        for (u32 i = 0; i < GFX_Base::m_pSceneManager->m_groupCount; i++) {
            DrawGroup* g = &GFX_Base::m_pSceneManager->m_groups[i];
            BlendMode blend = g->m_blend;
            u32 first = g->m_first;
            GFX_Base::m_pRenderStateManager->EnableAlphaBlend(blend != 0);
            GFX_Base::m_pRenderStateManager->SetBlendMode(blend);
            GFX_Base::m_pRenderStateManager->EnableZBufferWrite(blend != 2 && blend != 3);
            GFX_Base::m_pRenderStateManager->SetTextureHandle(g->m_texture);
            switch (g->m_type) {
            case 2:
                _DrawGroupQuadFlat(&GFX_Base::m_pSceneManager->m_quadFlats[first], g->m_count);
                break;
            case 1:
                _DrawGroupTriShaded(&GFX_Base::m_pSceneManager->m_triShadeds[first], g->m_count);
                break;
            case 0:
                _DrawGroupTriFlat(&GFX_Base::m_pSceneManager->m_triFlats[first], g->m_count);
                break;
            }
        }
        GFX_Base::m_pRenderStateManager->EnableZBufferWrite(true);
    }
}

// FUNCTION: PMR 0x004C4150 // PSP: Gfx::ShaderManager::_DrawMiscItems_Post()
void Gfx::ShaderManager::_DrawMiscItems_Post()
{
    u32 i;
    for (i = 0; i < 5; i++) {
        if (GFX_Base::m_pDisplay->m_viewportStates & (1 << i)) {
            GFX_Base::m_pDisplay->SetCurrentViewport((ViewIndex)i);
            GFX_Base::m_pRenderStateManager->SetTextureHandle(0xFFFF);
            GFX_Base::m_pRenderStateManager->SetBlendMode(BLEND_5);
            GFX_Base::m_pRenderStateManager->EnableAlphaBlend(true);
            GFX_Base::m_pView->SetWorldMatrix(Matrix_Base::m_identity);
            if (GFX_Base::m_pSceneManager->m_fxLineCount)
                _Draw3DFXLines(GFX_Base::m_pSceneManager->m_fxLines, GFX_Base::m_pSceneManager->m_fxLineCount);
            if (GFX_Base::m_pSceneManager->m_spriteCount) {
                GFX_Base::m_pRenderStateManager->SetCullMode(CULL_NONE);
                _Draw3DSprites(GFX_Base::m_pSceneManager->m_spriteTextures, GFX_Base::m_pSceneManager->m_sprites,
                               GFX_Base::m_pSceneManager->m_spriteCount);
                GFX_Base::m_pRenderStateManager->SetCullMode(CULL_CW);
            }
            GFX_Base::m_pRenderStateManager->EnableAlphaBlend(false);
            if (GFX_Base::m_pSceneManager->m_lineCount)
                _Draw3DLines(GFX_Base::m_pSceneManager->m_lines, GFX_Base::m_pSceneManager->m_lineCount);
            GFX_Base::m_pView->SetWorldMatrix(Matrix_Base::m_identity);
            GFX_Base::m_pView->EnableOrthoMode(true);
            GFX_Base::m_pRenderStateManager->EnableZBuffer(false);
            GFX_Base::m_pRenderStateManager->EnableAlphaBlend(true);
            GFX_Base::m_pView->DrawOverlay(false);
            if (i == 0)
                GFX_Base::m_pView->DrawEdgeBlur();
            GFX_Base::m_pRenderStateManager->EnableZBuffer(true);
            GFX_Base::m_pView->EnableOrthoMode(false);
        }
    }
    GFX_Base::m_pInterface->Draw(1, 0xB);
    for (i = 0; i < 5; i++) {
        if (GFX_Base::m_pDisplay->m_viewportStates & (1 << i)) {
            GFX_Base::m_pDisplay->SetCurrentViewport((ViewIndex)i);
            GFX_Base::m_pView->DrawOverlay(true);
        }
    }
    GFX_Base::m_pInterface->Draw(0xB, 0xD);
}

// FUNCTION: PMR 0x004C4330 // PSP: Gfx::ShaderManager::ShaderManager()
Gfx::ShaderManager::ShaderManager()
    : Gfx_Event(-1)
{
    m_28fb4 = 0;
    m_28fb5 = 0;
    m_28fb6 = 0;
    m_28fb0 = 200.0f;
}

// FUNCTION: PMR 0x004C4380 // PSP: Gfx::ShaderManager::_DrawPrimGroups()
void Gfx::ShaderManager::_DrawPrimGroups()
{
    u32 view = GFX_Base::m_pDisplay->m_currentView;
    bool alphaBlend = GFX_Base::m_pRenderStateManager->m_alphaBlend;
    CullOrder cull = GFX_Base::m_pRenderStateManager->m_cullMode;
    GFX_Base::m_pRenderStateManager->SetCullMode(CULL_NONE);
    GFX_Base::m_pRenderStateManager->EnableZBufferWrite(false);
    for (u32 i = 0; i < 5; i++)
        _DrawPrimGroupsView((ViewIndex)i);
    GFX_Base::m_pDisplay->SetCurrentViewport((ViewIndex)view);
    GFX_Base::m_pRenderStateManager->EnableZBufferWrite(true);
    GFX_Base::m_pRenderStateManager->SetCullMode(cull);
    GFX_Base::m_pRenderStateManager->EnableAlphaBlend(alphaBlend);
}

// FUNCTION: PMR 0x004C4400 // PSP: Gfx::ShaderManager::_DrawEntry(const Gfx::ShaderManager::Entry&)
void Gfx::ShaderManager::_DrawEntry(const Entry& e)
{
    const DrawCmd* cmd = e.m_cmd;
    bool fog = false;
    if (!cmd->UseFog() && GFX_Base::m_pRenderStateManager->m_fog) {
        GFX_Base::m_pRenderStateManager->EnableFog(false);
        fog = true;
    }
    if (e.m_prim->m_type == 1)
        _Draw_Skin(e);
    else if (cmd->m_flags & DrawCmd::mask[2])
        _Draw_SphereMap(e);
    else if (cmd->IsLit())
        _Draw_Light(e);
    else
        _Draw_Base(e);
    if (fog)
        GFX_Base::m_pRenderStateManager->EnableFog(true);
}

// FUNCTION: PMR 0x004C4490 // PSP: Gfx::ShaderManager::CreateCfg(Gfx::ShaderManager::Entry*)
void Gfx::ShaderManager::CreateCfg(Entry* e)
{
    ShaderCfg cfg = e->m_prim->m_cfg;
    const DrawCmd* cmd = e->m_cmd;
    if (cfg.B0()) {
        if (cmd->m_flags & DrawCmd::mask[2]) {
            e->m_cfg |= 1;
            e->m_cfg |= 1 << (cmd->IsBit9() && cmd->m_1f >= 0xE6 ? 0x11 : 0x12);
        }
        if (cmd->IsLit()) {
            e->m_cfg |= 1;
            e->m_cfg |= 0x10000;
        }
    }
    if (cfg.B1() && cmd->m_bit0)
        e->m_cfg |= 2;
    if (cfg.B2() && !(cmd->m_flags & DrawCmd::mask[1]))
        e->m_cfg |= 4;
}

// FUNCTION: PMR 0x004C4520 // PSP: Gfx::ShaderManager::AddEntry(const Gfx::State&, unsigned int, Gfx::ViewIndex, char)
void Gfx::ShaderManager::AddEntry(const State& state, u32 index, ViewIndex view, char flags)
{
    const PrimGroup& group = state.m_shape->m_groups[index];
    for (u32 i = 0; i < group.m_count; i++) {
        Entry* e = &m_entries[m_count++];
        e->m_state = &state;
        e->m_prim = group.m_prims[i];
        e->m_view = view;
        e->m_cfg.m_value = 0;
        if (state.m_flags | flags)
            e->m_cfg.m_value = 0x80000000;
        const DrawCmd* cmd;
        if (!state.m_cmd) {
            cmd = &e->m_prim->m_cmd;
            e->m_cmd = cmd;
            e->m_cfg |= e->m_prim->m_cfg.m_value;
        } else {
            DrawCmd tmp(e->m_prim->m_cmd);
            if (tmp.Merge(*state.m_cmd)) {
                cmd = GFX_Base::m_pDrawCmdManager->GetCurrentDrawCmd();
                if (tmp != *cmd)
                    cmd = GFX_Base::m_pDrawCmdManager->AddDrawCmd(tmp);
                e->m_cmd = cmd;
                CreateCfg(e);
            } else {
                cmd = &e->m_prim->m_cmd;
                e->m_cmd = cmd;
                e->m_cfg |= e->m_prim->m_cfg.m_value;
            }
        }
        if (e->m_prim->m_type == 2) {
            e->m_next = m_special;
            m_special = e;
        } else {
            u32 tex = Min(cmd->m_texture, 0x2BC);
            if (!cmd->IsAlpha()) {
                e->m_next = m_opaque[tex];
                m_opaque[tex] = e;
            } else {
                int layer = cmd->m_layer + 7;
                e->m_next = m_alpha[layer][tex];
                m_alpha[layer][tex] = e;
                m_layerUsed[view][layer] = 1;
            }
        }
    }
}

// FUNCTION: PMR 0x004C46C0 // PSP: Gfx::ShaderManager::_DrawScene()
void Gfx::ShaderManager::_DrawScene()
{
    _DrawMiscItems_Pre();
    for (u32 i = 0; i < 5; i++) {
        if (GFX_Base::m_pDisplay->m_viewportStates & (1 << i)) {
            GFX_Base::m_pDisplay->SetCurrentViewport((ViewIndex)i);
            _DrawSceneOpaque();
            _DrawSceneAlpha();
            _DrawSceneShadows();
        }
    }
    _DrawPrimGroups();
    _DrawMiscItems_Post();
}

struct DrawSceneLocals { float r2; float s; u32 bit; float r1; };

// FUNCTION: PMR 0x004C4730 // PSP: Gfx::ShaderManager::Event_DrawScene() // STANDIN: four locals grouped in one 16-byte local struct (frame slot order)
void Gfx::ShaderManager::Event_DrawScene()
{
    for (char view = 0; view < 5; view++) {
        DrawSceneLocals l;
        l.bit = 1 << view;
        if (GFX_Base::m_pDisplay->m_viewportStates & l.bit) {
            GFX_Base::m_pDisplay->SetCurrentViewport((ViewIndex)view);
            State* state = GFX_Base::m_pSceneManager->m_states;
            for (u32 n = GFX_Base::m_pSceneManager->m_stateCount; n; n--) {
                if (state->m_viewMask & l.bit) {
                    char cull;
                    int lod;
                    if (!state->m_animCount) {
                        lod = GFX_Base::m_pView->GetCullLODShape(state->m_shape, *state->m_matrix, &cull);
                    } else {
                        const Vector* pos = (const Vector*)state->m_anim->m_matrices[0].m[3];
                        Vector hi, lo;
                        lo = *pos;
                        hi = *pos;
                        for (u32 k = state->m_animCount - 1; k; k--) {
                            pos += 4;
                            lo.Min(*pos);
                            hi.Max(*pos);
                        }
                        Vector size;
                        size.SetDiff(hi, lo);
                        l.r1 = state->m_shape->m_radius;
                        l.r2 = state->m_shape->m_radius;
                        l.s = (size.Length() * 0.5f + l.r1) / l.r2;
                        Vector scale(l.s, l.s, l.s, 1.0f);
                        Matrix m;
                        m.Scale(*state->m_matrix, scale);
                        m.Mul(*state->m_anim->m_matrices);
                        lod = GFX_Base::m_pView->GetCullLODShape(state->m_shape, m, &cull);
                    }
                    if (lod >= 0) {
                        cull |= state->m_flags;
                        AddEntry(*state, lod, (ViewIndex)view, cull);
                    }
                }
                state++;
            }
        }
    }
    GFX_Base::m_pDisplay->SetCurrentViewport(VIEW_0);
    _DrawScene();
}
