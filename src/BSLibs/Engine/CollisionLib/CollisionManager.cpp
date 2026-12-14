#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/Memory.h"
#include "pmr/Array.h"
#include "pmr/Matrix.h"
#include "pmr/Sphere.h"
#include <string.h>

namespace CollisionLib { class CollisionActor_Base; }
struct Pair4A6E70 {
    u32 m_a;
    __w64 unsigned int m_b;
    void Clear() { m_a = 0; m_b = 0; }
    bool IsValid() const { return m_a == 0 ? m_b != 0 : m_b != (__w64 unsigned int)-1; }
};
struct Geom4A4B90 {
    u8 m_0;
    u8 m_type;
    u8 pad[2];
    u32 m_4;
    void* m_8;
    __w64 unsigned int m_c;
    float m_scale;
    __w64 unsigned int m_14;
};
struct Node4A4B90 {
    void* m_0;                  // (Script_CollisionFilter*)
    u32 m_count;
    void* m_child;
};
struct Part4A6F80;
struct Script_CollisionProperties {
    float m_size;
    Part4A6F80* m_part;
    Node4A4B90* m_first;
    Node4A4B90* m_last;
};
struct Shape4A71B0 { u8 m_0; u8 m_type; u8 pad2[2]; int m_4; void* m_8; __w64 int m_c; float m_scale; union { float m_radius; void* m_cell; }; };
struct Info4A49D0 {
    int m_0; CollisionLib::CollisionActor_Base* m_4; int m_8; int m_c; int m_10;
    void Clear() { m_0 = 0; m_4 = 0; }
    bool IsValid() const { return m_0 == 0 ? m_4 != 0 : m_4 != (CollisionLib::CollisionActor_Base*)-1; }
};
struct Query4A4D30 {
    int m_kind; void* m_data; u8 m_flag;
    Query4A4D30(int kind, void* data, u8 flag) : m_kind(kind), m_data(data), m_flag(flag) {}
};

namespace CollisionLib { class CollisionInfo; }
struct Collisions_Process { static bool RayBoxTest(Vector* point, Vector* dir, void* mesh, float* t, CollisionLib::CollisionInfo* hit); };
bool Sphere_Vs_BoundingBox(Vector* sphere, Vector* dir, void* mesh, float* t, CollisionLib::CollisionInfo* hit);
bool RayHitsCell(Vector* point, Vector* dir, void* cell, float* t, CollisionLib::CollisionInfo* hit, u8 flag);
bool Ray_Vs_Sphere(Vector* point, Vector* dir, float* t, void* box, CollisionLib::CollisionInfo* hit);
bool Sphere_Vs_Sphere(void* a, Vector* aDir, void* b, Vector* bDir, float* t, CollisionLib::CollisionInfo* hit);
float OBoxHitsOBox(void* a, Vector* aDir, void* b, Vector* bDir, float t, CollisionLib::CollisionInfo* hit);
bool OBoxHitsCell(void* a, Vector* dir, void* cell, float* t, CollisionLib::CollisionInfo* hit);
bool SphereHitsCell(Vector* box, Vector* dir, float w, void* cell, float* t, CollisionLib::CollisionInfo* hit);

namespace CollisionLib {
class CollisionQuery;
class CollisionInfo;
class ExclusionActor;
class CollisionActor_Base
{
public:
    virtual int Key();
    virtual void V1(); virtual void V2(); virtual void V3(); virtual void V4(); virtual void V5();
    virtual bool Accept(CollisionActor_Base* owner, int set, Array<ExclusionActor>* exclusions);
    virtual void V7();
    virtual bool Reject(CollisionInfo* rec);
};
class CollisionProcess_Base
{
public:
    virtual void V0();
    virtual void V1();
    virtual int DefaultMask();
    virtual u32 Mask();
    virtual __w64 int Create(int v);
    virtual void V5();
    virtual u32 Query(Sphere* s, u32 mask, void** out, u32 max);
};

class CollisionInfo {
public:
    Info4A49D0 m_a;
    Info4A49D0 m_b;
    u8 pad28[0x8];
    Vector m_rot;
    Vector m_pos;
    Vector m_50;
    __w64 int m_60;
    u8 pad64[PMR_VIEW_SIZE(0x1C, 0x18)];
    union {
        u32 m_80;
        float m_time;
    };
    u8 m_84;
    u8 pad85[0x0B];
    CollisionInfo() {}
    void Init(const Vector& v, float time);
    void Finalize(char flip, CollisionProcess_Base* process);
    void Transform(const Matrix& m);
    CollisionInfo& operator=(const CollisionInfo& o);
    static int SortCmp(const void* a, const void* b);
};

class ExclusionActor
{
public:
    CollisionActor_Base* m_actor;
    char m_4;
    char m_5;
    u8 pad6[2];
    ExclusionActor() {}
    bool operator==(const ExclusionActor& o) const { return m_actor == o.m_actor; }
};

class CollisionNode {
public:
    CollisionQuery* m_desc;
    bool m_active;
    u8 pad5[PMR_VIEW_SIZE(0x1B, 0x17)];
    float m_scale;
    u8 pad24[0xC];
    u8 m_xform[0x30];
    Vector m_pos;
    int m_index;
    int m_part;
    int m_group;
    u8 pad7c[4];
    Shape4A71B0* m_shape;
    CollisionProcess_Base* m_keys;
    u8 m_hasPos;
    u8 pad89[7];
    Vector m_pos2;
    u8 m_typeOverride;
    u8 pada1[3];
    int m_type;
    u8 padA8[PMR_VIEW_SIZE(0x1E0 - 0xA8, 0x200 - 0xB8)];
    CollisionNode(CollisionQuery* q, CollisionProcess_Base* keys) { m_desc = q; m_active = true; m_keys = keys; Reset(); }
    void Reset() { m_part = -1; m_index = -1; m_group = 0; m_shape = 0; }
    bool InitNext(u32 mask);
    void GetInfo(Info4A49D0* out);
    float Radius();
    Vector* Dir();
    int Type();
    void* GetSphere(const Matrix* m);
#if defined(_MSC_VER)
    void* GetBoundingBox(const Matrix* m);
#else
    void* GetBoundingBox(int unused);
#endif
    void* GetOBox(const Matrix* m);
};

class CollisionQuery {
public:
    Matrix m_xform;
    Vector m_scale;
    float m_radius;
    u8 pad54[0xC];
    Sphere m_sphere;
    int m_70;
    int m_74;
    u8 m_flipped;
    u8 m_79, m_7a, m_7b;
    int m_7c, m_80;
    CollisionLib::CollisionActor_Base* m_owner;
    Script_CollisionProperties* m_desc;
    Vector* Pos() { return (Vector*)m_xform.m[3]; }
    __forceinline int Key() { if (m_79) return m_7c; if (m_owner) return m_owner->Key(); return -1; }
    u32 GetDOMMask(CollisionProcess_Base* process);
    void Init(Script_CollisionProperties* d, const Matrix* m, const Vector* s, float r, CollisionLib::CollisionActor_Base* o, int a, int b);
};

class CollisionGrid;
class CollisionGridContainer
{
public:
    CollisionGrid* m_grid;
    CollisionGridContainer() : m_grid(0) {}
    bool ActorCollidesWithGrid(const Query4A4D30& q, const void* pos, float time, CollisionInfo* info);
};

class CollisionHistory;

class CollisionManager {
public:
    CollisionManager();
    virtual ~CollisionManager();
#if !defined(_MSC_VER)
    void Release();
#endif
    CollisionProcess_Base* m_owner;
    CollisionGrid* m_14;
    Array<CollisionActor_Base*>* m_actors;
    CollisionGridContainer m_grid;
    CollisionProcess_Base* m_20;
    u32 m_24;
    bool m_pending;
    u8 pad29[3];
    CollisionInfo* m_pendingBuf;
    u32 m_pendingCount;
    Array<CollisionInfo> m_infoCache;
    u8 pad4c[4];
    CollisionInfo m_infoBuffer[5];
    Array<ExclusionActor> m_exclusions;
    ExclusionActor m_exclusionBuffer[10];
    bool m_renderFlags[5];
    u8 m_38d;

