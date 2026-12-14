#include "pmr/types.h"
#include "pmr/KartLayout.h"
#include "pmr/VSlots.h"
#include "pmr/Vector.h"
#include "pmr/ThingManager_Process.h"
#include "pmr/GameSettings_Process_Game.h"

struct IbXform { u8 pad0[0x30]; Vector m_pos; };

struct IbWorldPad { u8 pad0[PMR_GAMEPROC(0x6C)]; };
struct IbRules { GameSettings_Process_Game* m_rules; __w64 unsigned int m_4; };
class IbWorld14 : public IbWorldPad, public IbRules {};

struct IbX2 { u8 pad0[8]; u32 m_8; };
struct IbX { void* m_0; u32 m_4; int m_8; IbX2* m_c; };   // Script_Ele_Interface: m_interface, m_4, m_count, m_items
struct IbX230 { u8 pad0[PMR_VIEW_SIZE(0x18, 0x28)]; IbX* m_18; };   // Script_Elements
class InterfaceObject
{
public:
    u8 pad0[PMR_VIEW_SIZE(0x230, 0x2F0)];
    IbX230* m_230;
    void SetState(u32 a, int b, int c);
};
class InterfaceManager_Process
{
public:
    InterfaceObject* GetInterfaceObjectWithControlIDByIndex(u32 id, int n, int range);
    void SetInterfaceVariable(u32 id, u32 b, int c);
};
struct IbIdH { u32 v; };
class IbRacer
{
public:
    virtual void V0(); PMR_VDTOR_2ND virtual void V4(); virtual void V8(); virtual void VC(); virtual void V10();
    virtual bool IsLocal();
    u8 pad4[PMR_VIEW_SIZE(0x4C - 4, 0x74 - 8)];
    union { u32 m_id; IbIdH m_idh; };
    IbIdH IdH() const { return m_idh; }
    u32 Id() const { return m_id; }
    u8 pad50[0x58 - 0x50];
    u32 m_58;
    u32 Id58() const { return m_58; }
    u8 pad5c[4];
    u8 m_60;
    u8 pad61[0x6C - 0x61];
    u32 m_6c;
    u8 pad70[PMR_VIEW_SIZE(0xAE - 0x70, 0xEA - 0x98)];
    u16 m_rank;
};
class Players_Process_PMR
{
public:
    u8 pad0[PMR_VIEW_SIZE(0x24, 0x30)];
    InterfaceManager_Process* m_24;
    IbRacer* GetPlayerByRaceRank(u32 i);
    void LinkBox(u32 id, u32 b, int c) { m_24->SetInterfaceVariable(id, b, c); }
};

struct IbItem { u32 m_count; u8 pad4[PMR_VIEW_SIZE(4, 0xC)]; u32 m_8; u8 padc[PMR_VIEW_SIZE(8, 0xC)]; s16 m_14; u8 pad16[2]; u8 m_18; };
struct IbChoice { IbItem* m_a; IbItem* m_b; u8 m_weight; u8 m_multi; u8 pada[2]; };
struct IbChoiceP { IbChoice* p; };
struct IbList { u32 m_count; union { IbChoice* m_items; IbChoiceP m_ip; }; IbChoiceP Items() const { return m_ip; } IbChoice* At(u32 i) const { return &m_items[i]; } };
struct IbRow { IbList m_human; IbList m_ai; IbList m_c; u8 pad18[4]; __forceinline bool HasC() { return m_c.m_count > 0 && m_c.m_items->m_a; } };
struct IbRowP { IbRow* p; };
struct IbTable { u32 m_count; union { IbRow* m_rows; IbRowP m_rp; }; __w64 unsigned int m_8; __w64 unsigned int m_c; IbRowP Rows() const { return m_rp; } IbRow* Row(u32 i) const { return &m_rows[i]; } };
struct IbHp { u8 m_type; u8 pad1[3]; int m_value; };
struct IbCount { u32 m_kind; u32 m_add; };
struct IbDef { u8 pad0[0xB]; u8 m_type; u8 padc[PMR_VIEW_SIZE(0x20 - 0xC, 0x30 - 0xC)]; void* m_20; u8 pad24[PMR_VIEW_SIZE(0x34 - 0x24, 0x50 - 0x38)]; float m_34; u8 pad38[4]; u32 m_3c; };   // Script_Item
struct IbTypeObj { u8 pad0[PMR_VIEW_SIZE(0x10, 0x20)]; u32 m_type; };
struct IbDefP { IbDef* p; };
class Thing_Base
{
public:
    virtual void V0(); virtual void V4();
    virtual IbXform* GetXform();
    u8 pad4[PMR_VIEW_SIZE(0x10 - 4, 0x18)];
    IbTypeObj* m_10;
    u8 pad14[PMR_VIEW_SIZE(0x150 - 0x14, 0x1A0 - 0x28)];   // (Thing_Item::m_script)
    union { IbDef* m_150; IbDefP m_150p; };
    IbDefP DefV() const { return m_150p; }
    IbDef* Def() const { return m_150; }
};

