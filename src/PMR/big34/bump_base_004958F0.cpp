#include "pmr/types.h"
#include "pmr/CritterLayout.h"
#include "pmr/VSlots.h"
#include "pmr/TimeHandler.h"
#include "pmr/math_util.h"
#include "pmr/ThingManager_Process.h"
#include <string.h>

class __declspec(align(16)) Vector
{
public:
    float x, y, z, w;
    Vector& operator=(const Vector& o);
    Vector& SetIdentity();
    void Normalize();
    void ScaleAdd(const Vector& a, const Vector& b, float s);
    void Cross(const Vector* a, const Vector* b);
    void TransformOrientation(const Vector* v, const void* xf);
    Vector& Set(float x_, float y_, float z_, float w_);
    Vector& SetAxisAngle(const Vector& axis, float angle);
    void SetProduct(const Vector& a, const Vector& b);
};
class __declspec(align(16)) VecW58F0 : public Vector
{
public:
    VecW58F0& operator=(const Vector& o) { Vector::operator=(o); return *this; }
};
extern "C" float DotProduct(const Vector* a, const Vector* b);
inline float DotR(const Vector& a, const Vector& b) { return DotProduct(&a, &b); }
extern "C" int RandomAdd_s32(int base, int range);

struct Xform58F0
{
    Vector m_0;
    Vector m_10;
    Vector m_20;
    VecW58F0 m_pos;
};
struct Mat64_58F0 { float m[12]; float m_30, m_34, m_38, m_3c; };
struct Bones58F0 { Mat64_58F0* m_mats; };
class Thing_Projectile;
class Crit58F0;
struct Spawn58F0;
struct Hit58F0
{
    u32 m_0;
    Thing_Projectile* m_4;
    u8 pad8[PMR_VIEW_SIZE(0x18 - 0x8, 0x18)];
    Crit58F0* m_18;
    u8 pad1C[PMR_VIEW_SIZE(0x30 - 0x1C, 0x20)];
    Vector m_pos;
    Vector m_dir;
    u8 pad50[0x60 - 0x50];
    Spawn58F0* m_60;
    u8 pad64[PMR_VIEW_SIZE(0x90 - 0x64, 0x28)];
};
struct Found58F0 { u32 m_0; Crit58F0* m_obj; __w64 unsigned int m_8; };
struct SpawnMsg58F0
{
    u32 m_0;
    u32 m_4;
    Vector m_pos;
    Vector m_rot;
    Vector m_vel;
    Vector m_spin;
    __w64 unsigned int m_thing;
    __w64 unsigned int m_54;
    float m_58;
    float m_5c;
    u8 pad60[4];
    u8 m_flag;
};
struct Grid58F0
{
    virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void V3(); virtual void V4();
    virtual void V5(); virtual void V6(); virtual void V7(); virtual void V8(); virtual void V9();
    virtual void V10(); virtual void V11(); virtual void V12(); virtual void V13(); virtual void V14();
    virtual void V15(); virtual void V16();
    virtual u32 Find(const Vector* from, const Vector* to, u32 mask, Found58F0* out, u32 max);
};
class Collisions_Process
{
public:
#if defined(_MSC_VER)
    void RaySphereTest(const Vector* from, const Vector* to, const Vector* pos, u32 radius, float* t, Hit58F0* hit);
#define RADIUS58F0(r) (*(u32*)&(r))
#else
    void RaySphereTest(const Vector* from, const Vector* to, const Vector* pos, float radius, float* t, Hit58F0* hit);
#define RADIUS58F0(r) (r)
#endif
};
struct Spawn58F0 { u8 pad0[0x70]; u32 m_count; u32* m_things; };   // (Script_CritterNode::m_c: zero in every PC pack)
struct Part58F0
{
    u8 pad0[4];
    u16 m_bone;
    u8 pad6[0xC - 0x6];
    Spawn58F0* m_spawn;
    Vector m_offset;
    u8 m_action[PMR_VIEW_SIZE(0x10, 0x20)];
};
struct CDef58F0
{
    u8 pad0[PMR_VIEW_SIZE(4, 8)];   // (Script_Critter)
    __w64 unsigned int m_4;
    u8 pad8[PMR_VIEW_SIZE(0x8C - 0x8, 0xBC)];
    u32 m_partCount;
    Part58F0* m_parts;
};
struct PartState58F0 { int m_hp; float m_radius; };
struct Skel58F0 { u8 pad0; u8 m_boneCount; u8 pad2[2]; Bones58F0* m_bones; Mat64_58F0* GetBoneMatrix(u32 i) { return (m_bones && i < m_boneCount) ? &m_bones->m_mats[i] : 0; } };
class Crit58F0
{
public:
    virtual void V0(); virtual void V1();
    virtual Xform58F0* GetXform();
    virtual void V3(); virtual void V4(); virtual void V5(); virtual void V6(); virtual void V7();
    virtual void V8(); PMR_THING_DTOR_SLOTS virtual void V9(); virtual void V10(); virtual void V11(); virtual void V12();
    virtual void V13(); virtual void V14(); virtual void V15(); virtual void V16(); virtual void V17();
    virtual void V18(); virtual void V19(); virtual void V20(); virtual void V21(); virtual void V22();
    virtual void V23(); virtual void V24(); virtual void V25(); virtual void V26(); virtual void V27();
    virtual void V28(); virtual void V29(); virtual void V30(); virtual void V31(); virtual void V32();
    virtual void V33(); virtual void V34(); virtual void V35();
    virtual float GetMass();
    virtual void V37(); virtual void V38(); virtual void V39(); virtual void V40(); virtual void V41();
    virtual void V42(); virtual void V43(); virtual void V44(); virtual void V45(); virtual void V46();
    virtual void V47();
    virtual void Damage(Hit58F0* hit, float impulse, int amount);
    u8 pad4[PMR_CPAD(0x4, 0x34)];
    u32 m_team;
    u8 pad38[PMR_CPAD(0x38, 0x1C4)];
    Skel58F0 m_skel;
    u8 pad1CC[PMR_CPAD(0x1CC, 0x420)];
    PartState58F0 m_parts[16];
    u8 pad4A0[PMR_CPAD(0x4A0, 0x4C8)];
    CDef58F0* m_def;
    Mat64_58F0* GetBoneMatrix(u32 i) { return m_skel.GetBoneMatrix(i); }
    void RunAction(void* action);
};
struct ODef58F0 { u8 pad0[PMR_VIEW_SIZE(0x28, 0x30)]; float m_mass; u8 pad2C[PMR_VIEW_SIZE(0x38 - 0x2C, 0x48 - 0x34)]; __w64 unsigned int m_fx; };   // Script_Projectile (m_hitThing)
class Thing_Projectile
{
public:
    virtual void V0(); virtual void V1();
    virtual Xform58F0* GetXform();
    virtual VecW58F0* GetVelocity();
    virtual void V4(); virtual void V5(); virtual void V6(); virtual void V7(); virtual void V8();
#if !defined(_MSC_VER)
    virtual ~Thing_Projectile();
#endif
    virtual void V9(); virtual void V10(); virtual void V11(); virtual void V12(); virtual void V13();
    virtual void V14(); virtual void V15(); virtual void V16(); virtual void V17(); virtual void V18();
    virtual void V19(); virtual void V20(); virtual void V21(); virtual void V22(); virtual void V23();
    virtual void V24(); virtual void V25(); virtual void V26(); virtual void V27(); virtual void V28();
    virtual void V29(); virtual void V30(); virtual void V31(); virtual void V32(); virtual void V33();
    virtual int GetDamage();
    u8 pad10[PMR_VIEW_SIZE(0x18 - 0x10, 0x30 - 8)];
    ThingManager_Process* m_world;
    u8 pad1C[PMR_VIEW_SIZE(0x28 - 0x1C, 0x50 - 0x38)];
    __w64 unsigned int m_28;
    u8 pad2C[0x30 - 0x2C];
    union { u32 m_flags; u8 m_flagB[4]; };
    u32 m_team;
    u8 pad38[PMR_VIEW_SIZE(0xA0 - 0x38, 0xE0 - 0x64)];
    Vector m_rot;
    u8 padB0[PMR_VIEW_SIZE(0x130 - 0xB0, 0x178 - 0xF0)];
    ODef58F0* m_def;
    void Release();
};

