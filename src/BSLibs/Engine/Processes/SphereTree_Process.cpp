#include "pmr/types.h"
#include "pmr/Memory.h"
#include "pmr/Color.h"
#include "pmr/Vector.h"
#include "pmr/Set.h"
#include "pmr/GFX_Base.h"
#include "pmr/Process_Base.h"
#include "pmr/Singleton.h"
#include "pmr/TimeHandler.h"
#include <string.h>
#include <math.h>
#line 13 "C:\\Projects_PMR\\BSLibs\\Engine\\Processes\\SphereTree_Process.cpp"

class ProcessManager;
class Process_Serializer;
struct WGX_TileQuadrant;

bool SphereVsSphere(const Vector& c1, float r1, const Vector& c2, const float r2);
bool SegmentVsSphere(const Vector& center, float radius, const Vector& a, const Vector& b);
int FloatToInt(float f);

struct DOMEntryData
{
    u32 m_mask;
    void* m_pThing;
    const Vector* m_pVelocity;
};

class DynamicObjectManager_Process : public Process_Base
{
public:
    DynamicObjectManager_Process(const char* name);
    virtual ~DynamicObjectManager_Process();
    virtual void ProcessAdded(ProcessManager* mgr, Process_Base* p);
    virtual void Heartbeat(ProcessManager* mgr);
    virtual void Render(ProcessManager* mgr);
    virtual bool Shutdown(ProcessManager* mgr);
    virtual bool Startup(ProcessManager* mgr);
    virtual void ProcessRemoved(ProcessManager* mgr, Process_Base* p);
    virtual u32 AddObjectRadius(u32 type, void* data, const Vector* pos, const Vector* center, float radius) = 0;
    virtual void MoveObject(u32 id, const Vector* pos) = 0;
    virtual void SetRadius(u32 id, float radius) = 0;
    virtual void FreeObject(u32 id) = 0;
    virtual u32 GetObjectsWithinRadius(const Vector& sphere, u32 mask, DOMEntryData* out, u32 max) = 0;
    virtual u32 GetObjectsRadius(const Vector* from, const Vector* to, float radius, u32 mask, DOMEntryData* out, u32 max) = 0;
    virtual u32 GetObjectsSegment(const Vector& from, const Vector& to, u32 mask, DOMEntryData* out, u32 max) = 0;
    virtual u32 GetObjectsFrustum(u32 mask, DOMEntryData* out, u32 max) = 0;
    virtual void SetWorldBounds(const Vector& min, const Vector& max) {}
    bool Create(u32 n);
    void Destroy();
    u32 GetFreeDOMEntry();
    void FreeDOMEntry(u32 entry);
    u32 m_count;
    DOMEntryData* m_slots;
    u8 pad24[8];
};

class SphereTree_Process : public DynamicObjectManager_Process
{
public:
    class Sphere : public Vector
    {
    public:
        float m_radius;
        float m_radiusSq;
        float m_bindingDist;
        u32 m_flags;
        Sphere* m_parent;
        Sphere* m_next;
        Sphere* m_prev;
        union {
            Sphere* m_child;
            u32 m_entry;
        };
        using Vector::operator=;
        bool TestFlag(int bit) const { return ((m_flags >> bit) & 1) != 0; }
        void Init(const Vector& center, float radius);
        void ComputeBindingDistance();
        void Unlink();
        void Link(Sphere& parent);
    };
    class SphereFIFO
    {
    public:
        Sphere** m_data;
        u32 m_capacity;
        u32 m_count;
        void Create(u32 n);
        void Destroy();
        void Push(Sphere& s);
        Sphere* Pop();
        void Remove(const Sphere& s);
    };
    struct Query
    {
        u32 m_max;
        u32 m_count;
        u32 m_mask;
        DOMEntryData* m_out;
    };
    struct RangeQuery : public Query
    {
        const Vector* m_center;
        float m_radius;
        const Vector* m_vel;
    };
    struct SegmentQuery : public Query
    {
        const Vector* m_from;
        const Vector* m_to;
    };
    struct FrustumQuery : public Query
    {
    };

