#include "pmr/types.h"
#include "pmr/CritterLayout.h"
#include "pmr/ViewSize.h"
#include "pmr/TimeHandler.h"
#include "pmr/math_util.h"
#include <math.h>
#include <string.h>

struct Matrix_Base;
struct Normal6920;
class __declspec(align(16)) Vector
{
public:
    float x, y, z, w;
    Vector() {}
    Vector(float x_, float y_, float z_, float w_);
    Vector& operator=(const Vector& o);
    Vector& operator=(const Normal6920& o);
    Vector& SetIdentity();
    void Normalize();
    void Add(const Vector* o);
    void Sub(const Vector* o);
    void SetDiff(const Vector* a, const Vector* b);
    void Scale(float s);
    void SetScaled(const Vector* v, float s);
    void SetCross(const Vector* a, const Vector* b);
    void TransformOrientation(const Vector* v, const Matrix_Base* m);
    void SetFromMatrix(const Matrix_Base* m);
    void SetAxisAngle(const Vector* axis, float angle);
    void SetProduct(const Vector* a, const Vector* b);
    void Flatten(const Vector* n);
};
class __declspec(align(16)) VecW6920 : public Vector
{
public:
    VecW6920& operator=(const Vector& o) { Vector::operator=(o); return *this; }
};
struct __declspec(align(16)) Normal6920 { float x, y, z, w; };
float DotProduct(const Vector* a, const Vector* b);
inline float DotR(const Vector& a, const Vector& b) { return DotProduct(&a, &b); }
extern "C" u32 TimeGetTime();

#if defined(_MSC_VER)
struct Matrix_Base
#else
struct alignas(16) Matrix_Base
#endif
{
    Vector m_right;
    Vector m_up;
    Vector m_fwd;
    VecW6920 m_pos;
    void FromQuaternion_(const Vector* q, float scale);
    void SetRot(const Vector& q) { FromQuaternion_(&q, 1.0f); }
};
class Entity6920
{
public:
    virtual void V0(); virtual void V1(); virtual void V2();
    virtual VecW6920* GetVelocity();
};
struct Hit6920
{
    int m_0;
    Entity6920* m_obj;
    u8 pad8[PMR_VIEW_SIZE(0x10, 0x18)];
    __w64 unsigned int m_18;
    u8 pad1C[PMR_VIEW_SIZE(0x40 - 0x1C, 0x30)];
    Normal6920 m_normal;
    u8 pad50[0x40];
    Entity6920* Obj() { return m_0 == 0 ? m_obj : 0; }
};
class Collisions_Process
{
public:
    u8 RayHitsTerrain_Aux3(const Vector* from, const Vector* move, float* frac, Hit6920* hit);
    u8 SphereHitsTerrain(const Vector* from, const Vector* move, float radius, float* frac, Hit6920* hit);
};
struct World6920 { u8 pad0[PMR_VIEW_SIZE(0xC0, 0xE8)]; Collisions_Process* m_c0; };
struct MoveSub6920 { u8 m_0; };
struct MoveDef6920
{
    u8 pad0[PMR_VIEW_SIZE(0xF, 0x1B)];   // (Script_Cr_Step)
    u8 m_mode;
    u8 pad10[PMR_VIEW_SIZE(0x14, 0x24)];
    MoveSub6920* m_24;
    u8 pad28[PMR_VIEW_SIZE(0x10, 0x18)];
    float m_38;
};
struct BumpDef6920 { u8 m_0; u8 pad1[PMR_VIEW_SIZE(3, 7)]; u32 m_action; };
struct Def6920 { u8 pad0[PMR_VIEW_SIZE(0x6C, 0x98)]; BumpDef6920* m_6c; };   // Script_Critter (m_wallHit)
class Curve6920 { public: u32 m_start; u32 m_end; u8 pad8[0x78]; void Eval(Vector* out, u32 time); };
class Spin6920 { public: void Update(Vector* rot, u32 time); };

