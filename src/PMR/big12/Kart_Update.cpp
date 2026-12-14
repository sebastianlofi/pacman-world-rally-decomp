#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/KartLayout.h"
#include "pmr/VSlots.h"
#include "pmr/Matrix.h"
#include "pmr/TimeHandler.h"
#include <math.h>
#include "pmr/Singleton.h"
#include "pmr/Set.h"
#include "pmr/ThingManager_Process.h"
#include "pmr/GameSettings_Process_Game.h"
#include "pmr/CritterLayout.h"
#include "pmr/Players_Process.h"

struct KuBones { Matrix* m_mats; };

struct KuRec40 { u32 m_d[10]; };
class KuInfoSrc { public: virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void V3(); virtual KuRec40* Get(); };
class KuSocket;
class KuSockSrc { public: virtual void V0(); PMR_VDTOR_2ND virtual KuSocket* Get(); };
struct KuNet { u32 m_0; u8 pad4[PMR_VIEW_SIZE(8, 0xC)]; KuInfoSrc* m_c; KuSockSrc* m_10; };
struct KuAddr { u32 a, b; };
struct KuMsg
{
    u8 m_tag;
    u8 pad1[3];
    u32 m_4;
    u8 pad8[0x1C];
    void Send(KuSocket* s, KuAddr to) PMR_NATIVE_SYMBOL("_ZN7C42B4204SendEP14C415520_Socket12S415520_Addr");
};

struct KuBtn5 { u8 b[5]; };
class KuCtl
{
public:
    virtual void V0();
    virtual bool Test4(int a, int b, int c);
    virtual bool Test8(int a, int b, int c);
    u8 pad4[0x15C - 4];
    KuBtn5 m_15c;
    u8 pad161[0x2A0 - 0x161];
    float m_2a0, m_2a4, m_2a8, m_2ac;
};
class KuChance { public: virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void V3(); virtual void V4(); virtual void Done(); u8 pad4[PMR_VIEW_SIZE(8, 0xC)]; u32 m_c; };
class InterfaceObject { public: void SetState(u32 id, int a, int b); };
class KuPlayer
{
public:
    virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void V3();
    virtual __w64 int Active();
    virtual bool IsHuman();
    virtual KuCtl* Ctl();
    u8 pad4[PMR_VIEW_SIZE(0x44, 0x68)];
    u8 m_48;
    u8 pad49[3];
    u32 m_4c;
    u8 m_50;
    u8 pad51[7];
    u32 m_58;
    u32 m_5c;
    u8 m_60;
    u8 pad61[PMR_VIEW_SIZE(0x8C - 0x61, 0xC8 - 0x89)];
    int m_8c;
    u8 pad90[PMR_VIEW_SIZE(0xAC - 0x90, 0xE8 - 0xCC)];
    u16 m_ac;
    u8 padae[3];
    u8 m_b1;
    u8 m_b2;
    u8 padb3[PMR_VIEW_SIZE(0xC0 - 0xB3, 0x100 - 0xEF)];
    KuChance* m_c0;
};

class Thing_Base
{
public:
    virtual void V0(); virtual void V1();
    virtual Matrix* GetMatrix();
    void Move(char paused); bool CollideWithPointToPoints(struct KuLoc** loc); void* CollideWithTeleporters();
};
struct KuType { u8 pad[PMR_VIEW_SIZE(0x10, 0x20)]; u32 m_hash; };
struct KuCritter : Thing_Base
{
    u8 pad4[PMR_CPAD(0x4, 0x10)];
    KuType* m_10;
    u8 pad14[PMR_CPAD(0x14, 0x30)];
    u8 m_30;
    u8 pad31[PMR_CPAD(0x31, 0x4C8)];
    u8* m_4c8;
};
struct KuPair { KuCritter* m_thing; u32 m_4; };
inline bool Has7E6(GameSettings_Process_Game* rules, u32 id) { return rules->GetCodeVariable(0x7E6, id, 0, 1, 0) > 0; }

class InterfaceManager_Process { public: int CreateInterface(void* h, KuPlayer* p, void* a, void* b); void SetOffset(int r, float x, float y); };
struct KuMode { u8 pad[sizeof(void*) == 8 ? 0x634 : 0x504]; int m_504; };
struct KuNode { u8 pad[PMR_VIEW_SIZE(0x48, 0x5C)]; u8 m_48; };
struct KuEmitCfg { u8 m_0[3]; u8 m_on; };
class NavPoints_Process { public: KuNode* GetNavPoint(int id); };
class Trails_Process { public: void Trail_AddSegment(void* rec, const Vector* p, const Vector* d, float a, float b, u16 c, KuEmitCfg cfg, u32 x); };

