#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/VSlots.h"
#include "pmr/Memory.h"
#define PMR_ARRAYTEMPLATE_FILE "..\\..\\..\\..\\BSLibs\\Engine\\Utilities/ArrayTemplate.h"
#include "pmr/Array.h"
#include "pmr/Color.h"
#include "pmr/Vector.h"
#include "pmr/Matrix.h"
#include "pmr/Sphere.h"
#include "pmr/Plane.h"
#include "pmr/Process_Base.h"
#include "pmr/TimeHandler.h"
#include "pmr/math_util.h"
#include <string.h>
#include "pmr/Singleton.h"
#include "pmr/GFX_Base.h"
#include "pmr/NetStateManager.h"
#include "pmr/NetworkProcessView.h"
#include "PMR/agents/w8_network_process.h"   // Network_Process_Game (the manager's m_network)

class Plane;

#define PMR_V1(n) virtual void n();
#define PMR_V4(n) PMR_V1(n##0) PMR_V1(n##1) PMR_V1(n##2) PMR_V1(n##3)
#define PMR_V16(n) PMR_V4(n##0) PMR_V4(n##1) PMR_V4(n##2) PMR_V4(n##3)
#define PMR_V64(n) PMR_V16(n##0) PMR_V16(n##1) PMR_V16(n##2) PMR_V16(n##3)

class KartWindow
{
public:
    u8 pad0[0x3C];
    int m_3c;
    int m_40;
    int m_44;
    void Set(int a, int b, int c);
    void GetBrakeSlide(int* a, int* b, int* c);
};

// FUNCTION: PMR 0x00432680
void KartWindow::Set(int a, int b, int c)
{
    m_3c = a;
    m_40 = b;
    m_44 = c;
}

// FUNCTION: PMR 0x004326A0 // PSP: KartWindow::GetBrakeSlide(float*, float*, float*)
void KartWindow::GetBrakeSlide(int* a, int* b, int* c)
{
    *a = m_3c;
    *b = m_40;
    *c = m_44;
}

class C435AD0
{
public:
    u8 m_0;
    int m_4;
    int m_8;
    int m_c;
    int m_10;
    C435AD0();
};

// FUNCTION: PMR 0x00435AD0
C435AD0::C435AD0()
{
    m_0 = 0;
    m_4 = -1;
    m_8 = 0;
    m_c = 0;
    m_10 = 0;
}

class C435E30
{
public:
    u8 m_0;
    int m_4;
    int m_8;
    int m_c;
    C435E30();
};

// FUNCTION: PMR 0x00435E30
C435E30::C435E30()
{
    m_0 = 0;
    m_4 = -1;
    m_8 = 0;
    m_c = 0;
}

class C436420
{
public:
    u8 pad0[PMR_ACTMGR_PAUSED];   // (ActionManager_Process: SetPaused)
    u8 m_40;
    void Set40(u8 v);
};

// FUNCTION: PMR 0x00436420
void C436420::Set40(u8 v)
{
    m_40 = v;
}

class Thing_Base
{
public:
    PMR_V1(V0)
    PMR_V1(V1)
    virtual void* GetDefault();
    PMR_V1(V3)
    PMR_V1(a000) PMR_V1(a001) PMR_V1(a002) PMR_V1(a003) PMR_V1(a010)
#if !defined(_MSC_VER)
    virtual ~Thing_Base();
#endif
    PMR_V1(a011) PMR_V1(a012) PMR_V1(a013) PMR_V1(a020) PMR_V1(a021) PMR_V1(a022) PMR_V1(a023) PMR_V1(a030) PMR_V1(a031) PMR_V1(a032) PMR_V1(a033) PMR_V1(a100) PMR_V1(a101) PMR_V1(a102) PMR_V1(a103) PMR_V1(a110) PMR_V1(a111) PMR_V1(a112) PMR_V1(a113) PMR_V1(a120) PMR_V1(a121) PMR_V1(a122) PMR_V1(a123) PMR_V1(a130) PMR_V1(a131) PMR_V1(a132) PMR_V1(a133) PMR_V1(a200) PMR_V1(a201) PMR_V1(a202) PMR_V1(a203) PMR_V1(a210) PMR_V1(a211) PMR_V1(a212) PMR_V1(a213) PMR_V1(a220) PMR_V1(a221) PMR_V1(a222) PMR_V1(a223) PMR_V1(a230) PMR_V1(a231) PMR_V1(a232) PMR_V1(a233) PMR_V1(a300) PMR_V1(a301) PMR_V1(a302) PMR_V1(a303) PMR_V1(a310) PMR_V1(a311) PMR_V1(a312) PMR_V1(a313) PMR_V1(a320) PMR_V1(a321) PMR_V1(a322) PMR_V1(a323) PMR_V1(a330) PMR_V1(a331) PMR_V1(a332) PMR_V1(a333)
    PMR_V4(b)
    PMR_V4(c)
    u8 pad0[PMR_VIEW_SIZE(0x30 - 4, 0x54)];
    u32 m_flags;
    bool TestFlag(int bit) { return (m_flags >> bit) & 1; }
    u8 pad1[PMR_VIEW_SIZE(0xE0 - 0x34, 0xC0)];
    u32 m_e0;
    void* GetData();
    void Release();
    Thing_Base* GetSource();
    void Move(char first);
};

// FUNCTION: PMR 0x0043D4C0
void* Thing_Base::GetData()
{
    if (TestFlag(2))
        return &m_e0;
    return GetDefault();
}

class C46B910 { public: void Refresh(); };
class C433920_Obj
{
public:
    u8 pad0[PMR_NETPROC_MATCHMAKER];
    C46B910 m_44;
    u8 pad1[PMR_MATCHMAKER_ACTIVE - 1];
    __w64 int m_54;
    C46B910* Get() { return m_54 ? &m_44 : 0; }
};

// FUNCTION: PMR 0x00433920 // PSP: NetStateManager::OpRefreshGroups()
void NetStateManager::OpRefreshGroups()
{
    ((C433920_Obj*)m_network)->Get()->Refresh();
}

#if !defined(_MSC_VER)
#define StrCopy_0047DAB0 strlcpy
#endif
void StrCopy_0047DAB0(char* dst, const char* src, int size);
class C435AF0
{
public:
    u8 pad0[3];
    char m_name[0x80];
    u8 m_83;
    void SetFlag2(bool on);
    void SetName(const char* s);
};

// FUNCTION: PMR 0x00435E90
void C435AF0::SetName(const char* s)
{
    StrCopy_0047DAB0(m_name, s, sizeof(m_name));
    m_83 |= 8;
}

// FUNCTION: PMR 0x00435AF0
void C435AF0::SetFlag2(bool on)
{
    if (on)
        m_83 |= 2;
    else
        m_83 &= ~2;
}

struct S4363A0_Action { u8 data[PMR_SIZEOF_ActionEntry]; };
struct S437440_Ctx;
struct S437440_Node;
struct S437800_Node;
struct S437800_Filter;
struct S437800_Ident;
class ProcessManager;
class TACScript_A_SetSpawnLimit;
class TACScript_A_ChangeTile;
class TACScript_A_ChangeMode;
class WGX_TileBase;
class ActionManager_Process : public Process_Base
{
public:
    ActionManager_Process();
    virtual ~ActionManager_Process();
    virtual void ProcessAdded(ProcessManager* mgr, Process_Base* p);
    virtual void Heartbeat(ProcessManager* mgr);
    virtual bool Shutdown(ProcessManager* mgr);
    virtual bool Startup(ProcessManager* mgr);
    virtual void ProcessRemoved(ProcessManager* mgr, Process_Base* p);
    virtual void SetSpawnLimit_Internal(TACScript_A_SetSpawnLimit* script, WGX_TileBase* tile) {}
    virtual void ChangeTile_Internal(TACScript_A_ChangeTile* script, WGX_TileBase* tile) {}
    virtual void ChangeMode_Internal_ModeOn(TACScript_A_ChangeMode* script, WGX_TileBase* tile) {}
    virtual void SetTarget_Internal(TACScript_A_ChangeTile* script, WGX_TileBase* tile) {}
    virtual void ChangeMode(TACScript_A_ChangeMode* script, WGX_TileBase* tile);
    void ClearActions();
    u8 pad1c[PMR_ACTMGR_COUNT - PMR_VIEW_SIZE(0x1C, 0x1D)];
    int m_count;
    S4363A0_Action* m_actions;
#if defined(__LP64__) || defined(_WIN64)
    u8 m_end[PMR_SIZEOF_ActionManager_Process - PMR_ACTMGR_ENTRIES - sizeof(void*)];
#endif
    void PlayerControls(S437440_Ctx* ctx, S437440_Node* node);
    void GetPlayerTileInfo(__w64 unsigned int msg, void** obj, __w64 unsigned int* key);
    S437800_Node* GetSelectedTACTile(S437800_Filter* f, __w64 unsigned int* iter, __w64 int filter);
    bool DoesTileMatchSelectedTACTile(S437800_Ident* id, S437800_Filter* f);
};

// FUNCTION: PMR 0x00438E20 sym=??_GActionManager_Process@@UAEPAXI@Z
// FUNCTION: PMR 0x004362A0 // PSP: ActionManager_Process::ActionManager_Process()
ActionManager_Process::ActionManager_Process() : Process_Base(0x17E9FFC2, "ActionMgr")
{
    m_actions = 0;
}

// FUNCTION: PMR 0x00437780
ActionManager_Process::~ActionManager_Process()
{
    if (m_actions) {
        operator delete[](m_actions);
        m_actions = 0;
    }
}

// FUNCTION: PMR 0x004363A0
void ActionManager_Process::ClearActions()
{
    memset(m_actions, 0, m_count * sizeof(S4363A0_Action));
}

struct S436A90_Link { u8 pad0[PMR_VIEW_SIZE(0xBC, 0xE0)]; __w64 int m_bc; };   // ThingManager_Process (m_pPlayers)
class C436A90
{
public:
    PMR_V1(v0) PMR_VDTOR_2ND PMR_V1(v1) PMR_V1(v2) PMR_V1(v3)
    PMR_V4(w)
    PMR_V4(x)
    virtual void Notify(__w64 int a, __w64 int b);
    u8 pad0[PMR_ACTMGR_20 - sizeof(void*)];
    S436A90_Link* m_20;
    int m_24;
    void MaybeNotify(__w64 int a, __w64 int b);
};

// FUNCTION: PMR 0x00436A90
void C436A90::MaybeNotify(__w64 int a, __w64 int b)
{
    if (m_20 && m_20->m_bc && m_24)
        Notify(a, b);
}

struct S4374B0_Target { int m_0; int m_4; u8 m_8; };
struct S4374B0_Event { S4374B0_Target* target; int state; };
class C4374B0 { public: void OnEvent(S4374B0_Event* e, __w64 int unused); };

// FUNCTION: PMR 0x004374B0
void C4374B0::OnEvent(S4374B0_Event* e, __w64 int unused)
{
    if (e->target) {
        switch (e->state) {
        case 2:
            e->target->m_0 = 2;
            e->target->m_8 = 1;
            break;
        }
    }
}

#if defined(_MSC_VER)
typedef int SbPtr43D7D0;
typedef int SbTime43D7D0;
#else
typedef void* SbPtr43D7D0;
typedef float SbTime43D7D0;
#endif
float Fn_004A9F80(SbPtr43D7D0 a, SbPtr43D7D0 b, SbPtr43D7D0 c, SbPtr43D7D0 d, SbTime43D7D0 e, SbPtr43D7D0 f);   // OBoxHitsOBox
class C43D7D0 { public: float Forward(SbPtr43D7D0 a, SbPtr43D7D0 b, SbPtr43D7D0 c, SbPtr43D7D0 d, SbTime43D7D0 e, SbPtr43D7D0 f); };   // Collisions_Process::SweepBoxes

// FUNCTION: PMR 0x0043D7D0
float C43D7D0::Forward(SbPtr43D7D0 a, SbPtr43D7D0 b, SbPtr43D7D0 c, SbPtr43D7D0 d, SbTime43D7D0 e, SbPtr43D7D0 f)
{
    return Fn_004A9F80(a, b, c, d, e, f);
}

namespace CollisionLib { class CollisionActor_Base; }
// FUNCTION: PMR 0x00432490 sym=??1?$Array@PAVCollisionActor_Base@CollisionLib@@@@UAE@XZ
template Array<CollisionLib::CollisionActor_Base*>::~Array();

struct C433AF0_Pad14 { u8 pad[PMR_VIEW_SIZE(0x14, 0x28)]; };
struct C433AF0_B14 { int m_0; };
class C433AF0_Member : public C433AF0_Pad14, public C433AF0_B14 {};
class C433AF0
{
public:
    u8 pad0[PMR_VIEW_SIZE(0x28, 0x50)];
    C433AF0_Member m_28;
    u8 pad1[PMR_VIEW_SIZE(0xB0 - 0x40, 0x150 - 0x7C)];
    int m_mode;
    C433AF0_B14* m_b4;
    u8 pad2[PMR_VIEW_SIZE(0x510 - 0xB8, 0x5C8 - 0x160)];
    int m_510;
    u8 pad3[PMR_VIEW_SIZE(0x53C - 0x514, 0x5F4 - 0x5CC)];
    u8 m_53c;
    u8 pad4[3];
    int m_540;
    C433AF0_Member* GetMember() { return &m_28; }
    void Enter3();
};

// FUNCTION: PMR 0x00433AF0
void C433AF0::Enter3()
{
    m_540 = m_510;
    m_53c = 1;
    m_mode = 3;
    m_b4 = GetMember();
}

namespace CollisionLib { struct CollisionPair; struct CollisionTriPair; }
extern CollisionLib::CollisionPair* m_pCollisionPairCache;
extern int m_iMaxCollisionPairs;
extern CollisionLib::CollisionTriPair* m_pCollisionTriPairCache;
extern int m_iMaxCollisionTriPairs;

// FUNCTION: PMR 0x0043D550
void FreeBuffers_0043D550()
{
    if (((void*&)m_pCollisionTriPairCache)) {
        operator delete[](((void*&)m_pCollisionTriPairCache));
        ((void*&)m_pCollisionTriPairCache) = 0;
    }
    if (((void*&)m_pCollisionPairCache)) {
        operator delete[](((void*&)m_pCollisionPairCache));
        ((void*&)m_pCollisionPairCache) = 0;
    }
}

class C43D480 : public Vector
{
public:
    C43D480& Set(const Vector& a, const Vector& b, float angle, float offset);
};
// FUNCTION: PMR 0x0043D480
C43D480& C43D480::Set(const Vector& a, const Vector& b, float angle, float offset)
{
    Scale(b, angle * 0.5f);
    w = Magnitude() + offset;
    *this += a;
    return *this;
}

#if defined(_MSC_VER)
struct C43D680_Obj { u8 pad[0x80]; float m_80; };
#else
struct C43D680_Obj { u8 pad[PMR_COLLISIONINFO_TIME]; float m_80; };
#endif
#if defined(_MSC_VER)
typedef int C43D850_Radius;
#else
typedef float C43D850_Radius;
#endif
class C43D680_Src { public: virtual void V0(); virtual void V1(); virtual void V2(); virtual int GetId(); };
class C43D680_Finder { public: bool RayCollides(const Vector* a, const Vector* b, C43D680_Obj* obj, int d, int id); };
struct S43E240_Out;
struct BoundingBox;
class Collisions_Process
{
public:
    u8 pad0[PMR_VIEW_SIZE(0x1C, 0x20)];   // Process_Base
    C43D680_Src m_1c;
    u8 pad20[PMR_VIEW_SIZE(0x40 - 0x20, 0x50 - 0x28)];
    C43D680_Finder m_40;
    bool RayHitsTerrain(const Vector* a, const Vector* b, float* out, C43D680_Obj* obj);
    void RaySphereTest(const Vector* a, const Vector* b, const Vector* c, float w, float* d, void* e);
    float SphereBoxTest(const Vector* a, const Vector* b, float w, void* box, float def, void* e);
    float SphereHitsSphere(const Vector* from, C43D850_Radius fromW, const Vector* b, const Vector* to, C43D850_Radius toW, const Vector* d, float def, void* e);
    void BuildOOBOffset(const BoundingBox* a, const Matrix* rot, const Vector* pos, S43E240_Out* out);
    static void CollisionPairCache_Clear();
    static void CollisionTriCache_Clear();
};
// FUNCTION: PMR 0x0043D680 // PSP: Collisions_Process::RayHitsTerrain(Vector*, Vector*, float*, CollisionLib::CollisionInfo*)
bool Collisions_Process::RayHitsTerrain(const Vector* a, const Vector* b, float* out, C43D680_Obj* obj)
{
    bool found = m_40.RayCollides(a, b, obj, 0, PMR_COLLPART_SLOT3(m_1c, GetId));
    if (found && obj)
        *out = obj->m_80;
    return found;
}

void Ray_Vs_Sphere(const Vector* a, const Vector* b, float* c, Vector* v, void* d);
// FUNCTION: PMR 0x0043D8E0 // PSP: Collisions_Process::RaySphereTest(const Vector*, const Vector*, const Vector*, float, float*, CollisionLib::CollisionInfo*)
void Collisions_Process::RaySphereTest(const Vector* a, const Vector* b, const Vector* c, float w, float* d, void* e)
{
    Vector v;
    v = *c;
    *(int*)&v.w = *(int*)&w;   // the radius copied as an int
    Ray_Vs_Sphere(a, b, d, &v, e);
}

struct C433B30_Pad10 { u8 pad[PMR_VIEW_SIZE(0x10, 0x20)]; };
struct C433B30_Iface { int m_0; };
class C433B30_Sub : public C433B30_Pad10, public C433B30_Iface {};
class C433B30_Mgr { public: u8 pad[PMR_NETPROC_SESSION]; __w64 int m_40; void F45A7D0(); };   // Network_Process_Game (m_40 the session)
class C433B30
{
public:
    u8 pad0[PMR_VIEW_SIZE(0x14, 0x28)];
    C433B30_Sub m_14;
    u8 pad18[PMR_VIEW_SIZE(0x8C - 0x28, 0x108 - 0x4C)];
    C433B30_Mgr* m_8c;
    u8 pad90[PMR_VIEW_SIZE(0xB0 - 0x90, 0x150 - 0x110)];
    int m_b0;
    C433B30_Iface* m_b4;
    u8 padb8[PMR_VIEW_SIZE(0x53C - 0xB8, 0x5F4 - 0x160)];
    u8 m_53c;
    C433B30_Sub* GetSub() { return &m_14; }
    void Reset();
};
// FUNCTION: PMR 0x00433B30
void C433B30::Reset()
{
    if (m_8c->m_40)
        m_8c->F45A7D0();
    m_53c = 0;
    m_b0 = 2;
    m_b4 = GetSub();
}

struct S43E450_Rec { u8 pad[0x20]; int m_20; int m_24; int m_28; u8 pad2c[4]; };
// FUNCTION: PMR 0x0043E450 // PSP: Collisions_Process::CollisionPairCache_Clear()
void Collisions_Process::CollisionPairCache_Clear()
{
    for (u32 i = 0; i < ((u32&)m_iMaxCollisionPairs); i++)
    {
        ((S43E450_Rec*&)m_pCollisionPairCache)[i].m_24 = 0;
        ((S43E450_Rec*&)m_pCollisionPairCache)[i].m_20 = 0;
        ((S43E450_Rec*&)m_pCollisionPairCache)[i].m_28 = 99999;
    }
}
// FUNCTION: PMR 0x0043E4A0 // PSP: Collisions_Process::CollisionTriCache_Clear()
void Collisions_Process::CollisionTriCache_Clear()
{
    for (u32 i = 0; i < ((u32&)m_iMaxCollisionTriPairs); i++)
    {
        ((S43E450_Rec*&)m_pCollisionTriPairCache)[i].m_24 = 0;
        ((S43E450_Rec*&)m_pCollisionTriPairCache)[i].m_20 = 0;
        ((S43E450_Rec*&)m_pCollisionTriPairCache)[i].m_28 = 99999;
    }
}

