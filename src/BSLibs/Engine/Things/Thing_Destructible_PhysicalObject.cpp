#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include <math.h>
#include <string.h>
#include "pmr/TimeHandler.h"
#include "pmr/Singleton.h"
#include "pmr/ThingManager_Process.h"
#include "pmr/Thing_Destructible.h"
#include "pmr/Script_Destructible.h"

namespace sbi { class DistributedInterval { public: bool DoInterval(u32 id); }; }
namespace CollisionLib {
class CollisionActor_Base;
class PMR_VIEW_ALIGN16 CollisionQuery
{
public:
    u32 m_data[PMR_SIZEOF_CollisionQuery / 4];
    void Init(Script_CollisionProperties* props, const Matrix* m, const Vector* pos, float radius,
              CollisionActor_Base* actor, u32 mask, int type);
};
}

static inline bool ThingFlag(const Thing_Base* t, int bit) { return ((t->m_thingFlags >> bit) & 1) != 0; }
// The velocity of the body at a point: its velocity plus the angular velocity across the arm.
static __forceinline void PointVelocity(Thing_Destructible_PhysicalObject* t, const Vector& pos, Vector& out)
{
    Vector d;
    d.Sub(pos, *(Vector*)t->GetMatrix()->m[3]);
    Vector c;
    c.Cross(t->m_angularVelocity, d);
    out.Add(*t->GetVelocity(), c);
}

// FUNCTION: PMR 0x00485180 // PSP: Thing_Destructible_PhysicalObject::GetInverseLocalInertiaTensor(Vector*)
void Thing_Destructible_PhysicalObject::GetInverseLocalInertiaTensor(Vector* out)
{
    *out = m_inverseBodyInertia;
}

// FUNCTION: PMR 0x004851A0 // PSP: Thing_Destructible_PhysicalObject::CollideWithRay(Vector*, Vector*, float, CollisionLib::CollisionInfo*)
float Thing_Destructible_PhysicalObject::CollideWithRay(Vector* from, Vector* dir, float maxDist, CollisionLib::CollisionInfo* info)
{
    float r = maxDist;
    Collisions_Process* coll = m_pThingManager->m_pCollisions;
    if (coll)
    {
        r = coll->PhysicalProperties_CollideWithRay(m_pScript->m_pPhysicalProperties, GetMatrix(), from, dir, maxDist, info);
        if (info && r < maxDist)
            PointVelocity(this, info->m_point, info->m_velocity);
    }
    return r;
}

// FUNCTION: PMR 0x00485250 // PSP: Thing_Destructible_PhysicalObject::GetAttachmentVelocity(const Vector&, Vector&)
void Thing_Destructible_PhysicalObject::GetAttachmentVelocity(const Vector& pos, Vector& out)
{
    PointVelocity(this, pos, out);
}

// FUNCTION: PMR 0x004852B0 // PSP: Thing_Destructible_PhysicalObject::GetAngularVelocity(Vector*)
void Thing_Destructible_PhysicalObject::GetAngularVelocity(Vector* out)
{
    Vector a;
    a.InvTransformOrientation(m_angularMomentum, *GetMatrix());
    Vector b;
    b.Mul(m_inverseBodyInertia, a);
    out->TransformOrientation(b, *GetMatrix());
}

// FUNCTION: PMR 0x00485310 // PSP: Thing_Destructible_PhysicalObject::RefreshAngularVelocity()
void Thing_Destructible_PhysicalObject::RefreshAngularVelocity()
{
    GetAngularVelocity(&m_angularVelocity);
}

// FUNCTION: PMR 0x00485320 // PSP: Thing_Destructible_PhysicalObject::ProcessForce(Vector*, Vector*, float)
void Thing_Destructible_PhysicalObject::ProcessForce(Vector* pos, Vector* force, float scale)
{
    Vector vel;
    vel = *GetVelocity();
    Vector f;
    f.Scale(*force, scale);
    Vector r;
    r.Sub(*pos, *(Vector*)GetMatrix()->m[3]);
    vel.Align(*force);
    Vector spin;
    spin.Cross(m_angularVelocity, r);
    Vector pointVel;
    pointVel.Add(*GetVelocity(), spin);
    Vector torque;
    torque.Cross(r, f);
    m_force.x += f.x;
    m_force.y += f.y;
    m_force.z += f.z;
    m_torque.x += torque.x;
    m_torque.y += torque.y;
    m_torque.z += torque.z;
}

