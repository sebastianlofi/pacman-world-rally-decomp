#include "pmr/types.h"
#include "pmr/Matrix.h"
#include "pmr/Singleton.h"
#include "pmr/ThingManager_Process.h"
#include "pmr/ParticlesView.h"

struct PpColor
{
    u8 r, g, b, a;
    PpColor(u8 r_, u8 g_, u8 b_, u8 a_) { r = r_; g = g_; b = b_; a = a_; }
};
namespace Gfx { class GFX_Base { public: void DrawSphere(const Vector* c, float r, PpColor col, int mode); }; }

struct __declspec(align(16)) PpMsg
{
    u32 m_0;
    __w64 unsigned int m_4;
#if !(defined(__LP64__) || defined(_WIN64))
    u8 pad8[8];
#endif
    Vector m_pos;
    Vector m_rot;
    Vector m_vel;
    Quaternion_Base m_q;
#if defined(_MSC_VER)
    int m_fx;
    u32 m_54;
#else
    __w64 int m_fx;
    __w64 unsigned int m_54;
#endif
    float m_58;
    float m_5c;
    u8 pad60[4];
    u8 m_64;
#if defined(_MSC_VER)
    u8 pad65[11];
#else
    u8 pad65[3];
#endif
};

struct __declspec(align(16)) PpHit
{
    u8 pad0[PMR_COLLISIONINFO_NORMAL];
    Vector m_n;
    u8 pad50[PMR_SIZEOF_CollisionInfo - PMR_COLLISIONINFO_NORMAL - 0x10];
};

class Collisions_Process { public: bool RayHitsTerrain(const Vector* from, const Vector* to, float* t, PpHit* hit); };
extern "C" int RandomArraySelection(u32 n);
void RandomNumberGenerator_GetRandomVector(Vector* out);
#if defined(_MSC_VER)
u32 Thing_SoundSequence_Play(ThingManager_Process* w, int seq, const Vector* pos, int a, int b);
#else
#include "pmr/Thing_SoundSequence.h"
static inline u32 Thing_SoundSequence_Play(ThingManager_Process* w, int seq, const Vector* pos, int a, int b)
{
    Thing_SoundSequence_Play(w, (Script_Sound_Sequence*)(unsigned long long)(u32)seq, (Vector*)pos, (char)a, (Player_Base*)(unsigned long long)(u32)b);
    return 0;
}
#endif

#if defined(_MSC_VER)
struct PpInfo { u8 pad0[9]; u8 m_kind; u8 pada[2]; int m_sound; };
struct PpDef { u8 pad0[4]; PpInfo* m_info; u8 pad8[0x1C - 8]; u32 m_fxCount; int* m_fx; };
#else
struct PpInfo { u8 pad0[0x11]; u8 m_kind; u8 pada[2]; int m_sound; };
struct PpDef { u8 pad0[8]; PpInfo* m_info; u8 pad8[PMR_SCRIPTPARTICLE_SPAWNS - 0x10]; u32 m_fxCount; __w64 int* m_fx; };
#endif

struct PpParticle
{
    Vector m_pos;
    Vector m_vel;
    Vector m_acc;
    Vector m_30;
    Vector m_axis;
    u8 pad50[0xD0 - 0x50];
    float m_bounce;
    u8 m_flags;
    u8 padd5[0xDC - 0xD5];
#if defined(_MSC_VER)
    PpDef* m_def;
#else
    u32 m_dc;
#endif
    u8 pade0[0xE8 - 0xE0];
    float m_spin;
    int m_life;
    u8 padf0[4];
    float m_radius;
    u8 padf8[4];
    int m_steps;
    Vector m_target;
    Vector m_step;
    u8 pad120[0x1B0 - 0x120];
#if !defined(_MSC_VER)
    PMR_PARTICLE_DEF(PpDef)
#endif
};
struct PpGroup { PpParticle* m_items; u8 pad4[0x10]; };

inline float Sq(float a) { return a * a; }

class Particles_Process
{
public:
    u8 pad0[PMR_PARTICLES_GX];
    PpGroup* m_groups;
    u8 pad20[PMR_PARTICLES_THINGS - PMR_PARTICLES_GX - sizeof(PpGroup*)];
    ThingManager_Process* m_world;
    u8 pad2c[PMR_PARTICLES_COLLISIONS - PMR_PARTICLES_THINGS - sizeof(ThingManager_Process*)];
    Collisions_Process* m_coll;
    u8 pad38[PMR_PARTICLES_ACTIVE_GX - PMR_PARTICLES_COLLISIONS - sizeof(Collisions_Process*)];
    int m_count;
    void MoveParticleGX_MacroStep(u32 g, u32 i);
};