void Sphere_Vs_BoundingBox(Vector* v, const Vector* b, void* box, float* out, void* e);
// FUNCTION: PMR 0x0043D800 // PSP: Collisions_Process::SphereBoxTest(Vector*, Vector*, float, BoundingBox*, float, CollisionLib::CollisionInfo*)
float Collisions_Process::SphereBoxTest(const Vector* a, const Vector* b, float w, void* box, float def, void* e)
{
    Vector v;
    v = *a;
    *(int*)&v.w = *(int*)&w;   // the radius copied as an int
    Sphere_Vs_BoundingBox(&v, b, box, &def, e);
    return def;
}

struct C43D6C0_Obj { u8 pad[PMR_VIEW_SIZE(0x80, 0xA0)]; float m_80; };
class C43D6C0_Src { public: virtual void V0(); virtual void V1(); virtual void V2(); virtual int GetId(); };
class C43D6C0_Finder { public: bool RayCollides(const Vector* a, const Vector* b, float len, C43D6C0_Obj* obj, int d, int id); };
class Collisions_Process_4
{
public:
    u8 pad0[PMR_VIEW_SIZE(0x1C, 0x20)];
    C43D6C0_Src m_1c;
    u8 pad20[PMR_VIEW_SIZE(0x40 - 0x20, 0x50 - 0x28)];
    C43D6C0_Finder m_40;
    bool RayHitsTerrain_Aux3(const Vector* a, const Vector* b, float* io, C43D6C0_Obj* obj);
};
// FUNCTION: PMR 0x0043D6C0 // PSP: Collisions_Process::RayHitsTerrain_Aux3(const Vector*, const Vector*, float*, CollisionLib::CollisionInfo*)
bool Collisions_Process_4::RayHitsTerrain_Aux3(const Vector* a, const Vector* b, float* io, C43D6C0_Obj* obj)
{
    bool found = m_40.RayCollides(a, b, *io, obj, 0, PMR_COLLPART_SLOT3(m_1c, GetId));
    if (found && obj)
        *io = obj->m_80;
    return found;
}

class C433360_Query { public: int GetCodeVariable(int code, int a, int b, int c, int d); };
class C433360
{
public:
    u8 pad0[PMR_VIEW_SIZE(0xA8, 0x140)];
    C433360_Query* m_a8;
    u32 GetMask();
};
// FUNCTION: PMR 0x00433360
u32 C433360::GetMask()
{
    u32 mask = 0;
    for (int i = 0; i < 16; i++)
        if (m_a8->GetCodeVariable(0x82E, i + 1, 0, 0, 0) != 1)
            mask |= 1 << i;
    return mask;
}

struct S4374E0_Target { u8 pad0[0xC]; int m_c; u8 pad10[0x30]; int m_40; u8 pad44[0x28]; int m_6c; };
struct S4374E0_Msg { S4374E0_Target* m_target; u8 m_type; u8 pad5[3]; int m_8; };
class C4374E0
{
public:
    PMR_V1(a0) PMR_VDTOR_2ND PMR_V1(a1) PMR_V1(a2) PMR_V1(a3) PMR_V4(b) virtual void c0(); virtual void c1(); virtual void c2();
    virtual void OnMessage(S4374E0_Msg* m, __w64 int arg);
    void Handle(S4374E0_Msg* m, __w64 int arg);
};
// FUNCTION: PMR 0x004374E0
void C4374E0::Handle(S4374E0_Msg* m, __w64 int arg)
{
    switch (m->m_type)
    {
    case 2:
        m->m_target->m_c = m->m_8;
        break;
    case 3:
        m->m_target->m_40 = m->m_8;
        break;
    case 4:
        m->m_target->m_6c = m->m_8;
        break;
    default:
        OnMessage(m, arg);
        break;
    }
}

// FUNCTION: PMR 0x004338D0 // PSP: NetStateManager::OpStopPlatform()
void NetStateManager::OpStopPlatform()
{
    m_88 = 0;
    OpLeaveGroup();
    if (m_network->m_engine)
        m_network->StopEngine();
    if (m_network->m_platform)
        m_network->StopPlatform();
    m_stateID = 0;
    m_state = &static_cast<NetState&>(static_cast<NetDisabledState&>(*this));
}

void* operator new(size_t size, const char* file, int line);
struct S4377B0_Action { u8 data[PMR_SIZEOF_ActionEntry]; };
class C4377B0
{
public:
    u8 pad0[PMR_ACTMGR_COUNT];
    int m_count;
    S4377B0_Action* m_actions;
    bool Allocate(int count);
};
// FUNCTION: PMR 0x004377B0
bool C4377B0::Allocate(int count)
{
    bool r = false;
    if (m_actions)
    {
        delete m_actions;
        m_actions = 0;
    }
    m_actions = (S4377B0_Action*)operator new(count * sizeof(S4377B0_Action),
        "C:\\Projects_PMR\\BSLibs\\Engine\\Processes\\ActionManager_Process.cpp", 91);
    if (m_actions)
    {
        m_count = count;
        r = true;
    }
    return r;
}

struct S43D780_Query { int m_type; const void* m_key; u8 m_flag; };
struct C43D780_Obj { u8 pad[PMR_COLLISIONINFO_TIME]; int m_80; };
#if defined(_MSC_VER)
typedef int C43D780_Time;
#else
typedef float C43D780_Time;
#endif
class C43D780_Finder { public: bool ActorCollidesWithGrid(S43D780_Query* q, const Vector* b, C43D780_Time cur, C43D780_Obj* obj); };
class Collisions_Process_5
{
public:
    u8 pad0[PMR_VIEW_SIZE(0x5C, 0x70)];   // m_collisionManager.m_grid
    C43D780_Finder m_5c;
    bool OBoxHitsTerrain(const void* key, const Vector* b, float* io, C43D780_Obj* obj);
};
// FUNCTION: PMR 0x0043D780 // PSP: Collisions_Process::OBoxHitsTerrain(CollisionLib::OBox*, const Vector*, float*, CollisionLib::CollisionInfo*)
bool Collisions_Process_5::OBoxHitsTerrain(const void* key, const Vector* b, float* io, C43D780_Obj* obj)
{
    S43D780_Query q;
    q.m_key = key;
    q.m_type = 2;
    q.m_flag = 0;
    bool found = m_5c.ActorCollidesWithGrid(&q, b, *(C43D780_Time*)io, obj);
    if (found && obj)
        *(int*)io = obj->m_80;
    return found;
}

class C4342E0_Sub
{
public:
    int Pick(int cur, int a, int b);
    void UpdateMemberCounts();
    u8 pad[0x425];
    u8 m_425;
};
struct S4342E0_Item { u8 m_0; u8 m_1; u8 pad2[0x82]; u8 m_84; u8 pad85[0x80]; u8 m_105; };
class C4342E0
{
public:
    u8 pad0[PMR_VIEW_SIZE(0xD4, 0x18C)];
    C4342E0_Sub m_d4;
    int Select(S4342E0_Item* item, int a, int b);
};
// FUNCTION: PMR 0x004342E0
int C4342E0::Select(S4342E0_Item* item, int a, int b)
{
    int r = -1;
    if (!(item->m_105 & 2))
    {
        C4342E0_Sub* sub = &m_d4;
        r = sub->Pick(item->m_84, a, b);
        if (r != -1)
            item->m_84 = (u8)r;
        item->m_1 = 1;
        sub->UpdateMemberCounts();
        sub->m_425 = 1;
    }
    return r;
}

void Sphere_Vs_Sphere(Vector* from, const Vector* b, Vector* to, const Vector* d, float* out, void* e);

// FUNCTION: PMR 0x0043D850 // PSP: Collisions_Process::SphereHitsSphere(Vector*, float, Vector*, Vector*, float, Vector*, float, CollisionLib::CollisionInfo*)
float Collisions_Process::SphereHitsSphere(const Vector* from, C43D850_Radius fromW, const Vector* b, const Vector* to, C43D850_Radius toW, const Vector* d, float def, void* e)
{
    Vector vt;
    vt = *to;
    *(C43D850_Radius*)&vt.w = toW;
    Vector vf;
    vf = *from;
    *(C43D850_Radius*)&vf.w = fromW;
    Sphere_Vs_Sphere(&vf, b, &vt, d, &def, e);
    return def;
}

class C435B70_Stream
{
public:
    virtual void V0(); PMR_VDTOR_2ND
    virtual void Bytes(__w64 int ctx, u8* p, int n);
    virtual void V2(); virtual void V3(); virtual void V4(); virtual void V5(); virtual void V6();
    virtual void Byte(__w64 int ctx, u8* p);
};
class C435B70
{
public:
    u8 m_0;
    u8 m_1;
    u8 m_2;
    u8 m_name[0x80];
    u8 m_flags;
    void Serialize(__w64 int ctx, C435B70_Stream* s);
};
// FUNCTION: PMR 0x00435B70
void C435B70::Serialize(__w64 int ctx, C435B70_Stream* s)
{
    s->Byte(ctx, &m_0);
    s->Byte(ctx, &m_1);
    s->Byte(ctx, &m_2);
    s->Byte(ctx, &m_flags);
    if (m_flags & 8)
        s->Bytes(ctx, m_name, 0x80);
}

class C433800_Obj { public: ~C433800_Obj(); };
class C433800_Link;
class C433800_Owner { public: virtual void V0(); PMR_VDTOR_2ND virtual void Release(C433800_Link* l); };
class C433800_Link
{
public:
    int m_0;
    C433800_Owner* m_owner;
    int m_8;
    void Detach()
    {
        if (m_owner)
            m_owner->Release(this);
        m_owner = 0;
        m_8 = 0;
    }
};
class C433800_Iface { public: virtual void V0(); virtual void V1(); virtual void Stop(); };
class C433800
{
public:
    u8 pad0[0x84];
    C433800_Obj* m_84;
    u8 pad88[0x90 - 0x88];
    C433800_Iface m_90;
    u8 pad94[0x9C - 0x94];
    C433800_Link m_9c;
    u8 pada8[0xD1 - 0xA8];
    u8 m_d1;
    u8 padd2[2];
    u8 m_d4;
    void Shutdown();
};
// FUNCTION: PMR 0x00433800
void C433800::Shutdown()
{
    if (m_d1)
        m_d4 = 0;
    delete m_84;
    m_9c.Detach();
    m_90.Stop();
}

class C435B10_Stream
{
public:
    PMR_V1(a0) PMR_VDTOR_2ND PMR_V1(a1) PMR_V1(a2) PMR_V1(a3) PMR_V4(b) virtual void c0();
    virtual void WriteBytes(u8* p, __w64 int ctx, __w64 int n);
    virtual void c2(); virtual void c3(); virtual void c4(); virtual void c5(); virtual void c6();
    virtual void WriteByte(u8 v, __w64 int ctx);
};
class C435B10
{
public:
    u8 m_0;
    u8 m_1;
    u8 m_2;
    u8 m_name[0x80];
    u8 m_flags;
    void Write(__w64 int ctx, __w64 int n, C435B10_Stream* s);
};
// FUNCTION: PMR 0x00435B10
void C435B10::Write(__w64 int ctx, __w64 int n, C435B10_Stream* s)
{
    s->WriteByte(m_0, ctx);
    s->WriteByte(m_1, ctx);
    s->WriteByte(m_2, ctx);
    s->WriteByte(m_flags, ctx);
    if (m_flags & 8)
        s->WriteBytes(m_name, ctx, n);
}

typedef NetGroupMember S432DA0_Entry;
// FUNCTION: PMR 0x00432DA0
void NetGroup::Reset()
{
    m_0 = 0;
    m_4 = 0;
    m_8 = -1;
    m_c = 0;
    m_entries[0].m_0 = 0;
    m_entries[0].m_1 = 0;
    m_entries[1].m_0 = 0;
    m_entries[1].m_1 = 0;
    m_entries[2].m_0 = 0;
    m_entries[2].m_1 = 0;
    m_entries[3].m_0 = 0;
    m_entries[3].m_1 = 0;
    m_425 = 0;
    m_428 = 0;
    m_42c = 0;
    m_430 = 0;
    m_434 = 0;
    m_438 = 0;
}

struct S43E240_Out { u8 pad[0xA0]; const float* m_a0; const float* m_a4; const float* m_a8; };
extern "C" void BuildOOB_(Collisions_Process* self, const BoundingBox* a, Matrix* m, S43E240_Out* out);
// FUNCTION: PMR 0x0043E240 // PSP: Collisions_Process::BuildOOBOffset(const BoundingBox&, const Matrix&, Vector&, CollisionLib::OBox&)
void Collisions_Process::BuildOOBOffset(const BoundingBox* a, const Matrix* rot, const Vector* pos, S43E240_Out* out)
{
    Matrix m;
    m = *rot;
    ((Vector*)m.m[3])->Transform(*pos, *rot);
    BuildOOB_(this, a, &m, out);
    out->m_a0 = rot->m[2];
    out->m_a4 = rot->m[0];
    out->m_a8 = rot->m[1];
}

struct C433860_Mgr { u8 pad[PMR_NETPROC_ENGINE]; __w64 int m_38; u8 pad3c[PMR_NETPROC_SHUTDOWN - PMR_NETPROC_ENGINE - sizeof(__w64 int)]; int m_e4c; };   // the network process (m_network)
// FUNCTION: PMR 0x00433860
void NetStateManager::Next()
{
    m_88 = 0;
    if (((C433860_Mgr*)m_network)->m_38)
    {
        m_stateID = 1;
        m_state = &static_cast<NetState&>(static_cast<NetReadyState&>(*this));
    }
    else
    {
        OpStopPlatform();
        if (!((C433860_Mgr*)m_network)->m_e4c)
            ((C433860_Mgr*)m_network)->m_e4c = 1;
    }
}

struct S437440_Node;
struct S437440_Group { u8 pad[PMR_VIEW_SIZE(0xC, 0x18)]; S437440_Node* m_c; void DetachThing(); void AttachThing(struct S437440_Owner* o); };
struct S437440_Owner { u8 pad[PMR_VIEW_SIZE(0x28, 0x50)]; S437440_Group* m_28; };
struct S437440_Node { u8 pad[8]; S437440_Owner* m_8; };
struct S437440_Ref { u8 pad[8]; S437440_Node** m_8; };
struct S437440_Ctx { int m_0; S437440_Ref* m_4; };
// FUNCTION: PMR 0x00437440 // PSP: ActionManager_Process::PlayerControls(TACScript_A_PlayerControls*, WGX_TileBase*)
void ActionManager_Process::PlayerControls(S437440_Ctx* ctx, S437440_Node* node)
{
    if (node && ctx->m_4 && ctx->m_4->m_8 && *ctx->m_4->m_8)
    {
        S437440_Owner* from = node->m_8;
        S437440_Owner* to = (*ctx->m_4->m_8)->m_8;
        if (from != to && from && to && !to->m_28)
        {
            S437440_Group* g = from->m_28;
            if (g)
            {
                g->DetachThing();
                g->AttachThing(to);
                g->m_c = *ctx->m_4->m_8;
            }
        }
    }
}

struct C43D710_Obj { u8 pad[PMR_VIEW_SIZE(0x80, 0xA0)]; float m_80; };
class C43D710_Src { public: virtual void V0(); virtual void V1(); virtual void V2(); virtual int GetId(); };
class C43D710_Finder { public: bool SphereCollides(Vector* v, const Vector* b, float len, C43D710_Obj* obj, int d, int id); };
class Collisions_Process_8
{
public:
    u8 pad0[PMR_VIEW_SIZE(0x1C, 0x20)];
    C43D710_Src m_1c;
    u8 pad20[PMR_VIEW_SIZE(0x40 - 0x20, 0x50 - 0x28)];
    C43D710_Finder m_40;
    bool SphereHitsTerrain(const Vector* a, const Vector* b, float w, float* io, C43D710_Obj* obj);
};
// FUNCTION: PMR 0x0043D710 // PSP: Collisions_Process::SphereHitsTerrain(const Vector*, const Vector*, float, float*, CollisionLib::CollisionInfo*)
bool Collisions_Process_8::SphereHitsTerrain(const Vector* a, const Vector* b, float w, float* io, C43D710_Obj* obj)
{
    Vector v;
    v = *a;
    *(int*)&v.w = *(int*)&w;   // the radius copied as an int
    bool found = m_40.SphereCollides(&v, b, *io, obj, 0, PMR_COLLPART_SLOT3(m_1c, GetId));
    if (found && obj)
        *io = obj->m_80;
    return found;
}

struct S43E370_Timer
{
    u8 pad0[0x20];
    int m_active;
    int m_24;
    u32 m_time;
    u8 pad2c[4];
};
// FUNCTION: PMR 0x0043E370
void UpdateTimers_0043E370()
{
    for (u32 i = 0; i < ((u32&)m_iMaxCollisionPairs); i++)
    {
        if (((S43E370_Timer*&)m_pCollisionPairCache)[i].m_active)
            ((S43E370_Timer*&)m_pCollisionPairCache)[i].m_time += g_iDeltaTimeMS;
        if (((S43E370_Timer*&)m_pCollisionPairCache)[i].m_time > 1000)
        {
            ((S43E370_Timer*&)m_pCollisionPairCache)[i].m_24 = 0;
            ((S43E370_Timer*&)m_pCollisionPairCache)[i].m_active = 0;
            ((S43E370_Timer*&)m_pCollisionPairCache)[i].m_time = 99999;
        }
    }
}

struct S43E3E0_Timer
{
    u8 pad0[0x20];
    int m_20;
    int m_active;
    u32 m_time;
    u8 pad2c[4];
};
// FUNCTION: PMR 0x0043E3E0
void UpdateTimers_0043E3E0()
{
    for (u32 i = 0; i < ((u32&)m_iMaxCollisionTriPairs); i++)
    {
        if (((S43E3E0_Timer*&)m_pCollisionTriPairCache)[i].m_active)
            ((S43E3E0_Timer*&)m_pCollisionTriPairCache)[i].m_time += g_iDeltaTimeMS;
        if (((S43E3E0_Timer*&)m_pCollisionTriPairCache)[i].m_time > 1000)
        {
            ((S43E3E0_Timer*&)m_pCollisionTriPairCache)[i].m_active = 0;
            ((S43E3E0_Timer*&)m_pCollisionTriPairCache)[i].m_20 = 0;
            ((S43E3E0_Timer*&)m_pCollisionTriPairCache)[i].m_time = 99999;
        }
    }
}

struct S433940_Rec { S433940_Rec(); u8 m_0; int m_4; __w64 int m_8; int m_c; int m_10; };
class C433940_Handler { public: PMR_V1(v0) PMR_VDTOR_2ND PMR_V1(v1) PMR_V1(v2) virtual void Post(sbi::net::EndPoint a, int kind, S433940_Rec* rec); };
// FUNCTION: PMR 0x00433940 // PSP: NetStateManager::OpJoinGroup(sbi::net::EndPoint)
void NetStateManager::OpJoinGroup(sbi::net::EndPoint host)
{
    if (m_88 == 0)
    {
        m_group.Reset();
        m_group.m_0 = 0;
        m_d1 = 1;
        m_88 = 2;
        S433940_Rec rec;
        rec.m_8 = (__w64 int)&static_cast<sbi::net::CompletionHandler<sbi::net::ConnectionToken>&>(*this);
        ((C433940_Handler*)m_network->m_engine)->Post(host, 4, &rec);
    }
}

struct S437530_Node { u8 pad[8]; void* m_8; };
class C437530_Target { public: PMR_V4(a0) PMR_V4(a1) PMR_V1(a20) PMR_THING_DTOR_SLOTS PMR_V1(a21) PMR_V1(a22) PMR_V1(a23) PMR_V4(a3) PMR_V16(b) PMR_V16(c) PMR_V4(d0) PMR_V4(d1) PMR_V4(d2) PMR_V1(e0) PMR_V1(e1) PMR_V1(e2) virtual void Add(void* p, int arg); };
class C437530
{
public:
    S437530_Node* GetSelectedTACTile(void* key, int* iter, void* filter);
    void Collect(C437530_Target* t, void* key, void* filter, int arg);
};
// FUNCTION: PMR 0x00437530
void C437530::Collect(C437530_Target* t, void* key, void* filter, int arg)
{
    int iter = 0;
    t->Add(0, 0);
    for (S437530_Node* n = GetSelectedTACTile(key, &iter, filter); n; n = GetSelectedTACTile(key, &iter, filter))
    {
        if (n->m_8)
            t->Add(n->m_8, arg);
    }
}