struct IbMsg
{
    u32 m_0;
    u32 m_4;
    u8 pad8[8];
    Vector m_pos;
    Vector m_rot;
    Vector m_vel;
    Quaternion m_q;
    __w64 unsigned int m_fx;
    union { float m_54; void* m_54p; };   // (EventSequence_InitData's Player_Base*)
    float m_58;
    float m_5c;
    u8 pad60[4];
    u8 m_64;
    u8 pad65[11];
};
class __declspec(align(16)) IbMsgA : public IbMsg {};

class Motion { public: void InitAllSlavesNow(void* k, const void* list, u8 mask, void* at); };

extern "C" int RandomArraySelection(int n);

struct IbRacerP { IbRacer* p; };
class Thing_PMR_Kart
{
public:
    virtual void V0(); virtual void V4();
    virtual IbXform* GetXform();
    virtual Vector* GetVel();
    virtual void V10(); virtual void V14(); virtual void V18(); virtual void V1C();
    virtual void V20();
#if !defined(_MSC_VER)
    virtual ~Thing_PMR_Kart();
#endif
    virtual void V24(); virtual void V28(); virtual void V2C();
    virtual void V30(); virtual void V34(); virtual void V38(); virtual void V3C();
    virtual void V40(); virtual void V44(); virtual void V48(); virtual void V4C();
    virtual void V50(); virtual void V54(); virtual void V58(); virtual void V5C();
    virtual void V60(); virtual void V64(); virtual void V68(); virtual void V6C();
    virtual void V70(); virtual void V74();
    virtual int GetHP();
    virtual void SetHP(int hp, int b);
    virtual int GetMaxHP();
    virtual char Process_ThingPickup(Thing_Base* o);
    PMR_KVGAP16 u8 pad10[PMR_KPAD(0x10, 0x14)];
    IbWorld14* m_14;
    ThingManager_Process* m_18;
    u8 pad1c[PMR_KPAD(0x1C, 0x28)];
    union { IbRacer* m_28; IbRacerP m_28p; };
    IbRacerP RacerV() const { return m_28p; }
    IbRacer* Racer() const { return m_28; }
    u8 pad2c[4];
    u32 m_30;
    u32 m_34;
    u8 pad38[PMR_KPAD(0x38, 0xA0)];
    Vector m_a0;
    u8 padb0[PMR_KPAD(0xB0, 0x138)];
    void* m_138;
    u8 pad13c[PMR_KPAD(0x13C, 0x248)];
    void* m_248;
    u8 pad24c[PMR_KPAD(0x24C, 0x250)];
    Motion m_player;
    u8 pad251[PMR_KPAD(0x251, 0x468)];
    s16 m_468;
    u8 pad46a[PMR_KPAD(0x46A, 0x908)];
    u8 m_908;
    u8 pad909[3];
    IbItem* m_items[3];
    InterfaceObject* m_boxes[3];
    u32 m_924;
    u8 pad928[PMR_KPAD(0x928, 0x977)];
    u8 m_977;
    u8 pad978[PMR_KPAD(0x978, 0xA00)];
    u32 m_a00;
    u32 m_a04;

