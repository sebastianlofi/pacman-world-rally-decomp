#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/Memory.h"
#include "pmr/Singleton.h"

namespace CollisionLib { class CollisionGrid; class CollisionProcess_Base; class CollisionHistory; }
// GLOBAL: PMR 0x0081D044
CollisionLib::CollisionGrid* gCollisionGrid;
// GLOBAL: PMR 0x0081D048
CollisionLib::CollisionProcess_Base* gCollisionProcess;
// GLOBAL: PMR 0x0081D04C
CollisionLib::CollisionHistory* gCollisionHistory;
// FUNCTION: PMR 0x004A7830 // PSP: SetCollisionGridStatic(CollisionLib::CollisionGrid*, CollisionLib::CollisionProcess_Base*)
void SetCollisionGridStatic(CollisionLib::CollisionGrid* grid, CollisionLib::CollisionProcess_Base* process) { gCollisionGrid = grid; gCollisionProcess = process; }

// FUNCTION: PMR 0x004A7850 // PSP: SetCollisionHistoryStatic(CollisionLib::CollisionHistory*)
void SetCollisionHistoryStatic(CollisionLib::CollisionHistory* history) { gCollisionHistory = history; }

// FUNCTION: PMR 0x004A80B0 // PSP: SphereHitsBSP2(const Vector*, const Vector*, float, CollisionLib::CollisionBSPNode*, BoundingBox*, unsigned int, unsigned int, Vector*, int*, float*, Vector*, unsigned int*)
bool SphereHitsBSP2(const void* start, const void* end, float radius, void* node, void* box, u32 a, u32 b,
                    void* normal, int* poly, float* t, void* point, u32* flags)
{
    return false;
}

// GLOBAL: PMR 0x0081D038
u16 iCurrentSweep;
// FUNCTION: PMR 0x004A7860 // PSP: UpdateSweepFlag()
void UpdateSweepFlag() { ++iCurrentSweep; }

#if defined(_MSC_VER)
int F4AAA30(__w64 int a, __w64 int b, float* c, __w64 int d, __w64 int e, __w64 int f, int g);
#else
bool F4AAA30(__w64 int a, __w64 int b, float* c, __w64 int d, __w64 int e, __w64 int f, int g);   // RayHitsBSPCell
#endif
// FUNCTION: PMR 0x004AB010 // PSP: RayBSPTest(Vector*, Vector*, CollisionLib::CollisionCell*, float, CollisionLib::CollisionInfo*)
float RayBSPTest(__w64 int a, __w64 int b, __w64 int c, float value, __w64 int e)
{
    F4AAA30(a, b, &value, c, 0, e, 0);
    return value;
}

// The sphere sweep: the BSP ray test with the sphere radius set in the ray info (g_RayVsBSPInfo).
struct RayVsBSPInfo { void* m_nodes; void* m_node; __w64 int m_clip; int m_c; PMR_VIEW_ALIGN16 float m_min[4]; float m_max[4]; float m_hitPlane[4]; float m_hitPoint[4]; u32 m_hitId; float m_frac; int m_58; float m_radius; u8 pad60[0x10]; };
extern RayVsBSPInfo g_RayVsBSPInfo;
// FUNCTION: PMR 0x004AABF0 // PSP: SphereHitsBSPCell(const Vector*, const Vector*, float, CollisionLib::CollisionCell*, float*, Vector*, AABB*, unsigned int*, CollisionLib::CollisionInfo*)
int SphereHitsBSPCell(__w64 int a, __w64 int b, float radius, __w64 int cell, float* t, __w64 int normal, __w64 int box, __w64 int flags, __w64 int info)
{
    g_RayVsBSPInfo.m_radius = radius;
    int r = F4AAA30(a, b, t, cell, box, info, 0);
    g_RayVsBSPInfo.m_radius = 0.0f;
    return r;
}