    bool HasRenderFlags(u32 mask);
    void SetRenderFlags(u32 mask);
    void ClearRenderFlags(u32 mask);
    CollisionHistory* GetCollisionHistory();
    Script_CollisionProperties* GetDefaultRayCollisionScript();
    Script_CollisionProperties* GetDefaultSphereCollisionScript();
    bool CollisionNode_Vs_StaticMeshes(CollisionNode* b, CollisionInfo* info);
    bool CollisionNode_Vs_CollisionNode(CollisionNode* b, CollisionNode* other, CollisionInfo* hit);
    bool CollisionNodeRotate_Vs_StaticMeshes(CollisionNode* b, CollisionNode* target, CollisionInfo* hit);
    bool CollisionNodeRotate_Vs_CollisionNode(CollisionNode* b, CollisionNode* target, CollisionNode* other, CollisionInfo* hit);
    void SetCollisionInfoCache(CollisionInfo* buf, u32 count, bool keep);
    void InitCollisionInfoCache(CollisionInfo* buf, u32& flags, const Vector& v, float time);
    void FinalizeCollisionInfo(CollisionQuery* query);
    CollisionInfo* GetCollisionInfo(CollisionNode* node, u32 flags);
    void CleanUpActorExclusionList();
    void Init(CollisionProcess_Base& process);
    Array<CollisionInfo>* GetCollisionInfoCache(bool sort, bool compact);
    void RemoveActorFromExclusionList(CollisionActor_Base* actor);
    bool AddActorToExclusionList(CollisionActor_Base* actor, char a, char b);
    bool ActorCollidesRotate(CollisionQuery& a, CollisionQuery& b, CollisionInfo* buf, u32 flags);
    bool ActorCollides(CollisionQuery& a, CollisionInfo* buf, u32 flags);
    bool RayCollides(const Vector& from, const Vector& dir, float len, CollisionInfo* info, u32 flags, u32 mask);
    bool SphereCollides(const Sphere& sphere, const Vector& dir, float len, CollisionInfo* info, u32 flags, u32 mask);
    bool RayCollides(const Vector& from, const Vector& to, CollisionInfo* info, u32 flags, u32 mask);
    bool SphereCollides(const Sphere& sphere, const Vector& to, CollisionInfo* info, u32 flags, u32 mask);
};
}

// FUNCTION: PMR 0x004A4950
Sphere& Sphere::SetSwept(const Sphere& s, const Vector& dir, const float len)
{
    float r = s.w;
    Scale(dir, len * 0.5f);
    w = Magnitude() + r;
    Vector_Base::operator+=(s);
    return *this;
}

// FUNCTION: PMR 0x004A49A0 // PSP: static CollisionLib::CollisionInfo::SortCmp(const void*, const void*)
int CollisionLib::CollisionInfo::SortCmp(const void* a, const void* b)
{
    return ((const CollisionInfo*)a)->m_time > ((const CollisionInfo*)b)->m_time ? 1 : 0;
}

// FUNCTION: PMR 0x004A49D0
inline void CollisionLib::CollisionNode::GetInfo(Info4A49D0* out)
{
    out->m_0 = 0;
    out->m_4 = m_desc->m_owner;
    out->m_8 = m_shape->m_0 ? m_shape->m_4 : -1;
    out->m_c = m_part;
    out->m_10 = m_group;
}

// FUNCTION: PMR 0x004A4A20
inline float CollisionLib::CollisionNode::Radius()
{
    if (m_desc->m_7b)
        return m_desc->m_sphere.w * m_scale;
    return m_shape->m_radius * m_scale;
}

// FUNCTION: PMR 0x004A4A40
inline Vector* CollisionLib::CollisionNode::Dir()
{
    if (m_hasPos)
        return &m_pos2;
    return &m_desc->m_scale;
}

// FUNCTION: PMR 0x004A4A60
inline int CollisionLib::CollisionNode::Type()
{
    if (m_typeOverride)
        return m_type;
    return m_shape->m_type;
}

