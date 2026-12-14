#include "pmr/types.h"
#include "pmr/VSlots.h"
#include "pmr/Plane.h"
#include "pmr/Matrix.h"
#include <math.h>
#include <string.h>

class Plane;

class Thing_Base;
struct KLink;
namespace CollisionLib { class CollisionInfo; }
struct KMat { u8 pad0[8]; float m_8; };
namespace CollisionLib {
class CollisionInfo
{
public:
    u32 m_0;
    Thing_Base* m_from;
    u8 pad8[PMR_VIEW_SIZE(0xC, 0x10)];
    u32 m_14;
    Thing_Base* m_to;
    u8 pad1c[PMR_VIEW_SIZE(0x14, 0x20)];
    Vector m_pos;
    Vector m_dir;
    u8 pad50[0x10];
    KMat* m_mat;
    u8 pad64[PMR_VIEW_SIZE(0x1C, 0x18)];
    float m_80;
    u8 pad84[0xC];
    Thing_Base* From() { return m_0 ? 0 : m_from; }
    Thing_Base* To() { return m_14 == 0 ? m_to : 0; }
};
}
#if defined(_MSC_VER)
typedef int StepQueryPtr;
#else
typedef const void* StepQueryPtr;
#endif
namespace CollisionLib { class PMR_VIEW_ALIGN16 CollisionQuery { public: void Init(StepQueryPtr a, StepQueryPtr b, StepQueryPtr c, float dt, Thing_Base* t, int d, int e); u8 pad[PMR_VIEW_SIZE(0x90, 0xA0)]; }; }
namespace CollisionLib { class CollisionManager
{
public:
    bool ActorCollides(CollisionLib::CollisionQuery& query, CollisionLib::CollisionInfo* info, u32 flags);
    bool RayCollides(const Vector* from, const Vector* dir, float len, CollisionLib::CollisionInfo* hit, int a, u32 mask);
}; }
class KGetter { public: virtual void V0(); virtual void V1(); virtual void V2(); virtual u32 Get(); };
#if defined(_MSC_VER)
#define STEP_STATIC_MASK(o) ((o)->m_1c.Get())
#else
static inline u32 StepStaticMask(KGetter* sub) { typedef u32 (*Fn)(void*); return (*(Fn**)sub)[3](sub); }
#define STEP_STATIC_MASK(o) StepStaticMask(&(o)->m_1c)
#endif
class Collisions_Process
{
public:
    bool CheckIfPointIsInGoodSpace(const Vector* p);
    bool RayHitsTerrain_Aux3(const Vector* from, const Vector* dir, float* len, CollisionLib::CollisionInfo* hit);
    u8 pad0[PMR_VIEW_SIZE(0x1C, 0x20)];
    KGetter m_1c;
    u8 pad20[PMR_VIEW_SIZE(0x20, 0x28)];
    CollisionLib::CollisionManager m_40;
};
struct KSphere
{
    KSphere(const Vector* pos, const Vector* vel, float dt, float r);
    float x, y, z, r;
};
struct KQEntry { u32 m_0; Thing_Base* m_obj; u32 m_8; };
class KQuery { public: virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void V3(); virtual void V4();
    virtual void V5(); virtual void V6(); virtual void V7(); virtual void V8(); virtual void V9(); virtual void V10();
    virtual void V11(); virtual void V12(); virtual void V13(); virtual void V14();
    virtual u32 Query(const KSphere* s, u32 mask, KQEntry* out, u32 max); };
struct KScene { u8 pad0[PMR_VIEW_SIZE(0xB8, 0xD8)]; KQuery* m_b8; u8 padbc[PMR_VIEW_SIZE(4, 0x8)]; Collisions_Process* m_c0; };
struct KLink { u8 pad0[PMR_VIEW_SIZE(0x44, 0x68)]; Thing_Base* m_44; };
// GLOBAL: PMR 0x0050ABA0
float g_terrainPenetration = 0.3f;