    SphereTree_Process();
    virtual ~SphereTree_Process();
    virtual void Heartbeat(ProcessManager* mgr);
    virtual u32 AddObjectRadius(u32 type, void* data, const Vector* pos, const Vector* center, float radius);
    virtual void MoveObject(u32 id, const Vector* pos);
    virtual void SetRadius(u32 id, float radius);
    virtual void FreeObject(u32 id);
    virtual u32 GetObjectsWithinRadius(const Vector& sphere, u32 mask, DOMEntryData* out, u32 max);
    virtual u32 GetObjectsRadius(const Vector* from, const Vector* to, float radius, u32 mask, DOMEntryData* out, u32 max);
    virtual u32 GetObjectsSegment(const Vector& from, const Vector& to, u32 mask, DOMEntryData* out, u32 max);
    virtual u32 GetObjectsFrustum(u32 mask, DOMEntryData* out, u32 max);
    bool Create(u32 count, u32 maxRadius, u32 minRadius);
    void Destroy();
    u32 GetFreeSphere();
    void RemoveSphere(Sphere& s);
    void AddIntegrate(Sphere& s);
    void AddRecompute(Sphere& s);
    void SetPosition(Sphere& s, const Vector& pos);
    void SetRadius(Sphere& s, float radius);
    void Recompute(Sphere& s);
    void Integrate(Sphere& s);
    u32 AddSphere(const Vector& center, float radius);
    void GetObjects(Query& q, DOMEntryData* out, const Sphere& parent) const;
    void RangeTest(RangeQuery& q, const Sphere& parent) const;
    void SegmentTest(SegmentQuery& q, const Vector& center, float radius, const Sphere& parent) const;
    void GetObjectsFrustumInside(FrustumQuery& q, const Sphere& parent) const;
    void FrustumTest(FrustumQuery& q, const Sphere& parent) const;
    void DrawSphere(Sphere& s) const;

    Sphere* m_spheres;
    Sphere* m_root;
    SphereFIFO m_integrate;
    SphereFIFO m_recompute;
    u32 m_capacity;
    u32 m_maxRadius;
    u32 m_minRadius;
    u32 m_58;
};

// FUNCTION: PMR 0x00468700 // PSP: SphereTree_Process::SphereFIFO::Create(unsigned int)
void SphereTree_Process::SphereFIFO::Create(u32 n)
{
    m_capacity = n;
    m_data = (Sphere**)sbi::Memory::Allocate(m_capacity * sizeof(Sphere*), __FILE__, 0xE, 0x20);
    m_count = 0;
}

// FUNCTION: PMR 0x00468730 // PSP: SphereTree_Process::SphereFIFO::Destroy()
void SphereTree_Process::SphereFIFO::Destroy()
{
    if (m_capacity) {
        sbi::Memory::Deallocate(m_data);
        m_capacity = 0;
        m_count = 0;
    }
}

// FUNCTION: PMR 0x00468760 // PSP: SphereTree_Process::SphereFIFO::Push(SphereTree_Process::Sphere&)
void SphereTree_Process::SphereFIFO::Push(Sphere& s)
{
    memmove(m_data + 1, m_data, m_count * sizeof(Sphere*));
    m_data[0] = &s;
    m_count++;
}

// FUNCTION: PMR 0x00468790 // PSP: SphereTree_Process::SphereFIFO::Pop()
SphereTree_Process::Sphere* SphereTree_Process::SphereFIFO::Pop()
{
    m_count--;
    return m_data[m_count];
}

// FUNCTION: PMR 0x004687A0 // PSP: SphereTree_Process::SphereFIFO::Remove(const SphereTree_Process::Sphere&)
void SphereTree_Process::SphereFIFO::Remove(const Sphere& s)
{
    for (u32 i = 0; i < m_count; i++) {
        if (m_data[i] == &s) {
            m_count--;
            memmove(&m_data[i], &m_data[i + 1], (m_count - i) * sizeof(Sphere*));
            return;
        }
    }
}

// FUNCTION: PMR 0x004687F0 // PSP: SphereTree_Process::SphereTree_Process()
// FUNCTION: PMR 0x00469B70 sym=??_GSphereTree_Process@@UAEPAXI@Z
SphereTree_Process::SphereTree_Process()
    : DynamicObjectManager_Process("DOM Sphere Tree"), m_spheres(0), m_root(0), m_capacity(0), m_maxRadius(-1),
      m_minRadius(-1), m_58(0)
{
}

// FUNCTION: PMR 0x00468820 // PSP: SphereTree_Process::AddIntegrate(SphereTree_Process::Sphere&)
void SphereTree_Process::AddIntegrate(Sphere& s)
{
    if (!s.TestFlag(3)) {
        s.m_flags |= 8;
        m_integrate.Push(s);
    }
}