// FUNCTION: PMR 0x004637C0 // PSP: Particles_Process::MoveParticleGX_MacroStep(unsigned int, unsigned int)
void Particles_Process::MoveParticleGX_MacroStep(u32 g, u32 i)
{
    PpParticle* p = &m_groups[g].m_items[i];
    PpInfo* info = p->m_def->m_info;
    int steps = p->m_steps;
    float dt = (float)steps;
    if (p->m_life < 0) {
        m_count--;
        if (p->m_def->m_fxCount) {
            int k = RandomArraySelection(p->m_def->m_fxCount);
            if (p->m_def->m_fx[k] && m_world) {
                PpMsg msg;
                msg.m_fx = p->m_def->m_fx[k];
                msg.m_pos = p->m_pos;
                msg.m_vel = p->m_vel;
                msg.m_rot = p->m_30;
                msg.m_54 = 0;
                msg.m_58 = 0;
                msg.m_5c = 0;
                msg.m_q.Identity();
                msg.m_64 = 0;
                msg.m_0 = 0;
                msg.m_4 = 0;
                m_world->CreateThing(0, 0x129960A0, &msg);
            }
        }
        p->m_flags |= 8;
        return;
    }
    p->m_life -= steps;
    if (!(info->m_kind & 4)) {
        PpColor red(0xFF, 0, 0, 0xFF);
        Vector end;
        PpHit hit;
        float t;
        p->m_vel.ScaleAdd(p->m_acc, dt);
        end.ScaleAdd(p->m_pos, p->m_vel, dt);
        Singleton<Gfx::GFX_Base>::pSingleton->DrawSphere(&end, p->m_radius, red, 0);
        p->m_pos.y -= p->m_radius;
        end.y -= p->m_radius;
        if ((p->m_flags & 1) && (t = 1.0f, m_coll) && m_coll->RayHitsTerrain(&p->m_pos, &end, &t, &hit)) {
            p->m_pos.ScaleAdd(p->m_vel, t * dt);
            if (info->m_kind == 1) {
                if (p->m_def->m_fxCount) {
                    int k = RandomArraySelection(p->m_def->m_fxCount);
                    if (p->m_def->m_fx[k] && m_world) {
                        PpMsg msg;
                        msg.m_fx = p->m_def->m_fx[k];
                        msg.m_pos = p->m_pos;
                        msg.m_pos.y += p->m_radius;
                        msg.m_vel = p->m_vel;
                        msg.m_rot = p->m_30;
                        msg.m_54 = 0;
                        msg.m_58 = 0.0f;
                        msg.m_5c = 0.0f;
                        msg.m_q.Identity();
                        msg.m_64 = 0;
                        msg.m_0 = 0;
                        msg.m_4 = 0;
                        m_world->CreateThing(0, 0x129960A0, &msg);
                    }
                }
                p->m_flags |= 8;
                return;
            }
            if (info->m_kind != 3) {
                int sound = info->m_sound;
                float d = hit.m_n.x * p->m_vel.x + hit.m_n.y * p->m_vel.y + hit.m_n.z * p->m_vel.z;
                d = d + d;
                p->m_vel.x = (p->m_vel.x - hit.m_n.x * d) * p->m_bounce;
                p->m_vel.y = (p->m_vel.y - hit.m_n.y * d) * p->m_bounce;
                p->m_vel.z = (p->m_vel.z - hit.m_n.z * d) * p->m_bounce;
                end.ScaleAdd(p->m_pos, p->m_vel, (1.0f - t) * dt);
                if (sound && d * d > 0.002f && m_world)
                    Thing_SoundSequence_Play(m_world, sound, &p->m_pos, 0, 0);
            }
            u8 flags = p->m_flags;
            if (flags & 2) {
                float zz = Sq(p->m_vel.z);
                float y = p->m_vel.y;
                float xx = Sq(p->m_vel.x);
                if (!(Sq(y) + xx + zz < 0.0001f) && info->m_kind != 3) {
                    if (xx + zz > 0.00002f) {
                        if (p->m_bounce < 0.7f)
                            p->m_spin = (p->m_bounce + 0.3f) * p->m_spin;
                        RandomNumberGenerator_GetRandomVector(&p->m_axis);
                    } else {
                        p->m_spin = 0.0f;
                    }
                    goto done;
                }
            }
            p->m_spin = 0.0f;
            p->m_vel.x = p->m_vel.y = p->m_vel.z = 0.0f;
            p->m_flags = flags | 4;
            if (info->m_kind == 3) {
                p->m_acc.x = p->m_acc.y = 0.0f;
            }
        }
    done:
        p->m_pos.y = p->m_radius + p->m_pos.y;
        end.y += p->m_radius;
        p->m_target = end;
        float n = (float)p->m_steps;
        p->m_step.x = (p->m_target.x - p->m_pos.x) / (n * 1.0f);
        p->m_step.y = (p->m_target.y - p->m_pos.y) / (n * 1.0f);
        p->m_step.z = (p->m_target.z - p->m_pos.z) / (n * 1.0f);
        }
    }

#if !defined(_MSC_VER)
#include <stddef.h>
#include "pmr/PackRecords_Thing.h"
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(sizeof(PpParticle) == PMR_SIZEOF_ParticleGX && offsetof(PpParticle, m_def) == 0x1B0 && sizeof(PpGroup) == 0x18
              && offsetof(Particles_Process, m_groups) == PMR_PARTICLES_GX && offsetof(Particles_Process, m_world) == PMR_PARTICLES_THINGS
              && offsetof(Particles_Process, m_coll) == PMR_PARTICLES_COLLISIONS && offsetof(Particles_Process, m_count) == PMR_PARTICLES_ACTIVE_GX,
              "the GX particle views (pmr/ParticlesView.h)");
static_assert(offsetof(PpInfo, m_kind) == offsetof(Script_ParticleMeshInfo, m_9) && offsetof(PpInfo, m_sound) == offsetof(Script_ParticleMeshInfo, m_c)
              && offsetof(PpDef, m_info) == offsetof(Script_Particle, m_info) && offsetof(PpDef, m_fxCount) == offsetof(Script_Particle, m_spawnCount)
              && offsetof(PpDef, m_fx) == offsetof(Script_Particle, m_spawns), "the Script_Particle views");
static_assert(offsetof(PpMsg, m_4) == 8 && offsetof(PpMsg, m_pos) == 0x10 && offsetof(PpMsg, m_fx) == 0x50 && offsetof(PpMsg, m_54) == 0x58 && offsetof(PpMsg, m_58) == 0x60 && offsetof(PpMsg, m_64) == 0x6C
              && sizeof(PpMsg) == 0x70, "EventSequence_InitData (Thing_EventSequence.cpp)");
#pragma clang diagnostic pop
#endif
