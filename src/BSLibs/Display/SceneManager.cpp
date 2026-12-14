#include "pmr/types.h"
#include "pmr/Color.h"
#include "pmr/Vector.h"
#include "pmr/Matrix.h"
#include "pmr/Set.h"
#include "pmr/GFX_Base.h"
#include "PMR/agents/w8_gfx_display.h"
#include "pmr/ViewSize.h"
#include <string.h>

struct BoundingBox;

// The x, y, z of a Vector as the scene records store them.
struct Vec3
{
    float x, y, z;
    Vec3& operator=(const Vec3& o) { x = o.x; y = o.y; z = o.z; return *this; }
};

namespace sbi { namespace Shape {
struct Mesh { u8 pad[0xF]; u8 m_flags; };
struct Model { u8 pad[4]; Mesh** m_meshes; };
struct Header { u8 pad[4]; Model* m_model; };
} }

namespace Gfx {

class Viewport
{
public:
    void SetOverlay(Color c, BlendMode mode, bool front);
};

class Interface
{
public:
    virtual void V00();
#if !defined(_MSC_VER)
    virtual void V00b();
#endif
    virtual void V01(); virtual void V02(); virtual void V03(); virtual void V04();
    virtual void V05(); virtual void V06(); virtual void V07(); virtual void V08(); virtual void V09();
    virtual void V10(); virtual void V11();
    virtual void Reset();
};

class DrawCmdManager
{
public:
    u8 pad0[0x4054];
    const DrawCmd* m_current;
    u16 GetCurrentSphereMapIndex();
};

class LightStateManager
{
public:
    u32 GetLightState();
};

struct Sprite { u8 pad[0x18]; u32 m_next; u16 m_texture; u8 m_view; u8 pad1f; };
struct AlphaTri { u8 data[0x50]; };
struct HeatSprite;
struct Line3D
{
    Vec3 a;
    Color color;
    Vec3 b;
    Set<ViewIndex> views;
};
struct Line3DFX { u8 data[0x30]; };
struct TriFlat { u8 data[0x40]; };
struct TriShaded { u8 data[0x50]; };
struct QuadFlat { u8 data[0x40]; };

struct PrimGroup
{
    u32 m_type;
    BlendMode m_mode;
    u32 m_texture;
    u32 m_start;
    u32 m_count;
};

struct State
{
    const sbi::Shape::Header* m_shape;
    const DrawCmd* m_cmd;
    const AnimFrame* m_anim;
    const Matrix* m_matrix;
    u32 m_lightState;
    u16 m_sphereMap;
    u8 m_meshFlags;
    u8 m_flags;
    u32 m_18;
    Set<ViewIndex> m_views;
};

class SceneManager : public Gfx_Event
{
public:
    SceneManager();
    virtual ~SceneManager();
    virtual void Event_BeginScene();
    virtual bool Create();

    Line3DFX* Add3DLine();
    Sprite* Add3DSprite(unsigned int texture);
    HeatSprite* AddHeatSprite(unsigned int texture);
    AlphaTri* Add3DTriangle();
    void ScreenOverlay(Color c, BlendMode mode);
    void DrawSphere(const Vector& pos, float radius, const Color c, char solid);
    void DrawBoundingBox(const Matrix& m, const BoundingBox& box, const Color c);
    TriFlat* BeginGroupTriFlat(unsigned int texture, BlendMode mode);
    TriShaded* BeginGroupTriShaded(unsigned int texture, BlendMode mode);
    QuadFlat* BeginGroupQuadFlat(unsigned int texture, BlendMode mode);
    void EndPrimGroup(unsigned int count);
    void DrawShape(const sbi::Shape::Header& shape, const unsigned int* list, const Matrix& m);
    void Add3DLine(const Vector& a, const Vector& b, Color c);
    void Add3DLine(const Vector& a, const Vector& b, Color c, Set<ViewIndex> views);
    void DrawShape(const sbi::Shape::Header& shape, const Matrix& m, Set<ViewIndex> views, bool flag);
    const Matrix* CacheMatrix_(const Matrix& m);
    const Matrix* CacheQuaternion_(const Quaternion& q, const Vector& scale, const Vector& pos);
    void DrawShape(const sbi::Shape::Header& shape, const Matrix& m, Set<ViewIndex> views);
    void DrawShape(const sbi::Shape::Header& shape, const Matrix& m, const AnimFrame* frame);
    void DrawShape(const sbi::Shape::Header& shape, const Quaternion& q, const Vector& scale, const Vector& pos);