struct S4378D0_Node { u8 pad[8]; void* m_8; u8 padc[0xC]; struct S4378D0_Obj* m_18; };
struct S4378D0_Obj { int m_0; void* m_4; };
struct S4378D0_Info { u8 pad[PMR_VIEW_SIZE(0xBC, 0xE0)]; void* m_bc; };
class C4378D0
{
public:
    u8 pad0[0x20];
    S4378D0_Info* m_20;
    void* m_24;
    S4378D0_Node* GetSelectedTACTile(void* key, int* iter, void* filter);
    void Attach(void* p, S4378D0_Obj* o);
    void Assign(S4378D0_Obj* o, void* filter);
};
// FUNCTION: PMR 0x004378D0
void C4378D0::Assign(S4378D0_Obj* o, void* filter)
{
    int iter = 0;
    if (m_20 && m_20->m_bc && m_24)
    {
        for (S4378D0_Node* n = GetSelectedTACTile(o->m_4, &iter, filter); n; n = GetSelectedTACTile(o->m_4, &iter, filter))
        {
            if (n->m_8)
                Attach(n->m_8, o);
            n->m_18 = o;
        }
    }
}

#if defined(_MSC_VER)
typedef int C43E1A0_P; typedef int C43E1A0_F;
#else
typedef const void* C43E1A0_P; typedef float C43E1A0_F;
#endif
class C43E1A0_List { public: __w64 int World_GetCollisionGrid(); };
class C43E1A0
{
public:
    u8 pad0[PMR_VIEW_SIZE(0x18, 0x1C)];
    u8 m_18;
    u8 pad19[PMR_VIEW_SIZE(0x24 - 0x19, 0x30 - 0x1D)];
    C43E1A0_List* m_24;
    bool SphereHitsTerrain(C43E1A0_P b, C43E1A0_P c, C43E1A0_F d, C43E1A0_P e, C43E1A0_P f);
    bool Test(int a, C43E1A0_P b, C43E1A0_F d, C43E1A0_P c, C43E1A0_P e, C43E1A0_P f);
    bool Query(int a, C43E1A0_P b, C43E1A0_P c, C43E1A0_F d, C43E1A0_P e, C43E1A0_P f);
};
// FUNCTION: PMR 0x0043E1A0
bool C43E1A0::Query(int a, C43E1A0_P b, C43E1A0_P c, C43E1A0_F d, C43E1A0_P e, C43E1A0_P f)
{
    bool r = false;
    if (m_18 && m_24->World_GetCollisionGrid())
    {
        r = SphereHitsTerrain(b, c, d, e, f);
        if (Test(a, b, d, c, e, f))
            r = true;
    }
    return r;
}

// FUNCTION: PMR 0x004334F0
void NetGroup::Number()
{
    u8 n = 0;
    for (int i = 0; i < 4; i++)
    {
        S432DA0_Entry& e = m_entries[i];
        if (e.m_0 && (e.m_105 & 1))
        {
            e.m_83 = n;
            e.m_1 = 1;
            n++;
        }
    }
}

struct S432B60
{
    s16 m_0;
    u8 m_2, m_3, m_4, m_5;
    s16 m_6;
    u8 m_8;
    u8 pad9;
    s16 m_a;
    s16 m_c;
    u8 m_e;
    u8 padf;
    int m_10;
    int m_14;
    int m_18;
    s16 m_1c;
    int Equals(const S432B60& o) const;
};
// FUNCTION: PMR 0x00432B60
int S432B60::Equals(const S432B60& o) const
{
    if (m_0 == o.m_0 && m_2 == o.m_2 && m_3 == o.m_3 && m_4 == o.m_4 && m_5 == o.m_5 && m_6 == o.m_6
        && m_8 == o.m_8 && m_a == o.m_a && m_c == o.m_c && m_e == o.m_e && m_10 == o.m_10
        && m_14 == o.m_14 && m_18 == o.m_18 && m_1c == o.m_1c)
        return 1;
    return 0;
}

class C433A60_Game
{
public:
    void SetCodeVariable(int code, int a, int b, int c, int d, int e);
    void SetPlayerName(int slot, const char* name);
};
// FUNCTION: PMR 0x00433A60 // PSP: NetStateManager::UpdatePlayer(NetGroupMember&)
void NetStateManager::UpdatePlayer(NetGroupMember* e)
{
    if (e->m_105 & 1)
    {
        ((C433A60_Game*)m_settings)->SetCodeVariable(0x19D, e->m_83 + 1, e->m_84 + 1, 0, 0, 0);
        ((C433A60_Game*)m_settings)->SetCodeVariable(0x855, e->m_83 + 1, (e->m_105 >> 1) & 1, 0, 0, 0);
        ((C433A60_Game*)m_settings)->SetPlayerName(e->m_83 + 1, e->m_name);
    }
}

// FUNCTION: PMR 0x00433570
int NetGroup::FirstFreeNumber()
{
    u8 used[4] = { 0 };
    for (int i = 0; i < 4; i++)
    {
        S432DA0_Entry& e = m_entries[i];
        if (e.m_0 && (e.m_105 & 1))
            used[e.m_83] = 1;
    }
    for (u32 n = 0; n < 4; n++)
    {
        if (!used[n])
            return n;
    }
    return -1;
}

struct S433D60_Rec { S433D60_Rec(); u8 m_0; int m_4; __w64 int m_8; int m_c; int m_10; };
class C433D60_Handler { public: PMR_V1(v0) PMR_VDTOR_2ND PMR_V1(v1) virtual void Post(const char* name, int kind, S433D60_Rec* rec); };
class C433D60_View { public: PMR_V1(v0) PMR_VDTOR_2ND PMR_V1(v1) PMR_V1(v2) virtual void Select(const char* name); PMR_V1(v4) PMR_V1(v5) virtual void Show(int on); virtual void SetMode(int m); };
struct S433D60_Panel { u8 pad[PMR_MATCHMAKER_ACTIVE]; C433D60_View* m_view; };
struct S433D60_Owner
{
    u8 pad[PMR_NETPROC_ENGINE];
    C433D60_Handler* m_38;
    u8 pad3c[PMR_NETPROC_MATCHMAKER - PMR_NETPROC_ENGINE - sizeof(void*)];
    S433D60_Panel m_44;
    S433D60_Panel* GetPanel() { return m_44.m_view ? &m_44 : 0; }
};
// FUNCTION: PMR 0x00433D60 // PSP: NetStateManager::OpHostGroup(const char*, int)
void NetStateManager::OpHostGroup(const char* name, int maxPlayers)
{
    if (m_88 == 0)
    {
        m_group.Reset();
        m_group.m_0 = 1;
        m_d1 = 1;
        m_88 = 2;
        S433D60_Rec rec;
        rec.m_8 = (__w64 int)&static_cast<sbi::net::CompletionHandler<sbi::net::ConnectionToken>&>(*this);
        ((S433D60_Owner*)m_network)->m_38->Post(name, 4, &rec);
        S433D60_Panel* p = ((S433D60_Owner*)m_network)->GetPanel();
        p->m_view->Select(name);
        p->m_view->Show(0);
        p->m_view->SetMode(maxPlayers);
    }
}

struct S438910_Node { u8 pad[8]; void* m_8; u8 padc[8]; void* m_14; };
struct S438910_Msg { void* m_key; void* m_4; u8 m_type; u8 pad9[3]; int m_c; int m_10; };
class C438910_Sink { public: void Post(__w64 int v); };
struct S438910_Info { u8 pad[PMR_VIEW_SIZE(0x24, 0x30)]; C438910_Sink* m_24; };
struct S438910_Game { u8 pad[PMR_VIEW_SIZE(0xBC, 0xE0)]; S438910_Info* m_bc; };
class C438910
{
public:
    u8 pad0[0x20];
    S438910_Game* m_20;
    S438910_Node* GetSelectedTACTile(void* key, int* iter, void* filter);
#if defined(_MSC_VER)
    void Collect(void* t, void* key, void* filter, int* arg);
#else
    void Collect(void* t, void* key, void* filter, int arg);
#endif
    void Apply(S438910_Msg* m, void* filter);
};
// FUNCTION: PMR 0x00438910
void C438910::Apply(S438910_Msg* m, void* filter)
{
    switch (m->m_type)
    {
    case 1:
        if (m_20)
        {
            C438910_Sink* s = m_20->m_bc->m_24;
            if (s)
                s->Post(m->m_c);
        }
        break;
    case 2:
        break;
    default:
    {
        int iter = 0;
        for (S438910_Node* n = GetSelectedTACTile(m->m_key, &iter, filter); n; n = GetSelectedTACTile(m->m_key, &iter, filter))
        {
            if (n->m_8)
#if defined(_MSC_VER)
                Collect(n->m_8, m->m_4, filter, &m->m_10);
#else
                Collect(n->m_8, m->m_4, filter, (int)(sptr)&m->m_10);
#endif
            n->m_14 = m->m_4;
        }
        break;
    }
    }
}

class C436C90_Obj { public: PMR_V4(a0) PMR_V4(a1) PMR_V1(a20) PMR_THING_DTOR_SLOTS PMR_V1(a21) PMR_V1(a22) PMR_V1(a23) PMR_V4(a3) PMR_V16(b) PMR_V16(c) PMR_V16(d) PMR_V1(e0) PMR_V1(e1) virtual void Stop(); virtual void Start(int v); };
struct S436C90_Node { u8 pad[8]; C436C90_Obj* m_8; };
struct S436C90_Msg { int m_0; void* m_key; u8 m_op; u8 pad9[3]; int m_c; };
struct S436C90_Info { u8 pad[PMR_VIEW_SIZE(0xBC, 0xE0)]; void* m_bc; };
class C436C90
{
public:
    u8 pad0[0x20];
    S436C90_Info* m_20;
    void* m_24;
    S436C90_Node* GetSelectedTACTile(void* key, int* iter, void* filter);
    void Control(S436C90_Msg* m, void* filter);
};
// FUNCTION: PMR 0x00436C90
void C436C90::Control(S436C90_Msg* m, void* filter)
{
    int iter = 0;
    if (m_20 && m_20->m_bc && m_24)
    {
        for (S436C90_Node* n = GetSelectedTACTile(m->m_key, &iter, filter); n; n = GetSelectedTACTile(m->m_key, &iter, filter))
        {
            if (n->m_8)
            {
                switch (m->m_op)
                {
                case 0:
                    n->m_8->Start(m->m_c);
                    break;
                case 1:
                    n->m_8->Stop();
                    break;
                case 2:
                    n->m_8->Start(0);
                    break;
                }
            }
        }
    }
}

struct C4339B0_Pad8 { u8 pad[8]; };
struct C4339B0_Iface { int m_0; };
class C4339B0_Sub : public C4339B0_Pad8, public C4339B0_Iface {};
struct S4339B0_Link;
class C4339B0_Owner { public: virtual void V0(); PMR_VDTOR_2ND virtual void Release(S4339B0_Link* l); };
struct S4339B0_Link
{
    int m_0;
    C4339B0_Owner* m_owner;
    int m_8;
    void Detach()
    {
        if (m_owner)
            m_owner->Release(this);
        m_owner = 0;
        m_8 = 0;
    }
};
class C4339B0_View { public: PMR_V1(v0) PMR_VDTOR_2ND PMR_V1(v1) virtual void Show(int on); };
struct S4339B0_Panel { u8 pad[PMR_MATCHMAKER_ACTIVE]; C4339B0_View* m_view; };
struct S4339B0_Mgr
{
    u8 pad[PMR_NETPROC_CONNECTION];
    __w64 int m_3c;
    u8 pad40[PMR_NETPROC_MATCHMAKER - PMR_NETPROC_CONNECTION - sizeof(__w64 int)];
    S4339B0_Panel m_44;
    S4339B0_Panel* GetPanel() { return m_44.m_view ? &m_44 : 0; }
    void StopTimer();
};
// FUNCTION: PMR 0x004339B0 // PSP: NetStateManager::OpLeaveGroup()
void NetStateManager::OpLeaveGroup()
{
    if (m_516)
        m_516 = 0;
    m_53c = 0;
    if (m_d1)
    {
        m_group.m_0 = 0;
        m_d1 = 0;
    }
    m_9c.Disconnect();
    if (m_network->m_connection)
        m_network->StopConnection();
    if (((S4339B0_Mgr*)m_network)->GetPanel())
        ((S4339B0_Mgr*)m_network)->GetPanel()->m_view->Show(0);
    m_stateID = 1;
    m_state = &static_cast<NetState&>(static_cast<NetReadyState&>(*this));
}

#if defined(_MSC_VER) && !defined(__clang__)
#define PMR_GET_TILE_436500(t, o) (t)->GetTileByID((o)->GetKey((o)->m_d0))
#else
#define PMR_GET_TILE_436500(t, o) (t)->GetTileByID((o)->GetKey(), (o)->m_d0)
#endif
#if defined(_MSC_VER) && !defined(__clang__)
class C436500_Table { public: int GetTileByID(int key); };
#else
#if defined(_MSC_VER)
class C436500_Table { public: int GetTileByID(int key, int id); };
#else
class C436500_Table { public: __w64 int GetTileByID(int key, int id); };
#endif
#endif
#if defined(_MSC_VER)
typedef int GetPlayerTileInfo_Key;
#else
typedef __w64 int GetPlayerTileInfo_Key;
#endif
struct S436500_Info { u8 pad[PMR_VIEW_SIZE(0xF8, 0x158)]; C436500_Table* m_f8; };
class C436500_Obj
{
public:
    PMR_V4(a0) PMR_V4(a1) PMR_V1(a20) PMR_THING_DTOR_SLOTS PMR_V1(a21) PMR_V1(a22) PMR_V1(a23) PMR_V4(a3) PMR_V1(b0) PMR_V1(b1)
#if defined(_MSC_VER) && !defined(__clang__)
    virtual int GetKey(int id);
#else
    virtual int GetKey();
#endif
    u8 pad4[PMR_VIEW_SIZE(0x14, 0x28)];
    S436500_Info* m_18;
    u8 pad1c[PMR_VIEW_SIZE(0xD0 - 0x1C, 0xD8)];
    int m_d0;
};
struct S436500_Node { u8 pad[PMR_VIEW_SIZE(0x1C, 0x38)]; S436500_Node* m_next; u8 pad20[PMR_VIEW_SIZE(0x24, 0x28)]; C436500_Obj* m_obj; u8 pad48[4]; int m_id; };
struct S436500_Scene { u8 pad[PMR_VIEW_SIZE(0x2C, 0x40)]; S436500_Node* m_nodes; };
struct S436500_Game { u8 pad[PMR_VIEW_SIZE(0xBC, 0xE0)]; S436500_Scene* m_bc; };
struct S436500_Msg { u8 pad[4]; u16 m_type; u8 pad6[2]; C436500_Obj* m_8; u8 padc[PMR_VIEW_SIZE(0x34, 0x38)]; int m_40; };
class ActionManager_Process_3
{
public:
    u8 pad0[PMR_ACTMGR_20];
    S436500_Game* m_20;
    void GetPlayerTileInfo(S436500_Msg* m, C436500_Obj** obj, GetPlayerTileInfo_Key* key);
};
// FUNCTION: PMR 0x00436500 // PSP: ActionManager_Process::GetPlayerTileInfo(WGX_TileBase*, Thing_Base**, WGX_TileBase**)
void ActionManager_Process_3::GetPlayerTileInfo(S436500_Msg* m, C436500_Obj** obj, GetPlayerTileInfo_Key* key)
{
    if (obj)
        *obj = 0;
    if (key)
        *key = 0;
    if (m_20 && m_20->m_bc && m->m_type == 11)
    {
        for (S436500_Node* n = m_20->m_bc->m_nodes; n; n = n->m_next)
        {
            if (n->m_id == m->m_40)
            {
                C436500_Obj* o = n->m_obj;
                if (o)
                {
                    if (obj)
                        *obj = o;
                    if (key)
                    {
                        C436500_Table* t = o->m_18->m_f8;
                        if (t)
                            *key = PMR_GET_TILE_436500(t, o);
                        else
                            m->m_8 = 0;
                    }
                    m->m_8 = o;
                }
                else
                    m->m_8 = 0;
                return;
            }
        }
    }
}

// FUNCTION: PMR 0x004333C0 // PSP: NetGroup::UpdateMemberCounts()
void NetGroup::UpdateMemberCounts()
{
    m_434 = 0;
    m_430 = 0;
    m_42c = 0;
    m_428 = 0;
    for (int i = 0; i < 4; i++)
    {
        if (m_entries[i].m_0 && (m_entries[i].m_105 & 1))
        {
            m_428++;
            if (m_entries[i].m_105 & 2)
                m_42c++;
            if (m_entries[i].m_105 & 4)
                m_430++;
            if (m_entries[i].m_105 & 0x10)
                m_434++;
        }
    }
}

struct S434430_Rec { S434430_Rec(); u8 m_0; int m_4; __w64 int m_8; int m_c; int m_10; };
class C434430_Handler { public: PMR_V1(v0) PMR_VDTOR_2ND PMR_V1(v1) PMR_V1(v2) PMR_V1(v3) virtual void Post(void* dst, S434430_Rec* rec); };
class C434430_View { public: PMR_V1(v0) PMR_VDTOR_2ND PMR_V1(v1) virtual void Show(int on); };
struct S434430_Panel { u8 pad[PMR_MATCHMAKER_ACTIVE]; C434430_View* m_view; };
struct S434430_Mgr
{
    u8 pad[PMR_NETPROC_CONNECTION];
    C434430_Handler* m_3c;
    u8 pad40[PMR_NETPROC_MATCHMAKER - PMR_NETPROC_CONNECTION - sizeof(void*)];
    S434430_Panel m_44;
    u8 pad58[PMR_NETPROC_DISCONNECT + 1 - PMR_NETPROC_MATCHMAKER - sizeof(S434430_Panel)];
    u8 m_1985[1];
    S434430_Panel* GetPanel() { return m_44.m_view ? &m_44 : 0; }
};
class C434430_Rules
{
public:
    u32 GetCodeVariable(int code, int a, int b, int c, int d);
    void SetCodeVariable(int code, int a, int b, int c, int d, int e);
    u8 pad[PMR_GS_STATE(0x34BA)];
    u8 m_34ba;
};
class C434430
{
public:
    u8 pad0[PMR_VIEW_SIZE(0x78, 0xF0)];
    u8 m_78[PMR_VIEW_SIZE(0x10, 0x14)];
    int m_88;
    S434430_Mgr* m_8c;
    u8 pad90[PMR_VIEW_SIZE(0xA8 - 0x90, 0x140 - 0x110)];
    C434430_Rules* m_a8;
    u8 padac[PMR_VIEW_SIZE(0x50C - 0xAC, 0x5C4 - 0x148)];
    u8 m_50c;
    u8 pad50d[3];
    int m_510;
    u8 pad514[PMR_VIEW_SIZE(0x544 - 0x514, 0x5FC - 0x5CC)];
    int m_544;
    void Finish();
};
// FUNCTION: PMR 0x00434430
void C434430::Finish()
{
    if (m_88 == 0)
    {
        m_8c->GetPanel()->m_view->Show(0);
        m_544 = m_510;
        m_50c = 1;
        if (!m_a8->m_34ba)
        {
            u32 v = m_a8->GetCodeVariable(0xDA, 0, 0, 0, 0);
            m_a8->SetCodeVariable(0xCD, 0, v, 0, 0, 0);
        }
        m_88 = 3;
        S434430_Rec rec;
        rec.m_8 = (__w64 int)m_78;
        m_8c->m_3c->Post(m_8c->m_1985, &rec);
    }
}

struct S435E50_Players
{
    S435E50_Players(int player) { count = 1; mask = count << player; }
    int count;
    u32 mask;
};
class C435E50_Msg { public: void Send(void* to, S435E50_Players p) PMR_NATIVE_SYMBOL("_ZN12NetGameEvent5Event4SendEP14C435BD0_Socket15S435BD0_Players"); };
struct S435E50_Net { u8 pad[0xC]; void* m_c; };
struct S435E50_Mgr { u8 pad[0x1B04]; S435E50_Net* m_1b04; };
class C435E50
{
public:
    u8 pad0[0x8C];
    S435E50_Mgr* m_8c;
    void SendTo(C435E50_Msg* msg, int player);
};
// FUNCTION: PMR 0x00435E50
void C435E50::SendTo(C435E50_Msg* msg, int player)
{
    void* to = m_8c->m_1b04->m_c;
    if (to)
        msg->Send(to, S435E50_Players(player));
}