// Ray query against the world collision mesh (gCollisionGrid, mesh mode 1 only); fills the hit point
// and normalises the hit normal.
struct Vec3_4AAF90 { float x, y, z; };
class __declspec(align(16)) Normal4AAF90 { public: float x, y, z, w; void Normalize(); };
struct Hit4AAF90 {
    u8 pad0[PMR_VIEW_SIZE(0x30, 0x50)];
    float m_px, m_py, m_pz;
    u8 pad3c[0x70 - 0x3C];
    Normal4AAF90 m_normal;
};
struct World4AAF90 { u8 pad[PMR_VIEW_SIZE(0x58, 0x70)]; int m_mode; };
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || __builtin_offsetof(World4AAF90, m_mode) == 0x70, "World4AAF90: CollisionGrid::m_mode natively");
#endif
bool RayTest4A8890(const Vec3_4AAF90* origin, const Vec3_4AAF90* dir, __w64 int flags, float* t, Hit4AAF90* hit);
// FUNCTION: PMR 0x004AAF90
bool RayCast4AAF90(const Vec3_4AAF90* origin, const Vec3_4AAF90* dir, __w64 int flags, float* t, Hit4AAF90* hit)
{
    bool r = false;
    World4AAF90* w = (World4AAF90*)gCollisionGrid;
    if (w) {
        if (w->m_mode == 1) {
            if (RayTest4A8890(origin, dir, flags, t, hit)) {
                if (hit) {
                    hit->m_px = dir->x * *t + origin->x;
                    hit->m_py = dir->y * *t + origin->y;
                    hit->m_pz = dir->z * *t + origin->z;
                    hit->m_normal.Normalize();
                }
                r = true;
            }
        } else {
            return false;
        }
    }
    return r;
}

class __declspec(align(16)) Tmp4AAC30 { public: float x, y, z, w; };
void Sweep4AAA30(const Vec3_4AAF90* from, const Vec3_4AAF90* to, float* t, __w64 int flags, Hit4AAF90* hit, __w64 int e, int f);   // RayHitsBSPCell: flags the cell, e the info
// FUNCTION: PMR 0x004AAC30 // PSP: SphereBSPTest(Vector*, float, Vector*, CollisionLib::CollisionCell*, float, CollisionLib::CollisionInfo*)
float SphereBSPTest(const Vec3_4AAF90* from, int filter, const Vec3_4AAF90* to, __w64 int flags, float t, __w64 int e)
{
    Tmp4AAC30 start;
    start.x = t;
    ((int&)g_RayVsBSPInfo.m_radius) = filter;
    Sweep4AAA30(from, to, &t, flags, 0, e, 0);
    ((int&)g_RayVsBSPInfo.m_radius) = 0;
    return t;
}

class __declspec(align(16)) CVec4_4A9B40 { public: float x, y, z, w; CVec4_4A9B40& operator=(const CVec4_4A9B40& o); };
struct Contact4A9B40 {
    CVec4_4A9B40 m_pos;
    CVec4_4A9B40 m_normal;
    int m_a, m_b;
    u32 m_used;
};
namespace CollisionLib { struct CollisionPair; struct CollisionTriPair; }
extern CollisionLib::CollisionPair* m_pCollisionPairCache;
extern int m_iMaxCollisionPairs;
extern CollisionLib::CollisionTriPair* m_pCollisionTriPairCache;
extern int m_iMaxCollisionTriPairs;
// FUNCTION: PMR 0x004A9B40
bool TakeContact4A9B40(int a, int b, CVec4_4A9B40* pos, CVec4_4A9B40* normal)
{
    for (u32 i = 0; i < ((u32&)m_iMaxCollisionPairs); i++) {
        if (a == ((Contact4A9B40*&)m_pCollisionPairCache)[i].m_a && b == ((Contact4A9B40*&)m_pCollisionPairCache)[i].m_b) {
            *pos = ((Contact4A9B40*&)m_pCollisionPairCache)[i].m_pos;
            *normal = ((Contact4A9B40*&)m_pCollisionPairCache)[i].m_normal;
            ((Contact4A9B40*&)m_pCollisionPairCache)[i].m_used = 0;
            return true;
        }
        if (b == ((Contact4A9B40*&)m_pCollisionPairCache)[i].m_a && a == ((Contact4A9B40*&)m_pCollisionPairCache)[i].m_b) {
            *pos = ((Contact4A9B40*&)m_pCollisionPairCache)[i].m_pos;
            normal->x = -((Contact4A9B40*&)m_pCollisionPairCache)[i].m_normal.x;
            normal->y = -((Contact4A9B40*&)m_pCollisionPairCache)[i].m_normal.y;
            normal->z = -((Contact4A9B40*&)m_pCollisionPairCache)[i].m_normal.z;
            ((Contact4A9B40*&)m_pCollisionPairCache)[i].m_used = 0;
            return true;
        }
    }
    return false;
}