    Sprite m_sprites[0x800];
    u8 pad010004[4];
    AlphaTri m_triangles[0x3000];
    u8 pad100008[0x10];
    Line3D m_lines[0x100];
    Line3DFX m_fxLines[0x100];
    PrimGroup m_groupBuf[0x200];
    TriShaded m_triShadedBuf1[0x800];
    TriShaded m_triShadedBuf0[0x800];
    QuadFlat m_quadFlatBuf1[0x800];
    QuadFlat m_quadFlatBuf0[0x800];
    State m_states[0x800];
    u8 pad1a7818[8];
    Matrix m_matrices[0x600];
    u8 m_groupOpen;
    u8 pad1bf821;
    u16 m_spriteLists[0x2BC];
    u8 pad1bfd9a[2];
    u32 m_1bfd9c;
    u32 m_spriteCount;
    u32 m_triangleCount;
    u32 m_1bfda8;
    u32 m_1bfdac;
    u32 m_lineCount;
    u32 m_fxLineCount;
    u32 m_groupCount;
    u32 m_primCount[3];
    u32 m_stateCount;
    u32 m_matrixCount;
    PrimGroup* m_groups;
    TriFlat* m_triFlats;
    TriShaded* m_triShadeds;
    QuadFlat* m_quadFlats;
    bool m_flip;
    u8 m_1bfde1;
};

} // namespace Gfx

// FUNCTION: PMR 0x004BB950 // PSP: Gfx::SceneManager::~SceneManager()
Gfx::SceneManager::~SceneManager()
{
}

// FUNCTION: PMR 0x004BB960 // PSP: Gfx::SceneManager::Create()
bool Gfx::SceneManager::Create()
{
    return true;
}

// FUNCTION: PMR 0x004BB970 // PSP: Gfx::SceneManager::Add3DLine()
Gfx::Line3DFX* Gfx::SceneManager::Add3DLine()
{
    if (m_fxLineCount >= 0x100)
        m_fxLineCount = 0;
    return &m_fxLines[m_fxLineCount++];
}

// FUNCTION: PMR 0x004BB9B0 // PSP: Gfx::SceneManager::Add3DSprite(unsigned int)
Gfx::Sprite* Gfx::SceneManager::Add3DSprite(unsigned int texture)
{
    if (m_spriteCount < 0x7FF) {
        u32 next = m_spriteLists[texture];
        Sprite* s = &m_sprites[m_spriteCount];
        s->m_texture = texture;
        s->m_next = next;
        s->m_view = GFX_Base::m_pDisplay->m_4;
        m_spriteLists[texture] = m_spriteCount;
        m_spriteCount++;
        return s;
    }
    return &m_sprites[0x7FF];
}

// FUNCTION: PMR 0x004BBA10 // PSP: Gfx::SceneManager::AddHeatSprite(unsigned int)
Gfx::HeatSprite* Gfx::SceneManager::AddHeatSprite(unsigned int texture)
{
    return 0;
}

// FUNCTION: PMR 0x004BBA20 // PSP: Gfx::SceneManager::Add3DTriangle()
Gfx::AlphaTri* Gfx::SceneManager::Add3DTriangle()
{
    if (m_triangleCount >= 0x3000)
        m_triangleCount = 0;
    return &m_triangles[m_triangleCount++];
}

// FUNCTION: PMR 0x004BBA60 // PSP: Gfx::SceneManager::ScreenOverlay(Color, Gfx::BlendMode)
void Gfx::SceneManager::ScreenOverlay(Color c, BlendMode mode)
{
    GFX_Base::m_pView->SetOverlay(c, mode, true);
}

