#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include <string.h>
#include "pmr/Singleton.h"

struct CVec4 { float x, y, z, w; };
struct EcXform { u8 pad0[0x30]; CVec4 m_pos; };

class Player_Base
{
public:
    u8 pad0[PMR_VIEW_SIZE(0x58, 0x80)];
    int m_58;
    void RefreshInterface();
    void Stop();
    void Play(int mode);
};
struct EcAnim { u8 pad0[8]; float m_8; float m_c; };
struct __declspec(align(16)) EcHit
{
    u32 m_0;
    void* m_4;
    u8 pad8[PMR_COLLISIONINFO_NORMAL + 4 - PMR_VIEW_SIZE(8, 0x10)];
    float m_44;
    u8 pad48[PMR_SIZEOF_CollisionInfo - PMR_COLLISIONINFO_NORMAL - 8];
};

class Thing_Base
{
public:
    virtual void V0();
    virtual void V4();
    virtual EcXform* GetXform();
    virtual void VC(); virtual void V10(); virtual void V14(); virtual void V18(); virtual void V1C();
    virtual void V20();
#if !defined(_MSC_VER)
    virtual ~Thing_Base();
#endif
    virtual void V24();
    virtual void V28(u8 mode, u32 value);
    virtual void V2C(); virtual void V30(); virtual void V34(); virtual void V38(); virtual void V3C();
    virtual void V40(); virtual void V44(); virtual void V48(); virtual void V4C();
    virtual void V50(); virtual void V54(); virtual void V58(); virtual void V5C();
    virtual void V60(); virtual void V64(); virtual void V68(); virtual void V6C();
    virtual void V70(); virtual void V74(); virtual void V78();
    virtual void V7C(int a, int b);
    virtual void V80(); virtual void V84(); virtual void V88(); virtual void V8C();
    virtual void V90(); virtual void V94(); virtual void V98(); virtual void V9C();
    virtual void VA0(); virtual void VA4(); virtual void VA8(); virtual void VAC();
    virtual void VB0(); virtual void VB4(); virtual void VB8(); virtual void VBC();
#if defined(_MSC_VER)
    virtual void VC0(EcHit* hit, int a, int b);
#else
    virtual void VC0(EcHit* hit, float a, int b);
#endif
    u8 pad4[PMR_VIEW_SIZE(0x28 - 4, 0x48)];
    Player_Base* m_28;
    u8 pad2c[4];
    union { u32 m_30; struct { u8 m_30pad[2]; u8 m_32; }; };
    u8 pad34[PMR_VIEW_SIZE(0x144 - 0x34, 0x198 - 0x60)];
    EcAnim* m_144;
    float m_148;
    float m_14c;
    u8 pad150[PMR_VIEW_SIZE(0x161 - 0x150, 0x1C1 - 0x1A8)];
    u8 m_161;
    u8 pad162[2];
    float m_164;
    u32 m_168;
    struct Rate { float m_v; void Div(float f) { m_v = m_v / f; } } m_16c;
    u8 pad170[PMR_VIEW_SIZE(0x2C0 - 0x170, 0x330 - 0x1D0)];
    u8 m_2c0;
    void Release();
};
class Thing_Destructible : public Thing_Base
{
public:
    void SetAnimationIndex(int s);
    void CacheAnimationIndex(int m);
};
class Thing_Destructible_Movable : public Thing_Destructible
{
public:
    void GetTrackPos(float v, const CVec4* pos);
};

struct EcEnt
{
    u8 pad0[6];
    u16 m_6;
    Thing_Destructible_Movable* m_8;
    u16 m_c;
    u8 m_e;
    u8 padf[PMR_VIEW_SIZE(0x1C - 0xF, 0x20 - 0x13)];
    u32 m_1c;
    u8 pad20[PMR_VIEW_SIZE(0x80 - 0x20, 0x90 - 0x24)];
};
struct EcEntP { EcEnt* p; };
#if defined(_MSC_VER)
struct EcList { EcEntP m_0; u32 m_4; EcEntP Items() const { return m_0; } };
#else
struct EcNavPt { u8 pad0[6]; u16 m_6; u8 pad8[4]; u16 m_c; u8 pade[0xA0 - 0xE]; };
struct EcNavP { EcNavPt* p; };
struct EcList { EcNavP m_0; u32 m_4; EcNavP Items() const { return m_0; } };
#endif

