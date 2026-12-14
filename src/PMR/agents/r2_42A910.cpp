#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/KartLayout.h"
#include "pmr/NetworkProcessView.h"   // PMR_NETPROC_CONNECTION
#include "pmr/VSlots.h"
#include "pmr/Singleton.h"

#if defined(_MSC_VER)
class Vector
#else
class alignas(16) Vector
#endif
{
public:
    float x, y, z, w;
    Vector& operator=(const Vector& o);
    void Assign(const Vector& o) { *this = o; }
    void Identity();
    void SetDiff(const Vector& a, const Vector& b);
    void Scale(float s);
    void ScaleAdd(const Vector& p, const Vector& v, float t);
};
class __declspec(align(16)) CVec4A : public Vector
{
public:
    CVec4A& operator=(const Vector& o) { Vector::operator=(o); return *this; }
};
struct KnXform { u8 pad0[0x30]; Vector m_pos; };

class GameSettings_Process { public: u32 GetCodeVariable(u32 code, u32 index, u32 c, u32 d, u32 e); };
class KnClock { public: virtual void V0(); PMR_VDTOR_2ND virtual u32 GetTime(); };
struct KnClockHolder { u8 pad0[PMR_NETPROC_CONNECTION]; KnClock* m_3c; };
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || __builtin_offsetof(KnClockHolder, m_3c) == 0x58, "Network_Process's connection natively");
#endif
struct KnWorldPad { u8 pad0[PMR_GAMEPROC(0x6C)]; };
struct KnRules { GameSettings_Process* m_rules; __w64 unsigned int m_4; };
struct KnClockSrc { KnClockHolder* m_0; };
class KnWorld : public KnWorldPad, public KnRules, public KnClockSrc {};

#if defined(_MSC_VER)
struct NetVector24 { void Set(const Vector* v); void Get(Vector* v); bool Changed(void* last); u8 pad[10]; };
#else
struct alignas(16) NetVectorRet { float x, y, z, w; NetVectorRet(const NetVectorRet&); };
struct NetVector24 { void Set(const Vector* v); NetVectorRet Get_() const PMR_NATIVE_SYMBOL("_ZNK11NetVector24cv6VectorEv");
    void Get(Vector* v) { NetVectorRet r = Get_(); v->x = r.x; v->y = r.y; v->z = r.z; v->w = r.w; }
    bool Changed(void* last); u8 pad[10]; };
#endif
#if defined(_MSC_VER)
struct KnVel { void Set(const Vector* v); void Get(Vector* v); bool Changed(void* last); u8 pad[6]; };
#else
struct KnVel { void Set(const Vector* v); NetVectorRet Get_() const PMR_NATIVE_SYMBOL("_ZNK7C42B3006ToVec4Ev");
    void Get(Vector* v) { NetVectorRet r = Get_(); v->x = r.x; v->y = r.y; v->z = r.z; v->w = r.w; }
    bool Changed(void* last); u8 pad[6]; };
#endif
struct KnRot { void Set(const void* q); void Get(Vector* v); bool Changed(void* last); u8 pad[8]; };
struct KnPacket
{
    u8 pad0[4];
    u32 m_4;
    KnRot m_8;
    NetVector24 m_10;
    KnVel m_1a;
    u16 m_20;
    s16 m_22;
    u8 m_24;
};
class KnPeer
{
public:
    virtual void V0(); PMR_VDTOR_2ND virtual void V4(); virtual void V8(); virtual void VC();
    virtual KnPacket* GetIn();
    virtual KnPacket* GetOut();
};
struct KnLink
{
    u8 pad0[PMR_VIEW_SIZE(0xC, 0x10)];
    KnPeer* m_peer;
    KnPacket* In() { KnPeer* p = m_peer; return p ? p->GetIn() : 0; }
    KnPacket* Out() { KnPeer* p = m_peer; return p ? p->GetOut() : 0; }
};

