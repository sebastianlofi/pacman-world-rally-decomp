#include "pmr/types.h"
#include "pmr/TimeHandler.h"
#include "pmr/Singleton.h"
#include "pmr/Process_Base.h"
#include "pmr/GFX_Base.h"
#include "PMR/agents/d2c_things.h"
#include "pmr/TypeRegistrationObject.h"
#if defined(__LP64__) || defined(_WIN64)
#include "pmr/PackOwnership.h"
#endif

class DynamicObjectManager_Process : public Process_Base
{
public:
    virtual u32 AddObjectRadius(u32 type, void* data, const Vector* pos, const Vector* center, float radius);
    virtual void MoveObject(u32 id, const Vector* pos);
};

struct Script_ColorKey_ARRAY { u32 m_count; void* m_keys; };
void ExtractColorKey(Script_ColorKey_ARRAY* keys, ColorFrame* out, float t);

// The tracer script.
class Script_Tracer
{
public:
    u8 m_type;
    u8 m_maxCount;
    u8 m_blendMode;
    u8 m_axis;
    int m_lifetime;
    u32 m_frameCount;
    u32* m_frames;
    u8 pad10[0x14 - 0x10];
    float m_u;
    float m_length;
    float m_growth;
    Script_ColorKey_ARRAY m_start;
    Script_ColorKey_ARRAY m_end;
    float m_width;
    float m_endWidth;
};

// Init_Internal's data.
struct Tracer_InitData
{
    u8 pad0[0x10];
    Vector m_pos;
    u8 pad20[0x40 - 0x20];
    Script_Tracer* m_script;
};

// DYNINIT: PMR 0x004F7020
TypeRegistrationObject Thing_Tracer::m_TypeID(1, "Thing_Trace");

// FUNCTION: PMR 0x0048DDD0 // PSP: Thing_Tracer::Init_Internal(void*)
char Thing_Tracer::Init_Internal(void* data)
{
    Tracer_InitData* d = (Tracer_InitData*)data;
    m_script = d->m_script;
    *(Vector*)GetMatrix()->m[3] = d->m_pos;
    m_tail = m_nodes;
    m_head = m_nodes;
    m_count = 0;
    m_frame = 0xFFFF;
    m_maxCount = m_script->m_maxCount;
    m_steps = m_maxCount - 2.0f;
    for (int i = 0; i < m_maxCount - 1; i++)
    {
        m_nodes[i].m_next = &m_nodes[i + 1];
        m_nodes[i].m_edge0.w = 1.0f;
        m_nodes[i].m_edge1.w = 1.0f;
        m_nodes[i].m_width = 1.0f;
    }
    m_nodes[m_maxCount - 1].m_next = m_nodes;
    Script_Tracer* script = m_script;
    if (script->m_frameCount > 0)
        m_frame = *(u16*)script->m_frames;
    else
        m_frame = 0xFFFF;
    m_blendMode = script->m_blendMode;
    m_widthStep = script->m_length / m_steps * -1.0f;
    m_time = 0;
    m_frameTime = 0;
    m_width = 0.0f;
    switch (script->m_type)
    {
    case 1:
        m_life = script->m_lifetime;
        break;
    }
    m_noExpire = 0;
    m_frozen = 0;
    SetRadius(100.0f);
    m_pThingManager->AddToDOM(this);
    return true;
}

// FUNCTION: PMR 0x0048DF20 // PSP: Thing_Tracer::Release_Internal()
void Thing_Tracer::Release_Internal()
{
    m_script = 0;
}

// FUNCTION: PMR 0x0048DF30 // PSP: Thing_Tracer::SetExtents(const Vector&, const Vector&)
void Thing_Tracer::SetExtents(const Vector& from, const Vector& to)
{
    m_frozen = 0;
    if (m_script)
    {
        Vector dir;
        dir.Sub(to, from);
        float len = dir.Magnitude();
        dir.Normalize();
        m_noExpire = 1;
        float step = len / (m_maxCount - 2);
        *(Vector*)GetMatrix()->m[3] = from;
        for (u8 i = 0; i < m_maxCount - 2; i++)
        {
            Move_Internal(0);
            ((Vector*)GetMatrix()->m[3])->ScaleAdd(dir, step);
        }
        m_noExpire = 0;
    }
    if (m_pThingManager->GetThingTypeData(0x129BAA2D)->m_domMask)
    {
        DynamicObjectManager_Process* dom = m_pThingManager->m_pDynamicObjectManager;
        dom->MoveObject(m_domId, (Vector*)GetMatrix()->m[3]);
    }
    m_frozen = 1;
}

