#include "pmr/types.h"
#include "pmr/TimeHandler.h"
#include "pmr/Singleton.h"
#include "pmr/Color.h"
#include "pmr/GFX_Base.h"
#include "pmr/RandomNumberGenerator.h"
#include "PMR/agents/d2c_things.h"
#include <string.h>
#include "pmr/TypeRegistrationObject.h"
#include "pmr/ViewSize.h"
#if defined(__LP64__) || defined(_WIN64)
#include "pmr/PackOwnership.h"
#endif

int FloatToInt(float f);

// The lightning script.
struct Script_LightningTarget { int m_retargetTime; Script_TargetSelection* m_selection; };   // ms
struct Script_LightningAngle { float m_centre; float m_spread; };
struct Script_LightningDirection { float m_length; float m_lengthRange; Script_LightningAngle* m_angles; };   // x, y, z
struct Script_Lightning
{
    u8 m_mode;
    u8 m_branchCount;
    u8 m_branchChance;
    u8 m_targetMode;
    int m_lifeTime;
    const Color* m_color0;
    const Color* m_color1;
    u32 m_texture;
    float m_width0;
    float m_width1;
    int m_regenerateTime;
    float m_spread;
    union
    {
        Script_LightningTarget* m_target;
        Script_LightningDirection* m_direction;
    };
};

struct Init_Lightning
{
    u8 pad0[0x10];
    Script_Lightning* m_script;
    u8 pad14[0x20 - 0x14];
    Vector m_position;
    Quaternion m_rotation;
};

namespace Gfx {
struct TexHeader {
    u8 m_format;
    u8 m_mipCount;
    u8 m_log2W;
    u8 m_log2H;
    u32 m_4;
    const void* m_data;
    char m_name[0x34];
};
// A vertex position of a draw group (x, y, z; set from a Vector component by component).
struct VertexPos
{
    float x, y, z;
    VertexPos& operator=(const Vector& v) { x = v.x; y = v.y; z = v.z; return *this; }
};
struct TriShaded
{
    Color m_c0, m_c1, m_c2;
    u32 m_c;
    VertexPos m_p0; float m_1c;
    VertexPos m_p1; float m_2c;
    VertexPos m_p2; float m_3c;
    float m_40, m_44, m_48, m_4c;
};
}

class __declspec(align(16)) ThingTarget
{
public:
    ThingTarget() { m_name[0] = 0; }
    char m_name[PMR_VIEW_SIZE(0xC, 0x18)];
    Vector* m_pPos;
    u8 pad10[PMR_VIEW_SIZE(0x40 - 0x10, 0x40)];
};
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(ThingTarget, m_pPos) == 0x18 && sizeof(ThingTarget) == 0x60),
              "ThingManager_Process.cpp's ThingTarget natively");
#endif
class ThingTargetData
{
public:
    void* m_pThing;
    const Vector* m_pPos;
    u32 m_8, m_c, m_10, m_14, m_18, m_1c;
};

// GLOBAL: PMR 0x0080E140
Thing_Lightning::Branch Thing_Lightning::mBranches[64];

// DYNINIT: PMR 0x004F7040
TypeRegistrationObject Thing_Lightning::m_TypeID(1, "Thing_Lightning");