// FUNCTION: PMR 0x004BBA80 // PSP: Gfx::SceneManager::DrawSphere(const Vector&, float, const Color, char)
void Gfx::SceneManager::DrawSphere(const Vector& pos, float radius, const Color c, char solid)
{
}

// FUNCTION: PMR 0x004BBA90 // PSP: Gfx::SceneManager::DrawBoundingBox(const Matrix&, const BoundingBox&, const Color)
void Gfx::SceneManager::DrawBoundingBox(const Matrix& m, const BoundingBox& box, const Color c)
{
}

// FUNCTION: PMR 0x004BBAA0 // PSP: Gfx::SceneManager::BeginGroupTriFlat(unsigned int, Gfx::BlendMode)
Gfx::TriFlat* Gfx::SceneManager::BeginGroupTriFlat(unsigned int texture, BlendMode mode)
{
    m_groupOpen = 1;
    if (m_groupCount >= 0x200)
        m_groupCount = 0;
    PrimGroup* g = &m_groups[m_groupCount];
    if (m_groupCount > 0 && g[-1].m_type == 0 && g[-1].m_texture == texture && g[-1].m_mode == mode) {
        m_groupCount--;
        return &m_triFlats[m_primCount[0]];
    }
    g->m_type = 0;
    g->m_start = m_primCount[0];
    g->m_texture = texture;
    g->m_mode = mode;
    g->m_count = 0;
    return &m_triFlats[m_primCount[0]];
}

// FUNCTION: PMR 0x004BBB40 // PSP: Gfx::SceneManager::BeginGroupTriShaded(unsigned int, Gfx::BlendMode)
Gfx::TriShaded* Gfx::SceneManager::BeginGroupTriShaded(unsigned int texture, BlendMode mode)
{
    m_groupOpen = 1;
    if (m_groupCount >= 0x200)
        m_groupCount = 0;
    PrimGroup* g = &m_groups[m_groupCount];
    if (m_groupCount > 0 && g[-1].m_type == 1 && g[-1].m_texture == texture && g[-1].m_mode == mode) {
        m_groupCount--;
    } else {
        g->m_type = 1;
        g->m_start = m_primCount[1];
        g->m_count = 0;
        g->m_texture = texture;
        g->m_mode = mode;
    }
    return &m_triShadeds[m_primCount[1]];
}

// FUNCTION: PMR 0x004BBBD0 // PSP: Gfx::SceneManager::BeginGroupQuadFlat(unsigned int, Gfx::BlendMode)
Gfx::QuadFlat* Gfx::SceneManager::BeginGroupQuadFlat(unsigned int texture, BlendMode mode)
{
    m_groupOpen = 1;
    if (m_groupCount >= 0x200)
        m_groupCount = 0;
    PrimGroup* g = &m_groups[m_groupCount];
    if (m_groupCount > 0 && g[-1].m_type == 2 && g[-1].m_texture == texture && g[-1].m_mode == mode) {
        m_groupCount--;
        return &m_quadFlats[m_primCount[2]];
    }
    g->m_type = 2;
    g->m_start = m_primCount[2];
    g->m_texture = texture;
    g->m_mode = mode;
    g->m_count = 0;
    return &m_quadFlats[m_primCount[2]];
}

// FUNCTION: PMR 0x004BBC70 // PSP: Gfx::SceneManager::EndPrimGroup(unsigned int)
void Gfx::SceneManager::EndPrimGroup(unsigned int count)
{
    m_groupOpen = 0;
    m_groups[m_groupCount].m_count += count;
    if (m_groups[m_groupCount].m_count != 0) {
        switch (m_groups[m_groupCount].m_type) {
        case 2: m_primCount[2] += count; break;
        case 1: m_primCount[1] += count; break;
        case 0: m_primCount[0] += count; break;
        }
        m_groupCount++;
    }
}