class Thing_Critter
{
public:
    virtual void V0(); virtual void V1();
    virtual Matrix_Base* GetXform();
    virtual VecW6920* GetVelocity();
    virtual void V4(); virtual void V5(); virtual void V6(); virtual void V7(); virtual void V8();
#if !defined(_MSC_VER)
    virtual ~Thing_Critter();
#endif
    virtual void V9(); virtual void V10(); virtual void V11(); virtual void V12(); virtual void V13();
    virtual void V14(); virtual void V15();
    virtual void Moved();
    virtual void V17(); virtual void V18(); virtual void V19(); virtual void V20(); virtual void V21();
    virtual void V22(); virtual void V23(); virtual void V24(); virtual void V25(); virtual void V26();
    virtual void V27(); virtual void V28(); virtual void V29(); virtual void V30(); virtual void V31();
    virtual void V32(); virtual void V33(); virtual void V34(); virtual void V35(); virtual void V36();
    virtual void V37(); virtual void V38(); virtual void V39(); virtual void V40(); virtual void V41();
    virtual void V42(); virtual void V43(); virtual void V44(); virtual void V45(); virtual void V46();
    virtual void V47();
    virtual void Pushed(Hit6920* hit, float force, int a);
    PMR_CVGAP16 u8 pad10[PMR_CPAD(0x10, 0x18)];
    World6920* m_world;
    u8 pad1C[PMR_CPAD(0x1C, 0x30)];
    u32 m_flags;
    u8 pad34[PMR_CPAD(0x34, 0xA0)];
    Vector m_rot;
    u8 padB0[PMR_CPAD(0xB0, 0x160)];
    Vector m_tiltTo;
    u8 m_targetKind;
    u8 pad171[PMR_CPAD(0x171, 0x17C)];
    Vector* m_aim;
    u8 pad180[PMR_CPAD(0x180, 0x2B0)];
    Vector m_2b0;
    u8 pad2C0[PMR_CPAD(0x2C0, 0x3E4)];
    MoveDef6920* m_move;
    u8 pad3E8[PMR_CPAD(0x3E8, 0x4C8)];
    Def6920* m_def;
    u8 pad4CC[4];
    union { u32 m_4d0; u8 m_4d0b[4]; };
    u8 pad4D4[8];
    u32 m_4dc;
    u8 pad4E0[8];
    u32 m_4e8;
    u8 pad4EC[0x500 - 0x4EC];
    float m_500;
    u8 pad504[PMR_CPAD(0x504, 0x51C)];
    u32 m_51c;
    u8 m_shape;
    u8 pad521[3];
    float m_height;
    u8 pad528[8];
    u8 m_530;
    u8 m_531;
    u8 pad532[2];
    float m_534;
    float m_538;
    float m_53c;
    float m_540;
    float m_radius;
    u8 pad548[PMR_CPAD(0x548, 0x660)];
    Curve6920 m_660;
    Spin6920 m_6e0;

    bool TestFlag(int bit) { return ((m_flags >> bit) & 1) != 0; }
    bool Test4D0(int bit) { return ((m_4d0 >> bit) & 1) != 0; }
    bool HitsTerrainAndObjects(const Vector& from, const Vector& to, float* t, Hit6920* hit, u8* slide);
    void RunAction(void* id);
    void Advance();
};

