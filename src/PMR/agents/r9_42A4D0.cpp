#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/KartLayout.h"
#include "pmr/VSlots.h"
#include "pmr/GameSettings_Process_Game.h"
#ifndef PMR_V1
#define PMR_V1(n) virtual void n();
#define PMR_V4(n) PMR_V1(n##0) PMR_V1(n##1) PMR_V1(n##2) PMR_V1(n##3)
#define PMR_V16(n) PMR_V4(n##0) PMR_V4(n##1) PMR_V4(n##2) PMR_V4(n##3)
#endif

struct KhAddr { u32 m_0, m_4; KhAddr() : m_0(0), m_4(0) {} };
class KhSocket;
class KhMsg                    // knock-out message (tag 5)
{
public:
    u8 m_tag;
    u8 pad1[3];
    int m_4;
    u32 m_8;
    int m_c;
    int m_10;
    int m_14;
    u8 m_18;
    u8 pad19[3];
    int m_1c;
    int m_20;
    void Send(KhSocket* s, KhAddr to) PMR_NATIVE_SYMBOL("_ZN7C42B4204SendEP14C415520_Socket12S415520_Addr");
};
struct KhRes { virtual void V0(); PMR_VDTOR_2ND virtual KhSocket* GetSocket(); };
struct KhLink { int m_id; u8 pad4[PMR_VIEW_SIZE(0xC, 0x14)]; KhRes* m_10; };
struct KhSpawn { int m_0; u8 pad4[PMR_VIEW_SIZE(0x3C, 0x44)]; int m_40; };
class World_Process { public: KhSpawn* GetTileOfType(int type, int index, int size); };
struct KhRacer { u8 pad0[PMR_VIEW_SIZE(4, 0x8)]; KhLink* m_4; u8 pad8[PMR_VIEW_SIZE(0x44, 0x64)]; int m_4c; };
struct KhWorld
{
    u8 pad0[PMR_VIEW_SIZE(0xE8, 0x138)];
    World_Process* m_e8;
    u8 padec[PMR_VIEW_SIZE(0x100 - 0xEC, 0x28)];
    GameSettings_Process* m_100;
    u8 pad104[PMR_VIEW_SIZE(0x120 - 0x104, 0x38)];
    KhRacer* m_120;
};
struct KhLevel { u8 m_0; u8 pad1[3]; u32 m_4; u32 m_8; };
struct KhTuning { u8 pad0[PMR_VIEW_SIZE(0x70, 0xB0)]; u32 m_70; KhLevel* m_74; };
struct KhDef { u8 pad0[PMR_KSCRIPT(0xBC)]; KhTuning* m_bc; };
class Thing_PMR_Kart;
class Motion
{
public:
    void ReleaseSlavesByType(u8 code);
    void InitAllSlavesNow(Thing_PMR_Kart* k, void* at, u8 code, void* a);
};
class Thing_Base
{
public:
    u8 pad0[PMR_VIEW_SIZE(0x28, 0x50)];
    KhRacer* m_28;
    KhRacer* Owner() { return m_28; }
};
// GLOBAL: PMR 0x0080AC90
u32 g_spawnTurn;

class Thing_PMR_Kart
{
public:
    PMR_V1(a00) PMR_V1(a01) PMR_V1(a02) PMR_V1(a03) PMR_V1(a10) PMR_V1(a11) PMR_V1(a12) PMR_V1(a13) PMR_V1(a20)
#if !defined(_MSC_VER)
    virtual ~Thing_PMR_Kart();
#endif
    PMR_V1(a21) PMR_V1(a22) PMR_V1(a23) PMR_V1(a30) PMR_V1(a31) PMR_V1(a32) PMR_V1(a33) PMR_V16(b)
    virtual int GetMaxHP();
    virtual void SetHitPoints(int hp, Thing_Base* by);
    u8 pad4[PMR_KPAD(0x4, 0xC)];
    KhLink* m_c;
    u8 pad10[PMR_KPAD(0x10, 0x18)];
    KhWorld* m_18;
    u8 pad1c[PMR_KPAD(0x1C, 0x28)];
    KhRacer* m_28;
    u8 pad2c[4];
    u32 m_30;
    u8 pad34[4];
    int m_38;
    u8 pad3c[PMR_KPAD(0x3C, 0x138)];
    KhDef* m_138;
    u8 pad13c[PMR_KPAD(0x13C, 0x250)];
    Motion m_250;
    u8 pad251[PMR_KPAD(0x251, 0x9E4)];
    int m_9e4;
    u8 pad9e8[PMR_KPAD(0x9E8, 0xA00)];
    u32 m_a00;
    u8 pada04[PMR_KPAD(0xA04, 0xA14)];
    int m_a14;
    bool TestFlag(int bit) { return (m_30 >> bit) & 1; }
    GameSettings_Process_Game* Rules() { return (GameSettings_Process_Game*)m_18->m_100; }
    KhTuning* Tuning() { return m_138->m_bc; }
    static int IdOf(KhLink*& l) { if (l) return l->m_id; return -1; }
    static KhSocket* SocketOf(KhLink*& l) { if (l) { KhRes* r = l->m_10; if (r) return r->GetSocket(); } return 0; }
    static int RacerId(KhRacer* r) { if (r) return IdOf(r->m_4); return -1; }
    void PerformKill(KhRacer* by, KhSpawn* at);
};

