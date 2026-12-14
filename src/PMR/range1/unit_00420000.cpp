#include "pmr/types.h"
#include "pmr/KartLayout.h"
#include "pmr/KartExtrapolator.h"
#include "pmr/VSlots.h"
#include "pmr/Color.h"
#include "pmr/Vector.h"
#include "pmr/Matrix.h"
#include "pmr/Plane.h"
#include "pmr/GfxAnim.h"
#include "pmr/TimeHandler.h"
#include <math.h>
#include <string.h>
#include "pmr/Singleton.h"
#include "pmr/ThingManager_Process.h"
#include "pmr/Players_Process.h"

#define PMR_V1(n) virtual void n();
#define PMR_V4(n) PMR_V1(n##0) PMR_V1(n##1) PMR_V1(n##2) PMR_V1(n##3)
#define PMR_V16(n) PMR_V4(n##0) PMR_V4(n##1) PMR_V4(n##2) PMR_V4(n##3)

class C422300_Obj
{
public:
    virtual void V0(); PMR_VDTOR_2ND
    virtual void OnAttach4();
    virtual void OnAttach8();
};
class Thing_PMR_Kart
{
public:
    u8 pad0[PMR_KPAD(0x0, 0x10E0)];
    C422300_Obj* m_10e0;
    C422300_Obj* m_10e4;
    void SetGhostSource(C422300_Obj* p);
    void SetGhostSink(C422300_Obj* p);
};

// FUNCTION: PMR 0x00422300 // PSP: Thing_PMR_Kart::SetGhostSource(GhostKartSource*)
void Thing_PMR_Kart::SetGhostSource(C422300_Obj* p)
{
    m_10e4 = p;
    if (p)
        p->OnAttach4();
}

// FUNCTION: PMR 0x00422320 // PSP: Thing_PMR_Kart::SetGhostSink(GhostKartSink*)
void Thing_PMR_Kart::SetGhostSink(C422300_Obj* p)
{
    m_10e0 = p;
    if (p)
        p->OnAttach8();
}

// FUNCTION: PMR 0x00422A30
float MinF_00422A30(float a, float b)
{
    return a < b ? a : b;
}

class C42BFA0_Base { public: Network_Process* m_0; };
struct C42BFA0_Pad74 { void* pad[0x74 / 4]; };
class C42BFA0_Obj : public C42BFA0_Pad74, public C42BFA0_Base { };

// FUNCTION: PMR 0x0042BFA0
Network_Process* ThingManager_Process::GetNetwork()
{
    C42BFA0_Base* base = (C42BFA0_Obj*)m_pEngineProcesses;
    return base->m_0;
}

class C42D290
{
public:
    u8 pad0[PMR_KARTMGR_SCRIPT];
    __w64 int m_4c;
    void Clear4C();
};

// FUNCTION: PMR 0x0042D290
void C42D290::Clear4C()
{
    m_4c = 0;
}

void Free_0042D240(void* p);
class Thing_PMR_Kart_Base
{
public:
    u8 pad0[PMR_KPAD(0x0, 0x470)];
    void* m_470;
    void Release_Internal();
};

// FUNCTION: PMR 0x0042C100 // PSP: Thing_PMR_Kart_Base::Release_Internal()
void Thing_PMR_Kart_Base::Release_Internal()
{
    Free_0042D240(m_470);
    m_470 = 0;
}

struct S422620_Model;
struct GameData
{
    void* pad0[2];
    int m_8;
    char* m_c;
    void* m_10;
    u32 m_14;
    __w64 int* m_18;
    union {
        __w64 int* m_1c;
        S422620_Model** m_models;
    };
    int* m_20;
};
class GameSettings_Process
{
public:
    u32 GetCodeVariable(int code, int a, int b, int c, int d);
    void SetCodeVariable(int code, int a, int b, int c, int d, int e);
    u8 pad0[PMR_GS_3BE4];
    int m_3be4;
};
class GameSettings_Process_Game : public GameSettings_Process { public: GameData* GetGameData(); };
class Thing_PMR_Kart_2
{
public:
    u8 pad0[PMR_KPAD(0x0, 0x18)];
    ThingManager_Process* m_18;
    u8 pad1[PMR_KPAD(0x1C, 0x138)];
    __w64 int m_138;
    bool IsGhost();
    bool IsPacMachine();
};

// FUNCTION: PMR 0x00422360 // PSP: Thing_PMR_Kart::IsGhost() (auto pair GetCurrentMotionState wrong)
bool Thing_PMR_Kart_2::IsGhost()
{
    return m_138 == *((GameSettings_Process_Game*)m_18->m_pGameSettings)->GetGameData()->m_1c;
}

// FUNCTION: PMR 0x00422390 // PSP: Thing_PMR_Kart::IsPacMachine() (auto pair IsOriginalKart wrong)
bool Thing_PMR_Kart_2::IsPacMachine()
{
    return m_138 == *((GameSettings_Process_Game*)m_18->m_pGameSettings)->GetGameData()->m_18;
}

struct S42B510_Entry { u8 data[0x40]; };
struct S42B510_Table { S42B510_Entry* entries; };
class C42B510
{
public:
    u8 pad0[PMR_VIEW_SIZE(0x15, 0x11)];
    u8 m_count;
    u8 pad1[PMR_VIEW_SIZE(2, 6)];
    S42B510_Table* m_table;
    S42B510_Entry* Get(u32 i);
};

// FUNCTION: PMR 0x0042B510
S42B510_Entry* C42B510::Get(u32 i)
{
    if (m_table && i < m_count)
        return &m_table->entries[i];
    return 0;
}

class C4210F0; class Thing_PMR_Kart_16; class Thing_PMR_Kart_29; class Thing_PMR_Kart_9;
class Motion
{
public:
    void ReleaseSlavesByType(u8 a);
    void ReleaseSlaves();
    void InitAllSlavesNow(Thing_PMR_Kart_9* owner, int* id, u8 a, void* b);
    void Release();
    void InitAllSlavesNow(Thing_PMR_Kart_16* owner, int* id, u8 a, void* b);
    void InitAllSlavesNow(C4210F0* k, void* rec, u8 kind, void* f);
    void Draw(__w64 int a);
    void DrawStatelessSlaves(void* p);
    void InitAllSlavesNow(Thing_PMR_Kart_29* owner, int* id, u8 a, void* b);
};
class Thing_PMR_Kart_3
{
public:
    u8 pad0[PMR_KPAD(0x0, 0x135)];
    u8 m_135;
    u8 pad1[PMR_KPAD(0x136, 0x250)];
    Motion m_250;
    u8 pad2[PMR_KPAD(0x251, 0x8D8)];
    int m_8d8;
    u8 pad3[PMR_KPAD(0x8DC, 0x960)];
    __w64 int m_960;
    u8 pad4[PMR_KPAD(0x964, 0x978)];
    u8 m_978;
    void ResetTurbo();
};

// FUNCTION: PMR 0x00421340 // PSP: Thing_PMR_Kart::ResetTurbo()
void Thing_PMR_Kart_3::ResetTurbo()
{
    m_960 = 0;
    m_8d8 = 0;
    m_250.ReleaseSlavesByType(1);
    m_135 &= ~8;
    m_978 = 1;
}

class Thing_PMR_Kart_4
{
public:
    u8 pad0[PMR_KPAD(0x8, 0x30)];
    u32 m_flags;
    u8 pad1[PMR_KPAD(0x34, 0x50)];
    ThingList m_48;
    u8 pad2[PMR_KPAD(0x5C, 0x250)];
    Motion m_248;
    bool TestFlag(int bit) { return (m_flags >> bit) & 1; }
    void OnNetInstanceDestroy(struct NetInstance* inst);
};

// FUNCTION: PMR 0x004222D0 // PSP: Thing_PMR_Kart::OnNetInstanceDestroy(NetInstance*)
void Thing_PMR_Kart_4::OnNetInstanceDestroy(struct NetInstance* inst)
{
    if (TestFlag(27)) {
        m_248.ReleaseSlaves();
        m_48.ReleaseAll();
        m_flags |= 0x20B018;
    }
}

// FUNCTION: PMR 0x0042B750
int IsOutside_0042B750(float v)
{
    if (v >= 0.00001f || v <= -0.00001f)
        return 1;
    return 0;
}

class C42B530
{
public:
    int m_0;
    u8 pad0[0xC];
    Vector m_10;
    Vector m_20;
    Vector m_30;
    void Set(const Vector* a, const Vector* b, const Vector* c, int d);
};

// FUNCTION: PMR 0x0042B530
void C42B530::Set(const Vector* a, const Vector* b, const Vector* c, int d)
{
    m_0 = d;
    m_20 = *b;
    m_30 = *c;
    m_10 = *a;
}

struct S42C360_Item { u8 pad0[PMR_VIEW_SIZE(0x4C, 0x74)]; int m_4c; };
class C4325A0 { public: void Select(int index); };
class C42C360_Base { public: void F439A20(S42C360_Item* item); };
class Thing_PMR_Kart_Base_2 : public C42C360_Base
{
public:
    u8 pad0[PMR_KPAD(0x0, 0x470)];
    C4325A0* m_470;
    void SetPlayer(S42C360_Item* item);
};

// FUNCTION: PMR 0x0042C360 // PSP: Thing_PMR_Kart_Base::SetPlayer(Player_Base*)
void Thing_PMR_Kart_Base_2::SetPlayer(S42C360_Item* item)
{
    F439A20(item);
    if (m_470) {
        int index = -1;
        if (item)
            index = item->m_4c - 1;
        m_470->Select(index);
    }
}

class C42D130;
class C42D130_Visitor
{
public:
    virtual void V0(); PMR_VDTOR_2ND
    virtual void V1();
    virtual void V2();
    virtual void VisitInt(__w64 int ctx, int* v);
    virtual void VisitObj(__w64 int ctx, C42D130* o);
    virtual void V5();
    virtual void V6();
    virtual void VisitBool(__w64 int ctx, u8* v);
};
class C42D130
{
public:
    int m_0;
    u8 m_4;
    u8 pad0[3];
    int m_8;
    void Visit(__w64 int ctx, C42D130_Visitor* v);
};

// FUNCTION: PMR 0x0042D130
void C42D130::Visit(__w64 int ctx, C42D130_Visitor* v)
{
    v->VisitObj(ctx, this);
    v->VisitBool(ctx, &m_4);
    if (m_4)
        v->VisitInt(ctx, &m_8);
}

class C42D6A0_Link;
class C42D6A0_Owner { public: virtual void V0(); PMR_VDTOR_2ND virtual void Release(C42D6A0_Link* l); };
class C42D6A0_Link
{
public:
    __w64 int m_0;
    C42D6A0_Owner* m_owner;
    __w64 int m_8;
    void Detach()
    {
        if (m_owner)
            m_owner->Release(this);
        m_owner = 0;
        m_8 = 0;
    }
};
class C42D6A0
{
public:
    u8 pad0[PMR_KARTMGR_NETSOURCE + PMR_NETSRCGAME_MESSAGE];
    __w64 int m_1c;
    C42D6A0_Link m_20;
    u8 pad1[PMR_NETSRCGAME_CLASS - PMR_NETSRCGAME_MSGCONN - sizeof(C42D6A0_Link)];
    __w64 int m_38;
    C42D6A0_Link m_3c;
    void Reset();
};
#if !defined(_MSC_VER)
static_assert(__builtin_offsetof(C42D6A0, m_20) == PMR_KARTMGR_NETSOURCE + PMR_NETSRCGAME_MSGCONN && __builtin_offsetof(C42D6A0, m_38) == PMR_KARTMGR_NETCLASS
              && __builtin_offsetof(C42D6A0, m_3c) == PMR_KARTMGR_NETSOURCE + PMR_NETSRCGAME_OBJCONN, "Thing_PMR_Kart_Manager's NetSource_Game base natively");
#endif

// FUNCTION: PMR 0x0042D6A0
void C42D6A0::Reset()
{
    m_20.Detach();
    m_1c = 0;
    m_3c.Detach();
    m_38 = 0;
}

class C422290_Target { public: virtual void V0(); PMR_VDTOR_2ND virtual void Notify(void* a, void* b); };
class C422290_Src { public: PMR_V1(a0) PMR_VDTOR_2ND PMR_V1(a1) PMR_V1(a2) PMR_V1(a3) PMR_V4(b) PMR_V4(c) virtual void d0(); virtual void d1(); virtual C422290_Target* GetTarget(); };
struct C422290_Holder { u8 pad[0xC]; C422290_Src* m_c; };
class C422290_A { public: virtual void FA(); u8 pad[PMR_KPAD(0x4, 0x8)]; };
class C422290_B { public: virtual void Update(); C422290_Holder* m_4; u8 pad[PMR_KPAD(0x10, 0x480)]; };
class C422290_C { public: virtual void FC(); };
class C422290 : public C422290_A, public C422290_B, public C422290_C
{
public:
    u8 pad[PMR_KPAD(0x484, 0xD98)];
    u8 m_d98[PMR_KPAD(0xD98, 0xD9C)];
    void Update();
};
// FUNCTION: PMR 0x00422290
void C422290::Update()
{
    if (m_4)
    {
        C422290_Src* src = m_4->m_c;
        if (src)
        {
            C422290_C* c = this;
            src->GetTarget()->Notify(m_d98, c);
        }
    }
}

struct C42B2C0
{
    s16 x, y, z;
    bool operator==(const C42B2C0& o) const { return x == o.x && y == o.y && z == o.z; }
    bool operator!=(const C42B2C0& o) const;
};
// FUNCTION: PMR 0x0042B2C0 sym=??9C42B2C0@@QBE_NABU0@@Z
bool C42B2C0::operator!=(const C42B2C0& o) const
{
    return !(*this == o);
}

class WGX_Tile_BW_Car;
class Thing_PMR_Kart_Manager
{
public:
    Thing_PMR_Kart* CreateLocalKart(Player_Base* a, WGX_Tile_BW_Car* b);
    void Register(Thing_PMR_Kart* h);
    Thing_PMR_Kart* CreatePassiveKart(Player_Base* a, WGX_Tile_BW_Car* b);
    Thing_PMR_Kart* CreateKart(Player_Base* a, WGX_Tile_BW_Car* b, bool shared);
};
// FUNCTION: PMR 0x0042D6E0 // PSP: Thing_PMR_Kart_Manager::CreateKart(Player_Base*, WGX_Tile_BW_Car*, unsigned int, bool)
Thing_PMR_Kart* Thing_PMR_Kart_Manager::CreateKart(Player_Base* a, WGX_Tile_BW_Car* b, bool shared)
{
    Thing_PMR_Kart* h;
    if (!shared)
    {
        h = CreateLocalKart(a, b);
        Register(h);
    }
    else
        h = CreatePassiveKart(a, b);
    return h;
}

struct C42B270_Vec3f { float x, y, z; };
struct C42B270
{
    s16 x, y, z;
    C42B270& Set(const C42B270_Vec3f& v);
};
// FUNCTION: PMR 0x0042B270
C42B270& C42B270::Set(const C42B270_Vec3f& v)
{
    x = (s16)(v.x * 256.0f);
    y = (s16)(v.y * 256.0f);
    z = (s16)(v.z * 256.0f);
    return *this;
}

struct C42B360
{
    s16 a, b, c, d;
    bool operator==(const C42B360& o) const { return a == o.a && b == o.b && c == o.c && d == o.d; }
    bool operator!=(const C42B360& o) const;
};
// FUNCTION: PMR 0x0042B360 sym=??9C42B360@@QBE_NABU0@@Z
bool C42B360::operator!=(const C42B360& o) const
{
    return !(*this == o);
}

struct C4223C0_State { u8 pad[PMR_VIEW_SIZE(0x1C, 0x28)]; u8 m_1c; u8 pad1d[PMR_VIEW_SIZE(3, 0x7)]; __w64 int m_20; };   // m_20: the collision properties (a pointer)
#if defined(_MSC_VER)
typedef int C4223C0_Props;
#else
typedef void* C4223C0_Props;
#endif
struct C4223C0_Info { u8 pad[PMR_KSCRIPT(0xC0)]; C4223C0_State* m_c0; };
class C4223C0_Target { public: void F47AC40(void* p); };
class Thing_PMR_Kart_5
{
public:
    u8 pad0[PMR_KPAD(0x0, 0x30)];
    u32 m_flags;
    u8 pad34[PMR_KPAD(0x34, 0xE0)];
    u8 m_e0[PMR_KPAD(0xE0, 0x138)];
    C4223C0_Info* m_138;
    bool TestFlag(int bit) { return (m_flags >> bit) & 1; }
    C4223C0_Props GetCollisionNodeProperties(C4223C0_Target* t);
};
// FUNCTION: PMR 0x004223C0 // PSP: Thing_PMR_Kart::GetCollisionNodeProperties(CollisionLib::CollisionNode*, unsigned int, const Matrix**)
C4223C0_Props Thing_PMR_Kart_5::GetCollisionNodeProperties(C4223C0_Target* t)
{
    if (m_138->m_c0->m_1c)
    {
        if (t && TestFlag(2))
            t->F47AC40(m_e0);
        return (C4223C0_Props)m_138->m_c0->m_20;
    }
    return 0;
}

extern "C" int RandomAdd_s32(int a, int b);
struct C4207E0_Thing { u8 pad[0x30]; float m_pos[3]; };
struct S421380_Node;
class NavPoints_Process
{
public:
    int FindIndexOfNearestNavPoint(float* pos, int hint, char a, float maxDist, void* groups);
    bool DetermineTrackPosition(Vector* p, int* id, float* dist, u8* reverse);
    S421380_Node* GetNavPoint(int id);
};
class Thing_PMR_Kart_6
{
public:
    virtual void V0(); virtual void V1();
    virtual C4207E0_Thing* Find();
    u8 pad4[PMR_KPAD(0x4, 0x18)];
    ThingManager_Process* m_18;
    u8 pad1c[PMR_KPAD(0x1C, 0x5B0)];
    int m_navNode;
    int m_5b4;
    int GetNearestNavPoint();
};
// FUNCTION: PMR 0x004207E0 // PSP: Thing_PMR_Kart::GetNearestNavPoint()
int Thing_PMR_Kart_6::GetNearestNavPoint()
{
    if (m_navNode == -1)
    {
        NavPoints_Process* nav = m_18->m_pNavPoints;
        m_navNode = nav->FindIndexOfNearestNavPoint(Find()->m_pos, -1, 0, 1.0e10f, 0);
        m_5b4 = RandomAdd_s32(300, 100);
    }
    return m_navNode;
}