class KnRec
{
public:
    u8 pad0[0x2C];
    u8 m_2c;
    u8 m_2d;
    u8 m_2e;
    u8 pad2f[0x38 - 0x2F];
    int m_38;
    void SetPos(const Vector* p);
    void SetVel(const Vector* v);
    void SetNetPos(const Vector* p);
    void SetNetVel(const Vector* v);
    void SetNetRot(const Vector* q);
    void SetLag(u32 ms);
    void SetDelta(u32 ms);
    void SetPredPos(const Vector* p);
    void SetPredVel(const Vector* v);
    void SetTarget(const Vector* p);
};
class KartPositionExtrapolator
{
public:
    void Track(const Vector* pos, const Vector* vel, const Vector* rot, u32 t);
    void UpdateKart(void* kart);
    void Get(Vector* pos, Vector* vel, u32 t);
};
class KnPath
{
public:
    void Track(const Vector* pos, const Vector* vel, const Vector* rot, u32 t);
    void Predict(Vector* pos, Vector* vel, u32 t, void* path);
};
class KnBlend : public Vector
{
public:
    KnBlend& operator=(const Vector& o) { Vector::operator=(o); return *this; }
    void Set(const Vector* a, const Vector* b);
};
class KnInterp
{
public:
    void Start(const Vector* p0, const Vector* v0, u32 t0, const Vector* p1, const Vector* v1, u32 t1);
    void Sample(Vector* p, u32 t);
};
class KnRotInterp { public: void Start(const void* q0, u32 t0, const Vector* q1, u32 t1); };
namespace sbi { class DistributedInterval { public: bool DoInterval(u32 id); void SuppressIntervalThisFrame(u32 id); }; }
class KnReplay
{
public:
    virtual void V0(); PMR_VDTOR_2ND virtual void V4(); virtual void V8();
    virtual bool Record(u16 t, const Vector* pos, const void* rot, int c);
    virtual void V10();
    virtual void SetMode(u32 m);
};
class KnReader { public: virtual void V0(); PMR_VDTOR_2ND virtual void V4(); virtual bool Read(u32* step, Vector* pos, Vector* rot, u8* flag); };
struct KnPlayer { u8 pad0[PMR_VIEW_SIZE(0x4C, 0x74)]; u32 m_4c; };
extern "C" u32 TimeGetTime();

class Thing_Base
{
public:
    virtual void V0();
    virtual void V4();
    virtual KnXform* GetXform();
    virtual Vector* GetVel();
    virtual void V10(); virtual void V14(); virtual void V18(); virtual void V1C();
    virtual void V20();
#if !defined(_MSC_VER)
    virtual ~Thing_Base();
#endif
    virtual void V24(); virtual void V28(); virtual void V2C();
    virtual void V30(); virtual void V34(); virtual void V38(); virtual void V3C();
    virtual void V40(); virtual void V44(); virtual void V48(); virtual void V4C();
    virtual void V50(); virtual void V54(); virtual void V58(); virtual void V5C();
    virtual void V60(); virtual void V64(); virtual void V68(); virtual void V6C();
    virtual void V70(); virtual void V74();
    virtual int GetHP();
    u8 pad4[PMR_KPAD(0x4, 0xC)];
    KnLink* m_c;
    u8 pad10[PMR_KPAD(0x10, 0x14)];
    KnWorld* m_14;
    u8 pad18[PMR_KPAD(0x18, 0x28)];
    KnPlayer* m_28;
    u8 pad2c[4];
    u32 m_30;
    u8 pad34[PMR_KPAD(0x34, 0xA0)];
    u8 m_a0[0x10];
    u8 padb0[PMR_KPAD(0xB0, 0x134)];
    u32 m_134;
    u8 pad138[PMR_KPAD(0x138, 0x470)];
    KnRec* m_470;
    u8 pad474[PMR_KPAD(0x474, 0x8EC)];
    float m_8ec;
    u8 pad8f0[PMR_KPAD(0x8F0, 0x9E4)];
    u32 m_9e4;
    u8 pad9e8[PMR_KPAD(0x9E8, 0xD94)];
    u8 m_d94;
    u8 padd95[PMR_KPAD(0xD95, 0xDA4)];
    u8 m_da4[PMR_KPAD(0xDA4, 0xDB0)];
    KnPath m_db0;
    u8 paddb1[0xDF0 - 0xDB1];
    KartPositionExtrapolator m_df0;
    u8 paddf1[PMR_KPAD(0xDF1, 0xF30)];
    KnInterp m_f30;
    u8 padf31[0xFB0 - 0xF31];
    KnRotInterp m_fb0;
    u8 padfb1[0xFF0 - 0xFB1];
    Vector m_ff0;
    u32 m_1000;
    u32 m_1004;
    u8 pad1008[4];
    u32 m_100c;
    u8 m_1010[8];
    u8 m_1018[0xA];
    u8 m_1022[0xE];
    u32 m_1030;
    u32 m_1034;
    u8 pad1038[8];
    Vector m_1040;
    Vector m_1050;
    u32 m_1060;
    u8 pad1064[0xC];
    Vector m_1070;
    Vector m_1080;
    KnBlend m_1090;
    Vector m_10a0;
    u8 pad10b0[0x10C0 - 0x10B0];
    u32 m_10c0;
    u8 m_10c4;
    u8 pad10c5;
    u16 m_10c6;
    u16 m_10c8;
    u8 pad10ca[0x10E0 - 0x10CA];
    KnReplay* m_10e0;
    KnReader* m_10e4;

