#include "pmr/types.h"
#include "pmr/ViewSize.h"   // PMR_VIEW_SIZE
#include "pmr/TimeHandler.h"
#include "pmr/RandomNumberGenerator.h"
#include "pmr/Singleton.h"
#include "pmr/Set.h"
#include "pmr/GFX_Base.h"
#include "PMR/agents/d2c_things.h"
#include <math.h>
#include "pmr/TypeRegistrationObject.h"

void RandomNumberGenerator_GetRandomVector(Vector* out);
void TimeHandler_SetTimeElapsedSec_f32(float sec);

namespace CollisionLib {
class CollisionInfo
{
public:
    u8 pad0[PMR_COLLISIONINFO_NORMAL];
    Vector m_normal;
    u8 pad50[0x80 - 0x50];
    float m_t;
    u8 pad84[0x90 - 0x84];
};
}

class Collisions_Process
{
public:
    bool RayHitsTerrain_Aux3(const Vector* from, const Vector* vel, float* t, CollisionLib::CollisionInfo* info);
};

class Script_Debris { public: u8 pad0[PMR_VIEW_SIZE(0x1C, 0x2C)]; float m_radius; };

// Init_Internal's data.
struct Debris_InitData
{
    u8 pad0[0x10];
    Vector m_pos;
    Quaternion m_rotation;
    Vector m_spinAxis;
    Vector m_velocity;
    float m_gravity;
    Script_Debris* m_script;
    int m_life;
    float m_mass;
    u32 m_noGravity;
};

static inline Gfx::GFX_Base* GfxBase() { return Singleton<Gfx::GFX_Base>::pSingleton; }

static inline bool ThingFlag(const Thing_Base* t, int bit) { return ((t->m_thingFlags >> bit) & 1) != 0; }

// DYNINIT: PMR 0x004F6F20
TypeRegistrationObject Thing_Debris::m_TypeID(1, "Thing_Debris");

// FUNCTION: PMR 0x004826F0 // PSP: Thing_Debris::Init_Internal(void*)
char Thing_Debris::Init_Internal(void* data)
{
    Debris_InitData* d = (Debris_InitData*)data;
    m_script = d->m_script;
    m_spinAxis = d->m_spinAxis;
    m_rotation = d->m_rotation;
    Vector* v = GetVelocity();
    *v = d->m_velocity;
    m_heightOffset = d->m_pos.w;
    d->m_pos.w = 1.0f;
    Vector* pos = (Vector*)GetMatrix()->m[3];
    *pos = d->m_pos;
    m_life = d->m_life;
    m_bounceTimer = -1;
    m_home = *(Vector*)GetMatrix()->m[3];
    m_shape = 3;
    m_gravity = d->m_gravity;
    m_mass = d->m_mass;
    if (!d->m_noGravity)
        m_flag12 = 1;
    m_flag21 = 1;
    if (m_script)
        SetRadius(m_script->m_radius);
    m_pThingManager->AddToDOM(this);
    return true;
}

// FUNCTION: PMR 0x004827D0 // PSP: Thing_Debris::Release_Internal()
void Thing_Debris::Release_Internal()
{
}

// FUNCTION: PMR 0x004827E0 // PSP: Thing_Debris::MicroStep(float)
void Thing_Debris::MicroStep(float dt)
{
    GetMatrix()->m[3][0] += dt * m_motion.x;
    GetMatrix()->m[3][1] += dt * m_motion.y;
    GetMatrix()->m[3][2] += dt * m_motion.z;
    Quaternion spin;
    spin(m_spinAxis, g_fDeltaTimeSec * m_spinAxis.w);
    Quaternion q;
    q.Multiply(m_rotation, spin);
    m_rotation = q;
}

// FUNCTION: PMR 0x00482880 // PSP: Thing_Debris::GetMass()
float Thing_Debris::GetMass()
{
    return m_mass;
}