struct TracerVector3
{
    float x, y, z;
    TracerVector3& operator=(const TracerVector3& o) { x = o.x; y = o.y; z = o.z; return *this; }
};
namespace Gfx {
struct TriShaded
{
    TracerColor m_c0, m_c1, m_c2;
    u32 m_C;
    TracerVector3 m_p0; float m_1C;
    TracerVector3 m_p1; float m_2C;
    TracerVector3 m_p2; float m_3C;
    float m_40, m_44, m_48, m_4C;
};
}

// FUNCTION: PMR 0x0048E040 // PSP: Thing_Tracer::Draw_Internal()
char Thing_Tracer::Draw_Internal()
{
    if (m_count > 1)
    {
        TracerNode* node = m_tail;
        u32 tris = 0;
        Gfx::TriShaded* t = Singleton<Gfx::GFX_Base>::pSingleton->BeginGroup_TriShaded(m_frame, (Gfx::BlendMode)m_blendMode);
        if (!t)
            return false;
        for (int i = 0; i < (m_count == m_maxCount ? m_count - 2 : m_count - 1); i++)
        {
            t->m_c0 = node->m_color;
            t->m_p0 = (const TracerVector3&)node->m_edge0;
            t->m_1C = 0.0f;
            t->m_2C = node->m_width;
            t->m_c1 = node->m_color;
            t->m_p1 = (const TracerVector3&)node->m_edge1;
            t->m_40 = m_script->m_u;
            t->m_44 = node->m_width;
            t->m_c2 = node->m_next->m_color;
            t->m_p2 = (const TracerVector3&)node->m_next->m_edge1;
            t->m_48 = m_script->m_u;
            t->m_4C = node->m_next->m_width;
            t++;
            t->m_c0 = node->m_next->m_color;
            t->m_p0 = (const TracerVector3&)node->m_next->m_edge0;
            t->m_1C = 0.0f;
            t->m_2C = node->m_next->m_width;
            t->m_c2 = node->m_next->m_color;
            t->m_p2 = (const TracerVector3&)node->m_next->m_edge1;
            t->m_48 = m_script->m_u;
            t->m_4C = node->m_next->m_width;
            t->m_c1 = node->m_color;
            t->m_p1 = (const TracerVector3&)node->m_edge0;
            tris += 2;
            t->m_40 = 0.0f;
            t->m_44 = node->m_width;
            node = node->m_next;
            t++;
        }
        Singleton<Gfx::GFX_Base>::pSingleton->EndGroup(tris);
    }
    switch (m_script->m_type)
    {
    case 1:
        if (m_life < 0)
            Release();
        break;
    }
    return true;
}

// FUNCTION: PMR 0x0048E220 // STANDIN: emitted through a dead if (0) reference in Thing_Tracer::InvalidateRange; name unknown
static int Clamp_s32(int v, int lo, int hi)
{
    if (v >= hi)
        return hi;
    if (v <= lo)
        return lo;
    return v;
}

#if defined(_WIN64)
void Thing_Tracer::InvalidateRange(long long a, long long b)
#else
// FUNCTION: PMR 0x0048E200 // PSP: Thing_Tracer::InvalidateRange(long, long)
void Thing_Tracer::InvalidateRange(long a, long b)
#endif
{
    if (0)
        Clamp_s32(0, 0, 0);
#if defined(__LP64__) || defined(_WIN64)
    if (DataPack_RangeHas64(a, b, m_script))
#else
    if ((long)m_script >= a && (long)m_script < b)
#endif
        Release();
}

struct Tracer_ColorFrame : public ColorFrame { Tracer_ColorFrame() { m_dirty = 1; } };

static inline u8 ClampColor(int c)
{
    if (c >= 0xFF)
        c = 0xFF;
    else if (c <= 0)
        c = 0;
    return (u8)c;
}