class C432CB0_Stream
{
public:
    PMR_V1(v0) PMR_VDTOR_2ND PMR_V1(v1) PMR_V1(v2)
    virtual void U32(__w64 int ctx, u32* v);
    PMR_V1(v4)
    virtual void U16(__w64 int ctx, u16* v);
    virtual void S16(__w64 int ctx, s16* v);
    virtual void U8(__w64 int ctx, u8* v);
};
class C432CB0
{
public:
    u16 m_0;
    u8 m_2, m_3, m_4, m_5;
    u16 m_6;
    u8 m_8;
    u8 pad9;
    s16 m_a;
    s16 m_c;
    u8 m_e;
    u8 padf;
    u32 m_10, m_14, m_18;
    u16 m_1c;
    void Serialize(__w64 int ctx, C432CB0_Stream* s);
};
// FUNCTION: PMR 0x00432CB0
void C432CB0::Serialize(__w64 int ctx, C432CB0_Stream* s)
{
    s->U16(ctx, &m_0);
    s->U8(ctx, &m_2);
    s->U8(ctx, &m_3);
    s->U8(ctx, &m_4);
    s->U8(ctx, &m_5);
    s->U16(ctx, &m_6);
    s->U8(ctx, &m_8);
    s->S16(ctx, &m_a);
    s->S16(ctx, &m_c);
    s->U8(ctx, &m_e);
    s->U32(ctx, &m_10);
    s->U32(ctx, &m_14);
    s->U32(ctx, &m_18);
    s->U16(ctx, &m_1c);
}

struct S4360C0_Field
{
    S4360C0_Field() { m_0 = 0; m_4 = 0; m_c = 2; }
    int m_0;
    int m_4;
    int m_8;
    u8 m_c;
};
#if defined(_MSC_VER)
class C4360C0_Layout { public: virtual void V0(); virtual void Add(int type, int offset, int count, S4360C0_Field* f); };
#else
class C4360C0_Layout { public: virtual ~C4360C0_Layout(); virtual void Add(int type, int offset, int count, S4360C0_Field* f); };
#endif
#if defined(_MSC_VER)
typedef C4360C0_Layout* C4360C0_Handle;
#else
typedef int C4360C0_Handle;
#endif
class C4360C0_Registry
{
public:
#if defined(_MSC_VER)
    PMR_V4(v) virtual void V4();
#else
    virtual ~C4360C0_Registry(); PMR_V1(v1) PMR_V1(v2) PMR_V1(v3) virtual void V4();
#endif
    virtual C4360C0_Handle Register(C4360C0_Layout* l);
    virtual void V6();
    virtual C4360C0_Layout* Create(const char* name, int size);
};
#if defined(_MSC_VER)
typedef int C4360C0_Unused;
#else
typedef void* C4360C0_Unused;
#endif
struct NetPlayerType { static C4360C0_Handle Register(C4360C0_Unused, C4360C0_Registry* reg); };
// FUNCTION: PMR 0x004360C0 // PSP: static NetPlayerType::Register(NetTypes_Game*, sbi::net::Engine*)
C4360C0_Handle NetPlayerType::Register(C4360C0_Unused, C4360C0_Registry* reg)
{
    C4360C0_Layout* l = reg->Create("player", 0x10);
    S4360C0_Field f;
    l->Add(5, 0, 1, &f);
    f.m_4 = 1;
    l->Add(2, 5, 1, &f);
    l->Add(2, 4, 1, &f);
    l->Add(4, 6, 1, &f);
    l->Add(4, 8, 1, &f);
    l->Add(4, 0xA, 1, &f);
    l->Add(4, 0xC, 1, &f);
    return reg->Register(l);
}

class C432BF0_Writer
{
public:
    PMR_V1(v0) PMR_VDTOR_2ND PMR_V1(v1) PMR_V1(v2) PMR_V1(v3) PMR_V4(w) PMR_V1(x0) PMR_V1(x1) PMR_V1(x2)
    virtual void PutU32(u32 v, __w64 int ctx);
    PMR_V1(y0)
    virtual void PutU16(u16 v, __w64 int ctx);
    virtual void PutS16(s16 v, __w64 int ctx);
    virtual void PutU8(u8 v, __w64 int ctx);
};
struct NetGameEvent { class SessionData
{
public:
    u16 m_0;
    u8 m_2, m_3, m_4, m_5;
    u16 m_6;
    u8 m_8;
    u8 pad9;
    s16 m_a;
    s16 m_c;
    u8 m_e;
    u8 padf;
    u32 m_10, m_14, m_18;
    u16 m_1c;
    void Write(__w64 int ctx, __w64 int unused, C432BF0_Writer* w);
}; };
// FUNCTION: PMR 0x00432BF0 // PSP: NetGameEvent::SessionData::Write(char*&, char* const&, sbi::net::MessageFormatter*) const
void NetGameEvent::SessionData::Write(__w64 int ctx, __w64 int, C432BF0_Writer* w)
{
    w->PutU16(m_0, ctx);
    w->PutU8(m_2, ctx);
    w->PutU8(m_3, ctx);
    w->PutU8(m_4, ctx);
    w->PutU8(m_5, ctx);
    w->PutU16(m_6, ctx);
    w->PutU8(m_8, ctx);
    w->PutS16(m_a, ctx);
    w->PutS16(m_c, ctx);
    w->PutU8(m_e, ctx);
    w->PutU32(m_10, ctx);
    w->PutU32(m_14, ctx);
    w->PutU32(m_18, ctx);
    w->PutU16(m_1c, ctx);
}

struct S43E2A0_Grid { float m_0, m_4, m_8; u8 padc[PMR_VIEW_SIZE(0x1C, 0x20)]; float m_28, m_2c, m_30; };
struct S43E2A0_Cell;
class C43E2A0_Cells { public: S43E2A0_Cell* Lookup(int x, int y, int z); };
class C43E2A0_Map { public: S43E2A0_Grid* World_GetCollisionGrid(); };
bool IsPointInGoodSpace(S43E2A0_Cell* c, const Vector* p);
class Collisions_Process_9
{
public:
    void UpdateSweepFlag();
    u8 pad0[PMR_VIEW_SIZE(0x18, 0x1C)];
    u8 m_18;
    u8 pad19[PMR_VIEW_SIZE(0x24 - 0x19, 0x30 - 0x1D)];
    C43E2A0_Map* m_24;
    u8 pad28[PMR_VIEW_SIZE(0x5C - 0x28, 0x70 - 0x38)];
    C43E2A0_Cells m_5c;
    bool CheckIfPointIsInGoodSpace(const Vector* p);
};
// FUNCTION: PMR 0x0043E2A0 // PSP: Collisions_Process::CheckIfPointIsInGoodSpace(Vector*)
bool Collisions_Process_9::CheckIfPointIsInGoodSpace(const Vector* p)
{
    if (m_18)
    {
        UpdateSweepFlag();
        S43E2A0_Grid* g = m_24->World_GetCollisionGrid();
        if (g)
        {
            S43E2A0_Cell* c = m_5c.Lookup((int)((p->x - g->m_0) / g->m_28), (int)((p->y - g->m_4) / g->m_2c),
                                          (int)((p->z - g->m_8) / g->m_30));
            return IsPointInGoodSpace(c, p);
        }
    }
    return false;
}

struct S437800_Ident { u8 pad[4]; u16 m_4; u16 m_6; __w64 int m_8; };   // WGX_TileBase (m_8: the tile's thing)
struct S437800_Node { u8 pad[8]; __w64 int m_8; };
struct S437800_Filter { __w64 unsigned int m_0; u32 m_type; u8 m_mode; };
// FUNCTION: PMR 0x00437800 // PSP: ActionManager_Process::DoesTileMatchSelectedTACTile(WGX_TileBase*, TACScript_A_SelectTile*)
bool ActionManager_Process::DoesTileMatchSelectedTACTile(S437800_Ident* id, S437800_Filter* f)
{
    bool r = false;
    if (f->m_type == 11)
    {
        __w64 unsigned int it = 0;
        switch (f->m_mode)
        {
        case 1:
            GetPlayerTileInfo(f->m_0, 0, &it);
            if (it == (__w64 unsigned int)id)
                r = true;
            break;
        case 2:
        case 4:
            for (S437800_Node* n = GetSelectedTACTile(f, &it, 0); n; n = GetSelectedTACTile(f, &it, 0))
            {
                if (id->m_8 == n->m_8)
                {
                    r = true;
                    break;
                }
            }
            break;
        }
    }
    else
    {
        if (id->m_4 != f->m_type)
            return false;
        switch (f->m_mode)
        {
        case 1:
            if ((__w64 unsigned int)id == f->m_0)
                r = true;
            break;
        case 2:
            if (id->m_6 == f->m_0)
                r = true;
            break;
        case 4:
            r = true;
            break;
        }
    }
    return r;
}

struct S436D30_Target { u8 pad[PMR_PLAYER_68]; int m_68; int m_6c; int m_70; int m_74; };
struct S436D30_Obj { u8 pad[PMR_THING_PLAYER]; S436D30_Target* m_28; };
#if !defined(_MSC_VER) || defined(__clang__)
static_assert(__builtin_offsetof(S436D30_Target, m_68) == PMR_PLAYER_68 && __builtin_offsetof(S436D30_Obj, m_28) == PMR_THING_PLAYER, "S436D30 views: Player_Base / Thing_Base");
#endif
struct S436D30_Node { u8 pad[8]; S436D30_Obj* m_8; };
struct S436D30_Msg { void* m_key; u8 pad4; u8 m_op; u8 pad6[2]; int m_value; };
class C436D30_Fx { public: void SetPlayerMessage(int v, int mode); };
struct S436D30_Scene { u8 pad[PMR_VIEW_SIZE(0x24, 0x30)]; C436D30_Fx* m_24; };
struct S436D30_Game { u8 pad[PMR_VIEW_SIZE(0xBC, 0xE0)]; S436D30_Scene* m_bc; };
class ActionManager_Process_5
{
public:
    u8 pad0[PMR_ACTMGR_20];
    S436D30_Game* m_20;
    S436D30_Node* GetSelectedTACTile(void* key, int* iter, void* filter);
    void DisplayMessage(S436D30_Msg* m, void* filter);
};
// FUNCTION: PMR 0x00436D30 // PSP: ActionManager_Process::DisplayMessage(TACScript_A_DisplayMessage*, WGX_TileBase*)
void ActionManager_Process_5::DisplayMessage(S436D30_Msg* m, void* filter)
{
    if (m_20)
    {
        int iter = 0;
        for (S436D30_Node* n = GetSelectedTACTile(m->m_key, &iter, filter); n; n = GetSelectedTACTile(m->m_key, &iter, filter))
        {
            if (n->m_8)
            {
                S436D30_Target* t = n->m_8->m_28;
                if (t)
                {
                    switch (m->m_op)
                    {
                    case 1:
                        t->m_6c = m->m_value;
                        break;
                    case 2:
                        t->m_68 = m->m_value;
                        break;
                    case 3:
                        t->m_70 = m->m_value;
                        break;
                    case 4:
                        t->m_74 = m->m_value;
                        break;
                    case 5:
                        if (m_20->m_bc->m_24)
                            m_20->m_bc->m_24->SetPlayerMessage(m->m_value, 0);
                        break;
                    case 6:
                        if (m_20->m_bc->m_24)
                            m_20->m_bc->m_24->SetPlayerMessage(m->m_value, 1);
                        break;
                    case 7:
                        if (m_20->m_bc->m_24)
                            m_20->m_bc->m_24->SetPlayerMessage(m->m_value, 2);
                        break;
                    }
                }
            }
        }
    }
}

struct C433720_Pad8 { u8 pad[8]; };
struct C433720_Iface { int m_0; };
class C433720_Sub : public C433720_Pad8, public C433720_Iface {};
class C433720_Src { public: virtual void V0(); virtual void V1(); virtual void Get(void* out, void* in); };
struct C433720_Mgr { u8 pad[0x38]; int m_38; u8 pad3c[0xE34 - 0x3C]; C433720_Src m_e34; };
class C433720
{
public:
    virtual void V0();
    int m_4;
    C433720_Sub m_8;
    u8 pad14[0x6C - 0x14];
    u8 m_6c[0x18];
    int m_84;
    int m_88;
    C433720_Mgr* m_8c;
    u8 m_90[0x18];
    int m_a8;
    int m_ac;
    int m_b0;
    void* m_b4;
    u8 padb8[0xD0 - 0xB8];
    u8 m_d0;
    u8 m_d1;
    u8 padd2[0x510 - 0xD2];
    int m_510;
    u8 m_514;
    u8 m_515;
    u8 m_516;
    u8 pad517[0x53C - 0x517];
    u8 m_53c;
    u8 pad53d[0x548 - 0x53D];
    u8 m_548;
    u8 m_549;
    u8 pad54a[2];
    int m_54c;
    u8 m_550;
    void SetTarget(void* p) { m_84 = 0; m_b4 = p; }
    C433720_Sub* GetSub() { return &m_8; }
    void Init(C433720_Mgr* mgr, int a, int b);
};
// FUNCTION: PMR 0x00433720
void C433720::Init(C433720_Mgr* mgr, int a, int b)
{
    m_88 = 0;
    m_8c = mgr;
    mgr->m_e34.Get(m_90, m_6c);
    m_a8 = a;
    m_ac = b;
    m_d0 = 0;
    m_d1 = 0;
    m_510 = 0;
    m_514 = 0;
    m_515 = 0;
    m_516 = 0;
    m_53c = 0;
    m_548 = 0;
    m_549 = 0;
    m_54c = 0;
    m_550 = 0;
    if (mgr->m_38)
    {
        m_b0 = 1;
        SetTarget(static_cast<C433720_Iface*>(GetSub()));
    }
    else
    {
        m_b0 = 0;
        SetTarget(&m_4);
    }
}

class C439810
{
public:
    PMR_V1(a0) PMR_V1(a1)
    virtual Matrix* GetMatrix();
    virtual Vector* GetPos();
    PMR_V4(b0) PMR_V1(b10) PMR_THING_DTOR_SLOTS PMR_V1(b11) PMR_V1(b12) PMR_V1(b13) PMR_V4(b2) PMR_V4(b3) PMR_V16(c) PMR_V1(d0) PMR_V1(d1)
    virtual float GetRadius();
    bool PushApart(C439810* other, float t);
};
// FUNCTION: PMR 0x00439810
bool C439810::PushApart(C439810* other, float t)
{
    Vector d;
    d.x = GetPos()->x - other->GetPos()->x;
    d.y = GetPos()->y - other->GetPos()->y;
    d.z = GetPos()->z - other->GetPos()->z;
    Vector target;
    target.x = d.x * t + GetMatrix()->m[3][0];
    target.y = d.y * t + GetMatrix()->m[3][1];
    target.z = d.z * t + GetMatrix()->m[3][2];
    float r = other->GetRadius() + GetRadius();
    return SegmentVsSphere(*(Vector*)other->GetMatrix()->m[3], r, *(Vector*)GetMatrix()->m[3], target);
}

// FUNCTION: PMR 0x00433610
int NetGroup::NextFree(int cur, bool forward, u32 mask)
{
    u32 avail = mask;
    for (int i = 0; i < 4; i++)
    {
        if (m_entries[i].m_0 && (m_entries[i].m_105 & 1))
            avail &= ~(1 << m_entries[i].m_84);
    }
    if (forward)
    {
        cur++;
        for (int i = cur; i < cur + 16; i++)
        {
            int k = i % 16;
            if (avail & (1 << k))
                return k;
        }
    }
    else
    {
        if (cur == 0)
            cur = 15;
        else
            cur--;
        for (int i = cur + 16; i > cur; i--)
        {
            int k = i % 16;
            if (avail & (1 << k))
                return k;
        }
    }
    return -1;
}