static u32 defaultTextureData[16 * 8] = {
    0x00FFFFFF, 0x33FFFFFF, 0x66FFFFFF, 0x99FFFFFF, 0xCCFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xCCFFFFFF, 0x99FFFFFF, 0x66FFFFFF, 0x33FFFFFF, 0x00FFFFFF,
    0x00FFFFFF, 0x33FFFFFF, 0x66FFFFFF, 0x99FFFFFF, 0xCCFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xCCFFFFFF, 0x99FFFFFF, 0x66FFFFFF, 0x33FFFFFF, 0x00FFFFFF,
    0x00FFFFFF, 0x33FFFFFF, 0x66FFFFFF, 0x99FFFFFF, 0xCCFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xCCFFFFFF, 0x99FFFFFF, 0x66FFFFFF, 0x33FFFFFF, 0x00FFFFFF,
    0x00FFFFFF, 0x33FFFFFF, 0x66FFFFFF, 0x99FFFFFF, 0xCCFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xCCFFFFFF, 0x99FFFFFF, 0x66FFFFFF, 0x33FFFFFF, 0x00FFFFFF,
    0x00FFFFFF, 0x33FFFFFF, 0x66FFFFFF, 0x99FFFFFF, 0xCCFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xCCFFFFFF, 0x99FFFFFF, 0x66FFFFFF, 0x33FFFFFF, 0x00FFFFFF,
    0x00FFFFFF, 0x33FFFFFF, 0x66FFFFFF, 0x99FFFFFF, 0xCCFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xCCFFFFFF, 0x99FFFFFF, 0x66FFFFFF, 0x33FFFFFF, 0x00FFFFFF,
    0x00FFFFFF, 0x33FFFFFF, 0x66FFFFFF, 0x99FFFFFF, 0xCCFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xCCFFFFFF, 0x99FFFFFF, 0x66FFFFFF, 0x33FFFFFF, 0x00FFFFFF,
    0x00FFFFFF, 0x33FFFFFF, 0x66FFFFFF, 0x99FFFFFF, 0xCCFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xCCFFFFFF, 0x99FFFFFF, 0x66FFFFFF, 0x33FFFFFF, 0x00FFFFFF,
};
const Gfx::TexHeader defaultTextureHeader = { 0xA0, 0, 4, 3, 0, defaultTextureData, "Default Lightning Texture" };

// GLOBAL: PMR 0x0050B670
u16 Thing_Lightning::mDefaultTexture = 0xFFFF;

// FUNCTION: PMR 0x0048E7B0
Vector& Color::ToVector(Vector& out) const
{
    Vector v(r * (1.0f / 255.0f), g * (1.0f / 255.0f), b * (1.0f / 255.0f), a * (1.0f / 255.0f));
    out = v;
    return out;
}

// FUNCTION: PMR 0x0048E840 // PSP: Thing_Lightning::GetDirectionalEndPos()
void Thing_Lightning::GetDirectionalEndPos()
{
    Script_LightningDirection* d = m_script->m_direction;
    Matrix_Base frame(m_rotation);
    m_endPos = *(Vector*)frame.m[2];
    float az = RandomDirVar(d->m_angles[2].m_centre, d->m_angles[2].m_spread);
    float ay = RandomDirVar(d->m_angles[1].m_centre, d->m_angles[1].m_spread);
    float ax = RandomDirVar(d->m_angles[0].m_centre, d->m_angles[0].m_spread);
    Matrix offset(ax, ay, az);
    m_endPos.TransformOrientation(offset);
    m_endPos *= RandomAdd(d->m_length, d->m_lengthRange);
    m_endPos += *(Vector*)GetMatrix()->m[3];
    m_target = &m_endPos;
}

#if defined(_WIN64)
void Thing_Lightning::InvalidateRange(long long a, long long b)
#else
// FUNCTION: PMR 0x0048E930 // PSP: Thing_Lightning::InvalidateRange(long, long)
void Thing_Lightning::InvalidateRange(long a, long b)
#endif
{
#if defined(__LP64__) || defined(_WIN64)
    if (DataPack_RangeHas64(a, b, m_script))
#else
    if ((long)m_script >= a && (long)m_script < b)
#endif
        Release();
}

// FUNCTION: PMR 0x0048E950 // PSP: Thing_Lightning::SlaveMove_Internal(Matrix*, Vector*, PosDataCache*)
void Thing_Lightning::SlaveMove_Internal(Matrix* m, Vector* v, PosDataCache* c)
{
    SlaveMove_TransformQuaternionOnly(m, v, c);
}

// FUNCTION: PMR 0x0048E960 // PSP: Thing_Lightning::SlaveTransform(const Matrix*)
void Thing_Lightning::SlaveTransform(const Matrix* m)
{
    SlaveTransformQuaternionOnly(m);
}

