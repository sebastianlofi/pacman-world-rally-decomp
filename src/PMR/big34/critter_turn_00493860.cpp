#include "pmr/types.h"
#include "pmr/CritterLayout.h"
#include "pmr/ViewSize.h"
#include "pmr/Vector.h"
#include "pmr/TimeHandler.h"
#include "pmr/math_util.h"
#include <math.h>

class Plane;

struct Matrix_Base;
class __declspec(align(16)) Vec3860
{
public:
    void SetFromMatrix(const Matrix_Base* m);
    void SetFromMatrixR(const Matrix_Base& m) { SetFromMatrix(&m); }
    float x, y, z, w;
    Vec3860& operator=(const Vec3860& o);
    void Normalize();
    void SetDiff(const Vec3860* a, const Vec3860* b);
    void Cross(const Vec3860* a, const Vec3860* b);
    Vec3860& Set(float x_, float y_, float z_, float w_);
    void SetProduct(const Vec3860& a, const Vec3860& b);
    void operator*=(const Vec3860& o);
    void Flatten(const Vec3860* v, const Vec3860* n);
    float Distance(const Plane& plane) const;
    void SetPlane(const Vec3860* n, const Vec3860* p);
    void FromEuler(const Vec3860& e);
    void SetPlaneR(const Vec3860& n, const Vec3860& p) { SetPlane(&n, &p); }
};
class __declspec(align(16)) VecW3860 : public Vec3860
{
public:
    VecW3860& operator=(const Vec3860& o) { Vec3860::operator=(o); return *this; }
};
#if defined(_MSC_VER)
struct Matrix_Base
#else
struct alignas(16) Matrix_Base
#endif
{
    Vec3860 m_0;
    Vec3860 m_10;
    VecW3860 m_20;
    VecW3860 m_pos;
    Matrix_Base() {}
    Matrix_Base(const Vec3860& q);
    void FromQuaternion_(const Vec3860* q, float s);
    void SetRot(const Vec3860& q) { FromQuaternion_(&q, 1.0f); }
};
extern "C" float DotProduct(const Vec3860* a, const Vec3860* b);

struct PMR_VIEW_ALIGN16 Hit3860 { float m_0[PMR_VIEW_SIZE(0x10, 0x18)]; float x, y, z; float m_4c[0x11]; };   // CollisionInfo (x/y/z: the normal)
struct Collisions_Process { u8 RayHitsTerrain_Aux3(const Vec3860* from, const Vec3860* dir, float* t, Hit3860* hit); };
inline float DotR(const Vec3860& a, const Vec3860& b) { return DotProduct(&a, &b); }
struct World3860 { u8 pad0[PMR_VIEW_SIZE(0xC0, 0xE8)]; Collisions_Process* m_c0; };

inline float Clamp3860(float v)
{
    if (v >= 1.0f) return 1.0f;
    if (v <= -1.0f) return -1.0f;
    return v;
}

class Thing_Critter
{
public:
    virtual void V0(); virtual void V1();
    virtual Matrix_Base* GetXform();
    PMR_CVGAP16 u8 pad10[PMR_CPAD(0x10, 0x18)];
    World3860* m_18;
    u8 pad1c[PMR_CPAD(0x1C, 0xA0)];
    Vec3860 m_rot;
    u8 padB0[PMR_CPAD(0xB0, 0x150)];
    Vec3860 m_150;
    u8 pad160[0x170 - 0x160];
    u8 m_170;
    u8 pad171[PMR_CPAD(0x171, 0x17C)];
    Vec3860* m_target;
    u8 pad180[PMR_CPAD(0x180, 0x50C)];
    float m_spin;
    float m_510;
    float m_514;
    u8 pad518[PMR_CPAD(0x518, 0x520)];
    u8 m_mode;
    u8 pad521[0x530 - 0x521];
    float m_heading;
    float m_pitch;
    float m_538;
    u8 pad53c[PMR_CPAD(0x53C, 0x58C)];
    float m_58c;
    u8 UpdateHeading();
    Collisions_Process* Coll() { return m_18->m_c0; }
};
PMR_COFFSET(Thing_Critter, m_rot, 0xA0);
PMR_COFFSET(Thing_Critter, m_150, 0x150);
PMR_COFFSET(Thing_Critter, m_target, 0x17C);
PMR_COFFSET(Thing_Critter, m_spin, 0x50C);
PMR_COFFSET(Thing_Critter, m_mode, 0x520);
PMR_COFFSET(Thing_Critter, m_58c, 0x58C);

