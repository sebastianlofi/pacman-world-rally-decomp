#include "pmr/types.h"
#include "pmr/Vector.h"
#include "pmr/ParticlesView.h"

extern "C" int RandomAdd_s32(int lo, int hi);
extern "C" float RandomAdd(float lo, float hi);
extern "C" float RandomDirVar(float c, float spread);
extern "C" u8 RandomArraySelection(u32 n);
extern "C" void ExtractColorKey(const void* keys, void* out, float t);
extern "C" void ExtractF32Key(const void* keys, void* out, float t);
void RandomNumberGenerator_GetRandomVector(Vector_Base* out);
struct EaShape
{
    float m_rmin, m_rmax;
    u8 m_kind;
    u8 m_9;
    u8 m_a;
    u8 m_scaleMode;
    float m_height;
    float m_scale;
};
struct EaBox { float m_x0, m_x1, m_y0, m_y1, m_z0, m_z1; };
struct EaPoint { float x, y, z; float m_c; u8 m_10; u8 m_11; u8 pad12[2]; };
struct EaPointSet { u32 m_count; EaPoint* m_items; };
#if defined(_MSC_VER)
struct EaInfo
{
    u32 m_0;
    u8 pad4[4];
    u8 m_mode;
    u8 m_9;
    u8 m_a;
    u8 m_shapeType;
    u32 m_c;
    float m_10, m_14;
    float m_18, m_1c;
    float m_20, m_24;
    u8 m_28[8];
    u8 m_30[8];
    void* m_38;
    u32 m_setCount;
    EaPointSet* m_sets;
    u8 m_done;
};
struct EaDef { u8 pad0[4]; EaInfo* m_info; int m_lifeMin; int m_lifeMax; u8 pad10[4]; u8 m_color[8]; };
#else
struct EaInfo
{
    u32 m_0;
    u8 pad4[0xC];
    u8 m_mode;
    u8 m_9;
    u8 m_a;
    u8 m_shapeType;
    u32 m_c;
    float m_10, m_14;
    float m_18, m_1c;
    float m_20, m_24;
    u8 m_28[0x10];          // {count, keys}
    u8 m_30[0x10];
    void* m_38;             // shape
    u32 m_setCount;
    EaPointSet* m_sets;
    u8 m_done;
};
struct EaDef { u8 pad0[8]; EaInfo* m_info; int m_lifeMin; int m_lifeMax; u8 pad10[4]; PmrKeyTrack4 m_color; };
extern "C++" inline void ExtractColorKey(const PmrKeyTrack4& k, void* out, float t) { PmrKeyTrack n(k); ExtractColorKey((const void*)&n, out, t); }
#endif
struct EaParticle
{
    Vector m_pos, m_vel, m_acc;
    u8 m_colorState[0x2C];
    u8 m_5c;
    u8 pad5d[3];
    u8 m_60[0x10];
    u8 m_70;
    u8 pad71[0xF];
    u8 m_80[0x10];
    u8 m_90;
    u8 pad91[0xF];
    float m_a0;
    float m_a4;
    int m_life;
    float m_ac;
#if defined(_MSC_VER)
    EaDef* m_def;
#else
    u32 m_b0;
#endif
    u8 m_flags;
    u8 m_b5;
    u8 m_b6;
    u8 m_b7;
    u32 m_arg;
    float m_rate;
    u32 m_c0;
    u8 padc4[0xC];
#if !defined(_MSC_VER)
    PMR_PARTICLE_DEF(EaDef)
#endif
};
struct EaRing { EaParticle* m_data; u32 m_capacity; u32 m_next; };
#if defined(_MSC_VER)
typedef u32 PmrPartArg;
typedef u32 PmrPartRot;
#define PMR_PART_ARG_BITS(a) (a)
#else
typedef float PmrPartArg;
typedef const void* PmrPartRot;
static inline u32 PMR_PART_ARG_BITS(float a) { u32 v; __builtin_memcpy(&v, &a, 4); return v; }
#endif
class EaParticles
{
public:
    u8 pad[PMR_PARTICLES_SPRITE];
    EaRing* m_ring;
    u8 pad24[PMR_PARTICLES_ACTIVE_SPRITE - PMR_PARTICLES_SPRITE - sizeof(EaRing*)];
    u32 m_spawned;
    void EmitAnimated(const Vector* pos, const Vector* vel, const Vector* acc, PmrPartRot d, EaDef* def, PmrPartArg arg, float age);
};