struct S4387F0_Shot
{
    int m_0;
    float m_4;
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

class C4387F0_Obj
{
public:
    virtual void V0(); virtual void V1();
    virtual Matrix* GetXform();
    virtual Vector* GetVelocity();
    u8 pad10[PMR_VIEW_SIZE(0x28 - 0x10, 0x50 - 8)];
    void* m_28;
    u8 pad2c[4];
    u32 m_flags;
    int m_34;
    u8 pad38[PMR_VIEW_SIZE(0xA0 - 0x38, 0xE0 - 0x64)];
    Vector m_a0;
    bool TestFlag(int bit) { return (m_flags >> bit) & 1; }
};
class C4387F0_World { public: void* CreateThing(C4387F0_Obj* src, u32 hash, S4387F0_Shot* s); };
struct S4387F0_Node { u8 pad[8]; C4387F0_Obj* m_8; };
struct S4387F0_Filter { u8 pad[8]; C4387F0_Obj* m_8; };
struct S4387F0_Src { __w64 int m_0; void* m_4; };   // TACScript_A_PlayEvent (m_0 the Script_EventSequence*)
class C4387F0
{
public:
    u8 pad0[PMR_ACTMGR_20];
    C4387F0_World* m_20;
    S4387F0_Node* GetSelectedTACTile(void* key, int* iter, S4387F0_Filter* f);
    void FireAll(S4387F0_Src* src, S4387F0_Filter* f);
};
// FUNCTION: PMR 0x004387F0
void C4387F0::FireAll(S4387F0_Src* src, S4387F0_Filter* f)
{
    void* key = src->m_4;
    int iter = 0;
    for (S4387F0_Node* n = GetSelectedTACTile(key, &iter, f); n; n = GetSelectedTACTile(key, &iter, f))
    {
        if (n->m_8 && src->m_0)
        {
            S4387F0_Shot s;
            s.m_50 = src->m_0;
            s.m_pos = *(Vector*)n->m_8->GetXform()->m[3];
            s.m_dir = n->m_8->m_a0;
            s.m_vel = *n->m_8->GetVelocity();
            s.m_58 = 0;
            s.m_5c = 0;
            s.m_owner = n->m_8->m_28;
            s.m_rot.Identity();
            s.m_64 = f->m_8->TestFlag(27);
            s.m_0 = n->m_8->m_34;
            s.m_4 = 0;
            m_20->CreateThing(n->m_8, 0x129960A0, &s);
        }
    }
}

struct S4386C0_Sound { int m_0; int m_4; int m_8; };
struct S4386C0_Fx { u8 m_0; u8 m_1; u8 m_2; u8 pad3; int m_4; };
struct S4386C0_Action
{
    void* m_data;
    u8 m_type;
};
class PMR_VIEW_ALIGN16 C4386C0_Obj
{
public:
    u8 pad0[PMR_THING_FLAGS];
    u32 m_flags;
    u8 pad34[PMR_VIEW_SIZE(0x134 - 0x34, 0x180 - 0x60)];
    int m_134;
    u8 pad138[PMR_VIEW_SIZE(0x170 - 0x138, 0x1D0 - 0x184)];
};
struct S4386C0_Pool { u8 pad0[PMR_THINGTYPE_THINGS]; C4386C0_Obj* m_objs; u8 pad1c[2]; u16 m_count; };   // (ThingTypeData)
#if !defined(_MSC_VER)
static_assert(sizeof(C4386C0_Obj) == PMR_SIZEOF_Thing_SoundSequence && __builtin_offsetof(C4386C0_Obj, m_134) == 0x180 && __builtin_offsetof(S4386C0_Pool, m_count) == 0x32, "C4386C0_Obj: Thing_SoundSequence natively");
#endif
class C4386C0_Player { public: void Play(void* cue); };
class C4386C0_World
{
public:
    u8 pad0[PMR_VIEW_SIZE(0xF0, 0x148)];
    C4386C0_Player* m_f0;
    S4386C0_Pool* GetThingTypeData(u32 hash);
};
void Thing_SoundSequence_ClearQueue(C4386C0_World* w);
void Thing_SoundSequence_PlayQueued(C4386C0_World* w, __w64 int id, __w64 int a);
void Thing_SoundSequence_Play(C4386C0_World* w, __w64 int id, __w64 int a, int b, __w64 int c);
class C4386C0_Stream { public: void Play(__w64 int a, int b, int c); };
class C4386C0_Music { public: C4386C0_Stream* GetStream(int i); };
class ActionManager_Process_6
{
public:
    u8 pad0[PMR_ACTMGR_20];
    C4386C0_World* m_20;
    void MusicControls(S4386C0_Action* a, __w64 int arg);
};
// FUNCTION: PMR 0x004386C0 // PSP: ActionManager_Process::MusicControls(Script_MusicControls*, WGX_TileBase*)
void ActionManager_Process_6::MusicControls(S4386C0_Action* a, __w64 int arg)
{
    C4386C0_World* w = m_20;
    if (!w || !w->m_f0)
        return;
    switch (a->m_type)
    {
    case 2:
    {
        S4386C0_Fx* fx = (S4386C0_Fx*)a->m_data;
        switch (fx->m_0)
        {
        case 1:
            if (fx->m_1)
                Thing_SoundSequence_PlayQueued(w, fx->m_4, 0);
            else
                Thing_SoundSequence_Play(w, fx->m_4, 0, 0, 0);
            break;
        case 0:
            if (fx->m_2)
                Thing_SoundSequence_ClearQueue(w);
            else
            {
                S4386C0_Pool* p = w->GetThingTypeData(0x129960A8);
                if (p)
                {
                    C4386C0_Obj* objs = p->m_objs;
                    for (u32 i = 0; i < p->m_count; i++)
                    {
                        if (!(objs[i].m_flags & 3) && objs[i].m_134 == ((S4386C0_Fx*)a->m_data)->m_4)
                            ((Thing_Base*)&objs[i])->Release();
                    }
                }
            }
            break;
        }
        break;
    }
    case 1:
        w->m_f0->Play(a->m_data);
        break;
    case 0:
    {
        S4386C0_Sound* s = (S4386C0_Sound*)a->m_data;
        if (s)
            ((C4386C0_Music*&)Singleton<StreamingAudio>::pSingleton)->GetStream(0)->Play(s->m_4, s->m_0, s->m_8);
        break;
    }
    }
}

class C436EB0_Obj;
class C436EB0_List
{
public:
    void MoveToOwner(__w64 unsigned int arg, C436EB0_Obj* o);
    void Push(C436EB0_Obj* o, C436EB0_Obj* target, u8 kind, u16 time, Vector* v, int code);
};
class C436EB0_Obj
{
public:
    virtual void V0(); virtual void V1();
    virtual Matrix* GetXform();
    u8 pad4[PMR_VIEW_SIZE(0x20, 0x40)];
    C436EB0_Obj* m_24;
    u8 pad28[PMR_VIEW_SIZE(8, 0xC)];
    u32 m_flags;
    u8 pad34[PMR_VIEW_SIZE(0x50 - 0x34, 0x80 - 0x60)];
    C436EB0_List m_50;
    bool TestFlag(int bit) { return (m_flags >> bit) & 1; }
};
struct S436EB0_Node { u8 pad[8]; C436EB0_Obj* m_8; };
struct S436EB0_Target { u8 pad[8]; C436EB0_Obj* m_8; };
struct S436EB0_Params { u8 pad0[4]; u8 m_4; u8 m_5; u16 m_6; u8 pad8[8]; Vector m_10; };
struct S436EB0_Action
{
    void* m_key;
    S436EB0_Target* m_4;
    u8 m_type;
    u8 pad9[3];
    S436EB0_Params* m_c;
};
class ActionManager_Process_7
{
public:
    u8 pad0[PMR_ACTMGR_20];
    void* m_20;
    S436EB0_Node* GetSelectedTACTile(void* key, int* iter, void* filter);
    void HandleAttach(S436EB0_Action* a, void* filter);
};
#if defined(__LP64__) || defined(_WIN64)
static_assert(__builtin_offsetof(C436EB0_Obj, m_24) == 0x48 && __builtin_offsetof(C436EB0_Obj, m_flags) == PMR_THING_FLAGS
              && __builtin_offsetof(C436EB0_Obj, m_50) == 0x80, "C436EB0_Obj: the tile's Thing_Base natively");
#endif
// FUNCTION: PMR 0x00436EB0 // PSP: ActionManager_Process::HandleAttach(TACScript_A_SetTileAttachMode*, WGX_TileBase*)
void ActionManager_Process_7::HandleAttach(S436EB0_Action* a, void* filter)
{
    if (!m_20)
        return;
    int iter = 0;
    for (S436EB0_Node* n = GetSelectedTACTile(a->m_key, &iter, filter); n; n = GetSelectedTACTile(a->m_key, &iter, filter))
    {
        C436EB0_Obj* o = n->m_8;
        if (!o)
            continue;
        switch (a->m_type)
        {
        case 1:
            if (a->m_4 && a->m_4->m_8)
            {
                Vector v;
                if (a->m_c->m_5)
                {
                    v = *(Vector*)o->GetXform()->m[3];
                    v -= *(Vector*)a->m_4->m_8->GetXform()->m[3];
                }
                else
                    v = a->m_c->m_10;
                a->m_4->m_8->m_50.Push(o, a->m_4->m_8, a->m_c->m_4, a->m_c->m_6, &v, 0xDF);
            }
            break;
        case 0:
            if (o->TestFlag(2))
            {
                C436EB0_Obj* p = o->m_24;
                if (p)
                    p->m_50.MoveToOwner((__w64 unsigned int)p->GetXform(), o);
            }
            break;
        }
    }
}

struct S4331B0_Info
{
    u16 m_0;
    u8 m_2;
    u8 m_3;
    u8 m_mode;
    u8 m_5;
    u16 m_6;
    u8 m_8;
    u8 pad9;
    u16 m_a;
    u16 m_c;
    u8 m_e;
    u8 padf;
    u32 m_10;
    u32 m_14;
    u32 m_18;
    u16 m_1c;
    u16 pad1e;
};
class C4331B0_Game
{
public:
    u32 GetCodeVariable(int code, int a, int b, int c, int d);
    u32 F40ED20();
    u16 F40EFD0();
    u32 F40EFF0();
    void GetLoadedProgression(u32* a, u32* b);
    u8 F40ED90();
    u32 F40EDA0();
    u32 F40ED30();
    u32 F40EDB0();
    u16 F40EE20();
    u8 pad0[PMR_GS_STATE(0x34BA)];
    u8 m_34ba;
};
class NetStateManager_2
{
public:
    u8 pad0[PMR_VIEW_SIZE(0xA8, 0x140)];
    C4331B0_Game* m_a8;
    u8 padac[PMR_VIEW_SIZE(0x510 - 0xAC, 0x5C8 - 0x148)];
    u16 m_510;
    u8 pad512[2];
    u8 m_514;
    S4331B0_Info GetSessionView() const;
};
// FUNCTION: PMR 0x004331B0 // PSP: NetStateManager::GetSessionView() const
S4331B0_Info NetStateManager_2::GetSessionView() const
{
    u32 mode = m_a8->GetCodeVariable(0xCD, 0, 0, 0, 0);
    u32 a = m_a8->F40ED20();
    u16 b = m_a8->F40EFD0();
    u32 c = m_a8->F40EFF0();
    u32 d, e;
    m_a8->GetLoadedProgression(&d, &e);
    u8 f = m_a8->F40ED90();
    u32 g = m_a8->F40EDA0();
    u32 h = m_a8->F40ED30();
    u32 i = m_a8->F40EDB0();
    u16 j = m_a8->F40EE20();
    S4331B0_Info info;
    info.m_0 = m_510;
    info.m_2 = m_514 != 0;
    info.m_3 = m_a8->m_34ba;
    info.m_mode = mode;
    info.m_5 = a;
    info.m_6 = b;
    info.m_8 = c;
    info.m_a = d;
    info.m_c = e;
    info.m_e = f;
    info.m_10 = g;
    info.m_14 = h;
    info.m_18 = i;
    info.m_1c = j;
    return info;
}

class C43DF20_Obj;
struct S43DF20_Hit { u8 pad0[PMR_VIEW_SIZE(0x14, 0x20)]; int m_14; C43DF20_Obj* m_18; u8 pad1c[PMR_VIEW_SIZE(0x80 - 0x1C, 0x70)]; float m_dist; };
class C43DF20_Obj
{
public:
    PMR_V4(a0) PMR_V4(a1) PMR_V1(a20) PMR_THING_DTOR_SLOTS PMR_V1(a21) PMR_V1(a22) PMR_V1(a23) PMR_V4(a3) PMR_V16(b) PMR_V4(c0) PMR_V4(c1) PMR_V4(c2) PMR_V1(d0) PMR_V1(d1)
    virtual float Cast(const Vector* from, const Vector* dir, float best, S43DF20_Hit* hit);
    u8 pad4[PMR_VIEW_SIZE(0x2C, 0x54)];
    u32 m_flags;
    bool TestFlag(int bit) { return (m_flags >> bit) & 1; }
};
struct S43DF20_Entry { u32 m_0; C43DF20_Obj* m_obj; u32 m_8; };
class C43DF20_Grid { public: PMR_V1(a0) PMR_VDTOR_2ND PMR_V1(a1) PMR_V1(a2) PMR_V1(a3) PMR_V4(b) PMR_V4(c) PMR_V1(d0) PMR_V1(d1) PMR_V1(d2) virtual u32 Query(Vector* sphere, u32 mask, S43DF20_Entry* out, u32 max); };
struct S43DF20_Owner { u8 pad0[PMR_THINGMANAGER_DRAWTHING]; C43DF20_Obj* m_11c; };   // ThingManager_Process::m_pDrawThing
#if !defined(_MSC_VER) && __SIZEOF_POINTER__ == 8
static_assert(__builtin_offsetof(S43DF20_Owner, m_11c) == 0x1A0 && __builtin_offsetof(C43DF20_Obj, m_flags) == 0x5C,
              "RayHitsObjects_Aux views: ThingManager_Process / Thing_Base natively");
#endif
class Collisions_Process_10
{
public:
    u8 pad0[PMR_VIEW_SIZE(0x18, 0x1C)];
    u8 m_18;
    u8 pad19[0x20 - 0x19];
    S43DF20_Owner* m_20;
    u8 pad24[4];
    C43DF20_Grid* m_28;
    bool RayHitsObjects_Aux(u32 mask, const Vector* from, const Vector* dir, float* dist, S43DF20_Hit* hit);
};
// FUNCTION: PMR 0x0043DF20 // PSP: Collisions_Process::RayHitsObjects_Aux(unsigned int, Vector*, Vector*, float*, CollisionLib::CollisionInfo*)
bool Collisions_Process_10::RayHitsObjects_Aux(u32 mask, const Vector* from, const Vector* dir, float* dist, S43DF20_Hit* hit)
{
    bool r = false;
    if (m_18 && mask)
    {
        float best = *dist;
        Vector sphere;
        sphere.Scale(*dir, *dist * 0.5f);
        sphere.w = sphere.Magnitude();
        sphere += *from;
        S43DF20_Entry list[0x200];
        u32 n = m_28->Query(&sphere, mask, list, 0x200);
        if (n > 0)
        {
            S43DF20_Entry* e = list;
            for (; n != 0; n--, e++)
            {
                C43DF20_Obj* o = e->m_obj;
                if (o && !o->TestFlag(12) && o != m_20->m_11c)
                {
                    float d = o->Cast(from, dir, best, hit);
                    if (d < 0.0f)
                        d = 0.0f;
                    if (d < *dist)
                    {
                        if (hit)
                        {
                            hit->m_18 = o;
                            hit->m_14 = 0;
                        }
                        best = d;
                    }
                }
            }
        }
        if (best < *dist)
        {
            *dist = best;
            r = true;
        }
    }
    if (hit)
        hit->m_dist = *dist;
    return r;
}

struct S439FA0_Shot
{
    int m_0;
    float m_4;
    u8 pad8[8];
    Vector_Base m_pos;
    Vector_Base m_dir;
    Vector_Base m_vel;
    Quaternion m_rot;
    __w64 int m_50;
    void* m_owner;
    float m_58;
    float m_5c;
    u8 pad60[4];
    u8 m_64;
};
extern "C" int RandomAdd_s32(int lo, int hi);

class C439FA0;
class C439FA0_World { public: void* CreateThing(C439FA0* src, u32 hash, S439FA0_Shot* s); };
struct S439FA0_Weapon { u8 pad0[PMR_VIEW_SIZE(0x40, 0x58)]; int m_count; __w64 int* m_types; };
class C439FA0
{
public:
    virtual void V0(); virtual void V1();
    virtual Matrix* GetXform();
    virtual Vector* GetVelocity();
    u8 pad10[PMR_VIEW_SIZE(8, 0x28)];
    C439FA0_World* m_18;
    u8 pad1c[PMR_VIEW_SIZE(0xC, 0x18)];
    void* m_28;
    u8 pad2c[4];
    u32 m_flags;
    int m_34;
    u8 pad38[PMR_VIEW_SIZE(0xA0 - 0x38, 0xE0 - 0x64)];
    Vector m_a0;
    u8 padb0[0xE0 - 0xB0];
    Matrix m_e0;
    bool TestFlag(int bit) { return (m_flags >> bit) & 1; }
    void Fire(S439FA0_Weapon* w, struct S439FA0_Target* t, const Quaternion* rot);
};
struct S439FA0_Ref { int m_kind; C439FA0* m_obj; C439FA0* Get() { return m_kind == 0 ? m_obj : 0; } };
struct S439FA0_Target { S439FA0_Ref m_a; u8 pad8[0xC]; S439FA0_Ref m_b; };
// FUNCTION: PMR 0x00439FA0
void C439FA0::Fire(S439FA0_Weapon* w, S439FA0_Target* t, const Quaternion* rot)
{
    if (!w || !w->m_count)
        return;
    __w64 int type = w->m_types[RandomAdd_s32(0, w->m_count)];
    if (!type)
        return;
    S439FA0_Shot s;
    s.m_50 = type;
    if (TestFlag(2))
    {
        s.m_pos = *(Vector*)m_e0.m[3];
        (Quaternion_Base&)s.m_dir = m_e0;
    }
    else
    {
        s.m_pos = *(Vector*)GetXform()->m[3];
        s.m_dir = m_a0;
    }
    s.m_vel = *GetVelocity();
    s.m_owner = m_28;
    s.m_64 = TestFlag(27);
    s.m_58 = 0;
    s.m_5c = 0;
    s.m_0 = m_34;
    s.m_4 = 0;
    if (rot)
        s.m_rot = *rot;
    else
        s.m_rot.Identity();
    if (t)
    {
        if (t->m_a.m_kind == 0 && t->m_a.m_obj && t->m_a.m_obj != this)
            s.m_owner = t->m_a.m_obj->m_28;
        else if (t->m_b.m_kind == 0 && t->m_b.m_obj && t->m_b.Get() != this)
            s.m_owner = t->m_b.Get()->m_28;
    }
    m_18->CreateThing(this, 0x129960A0, &s);
}

struct S438550_Pair { int m_0; int m_4; S438550_Pair() { m_0 = 0; m_4 = 0; } };
struct S438550_Kind { u8 pad[PMR_VIEW_SIZE(0x24, 0x38)]; float m_height; };
struct S438550_Rec
{
    int m_0;
    int m_4;
    u8 pad8[8];
    float m_10[4];
    Vector_Base m_pos;
    float m_30[3];
    u8 pad3c[4];
    S438550_Kind* m_kind;
    float m_44;
    u8 m_48;
    u8 pad49[3];
    S438550_Pair m_4c;
};
class C438550_Inst { public: u8 pad[PMR_THING_FLAGS]; u32 m_flags; };
class C438550_Obj { public: PMR_V4(a0) PMR_V4(a1) PMR_V1(a20) PMR_THING_DTOR_SLOTS PMR_V1(a21) PMR_V1(a22) PMR_V1(a23) PMR_V4(a3) PMR_V16(b) PMR_V16(c) PMR_V1(d0) PMR_V1(d1) virtual void Attach(C438550_Inst* i); };
struct S438550_Key { u8 pad[PMR_VIEW_SIZE(8, 0xC)]; C438550_Inst* m_8; };
class C438550_Pool { public: void CreateTile(S438550_Key* key, int a); };
class C438550_World { public: u8 pad[PMR_VIEW_SIZE(0xF8, 0x158)]; C438550_Pool* m_f8; C438550_Inst* CreateThing(__w64 int a, u32 hash, S438550_Rec* r); };
struct S438550_Node { u8 pad[8]; C438550_Obj* m_8; };
struct S438550_Src { S438550_Key* m_0; S438550_Kind* m_4; u8 pad8; u8 m_9; u8 m_a; };
class ActionManager_Process_8
{
public:
    u8 pad0[PMR_ACTMGR_20];
    C438550_World* m_20;
    S438550_Node* GetSelectedTACTile(S438550_Key* key, int* iter, void* f);
    void ModifyInventory(S438550_Src* src, void* f);
};
// FUNCTION: PMR 0x00438550 // PSP: ActionManager_Process::ModifyInventory(TACScript_A_ModifyInventory*, WGX_TileBase*)
void ActionManager_Process_8::ModifyInventory(S438550_Src* src, void* f)
{
    if (!m_20)
        return;
    int iter = 0;
    for (S438550_Node* n = GetSelectedTACTile(src->m_0, &iter, f); n; n = GetSelectedTACTile(src->m_0, &iter, f))
    {
        C438550_Obj* obj = n->m_8;
        if (obj)
        {
            switch (src->m_a)
            {
            case 1:
            {
                C438550_Inst* inst;
                switch (src->m_9)
                {
                case 2:
                {
                    S438550_Rec r;
                    r.m_pos.Zero();
                    r.m_pos.y += src->m_4->m_height;
                    r.m_kind = src->m_4;
                    r.m_30[0] = 0;
                    r.m_30[1] = 0;
                    r.m_30[2] = 0;
                    r.m_10[3] = 1.0f;
                    r.m_10[0] = 0;
                    r.m_10[1] = 0;
                    r.m_10[2] = 0;
                    r.m_44 = 0;
                    r.m_0 = 0;
                    r.m_4 = 0;
                    r.m_48 = 1;
                    inst = m_20->CreateThing(0, 0x129B0D7B, &r);
                    if (!inst)
                        continue;
                    inst->m_flags |= 0x800;
                    break;
                }
                case 1:
                    if (!src->m_0->m_8 && m_20->m_f8)
                        m_20->m_f8->CreateTile(src->m_0, 1);
                    inst = src->m_0->m_8;
                    break;
                default:
                    continue;
                }
                if (inst)
                {
                    obj->Attach(inst);
                    ((Thing_Base*)inst)->Release();
                }
            }
            }
        }
    }
}

class C436AB0_Value
{
public:
    PMR_V4(a0) PMR_V4(a1) PMR_V1(a20) PMR_THING_DTOR_SLOTS PMR_V1(a21) PMR_V1(a22) PMR_V1(a23) PMR_V4(a3) PMR_V4(c) PMR_V4(d) PMR_V1(e0) PMR_V1(e1) PMR_V1(e2) PMR_V1(e3) PMR_V1(e4) PMR_V1(e5)
    virtual int GetValue();
    virtual void SetValue(int v, int a);
    virtual int GetMax();
};
struct S436AB0_Op { u8 pad[8]; u8 m_op; u8 m_absolute; u8 pada[2]; float m_amount; };
class C436AB0
{
public:
    void Apply(C436AB0_Value* o, S436AB0_Op* op);
};

// FUNCTION: PMR 0x00436AB0
void C436AB0::Apply(C436AB0_Value* o, S436AB0_Op* op)
{
    float v = op->m_amount;
    if (!op->m_absolute)
        v = o->GetMax() * (op->m_amount * 0.01f);
    switch (op->m_op)
    {
    case 4:
        o->SetValue((int)v, 0);
        break;
    case 0:
        o->SetValue(o->GetValue() + (int)v, 0);
        break;
    case 1:
        o->SetValue(o->GetValue() - (int)v, 0);
        break;
    case 2:
        o->SetValue((int)(o->GetValue() * v), 0);
        break;
    case 3:
        if (v != 0.0f)
            o->SetValue((int)(o->GetValue() / v), 0);
        break;
    case 6:
        o->SetValue(o->GetMax(), 0);
        break;
    case 7:
        o->SetValue(0, 0);
        break;
    }
}

extern "C" float RandomNumberGenerator_GetRandomFloat(float lo, float hi);
struct S437200_Var { u8 pad0[4]; void* m_key; u8 pad8[PMR_VIEW_SIZE(0x18, 0x20)]; float m_value; };
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || __builtin_offsetof(S437200_Var, m_value) == 0x30, "S437200_Var: TACScript_Variable::m_value natively");
#endif
struct S437200_Range { float m_lo; float m_hi; };
struct S437200_Node;
struct S437200_Op
{
    S437200_Var* m_var;
    union
    {
        float m_const;
        S437200_Range* m_range;
        S437200_Var* m_src;
    };
    u8 m_mode;
    u8 m_op;
    u8 m_source;
};
class C437200_Watch { public: void ClampWrapVariable(S437200_Var* v); };
struct S437200_World { u8 pad[PMR_VIEW_SIZE(0xD8, 0x118)]; C437200_Watch* m_d8; };
class ActionManager_Process_9
{
public:
    u8 pad0[PMR_ACTMGR_20];
    S437200_World* m_20;
    S437200_Node* GetSelectedTACTile(void* key, int* iter, void* f);
    void QueryCodeVariable(S437200_Var* v, S437200_Node* n, float* value, int set);
    void ModifyValue(S437200_Op* op, void* f);
};