// FUNCTION: PMR 0x00485420 // PSP: Thing_Destructible_PhysicalObject::ComputeForces()
void Thing_Destructible_PhysicalObject::ComputeForces()
{
    Script_Physical_Properties* props = m_pScript->m_pPhysicalProperties;
    m_force.Zero();
    m_torque.Zero();
    m_force.y += props->m_gravity * props->m_mass;
    float drag = props->m_angularDrag;
    m_torque.x -= drag * m_angularVelocity.x;
    m_torque.y -= drag * m_angularVelocity.y;
    m_torque.z -= drag * m_angularVelocity.z;
}

// FUNCTION: PMR 0x004854A0 // PSP: Thing_Destructible_PhysicalObject::IntegrateNonLateral()
void Thing_Destructible_PhysicalObject::IntegrateNonLateral()
{
    float s = g_fDeltaTimeSec / m_pScript->m_pPhysicalProperties->m_mass;
    GetVelocity()->x += s * m_force.x;
    GetVelocity()->y += s * m_force.y;
    GetVelocity()->z += s * m_force.z;
    m_angularMomentum.x += g_fDeltaTimeSec * m_torque.x;
    m_angularMomentum.y += g_fDeltaTimeSec * m_torque.y;
    m_angularMomentum.z += g_fDeltaTimeSec * m_torque.z;
    m_force.Zero();
    m_torque.Zero();
    GetAngularVelocity(&m_angularVelocity);
}

// FUNCTION: PMR 0x00485580 // PSP: Thing_Destructible_PhysicalObject::GetInverseWorldInertiaTensor(Matrix*)
void Thing_Destructible_PhysicalObject::GetInverseWorldInertiaTensor(Matrix* out)
{
    Matrix s;
    s = Matrix_Base::m_identity;
    Matrix rt;
    rt.Transpose3x3(*GetMatrix());
    s.m[0][0] = m_inverseBodyInertia.x;
    s.m[1][1] = m_inverseBodyInertia.y;
    s.m[2][2] = m_inverseBodyInertia.z;
    Matrix sr;
    sr.Multiply3x3(s, *GetMatrix());
    out->Multiply3x3(rt, sr);
}

// FUNCTION: PMR 0x00485610 // PSP: Thing_Destructible_PhysicalObject::ProcessImpulse(Vector*, Vector*, Vector*, float)
void Thing_Destructible_PhysicalObject::ProcessImpulse(Vector* normal, Vector* pos, Vector* velocity, float restitution)
{
    Vector v;
    v = *velocity;
    Vector r;
    r.Sub(*pos, *(Vector*)GetMatrix()->m[3]);
    float vn = DotProduct(v, *normal);
    float k = -((restitution * m_pScript->m_pPhysicalProperties->m_pSurfaceScript->m_restitution + 1.0f) * vn);
    Vector c1;
    c1.Cross(r, *normal);
    Vector t;
    t.InvTransformOrientation(c1, *GetMatrix());
    Vector t2;
    t2.x = t.x * m_inverseBodyInertia.x;
    t2.y = t.y * m_inverseBodyInertia.y;
    t2.z = t.z * m_inverseBodyInertia.z;
    Vector u;
    u.TransformOrientation(t2, *GetMatrix());
    Vector c2;
    c2.Cross(u, r);
    float d = DotProduct(c2, *normal);
    float j = k / (1.0f / m_pScript->m_pPhysicalProperties->m_mass + d);
    Vector imp;
    imp.x = j * normal->x;
    imp.y = j * normal->y;
    imp.z = j * normal->z;
    GetVelocity()->x += imp.x / m_pScript->m_pPhysicalProperties->m_mass;
    GetVelocity()->y += imp.y / m_pScript->m_pPhysicalProperties->m_mass;
    GetVelocity()->z += imp.z / m_pScript->m_pPhysicalProperties->m_mass;
    GetMatrix()->m[3][0] += normal->x * 0.03f;
    GetMatrix()->m[3][1] += normal->y * 0.03f;
    GetMatrix()->m[3][2] += normal->z * 0.03f;
    Vector c3;
    c3.Cross(r, imp);
    m_angularMomentum.x += c3.x;
    m_angularMomentum.y += c3.y;
    m_angularMomentum.z += c3.z;
    GetAngularVelocity(&m_angularVelocity);
}