// FUNCTION: PMR 0x00496920 // STANDIN: loop-tail `elapsed = t + elapsed` written in both arms of if (m_shape == 2)
void Thing_Critter::Advance()
{
    float absSpeed = fabsf(m_540);
    float turn = g_fDeltaTimeSec * m_500 * 0.017453292f;
    u8 slide = 0;
    float remain;
    float t;
    Vector norm(0.0f, 1.0f, 0.0f, 1.0f);
    Hit6920 ground;
    memset(&ground, 0, sizeof(ground));
    Vector up;
    Vector rotAxis;
    Vector q;
    Vector r;
    Hit6920 hit;
    up.x = 0.0f;
    up.z = 0.0f;
    hit.m_obj = 0;
    hit.m_18 = 0;
    up.y = 1.0f;
    if (TestFlag(27)) {
        u32 now = TimeGetTime();
        if (!m_targetKind && m_660.m_end - now < 1000) {
            Vector p;
            m_660.Eval(&p, now);
            GetVelocity()->SetDiff(&p, &GetXform()->m_pos);
            GetVelocity()->Scale(1.0f / g_fDeltaTimeSec);
            GetXform()->m_pos = p;
            m_6e0.Update(&m_rot, now);
            GetXform()->SetRot(m_rot);
            Moved();
            return;
        }
    }
    if (m_shape == 5 || m_shape == 6) {
        GetXform()->m_pos.x += g_fDeltaTimeSec * GetVelocity()->x;
        GetXform()->m_pos.y += g_fDeltaTimeSec * GetVelocity()->y;
        GetXform()->m_pos.z += g_fDeltaTimeSec * GetVelocity()->z;
        Moved();
        return;
    } else if (m_move->m_mode == 1 && m_move->m_24->m_0 == 1) {
        GetXform()->m_up.x = 0;
        GetXform()->m_up.y = 1.0f;
        GetXform()->m_up.z = 0;
        GetXform()->m_pos.x += g_fDeltaTimeSec * GetVelocity()->x;
        GetXform()->m_pos.y += g_fDeltaTimeSec * GetVelocity()->y;
        GetXform()->m_pos.z += g_fDeltaTimeSec * GetVelocity()->z;
        Moved();
        return;
    }
    if (m_move)
        turn *= m_move->m_38;
    if (Test4D0(6)) {
        float dot = ((void)0, DotR(m_tiltTo, GetXform()->m_up));
        remain = turn * 6.0f;
        float dx, dy;
        dx = m_tiltTo.x - GetXform()->m_up.x;
        float diff = fabsf(dx) + fabsf(dy = m_tiltTo.y - GetXform()->m_up.y)
                     + (float)fabs(m_tiltTo.z - GetXform()->m_up.z);
        float ang;
        if (dot > 1.0f || dot < -1.0f || !(diff > 0.0001f))
            ang = 0.0f;
        else
            ang = SafeAcos(dot);

        if ((*(u32*)&ang & 0x7F800000) == 0x7F800000)
            ang = 0.0f;
        if (remain == 0.0f || m_shape) {
            if (ang > 0.0f && ang > remain)
                ang = remain;
            else if (ang < 0.0f && ang < -remain)
                ang = -remain;
            else
                m_4d0 &= ~0x40;
        } else {
            m_4d0 &= ~0x40;
        }
        if (ang != 0.0f) {
            rotAxis.SetCross(&GetXform()->m_up, &m_tiltTo);
            rotAxis.Normalize();
            q.SetAxisAngle(&rotAxis, ang);
            r.SetProduct(&q, &m_rot);
            m_rot = r;
            GetXform()->SetRot(m_rot);
        }
        if (Test4D0(6)) {
            m_4d0 &= ~0x18;
            float lean = DotProduct(&up, &GetXform()->m_up);
            if (lean < 0.5f && lean > -0.5f)
                m_4d0 |= 8;
            else if (lean < -0.5f)
                m_4d0 |= 0x10;
            return;
        }
    }
    Vector* axis;
    switch (m_shape) {
    case 1:
    case 2:
    case 3:
    case 5:
    case 6:
        axis = &GetXform()->m_up;
        break;
    default:
        axis = &up;
        break;
    }
    Vector vel;
    vel = *GetVelocity();
    vel.Flatten(axis);
    if (m_2b0.x != 0.0f || m_2b0.y != 0.0f || m_2b0.z != 0.0f) {
        Vector push;
        push.TransformOrientation(&m_2b0, GetXform());
        vel.Add(&push);
    }
    if (!TestFlag(10)) {
        float elapsed = 0.0f;
        Vector pos;
        pos = GetXform()->m_pos;
        u32 iter = 0;
        do {
            remain = g_fDeltaTimeSec - elapsed;
            t = remain;
            float frac = 1.0f;
            float step = 0.0f;
            u8 lifted = 0;
            u8 blocked = HitsTerrainAndObjects(pos, vel, &t, &hit, &slide);
            pos.x += vel.x * t;
            pos.y += vel.y * t;
            pos.z += vel.z * t;
            if (GetVelocity()->x != 0.0f || GetVelocity()->y != 0.0f || GetVelocity()->z != 0.0f) {
                m_4d0 &= ~2;
                if (blocked) {
                    if (m_4e8 == 0) {
                        u32* action = &m_def->m_6c->m_action;
                        if (*action > 0)
                            RunAction(action);
                        m_4e8 = 1000;
                    }
                    Vector n;
                    n = hit.m_normal;
                    float d = DotProduct(&n, GetVelocity()); d = -d;
                    GetVelocity()->x += n.x * d;
                    GetVelocity()->y += n.y * d;
                    GetVelocity()->z += n.z * d;
                    if ((m_shape == 0 || m_shape == 1) && m_def->m_6c->m_0 == 0 && iter == 0
                        && (!slide || !hit.Obj()
                            || (hit.Obj()->GetVelocity()->x < 0.001f && hit.Obj()->GetVelocity()->x > -0.001f
                                && hit.Obj()->GetVelocity()->y < 0.001f && hit.Obj()->GetVelocity()->y > -0.001f
                                && hit.Obj()->GetVelocity()->z < 0.001f && hit.Obj()->GetVelocity()->z > -0.001f))) {
                        if (DotR(GetXform()->m_fwd, n) < 0.0f) {
                            float side = DotProduct(&up, &n);
                            if (side > -0.75f && side < 0.75f) {
                                float fy = GetXform()->m_fwd.y;
                                float along = DotProduct(&n, &GetXform()->m_fwd);
                                if (t == 0.0f) {
                                    pos.x += n.x * 0.4f;
                                    pos.y += n.y * 0.4f;
                                    pos.z += n.z * 0.4f;
                                } else {
                                    pos.x -= vel.x * t;
                                    pos.y -= vel.y * t;
                                    pos.z -= vel.z * t;
                                }
                                Vector refl;
                                refl.SetScaled(&n, along + along);
                                GetXform()->m_fwd.Sub(&refl);
                                if (m_shape == 0)
                                    GetXform()->m_fwd.y = fy;
                                GetXform()->m_fwd.Normalize();
                                GetXform()->m_right.SetCross(&GetXform()->m_up, &GetXform()->m_fwd);
                                m_rot.SetFromMatrix(GetXform());
                            }
                        } else if (t == 0.0f) {
                            pos.x += n.x * 0.4f;
                            pos.y += n.y * 0.4f;
                            pos.z += n.z * 0.4f;
                        }
                    }
                    vel.x += n.x * d;
                    vel.y += n.y * d;
                    vel.z += n.z * d;
                    if (t < 0.001f)
                        m_4d0 |= 2;
                    if (!Test4D0(7) && m_shape == 2 && t < 0.05f && !hit.Obj()) {
                        float ang = SafeAcos(DotProduct(&n, &GetXform()->m_up));
                        if (ang > 0.0f && ang > turn) {
                            m_4d0 |= 0x40;
                            m_tiltTo = n;
                            ang = turn;
                        } else if (ang < 0.0f && ang < -turn) {
                            m_4d0 |= 0x40;
                            m_tiltTo = hit.m_normal;
                            ang = -turn;
                        }
                        step = m_radius + m_height;
                        pos.x += step * axis->x;
                        pos.y += step * axis->y;
                        pos.z += step * axis->z;
                        rotAxis.SetCross(&GetXform()->m_up, &n);
                        rotAxis.Normalize();
                        q.SetAxisAngle(&rotAxis, ang);
                        r.SetProduct(&q, &m_rot);
                        m_rot = r;
                        GetXform()->SetRot(m_rot);
                        lifted = 1;
                        pos.x -= n.x * (step * 0.5f);
                        pos.y -= n.y * (step * 0.5f);
                        pos.z -= n.z * (step * 0.5f);
                    }
                }
            }
            if (Test4D0(6))
                break;
            Vector move;
            if (m_shape == 3) {
                float pitch = m_534;
                float range = m_538;
                if (!m_530) {
                    move.x = -up.x;
                    move.y = -up.y;
                    move.z = -up.z;
                } else {
                    move = up;
                }
                if (m_targetKind) {
                    frac = m_53c;
                    if (m_world->m_c0 && m_world->m_c0->SphereHitsTerrain(&pos, &move, m_radius, &frac, &ground)) {
                        move.x = step * up.x;
                        move.y = step * up.y;
                        move.z = step * up.z;
                    } else {
                        float dy = m_aim->y - pos.y;
                        step = remain * absSpeed;
                        if (dy > m_538 || (m_531 == 1 && dy > step * 0.5f)) {
                            move.x = step * up.x;
                            move.y = step * up.y;
                            move.z = step * up.z;
                            m_531 = 1;
                        } else if (dy < -m_538 || (m_531 != 2 && dy < step * -0.5f)) {
                            float down = -step;
                            move.x = up.x * down;
                            move.y = up.y * down;
                            move.z = down * up.z;
                            m_531 = 2;
                        } else {
                            move.SetIdentity();
                            m_531 = 0;
                        }
                    }
                } else {
                    frac = pitch + pitch;
                    if (m_world->m_c0 && m_world->m_c0->SphereHitsTerrain(&pos, &move, m_radius, &frac, &ground)) {
                        m_4d0 &= ~1;
                        float s = remain * absSpeed;
                        if (frac == 0.0f) {
                            move.x = ground.m_normal.x * s;
                            move.y = ground.m_normal.y * s;
                            move.z = ground.m_normal.z * s;
                        } else if (range + frac < pitch) {
                            move.x = up.x * s;
                            move.y = up.y * s;
                            move.z = s * up.z;
                        } else if (frac - range > pitch) {
                            s = -s;
                            move.x = up.x * s;
                            move.y = up.y * s;
                            move.z = s * up.z;
                        } else {
                            move.SetIdentity();
                        }
                    } else {
                        move.x = move.x * (remain * absSpeed);
                        move.y = move.y * (remain * absSpeed);
                        move.z = move.z * (remain * absSpeed);

                    }
                }
                if (m_world->m_c0)
                    blocked = m_world->m_c0->SphereHitsTerrain(&pos, &move, m_radius, &frac, &ground);
            } else {
                float h2 = m_height + m_height;
                pos.x += h2 * axis->x;
                pos.y += h2 * axis->y;
                pos.z += h2 * axis->z;
                float len = remain * absSpeed + h2;
                if (lifted)
                    len += m_radius;
                len = -len;
                move.x = len * axis->x;
                move.y = len * axis->y;
                move.z = len * axis->z;
                Collisions_Process* c = m_world->m_c0;
                if (c) {
                    if (move.x != 0.0f || move.y != 0.0f || move.z != 0.0f)
                        blocked = c->RayHitsTerrain_Aux3(&pos, &move, &frac, &ground);
                    else
                        blocked = 0;
                }
            }
            if (blocked) {
                Vector hn;
                hn = ground.m_normal;
                if (frac == 0.0f && DotProduct(&move, &hn) > 0.0f) {
                    pos.x += move.x;
                    pos.y += move.y;
                    pos.z += move.z;
                } else {
                    pos.x += move.x * frac;
                    pos.y += move.y * frac;
                    pos.z += move.z * frac;
                }
                m_4d0 &= ~1;
                switch (m_shape) {
                case 0:
                case 3:
                case 5:
                case 6:
                    norm = up;
                    break;
                case 1:
                case 2:
                    norm = ground.m_normal;
                    break;
                }
                remain = norm.x - GetXform()->m_up.x;
                float diff = fabsf(remain) + fabsf(norm.y - GetXform()->m_up.y)
                             + fabsf(norm.z - GetXform()->m_up.z);
                if (!Test4D0(7) && diff > 0.1f) {
                    float ang = SafeAcos(DotProduct(&norm, &GetXform()->m_up));
                    if (ang > 0.0f && ang > turn) {
                        m_4d0 |= 0x40;
                        m_tiltTo = norm;
                        ang = turn;
                    } else if (ang < 0.0f && ang < -turn) {
                        m_4d0 |= 0x40;
                        m_tiltTo = norm;
                        ang = -turn;
                    }
                    rotAxis.SetCross(&GetXform()->m_up, &norm);
                    rotAxis.Normalize();
                    q.SetAxisAngle(&rotAxis, ang);
                    r.SetProduct(&q, &m_rot);
                    m_rot = r;
                    GetXform()->SetRot(m_rot);
                }
            } else {
                bool grounded = false;
                pos.x += move.x;
                pos.y += move.y;
                pos.z += move.z;
                if (m_shape == 2 && !(m_4d0b[0] & 1)) {
                    Vector from;
                    from = pos;
                    step = m_height + m_height;
                    from.x += step * GetXform()->m_fwd.x;
                    from.y += step * GetXform()->m_fwd.y;
                    from.z += step * GetXform()->m_fwd.z;
                    remain = -(remain * absSpeed + step);
                    move.x = remain * GetXform()->m_fwd.x;
                    move.y = remain * GetXform()->m_fwd.y;
                    move.z = remain * GetXform()->m_fwd.z;
                    frac = 1.0f;
                    if ((move.x != 0.0f || move.y != 0.0f || move.z != 0.0f) && m_world->m_c0
                        && m_world->m_c0->RayHitsTerrain_Aux3(&from, &move, &frac, &ground)) {
                        norm = ground.m_normal;
                        m_4d0 &= ~1;
                        grounded = true;
                        pos.x = move.x * frac + from.x;
                        pos.y = move.y * frac + from.y;
                        pos.z = move.z * frac + from.z;
                    } else {
                        norm = up;
                        m_4d0 |= 1;
                    }
                } else {
                    norm = up;
                    m_4d0 |= 1;
                }
                remain = norm.x - GetXform()->m_up.x;
                float diff = fabsf(remain) + fabsf(norm.y - GetXform()->m_up.y)
                             + fabsf(norm.z - GetXform()->m_up.z);
                if (!Test4D0(7) && diff > 0.1f && (grounded || m_4dc > 100)) {
                    float ang = SafeAcos(DotProduct(&norm, &GetXform()->m_up));
                    if (ang > 0.0f && ang > turn) {
                        m_4d0 |= 0x40;
                        m_tiltTo = norm;
                        ang = turn;
                    } else if (ang < 0.0f && ang < -turn) {
                        m_4d0 |= 0x40;
                        m_tiltTo = norm;
                        ang = -turn;
                    }
                    rotAxis.SetCross(&GetXform()->m_up, &norm);
                    rotAxis.Normalize();
                    q.SetAxisAngle(&rotAxis, ang);
                    r.SetProduct(&q, &m_rot);
                    m_rot = r;
                    GetXform()->SetRot(m_rot);
                }
            }
            if (m_shape == 2)
                elapsed = t + elapsed;
            else
                elapsed = t + elapsed;
            iter++;
        } while (iter < 3 && elapsed < g_fDeltaTimeSec);
        GetXform()->m_pos = pos;
    }
    if (Test4D0(2)) {
        if (m_51c > g_iDeltaTimeMS) {
            m_51c -= g_iDeltaTimeMS;
        } else {
            m_4d0 &= ~4;
            m_51c = 0;
            GetVelocity()->SetIdentity();
        }
    }
    if (slide) {
        hit.m_18 = 0;
        Pushed(&hit, 500.0f, 0);
    }
    m_4d0 &= ~0x18;
    float lean = DotProduct(&up, &GetXform()->m_up);
    if (lean < 0.5f && lean > -0.5f)
        m_4d0 |= 8;
    else if (lean < -0.5f)
        m_4d0 |= 0x10;
    Moved();
}

PMR_COFFSET(Thing_Critter, m_tiltTo, 0x160); PMR_COFFSET(Thing_Critter, m_shape, 0x520); PMR_COFFSET(Thing_Critter, m_6e0, 0x6E0);