// FUNCTION: PMR 0x00468860 // PSP: SphereTree_Process::GetFreeSphere()
u32 SphereTree_Process::GetFreeSphere()
{
    u32 start = m_58;
    while (m_spheres[m_58].m_flags) {
        if (++m_58 == m_capacity)
            m_58 = 0;
        if (m_58 == start)
            break;
    }
    return m_58;
}

// FUNCTION: PMR 0x004688C0 // PSP: SphereTree_Process::Sphere::ComputeBindingDistance()
void SphereTree_Process::Sphere::ComputeBindingDistance()
{
    float d = m_parent->m_radius - m_radius;
    m_bindingDist = d;
    if (d <= 0.0f)
        m_bindingDist = 0.0f;
    else
        m_bindingDist = d * d;
}

// FUNCTION: PMR 0x004688F0 // PSP: SphereTree_Process::Sphere::Link(SphereTree_Process::Sphere&)
void SphereTree_Process::Sphere::Link(Sphere& parent)
{
    m_parent = &parent;
    m_next = parent.m_child;
    m_prev = 0;
    parent.m_child = this;
    if (m_next)
        m_next->m_prev = this;
    ComputeBindingDistance();
}

// FUNCTION: PMR 0x00468940 // PSP: SphereTree_Process::Sphere::Unlink()
void SphereTree_Process::Sphere::Unlink()
{
    if (m_next)
        m_next->m_prev = m_prev;
    if (m_parent->m_child == this)
        m_parent->m_child = m_next;
    else
        m_prev->m_next = m_next;
    m_parent = 0;
    m_next = 0;
    m_prev = 0;
}

// FUNCTION: PMR 0x00468980 // PSP: SphereTree_Process::RemoveSphere(SphereTree_Process::Sphere&)
void SphereTree_Process::RemoveSphere(Sphere& s)
{
    if (s.TestFlag(2))
        m_recompute.Remove(s);
    if (s.TestFlag(3))
        m_integrate.Remove(s);
    s.Unlink();
    s.m_flags = 0;
}

// FUNCTION: PMR 0x00468A00 // PSP: SphereTree_Process::GetObjects(SphereTree_Process::Query&, DOMEntryData*, const SphereTree_Process::Sphere&) const
void SphereTree_Process::GetObjects(Query& q, DOMEntryData* out, const Sphere& parent) const
{
    for (Sphere* s = parent.m_child; s; s = s->m_next) {
        if (q.m_count >= q.m_max)
            return;
        if (s->TestFlag(1)) {
            GetObjects(q, out, *s);
        } else {
            DOMEntryData* e = &m_slots[s->m_entry];
            if (e->m_mask & q.m_mask) {
                out[q.m_count] = *e;
                q.m_count++;
            }
        }
    }
}

// FUNCTION: PMR 0x00468A80 // PSP: SphereTree_Process::RangeTest(SphereTree_Process::RangeQuery&, const SphereTree_Process::Sphere&) const
void SphereTree_Process::RangeTest(RangeQuery& q, const Sphere& parent) const
{
    for (Sphere* s = parent.m_child; s; s = s->m_next) {
        if (q.m_count >= q.m_max)
            return;
        if (s->TestFlag(1)) {
            float d = s->DistanceSquared(*q.m_center);
            float r = s->m_radius + q.m_radius;
            if (d <= r * r) {
                float inner = q.m_radius - s->m_radius;
                if (inner >= 0.0f && d < inner * inner)
                    GetObjects(q, q.m_out, *s);
                else
                    RangeTest(q, *s);
            }
        } else if (m_slots[s->m_entry].m_mask & q.m_mask) {
            DOMEntryData* e = &m_slots[s->m_entry];
            float grow = 0.0f;
            if (e->m_pVelocity && q.m_vel) {
                float speed = e->m_pVelocity->MagnitudeSquared() + q.m_vel->MagnitudeSquared();
                grow = g_fDeltaTimeSec * g_fDeltaTimeSec * speed;
            }

            float d = q.m_center->DistanceSquared(*s);
            float r = sqrtf(grow) + s->m_radius + q.m_radius;
            if (d <= r * r) {
                q.m_out[q.m_count] = m_slots[s->m_entry];
                q.m_count++;
            }
        }
    }
}