// FUNCTION: PMR 0x0042D0A0
float SafeAsin(float x)
{
    float v;
    if (x >= 1.0f)
        v = 1.0f;
    else if (x <= -1.0f)
        v = -1.0f;
    else
        v = x;
    return asinf(v);
}

struct C42B300
{
    s16 x, y, z;
    Vector ToVec4() const;
};
// FUNCTION: PMR 0x0042B300
Vector C42B300::ToVec4() const
{
    return Vector(x * (1.0f / 256.0f), y * (1.0f / 256.0f), z * (1.0f / 256.0f), 1.0f);
}

struct S42D950_Obj { u8 pad[PMR_BWCAR(0x40)]; void* m_40; };
class Thing_PMR_Kart_Manager_2
{
public:
    Thing_PMR_Kart* CreateLocalKart(Player_Base* a, S42D950_Obj* obj);
    void Register(Thing_PMR_Kart* h);
    Thing_PMR_Kart* CreatePassiveKart(Player_Base* a, S42D950_Obj* obj);
    void InitScript(S42D950_Obj* obj, int c);
    Thing_PMR_Kart* CreateLocalKart(Player_Base* a, S42D950_Obj* obj, int c, bool shared);
};
// FUNCTION: PMR 0x0042D950 // PSP: Thing_PMR_Kart_Manager::CreateLocalKart(Player_Base*, WGX_Tile_BW_Car*, unsigned int)
Thing_PMR_Kart* Thing_PMR_Kart_Manager_2::CreateLocalKart(Player_Base* a, S42D950_Obj* obj, int c, bool shared)
{
    Thing_PMR_Kart* h;
    if (!shared)
    {
        InitScript(obj, c);
        h = CreateLocalKart(a, obj);
        Register(h);
    }
    else
    {
        if (!obj->m_40)
            InitScript(obj, c);
        h = CreatePassiveKart(a, obj);
    }
    return h;
}

extern "C" u32 TimeGetTime();
class C4296C0_Anim { public: void Update(void* state, u32 t); };
#if defined(_MSC_VER)
typedef int C4296C0_Time;
#else
typedef float C4296C0_Time;
#endif
class C4296C0
{
public:
    virtual void V0(); virtual void V1();
    virtual Matrix_Base* GetModel();
    u8 pad4[PMR_KPAD(0x4, 0x30)];
    u32 m_flags;
    u8 pad34[PMR_KPAD(0x34, 0xA0)];
    u8 m_a0[PMR_KPAD(0xA0, 0xFB0)];
    C4296C0_Anim m_fb0;
    u8 padfb1[0x10C4 - 0xFB1];
    u8 m_10c4;
    u16 m_10c6;
    bool TestFlag(int bit) { return (m_flags >> bit) & 1; }
    void F423C60(C4296C0_Time a);
    void Tick(C4296C0_Time a);
};
// FUNCTION: PMR 0x004296C0 // PSP: Thing_PMR_Kart::DynamicRotation(float)
void C4296C0::Tick(C4296C0_Time a)
{
    if (!TestFlag(27))
    {
        F423C60(a);
        return;
    }
    u32 t = TimeGetTime();
    if (m_10c4)
        t = m_10c6;
    m_fb0.Update(m_a0, t);
    Matrix_Base* model = GetModel();
    model->FromQuaternion_(*(const Quaternion*)m_a0, 1.0f);
}

struct C42B210
{
    u8 a[3], b[3], c[3];
    bool operator==(const C42B210& o) const
    {
        return memcmp(a, o.a, 3) == 0 && memcmp(b, o.b, 3) == 0 && memcmp(c, o.c, 3) == 0;
    }
    bool operator!=(const C42B210& o) const;
};
// FUNCTION: PMR 0x0042B210 sym=??9C42B210@@QBE_NABU0@@Z
bool C42B210::operator!=(const C42B210& o) const
{
    return !(*this == o);
}

class C42B570
{
public:
    u8 pad0[0x20];
    int m_count;
    float m_last;
    float m_avg;
    void Add(Vector* src, const Vector* arg);
};
// FUNCTION: PMR 0x0042B570
void C42B570::Add(Vector* src, const Vector* arg)
{
    float v = src->Distance(*arg);
    m_last = v;
    if (m_count < 20)
    {
        m_count++;
        m_avg = (m_count * m_avg + v) / m_count;
    }
    else
        m_avg = ((m_count - 1) * m_avg + v) / m_count;
}

struct S420F20_Info { u8 pad[0x10]; Vector m_pos; };
struct S420F20_Obj { u8 pad[0x40]; Vector m_pos; };
class C420F20
{
public:
    virtual void V0(); virtual void V1();
    virtual S420F20_Info* GetInfo();
    float Falloff(S420F20_Obj* o, float scale);
};
// FUNCTION: PMR 0x00420F20
float C420F20::Falloff(S420F20_Obj* o, float scale)
{
    Vector v;
    v = o->m_pos;
    const Vector& pos = GetInfo()->m_pos;
    float d = DotProduct(pos, v) * scale;
    if (d < 0.0f)
        return 1.0f;
    return 1.0f - d;
}

struct C42B3B0_Vec4f { float x, y, z, w; };
struct C42B3B0
{
    s16 x, y, z, w;
    void ToFloat(C42B3B0_Vec4f* out) const;
};
// FUNCTION: PMR 0x0042B3B0
void C42B3B0::ToFloat(C42B3B0_Vec4f* out) const
{
    float fx = x * (1.0f / 32767.0f);
    float fy = y * (1.0f / 32767.0f);
    float fz = z * (1.0f / 32767.0f);
    float fw = w * (1.0f / 32767.0f);
    out->x = fx;
    out->y = fy;
    out->z = fz;
    out->w = fw;
}

extern const float g_4F84EC;   // 1.0f
class Thing_PMR_Kart_7
{
public:
    float GetSteeringSpeedScalar(float speed);
};
// FUNCTION: PMR 0x00420240 // PSP: Thing_PMR_Kart::GetSteeringSpeedScalar(float)
float Thing_PMR_Kart_7::GetSteeringSpeedScalar(float speed)
{
    float g;
    if (speed < 25.0f)
    {
        g = speed * 0.04f;
        g += g;
    }
    else if (speed < 90.0f)
        g = 2.0f - g_4F84EC * ((speed - 25.0f) * (1.0f / 65.0f));
    else
        g = 1.0f;
    if (g >= 1.0f)
        return 1.0f;
    if (g <= 0.4f)
        return 0.4f;
    return g;
}

class C420EA0_Ctl { public: PMR_V1(v0) PMR_VDTOR_2ND PMR_V1(v1) PMR_V1(v2) PMR_V1(v3) virtual __w64 int IsBusy(); u8 pad4[PMR_VIEW_SIZE(0x48, 0x6C)]; int m_4c; };
class Thing_PMR_Kart_8
{
public:
    u8 pad0[PMR_KPAD(0x0, 0x18)];
    ThingManager_Process* m_18;
    u8 pad1c[PMR_KPAD(0x1C, 0x28)];
    C420EA0_Ctl* m_28;
    u8 pad2c[PMR_KPAD(0x2C, 0x8FC)];
    int m_8fc;
    int m_900;
    u8 pad904[PMR_KPAD(0x904, 0x958)];
    int m_958;
    u32 Query(int code, int arg) { return m_18->m_pGameSettings->GetCodeVariable(code, arg, 0, 0, 0); }
    bool IsInputEnabled();
};
// FUNCTION: PMR 0x00420EA0 // PSP: Thing_PMR_Kart::IsInputEnabled()
bool Thing_PMR_Kart_8::IsInputEnabled()
{
    bool r = true;
    C420EA0_Ctl* c = m_28;
    if (c)
    {
        if (Query(0x7D5, 0))
            r = false;
        else if (c->IsBusy() && Query(0x7D0, c->m_4c))
            r = false;
        else if (m_958 > 0 || m_8fc > 0 || m_900 > 0)
            r = false;
    }
    return r;
}

class C42D170_Visitor
{
public:
    virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2();
    virtual void VisitInt(__w64 int ctx, int* v);
    virtual void VisitObj(__w64 int ctx, void* o);
    virtual void V5(); virtual void V6();
    virtual void VisitByte(__w64 int ctx, u8* v);
};
extern "C" C42D170_Visitor* GetVisitor_4AE5D0();
struct S42D170_Ref
{
    int m_obj;
    int m_a;
    int m_b;
    void Visit(__w64 int ctx, C42D170_Visitor* v) { v->VisitObj(ctx, &m_obj); v->VisitInt(ctx, &m_a); v->VisitInt(ctx, &m_b); }
};
class C42D170_Opt { public: void Visit(__w64 int ctx, C42D170_Visitor* v); u8 data[0xC]; };
class C42D170
{
public:
    u8 m_tag;
    u8 pad1[3];
    int m_4;
    S42D170_Ref m_8;
    C42D170_Opt m_14;
    int m_20;
    void Visit(__w64 int ctx);
};
// FUNCTION: PMR 0x0042D170
void C42D170::Visit(__w64 int ctx)
{
    C42D170_Visitor* v = GetVisitor_4AE5D0();
    v->VisitByte(ctx, &m_tag);
    v->VisitObj(ctx, &m_4);
    switch (m_tag)
    {
    case 5:
        m_14.Visit(ctx, v);
        break;
    case 4:
        v->VisitObj(ctx, &m_20);
        break;
    case 0:
        m_8.Visit(ctx, v);
        break;
    }
}

class Thing_PMR_Kart_9;
struct S422990_Item { u8 pad[PMR_VIEW_SIZE(0xC, 0x18)]; int m_c; };
struct S422990_List { u8 pad[PMR_KSCRIPT(0xD4)]; u32 m_count; S422990_Item* m_items; };
class Thing_PMR_Kart_9
{
public:
    PMR_V1(a00) PMR_V1(a01) PMR_V1(a02) PMR_V1(a03) PMR_V1(a10) PMR_V1(a11) PMR_V1(a12) PMR_V1(a13) PMR_V1(a20)
#if !defined(_MSC_VER)
    virtual ~Thing_PMR_Kart_9();
#endif
    PMR_V1(a21) PMR_V1(a22) PMR_V1(a23) PMR_V1(a30) PMR_V1(a31) PMR_V1(a32) PMR_V1(a33) PMR_V16(b) PMR_V16(c) PMR_V16(d) PMR_V16(e) PMR_V1(f0)
#if !defined(_MSC_VER)
    virtual bool IsOfType(u32 id); virtual u32 GetTypeID();
#endif
    PMR_V1(f1) PMR_V1(f2) PMR_V1(f3)
    virtual bool IsBusy();
    u8 pad4[PMR_KPAD(0x4, 0x134)];
    u32 m_flags;
    S422990_List* m_138;
    u8 pad13c[PMR_KPAD(0x13C, 0x250)];
    Motion m_250;
    u8 pad251[PMR_KPAD(0x251, 0x8D8)];
    int m_8d8;
    int m_8dc;
    u8 pad8e0[PMR_KPAD(0x8E0, 0x958)];
    int m_958;
    u8 pad95c[PMR_KPAD(0x95C, 0x960)];
    __w64 int m_960;
    bool TestFlag(int bit) { return (m_flags >> bit) & 1; }
    void SimpleTurboUpdate();
};
// FUNCTION: PMR 0x00422990 // PSP: Thing_PMR_Kart::SimpleTurboUpdate()
void Thing_PMR_Kart_9::SimpleTurboUpdate()
{
    if (TestFlag(11))
    {
        if (!IsBusy() && m_138->m_count > 1)
            m_250.InitAllSlavesNow(this, &m_138->m_items->m_c, 1, 0);
        m_flags &= ~0x802;
        m_8d8 = m_8dc;
    }
    if (m_8d8 > 0 && m_958 <= 0)
    {
        m_8d8 -= g_iDeltaTimeMS;
        if (m_8d8 <= 0)
        {
            m_960 = 0;
            m_250.ReleaseSlavesByType(1);
        }
    }
}

class C42B6B0
{
public:
    u32 m_start;
    u32 m_end;
    u8 pad8[8];
    Vector m_from;
    Vector m_to;
    Vector m_rate;
    void Start(const Vector& from, u32 start, const Vector& to, u32 end);
};
// FUNCTION: PMR 0x0042B6B0
void C42B6B0::Start(const Vector& from, u32 start, const Vector& to, u32 end)
{
    m_from(from.x, from.y, from.z, from.w);
    m_to(to.x, to.y, to.z, to.w);
    m_start = start;
    m_end = end;
    m_rate.Sub(m_to, m_from);
    float inv = 1.0f / (float)(end - start);
    m_rate *= inv;
    m_rate.w = (m_to.w - m_from.w) * inv;
}

struct S420840_Hit { u8 pad[PMR_VIEW_SIZE(0x70, 0x90)]; Vector m_70; };
struct S4208E0_Hit; struct S420980_Hit; struct S423960_Hit; struct S42BA20_Hit;
#if defined(_MSC_VER)
typedef int C4208E0_Radius;
#else
typedef float C4208E0_Radius;
#endif
class Collisions_Process
{
public:
    float PhysicalProperties_CollideWithRay(const void* shape, const Matrix* m, const Vector* a, const Vector* b, float maxDist, S420840_Hit* hit);
    float PhysicalProperties_CollideWithSphere(const void* shape, const Matrix* m, const Vector* a, C4208E0_Radius b, const Vector* c, float maxDist, S4208E0_Hit* hit);
    bool OBoxHitsTerrain(const void* key, const Vector* d, float* io, S42BA20_Hit* hit);
    void* BuildOOBOffset(void* size, Matrix* xform, Vector* c, void* out);
    void RayHitsTerrain(const Vector* from, Vector* to, float* t, S420980_Hit* hit);
    bool SphereHitsTerrain(const Vector* p, const Vector* d, float r, float* io, S423960_Hit* hit);
    bool RayHitsTerrainAndObjects(u32 mask, const Vector* from, const Vector* d, float* io, S423960_Hit* hit, u32 max, bool a);
};
struct S420840_Body { const void* m_0; };
struct S420840_Model { u8 pad[PMR_KSCRIPT(0xB8)]; struct { u8 pad[4]; S420840_Body* m_4; }* m_b8; };
class Thing_PMR_Kart_10
{
public:
    virtual void V0(); virtual void V1();
    virtual Matrix* GetRotation();
    virtual Vector* GetPosition();
    PMR_KVGAP16 u8 pad10[PMR_KPAD(0x10, 0x18)];
    ThingManager_Process* m_18;
    u8 pad1c[PMR_KPAD(0x1C, 0x138)];
    S420840_Model* m_138;
    u8 pad13c[PMR_KPAD(0x13C, 0x140)];
    Vector m_140;
    float CollideWithRay(const Vector* a, const Vector* b, float maxDist, S420840_Hit* hit);
};
// FUNCTION: PMR 0x00420840 // PSP: Thing_PMR_Kart::CollideWithRay(Vector*, Vector*, float, CollisionLib::CollisionInfo*)
float Thing_PMR_Kart_10::CollideWithRay(const Vector* a, const Vector* b, float maxDist, S420840_Hit* hit)
{
    Matrix m;
    m = *GetRotation();
    ((Vector*)m.m[3])->Transform(m_140, *GetRotation());
    Collisions_Process* w = m_18->m_pCollisions;
    float d = w->PhysicalProperties_CollideWithRay(m_138->m_b8->m_4->m_0, &m, a, b, maxDist, hit);
    if (hit && d < maxDist)
        hit->m_70 = *GetPosition();
    return d;
}

struct S4208E0_Hit { u8 pad[PMR_VIEW_SIZE(0x70, 0x90)]; Vector m_70; };
struct S4208E0_Body { const void* m_0; };
struct S4208E0_Model { u8 pad[PMR_KSCRIPT(0xB8)]; struct { u8 pad[4]; S4208E0_Body* m_4; }* m_b8; };
class Thing_PMR_Kart_11
{
public:
    virtual void V0(); virtual void V1();
    virtual Matrix* GetRotation();
    virtual Vector* GetPosition();
    PMR_KVGAP16 u8 pad10[PMR_KPAD(0x10, 0x18)];
    ThingManager_Process* m_18;
    u8 pad1c[PMR_KPAD(0x1C, 0x138)];
    S4208E0_Model* m_138;
    u8 pad13c[PMR_KPAD(0x13C, 0x140)];
    Vector m_140;
    float CollideWithSphere(const Vector* a, C4208E0_Radius b, const Vector* c, float maxDist, S4208E0_Hit* hit);
};
// FUNCTION: PMR 0x004208E0 // PSP: Thing_PMR_Kart::CollideWithSphere(Vector*, float, Vector*, float, CollisionLib::CollisionInfo*)
float Thing_PMR_Kart_11::CollideWithSphere(const Vector* a, C4208E0_Radius b, const Vector* c, float maxDist, S4208E0_Hit* hit)
{
    Matrix m;
    m = *GetRotation();
    ((Vector*)m.m[3])->Transform(m_140, *GetRotation());
    Collisions_Process* w = m_18->m_pCollisions;
    float d = w->PhysicalProperties_CollideWithSphere(m_138->m_b8->m_4->m_0, &m, a, b, c, maxDist, hit);
    if (hit && d < maxDist)
        hit->m_70 = *GetPosition();
    return d;
}

struct S42B830_Rec { int v[5]; };

class C42B830
{
public:
    S42B830_Rec m_0;
    S42B830_Rec m_14;
    Vector m_30;
    Vector m_40;
    Vector m_50;
    int m_60;
    Vector m_70;
    int m_80;
    u8 m_84;
};
// FUNCTION: PMR 0x0042B830 sym=??4C42B830@@QAEAAV0@ABV0@@Z
void Copy_0042B830(C42B830& a, const C42B830& b) { a = b; }

struct S42B780_Rec { int v[5]; };
struct __declspec(align(16)) S42B780_Quad { int v[4]; };

class C42B780
{
public:
    S42B780_Rec m_0;
    S42B780_Rec m_14;
    Vector m_30;
    S42B780_Quad m_40;
    Vector m_50;
    int m_60;
    Vector m_70;
    int m_80;
    u8 m_84;
};
// FUNCTION: PMR 0x0042B780 sym=??4C42B780@@QAEAAV0@ABV0@@Z
void Copy_0042B780(C42B780& a, const C42B780& b) { a = b; }