struct KuJoint { u16 m_0; u8 m_2; u8 pad3; float m_4; u8 pad8[0xC]; };
struct KuTuning
{
    u8 pad0[PMR_VIEW_SIZE(0x14, 0x28)];
    u8 m_14;
    u8 pad15[PMR_VIEW_SIZE(0x0B, 0x13)];
    float m_20, m_24, m_28;
    u8 pad2c[PMR_VIEW_SIZE(0xC, 0x10)];
    u32 m_38;
    KuJoint* m_3c;
};
struct KuSlotInfo { u8 m_0; u8 pad1[3]; __w64 unsigned int m_4; u8 m_8; u8 pad9[3]; __w64 unsigned int m_c; };
struct KuSlot { u32 m_0; KuSlotInfo* m_4; };
struct KuAnimRef { u8 pad[4]; u32 m_4; };
struct KuPhysBlk { u8 pad[PMR_VIEW_SIZE(0x40, 0x48)]; KuAnimRef* m_40; u8 pad44[PMR_VIEW_SIZE(4, 0x8)]; float m_48; };
struct KuP0 { u8 pad[4]; u16 m_4; };
struct KuPhys { KuP0* m_0; KuPhysBlk* m_4; u8 pad8[PMR_VIEW_SIZE(8, 0x10)]; KuSlot m_10; KuSlot m_18; KuSlot m_20; KuSlot m_28; };
struct KuB8c { u8 pad[0x44]; float m_44; };
struct KuB8b { u8 pad[PMR_VIEW_SIZE(8, 0x10)]; KuB8c* m_8; };
struct KuB8 { u8 pad[PMR_VIEW_SIZE(4, 0x8)]; KuB8b* m_4; };
struct KuSndRec { u8 pad[PMR_VIEW_SIZE(0xC, 0x18)]; };
struct KuModel
{
    u8 pad0[PMR_KSCRIPT(0xB4)];
    KuPhys* m_b4;
    KuB8* m_b8;
    KuTuning* m_bc;
    u8 padc0[PMR_KSCRIPT(0xD4) - PMR_KSCRIPT(0xC0)];
    u32 m_d4;
    KuSndRec* m_d8;
};
struct KuTimer { u8 pad[PMR_VIEW_SIZE(8, 0x10)]; u32 m_8; };
struct KuRecId { u32 v; };   // value-initialised in the reset loop
struct KuRec60
{
    KuRecId m_0;
    u16 m_4;
    u16 m_6;
    int m_8;
    u32 m_c;
    KuEmitCfg m_cfg;
    u32 m_14;
    __w64 unsigned int m_18;
    u8 pad1c[8];
    float m_24[4];
    u8 pad34[PMR_KPAD(0x620, 0x64C)];
};
#if defined(_MSC_VER)
struct KuPose { u8 m_data[0x800]; };
#else
struct alignas(16) KuPose { u8 m_data[0x800]; };
#endif
struct KuTag { u32 m_0; };
namespace sbi { class DistributedInterval { public: bool DoInterval(u32 id); }; }
#if defined(_MSC_VER)
namespace Gfx { class GFX_Base { public: u32* GetViewportStates(KuTag* t); }; }
#define PMR_KU_VIEWSTATES(g, tag) (*(g)->GetViewportStates(&tag))
#endif
namespace IO { class InputManager { public: int GetButtonState(u32 a, int b); }; }
namespace Gfx { enum ViewIndex { VIEW_0 }; extern Set<ViewIndex> gSingleView; }
#if !defined(_MSC_VER)
namespace Gfx { class GFX_Base { public: Set<ViewIndex> GetViewportStates(); }; }
#define PMR_KU_VIEWSTATES(g, tag) ((void)&(tag), (g)->GetViewportStates().m_bits)
#endif
extern "C" int RandomArraySelection(u32 n);

class Thing_RadarBlip { public: void SetHealthRatio(float r); };
class Thing_PMR_Kart;
class Motion
{
public:
    void ReleaseSlavesByType(u8 t);
    Thing_RadarBlip* GetSlaveByType(u32 h);
    void InitAllSlavesNow(Thing_PMR_Kart* k, KuSndRec* r, u8 a, void* b);
    bool Heartbeat(Thing_PMR_Kart* k, Vector* v, __w64 int a);
    void MoveSlaves(Vector* v, Matrix* m);
    void Update(Vector* p, Quaternion* q, KuPose* pose, const float* f);
    u8 m_0;
};
#if defined(_MSC_VER)
struct KuLoc { u8 pad[0x68]; void* m_68; void* m_6c; void* m_70; };
#else
struct KuLoc { u8 pad[PMR_VIEW_SIZE(0x68, 0x78)]; void* m_68; u32 m_6c; u32 m_70; };
#endif

class Thing_PMR_Kart : public Thing_Base
{
public:
    virtual void V0(); virtual void V1();
    virtual Matrix* GetMatrix();
    virtual Vector* GetVelocity();
    virtual void V4(); virtual void V5(); virtual void V6(); virtual void V7(); virtual void V8();
#if !defined(_MSC_VER)
    virtual ~Thing_PMR_Kart();
#endif
    virtual void V9();
    virtual void V10(); virtual void V11(); virtual void V12(); virtual void V13(); virtual void V14(); virtual void V15();
    virtual void V16(); virtual void V17(); virtual void V18(); virtual void V19(); virtual void V20(); virtual void V21();
    virtual void V22(); virtual void V23(); virtual void V24(); virtual void V25(); virtual void V26(); virtual void V27();
    virtual void V28(); virtual void V29();
    virtual int GetHealth();
    virtual void V31();
    virtual int GetMaxHealth();
    virtual void V33(); virtual void V34(); virtual void V35(); virtual void V36(); virtual void V37(); virtual void V38();
    virtual void V39(); virtual void V40(); virtual void V41(); virtual void V42(); virtual void V43(); virtual void V44();
    virtual void V45(); virtual void V46(); virtual void V47(); virtual void V48(); virtual void V49(); virtual void V50();
    virtual void V51(); virtual void V52(); virtual void V53(); virtual void V54(); virtual void V55(); virtual void V56();
    virtual void V57(); virtual void V58(); virtual void V59(); virtual void V60(); virtual void V61(); virtual void V62();
    virtual void V63(); virtual void V64(); virtual void V65(); virtual void V66(); virtual void V67(); virtual void V68();
    virtual void V69(); virtual void V70(); virtual void V71(); virtual void V72(); virtual void V73(); virtual void V74();
    virtual void V75(); virtual void Move_Internal(char paused); virtual void V77(); virtual void V78(); virtual void V79(); virtual void V80();
#if !defined(_MSC_VER)
    virtual bool IsOfType(u32 id); virtual u32 GetTypeID();
#endif
    virtual void V81102(); virtual void V82(); virtual void V83();
    virtual s8 V150();
    virtual void V85(); virtual void V86();
    virtual bool V15C();

