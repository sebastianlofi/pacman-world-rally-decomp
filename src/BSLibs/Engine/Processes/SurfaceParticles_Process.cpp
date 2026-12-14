#include "pmr/types.h"
#include "pmr/ViewSize.h"   // PMR_VIEW_SIZE / PMR_COLLPART_SLOT3
#include "pmr/Vector.h"
#include "pmr/Matrix.h"
#include "pmr/Process_Base.h"
#include "pmr/TimeHandler.h"
#include "pmr/RandomNumberGenerator.h"
#include "pmr/Singleton.h"

class ProcessManager { public: Process_Base* GetProcess(u32 id); };

#include "pmr/GFX_Base.h"
#include "pmr/Set.h"

struct SfDef
{
    u8 m_uniform;
    u8 m_surface;
    u8 m_spin;
    u8 pad3;
    float m_sx0, m_sx1;
    float m_sy0, m_sy1;
    float m_sz0, m_sz1;
    int m_angle;
};
struct SfEntry { u8 m_kind; u8 pad1[3]; union { u16 m_texture; sbi::Shape::Header* m_model; }; SfDef* m_def; };
struct SfChance { u32 m_count; SfEntry* m_entries; int m_chance; };
struct SfMat { u8 pad0[PMR_VIEW_SIZE(0x68, 0x88)]; u8 m_68; u8 pad69[3]; PMR_PTR32(SfChance*) m_6c; };
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(SfMat, m_68) == 0x88 && __builtin_offsetof(SfMat, m_6c) == 0x8C),
              "Script_SurfaceScript::m_58[4] / [5] natively");
#endif
struct SfHit            // CollisionLib::CollisionInfo
{
    u8 pad0[PMR_VIEW_SIZE(0x30, 0x50)];
    Vector m_pos;
    Vector m_normal;
    u8 pad50[0x10];
    SfMat* m_mat;
    u8 pad64[PMR_VIEW_SIZE(0x1C, 0x18)];
    float m_80;
    u8 pad84[0xC];
};
struct SfPart
{
    SfEntry* m_entry;
    int m_timer;
    u8 pad8[8];
    Matrix m_xf;
};
struct MatrixRows { Vector m_right, m_up, m_fwd, m_pos; };
class SfGetter { public: virtual void V0(); virtual void V1(); virtual void V2(); virtual u32 Get(); };
namespace CollisionLib { class CollisionManager { public: bool RayCollides(const Vector* from, const Vector* dir, float len, SfHit* hit, int a, u32 b); }; }
class Collisions_Process : public Process_Base
{
public:
    u8 RayHitsTerrain_Aux3(const Vector* from, const Vector* dir, float* len, SfHit* hit);
    SfGetter m_1c;
    u8 pad20[PMR_VIEW_SIZE(0x20, 0x28)];
    CollisionLib::CollisionManager m_40;
};

class SurfaceParticles_Process : public Process_Base
{
public:
    SurfaceParticles_Process();
    virtual ~SurfaceParticles_Process();
    virtual void ProcessAdded(ProcessManager* mgr, Process_Base* p);
    virtual void Heartbeat(ProcessManager* mgr);
    virtual void Render(ProcessManager* mgr);
    virtual bool Shutdown(ProcessManager* mgr);
    virtual bool Startup(ProcessManager* mgr);
    virtual void ProcessRemoved(ProcessManager* mgr, Process_Base* p);
    void Destroy();
    void SetRadius(float nearRadius, float farRadius);
    bool Create(float nearRadius, float farRadius);
    float FindMinViewDistSQ(const Vector& pos);
    bool MatchSurfaceDirection(const Vector& normal, int kind);
    Collisions_Process* m_collisions;
    float m_nearRadius;
    float m_farRadius;
    u8 pad28[8];
    SfPart m_parts[300];
    Vector m_views[5];
    u32 m_budget;
};

// FUNCTION: PMR 0x00460B00 // PSP: SurfaceParticles_Process::Destroy()
void SurfaceParticles_Process::Destroy()
{
}

// FUNCTION: PMR 0x00460B10 // PSP: SurfaceParticles_Process::ProcessAdded(ProcessManager*, Process_Base*)
void SurfaceParticles_Process::ProcessAdded(ProcessManager* mgr, Process_Base* p)
{
    if (p == this) {
        m_collisions = (Collisions_Process*)mgr->GetProcess(0x129936DD);
        m_active = 1;
    } else if (p->m_id == 0x129936DD) {
        m_collisions = (Collisions_Process*)p;
    }
}