void SinCosRad(float angle, float* s, float* c);

class LocalBoneController
{
public:
#if defined(_MSC_VER)
    virtual void Apply(Gfx::AnimNode& node) = 0;
    virtual void Apply(Gfx::AnimNodeEx& node) = 0;
#else
    virtual void Apply(Gfx::AnimNodeEx& node) = 0;
    virtual void Apply(Gfx::AnimNode& node) = 0;
#endif
    u32 m_4;
    u32 m_bone;
};
class WheelBoneController : public LocalBoneController
{
public:
#if defined(_MSC_VER)
    virtual void Apply(Gfx::AnimNode& node);
    virtual void Apply(Gfx::AnimNodeEx& node);
#else
    virtual void Apply(Gfx::AnimNodeEx& node);
    virtual void Apply(Gfx::AnimNode& node);
#endif
    float m_c;
    float m_10;
    float m_14;
};
// FUNCTION: PMR 0x00422450 sym=?Apply@WheelBoneController@@UAEXAAUAnimNode@Gfx@@@Z // PSP: WheelBoneController::Apply(Gfx::AnimNode&)
void WheelBoneController::Apply(Gfx::AnimNode& node)
{
    Gfx::AnimNode* p = &node;
    m_14 -= (float)((int)(m_14 / (2.0f * 3.1415925f)) * 2) * 3.1415925f;
    SinCosRad(m_14 * 0.5f, &p->rot.x, &p->rot.w);
    p->rot.y = 0.0f;
    p->rot.z = 0.0f;
    Vector axis(0.0f, 0.0f, 1.0f, 1.0f);
    Quaternion roll;
    roll(axis, m_c);
    Quaternion r;
    r.Multiply(roll, p->rot);
    p->rot = r;
    p->pos.x += m_10;
}

// FUNCTION: PMR 0x00422520 sym=?Apply@WheelBoneController@@UAEXAAUAnimNodeEx@Gfx@@@Z // PSP: WheelBoneController::Apply(Gfx::AnimNodeEx&)
void WheelBoneController::Apply(Gfx::AnimNodeEx& node)
{
    Gfx::AnimNodeEx* p = &node;
    m_14 -= (float)((int)(m_14 / (2.0f * 3.1415925f)) * 2) * 3.1415925f;
    SinCosRad(m_14 * 0.5f, &p->rot.x, &p->rot.w);
    p->rot.y = 0.0f;
    p->rot.z = 0.0f;
    Vector axis(0.0f, 0.0f, 1.0f, 1.0f);
    Quaternion roll;
    roll(axis, m_c);
    Quaternion r;
    r.Multiply(roll, p->rot);
    p->rot = r;
    p->pos.x += m_10;
}

class C422B30_Input { public: PMR_V1(v0) PMR_VDTOR_2ND PMR_V1(v1) PMR_V1(v2) PMR_V1(v3) PMR_V1(w0) PMR_V1(w1) PMR_V1(w2) virtual void Reset(int a); virtual int GetCommand(); };
class Thing_PMR_Kart_12
{
public:
    PMR_V1(a00) PMR_V1(a01) PMR_V1(a02) PMR_V1(a03) PMR_V1(a10) PMR_V1(a11) PMR_V1(a12) PMR_V1(a13) PMR_V1(a20)
#if !defined(_MSC_VER)
    virtual ~Thing_PMR_Kart_12();
#endif
    PMR_V1(a21) PMR_V1(a22) PMR_V1(a23) PMR_V1(a30) PMR_V1(a31) PMR_V1(a32) PMR_V1(a33) PMR_V4(b0) PMR_V4(b1) PMR_V4(b2) PMR_V1(c0) PMR_V1(c1) PMR_V1(c2)
    virtual void SetWeapon(u32 w, int a);
    PMR_V16(d) PMR_V16(e) PMR_V16(f) PMR_V1(g0)
#if !defined(_MSC_VER)
    virtual bool IsOfType(u32 id); virtual u32 GetTypeID();
#endif
    PMR_V1(g1)
    virtual void Signal(Thing_PMR_Kart_12* from, int code, int arg);
    u8 pad4[PMR_KPAD(0x4, 0x18)];
    ThingManager_Process* m_18;
    u8 pad1c[PMR_KPAD(0x1C, 0x28)];
    C422B30_Input* m_28;
    u8 pad2c[4];
    u32 m_flags;
    u8 pad34[PMR_KPAD(0x34, 0x134)];
    u32 m_134;
    bool TestFlag(int bit) { return (m_flags >> bit) & 1; }
    void Select(int id);
    void ExecuteCombo();
};
// FUNCTION: PMR 0x00422B30 // PSP: Thing_PMR_Kart::ExecuteCombo()
void Thing_PMR_Kart_12::ExecuteCombo()
{
    C422B30_Input* in = m_28;
    if (!in)
        return;
    switch (in->GetCommand())
    {
    case 2:
        if (!TestFlag(27))
            SetWeapon(((GameSettings_Process_Game*)m_18->m_pGameSettings)->GetCodeVariable(0x7F0, 0, 0, 0, 0), 0);
        break;
    case 4:
        m_134 ^= 1;
        break;
    case 13:
        Signal(this, 3, 0);
        break;
    case 6:
        Select(((GameSettings_Process_Game*)m_18->m_pGameSettings)->GetGameData()->m_8);
        break;
    }
    in->Reset(0);
}

struct S421690_Shot
{
    int m_0;
    int m_4;
    u8 pad8[8];
    Vector_Base m_pos;
    Vector_Base m_dir;
    Vector_Base m_vel;
    Quaternion_Base m_rot;
    __w64 int m_50;
    void* m_owner;
    int m_58;
    int m_5c;
    u8 pad60[4];
    u8 m_64;
};
class Thing_PMR_Kart_13;
class Thing_PMR_Kart_19; class Thing_PMR_Kart_21; class Thing_PMR_Kart_22; struct S42D490_Spawn; struct S429720_Shot; struct S422C20_Shot; struct S423960_Def; class Collisions_Process; class GameSettings_Process;

struct S421690_Weapon { u8 pad[PMR_VIEW_SIZE(0x44, 0x50)]; __w64 int m_44; };   // Script_PMR_Kart_Params::m_44 (a Script_EventSequence*)
struct S421690_Slot { u8 pad[PMR_VIEW_SIZE(4, 0x8)]; S421690_Weapon* m_4; };
struct S421690_Model { u8 pad[PMR_KSCRIPT(0xB4)]; S421690_Slot* m_b4; };
class Thing_PMR_Kart_13
{
public:
    virtual void V0(); virtual void V1();
    virtual Matrix* GetXform();
    virtual Vector* GetVelocity();
    PMR_KVGAP16 u8 pad10[PMR_KPAD(0x10, 0x18)];
    ThingManager_Process* m_18;
    u8 pad1c[PMR_KPAD(0x1C, 0x28)];
    void* m_28;
    u8 pad2c[4];
    u32 m_flags;
    int m_34;
    u8 pad38[PMR_KPAD(0x38, 0xA0)];
    Vector m_a0;
    u8 padb0[PMR_KPAD(0xB0, 0x138)];
    S421690_Model* m_138;
    bool TestFlag(int bit) { return (m_flags >> bit) & 1; }
    void PlayNitro();
};
#if !defined(_MSC_VER)
static_assert(__builtin_offsetof(S421690_Shot, m_50) == 0x50 && sizeof(((S421690_Shot*)0)->m_50) == 8 && __builtin_offsetof(S421690_Shot, m_owner) == 0x58
              && __builtin_offsetof(S421690_Shot, m_64) == 0x6C && __builtin_offsetof(S421690_Weapon, m_44) == 0x50, "EventSequence_InitData / Script_PMR_Kart_Params");
#endif
// FUNCTION: PMR 0x00421690 // PSP: Thing_PMR_Kart::PlayNitro()
void Thing_PMR_Kart_13::PlayNitro()
{
    if (m_28 && m_138->m_b4->m_4->m_44)
    {
        S421690_Shot s;
        s.m_50 = m_138->m_b4->m_4->m_44;
        s.m_pos = *(Vector*)GetXform()->m[3];
        s.m_vel = *GetVelocity();
        s.m_dir = m_a0;
        s.m_owner = m_28;
        s.m_58 = 0;
        s.m_5c = 0;
        s.m_rot.Identity();
        s.m_64 = TestFlag(27);
        s.m_0 = m_34;
        s.m_4 = 0;
        m_18->CreateThing((Thing_Base*)this, 0x129960A0, &s);
    }
}

class Thing_PMR_Kart_14;
struct S4214E0_Node { u8 pad[PMR_PLAYER_NEXT]; S4214E0_Node* m_next; u8 pad20[PMR_PLAYER_THING - PMR_PLAYER_NEXT - sizeof(void*)]; Thing_PMR_Kart_14* m_obj; };   // Player_Base (m_next, m_thing)
#if !defined(_MSC_VER)
static_assert(__builtin_offsetof(S4214E0_Node, m_next) == PMR_PLAYER_NEXT && __builtin_offsetof(S4214E0_Node, m_obj) == PMR_PLAYER_THING, "S4214E0_Node = Player_Base (pmr/ViewSize.h PMR_PLAYER_*)");
#endif
class Thing_PMR_Kart_14
{
public:
    PMR_V1(a00) PMR_V1(a01) PMR_V1(a02) PMR_V1(a03) PMR_V1(a10) PMR_V1(a11) PMR_V1(a12) PMR_V1(a13) PMR_V1(a20)
#if !defined(_MSC_VER)
    virtual ~Thing_PMR_Kart_14();
#endif
    PMR_V1(a21) PMR_V1(a22) PMR_V1(a23) PMR_V1(a30) PMR_V1(a31) PMR_V1(a32) PMR_V1(a33) PMR_V16(b) PMR_V16(c) PMR_V16(d) PMR_V16(e) PMR_V1(f0)
#if !defined(_MSC_VER)
    virtual bool IsOfType(u32 id); virtual u32 GetTypeID();
#endif
    virtual void ChangeScript(__w64 int script);
    u8 pad4[PMR_KPAD(0x4, 0x18)];
    ThingManager_Process* m_18;
    GameSettings_Process_Game* Rules() { return ((GameSettings_Process_Game*)m_18->m_pGameSettings); }
    void ActivatePowerPellet();
};
// FUNCTION: PMR 0x004214E0 // PSP: Thing_PMR_Kart::ActivatePowerPellet()
void Thing_PMR_Kart_14::ActivatePowerPellet()
{
    Rules()->SetCodeVariable(0x7E8, 0, 0x1F40, 0, 0, 0);
    if (Rules()->GetGameData()->m_18 && *Rules()->GetGameData()->m_18 && *Rules()->GetGameData()->m_1c)
    {
        ChangeScript(*Rules()->GetGameData()->m_18);
        for (S4214E0_Node* n = (S4214E0_Node*)m_18->m_pPlayers->m_players.m_head; n; n = n->m_next)
        {
            Thing_PMR_Kart_14* o = n->m_obj;
            if (o && o != this)
                o->ChangeScript(*Rules()->GetGameData()->m_1c);
        }
    }
}

namespace sbi { class DistributedInterval { public: void DeleteObject(int h); }; }
class SoundManager { public: void StopSoundSource(int id); };
class Thing_PMR_Kart_15
{
public:
    u8 pad0[PMR_KPAD(0x0, 0x18)];
    ThingManager_Process* m_18;
    u8 pad1c[PMR_KPAD(0x1C, 0x124)];
    int m_124;
    u8 pad128[PMR_KPAD(0x128, 0x138)];
    int* m_138;
    u8 pad13c[PMR_KPAD(0x13C, 0x250)];
    Motion m_250;
    u8 pad251[PMR_KPAD(0x251, 0x934)];
    int m_timers[4];
    u8 pad944[PMR_KPAD(0x944, 0x9C8)];
    int m_9c8;
    u8 pad9cc[PMR_KPAD(0x9CC, 0x10C0)];
    int m_10c0;
    void Shutdown();
    void Release_Internal();
};
// FUNCTION: PMR 0x00422A50 // PSP: Thing_PMR_Kart::Release_Internal()
void Thing_PMR_Kart_15::Release_Internal()
{
    --*m_138;
    Singleton<sbi::DistributedInterval>::pSingleton->DeleteObject(m_124);
    Singleton<sbi::DistributedInterval>::pSingleton->DeleteObject(m_9c8);
    Singleton<sbi::DistributedInterval>::pSingleton->DeleteObject(m_10c0);
    if (m_timers[0] != -1)
    {
        ((SoundManager*)m_18->m_pSoundManager)->StopSoundSource(m_timers[0]);
        m_timers[0] = -1;
    }
    if (m_timers[1] != -1)
    {
        ((SoundManager*)m_18->m_pSoundManager)->StopSoundSource(m_timers[1]);
        m_timers[1] = -1;
    }
    if (m_timers[2] != -1)
    {
        ((SoundManager*)m_18->m_pSoundManager)->StopSoundSource(m_timers[2]);
        m_timers[2] = -1;
    }
    if (m_timers[3] != -1)
    {
        ((SoundManager*)m_18->m_pSoundManager)->StopSoundSource(m_timers[3]);
        m_timers[3] = -1;
    }
    m_250.Release();
    Shutdown();
}

class C42B5D0
{
public:
    u32 m_start;
    u32 m_end;
    Vector m_10;
    Vector m_20;
    Vector m_30;
    Vector m_40;
    void Eval(Vector* out, u32 time);
};
// FUNCTION: PMR 0x0042B5D0 // PSP: ? inlined there (cubic evaluate; auto pair KartWindow::ReportInterpolatorT is an empty stub)
void C42B5D0::Eval(Vector* out, u32 time)
{
    float t = (float)(time - m_start) / (float)(m_end - m_start);
    if (t > 1.25)
        t = 1.25f;
    Vector v(t * t * t, t * t, t, 1.0f);
    out->x = DotProduct(m_20, v);
    out->y = DotProduct(m_30, v);
    out->z = DotProduct(m_40, v);
    out->w = 1.0f;
    *out += m_10;
}

struct S42C120_Ctl { u8 pad[PMR_VIEW_SIZE(0x4C, 0x74)]; int m_4c; };
struct S42C120_Vec { int x, y, z, w; };
class Thing_PMR_Kart_Base_3
{
public:
    PMR_V1(a00) PMR_V1(a01) PMR_V1(a02) PMR_V1(a03) PMR_V1(a10) PMR_V1(a11) PMR_V1(a12) PMR_V1(a13) PMR_V1(a20)
#if !defined(_MSC_VER)
    virtual ~Thing_PMR_Kart_Base_3();
#endif
    PMR_V1(a21) PMR_V1(a22) PMR_V1(a23) PMR_V1(a30) PMR_V1(a31) PMR_V1(a32) PMR_V1(a33) PMR_V16(b) PMR_V16(c) PMR_V16(d) PMR_V16(e) PMR_V1(f0)
#if !defined(_MSC_VER)
    virtual bool IsOfType(u32 id); virtual u32 GetTypeID();
#endif
    virtual void ChangeScript(__w64 int script);
    u8 pad4[PMR_KPAD(0x4, 0x18)];
    ThingManager_Process* m_18;
    u8 pad1c[PMR_KPAD(0x1C, 0x28)];
    S42C120_Ctl* m_28;
    u8 pad2c[0x30 - 0x2C];
    u32 m_30_lo : 15;
    u32 m_pending : 1;                   //   bit 15
    u32 m_30_hi : 16;
    u8 pad34[PMR_KPAD(0x34, 0x130)];
    u32 m_delay;
    u8 pad134[PMR_KPAD(0x134, 0x138)];
    __w64 int m_state;
    u8 pad13c[PMR_KPAD(0x13C, 0x248)];
    __w64 int m_next;
    u8 pad24c[PMR_KPAD(0x24C, 0x458)];
    S42C120_Vec m_458;
    void PreMove_Internal(bool skip);
};
// FUNCTION: PMR 0x0042C120 // PSP: Thing_PMR_Kart_Base::PreMove_Internal(char)
void Thing_PMR_Kart_Base_3::PreMove_Internal(bool skip)
{
    if (!skip)
    {
        memset(&m_458, 0, sizeof(m_458));
        if (m_next != m_state)
        {
            if (m_28 && m_18->m_pGameSettings->GetCodeVariable(0x7D0, m_28->m_4c, 0, 0, 0))
            {
                ChangeScript(m_next);
                m_delay = 0;
            }
            else if (m_delay > 0)
            {
                if (m_delay <= g_iDeltaTimeMS)
                {
                    ChangeScript(m_next);
                    m_delay = 0;
                }
                else
                    m_delay -= g_iDeltaTimeMS;
            }
            else if ((int)m_18->m_pGameSettings->GetCodeVariable(0x7E8, 0, 0, 0, 0) <= 0 && m_state != m_next)
            {
                ChangeScript(m_next);
                m_pending = 0;
            }
        }
    }
}

class Thing_PMR_Kart_16;
struct S422620_Clip { u8 pad[PMR_VIEW_SIZE(0x3C, 0x78)]; int m_3c; };
struct S422620_Model { u8 pad[PMR_KSCRIPT(0xE0)]; S422620_Clip* m_e0; };
class Thing_PMR_Kart_16
{
public:
    u8 pad0[PMR_KPAD(0x0, 0x18)];
    ThingManager_Process* m_18;
    u8 pad1c[PMR_KPAD(0x1C, 0x28)];
    __w64 int m_28;
    u8 pad2c[PMR_KPAD(0x2C, 0x138)];
    S422620_Model* m_138;
    u8 pad13c[PMR_KPAD(0x13C, 0x250)];
    Motion m_250;
    u8 pad251[PMR_KPAD(0x251, 0x10E8)];
    u8 m_10e8;
    void SetGhostKart(bool on);
};
// FUNCTION: PMR 0x00422620 // PSP: Thing_PMR_Kart::SetGhostKart(bool)
void Thing_PMR_Kart_16::SetGhostKart(bool on)
{
    if (on)
    {
        if (!m_10e8)
        {
            if (((GameSettings_Process_Game*)m_18->m_pGameSettings)->GetGameData()->m_models && *((GameSettings_Process_Game*)m_18->m_pGameSettings)->GetGameData()->m_models)
            {
                S422620_Model* m = *((GameSettings_Process_Game*)m_18->m_pGameSettings)->GetGameData()->m_models;
                m_18->m_pSlaveOwner = (Player_Base*)m_28;
                m_250.InitAllSlavesNow(this, &m->m_e0->m_3c, 10, 0);
                m_18->m_pSlaveOwner = 0;
            }
            m_10e8 = 1;
        }
    }
    else if (m_10e8)
    {
        m_18->m_pSlaveOwner = (Player_Base*)m_28;
        m_250.InitAllSlavesNow(this, &m_138->m_e0->m_3c, 10, 0);
        m_18->m_pSlaveOwner = 0;
        m_10e8 = 0;
    }
}