// FUNCTION: PMR 0x0048E970 // PSP: Thing_Lightning::Branch::Allocate(unsigned int, const Color&, const Color&, float, float)
void Thing_Lightning::Branch::Allocate(u32 count, const Color& color0, const Color& color1, float width0, float width1)
{
    m_count = count;
    Color c0 = color0;
    m_color0 = c0;
    Color c1 = color1;
    m_color1 = c1;
    m_width0 = width0;
    m_width1 = width1;
    memset(m_children, 0, sizeof(m_children));
}

// FUNCTION: PMR 0x0048E9B0 // PSP: Thing_Lightning::Branch::Free()
void Thing_Lightning::Branch::Free()
{
    FreeChildren();
    m_count = 0;
}

// FUNCTION: PMR 0x0048E9C0 // PSP: Thing_Lightning::Branch::FreeChildren()
void Thing_Lightning::Branch::FreeChildren()
{
    for (int i = 0; i < m_count; i++)
    {
        Branch* child = m_children[i];
        if (child)
        {
            child->Free();
            m_children[i] = 0;
        }
    }
}

// FUNCTION: PMR 0x0048EA00 // PSP: Thing_Lightning::Branch::Draw(Gfx::TriShaded*&, const Vector&)
int Thing_Lightning::Branch::Draw(Gfx::TriShaded*& out, const Vector& side)
{
    int total = 0;
    float step = (m_width0 - m_width1) / m_count;
    float width = m_width0;
    Vector dcol((float)(m_color1.r - m_color0.r) * (1.0f / 255.0f), (float)(m_color1.g - m_color0.g) * (1.0f / 255.0f),
                (float)(m_color1.b - m_color0.b) * (1.0f / 255.0f), (float)(m_color1.a - m_color0.a) * (1.0f / 255.0f));
    dcol *= 1.0f / m_count;
    dcol.w /= m_count;
    Vector col;
    {
        Vector t;
        m_color0.ToVector(t);
        col = t;
    }
    Vector ncol;
    for (int i = 0; i < m_count; i++)
    {
        if (m_children[i])
            total += m_children[i]->Draw(out, side);
        float next = width - step;
        ncol.Add(col, dcol);
        ncol.w = col.w + dcol.w;
        out[0].m_c0 = col;
        out[0].m_c1 = col;
        out[1].m_c0 = col;
        out[0].m_c2 = ncol;
        out[1].m_c2 = ncol;
        out[1].m_c1 = ncol;
        Vector p;
        Vector v;
        v.Scale(side, width);
        p.Add(m_points[i], v);
        out[0].m_p0 = p;
        p.Sub(m_points[i], v);
        out[0].m_p1 = p;
        out[1].m_p0 = p;
        v.Scale(side, next);
        p.Add(m_points[i + 1], v);
        out[0].m_p2 = p;
        out[1].m_p2 = p;
        p.Sub(m_points[i + 1], v);
        out[1].m_p1 = p;
        out[0].m_1c = 0.0f;
        out[0].m_2c = 0.0f;
        out[0].m_40 = 1.0f;
        out[0].m_44 = 0.0f;
        out[0].m_48 = 0.0f;
        out[0].m_4c = 1.0f;
        out[1].m_1c = 1.0f;
        out[1].m_2c = 0.0f;
        out[1].m_40 = 1.0f;
        out[1].m_44 = 1.0f;
        out[1].m_48 = 0.0f;
        out[1].m_4c = 1.0f;
        out += 2;
        total += 2;
        width = next;
        col = ncol;
    }
    return total;
}