    u8 pad4[PMR_KPAD(0x4, 0xC)];
    KuNet* m_c;
    u8 pad10[PMR_KPAD(0x10, 0x18)];
    ThingManager_Process* m_18;
    u8 pad1c[PMR_KPAD(0x1C, 0x28)];
    KuPlayer* m_28;
    u8 pad2c[4];
    u32 m_30;
    u8 pad34[PMR_KPAD(0x34, 0x50)];
    ThingList m_50;
    u8 pad5c[PMR_KPAD(0x5C, 0xA0)];
    Quaternion m_a0;
    u8 padb0[PMR_KPAD(0xB0, 0x124)];
    u32 m_124;
    u8 pad128[0xC];
    u32 m_134;
    KuModel* m_138;
    u8 pad13c[PMR_KPAD(0x13C, 0x140)];
    Vector m_140;
    u8 pad150[PMR_KPAD(0x150, 0x248)];
    KuModel* m_248;
    u8 pad24c[PMR_KPAD(0x24C, 0x250)];
    Motion m_250;
    u8 pad251[PMR_KPAD(0x251, 0x265)];
    u8 m_265;
    u8 pad266[PMR_KPAD(0x266, 0x268)];
    KuBones* m_268;
    u8 pad26c[PMR_KPAD(0x26C, 0x350)];
    s16 m_350;
    u16 m_352;
    u16 m_354;
    u8 pad356[2];
    KuPair m_358[16];
    KuPair m_3d8[16];
    u8 pad458[0x12];
    u16 m_46a;
    u16 m_46c;
    u8 pad46e[PMR_KPAD(0x46E, 0x510)];
    Vector m_510;
    Vector m_520;
    u8 pad530[0x20];
    Vector m_550;
    u8 pad560[PMR_KPAD(0x560, 0x5B8)];
    u32 m_5b8;
    u8 pad5bc[PMR_KPAD(0x5BC, 0x5EC)];
    KuRec60 m_recs[7];
    u8 pad88c[PMR_KPAD(0x88C, 0x8D8)];
    int m_8d8;
    u8 pad8dc[PMR_KPAD(0x8DC, 0x8EC)];
    float m_8ec;
    u8 pad8f0[0x10];
    int m_900;
    u8 pad904[4];
    u8 m_908;
    u8 pad909[3];
    KuTimer* m_90c[3];
    InterfaceObject* m_918[3];
    u32 m_924;
    u8 pad928[PMR_KPAD(0x928, 0x930)];
    u8 m_930;
    u8 pad931[0x23];
    float m_954;
    int m_958;
    int m_95c;
    KuAnimRef* m_960;
    u8 pad964[PMR_KPAD(0x964, 0x968)];
    void* m_968;
    u8 pad96c[PMR_KPAD(0x96C, 0x970)];
    KuNode* m_970;
    bool m_974;
    u8 m_975;
    u8 m_976;
    u8 pad977[3];
    u8 m_97a;
    u8 m_97b;
    u8 pad97c[0x5C];
    float m_9d8;
    u32 m_9dc;
    u8 pad9e0[4];
    u32 m_9e4;
    int m_9e8;
    int m_9ec;
    float m_9f0;
    u32 m_9f4;
    u32 m_9f8;
    __w64 unsigned int m_9fc;
    u8 pada00[8];
    u32 m_a08;
    u8 pada0c[PMR_KPAD(0xA0C, 0xA18)];
    u32 m_a18;
    u8 pada1c[0xC];
    float m_a28;
    u32 m_a2c;
    u8 m_a30;
    u8 m_a31;
    u8 m_a32;
    u8 pada33[PMR_KPAD(0xA33, 0xD94)];
    u8 m_d94;
    u8 padd95[PMR_KPAD(0xD95, 0x1008)];
    KuRec40 m_1008;

    bool TestFlag30(int bit) { return (m_30 >> bit) & 1; }
    bool TestFlag(int bit) { return (m_134 >> bit) & 1; }
    GameSettings_Process_Game* Rules() { return (GameSettings_Process_Game*)m_18->m_pGameSettings; }
    u32 RulesQuery(int c, u32 a, int b, int d, int e) { return Rules()->GetCodeVariable(c, a, b, d, e); }
    KuRec40* Info()
    {
        KuInfoSrc* s;
        if (m_c && (s = m_c->m_c) != 0)
            return s->Get();
        return 0;
    }
    u32 NetId()
    {
        KuNet*& n = m_c;
        return n ? n->m_0 : -1;
    }
    KuSocket* Sock()
    {
        KuNet*& n = m_c;
        KuSockSrc* ss;
        if (n && (ss = n->m_10) != 0)
            return ss->Get();
        return 0;
    }
    Matrix* Bone(u32 i)
    {
        KuBones* bs = *(KuBones* volatile*)&m_268;
        return bs && i < m_265 ? &bs->m_mats[i] : 0;
    }

    float GetDampFactor(u8 e, u32 n);
    void Extract_Keyframes(KuPose* pose);
    int GetInterfaceOffsets(u32* x, u32* y);
    void HandlePreTeleport();
    void SelectMotionState(bool active, s16 state);
    void ResetTurbo();
    void ActivatePowerPellet();
    void PlayNitro();
    void SelectAnim(u32 id);
};