class EcFx
{
public:
    virtual void V0(); virtual void V4(); virtual void V8(); virtual void VC();
    virtual void Init();
    u8 pad4[0x64 - 4];
    void* m_64;
    void* m_68;
    __w64 unsigned int m_6c;   // (the tile: TACCamera's m_self)
};
#if defined(_MSC_VER)
typedef int EcPlayerId;
#define EC_THING_PLAYER(o) (((int*)(o))[10])
#else
typedef Player_Base* EcPlayerId;
#define EC_THING_PLAYER(o) (*(EcPlayerId*)((u8*)(o) + 0x50))
#endif
class EcFx2
{
public:
    virtual void V0(); virtual void V4(); virtual void V8(); virtual void VC();
    virtual void Init();
    virtual void V14();
    virtual void SetId(EcPlayerId id);
    u8 pad4[PMR_VIEW_SIZE(0x70 - 4, 0x68 - 8)];
    __w64 int m_70;
    void SetPos(const CVec4* p);
};
EcFx* CreateFx();
EcFx2* CreateFx2();

class CameraStack
{
public:
    __w64 int GetPlayer();
    void Push(void* fx, int instant);
    void PushAndReplace(void* fx, int instant);
    void Play(int id, int b);
    void SetHold(bool on);
    void ReturnToPlayerFromTAC(bool on);
};
class ViewManager_Process
{
public:
    u8 pad0[PMR_VIEWMANAGER_PLAYERMODE];
    s16 m_504;
    CameraStack* GetPlayerCameraStack(EcPlayerId id);
    u32 GetTotalCameras();
    void EnableView(u32 i, bool on);
    void SetPlayerMode(int n);
    CameraStack* GetCameraByIndex(u32 i);
};
class Tiles_Process { public: void CreateTile(EcEnt* e, int a); };
class World_Process { public: EcList* GetNavHolder(); void World_FilterGXTiles(u32 id, int mode); };
struct EcBig { u8 pad0[PMR_VIEW_SIZE(0xC9385, 0xF980D)]; u8 m_c9385; };
struct EcBc { u8 pad0[PMR_VIEW_SIZE(0x24, 0x30)]; EcBig* m_24; };
struct EcWorld
{
    u8 pad0[PMR_VIEW_SIZE(0xBC, 0xE0)];
    EcBc* m_bc;
    u8 padc0[PMR_VIEW_SIZE(4, 0x8)];
    ViewManager_Process* m_c4;
    u8 padc8[PMR_VIEW_SIZE(0xE8 - 0xC8, 0x40)];
    World_Process* m_e8;
    u8 padec[PMR_VIEW_SIZE(0xF8 - 0xEC, 0x18)];
    Tiles_Process* m_f8;
};
namespace Gfx { class GFX_Base { public: bool IsViewportEnabled(u32 i); }; }
class Camera { public: static float s_blendSpeed; };
class TypeRegistrationObject { public: unsigned int m_id; int m_hash; };
class RailCamera { public: static TypeRegistrationObject m_TypeID; };
#if defined(_MSC_VER)
void TimeHandler_SetSlowMotion(float t);
#else
extern "C" void TimeHandler_SetSlowMotion(float t);
#endif

struct EcCmd1 { u8 m_0; u8 m_1; u8 m_2; u8 m_3; u8 pad4[PMR_VIEW_SIZE(0x14, 0x24)]; int m_18; float m_1c; };
struct EcCmd2 { __w64 unsigned int m_0; u8 m_4; u8 pad5[3]; int* m_8; };
struct EcSel { __w64 unsigned int m_0; u8 pad4[4]; u8 m_8; };
struct EcCmdC { u8 m_0; u8 m_1; u8 m_2; u8 m_3; u8 pad4[0xC]; EcSel* m_10; };
struct EcCmdG { u8 m_0; u8 m_1; u8 m_2; u8 m_3; float m_4; u32 m_8; u32 m_c; __w64 unsigned int m_10; u8 m_14; };
struct EcLink { u8 pad0[PMR_VIEW_SIZE(8, 0x10)]; u8 m_8; u8 m_9; u8 m_a; u8 padb; u8* m_c; };
struct EcCmdX { u8 pad0[0x16]; u8 m_16; u8 m_17; EcLink* m_18; };
struct EcCmd15 { u8 m_0; u8 m_1; u8 pad2[2]; __w64 unsigned int m_4; u32 m_8; };
struct EcCmd { int m_0; void* m_4; };

static __forceinline EcFx2* MakeFx(EcCmd2* d, EcPlayerId id, Thing_Destructible_Movable* o)
{
    int v = *d->m_8;
    EcFx2* fx = CreateFx2();
    fx->Init();
    fx->SetId(id);
    fx->m_70 = v;
    fx->SetPos(&o->GetXform()->m_pos);
    return fx;
}