    GameSettings_Process* Rules() { KnRules* r = m_14; return r->m_rules; }
    __forceinline KnClock* Clock() { KnClockSrc* c = m_14; return c->m_0->m_3c; }
    KnRec* Rec() { return m_470; }
    bool IsRemote() { return (m_30 >> 27) & 1; }
    bool Flag29() { return (m_134 >> 29) & 1; }
    u32 PlayerId() { return m_28->m_4c; }
    u32 LockId() const { return m_10c0; }
    KnPacket* Out() { if (m_c) { KnPeer* p = m_c->m_peer; if (p) return p->GetOut(); } return 0; }
    KnPacket* In() { if (m_c) { KnPeer* p = m_c->m_peer; if (p) return p->GetIn(); } return 0; }
    virtual bool DynamicMove(float dt, u32 b, char c);
};

class Thing_PMR_Kart : public Thing_Base
{
public:
#if !defined(_MSC_VER)
    virtual u32 GetWorldTileType();
#endif
    virtual bool DynamicMove(float dt, u32 b, char c);
};

// FUNCTION: PMR 0x0042A910 // PSP: Thing_PMR_Kart::DynamicMove(float, unsigned int, char)
bool Thing_PMR_Kart::DynamicMove(float dt, u32 b, char c)
{
    KnPacket* out = 0;
    bool ok;

    bool single = Rules()->GetCodeVariable(0x7D7, 0, 0, 0, 0) == 1;
    if (!IsRemote())
    {
        ok = Thing_Base::DynamicMove(dt, b, c);
        if (Out())
        {
            out = Out();
            u32 now = TimeGetTime();
            if (now - m_1000 > 0x50)
            {
                m_1000 = now;
                CVec4A vel, rot, nextPos, nextVel;
                vel = *GetVel();
                vel.Scale(0.001f);
                if (m_470 && m_470->m_2e)
                    rot = m_ff0;
                else
                    rot.Identity();
                m_1040.Assign(GetXform()->m_pos);
                m_1050 = vel;
                int path = 0;
                m_1034 = now;
                if (m_470 && m_470->m_2c)
                {
                    CVec4A wasPos, wasVel;
                    path = m_470->m_38;
                    if (!path)
                        m_df0.Get(&wasPos, &wasVel, now);
                    else
                        m_db0.Predict(&wasPos, &wasVel, now, m_da4);
                    m_1090.Set(&m_1040, &wasPos);
                }
                u32 later = now + 250;
                if (!path)
                {
                    m_df0.Track(&GetXform()->m_pos, &vel, &rot, now);
                    m_df0.UpdateKart(this);
                    m_df0.Get(&nextPos, &nextVel, now + 250);
                }
                else
                {
                    m_db0.Track(&GetXform()->m_pos, &vel, &rot, now);
                    m_db0.Predict(&nextPos, &nextVel, later, m_da4);
                }
                if (m_470 && m_470->m_2c)
                {
                    m_1090.Assign(GetXform()->m_pos);
                    m_10a0 = nextPos;
                    m_470->SetTarget(&m_1090);
                }
                u32 prev = out->m_4;
                out->m_4 = Clock()->GetTime();
                out->m_1a.Set(&nextVel);
                out->m_10.Set(&nextPos);
                out->m_8.Set(m_a0);
                out->m_20 = GetHP();
                out->m_22 = (s16)(m_8ec * 0.5f);
                if (Flag29())
                    out->m_24 |= 1;
                else
                    out->m_24 &= ~1;
                if (m_470)
                {
                    m_470->SetDelta(out->m_4 - prev);
                    {
                        CVec4A sent;
                        out->m_10.Get(&sent);
                        m_470->SetNetPos(&sent);
                    }
                    {
                        CVec4A sent;
                        out->m_1a.Get(&sent);
                        m_470->SetNetVel(&sent);
                    }
                    m_470->SetNetRot(&rot);
                    if (m_470->m_2d)
                        m_f30.Start(&GetXform()->m_pos, &vel, now, &nextPos, &nextVel, later);
                }
            }
            u32 t;
            if (m_470 && (t = TimeGetTime()) > m_1060)
            {
                CVec4A at;
                m_f30.Sample(&at, t);
                m_1080.SetDiff(at, m_1070);
                u32 dt2 = t - m_1060;
                m_1080.Scale(1.0f / (float)dt2);
                m_1070 = at;
                m_1060 = t;
                m_470->SetPredPos(&m_1070);
                m_470->SetPredVel(&m_1080);
            }
        }
        else
        {
            if (m_10c4)
            {
                bool multi = !single;
                GameSettings_Process* rules = Rules();
                bool on = rules->GetCodeVariable(0x7D5, m_28->m_4c, 0, 0, 0) != 0;
                if (multi)
                {
                    if (!Singleton<sbi::DistributedInterval>::pSingleton->DoInterval(LockId()) && !on)
                        goto done;
                    bool r = m_10e0->Record(m_10c6, &GetXform()->m_pos, m_a0, 0);
                    Singleton<sbi::DistributedInterval>::pSingleton->SuppressIntervalThisFrame(LockId());
                    if (r)
                        m_10c6 = 0;
                }
                if (on)
                {
                    u32 mode = rules->GetCodeVariable(0x7DD, PlayerId(), 0, 0, 0);
                    m_10e0->SetMode(mode);
                    m_10c4 = 0;
                }
            }
        }
    }
    else
    {
        if (m_1004 < 1000)
            ok = Thing_Base::DynamicMove(dt, b, c);
        else
        {
            CVec4A old;
            old = GetXform()->m_pos;
            GetXform()->m_pos.ScaleAdd(old, *GetVel(), dt);
            m_1004 = 0;
            ok = true;
        }
        u32 now = TimeGetTime();
        CVec4A pos, vel;
        pos = GetXform()->m_pos;
        vel = *GetVel();
        vel.Scale(0.001f);
        if (!m_c || !m_c->In())
        {
            if (m_10c4 && m_10e4)
            {
                bool read = m_10c6 >= m_10c8;
                if (read)
                    m_10c6 -= m_10c8;
                CVec4A to, step, turn;
                u16 t;
                u8 flag;
                for (t = 0; read && t <= m_10c6; t += now)
                {
                    now = 0;
                    read = m_10e4->Read(&now, &to, &turn, &flag);
                    if (!read)
                    {
                        m_10c4 = 0;
                        goto done;
                    }
                }
                if (read)
                {
                    m_10c8 = t - m_10c6;
                    m_10c6 = 0;
                    step.SetDiff(to, pos);
                    step.Scale(1.0f / (float)m_10c8);
                    m_f30.Start(&pos, &vel, 0, &to, &step, m_10c8);
                    m_fb0.Start(m_a0, 0, &turn, m_10c8);
                    m_9e4 = 0;
                }
            }
        }
        else if (m_d94)
        {
            KnPacket* in = In();
            if (m_100c != in->m_4)
            {
                if (m_470)
                    m_470->SetDelta(in->m_4 - m_100c);
                u32 t = Clock()->GetTime();
                if (t > in->m_4)
                    m_1030 = t - in->m_4;
            }
            if (m_470)
            {
                m_470->SetLag(m_1030);
                {
                    CVec4A got;
                    in->m_10.Get(&got);
                    m_470->SetNetPos(&got);
                }
                {
                    CVec4A got;
                    in->m_1a.Get(&got);
                    m_470->SetNetVel(&got);
                }
            }
            u32 until = TimeGetTime() + (400 - m_1030);
            if (until < now + 200)
                until = now + 200;
            if (in->m_10.Changed(m_1018) || in->m_1a.Changed(m_1022))
            {
                CVec4A toPos, toVel;
                in->m_1a.Get(&toVel);
                in->m_10.Get(&toPos);
                m_f30.Start(&pos, &vel, now, &toPos, &toVel, until);
                m_9e4 = 0;
            }
            if (in->m_8.Changed(m_1010))
            {
                CVec4A toRot;
                in->m_8.Get(&toRot);
                m_fb0.Start(m_a0, now, &toRot, until);
                m_9e4 = 0;
            }
        }
    }
done:
    if (m_470)
    {
        Rec()->SetPos(&GetXform()->m_pos);
        Rec()->SetVel(GetVel());
    }
    return ok;
}
