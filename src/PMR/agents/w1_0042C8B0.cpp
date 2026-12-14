#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/TimeHandler.h"
#include <math.h>
#include <string.h>

#include "pmr/Vector.h"
#include "pmr/Matrix.h"
inline float Dot42C8B0(const Vector* a, const Vector* b) { return DotProduct(*a, *b); }

struct S42C8B0_Params
{
    float m_fov;
    float m_height;
    float m_dist;
    u8 pad0c[8];
    float m_lift;
    float m_maxRoll;
};
struct S42C8B0_ParamRef { u32 m_0; S42C8B0_Params* m_4; };
struct C42C8B0_Info
{
    u8 pad0[0x14];
    float m_fov;
    u8 pad18[0x30 - 0x18];
    Vector m_lead;
    u8 pad40[0x60 - 0x40];
    Vector m_target;
    u8 pad70[0x10];
    float m_steer;
    u8 pad84[4];
    S42C8B0_ParamRef* m_88;
    u8 pad8c[4];
    float m_90;
    u8 m_snap;
    u8 m_useFov;
    u8 pad96[2];
    float m_axisTarget;
    u8 m_offset;
    u8 pad9d[3];
    float m_offsetY;
    float m_offsetZ;
    u8 pada8[8];
};
struct C42C8B0_Sphere { Vector m_c; };   // radius in m_c.w
struct C42C8B0_Hit
{
    u8 pad0[PMR_VIEW_SIZE(0x30, 0x50)];
    Vector m_pos;
    Vector m_normal;
    u8 pad50[0x30];
    float m_t;
    u8 pad84[0xC];
};
class C42C8B0_MaskSrc { public: virtual void V0(); virtual void V1(); virtual void V2(); virtual u32 Mask(); };
namespace CollisionLib { class CollisionManager
{
public:
    bool SphereCollides(const C42C8B0_Sphere* s, const Vector* to, float t, C42C8B0_Hit* hit, int a, u32 mask);
}; }
struct C42C8B0_Coll { u8 pad0[PMR_VIEW_SIZE(0x1C, 0x20)]; C42C8B0_MaskSrc m_1c; u8 pad20[PMR_VIEW_SIZE(0x20, 0x28)]; CollisionLib::CollisionManager m_40; };
struct C42C8B0_World { u8 pad0[PMR_VIEW_SIZE(0xC0, 0xE8)]; C42C8B0_Coll* m_c0; };
class C42C8B0_Obj
{
public:
    virtual void V0(); virtual void V1();
    virtual Matrix* GetMatrix();
    virtual Vector* GetVel();
    virtual void V4(); virtual void V5(); virtual void V6(); virtual void V7();
    virtual void V8();
#if !defined(_MSC_VER)
    virtual ~C42C8B0_Obj();
#endif
    virtual void V9(); virtual void V10(); virtual void V11();
    virtual void V12(); virtual void V13(); virtual void V14(); virtual void V15();
    virtual void V16(); virtual void V17(); virtual void V18(); virtual void V19();
    virtual void V20(); virtual void V21(); virtual void V22();
    virtual void GetCamInfo(int mode, C42C8B0_Info* info);
    u8 pad4[PMR_VIEW_SIZE(0x14, 0x28)];
    C42C8B0_World* m_18;
};
struct S42C8B0_Owner { u8 pad0[PMR_PLAYER_THING]; C42C8B0_Obj* m_44; u8 m_48[8]; u8 m_50; };
struct S42C8B0_Axis { float m_pos; float m_vel; float m_rest[4]; };
void ApproachLimitSmooth(S42C8B0_Axis* a, float target);
float SafeAsin(float x);
__forceinline void WrapAngle(float& a)
{
    if (a <= -3.1415925f)
        a += 6.283185f;
    if (a > 3.1415925f)
        a -= 6.283185f;
}

class PMRKartCamera
{
public:
    void BaseUpdate();
    void FOVWarp(float steer, float target);
    virtual bool IsOfType(u32 type);
    virtual u32 GetTypeID();
    virtual class Player_Base* GetPlayer();
    virtual void Heartbeat();
    Vector m_10;
    Vector m_20;
    Vector m_30;
    Vector m_40;
    float m_50;
    u8 pad54[0xC];
    S42C8B0_Owner* m_60;
    u8 pad64[PMR_VIEW_SIZE(0x10, 0x0C)];
    float m_74;
    u8 pad78[4];
    S42C8B0_Axis m_7c;
    float m_94;
    u8 pad98[0x14];
    u8 m_ac;
};

