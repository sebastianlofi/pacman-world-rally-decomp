#include "pmr/types.h"
#include "pmr/CritterLayout.h"
#include "pmr/ViewSize.h"
#include "pmr/Memory.h"

class __declspec(align(16)) Vec95560
{
public:
    float x, y, z, w;
    Vec95560& operator=(const Vec95560& o);
    __declspec(noinline) float DistSq(const Vec95560* o) const
    {
        float dx = x - o->x;
        float dy = y - o->y;
        float dz = z - o->z;
        return dx * dx + dy * dy + dz * dz;
    }
};
struct Xform95560 { u8 pad0[0x30]; Vec95560 m_pos; };

struct PathNode95560
{
    u8 pad0[0x20];
    Vec95560 m_pos;
    u8 pad30[PMR_VIEW_SIZE(0x3C - 0x30, 0x18)];
    u32 m_count;
    int* m_links;
    float m_radius;
    u8 pad48[0x4C - 0x48];
    u8 m_weight;
};
struct NavPoints_Process
{
    u8 FindNearest(const Vec95560* pos, int* id, float* dist, u8* exact);
    PathNode95560* GetNode(int id);
};
struct World95560 { u8 pad0[PMR_VIEW_SIZE(0xCC, 0x100)]; NavPoints_Process* m_paths; };

class Script_TargetType { public: u32 m_0; __w64 unsigned int m_4; };
class Script_TargetSelection
{
public:
    u32 m_0;
    Script_TargetType* m_type;
    float m_8;
    float m_c;
    u32 m_10[4];
    u8 m_20;
};
#if !defined(_MSC_VER)
static_assert(sizeof(Script_TargetType) == 2 * sizeof(void*) && __builtin_offsetof(Script_TargetSelection, m_20) == (sizeof(void*) == 8 ? 0x28 : 0x20),
              "pmr/PackRecords_Thing.h Script_TargetType / Script_TargetSelection natively");
#endif
// GLOBAL: PMR 0x0050B674
Script_TargetType g_NavPointTargetType = { 3, 0 };
// GLOBAL: PMR 0x0050B67C
Script_TargetSelection g_NavPointTargetScript = { 1, &g_NavPointTargetType, -1.0f, -1.0f };

struct Spec95560
{
    u8 m_result;
    u8 pad1[3];
    Script_TargetSelection* m_target;
    void* m_obj;
    void* m_C;
    float m_10;
    float m_14;
    u8 pad18[PMR_VIEW_SIZE(0x40 - 0x18, 0x38)];
};
struct __declspec(align(16)) SpecA95560 : Spec95560 {};

#if !defined(_MSC_VER)
#define RandomRange_49D700 RandomNumberGenerator_GetRandomInteger
#endif
extern "C" int RandomRange_49D700(int lo, int hi);

class Critter95560
{
public:
    virtual void V0(); virtual void V1();
    virtual Xform95560* GetXform();
    u8 pad4[PMR_CPAD(0x4, 0x18)];
    World95560* m_world;
    u8 pad1C[PMR_CPAD(0x1C, 0x5A0)];
    PathNode95560* m_node;
    int m_nodeId;

    NavPoints_Process* Paths() { return m_world->m_paths; }
    // Walk on from n to a weighted random successor (or drop the node when there is none).
    __forceinline void Advance(PathNode95560* n, int& id)
    {
        u32 count = m_node->m_count;
        if (count == 0)
            id = -1;
        else if (count == 1)
            id = m_node->m_links[0];
        else {
            int total = 0;
            u16 i = 0;
            for (i = 0; i < m_node->m_count; i++)
                total += Paths()->GetNode(m_node->m_links[i])->m_weight;
            int r = RandomRange_49D700(0, total);
            for (i = 0; i < m_node->m_count - 1; i++) {
                int w = Paths()->GetNode(m_node->m_links[i])->m_weight;
                if (r < w)
                    break;
                r -= w;
            }
            id = m_node->m_links[i];
        }
        if (id != -1) {
            m_node = Paths()->GetNode(id);
            m_nodeId = id;
        } else {
            m_node = 0;
            m_nodeId = -1;
        }
    }
    u8 TestTarget(void* a, Spec95560* spec, Spec95560* out, bool store);
    u8 FollowPath(Spec95560* t, Spec95560* found);
};

// FUNCTION: PMR 0x00495560 // STANDIN: m_node& alias used for one read beside m_node
u8 Critter95560::FollowPath(Spec95560* t, Spec95560* found)
{
    int id = -1;
    u8 exact;
    float dist;
    Vec95560 pos;
    pos = GetXform()->m_pos;
    pos.y += 1.0f;
    if (!m_node || !t || !t->m_result || t->m_target != &g_NavPointTargetScript) {
        if (Paths() && Paths()->FindNearest(&pos, &id, &dist, &exact)) {
            m_node = Paths()->GetNode(id);
            m_nodeId = id;
            if (exact)
                Advance(m_node, id);
        } else {
            m_node = 0;
            m_nodeId = -1;
        }
    }
    while (m_node) {
        PathNode95560*& node = m_node;
        dist = m_node->m_radius;
        if (!(node->m_pos.DistSq(&pos) < dist * dist))
            break;
        Advance(m_node, id);
    }
    if (m_node) {
    SpecA95560 s;
    s.m_result = 1;
    s.m_C = &m_node->m_pos;
    s.m_10 = 0.0f;
    s.m_14 = 0.0f;
    s.m_target = &g_NavPointTargetScript;
    s.m_obj = 0;
    return TestTarget(&g_NavPointTargetScript, &s, found, true);
    }
    return 0;
}

PMR_COFFSET(Critter95560, m_node, 0x5A0); PMR_COFFSET(Critter95560, m_nodeId, 0x5A4);