    __forceinline bool SpecialRow()
    {
        return ((GameSettings_Process_Game*)m_18->m_pGameSettings)->m_3be4 == 0xB || Rules()->GetCodeVariable(0xDA, 0, 0, 0, 0) == Rules()->GetCodeVariable(0xCD, 0, 0, 0, 0);
    }
    __forceinline void BoxFx(Thing_Base* o, __w64 unsigned int fx)
    {
        if (fx)
        {
            IbMsgA msg;
            msg.m_fx = fx;
            msg.m_pos = o->GetXform()->m_pos;
            msg.m_pos.y += o->m_150->m_34;
            msg.m_vel = *GetVel();
            msg.m_rot = m_a0;
            msg.m_58 = 0;
            msg.m_5c = 0;
            msg.m_54 = 0;
#if !defined(_MSC_VER)
            msg.m_54p = 0;
#endif
            msg.m_q.Identity();
            msg.m_64 = (m_30 >> 27) & 1;
            msg.m_0 = m_34;
            msg.m_4 = 0;
            m_18->CreateThing((Thing_Base*)this, 0x129960A0, &msg);
        }
    }
    bool Out(u32 id) { return ((GameSettings_Process_Game*)m_18->m_pGameSettings)->IsPlayerComplete(id); }
    u32 SGet(u32 code, u32 index, u32 c, u32 d, u32 e) { return ((GameSettings_Process_Game*)m_18->m_pGameSettings)->GetCodeVariable(code, index, c, d, e); }
    GameSettings_Process_Game* W100() { return ((GameSettings_Process_Game*)m_18->m_pGameSettings); }
    bool Flag27() { return (m_30 >> 27) & 1; }
    GameSettings_Process_Game* Rules() { IbRules* r = m_14; return r->m_rules; }
    InterfaceManager_Process* Boxes() { return ((Players_Process_PMR*)m_18->m_pPlayers)->m_24; }
};