// FUNCTION: PMR 0x00485830 // PSP: Thing_Destructible_PhysicalObject::PreMove_Internal(char)
void Thing_Destructible_PhysicalObject::PreMove_Internal(char first)
{
    if (!first && !ThingFlag(this, 4))
    {
        ComputeForces();
        IntegrateNonLateral();
    }
}

// FUNCTION: PMR 0x00485860 // PSP: Thing_Destructible_PhysicalObject::Move_Internal(char)
void Thing_Destructible_PhysicalObject::Move_Internal(char paused)
{
    if (paused)
        return;
    if (!(m_thingFlags & 0xC10))
    {
        u32 iter = 0;
        float t = 0.0f;
        if (Singleton<sbi::DistributedInterval>::pSingleton->DoInterval(m_124))
            m_rotation.Normalize();
        do
        {
            float step = g_fDeltaTimeSec - t;
            CollisionLib::CollisionInfo hit;
            bool touched = HitsTerrain(&step, &hit);
            GetMatrix()->m[3][0] += step * GetVelocity()->x;
            GetMatrix()->m[3][1] += step * GetVelocity()->y;
            GetMatrix()->m[3][2] += step * GetVelocity()->z;
            m_thingFlags |= 0x4000;
            DynamicRotation(step);
            hit.m_a.m_pThing = this;
            hit.m_b.m_pThing = 0;
            if (touched)
            {
                Vector n;
                n = hit.m_normal;
                float invM = 1.0f / hit.m_a.GetThing()->GetMass();
                float vn = (DotProduct(n, *hit.m_a.GetThing()->GetVelocity()));
                float eA = hit.m_a.GetThing()->GetSurfaceScript()->m_restitution;
                float eB = hit.m_pSurface->m_restitution;
                float f = hit.m_a.GetThing()->GetSurfaceScript()->m_friction * hit.m_pSurface->m_friction * 0.3f;
                Vector back;
                back.x = -GetVelocity()->x;
                back.y = -GetVelocity()->y;
                back.z = -GetVelocity()->z;
                if (back.MagnitudeSquared() > 0.0f)
                {
                    if (f > 1.0f)
                        f = 1.0f;
                    back.Normalize();
                    n.x = n.x * (1.0f - f) + back.x * f;
                    n.y = n.y * (1.0f - f) + back.y * f;
                    n.z = n.z * (1.0f - f) + back.z * f;
                    n.Normalize();
                    hit.m_normal(n, 1.0f);
                }
                Vector r;
                r.Sub(hit.m_point, *(Vector*)hit.m_a.GetThing()->GetMatrix()->m[3]);
                Vector c;
                c.Cross(r, n);
                Vector inertia;
                hit.m_a.GetThing()->GetInverseLocalInertiaTensor(&inertia);
                Vector lc;
                lc.InvTransformOrientation(c, *hit.m_a.GetThing()->GetMatrix());
                Vector li;
                li.x = inertia.x * lc.x;
                li.y = inertia.y * lc.y;
                li.z = inertia.z * lc.z;
                Vector wc;
                wc.TransformOrientation(li, *hit.m_a.GetThing()->GetMatrix());
                Vector tc;
                tc.Cross(wc, r);
                float d = DotProduct(tc, n);
                vn *= -(eB * eA + 1.0f);
                float j = vn / (DotProduct(n, n) * invM + d);
                GetMatrix()->m[3][0] += n.x * 0.03f;
                GetMatrix()->m[3][1] += n.y * 0.03f;
                GetMatrix()->m[3][2] += n.z * 0.03f;
                DynamicCollideImpact(&hit, j, 0);
            }
            if (*(u8*)&m_thingFlags & 1)
                t = g_fDeltaTimeSec;
            if (iter++ > 6)
                t = g_fDeltaTimeSec;
            t += step;
        } while (t < g_fDeltaTimeSec);
    }
    Thing_Destructible::Move_Internal(false);
}