// FUNCTION: PMR 0x00437200 // PSP: ActionManager_Process::ModifyValue(TACScript_A_ModifyValue*, WGX_TileBase*)
void ActionManager_Process_9::ModifyValue(S437200_Op* op, void* f)
{
    float cur;
    float v = 0;
    int iter;
    switch (op->m_source)
    {
    case 0:
        v = op->m_const;
        break;
    case 1:
        v = RandomNumberGenerator_GetRandomFloat(op->m_range->m_lo, op->m_range->m_hi);
        break;
    case 2:
        v = op->m_src->m_value;
        break;
    case 3:
    {
        S437200_Node* n = GetSelectedTACTile(op->m_src->m_key, &iter, f);
        QueryCodeVariable(op->m_src, n, &v, 0);
        break;
    }
    }
    if (op->m_mode == 2)
    {
        u32 count = 0;
        iter = 0;
        S437200_Node* n;
        do
        {
            n = op->m_var->m_key ? GetSelectedTACTile(op->m_var->m_key, &iter, f) : 0;
            QueryCodeVariable(op->m_var, n, &cur, 0);
            if (!n && count > 0)
                return;
            switch (op->m_op)
            {
            case 0: cur += v; break;
            case 1: cur -= v; break;
            case 2: cur *= v; break;
            case 3: if (v != 0.0f) cur /= v; break;
            case 4: cur = v; break;
            case 6: cur = 1.0f; break;
            case 7: cur = 0.0f; break;
            }
            QueryCodeVariable(op->m_var, n, &cur, 1);
            count++;
        } while (n);
    }
    else
    {
        S437200_Var* var = op->m_var;
        float x = var->m_value;
        switch (op->m_op)
        {
        case 0: x += v; break;
        case 1: x -= v; break;
        case 2: x *= v; break;
        case 3: if (v != 0.0f) x /= v; break;
        case 4: x = v; break;
        case 6: x = 1.0f; break;
        case 7: x = 0.0f; break;
        }
        var->m_value = x;
        if (m_20 && m_20->m_d8)
            m_20->m_d8->ClampWrapVariable(op->m_var);
    }
}

class S4367B0_Kart
{
public:
    PMR_V1(a0) PMR_V1(a1) PMR_V1(a2)
    virtual Vector* GetVel();
    PMR_V4(b0) PMR_V1(b10) PMR_THING_DTOR_SLOTS PMR_V1(b11) PMR_V1(b12) PMR_V1(b13) PMR_V4(b2) PMR_V4(b3) PMR_V4(c0) PMR_V4(c1) PMR_V1(d0) PMR_V1(d1)
    virtual int GetInt();
    virtual void SetInt(int v, int a);
};
struct S4367B0_Team { u8 pad0[PMR_THING_TEAM]; int m_34; };
struct S4367B0_Racer { u8 pad0[PMR_PLAYER_THING]; S4367B0_Team* m_44; u8 pad48[PMR_PLAYER_NUM - PMR_PLAYER_THING - sizeof(void*)]; int m_4c; };
#if !defined(_MSC_VER) || defined(__clang__)
static_assert(__builtin_offsetof(S4367B0_Team, m_34) == PMR_THING_TEAM && __builtin_offsetof(S4367B0_Racer, m_44) == PMR_PLAYER_THING
              && __builtin_offsetof(S4367B0_Racer, m_4c) == PMR_PLAYER_NUM, "S4367B0 views: Thing_Base / Player_Base");
#endif
struct S4367B0_Obj { u8 pad0[8]; S4367B0_Kart* m_8; };
struct S4367B0_FVar { u8 pad0[PMR_VIEW_SIZE(0x20, 0x30)]; float m_20; };
struct S4367B0_Operands { u8 m_0; u8 m_1; u8 pad2[2]; float m_4; S4367B0_FVar* m_8; float m_c; S4367B0_FVar* m_10; };
struct S4367B0_Var { u8 pad0[PMR_VIEW_SIZE(8, 0x10)]; int m_8; S4367B0_Operands* m_c; };
class S4367B0_Rules
{
public:
    void SetCodeVariable(int code, u32 a, int v, int c, u32 d, int e);
    u32 GetCodeVariable(int code, u32 a, int b, u32 c, int d);
};
struct S4367B0_Owner { u8 pad0[PMR_VIEW_SIZE(0xBC, 0xE0)]; void* m_bc; };
class ActionManager_Process_10
{
public:
    u8 pad0[PMR_ACTMGR_20];
    S4367B0_Owner* m_20;
    S4367B0_Rules* m_24;
    void QueryCodeVariable(S4367B0_Var* v, S4367B0_Obj* o, float* val, bool set);
};
// FUNCTION: PMR 0x004367B0 // PSP: ActionManager_Process::QueryCodeVariable(TACScript_A_CodeVariable*, WGX_TileBase*, float*, char)
void ActionManager_Process_10::QueryCodeVariable(S4367B0_Var* v, S4367B0_Obj* o, float* val, bool set)
{
    S4367B0_Racer* r = 0;
    S4367B0_Kart* k = 0;
    if (o && m_20 && (k = o->m_8) != 0 && m_20->m_bc)
        r = *(S4367B0_Racer**)((u8*)k + PMR_THING_PLAYER);
    int kind = v->m_8;
    switch (kind)
    {
    case 1:
    case 4:
        if (!o || !k)
        {
            *val = 0.0f;
            return;
        }
        if (set)
        {
            switch (kind)
            {
            case 1:
                k->SetInt((int)*val, 0);
                return;
            case 4:
                k->GetVel()->Normalize();
                *k->GetVel() *= *val;
                return;
            }
        }
        else
        {
            switch (kind)
            {
            case 1:
                *val = (float)k->GetInt();
                return;
            case 4:
                *val = k->GetVel()->MagnitudeSquared();
                return;
            }
        }
        break;
    case 2:
    case 3:
        if ((!o || !k || !r) && !set)
        {
            *val = 0.0f;
            return;
        }
        break;
    default:
        if (m_24)
        {
            S4367B0_Operands* p = v->m_c;
            int extra = 0;
            if (r && r->m_44)
                extra = r->m_44->m_34;
            u32 a;
            switch (p->m_0)
            {
            case 0: a = (int)p->m_4; break;
            case 1: a = (int)p->m_8->m_20; break;
            case 2: if (r) a = r->m_4c; else a = 0; break;
            default: a = 0; break;
            }
            u32 b;
            switch (p->m_1)
            {
            case 0: b = (int)p->m_c; break;
            case 1: b = (int)p->m_10->m_20; break;
            case 2: if (r) b = r->m_4c; else b = 0; break;
            default: b = 0; break;
            }
            if (set)
            {
                m_24->SetCodeVariable(kind, a, (int)*val, extra, b, 0);
                return;
            }
            *val = (float)m_24->GetCodeVariable(kind, a, 0, b, 0);
        }
        break;
    }
}

struct S432E90_Args { u32 w[8]; };
class S432E90_Ctl
{
public:
    virtual void V0();
#if !defined(_MSC_VER)
    virtual void V0b();
#endif
    virtual void Open();
    virtual void Close();
    virtual void Back();
    virtual void SetText(__w64 int id, int n);
    virtual void V5();
    virtual void Next();
    virtual void Prev();
    virtual void Select();
    virtual void Toggle();
    virtual void SetB(int on);
    virtual void V11();
    virtual void V12();
    virtual void SetA(int on);
    virtual void Reset();
    virtual void V15();
    virtual void Up();
    virtual void Down();
    void Forward(S432E90_Args a) PMR_NATIVE_SYMBOL("_ZN8NetLobby4JoinE8GameDesc");
};
class S432E90_Ui
{
public:
    PMR_V1(a00) PMR_VDTOR_2ND PMR_V1(a01) PMR_V1(a02) PMR_V1(a03) PMR_V4(a1) PMR_V4(a2) PMR_V4(a3) PMR_V1(b0) PMR_V1(b1) PMR_V1(b2)
    virtual S432E90_Ctl* Get19();
    virtual S432E90_Ctl* Get20();
    virtual S432E90_Ctl* Get21();
    virtual S432E90_Ctl* Get22();
    virtual S432E90_Ctl* Get23();
    virtual S432E90_Ctl* Get24();
    virtual void V25();
    virtual S432E90_Ctl* Get26();
    virtual S432E90_Ctl* Get27();
    virtual S432E90_Ctl* Get28();
    virtual S432E90_Ctl* Get29();
};
class NetStateManager_3
{
public:
#if defined(_MSC_VER)
    u8 pad0[0x8C];
    int m_8c;
    u8 pad90[0xB4 - 0x90];
    S432E90_Ui* m_b4;
#else
    u8 pad0[0x108];
    __w64 int m_8c;            // the Network_Process pointer
    u8 pad90[0x158 - 0x110];
    S432E90_Ui* m_b4;
#endif
    void ProcessCommand(int cmd, S432E90_Args a);
};
#if !defined(_MSC_VER)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(__builtin_offsetof(NetStateManager_3, m_8c) == __builtin_offsetof(NetStateManager, m_network)
              && __builtin_offsetof(NetStateManager_3, m_b4) == __builtin_offsetof(NetStateManager, m_state), "NetStateManager_3: NetStateManager");
#pragma clang diagnostic pop
#endif
// FUNCTION: PMR 0x00432E90 // PSP: NetStateManager::ProcessCommand(PMR_NETWORK_COMMAND, sbi::net::EndPoint)
void NetStateManager_3::ProcessCommand(int cmd, S432E90_Args a)
{
    switch (cmd)
    {
    case 1:
        if (m_b4->Get19())
            m_b4->Get19()->Open();
        break;
    case 2:
        if (m_b4->Get20())
            m_b4->Get20()->Close();
        break;
    case 3:
        if (m_b4->Get21())
        {
            __w64 int id = m_8c + PMR_NETPROC_NAME;
            m_b4->Get21()->SetText(id, 4);
        }
        break;
    case 4:
        if (m_b4->Get21())
            m_b4->Get21()->Back();
        break;
    case 5:
        if (m_b4->Get21())
            m_b4->Get21()->Forward(a);
        break;
    case 6:
        if (m_b4->Get22())
            m_b4->Get22()->Next();
        break;
    case 7:
        if (m_b4->Get23())
            m_b4->Get23()->Prev();
        break;
    case 8:
        if (m_b4->Get24())
            m_b4->Get24()->Select();
        break;
    case 9:
        if (m_b4->Get26())
            m_b4->Get26()->SetA(1);
        break;
    case 10:
        if (m_b4->Get26())
            m_b4->Get26()->SetA(0);
        break;
    case 11:
        if (m_b4->Get27())
            m_b4->Get27()->Toggle();
        break;
    case 14:
        if (m_b4->Get26())
            m_b4->Get26()->SetB(1);
        break;
    case 15:
        if (m_b4->Get26())
            m_b4->Get26()->SetB(0);
        break;
    case 12:
        if (m_b4->Get28())
            m_b4->Get28()->Up();
        break;
    case 13:
        if (m_b4->Get29())
            m_b4->Get29()->Down();
        break;
    case 16:
        if (m_b4->Get26())
            m_b4->Get26()->Reset();
        break;
    }
}

struct S4389B0_Action { u8 pad0[PMR_VIEW_SIZE(4, 0x8)]; int m_4; u8 pad8[PMR_VIEW_SIZE(4, 0xC)]; void* m_c; };
class S4389B0_Table { public: void* GetTileByID(u32 key, u32 id); };
class S4389B0_Kart
{
public:
    PMR_V4(a0) PMR_V4(a1) PMR_V1(a20) PMR_THING_DTOR_SLOTS PMR_V1(a21) PMR_V1(a22) PMR_V1(a23) PMR_V4(a3) PMR_V1(b0) PMR_V1(b1)
    virtual u32 Key();
    u8 pad4[0xD0 - 4];
    u32 m_d0;
};
class S4389B0_Racer
{
public:
    PMR_V1(v0) PMR_VDTOR_2ND PMR_V1(v1) PMR_V1(v2) PMR_V1(v3)
    virtual __w64 int IsActive();
    u8 pad4[PMR_VIEW_SIZE(8, 0x10)];
    void* m_c;
    u8 pad10[PMR_VIEW_SIZE(0xC, 0x18)];
    S4389B0_Racer* m_1c;
    u8 pad20[PMR_VIEW_SIZE(0x24, 0x28)];
    S4389B0_Kart* m_44;
};
struct S4389B0_List { u8 pad0[PMR_VIEW_SIZE(0x2C, 0x40)]; S4389B0_Racer* m_2c; };
class S4389B0_Hud
{
public:
    bool MissionObjectives_SaveState();
    void Apply(void* c);
    void Show(int id);
    void ResetSlots();
};
struct S4389B0_Game
{
    u8 pad0[PMR_VIEW_SIZE(0xBC, 0xE0)];
    S4389B0_List* m_bc;
    u8 padc0[PMR_VIEW_SIZE(0xD8 - 0xC0, 0x30)];
    S4389B0_Hud* m_d8;
    u8 paddc[PMR_VIEW_SIZE(0xF8 - 0xDC, 0x38)];
    S4389B0_Table* m_f8;
};
class S4389B0_Call { public: bool RestoreState(); };
class S4389B0_Src { public: virtual S4389B0_Call* Get(); };
struct S4389B0_State { u8 pad0[4]; S4389B0_Src* m_4; };
struct S4389B0_Show { u8 m_0; u8 m_1; u8 pad2[2]; int m_4; };
class ActionManager_Process_11
{
public:
    PMR_V1(a0) PMR_VDTOR_2ND PMR_V1(a1) PMR_V1(a2) PMR_V1(a3) PMR_V4(b) PMR_V4(c) PMR_V1(d0) PMR_V1(d1) PMR_V1(d2)
    virtual void Custom(void* d, __w64 int f);
    u8 pad4[PMR_ACTMGR_1C - sizeof(void*)];
    S4389B0_State* m_1c;
    S4389B0_Game* m_20;
    void MaybeNotify(void* d, __w64 int f);
    void Control(void* d, __w64 int f);
    void DisplayMessage(void* d, __w64 int f);
    void GameControls(void* d, __w64 int f);
    void HandleAttach(void* d, __w64 int f);
    void InterfaceControls(void* d, __w64 int f);
    void ModifyValue(void* d, __w64 int f);
    void PlayerControls(void* d, void* target);
    void OnEvent(void* d, __w64 int f);
    void Handle(void* d, __w64 int f);
    void Teleport(void* d, __w64 int f);
    void Assign(void* d, __w64 int f);
    void ChangeControl(void* d, __w64 int f);
    void ModifyInventory(void* d, __w64 int f);
    void MusicControls(void* d, __w64 int f);
    void FireAll(void* d, __w64 int f);
    void Apply438910(void* d, __w64 int f);
    void ActivateAction(S4389B0_Action* a, __w64 int f);
};
// FUNCTION: PMR 0x004389B0 // PSP: ActionManager_Process::ActivateAction(TACScript_Action*, WGX_TileBase*)
void ActionManager_Process_11::ActivateAction(S4389B0_Action* a, __w64 int f)
{
    switch (a->m_4)
    {
    case 1:
        ChangeControl(a->m_c, f);
        break;
    case 2:
        Custom(a->m_c, f);
        break;
    case 3:
        DisplayMessage(a->m_c, f);
        break;
    case 5:
        GameControls(a->m_c, f);
        break;
    case 6:
        InterfaceControls(a->m_c, f);
        break;
    case 7:
        ModifyInventory(a->m_c, f);
        break;
    case 8:
        ModifyValue(a->m_c, f);
        break;
    case 9:
        MusicControls(*(void**)a->m_c, f);
        break;
    case 22:
        HandleAttach(a->m_c, f);
        break;
    case 10:
        if (f == 0)
        {
            for (S4389B0_Racer* r = m_20->m_bc->m_2c; r; r = r->m_1c)
            {
                if (r->IsActive())
                {
                    if (r->m_c)
                    {
                        PlayerControls(a->m_c, r->m_c);
                        return;
                    }
                    S4389B0_Kart* k = r->m_44;
                    S4389B0_Table* t;
                    if (k && (t = m_20->m_f8) != 0)
                    {
                        u32 id = k->m_d0;
                        void* e = t->GetTileByID(k->Key(), id);
                        if (e)
                        {
                            PlayerControls(a->m_c, e);
                            return;
                        }
                    }
                }
            }
        }
        else
            PlayerControls(a->m_c, (void*)f);
        break;
    case 24:
        FireAll(a->m_c, f);
        break;
    case 11:
        Handle(a->m_c, f);
        break;
    case 12:
        Apply438910(a->m_c, f);
        break;
    case 14:
        Teleport(a->m_c, f);
        break;
    case 17:
        MaybeNotify(a->m_c, f);
        break;
    case 16:
        OnEvent(a->m_c, f);
        break;
    case 18:
        {
            int* d = (int*)a->m_c;
            if (*d == 0)
            {
                if (m_20 && m_20->m_d8)
                    m_20->m_d8->MissionObjectives_SaveState();
            }
            else if (*d == 1)
            {
                S4389B0_State* st = m_1c;
                if (st)
                    st->m_4->Get()->RestoreState();
            }
        }
        break;
    case 19:
        m_20->m_d8->Apply(a->m_c);
        break;
    case 20:
        Assign(a->m_c, f);
        break;
    case 21:
        Control(a->m_c, f);
        break;
    case 23:
        {
            S4389B0_Show* s = (S4389B0_Show*)a->m_c;
            if (s->m_1)
                m_20->m_d8->ResetSlots();
            switch (s->m_0)
            {
            case 0:
                m_20->m_d8->ResetSlots();
                break;
            case 1:
                m_20->m_d8->Show(s->m_4);
                break;
            }
        }
        break;
    }
}