// FUNCTION: PMR 0x004A4A80 // PSP: CollisionLib::CollisionManager::HasRenderFlags(unsigned int)
bool CollisionLib::CollisionManager::HasRenderFlags(u32 mask)
{
    bool r = false;
    if (!mask || (mask & 1))
        r = r || m_renderFlags[0];
    if (!mask || (mask & 2))
        r = r || m_renderFlags[1];
    if (!mask || (mask & 4))
        r = r || m_renderFlags[2];
    if (!mask || (mask & 8))
        r = r || m_renderFlags[3];
    if (!mask || (mask & 0x10))
        r = r || m_renderFlags[4];
    return r;
}

// FUNCTION: PMR 0x004A4B00 // PSP: CollisionLib::CollisionManager::SetRenderFlags(unsigned int)
void CollisionLib::CollisionManager::SetRenderFlags(u32 mask)
{
    if (mask & 1)
        m_renderFlags[0] = true;
    if (mask & 2)
        m_renderFlags[1] = true;
    if (mask & 4)
        m_renderFlags[2] = true;
    if (mask & 8)
        m_renderFlags[3] = true;
    if (mask & 0x10)
        m_renderFlags[4] = true;
}

// FUNCTION: PMR 0x004A4B40 // PSP: CollisionLib::CollisionManager::ClearRenderFlags(unsigned int)
void CollisionLib::CollisionManager::ClearRenderFlags(u32 mask)
{
    if (mask & 1)
        m_renderFlags[0] = false;
    if (mask & 2)
        m_renderFlags[1] = false;
    if (mask & 4)
        m_renderFlags[2] = false;
    if (mask & 8)
        m_renderFlags[3] = false;
    if (mask & 0x10)
        m_renderFlags[4] = false;
}

// FUNCTION: PMR 0x004A4B80 // PSP: CollisionLib::CollisionManager::GetCollisionHistory()
CollisionLib::CollisionHistory* CollisionLib::CollisionManager::GetCollisionHistory()
{
    return 0;
}

static __forceinline void BuildDesc4A4B90(Script_CollisionProperties& d, Node4A4B90& b, Node4A4B90& a, Geom4A4B90& g, u8 type)
{
    memset(&d, 0, sizeof(d));
    memset(&b, 0, sizeof(b));
    memset(&a, 0, sizeof(a));
    memset(&g, 0, sizeof(g));
    d.m_first = &b;
    d.m_last = &b;
    d.m_size = 1.0f;
    b.m_count = 1;
    b.m_child = &a;
    a.m_count = 1;
    a.m_child = &g;
    g.m_type = type;
    g.m_scale = 1.0f;
}
// FUNCTION: PMR 0x004A4B90 // PSP: CollisionLib::CollisionManager::GetDefaultRayCollisionScript()
Script_CollisionProperties* CollisionLib::CollisionManager::GetDefaultRayCollisionScript()
{
    static Node4A4B90 s_a;
    static Node4A4B90 s_b;
    static Geom4A4B90 s_geom;
    static Script_CollisionProperties s_desc;
    static bool s_done;
    if (!s_done) {
        BuildDesc4A4B90(s_desc, s_b, s_a, s_geom, 0xB);
        s_done = true;
    }
    return &s_desc;
}
// FUNCTION: PMR 0x004A4C60 // PSP: CollisionLib::CollisionManager::GetDefaultSphereCollisionScript()
Script_CollisionProperties* CollisionLib::CollisionManager::GetDefaultSphereCollisionScript()
{
    static Node4A4B90 s_a;
    static Node4A4B90 s_b;
    static Geom4A4B90 s_geom;
    static Script_CollisionProperties s_desc;
    static bool s_done;
    if (!s_done) {
        BuildDesc4A4B90(s_desc, s_b, s_a, s_geom, 2);
        s_done = true;
    }
    return &s_desc;
}

// FUNCTION: PMR 0x004A4D30 // PSP: CollisionLib::CollisionManager::CollisionNode_Vs_StaticMeshes(CollisionLib::CollisionNode&, CollisionLib::CollisionInfo&)
bool CollisionLib::CollisionManager::CollisionNode_Vs_StaticMeshes(CollisionNode* b, CollisionInfo* info)
{
    bool r = false;
    int type = b->m_typeOverride ? b->m_type : b->m_shape->m_type;
    switch (type) {
    case 11: {
        const void* pos = b->m_hasPos ? (const void*)&b->m_pos2 : (const void*)((u8*)b->m_desc + 0x40);
        r = m_grid.ActorCollidesWithGrid(Query4A4D30(0, &b->m_pos, m_38d), pos, info->m_time, info);
        break;
    }
    case 0:
    case 3: {
        const void* pos = b->m_hasPos ? (const void*)&b->m_pos2 : (const void*)((u8*)b->m_desc + 0x40);
        r = m_grid.ActorCollidesWithGrid(Query4A4D30(2, b->GetOBox(0), 0), pos, info->m_time, info);
        break;
    }
    case 2:
    case 10: {
        const void* pos = b->m_hasPos ? (const void*)&b->m_pos2 : (const void*)((u8*)b->m_desc + 0x40);
        r = m_grid.ActorCollidesWithGrid(Query4A4D30(1, b->GetSphere(0), 0), pos, info->m_time, info);
        break;
    }
    case 8: {
        const void* pos = b->m_hasPos ? (const void*)&b->m_pos2 : (const void*)((u8*)b->m_desc + 0x40);
        r = m_grid.ActorCollidesWithGrid(Query4A4D30(2, b->GetOBox(0), 0), pos, info->m_time, info);
        break;
    }
    }
    return r;
}