// FUNCTION: PMR 0x00460B60 // PSP: SurfaceParticles_Process::ProcessRemoved(ProcessManager*, Process_Base*)
void SurfaceParticles_Process::ProcessRemoved(ProcessManager* mgr, Process_Base* p)
{
    if (p == this) {
        m_collisions = 0;
        m_active = 0;
    } else if (p->m_id == 0x129936DD) {
        m_collisions = 0;
    }
}

// FUNCTION: PMR 0x00460B90 // PSP: SurfaceParticles_Process::SetRadius(float, float)
void SurfaceParticles_Process::SetRadius(float nearRadius, float farRadius)
{
    if (nearRadius < 0.0f)
        nearRadius = 200.0f;
    if (farRadius < nearRadius) {
        farRadius = nearRadius * 1.5f;
        farRadius += nearRadius;
    }
    m_nearRadius = nearRadius;
    m_farRadius = farRadius;
}

// FUNCTION: PMR 0x00460BE0 // PSP: SurfaceParticles_Process::Shutdown(ProcessManager*)
bool SurfaceParticles_Process::Shutdown(ProcessManager* mgr)
{
    return true;
}

// FUNCTION: PMR 0x00460BF0 // PSP: SurfaceParticles_Process::Startup(ProcessManager*)
bool SurfaceParticles_Process::Startup(ProcessManager* mgr)
{
    return true;
}

// FUNCTION: PMR 0x00460C00 // PSP: SurfaceParticles_Process::~SurfaceParticles_Process()
SurfaceParticles_Process::~SurfaceParticles_Process()
{
    Destroy();
}

// FUNCTION: PMR 0x00460C10 // PSP: SurfaceParticles_Process::Create(float, float)
bool SurfaceParticles_Process::Create(float nearRadius, float farRadius)
{
    SetRadius(nearRadius, farRadius);
    return true;
}

// FUNCTION: PMR 0x00460C60 // PSP: SurfaceParticles_Process::FindMinViewDistSQ(const Vector&)
float SurfaceParticles_Process::FindMinViewDistSQ(const Vector& pos)
{
    float best = 3.4028235e38f;
    for (u32 i = 0; i < 5; i++) {
        if (Singleton<Gfx::GFX_Base>::pSingleton->IsViewportEnabled((Gfx::ViewIndex)i)) {
            float d = m_views[i].DistanceSquared(pos);
            if (best > d)
                best = d;
        }
    }
    return best;
}

// FUNCTION: PMR 0x00460CD0 // PSP: SurfaceParticles_Process::MatchSurfaceDirection(const Vector&, SURFACE_NORMAL_OVERRIDE)
bool SurfaceParticles_Process::MatchSurfaceDirection(const Vector& normal, int kind)
{
    Vector up(0.0f, 1.0f, 0.0f, 1.0f);
    switch (kind) {
    case 1:
        return DotProduct(normal, up) > 0.70710677f;
    case 2: {
        float d = DotProduct(normal, up);
        return d < 0.70710677f && d > -0.70710677f;
    }
    case 3:
        return DotProduct(normal, up) < -0.70710677f;
    }
    return true;
}

