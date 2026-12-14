#include "pmr/types.h"
#include "pmr/TimeHandler.h"
#include "pmr/Singleton.h"
#include "pmr/GameSettings_Process.h"
#include "pmr/Player.h"
#include "PMR/agents/d2c_things.h"
#include "pmr/TypeRegistrationObject.h"
#include "pmr/ViewSize.h"
#include "pmr/Matrix.h"

namespace IO {
class InputManager
{
public:
    int GetButtonState(int set, u32 button);
    u16 GetButtonValue(int set, u32 button);
};
}

namespace CollisionLib {
class CollisionInfo
{
public:
    u32 m_fromId;
    Thing_Base* m_pFrom;
    u8 pad8[PMR_COLLISIONINFO_NORMAL - 2 * sizeof(void*)];
    Vector m_normal;
    u8 pad50[PMR_SIZEOF_CollisionInfo - PMR_COLLISIONINFO_NORMAL - 0x10];
};
}
#if !defined(_MSC_VER)
static_assert(__builtin_offsetof(CollisionLib::CollisionInfo, m_normal) == PMR_COLLISIONINFO_NORMAL
              && sizeof(CollisionLib::CollisionInfo) == PMR_SIZEOF_CollisionInfo, "CollisionInfo's hit normal natively");
#endif

class Collisions_Process
{
public:
    bool RayHitsTerrain(Vector* from, Vector* vel, float* t, CollisionLib::CollisionInfo* info);
};

struct WorldGameHeader
{
    u8 pad0[0x4];
    Vector* m_pBounds;
#if defined(__LP64__) || defined(_WIN64)
    u8 pad8[0x88 - 0x10];
    int m_cameraMode;
    u8 pad54[0x9C - 0x8C];
    PmrRecordMatrix m_cameraStart;
#else
    u8 pad8[0x50 - 0x08];
    int m_cameraMode;
    u8 pad54[0x60 - 0x54];
    Matrix m_cameraStart;
#endif
};
#if defined(__LP64__) || defined(_WIN64)
static_assert(__builtin_offsetof(WorldGameHeader, m_pBounds) == 8 && __builtin_offsetof(WorldGameHeader, m_cameraMode) == 0x88
              && __builtin_offsetof(WorldGameHeader, m_cameraStart) == 0x9C, "WorldGameHeader: the translated record natively");
#endif
class World_Process { public: u8 pad0[sizeof(void*) == 8 ? 0x40 : 0x2C]; WorldGameHeader* m_pWorldData; };

// What a camera thing reports (Thing_Base::GetCameraOrientationInfo).
class CameraOrientationInfo
{
public:
    u8 pad0[0x14];
    float m_fov;
    u8 pad18[0x20 - 0x18];
    Matrix m_matrix;
    Vector m_pos;
    Vector m_lookAt;
    u8 pad80[0x84 - 0x80];
    u32 m_84;
    void* m_88;
};

// GLOBAL: PMR 0x0080E0F0
Thing_Looker* Thing_Looker::g_pLooker;

// DYNINIT: PMR 0x004F6FA0
TypeRegistrationObject Thing_Looker::m_TypeID(1, "Thing_Looker");

// FUNCTION: PMR 0x00488540 // PSP: Thing_Looker::Init_Internal(void*)
char Thing_Looker::Init_Internal(void* data)
{
    g_pLooker = this;
    m_flag12 = 1;
    m_invertPitch = 0;
    m_orbit = 0;
    m_freeOrbit = 0;
    m_yaw = 0;
    m_pitch = 0;
    m_shape = 3;
    m_pFollow = 0;
    m_fov = 60.0f;
    m_orbitDistance = 0;
    m_pThingManager->AddToDOM(this);
    m_orbit = m_pThingManager->m_pWorld->m_pWorldData->m_cameraMode == 2;
    WorldGameHeader* header = m_pThingManager->m_pWorld->m_pWorldData;
    if (header->m_cameraMode == 1)
        *GetMatrix() = header->m_cameraStart;
    m_rotation = *GetMatrix();
    return true;
}