bool IsOutside_42B750(float v);
class C42BE70
{
public:
    u32 m_start;
    u32 m_end;
    u8 pad8[8];
    Vector m_from;
    Quaternion m_to;
    Vector m_rate;
    void Get(Quaternion* out, u32 time);
};
// FUNCTION: PMR 0x0042BE70
void C42BE70::Get(Quaternion* out, u32 time)
{
    if (time >= m_end)
    {
        out->x = m_to.x;
        out->y = m_to.y;
        out->z = m_to.z;
        out->w = m_to.w;
        return;
    }
    float t = (float)(time - m_start);
    Vector v;
    v.ScaleAdd(m_from, m_rate, t);
    out->x = v.x;
    out->y = v.y;
    out->z = v.z;
    float w = t * m_rate.w + m_from.w;
    out->w = w;
    if (!(v.x >= 1e-5f) && !(v.x <= -1e-5f) && !(v.y >= 1e-5f) && !(v.y <= -1e-5f) && !IsOutside_42B750(v.z) && !IsOutside_42B750(w))
        return;
    out->Normalize();
}

struct C42BBE0_Vec4f { float x, y, z, w; };
inline float Clamp1_42BBE0(float v)
{
    if (v >= 1.0f)
        return 1.0f;
    if (v <= -1.0f)
        return -1.0f;
    return v;
}
struct C42BBE0
{
    s16 x, y, z, w;
    C42BBE0& Set(const C42BBE0_Vec4f* v);
};
// FUNCTION: PMR 0x0042BBE0
C42BBE0& C42BBE0::Set(const C42BBE0_Vec4f* v)
{
    x = (s16)(Clamp1_42BBE0(v->x) * 32767.0f);
    y = (s16)(Clamp1_42BBE0(v->y) * 32767.0f);
    z = (s16)(Clamp1_42BBE0(v->z) * 32767.0f);
    w = (s16)(Clamp1_42BBE0(v->w) * 32767.0f);
    return *this;
}

struct C42B8D0_Rec
{
    Vector m_0;
    Vector m_10[8];
    u32 m_90, m_94, m_98;
    u8 m_9c, m_9d, m_9e, m_9f;
    u32 m_a0, m_a4, m_a8, m_ac, m_b0, m_b4, m_b8, m_bc, m_c0, m_c4, m_c8, m_cc;
    Vector m_d0;
    Vector m_e0;
};
// FUNCTION: PMR 0x0042B8D0 sym=??4C42B8D0_Rec@@QAEAAU0@ABU0@@Z
void Assign_0042B8D0(C42B8D0_Rec* d, const C42B8D0_Rec* s)
{
    *d = *s;
}

class C42BD20
{
public:
    u32 m_t0;
    u32 m_t1;
    u8 pad8[8];
    Vector m_p0;
    float m_coef[3][4];
    Vector m_t0v;
    Vector m_p1;
    Vector m_t1v;
    static void SetAxis(float* c, float from, float a, float b, float to)
    {
        c[2] = (a - from) * 3.0f;
        c[1] = (b - a) * 3.0f - c[2];
        c[0] = to - from - c[2] - c[1];
    }
    void Set(const Vector* p0, const Vector* v0, u32 t0, const Vector* p1, const Vector* v1, u32 t1);
};
// FUNCTION: PMR 0x0042BD20
void C42BD20::Set(const Vector* p0, const Vector* v0, u32 t0, const Vector* p1, const Vector* v1, u32 t1)
{
    if (t1 <= t0)
        t1 = t0 + 1;
    float s = (float)(t1 - t0) * (1.0f / 3.0f);
    m_p0 = *p0;
    m_t0v = *v0;
    m_p1 = *p1;
    m_t1v = *v1;
    Vector a;
    Vector b;
    a.ScaleAdd(*p0, *v0, s);
    b.ScaleSub(*p1, *v1, s);
    SetAxis(m_coef[0], p0->x, a.x, b.x, p1->x);
    SetAxis(m_coef[1], p0->y, a.y, b.y, p1->y);
    SetAxis(m_coef[2], p0->z, a.z, b.z, p1->z);
    m_t0 = t0;
    m_t1 = t1;
}

struct S421380_Link { int m_next; };
struct S421380_Node { u8 pad0[0x20]; Vector m_pos; u8 pad30[PMR_VIEW_SIZE(0x10, 0x20)]; S421380_Link* m_40; };
struct S421380_Input { u8 pad0[PMR_VIEW_SIZE(0x2A0, 0x2A4)]; float m_steer; };
#if !defined(_MSC_VER)
static_assert(__builtin_offsetof(S421380_Node, m_40) == 0x50 && __builtin_offsetof(S421380_Input, m_steer) == 0x2A4, "NavPoint::m_children, ControlGame::m_2a0");
#endif
class C421380_Ctrl { public: PMR_V1(a0) PMR_VDTOR_2ND PMR_V1(a1) PMR_V1(a2) PMR_V1(a3) PMR_V1(b0) PMR_V1(b1) virtual S421380_Input* GetInput(); };
class Thing_PMR_Kart_17
{
public:
    virtual void V0(); virtual void V1();
    virtual Matrix* GetXform();
    u8 pad4[PMR_KPAD(0x4, 0x18)];
    ThingManager_Process* m_18;
    u8 pad1c[PMR_KPAD(0x1C, 0x28)];
    C421380_Ctrl* m_28;
    NavPoints_Process* Path() { return m_18->m_pNavPoints; }
    float AngleToTarget(Matrix* m, Vector* target);
    void DriveAlongNavPath();
};
// FUNCTION: PMR 0x00421380 // PSP: Thing_PMR_Kart::DriveAlongNavPath()
void Thing_PMR_Kart_17::DriveAlongNavPath()
{
    C421380_Ctrl* ctrl = m_28;
    if (!ctrl)
        return;
    S421380_Node* n;
    {
        int id = -1;
        float dist;
        u8 reverse;
        if (!Path()->DetermineTrackPosition((Vector*)GetXform()->m[3], &id, &dist, &reverse))
            return;
        n = Path()->GetNavPoint(id);
        if (!n)
            return;
        n = Path()->GetNavPoint(n->m_40->m_next);
        if (!n)
            return;
        if (reverse)
            n = Path()->GetNavPoint(n->m_40->m_next);
        if (!n)
            return;
    }
    float deg = AngleToTarget(GetXform(), &n->m_pos) * 57.295776f;
    float a = (float)fabs(deg);
    if (a <= 5.0f)
        deg *= -7.0f;
    else if (a <= 15.0f)
        deg *= -8.0f;
    else if (a <= 25.0f)
        deg *= -9.0f;
    else
        deg *= -50.0f;
    s16 s = (s16)deg;
    if (s > 127)
        s = 127;
    else if (s < -127)
        s = -127;
    ctrl->GetInput()->m_steer = (float)(s8)s;
}

class Thing_PMR_Kart_18 { public: void SetKartOnGround(); };
struct World_Process { Thing_PMR_Kart_18* World_CreateTile(WGX_Tile_BW_Car* key, int a); };
struct C42D2C0_B00 { u8 pad[PMR_GAMEPROC(0x54)]; };
struct C42D2C0_B54 { World_Process* m_0; void* pad[0x1C / 4]; };
struct C42D2C0_B74 { GameSettings_Process* m_0; };
class C42D2C0_Comp : public C42D2C0_B00, public C42D2C0_B54, public C42D2C0_B74 {};
class Player_Base
{ public:
    u8 pad0[PMR_PLAYER_TILE];
    WGX_Tile_BW_Car* m_c;
    u8 pad10[PMR_PLAYER_NUM - PMR_PLAYER_TILE - sizeof(void*)];
    int m_4c;
    u8 pad50[PMR_PLAYER_REMOTE - PMR_PLAYER_NUM - 4];
    u8 m_60;
    void AttachThing(Thing_PMR_Kart_18* i);
};
class Thing_PMR_Kart_Manager_3
{
public:
    u8 pad0[PMR_KARTMGR_PROCESSES];
    C42D2C0_Comp* m_48;
    Thing_PMR_Kart_18* CreateLocalKart(Player_Base* obj, WGX_Tile_BW_Car* key);
};

// FUNCTION: PMR 0x0042D2C0 // PSP: Thing_PMR_Kart_Manager::CreateLocalKart(Player_Base*, WGX_Tile_BW_Car*)
Thing_PMR_Kart_18* Thing_PMR_Kart_Manager_3::CreateLocalKart(Player_Base* obj, WGX_Tile_BW_Car* key)
{
    C42D2C0_B54* pool = m_48;
    Thing_PMR_Kart_18* inst = pool->m_0->World_CreateTile(key, 1);
    if (inst) {
        if (obj) {
            obj->AttachThing(inst);
            obj->m_c = key;
            if (!obj->m_60) {
                int id = obj->m_4c;
                C42D2C0_B74* rules = m_48;
                rules->m_0->SetCodeVariable(0x7E6, id, 0, 0, 0, 0);
            }
        }
        inst->SetKartOnGround();
    }
    return inst;
}

struct S42C260_Table { Matrix* entries; };
class C42C260_Nodes
{
public:
    u8 pad0[PMR_KSPAN(0x250, 0x265)];
    u8 m_count;
    u8 pad1[PMR_KPAD(0x266, 0x268)];
    S42C260_Table* m_table;
    Matrix* Get(u32 i);
};
#if !defined(_MSC_VER)
static_assert(__builtin_offsetof(C42B510, m_count) == __builtin_offsetof(C42C260_Nodes, m_count) && __builtin_offsetof(C42B510, m_table) == __builtin_offsetof(C42C260_Nodes, m_table),
              "C42C260_Nodes::Get is C42B510::Get natively (the kart's Motion: bone count +0x11, bones +0x18)");
#endif
struct S42C260_Bone { u32 m_node; u8 pad4[0xC]; Vector m_10; };
struct S42C260_Group { u32 m_count; S42C260_Bone* m_bones; };
struct S42C260_Skel3 { u32* m_10x; };
struct S42C260_Skel2 { u8 pad[PMR_VIEW_SIZE(0x10, 0x20)]; u32* m_10; };
struct S42C260_Skel1 { u8 pad[PMR_VIEW_SIZE(4, 0x8)]; S42C260_Skel2* m_4; };
struct S42C260_Model
{
    u8 pad0[PMR_KSCRIPT(0xBC)];
    S42C260_Skel1* m_bc;
    u8 padc0[PMR_KSCRIPT(0xCC) - PMR_KSCRIPT(0xC0)];
    u32 m_groupCount;
    S42C260_Group* m_groups;
};
struct S42C260_Attach
{
    Vector m_pos;
    Matrix* m_10;
    s16 m_bone;
    u8 m_16;
};
class Thing_PMR_Kart_Base_4
{
public:
    u8 pad0[PMR_KPAD(0x0, 0x138)];
    S42C260_Model* volatile m_138;
    u8 pad13c[PMR_KPAD(0x13C, 0x250)];
    C42C260_Nodes m_250;
    u8 pad26c[PMR_KPAD(0x26C, 0x468)];
    u16 m_468;
    u32 BoneNode(u16 g, u16 b) { return m_138->m_groups[g].m_bones[b].m_node; }
    u32 NodeCount() { return *m_138->m_bc->m_4->m_10; }
    bool GetPerchPositionByIndex(__w64 int a, S42C260_Attach* out, s16 group, s16 bone);   // (a: the Thing_Base*)
};

// FUNCTION: PMR 0x0042C260 // PSP: Thing_PMR_Kart_Base::GetPerchPositionByIndex(Thing_Base*, PerchData*, short, short) // STANDIN: volatile m_138 member plus second local for re-read
bool Thing_PMR_Kart_Base_4::GetPerchPositionByIndex(__w64 int a, S42C260_Attach* out, s16 group, s16 bone)
{
    bool r = false;
    u16 g = m_468;
    if (group >= 0)
        g = group;
    S42C260_Model* m = m_138;
    if (g < m->m_groupCount && bone >= 0 && (u32)bone < m->m_groups[g].m_count)
    {
        S42C260_Model* m2 = m_138;
        u32 node = m2->m_groups[g].m_bones[(u16)bone].m_node;
        if (m_250.m_table && node < *m2->m_bc->m_4->m_10)
        {
            Matrix* n = m_250.Get(node);
            Vector v;
            v.TransformOrientation(m->m_groups[g].m_bones[(u16)bone].m_10, *n);
            Vector p;
            p.x = v.x + n->m[3][0];
            p.y = v.y + n->m[3][1];
            p.z = v.z + n->m[3][2];
            out->m_pos = p;
            out->m_10 = n;
            out->m_bone = bone;
            out->m_16 = 0;
            r = true;
        }
    }
    return r;
}

struct Player_Base_2;
struct S42D490_Spawn
{
    int m_0;
    __w64 int m_4;
    u8 pad8[0x10 - 2 * sizeof(void*)];
    __w64 int m_type;
    Vector_Base m_pos;
    Quaternion_Base m_rot;
    Quaternion_Base m_40;
    u8 pad50[PMR_KARTSPAWN_PLAYER - 0x50];
    Player_Base_2* m_58;
    u8 m_5c;
};
class Thing_PMR_Kart_19 { public: u8 pad[PMR_KPAD(0x0, 0xD0)]; int m_d0; void SetKartOnGround(); };
struct S42D490_Kind { __w64 int m_0; };   // ThingScriptRef::m_script
#if defined(_MSC_VER)
typedef Vector S42D490_Pos;
#else
struct S42D490_Pos { float x, y, z, w; operator Vector_Base() const { Vector_Base v; v.x = x; v.y = y; v.z = z; v.w = w; return v; } };
#endif
struct S42D490_Key
{
    int m_0; u8 pad4[4]; Thing_PMR_Kart_19* m_8; u8 padc[PMR_TILE(0x20) - 8 - sizeof(void*)];
    S42D490_Pos m_20; float m_30, m_34, m_38; u8 pad3c[4]; S42D490_Kind* m_40;
};
struct C42D490_B00 { u8 pad[PMR_GAMEPROC(0x74)]; };
struct C42D490_B74 { GameSettings_Process* m_0; void* pad[2]; };
struct C42D490_B80 { ThingManager_Process* m_0; };
class C42D490_Comp : public C42D490_B00, public C42D490_B74, public C42D490_B80 {};
struct Player_Base_2
{
    u8 pad0[PMR_PLAYER_TILE];
    S42D490_Key* m_c;
    u8 pad10[PMR_PLAYER_NUM - PMR_PLAYER_TILE - sizeof(void*)];
    int m_4c;
    u8 pad50[PMR_PLAYER_REMOTE - PMR_PLAYER_NUM - 4];
    u8 m_60;
    void AttachThing(Thing_PMR_Kart_19* i);
};
class Thing_PMR_Kart_Manager_4
{
public:
    u8 pad0[PMR_KARTMGR_PROCESSES];
    C42D490_Comp* m_48;
    ThingManager_Process* World() { C42D490_B80* w = m_48; return w->m_0; }
    Thing_PMR_Kart_19* CreatePassiveKart(Player_Base_2* obj, S42D490_Key* key);
};

// FUNCTION: PMR 0x0042D490 // PSP: Thing_PMR_Kart_Manager::CreatePassiveKart(Player_Base*, WGX_Tile_BW_Car*)
Thing_PMR_Kart_19* Thing_PMR_Kart_Manager_4::CreatePassiveKart(Player_Base_2* obj, S42D490_Key* key)
{
    S42D490_Spawn s;
    s.m_pos = key->m_20;
    s.m_pos.y += 10.0f;
    s.m_58 = obj;
    s.m_type = key->m_40->m_0;
    s.m_40.Identity();
    s.m_0 = 0;
    s.m_4 = 0;
    s.m_5c = 1;
    Matrix m;
    m(key->m_34, key->m_30, key->m_38);
    s.m_rot = m;
    Thing_PMR_Kart_19* inst = (Thing_PMR_Kart_19*)World()->CreateThing(0, 0x18721B16, &s);
    if (inst) {
        key->m_8 = inst;
        inst->m_d0 = key->m_0;
        if (obj) {
            obj->AttachThing(inst);
            obj->m_c = key;
            if (!obj->m_60) {
                int id = obj->m_4c;
                C42D490_B74* rules = m_48;
                rules->m_0->SetCodeVariable(0x7E6, id, 0, 0, 0, 0);
            }
        }
        inst->SetKartOnGround();
    }
    return inst;
}

struct S42DA90_Hit { u8 pad0[PMR_COLLISIONINFO_NORMAL]; Vector m_normal; u8 pad50[PMR_SIZEOF_CollisionInfo - PMR_COLLISIONINFO_NORMAL - 0x10]; };   // CollisionLib::CollisionInfo
struct S42DA90_Shape { u8 pad[0x40]; float m_radius; };
struct S42DA90_Skel2 { u8 pad[PMR_VIEW_SIZE(8, 0x10)]; S42DA90_Shape* m_8; };
struct S42DA90_Skel1 { u8 pad[PMR_VIEW_SIZE(4, 0x8)]; S42DA90_Skel2* m_4; };
struct S42DA90_Model { u8 pad[PMR_KSCRIPT(0xB8)]; S42DA90_Skel1* m_b8; };
class Thing_PMR_Kart_20
{
public:
    PMR_V1(a0) PMR_V1(a1)
    virtual Matrix* GetMatrix();
    virtual Vector* GetPos();
    u8 pad4[PMR_KPAD(0x4, 0x30)];
    u32 m_flags;
    u8 pad34[PMR_KPAD(0x34, 0x138)];
    S42DA90_Model* m_138;
    bool HitsTerrain(float* depth, S42DA90_Hit* hit);
    void SetKartOnGround();
};

