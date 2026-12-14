#include "pmr/types.h"
#include "pmr/Vector.h"
#include "pmr/TimeHandler.h"
#include "pmr/ParticlesView.h"

extern "C" int RandomAdd_s32(int lo, int hi);
extern "C" float RandomAdd(float lo, float hi);
extern "C" u8 RandomArraySelection(u32 n);
extern "C" void ExtractColorKey(const void* keys, void* out, float t);
extern "C" void ExtractScaleKey(const void* keys, void* out, float t);
extern "C" void ExtractF32Key(const void* keys, void* out, float t);
void RandomNumberGenerator_GetRandomVector(Vector* out);
void RandomNumberGenerator_GetRandomQuaternion(Quaternion* out);
void SinCos(float a, float* s, float* c);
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
struct EaMesh { u8 pad0[0x1C]; float m_1c; };
struct EaMInfo
{
    u32 m_0;
    EaMesh** m_meshes;
    u8 m_mode;
    u8 m_9;
    u8 m_axis;
    u8 m_sizeMode;
    u32 m_c;
    float m_10;
    float m_spin0, m_spin1;
    float m_1c, m_20;
    u8 m_24[8];
    u8 m_2c[8];
    u8 m_shapeType;
    u8 m_done;
    u8 pad36[2];
    void* m_38;
    u32 m_setCount;
    EaPointSet* m_sets;
};
struct EaColor { u8 r, g, b, a; };
struct EaMDef { u8 pad0[4]; EaMInfo* m_info; int m_lifeMin; int m_lifeMax; u8 pad10[4]; u32 m_14; EaColor* m_18; };
#else
struct EaMesh { u8 pad0[0x2C]; float m_1c; };
struct EaMInfo
{
    u32 m_0;                // mesh count
    EaMesh** m_meshes;
    u8 m_mode;
    u8 m_9;
    u8 m_axis;
    u8 m_sizeMode;
    u32 m_c;
    float m_10;
    float m_spin0, m_spin1;
    float m_1c, m_20;
    PmrKeyTrack4 m_24;
    u8 m_2c[0x10];          // {count, keys}
    u8 m_shapeType;
    u8 m_done;
    u8 pad36[2];
    void* m_38;             // shape
    u32 m_setCount;
    EaPointSet* m_sets;
};
struct EaColor { u8 r, g, b, a; };
struct EaColorCount { u32 m_v; operator u32() const { return m_v; } };
#pragma pack(push, 4)
struct EaMDef { u8 pad0[8]; EaMInfo* m_info; int m_lifeMin; int m_lifeMax; u8 pad10[4]; EaColorCount m_14; EaColor* m_18; };
#pragma pack(pop)
extern "C++" inline void ExtractColorKey(const EaColorCount* c, void* out, float t) { PmrKeyTrack n(*(const PmrKeyTrack4*)c); ExtractColorKey((const void*)&n, out, t); }
extern "C++" inline void ExtractScaleKey(const PmrKeyTrack4& k, void* out, float t) { PmrKeyTrack n(k); ExtractScaleKey((const void*)&n, out, t); }
#endif
struct EaInst
{
    Quaternion m_rot;
    Vector m_axis;
    float m_spin;
    u8 pad24[0xC];
};
struct EaMParticle
{
    Vector m_pos, m_vel, m_acc;
    Quaternion m_rot;
    Vector m_axis;
    u8 m_50[0x2C];
    u8 m_7c;
    u8 pad7d[3];
    u8 m_80[4];
    float m_84;
    u8 m_88[0x1C];
    u8 m_a4;
    u8 pada5[0xB];
    u8 m_b0[0x10];
    u8 m_c0;
    u8 padc1[0xF];
    float m_d0;
    u8 m_d4;
    u8 m_d5;
    u8 m_d6;
    u8 m_d7;
    u32 m_arg;
#if defined(_MSC_VER)
    EaMDef* m_def;
    EaMesh* m_mesh;
#else
    u32 m_dc, m_e0;
#endif
    float m_e4;
    float m_spin;
    int m_left;
    float m_rate;
    float m_size;
    float m_f8;
    u32 m_time;
    Vector m_start;
    Vector m_110;
    EaInst m_inst[3];
#if !defined(_MSC_VER)
    EaMDef* m_def;
    EaMesh* m_mesh;
#endif
};
struct EaMRing { EaMParticle* m_data; u32 m_capacity; u32 m_next; u8 pad[8]; };
#if defined(_MSC_VER)
typedef u32 PmrPartArg;
typedef u32 PmrPartRot;
#define PMR_PART_ARG_BITS(a) (a)
#else
typedef float PmrPartArg;
typedef const void* PmrPartRot;
static inline u32 PMR_PART_ARG_BITS(float a) { u32 v; __builtin_memcpy(&v, &a, 4); return v; }
#endif
class EaMeshParticles
{
public:
    u8 pad[PMR_PARTICLES_GX];
    EaMRing* m_rings;
    u8 pad20[PMR_PARTICLES_ACTIVE_GX - PMR_PARTICLES_GX - sizeof(EaMRing*)];
    u32 m_spawned;
    u8 pad40[PMR_PARTICLES_48 - PMR_PARTICLES_ACTIVE_GX - 4];
    u8 m_ring;
    void Emit(const Vector* pos, const Vector* vel, const Vector* acc, Quaternion* rot, EaMDef* def, PmrPartArg arg, float age);
};