PMR_KOFFSET(Thing_PMR_Kart, m_c, 0x0C); PMR_KOFFSET(Thing_PMR_Kart, m_18, 0x18); PMR_KOFFSET(Thing_PMR_Kart, m_28, 0x28); PMR_KOFFSET(Thing_PMR_Kart, m_30, 0x30);
PMR_KOFFSET(Thing_PMR_Kart, m_50, 0x50); PMR_KOFFSET(Thing_PMR_Kart, m_a0, 0xA0); PMR_KOFFSET(Thing_PMR_Kart, m_124, 0x124); PMR_KOFFSET(Thing_PMR_Kart, m_134, 0x134);
PMR_KOFFSET(Thing_PMR_Kart, m_140, 0x140); PMR_KOFFSET(Thing_PMR_Kart, m_248, 0x248); PMR_KOFFSET(Thing_PMR_Kart, m_250, 0x250); PMR_KOFFSET(Thing_PMR_Kart, m_265, 0x265);
PMR_KOFFSET(Thing_PMR_Kart, m_268, 0x268); PMR_KOFFSET(Thing_PMR_Kart, m_350, 0x350); PMR_KOFFSET(Thing_PMR_Kart, m_358, 0x358); PMR_KOFFSET(Thing_PMR_Kart, m_3d8, 0x3D8);
PMR_KOFFSET(Thing_PMR_Kart, m_46a, 0x46A); PMR_KOFFSET(Thing_PMR_Kart, m_510, 0x510); PMR_KOFFSET(Thing_PMR_Kart, m_520, 0x520); PMR_KOFFSET(Thing_PMR_Kart, m_550, 0x550);
PMR_KOFFSET(Thing_PMR_Kart, m_5b8, 0x5B8); PMR_KOFFSET(Thing_PMR_Kart, m_recs, 0x5EC); PMR_KOFFSET(Thing_PMR_Kart, m_8d8, 0x8D8); PMR_KOFFSET(Thing_PMR_Kart, m_8ec, 0x8EC);
PMR_KOFFSET(Thing_PMR_Kart, m_900, 0x900); PMR_KOFFSET(Thing_PMR_Kart, m_908, 0x908); PMR_KOFFSET(Thing_PMR_Kart, m_90c, 0x90C);
PMR_KOFFSET(Thing_PMR_Kart, m_918, 0x918); PMR_KOFFSET(Thing_PMR_Kart, m_924, 0x924); PMR_KOFFSET(Thing_PMR_Kart, m_930, 0x930); PMR_KOFFSET(Thing_PMR_Kart, m_954, 0x954);
PMR_KOFFSET(Thing_PMR_Kart, m_960, 0x960); PMR_KOFFSET(Thing_PMR_Kart, m_968, 0x968); PMR_KOFFSET(Thing_PMR_Kart, m_970, 0x970); PMR_KOFFSET(Thing_PMR_Kart, m_97a, 0x97A);
PMR_KOFFSET(Thing_PMR_Kart, m_9d8, 0x9D8); PMR_KOFFSET(Thing_PMR_Kart, m_9e4, 0x9E4); PMR_KOFFSET(Thing_PMR_Kart, m_9f0, 0x9F0); PMR_KOFFSET(Thing_PMR_Kart, m_a08, 0xA08);
PMR_KOFFSET(Thing_PMR_Kart, m_a18, 0xA18); PMR_KOFFSET(Thing_PMR_Kart, m_a28, 0xA28); PMR_KOFFSET(Thing_PMR_Kart, m_a30, 0xA30); PMR_KOFFSET(Thing_PMR_Kart, m_d94, 0xD94);
PMR_KOFFSET(Thing_PMR_Kart, m_1008, 0x1008); PMR_COFFSET(KuCritter, m_10, 0x10); PMR_COFFSET(KuCritter, m_30, 0x30); PMR_COFFSET(KuCritter, m_4c8, 0x4C8);
PMR_OFFSET(KuPlayer, m_48, 0x48); PMR_OFFSET(KuPlayer, m_58, 0x58); PMR_OFFSET(KuPlayer, m_8c, 0x8C); PMR_OFFSET(KuPlayer, m_ac, 0xAC);
PMR_OFFSET(KuPlayer, m_b1, 0xB1); PMR_OFFSET(KuPlayer, m_c0, 0xC0); PMR_OFFSET(KuCtl, m_15c, 0x15C); PMR_OFFSET(KuCtl, m_2a0, 0x2A0);

PMR_OFFSET(KuModel, m_b4, 0xB4); PMR_OFFSET(KuModel, m_d4, 0xD4); PMR_OFFSET(KuTuning, m_14, 0x14);
PMR_OFFSET(KuTuning, m_20, 0x20); PMR_OFFSET(KuTuning, m_38, 0x38); PMR_OFFSET(KuRec60, m_cfg, 0x10); PMR_OFFSET(KuRec60, m_24, 0x24);
PMR_SIZE(KuRec60, 0x60); PMR_SIZE(KuJoint, 0x14); PMR_OFFSET(KuPhys, m_10, 0x10);
PMR_OFFSET(KuNet, m_c, 0xC); PMR_OFFSET(KuPhysBlk, m_48, 0x48);
#if !defined(_MSC_VER) || defined(__clang__)
static_assert(__builtin_offsetof(KuSlotInfo, m_4) == PMR_VIEW_SIZE(4, 8) && __builtin_offsetof(KuSlotInfo, m_8) == PMR_VIEW_SIZE(8, 0x10)
              && __builtin_offsetof(KuSlotInfo, m_c) == PMR_VIEW_SIZE(0xC, 0x18), "KuSlotInfo: two Script_PMR_Kart_CameraEntry");