// FUNCTION: PMR 0x004A4ED0 // PSP: CollisionLib::CollisionManager::CollisionNode_Vs_CollisionNode(CollisionLib::CollisionNode&, CollisionLib::CollisionNode&, CollisionLib::CollisionInfo&)
bool CollisionLib::CollisionManager::CollisionNode_Vs_CollisionNode(CollisionNode* a, CollisionNode* b, CollisionInfo* hit)
{
    bool r = false;
    if (!a->m_active || !b->m_active)
        return false;
    const Matrix* xf;
    Vector d, p, s1, s2, box;
    switch (a->Type()) {
    case 11:
        switch (b->Type()) {
        case 0:
        case 3: {
            xf = (const Matrix*)b->m_xform;
            p.InvTransform(a->m_pos, *xf);
            d.InvTransformOrientation(*a->Dir(), *xf);
            r = Collisions_Process::RayBoxTest(&p, &d, b->GetBoundingBox(0), &hit->m_time, hit);
            if (r)
                hit->Transform(*xf);
            break;
        }
        case 2:
        case 10:
            r = Ray_Vs_Sphere(&a->m_pos, a->Dir(), &hit->m_time, b->GetSphere(0), hit);
            break;
        case 8: {
            xf = (const Matrix*)b->m_xform;
            p.InvTransform(a->m_pos, *xf);
            d.InvTransformOrientation(*a->Dir(), *xf);
            void* capsule = b->m_shape->m_cell;
            r = RayHitsCell(&p, &d, capsule, &hit->m_time, hit, m_38d);
            if (r)
                hit->Transform(*xf);
            break;
        }
        }
        break;
    case 0:
    case 3:
    case 8:
        switch (b->Type()) {
        case 0:
        case 3: {
            float t = OBoxHitsOBox(a->GetOBox(0), a->Dir(), b->GetOBox(0), b->Dir(), hit->m_time, hit);
            if (t < hit->m_time) {
                hit->m_time = t;
                r = true;
            }
            break;
        }
        case 2:
        case 10: {
            xf = (const Matrix*)a->m_xform;
            p.InvTransform(b->m_pos, *xf);
            d.InvTransformOrientation(*a->Dir(), *xf);
            d *= -1.0f;
            float radius = b->Radius();
            s1 = p;
            s1.w = radius;
            r = Sphere_Vs_BoundingBox(&s1, &d, a->GetBoundingBox(0), &hit->m_time, hit);
            if (r) {
                hit->Transform(*xf);
                return r;
            }
            break;
        }
        case 8: {
            xf = (const Matrix*)b->m_xform;
            d.InvTransformOrientation(*a->Dir(), *xf);
            void* capsule = b->m_shape->m_cell;
            r = OBoxHitsCell(a->GetOBox(xf), &d, capsule, &hit->m_time, hit);
            if (r) {
                hit->Transform(*xf);
                return r;
            }
            break;
        }
        }
        break;
    case 2:
    case 10:
        switch (b->Type()) {
        case 0:
        case 3: {
            xf = (const Matrix*)b->m_xform;
            p.InvTransform(a->m_pos, *xf);
            d.InvTransformOrientation(*a->Dir(), *xf);
            float radius = a->Radius();
            s2 = p;
            s2.w = radius;
            r = Sphere_Vs_BoundingBox(&s2, &d, b->GetBoundingBox(0), &hit->m_time, hit);
            if (r) {
                hit->Transform(*xf);
                return r;
            }
            break;
        }
        case 2:
        case 10:
            r = Sphere_Vs_Sphere(a->GetSphere(0), a->Dir(), b->GetSphere(0), b->Dir(), &hit->m_time, hit);
            break;
        case 8: {
            xf = (const Matrix*)b->m_xform;
            d.InvTransformOrientation(*a->Dir(), *xf);
            box = *(Vector*)a->GetSphere(xf);
            void* capsule = b->m_shape->m_cell;
            r = SphereHitsCell(&box, &d, box.w, capsule, &hit->m_time, hit);
            if (r) {
                hit->Transform(*xf);
                return r;
            }
            break;
        }
        }
        break;
    }
    return r;
}

struct Box4A5580 { Vector m_centre; Vector m_corners[8]; };
// FUNCTION: PMR 0x004A53A0 // PSP: CollisionLib::CollisionManager::CollisionNodeRotate_Vs_StaticMeshes(CollisionLib::CollisionNode&, CollisionLib::CollisionNode&, CollisionLib::CollisionInfo&)
bool CollisionLib::CollisionManager::CollisionNodeRotate_Vs_StaticMeshes(CollisionNode* b, CollisionNode* target, CollisionInfo* hit)
{
    bool r = false;
    int type = b->m_typeOverride ? b->m_type : b->m_shape->m_type;
    switch (type) {
    case 11: {
        Vector d;
        d = target->m_pos;
        d -= b->m_pos;
        if (d.MagnitudeSquared() > 0.0f) {
            b->m_hasPos = 1;
            b->m_pos2 = d;
            r = CollisionNode_Vs_StaticMeshes(b, hit);
        }
        break;
    }
    case 0:
    case 3:
    case 8: {
        Box4A5580* from = (Box4A5580*)b->GetOBox(0);
        Box4A5580* to = (Box4A5580*)target->GetOBox(0);
        for (u32 i = 0; i < 8; i++) {
            if (!(hit->m_time > 0.0f))
                break;
            Vector d;
            d = to->m_corners[i];
            d -= from->m_corners[i];
            b->m_hasPos = 1;
            b->m_pos2 = d;
            b->m_typeOverride = 1;
            b->m_type = 11;
            r = CollisionNode_Vs_StaticMeshes(b, hit);
        }
        b->m_typeOverride = 0;
        return r;
    }
    case 2:
    case 10: {
        Vector d;
        d = target->m_pos;
        d -= b->m_pos;
        if (d.MagnitudeSquared() > 0.0f) {
            b->m_hasPos = 1;
            b->m_pos2 = d;
            r = CollisionNode_Vs_StaticMeshes(b, hit);
        }
        break;
    }
    }
    return r;
}