// FUNCTION: PMR 0x00461AA0 // STANDIN: comma trick (fixable: parens)
void EaMeshParticles::Emit(const Vector* pos, const Vector* vel, const Vector* acc, Quaternion* rot, EaMDef* def, PmrPartArg arg, float age)
{

    int life = RandomAdd_s32(def->m_lifeMin, def->m_lifeMax);
    float flife = (float)life;
    EaMInfo* info = def->m_info;
    u32 t = (int)(flife * age);
    if (info) {
        EaMRing* r;
        if (info->m_9 & 3) {
            r = m_rings;
        } else {
            r = &m_rings[m_ring++];
            if (m_ring >= 1)
                m_ring = 0;
        }
        u32 i = r->m_next;
        r->m_next = i + 1;
        if (i + 1 >= r->m_capacity)
            r->m_next = 0;
        EaMParticle* p = &r->m_data[i];
        p->m_d7 = RandomArraySelection(info->m_0);
        p->m_mesh = info->m_meshes[p->m_d7];
        if (p->m_mesh) {
            p->m_arg = PMR_PART_ARG_BITS(arg);
            p->m_pos = *pos;
            p->m_vel = *vel;
            p->m_acc = *acc;
            p->m_def = def;
            p->m_e4 = 1.0f;
            p->m_left = life - t;
            p->m_time = g_iDeltaTimeMS ;
            p->m_110.Zero();
            p->m_start = *pos;
            p->m_rate = 1.0f;
            if (def->m_lifeMax && def->m_lifeMin)
                p->m_rate = 1.0f / (flife / (float)def->m_lifeMin);
            p->m_7c = 1;
            p->m_a4 = 1;
            p->m_c0 = 1;
            float ft = (float)t;
            ExtractColorKey(&p->m_def->m_14, p->m_50, ft);
            p->m_f8 = RandomAdd(info->m_1c, info->m_20);
            ExtractScaleKey(info->m_24, p->m_80, ft);
            ExtractF32Key(info->m_2c, p->m_b0, ft);
            if (info->m_sizeMode == 1)
                p->m_size = p->m_84 * info->m_10 * p->m_mesh->m_1c * p->m_f8;
            else
                p->m_size = info->m_10;
            p->m_d6 = 1;
            if (p->m_def->m_14 == 0) {
                p->m_d6 = 0;
            } else if (p->m_def->m_14 == 1) {
                EaColor c = *p->m_def->m_18;
                if (c.r == 0xFF && c.b == 0xFF && c.g == 0xFF)
                    p->m_d6 = 0;
            }
            p->m_d4 = info->m_9 != 0;
            if (info->m_9 > 1)
                p->m_d4 |= 2;
            p->m_d4 &= ~0xC;
            if (info->m_9 == 3)
                p->m_d0 = 0;
            else
                p->m_d0 = 0.75f;
            if (info->m_setCount) {
                EaInst* in = p->m_inst;
                for (int n = 3; n != 0; n--, in++) {
                    if (info->m_mode == 0) {
                        in->m_rot = *rot;
                    } else if (info->m_mode == 1) {
                        RandomNumberGenerator_GetRandomQuaternion(&in->m_rot);
                    } else {
                        in->m_rot.x = rot->x = 0;
                        in->m_rot.y = rot->y = 0;
                        in->m_rot.z = rot->z = 0;
                        in->m_rot.w = rot->w = 1.0f;
                    }
                    if (info->m_spin0 == 0.0f && info->m_spin1 == 0.0f) {
                        in->m_spin = 0;
                        in->m_axis.x = 1.0f;
                        in->m_axis.y = 0;
                        in->m_axis.z = 0;
                        continue;
                    }
                    switch (info->m_axis) {
                    case 0:
                        RandomNumberGenerator_GetRandomVector(&in->m_axis);
                        break;
                    case 1:
                        in->m_axis.x = 1.0f;
                        in->m_axis.y = 0;
                        in->m_axis.z = 0;
                        break;
                    case 2:
                        in->m_axis.x = 0;
                        in->m_axis.y = 1.0f;
                        in->m_axis.z = 0;
                        break;
                    case 3:
                        in->m_axis.x = 0;
                        in->m_axis.y = 0;
                        in->m_axis.z = 1.0f;
                        break;
                    }
                    in->m_spin = RandomAdd(info->m_spin0, info->m_spin1) * 0.0017453292f;
                }
            } else {
                if (info->m_mode == 0) {
                    p->m_rot = *rot;
                } else if (info->m_mode == 1) {
                    RandomNumberGenerator_GetRandomQuaternion(&p->m_rot);
                } else {
                    p->m_rot.x = rot->x = 0;
                    p->m_rot.y = rot->y = 0;
                    p->m_rot.z = rot->z = 0;
                    p->m_rot.w = rot->w = 1.0f;
                }
                if (info->m_spin0 == 0.0f && info->m_spin1 == 0.0f) {
                    p->m_spin = 0;
                    p->m_axis.x = 1.0f;
                    p->m_axis.y = 0;
                    p->m_axis.z = 0;
                } else {
                    switch (info->m_axis) {
                    case 0:
                        RandomNumberGenerator_GetRandomVector(&p->m_axis);
                        break;
                    case 1:
                        p->m_axis.x = 1.0f;
                        p->m_axis.y = 0;
                        p->m_axis.z = 0;
                        break;
                    case 2:
                        p->m_axis.x = 0;
                        p->m_axis.y = 1.0f;
                        p->m_axis.z = 0;
                        break;
                    case 3:
                        p->m_axis.x = 0;
                        p->m_axis.y = 0;
                        p->m_axis.z = 1.0f;
                        break;
                    }
                    p->m_spin = RandomAdd(info->m_spin0, info->m_spin1) * 0.0017453292f;
                }
            }
            p->m_d5 = RandomArraySelection(info->m_setCount);
            if (!info->m_done) {
                for (u32 j = 0; j < info->m_setCount; j++) {
                    for (u32 k = 0; k < info->m_sets[j].m_count; k++) {
                        Vector scale(1.0f, 1.0f, 1.0f, 0.0f);
                        info->m_sets[j].m_items[k].m_c = RandomAdd(info->m_1c, info->m_20);
                        info->m_sets[j].m_items[k].m_11 = RandomArraySelection(info->m_0);
                        info->m_sets[j].m_items[k].m_10 = RandomAdd_s32(0, 3);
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
        }
    }
    m_spawned++;
}

#if !defined(_MSC_VER)
#include <stddef.h>
#include "pmr/PackRecords.h"
#include "pmr/PackRecords_Thing.h"
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(sizeof(EaMParticle) == PMR_SIZEOF_ParticleGX && offsetof(EaMParticle, m_def) == 0x1B0 && offsetof(EaMParticle, m_mesh) == 0x1B8
              && sizeof(EaMRing) == 0x18 && offsetof(EaMeshParticles, m_rings) == PMR_PARTICLES_GX
              && offsetof(EaMeshParticles, m_spawned) == PMR_PARTICLES_ACTIVE_GX && offsetof(EaMeshParticles, m_ring) == PMR_PARTICLES_48,
              "the GX particle views (pmr/ParticlesView.h)");
static_assert(offsetof(EaMesh, m_1c) == offsetof(sbi::Shape::Header, m_bounds) + 12, "the shape's bounding radius");
static_assert(offsetof(EaMInfo, m_meshes) == offsetof(Script_ParticleMeshInfo, m_meshes) && offsetof(EaMInfo, m_mode) == offsetof(Script_ParticleMeshInfo, m_mode)
              && offsetof(EaMInfo, m_c) == offsetof(Script_ParticleMeshInfo, m_c) && offsetof(EaMInfo, m_10) == offsetof(Script_ParticleMeshInfo, m_10)
              && offsetof(EaMInfo, m_24) == offsetof(Script_ParticleMeshInfo, m_keyCount24) && offsetof(EaMInfo, m_2c) == offsetof(Script_ParticleMeshInfo, m_keyCount2c)
              && offsetof(EaMInfo, m_shapeType) == offsetof(Script_ParticleMeshInfo, m_shapeType) && offsetof(EaMInfo, m_38) == offsetof(Script_ParticleMeshInfo, m_shape)
              && offsetof(EaMInfo, m_setCount) == offsetof(Script_ParticleMeshInfo, m_setCount) && offsetof(EaMInfo, m_sets) == offsetof(Script_ParticleMeshInfo, m_sets)
              && offsetof(EaMDef, m_info) == offsetof(Script_Particle, m_info) && offsetof(EaMDef, m_lifeMin) == offsetof(Script_Particle, m_lifeMin)
              && offsetof(EaMDef, m_14) == offsetof(Script_Particle, m_colorCount) && offsetof(EaMDef, m_18) == offsetof(Script_Particle, m_colors),
              "the Script_Particle views");
#pragma clang diagnostic pop
#endif