#endif

// FUNCTION: PMR 0x00427AF0 // STANDIN: volatile view of m_268 in inline Bone() // PSP: Thing_PMR_Kart::Move_Internal(char)
void Thing_PMR_Kart::Move_Internal(char paused)
{
    if (m_d94) {
        if (Info())
            m_1008 = *Info();
        m_d94 = 0;
    }
    Vector v0, v1;
    u32 mode = Rules()->GetCodeVariable(0x7E9, 0, 0, 0, 0);
    if (paused == 1)
        return;
    if (Rules()->m_3be4 == 3 && !GetHealth())
        return;
    KuPlayer* pl = m_28;
    if (m_924 > 0) {
        if (m_924 > g_iDeltaTimeMS) {
            m_924 -= g_iDeltaTimeMS;
        } else {
            m_924 = 0;
            m_250.ReleaseSlavesByType(0x32);
        }
    }
    if (TestFlag30(25))
        m_97b = 1;
    {
        float inv = 1.0f / g_fDeltaTimeSec;
        const Vector* v = GetVelocity();
        v0.x = (m_550.x - v->x) * inv;
        v = GetVelocity();
        v0.y = (m_550.y - v->y) * inv;
        v = GetVelocity();
        v0.z = (m_550.z - v->z) * inv;
        float k = g_fDeltaTimeSec * 20.0f;
        v1.InvTransformOrientation(v0, *GetMatrix());
        KuModel* md = m_138;
        v1.x *= md->m_bc->m_20;
        v1.y *= md->m_bc->m_24;
        v1.z *= md->m_bc->m_28;
        m_520.x += (v1.x - m_510.x) * k;
        m_520.y += (v1.y - m_510.y) * k;
        m_520.z += (v1.z - m_510.z) * k;
        m_510.x += m_520.x * g_fDeltaTimeSec;
        m_510.y += m_520.y * g_fDeltaTimeSec;
        m_510.z += m_520.z * g_fDeltaTimeSec;
        float vx = m_520.x * GetDampFactor(md->m_bc->m_14, g_iDeltaTimeMS);
        m_520.x = vx;
        float vy = m_520.y * GetDampFactor(md->m_bc->m_14, g_iDeltaTimeMS);
        m_520.y = vy;
        m_520.z *= GetDampFactor(md->m_bc->m_14, g_iDeltaTimeMS);
        m_520.x = vx * m_9d8;
        m_520.y = vy * m_9d8;
        m_520.z *= m_9d8;
        float l = m_510.MagnitudeSquared();
        if (l > 225.0f) {
            l = 15.0f / sqrtf(l);
            m_510.x *= l;
            m_510.y *= l;
            m_510.z *= l;
        }
    }
    if (Singleton<sbi::DistributedInterval>::pSingleton->DoInterval(m_124)) {
        Thing_RadarBlip* fx = m_250.GetSlaveByType(0x129A4AB6);
        if (fx) {
            float h = (float)GetHealth();
            fx->SetHealthRatio(h / (float)GetMaxHealth());
        }
        float n = 1.0f / sqrtf(m_a0.x * m_a0.x + m_a0.y * m_a0.y + m_a0.z * m_a0.z + m_a0.w * m_a0.w);
        m_a0.x *= n;
        m_a0.y *= n;
        m_a0.z *= n;
        m_a0.w *= n;
    }
    KuLoc* loc = 0;
    if (CollideWithPointToPoints(&loc) || m_97b) {
        m_9dc = 500;
        m_954 = 0;
        float sp = GetVelocity()->Magnitude();
        GetVelocity()->x = sp * GetMatrix()->m[2][0];
        GetVelocity()->y = sp * GetMatrix()->m[2][1];
        GetVelocity()->z = sp * GetMatrix()->m[2][2];
        for (u32 i = 0; i < m_354; i++) {
            KuCritter* c = m_3d8[i].m_thing;
            if (c && !(c->m_30 & 3)) {
                const Vector* src = (Vector*)GetMatrix()->m[3];
                Vector* dp = (Vector*)c->GetMatrix()->m[3];
                *dp = *src;
            }
        }
        for (u32 j = 0; j < m_138->m_bc->m_38; j++) {
            KuRec60* r = &m_recs[j];
            r->m_8 = 0;
            r->m_4 = 0;
            r->m_6 = 0;
            r->m_cfg.m_on = 0;
            r->m_c = 0;
            r->m_0 = KuRecId();
            ((Vector*)r->m_24)->Zero();
            r->m_18 = 0;
        }
        KuLoc* l;
        if (pl && pl->Active() && (l = loc) != 0) {
            u32 x, y;
            void* h = 0;
            switch (GetInterfaceOffsets(&y, &x)) {
            case 1:
                h = l->m_68;
                break;
            case 2:
                h = (void*)(__w64 unsigned int)l->m_6c;
                break;
            case 3:
            case 4:
                h = (void*)(__w64 unsigned int)l->m_70;
                break;
            }
            if (h) {
                KuPlayer* p = m_28;
                InterfaceManager_Process* race = ((InterfaceManager_Process*)m_18->m_pPlayers->m_interface);
                int r = race->CreateInterface(h, p, 0, 0);
                ((InterfaceManager_Process*)m_18->m_pPlayers->m_interface)->SetOffset(r, (float)y, (float)x);
            }
        }
    }
    if (!m_968) {
        m_968 = CollideWithTeleporters();
        if (m_968) {
            HandlePreTeleport();
            m_95c = 0x96;
            m_974 = (pl && pl->m_b1 == 1) ? true : false;
            for (u32 i = 1; i < 3; i++) {
                if (m_918[i] && pl)
                    m_918[i]->SetState(pl->m_58, 1, 0);
                m_918[i] = 0;
                m_90c[i] = 0;
            }
            m_50.ReleaseSlavesBySlaveType(0x4D);
            if (pl)
                Rules()->SetCodeVariable(0x80A, pl->m_4c, 0, 0, 0, 0);
        }
    }
    if (m_a32) {
        KuPose pose;
        Extract_Keyframes(&pose);
        v0.Transform(m_140, *GetMatrix());
        m_250.Update(&v0, &m_a0, &pose, 0);
        m_a31 = 1;
    } else {
        m_a31 = 0;
    }
    if (!TestFlag(25)) {
        for (u32 k = 0; k < m_138->m_bc->m_38; k++) {
            KuJoint* jt = &m_138->m_bc->m_3c[k];
            KuRec60* rc = &m_recs[k];
            u32 bi = jt->m_0;
            Matrix* b = Bone(bi);
            if (jt->m_2) {
                v1 = (Vector&)Bone(bi - jt->m_2)->m[1];
            } else {
                v1.x = GetMatrix()->m[1][0];
                v1.y = GetMatrix()->m[1][1];
                v1.z = GetMatrix()->m[1][2];
            }
            if (rc->m_cfg.m_on) {
                float s = 0.1f - jt->m_4;
                float r = m_138->m_b8->m_4->m_8->m_44 * 0.5f;
                v0.x = v1.x * s + b->m[3][0];
                v0.y = v1.y * s + b->m[3][1];
                v0.z = v1.z * s + b->m[3][2];
                KuTag tag;
                if (PMR_KU_VIEWSTATES(Singleton<Gfx::GFX_Base>::pSingleton, tag) == Gfx::gSingleView.m_bits)
                    m_18->m_pTrails->Trail_AddSegment(&rc->m_8, &v0, (Vector*)Bone(jt->m_0 - 1)->m[2], r, r, m_138->m_b4->m_0->m_4,
                                      rc->m_cfg, rc->m_14);
            } else {
                rc->m_8 = -1;
            }
        }
    }
    m_18->m_pSlaveOwner = (Player_Base*)pl;
    if (m_900 <= 0) {
        if (!TestFlag(25)) {
            SelectMotionState(m_250.Heartbeat(this, GetVelocity(), 0), -1);
        } else {
            SelectMotionState(true, -1);
            m_250.MoveSlaves(GetVelocity(), GetMatrix());
        }
    }
    m_18->m_pSlaveOwner = 0;
    if (pl) {
        u32 id = pl->m_4c;
        Rules()->SetCodeVariable(0x7D1, id, V150(), 0, 0, 0);
        Rules()->SetCodeVariable(0x7D2, pl->m_4c, m_95c < 0 && m_958 > 0, 0, 0, 0);
        Rules()->SetCodeVariable(0x7D4, pl->m_4c, m_908 && V15C(), 0, 0, 0);
        Rules()->SetCodeVariable(0x7E1, pl->m_4c, m_350, 0, 0, 0);
        if (!m_930) {
            if (fabsf(m_954) > 0.35f && m_8ec > 0.3f)
                Rules()->SetCodeVariable(0x804, pl->m_4c, 0, 0, 0, 0);
            else
                Rules()->SetCodeVariable(0x804, pl->m_4c, -1, 0, 0, 0);
        } else {
            Rules()->SetCodeVariable(0x804, pl->m_4c, m_930, 0, 0, 0);
        }
        Rules()->SetCodeVariable(0x805, pl->m_4c, (m_134 >> 8) & 1, 0, 0, 0);
        if (!(fabsf(m_954) < 0.35f) && pl->Ctl()->Test4(5, 0, 0) && !(m_8ec < 0.3f) && m_248 == m_138 && !m_975) {
            if (m_954 < 0.0f)
                Rules()->SetCodeVariable(0x806, pl->m_4c, -1, 0, 0, 0);
            else
                Rules()->SetCodeVariable(0x806, pl->m_4c, 1, 0, 0, 0);
            switch (mode) {
            case 0:
            case 4:
            case 9:
            case 10:
            case 11:
                if (m_a28 < 300.0f) {
                    float inc = ((float)(m_930 * 2) + m_138->m_b4->m_4->m_48) * g_fDeltaTimeSec;
                    if (m_a28 > 200.0f)
                        inc *= 0.7f;
                    else if (m_a28 > 100.0f)
                        inc *= 0.85f;
                    m_a28 += inc;
                    if (m_a28 > 300.0f)
                        m_a28 = 300.0f;
                    Rules()->SetCodeVariable(0x807, pl->m_4c, (int)m_a28, 0, 0, 0);
                }
                break;
            }
        } else {
            Rules()->SetCodeVariable(0x806, pl->m_4c, 0, 0, 0, 0);
        }
        for (u32 i = 0; i < 8; i++)
            Rules()->SetCodeVariable(0x7F8, pl->m_4c, ((1 << i) & m_46c) != 0, 0, i, 0);
    }
    for (u32 i = 0; i < m_354; i++) {
        KuCritter* c = m_3d8[i].m_thing;
        if (c && !(c->m_30 & 3))
            c->Move(paused);
    }
    m_354 = m_352;
    if (m_354 > 0) {
        for (u32 i = 0; i < m_354; i++)
            m_3d8[i] = m_358[i];
        m_352 = 0;
    }
    if (!(m_46a & 8) && (m_46c & 8))
        m_250.ReleaseSlavesByType(0x14);
    if (!(m_46a & 0x10) && (m_46c & 0x10))
        m_97a = 0;
    m_46c = m_46a;
    m_46a = 0;
    if (!TestFlag(25) && !TestFlag(7) && !TestFlag(8) && !TestFlag(23)) {
        if (m_8ec > 0.0f && pl && pl->Ctl()->Test4(0, 0, 0)) {
            if (m_976 != 2) {
                m_976 = 2;
                m_250.ReleaseSlavesByType(0x3C);
                m_250.InitAllSlavesNow(this, &m_138->m_d8[5], 0x3C, 0);
            }
        } else if (m_976 != 1) {
            m_976 = 1;
            m_250.ReleaseSlavesByType(0x3C);
            m_250.InitAllSlavesNow(this, &m_138->m_d8[4], 0x3C, 0);
        }
    }
    if (pl && pl->Ctl()->m_2a0 == 0.0f && pl->Ctl()->m_2a8 == 0.0f && pl->Ctl()->m_2a4 == 0.0f &&
        pl->Ctl()->m_2ac == 0.0f) {
        KuBtn5 b = pl->Ctl()->m_15c;
        for (int i = 5; i != 0;) {
            if (b.b[--i])
                goto idle_reset;
        }
        m_9e4 += g_iDeltaTimeMS;
    } else {
idle_reset:
        m_9e4 = 0;
    }
    if (m_9e8 > 0)
        m_9e8 -= g_iDeltaTimeMS;
    if (m_9ec > 0) {
        m_9ec -= g_iDeltaTimeMS;
        if (pl)
            pl->m_ac = 0;
    }
    if (pl) {
        if (!m_970) {
            if (pl->m_8c != -1)
                m_970 = m_18->m_pNavPoints->GetNavPoint(pl->m_8c);
        } else if (pl->m_b2 && !m_958 && !pl->m_b1) {
            int id = pl->m_8c;
            KuNode* n = m_18->m_pNavPoints->GetNavPoint(id);
            if (n && (n->m_48 & 0x10))
                m_970 = n;
        }
        bool alive = m_18->m_pGameSettings->GetCodeVariable(2000, pl->m_4c, 0, 0, 0) != 0;
        if (alive && m_8d8 > 0)
            ResetTurbo();
        KuSlot* slot = 0;
        bool b;
        switch (mode) {
        case 0:
        case 4:
        case 5:
        case 9:
        case 10:
        case 11: {
            int n = ((KuMode*)m_18->m_pViewManager)->m_504;
            b = false;
            if (n >= 2 && n <= 3)
                slot = &m_138->m_b4->m_18;
            else
                slot = &m_138->m_b4->m_10;
            break;
        }
        case 1:
        case 2:
        case 3:
        case 6:
        case 7:
        case 8: {
            b = true;
            int n = ((KuMode*)m_18->m_pViewManager)->m_504;
            if (n >= 2 && n <= 3)
                slot = &m_138->m_b4->m_28;
            else
                slot = &m_138->m_b4->m_20;
            break;
        }
        }

        if (slot) {
            KuTimer* tm = m_90c[0];
            if ((tm && pl->m_50 == 1) || (!b && ((m_924 > 0 && tm && tm->m_8 - m_924 > 800) || TestFlag(19)))) {
                if (pl->m_50 == 0 && slot->m_4->m_0 == 1) {
                    m_9fc = slot->m_4->m_4;
                    u32 t = m_9f8;
                    if (t && m_9f4 < t) {
                        m_9f8 = 334;
                        m_9f4 = (t - m_9f4) * 334 / t;
                        pl->m_50 = 1;
                        goto slot_done;
                    }
                    m_9f4 = 0;
                    m_9f8 = 334;
                }
                pl->m_50 = 1;
            } else {
                if (pl->m_50 == 1 && slot->m_4->m_8 == 1) {
                    u32 t2 = m_9f8;
                    m_9fc = slot->m_4->m_c;
                    if (!t2 || m_9f4 >= t2) {
                        m_9f8 = 500;
                        m_9f4 = 0;
                    } else {
                        m_9f8 = 500;
                        m_9f4 = (t2 - m_9f4) * 500 / t2;
                    }
                }
                pl->m_50 = 0;
            }
slot_done:
            if (alive) {
                switch (mode) {
                case 0:
                case 4:
                case 5:
                case 9:
                case 10:
                case 11:
                    if (slot->m_0 > 2) {
                        m_a18 += g_iDeltaTimeMS;
                        if (m_a18 > 3000)
                            pl->m_50 = 2;
                    }
                    break;
                }
            }
        } else {
            pl->m_50 = 0;
        }
        if (V15C()) {
            if (pl->Ctl()->Test8(0x16, 0, 0) || (!pl->IsHuman() && !RulesQuery(2000, pl->m_4c, 0, 0, 0))) {
                bool ok = false;
                switch (Rules()->m_3be4) {
                case 7:
                    if (pl->IsHuman() && RulesQuery(0x7E6, pl->m_4c, 0, 0, 0) >= 0x19) {
                        ok = true;
                        if (!pl->m_60) {
                            u32 id = pl->m_4c;
                            Rules()->SetCodeVariable(0x7E6, id, Rules()->GetCodeVariable(0x7E6, id, 0, 0, 0) - 0x19, 0, 0, 0);
                        }
                    }
                    break;
                case 0:
                case 1:
                case 2:
                case 3:
                case 4:
                case 5:
                case 6:
                case 8:
                case 9:
                case 10:
                case 11:
                    ok = Has7E6(Rules(), pl->m_4c);
                    if (ok && !pl->m_60)
                        Rules()->SetCodeVariable(0x7E6, pl->m_4c, 0, 0, 1, 0);
                    break;
                }
                if (ok) {
                        if (!TestFlag30(27)) {
                            if (m_c) {
                                KuMsg m;
                                u32 nid = NetId();
                                m.m_4 = nid;
                                m.m_tag = 1;
                                KuAddr to;
                                to.a = 0;
                                to.b = 0;
                                m.Send(Sock(), to);
                            }
                            ActivatePowerPellet();
                        }
                }
            }
            if ((!m_a08 || !V15C()) && !m_97a) {
                if (pl->Ctl()->Test8(8, 0, 0) && !TestFlag30(27)) {
                    if (m_c) {
                        KuMsg m;
                        u32 nid = NetId();
                        m.m_4 = nid;
                        m.m_tag = 3;
                        KuAddr to;
                        to.a = 0;
                        to.b = 0;
                        m.Send(Sock(), to);
                    }
                    if (m_a28 >= 100.0f) {
                        bool busy = false;
                        for (u32 i = 0; i < m_354; i++) {
                            if (busy)
                                break;
                            KuCritter* c = m_3d8[i].m_thing;
                            if (c && c->m_10->m_hash == 0x129A71C4)
                                busy = c->m_4c8[1] == 1;
                        }
                        if (!busy) {
                            PlayNitro();
                            m_a28 -= 100.0f;
                            Rules()->SetCodeVariable(0x807, m_28->m_4c, (int)m_a28, 0, 0, 0);
                        }
                    }
                }
            }
        }
        if (m_a30) {
            u32 chance = 0;
            if (!pl->IsHuman() && pl->m_c0)
                chance = pl->m_c0->m_c;
            if (pl->IsHuman() || chance > 0) {
                u32 lim = 0, lim2 = 0;
                switch (m_a30) {
                default:
                    m_a2c = 0;
                    m_a30 = 0;
                    break;
                case 2:
                    if (m_5b8 > 0) {
                        lim = 300;
                        lim2 = 100;
                        m_a30 = 0;
                    }
                    break;
                case 1:
                    if (RulesQuery(0x7DD, pl->m_4c, 0, 0, 0) > 0) {
                        lim = 0x226;
                        lim2 = 0x15E;
                        m_a30 = 0;
                    }
                    break;
                case 3:
                    break;
                }
                if (!m_a30) {
                    if (pl->IsHuman() && m_a2c > lim) {
                        m_a30 = 3;
                        m_a2c = 0x226;
                        if (m_138->m_d4 > 11)
                            m_250.InitAllSlavesNow(this, &m_138->m_d8[11], 0xD, 0);
                    } else {
                        if (((pl->IsHuman() && m_a2c > lim2) || (chance > 0 && (u32)RandomArraySelection(99) < chance)) && !m_960 &&
                            m_138->m_b4->m_4->m_40) {
                            m_960 = m_138->m_b4->m_4->m_40;
                            SelectAnim(m_138->m_b4->m_4->m_40->m_4);
                        }
                        m_a2c = 0;
                    }
                } else if (m_a30 != 3) {
                    if (pl->IsHuman()) {
                        u32 k5 = pl->m_5c;
                        if (Singleton<IO::InputManager>::pSingleton->GetButtonState(k5, 0) == 2)
                            m_a2c += g_iDeltaTimeMS;
                        else
                            m_a2c = 0;
                    }
                } else if (m_a2c > g_iDeltaTimeMS) {
                    m_a2c -= g_iDeltaTimeMS;
                    m_9f0 = 0.05f;
                } else {
                    m_250.ReleaseSlavesByType(0xD);
                    m_a2c = 0;
                    m_9f0 = 1.0f;
                    m_a30 = 0;
                }
            } else {
                m_a30 = 0;
            }
        }
    }
    if (!pl || !(pl->m_48 & 1))
        m_97b = 0;
    if (pl && !pl->IsHuman() && pl->m_c0)
        pl->m_c0->Done();
    m_a32 = 0;
}