struct C460D90_V3 { C460D90_V3(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {} float x, y, z; };
struct C460D90_Pt { void Transform(const C460D90_V3& p, const Matrix& m); float x, y, z, w; };
struct C460D90_Decal
{
    SfEntry* m_def;
    int m_age;
    u8 pad8[8];
    Vector m_scale;
    Vector m_normal;
    u8 pad30[0x10];
    Vector m_pos;
};
// FUNCTION: PMR 0x00460D90 // PSP: SurfaceParticles_Process::Render(ProcessManager*)
void SurfaceParticles_Process::Render(ProcessManager*)
{
    if (m_active) {
        for (int i = 0; i < 300; i++) {
            C460D90_Decal* d = &((C460D90_Decal*)m_parts)[i];
            SfEntry* def = d->m_def;
            if (def) {
                switch (def->m_kind) {
                case 0: {
                    Matrix m;
                    Vector& r0 = *(Vector*)m.m[0];
                    Vector& r1 = *(Vector*)m.m[1];
                    Vector& r2 = *(Vector*)m.m[2];
                    Vector& r3 = *(Vector*)m.m[3];
                    r1 = d->m_normal;
                    r1.w = 0.0f;
                    r2 = Singleton<Gfx::GFX_Base>::pSingleton->GetCameraPosition((Gfx::ViewIndex)0);
                    r2 -= d->m_pos;
                    r2.Flatten(r1);
                    r2.Normalize();
                    r2.w = 0.0f;
                    r0.Cross(r1, r2);
                    r0.w = 0.0f;
                    r3 = d->m_pos;
                    r3.w = 1.0f;
                    m *= d->m_scale;
                    C460D90_Pt* q = (C460D90_Pt*)Singleton<Gfx::GFX_Base>::pSingleton->BeginGroup_QuadFlat(d->m_def->m_texture, (Gfx::BlendMode)5);
                    q[0].Transform(C460D90_V3(-0.5f, 1.0f, 0.0f), m);
                    q[1].Transform(C460D90_V3(0.5f, 1.0f, 0.0f), m);
                    q[2].Transform(C460D90_V3(-0.5f, 0.0f, 0.0f), m);
                    q[3].Transform(C460D90_V3(0.5f, 0.0f, 0.0f), m);
                    q[0].w = 1.0f;
                    q[1].w = 0.0f;
                    u8 a = (u8)((1.0f - d->m_age * 0.001f) * 255.0f);
                    u8* c = (u8*)&q[3].w;
                    c[0] = 0xFF;
                    c[1] = 0xFF;
                    c[2] = 0xFF;
                    c[3] = a;
                    Singleton<Gfx::GFX_Base>::pSingleton->EndGroup(1);
                    break;
                }
                case 1: {
                    sbi::Shape::Header* model = def->m_model;
                    Singleton<Gfx::GFX_Base>::pSingleton->DrawShape_MatrixNotCached(*model, *(const Matrix*)&d->m_scale, Set<Gfx::ViewIndex>(0xFFFFFFFF), false);
                    break;
                }
                }
            }
        }
    }
}

// FUNCTION: PMR 0x00460FA0 // PSP: SurfaceParticles_Process::SurfaceParticles_Process()
SurfaceParticles_Process::SurfaceParticles_Process() : Process_Base(0x128B54A1, "Surface Prtcls")
{
    m_nearRadius = -1.0f;
    m_farRadius = -1.0f;
    m_collisions = 0;
    SfPart* p = m_parts;
    for (int n = 300; n != 0; n--) { p->m_entry = 0; p++; }
    m_budget = 0;
}

// FUNCTION: PMR 0x00460FF0 // PSP: SurfaceParticles_Process::Heartbeat(ProcessManager*)
void SurfaceParticles_Process::Heartbeat(ProcessManager*)
{
    if (!m_active || !m_collisions)
        return;
    SfHit hit;
    Vector dir;
    Vector tmp;
    u32 nview = 0;
    Vector* cp = m_views;
    for (u32 i = 0; i < 5; i++, cp++) {
        if (Singleton<Gfx::GFX_Base>::pSingleton->IsViewportEnabled((Gfx::ViewIndex)i)) {
            nview++;
            const Vector* eye = &Singleton<Gfx::GFX_Base>::pSingleton->GetCameraPosition((Gfx::ViewIndex)i);
            Singleton<Gfx::GFX_Base>::pSingleton->GetCameraOrientation((Gfx::ViewIndex)i, &dir, &tmp, &tmp);
            float len = m_nearRadius * 1.3333334f;
            u8 found = m_collisions->RayHitsTerrain_Aux3(eye, &dir, &len, &hit);
            cp->ScaleAdd(*eye, dir, len);
            if (found) {
                Vector n;
                n = hit.m_normal;
                cp->ScaleAdd(n, 50.0f);
            }
        }
    }
    int nfree = 0;
    u32 free[8];
    for (u32 j = 0; j < 300; j++) {
        SfPart* p = &m_parts[j];
        if (!p->m_entry) {
            if (nfree < 8)
                free[nfree++] = j;
        } else {
            float r = m_farRadius;
            if (FindMinViewDistSQ(*(Vector*)p->m_xf.m[3]) > r * r) {
                p->m_entry = 0;
                if (nfree < 8)
                    free[nfree++] = j;
            } else {
                p->m_timer -= g_iDeltaTimeMS ;
                if (p->m_timer < 0)
                    p->m_timer = 0;
            }
        }
    }
    nfree--;
    m_budget += 4;
    while (m_budget >= nview) {
        u32 v = 0;
        Vector* from = m_views;
        for (; v < 5; v++, from++) {
            if (nfree < 0) {
                m_budget = 0;
                return;
            }
            if (!Singleton<Gfx::GFX_Base>::pSingleton->IsViewportEnabled((Gfx::ViewIndex)v))
                continue;
            m_budget--;
            Vector d;
            d.x = RandomDirVar(0.0f, 1.0f);
            d.y = RandomDirVar(0.0f, 1.0f);
            d.z = RandomDirVar(0.0f, 1.0f);
            d.Normalize();
            float len = m_farRadius;
            CollisionLib::CollisionManager* coll = &m_collisions->m_40;
            if (!coll->RayCollides(from, &d, len, &hit, 0, PMR_COLLPART_SLOT3(m_collisions->m_1c, Get)))
                continue;
            if (hit.m_80 == 0.0f || !hit.m_mat->m_68)
                continue;
            PMR_PTR32(SfChance*)* ch = &hit.m_mat->m_6c;
            if (!(*ch)->m_count || RandomAdd_s32(0, 99) >= (*ch)->m_chance)
                continue;
            float r = m_nearRadius;
            if (FindMinViewDistSQ(hit.m_pos) < r * r)
                continue;
            SfPart* p = &m_parts[free[nfree]];
            int k = RandomAdd_s32(0, (*ch)->m_count);
            SfEntry* e = &(*ch)->m_entries[k];
            p->m_entry = e;
            switch (e->m_kind) {
            case 0: {
                SfDef* def = e->m_def;
                Vector n;
                n = hit.m_normal;
                if (!MatchSurfaceDirection(n, def->m_surface)) {
                    p->m_entry = 0;
                    continue;
                }
                *(Vector*)p->m_xf.m[1] = hit.m_normal;
                p->m_xf.m[1][3] = 0.0f;
                *(Vector*)p->m_xf.m[3] = hit.m_pos;
                p->m_xf.m[3][3] = 1.0f;
                float s = RandomAdd(def->m_sx0, def->m_sx1);
                p->m_xf.m[0][0] = s;
                if (!def->m_uniform)
                    s = RandomAdd(def->m_sy0, def->m_sy1);
                p->m_xf.m[0][1] = s;
                p->m_xf.m[0][2] = 1.0f;
                p->m_xf.m[0][3] = 1.0f;
                p->m_timer = 1000;
                break;
            }
            case 1: {
                SfDef* def = e->m_def;
                Vector n;
                n = hit.m_normal;
                if (!MatchSurfaceDirection(n, def->m_surface)) {
                    p->m_entry = 0;
                    continue;
                }
                MatrixRows* xf = (MatrixRows*)&p->m_xf;
                xf->m_up = hit.m_normal;
                xf->m_up.w = 0.0f;
                if (def->m_spin) {
                    Quaternion q;
                    q(xf->m_up, (float)def->m_angle);
                    Matrix m(q);
                    Vector fwd(0.0f, 0.0f, 1.0f, 0.0f);
                    xf->m_fwd.TransformOrientation(fwd, m);
                } else {
                    xf->m_fwd.x = RandomDirVar(0.0f, 1.0f);
                    xf->m_fwd.y = RandomDirVar(0.0f, 1.0f);
                    xf->m_fwd.z = RandomDirVar(0.0f, 1.0f);
                    xf->m_fwd.w = 0.0f;
                }
                xf->m_fwd.Flatten(xf->m_up);
                xf->m_fwd.Normalize();
                xf->m_right.Cross(xf->m_up, xf->m_fwd);
                xf->m_right.w = 0.0f;
                xf->m_pos = hit.m_pos;
                xf->m_pos.w = 1.0f;
                Vector sc;
                sc.x = RandomAdd(def->m_sx0, def->m_sx1);
                if (def->m_uniform) {
                    sc.z = sc.y = sc.x;
                } else {
                    sc.y = RandomAdd(def->m_sy0, def->m_sy1);
                    sc.z = RandomAdd(def->m_sz0, def->m_sz1);
                }
                sc.w = 1.0f;
                *(Matrix*)xf *= sc;
                break;
            }
            }
            nfree--;
        }
    }
}

// FUNCTION: PMR 0x004615A0 sym=??_GSurfaceParticles_Process@@UAEPAXI@Z