// FUNCTION: PMR 0x0048ED90 // PSP: static Thing_Lightning::Branch::Draw(Gfx::TriShaded*&, const Vector&, const Vector&, unsigned int, const Vector&, const Color&, const Color&, float, float, float, unsigned char, bool)
int Thing_Lightning::Branch::Draw(Gfx::TriShaded*& out, const Vector& pos, const Vector& target, u32 n, const Vector& axis,
                                  const Color& colA, const Color& colB, float w0, float w1, float spread, u8 chance,
                                  bool last)
{
    int count = 0;
    float nf = (float)n;
    float w = w0;
    float wStep = (w0 - w1) / (nf * 1.0f);
    Vector delta((colB.r - colA.r) * (1.0f / 255.0f), (colB.g - colA.g) * (1.0f / 255.0f),
                 (colB.b - colA.b) * (1.0f / 255.0f), (colB.a - colA.a) * (1.0f / 255.0f));
    delta *= 1.0f / nf;
    delta.w *= 1.0f / nf;

    Vector col;
    {
        Vector tmp;
        colA.ToVector(tmp);
        col = tmp;
    }
    Vector prev;
    prev = pos;
    Vector cur;
    Matrix m;
    Vector side;
    Vector col2;
    Vector t;
    for (int i = 0; i < (int)n; i++) {
        if (last && i == (int)n - 1) {
            cur = target;
        } else {
            cur.Sub(target, prev);
            m(RandomDirVar(0, spread), RandomDirVar(0, spread), RandomDirVar(0, spread));
            cur.TransformOrientation(m);
            if (RandomAdd_s32(0, 100) < chance) {
                float r = RandomAdd(0.25f, 0.5f);
                int k = FloatToInt((float)(u32)(n - i) * r);
                if (k) {
                    Vector br;
                    br.Scale(cur, r);
                    float a = RandomAdd_s32(0, 2) ? -spread : spread;
                    float b = RandomAdd_s32(0, 2) ? -spread : spread;
                    float c = RandomAdd_s32(0, 2) ? -spread : spread;
                    m(c, b, a);
                    br.TransformOrientation(m);
                    br += prev;
                    Color cc;
                    cc = col;
                    count += Draw(out, prev, br, k, axis, cc, colB, w, 0.0f, spread, chance, 0);
                }
            }
            cur *= 1.0f / (float)(u32)(n - i);
            cur += prev;
        }
        float w2 = w - wStep;
        col2.Add(col, delta);
        col2.w = col.w + delta.w;
        out[0].m_c0 = col;
        out[0].m_c1 = col;
        out[1].m_c0 = col;
        out[0].m_c2 = col2;
        out[1].m_c2 = col2;
        out[1].m_c1 = col2;
        side.Scale(axis, w);
        t.Add(prev, side);
        out[0].m_p0 = t;
        t.Sub(prev, side);
        out[0].m_p1 = t;
        out[1].m_p0 = t;
        side.Scale(axis, w2);
        t.Add(cur, side);
        out[0].m_p2 = t;
        out[1].m_p2 = t;
        t.Sub(cur, side);
        out[1].m_p1 = t;
        out[0].m_1c = 0.0f;
        out[0].m_2c = 0.0f;
        out[0].m_40 = 1.0f;
        out[0].m_44 = 0.0f;
        out[0].m_48 = 0.0f;
        out[0].m_4c = 1.0f;
        out[1].m_1c = 1.0f;
        out[1].m_2c = 0.0f;
        out[1].m_40 = 1.0f;
        out[1].m_44 = 1.0f;
        out[1].m_48 = 0.0f;
        out[1].m_4c = 1.0f;
        out += 2;
        count += 2;
        w = w2;
        col = col2;
        prev = cur;
    }
    return count;
}

// FUNCTION: PMR 0x0048F390 // PSP: Thing_Lightning::Release_Internal()
void Thing_Lightning::Release_Internal()
{
    if (m_branch)
    {
        m_branch->Free();
        m_branch = 0;
    }
}