class ActionManager_Process
{
public:
#if defined(_MSC_VER)
    virtual void V0();
#else
    virtual ~ActionManager_Process();
#endif
    virtual void V4(); virtual void V8(); virtual void VC();
    virtual void V10(); virtual void V14(); virtual void V18(); virtual void V1C();
    virtual void V20(); virtual void V24(); virtual void V28(); virtual void V2C(); virtual void V30();
    virtual void OnSpawn(EcCmd* cmd, EcEnt* e);
    u8 pad4[PMR_ACTMGR_20 - sizeof(void*)];
    EcWorld* m_20;
    u8 pad24[PMR_ACTMGR_2C - PMR_VIEW_SIZE(0x24, 0x30)];
    s16 m_2c;
    u8 m_2e[5];
    EcEnt* GetSelectedTACTile(__w64 unsigned int name, u32* iter, __w64 unsigned int scope);
    ViewManager_Process* Racers() { return m_20->m_c4; }
    void ChangeMode(EcCmd* cmd, __w64 unsigned int scope);   // scope: the WGX_TileBase*
};

// FUNCTION: PMR 0x00437B20 // PSP: ActionManager_Process::ChangeMode(TACScript_A_ChangeMode*, WGX_TileBase*)
void ActionManager_Process::ChangeMode(EcCmd* cmd, __w64 unsigned int scope)
{
    union { u32 iter; bool instant; };
    iter = 0;
    switch (cmd->m_0)
    {
    case 1:
        if (m_20 && m_20->m_c4)
        {
            EcCmd1* d = (EcCmd1*)cmd->m_4;
            u32 n = m_20->m_c4->GetTotalCameras();
            for (u32 i = 0; i < n; i++)
            {
                CameraStack* r = Racers()->GetCameraByIndex(i);
                if (r && r->GetPlayer())
                {
                    if (!d || d->m_1 == 4)
                    {
                        instant = false;
                        if (!d || (d->m_18 && d->m_2))
                            Camera::s_blendSpeed = 1.0f / ((float)d->m_18 * 0.001f);
                        else
                        {
                            instant = true;
                            Camera::s_blendSpeed = 100.0f;
                        }
                        r->ReturnToPlayerFromTAC(instant);
                    }
                    else
                    {
                        if (m_2c)
                            r->SetHold(d->m_18 == 0 || d->m_2 == 0);
                        EcFx* fx = CreateFx();
                        fx->Init();
                        fx->m_68 = d;
                        fx->m_6c = scope;
                        fx->m_64 = m_20;
                        if (!d->m_2 || d->m_18 <= 0)
                            r->Push(fx, 1);
                        else
                        {
                            r->Push(fx, 0);
                            Camera::s_blendSpeed = 1.0f / ((float)d->m_18 * 0.001f);
                        }
                    }
                }
                TimeHandler_SetSlowMotion(d->m_1c * 0.01f);
            }
            if (!d || d->m_1 == 4)
            {
                if (m_2c)
                {
                    m_20->m_c4->SetPlayerMode(m_2c);
                    for (u32 j = 0; j < 5; j++)
                        m_20->m_c4->EnableView(j, m_2e[j] != 0);
                    m_2c = 0;
                    return;
                }
            }
            else if (!m_2c)
            {
                m_2e[0] = Singleton<Gfx::GFX_Base>::pSingleton->IsViewportEnabled(0);
                m_2e[1] = Singleton<Gfx::GFX_Base>::pSingleton->IsViewportEnabled(1);
                m_2e[2] = Singleton<Gfx::GFX_Base>::pSingleton->IsViewportEnabled(2);
                m_2e[3] = Singleton<Gfx::GFX_Base>::pSingleton->IsViewportEnabled(3);
                m_2e[4] = Singleton<Gfx::GFX_Base>::pSingleton->IsViewportEnabled(4);
                m_2c = m_20->m_c4->m_504;
                m_20->m_c4->SetPlayerMode(1);
                return;
            }
        }
        break;
    case 2:
        if (m_20 && m_20->m_c4)
        {
            EcCmd2* d = (EcCmd2*)cmd->m_4;
            EcEnt* e = GetSelectedTACTile(d->m_0, &iter, scope);
            if (e)
            {
                do
                {
                    Thing_Destructible_Movable* o = e->m_8;
                    EcPlayerId id = EC_THING_PLAYER(o);
                    CameraStack* r = Racers()->GetPlayerCameraStack(id);
                    switch (d->m_4)
                    {
                    case 2:
                        r->PushAndReplace(MakeFx(d, id, o), 0);
                        break;
                    case 1:
                        r->Play(RailCamera::m_TypeID.m_id + 2, 0);
                        break;
                    case 0:
                        r->Push(MakeFx(d, id, o), 0);
                        break;
                    }
                    e = GetSelectedTACTile(d->m_0, &iter, scope);
                } while (e);
                return;
            }
        }
        break;
    case 0xC:
    {
        EcCmdC* d = (EcCmdC*)cmd->m_4;
        EcSel* s = d->m_10;
        bool filter = false;
        u32 id = 0;
        switch (s->m_8)
        {
        case 1:
        {
            EcEnt* e = (EcEnt*)s->m_0;
            if (e)
            {
                switch (d->m_3)
                {
                case 1:
                    e->m_c = 1;
                    return;
                case 0:
                    e->m_c = 0;
                    return;
                }
            }
            break;
        }
        case 2:
            filter = true;
            id = s->m_0;
        case 4:
        {
            EcList* l;
            if (m_20 && m_20->m_e8 && (l = m_20->m_e8->GetNavHolder()) != 0)
            {
                for (u32 i = 0; i < l->m_4; i++)
                {
                    if (!filter || l->Items().p[i].m_6 == id)
                    {
                        switch (d->m_3)
                        {
                        case 1:
                            l->Items().p[i].m_c = 1;
                            break;
                        case 0:
                            l->Items().p[i].m_c = 0;
                            break;
                        }
                    }
                }
                return;
            }
            break;
        }
        default:
            return;
        }
        break;
    }
    case 3:
    case 4:
    case 5:
    case 6:
    case 9:
    case 0xB:
    case 0xD:
    case 0xE:
    case 0x11:
    case 0x12:
    case 0x13:
    case 0x14:
    {
        EcCmdG* d = (EcCmdG*)cmd->m_4;
        EcEnt* e = GetSelectedTACTile(d->m_10, &iter, scope);
        if (e)
        {
            do
            {
                switch (d->m_3)
                {
                case 0:
                    e->m_c = 0;
                    if (m_20 && e->m_8)
                        e->m_8->Release();
                    e->m_c = 0;
                    break;
                case 1:
                    e->m_e &= ~1;
                    if (m_20 && m_20->m_f8)
                    {
                        e->m_c = 1;
                        m_20->m_f8->CreateTile(e, 1);
                        OnSpawn(cmd, e);
                    }
                    break;
                case 2:
                {
                    Thing_Destructible_Movable* o;
                    if (m_20 && (o = e->m_8) != 0)
                    {
                        EcHit hit;
                        memset(&hit, 0, sizeof(hit));
                        hit.m_44 = 1.0f;
                        hit.m_4 = o;
                        o->V7C(0, 0);
                        o->VC0(&hit, 0, 100000);
                    }
                    e->m_e |= 1;
                    break;
                }
                case 3:
                {
                    Thing_Destructible_Movable* o;
                    if (m_20 && (o = e->m_8) != 0)
                    {
                        if (d->m_14)
                            o->m_32 |= 0x40;
                        else
                            o->m_32 &= ~0x40;
                    }
                    if (d->m_14)
                        e->m_e |= 2;
                    else
                        e->m_e &= ~2;
                    break;
                }
                case 4:
                {
                    Thing_Destructible_Movable* o;
                    if (m_20 && (o = e->m_8) != 0)
                    {
                        if (d->m_0)
                            o->m_30 |= 0x10;
                        else
                            o->m_30 &= ~0x10;
                    }
                    if (d->m_0)
                        e->m_e |= 4;
                    else
                        e->m_e &= ~4;
                    break;
                }
                case 5:
                    if (m_20 && e->m_8)
                        e->m_8->SetAnimationIndex(d->m_1);
                    break;
                case 6:
                    if (m_20 && e->m_8)
                        e->m_8->CacheAnimationIndex(d->m_1);
                    break;
                case 8:
                    if (m_20)
                    {
                        Thing_Destructible_Movable* o = e->m_8;
                        if (!o && m_20->m_f8)
                        {
                            bool changed = false;
                            if (e->m_c != 1)
                            {
                                changed = true;
                                e->m_c = 1;
                            }
                            m_20->m_f8->CreateTile(e, 0);
                            o = e->m_8;
                            if (changed)
                                OnSpawn(cmd, e);
                        }
                        if (o)
                            o->m_2c0 = 0;
                    }
                    break;
                case 9:
                    if (m_20 && !e->m_8)
                        e->m_8->m_2c0 = 1;
                    break;
                case 0xA:
                {
                    Thing_Destructible_Movable* o;
                    if (m_20 && (o = e->m_8) != 0)
                        o->m_30 |= 0x10;
                    e->m_e |= 4;
                    break;
                }
                case 0xB:
                {
                    Thing_Destructible_Movable* o;
                    if (m_20 && (o = e->m_8) != 0)
                        o->m_30 &= ~0x10;
                    e->m_e &= ~4;
                    break;
                }
                }
                Thing_Destructible_Movable* o;
                if (cmd->m_0 == 0xB && m_20 && (o = e->m_8) != 0)
                {
                    switch (d->m_2)
                    {
                    case 2:
                    {
                        float v = o->m_14c = o->m_144->m_c;
                        o->GetTrackPos(v, &o->GetXform()->m_pos);
                        break;
                    }
                    case 1:
                    {
                        float v = o->m_14c = o->m_144->m_8;
                        o->GetTrackPos(v, &o->GetXform()->m_pos);
                        break;
                    }
                    }
                    o->m_161 = 1;
                    o->m_164 = d->m_4;
                    o->m_168 = d->m_8;
                    o->m_16c.m_v = d->m_4 - o->m_148;
                    if (d->m_8)
                        o->m_16c.Div((float)d->m_8);
                }
                e = GetSelectedTACTile(d->m_10, &iter, scope);
            } while (e);
            return;
        }
        break;
    }
    case 7:
    {
        EcCmdG* d = (EcCmdG*)cmd->m_4;
        if (m_20 && m_20->m_e8)
        {
            m_20->m_e8->World_FilterGXTiles(d->m_c, d->m_3);
            return;
        }
        break;
    }
    case 8:
    {
        EcCmdG* d = (EcCmdG*)cmd->m_4;
        if (m_20 && m_20->m_bc->m_24)
        {
            EcEnt* e = GetSelectedTACTile(d->m_10, &iter, scope);
            if (e)
            {
                do
                {
                    Player_Base* x;
                    if (e->m_8 && (x = e->m_8->m_28) != 0)
                    {
                        switch (d->m_3)
                        {
                        case 1:
                            x->RefreshInterface();
                            if (d->m_2 == 2 || d->m_2 == 3)
                                x->Play(2);
                            m_20->m_bc->m_24->m_c9385 = 1;
                            break;
                        case 0:
                            if (x->m_58 != -1)
                            {
                                if (d->m_2 == 1 || d->m_2 == 3)
                                    x->Stop();
                                else
                                    x->Play(1);
                            }
                            m_20->m_bc->m_24->m_c9385 = 0;
                            break;
                        }
                    }
                    e = GetSelectedTACTile(d->m_10, &iter, scope);
                } while (e);
                return;
            }
        }
        break;
    }
    case 0x10:
    {
        EcCmdX* d = (EcCmdX*)cmd->m_4;
        if (d->m_18)
        {
            d->m_18->m_a = d->m_16;
            if (d->m_18->m_8 == 2)
            {
                d->m_18->m_c[2] = d->m_17;
                return;
            }
        }
        break;
    }
    case 0x15:
    {
        EcCmd15* d = (EcCmd15*)cmd->m_4;
        for (EcEnt* e = GetSelectedTACTile(d->m_4, &iter, scope); e; e = GetSelectedTACTile(d->m_4, &iter, scope))
        {
            if (e->m_8)
                e->m_8->V28(d->m_1, d->m_8);
            switch (d->m_1)
            {
            case 2:
                e->m_1c = d->m_8;
                break;
            case 1:
                e->m_e |= 8;
                break;
            case 0:
                e->m_e &= ~8;
                break;
            }
        }
        break;
    }
    }
}

#if !defined(_MSC_VER) && __SIZEOF_POINTER__ == 8
static_assert(__builtin_offsetof(EcFx2, m_70) == 0x68, "EcFx2 is RailCamera (m_track natively +0x68)");
static_assert(__builtin_offsetof(EcHit, m_44) == 0x64 && sizeof(EcHit) == 0xB0, "EcHit is CollisionLib::CollisionInfo (m_pos.y)");
static_assert(__builtin_offsetof(EcLink, m_8) == 0x10 && __builtin_offsetof(EcLink, m_a) == 0x12 && __builtin_offsetof(EcLink, m_c) == 0x18,
              "EcLink is TACScript_Variable (m_type / m_a / m_params)");
static_assert(__builtin_offsetof(EcCmdX, m_18) == 0x18 && __builtin_offsetof(EcCmdC, m_10) == 0x10 && __builtin_offsetof(EcSel, m_8) == 0xC,
              "EcCmdX / EcCmdC / EcSel are TACScript_ChangeMode_Timer / _Tiles / TACScript_A_SelectTile");
#endif