// FUNCTION: PMR 0x004A5580 // PSP: CollisionLib::CollisionManager::CollisionNodeRotate_Vs_CollisionNode(CollisionLib::CollisionNode&, CollisionLib::CollisionNode&, CollisionLib::CollisionNode&, CollisionLib::CollisionInfo&)
bool CollisionLib::CollisionManager::CollisionNodeRotate_Vs_CollisionNode(CollisionNode* b, CollisionNode* target, CollisionNode* other, CollisionInfo* hit)
{
    bool r = false;
    int type = b->m_typeOverride ? b->m_type : b->m_shape->m_type;
    switch (type) {
    case 11: {
        Vector d;
        d = target->m_pos;
        d -= b->m_pos;
        if (d.MagnitudeSquared() > 0.0f) {
            b->m_hasPos = 1;
            b->m_pos2 = d;
            r = CollisionNode_Vs_CollisionNode(b, other, hit);
        }
        break;
    }
    case 0:
    case 3:
    case 8: {
        Box4A5580* from = (Box4A5580*)b->GetOBox(0);
        Box4A5580* to = (Box4A5580*)target->GetOBox(0);
        for (u32 i = 0; i < 8; i++) {
            if (hit->m_time == 0.0f)
                break;
            Vector d;
            d = to->m_corners[i];
            d -= from->m_corners[i];
            b->m_hasPos = 1;
            b->m_pos2 = d;
            b->m_typeOverride = 1;
            b->m_type = 11;
            r = CollisionNode_Vs_CollisionNode(b, other, hit);
        }
        b->m_typeOverride = 0;
        return r;
    }
    case 2:
    case 10: {
        Vector d;
        d = target->m_pos;
        d -= b->m_pos;
        if (d.MagnitudeSquared() > 0.0f) {
            b->m_hasPos = 1;
            b->m_pos2 = d;
            r = CollisionNode_Vs_CollisionNode(b, other, hit);
        }
        break;
    }
    }
    return r;
}

// FUNCTION: PMR 0x004A5780 // PSP: CollisionLib::CollisionManager::SetCollisionInfoCache(CollisionLib::CollisionInfo*, unsigned int, char)
void CollisionLib::CollisionManager::SetCollisionInfoCache(CollisionInfo* buf, u32 count, bool keep)
{
    m_pending = false;
    if (keep || !buf) {
        m_pendingBuf = buf;
        m_pendingCount = count;
    }
    m_infoCache.SetBuffer(buf ? buf : m_infoBuffer, count);
}

// FUNCTION: PMR 0x004A57E0 // PSP: CollisionLib::CollisionManager::InitCollisionInfoCache(CollisionLib::CollisionInfo*, unsigned int&, const Vector&, float)
void CollisionLib::CollisionManager::InitCollisionInfoCache(CollisionInfo* buf, u32& flags, const Vector& v, float time)
{
    if (buf) {
        m_pending = false;
        m_infoCache.SetBuffer(buf, 1);
        flags |= 1;
        m_pending = true;
    } else if (m_pending) {
        CollisionInfo* p = m_pendingBuf;
        u32 n = m_pendingCount;
        m_pending = false;
        if (!p) {
            m_pendingBuf = 0;
            p = m_infoBuffer;
        }
        m_infoCache.SetBuffer(p, n);
    } else if (!m_pendingBuf) {
        m_pending = true;
    }
    for (u32 i = 0; i < m_infoCache.m_capacity; i++) {
        m_infoCache.m_data[i].Init(v, time);
        if ((flags & 2) <= 0)
            break;
    }
    m_infoCache.m_count = 0;
}

// FUNCTION: PMR 0x004A58C0 // PSP: CollisionLib::CollisionManager::FinalizeCollisionInfo(CollisionLib::CollisionQuery&)
void CollisionLib::CollisionManager::FinalizeCollisionInfo(CollisionQuery* query)
{
    for (u32 i = 0; i < (u32)m_infoCache.m_count; i++)
        m_infoCache.m_data[i].Finalize(query->m_flipped, m_owner);
}

// FUNCTION: PMR 0x004A5900 // PSP: CollisionLib::CollisionManager::GetCollisionInfo(const CollisionLib::CollisionNode&, unsigned int)
CollisionLib::CollisionInfo* CollisionLib::CollisionManager::GetCollisionInfo(CollisionNode* node, u32 flags)
{
    int idx = 0;
    if ((flags & 1) > 0 && (flags & 2) > 0)
        idx = node->m_index;
    while (idx >= m_infoCache.m_count) {
        if (m_infoCache.AddItem() == -1) {
            idx = m_infoCache.m_count - 1;
            break;
        }
    }
    return &m_infoCache.m_data[idx];
}

// FUNCTION: PMR 0x004A5980 // PSP: CollisionLib::CollisionManager::CleanUpActorExclusionList()
void CollisionLib::CollisionManager::CleanUpActorExclusionList()
{
    for (u32 i = 0; i < (u32)m_exclusions.m_count; i++)
    {
        if (!m_exclusions.m_data[i].m_5)
        {
            m_exclusions.m_count--;
            for (u32 j = i; j < (u32)m_exclusions.m_count; j++)
                m_exclusions.m_data[j] = m_exclusions.m_data[j + 1];
            i--;
        }
    }
}

// FUNCTION: PMR 0x004A59F0 // PSP: CollisionLib::CollisionManager::CollisionManager()
CollisionLib::CollisionManager::CollisionManager() : m_owner(0), m_14(0), m_actors(0), m_20(0), m_24(0)
{
    m_38d = 0;
}

// FUNCTION: PMR 0x004A5A60 // PSP: CollisionLib::CollisionManager::~CollisionManager()
CollisionLib::CollisionManager::~CollisionManager() {}
#if !defined(_MSC_VER)
void CollisionLib::CollisionManager::Release()
{
    this->CollisionManager::~CollisionManager();
}
#endif

// FUNCTION: PMR 0x004A5AD0 // PSP: CollisionLib::CollisionManager::Init(CollisionLib::CollisionProcess_Base&)
void CollisionLib::CollisionManager::Init(CollisionProcess_Base& process)
{
    m_pending = false;
    m_pendingBuf = 0;
    m_pendingCount = 5;
    m_infoCache.SetBuffer2(m_infoBuffer, 5);
    m_exclusions.SetBuffer2(m_exclusionBuffer, 10);
    m_owner = &process;
    m_20 = &process;
    memset(m_renderFlags, 0, sizeof(m_renderFlags));
}

extern "C" void __cdecl qsort(void* base, size_t n, size_t size,
                              int (__cdecl* cmp)(const void*, const void*));