// FUNCTION: PMR 0x004BBD00 // PSP: Gfx::SceneManager::DrawShape(const sbi::Shape::Header&, const unsigned int*, const Matrix&)
void Gfx::SceneManager::DrawShape(const sbi::Shape::Header& shape, const unsigned int* list, const Matrix& m)
{
}

// FUNCTION: PMR 0x004BBD10 // PSP: Gfx::SceneManager::Event_BeginScene()
void Gfx::SceneManager::Event_BeginScene()
{
    memset(&m_1bfd9c, 0, 0x34);
    memset(m_spriteLists, 0xFF, sizeof(m_spriteLists));
    if (m_flip) {
        m_triShadeds = m_triShadedBuf1;
        m_quadFlats = m_quadFlatBuf1;
    } else {
        m_triShadeds = m_triShadedBuf0;
        m_quadFlats = m_quadFlatBuf0;
    }
    m_groups = m_groupBuf;
    m_flip = !m_flip;
    GFX_Base::m_pDisplay->SetCurrentViewport(VIEW_0);
    GFX_Base::m_pView->SetOverlay(0, BLEND_0, true);
    GFX_Base::m_pInterface->Reset();
}

// FUNCTION: PMR 0x004BBDB0 // PSP: Gfx::SceneManager::Add3DLine(const Vector&, const Vector&, Color)
void Gfx::SceneManager::Add3DLine(const Vector& a, const Vector& b, Color c)
{
    if (m_lineCount >= 0x100)
        m_lineCount = 0xFF;
    Line3D* l = &m_lines[m_lineCount++];
    l->a = (const Vec3&)a;
    l->b = (const Vec3&)b;
    l->color = c;
    l->views.m_bits = 0xFFFFFFFF;
}

// FUNCTION: PMR 0x004BBE20 // PSP: Gfx::SceneManager::Add3DLine(const Vector&, const Vector&, Color, Set<Gfx::ViewIndex>)
void Gfx::SceneManager::Add3DLine(const Vector& a, const Vector& b, Color c, Set<ViewIndex> views)
{
    if (m_lineCount >= 0x100)
        m_lineCount = 0xFF;
    Line3D* l = &m_lines[m_lineCount++];
    l->a = (const Vec3&)a;
    l->b = (const Vec3&)b;
    l->color = c;
    l->views = views;
}

// FUNCTION: PMR 0x004BBE90 // PSP: Gfx::SceneManager::DrawShape(const sbi::Shape::Header&, const Matrix&, Set<Gfx::ViewIndex>, bool)
void Gfx::SceneManager::DrawShape(const sbi::Shape::Header& shape, const Matrix& m, Set<ViewIndex> views, bool flag)
{
    if (m_stateCount < 0x800)
    {
        State* s = &m_states[m_stateCount++];
        s->m_shape = &shape;
        s->m_cmd = GFX_Base::m_pDrawCmdManager->m_current;
        s->m_anim = 0;
        s->m_matrix = &m;
        s->m_lightState = GFX_Base::m_pLightManager->GetLightState();
        s->m_sphereMap = GFX_Base::m_pDrawCmdManager->GetCurrentSphereMapIndex();
        s->m_flags = flag;
        s->m_meshFlags = shape.m_model->m_meshes[0]->m_flags;
        s->m_18 = 0;
        s->m_views = views;
    }
}

// FUNCTION: PMR 0x004BBF20 // PSP: Gfx::SceneManager::CacheMatrix_(const Matrix&)
const Matrix* Gfx::SceneManager::CacheMatrix_(const Matrix& m)
{
    if (!&m || &m == &Matrix_Base::m_identity)
        return &Matrix_Base::m_identity;
    if (m_matrixCount >= 0x600)
        m_matrixCount = 0;
    m_matrices[m_matrixCount] = m;
    return &m_matrices[m_matrixCount++];
}