// FUNCTION: PMR 0x0042C8B0 // PSP: PMRKartCamera::Heartbeat()
void PMRKartCamera::Heartbeat()
{
    BaseUpdate();
    C42C8B0_Obj* o = m_60->m_44;
    if (!o)
        return;
    C42C8B0_World* world = o->m_18;
    Vector up;
    up(0.0f, 1.0f, 0.0f, 1.0f);
    C42C8B0_Info info;
    memset(&info, 0, sizeof(info));
    u8 mode = m_60->m_50;
    o->GetCamInfo(mode, &info);
    S42C8B0_Params* prm = info.m_88->m_4;
    float fov = prm->m_fov;
    Vector offset;
    float dist = prm->m_dist;
    float h = -prm->m_height;
    offset(0.0f, dist, h, 1.0f);
    static float s_offsetLen = offset.Magnitude();
    if (!info.m_snap)
    {
        if (m_ac)
        {
            float fx = o->GetMatrix()->m[2][0];
            float fz = o->GetMatrix()->m[2][2];
            m_ac = 0;
            m_74 = atan2f(fz, fx);
        }
        if (info.m_offset)
        {
            offset.y = info.m_offsetY;
            offset.z = -info.m_offsetZ;
        }
        if (info.m_useFov)
            fov = info.m_fov;
        ApproachLimitSmooth(&m_7c, info.m_axisTarget);
        float fx = o->GetMatrix()->m[2][0];
        float heading = atan2f(o->GetMatrix()->m[2][2], fx);
        float upY = o->GetMatrix()->m[1][1];
        float target = ((0.5f > upY ? 0.5f : upY) - 0.4f) * m_7c.m_pos * 0.26f + heading;
        Quaternion yaw;
        yaw(up, 1.5707963f - m_74);
        float speed = o->GetVel()->Magnitude();
        float align = fabsf(Dot42C8B0(o->GetVel(), (Vector*)o->GetMatrix()->m[0]));
        float side = 0.0f;
        float gain = 1.0f;
        if (speed > 0.01f)
        {
            side = o->GetVel()->y / speed;
            if (speed < 60.0f)
                side = (speed * (1.0f / 60.0f)) * side;
        }
        if (info.m_90 > 0.0f && o->GetMatrix()->m[2][1] < 0.0f)
            gain = align * 0.022f + 1.0f;
        if (side > 1.0f)
            side = 1.0f;
        else if (side < -1.0f)
            side = -1.0f;
        float roll = SafeAsin(side) * -0.85f;
        if (m_74 > target + 3.1415925f)
        {
            float a = m_74;
            do
                a -= 6.283185f;
            while (a > target + 3.1415925f);
            m_74 = a;
        }
        if (m_74 < target - 3.1415925f)
        {
            float a = m_74;
            do
                a += 6.283185f;
            while (a < target - 3.1415925f);
            m_74 = a;
        }
        if (info.m_90 > 0.0f)
        {
            if (m_74 < target)
            {
                m_74 += g_fDeltaTimeSec  * 3.5f;
                if (m_74 > target)
                    m_74 = target;
            }
            else if (m_74 > target)
            {
                m_74 -= g_fDeltaTimeSec  * 3.5f;
                if (m_74 < target)
                    m_74 = target;
            }
        }
        float maxRoll = prm->m_maxRoll * 3.1415925f;
        if (roll > maxRoll)
            roll = maxRoll;
        m_94 = (roll - m_94) * gain * g_fDeltaTimeSec  + m_94;
        WrapAngle(m_94);
        Vector axis;
        axis(1.0f, 0.0f, 0.0f, 1.0f);
        Quaternion pitch;
        pitch(axis, m_94);
        Quaternion rot;
        rot.Multiply(yaw, pitch);
        Matrix mat;
        mat.FromQuaternion_(rot, 1.0f);
        *(Vector*)mat.m[3] = info.m_target;
        m_40.Transform(offset, mat);
        Vector from;
        from(info.m_lead.x * 0.75f + info.m_target.x, info.m_lead.y * 0.75f + info.m_target.y,
                 info.m_lead.z * 0.75f + info.m_target.z, 1.0f);
        Vector dir;
        dir(m_40.x - from.x, m_40.y - from.y, m_40.z - from.z, 1.0f);
        C42C8B0_Sphere s;
        s.m_c = from;
        C42C8B0_Coll* coll = world->m_c0;
        s.m_c.w = 0.75f;
        C42C8B0_Hit hit;
        if (coll->m_40.SphereCollides(&s, &dir, 1.0f, &hit, 0, PMR_COLLPART_SLOT3(coll->m_1c, Mask)))
        {
            Vector n;
            n = hit.m_normal;
            float len = dir.Magnitude();
            dir.Normalize();
            dir.Flatten(n);
            m_40.x = dir.x * (1.0f - hit.m_t) * len + hit.m_pos.x;
            m_40.y = dir.y * (1.0f - hit.m_t) * len + hit.m_pos.y;
            m_40.z = dir.z * (1.0f - hit.m_t) * len + hit.m_pos.z;
        }
        m_30.x = info.m_target.x - m_40.x;
        m_30.y = info.m_target.y - m_40.y;
        m_30.z = info.m_target.z - m_40.z;
        m_30.Normalize();
        m_30.y += prm->m_lift;
        m_30.Normalize();
        m_10.Cross(up, m_30);
        m_20.Cross(m_30, m_10);
        m_10.Normalize();
        m_20.Normalize();
        FOVWarp(fov * 0.017453292f, info.m_steer);
    }
    else
    {
        S42C8B0_Params* p = info.m_88->m_4;
        m_30.x = o->GetMatrix()->m[3][0] - m_40.x;
        m_30.y = o->GetMatrix()->m[3][1] - m_40.y;
        m_30.z = o->GetMatrix()->m[3][2] - m_40.z;
        m_30.Normalize();
        m_10.Cross(up, m_30);
        m_20.Cross(m_30, m_10);
        m_10.Normalize();
        m_20.Normalize();
        m_50 = p->m_fov * 0.017453292f;
        m_ac = 1;
    }
}