// FUNCTION: PMR 0x004299D0 // PSP: Thing_PMR_Kart::Process_ThingPickup(Thing_Base*) // STANDIN: first Find in two identical arms of `if (m_908)`
char Thing_PMR_Kart::Process_ThingPickup(Thing_Base* o)
{
    bool r = false;
    IbRacer* p;
    IbDef* d;
    if (Flag27())
        r = true;
    if (o->m_10->m_type != 0x129B0D7B)
        goto out;
    p = m_28;
    if (p)
        p->m_6c = o->m_150->m_3c;
    d = o->m_150;
    switch (d->m_type)
    {
    case 0xF:
    {
        IbTable* t;
        if (!Flag27() && (t = (IbTable*)d->m_20) != 0 && p)
        {
        IbItem* given = 0;
        u32 n = p->m_rank; if (n >= t->m_count) n = t->m_count;
        if (n > 0)
        {
            u32 i;             for (i = 1; i < n; i++)
            {
                IbRacer* q = ((Players_Process_PMR*)m_18->m_pPlayers)->GetPlayerByRaceRank(i);
                if (!q || !W100()->IsPlayerComplete(q->IdH().v))
                    break;
            }
            if (n >= i)
                n -= i;
        }
        IbList* l;
        if (t->m_rows[n].m_c.m_count > 0 && t->m_rows[n].m_c.m_items->m_a && SpecialRow())
            l = &t->m_rows[n].m_c;
        else if (p->IsLocal())
            l = &t->m_rows[n].m_human;
        else
            l = &t->m_rows[n].m_ai;
        int w = RandomArraySelection(100);         u32 k;         for (k = 0; k < l->m_count - 1; k++)
        {
            if (w <= l->m_items[k].m_weight)
                break;
            w -= l->m_items[k].m_weight;
        }
        u8 multi = l->m_items[k].m_multi;
        if (!m_908)
        {
            IbItem* b = l->m_items[k].m_b;
            if (b && !W100()->GetCodeVariable(0x837, b->m_18, 0, 0, 0))
                m_items[0] = l->m_items[k].m_b;
            else
                m_items[0] = l->m_items[k].m_a;
            if (m_items[0])
            {
                m_468 = m_items[0]->m_14;
                if (m_items[0]->m_count > 0)
                {
                    m_18->m_pSlaveOwner = (Player_Base*)p;
                    m_player.InitAllSlavesNow(this, m_items[0], 0x32, 0);
                    m_18->m_pSlaveOwner = 0;
                    m_924 = m_items[0]->m_8;
                    if (m_924 <= 0)
                        m_924 = 1;
                }
                m_boxes[0] = ((Players_Process_PMR*)m_18->m_pPlayers)->m_24->GetInterfaceObjectWithControlIDByIndex(p->m_58, 1, 2000);
                if (m_boxes[0] && (m_boxes[0] == m_boxes[1] || m_boxes[0] == m_boxes[2]))
                {
                    m_boxes[0] = ((Players_Process_PMR*)m_18->m_pPlayers)->m_24->GetInterfaceObjectWithControlIDByIndex(p->m_58, 2, 2000);
                    if (m_boxes[0] && (m_boxes[0] == m_boxes[1] || m_boxes[0] == m_boxes[2]))
                        m_boxes[0] = ((Players_Process_PMR*)m_18->m_pPlayers)->m_24->GetInterfaceObjectWithControlIDByIndex(p->m_58, 3, 2000);
                }
                if (m_boxes[0])
                {
                    IbX* x = m_boxes[0]->m_230->m_18;
                    if (x && x->m_8 == 1)
                        ((Players_Process_PMR*)m_18->m_pPlayers)->LinkBox(p->m_58, x->m_c->m_8, m_items[0]->m_18);
                    m_boxes[0]->SetState(p->m_58, 1, 1);
                }
                given = m_items[0];
            }
        }
        else
        {
            if (!m_items[1])
            {
                IbItem* b = l->m_items[k].m_b;
                if (b && !W100()->GetCodeVariable(0x837, b->m_18, 0, 0, 0))
                    m_items[1] = l->m_items[k].m_b;
                else
                    m_items[1] = l->m_items[k].m_a;
                if (m_items[1])
                {
                    m_boxes[1] = ((Players_Process_PMR*)m_18->m_pPlayers)->m_24->GetInterfaceObjectWithControlIDByIndex(p->m_58, 1, 2000);
                    if (m_boxes[1] && (m_boxes[1] == m_boxes[0] || m_boxes[1] == m_boxes[2]))
                    {
                        m_boxes[1] = ((Players_Process_PMR*)m_18->m_pPlayers)->m_24->GetInterfaceObjectWithControlIDByIndex(p->m_58, 2, 2000);
                        if (m_boxes[1] && (m_boxes[1] == m_boxes[0] || m_boxes[1] == m_boxes[2]))
                            m_boxes[1] = ((Players_Process_PMR*)m_18->m_pPlayers)->m_24->GetInterfaceObjectWithControlIDByIndex(p->m_58, 3, 2000);
                    }
                    if (m_boxes[1])
                    {
                        IbX* x = m_boxes[1]->m_230->m_18;
                        if (x && x->m_8 == 1)
                            ((Players_Process_PMR*)m_18->m_pPlayers)->LinkBox(p->m_58, x->m_c->m_8, m_items[1]->m_18);
                        m_boxes[1]->SetState(p->m_58, 1, 2);
                    }
                    given = m_items[1];
                }
                BoxFx(o, t->m_8);
            }
            else
                BoxFx(o, t->m_c);
        }
        r = true;
        if (multi)
        {
            if (!given)
            {
                IbItem* b = l->m_items[k].m_b;
                if (b && !W100()->GetCodeVariable(0x837, b->m_18, 0, 0, 0))
                    given = l->m_items[k].m_b;
                else
                    given = l->m_items[k].m_a;
                if (!given)
                    break;
            }
            for (n = 1; n < 3; n++)
            {
                if (!m_items[n])
                {
                    m_items[n] = given;
                    {
                        InterfaceObject* b1;
                        if (m_908)
                            b1 = Boxes()->GetInterfaceObjectWithControlIDByIndex(p->Id58(), 1, 2000);
                        else
                            b1 = Boxes()->GetInterfaceObjectWithControlIDByIndex(p->Id58(), 1, 2000);
                        m_boxes[n] = b1;
                    }
                    if (m_boxes[n] && (m_boxes[n] == m_boxes[0] || m_boxes[1] == m_boxes[2]))
                    {
                        m_boxes[n] = Boxes()->GetInterfaceObjectWithControlIDByIndex(p->Id58(), 2, 2000);
                        if (m_boxes[n] && (m_boxes[n] == m_boxes[0] || m_boxes[1] == m_boxes[2]))
                            m_boxes[n] = Boxes()->GetInterfaceObjectWithControlIDByIndex(p->Id58(), 3, 2000);
                    }
                    if (m_boxes[n])
                    {
                        IbX* x = m_boxes[n]->m_230->m_18;
                        if (x && x->m_8 == 1)
                            ((Players_Process_PMR*)m_18->m_pPlayers)->LinkBox(p->m_58, x->m_c->m_8, m_items[n]->m_18);
                        m_boxes[n]->SetState(p->m_58, 1, n != 1 ? 4 : 2);
                    }
                }
            }
        }
        }
        break;
    }
    case 0x11:
        if (!Flag27() && d->m_20)
        {
            int hp = GetHP();
            IbHp* h = (IbHp*)o->m_150->m_20;
            switch (h->m_type)
            {
            case 1:
                hp += h->m_value;
                break;
            case 0:
                hp += GetMaxHP() * h->m_value / 100;
                break;
            }
            if (hp > GetMaxHP())
                hp = GetMaxHP();
            SetHP(hp, 0);
            r = true;
            break;
        }
        break;
    case 0x12:
    {
        IbItem** pp = (IbItem**)d->m_20;
        if (pp)
        {
            m_18->m_pSlaveOwner = (Player_Base*)p;
#if defined(_MSC_VER)
            m_player.InitAllSlavesNow(this, &(*pp)->m_8 - 1, 0xB, 0);
#else
            m_player.InitAllSlavesNow(this, (u8*)*pp + 8, 0xB, 0);
#endif
            m_18->m_pSlaveOwner = 0;
            u32 v = (*pp)->m_count;
            if (m_a00 < v)
            {
                m_a00 = v;
                m_a04 = v;
            }
        }
        r = true;
        break;
    }
    case 0x10:
        if (p && d->m_20 && !Out(p->m_id))
        {
            IbCount* c = (IbCount*)o->m_150->m_20;
            if (c->m_kind == 0)
            {
                if (!p->m_60 && !Flag27())
                {
                    u32 lim = p->IsLocal() ? 0x19 : 0x28;
                    switch (((GameSettings_Process_Game*)m_18->m_pGameSettings)->m_3be4)
                    {
                    case 1: case 2: case 3: case 6: case 7: case 8:
                    {
                        u32 v = ((GameSettings_Process_Game*)m_18->m_pGameSettings)->GetCodeVariable(0x7E6, p->IdH().v, 0, c->m_kind, 0) + c->m_add;
                        ((GameSettings_Process_Game*)m_18->m_pGameSettings)->SetCodeVariable(0x7E6, p->m_id, v, 0, c->m_kind, 0);
                    }
                        r = true;
                        goto done;
                    case 0: case 4: case 5: case 9: case 10: case 11:
                    {
                        u32 cur = ((GameSettings_Process_Game*)m_18->m_pGameSettings)->GetCodeVariable(0x7E6, p->Id(), 0, c->m_kind, 0) + c->m_add;
                        if ((int)((GameSettings_Process_Game*)m_18->m_pGameSettings)->GetCodeVariable(0x7E8, 0, 0, 0, 0) <= 0 && m_138 == m_248
                            && !SGet(0x7E6, p->m_id, 0, 1, 0))
                        {
                            if (cur >= lim)
                            {
                                ((GameSettings_Process_Game*)m_18->m_pGameSettings)->SetCodeVariable(0x7E6, p->m_id, 0, 0, c->m_kind, 0);
                                ((GameSettings_Process_Game*)m_18->m_pGameSettings)->SetCodeVariable(0x7E6, p->m_id, 1, 0, 1, 0);
                            }
                            else
                                ((GameSettings_Process_Game*)m_18->m_pGameSettings)->SetCodeVariable(0x7E6, p->m_id, cur, 0, c->m_kind, 0);
                            r = true;
                            goto done;
                        }
                        break;
                    }
                    }
                }
            }
            else
            {
                u32 v;
                if (c->m_kind == 0xB)
                    v = SGet(0x7E6, p->m_id, 0, 0xB, 0) + c->m_add;
                else
                {
                    if (p->m_60 || Flag27())
                        goto give;
                    v = W100()->GetCodeVariable(0x7E6, p->IdH().v, 0, c->m_kind, 0) + 1;
                }
                ((GameSettings_Process_Game*)m_18->m_pGameSettings)->SetCodeVariable(0x7E6, p->m_id, v, 0, c->m_kind, 0);
            }
        }
        else
            break;
    case 0xA:
    give:
        r = true;
        goto done;
    }
    if (r != true)
        goto out;
done:
    if (o->m_150->m_type == 0xF)
        goto set;
out:
    return r;
set:
    m_977 = 1;
    goto out;
}