// FUNCTION: PMR 0x0042DA90 // PSP: Thing_PMR_Kart::SetKartOnGround()
void Thing_PMR_Kart_20::SetKartOnGround()
{
    float z = -GetMatrix()->m[1][2];
    float y = -GetMatrix()->m[1][1];
    float x = -GetMatrix()->m[1][0];
    Vector down(x, y, z, 1.0f);
    Vector saved;
    saved = *GetPos();
    *GetPos() = down;
    S42DA90_Hit hit;
    memset(&hit, 0, sizeof(hit));
    float depth = 10.0f;
    if (HitsTerrain(&depth, &hit))
    {
        Vector n;
        n = hit.m_normal;
        ((Vector*)GetMatrix()->m[3])->ScaleAdd(n, 0.3f);
        m_flags |= 0x4000;
    }
    if (depth > 0.0f)
    {
        ((Vector*)GetMatrix()->m[3])->ScaleAdd(*GetPos(), depth);
        m_flags |= 0x4000;
        ((Vector*)GetMatrix()->m[3])->ScaleAdd(*GetPos(), m_138->m_b8->m_4->m_8->m_radius * -2.0f);
    }
    *GetPos() = saved;
}

class C42C730_Obj { public: virtual void V0(); virtual void V1(); virtual Matrix* GetMatrix(); };
struct S42C730_Owner { u8 pad[PMR_PLAYER_THING]; C42C730_Obj* m_44; };   // Player_Base (m_thing)
class PMRKartCamera
{
public:
    u8 pad0[0x30];
    Vector m_30;
    Vector m_40;
    float m_50;
    u8 pad54[0x60 - 0x54];
    S42C730_Owner* m_60;
    u8 pad64[PMR_VIEW_SIZE(0x70 - 0x64, 0x8)];
    float m_70;
    void FOVWarp(float steer, float target);
};

// FUNCTION: PMR 0x0042C730 // PSP: PMRKartCamera::FOVWarp(float, float)
void PMRKartCamera::FOVWarp(float steer, float target)
{
    if (m_70 < target)
    {
        m_70 += g_fDeltaTimeSec * 5.0f;
        if (m_70 > 1.0f)
            m_70 = 1.0f;
    }
    else if (m_70 > target)
    {
        m_70 -= g_fDeltaTimeSec * 0.67f;
        if (m_70 < 0.0f)
            m_70 = 0.0f;
    }
    if (m_70 > 0.0f)
    {
        C42C730_Obj* o = m_60->m_44;
        Plane ahead;
        ahead(m_30, m_40);
        float k = m_70 * -3.0f;
        float d = ((Vector*)o->GetMatrix()->m[3])->Distance(ahead) - 11.0f;
        m_40.x -= k * m_30.x * 0.39f;
        m_40.y -= k * m_30.y * 0.39f;
        m_40.z -= k * m_30.z * 0.39f;
        float h = steer * 0.5f;
        m_50 = atan2f(sinf(h) * (d / cosf(h)), d + k) * (m_70 * 0.1f + 1.0f) * 2.0f;
    }
    else
        m_50 = steer;
}

extern "C" bool FloatsEqual(float a, float b, float eps);
struct S42C440_Axis
{
    float m_pos;
    float m_vel;
    float m_maxVel;
    float m_accel;
    float m_damp;
    float m_range;
};

// FUNCTION: PMR 0x0042C440 // PSP: ApproachLimitSmooth(QuadBlender&, float)
void ApproachLimitSmooth(S42C440_Axis* a, float target)
{
    float d = target - a->m_pos;
    float accel = a->m_accel;
    float damp = a->m_damp;
    float range = a->m_range;
    float limit = a->m_maxVel + 0.05f;
    if (d * a->m_vel > 0.0f)
        accel += accel;
    if (FloatsEqual(d, 0.0f, 0.2f))
        damp += damp;
    if (d > 0.0f && d < range)
        limit = d / range * a->m_maxVel + 0.05f;
    else if (d < 0.0f && -range < d)
        limit = 0.05f - d / range * a->m_maxVel;
    if (d > g_fDeltaTimeSec * 2.5f)
    {
        a->m_vel += g_fDeltaTimeSec * accel;
        if (a->m_vel > limit)
            a->m_vel = limit;
    }
    else if (d < g_fDeltaTimeSec * -2.5f)
    {
        a->m_vel -= g_fDeltaTimeSec * accel;
        if (a->m_vel < -limit)
            a->m_vel = -limit;
    }
    else
        a->m_vel += g_fDeltaTimeSec * d;
    float f = -(damp * a->m_vel);
    if (f > damp)
        f = damp;
    if (f < -damp)
        f = -damp;
    a->m_vel += f * g_fDeltaTimeSec;
    a->m_pos += a->m_vel * g_fDeltaTimeSec;
}

struct S429720_Shot
{
    int m_0;
    int m_4;
    u8 pad8[8];
    Vector_Base m_pos;
    Vector_Base m_dir;
    Vector_Base m_vel;
    Quaternion_Base m_rot;
    __w64 int m_50;
    void* m_owner;
    float m_58;
    float m_5c;
    u8 pad60[4];
    u8 m_64;
};
extern "C" int RandomArraySelection(u32 n);
class Thing_PMR_Kart_21;
class Player_PMR_TrackLogic
{
public:
    int GetDeaths();
    void SetDeaths(int n);
    u32 GetKOs();
    void SetKOs(u32 n);
    u8 pad0[PMR_VIEW_SIZE(0x4C, 0x74)];
    int m_4c;
    u8 pad50[8];
    int m_58;
};
class InterfaceObject { public: void SetState(int id, int a, int b); };
class Players_Process_PMR { public: void CompleteAllPlayers(); };
struct S429720_OwnerB { Players_Process_PMR* m_0; };
struct S429720_OwnerPad { void* pad[0x1C / 4]; };
struct S429720_Owner : S429720_OwnerPad, S429720_OwnerB { };
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || sizeof(S429720_OwnerPad) == 2 * 0x1C, "S429720_Owner: the players process slot natively");
#endif
struct S429720_Def { u8 pad0[PMR_KSCRIPT(0xE4)]; u32 m_e4; __w64 int* m_e8; };
#if !defined(_MSC_VER)
static_assert(__builtin_offsetof(S429720_Shot, m_50) == 0x50 && __builtin_offsetof(S429720_Shot, m_owner) == 0x58 && __builtin_offsetof(S429720_Shot, m_64) == 0x6C
              && sizeof(*((S429720_Def*)0)->m_e8) == 8 && __builtin_offsetof(S429720_Def, m_e8) == PMR_KSCRIPT(0xE8), "EventSequence_InitData / Script_PMR_Kart::m_e8");
#endif
class Thing_PMR_Kart_21
{
public:
    PMR_V1(v0) PMR_V1(v1)
    virtual Matrix* GetBody();
    virtual Vector* GetVel();
    PMR_KVGAP16 u8 pad10[PMR_KPAD(0x10, 0x14)];
    S429720_Owner* m_14;
    ThingManager_Process* m_18;
    u8 pad1c[PMR_KPAD(0x1C, 0x28)];
    Player_PMR_TrackLogic* m_28;
    u8 pad2c[4];
    u32 m_30;
    int m_34;
    int m_38;
    u8 pad3c[PMR_KPAD(0x3C, 0x50)];
    ThingList m_50;
    u8 pad5c[PMR_KPAD(0x5C, 0xA0)];
    Vector m_a0;
    u8 padb0[PMR_KPAD(0xB0, 0x138)];
    S429720_Def* m_138;
    u8 pad13c[PMR_KPAD(0x13C, 0x250)];
    Motion m_250;
    u8 pad251[PMR_KPAD(0x251, 0x910)];
    __w64 int m_910[2];
    u8 pad918[PMR_KPAD(0x918, 0x91C)];
    InterfaceObject* m_91c[2];
    u8 pad924[PMR_KPAD(0x924, 0x95C)];
    int m_95c;
    u8 pad960[PMR_KPAD(0x960, 0x96C)];
    __w64 int m_96c;
    bool TestFlag(int bit) { return (m_30 >> bit) & 1; }
    void HandlePreTeleport();
    void PerformKill(Player_PMR_TrackLogic* by, __w64 int respawn);
};
// FUNCTION: PMR 0x00429720 // PSP: Thing_PMR_Kart::PerformKill(Player_Base*, WGX_TilePlayer*)
void Thing_PMR_Kart_21::PerformKill(Player_PMR_TrackLogic* by, __w64 int respawn)
{
    bool finish = false;
    m_38 = 0;
    Player_PMR_TrackLogic* racer = m_28;
    if (racer)
        m_18->m_pGameSettings->SetCodeVariable(0x7F1, racer->m_4c, 0, 0, 0, 0);
    m_250.ReleaseSlavesByType(0x96);
    if (by && m_28 != by)
    {
        u32 n = by->GetKOs() + 1;
        by->SetKOs(n);
        if (m_18->m_pGameSettings->GetCodeVariable(0x7E9, 0, 0, 0, 0) == 1 && n >= m_18->m_pGameSettings->GetCodeVariable(0x7ED, 0, 0, 0, 0))
        {
            respawn = 0;
            finish = true;
        }
    }
    if (m_138->m_e4 > 0)
    {
        S429720_Shot s;
        s.m_50 = m_138->m_e8[RandomArraySelection(m_138->m_e4)];
        s.m_pos = *(Vector*)GetBody()->m[3];
        s.m_vel = *GetVel();
        s.m_dir = m_a0;
        s.m_58 = 0;
        s.m_5c = 0;
        s.m_owner = 0;
        s.m_rot.Identity();
        s.m_64 = TestFlag(27);
        s.m_0 = m_34;
        s.m_4 = 0;
        m_18->CreateThing((Thing_Base*)this, 0x129960A0, &s);
    }
    if (respawn)
    {
        for (int i = 0; i < 2; i++)
        {
            if (m_91c[i] && racer)
                m_91c[i]->SetState(racer->m_58, 1, 0);
            m_91c[i] = 0;
            m_910[i] = 0;
        }
        m_50.ReleaseSlavesBySlaveType(0x4D);
        if (racer)
            m_18->m_pGameSettings->SetCodeVariable(0x80A, racer->m_4c, 0, 0, 0, 0);
        m_96c = respawn;
        HandlePreTeleport();
        m_95c = 0x96;
    }
    else
    {
        if (racer)
            racer->SetDeaths(racer->GetDeaths() + 1);
        m_250.ReleaseSlaves();
        m_50.ReleaseAll();
        m_30 |= 0x20B018;
    }
    if (finish)
        static_cast<S429720_OwnerB*>(m_14)->m_0->CompleteAllPlayers();
    if (racer && m_18->m_pGameSettings->GetCodeVariable(0x7EE, racer->m_4c, 0, 0, 0) && m_18->m_pGameSettings->m_3be4 != 3)
        m_30 &= ~8;
}

struct S422C20_Shot
{
    int m_0;
    union { __w64 int m_4; u8 m_4pad[PMR_VIEW_SIZE(0xC, 8)]; };

    Vector_Base m_pos;
    Vector_Base m_dir;
    Vector_Base m_vel;
    Quaternion_Base m_rot;
    __w64 int m_50;
    void* m_owner;
    float m_58;
    float m_5c;
    u8 pad60[4];
    u8 m_64;
};
class Thing_PMR_Kart_22;
struct S422C20_Grav { float m_0; float m_4; };
struct S422C20_Phys { u8 pad0[PMR_VIEW_SIZE(4, 0x8)]; S422C20_Grav* m_4; };
struct S422C20_Def { u8 pad0[PMR_KSCRIPT(0xB4)]; S422C20_Phys* m_b4; };
struct S422C20_Zone
{
    int m_0;                   // type
    short m_4;
    u8 pad6[2];
    float m_8;
    u8 padc[4];
    volatile __w64 int m_10;
};
class Thing_PMR_Kart_22
{
public:
    PMR_V1(v0) PMR_V1(v1)
    virtual Matrix* GetBody();
    virtual Vector* GetVel();
    PMR_KVGAP16 u8 pad10[PMR_KPAD(0x10, 0x18)];
    ThingManager_Process* m_18;
    u8 pad1c[PMR_KPAD(0x1C, 0x30)];
    u32 m_30;
    int m_34;
    u8 pad38[PMR_KPAD(0x38, 0xA0)];
    Vector m_a0;
    u8 padb0[PMR_KPAD(0xB0, 0x138)];
    S422C20_Def* m_138;
    u8 pad13c[PMR_KPAD(0x13C, 0x250)];
    Motion m_250;
    u8 pad251[PMR_KPAD(0x251, 0x4A0)];
    Vector m_4a0;
    Vector m_4b0;
    u8 pad4c0[PMR_KPAD(0x4C0, 0x5B8)];
    int m_5b8;
    u8 pad5bc[PMR_KPAD(0x5BC, 0x8F8)];
    int m_8f8;
    u8 pad8fc[PMR_KPAD(0x8FC, 0x964)];
    S422C20_Zone* m_964;
    u8 pad968[PMR_KPAD(0x968, 0x979)];
    u8 m_979;
    u8 pad97a[0x9C4 - 0x97A];
    int m_9c4;
    bool TestFlag(int bit) { return (m_30 >> bit) & 1; }
    float Gravity() { S422C20_Grav* g = m_138->m_b4->m_4; return g->m_4 * g->m_0; }
    void ComputeSuspensionForces();
    void ComputeForces();
};
// FUNCTION: PMR 0x00422C20 // PSP: Thing_PMR_Kart::ComputeForces() // STANDIN: volatile zone m_10 field forces the re-read
void Thing_PMR_Kart_22::ComputeForces()
{
    m_4a0 = m_4b0.Zero();
    ComputeSuspensionForces();
    if (m_5b8)
    {
        Vector v(0, Gravity(), 0, 1.0f);
        v.Flatten(*(Vector*)GetBody()->m[2]);
        m_4a0.x = v.x + m_4a0.x;
        m_4a0.y = v.y + m_4a0.y;
        m_4a0.z = v.z + m_4a0.z;
        if (m_9c4 <= 0)
            return;
        m_9c4 = 0;
        S422C20_Zone* z = m_964;
        if (z && m_979 && z->m_10)
        {
            S422C20_Shot s;
            s.m_50 = z->m_10;
            s.m_pos = *(Vector*)GetBody()->m[3];
            s.m_vel = *GetVel();
            s.m_dir = m_a0;
            s.m_58 = 0;
            s.m_5c = 0;
            s.m_owner = 0;
            s.m_rot.Identity();
            s.m_64 = TestFlag(27);
            s.m_0 = m_34;
            s.m_4 = 0;
            m_18->CreateThing((Thing_Base*)this, 0x129960A0, &s);
        }
        m_250.ReleaseSlavesByType(0xC);
        m_979 = 0;
        return;
    }
    int n = m_9c4;
    if (n > 0)
    {
        S422C20_Zone* z = m_964;
        if (!z)
            return;
        float f;
        int t = z->m_0;
        if (t != 0)
        {
            switch (t)
            {
            case 1:
                { S422C20_Grav* g = m_138->m_b4->m_4; f = (float)z->m_4 * g->m_4 * g->m_0 * 0.01f; }
                break;
            case 2:
                f = m_138->m_b4->m_4->m_4 * z->m_8;
                break;
            default:
                goto arm;
            }
        }
        else
            f = Gravity();
        m_4a0.y = f + m_4a0.y;
    arm:
        if (m_8f8 > 300 && z->m_10)
            m_979 = 1;
        return;
    }
    if (n == 0)
    {
        m_4a0.y = Gravity() + m_4a0.y;
        return;
    }
    m_4a0.y = Gravity() + m_4a0.y;
    m_9c4 = -n;
}

struct S42BA20_Hit     // CollisionLib::CollisionInfo
{
    u8 pad0[PMR_COLLISIONINFO_NORMAL];
    Vector m_normal;
    u8 pad50[PMR_SIZEOF_CollisionInfo - PMR_COLLISIONINFO_NORMAL - 0x10];
};
struct S42BA20_Ctx { Collisions_Process* m_0; const void* m_4; };   // m_4: the OBox
class C42BA20
{
public:
    u32 m_0;
    u8 pad4[0xC];
    Vector m_10;
    Vector m_20;
    Vector m_30;
    void Integrate(Vector* pos, Vector* vel, u32 t, S42BA20_Ctx* ctx);
};
// FUNCTION: PMR 0x0042BA20
void C42BA20::Integrate(Vector* pos, Vector* vel, u32 t, S42BA20_Ctx* ctx)
{
    vel->w = 1.0f;
    pos->w = 1.0f;
    *vel = m_20;
    *pos = m_10;
    Vector end;
    end = m_10;
    float dt = (float)(t - m_0);
    if (dt > 1000.0f)
        dt = 1000.0f;
    while (dt > 30.0f)
    {
        vel->ScaleAdd(m_30, 30.0f);
        end.ScaleAdd(*vel, 30.0f);
        dt -= 30.0f;
    }
    vel->ScaleAdd(m_30, dt);
    end.ScaleAdd(*vel, dt);
    Vector d;
    d.Sub(end, m_10);
    S42BA20_Hit hit;
    u32 i = 0;
    float done = 0;
    do
    {
        float f = 1.0f - done;
        bool r = ctx->m_0->OBoxHitsTerrain(ctx->m_4, &d, &f, &hit);
        pos->ScaleAdd(d, f);
        if (r)
        {
            Vector n;
            n = hit.m_normal;
            pos->ScaleAdd(n, 0.01f);
            d.Flatten(n);
        }
        if (i++ > 6)
            done = 1.0f;
        done = f + done;
    } while (done < 1.0f);
}