// FUNCTION: PMR 0x00462420 // STANDIN: comma trick (fixable: parens)
void EaParticles::EmitAnimated(const Vector* pos, const Vector* vel, const Vector* acc, PmrPartRot d, EaDef* def, PmrPartArg arg, float age)
{
    int life = RandomAdd_s32(def->m_lifeMin, def->m_lifeMax);
    EaInfo* info = def->m_info;
    float flife = (float)life;
    u32 t = (int)(flife * age);
    if (info) {
        EaRing* r = m_ring;
        u32 i = r->m_next;
        r->m_next = i + 1;
        if (i + 1 >= r->m_capacity)
            r->m_next = 0;
        EaParticle* p = &r->m_data[i];
        p->m_pos = *pos;
        p->m_vel = *vel;
        p->m_acc = *acc;
        p->m_flags &= ~0xC;
        p->m_def = def;
        switch (info->m_mode) {
        case 0:
            p->m_b7 = RandomArraySelection(info->m_0);
            break;
        case 1:
        case 2:
            p->m_b7 = 0;
            p->m_c0 = info->m_c;
            break;
        case 3:
            p->m_b7 = RandomArraySelection(info->m_0);
            p->m_c0 = info->m_c;
            break;
        }
        p->m_life = life;
        p->m_arg = PMR_PART_ARG_BITS(arg);
        p->m_rate = 1.0f;
        if (def->m_lifeMax && def->m_lifeMin)
            p->m_rate = 1.0f / (flife / (float)def->m_lifeMin);
        p->m_b5 = info->m_9;
        p->m_5c = 1;
        p->m_70 = 1;
        p->m_90 = 1;
        float ft = (float)t;
        ExtractColorKey(p->m_def->m_color, p->m_colorState, ft);
        p->m_ac = RandomAdd(info->m_20, info->m_24);
        ExtractF32Key(info->m_28, p->m_60, ft);
        ExtractF32Key(info->m_30, p->m_80, ft);
        p->m_a0 = RandomDirVar(info->m_10, info->m_14);
        p->m_a4 = RandomAdd(info->m_18, info->m_1c);
        p->m_b6 = RandomArraySelection(info->m_setCount);
        if (!info->m_done) {
            for (u32 j = 0; j < info->m_setCount; j++) {
                for (u32 k = 0; k < info->m_sets[j].m_count; k++) {
                    Vector scale(1.0f, 1.0f, 1.0f, 0.0f);
                    info->m_sets[j].m_items[k].m_c = RandomAdd(info->m_20, info->m_24);
                    if (info->m_mode == 0)
                        info->m_sets[j].m_items[k].m_11 = RandomArraySelection(info->m_0);
                    if (info->m_shapeType == 1) {
                        EaShape* sh = (EaShape*)info->m_38;
                        float rad = RandomAdd(sh->m_rmin, sh->m_rmax);
                        if (sh->m_kind < 7) {
                            Vector dir;
                            RandomNumberGenerator_GetRandomVector(&dir);
                            switch (sh->m_kind) {
                            case 1:
                                if (dir.x < 0.0f)
                                    dir.x *= -1.0f;
                                break;
                            case 2:
                                if (dir.x > 0.0f)
                                    dir.x *= -1.0f;
                                break;
                            case 3:
                                if (dir.y < 0.0f)
                                    dir.y *= -1.0f;
                                break;
                            case 4:
                                if (dir.y > 0.0f)
                                    dir.y *= -1.0f;
                                break;
                            case 5:
                                if (dir.z < 0.0f)
                                    dir.z *= -1.0f;
                                break;
                            case 6:
                                if (dir.z > 0.0f)
                                    dir.z *= -1.0f;
                                break;
                            }
                            info->m_sets[j].m_items[k].x = dir.x * rad;
                            info->m_sets[j].m_items[k].y = dir.y * rad;
                            info->m_sets[j].m_items[k].z = dir.z * rad;
                        } else {
                            float h = RandomAdd(0.0f, sh->m_height);
                            float a = RandomAdd(0.0f, 360.0f);
                            if (sh->m_height != 0.0f) {
                                float u = 1.0f - h / sh->m_height;
                                if (sh->m_9)
                                    rad *= u;
                                if (sh->m_a)
                                    a = (float)(sh->m_a * 360) * u;
                            }
                            float s, c;
                            SinCos(a, &c, &s);
                            switch (sh->m_kind) {
                            case 7:
                                info->m_sets[j].m_items[k].x = h;
                                info->m_sets[j].m_items[k].y = ((void)0, s * rad);
                                info->m_sets[j].m_items[k].z = c * rad;
                            case 8:
                                info->m_sets[j].m_items[k].x = ((void)0, s * rad);
                                info->m_sets[j].m_items[k].y = h;
                                info->m_sets[j].m_items[k].z = c * rad;
                                break;
                            case 9:
                                info->m_sets[j].m_items[k].x = ((void)0, s * rad);
                                info->m_sets[j].m_items[k].y = c * rad;
                                info->m_sets[j].m_items[k].z = h;
                                break;
                            }
                        }
                        if (sh->m_scaleMode) {
                            switch (sh->m_scaleMode) {
                            case 1:
                                scale.x = sh->m_scale;
                                break;
                            case 2:
                                scale.y = sh->m_scale;
                                break;
                            case 3:
                                scale.z = sh->m_scale;
                                break;
                            case 4:
                                scale.x = sh->m_scale;
                                scale.y = sh->m_scale;
                                break;
                            case 5:
                                scale.x = sh->m_scale;
                                scale.z = sh->m_scale;
                                break;
                            case 6:
                                scale.y = sh->m_scale;
                                scale.z = sh->m_scale;
                                break;
                            }
                            info->m_sets[j].m_items[k].x *= scale.x;
                            info->m_sets[j].m_items[k].y *= scale.y;
                            info->m_sets[j].m_items[k].z *= scale.z;
                        }
                    } else if (info->m_shapeType == 2) {
                        EaBox* b = (EaBox*)info->m_38;
                        info->m_sets[j].m_items[k].x = RandomAdd(b->m_x0, b->m_x1);
                        info->m_sets[j].m_items[k].y = RandomAdd(b->m_y0, b->m_y1);
                        info->m_sets[j].m_items[k].z = RandomAdd(b->m_z0, b->m_z1);
                    }
                }
            }
            info->m_done = 1;
        }
        m_spawned++;
        return;
    }
    m_spawned++;
}

