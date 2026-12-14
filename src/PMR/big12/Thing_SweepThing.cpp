#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/Plane.h"
#include "pmr/Matrix.h"

class Thing_Base;
struct KHitMsg
{
    u8 pad0[PMR_VIEW_SIZE(0x30, 0x50)];
    Vector m_pos;
    Plane m_dir;
    u8 pad50[0x40];
};
struct KSphereRec { float m_r; u8 pad4[0xC]; Vector m_pos; };
struct KSpheres { u32 m_count; KSphereRec* m_recs; };
class Collisions_Process
{
public:
    float SweepBoxes(void* a, Vector* va, void* b, Vector* vb, float dt, KHitMsg* hit);
    float SphereBoxTest(const Vector* p, const Vector* v, float r, void* mesh, float dt, KHitMsg* out);
    float SphereHitsSphere(const Vector* pa, float ra, Vector* va, const Vector* pb, float rb, Vector* vb, float dt,
                       KHitMsg* hit);
};
struct KScene { u8 pad0[PMR_VIEW_SIZE(0xC0, 0xE8)]; Collisions_Process* m_c0; };

class Thing_Base
{
public:
    virtual void V0(); virtual void V1();
    virtual Matrix* GetMatrix();
    virtual Vector* GetVelocity();
    virtual void V4(); virtual void V5(); virtual void V6(); virtual void V7(); virtual void V8();
#if !defined(_MSC_VER)
    virtual ~Thing_Base();
#endif
    virtual void V9(); virtual void V10(); virtual void V11(); virtual void V12(); virtual void V13();
    virtual void V14(); virtual void V15(); virtual void V16(); virtual void V17(); virtual void V18();
    virtual void V19(); virtual void V20(); virtual void V21();
    virtual u16 GetShapeType(Thing_Base* o);
    virtual void V23(); virtual void V24(); virtual void V25(); virtual void V26(); virtual void V27();
    virtual void V28(); virtual void V29(); virtual void V30(); virtual void V31(); virtual void V32();
    virtual void V33(); virtual void V34(); virtual void V35(); virtual void V36(); virtual void V37();
    virtual float GetRadius();
    virtual void V39(); virtual void V40(); virtual void V41(); virtual void V42(); virtual void V43();
    virtual void V44();
    virtual void* GetBox();
    virtual float SweepPoint(const Vector* p, const Vector* v, float dt, KHitMsg* hit);
    u8 pad10[PMR_VIEW_SIZE(0x18 - 0x10, 0x28)];
    KScene* m_18;
    u8 pad1c[PMR_VIEW_SIZE(0x44, 0x68)];
    Matrix m_60;
    void* GetLocalCollision();
    bool Separate(Thing_Base* o, float dt);
    bool TestThingCollision(Thing_Base* o, float* dt, KHitMsg* hit);
};