class C4210F0;
struct C4210F0_TypeInfo { u8 pad0[PMR_VIEW_SIZE(0x10, 0x20)]; u32 m_hash; };
struct C4210F0_Holder { u8 pad0[PMR_PLAYER_THING]; C4210F0* m_44; };
struct C4210F0_Src { u8 pad0[PMR_THING_PLAYER]; C4210F0_Holder* m_28; };
#if !defined(_MSC_VER) || defined(__clang__)
static_assert(__builtin_offsetof(C4210F0_Holder, m_44) == PMR_PLAYER_THING && __builtin_offsetof(C4210F0_Src, m_28) == PMR_THING_PLAYER, "C4210F0 views: Player_Base / Thing_Base");
#endif
class C4210F0_Iface { public: PMR_V4(a) PMR_V4(b) PMR_V1(c0) PMR_V1(c1) virtual void Set(int v); };
class C4210F0_Racer { public: PMR_V1(a0) PMR_VDTOR_2ND PMR_V1(a1) PMR_V1(a2) PMR_V1(a3) PMR_V1(b0) PMR_V1(b1) virtual C4210F0_Iface* Get(); u8 pad4[PMR_VIEW_SIZE(0x4C - 4, 0x6C)]; int m_4c; };
struct C4210F0_Lap { u8 pad0[PMR_VIEW_SIZE(0x54, 0x68)]; u32* m_54; };
struct C4210F0_Lap4 { u8 pad0[PMR_VIEW_SIZE(4, 0x8)]; C4210F0_Lap* m_4; };
struct C4210F0_Track { u8 pad0[PMR_VIEW_SIZE(0xB4, 0xB8)]; C4210F0_Lap4* m_b4; };
struct C4210F0_Data6 { u32 m_0; u32 m_4; u32* m_8; };   // Script_Cr_KartEffect6 (m_8: a Script_ItemStatus)
#if defined(_MSC_VER)
struct C4210F0_Data5 { u32 m_0; u8 m_4[1]; };
#define C4210F0_SLAVES(status) ((status) + 1)
#else
struct C4210F0_Data5 { u32 m_0; u8 pad4[4]; u8 m_4[1]; };
#define C4210F0_SLAVES(status) ((u8*)(status) + 8)
#endif
class C4210F0
{
public:
    u8 pad0[PMR_KPAD(0x0, 0x10)];
    C4210F0_TypeInfo* m_10;
    u8 pad14[PMR_KPAD(0x14, 0x18)];
    ThingManager_Process* m_18;
    u8 pad1c[PMR_KPAD(0x1C, 0x28)];
    C4210F0_Racer* m_28;
    u8 pad2c[PMR_KPAD(0x2C, 0x136)];
    u8 m_136;
    u8 pad137;
    C4210F0_Track* m_138;
    u8 pad13c[PMR_KPAD(0x13C, 0x250)];
    Motion m_250;
    u8 pad251[PMR_KPAD(0x251, 0x900)];
    int m_900;
    u8 pad904[PMR_KPAD(0x904, 0x960)];
    void* m_960;
    u8 pad964[PMR_KPAD(0x964, 0x975)];
    u8 m_975;
    u8 pad976[0x9E4 - 0x976];
    int m_9e4;
    u8 pad9e8[PMR_KPAD(0x9E8, 0xA00)];
    u32 m_a00;
    u32 m_a04;
    u32 m_a08;
    u32 m_a0c;
    void Start(u32 id);
    void OnEvent(C4210F0_Src* from, int type, void* data);
};
// FUNCTION: PMR 0x004210F0
void C4210F0::OnEvent(C4210F0_Src* from, int type, void* data)
{
    C4210F0_Racer* r = m_28;
    m_9e4 = 0;
    if (from && from->m_28)
    {
        C4210F0* k = from->m_28->m_44;
        if (k && k->m_10->m_hash == 0x18721B16 && k != this) k->m_136 |= 0x10;
    }
    switch (type)
    {
    case 6:
        if (data)
        {
            C4210F0_Data6* d = (C4210F0_Data6*)data;
            if (d->m_8)
            {
                m_18->m_pSlaveOwner = (Player_Base*)r;
                m_250.InitAllSlavesNow(this, C4210F0_SLAVES(d->m_8), 0xB, 0);
                m_18->m_pSlaveOwner = 0;
                if (m_a00 < *d->m_8) { m_a00 = *d->m_8; m_a04 = 0; }
            }
            m_a08 = d->m_0;
            m_a0c = d->m_4;
        }
        return;
    case 5:
        if (data)
        {
            C4210F0_Data5* d = (C4210F0_Data5*)data;
            m_18->m_pSlaveOwner = (Player_Base*)r;
            m_250.InitAllSlavesNow(this, d->m_4, 0xB, 0);
            m_18->m_pSlaveOwner = 0;
            if (m_a00 < d->m_0) m_a00 = m_a04 = d->m_0;
        }
        return;
    case 0:
        if (m_960 == 0 && data)
        {
            m_960 = data;
            Start(((u32*)data)[1]);
        }
        return;
    case 1:
        if (m_a00 != 0 || m_975 != 0) return;
        m_975 = 1;
        break;
    case 2:
        if (m_a00 != 0 || m_975 != 0) return;
        m_975 = 2;
        break;
    case 3:
        if (m_a00 != 0 || m_975 != 0) return;
        m_975 = 3;
        break;
    case 4:
        if (m_a00 != 0 || m_975 != 0) return;
        m_900 = 3000;
        if (m_28) m_18->m_pGameSettings->SetCodeVariable(0x7E2, m_28->m_4c, 3000, 0, 0, 0);
        break;
    default:
        return;
    }
    if (m_28) m_28->Get()->Set(5);
    u32* p = m_138->m_b4->m_4->m_54;
    if (p) { u32 v = *p; if (m_a00 < v) { m_a04 = 0; m_a00 = v; } }
}

// GLOBAL: PMR 0x0050AA20
float g_cameraLagMax = 4.0f;
// GLOBAL: PMR 0x0050AA24
float g_cameraLagUp = 1.0f;
// GLOBAL: PMR 0x0050AA28
float g_cameraLagDown = 0.75f;
struct S4203E0_Pos { float x, y, z; };

struct S4203E0_Entry { u8 m_0; u8 pad1[3]; S4203E0_Pos* m_4; };
struct S4203E0_Set { u32 m_count; S4203E0_Entry* m_entries; };
struct S4203E0_Origin { u8 pad0[0x10]; Vector m_10; };
struct S4203E0_Sets { u8 pad0[PMR_VIEW_SIZE(4, 0x8)]; S4203E0_Origin* m_4; u8 pad8[PMR_VIEW_SIZE(8, 0x10)]; S4203E0_Set m_10; S4203E0_Set m_18; S4203E0_Set m_20; S4203E0_Set m_28; };
struct S4203E0_Mode { u8 pad0[0xC]; u8 m_c; };
struct S4203E0_ModeP { S4203E0_Mode* m_0; };
struct S4203E0_ModeH { u8 pad0[PMR_VIEW_SIZE(4, 0x8)]; S4203E0_ModeP* m_4; };
struct S4203E0_Flags { u8 pad0[PMR_VIEW_SIZE(0x1C, 0x28)]; u8 m_1c; };
struct S4203E0_Track { u8 pad0[PMR_KSCRIPT(0xB4)]; S4203E0_Sets* m_b4; S4203E0_ModeH* m_b8; u8 padbc[PMR_KSCRIPT(0xC0) - PMR_KSCRIPT(0xBC)]; S4203E0_Flags* m_c0; };
struct S4203E0_Cam { u8 pad0[PMR_VIEWMANAGER_PLAYERMODE]; int m_504; };
struct S4203E0_View
{
    u8 pad0[0x14];
    float m_14;
    u32 m_18;
    u8 pad1c[0x30 - 0x1C];
    Vector m_30;
    u8 pad40[0x60 - 0x40];
    Vector m_60;
    Vector m_70;
    int m_80;
    u8 pad84[4];
    S4203E0_Entry* m_88;
    u32 m_8c;
    float m_90;
    u8 m_94;
    u8 m_95;
    u8 pad96[2];
    int m_98;
    u8 m_9c;
    u8 pad9d[3];
    float m_a0;
    float m_a4;
};
class Thing_PMR_Kart_23
{
public:
    PMR_V1(v0) PMR_V1(v1)
    virtual Matrix* GetMatrix();
    PMR_V1(a00) PMR_V1(a01) PMR_V1(a02) PMR_V1(a03) PMR_V1(a10) PMR_V1(a11)
#if !defined(_MSC_VER)
    virtual ~Thing_PMR_Kart_23();
#endif
    PMR_V1(a12) PMR_V1(a13) PMR_V1(a20) PMR_V1(a21) PMR_V1(a22) PMR_V1(a23) PMR_V1(a30) PMR_V1(a31) PMR_V1(a32) PMR_V1(a33) PMR_V16(b) PMR_V4(c) PMR_V4(d) PMR_V1(e0) PMR_V1(e1)
    virtual Vector* GetEye();
    PMR_KVGAP16 u8 pad10[PMR_KPAD(0x10, 0x18)];
    ThingManager_Process* m_18;
    u8 pad1c[PMR_KPAD(0x1C, 0x138)];
    S4203E0_Track* m_138;
    u8 pad13c[PMR_KPAD(0x13C, 0x140)];
    Vector m_140;
    u8 pad150[PMR_KPAD(0x150, 0x5A0)];
    Vector m_5a0;
    u8 pad5b0[PMR_KPAD(0x5B0, 0x8D8)];
    int m_8d8;
    u8 pad8dc[PMR_KPAD(0x8DC, 0x8FC)];
    int m_8fc;
    int m_900;
    u8 pad904[PMR_KPAD(0x904, 0x958)];
    int m_958;
    int m_95c;
    u8 pad960[PMR_KPAD(0x960, 0x97B)];
    u8 m_97b;
    u8 pad97c[0x9C0 - 0x97C];
    int m_9c0;
    u8 pad9c4[0x9F4 - 0x9C4];
    u32 m_9f4;
    u32 m_9f8;
    S4203E0_Pos* m_9fc;
    u8 pada00[PMR_KPAD(0xA00, 0xA20)];
    float m_a20;
    float m_a24;
    void DefaultView(u32 seed, S4203E0_View* v);
    void GetCameraOrientationInfo(u32 seed, S4203E0_View* v);
};
// FUNCTION: PMR 0x004203E0 // PSP: Thing_PMR_Kart::GetCameraOrientationInfo(unsigned int, CameraOrientationInfo*)
void Thing_PMR_Kart_23::GetCameraOrientationInfo(u32 seed, S4203E0_View* v)
{
    S4203E0_Set* set = &m_138->m_b4->m_10;
    if ((m_958 > 0 && m_95c <= 0) || m_97b)
    {
        v->m_94 = 1;
        m_97b = 0;
    }
    switch (m_18->m_pGameSettings->GetCodeVariable(0x7E9, 0, 0, 0, 0))
    {
    case 0: case 4: case 5: case 9: case 10: case 11:
    {
        int m = ((S4203E0_Cam*)m_18->m_pViewManager)->m_504;
        if (m >= 2 && m <= 3) set = &m_138->m_b4->m_18;
        else set = &m_138->m_b4->m_10;
        break;
    }
    case 1: case 2: case 3: case 6: case 7: case 8:
    {
        int m = ((S4203E0_Cam*)m_18->m_pViewManager)->m_504;
        if (m >= 2 && m <= 3) set = &m_138->m_b4->m_28;
        else set = &m_138->m_b4->m_20;
        break;
    }
    }
    v->m_8c = set->m_count;
    u32 n = set->m_count;
    if (n == 0)
        DefaultView(seed, v);
    else
    {
        v->m_88 = &set->m_entries[seed % n];
        v->m_90 = 1.0f;
        v->m_30 = m_5a0;
        if (v->m_30.x != 0.0f && v->m_30.y != 0.0f && v->m_30.z != 0.0f)
            v->m_30.Normalize();
    }
    v->m_80 = 0;
    if (m_900 > 0 || m_8fc > 0 || m_a24 == 0.0f)
        v->m_90 = 0;
    Vector d;
    d.Sub(m_140, m_138->m_b4->m_4->m_10);
    if (m_138->m_c0->m_1c)
        d.ScaleAdd(*(Vector*)GetMatrix()->m[1], 1.0f);
    v->m_60.Transform(d, *GetMatrix());
    switch (m_138->m_b8->m_4->m_0->m_c)
    {
    case 0: v->m_70 = *GetEye(); break;
    case 1: break;
    default: v->m_70 = *(Vector*)GetMatrix()->m[3]; break;
    }
    v->m_98 = m_9c0;
    S4203E0_Entry* e = v->m_88;
    if (e && e->m_0 == 1)
    {
        S4203E0_Pos* p = e->m_4;
        float lim = 0.0f;
        if (m_8d8 > 30) lim = g_cameraLagMax;
        if (lim > m_a20)
        {
            m_a20 += g_cameraLagUp;
            if (m_a20 >= lim) m_a20 = lim;
        }
        else if (lim < m_a20)
        {
            m_a20 -= g_cameraLagDown;
            if (m_a20 <= lim) m_a20 = lim;
        }
        v->m_95 = 1;
        v->m_14 = p->x + m_a20;
        *(u32*)&v->m_18 = *(u32*)&p->y;
        if (m_9fc)
        {
            u32 t = m_9f4;
            if (m_9f8 - t > (u32)g_iDeltaTimeMS)
            {
                m_9f4 += g_iDeltaTimeMS;
                v->m_9c = 1;
                v->m_a4 = (p->y - m_9fc->y) / (float)m_9f8 * (float)m_9f4 + m_9fc->y;
                v->m_a0 = (p->z - m_9fc->z) / (float)m_9f8 * (float)m_9f4 + m_9fc->z;
                return;
            }
        }
    }
    m_9f8 = 0;
    m_9f4 = 0;
}

struct S4292D0_Color { u8 r, g, b, a; };
struct S4292D0_RState
{
    u32 m_mask;
    u32 m_on;
    u32 m_8, m_c, m_10;
    S4292D0_Color m_14;
    u8 m_18, m_19;
    u8 pad1a[2];
    u32 m_1c;
    S4292D0_RState();
    void Set(u32 f) { m_mask |= f; m_on |= f; }
    void Clear(u32 f) { m_mask |= f; m_on &= ~f; }
};
namespace Gfx { class GFX_Base
{
public:
    void DrawSphere(const Vector* p, float size, u32 color, int a);
    void Add3DLine(const Vector* a, const Vector* b, u32 color);
    void PushDrawCmd(const S4292D0_RState* s);
    void PopDrawCmd(int n);
}; }
inline Gfx::GFX_Base* GetRender_4292D0() { return Singleton<Gfx::GFX_Base>::pSingleton; }
namespace Gfx { struct DrawCmd { static u32 mask[]; }; }
extern "C" void DrawBox_4292D0(const void* p);
class S4292D0_Curve { public: u32 m_start; u32 m_end; u8 pad8[8]; Vector m_10; Vector m_20; Vector m_30; Vector m_40; void Eval(Vector* out, u32 t); };
struct S4292D0_Debug { u8 pad0[0x2C]; u8 m_2c; u8 m_2d; };
class ThingLights_Process { public: void LightThing(void* k); };
class Thing_PMR_Kart_24;
struct S4292D0_Track { u8 pad0[PMR_KSCRIPT(0xD8)]; void* m_d8; };
class Thing_PMR_Kart_24
{
public:
    PMR_V1(v0) PMR_V1(v1)
    virtual Matrix* GetMatrix();
    PMR_KVGAP16 u8 pad10[PMR_KPAD(0x10, 0x18)];
    ThingManager_Process* m_18;
    u8 pad1c[PMR_KPAD(0x1C, 0x30)];
    u32 m_30;
    u8 pad34[PMR_KPAD(0x34, 0x134)];
    u32 m_134;
    S4292D0_Track* m_138;
    u8 pad13c[PMR_KPAD(0x13C, 0x250)];
    Motion m_250;
    u8 pad251[PMR_KPAD(0x251, 0x350)];
    u16 m_350;
    u8 pad352[PMR_KPAD(0x352, 0x470)];
    S4292D0_Debug* m_470;
    u8 pad474[PMR_KPAD(0x474, 0xA00)];
    u32 m_a00;
    u32 m_a04;
    u8 pada08[PMR_KPAD(0xA08, 0xA31)];
    u8 m_a31;
    u8 m_a32;
    u8 m_a33;
    u8 pada34[PMR_KPAD(0xA34, 0xF30)];
    S4292D0_Curve m_f30;
    Vector m_f80;
    Vector m_f90;
    Vector m_fa0;
    u8 padfb0[0x1040 - 0xFB0];
    Vector m_1040;
    u8 pad1050[0x1070 - 0x1050];
    Vector m_1070;
    u8 pad1080[0x1090 - 0x1080];
    u8 m_1090[PMR_KPAD(0x1090, 0x10E8)];
    u8 m_10e8;
    bool TestA(int bit) { return (m_30 >> bit) & 1; }
    bool TestB(int bit) { return (m_134 >> bit) & 1; }
    bool Draw_Internal();
};
// FUNCTION: PMR 0x004292D0 // PSP: Thing_PMR_Kart::Draw_Internal()
bool Thing_PMR_Kart_24::Draw_Internal()
{
    if (m_a04 > 0 && m_a00 > 0)
    {
        u32 step;
        if (m_a00 > 4000) step = 150;
        else if (m_a00 > 3000) step = 125;
        else if (m_a00 > 2000) step = 100;
        else step = m_a00 > 1000 ? 75 : 50;
        if (m_a04 - m_a00 > step)
        {
            m_a33 = !m_a33;
            while (m_a04 - m_a00 > step)
            {
                if (m_a04 > step) m_a04 -= step;
                else m_a04 = 0;
            }
        }
        if (m_a33 && (m_a31 || m_18->m_paused)) m_a32 = 1;
    }
    else
        m_a33 = 0;
    if (!TestB(30)) return false;
    if (m_a33) return true;
    if (m_a31 || m_18->m_paused)
    {
        m_18->m_pThingLights->LightThing(this);
        m_18->m_pDrawThing = (Thing_Base*)this;
        if (m_350 != 0x1C)
        {
            if (m_470 && m_470->m_2d)
            {
                GetRender_4292D0()->DrawSphere((Vector*)GetMatrix()->m[3], 2.0f, (u32&)Color::magenta, 0);
                if (m_470->m_2c) DrawBox_4292D0(m_1090);
                Singleton<Gfx::GFX_Base>::pSingleton->DrawSphere(&m_1070, 2.0f, (u32&)Color::yellow, 0);
                Singleton<Gfx::GFX_Base>::pSingleton->DrawSphere(&m_1040, 2.0f, (u32&)Color::white, 0);
                S4292D0_Curve* c = &m_f30;
                float f = (float)(m_f30.m_end - m_f30.m_start) * 0.33333334f;
                Vector a;
                a = m_f30.m_10;
                a.ScaleAdd(m_f80, f);
                Singleton<Gfx::GFX_Base>::pSingleton->Add3DLine(&m_f30.m_10, &a, (u32&)Color::blue);
                a = m_f90;
                a.ScaleSub(m_fa0, f);
                Singleton<Gfx::GFX_Base>::pSingleton->Add3DLine(&m_f90, &a, (u32&)Color::red);
                int n = (m_f30.m_end - c->m_start) / 10;
                if (n > 0)
                {
                    Vector p;
                    p = m_f30.m_10;
                    Vector q;
                    q = p;
                    for (u32 t = c->m_start; t < m_f30.m_end; t += n)
                    {
                        c->Eval(&p, t);
                        Singleton<Gfx::GFX_Base>::pSingleton->Add3DLine(&q, &p, (u32&)Color::yellow);
                        q = p;
                    }
                }
            }
            else
            {
                if (m_10e8)
                {
                    S4292D0_RState rs;
                    rs.Set(0x80);
                    rs.Set(0x40);
                    rs.Set(0x100);
                    rs.Clear(Gfx::DrawCmd::mask[2]);
                    rs.m_19 = 5;
                    rs.m_14.a = 0x60;
                    rs.m_18 = 7;
                    Singleton<Gfx::GFX_Base>::pSingleton->PushDrawCmd(&rs);
                    m_250.Draw(0);
                    Singleton<Gfx::GFX_Base>::pSingleton->PopDrawCmd(1);
                }
                else
                    m_250.Draw(0);
                if (TestA(23)) m_250.DrawStatelessSlaves(m_138->m_d8);
            }
        }
        m_18->m_pDrawThing = 0;
    }
    m_a32 = 1;
    return true;
}