struct S439C30_Zone : public Vector { u8 m_10; u8 m_11; u16 m_12; };
struct S439C30_Reg { u8 pad0[PMR_VOLUME_PARAMS]; S439C30_Zone* m_4c; };
class S439C30_Mgr { public: S439C30_Reg* IsPointWithinForceBox(const void* pos); };
struct S439C30_World { u8 pad0[PMR_VIEW_SIZE(0xB0, 0xC8)]; __w64 int m_b0; u8 padb4[PMR_VIEW_SIZE(0xEC - 0xB4, 0x140 - 0xD0)]; S439C30_Mgr* m_ec; };   // ThingManager_Process: m_pProcessManager, m_pVolumes
class Thing_Base_27
{
public:
    PMR_V1(v0) PMR_V1(v1)
    virtual Matrix* GetInfo();
    virtual Vector* GetVel();
    PMR_V1(a00) PMR_V1(a01) PMR_V1(a02) PMR_V1(a03) PMR_V1(a10)
#if !defined(_MSC_VER)
    virtual ~Thing_Base_27();
#endif
    PMR_V1(a11) PMR_V1(a12) PMR_V1(a13) PMR_V1(a20) PMR_V1(a21) PMR_V1(a22) PMR_V1(a23) PMR_V1(a30) PMR_V1(a31) PMR_V1(a32) PMR_V1(a33) PMR_V4(b) PMR_V1(c0) PMR_V1(c1)
    virtual bool IsFrozen();
    u8 pad4[PMR_VIEW_SIZE(0x14, 0x28)];
    S439C30_World* m_18;
    u8 pad1c[PMR_VIEW_SIZE(0x30 - 0x1C, 0x5C - 0x38)];
    struct { u32 lo : 19; u32 inZone : 1; u32 hi : 12; } m_30;
    S439C30_Zone* CollideWithForceBoxes();
};
// FUNCTION: PMR 0x00439C30 // PSP: Thing_Base::CollideWithForceBoxes()
S439C30_Zone* Thing_Base_27::CollideWithForceBoxes()
{
    S439C30_Zone* z = 0;
    if (m_18->m_b0 != 0)
    {
        S439C30_Mgr* g = m_18->m_ec;
        if (g != 0)
        {
            S439C30_Reg* r = g->IsPointWithinForceBox(&GetInfo()->m[3][0]);
            m_30.inZone = 0;
            if (r != 0)
            {
                z = r->m_4c;
                u32 f = m_30.inZone;
                if (z->m_11 && !IsFrozen())
                {
                if (z->m_10)
                {
                    if (!f)
                    {
                        switch (z->m_12)
                        {
                        case 0:
                        {
                            Vector v;
                            v = *GetVel();
                            float len = z->Magnitude();
                            v.Normalize();
                            GetVel()->x += v.x * len;
                            GetVel()->y += v.y * len;
                            GetVel()->z += v.z * len;
                            break;
                        }
                        case 1:
                            GetVel()->x += z->x;
                            GetVel()->y += z->y;
                            GetVel()->z += z->z;
                            m_30.inZone = 1;
                            return z;
                        case 2:
                        {
                            Vector v;
                            v = *GetVel();
                            Vector d;
                            d = *z;
                            v.Normalize();
                            d.Normalize();
                            float k = DotProduct(v, d);
                            if (k > 0.0f)
                            {
                                GetVel()->x += k * z->x;
                                GetVel()->y += k * z->y;
                                GetVel()->z += k * z->z;
                                m_30.inZone = 1;
                                return z;
                            }
                            break;
                        }
                        }
                    }
                    m_30.inZone = 1;
                    return z;
                }
                switch (z->m_12)
                {
                case 0:
                {
                    Vector v;
                    v = *GetVel();
                    float len = z->Magnitude();
                    GetVel()->x += v.x * len;
                    GetVel()->y += v.y * len;
                    GetVel()->z += v.z * len;
                    break;
                }
                case 1:
                    GetVel()->x += z->x;
                    GetVel()->y += z->y;
                    GetVel()->z += z->z;
                    return z;
                case 2:
                {
                    Vector v;
                    v = *GetVel();
                    Vector d;
                    d = *z;
                    v.Normalize();
                    d.Normalize();
                    float k = DotProduct(v, d);
                    if (k > 0.0f)
                    {
                        GetVel()->x += k * z->x;
                        GetVel()->y += k * z->y;
                        GetVel()->z += k * z->z;
                        return z;
                    }
                    break;
                }
                }

                }
            }
        }
    }
    return z;
}

class Thing_Projectile;
struct S432710_Entry { u8 pad0[4]; Thing_Projectile* m_4; u8 pad8[4]; };
struct S432710_Hit
{
    u8 pad0[4];
    Thing_Projectile* m_4;
    u8 pad8[0x10];
    Thing_Projectile* m_18;
    u8 pad1c[0x14];
    Vector_Base m_pos;
    Vector_Base m_dir;
    u8 pad50[0x40];
};
class S432710_Grid
{
public:
    PMR_V1(a00) PMR_VDTOR_2ND PMR_V1(a01) PMR_V1(a02) PMR_V1(a03) PMR_V4(a1) PMR_V4(a2) PMR_V4(a3) PMR_V1(b0)
    virtual u32 Query(const Vector* from, const Vector* to, int key, S432710_Entry* out, int max);
};
struct S432710_GridRef { u8 pad0[PMR_VIEW_SIZE(0xB8, 0xD8)]; S432710_Grid* m_b8; };
struct S432710_Def { u8 pad0[PMR_VIEW_SIZE(0x14, 0x24)]; int m_14; };
class S432710_World
{
public:
    S432710_Def* GetThingTypeData(u32 hash);
    u8 pad0[PMR_VIEW_SIZE(0xB8, 0xD8)];
    S432710_Grid* m_b8;
};
void ProcessCrittersForProjectile(__w64 int a, Thing_Projectile* o);
class Thing_Projectile
{
public:
    PMR_V1(v0) PMR_V1(v1)
    virtual Matrix* GetBody();
    virtual Vector* GetVel();
    PMR_V1(a00) PMR_V1(a01) PMR_V1(a02) PMR_V1(a03) PMR_V1(a10)
#if !defined(_MSC_VER)
    virtual ~Thing_Projectile();
#endif
    PMR_V1(a11) PMR_V1(a12) PMR_V1(a13) PMR_V1(a20) PMR_V1(a21) PMR_V1(a22) PMR_V1(a23) PMR_V1(a30) PMR_V1(a31) PMR_V1(a32) PMR_V1(a33) PMR_V4(b) PMR_V4(c) PMR_V1(d0) PMR_V1(d1)
    virtual int IsLive();
    PMR_V1(e0) PMR_V1(e1) PMR_V1(e2)
    virtual int V88();
    PMR_V1(e3)
    virtual float GetMass();
    PMR_V4(f) PMR_V4(g) PMR_V1(g4) PMR_V1(g5) PMR_V1(g6)
    virtual void Hit(S432710_Hit* h, float impulse, int k);
    PMR_V16(h) PMR_V16(i)
#if !defined(_MSC_VER)
    virtual bool IsOfType(u32 id); virtual u32 GetTypeID();
#endif
    virtual void OnBump(Thing_Projectile* other);
    u8 pad4[PMR_VIEW_SIZE(0x14, 0x28)];
    S432710_World* m_18;
    u8 pad1c[PMR_VIEW_SIZE(0x31 - 0x1C, PMR_THING_FLAGS + 1 - 0x38)];
    u8 m_31;
};
#if defined(__LP64__) || defined(_WIN64)
static_assert(__builtin_offsetof(Thing_Projectile, m_18) == 0x30 && __builtin_offsetof(Thing_Projectile, m_31) == PMR_THING_FLAGS + 1,
              "Thing_Projectile: Thing_Base's m_pThingManager and m_thingFlags natively");
#endif
class ProcessManager;
class ThingSource_Projectile_Game
{
public:
#if defined(_MSC_VER)
    virtual void PreMove_Finish(ProcessManager* processes, Thing_Projectile* projectile);
#else
    void PreMove_Finish_(ProcessManager* processes, Thing_Projectile* projectile);
#endif
};
// FUNCTION: PMR 0x00432710 // PSP: ThingSource_Projectile_Game::PreMove_Finish(ProcessManager*, Thing_Projectile*)
#ifdef _MSC_VER
void ThingSource_Projectile_Game::PreMove_Finish(ProcessManager* processes, Thing_Projectile* o)
#else
void ThingSource_Projectile_Game::PreMove_Finish_(ProcessManager* processes, Thing_Projectile* o)
#endif
{
    ProcessCrittersForProjectile((__w64 int)processes, o);
    Vector* v = o->GetVel();
    Vector* f = (Vector*)o->GetBody()->m[2];
    float speed = DotProduct(*f, *v);
    Vector next;
    next.ScaleAdd(*(Vector*)o->GetBody()->m[3], *o->GetVel(), g_fDeltaTimeSec);
    int keys[8];
    keys[0] = o->m_18->GetThingTypeData(0x18721B16)->m_14;
    S432710_Hit hit;
    S432710_Entry found[0x80];
    for (u32 k = 0; k < 1; k++)
    {
        S432710_Grid* grid = o->m_18->m_b8;
        u32 n = grid->Query((Vector*)o->GetBody()->m[3], &next, keys[k], found, 0x80);
        Thing_Projectile* owner = (Thing_Projectile*)((Thing_Base*)o)->GetSource();
        float best = -1.0f;
        u32 bi = (u32)-1;
        for (u32 i = 0; i < n; i++)
        {
            Thing_Projectile* c = found[i].m_4;
            if (c && c != owner && c->IsLive() > 0)
            {
                float d = ((Vector*)o->GetBody()->m[3])->DistanceSquared(*(Vector*)c->GetBody()->m[3]);
                if (bi == (u32)-1 || d < best)
                {
                    best = d;
                    bi = i;
                }
            }
        }
        if (bi != (u32)-1)
        {
            Thing_Projectile* c;
            float imp = speed * 0.01f / (1.0f / o->GetMass() + 1.0f / (c = found[bi].m_4)->GetMass());
            hit.m_pos.x = c->GetBody()->m[3][0];
            hit.m_pos.y = c->GetBody()->m[3][1];
            hit.m_pos.z = c->GetBody()->m[3][2];
            ((Plane_Base&)hit.m_dir)(*(Vector*)o->GetBody()->m[2], 1.0f);
            hit.m_4 = o;
            hit.m_18 = c;
            o->OnBump(c);
            c->Hit(&hit, -imp, o->V88());
            o->GetVel()->x = 0;
            o->GetVel()->y = 0;
            o->GetVel()->z = 0;
            ((Thing_Base*)o)->Release();
            o->m_31 |= 0x10;
            return;
        }
    }
}

struct S43D4E0_Cell { u8 pad0[PMR_VIEW_SIZE(0x30, 0x40)]; };
struct S43D4E0_Grid
{
    u8 pad0[0x20];
    S43D4E0_Cell* m_20;
    u8 pad24[0x34 - 0x24];
    union { int m_34; volatile int m_34v; };
    int m_38;
    int m_3c;
    int* m_40;
};
class C43D4E0
{
public:
    S43D4E0_Grid* m_0;
    S43D4E0_Cell* Lookup(int x, int y, int z);
};
// FUNCTION: PMR 0x0043D4E0 // STANDIN: volatile union alias m_34v for the bound test
S43D4E0_Cell* C43D4E0::Lookup(int x, int y, int z)
{
    S43D4E0_Grid* g = m_0;
    if (g && x >= 0 && x < g->m_34v && y >= 0 && y < g->m_38 && z >= 0 && z < g->m_3c)
        return &g->m_20[g->m_40[(g->m_3c * y + z) * g->m_34 + x]];
    return 0;
}

struct S436FE0_Handle
{
    float m_0;
    float m_4;
    S436FE0_Handle() { m_0 = 0.0f; m_4 = 0.0f; }
    S436FE0_Handle(const S436FE0_Handle& o) { const volatile S436FE0_Handle& v = o; m_0 = v.m_0; m_4 = v.m_4; }
};
class C436FE0_Menu
{
public:
    PMR_V1(a0) PMR_VDTOR_2ND PMR_V1(a1) PMR_V1(a2) PMR_V1(a3) PMR_V4(b) PMR_V4(c)
    virtual int GetMode();
    u8 pad4[PMR_VIEW_SIZE(0xC94B8 - 4, 0xF99EC - 8)];
    int m_c94b8;
    void ReleaseInterface(class Script_Interface* iface);
#if defined(_MSC_VER)
    void InterfacePlay(__w64 int id, u8 a, __w64 int b, S436FE0_Handle h, __w64 unsigned int owner);
#else
    void InterfacePlay(__w64 int id, bool a, __w64 int b, S436FE0_Handle h, __w64 unsigned int owner) PMR_NATIVE_SYMBOL("_ZN24InterfaceManager_Process13InterfacePlayEybPK11C456B30_Ops12C454370_Timey");
#endif
    void ReleaseAllInterfaces();
    void SetStateAllInterfaces(int a);
    int GetInterfaceID(__w64 int id);
    void SetState(int idx, int a);
    void ReleaseInterface(unsigned int idx);
    void CacheInterfaceKill(__w64 int id);
    void InterfaceUpdateData(int idx, __w64 int v);
};
class C436FE0_Loader
{
public:
    void StallWhileLoadingThreadRunning();
    u32 LoadDataPack(__w64 int id, int a, int key, char b, int c);
    u32 GetPackID(__w64 int id, int a, int key);
    void ReleaseDataPack(u32 h, int a, int b);
};
struct S436FE0_Ui { u8 pad[PMR_VIEW_SIZE(0x24, 0x30)]; C436FE0_Menu* volatile m_24; };   // Players_Process (m_interface)
struct S436FE0_World { u8 pad[PMR_VIEW_SIZE(0xB0, 0xC8)]; __w64 int m_b0; u8 padb4[PMR_VIEW_SIZE(0xBC - 0xB4, 0x10)]; S436FE0_Ui* m_bc; };   // ThingManager_Process (m_pProcessManager, m_pPlayers)
struct S436FE0_Data
{
    union { __w64 int m_0; struct { u8 m_b0, m_b1, m_b2; }; };
    union { __w64 int m_4; struct { u8 m_b4, m_b5; }; };
    __w64 int m_8;
};
struct S436FE0_Action { S436FE0_Data* m_data; u8 m_type; };
struct S436FE0_Owner { u8 pad[PMR_VIEW_SIZE(0x28, 0x50)]; __w64 unsigned int m_28; };   // Thing_Base::m_pPlayer
struct S436FE0_Src { u8 pad[8]; S436FE0_Owner* m_8; };
typedef void (*F436FE0_Callback)(__w64 int a, __w64 int b, int c, int d);
class ActionManager_Process_12
{
public:
    u8 pad0[PMR_ACTMGR_20];
    S436FE0_World* m_20;
    u8 pad24[sizeof(void*)];
    C436FE0_Loader* m_28;
    u8 pad2c[PMR_ACTMGR_CALLBACK - PMR_VIEW_SIZE(0x2C, 0x40)];
    F436FE0_Callback m_44;
    __w64 int m_48;
    void InterfaceControls(S436FE0_Action* a, S436FE0_Src* src);
};

// FUNCTION: PMR 0x00436FE0 // PSP: ActionManager_Process::InterfaceControls(TACScript_A_InterfaceControls*, WGX_TileBase*) // STANDIN: const volatile copy ctor and volatile m_24 member
void ActionManager_Process_12::InterfaceControls(S436FE0_Action* a, S436FE0_Src* src)
{
    S436FE0_World* w = m_20;
    if (w && w->m_bc && w->m_bc->m_24)
    {
        C436FE0_Menu* menu = w->m_bc->m_24;
        switch (a->m_type)
        {
        case 1:
        {
            S436FE0_Handle h;
            __w64 unsigned int owner = 0;
            if (src && src->m_8)
                owner = src->m_8->m_28;
            if (a->m_data->m_b5)
                menu->ReleaseInterface((Script_Interface*)a->m_data->m_0);
            menu->InterfacePlay(a->m_data->m_0, a->m_data->m_b4, a->m_data->m_8, h, owner);
            break;
        }
        case 2:
        {
            S436FE0_Data* d = a->m_data;
            if (d->m_b0 == 2)
            {
                if (d->m_b2)
                    menu->ReleaseAllInterfaces();
                else
                    menu->SetStateAllInterfaces(1);
            }
            else
            {
                int idx = menu->GetInterfaceID(d->m_4);
                if (idx != -1)
                {
                    if (a->m_data->m_b2)
                        menu->ReleaseInterface(idx);
                    else
                        menu->SetState(idx, 1);
                }
                else if (a->m_data->m_b1)
                    menu->CacheInterfaceKill(a->m_data->m_4);
            }
            break;
        }
        case 3:
        {
            m_28->StallWhileLoadingThreadRunning();
            int mode = 1;
            if (menu->GetMode() == 4)
                mode = 3;
            S436FE0_Data* d = a->m_data;
            m_28->LoadDataPack(d->m_0, menu->m_c94b8, d->m_4, 1, mode);
            break;
        }
        case 4:
            if (m_44)
                m_44(w->m_b0, a->m_data->m_0, a->m_data->m_4, m_48);
            break;
        case 5:
        {
            S436FE0_Data* d = a->m_data;
            int key = menu->m_c94b8;
            u32 hd = m_28->GetPackID(d->m_0, key, d->m_4);
            m_28->ReleaseDataPack(hd, menu->m_c94b8, 1);
            break;
        }
        case 6:
        {
            int idx = menu->GetInterfaceID(a->m_data->m_0);
            if (idx != -1)
                menu->InterfaceUpdateData(idx, a->m_data->m_4);
            break;
        }
        }
    }
}

static inline void SetRotated(Vector& self, const Vector& v, const Matrix& m) { self.TransformOrientation(v, m); }

struct S4375B0_Shot
{
    int m_0;
    int m_4;
    u8 pad8[8];
    Vector_Base m_pos;
    Quaternion_Base m_rot;
    float m_vel[3];
    u8 pad3c[4];
    Quaternion_Base m_40;
    __w64 int m_50;
#if defined(_MSC_VER)
    float m_54;
#else
    __w64 int m_54;
#endif
    float m_58;
    float m_5c;
    u8 pad60[4];
    u8 m_64;
};
class C4375B0_Obj
{
public:
    virtual void V0(); virtual void V1();
    virtual Matrix* GetMatrix();
    virtual Vector* GetVelocity();
    u8 pad4[PMR_VIEW_SIZE(0x30 - 0x10, 0x5C - 8)];
    u32 m_flags;
    u8 pad34[PMR_VIEW_SIZE(0xA0 - 0x34, 0xE0 - 0x60)];
    Quaternion m_a0;
};
class C4375B0_World { public: void* CreateThing(__w64 int a, u32 hash, S4375B0_Shot* s); };
struct S4375B0_Node { u8 pad[8]; C4375B0_Obj* m_8; };
struct S4375B0_Dest
{
    u8 pad0[PMR_P2P_MATRIX];
    PmrRecordMatrix m_20;
    __w64 int m_60;
    u8 pad64[PMR_P2P_RADIUS + 8 - PMR_P2P_FX - sizeof(__w64 int)];
    u32 m_7c;
};
struct S4375B0_Src { void* m_0; int m_4; S4375B0_Dest* m_8; };
class ActionManager_Process_13
{
public:
    u8 pad0[PMR_ACTMGR_20];
    C4375B0_World* m_20;
    S4375B0_Node* GetSelectedTACTile(void* key, int* iter, void* f);
    void Teleport(S4375B0_Src* src, void* f);
};

// FUNCTION: PMR 0x004375B0 // PSP: ActionManager_Process::Teleport(TACScript_A_Teleport*, WGX_TileBase*)
void ActionManager_Process_13::Teleport(S4375B0_Src* src, void* f)
{
    int iter = 0;
    for (S4375B0_Node* n = GetSelectedTACTile(src->m_0, &iter, f); n; n = GetSelectedTACTile(src->m_0, &iter, f))
    {
        C4375B0_Obj* obj = n->m_8;
        if (!obj)
            continue;
        __w64 int id = src->m_8->m_60;
        if (id)
        {
            S4375B0_Shot s;
            s.m_50 = id;
            s.m_pos = PMR_LOAD_VEC(src->m_8->m_20.m[3]);
            s.m_rot = src->m_8->m_20;
            s.m_vel[2] = 0;
            s.m_vel[1] = 0;
            s.m_vel[0] = 0;
            s.m_54 = 0;
            s.m_58 = 0;
            s.m_5c = 0;
            s.m_40.Identity();
            s.m_64 = 0;
            s.m_0 = 0;
            s.m_4 = 0;
            m_20->CreateThing(0, 0x129960A0, &s);
        }
        u32 fl = src->m_8->m_7c;
        if (fl & 2)
        {
            if (!(fl & 1))
            {
                Vector v;
                Vector* vel = obj->GetVelocity();
                v.InvTransformOrientation(*vel, *obj->GetMatrix());
                SetRotated(*obj->GetVelocity(), v, src->m_8->m_20);
            }
        }
        else
            obj->GetVelocity()->Zero();
        if (src->m_8->m_7c & 1)
        {
            *(Vector*)obj->GetMatrix()->m[3] = PMR_LOAD_VEC(src->m_8->m_20.m[3]);
            obj->m_a0 = *obj->GetMatrix();
        }
        else
        {
            *obj->GetMatrix() = src->m_8->m_20;
            obj->m_a0 = *obj->GetMatrix();
        }
        obj->m_flags |= 0x2000000;
        ((Thing_Base*)obj)->Move(0);
    }
}