// FUNCTION: PMR 0x00485D20 // PSP: Thing_Destructible_PhysicalObject::DynamicCollideImpact(CollisionLib::CollisionInfo*, float, int)
void Thing_Destructible_PhysicalObject::DynamicCollideImpact(CollisionLib::CollisionInfo* info, float impulse, int damage)
{
    if (!(*(u8*)&m_thingFlags & 1))
    {
        Vector n;
        n = info->m_normal;
        Vector p;
        p = info->m_point;
        float s = impulse / m_pScript->m_pPhysicalProperties->m_mass;
        if (damage > m_pScript->m_pPhysicalProperties->m_armour)
            SetHitPoints(GetHitPoints() + (m_pScript->m_pPhysicalProperties->m_armour - damage), 0);
        if (m_canSettle && n.y > 0.9f && fabsf(s) < 2.0f &&
            (!info->m_b.GetThing() || ((u8)(info->m_b.GetThing()->m_thingFlags >> 4) & 1)))
        {
            float wsum = 0.0f;
            Vector acc(0.0f, 0.0f, 0.0f, 0.0f);
            Plane plane;
            plane(n, info->m_point);
            switch (m_pScript->m_pPhysicalProperties->m_collisionType)
            {
            case 0:
            case 8:
                for (u32 i = 0; i < 8; i++)
                {
                    float d = ((Vector&)m_pOBox->m_corners[i]).Distance(plane);
                    if (d < 0.15f)
                    {
                        float w = (0.15f - d) * 6.6666665f;
                        wsum += w;
                        acc.x += w * m_pOBox->m_corners[i].x;
                        acc.y += w * m_pOBox->m_corners[i].y;
                        acc.z += w * m_pOBox->m_corners[i].z;
                    }
                }
                break;
            case 1:
            case 6:
            {
                ConvexHull* hull = (ConvexHull*)m_pScript->m_pPhysicalProperties->m_pShapeData;
                for (u32 i = 0; i < hull->m_pointCount; i++)
                {
                    float d = m_pConvexHull->m_points[i].Distance(plane);
                    if (d < 0.15f)
                    {
                        float w = (0.15f - d) * 6.6666665f;
                        wsum += w;
                        acc.x += w * m_pConvexHull->m_points[i].x;
                        acc.y += w * m_pConvexHull->m_points[i].y;
                        acc.z += w * m_pConvexHull->m_points[i].z;
                    }
                }
                break;
            }
            }
            if (wsum >= 3.0f)
            {
                Vector t;
                t = info->m_normal;
                m_angularMomentum.Flatten(t);
                GetAngularVelocity(&m_angularVelocity);
                if (m_angularVelocity.MagnitudeSquared() < 1.0f && GetVelocity()->MagnitudeSquared() < 25.0f)
                {
                    Thing_Destructible_InitData init;
                    init.m_position = *(Vector*)GetMatrix()->m[3];
                    init.m_collides = 0;
                    init.m_5c = 0;
                    init.m_velocity.Zero();
                    init.m_pScript = m_pScript;
                    init.m_rotation = m_rotation;
                    init.m_angularVelocity = m_angularVelocity;
                    init.m_team = m_team;
                    init.m_4 = 0;
                    init.m_animationIndex = 0;
                    m_pThingManager->CreateThing(this, 0x129A4A7E, &init);
                    Release();
                }
            }
        }
        {
        GetVelocity()->x += n.x * s;
        GetVelocity()->y += n.y * s;
        GetVelocity()->z += n.z * s;
        Vector r;
        r.Sub(p, *(Vector*)GetMatrix()->m[3]);
        Vector j;
        j.Scale(n, impulse);
        Vector c;
        c.Cross(r, j);
        m_angularMomentum.x += c.x;
        m_angularMomentum.y += c.y;
        m_angularMomentum.z += c.z;
        c.InvTransformOrientation(m_angularMomentum, *GetMatrix());
        r.x = c.x * m_inverseBodyInertia.x;
        r.y = c.y * m_inverseBodyInertia.y;
        r.z = c.z * m_inverseBodyInertia.z;
        float l = r.MagnitudeSquared();
        if (l > 10000.0f)
        {
            float k = 100.0f / sqrtf(l);
            r.x *= k;
            r.y *= k;
            r.z *= k;
            c.x = r.x / m_inverseBodyInertia.x;
            c.y = r.y / m_inverseBodyInertia.y;
            c.z = r.z / m_inverseBodyInertia.z;
            m_angularMomentum.TransformOrientation(c, *GetMatrix());
        }
        GetAngularVelocity(&m_angularVelocity);
        }
    }
}