PMR_KOFFSET(Thing_PMR_Kart, m_138, 0x138); PMR_KOFFSET(Thing_PMR_Kart, m_items, 0x90C); PMR_KOFFSET(Thing_PMR_Kart, m_a04, 0xA04);

#if !defined(_MSC_VER) && defined(__LP64__)
static_assert(__builtin_offsetof(Thing_Base, m_150) == 0x1A0, "Thing_Item::m_script");
static_assert(__builtin_offsetof(IbDef, m_20) == 0x30 && __builtin_offsetof(IbDef, m_34) == 0x50 && __builtin_offsetof(IbDef, m_3c) == 0x58, "Script_Item");
static_assert(__builtin_offsetof(IbItem, m_8) == 0x10 && __builtin_offsetof(IbItem, m_14) == 0x20 && __builtin_offsetof(IbItem, m_18) == 0x24, "Script_KartItem");
static_assert(__builtin_offsetof(IbTable, m_8) == 0x10 && __builtin_offsetof(IbTable, m_c) == 0x18 && sizeof(IbRow) == 0x38 && sizeof(IbChoice) == 0x18, "Script_ItemOdds");
static_assert(__builtin_offsetof(IbX, m_8) == 0xC && __builtin_offsetof(IbX, m_c) == 0x10 && sizeof(IbX2) == 0xC && __builtin_offsetof(IbX230, m_18) == 0x28,
              "Script_Ele_Interface (m_count +0xC, m_items +0x10, the 0xC-byte VarStep blob) / Script_Elements");
static_assert(__builtin_offsetof(IbRacer, m_id) == 0x74 && __builtin_offsetof(IbRacer, m_58) == 0x80 && __builtin_offsetof(IbRacer, m_60) == 0x88
    && __builtin_offsetof(IbRacer, m_6c) == 0x94 && __builtin_offsetof(IbRacer, m_rank) == 0xEA, "Player_PMR_TrackLogic");
static_assert(__builtin_offsetof(Players_Process_PMR, m_24) == 0x30 && __builtin_offsetof(InterfaceObject, m_230) == 0x2F0, "Players_Process_PMR / InterfaceObject");
static_assert(__builtin_offsetof(IbMsg, m_fx) == 0x50 && __builtin_offsetof(IbMsg, m_58) == 0x60 && __builtin_offsetof(IbMsg, m_64) == 0x6C, "EventSequence_InitData");
#endif