// FUNCTION: PMR 0x004A5B70 // PSP: CollisionLib::CollisionManager::GetCollisionInfoCache(char, char)
Array<CollisionLib::CollisionInfo>* CollisionLib::CollisionManager::GetCollisionInfoCache(bool sort, bool compact)
{
    if (compact) {
        for (u32 i = 0; i < (u32)m_infoCache.m_count; i++) {
            if (!m_infoCache.m_data[i].m_b.IsValid()) {
                --m_infoCache.m_count;
                for (u32 j = i; j < (u32)m_infoCache.m_count; j++)
                    m_infoCache.m_data[j] = m_infoCache.m_data[j + 1];
                i--;
            }
        }
    }
    if (sort)
        qsort(m_infoCache.m_data, m_infoCache.m_count, sizeof(CollisionInfo), CollisionInfo::SortCmp);
    return &m_infoCache;
}

// FUNCTION: PMR 0x004A5C30 // PSP: CollisionLib::CollisionManager::RemoveActorFromExclusionList(CollisionLib::CollisionActor_Base*)
void CollisionLib::CollisionManager::RemoveActorFromExclusionList(CollisionActor_Base* actor)
{
    ExclusionActor e;
    e.m_actor = actor;
    m_exclusions.Remove(e, true);
}

// FUNCTION: PMR 0x004A5C60 // PSP: CollisionLib::CollisionManager::ActorCollidesRotate(CollisionLib::CollisionQuery&, CollisionLib::CollisionQuery&, CollisionLib::CollisionInfo*, unsigned int) // STANDIN: InitCollisionInfoCache gets flags through its stack slot (*(u32*)(&buf + 1))
bool CollisionLib::CollisionManager::ActorCollidesRotate(CollisionQuery& a, CollisionQuery& b, CollisionInfo* buf, u32 flags)
{
    bool result = false;
    bool found = false;
    Vector d;
    d = *b.Pos();
    d -= *a.Pos();
#if defined(_MSC_VER) && !defined(__clang__)
    InitCollisionInfoCache(buf, *(u32*)(&buf + 1), d, a.m_radius);
#else
    InitCollisionInfoCache(buf, flags, d, a.m_radius);
#endif
    CollisionNode it1(&a, m_owner);
    CollisionNode it2(&b, m_owner);
    u32 m1 = a.GetDOMMask(m_owner);
    u32 m2 = m_owner->Mask();
    if (m1 & m2) {
        while (!found && it1.InitNext(m2) && it2.InitNext(m2)) {
            CollisionInfo* rec = GetCollisionInfo(&it1, flags);
            if (rec->m_time != 0.0f && CollisionNodeRotate_Vs_StaticMeshes(&it1, &it2, rec)) {
                result = true;
                if ((flags & 5) > 0) {
                    it1.GetInfo(&rec->m_a);
                    rec->m_b.m_0 = 1;
                    if (rec->m_time == 0.0f && (flags & 2) <= 0)
                        found = true;
                } else
                    found = true;
            }
        }
    }
    if (m1 != m2 && !found) {
        CollisionQuery spawn;
        CollisionNode it3(&spawn, m_owner);
        Sphere s;
        s = a.m_sphere;
        s += b.m_sphere;
        void* list[0x200];
        m1 = m_owner->Query(&s, m1, list, 0x200);
        for (u32 i = 0; i < m1; i++) {
            if (found) {
                CleanUpActorExclusionList();
                goto finalize;
            }
            CollisionActor_Base* o = (CollisionActor_Base*)list[i];
            if (!o || o == a.m_owner)
                continue;
            ExclusionActor key;
            key.m_actor = o;
            if (m_exclusions.Contains(key))
                continue;
            if (!o->Accept(a.m_owner, a.m_74, &m_exclusions))
                continue;
            spawn.Init(0, 0, 0, 0.0f, o, a.m_74, a.m_70);
            if (spawn.m_desc) {
                it1.Reset();
                it2.Reset();
                while (!found && it1.InitNext(spawn.Key()) && it2.InitNext(spawn.Key())) {
                    CollisionInfo* rec = GetCollisionInfo(&it1, flags);
                    it3.Reset();
                    while (!found && rec->m_time != 0.0f && it3.InitNext(a.Key())) {
                        if (CollisionNodeRotate_Vs_CollisionNode(&it1, &it2, &it3, rec)) {
                            result = true;
                            if ((flags & 5) > 0) {
                                it1.GetInfo(&rec->m_a);
                                it3.GetInfo(&rec->m_b);
                                rec->m_60 = it3.m_shape->m_c;
                                if (rec->m_time != 0.0f || (flags & 2) > 0)
                                    continue;
                            }
                            found = true;
                        }
                    }
                }
            }
        }
    }
    CleanUpActorExclusionList();
finalize:
    for (u32 k = 0; k < (u32)m_infoCache.m_count; k++)
        m_infoCache.m_data[k].Finalize(a.m_flipped, m_owner);
    return result;
}

// FUNCTION: PMR 0x004A61A0 // PSP: CollisionLib::CollisionManager::AddActorToExclusionList(CollisionLib::CollisionActor_Base*, char, char)
bool CollisionLib::CollisionManager::AddActorToExclusionList(CollisionActor_Base* actor, char a, char b)
{
    ExclusionActor e;
    e.m_actor = actor;
    int i = m_exclusions.AddUnique(e);
    if (i == -1)
        return false;
    m_exclusions.m_data[i].m_5 = b;
    m_exclusions.m_data[i].m_4 = a;
    return true;
}