// FUNCTION: PMR 0x00486220 // PSP: Thing_Destructible_PhysicalObject::DynamicRotation(float)
void Thing_Destructible_PhysicalObject::DynamicRotation(float dt)
{
    Collisions_Process* c = m_pThingManager->m_pCollisions;
    if (!c || ThingFlag(this, 4) || IsReleased())
        return;
    float t = dt;
    Vector axis;
    axis = m_angularVelocity;
    float len = axis.Magnitude();
    if (len > 0.0001f)
    {
        axis.x *= 1.0f / len;
        axis.y *= 1.0f / len;
        axis.z *= 1.0f / len;
    }
    Quaternion q;
    q(axis, len * t);
    Quaternion r;
    r.Multiply(q, m_rotation);
    Matrix mat;
    mat.FromQuaternion_(r, 1.0f);
    mat.m[3][0] = GetMatrix()->m[3][0];
    mat.m[3][1] = GetMatrix()->m[3][1];
    mat.m[3][2] = GetMatrix()->m[3][2];
    if (!ThingFlag(this, 12))
    {
        switch (m_pScript->m_pPhysicalProperties->m_collisionType)
        {
        case 0:
        case 8:
        {
            BoundingBox* shape = m_pScript->m_pPhysicalProperties->m_pBoundingBox;
            CollisionLib::OBox box;
            CollisionLib::CollisionQuery query;
            CollisionLib::OBox* cur;
            if (m_pScript->m_pPhysicalProperties->m_collisionType == 0)
                cur = (CollisionLib::OBox*)GetOrientedCollision();
            else
                cur = ((Script_OuterBox*)GetOrientedCollision())->m_pOBox;
            c->BuildOOB(*shape, mat, box);
            for (int i = 0; i < 8; i++)
            {
                if (t > 0.00005f)
                {
                    float inv = 1.0f / dt;
                    CollisionLib::CollisionInfo hit;
                    bool hitSomething = false;
                    memset(&hit, 0, sizeof(hit));
                    Vector vel;
                    vel.x = (box.m_corners[i].x - cur->m_corners[i].x) * inv;
                    vel.y = (box.m_corners[i].y - cur->m_corners[i].y) * inv;
                    vel.z = (box.m_corners[i].z - cur->m_corners[i].z) * inv;
                    m_thingFlags |= 0x1000;
                    if (!ThingFlag(this, 13))
                        hitSomething = c->RayHitsTerrain_Aux3(&cur->m_corners[i], &vel, &t, &hit);
                    m_thingFlags &= ~0x1000;
                    if (hitSomething)
                    {
                        Vector n;
                        n = hit.m_normal;
                        ProcessImpulse(&n, &hit.m_point, &vel, hit.m_pSurface->m_restitution);
                    }
                }
            }
            query.Init(0, 0, 0, 0, this, 0, 0);
            m_rotation = r;
            { Matrix* x = GetMatrix(); *x = mat; }
            *m_pOBox = box;
            m_pOBox->m_pAxisZ = (Vector*)GetMatrix()->m[2];
            m_pOBox->m_pMatrix = GetMatrix();
            m_pOBox->m_pAxisY = (Vector*)GetMatrix()->m[1];
            m_thingFlags &= ~0x4000;
            return;
        }
        case 1:
        case 2:
        case 7:
            m_rotation = r;
            { Matrix* x = GetMatrix(); *x = mat; }
            return;
        default:
            return;
        }
    }
    m_rotation = r;
    { Matrix* x = GetMatrix(); *x = mat; }
}