// FUNCTION: PMR 0x004885F0 // PSP: Thing_Looker::Release_Internal()
void Thing_Looker::Release_Internal()
{
    g_pLooker = 0;
}

// FUNCTION: PMR 0x00488600 // PSP: Thing_Looker::Draw_Internal()
char Thing_Looker::Draw_Internal()
{
    return m_pPlayer != 0;
}

// FUNCTION: PMR 0x00488610 // PSP: Thing_Looker::Move_Internal(char)
void Thing_Looker::Move_Internal(char a)
{
    static float gTime;
    gTime += g_fDeltaTimeSec;
    if (gTime > 1.0f)
        gTime = 0.0f;
}

// FUNCTION: PMR 0x00488640 // PSP: Thing_Looker::GetCameraOrientationInfo(unsigned int, CameraOrientationInfo*)
void Thing_Looker::GetCameraOrientationInfo(u32 index, CameraOrientationInfo* info)
{
    Thing_Looker* follow = m_pFollow;
    if (follow)
    {
        *GetMatrix() = *follow->GetMatrix();
        *GetVelocity() = *follow->GetVelocity();
        follow->GetCameraOrientationInfo(index, info);
        return;
    }
    info->m_fov = m_fov;
    info->m_84 = 0;
    info->m_88 = 0;
    info->m_matrix = *GetMatrix();
    info->m_pos = *(Vector*)GetMatrix()->m[3];
    info->m_lookAt = *(Vector*)GetMatrix()->m[3];
}

// FUNCTION: PMR 0x004886F0 // PSP: Thing_Looker::GetButtonPress(LookerButton) const
bool Thing_Looker::GetButtonPress(LookerButton button) const
{
    return Singleton<IO::InputManager>::pSingleton->GetButtonState(0, Singleton<GameSettings_Process>::pSingleton->GetLookerButton(button)) == 3;
}

// FUNCTION: PMR 0x00488720 // PSP: Thing_Looker::GetButtonHeld(LookerButton) const
bool Thing_Looker::GetButtonHeld(LookerButton button) const
{
    return Singleton<IO::InputManager>::pSingleton->GetButtonState(0, Singleton<GameSettings_Process>::pSingleton->GetLookerButton(button)) == 2;
}

static inline float PadValue(int button)
{
    return (float)(Singleton<IO::InputManager>::pSingleton->GetButtonValue(0, button) / 65535.0f);
}

// FUNCTION: PMR 0x00488750 // PSP: Thing_Looker::GetButtonValue(LookerButton) const
float Thing_Looker::GetButtonValue(LookerButton button) const
{
    return PadValue(Singleton<GameSettings_Process>::pSingleton->GetLookerButton(button));
}

// GLOBAL: PMR 0x0080E100
u32 g_orbitFrames;

// FUNCTION: PMR 0x00489730 // STANDIN: emitted through a dead if (0) reference in Thing_Looker::PreMove_Internal
static float Clamp_f32(float v, float lo, float hi)
{
    if (v >= hi)
        return hi;
    if (v <= lo)
        return lo;
    return v;
}

static inline void Set(Vector& v, float x, float y, float z, float w) { v(x, y, z, w); }
static inline void AxisAngle(Quaternion& q, const Vector& axis, float angle) { q(axis, angle); }
static inline void SetRotation(Matrix* m, const Quaternion& q) { m->FromQuaternion_(q, 1.0f); }
static inline float Dot(const Vector& a, const Vector& b) { return DotProduct(a, b); }