typedef ArrayStatic<CollisionLib::CollisionActor_Base*, 512, 0> ActorArray6200;
__forceinline void Added(Array<CollisionLib::CollisionActor_Base*>& a, u32 n)
{
    u32 c = a.m_count + n;
    if (c <= a.m_capacity || a.Grow(n, 0))
        a.m_count = c;
}
bool Sphere_Vs_Sphere_PreliminaryTest(const Sphere* s, const Vector* d, const Sphere* s2, const Vector* d2, float r);
// FUNCTION: PMR 0x004A6200 // PSP: CollisionLib::CollisionManager::ActorCollides(CollisionLib::CollisionQuery&, CollisionLib::CollisionInfo*, unsigned int) // STANDIN: InitCollisionInfoCache gets flags through its stack slot (*(u32*)(&buf + 1))
bool CollisionLib::CollisionManager::ActorCollides(CollisionQuery& a, CollisionInfo* buf, u32 flags)
{
    bool result = false;
    bool found = false;
#if defined(_MSC_VER) && !defined(__clang__)
    InitCollisionInfoCache(buf, *(u32*)(&buf + 1), a.m_scale, a.m_radius);
#else
    InitCollisionInfoCache(buf, flags, a.m_scale, a.m_radius);
#endif
    if ((flags & 8) > 0)
        m_38d = 1;
    u32 m1 = a.GetDOMMask(m_owner);
    u32 m2 = m_owner->Mask();
    CollisionNode it1(&a, m_owner);
    if (m1 & m2) {
        while (!found && it1.InitNext(m2)) {
            CollisionInfo* rec = GetCollisionInfo(&it1, flags);
            if (rec->m_time != 0.0f && CollisionNode_Vs_StaticMeshes(&it1, rec)) {
                result = true;
                if ((flags & 1) > 0) {
                    it1.GetInfo(&rec->m_a);
                    rec->m_b.m_0 = 1;
                    if ((rec->m_time != 0.0f || (flags & 2) > 0) && (flags & 4) <= 0)
                        continue;
                }
                found = true;
            }
        }
    }
    if ((m1 != m2 || m_actors) && !found) {
        ActorArray6200 list;
        CollisionQuery spawn;
        CollisionNode it3(&spawn, m_owner);
        Array<CollisionActor_Base*>* l;
        if (!m_actors) {
            Sphere s;
            s.SetSwept(a.m_sphere, a.m_scale, a.m_radius);
            Added(list, m_owner->Query(&s, m1, (void**)list.m_data, list.m_capacity));
            l = &list;
        } else
            l = m_actors;
        for (u32 i = 0; i < (u32)l->m_count; i++) {
            if (found)
                break;
            CollisionActor_Base* o = l->m_data[i];
            if (!o)
                continue;
            CollisionActor_Base* own = a.m_owner;
            if (o == own)
                continue;
            ExclusionActor key;
            key.m_actor = o;
            if (m_exclusions.Contains(key))
                continue;
            if (!o->Accept(own, a.m_74, &m_exclusions))
                continue;
            spawn.Init(0, 0, &Vector_Base::m_zero, 0.0f, o, a.m_74, a.m_70);
            if (spawn.m_desc && Sphere_Vs_Sphere_PreliminaryTest(&a.m_sphere, &a.m_scale, &spawn.m_sphere, &spawn.m_scale, a.m_radius)) {
                it1.Reset();
                while (!found && it1.InitNext(spawn.Key())) {
                    CollisionInfo* rec = GetCollisionInfo(&it1, flags);
                    it3.Reset();
                    while (!found && rec->m_time != 0.0f && it3.InitNext(a.Key())) {
                        float save = rec->m_time;
                        if (CollisionNode_Vs_CollisionNode(&it1, &it3, rec)) {
                            it1.GetInfo(&rec->m_a);
                            it3.GetInfo(&rec->m_b);
                            rec->m_60 = it3.m_shape->m_c;
                            if (rec->m_60 == 0)
                                rec->m_60 = m_owner->Create(0);
                            if (o->Reject(rec)) {
                                rec->m_time = save;
                                rec->m_a.m_0 = 0;
                                rec->m_a.m_4 = 0;
                                rec->m_b.m_0 = 0;
                                rec->m_b.m_4 = 0;
                            } else {
                                result = true;
                                if ((flags & 1) <= 0 || (rec->m_time == 0.0f && (flags & 2) <= 0) || (flags & 4) > 0)
                                    found = true;
                            }
                        }
                    }
                }
            }
        }
    }
    CleanUpActorExclusionList();
    for (u32 k = 0; k < (u32)m_infoCache.m_count; k++)
        m_infoCache.m_data[k].Finalize(a.m_flipped, m_owner);
    m_38d = 0;
    return result;
}

// FUNCTION: PMR 0x004A67F0 // PSP: CollisionLib::CollisionManager::RayCollides(const Vector&, const Vector&, float, CollisionLib::CollisionInfo*, unsigned int, unsigned int)
bool CollisionLib::CollisionManager::RayCollides(const Vector& from, const Vector& dir, float len, CollisionInfo* info, u32 flags, u32 mask)
{
    Matrix m;
    CollisionQuery s;
    m = Matrix_Base::m_identity;
    *(Vector*)m.m[3] = from;
    Script_CollisionProperties* d = GetDefaultRayCollisionScript();
    s.Init(d, &m, &dir, len, 0, 0, 0);
    if (mask == (u32)-1)
        mask = m_owner->DefaultMask();
    s.m_79 = 1;
    s.m_7c = mask;
    if (m_actors) {
        for (u32 i = 0; i < (u32)m_actors->m_count; i++) {
            CollisionActor_Base* actor = m_actors->m_data[i];
            mask |= actor->Key();
        }
    }
    s.m_7a = 1;
    s.m_80 = mask;
    return ActorCollides(s, info, flags);
}
// FUNCTION: PMR 0x004A68C0 // PSP: CollisionLib::CollisionManager::SphereCollides(const Sphere&, const Vector&, float, CollisionLib::CollisionInfo*, unsigned int, unsigned int)
bool CollisionLib::CollisionManager::SphereCollides(const Sphere& sphere, const Vector& dir, float len, CollisionInfo* info, u32 flags, u32 mask)
{
    CollisionQuery s;
    Matrix m;
    m = Matrix_Base::m_identity;
    *(Vector*)m.m[3] = sphere;
    Script_CollisionProperties* d = GetDefaultSphereCollisionScript();
    s.Init(d, &m, &dir, len, 0, 0, 0);
    if (mask == (u32)-1)
        mask = m_owner->DefaultMask();
    s.m_79 = 1;
    s.m_7a = 1;
    s.m_7b = 1;
    s.m_7c = mask;
    s.m_80 = mask;
    s.m_sphere.w = sphere.w;
    return ActorCollides(s, info, flags);
}