class Thing_Base
{
public:
    virtual void V0(); virtual void V1();
    virtual Matrix* GetMatrix();
    virtual Vector* GetVelocity();
    virtual __w64 int IsAttached(int a);
    virtual void V5(); virtual void V6(); virtual void V7(); virtual void V8();
#if !defined(_MSC_VER)
    virtual ~Thing_Base();
#endif
    virtual void V9(); virtual void V10(); virtual void V11(); virtual void V12(); virtual void V13();
    virtual void V14();
    virtual void Wake();
    virtual void V16(); virtual void V17(); virtual void V18();
    virtual void V19(); virtual void V20(); virtual void V21(); virtual void V22(); virtual void V23();
    virtual void V24(); virtual void V25(); virtual void V26(); virtual void V27(); virtual void V28();
    virtual void V29();
    virtual int IsStatic();
    virtual void V31(); virtual void V32(); virtual void V33();
    virtual u32 GetId();
    virtual void V35();
    virtual float GetMass();
    virtual void GetInvInertia(Vector* out);
    virtual float GetRadius();
    virtual void V39();
    virtual KMat* GetMaterial();
    virtual void V41(); virtual void V42(); virtual void V43(); virtual void V44(); virtual void V45();
    virtual void V46(); virtual void V47();
    virtual void Push(CollisionLib::CollisionInfo* msg, float impulse, u32 id);
    virtual void V49(); virtual void V50(); virtual void V51();
    virtual void Moved(float dt);
    u8 pad4[PMR_VIEW_SIZE(0x14, 0x28)];
    KScene* m_18;
    u8 pad1c[PMR_VIEW_SIZE(0xC, 0x18)];
    KLink* m_28;
    u8 pad2c[4];
    union
    {
        u32 m_flags;
        u8 m_flags0;
    };
    u8 pad34[PMR_VIEW_SIZE(0xC4 - 0x34, 0xA8)];
    float m_time;
    u32 m_steps;
    bool DynamicMove_New(float t, char reset);
    virtual bool DynamicMove(float t, u32 mask, char reset);
    bool HitsTerrain(float* dt, CollisionLib::CollisionInfo* hit);
    bool TestThingCollision(Thing_Base* o, float* dt, CollisionLib::CollisionInfo* hit);
    Thing_Base* Owner() { Thing_Base* r = 0; if (m_28) r = m_28->m_44; return r; }
    Collisions_Process* World() { return m_18->m_c0; }
};

// FUNCTION: PMR 0x0043C080 // PSP: Thing_Base::DynamicMove_New(float, char)
bool Thing_Base::DynamicMove_New(float t, char reset)
{
    if (m_flags0 & 1)
        return true;
    if (reset) {
        m_steps = 0;
        m_time = 0.0f;
    } else if (m_time == t) {
        return true;
    }
    float dt = t - m_time;
    CollisionLib::CollisionInfo hit;
    memset(&hit, 0, sizeof(hit));
    Collisions_Process* world = m_18->m_c0;
    bool moving;
    bool sweep;
    moving = GetVelocity()->MagnitudeSquared() > 1.0f;
    if (moving && !(m_flags & 0x1810))
        sweep = true;
    else
        sweep = false;
    CollisionLib::CollisionQuery body;
    body.Init(0, 0, 0, dt, this, 1, 0);
    if (sweep && World()->m_40.ActorCollides(body, &hit, 0)) {
        if ((hit.m_14 || !hit.m_to) && hit.m_pos.Distance((const Plane&)hit.m_dir) < -0.3f) {
            if (!world->CheckIfPointIsInGoodSpace((Vector*)GetMatrix()->m[3])) {
                m_flags |= 0x80;
            } else {
                Vector d;
                d.Sub(hit.m_pos, (Vector&)GetMatrix()->m[3]);
                CollisionLib::CollisionInfo hit2;
                Collisions_Process* w = m_18->m_c0;
                if (w->m_40.RayCollides((Vector*)GetMatrix()->m[3], &d, 2.0f, &hit2, 0, STEP_STATIC_MASK(world)))
                    hit.m_dir = hit2.m_dir;
            }
        }
        dt = hit.m_80;
        Vector v;
        v = hit.m_dir;
        ((Vector&)GetMatrix()->m[3]).ScaleAdd(v, 0.3f);
        m_flags |= 0x4000;
    }
    if (moving && dt > 0.0f && !((u8)(m_flags >> 4) & 1)) {
        ((Vector&)GetMatrix()->m[3]).ScaleAdd(*GetVelocity(), dt);
        m_flags |= 0x4000;
    }
    if (hit.From()) {
        Vector n;
        n = hit.m_dir;
        float vn = (DotProduct(n, *hit.From()->GetVelocity()));
        float vB = 0.0f;
        float invA = 0.0f;
        float invB = 0.0f;
        float eA = hit.From()->GetMaterial()->m_8;
        float eB = 1.0f;
        Vector tB(0.0f, 0.0f, 0.0f, 0.0f);
        if (!(hit.From()->m_flags & 0x10010) || !hit.From()->IsStatic())
            invA = 1.0f / hit.From()->GetMass();
        Vector tA;
        {
        Vector r;
        r.Sub(hit.m_pos, (Vector&)hit.From()->GetMatrix()->m[3]);
        n = hit.m_dir;
        Vector c;
        c.Cross(r, n);
        Vector inertia;
        hit.From()->GetInvInertia(&inertia);
        Vector lc;
        lc.InvTransformOrientation(c, *hit.From()->GetMatrix());
        Vector li;
        li.x = inertia.x * lc.x;
        li.y = inertia.y * lc.y;
        li.z = inertia.z * lc.z;
        Vector wc;
        wc.TransformOrientation(li, *hit.From()->GetMatrix());
        tA.Cross(wc, r);
        }
        if (hit.To()) {
            n = hit.m_dir;
            vB = (DotProduct(n, *hit.To()->GetVelocity()));
            KMat* mb = hit.To()->GetMaterial();
            eB = mb->m_8;
            if (!(hit.To()->m_flags & 0x10010) || !hit.To()->IsStatic())
                invB = 1.0f / hit.To()->GetMass();
            Vector rB;
            rB.Sub(hit.m_pos, (Vector&)hit.To()->GetMatrix()->m[3]);
            Matrix inv;
            inv = Matrix_Base::m_identity;
            Vector iv;
            hit.To()->GetInvInertia(&iv);
            Matrix rot;
            rot.Transpose3x3(*hit.To()->GetMatrix());
            inv.m[0][0] = iv.x;
            inv.m[1][1] = iv.y;
            inv.m[2][2] = iv.z;
            Matrix t1;
            t1.Multiply3x3(inv, *hit.To()->GetMatrix());
            Matrix t2;
            t2.Multiply3x3(rot, t1);
            Vector cB;
            cB.Cross(rB, n);
            Vector wB;
            wB.TransformOrientation(cB, t2);
            tB.Cross(wB, rB);
        } else if (hit.m_mat) {
            eB = hit.m_mat->m_8;
        }
        float j;
        float nj;
        {
        Vector ts;
        ts.Add(tA, tB);
        n = hit.m_dir;
        float d = DotProduct(ts, n);
        vn = -((vn - vB) * (fabsf(eB * eA) + 1.0f));
        j = vn / ((invB + invA) * DotProduct(n, n) + d);
        nj = -j;
        }
        if (!hit.m_mat && hit.To())
            hit.m_mat = hit.To()->GetMaterial();
        hit.From()->Push(&hit, j, hit.To() ? hit.To()->GetId() : 0);
        hit.From()->Wake();
        if (hit.To()) {
            u32 id = hit.From() ? hit.From()->GetId() : 0;
            hit.To()->Push(&hit, nj, id);
            hit.To()->Wake();
        }
    }
    Moved(dt);
    m_steps++;
    m_time = dt + m_time;
    if (m_time >= t || m_steps > 2)
        return true;
    return false;
}