#if !defined(_MSC_VER)
#include <stddef.h>
#include "pmr/PackRecords_Thing.h"
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(sizeof(EaParticle) == PMR_SIZEOF_ParticleSprite && offsetof(EaParticle, m_def) == 0xD0
              && offsetof(EaParticles, m_ring) == PMR_PARTICLES_SPRITE && offsetof(EaParticles, m_spawned) == PMR_PARTICLES_ACTIVE_SPRITE,
              "the sprite particle views (pmr/ParticlesView.h)");
static_assert(offsetof(EaInfo, m_mode) == offsetof(Script_ParticleSpriteInfo, m_mode) && offsetof(EaInfo, m_c) == offsetof(Script_ParticleSpriteInfo, m_c)
              && offsetof(EaInfo, m_10) == offsetof(Script_ParticleSpriteInfo, m_10) && offsetof(EaInfo, m_28) == offsetof(Script_ParticleSpriteInfo, m_keyCount28)
              && offsetof(EaInfo, m_30) == offsetof(Script_ParticleSpriteInfo, m_keyCount30) && offsetof(EaInfo, m_38) == offsetof(Script_ParticleSpriteInfo, m_shape)
              && offsetof(EaInfo, m_setCount) == offsetof(Script_ParticleSpriteInfo, m_setCount) && offsetof(EaInfo, m_sets) == offsetof(Script_ParticleSpriteInfo, m_sets)
              && offsetof(EaInfo, m_done) == offsetof(Script_ParticleSpriteInfo, m_done) && sizeof(EaPointSet) == sizeof(Script_ParticlePointSet)
              && offsetof(EaDef, m_info) == offsetof(Script_Particle, m_info) && offsetof(EaDef, m_lifeMin) == offsetof(Script_Particle, m_lifeMin)
              && offsetof(EaDef, m_color) == offsetof(Script_Particle, m_colorCount), "the Script_Particle views");
#pragma clang diagnostic pop
#endif