// FUNCTION: PMR 0x00482890 // PSP: Thing_Debris::MacroStep(float)
void Thing_Debris::MacroStep(float dt)
{
    if (ThingFlag(this, 11))
        return;
    float savedDt = g_fDeltaTimeSec;
    TimeHandler_SetTimeElapsedSec_f32(dt);
    GetVelocity()->y += g_fDeltaTimeSec * m_gravity;
    GetMatrix()->m[3][1] -= m_heightOffset;
    Vector pos;
    bool bounced = false;
    pos.w = 1.0f;
    if (!ThingFlag(this, 12)) {
        Collisions_Process* c = m_pThingManager->m_pCollisions;
        float t = g_fDeltaTimeSec;
        CollisionLib::CollisionInfo hit;
        if (c && c->RayHitsTerrain_Aux3((Vector*)GetMatrix()->m[3], GetVelocity(), &t, &hit)) {
            float d = g_fDeltaTimeSec * t;
            pos.ScaleAdd(*(Vector*)GetMatrix()->m[3], *GetVelocity(), d);
            Vector n;
            n = hit.m_normal;
            Vector* vel = GetVelocity();
            float k = DotProduct(*vel, n);
            k += k;
            GetVelocity()->x -= n.x * k;
            GetVelocity()->y -= n.y * k;
            GetVelocity()->z -= n.z * k;
            GetVelocity()->x *= 0.5f;
            GetVelocity()->y *= 0.5f;
            GetVelocity()->z *= 0.5f;
            pos.x += (1.0f - t) * GetVelocity()->x * g_fDeltaTimeSec;
            pos.y += (1.0f - t) * GetVelocity()->y * g_fDeltaTimeSec;
            pos.z += (1.0f - t) * GetVelocity()->z * g_fDeltaTimeSec;
            if (GetVelocity()->x * GetVelocity()->x + GetVelocity()->y * GetVelocity()->y + GetVelocity()->z * GetVelocity()->z < 1.0f) {
                m_spinAxis.w = 0.0f;
                GetVelocity()->z = 0.0f;
                GetVelocity()->y = 0.0f;
                GetVelocity()->x = 0.0f;
                m_thingFlags |= 0x800;
            } else
                bounced = true;
        } else {
            float v = g_fDeltaTimeSec * GetVelocity()->x;
            pos.x = v + GetMatrix()->m[3][0];
            v = g_fDeltaTimeSec * GetVelocity()->y;
            pos.y = v + GetMatrix()->m[3][1];
            v = g_fDeltaTimeSec * GetVelocity()->z;
            pos.z = v + GetMatrix()->m[3][2];
        }
        if (bounced) {
            if (GetVelocity()->x * GetVelocity()->x + GetVelocity()->z * GetVelocity()->z > 0.00002f) {
                float amount = m_spinAxis.w;
                m_spinAxis.w *= 0.8f;
                RandomNumberGenerator_GetRandomVector(&m_spinAxis);
                m_spinAxis.w = amount;
            } else {
                m_spinAxis.w = 0.0f;
            }
        }
    } else {
        pos.x = g_fDeltaTimeSec * GetVelocity()->x + GetMatrix()->m[3][0];
        pos.y = g_fDeltaTimeSec * GetVelocity()->y + GetMatrix()->m[3][1];
        pos.z = g_fDeltaTimeSec * GetVelocity()->z + GetMatrix()->m[3][2];
    }
    GetMatrix()->m[3][1] += m_heightOffset;
    pos.y += m_heightOffset;
    m_home = pos;
    m_motion.x = (pos.x - GetMatrix()->m[3][0]) * 1000.0f / m_bounceTimer;
    m_motion.y = (pos.y - GetMatrix()->m[3][1]) * 1000.0f / m_bounceTimer;
    m_motion.z = (pos.z - GetMatrix()->m[3][2]) * 1000.0f / m_bounceTimer;
    TimeHandler_SetTimeElapsedSec_f32(savedDt);
}

// FUNCTION: PMR 0x00482D30 // PSP: Thing_Debris::Move_Internal(char)
void Thing_Debris::Move_Internal(char paused)
{
    if (!paused)
    {
        float dt = g_fDeltaTimeMS;
        if (m_bounceTimer <= 0)
        {
            float delay = 500.0f;
            *(Vector*)GetMatrix()->m[3] = m_home;
            float dist = sqrtf(GfxBase()->FindMinCameraDistSquared(*(const Vector*)GetMatrix()->m[3]));
            if (dist > 900.0f)
                m_bounceTimer = RandomAdd_s32(500, 50);
            else
            {
                delay = RandomAdd(0.0f, 50.0f) + ((dist - 60.0f) * (1.0f / 840.0f)) * 500.0f;
                m_bounceTimer = (int)delay;
            }
            if (m_bounceTimer < (int)g_iDeltaTimeMS)
            {
                m_bounceTimer = g_iDeltaTimeMS;
                delay = g_fDeltaTimeMS;
            }
            MacroStep(delay * 0.001f);
        }
        if (m_bounceTimer < (int)g_iDeltaTimeMS)
            dt = (float)m_bounceTimer;
        MicroStep(dt * 0.001f);
        m_bounceTimer -= g_iDeltaTimeMS;
        if (m_life < 0)
        {
            Release();
            return;
        }
        m_life -= g_iDeltaTimeMS;
        Matrix& m = *GetMatrix();
        m.FromQuaternion_(m_rotation, 1.0f);
    }
}

// FUNCTION: PMR 0x00482EB0 // PSP: Thing_Debris::Draw_Internal()
char Thing_Debris::Draw_Internal()
{
    Script_Debris* model = m_script;
    if (model)
    {
        if (m_pThingManager->m_pThingLights)
            m_pThingManager->m_pThingLights->LightThing(this);
        if (ThingFlag(this, 2))
        {
            GfxBase()->DrawShape((const sbi::Shape::Header&)*model, *GetMatrix(), Set<Gfx::ViewIndex>(0xFFFFFFFF));
            return true;
        }
        GfxBase()->DrawShape_MatrixNotCached((const sbi::Shape::Header&)*model, *GetMatrix(), Set<Gfx::ViewIndex>(0xFFFFFFFF), 0);
    }
    return true;
}