// FUNCTION: PMR 0x00468BF0 // PSP: SphereTree_Process::SegmentTest(SphereTree_Process::SegmentQuery&, const Vector&, float, const SphereTree_Process::Sphere&) const
void SphereTree_Process::SegmentTest(SegmentQuery& q, const Vector& center, float radius, const Sphere& parent) const
{
    for (Sphere* s = parent.m_child; s; s = s->m_next) {
        if (q.m_count >= q.m_max)
            return;
        if (s->TestFlag(1)) {
            if (SphereVsSphere(*s, s->m_radius, center, radius) && SegmentVsSphere(*s, s->m_radius, *q.m_from, *q.m_to))
                SegmentTest(q, center, radius, *s);
        } else if (m_slots[s->m_entry].m_mask & q.m_mask) {
            if (SphereVsSphere(*s, s->m_radius, center, radius) && SegmentVsSphere(*s, s->m_radius, *q.m_from, *q.m_to)) {
                q.m_out[q.m_count] = m_slots[s->m_entry];
                q.m_count++;
            }
        }
    }
}

// FUNCTION: PMR 0x00468CF0 // PSP: SphereTree_Process::GetObjectsFrustumInside(SphereTree_Process::FrustumQuery&, const SphereTree_Process::Sphere&) const
void SphereTree_Process::GetObjectsFrustumInside(FrustumQuery& q, const Sphere& parent) const
{
    for (Sphere* s = parent.m_child; s; s = s->m_next) {
        if (q.m_count >= q.m_max)
            return;
        if (s->TestFlag(1)) {
            GetObjectsFrustumInside(q, *s);
        } else if (m_slots[s->m_entry].m_mask & q.m_mask) {
            q.m_out[q.m_count].m_mask = m_slots[s->m_entry].m_mask;
            q.m_out[q.m_count].m_pThing = m_slots[s->m_entry].m_pThing;
            q.m_count++;
        }
    }
}

// FUNCTION: PMR 0x00468D80 // PSP: SphereTree_Process::GetObjectsRadius(const Vector*, const Vector*, float, unsigned int, DOMEntryData*, unsigned int)
u32 SphereTree_Process::GetObjectsRadius(const Vector* from, const Vector* to, float radius, u32 mask, DOMEntryData* out, u32 max)
{
    RangeQuery q;
    q.m_center = from;
    q.m_radius = radius;
    q.m_mask = mask;
    q.m_out = out;
    q.m_max = max;
    q.m_vel = to;
    q.m_count = 0;
    RangeTest(q, *m_root);
    return q.m_count;
}

// FUNCTION: PMR 0x00468DE0 // PSP: SphereTree_Process::Destroy()
void SphereTree_Process::Destroy()
{
    DynamicObjectManager_Process::Destroy();
    if (m_spheres) {
        sbi::Memory::Deallocate(m_spheres);
        m_spheres = 0;
    }
    m_capacity = 0;
    m_root = 0;
    m_integrate.Destroy();
    m_recompute.Destroy();
}

// FUNCTION: PMR 0x00468E40 // PSP: SphereTree_Process::~SphereTree_Process()
SphereTree_Process::~SphereTree_Process()
{
    Destroy();
}

// FUNCTION: PMR 0x00468E90 // PSP: SphereTree_Process::AddRecompute(SphereTree_Process::Sphere&)
void SphereTree_Process::AddRecompute(Sphere& s)
{
    if (&s == m_root)
        return;
    Sphere* child = s.m_child;
    Sphere* parent;
    if (!child) {
        parent = s.m_parent;
        RemoveSphere(s);
    } else if (!child->m_next) {
        parent = s.m_parent;
        child->Unlink();
        child->Link(*parent);
        AddIntegrate(*child);
        RemoveSphere(s);
    } else {
        if (!s.TestFlag(2)) {
            s.m_flags |= 4;
            m_recompute.Push(s);
        }
        return;
    }
    AddRecompute(*parent);
}

// FUNCTION: PMR 0x00468F00 // PSP: SphereTree_Process::SetPosition(SphereTree_Process::Sphere&, const Vector&)
void SphereTree_Process::SetPosition(Sphere& s, const Vector& pos)
{
    if (!(s == pos)) {
        s = pos;
        if (s.DistanceSquared(*s.m_parent) >= s.m_bindingDist) {
            Sphere* parent = s.m_parent;
            s.Unlink();
            s.Link(*m_root);
            AddRecompute(*parent);
            AddIntegrate(s);
        }
    }
}