// FUNCTION: PMR 0x0048F3C0 // PSP: Thing_Lightning::Draw_Internal()
char Thing_Lightning::Draw_Internal()
{
    Singleton<Gfx::GFX_Base>::pSingleton->SetWorldMatrix(Matrix_Base::m_identity);
    if (m_target == 0)
        return false;
    Gfx::TriShaded* group = Singleton<Gfx::GFX_Base>::pSingleton->BeginGroup_TriShaded(m_script->m_texture, (Gfx::BlendMode)5);
    if (group == 0)
        return false;
    u32 view;
    for (view = 0; view < 5; view++)
        if (Singleton<Gfx::GFX_Base>::pSingleton->IsViewportEnabled((Gfx::ViewIndex)view))
            break;
    Vector axis;
    if (m_branch)
        axis.Sub(m_branch->m_points[m_branch->m_count], m_branch->m_points[0]);
    else
        axis.Sub(*m_target, *(Vector*)GetMatrix()->m[3]);
    axis.Normalize();
    Vector up;
    up = Singleton<Gfx::GFX_Base>::pSingleton->GetCameraPosition((Gfx::ViewIndex)view);
    if (m_branch)
        up -= m_branch->m_points[0];
    else
        up -= *(Vector*)GetMatrix()->m[3];
    up.Flatten(axis);
    up.Normalize();
    axis %= up;
    if (m_branch) {
        Singleton<Gfx::GFX_Base>::pSingleton->EndGroup(m_branch->Draw(group, axis));
        return true;
    }
    Script_Lightning* s = m_script;
    Singleton<Gfx::GFX_Base>::pSingleton->EndGroup(Branch::Draw(group, *(Vector*)GetMatrix()->m[3], *m_target, s->m_branchCount,
                                                                axis, *s->m_color0, *s->m_color1, s->m_width0 * 0.5f,
                                                                s->m_width1 * 0.5f, s->m_spread * 0.017453292f,
                                                                s->m_branchChance, true));
    return true;
}

// FUNCTION: PMR 0x0048F580 // PSP: static Thing_Lightning::AllocateBranch(unsigned int, const Color&, const Color&, float, float)
Thing_Lightning::Branch* Thing_Lightning::AllocateBranch(u32 count, const Color& color0, const Color& color1,
                                                         float width0, float width1)
{
    for (int i = 0; i < 64; i++) {
        if (mBranches[i].m_count <= 0) {
            mBranches[i].m_count = count;
            Branch* b = &mBranches[i];
            Color c0 = color0;
            b->m_color0 = c0;
            Color c1 = color1;
            b->m_color1 = c1;
            b->m_width0 = width0;
            b->m_width1 = width1;
            memset(b->m_children, 0, sizeof(b->m_children));
            return b;
        }
    }
    return 0;
}

// FUNCTION: PMR 0x0048F5F0 // PSP: Thing_Lightning::Branch::Generate(const Vector&, const Vector&, float, unsigned char, bool)
void Thing_Lightning::Branch::Generate(const Vector& from, const Vector& to, float spread, u8 chance, bool last)
{
    m_points[0] = from;
    float step = (m_width0 - m_width1) / m_count;
    float width = m_width0;
    Vector dcol((float)(m_color1.r - m_color0.r) * (1.0f / 255.0f), (float)(m_color1.g - m_color0.g) * (1.0f / 255.0f),
                (float)(m_color1.b - m_color0.b) * (1.0f / 255.0f), (float)(m_color1.a - m_color0.a) * (1.0f / 255.0f));
    dcol *= 1.0f / m_count;
    dcol.w /= m_count;
    Vector col;
    {
        Vector t;
        m_color0.ToVector(t);
        col = t;
    }
    Matrix mat;
    for (int i = 0; i < m_count; i++)
    {
        if (last && i == m_count - 1)
        {
            m_points[i + 1] = to;
            return;
        }
        m_points[i + 1].Sub(to, m_points[i]);
        mat(RandomDirVar(0.0f, spread), RandomDirVar(0.0f, spread), RandomDirVar(0.0f, spread));
        m_points[i + 1].TransformOrientation(mat);
        if (RandomAdd_s32(0, 100) < chance)
        {
            float f = RandomAdd(0.25f, 0.5f);
            int n = FloatToInt((float)(m_count - i) * f);
            if (n)
            {
                Vector v;
                v.Scale(m_points[i + 1], f);
                float rx = RandomAdd_s32(0, 2) ? -spread : spread;
                float ry = RandomAdd_s32(0, 2) ? -spread : spread;
                float rz = RandomAdd_s32(0, 2) ? -spread : spread;
                mat(rz, ry, rx);
                v.TransformOrientation(mat);
                v += m_points[i];
                Color c;
                c = col;
                Branch* b = AllocateBranch(n, c, m_color1, width, 0.0f);
                m_children[i] = b;
                if (b)
                    b->Generate(m_points[i], v, spread, chance, false);
            }
        }
        m_points[i + 1] *= 1.0f / (m_count - i);
        m_points[i + 1] += m_points[i];
        width -= step;
        col += dcol;
        col.w += dcol.w;
    }
}