// FUNCTION: PMR 0x004958F0 // PSP: ProcessCrittersForProjectile(void*, Thing_Projectile*)
void ProcessCrittersForProjectile(__w64 int a, Thing_Projectile* o)
{
    if (!o->m_world->m_pDynamicObjectManager)
        return;
    u32 mask = o->m_world->GetThingTypeData(0x129A71C4)->m_domMask;
    float fwd = DotR(o->GetXform()->m_20, *o->GetVelocity());
    Vector probe;
    probe.ScaleAdd(o->GetXform()->m_pos, *o->GetVelocity(), g_fDeltaTimeSec );
    Grid58F0* g = (Grid58F0*)o->m_world->m_pDynamicObjectManager;
    Found58F0 found[0x80];
    u32 n = g->Find(&o->GetXform()->m_pos, &probe, mask, found, 0x80);
    Found58F0* f = found;
    for (; n > 0; n--, f++) {
        Crit58F0* c = f->m_obj;
        if (!c)
            continue;
        for (u32 j = 0; j < c->m_def->m_partCount; j++) {
            Hit58F0 hit;
            memset(&hit, 0, sizeof(hit));
            if (c->m_parts[j].m_radius <= 0.0f)
                continue;
            Vector* po = &c->m_def->m_parts[j].m_offset;
            Vector wp;
            wp.TransformOrientation(po, c->GetXform());
            Vector p;
            if (c->m_def->m_4 && c->m_skel.m_bones) {
                Mat64_58F0* b = c->GetBoneMatrix(c->m_def->m_parts[j].m_bone);
                p.x = wp.x + b->m_30;
                p.y = wp.y + b->m_34;
                p.z = wp.z + b->m_38;
            } else {
                p.x = wp.x + c->GetXform()->m_pos.x;
                p.y = wp.y + c->GetXform()->m_pos.y;
                p.z = wp.z + c->GetXform()->m_pos.z;
            }
            float t = g_fDeltaTimeSec ;
            Collisions_Process* coll = o->m_world->m_pCollisions;
            if (coll)
                coll->RaySphereTest(&o->GetXform()->m_pos, o->GetVelocity(), &p, RADIUS58F0(c->m_parts[j].m_radius), &t, &hit);
            if (!(t < g_fDeltaTimeSec ))
                continue;
            ODef58F0* d = o->m_def;
            __w64 unsigned int fx = d->m_fx;
            float imp = fwd / (1.0f / d->m_mass + 1.0f / c->GetMass());
            o->GetXform()->m_pos = hit.m_pos;
            hit.m_dir.x = o->GetXform()->m_20.x;
            hit.m_dir.y = o->GetXform()->m_20.y;
            hit.m_dir.z = o->GetXform()->m_20.z;
            hit.m_4 = o;
            hit.m_18 = c;
            hit.m_60 = (Spawn58F0*)c->m_def->m_parts[j].m_spawn;
            Spawn58F0* s;
            if (c->m_parts[j].m_hp > 0 && (s = c->m_def->m_parts[j].m_spawn) != 0 && s->m_count > 0) {
                SpawnMsg58F0 m1;
                m1.m_thing = s->m_things[RandomAdd_s32(0, s->m_count)];
                m1.m_pos = hit.m_pos;
                m1.m_rot = o->m_rot;
                m1.m_vel.SetIdentity();
                m1.m_54 = o->m_28;
                m1.m_58 = 0.0f;
                m1.m_5c = 0.0f;
                m1.m_spin.SetIdentity();
                m1.m_flag = (o->m_flags >> 27) & 1;
                m1.m_0 = o->m_team;
                m1.m_4 = 0;
                float dd = DotProduct(&hit.m_dir, &o->GetXform()->m_20);
                Vector rot;
                if (dd < -0.985f) {
                    Vector axis;
                    axis.Set(0.0f, 1.0f, 0.0f, 1.0f);
                    rot.SetAxisAngle(axis, 3.1415925f);
                    m1.m_rot.SetProduct(rot, o->m_rot);
                } else {
                    float angle = SafeAcos(dd);
                    Vector h;
                    h = hit.m_dir;
                    Vector axis2;
                    axis2.Cross(&o->GetXform()->m_20, &h);
                    if (dd > 0.99f)
                        axis2 = o->GetXform()->m_0;
                    else
                        axis2.Normalize();
                    rot.SetAxisAngle(axis2, angle);
                    m1.m_rot.SetProduct(rot, o->m_rot);
                }
                o->m_world->CreateThing((Thing_Base*)o, 0x129960A0, &m1);
                fx = 0;
            }
            if (c->m_team != o->m_team) {
                if (c->m_parts[j].m_hp > o->GetDamage())
                    c->m_parts[j].m_hp -= o->GetDamage();
                else {
                    c->m_parts[j].m_hp = 0;
                    c->RunAction(c->m_def->m_parts[j].m_action);
                }
                c->Damage(&hit, imp, o->GetDamage());
                if (fx) {
                    SpawnMsg58F0 m2;
                    m2.m_58 = 0.0f;
                    m2.m_5c = 0.0f;
                    m2.m_54 = o->m_28;
                    m2.m_thing = fx;
                    m2.m_spin.SetIdentity();
                    m2.m_flag = (o->m_flags >> 27) & 1;
                    m2.m_vel = *o->GetVelocity();
                    m2.m_pos = hit.m_pos;
                    m2.m_rot = o->m_rot;
                    m2.m_0 = o->m_team;
                    m2.m_4 = 0;
                    o->m_world->CreateThing((Thing_Base*)o, 0x129960A0, &m2);
                }
                o->GetVelocity()->x = 0;
                o->GetVelocity()->y = 0;
                o->GetVelocity()->z = 0;
                o->Release();
                o->m_flagB[1] |= 0x10;
            }
            break;
        }
    }
}

PMR_COFFSET(Crit58F0, m_skel, 0x1C4); PMR_COFFSET(Crit58F0, m_parts, 0x420); PMR_COFFSET(Crit58F0, m_def, 0x4C8);
#if !defined(_MSC_VER) && __SIZEOF_POINTER__ == 8
static_assert(__builtin_offsetof(Thing_Projectile, m_world) == 0x30 && __builtin_offsetof(Thing_Projectile, m_28) == 0x50
    && __builtin_offsetof(Thing_Projectile, m_flags) == 0x5C && __builtin_offsetof(Thing_Projectile, m_team) == 0x60
    && __builtin_offsetof(Thing_Projectile, m_rot) == 0xE0 && __builtin_offsetof(Thing_Projectile, m_def) == 0x178
    && __builtin_offsetof(ODef58F0, m_mass) == 0x30 && __builtin_offsetof(ODef58F0, m_fx) == 0x48
    && __builtin_offsetof(SpawnMsg58F0, m_thing) == 0x50 && __builtin_offsetof(SpawnMsg58F0, m_58) == 0x60
    && __builtin_offsetof(SpawnMsg58F0, m_flag) == 0x6C, "bump_base_004958F0.cpp's native views");
#endif