// FUNCTION: PMR 0x00468F70 // PSP: SphereTree_Process::SetRadius(SphereTree_Process::Sphere&, float)
void SphereTree_Process::SetRadius(Sphere& s, float radius)
{
    if (s.m_radius != radius) {
        s.m_radius = radius;
        s.ComputeBindingDistance();
        if (s.DistanceSquared(*s.m_parent) >= s.m_bindingDist) {
            Sphere* parent = s.m_parent;
            s.Unlink();
            s.Link(*m_root);
            AddRecompute(*parent);
            AddIntegrate(s);
        }
    }
}

// FUNCTION: PMR 0x00469000 // PSP: SphereTree_Process::Sphere::Init(const Vector&, float)
void SphereTree_Process::Sphere::Init(const Vector& center, float radius)
{
    *this = center;
    m_radius = radius;
    m_radiusSq = radius * radius;
    m_bindingDist = -1.0f;
    m_flags = 1;
    m_parent = 0;
    m_next = 0;
    m_prev = 0;
    m_child = 0;
}

// FUNCTION: PMR 0x00469040 // PSP: SphereTree_Process::Recompute(SphereTree_Process::Sphere&)
void SphereTree_Process::Recompute(Sphere& s)
{

    if (&s == m_root)
        return;
    if (!s.m_child) {
        Sphere* parent = s.m_parent;
        RemoveSphere(s);
        Recompute(*parent);
        return;
    }
    if (!s.m_child->m_next) {
        Sphere* child = s.m_child;
        Sphere* parent = s.m_parent;
        child->Unlink();
        child->Link(*parent);
        RemoveSphere(s);
        Recompute(*parent);
        return;
    }
    Vector centre;
    Sphere* c = s.m_child;
    u32 count = 0;
    centre(0.0f, 0.0f, 0.0f, 1.0f);
    for (; c; c = c->m_next) {
        centre += *c;
        count++;
    }
    centre *= 1.0f / count;
    c = s.m_child;
    while (c) {
        if (c->DistanceSquared(centre) >= c->m_bindingDist)
            break;
        c = c->m_next;
    }
    if (!c)
        SetPosition(s, centre);
}

// FUNCTION: PMR 0x00469130 // PSP: SphereTree_Process::Integrate(SphereTree_Process::Sphere&)
void SphereTree_Process::Integrate(Sphere& s)
{
    Sphere* parent = s.m_parent;
    if (parent->m_radius == (float)m_minRadius)
        return;
    Sphere* c = parent->m_child;
    Sphere* inside = 0;
    float insideDist = 1e9f;
    Sphere* fit = 0;
    float fitDist = 1e9f;
    Sphere* nearest = 0;
    float nearestDist = 1e9f;
    float r;
    if (!c)
        return;
    do {
        if (c != &s) {
            float d = s.DistanceSquared(*c);
            if (inside && c->TestFlag(1)) {
                if (d < insideDist && sqrtf(d) + s.m_radius <= c->m_radius) {
                    insideDist = d;
                    inside = c;
                }
            } else {
                if (d < nearestDist) {
                    nearestDist = d;
                    nearest = c;
                }
                if (c->TestFlag(1)) {
                    r = sqrtf(d) + s.m_radius - c->m_radius;
                    if (r < fitDist) {
                        if (r < 0.0f) {
                            insideDist = d;
                            inside = c;
                        } else if (r < c->m_radius + c->m_radius) {
                            fitDist = r;
                            fit = c;
                        }
                    }
                }
            }
        }
        c = c->m_next;
    } while (c);
    if (inside) {
        s.Unlink();
        s.Link(*inside);
        Recompute(*inside);
        if (parent->m_flags)
            Recompute(*parent);
        Integrate(s);
        return;
    }
    if (fit) {
        Vector centre;
        Sphere* c = fit->m_child;
        u32 count = 1;
        centre = s;
        for (; c; c = c->m_next) {
            centre += *c;
            count++;
        }
        centre *= 1.0f / count;
        if (s.Distance(centre) + s.m_radius < fit->m_radius) {
            c = fit->m_child;
            while (c) {
                if (c->DistanceSquared(centre) >= c->m_bindingDist)
                    break;
                c = c->m_next;
            }
            if (!c) {
                SetPosition(*fit, centre);
                s.Unlink();
                s.Link(*fit);
                Integrate(s);
                return;
            }
        }
    }
    if (nearest) {
        float half = sqrtf(nearestDist) * 0.5f;
        r = (s.m_radius > nearest->m_radius ? s.m_radius : nearest->m_radius) + half;
        float rad = (float)m_minRadius;
        bool found = false;
        while (!found) {
            if (rad >= parent->m_radius)
                return;
            if (rad > (float)m_maxRadius)
                return;
            if (rad <= r)
                rad *= 4.0f;
            else
                found = true;
        }
        Vector centre;
        centre.Add(s, *nearest);
        centre *= 0.5f;
        float d = centre.Distance(*parent);
        if (!(rad + d > parent->m_radius)) {
            Sphere* old = parent;
            parent = &m_spheres[GetFreeSphere()];
            parent->Init(centre, rad);
            parent->m_flags |= 2;
            parent->Link(*old);
            s.Unlink();
            nearest->Unlink();
            s.Link(*parent);
            nearest->Link(*parent);
            Recompute(*old);
            Integrate(*parent);
        }
    }
}