// FUNCTION: PMR 0x0042A4D0 // PSP: Thing_PMR_Kart::SetHitPoints(int, Thing_Base*)
void Thing_PMR_Kart::SetHitPoints(int hp, Thing_Base* by)
{
    if (hp < m_38 && m_a00 > 0)
        return;
    m_9e4 = 0;
    switch (Rules()->m_3be4)
    {
    case 0: case 4: case 5: case 9: case 10: case 11:
        m_38 = 1;
        return;
    case 1: case 2: case 3: case 6: case 7: case 8:
    {
        KhRacer* racer = m_28;
        if (hp > 0)
        {
            m_38 = hp;
            if (racer)
                Rules()->SetCodeVariable(0x7F1, racer->m_4c, hp, 0, 0, 0);
            if (GetMaxHP() && Tuning()->m_70 > 0)
            {
                int pct = m_38 * 100 / GetMaxHP();
                int lvl;
                for (lvl = 0; pct < Tuning()->m_74[lvl].m_0; lvl++)
                    if (lvl >= (int)Tuning()->m_70)
                        break;
                if (lvl != m_a14)
                {
                    m_a14 = lvl;
                    m_250.ReleaseSlavesByType(0x96);
                    if (m_a14 > 0 && Tuning()->m_74[m_a14 - 1].m_4 > 0 && racer)
                    {
                        m_18->m_120 = racer;
                        m_250.InitAllSlavesNow(this, &Tuning()->m_74[m_a14 - 1].m_4, 0x96, 0);
                        m_18->m_120 = 0;
                    }
                }
            }
        }
        else if (m_38 > 0 && !TestFlag(27))
        {
            KhSpawn* at = 0;
            if (Rules()->GetCodeVariable(0x7EC, 0, 0, 0, 0))
            {
                u32 count = 0;
                int i = 0;
                KhSpawn* s;
                for (s = m_18->m_e8->GetTileOfType(0xB, i, 0x50); s; s = m_18->m_e8->GetTileOfType(0xB, ++i, 0x50))
                {
                    if (s->m_40 == 0x7D000)
                    {
                        count++;
                        at = s;
                    }
                }
                if (count > 0)
                {
                    if (g_spawnTurn >= count)
                        g_spawnTurn = 0;
                    u32 skip = g_spawnTurn;
                    i = 0;
                    for (s = m_18->m_e8->GetTileOfType(0xB, i, 0x50); s; s = m_18->m_e8->GetTileOfType(0xB, ++i, 0x50))
                    {
                        if (s->m_40 == 0x7D000)
                        {
                            if (skip <= 0)
                                break;
                            skip--;
                        }
                    }
                    g_spawnTurn++;
                    if (s)
                        at = s;
                }
            }
            KhRacer* killer = by ? by->Owner() : 0;
            int kid = RacerId(killer);
            if (m_c)
            {
                KhMsg msg;
                if (at)
                {
                    int atid = at->m_0;
                    msg.m_4 = IdOf(m_c);
                    msg.m_18 = 1;
                    msg.m_1c = atid;
                }
                else
                {
                    msg.m_4 = IdOf(m_c);
                    msg.m_18 = 0;
                }
                msg.m_tag = 5;
                msg.m_14 = kid;
                KhAddr to;
                msg.Send(SocketOf(m_c), to);
            }
            PerformKill(killer, at);
        }
        break;
    }
    }
}

PMR_KOFFSET(Thing_PMR_Kart, m_138, 0x138); PMR_KOFFSET(Thing_PMR_Kart, m_9e4, 0x9E4); PMR_KOFFSET(Thing_PMR_Kart, m_a14, 0xA14);

#if !defined(_MSC_VER)
#include <stddef.h>
#include "pmr/PackRecords_Course.h"
static_assert(sizeof(void*) != 8 || offsetof(KhSpawn, m_40) == offsetof(WGX_TilePlayer, m_40), "KhSpawn view (WGX_TilePlayer::m_40)");
#endif