// FUNCTION: PMR 0x004A6980 // PSP: CollisionLib::CollisionManager::RayCollides(const Vector&, const Vector&, CollisionLib::CollisionInfo*, unsigned int, unsigned int)
bool CollisionLib::CollisionManager::RayCollides(const Vector& from, const Vector& to, CollisionInfo* info, u32 flags, u32 mask)
{
    Vector dir;
    dir.Sub(to, from);
    return RayCollides(from, dir, 1.0f, info, flags, mask);
}

// FUNCTION: PMR 0x004A69D0 // PSP: CollisionLib::CollisionManager::SphereCollides(const Sphere&, const Vector&, CollisionLib::CollisionInfo*, unsigned int, unsigned int)
bool CollisionLib::CollisionManager::SphereCollides(const Sphere& sphere, const Vector& to, CollisionInfo* info, u32 flags, u32 mask)
{
    Vector dir;
    dir.Sub(to, sphere);
    return SphereCollides(sphere, dir, 1.0f, info, flags, mask);
}

// FUNCTION: PMR 0x004A6A20 sym=?CleanUp@?$Array@VCollisionInfo@CollisionLib@@@@UAEXD@Z
// FUNCTION: PMR 0x004A6A20 sym=?CleanUp@?$Array@VExclusionActor@CollisionLib@@@@UAEXD@Z
// FUNCTION: PMR 0x004A6A60 sym=?RemoveAt@?$Array@VExclusionActor@CollisionLib@@@@QAEXID@Z
// FUNCTION: PMR 0x004A6AB0 sym=?Grow@?$Array@VExclusionActor@CollisionLib@@@@UAEDID@Z
// FUNCTION: PMR 0x004A6B60 sym=?Grow@?$Array@VCollisionInfo@CollisionLib@@@@UAEDID@Z
// FUNCTION: PMR 0x004A6C20 sym=?Remove@?$Array@VExclusionActor@CollisionLib@@@@QAEXABVExclusionActor@CollisionLib@@D@Z
// FUNCTION: PMR 0x004A6C70 sym=?Contains@?$Array@VExclusionActor@CollisionLib@@@@QAE_NABVExclusionActor@CollisionLib@@@Z
// FUNCTION: PMR 0x004A6CA0 sym=??_G?$Array@VCollisionInfo@CollisionLib@@@@UAEPAXI@Z
// FUNCTION: PMR 0x004A6CF0 sym=??_G?$Array@VExclusionActor@CollisionLib@@@@UAEPAXI@Z
// FUNCTION: PMR 0x004A6D40 sym=?AddUnique@?$Array@VExclusionActor@CollisionLib@@@@QAEHABVExclusionActor@CollisionLib@@@Z
// FUNCTION: PMR 0x004A6E50 sym=??_GCollisionManager@CollisionLib@@UAEPAXI@Z
template bool Array<CollisionLib::ExclusionActor>::Contains(const CollisionLib::ExclusionActor& item);

// FUNCTION: PMR 0x004A6DB0 sym=??0?$ArrayStatic@PAVCollisionActor_Base@CollisionLib@@$0CAA@$0A@@@QAE@XZ
// FUNCTION: PMR 0x004A6E00 sym=??_G?$ArrayStatic@PAVCollisionActor_Base@CollisionLib@@$0CAA@$0A@@@UAEPAXI@Z
// FUNCTION: PMR 0x0040A390 sym=?Grow@?$ArrayStatic@PAVCollisionActor_Base@CollisionLib@@$0CAA@$0A@@@UAEDID@Z
// FUNCTION: PMR 0x0040A480 sym=?CleanUp@?$ArrayStatic@PAVCollisionActor_Base@CollisionLib@@$0CAA@$0A@@@UAEXD@Z
template class ArrayStatic<CollisionLib::CollisionActor_Base*, 512, 0>;

#if !defined(_MSC_VER)
#include <stddef.h>
#include "pmr/ViewSize.h"
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(CollisionLib::CollisionInfo, m_pos) == PMR_COLLISIONINFO_NORMAL && offsetof(CollisionLib::CollisionInfo, m_time) == PMR_COLLISIONINFO_TIME
              && sizeof(CollisionLib::CollisionInfo) == PMR_SIZEOF_CollisionInfo && sizeof(CollisionLib::CollisionQuery) == PMR_SIZEOF_CollisionQuery, "CollisionInfo differs from pmr/ViewSize.h");
static_assert(offsetof(CollisionLib::CollisionInfo, m_60) == 0x80 && sizeof(Shape4A71B0) == 0x28 && offsetof(Shape4A71B0, m_scale) == 0x18
              && offsetof(Shape4A71B0, m_cell) == 0x20, "CollisionInfo / Shape4A71B0 natively");
static_assert(sizeof(Geom4A4B90) == 0x28 && sizeof(Node4A4B90) == 0x18 && offsetof(CollisionLib::CollisionNode, m_scale) == 0x20
              && offsetof(CollisionLib::CollisionNode, m_shape) == 0x80 && offsetof(CollisionLib::CollisionNode, m_pos2) == 0xA0 && sizeof(CollisionLib::CollisionNode) == 0x200, "CollisionNode natively");
static_assert(sizeof(CollisionLib::CollisionManager) == PMR_SIZEOF_CollisionManager && alignof(CollisionLib::CollisionManager) == 16
              && offsetof(CollisionLib::CollisionManager, m_owner) == PMR_COLLMGR_OWNER && offsetof(CollisionLib::CollisionManager, m_14) == PMR_COLLMGR_GRID14
              && offsetof(CollisionLib::CollisionManager, m_grid) == PMR_COLLMGR_GRID, "CollisionManager differs from pmr/ViewSize.h");
#pragma clang diagnostic pop
#endif

#if !defined(_MSC_VER)
CollisionLib::CollisionInfo& CollisionLib::CollisionInfo::operator=(const CollisionInfo& o) { memcpy((void*)this, &o, sizeof(*this)); return *this; }
static_assert(sizeof(CollisionLib::CollisionInfo) == PMR_VIEW_SIZE(0x90, 0xB0), "CollisionInfo (pmr/KartLayout.h)");
#endif