// FUNCTION: PMR 0x004BBF90 // PSP: Gfx::SceneManager::CacheQuaternion_(const Quaternion&, const Vector&, const Vector&)
const Matrix* Gfx::SceneManager::CacheQuaternion_(const Quaternion& q, const Vector& scale, const Vector& pos)
{
    if (m_matrixCount >= 0x600)
        m_matrixCount = 0;
    Matrix* r = &m_matrices[m_matrixCount++];
    r->FromQuaternion_(q, 1.0f);
    if (&scale)
        *r *= scale;
    *(Vector*)r->m[3] = pos;
    r->m[3][3] = 1.0f;
    return r;
}

// FUNCTION: PMR 0x004BC000 // PSP: Gfx::SceneManager::DrawShape(const sbi::Shape::Header&, const Matrix&, Set<Gfx::ViewIndex>)
void Gfx::SceneManager::DrawShape(const sbi::Shape::Header& shape, const Matrix& m, Set<ViewIndex> views)
{
    if (m_stateCount < 0x800)
    {
        State* s = &m_states[m_stateCount++];
        s->m_shape = &shape;
        s->m_cmd = GFX_Base::m_pDrawCmdManager->m_current;
        s->m_anim = 0;
        s->m_matrix = CacheMatrix_(m);
        s->m_lightState = GFX_Base::m_pLightManager->GetLightState();
        s->m_sphereMap = GFX_Base::m_pDrawCmdManager->GetCurrentSphereMapIndex();
        s->m_meshFlags = shape.m_model->m_meshes[0]->m_flags;
        s->m_flags = 0;
        s->m_18 = 0;
        s->m_views = views;
    }
}

// FUNCTION: PMR 0x004BC090 // PSP: Gfx::SceneManager::DrawShape(const sbi::Shape::Header&, const Matrix&, const Gfx::AnimFrame*)
void Gfx::SceneManager::DrawShape(const sbi::Shape::Header& shape, const Matrix& m, const AnimFrame* frame)
{
    if (m_stateCount < 0x800) {
        State* s = &m_states[m_stateCount++];
        s->m_shape = &shape;
        s->m_cmd = GFX_Base::m_pDrawCmdManager->m_current;
        s->m_anim = frame;
        s->m_matrix = CacheMatrix_(m);
        s->m_lightState = GFX_Base::m_pLightManager->GetLightState();
        s->m_sphereMap = GFX_Base::m_pDrawCmdManager->GetCurrentSphereMapIndex();
        s->m_meshFlags = shape.m_model->m_meshes[0]->m_flags;
        s->m_flags = 1;
        s->m_18 = 0;
        s->m_views.m_bits = 0xFFFFFFFF;
    }
}

// FUNCTION: PMR 0x004BC120 // PSP: Gfx::SceneManager::DrawShape(const sbi::Shape::Header&, const Quaternion&, const Vector&, const Vector&)
void Gfx::SceneManager::DrawShape(const sbi::Shape::Header& shape, const Quaternion& q, const Vector& scale, const Vector& pos)
{
    if (m_stateCount < 0x800) {
        State* s = &m_states[m_stateCount++];
        s->m_shape = &shape;
        s->m_cmd = GFX_Base::m_pDrawCmdManager->m_current;
        s->m_anim = 0;
        s->m_matrix = CacheQuaternion_(q, scale, pos);
        s->m_lightState = GFX_Base::m_pLightManager->GetLightState();
        s->m_sphereMap = GFX_Base::m_pDrawCmdManager->GetCurrentSphereMapIndex();
        s->m_meshFlags = shape.m_model->m_meshes[0]->m_flags;
        s->m_flags = 1;
        s->m_18 = 0;
        s->m_views.m_bits = 0xFFFFFFFF;
    }
}

PMR_VIEW_SIZE_CHECK(Gfx::SceneManager, PMR_SIZEOF_SceneManager)

// FUNCTION: PMR 0x004BC1C0 // PSP: Gfx::SceneManager::SceneManager()
Gfx::SceneManager::SceneManager() : Gfx_Event(0)
{
    m_groupOpen = 0;
    m_1bfde1 = 0;
}

// FUNCTION: PMR 0x004BC220 sym=??_GSceneManager@Gfx@@UAEPAXI@Z