// FUNCTION: PMR 0x0048E230 // PSP: Thing_Tracer::Move_Internal(char)
void Thing_Tracer::Move_Internal(char paused)
{
    if (paused)
        return;
    if (!m_frozen) {
        TracerNode* n = m_tail;
        for (int i = 0; i < m_count; i++) {
            n->m_edge0.x += n->m_vel0.x;
            n->m_edge0.y += n->m_vel0.y;
            n->m_edge0.z += n->m_vel0.z;
            n->m_edge1.x += n->m_vel1.x;
            n->m_edge1.y += n->m_vel1.y;
            n->m_edge1.z += n->m_vel1.z;
            n->m_width = n->m_width + m_widthStep;
            n->m_color.r = ClampColor(m_colorStep[0] + n->m_color.r);
            n->m_color.g = ClampColor(m_colorStep[1] + n->m_color.g);
            n->m_color.b = ClampColor(m_colorStep[2] + n->m_color.b);
            n->m_color.a = ClampColor(m_colorStep[3] + n->m_color.a);
            n = n->m_next;
        }
        switch (m_script->m_axis) {
        case 2:
            ((Vector&)m_head->m_edge0).ScaleAdd(*(Vector*)GetMatrix()->m[3], *(Vector*)GetMatrix()->m[2], m_script->m_width);
            ((Vector&)m_head->m_edge1).ScaleAdd(*(Vector*)GetMatrix()->m[3], *(Vector*)GetMatrix()->m[2], -m_script->m_width);
            m_head->m_vel0.Scale(*(Vector*)GetMatrix()->m[2], -((m_script->m_width - m_script->m_endWidth) / m_steps));
            m_head->m_vel1.Scale(*(Vector*)GetMatrix()->m[2], (m_script->m_width - m_script->m_endWidth) / m_steps);
            break;
        case 1:
            ((Vector&)m_head->m_edge0).ScaleAdd(*(Vector*)GetMatrix()->m[3], *(Vector*)GetMatrix()->m[1], m_script->m_width);
            ((Vector&)m_head->m_edge1).ScaleAdd(*(Vector*)GetMatrix()->m[3], *(Vector*)GetMatrix()->m[1], -m_script->m_width);
            m_head->m_vel0.Scale(*(Vector*)GetMatrix()->m[1], -((m_script->m_width - m_script->m_endWidth) / m_steps));
            m_head->m_vel1.Scale(*(Vector*)GetMatrix()->m[1], (m_script->m_width - m_script->m_endWidth) / m_steps);
            break;
        case 0:
            ((Vector&)m_head->m_edge0).ScaleAdd(*(Vector*)GetMatrix()->m[3], *(Vector*)GetMatrix()->m[0], m_script->m_width);
            ((Vector&)m_head->m_edge1).ScaleAdd(*(Vector*)GetMatrix()->m[3], *(Vector*)GetMatrix()->m[0], -m_script->m_width);
            m_head->m_vel0.Scale(*(Vector*)GetMatrix()->m[0], -((m_script->m_width - m_script->m_endWidth) / m_steps));
            m_head->m_vel1.Scale(*(Vector*)GetMatrix()->m[0], (m_script->m_width - m_script->m_endWidth) / m_steps);
            break;
        }
        m_head->m_width = m_width;
        m_width += g_fDeltaTimeSec * m_script->m_growth;
        Tracer_ColorFrame start;
        Tracer_ColorFrame end;
        ExtractColorKey(&m_script->m_start, &start, (float)m_time);
        ExtractColorKey(&m_script->m_end, &end, (float)m_time);
        m_time += g_iDeltaTimeMS;
        if (m_frame != 0xFFFF) {
            m_frameTime += g_iDeltaTimeMS;
            m_frameIndex = (u16)(m_frameTime >> 4);
            if (m_frameIndex >= m_script->m_frameCount) {
                m_frameTime = 0;
                m_frameIndex = 0;
            }
            m_frame = (u16)m_script->m_frames[m_frameIndex];
        }
        m_head->m_color.r = start.m_color.r;
        m_head->m_color.g = start.m_color.g;
        m_head->m_color.b = start.m_color.b;
        m_head->m_color.a = start.m_color.a;
        float inv = 1.0f / m_steps;
        m_colorStep[0] = (s8)((end.m_color.r - start.m_color.r) * inv);
        m_colorStep[1] = (s8)((end.m_color.g - start.m_color.g) * inv);
        m_colorStep[2] = (s8)((end.m_color.b - start.m_color.b) * inv);
        m_colorStep[3] = (s8)((end.m_color.a - start.m_color.a) * inv);
        m_head = m_head->m_next;
        if (m_head == m_tail)
            m_tail = m_tail->m_next;
        if (m_count < m_maxCount)
            m_count++;
    }
    if (!m_noExpire) {
        switch (m_script->m_type) {
        case 1:
            m_life -= g_iDeltaTimeMS;
            break;
        }
    }
}