struct S42C080_Target { u8 pad[PMR_VIEW_SIZE(0x28, 0x34)]; int m_28; int m_2c; int m_30; };
struct S42C080_Node { int m_0; S42C080_Target* m_4; };
struct S42C080_Owner { u8 pad[PMR_KSCRIPT(0xB8)]; S42C080_Node* m_b8; };
class C42C080_Path { public: void Aim(int a, int b, int c); };
class C42C080_Course { public: C42C080_Path* GetPath(); };
struct S42C080_World { u8 pad[PMR_VIEW_SIZE(0xC, 0x18)]; C42C080_Course* m_c; };
class Thing_PMR_Kart_Base_5
{
public:
    u8 pad0[PMR_KPAD(0x0, 0x10)];
    S42C080_World* m_10;
    u8 pad14[PMR_KPAD(0x14, 0x130)];
    int m_130;
    u8 pad134[PMR_KPAD(0x134, 0x138)];
    S42C080_Owner* m_138;
    u8 pad13c[PMR_KPAD(0x13C, 0x248)];
    S42C080_Owner* m_248;
    u8 pad24c[PMR_KPAD(0x24C, 0x352)];
    s16 m_352;
    s16 m_354;
    u8 pad356[PMR_KPAD(0x356, 0x468)];
    s16 m_468;
    s16 m_46a;
    s16 m_46c;
    u8 pad46e[2];
    C42C080_Path* m_470;
    bool Init_Internal(void* data);
};
// FUNCTION: PMR 0x0042C080 // PSP: Thing_PMR_Kart_Base::Init_Internal(void*)
bool Thing_PMR_Kart_Base_5::Init_Internal(void* data)
{
    C42C080_Course* c = m_10->m_c;
    C42C080_Path* p = c->GetPath();
    m_470 = p;
    if (p)
    {
        S42C080_Target* t = m_138->m_b8->m_4;
        p->Aim(t->m_2c, t->m_30, t->m_28);
    }
    m_46a = 0;
    m_46c = 0;
    m_468 = 0;
    m_352 = 0;
    m_354 = 0;
    m_130 = 0;
    m_248 = m_138;
    return true;
}

struct C42D5A0_E0 {}; struct C42D5A0_E1 {}; struct C42D5A0_E2 {}; struct C42D5A0_E3 {};
struct C42D5A0_E4 {}; struct C42D5A0_E5 {}; struct C42D5A0_E6 {};
struct DataPack;
struct FileStreaming_Process
{
    u32 LoadDataPack(char* name, int a, int key, char b, int c);
    DataPack* InitializeDataPack(u32 h, int a, char b);
    void* GetScript(DataPack* h, int key);
};
#if !defined(_MSC_VER)
struct C42D5A0_P08 { void* pad[2]; };
#endif
struct C42D5A0_B08 { void* pad[0xC / 4]; };
struct C42D5A0_B14 { FileStreaming_Process* m_0; void* pad[0x5C / 4]; };
struct C42D5A0_B74 { GameSettings_Process_Game* m_0; };
class C42D5A0_Comp : public C42D5A0_E0, public C42D5A0_E1, public C42D5A0_E2, public C42D5A0_E3,
                     public C42D5A0_E4, public C42D5A0_E5, public C42D5A0_E6,
#if !defined(_MSC_VER)
                     public C42D5A0_P08,
#endif
                     public C42D5A0_B08, public C42D5A0_B14, public C42D5A0_B74 {};
struct S42D5A0_Obj { u8 pad[PMR_BWCAR(0x40)]; void* m_40; int m_44; };
class Thing_PMR_Kart_Manager_5
{
public:
    u8 pad0[PMR_KARTMGR_PROCESSES];
    C42D5A0_Comp* m_48;
    void* m_4c;
    GameSettings_Process_Game* Game() { C42D5A0_E2* e = m_48; C42D5A0_B74* g = static_cast<C42D5A0_Comp*>(e); return g->m_0; }
    FileStreaming_Process* Res() { C42D5A0_B14* r = m_48; return r->m_0; }
    void InitScript(S42D5A0_Obj* obj, int key);
};

#if !defined(_MSC_VER)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(__builtin_offsetof(Thing_PMR_Kart_Manager_5, m_48) == PMR_KARTMGR_PROCESSES && __builtin_offsetof(Thing_PMR_Kart_Manager_5, m_4c) == PMR_KARTMGR_SCRIPT
              && sizeof(C42D5A0_P08) + sizeof(C42D5A0_B08) == PMR_GAMEPROC(0x14) && __builtin_offsetof(S42D5A0_Obj, m_44) == PMR_BWCAR(0x44)
              && __builtin_offsetof(S42D490_Key, m_20) == PMR_TILE(0x20) && __builtin_offsetof(S42D490_Key, m_40) == PMR_BWCAR(0x40)
              && __builtin_offsetof(Player_Base_2, m_60) == PMR_PLAYER_REMOTE && __builtin_offsetof(Thing_PMR_Kart_Manager_4, m_48) == PMR_KARTMGR_PROCESSES
              && __builtin_offsetof(Thing_PMR_Kart_Manager_3, m_48) == PMR_KARTMGR_PROCESSES && __builtin_offsetof(Player_Base, m_c) == PMR_PLAYER_TILE
              && sizeof(C42D490_B00) + sizeof(C42D490_B74) == PMR_GAMEPROC(0x80) && sizeof(C42D2C0_B00) + sizeof(C42D2C0_B54) == PMR_GAMEPROC(0x74)
              && __builtin_offsetof(GameData, m_20) == PMR_VIEW_SIZE(0x20, 0x40) && __builtin_offsetof(S42D490_Spawn, m_type) == PMR_KARTSPAWN_SCRIPT
              && __builtin_offsetof(S42D490_Spawn, m_58) == PMR_KARTSPAWN_PLAYER && __builtin_offsetof(S42D490_Spawn, m_5c) == PMR_KARTSPAWN_PASSIVE, "kart manager views (pmr/ViewSize.h)");
#pragma clang diagnostic pop
#endif
// FUNCTION: PMR 0x0042D5A0 // PSP: Thing_PMR_Kart_Manager::InitScript(WGX_Tile_BW_Car*, unsigned int)
void Thing_PMR_Kart_Manager_5::InitScript(S42D5A0_Obj* obj, int key)
{
    GameData* info = Game()->GetGameData();
    char* c = info->m_c;
    FileStreaming_Process* res = Res();
    u32 h = res->LoadDataPack(c, 0, key, 0, 1);
    DataPack* p = res->InitializeDataPack(h, 0, 1);
    obj->m_44 = key;
    obj->m_40 = res->GetScript(p, key);
    if (obj->m_40 == 0)
        obj->m_40 = m_4c;
    else
        m_4c = obj->m_40;
}

class Player_PMR_TrackLogic_2
{
public:
    int GetDeaths();
    void SetDeaths(int n);
    int Id() { return m_4c; }
    u8 pad0[PMR_VIEW_SIZE(0x4C, 0x74)];
    int m_4c;
};
class Thing_PMR_Kart_25
{
public:
    u8 pad0[PMR_KPAD(0x0, 0x18)];
    ThingManager_Process* m_18;
    u8 pad1c[PMR_KPAD(0x1C, 0x28)];
    Player_PMR_TrackLogic_2* m_28;
    u8 pad2c[4];
    u32 m_30;
    u8 pad34[PMR_KPAD(0x34, 0x958)];
    int m_958;
    bool TestFlag(int bit) { return (m_30 >> bit) & 1; }
    GameSettings_Process* Rules() { return m_18->m_pGameSettings; }
    void HandlePreTeleport();
};

// FUNCTION: PMR 0x00422710 // PSP: Thing_PMR_Kart::HandlePreTeleport()
void Thing_PMR_Kart_25::HandlePreTeleport()
{
    Player_PMR_TrackLogic_2* racer = m_28;
    u32 mode = Rules()->GetCodeVariable(0x7E9, 0, 0, 0, 0);
    switch (mode)
    {
    case 1:
    case 2:
    case 6:
    case 7:
    case 8:
        if (!TestFlag(27) && racer && Rules()->GetCodeVariable(2000, racer->Id(), 0, 0, 0) == 0)
        {
            racer->SetDeaths(racer->GetDeaths() + 1);
            if (mode == 7)
            {
                u32 n = Rules()->GetCodeVariable(0x7E6, racer->Id(), 0, 0, 0);
                Rules()->SetCodeVariable(0x7E6, racer->Id(), n >> 1, 0, 0, 0);
            }
            else if (mode == 6 || mode == 8)
            {
                u32 n = Rules()->GetCodeVariable(0x7E6, racer->Id(), 0, 0xC, 0);
                if (n > 1)
                    n >>= 1;
                u32 v = Rules()->GetCodeVariable(0x7E6, racer->Id(), 0, 2, 0);
                if (n >= v)
                {
                    n -= v;
                    Rules()->SetCodeVariable(0x7E6, racer->Id(), 0, 0, 2, 0);
                }
                else
                {
                    v -= n;
                    n = 0;
                    Rules()->SetCodeVariable(0x7E6, racer->Id(), v, 0, 2, 0);
                }
                v = Rules()->GetCodeVariable(0x7E6, racer->Id(), 0, 3, 0);
                if (n >= v)
                {
                    n -= v;
                    Rules()->SetCodeVariable(0x7E6, racer->Id(), 0, 0, 3, 0);
                }
                else
                {
                    v -= n;
                    n = 0;
                    Rules()->SetCodeVariable(0x7E6, racer->Id(), v, 0, 3, 0);
                }
                v = Rules()->GetCodeVariable(0x7E6, racer->Id(), 0, 4, 0);
                if (n >= v)
                    Rules()->SetCodeVariable(0x7E6, racer->Id(), 0, 0, 4, 0);
                else
                    Rules()->SetCodeVariable(0x7E6, racer->Id(), v - n, 0, 4, 0);
            }
        }
        break;
    case 3:
        if (!TestFlag(27))
            racer->SetDeaths(racer->GetDeaths() + 1);
        break;
    }
    m_958 = 1500;
}

struct S4221A0_Cfg { u8 pad[PMR_VIEWMANAGER_PLAYERMODE]; int m_players; };
struct S4221A0_View { u8 pad[PMR_VIEW_SIZE(0x54, 0x7C)]; int m_slot; };
class Thing_PMR_Kart_26
{
public:
    u8 pad0[PMR_KPAD(0x0, 0x18)];
    ThingManager_Process* m_18;
    u8 pad1c[PMR_KPAD(0x1C, 0x28)];
    S4221A0_View* m_28;
    u32 GetInterfaceOffsets(int* x, int* y);
};
// FUNCTION: PMR 0x004221A0 // PSP: Thing_PMR_Kart::GetInterfaceOffsets(unsigned int*, unsigned int*)
u32 Thing_PMR_Kart_26::GetInterfaceOffsets(int* x, int* y)
{
    S4221A0_View* v = m_28;
    u32 layout = 1;
    if (v)
        switch (((S4221A0_Cfg*)m_18->m_pViewManager)->m_players)
        {
        case 1: layout = 1; break;
        case 2: case 3: layout = 2; break;
        case 4: layout = 3; break;
        case 5: layout = 4; break;
        }
    if (layout == 2)
    {
        if (v->m_slot != 1) { *x = 0; *y = 0xDC; }
        else { *x = 0; *y = 0; }
    }
    else if (layout > 2)
    {
        int slot = v->m_slot;
        if (slot == 1) { *x = 0; *y = 0; }
        else if (slot == 2) { *x = 0x140; *y = 0; }
        else if (slot == 3) { *x = 0; *y = 0xDC; }
        else { *x = 0x140; *y = 0xDC; }
    }
    else
    {
        *x = 0;
        *y = 0;
    }
    return layout;
}

struct S420330_Body { u8 pad[0xC]; u8 m_type; u8 padd[3]; void* m_size; };
struct S420330_Ref { S420330_Body* m_0; };
struct S420330_Model { int m_0; S420330_Ref* m_4; };
struct S420330_Def { u8 pad[PMR_KSCRIPT(0xB8)]; S420330_Model* m_b8; };
class Thing_PMR_Kart_27
{
public:
    virtual void V0(); virtual void V1();
    virtual Matrix* GetXform();
    PMR_KVGAP16 u8 pad10[PMR_KPAD(0x10, 0x18)];
    ThingManager_Process* m_18;
    u8 pad1c[PMR_KPAD(0x1C, 0x30)];
    u32 m_flags;
    u8 pad34[PMR_KPAD(0x34, 0x138)];
    S420330_Def* m_138;
    u8 pad13c[PMR_KPAD(0x13C, 0x140)];
    Vector m_140;
    float m_150[PMR_KSPAN(0x150, 0x240) / 4];
    float m_240[4];
    void* GetOrientedCollision();
};
// FUNCTION: PMR 0x00420330 // PSP: Thing_PMR_Kart::GetOrientedCollision()
void* Thing_PMR_Kart_27::GetOrientedCollision()
{
    void* r = 0;
    switch (m_138->m_b8->m_4->m_0->m_type)
    {
    case 0:
    {
        void* size = m_138->m_b8->m_4->m_0->m_size;
        Vector c;
        c = m_140;
        Collisions_Process* s = m_18->m_pCollisions;
        s->BuildOOBOffset(size, GetXform(), &c, m_150);
        m_flags &= ~0x4000;
        r = m_150;
        break;
    }
    case 7:
        r = m_240;
        break;
    }
    return r;
}

class Thing_PMR_Kart_28;
struct S420CA0_Push
{
    int m_0;
    Thing_PMR_Kart_28* m_src;
    u8 pad8[PMR_VIEW_SIZE(0x10, 0x18)];
    __w64 int m_18;
    u8 pad1c[PMR_VIEW_SIZE(0x24, 0x30)];
    Vector_Base m_dir;
    u8 pad50[0x10];
    __w64 int m_60;
    u8 pad64[PMR_SIZEOF_CollisionInfo - PMR_VIEW_SIZE(0x64, 0x88)];
};
#if !defined(_MSC_VER)
static_assert(__builtin_offsetof(S420CA0_Push, m_dir) == PMR_COLLISIONINFO_NORMAL && __builtin_offsetof(S420CA0_Push, m_18) == 0x28
              && __builtin_offsetof(S420CA0_Push, m_60) == 0x80 && sizeof(S420CA0_Push) == PMR_SIZEOF_CollisionInfo, "S420CA0_Push is CollisionLib::CollisionInfo");
#endif
struct S420CA0_Spec { int m_0; float m_4; u8 m_8; u8 pad9[PMR_VIEW_SIZE(3, 0x7)]; __w64 int m_c; };
struct S420CA0_Radii { float m_inner; float m_outer; u8 pad8[0x14]; };
struct S420CA0_Blast { int m_0; S420CA0_Spec* m_4; u8 pad8[PMR_VIEW_SIZE(0x1C, 0x38)]; S420CA0_Radii* m_24; };
class Thing_PMR_Kart_28
{
public:
    PMR_V1(a0) PMR_V1(a1)
    virtual Matrix* GetBody();
    PMR_V1(b00) PMR_V1(b01) PMR_V1(b02) PMR_V1(b03) PMR_V1(b10) PMR_V1(b11)
#if !defined(_MSC_VER)
    virtual ~Thing_PMR_Kart_28();
#endif
    PMR_V1(b12) PMR_V1(b13) PMR_V1(b20) PMR_V1(b21) PMR_V1(b22) PMR_V1(b23) PMR_V1(b30) PMR_V1(b31) PMR_V1(b32) PMR_V1(b33) PMR_V16(c) PMR_V1(d0)
    virtual float GetMass();
    PMR_V4(e) PMR_V4(f) PMR_V1(g0) PMR_V1(g1) PMR_V1(g2)
    virtual void ApplyPush(S420CA0_Push* p, float speed, int strength);
    PMR_V16(h) PMR_V16(i)
#if !defined(_MSC_VER)
    virtual bool IsOfType(u32 id); virtual u32 GetTypeID();
#endif
    PMR_V1(j0)
    virtual void Notify(Thing_PMR_Kart_28* src, int kind, __w64 int arg);
    bool ProcessBlast(S420CA0_Blast* b, const Vector* center, float radius, Thing_PMR_Kart_28* src);
};
// FUNCTION: PMR 0x00420CA0 // PSP: Thing_PMR_Kart::ProcessBlast(Script_Blast*, Vector*, float, Thing_Base*)
bool Thing_PMR_Kart_28::ProcessBlast(S420CA0_Blast* b, const Vector* center, float radius, Thing_PMR_Kart_28* src)
{
    bool r = false;
    if (b->m_4)
    {
        S420CA0_Radii rr;
        rr.m_inner = b->m_24->m_inner;
        rr.m_outer = b->m_24->m_outer;
        S420CA0_Push p;
        memset(&p, 0, sizeof(p));
        Vector pos;
        pos = *(Vector*)GetBody()->m[3];
        float d2 = center->DistanceSquared(pos);
        if (rr.m_outer * rr.m_outer > d2)
        {
            S420CA0_Spec* s = b->m_4;
            if ((float)s->m_0 > 0.0f)
            {
                float f = 1.0f;
                if (rr.m_inner * rr.m_inner < d2)
                    f = (rr.m_outer - sqrtf(d2)) / (rr.m_outer - rr.m_inner);
                float speed = s->m_4 / (1.0f / GetMass());
                p.m_src = src;
                p.m_dir.x = pos.x - center->x;
                p.m_dir.y = pos.y - center->y;
                p.m_dir.z = pos.z - center->z;
                p.m_18 = 0;
                p.m_60 = 0;
                ApplyPush(&p, speed, (int)((float)b->m_4->m_0 * f));
                r = true;
            }
        }
        S420CA0_Spec* s = b->m_4;
        switch (s->m_8)
        {
        case 100: Notify(src, 1, 0); r = true; break;
        case 101: Notify(src, 2, 0); r = true; break;
        case 102: Notify(src, 3, 0); r = true; break;
        case 103: Notify(src, 0, s->m_c); r = true; break;
        case 105: Notify(src, 5, s->m_c); r = true; break;
        case 106: Notify(src, 6, s->m_c); r = true; break;
        }
    }
    return r;
}