struct Cached4A98D0 {
    CVec4_4A9B40 m_pos;
    CVec4_4A9B40 m_normal;
    int m_b;
    int m_a;
    u32 m_age;
};
// FUNCTION: PMR 0x004A98D0 // PSP: CollisionTriCache_Set(const void*, void*, Vector*, Vector*)
void CollisionTriCache_Set(int a, int b, const CVec4_4A9B40* pos, const CVec4_4A9B40* normal)
{
    u32 oldest = 0;
    u32 slot = 0;
    u32 i;
    for (i = 0; i < ((u32&)m_iMaxCollisionTriPairs); i++) {
        if (a == ((Cached4A98D0*&)m_pCollisionTriPairCache)[i].m_a && b == ((Cached4A98D0*&)m_pCollisionTriPairCache)[i].m_b) {
            ((Cached4A98D0*&)m_pCollisionTriPairCache)[i].m_age = 0;
            ((Cached4A98D0*&)m_pCollisionTriPairCache)[i].m_normal = *normal;
            ((Cached4A98D0*&)m_pCollisionTriPairCache)[i].m_pos = *pos;
            return;
        }
    }
    for (i = 0; i < ((u32&)m_iMaxCollisionTriPairs); i++) {
        if (((Cached4A98D0*&)m_pCollisionTriPairCache)[i].m_a == 0) {
            slot = i;
            break;
        }
        if (((Cached4A98D0*&)m_pCollisionTriPairCache)[i].m_age > oldest) {
            oldest = ((Cached4A98D0*&)m_pCollisionTriPairCache)[i].m_age;
            slot = i;
        }
    }
    ((Cached4A98D0*&)m_pCollisionTriPairCache)[slot].m_age = 0;
    ((Cached4A98D0*&)m_pCollisionTriPairCache)[slot].m_normal = *normal;
    ((Cached4A98D0*&)m_pCollisionTriPairCache)[slot].m_pos = *pos;
    ((Cached4A98D0*&)m_pCollisionTriPairCache)[slot].m_a = a;
    ((Cached4A98D0*&)m_pCollisionTriPairCache)[slot].m_b = b;
}

// FUNCTION: PMR 0x004A99C0 // PSP: CollisionPairCache_Set(const void*, const void*, Vector*, Vector*)
void CollisionPairCache_Set(int a, int b, const CVec4_4A9B40* pos, const CVec4_4A9B40* normal)
{
    u32 oldest = 0;
    u32 slot = 0;
    u32 i;
    for (i = 0; i < ((u32&)m_iMaxCollisionPairs); i++) {
        if (a == ((Contact4A9B40*&)m_pCollisionPairCache)[i].m_a && b == ((Contact4A9B40*&)m_pCollisionPairCache)[i].m_b) {
            ((Contact4A9B40*&)m_pCollisionPairCache)[i].m_used = 0;
            ((Contact4A9B40*&)m_pCollisionPairCache)[i].m_normal = *normal;
            ((Contact4A9B40*&)m_pCollisionPairCache)[i].m_pos = *pos;
            return;
        }
        if (b == ((Contact4A9B40*&)m_pCollisionPairCache)[i].m_a && a == ((Contact4A9B40*&)m_pCollisionPairCache)[i].m_b) {
            ((Contact4A9B40*&)m_pCollisionPairCache)[i].m_used = 0;
            ((Contact4A9B40*&)m_pCollisionPairCache)[i].m_normal.x = -normal->x;
            ((Contact4A9B40*&)m_pCollisionPairCache)[i].m_normal.y = -normal->y;
            ((Contact4A9B40*&)m_pCollisionPairCache)[i].m_normal.z = -normal->z;
            ((Contact4A9B40*&)m_pCollisionPairCache)[i].m_pos = *pos;
            return;
        }
    }
    for (i = 0; i < ((u32&)m_iMaxCollisionPairs); i++) {
        if (((Contact4A9B40*&)m_pCollisionPairCache)[i].m_a == 0) {
            slot = i;
            break;
        }
        if (((Contact4A9B40*&)m_pCollisionPairCache)[i].m_used > oldest) {
            oldest = ((Contact4A9B40*&)m_pCollisionPairCache)[i].m_used;
            slot = i;
        }
    }
    ((Contact4A9B40*&)m_pCollisionPairCache)[slot].m_used = 0;
    ((Contact4A9B40*&)m_pCollisionPairCache)[slot].m_normal = *normal;
    ((Contact4A9B40*&)m_pCollisionPairCache)[slot].m_pos = *pos;
    ((Contact4A9B40*&)m_pCollisionPairCache)[slot].m_a = a;
    ((Contact4A9B40*&)m_pCollisionPairCache)[slot].m_b = b;
}