// FUNCTION: PMR 0x004865C0 // PSP: Thing_Destructible_PhysicalObject::InitInverseBodyInertiaTensor()
void Thing_Destructible_PhysicalObject::InitInverseBodyInertiaTensor()
{
    Script_Physical_Properties* props = m_pScript->m_pPhysicalProperties;
    switch (props->m_collisionType)
    {
    case 0:
    {
        BoundingBox box;
        box = *props->m_pBoundingBox;
        float zz = box.b.z * box.b.z;
        float yy = box.b.y * box.b.y;
        m_inverseBodyInertia.x = 1.0f / ((yy + zz) * m_pScript->m_pPhysicalProperties->m_inertia[0] * m_pScript->m_pPhysicalProperties->m_mass);
        float xx = box.b.x * box.b.x;
        m_inverseBodyInertia.y = 1.0f / ((xx + zz) * m_pScript->m_pPhysicalProperties->m_inertia[1] * m_pScript->m_pPhysicalProperties->m_mass);
        m_inverseBodyInertia.z = 1.0f / ((xx + yy) * m_pScript->m_pPhysicalProperties->m_inertia[2] * m_pScript->m_pPhysicalProperties->m_mass);
        break;
    }
    case 2:
        m_inverseBodyInertia.x = 1.0f / (m_pScript->m_pPhysicalProperties->m_inertia[0] * m_pScript->m_pPhysicalProperties->m_mass * m_pScript->m_pPhysicalProperties->m_radius * m_pScript->m_pPhysicalProperties->m_radius);
        m_inverseBodyInertia.y = 1.0f / (m_pScript->m_pPhysicalProperties->m_inertia[1] * m_pScript->m_pPhysicalProperties->m_mass * m_pScript->m_pPhysicalProperties->m_radius * m_pScript->m_pPhysicalProperties->m_radius);
        m_inverseBodyInertia.z = 1.0f / (m_pScript->m_pPhysicalProperties->m_inertia[2] * m_pScript->m_pPhysicalProperties->m_mass * m_pScript->m_pPhysicalProperties->m_radius * m_pScript->m_pPhysicalProperties->m_radius);
        break;
    case 7:
    {
        m_inverseBodyInertia.x = 1.0f / (GetRadius() * m_pScript->m_pPhysicalProperties->m_inertia[0] * m_pScript->m_pPhysicalProperties->m_mass);
        m_inverseBodyInertia.y = 1.0f / (GetRadius() * m_pScript->m_pPhysicalProperties->m_inertia[1] * m_pScript->m_pPhysicalProperties->m_mass);
        m_inverseBodyInertia.z = 1.0f / (GetRadius() * m_pScript->m_pPhysicalProperties->m_inertia[2] * m_pScript->m_pPhysicalProperties->m_mass);
        break;
    }
    default:
        m_inverseBodyInertia.x = 1.0f;
        m_inverseBodyInertia.y = 1.0f;
        m_inverseBodyInertia.z = 1.0f;
        break;
    case 1:
        break;
    }
}

// FUNCTION: PMR 0x00486780 // PSP: Thing_Destructible_PhysicalObject::Init_Internal(void*)
char Thing_Destructible_PhysicalObject::Init_Internal(void* data)
{
    Thing_Destructible_InitData* init = (Thing_Destructible_InitData*)data;
    init->m_position.y += 0.2f;
    m_rotationDone = false;
    if (Thing_Destructible::Init_Internal(init))
    {
        m_thingFlags &= ~0x18;
        InitInverseBodyInertiaTensor();
        Vector w;
        w.InvTransformOrientation(init->m_angularVelocity, *GetMatrix());
        Vector v;
        v.x = w.x / m_inverseBodyInertia.x;
        v.y = w.y / m_inverseBodyInertia.y;
        v.z = w.z / m_inverseBodyInertia.z;
        m_angularMomentum.TransformOrientation(v, *GetMatrix());
        m_pTrack = 0;
        m_canSettle = true;
        m_thingFlags = (m_thingFlags & ~0x2400) | 0x8000;
        return true;
    }
    return false;
}