// FUNCTION: PMR 0x00493860 // PSP: Thing_Critter::UpdateHeading()
u8 Thing_Critter::UpdateHeading()
{
    float dt = g_fDeltaTimeSec ;
    if ((m_mode == 5 || m_mode == 6) && m_170) {
        Matrix_Base base(m_150);
        float rate;
        if (m_spin != 0.0f)
            rate = m_spin;
        else
            rate = 25.0f;
        base.m_pos = GetXform()->m_pos;
        Vec3860 d;
        d.SetDiff(m_target, &GetXform()->m_pos);
        Vec3860 dir;
        dir.Flatten(&d, &base.m_10);
        dir.Normalize();
        float c = Clamp3860(DotProduct(&base.m_20, &dir));
        float angle = SafeAcos(c) * 57.295776f;
        Vec3860 cross;
        cross.Cross(&base.m_20, &dir);
        {
            Vec3860 plane;
            plane.SetPlane(&base.m_10, &((Vec3860&)Vector_Base::m_zero));
            if (cross.Distance((const Plane&)plane) < 0.0f)
                angle = -angle;
        }
        while (angle > 180.0f)
            angle -= 360.0f;
        while (angle < -180.0f)
            angle += 360.0f;
        if (m_heading > 0.0f && angle < 0.0f && fabsf(m_heading - angle) > 180.0f)
            angle += 360.0f;
        else if (m_heading < 0.0f && angle > 0.0f && fabsf(m_heading - angle) > 180.0f)
            angle = -180.0f - (180.0f - angle);
        if (angle < m_heading) {
            m_heading = m_heading - fabsf(rate) * dt;
            if (m_heading < angle)
                m_heading = angle;
        } else if (angle > m_heading) {
            m_heading = fabsf(rate) * dt + m_heading;
            if (m_heading > angle)
                m_heading = angle;
        }
        if (m_heading > 180.0f)
            m_heading = (m_heading - 180.0f) - 180.0f;
        else if (m_heading < -180.0f)
            m_heading = (m_heading + 180.0f) + 180.0f;
        Vec3860 r;
        Vec3860 q;
        {
            Vec3860 e;
            e.Set(0.0f, m_heading * 0.017453292f, 0.0f, 1.0f);
            q.FromEuler(e);
        }
        r = m_150;
        r *= q;
        Vec3860 from;
        from = base.m_pos;
        from.y += m_58c;
        Vec3860 down;
        down.Set(0.0f, -1.0f, 0.0f, 1.0f);
        float t = m_58c + 50.0f;
        Hit3860 hit;
        if (m_mode == 6 && Coll()->RayHitsTerrain_Aux3(&from, &down, &t, &hit)) {
            Matrix_Base m(r);
            GetXform()->m_20 = m.m_20;
            m_rot.SetFromMatrixR(*GetXform());
            if (GetXform()->m_10.x == hit.x && GetXform()->m_10.y == hit.y && GetXform()->m_10.z == hit.z) {
                m_538 = 0.0f;
            } else {
                m_538 = dt * 17.0f + m_538;
                if (GetXform()->m_10.x < hit.x) {
                    GetXform()->m_10.x += dt * m_538;
                    if (GetXform()->m_10.x > hit.x)
                        GetXform()->m_10.x = hit.x;
                } else if (GetXform()->m_10.x > hit.x) {
                    GetXform()->m_10.x -= dt * m_538;
                    if (GetXform()->m_10.x < hit.x)
                        GetXform()->m_10.x = hit.x;
                }
                if (GetXform()->m_10.y < hit.y) {
                    GetXform()->m_10.y += dt * m_538;
                    if (GetXform()->m_10.y > hit.y)
                        GetXform()->m_10.y = hit.y;
                } else if (GetXform()->m_10.y > hit.y) {
                    GetXform()->m_10.y -= dt * m_538;
                    if (GetXform()->m_10.y < hit.y)
                        GetXform()->m_10.y = hit.y;
                }
                if (GetXform()->m_10.z < hit.z) {
                    GetXform()->m_10.z += dt * m_538;
                    if (GetXform()->m_10.z > hit.z)
                        GetXform()->m_10.z = hit.z;
                } else if (GetXform()->m_10.z > hit.z) {
                    GetXform()->m_10.z -= dt * m_538;
                    if (GetXform()->m_10.z < hit.z)
                        GetXform()->m_10.z = hit.z;
                }
                GetXform()->m_10.Normalize();
            }
            GetXform()->m_0.Cross(&GetXform()->m_10, &GetXform()->m_20);
            GetXform()->m_20.Cross(&GetXform()->m_0, &GetXform()->m_10);
            GetXform()->m_0.Normalize();
            GetXform()->m_20.Normalize();
            m_rot.SetFromMatrix(GetXform());
            GetXform()->m_pos.y -= t;
            GetXform()->m_pos.y += m_58c + 0.5f;
            return 1;
        }
        else {
        Vec3860 r2;
        GetXform()->SetRot(r);
        m_rot.SetFromMatrixR(*GetXform());
        dir.Flatten(&d, &GetXform()->m_0);
        dir.Normalize();
        c = Clamp3860(DotR(GetXform()->m_20, dir));
        if (fabsf(m_heading - angle) < 60.0f)
            angle = SafeAcos(c) * 57.295776f;
        else
            angle = 0.0f;
        cross.Cross(&GetXform()->m_20, &dir);
        {
            Vec3860 plane2;
            plane2.SetPlaneR(GetXform()->m_0, ((Vec3860&)Vector_Base::m_zero));
            if (cross.Distance((const Plane&)plane2) < 0.0f)
                angle = -angle;
        }
        if (m_pitch > angle) {
            m_pitch = m_pitch - fabsf(rate) * dt;
            if (m_pitch < angle)
                m_pitch = angle;
        } else if (m_pitch < angle) {
            m_pitch = fabsf(rate) * dt + m_pitch;
            if (m_pitch > angle)
                m_pitch = angle;
        }
        if (m_pitch > 180.0f)
            m_pitch = m_pitch - 180.0f - 180.0f;
        else if (m_pitch < -180.0f)
            m_pitch = (m_pitch + 180.0f) + 180.0f;
        Vec3860 q2;
        {
            Vec3860 e2;
            e2.Set(m_pitch * 0.017453292f, m_heading * 0.017453292f, 0.0f, 1.0f);
            q2.FromEuler(e2);
        }
        r2 = m_150;
        r2 *= q2;
        GetXform()->SetRot(r2);
        m_rot = r2;
        }
        return 1;
    }
    if (m_spin != 0.0f) {
        float s = dt * m_spin;
        float a = fabsf(s);
        if (a > fabsf(m_514)) {
            s = m_spin < 0.0f ? -m_514 : m_514;
            m_514 = 0.0f;
            m_spin = 0.0f;
            m_510 = 0.0f;
        } else if (m_514 > 0.0f) {
            m_514 = m_514 - a;
        } else {
            m_514 = a + m_514;
        }
        Vec3860 e;
        e.y = s * 0.017453292f;
        e.x = 0.0f;
        e.z = 0.0f;
        Vec3860 q;
        q.FromEuler(e);
        e = GetXform()->m_pos;
        Vec3860 t;
        t.SetProduct(m_rot, q);
        m_rot = t;
        GetXform()->SetRot(m_rot);
        GetXform()->m_pos = e;
    }
    return 1;
}
