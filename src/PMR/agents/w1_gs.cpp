#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/VSlots.h"
#include <string.h>

struct C415720_E0 {}; struct C415720_E1 {}; struct C415720_E2 {}; struct C415720_E3 {};
struct C415720_E4 {}; struct C415720_E5 {}; struct C415720_E6 {};
class NetInstance;
struct C415720_Owner { NetInstance* Find(void* key); };
#if !defined(_MSC_VER)
struct C415720_P08 { void* pad[2]; };
#endif
struct C415720_B08 { __w64 int m_0; void* pad[0x14 / 4]; };
struct C415720_B20 { __w64 int m_0; };
struct C415720_B24 { void* m_0; void* pad[0x18 / 4]; };
struct C415720_B40 { __w64 int m_0; void* pad[0x30 / 4]; };
struct C415720_B74 { void* m_0; void* pad[4 / 4]; };
struct C415720_B7C { C415720_Owner* m_0; };
class C415720_Comp : public C415720_E0, public C415720_E1, public C415720_E2, public C415720_E3,
                     public C415720_E4, public C415720_E5, public C415720_E6,
#if !defined(_MSC_VER)
                     public C415720_P08,
#endif
                     public C415720_B08, public C415720_B20, public C415720_B24,
                     public C415720_B40, public C415720_B74, public C415720_B7C {};
struct C415720_Item;
class NetInstance { public: u32 m_0; void F45BFB0(__w64 int c); void F45BF90(C415720_Item* l); };
struct C415720_Item
{
    __w64 int m_0;
    NetInstance* m_4;
    u8 pad8[PMR_PLAYER_NAME - 2 * sizeof(void*)];
    char m_name[PMR_PLAYER_NUM - PMR_PLAYER_NAME];
    int m_4c;
    void LinkTo(NetInstance* e, __w64 int c) { e->F45BFB0(c); m_4 = e; e->F45BF90(this); }
};
struct S415720_Key { u32 m_0, m_4, m_8, m_c; };
class C415720_Factory { public: virtual void V0(); PMR_VDTOR_2ND virtual __w64 int Create(int a, int b, int c, int d, S415720_Key* k, int e); };
void strlcpy(char* dst, const char* src, int size);
struct S415720_Addr { u32 m_0; u32 m_4; S415720_Addr() { m_0 = 0; m_4 = 0; } };
class C415720_Socket;
struct S415720_Named { u8 m_flag; char m_name[0x40]; u8 pad41[3]; int m_44; };
namespace NetPlayerEvent { class Event
{
public:
    u8 m_tag;
    u32 m_4;
    struct Payload { u32 m_w[0x12]; } m_payload;
    S415720_Named& Named() { return *(S415720_Named*)&m_payload; }
    void Send(C415720_Socket* s, S415720_Addr to) PMR_NATIVE_SYMBOL("_ZN14NetPlayerEvent5Event4SendEP14C415520_Socket12S415520_Addr");
}; }
class Player_Manager
{
public:
#if defined(_MSC_VER)
    virtual void V0();
#else
    virtual ~Player_Manager();
#endif
    virtual C415720_Socket* GetSocket();
    u8 pad4[PMR_PLAYERMGR_FACTORY - sizeof(void*)];
    C415720_Factory* m_24;
    u8 pad28[PMR_PLAYERMGR_PROCESSES - PMR_PLAYERMGR_FACTORY - sizeof(void*)];
    C415720_Comp* m_34;
    C415720_Owner* Owner() { C415720_E6* c = m_34; C415720_B7C* b = static_cast<C415720_Comp*>(c); return b->m_0; }
    void CreateNetInstance(C415720_Item* it, u8 mode);
};

// FUNCTION: PMR 0x00415720 // PSP: Player_Manager::CreateNetInstance(Player_Base*, NetPlayerEvent::PlayerType)
void Player_Manager::CreateNetInstance(C415720_Item* it, u8 mode)
{
    if (Owner())
    {
        NetInstance* e = Owner()->Find(this);
        if (e)
        {
            S415720_Key z = { 0 };
            S415720_Key k = z;
            k.m_0 = e->m_0;
            it->LinkTo(e, m_24->Create(0, 0, 0, 0, &k, 0));
            NetPlayerEvent::Event msg;
            S415720_Named n;
            n.m_flag = mode;
            n.m_44 = it->m_4c;
            strlcpy(n.m_name, it->m_name, 0x40);
            msg.m_tag = 0;
            msg.m_4 = e->m_0;
            msg.Named() = n;
            S415720_Addr a;
            msg.Send(GetSocket(), a);
        }
    }
}

#if !defined(_MSC_VER)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(__builtin_offsetof(Player_Manager, m_24) == PMR_PLAYERMGR_FACTORY && __builtin_offsetof(Player_Manager, m_34) == PMR_PLAYERMGR_PROCESSES
              && sizeof(C415720_Comp) == 2 * 0x80 && __builtin_offsetof(C415720_Item, m_name) == PMR_PLAYER_NAME
              && __builtin_offsetof(C415720_Item, m_4c) == PMR_PLAYER_NUM, "w1_gs.cpp views (pmr/ViewSize.h)");
#pragma clang diagnostic pop
#endif