// FUNCTION: PMR 0x00469510 // PSP: SphereTree_Process::FrustumTest(SphereTree_Process::FrustumQuery&, const SphereTree_Process::Sphere&) const
void SphereTree_Process::FrustumTest(FrustumQuery& q, const Sphere& parent) const
{
    for (Sphere* s = parent.m_child; s; s = s->m_next) {
        if (q.m_count >= q.m_max)
            return;
        if (s->TestFlag(1)) {
            Set<Gfx::ViewIndex> views = Singleton<Gfx::GFX_Base>::pSingleton->FrustumSphereTestAll(*s, s->m_radius);
            if (views.m_bits == Singleton<Gfx::GFX_Base>::pSingleton->GetViewportStates().m_bits)
                GetObjectsFrustumInside(q, *s);
            else if (views.m_bits)
                FrustumTest(q, parent);
        } else if (m_slots[s->m_entry].m_mask & q.m_mask) {
            if (Singleton<Gfx::GFX_Base>::pSingleton->FrustumSphereTestAll(*s, s->m_radius).m_bits != 0) {
                q.m_out[q.m_count].m_mask = m_slots[s->m_entry].m_mask;
                q.m_out[q.m_count].m_pThing = m_slots[s->m_entry].m_pThing;
                q.m_count++;
            }
        }
    }
}

// FUNCTION: PMR 0x00469610 // PSP: SphereTree_Process::DrawSphere(SphereTree_Process::Sphere&) const
void SphereTree_Process::DrawSphere(Sphere& s) const
{
    if (s.TestFlag(1)) {
        for (Sphere* c = s.m_child; c; c = c->m_next)
            DrawSphere(*c);
    }
    if (&s != m_root) {
        Color col;
        if (s.TestFlag(1)) {
            float f = s.m_radius / (float)m_minRadius;
            col.r = (u8)(f * 255.0f);
            col.g = 0;
            col.b = (u8)((1.0f - f) * 255.0f);
        } else {
            col.r = 0;
            col.g = 0xFF;
            col.b = 0;
        }
        col.a = 0x20;
        Singleton<Gfx::GFX_Base>::pSingleton->DrawSphere(s, s.m_radius, col, 0);
    }
}

// FUNCTION: PMR 0x004696D0 // PSP: SphereTree_Process::MoveObject(unsigned int, const Vector*)
void SphereTree_Process::MoveObject(u32 id, const Vector* pos)
{
    SetPosition(m_spheres[id], *pos);
}

// FUNCTION: PMR 0x004696F0 // PSP: SphereTree_Process::SetRadius(unsigned int, float)
void SphereTree_Process::SetRadius(u32 id, float radius)
{
    SetRadius(m_spheres[id], radius);
}

// FUNCTION: PMR 0x00469710 // PSP: SphereTree_Process::FreeObject(unsigned int)
void SphereTree_Process::FreeObject(u32 id)
{
    Sphere* parent = m_spheres[id].m_parent;
    RemoveSphere(m_spheres[id]);
    AddRecompute(*parent);
    FreeDOMEntry(m_spheres[id].m_entry);
}