// FUNCTION: PMR 0x0043CAF0 // PSP: Thing_Base::DynamicMove(float, unsigned int, char)
bool Thing_Base::DynamicMove(float t, u32 mask, char reset)
{
    if ((u8)((m_flags >> 12) & 1))
        return true;
    if (IsAttached(0))
        return DynamicMove_New(t, reset);
    if (reset) {
        m_steps = 0;
        m_time = 0.0f;
    } else if (m_time == t) {
        return true;
    }
    Thing_Base* owner = Owner();
    float dt = t - m_time;
    CollisionLib::CollisionInfo hit;
    memset(&hit, 0, sizeof(hit));
    if (m_flags0 & 1)
        return true;
    Collisions_Process* world = m_18->m_c0;
    bool moving;
    bool sweep;
    moving = GetVelocity()->MagnitudeSquared() > 1.0f;
    if (moving && !(m_flags & 0x3810) && HitsTerrain(&dt, &hit)) {
        float pd = hit.m_pos.Distance((const Plane&)hit.m_dir);
        if (pd < -g_terrainPenetration) {
            if (!world->CheckIfPointIsInGoodSpace((Vector*)GetMatrix()->m[3])) {
                m_flags |= 0x80;
            } else {
                Vector d;
                d.Sub(hit.m_pos, (Vector&)GetMatrix()->m[3]);
                float len = 2.0f;
                CollisionLib::CollisionInfo hit2;
                if (world->RayHitsTerrain_Aux3((Vector*)GetMatrix()->m[3], &d, &len, &hit2))
                    hit.m_dir = hit2.m_dir;
            }
        }
        Vector v;
        v = hit.m_dir;
        ((Vector&)GetMatrix()->m[3]).ScaleAdd(v, g_terrainPenetration);
        m_flags |= 0x4000;
        hit.m_from = this;
    }
    if (moving && !(m_flags & 0x9810))
        sweep = true;
    else
        sweep = false;
    if (dt > 0.0f && sweep) {
        KSphere s((Vector*)GetMatrix()->m[3], GetVelocity(), dt, GetRadius());
        KQEntry list[0x20];
        u32 n = m_18->m_b8->Query(&s, mask, list, 0x20);
        for (u32 i = 0; i < n; i++) {
            Thing_Base* o = list[i].m_obj;
            if (o && o != this) {
                Thing_Base* oo = o->Owner();
                if ((!owner || owner != o) && (!oo || oo != this)) {
                    u32 f = o->m_flags;
                    if ((f & 0x20400) && !(f & 0x1001) && (!(m_flags & 0x10810) || !(f & 0x10810))
                        && TestThingCollision(o, &dt, &hit)) {
                        if (dt < 0.0f)
                            dt = 0.0f;
                        hit.m_from = this;
                        hit.m_to = o;
                        Vector v;
                        v = hit.m_dir;
                        ((Vector&)GetMatrix()->m[3]).ScaleAdd(v, g_terrainPenetration);
                    }
                }
            }
        }
    }
    if (moving && dt > 0.0f && !((u8)(m_flags >> 4) & 1)) {
        ((Vector&)GetMatrix()->m[3]).ScaleAdd(*GetVelocity(), dt);
        m_flags |= 0x4000;
    }
    if (hit.From()) {
        Vector n;
        n = hit.m_dir;
        float vn = (DotProduct(n, *hit.From()->GetVelocity()));
        float vB = 0.0f;
        float invA = 0.0f;
        float invB = 0.0f;
        float eA = hit.From()->GetMaterial()->m_8;
        float eB = 1.0f;
        u32 idA = hit.From()->GetId();
        u32 idB = 0;
        Vector tB(0.0f, 0.0f, 0.0f, 0.0f);
        if (!(hit.From()->m_flags & 0x10010) || !hit.From()->IsStatic())
            invA = 1.0f / hit.From()->GetMass();
        Vector tA;
        {
        Vector r;
        r.Sub(hit.m_pos, (Vector&)hit.From()->GetMatrix()->m[3]);
        n = hit.m_dir;
        Vector c;
        c.Cross(r, n);
        Vector inertia;
        hit.From()->GetInvInertia(&inertia);
        Vector lc;
        lc.InvTransformOrientation(c, *hit.From()->GetMatrix());
        Vector li;
        li.x = inertia.x * lc.x;
        li.y = inertia.y * lc.y;
        li.z = inertia.z * lc.z;
        Vector wc;
        wc.TransformOrientation(li, *hit.From()->GetMatrix());
        tA.Cross(wc, r);
        }
        if (hit.To()) {
            n = hit.m_dir;
            vB = (DotProduct(n, *hit.To()->GetVelocity()));
            KMat* mb = hit.To()->GetMaterial();
            eB = mb->m_8;
            if (!(hit.To()->m_flags & 0x10010) || !hit.To()->IsStatic())
                invB = 1.0f / hit.To()->GetMass();
            Vector rB;
            rB.Sub(hit.m_pos, (Vector&)hit.To()->GetMatrix()->m[3]);
            Matrix inv;
            inv = Matrix_Base::m_identity;
            Vector iv;
            hit.To()->GetInvInertia(&iv);
            Matrix rot;
            rot.Transpose3x3(*hit.To()->GetMatrix());
            inv.m[0][0] = iv.x;
            inv.m[1][1] = iv.y;
            inv.m[2][2] = iv.z;
            Matrix t1;
            t1.Multiply3x3(inv, *hit.To()->GetMatrix());
            Matrix t2;
            t2.Multiply3x3(rot, t1);
            n = hit.m_dir;
            Vector cB;
            cB.Cross(rB, n);
            Vector wB;
            wB.TransformOrientation(cB, t2);
            tB.Cross(wB, rB);
            idB = hit.To()->GetId();
        } else if (hit.m_mat) {
            eB = hit.m_mat->m_8;
        }
        float j;
        float nj;
        {
        n = hit.m_dir;
        Vector ts;
        ts.Add(tA, tB);
        float d = DotProduct(ts, n);
        vn = -((vn - vB) * (fabsf(eB * eA) + 1.0f));
        j = vn / ((invB + invA) * DotProduct(n, n) + d);
        nj = -j;
        }
        if (!hit.m_mat && hit.To())
            hit.m_mat = hit.To()->GetMaterial();
        hit.From()->Push(&hit, j, idB);
        hit.From()->Wake();
        if (hit.To()) {
            hit.To()->Push(&hit, nj, idA);
            hit.To()->Wake();
        }
    }
    Moved(dt);
    m_steps++;
    m_time = dt + m_time;
    if (m_time >= t || m_steps > 2)
        return true;
    return false;
}

#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || __builtin_offsetof(Collisions_Process, m_40) == PMR_COLLISIONS_MANAGER, "Collisions_Process (pmr/Collisions_Process.h)");
#endif