struct S436440_Item { void* pad0; u32 m_kind; void* pad8; void* padc; u32 m_state; u8 pad14[4]; };
struct S436440_List { u32 m_count; S436440_Item* m_items; };
struct S436440_Slot { u8 m_used; __w64 int m_4; __w64 int m_8; int m_c; int m_10; };
class ActionManager_Process_14
{
public:
    u8 pad0[PMR_ACTMGR_COUNT];
    u32 m_count;
    S436440_Slot* m_slots;
    bool AddActions(S436440_List* list, __w64 int a);
};
#if !defined(_MSC_VER)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(__builtin_offsetof(ActionManager_Process, m_count) == PMR_ACTMGR_COUNT && __builtin_offsetof(ActionManager_Process, m_actions) == PMR_ACTMGR_ENTRIES
              && sizeof(ActionManager_Process) == PMR_SIZEOF_ActionManager_Process && __builtin_offsetof(C4377B0, m_count) == PMR_ACTMGR_COUNT
              && __builtin_offsetof(C4377B0, m_actions) == PMR_ACTMGR_ENTRIES && __builtin_offsetof(ActionManager_Process_14, m_count) == PMR_ACTMGR_COUNT
              && __builtin_offsetof(ActionManager_Process_14, m_slots) == PMR_ACTMGR_ENTRIES && sizeof(S436440_Slot) == PMR_SIZEOF_ActionEntry
              && __builtin_offsetof(ActionManager_Process_11, m_1c) == PMR_ACTMGR_1C && __builtin_offsetof(ActionManager_Process_11, m_20) == PMR_ACTMGR_20
              && __builtin_offsetof(ActionManager_Process_10, m_24) == PMR_ACTMGR_24 && __builtin_offsetof(ActionManager_Process_12, m_28) == PMR_ACTMGR_28
              && __builtin_offsetof(ActionManager_Process_12, m_44) == PMR_ACTMGR_CALLBACK && __builtin_offsetof(ActionManager_Process_12, m_48) == PMR_ACTMGR_CBDATA
              && __builtin_offsetof(S436440_Item, m_state) == 0x20
              && sizeof(S436440_Item) == 0x28, "ActionManager_Process views (pmr/ViewSize.h)");
#pragma clang diagnostic pop
#endif
// FUNCTION: PMR 0x00436440 // PSP: ActionManager_Process::AddActions(TACScript_Action_ARRAY*, WGX_TileBase*)
bool ActionManager_Process_14::AddActions(S436440_List* list, __w64 int a)
{
    bool ok = true;
    if (list->m_count != 0)
    {
        for (u32 i = 0; i < list->m_count; i++)
        {
            u32 s = list->m_items[i].m_state;
            if (s == 0 || (s > 1 && s != (u32)-1))
            {
                ok = false;
                break;
            }
        }
        for (u32 j = 0; j < m_count; j++)
        {
            if (!m_slots[j].m_used)
            {
                m_slots[j].m_used = 1;
                m_slots[j].m_4 = (__w64 int)list;
                m_slots[j].m_8 = a;
                m_slots[j].m_c = 0;
                m_slots[j].m_10 = 0;
                return ok ? false : true;
            }
        }
        return ok ? false : true;
    }
    return false;
}

struct S436E30_Pair { u8 m_0; u8 m_1; };
struct S436E30_Sub { u8 m_0; u8 pad[3]; float m_4; S436E30_Pair* m_8; };
struct S436E30_Msg { u8 m_0; u8 m_1; u8 pad[PMR_VIEW_SIZE(2, 0x6)]; S436E30_Sub* m_4; };
class C436E30_Target { public: void PauseTACSystem(u8 v); };
struct S436E30_Owner { u8 pad[PMR_VIEW_SIZE(0xD8, 0x118)]; C436E30_Target* m_d8; };
class C436E30_Listener { public: PMR_V1(v00) PMR_VDTOR_2ND PMR_V1(v01) PMR_V1(v02) PMR_V1(v03) PMR_V4(v1) PMR_V1(v20) PMR_V1(v21) PMR_V1(v22) PMR_GS_SERIALIZER_SLOTS PMR_V1(v23) PMR_V4(v3) virtual void OnPair(u8 a, u8 b); };
extern "C" void TimeHandler_SetSlowMotion(float v);
class ActionManager_Process_15
{
public:
    u8 pad0[PMR_ACTMGR_20];
    S436E30_Owner* m_20;
    C436E30_Listener* m_24;
    void GameControls(S436E30_Msg* m, __w64 int unused);
};
// FUNCTION: PMR 0x00436E30 // PSP: ActionManager_Process::GameControls(TACScript_A_GameControls*, WGX_TileBase*)
void ActionManager_Process_15::GameControls(S436E30_Msg* m, __w64 int unused)
{
    switch (m->m_0)
    {
    case 2:
        if (m_20 && m_20->m_d8)
            m_20->m_d8->PauseTACSystem(m->m_1);
        break;
    case 1:
        switch (m->m_4->m_0)
        {
        case 2:
            if (m_24)
                m_24->OnPair(m->m_4->m_8->m_0, m->m_4->m_8->m_1);
            break;
        case 1:
            TimeHandler_SetSlowMotion(m->m_4->m_4 * 0.01f);
            break;
        }
        break;
    }
}
#if !defined(_MSC_VER)
#include <stddef.h>
#include "pmr/PackRecords_Course.h"
static_assert(sizeof(S436E30_Msg) == sizeof(TACScript_A_GameControls) && offsetof(S436E30_Msg, m_4) == offsetof(TACScript_A_GameControls, m_4)
              && offsetof(S436E30_Sub, m_4) == offsetof(TACScript_A_GameControlsData, m_4) && offsetof(S436E30_Sub, m_8) == offsetof(TACScript_A_GameControlsData, m_8)
              && sizeof(S436E30_Sub) == sizeof(TACScript_A_GameControlsData), "S436E30 views: TACScript_A_GameControls(Data)");
#endif

class Thing_Base_28;
struct S43BDC0_Flags { bool HasRenderFlags(int bit); u8 pad[PMR_COLLMGR_OWNER]; __w64 int m_10; };
class __declspec(align(16)) C43BDC0_Gizmo
{
public:
#if defined(_MSC_VER)
    C43BDC0_Gizmo(int a, int b, int c, int d, Thing_Base_28* obj, int e, int f);
#else
    C43BDC0_Gizmo(__w64 int a, __w64 int b, __w64 int c, float d, Thing_Base_28* obj, int e, int f);
#endif
    void DrawCollision(__w64 int level, S43BDC0_Flags* flags);
    u8 data[PMR_SIZEOF_CollisionQuery];
};
struct S43BDC0_Debug { u8 pad[PMR_COLLISIONS_MANAGER]; S43BDC0_Flags m_40; bool Test(int b) { return m_40.HasRenderFlags(b); } };
struct S43BDC0_World { u8 pad[PMR_VIEW_SIZE(0xC0, 0xE8)]; S43BDC0_Debug* m_c0; };
struct S43BDC0_NameRec { u8 pad[8]; float m_radius; };   // the debug sphere radius
struct S43BDC0_Label { u8 m_0; u8 pad[3]; S43BDC0_NameRec* m_4; };
class Thing_Base_28
{
public:
    PMR_V1(a000) PMR_V1(a001) PMR_V1(a002) PMR_V1(a003) PMR_V1(a010) PMR_V1(a011) PMR_V1(a012) PMR_V1(a013) PMR_V1(a020)
#if !defined(_MSC_VER)
    virtual ~Thing_Base_28();
#endif
    PMR_V1(a021) PMR_V1(a022) PMR_V1(a023) PMR_V1(a030) PMR_V1(a031) PMR_V1(a032) PMR_V1(a033) PMR_V1(a100) PMR_V1(a101) PMR_V1(a102) PMR_V1(a103) PMR_V1(a110) PMR_V1(a111) PMR_V1(a112) PMR_V1(a113) PMR_V1(a120) PMR_V1(a121) PMR_V1(a122) PMR_V1(a123) PMR_V1(a130) PMR_V1(a131) PMR_V1(a132) PMR_V1(a133) PMR_V1(a200) PMR_V1(a201) PMR_V1(a202) PMR_V1(a203) PMR_V1(a210) PMR_V1(a211) PMR_V1(a212) PMR_V1(a213) PMR_V1(a220) PMR_V1(a221) PMR_V1(a222) PMR_V1(a223) PMR_V1(a230) PMR_V1(a231) PMR_V1(a232) PMR_V1(a233) PMR_V1(a300) PMR_V1(a301) PMR_V1(a302) PMR_V1(a303) PMR_V1(a310) PMR_V1(a311) PMR_V1(a312) PMR_V1(a313) PMR_V1(a320) PMR_V1(a321) PMR_V1(a322) PMR_V1(a323) PMR_V1(a330) PMR_V1(a331) PMR_V1(a332) PMR_V1(a333) PMR_V4(e)
    virtual S43BDC0_Label* GetLabel();
    virtual void GetLabelPos(Vector* out);
    u8 pad4[PMR_VIEW_SIZE(0x18 - 4, 0x28)];
    S43BDC0_World* m_18;
    void DebugRender();
};
// FUNCTION: PMR 0x0043BDC0 // PSP: Thing_Base::DebugRender()
void Thing_Base_28::DebugRender()
{
    if (m_18->m_c0->Test(0))
    {
        C43BDC0_Gizmo g(0, 0, 0, 0, this, 0, 0);
        S43BDC0_Flags* f = &m_18->m_c0->m_40;
        g.DrawCollision(f->m_10, f);
    }
    if (m_18->m_c0->Test(0x10))
    {
        S43BDC0_Label* l = GetLabel();
        if (l && l->m_0)
        {
            Vector pos;
            GetLabelPos(&pos);
            Color c = Color::blue;
            c.a = 0x50;
            Singleton<Gfx::GFX_Base>::pSingleton->DrawSphere(pos, l->m_4->m_radius, c, 0);
        }
    }
}

class Thing_Base_30;
struct S43A100_Push
{
    S43A100_Push(const Vector* dir, const Vector* from, __w64 int kind, Thing_Base_30* src) : m_dir(*dir, 1.0f)
    {
        m_from = *from;
        m_18 = kind;
        m_src = src;
        m_60 = 0;
    }
    int m_0;
    Thing_Base_30* m_src;
    u8 pad8[PMR_VIEW_SIZE(0x10, 0x18)];
    __w64 int m_18;
    u8 pad1c[PMR_VIEW_SIZE(0x14, 0x20)];
    Vector m_from;
    Vector m_dir;
    u8 pad50[0x10];
    __w64 int m_60;
    u8 pad64[PMR_VIEW_SIZE(0x2C, 0x28)];
};
struct S43A100_Spec { int m_id; float m_power; };
struct S43A100_Hit { int m_0; S43A100_Spec* m_4; };
class Thing_Base_30
{
public:
    PMR_V1(a0) PMR_V1(a1)
    virtual Matrix* GetMatrix();
    PMR_V1(b00) PMR_V1(b01) PMR_V1(b02) PMR_V1(b03) PMR_V1(b10) PMR_V1(b11)
#if !defined(_MSC_VER)
    virtual ~Thing_Base_30();
#endif
    PMR_V1(b12) PMR_V1(b13) PMR_V1(b20) PMR_V1(b21) PMR_V1(b22) PMR_V1(b23) PMR_V1(b30) PMR_V1(b31) PMR_V1(b32) PMR_V1(b33) PMR_V16(c) PMR_V1(d0)
    virtual float GetMass();
    PMR_V4(e) PMR_V4(f) PMR_V1(g0) PMR_V1(g1) PMR_V1(g2)
    virtual void ApplyPush(S43A100_Push* p, float speed, int id);
    bool ProcessBlast(S43A100_Hit* hit, const Vector* from, float scale, __w64 int kind);
};
// FUNCTION: PMR 0x0043A100 // PSP: Thing_Base::ProcessBlast(Script_Blast*, Vector*, float, Thing_Base*)
bool Thing_Base_30::ProcessBlast(S43A100_Hit* hit, const Vector* from, float scale, __w64 int kind)
{
    int id = hit->m_4->m_id;
    float power = hit->m_4->m_power;
    Vector dir;
    dir.x = (GetMatrix()->m[3][0] - from->x);
    dir.y = (GetMatrix()->m[3][1] - from->y);
    dir.z = (GetMatrix()->m[3][2] - from->z);
    power *= scale;
    if (GetMass() > 0.01f)
        power = power / GetMass();
    else
        power = power * 2000.0f;
    if (dir.x == 0.0f && dir.y == 0.0f && dir.z == 0.0f)
        dir.y = 1.0f;
    else
        dir.Normalize();
    if (power > 600.0f)
        power = 600.0f;
    S43A100_Push p(&dir, from, kind, this);
    power = GetMass() * power;
    ApplyPush(&p, power, id);
    return true;
}

#if !defined(_MSC_VER) && __SIZEOF_POINTER__ == 8
static_assert(__builtin_offsetof(Collisions_Process_9, m_24) == 0x30 && __builtin_offsetof(Collisions_Process_9, m_5c) == PMR_COLLISIONS_MANAGER + PMR_COLLMGR_GRID
    && __builtin_offsetof(S43E2A0_Grid, m_28) == 0x2C && sizeof(S43D4E0_Cell) == 0x40 && __builtin_offsetof(S43D4E0_Grid, m_34) == 0x38
    && __builtin_offsetof(S43D4E0_Grid, m_40) == 0x48 && __builtin_offsetof(C4386C0_World, m_f0) == 0x148, "unit_00430000.cpp's Collisions_Process / CollisionGrid views");
#endif

#if !defined(_MSC_VER)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
#define PMR_NSM(v, m, r) && __builtin_offsetof(v, m) == __builtin_offsetof(NetStateManager, r)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(C433AF0, m_28) + sizeof(C433AF0_Pad14) == 0x78 PMR_NSM(C433AF0, m_mode, m_stateID)
              PMR_NSM(C433AF0, m_b4, m_state) PMR_NSM(C433AF0, m_510, m_510) PMR_NSM(C433AF0, m_53c, m_53c) PMR_NSM(C433AF0, m_540, m_540)
              && __builtin_offsetof(C433B30, m_14) + sizeof(C433B30_Pad10) == 0x48 PMR_NSM(C433B30, m_8c, m_network) PMR_NSM(C433B30, m_b0, m_stateID)
              PMR_NSM(C433B30, m_b4, m_state) PMR_NSM(C433B30, m_53c, m_53c) PMR_NSM(C433360, m_a8, m_settings) PMR_NSM(C4342E0, m_d4, m_group)
              PMR_NSM(C434430, m_88, m_88) PMR_NSM(C434430, m_8c, m_network) PMR_NSM(C434430, m_a8, m_settings) PMR_NSM(C434430, m_510, m_510)
              PMR_NSM(C434430, m_544, m_544) && __builtin_offsetof(C434430, m_50c) == __builtin_offsetof(NetStateManager, m_510) - 4
              && __builtin_offsetof(C434430, m_78) == 0xF0 PMR_NSM(NetStateManager_2, m_a8, m_settings) PMR_NSM(NetStateManager_2, m_510, m_510)
              PMR_NSM(NetStateManager_2, m_514, m_514)), "unit_00430000.cpp's NetStateManager views");
#undef PMR_NSM
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(C433920_Obj, m_54) == 0x80 && __builtin_offsetof(C433B30_Mgr, m_40) == 0x60
              && __builtin_offsetof(C433860_Mgr, m_38) == 0x50 && __builtin_offsetof(C433860_Mgr, m_e4c) == 0xF4C
              && __builtin_offsetof(S433D60_Owner, m_38) == 0x50 && __builtin_offsetof(S433D60_Owner, m_44) == 0x68 && __builtin_offsetof(S433D60_Panel, m_view) == 0x18
              && __builtin_offsetof(S4339B0_Mgr, m_3c) == 0x58 && __builtin_offsetof(S4339B0_Mgr, m_44) == 0x68
              && __builtin_offsetof(S434430_Mgr, m_3c) == 0x58 && __builtin_offsetof(S434430_Mgr, m_44) == 0x68 && __builtin_offsetof(S434430_Mgr, m_1985) == 0x2259
              && __builtin_offsetof(C434430_Rules, m_34ba) == 0x352E
              && __builtin_offsetof(C4331B0_Game, m_34ba) == 0x352E),
              "unit_00430000.cpp's Network_Process_Game / GameSettings_Process_Game views (pmr/NetworkProcessView.h)");
#pragma clang diagnostic pop
#endif

#if !defined(_MSC_VER)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(C436420, m_40) == PMR_ACTMGR_PAUSED && __builtin_offsetof(C4387F0, m_20) == PMR_ACTMGR_20
              && __builtin_offsetof(C4387F0_Obj, m_28) == PMR_THING_PLAYER && __builtin_offsetof(C4387F0_Obj, m_flags) == PMR_THING_FLAGS
              && __builtin_offsetof(C4387F0_Obj, m_34) == PMR_THING_TEAM && __builtin_offsetof(C4387F0_Obj, m_a0) == 0xE0
              && __builtin_offsetof(C439FA0, m_18) == PMR_THING_MANAGER && __builtin_offsetof(C439FA0, m_28) == PMR_THING_PLAYER
              && __builtin_offsetof(C439FA0, m_flags) == PMR_THING_FLAGS && __builtin_offsetof(C439FA0, m_a0) == 0xE0 && __builtin_offsetof(C439FA0, m_e0) == PMR_THING_SLAVEMATRIX
              && __builtin_offsetof(C4375B0_Obj, m_flags) == PMR_THING_FLAGS && __builtin_offsetof(C4375B0_Obj, m_a0) == 0xE0
              && __builtin_offsetof(C438550_Inst, m_flags) == PMR_THING_FLAGS
              && __builtin_offsetof(S432710_Def, m_14) == 0x24
              && __builtin_offsetof(S4387F0_Shot, m_50) == 0x50 && __builtin_offsetof(S4387F0_Shot, m_owner) == 0x58 && __builtin_offsetof(S4387F0_Shot, m_64) == 0x6C
              && __builtin_offsetof(S439FA0_Shot, m_owner) == 0x58 && __builtin_offsetof(S439FA0_Shot, m_64) == 0x6C
              && __builtin_offsetof(S4375B0_Shot, m_54) == 0x58 && __builtin_offsetof(S4375B0_Shot, m_58) == 0x60 && __builtin_offsetof(S4375B0_Shot, m_64) == 0x6C
              && __builtin_offsetof(S4387F0_Src, m_4) == 8 && __builtin_offsetof(S439FA0_Weapon, m_types) == 0x60
              && __builtin_offsetof(S43BDC0_Debug, m_40) == PMR_COLLISIONS_MANAGER && __builtin_offsetof(S43BDC0_Flags, m_10) == PMR_COLLMGR_OWNER
              && __builtin_offsetof(S43A100_Push, m_18) == 0x28 && __builtin_offsetof(S43A100_Push, m_from) == 0x50 && __builtin_offsetof(S43A100_Push, m_dir) == 0x60
              && __builtin_offsetof(S43A100_Push, m_60) == 0x80 && sizeof(S43A100_Push) == 0xB0),
              "unit_00430000.cpp's thing / script views (Thing_Base, EventSequence_InitData, Script_Physical_Properties, CollisionInfo)");
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(S4375B0_Dest, m_20) == offsetof(WGX_TilePoint2Point, m_matrix) && __builtin_offsetof(S4375B0_Dest, m_60) == offsetof(WGX_TilePoint2Point, m_fx)
              && __builtin_offsetof(S4375B0_Dest, m_7c) == offsetof(WGX_TilePoint2Point, m_flags) && __builtin_offsetof(S436500_Msg, m_40) == offsetof(WGX_TilePlayer, m_40)),
              "unit_00430000.cpp's tile views (pmr/PackRecords_Course.h)");
#pragma clang diagnostic pop
#endif