struct S42C660_Range { float m_0, m_4, m_8, m_c, m_10, m_14; };
struct S42C660_Vec2 { float x, y; };
class PMRKartCamera_2
{
public:
    u8 pad0[0x54];
    float m_54;
    u32 m_flags;
    u8 pad5c[4];
    union { float m_60; void* m_player; };
    u8 pad64[PMR_VIEW_SIZE(0xC, 0x8)];
    float m_70;
    S42C660_Vec2 m_74;
    S42C660_Range m_7c;
    S42C660_Range m_94;
    u8 m_ac;
    void Activate();
};
#if !defined(_MSC_VER)
static_assert(__builtin_offsetof(PMRKartCamera_2, m_player) == 0x60 && __builtin_offsetof(PMRKartCamera_2, m_70) == 0x70
              && __builtin_offsetof(PMRKartCamera_2, m_ac) == 0xAC, "PMRKartCamera_2 (b2_PMRKartCamera.cpp's class natively)");
#endif
// FUNCTION: PMR 0x0042C660 // PSP: PMRKartCamera::Activate()
void PMRKartCamera_2::Activate()
{
    m_flags |= 3;
    m_54 = 0;
    m_60 = 0;
#if !defined(_MSC_VER)
    m_player = 0;
#endif
    m_74.x = 0;
    m_74.y = 0;
    m_70 = 1.0f;
    S42C660_Range a = { 0, 0, 4.0f, 2.9f, 1.7f, 0.67f };
    m_94 = a;
    S42C660_Range b = { 0, 0, 3.0f, 12.9f, 1.2f, 0.8f };
    m_7c = b;
    m_ac = 0;
}

struct S420980_Hit { u8 pad0[PMR_VIEW_SIZE(0x44, 0x64)]; float m_44; u8 pad48[0x48]; };   // CollisionInfo (m_44: the normal's y)
struct S420980_Point { u32 m_0; u8 pad4[0xC]; Vector m_10; };
struct S420980_Set { u32 m_0; S420980_Point* m_4; };
struct S420980_Cnt { u8 pad0[PMR_VIEW_SIZE(0x10, 0x20)]; u32* m_10; };
struct S420980_Lvl { u8 pad0[PMR_VIEW_SIZE(4, 0x8)]; S420980_Cnt* m_4; };
struct S420980_Clip { u8 pad0[PMR_VIEW_SIZE(0x78, 0xF0)]; int m_78; };
struct S420980_World
{
    u8 pad0[PMR_KSCRIPT(0xBC)];
    S420980_Lvl* m_bc;
    u8 padc0[PMR_KSCRIPT(0xCC) - PMR_KSCRIPT(0xC0)];
    u32 m_cc;
    S420980_Set* m_d0;
    u8 padd4[PMR_KSCRIPT(0xD8) - PMR_KSCRIPT(0xD4)];
    S420980_Clip* m_d8;
};
struct S420980_Mtxs { Matrix* m_0; };
struct S420980_Out { Vector m_0; Matrix* m_10; u16 m_14; bool m_16; u8 m_17; };
class Thing_PMR_Kart_29;
struct S420980_Drv { u8 pad0[PMR_VIEW_SIZE(0x44, 0x68)]; Thing_PMR_Kart_29* m_44; };
struct S420980_Src { u8 pad0[PMR_VIEW_SIZE(0x28, 0x50)]; S420980_Drv* m_28; };
struct S420980_Pair { S420980_Src* m_0; u32 m_4; };
class Thing_PMR_Kart_29
{
public:
    PMR_V1(a0) PMR_V1(a1)
    virtual Matrix* GetXform();
    u8 pad4[PMR_KPAD(0x4, 0x18)];
    ThingManager_Process* m_18;
    u8 pad1c[PMR_KPAD(0x1C, 0x134)];
    u32 m_134;
    S420980_World* m_138;
    u8 pad13c[PMR_KPAD(0x13C, 0x248)];
    S420980_World* m_248;
    u8 pad24c[PMR_KPAD(0x24C, 0x250)];
    Motion m_250;
    u8 pad251[PMR_KPAD(0x251, 0x265)];
    u8 m_265;
    u8 pad266[PMR_KPAD(0x266, 0x268)];
    S420980_Mtxs* volatile m_268;
    u8 pad26c[PMR_KPAD(0x26C, 0x352)];
    u16 m_352;
    u8 pad354[4];
    S420980_Pair m_358[16];
    u8 pad3d8[PMR_KPAD(0x3D8, 0x458)];
    u16 m_458[8];
    u16 m_468;
    u16 m_46a;
    u16 m_46c;
    u8 pad46e[PMR_KPAD(0x46E, 0x5B8)];
    int m_5b8;
    u8 pad5bc[PMR_KPAD(0x5BC, 0x958)];
    int m_958;
    u8 pad95c[PMR_KPAD(0x95C, 0x97A)];
    u8 m_97a;
    u8 pad97b[PMR_KPAD(0x97B, 0xA31)];
    u8 m_a31;
    Matrix* Mtx(u32 id) { if (m_268 && id < m_265) return &m_268->m_0[id]; return 0; }
    bool GetPerchPosition(S420980_Src* src, S420980_Out* out, s16 slot);
};
// FUNCTION: PMR 0x00420980 // PSP: Thing_PMR_Kart::GetPerchPosition(Thing_Base*, PerchData*, short) // STANDIN: volatile m_268 member, volatile ok, volatile coll pointer
bool Thing_PMR_Kart_29::GetPerchPosition(S420980_Src* src, S420980_Out* out, s16 slot)
{
    bool r = false;
    u16 idx = m_468;
    if (slot >= 0)
        idx = slot;
    u32 i = idx;
    if (i < m_138->m_cc)
    {
        bool done = false;
        volatile bool ok;
        u16 k;
        Matrix* m;
        Vector d;
        Vector p;
        S420980_Hit hit;
        float t;
        while (!done)
        {
            S420980_World* g = m_138;
            if (m_458[i] >= g->m_d0[i].m_0)
                break;
            k = m_458[i];
            u32 id = g->m_d0[i].m_4[k].m_0;
            if (!m_268 || id >= *g->m_bc->m_4->m_10)
                done = true;
            else
            {
                ok = true;
                if (!m_a31)
                {
                    m = GetXform();
                    p = *(Vector*)m->m[3];
                    d = *(Vector*)m->m[2];
                    d *= -3.0f;
                    p -= d;
                }
                else
                {
                    t = 1.0f;
                    m = Mtx(id);
                    d.TransformOrientation(g->m_d0[i].m_4[k].m_10, *m);
                    p.x = d.x + m->m[3][0];
                    p.y = d.y + m->m[3][1];
                    p.z = d.z + m->m[3][2];
                    Collisions_Process* volatile c = m_18->m_pCollisions;
                    c->RayHitsTerrain((Vector*)GetXform()->m[3], &p, &t, &hit);
                    if (t == 1.0f)
                        ok = true;
                    else
                    {
                        ok = false;
                        if (hit.m_44 > 0.6f)
                            ok = true;
                    }
                }
                m_458[i]++;
                if (ok)
                {
                    out->m_0 = p;
                    out->m_10 = m;
                    out->m_14 = k;
                    out->m_16 = m_5b8 == 0;
                    if ((m_958 > 0 && m_958 < 500) || m_248 != m_138)
                        out->m_17 = 1;
                    r = true;
                    done = true;
                    if (src && m_352 < 16)
                    {
                        m_358[m_352].m_0 = src;
                        m_358[m_352].m_4 = i;
                        m_352++;
                        if (idx < 8)
                        {
                            if (idx == 3 && !(m_46a & 8) && !(m_46c & 8))
                                m_250.InitAllSlavesNow(this, &m_138->m_d8->m_78, 0x14, 0);
                            if (idx == 4 && !(m_46a & 0x10) && !(m_46c & 0x10))
                                m_97a = 1;
                            u16 bit = (u16)(1 << i);
                            m_46a |= bit;
                            m_46c |= bit;
                        }
                    }
                }
            }
        }
        if (slot == 0 && src->m_28 && src->m_28->m_44 == this)
            m_134 |= 0x80000;
    }
    return r;
}

extern "C" bool FloatsEqual(float a, float b, float eps);
struct S423960_Hit
{
    u8 pad0[PMR_VIEW_SIZE(0x14, 0x20)];   // (CollisionInfo)
    int m_14;
    __w64 int m_18;
    u8 pad1c[PMR_VIEW_SIZE(0x14, 0x20)];
    Vector m_30;
    Vector m_normal;
    u8 pad50[0x40];
    bool Valid() { return m_14 == 0 ? m_18 != 0 : m_18 != -1; }
};
inline bool CollSphere(Collisions_Process* c, const Vector* p, const Vector* d, float r, float* io, S423960_Hit* h) { return c->SphereHitsTerrain(p, d, r, io, h); }
struct S423960_Obj { u8 pad0[PMR_THING_MANAGER]; ThingManager_Process* m_18; };   // (the kart: Thing_Base::m_pThingManager)
class KartPositionExtrapolator
{
public:
    u32 m_0;
    u8 pad4[0xC];
    Vector m_10;
    Vector m_20;
    u8 pad30[0x10];
    S423960_Obj* m_40;
    u8 pad44[PMR_KPE_130 - PMR_KPE_44];
    Vector m_130;
    void Sim(Vector* from, const Vector* d, float t);
    void Get(Vector* pos, Vector* vel, u32 t);
};
PMR_KPE_OFFSET(KartPositionExtrapolator, m_40, PMR_KPE_KART) PMR_KPE_OFFSET(KartPositionExtrapolator, m_130, PMR_KPE_130)
PMR_VIEW_SIZE_CHECK(KartPositionExtrapolator, PMR_SIZEOF_KartPositionExtrapolator)
// FUNCTION: PMR 0x00423960 // PSP: KartPositionExtrapolator::Get(Vector&, Vector&, unsigned int)
void KartPositionExtrapolator::Get(Vector* pos, Vector* vel, u32 t)
{
    vel->w = 1.0f;
    Vector v;
    v = m_20;
    v *= 1000.0f;
    Vector p;
    p = static_cast<Vector&>(pos->Vector_Base::operator=(m_10));
    u32 mask = ~m_40->m_18->GetThingTypeData(0x18721B16)->m_domMask;
    mask &= m_40->m_18->GetDOMMaskDefault(1);
    Vector f;
    f = m_130;
    float dt = (float)(t - m_0) * 0.001f;
    if (dt > 1.0f)
        dt = 1.0f;
    S423960_Hit hit;
    while (dt > 0.06f)
    {
        float step = 0.06f;
        v.ScaleAdd(f, 60000.0f);
        Sim(&p, &v, 0.06f);
        p.ScaleAdd(v, 0.06f);
        m_40->m_18->m_pCollisions->RayHitsTerrainAndObjects(mask, &p, &v, &step, &hit, 8, 0);
        if (hit.Valid())
        {
            Vector n;
            n = hit.m_normal;
            v.Flatten(n);
            f.Flatten(n);
            p = hit.m_30;
        }
        dt -= 0.06f;
    }
    vel->Scale(v, 0.001f);
    Vector d;
    d.Sub(p, m_10);
    u32 i = 0;
    float done = 0;
    do
    {
        float r = 1.0f - done;
        bool c = CollSphere(m_40->m_18->m_pCollisions, pos, &d, 1.0f, &r, &hit);
        pos->ScaleAdd(d, r);
        if (c)
        {
            Vector n;
            n = hit.m_normal;
            pos->ScaleAdd(n, 0.01f);
            vel->Flatten(n);
            d.Flatten(n);
            if (FloatsEqual(n.y, 0, 0.001f) && d.y > 0.0f)
                d.y = 0;
        }
        if (i++ > 6)
            done = 1.0f;
        done = r + done;
    } while (done < 1.0f);
}

PMR_KOFFSET(Thing_PMR_Kart, m_10e0, 0x10E0); PMR_KOFFSET(Thing_PMR_Kart, m_10e4, 0x10E4);
PMR_KOFFSET(Thing_PMR_Kart_Base, m_470, 0x470);
PMR_KOFFSET(Thing_PMR_Kart_2, m_138, 0x138);
PMR_KOFFSET(Thing_PMR_Kart_3, m_135, 0x135); PMR_KOFFSET(Thing_PMR_Kart_3, m_8d8, 0x8D8); PMR_KOFFSET(Thing_PMR_Kart_3, m_978, 0x978);
PMR_KOFFSET(Thing_PMR_Kart_Base_2, m_470, 0x470);
PMR_KOFFSET(Thing_PMR_Kart_5, m_138, 0x138);
PMR_KOFFSET(Thing_PMR_Kart_6, m_navNode, 0x5B0); PMR_KOFFSET(Thing_PMR_Kart_6, m_5b4, 0x5B4);
PMR_KOFFSET(Thing_PMR_Kart_8, m_8fc, 0x8FC); PMR_KOFFSET(Thing_PMR_Kart_8, m_900, 0x900); PMR_KOFFSET(Thing_PMR_Kart_8, m_958, 0x958);
PMR_KOFFSET(Thing_PMR_Kart_9, m_flags, 0x134); PMR_KOFFSET(Thing_PMR_Kart_9, m_8d8, 0x8D8); PMR_KOFFSET(Thing_PMR_Kart_9, m_960, 0x960);
PMR_KOFFSET(Thing_PMR_Kart_10, m_138, 0x138); PMR_KOFFSET(Thing_PMR_Kart_10, m_140, 0x140);
PMR_KOFFSET(Thing_PMR_Kart_11, m_138, 0x138); PMR_KOFFSET(Thing_PMR_Kart_11, m_140, 0x140);
PMR_KOFFSET(Thing_PMR_Kart_12, m_134, 0x134);
PMR_KOFFSET(Thing_PMR_Kart_13, m_138, 0x138);
PMR_KOFFSET(Thing_PMR_Kart_14, m_18, 0x18);
PMR_KOFFSET(Thing_PMR_Kart_15, m_138, 0x138); PMR_KOFFSET(Thing_PMR_Kart_15, m_timers, 0x934); PMR_KOFFSET(Thing_PMR_Kart_15, m_10c0, 0x10C0);
PMR_KOFFSET(Thing_PMR_Kart_Base_3, m_delay, 0x130); PMR_KOFFSET(Thing_PMR_Kart_Base_3, m_next, 0x248); PMR_KOFFSET(Thing_PMR_Kart_Base_3, m_458, 0x458);
PMR_KOFFSET(Thing_PMR_Kart_16, m_138, 0x138); PMR_KOFFSET(Thing_PMR_Kart_16, m_250, 0x250); PMR_KOFFSET(Thing_PMR_Kart_16, m_10e8, 0x10E8);
PMR_KOFFSET(Thing_PMR_Kart_17, m_28, 0x28);
PMR_KOFFSET(Thing_PMR_Kart_Base_4, m_138, 0x138); PMR_KOFFSET(Thing_PMR_Kart_Base_4, m_250, 0x250); PMR_KOFFSET(Thing_PMR_Kart_Base_4, m_468, 0x468);
PMR_KOFFSET(Thing_PMR_Kart_19, m_d0, 0xD0);
PMR_KOFFSET(Thing_PMR_Kart_20, m_138, 0x138);
PMR_KOFFSET(Thing_PMR_Kart_21, m_138, 0x138); PMR_KOFFSET(Thing_PMR_Kart_21, m_91c, 0x91C); PMR_KOFFSET(Thing_PMR_Kart_21, m_96c, 0x96C);
PMR_KOFFSET(Thing_PMR_Kart_22, m_138, 0x138); PMR_KOFFSET(Thing_PMR_Kart_22, m_5b8, 0x5B8); PMR_KOFFSET(Thing_PMR_Kart_22, m_9c4, 0x9C4);
PMR_KOFFSET(Thing_PMR_Kart_23, m_138, 0x138); PMR_KOFFSET(Thing_PMR_Kart_23, m_95c, 0x95C); PMR_KOFFSET(Thing_PMR_Kart_23, m_a24, 0xA24);
PMR_KOFFSET(Thing_PMR_Kart_24, m_134, 0x134); PMR_KOFFSET(Thing_PMR_Kart_24, m_a33, 0xA33); PMR_KOFFSET(Thing_PMR_Kart_24, m_10e8, 0x10E8);
PMR_KOFFSET(Thing_PMR_Kart_Base_5, m_130, 0x130); PMR_KOFFSET(Thing_PMR_Kart_Base_5, m_354, 0x354); PMR_KOFFSET(Thing_PMR_Kart_Base_5, m_470, 0x470);
PMR_KOFFSET(Thing_PMR_Kart_25, m_958, 0x958);
PMR_KOFFSET(Thing_PMR_Kart_26, m_28, 0x28);
PMR_KOFFSET(Thing_PMR_Kart_27, m_138, 0x138); PMR_KOFFSET(Thing_PMR_Kart_27, m_150, 0x150); PMR_KOFFSET(Thing_PMR_Kart_27, m_240, 0x240);
PMR_KOFFSET(Thing_PMR_Kart_29, m_134, 0x134); PMR_KOFFSET(Thing_PMR_Kart_29, m_458, 0x458); PMR_KOFFSET(Thing_PMR_Kart_29, m_a31, 0xA31);