// FUNCTION: PMR 0x0043A910 // PSP: Thing_Base::TestThingCollision(Thing_Base*, float*, CollisionLib::CollisionInfo*)
bool Thing_Base::TestThingCollision(Thing_Base* o, float* dt, KHitMsg* hit)
{
    float t = *dt;
    Collisions_Process* w = m_18->m_c0;
    u16 ta = GetShapeType(o);
    u16 tb = o->GetShapeType(this);
    switch (ta) {
    case 3: {
        Vector d;
        d.Sub(*GetVelocity(), *o->GetVelocity());
        t = o->SweepPoint((Vector*)GetMatrix()->m[3], &d, *dt, hit);
        break;
    }
    case 2:
        switch (tb) {
        case 3: {
            Vector d;
            d.Sub(*o->GetVelocity(), *GetVelocity());
            t = SweepPoint((Vector*)o->GetMatrix()->m[3], &d, *dt, hit);
            break;
        }
        case 1: {
            void* box = o->GetLocalCollision();
            Vector d;
            d.Sub(*GetVelocity(), *o->GetVelocity());
            const Matrix* m = &o->m_60;
            Vector lv;
            lv.InvTransformOrientation(d, *m);
            const Vector* p = (Vector*)GetMatrix()->m[3];
            Vector lp;
            lp.InvTransform(*p, *m);
            KHitMsg lh;
            if (w)
                t = w->SphereBoxTest(&lp, &lv, GetRadius(), box, *dt, &lh);
            if (hit && t < *dt) {
                Vector n;
                    n = lh.m_dir;
                hit->m_pos.Transform(lh.m_pos, *m);
                Vector wn;
                wn.TransformOrientation(n, *m);
                hit->m_pos.w = 1.0f;
                hit->m_dir.FastCreate(wn, hit->m_pos);
            }
            break;
        }
        case 2:
            if (w)
                t = w->SphereHitsSphere((Vector*)GetMatrix()->m[3], GetRadius(), GetVelocity(),
                                    (Vector*)o->GetMatrix()->m[3], o->GetRadius(), o->GetVelocity(), *dt, hit);
            break;
        case 6: {
            KSpheres* s = (KSpheres*)o->GetLocalCollision();
            t = *dt;
            for (u32 i = 0; i < s->m_count; i++) {
                Vector v;
                v.Transform(s->m_recs[i].m_pos, o->m_60);
                if (w)
                    t = w->SphereHitsSphere((Vector*)GetMatrix()->m[3], GetRadius(), GetVelocity(),
                                        &v, s->m_recs[i].m_r, o->GetVelocity(), t, hit);
            }
            break;
        }
        }
        break;
    case 1:
        switch (tb) {
        case 3: {
            Vector d;
            d.Sub(*o->GetVelocity(), *GetVelocity());
            t = SweepPoint((Vector*)o->GetMatrix()->m[3], &d, *dt, hit);
            break;
        }
        case 2: {
            void* box = GetLocalCollision();
            Vector d;
            d.Sub(*o->GetVelocity(), *GetVelocity());
            Vector lv;
            lv.InvTransformOrientation(d, *GetMatrix());
            const Vector* op = (Vector*)o->GetMatrix()->m[3];
            Vector lp;
            lp.InvTransform(*op, *GetMatrix());
            KHitMsg lh;
            if (w)
                t = w->SphereBoxTest(&lp, &lv, o->GetRadius(), box, *dt, &lh);
            if (hit && t < *dt) {
                Vector n;
                    n = lh.m_dir;
                Matrix* x = GetMatrix();
                hit->m_pos.Transform(lh.m_pos, *x);
                hit->m_pos.w = 1.0f;
                hit->m_pos.x -= d.x * t;
                hit->m_pos.y -= d.y * t;
                hit->m_pos.z -= d.z * t;
                Vector wn;
                wn.TransformOrientation(n, *GetMatrix());
                wn.x *= -1.0f;
                wn.y *= -1.0f;
                wn.z *= -1.0f;
                hit->m_dir.FastCreate(wn, hit->m_pos);
            }
            break;
        }
        case 1: {
            void* a = GetBox();
            void* b = o->GetBox();
            if (!Separate(o, *dt))
                return false;
            if (w)
                t = w->SweepBoxes(a, GetVelocity(), b, o->GetVelocity(), *dt, hit);
            break;
        }
        case 6: {
            void* box = GetLocalCollision();
            KSpheres* s = (KSpheres*)o->GetLocalCollision();
            Vector d;
            d.Sub(*o->GetVelocity(), *GetVelocity());
            Vector lv;
            lv.InvTransformOrientation(d, *GetMatrix());
            for (u32 i = 0; i < s->m_count; i++) {
                float tt = t;
                Vector v;
                v.Transform(s->m_recs[i].m_pos, o->m_60);
                Vector lp;
                lp.InvTransform(v, *GetMatrix());
                KHitMsg lh;
                if (w)
                    tt = w->SphereBoxTest(&lp, &lv, s->m_recs[i].m_r, box, t, &lh);
                if (tt < t) {
                    Vector n;
                    n = lh.m_dir;
                    Matrix* x = GetMatrix();
                    hit->m_pos.Transform(lh.m_pos, *x);
                    hit->m_pos.w = 1.0f;
                    hit->m_pos.x -= d.x * t;
                    hit->m_pos.y -= d.y * t;
                    hit->m_pos.z -= d.z * t;
                    Vector wn;
                    wn.TransformOrientation(n, *GetMatrix());
                    wn.x *= -1.0f;
                    wn.y *= -1.0f;
                    wn.z *= -1.0f;
                    hit->m_dir.FastCreate(wn, hit->m_pos);
                    t = tt;
                }
            }
            break;
        }
        case 7:
            t = *dt;
            break;
        }
        break;
    case 6:
        switch (tb) {
        case 3: {
            Vector d;
            d.Sub(*o->GetVelocity(), *GetVelocity());
            t = o->SweepPoint((Vector*)GetMatrix()->m[3], &d, *dt, hit);
            break;
        }
        case 1: {
            void* box = o->GetLocalCollision();
            KSpheres* s = (KSpheres*)GetLocalCollision();
            Vector d;
            d.Sub(*o->GetVelocity(), *GetVelocity());
            Vector lv;
            lv.InvTransformOrientation(d, o->m_60);
            for (u32 i = 0; i < s->m_count; i++) {
                float tt = t;
                const Vector* pe = &s->m_recs[i].m_pos;
                Vector v;
                v.Transform(*pe, *GetMatrix());
                Vector lp;
                lp.InvTransform(v, o->m_60);
                KHitMsg lh;
                if (w)
                    tt = w->SphereBoxTest(&lp, &lv, s->m_recs[i].m_r, box, *dt, &lh);
                if (tt < t) {
                    Vector n;
                    n = lh.m_dir;
                    hit->m_pos.Transform(lh.m_pos, o->m_60);
                    hit->m_pos.w = 1.0f;
                    hit->m_pos.x -= d.x * t;
                    hit->m_pos.y -= d.y * t;
                    hit->m_pos.z -= d.z * t;
                    Vector wn;
                    wn.TransformOrientation(n, o->m_60);
                    wn.x *= -1.0f;
                    wn.y *= -1.0f;
                    wn.z *= -1.0f;
                    hit->m_dir.FastCreate(wn, hit->m_pos);
                    t = tt;
                }
            }
            break;
        }
        case 4:
        case 6: {
            KSpheres* s = (KSpheres*)GetLocalCollision();
            KSpheres* s2 = (KSpheres*)o->GetLocalCollision();
            t = *dt;
            for (u32 i = 0; i < s->m_count; i++) {
                const Vector* pe = &s->m_recs[i].m_pos;
                Vector v;
                v.Transform(*pe, *GetMatrix());
                for (u32 j = 0; j < s2->m_count; j++) {
                    Vector v2;
                    v2.Transform(s2->m_recs[j].m_pos, o->m_60);
                    if (w)
                        t = w->SphereHitsSphere(&v, s->m_recs[i].m_r, GetVelocity(),
                                            &v2, s2->m_recs[j].m_r, o->GetVelocity(), t, hit);
                }
            }
            break;
        }
        case 2: {
            KSpheres* s = (KSpheres*)GetLocalCollision();
            t = *dt;
            for (u32 i = 0; i < s->m_count; i++) {
                const Vector* pe = &s->m_recs[i].m_pos;
                Vector v;
                v.Transform(*pe, *GetMatrix());
                if (w)
                    t = w->SphereHitsSphere(&v, s->m_recs[i].m_r, GetVelocity(),
                                        (Vector*)o->GetMatrix()->m[3], o->GetRadius(), o->GetVelocity(), t, hit);
            }
            break;
        }
        case 7:
            t = *dt;
            goto out;
        }
        break;
    case 7:
        switch (tb) {
        case 1:
            t = *dt;
            break;
        }
        break;
    }
out:
    if (t < *dt) {
        *dt = t;
        return true;
    }
    return false;
}