PMR_KOFFSET(Thing_PMR_Kart, m_134, 0x134); PMR_KOFFSET(Thing_PMR_Kart, m_958, 0x958); PMR_KOFFSET(Thing_PMR_Kart, m_1008, 0x1008);

#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(KuPlayer, m_c0) == PMR_PLAYERAI_BRAIN && __builtin_offsetof(KuPlayer, m_60) == PMR_PLAYER_REMOTE && __builtin_offsetof(KuPlayer, m_4c) == PMR_PLAYER_NUM), "KuPlayer (pmr/Player.h)");
#endif

#if !defined(_MSC_VER)
#include <stddef.h>
#include "pmr/AI_Base.h"
#include "pmr/PackRecords_Course.h"
#include "pmr/PackRecords_Thing.h"
static_assert(sizeof(void*) != 8 || (offsetof(KuChance, m_c) == offsetof(AI_Base, padA) + 2 && offsetof(KuType, m_hash) == offsetof(ThingTypeData, m_type)
              && offsetof(KuNode, m_48) == offsetof(NavPoint, m_kind) && offsetof(KuTimer, m_8) == offsetof(Script_KartItem, m_slaves.m_8)
              && offsetof(KuLoc, m_68) == offsetof(WGX_TilePoint2Point, m_68) && offsetof(KuLoc, m_6c) == offsetof(WGX_TilePoint2Point, m_6c)
              && offsetof(KuLoc, m_70) == offsetof(WGX_TilePoint2Point, m_70)), "Kart_Update's views (AI_Base, ThingTypeData, NavPoint, Script_KartItem, WGX_TilePoint2Point)");
#endif