// FUNCTION: PMR 0x00469750 // PSP: SphereTree_Process::GetObjectsWithinRadius(const Sphere&, unsigned int, DOMEntryData*, unsigned int)
u32 SphereTree_Process::GetObjectsWithinRadius(const Vector& sphere, u32 mask, DOMEntryData* out, u32 max)
{
    RangeQuery q;
    q.m_center = &sphere;
    q.m_radius = sphere.w;
    q.m_mask = mask;
    q.m_out = out;
    q.m_count = 0;
    q.m_vel = 0;
    q.m_max = max;
    RangeTest(q, *m_root);
    return q.m_count;
}

// FUNCTION: PMR 0x004697A0 // PSP: SphereTree_Process::GetObjectsSegment(const Vector&, const Vector&, unsigned int, DOMEntryData*, unsigned int)
u32 SphereTree_Process::GetObjectsSegment(const Vector& from, const Vector& to, u32 mask, DOMEntryData* out, u32 max)
{
    SegmentQuery q;
    q.m_from = &from;
    q.m_to = &to;
    q.m_mask = mask;
    q.m_out = out;
    q.m_max = max;
    q.m_count = 0;
    Vector center;
    center.Sub(to, from);
    center *= 0.5f;
    float radius = center.Magnitude();
    center += from;
    SegmentTest(q, center, radius, *m_root);
    return q.m_count;
}

// FUNCTION: PMR 0x00469830 // PSP: SphereTree_Process::GetObjectsFrustum(unsigned int, DOMEntryData*, unsigned int)
u32 SphereTree_Process::GetObjectsFrustum(u32 mask, DOMEntryData* out, u32 max)
{
    if (!m_active)
        return 0;
    FrustumQuery q;
    q.m_mask = mask;
    q.m_out = out;
    q.m_max = max;
    q.m_count = 0;
    FrustumTest(q, *m_root);
    return q.m_count;
}

// FUNCTION: PMR 0x00469880 // PSP: SphereTree_Process::Create(unsigned int, unsigned int, unsigned int)
bool SphereTree_Process::Create(u32 count, u32 maxRadius, u32 minRadius)
{
    DynamicObjectManager_Process::Create(count);
    m_capacity = FloatToInt((float)count * 1.5f);
    m_spheres = (Sphere*)sbi::Memory::Allocate(m_capacity * sizeof(Sphere), __FILE__, 0x501, 0x20);
    memset(m_spheres, 0, m_capacity * sizeof(Sphere));
    m_integrate.Create(count / 2);
    m_recompute.Create(count / 2);
    m_maxRadius = maxRadius;
    m_minRadius = minRadius;
    m_root = &m_spheres[GetFreeSphere()];
    m_root->Init(Vector::m_zero, 1e10f);
    m_root->m_flags |= 2;
    return true;
}

// FUNCTION: PMR 0x004699A0 // PSP: SphereTree_Process::Heartbeat(ProcessManager*)
void SphereTree_Process::Heartbeat(ProcessManager* mgr)
{
    DynamicObjectManager_Process::Heartbeat(mgr);
    while (m_recompute.m_count) {
        Sphere* s = m_recompute.Pop();
        s->m_flags &= ~4;
        Recompute(*s);
    }
    while (m_integrate.m_count) {
        Sphere* s = m_integrate.Pop();
        s->m_flags &= ~8;
        Integrate(*s);
    }
}

// FUNCTION: PMR 0x00469A10 // PSP: SphereTree_Process::AddSphere(const Vector&, float)
u32 SphereTree_Process::AddSphere(const Vector& center, float radius)
{
    u32 id = GetFreeSphere();
    m_spheres[id].Init(center, radius);
    m_spheres[id].Link(*m_root);
    AddIntegrate(m_spheres[id]);
    return id;
}

// FUNCTION: PMR 0x00469AF0 // PSP: SphereTree_Process::AddObjectRadius(unsigned int, void*, const Vector*, const Vector*, float)
u32 SphereTree_Process::AddObjectRadius(u32 type, void* data, const Vector* pos, const Vector* center, float radius)
{
    u32 id = AddSphere(*center, radius);
    m_spheres[id].m_entry = GetFreeDOMEntry();
    m_slots[m_spheres[id].m_entry].m_mask = type;
    m_slots[m_spheres[id].m_entry].m_pThing = data;
    m_slots[m_spheres[id].m_entry].m_pVelocity = pos;
    return id;
}