// FUNCTION: PMR 0x00488790 // PSP: Thing_Looker::PreMove_Internal(char)
void Thing_Looker::PreMove_Internal(char a)
{
    if (0)
        Clamp_f32(0.0f, 0.0f, 0.0f);
    Quaternion work;
    Player_Base* player = 0;
    if (m_pThingManager->m_pPlayers)
        player = m_pPlayer;
    float roll = GetButtonValue((LookerButton)5) - GetButtonValue((LookerButton)4);
    float zoom = GetButtonValue((LookerButton)2) - GetButtonValue((LookerButton)3);
    float turn = GetButtonValue((LookerButton)9) - GetButtonValue((LookerButton)8);
    float move = GetButtonValue((LookerButton)6) - GetButtonValue((LookerButton)7);
    if (m_orbit) {
        Vector lo;
        Vector hi;
        lo = m_pThingManager->m_pWorld->m_pWorldData->m_pBounds[0];
        hi = m_pThingManager->m_pWorld->m_pWorldData->m_pBounds[1];
        Vector centre(0, 0, 0, 1.0f);
        float n = 0;
        if (m_orbitDistance == 0.0f) {
            ThingList* list = &m_pThingManager->m_activeList;
            g_orbitFrames++;
            if ((u32)list->GetTotal() > 1) {
                Thing_Base* o;
                for (o = m_pThingManager->m_activeList.m_pLast; o; o = o->m_pPrev) {
                    if (o != this) {
                        centre.x += o->GetMatrix()->m[3][0];
                        centre.y += o->GetMatrix()->m[3][1];
                        centre.z += o->GetMatrix()->m[3][2];
                        n += 1.0f;
                    }
                }
                float inv = 1.0f / n;
                centre.x *= inv;
                centre.y *= inv;
                centre.z *= inv;
                for (o = m_pThingManager->m_activeList.m_pLast; o; o = o->m_pPrev) {
                    if (o != this) {
                        if (o->m_pThingTypeData->m_type == 0x129A4A7E)
                            o->SetRadius(((Thing_Destructible*)o)->GuessMotionSlaveRadius());
                        if (((Vector*)o->GetMatrix()->m[3])->Distance(centre) + o->GetRadius() > m_orbitDistance)
                            m_orbitDistance = ((Vector*)o->GetMatrix()->m[3])->Distance(centre) + o->GetRadius();
                    }
                }
                m_orbitDistance *= 1.2f;
            } else if (g_orbitFrames > 5) {
                m_orbitDistance = lo.Distance(hi) * 0.5f;
                centre.x = (lo.x + hi.x) * 0.5f;
                centre.y = (lo.y + hi.y) * 0.5f;
                centre.z = (lo.z + hi.z) * 0.5f;
            }
        }
        Vector vel;
        if (player) {
            if (!m_freeOrbit) {
                GetVelocity()->x = 0;
                GetVelocity()->y = 0;
                GetVelocity()->z = 0;
            }
            GetVelocity()->x += m_orbitDistance * GetMatrix()->m[0][0] * turn * 4.3f;
            GetVelocity()->y += GetMatrix()->m[0][1] * m_orbitDistance * turn * 4.3f;
            GetVelocity()->z += GetMatrix()->m[0][2] * m_orbitDistance * turn * 4.3f;
            GetVelocity()->x += GetMatrix()->m[1][0] * m_orbitDistance * move * 4.3f;
            GetVelocity()->y += GetMatrix()->m[1][1] * m_orbitDistance * move * 4.3f;
            GetVelocity()->z += GetMatrix()->m[1][2] * m_orbitDistance * move * 4.3f;
            vel = *GetVelocity();
            if (m_freeOrbit)
                vel.InvTransformOrientation(*GetMatrix());
            GetMatrix()->m[3][0] += g_fDeltaTimeSec * GetVelocity()->x;
            GetMatrix()->m[3][1] += g_fDeltaTimeSec * GetVelocity()->y;
            GetMatrix()->m[3][2] += g_fDeltaTimeSec * GetVelocity()->z;
            if (m_orbitDistance != 0.0f) {
                m_orbitDistance *= 1.0f - g_fDeltaTimeSec * zoom * 0.8f;
                if (m_orbitDistance < 0.5f)
                    m_orbitDistance = 0.5f;
            }
            float angle = g_fDeltaTimeSec * roll * 2.5f;
            Quaternion q;
            AxisAngle(q, *(Vector*)GetMatrix()->m[2], angle);
            work.Multiply(q, m_rotation);
            SetRotation(GetMatrix(), work);
            if (Singleton<IO::InputManager>::pSingleton->GetButtonState(0, Singleton<GameSettings_Process>::pSingleton->GetLookerButton((LookerButton)1)) == 3)
                m_freeOrbit = !m_freeOrbit;
        }
        {
            Vector dir;
            Set(dir, centre.x - GetMatrix()->m[3][0], centre.y - GetMatrix()->m[3][1],
                centre.z - GetMatrix()->m[3][2], 1.0f);
            if (dir.Magnitude() < 0.00001f)
                dir.x = 1.0f;
            dir.Normalize();
            GetMatrix()->m[3][0] = centre.x - dir.x * m_orbitDistance;
            GetMatrix()->m[3][1] = centre.y - dir.y * m_orbitDistance;
            GetMatrix()->m[3][2] = centre.z - dir.z * m_orbitDistance;
            *(Vector*)GetMatrix()->m[2] = dir;
        }
        ((Vector*)GetMatrix()->m[0])->Cross(*(Vector*)GetMatrix()->m[1], *(Vector*)GetMatrix()->m[2]);
        ((Vector*)GetMatrix()->m[1])->Cross(*(Vector*)GetMatrix()->m[2], *(Vector*)GetMatrix()->m[0]);
        ((Vector*)GetMatrix()->m[0])->Normalize();
        ((Vector*)GetMatrix()->m[1])->Normalize();
        m_rotation = *GetMatrix();
        if (m_freeOrbit) {
            vel.TransformOrientation(*GetMatrix());
            *GetVelocity() = vel;
            if (GetVelocity()->Magnitude() > m_orbitDistance * 4.3f) {
                GetVelocity()->Normalize();
                float* c = &GetVelocity()->x;
                *c = *c * m_orbitDistance * 4.3f;
                c = &GetVelocity()->y;
                *c = *c * m_orbitDistance * 4.3f;
                float& z = GetVelocity()->z;
                z = m_orbitDistance * z * 4.3f;
            }
        }
    } else if (player && player->GetPlayerHuman()) {
        if (Singleton<IO::InputManager>::pSingleton->GetButtonState(0, Singleton<GameSettings_Process>::pSingleton->GetLookerButton((LookerButton)0)) == 3) {
            float t = 0.0f;
            u32 i = 0;
            (Vector&)work = *GetVelocity();
            GetVelocity()->x *= 0.1f;
            GetVelocity()->y *= 0.1f;
            GetVelocity()->z *= 0.1f;
            do {
                float step = g_fDeltaTimeSec - t;
                CollisionLib::CollisionInfo hit;
                hit.m_pFrom = 0;
                Collisions_Process* c = m_pThingManager->m_pCollisions;
                if (c->RayHitsTerrain((Vector*)GetMatrix()->m[3], GetVelocity(), &step, &hit))
                    hit.m_pFrom = this;
                if (hit.m_fromId == 0 && hit.m_pFrom != 0) {
                    Vector n;
                    n = hit.m_normal;
                    float k = (Dot(*GetVelocity(), n));
                    GetVelocity()->x -= n.x * k;
                    GetVelocity()->y -= n.y * k;
                    GetVelocity()->z -= n.z * k;
                    GetMatrix()->m[3][0] += n.x * 0.001f;
                    GetMatrix()->m[3][1] += n.y * 0.001f;
                    GetMatrix()->m[3][2] += n.z * 0.001f;
                }
                t += step;
                if (i++ > 6)
                    t = g_fDeltaTimeSec;
            } while (t < g_fDeltaTimeSec);
        } else {
            GetVelocity()->x *= 0.8f;
            GetVelocity()->y *= 0.8f;
            GetVelocity()->z *= 0.8f;
            float strafe, rate, side, fwd, up;
            if (GetButtonHeld((LookerButton)11)) {
                strafe = g_fDeltaTimeSec * 500.0f;
                rate = g_fDeltaTimeSec * 10.0f;
                side = -(turn * rate);
                fwd = rate * move;
                up = fwd * 0.05f;
            } else if (GetButtonHeld((LookerButton)10)) {
                strafe = g_fDeltaTimeSec * 10000.0f;
                rate = g_fDeltaTimeSec * 120.0f;
                side = -(turn * rate);
                fwd = rate * move;
                up = fwd * 0.1f;
            } else {
                strafe = g_fDeltaTimeSec * 3000.0f;
                rate = g_fDeltaTimeSec * 30.0f;
                side = -(turn * rate);
                fwd = rate * move;
                up = fwd * 0.05f;
            }
            if (GetButtonPress((LookerButton)12)) {
                if (m_invertPitch)
                    m_invertPitch = 0;
                else
                    m_invertPitch = 1;
            }
            m_yaw = 0;
            m_pitch = 0;
            m_yaw = g_fDeltaTimeSec * turn * -1.5f;
            if (m_invertPitch)
                m_pitch = g_fDeltaTimeSec * move * 1.5f;
            else
                m_pitch = g_fDeltaTimeSec * move * -1.5f;
            if (m_pitch > 80.0f)
                m_pitch = 80.0f;
            if (m_pitch < -80.0f)
                m_pitch = -80.0f;
            Vector euler;
            Quaternion pitch;
            Quaternion yaw;
            ((Vector_Base&)work)(m_pitch, 0, 0, 1.0f);
            euler = (Vector&)work;
            work = euler;
            pitch = work;
            ((Vector_Base&)work)(0, m_yaw, 0, 1.0f);
            euler = (Vector&)work;
            work = euler;
            yaw = work;
            yaw *= m_rotation;
            yaw *= pitch;
            m_rotation = yaw;
            SetRotation(GetMatrix(), m_rotation);
            GetVelocity()->x += side * GetMatrix()->m[0][0];
            GetVelocity()->y += side * GetMatrix()->m[0][1];
            GetVelocity()->z += side * GetMatrix()->m[0][2];
            if (GetButtonPress((LookerButton)13)) {
                GetMatrix()->m[3][1] += up;
            } else {
                GetVelocity()->x += fwd * GetMatrix()->m[2][0];
                GetVelocity()->y += fwd * GetMatrix()->m[2][1];
                GetVelocity()->z += fwd * GetMatrix()->m[2][2];
            }
            if (GetButtonHeld((LookerButton)2)) {
                GetVelocity()->x += strafe * GetMatrix()->m[2][0];
                GetVelocity()->y += strafe * GetMatrix()->m[2][1];
                GetVelocity()->z += strafe * GetMatrix()->m[2][2];
            }
            if (GetButtonHeld((LookerButton)3)) {
                GetVelocity()->x -= strafe * GetMatrix()->m[2][0];
                GetVelocity()->y -= strafe * GetMatrix()->m[2][1];
                GetVelocity()->z -= strafe * GetMatrix()->m[2][2];
            }
            if (GetButtonHeld((LookerButton)4)) {
                GetVelocity()->x += strafe * GetMatrix()->m[0][0];
                GetVelocity()->y += strafe * GetMatrix()->m[0][1];
                GetVelocity()->z += strafe * GetMatrix()->m[0][2];
            }
            if (GetButtonHeld((LookerButton)5)) {
                GetVelocity()->x -= strafe * GetMatrix()->m[0][0];
                GetVelocity()->y -= strafe * GetMatrix()->m[0][1];
                GetVelocity()->z -= strafe * GetMatrix()->m[0][2];
            }
            GetMatrix()->m[3][0] += g_fDeltaTimeSec * GetVelocity()->x;
            GetMatrix()->m[3][1] += g_fDeltaTimeSec * GetVelocity()->y;
            GetMatrix()->m[3][2] += g_fDeltaTimeSec * GetVelocity()->z;
        }
    }
}