// FUNCTION: PMR 0x0048F960 // PSP: Thing_Lightning::Init_Internal(void*)
char Thing_Lightning::Init_Internal(void* data)
{
    Init_Lightning* init = (Init_Lightning*)data;
    m_script = init->m_script;
    static bool initialized;
    if (!initialized)
    {
        memset(mBranches, 0, sizeof(mBranches));
        initialized = true;
    }
    if (mDefaultTexture == 0xFFFF && Gfx::GFX_Base::m_pTextureManager)
    {
        Singleton<Gfx::GFX_Base>::pSingleton->ProcessTexture(defaultTextureHeader);
        mDefaultTexture = Singleton<Gfx::GFX_Base>::pSingleton->LoadTexture(defaultTextureHeader);
    }
    if (m_script->m_texture == 0 || m_script->m_texture == 0xFFFF)
        m_script->m_texture = mDefaultTexture;
    m_regenerateTimer = 0;
    m_targetTimer = 0;
    m_target = 0;
    m_branch = 0;
    if (m_script->m_regenerateTime > 0)
        m_branch = AllocateBranch(m_script->m_branchCount, *m_script->m_color0, *m_script->m_color1,
                                  m_script->m_width0 * 0.5f, m_script->m_width1 * 0.5f);
    m_rotation = init->m_rotation;
    Matrix* matrix = GetMatrix();
    matrix->FromQuaternion_(m_rotation, 1.0f);
    Vector* pos = (Vector*)GetMatrix()->m[3];
    *pos = init->m_position;
    m_pThingManager->AddToDOM(this);
    m_thingFlags |= 0x1000;
    if (m_script->m_mode == 1)
        m_lifeTimer = m_script->m_lifeTime;
    return true;
}

// FUNCTION: PMR 0x0048FAB0 // PSP: Thing_Lightning::GetTargetEndPos()
void Thing_Lightning::GetTargetEndPos()
{
    Script_LightningTarget* def = m_script->m_target;
    ThingTargetData data = {};
    data.m_pPos = (Vector*)GetMatrix()->m[3];
    data.m_pThing = this;
    ThingTarget target;
    m_target = m_pThingManager->AcquireTarget(&data, def->m_selection, &target) ? target.m_pPos : 0;
    m_targetTimer = def->m_retargetTime;
}

// FUNCTION: PMR 0x0048FB50 // PSP: Thing_Lightning::Move_Internal(char)
void Thing_Lightning::Move_Internal(char a)
{
    if (!a)
    {
        Script_Lightning* s = m_script;
        if (s->m_mode == 1)
        {
            m_lifeTimer -= g_iDeltaTimeMS;
            if (m_lifeTimer < 0)
            {
                Release();
                return;
            }
        }
        if (s->m_targetMode == 1)
        {
            m_targetTimer -= g_iDeltaTimeMS;
            if (m_targetTimer <= 0)
                GetTargetEndPos();
        }
        m_regenerateTimer -= g_iDeltaTimeMS;
        if (m_regenerateTimer <= 0)
        {
            if (m_script->m_targetMode == 0)
                GetDirectionalEndPos();
            if (m_branch)
            {
                m_branch->FreeChildren();
                if (m_target)
                    m_branch->Generate(*(Vector*)GetMatrix()->m[3], *m_target, m_script->m_spread * 0.017453292f,
                                       m_script->m_branchChance, true);
            }
            m_regenerateTimer = m_script->m_regenerateTime;
        }
        if (m_target)
            SetRadius(((Vector*)GetMatrix()->m[3])->Distance(*m_target));
    }
}
