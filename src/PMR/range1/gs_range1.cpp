#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/VSlots.h"
#include "pmr/Log.h"
#include "pmr/NetTrace.h"
#include <string.h>
#include <stdio.h>
#include "pmr/Singleton.h"
#include "pmr/NetStateManager.h"
#include "pmr/NetworkProcessView.h"

#define PMR_V1(n) virtual void n();
#define PMR_V4(n) PMR_V1(n##0) PMR_V1(n##1) PMR_V1(n##2) PMR_V1(n##3)

struct S432DA0_State
{
    u8 m_0;
    u8 m_83;
    u8 m_84;
    char m_name2[0x80];
    u8 m_flags;
    void SetIds(int id, int a, int b) { m_0 = id; m_83 = a; m_84 = b; }
    S432DA0_State& SetFlag(u8 f) { m_flags |= f; return *this; }
    S432DA0_State& ClearFlag(u8 f) { m_flags &= ~f; return *this; }
    void SetFlag2(bool on);
    void SetName(const char* s);
};
struct S432DA0_Entry { u8 m_0; u8 m_1; char m_name[0x80]; S432DA0_State m_state; };
class C432DA0
{
public:
    u8 m_0;
    int m_4;
    int m_8;
    u8 m_c;
    S432DA0_Entry m_entries[4];
    u8 m_425;
    int m_428;
    int m_42c;
    int m_430;
    int m_434;
    u8 m_438;
    __declspec(noinline) void Refresh();
    __declspec(noinline) void Number();
    int GetFreePlayerIndex();
    int GetFreeCharacterIndex(int cur, bool forward, u32 mask);
    void Commit() { Refresh(); m_425 = 1; }
    S432DA0_Entry& Selected() { return m_entries[m_8]; }
};
void C432DA0::Refresh()
{
    m_434 = 0;
    m_430 = 0;
    m_42c = 0;
    m_428 = 0;
    for (int i = 0; i < 4; i++)
    {
        if (m_entries[i].m_0 && (m_entries[i].m_state.m_flags & 1))
        {
            m_428++;
            if (m_entries[i].m_state.m_flags & 2)
                m_42c++;
            if (m_entries[i].m_state.m_flags & 4)
                m_430++;
            if (m_entries[i].m_state.m_flags & 0x10)
                m_434++;
        }
    }
}
void C432DA0::Number()
{
    u8 n = 0;
    for (int i = 0; i < 4; i++)
    {
        S432DA0_Entry& e = m_entries[i];
        if (e.m_0 && (e.m_state.m_flags & 1))
        {
            e.m_state.m_83 = n;
            e.m_1 = 1;
            n++;
        }
    }
}
#define PMR_GROUP ((C432DA0&)m_group)
struct S435A10_Players
{
    S435A10_Players(int player) { count = 1; mask = count << player; }
    int count;
    u32 mask;
};
class C435A10_Msg { public: C435A10_Msg() { m_text[0] = 0; } void Send(void* to, S435A10_Players p) PMR_NATIVE_SYMBOL("_ZN12NetGameEvent5Event4SendEP14C435BD0_Socket15S435BD0_Players"); char m_text[0x114]; };
struct S435A10_Net { u8 pad[PMR_NETTYPEPAIR_C]; void* m_c; };
struct S435A10_Mgr { u8 pad[PMR_NETPROC_GAME_MESSAGEPAIRS]; S435A10_Net* m_1b04; };
class C435A10 { public: void Finish(); };
// FUNCTION: PMR 0x00435A10 // PSP: NetStateManager::OpStartGameLoading()
void NetStateManager::OpStartGameLoading()
{
    if (PMR_GROUP.m_0)
    {
        for (u32 i = 0; i < 4; i++)
        {
            if (PMR_GROUP.m_entries[i].m_0 && !(PMR_GROUP.m_entries[i].m_state.m_flags & 1))
            {
                sbi::SingletonPtr<sbi::Log>() << sbi::startl << "Disconnecting client " << i << " for not being ready to start loading" << sbi::endl;
                C435A10_Msg msg;
                void* to = ((S435A10_Mgr*)m_network)->m_1b04->m_c;
                if (to)
                    msg.Send(to, S435A10_Players(i));
            }
            else
            {
                PMR_GROUP.m_entries[i].m_state.m_flags &= ~2;
                PMR_GROUP.m_entries[i].m_1 = 1;
            }
        }
        PMR_GROUP.Commit();
        ((C435A10*)this)->Finish();
    }
}

class C4344F0_Msg { public: C4344F0_Msg(u8 code) { m_text[0] = code; } void Send(void* to, S435A10_Players p) PMR_NATIVE_SYMBOL("_ZN12NetGameEvent5Event4SendEP14C435BD0_Socket15S435BD0_Players"); char m_text[0x114]; };
// FUNCTION: PMR 0x004344F0 // PSP: NetStateManager::OpSetLoadingComplete()
void NetStateManager::OpSetLoadingComplete()
{
    C432DA0* sel = &PMR_GROUP;
    if (PMR_GROUP.m_0)
    {
        sel->m_entries[sel->m_8].m_state.SetFlag(4);
        sel->m_entries[sel->m_8].m_1 = 1;
        sel->Commit();
    }
    else
    {
        C4344F0_Msg msg(10);
        void* to = ((S435A10_Mgr*)m_network)->m_1b04->m_c;
        if (to)
            msg.Send(to, S435A10_Players(PMR_GROUP.m_4));
    }
}

struct S4345B0_Mgr { u8 pad[PMR_NETPROC_SESSION]; __w64 int m_40; u8 pad44[PMR_NETPROC_GAME_MESSAGEPAIRS - PMR_NETPROC_SESSION - sizeof(__w64 int)]; S435A10_Net* m_1b04; void Restart(); };
// FUNCTION: PMR 0x004345B0 // PSP: NetStateManager::OpSetGameComplete()
void NetStateManager::OpSetGameComplete()
{
    C432DA0* sel = &PMR_GROUP;
    if (PMR_GROUP.m_0)
    {
        sel->m_entries[sel->m_8].m_state.SetFlag(0x10);
        sel->m_entries[sel->m_8].m_1 = 1;
        sel->Commit();
    }
    else
    {
        C4344F0_Msg msg(11);
        void* to = ((S4345B0_Mgr*)m_network)->m_1b04->m_c;
        if (to)
            msg.Send(to, S435A10_Players(PMR_GROUP.m_4));
    }
    if (((S4345B0_Mgr*)m_network)->m_40)
        ((S4345B0_Mgr*)m_network)->Restart();
}

class C435930_Msg
{
public:
    C435930_Msg(u8 code) { m_text[0] = code; }
    void Send(void* to, S435A10_Players p) PMR_NATIVE_SYMBOL("_ZN12NetGameEvent5Event4SendEP14C435BD0_Socket15S435BD0_Players");
    char m_text[0x85];
    u8 m_85;
    u8 pad86[2];
    int m_88;
    u8 pad8c[0x114 - 0x8C];
};
class C435930
{
public:
    int Current();
    void Apply(S432DA0_Entry* e, u8 v, int cur);
};
// FUNCTION: PMR 0x00435930 // PSP: NetStateManager::OpSelectCharacter(bool)
void NetStateManager::OpSelectCharacter(bool v)
{
    if (PMR_GROUP.m_0)
    {
        ((C435930*)this)->Apply(&PMR_GROUP.Selected(), v, ((C435930*)this)->Current());
    }
    else if (!(PMR_GROUP.Selected().m_state.m_flags & 2))
    {
        int cur = ((C435930*)this)->Current();
        C435930_Msg msg(8);
        msg.m_88 = cur;
        msg.m_85 = v;
        void* to = ((S435A10_Mgr*)m_network)->m_1b04->m_c;
        if (to)
            msg.Send(to, S435A10_Players(PMR_GROUP.m_4));
    }
}

extern "C" int File_Open(u32 a, const u8* path, u32 mode, u32 b);
// FUNCTION: PMR 0x00434340 // PSP: NetStateManager::OpSetSessionLocked(bool)
void NetStateManager::OpSetSessionLocked(bool on)
{
    C432DA0* sel = &PMR_GROUP;
    if (PMR_GROUP.m_0)
    {
        if (on)
            sel->m_entries[sel->m_8].m_state.SetFlag(2);
        else
            sel->m_entries[sel->m_8].m_state.ClearFlag(2);
        sel->m_entries[sel->m_8].m_1 = 1;
        sel->Commit();
    }
    else
    {
        C4344F0_Msg msg(9);
        msg.m_text[0x84] = on;
        void* to = ((S435A10_Mgr*)m_network)->m_1b04->m_c;
        if (to)
            msg.Send(to, S435A10_Players(PMR_GROUP.m_4));
    }
}

namespace sbi { namespace net { class MessageReader; } }
class C415520_Writer
{
public:
    virtual void a0(); PMR_VDTOR_2ND
    virtual void ReadString(sbi::net::MessageReader* r, char* s, u32 size);
    virtual void a2();
    virtual void ReadInt(sbi::net::MessageReader* r, int* v);
    virtual void b0();
    virtual void ReadU16(sbi::net::MessageReader* r, u16* v);
    virtual void b2();
    virtual void ReadByte(sbi::net::MessageReader* r, u8* v);
    PMR_V1(c0)
    virtual void WriteString(const char* s, char** p, char** end);
    virtual void V10();
    virtual void WriteInt(int v, char** p);
    virtual void WriteU32(u32 v, char** p);
    virtual void WriteU16(u16 v, char** p);
    virtual void V14();
    virtual void WriteByte(u8 v, char** p);
};
extern "C" C415520_Writer* GetWriter_4AE5D0();
struct S415520_Addr { u32 m_0; u32 m_4; };
class C415520_Socket { public: virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void Send(int ch, S415520_Addr* to, char* buf, size_t len, int flags); };
struct S415520_Named
{
    u8 m_flag;
    char m_name[0x40];
    u8 pad41[3];
    int m_44;
    void Write(char** p, char* end, C415520_Writer* w) { w->WriteByte(m_flag, p); w->WriteInt(m_44, p); w->WriteString(m_name, p, &end); }
};
class C415520_Rec { public: void Write(char** p, char** end, C415520_Writer* w); };
namespace NetPlayerEvent { class Event
{
public:
    u8 m_tag;
    u8 pad1[3];
    u32 m_4;
    union
    {
        S415520_Named m_named;
        u32 m_handle;
    };
    C415520_Rec* Rec() { return (C415520_Rec*)&m_handle; }
    void Send(C415520_Socket* s, S415520_Addr to);
}; }
// FUNCTION: PMR 0x00415520 // PSP: NetPlayerEvent::Event::Send(sbi::net::Message*, sbi::net::ClientSet)
void NetPlayerEvent::Event::Send(C415520_Socket* s, S415520_Addr to)
{
    char buf[0x50];
    char* p = buf;
    C415520_Writer* w = GetWriter_4AE5D0();
    w->WriteByte(m_tag, &p);
    w->WriteU32(m_4, &p);
    switch (m_tag)
    {
    case 2:
    {
        char* end;
        Rec()->Write(&p, &end, w);
        break;
    }
    case 1:
        w->WriteU32(m_handle, &p);
        break;
    case 0:
        m_named.Write(&p, buf + sizeof(buf), w);
        break;
    }
    s->Send(3, &to, buf, p - buf, 1);
}

class C42B420
{
public:
    u8 m_tag;
    u8 pad1[3];
    u32 m_4;
    u32 m_8;
    int m_c;
    int m_10;
    u32 m_14;
    u8 m_18;
    u8 pad19[3];
    int m_1c;
    u32 m_20;
    void Send(C415520_Socket* s, S415520_Addr to);
};
// FUNCTION: PMR 0x0042B420
void C42B420::Send(C415520_Socket* s, S415520_Addr to)
{
    char buf[0x24];
    char* p = buf;
    C415520_Writer* w = GetWriter_4AE5D0();
    w->WriteByte(m_tag, &p);
    w->WriteU32(m_4, &p);
    switch (m_tag)
    {
    case 5:
        w->WriteU32(m_14, &p);
        w->WriteByte(m_18, &p);
        if (m_18)
            w->WriteInt(m_1c, &p);
        break;
    case 4:
        w->WriteU32(m_20, &p);
        break;
    case 0:
        w->WriteU32(m_8, &p);
        w->WriteInt(m_c, &p);
        w->WriteInt(m_10, &p);
        break;
    }
    s->Send(3, &to, buf, p - buf, 1);
}

// FUNCTION: PMR 0x004341B0 // PSP: NetStateManager::OpLeaveSession()
void NetStateManager::OpLeaveSession()
{
    C432DA0* sel = &PMR_GROUP;
    if (PMR_GROUP.m_0)
    {
        m_514 = 0;
        sel->m_entries[sel->m_8].m_state.ClearFlag(1);
        sel->m_entries[sel->m_8].m_1 = 1;
        sel->Commit();
        if (((S4345B0_Mgr*)m_network)->m_40)
            ((S4345B0_Mgr*)m_network)->Restart();
        m_53c = 0;
        m_stateID = 2;
        m_state = &static_cast<NetState&>(static_cast<NetGroupedState&>(*this));
    }
    else
    {
        C4344F0_Msg msg(7);
        void* to = ((S4345B0_Mgr*)m_network)->m_1b04->m_c;
        if (to)
            msg.Send(to, S435A10_Players(PMR_GROUP.m_4));
        m_518 = 1;
    }
}

class C435BD0_Sel
{
public:
    void Write(char** p, char** end, C415520_Writer* w);
    void Read(sbi::net::MessageReader* r, C415520_Writer* f);
};
namespace NetGameEvent { class SessionData
{
public:
    void Write(char** p, char** end, C415520_Writer* w);
    void Read(sbi::net::MessageReader* r, C415520_Writer* f);
}; }
struct S435BD0_Players { int count; u32 mask; };
class C435BD0_Socket { public: virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void Send(int ch, S435BD0_Players* to, char* buf, size_t len, int flags); };
namespace sbi { namespace net { class MessageReader; } }
struct NetRules { u16 m_id; u8 data[0x1E]; };
namespace NetGameEvent { class Event
{
public:
    u8 m_tag;
    u8 pad1;
    u16 m_id;
    char m_name[0x80];
    u8 m_84;
    u8 m_85;
    u8 pad86[2];
    int m_88;
    int m_8c;
    u8 m_90[0x114 - 0x90];
    C435BD0_Sel* Sel() { return (C435BD0_Sel*)m_90; }
    NetGameEvent::SessionData* Stats() { return (NetGameEvent::SessionData*)m_90; }
    S432DA0_State& State() { return *(S432DA0_State*)m_90; }
    NetRules& Rules() { return *(NetRules*)m_90; }
    void Send(C435BD0_Socket* s, S435BD0_Players to);
    void Receive(sbi::net::MessageReader* reader);
}; }
// FUNCTION: PMR 0x00435BD0 // PSP: NetGameEvent::Event::Send(sbi::net::Message*, sbi::net::ClientSet)
void NetGameEvent::Event::Send(C435BD0_Socket* s, S435BD0_Players to)
{
    char buf[0x114];
    char* p = buf;
    char* end;
    C415520_Writer* w = GetWriter_4AE5D0();
    w->WriteByte(m_tag, &p);
    switch (m_tag)
    {
    case 1:
        end = buf + sizeof(buf);
        Sel()->Write(&p, &end, w);
        break;
    case 2:
    {
        char* end2;
        Stats()->Write(&p, &end2, w);
        break;
    }
    case 4:
        w->WriteInt(m_8c, &p);
        break;
    case 6:
    {
        w->WriteU16(m_id, &p);
        char* limit = buf + sizeof(buf);
        w->WriteString(m_name, &p, &limit);
        break;
    }
    case 8:
        w->WriteByte(m_85, &p);
        w->WriteInt(m_88, &p);
        break;
    case 9:
        w->WriteByte(m_84, &p);
        break;
    }
    s->Send(3, &to, buf, p - buf, 0);
}

// FUNCTION: PMR 0x00435D40 // PSP: NetGameEvent::Event::Receive(sbi::net::MessageReader*)
void NetGameEvent::Event::Receive(sbi::net::MessageReader* reader)
{
    C415520_Writer* f = GetWriter_4AE5D0();
    f->ReadByte(reader, &m_tag);
    switch (m_tag)
    {
    case 1:
        Sel()->Read(reader, f);
        break;
    case 2:
        Stats()->Read(reader, f);
        break;
    case 4:
        f->ReadInt(reader, &m_8c);
        break;
    case 6:
        f->ReadU16(reader, &m_id);
        f->ReadString(reader, m_name, 0x80);
        break;
    case 8:
        f->ReadByte(reader, &m_85);
        f->ReadInt(reader, &m_88);
        break;
    case 9:
        f->ReadByte(reader, &m_84);
        break;
    }
}

void strlcpy(char* dst, const char* src, int size);
struct S434060_Mgr { u8 pad[PMR_NETPROC_NAME]; char m_name[0x80]; };
class C434060_Msg
{
public:
    C434060_Msg(u8 code) { m_code = code; }
    u8 m_code;
    u8 pad1;
    u16 m_id;
    char m_name[0x80];
    u8 pad84[0x114 - 0x84];
};
class C434060
{
public:
    void Finish();
    void SendTo(C434060_Msg* msg, int player);
};
// FUNCTION: PMR 0x00434060 // PSP: NetStateManager::OpJoinSession()
void NetStateManager::OpJoinSession()
{
    if (m_516)
    {
        C432DA0* sel = &PMR_GROUP;
        if (PMR_GROUP.m_0)
        {
            m_514 = 1;
            S432DA0_Entry& e = sel->Selected();
            e.m_state.SetIds(PMR_GROUP.m_8, e.m_state.m_83, e.m_state.m_84);
            e.m_state.m_flags = 1;
            strlcpy(e.m_name, ((S434060_Mgr*)m_network)->m_name, 0x80);
            strlcpy(e.m_state.m_name2, e.m_name, 0x80);
            e.m_state.SetFlag(8);
            e.m_1 = 1;
            sel->Commit();
            ((C434060*)this)->Finish();
        }
        else if (IsSessionJoinable())
        {
            C434060_Msg msg(6);
            msg.m_id = ((NetRules*)m_51c)->m_id;
            strlcpy(msg.m_name, ((S434060_Mgr*)m_network)->m_name, 0x80);
            ((C434060*)this)->SendTo(&msg, PMR_GROUP.m_4);
        }
    }
}

struct S435F50_Field { int m_0; int m_count; int m_8; u8 m_kind[4]; };
#if defined(_MSC_VER)
class C435F50_Type { public: virtual void V0(); virtual void AddField(int type, int offset, int n, S435F50_Field* f); };
#else
class C435F50_Type { public: virtual ~C435F50_Type(); virtual void AddField(int type, int offset, int n, S435F50_Field* f); };
#endif
#if defined(_MSC_VER)
typedef C435F50_Type* C435F50_Handle;
#else
typedef int C435F50_Handle;
#endif
class C435F50_Registry
{
public:
#if defined(_MSC_VER)
    PMR_V4(a) PMR_V1(b0)
#else
    virtual ~C435F50_Registry(); PMR_V1(a1) PMR_V1(a2) PMR_V1(a3) PMR_V1(b0)
#endif
    virtual C435F50_Handle Register(C435F50_Type* t);
    virtual void b2();
    virtual C435F50_Type* CreateType(const char* name, int size);
};
// FUNCTION: PMR 0x00435F50
C435F50_Handle DescribeKart_435F50(void* unused, C435F50_Registry* reg)
{
    C435F50_Type* t = reg->CreateType("kart", 0x28);
    S435F50_Field f;
    f.m_0 = 0;
    f.m_kind[0] = 0;
    f.m_count = 0;
    t->AddField(5, 0, 1, &f);
    f.m_count = 1;
    t->AddField(6, 4, 1, &f);
    t->AddField(3, 8, 1, &f);
    t->AddField(3, 0xA, 1, &f);
    t->AddField(3, 0xC, 1, &f);
    t->AddField(3, 0xE, 1, &f);
    t->AddField(2, 0x10, 3, &f);
    t->AddField(2, 0x13, 3, &f);
    t->AddField(2, 0x16, 3, &f);
    t->AddField(3, 0x1A, 1, &f);
    t->AddField(3, 0x1C, 1, &f);
    t->AddField(3, 0x1E, 1, &f);
    f.m_kind[0] = 2;
    t->AddField(4, 0x20, 1, &f);
    f.m_kind[0] = 0;
    t->AddField(3, 0x22, 1, &f);
    f.m_kind[0] = 2;
    t->AddField(2, 0x24, 1, &f);
    return reg->Register(t);
}

struct C42D340_E0 {}; struct C42D340_E1 {}; struct C42D340_E2 {}; struct C42D340_E3 {};
struct C42D340_E4 {}; struct C42D340_E5 {}; struct C42D340_E6 {};
class C42D340_Entry;
struct S42D340_Info { u32 m_0; u8 pad4[PMR_BWCAR(0x44) - 4]; u32 m_44; };
struct C42D340_Owner { C42D340_Entry* Find(void* key); };
struct Tiles_Process { S42D340_Info* GetTileByID(int a, int id); };
#if !defined(_MSC_VER)
struct C42D340_P08 { void* pad[2]; };
#endif
struct C42D340_B08 { void* pad[0x64 / 4]; };
struct C42D340_B6C { Tiles_Process* m_0; void* pad[0xC / 4]; };
struct C42D340_B7C { C42D340_Owner* m_0; };
class C42D340_Comp : public C42D340_E0, public C42D340_E1, public C42D340_E2, public C42D340_E3,
                     public C42D340_E4, public C42D340_E5, public C42D340_E6,
#if !defined(_MSC_VER)
                     public C42D340_P08,
#endif
                     public C42D340_B08, public C42D340_B6C, public C42D340_B7C {};
struct S42D340_Link;
class C42D340_Entry { public: u32 m_0; void F45BFB0(__w64 int c); void F45BF90(S42D340_Link* l); };
struct S42D340_Link
{
    __w64 int m_0;
    C42D340_Entry* m_4;        // its NetInstance
    void LinkTo(C42D340_Entry* e, __w64 int c) { e->F45BFB0(c); m_4 = e; e->F45BF90(this); }
};
struct S42D340_Rec { u32 m_0; u8 data[0x24]; };
S42D340_Rec MakeRec_4361B0();
class C42D340_Factory { public: virtual void V0(); PMR_VDTOR_2ND virtual __w64 int Create(int a, int b, int c, int d, S42D340_Rec* r, int e); };
struct S42D340_Ref { int* m_0; int* m_4; };
struct S42D340_Obj
{
    u8 pad0[PMR_VIEW_SIZE(8, 0x10)];
    S42D340_Link m_8;
    u8 pad10[PMR_VIEW_SIZE(0x28 - 0x10, 0x50 - 0x20)];
    S42D340_Ref* m_28;
    u8 pad2c[PMR_THING_D0 - PMR_VIEW_SIZE(0x2C, 0x58)];
    int m_d0;
};
struct S42D340_Addr { u32 m_0; u32 m_4; S42D340_Addr() { m_0 = 0; m_4 = 0; } };
class C42D340_Socket;
struct S42D340_Bind { int m_link; u32 m_info; u32 m_id; };
class C42D340_Msg
{
public:
    u8 m_tag;
    u8 pad1[3];
    u32 m_4;
    S42D340_Bind m_b;
    u8 pad14[0x24 - 0x14];
    C42D340_Msg() {}
    void Send(C42D340_Socket* s, S42D340_Addr to) PMR_NATIVE_SYMBOL("_ZN7C42B4204SendEP14C415520_Socket12S415520_Addr");
};
class C42D340_Net { public: virtual void V0(); PMR_VDTOR_2ND virtual C42D340_Socket* GetSocket(); };
class C42D340
{
public:
    u8 pad0[PMR_KARTMGR_NETSOURCE];
    C42D340_Net m_14;
    u8 pad18[PMR_KARTMGR_NETCLASS - PMR_KARTMGR_NETSOURCE - sizeof(void*)];
    C42D340_Factory* m_38;
    u8 pad3c[PMR_KARTMGR_PROCESSES - PMR_KARTMGR_NETCLASS - sizeof(void*)];
    C42D340_Comp* m_48;
    C42D340_Owner* Owner() { C42D340_E6* c = m_48; C42D340_B7C* b = static_cast<C42D340_Comp*>(c); return b->m_0; }
    C42D340_Entry* Attach(S42D340_Obj* o);
};
#if !defined(_MSC_VER)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(__builtin_offsetof(C42D340, m_48) == PMR_KARTMGR_PROCESSES && __builtin_offsetof(S42D340_Obj, m_d0) == PMR_THING_D0
              && sizeof(C42D340_P08) + sizeof(C42D340_B08) == PMR_GAMEPROC(0x6C) && sizeof(C42D340_P08) + sizeof(C42D340_B08) + sizeof(C42D340_B6C) == PMR_GAMEPROC(0x7C)
              && __builtin_offsetof(S42D340_Info, m_44) == PMR_BWCAR(0x44), "C42D340 views (pmr/ViewSize.h)");
#pragma clang diagnostic pop
#endif
// FUNCTION: PMR 0x0042D340
C42D340_Entry* C42D340::Attach(S42D340_Obj* o)
{
    C42D340_Entry* e = 0;
    C42D340_Net* net;
    if (Owner() && (e = Owner()->Find(net = &m_14)) != 0 && o)
    {
        S42D340_Rec r = MakeRec_4361B0();
        r.m_0 = e->m_0;
        o->m_8.LinkTo(e, m_38->Create(0, 0, 0, 0, &r, 0));
        int d0 = o->m_d0;
        C42D340_B6C* t = m_48;
        Tiles_Process* tb = t->m_0;
        S42D340_Info* info = tb->GetTileByID(0, d0);
        S42D340_Bind b;
        b.m_id = info->m_44;
        if (b.m_id < 100)
            b.m_id += 100;
        S42D340_Ref* ref = o->m_28;
        b.m_link = ref->m_4 ? *ref->m_4 : -1;
        b.m_info = info->m_0;
        {
            C42D340_Msg msg;
            msg.m_tag = 0;
            msg.m_4 = e->m_0;
            msg.m_b = b;
            S42D340_Addr a;
            msg.Send(net->GetSocket(), a);
        }
    }
    return e;
}

struct __declspec(align(16)) S4361B0_Vec { float v[4]; };
#pragma pack(push, 1)
struct S4361B0_Rot
{
    s8 v[4];
    void ToFloat(S4361B0_Vec* out) const;
};
struct S4361B0_Pos { u8 a; u16 b; u8 c[6]; };
struct S4361B0_Vel { u16 a; u32 b; };
#pragma pack(pop)
struct S4361B0_Quat16
{
    s16 v[4];
    S4361B0_Quat16& Set(const S4361B0_Vec* v);
    void FromRot(S4361B0_Rot r) { S4361B0_Vec v; r.ToFloat(&v); Set(&v); }
};
struct S4361B0_Rec
{
    u32 m_0;
    u32 m_4;
    S4361B0_Quat16 m_8;
    S4361B0_Pos m_10;
    u8 m_19;
    S4361B0_Vel m_1a;
    u16 m_20;
    u16 m_22;
    u8 m_24;
    S4361B0_Rec() { memset(&m_4, 0, 0x24); }
};
// FUNCTION: PMR 0x004361B0
S4361B0_Rec DefaultRec_4361B0()
{
    S4361B0_Rec r;
    S4361B0_Rot c = { 0 };
    c.v[1] = 1;
    r.m_0 = 0;
    r.m_8.FromRot(c);
    S4361B0_Pos p = { 0, 0 };
    r.m_10 = p;
    S4361B0_Vel q = { 0, 0 };
    r.m_1a = q;
    r.m_20 = 1;
    r.m_22 = 0;
    r.m_24 = 0;
    return r;
}

#if !defined(_MSC_VER)
#include "pmr/Vector.h"
#include "pmr/GhostKartData.h"
S42D340_Rec MakeRec_4361B0()
{
    static_assert(sizeof(S42D340_Rec) == sizeof(S4361B0_Rec), "0x004361B0's record and 0x0042D340's view of it");
    S4361B0_Rec r = DefaultRec_4361B0();
    S42D340_Rec o;
    __builtin_memcpy(&o, &r, sizeof o);
    return o;
}
void S4361B0_Rot::ToFloat(S4361B0_Vec* out) const
{
    static_assert(sizeof(S4361B0_Vec) == sizeof(Quaternion) && sizeof(S4361B0_Rot) == sizeof(GhostKartRotation), "0x00413CE0's views");
    Quaternion q = *(const GhostKartRotation*)this;
    __builtin_memcpy(out, &q, sizeof q);
}
#endif

class C434820_Msg
{
public:
    C434820_Msg(u8 code) { m_code = code; }
    void Send(void* to, S435A10_Players p) PMR_NATIVE_SYMBOL("_ZN12NetGameEvent5Event4SendEP14C435BD0_Socket15S435BD0_Players");
    u8 m_code;
    u8 pad1[0x8F];
    union
    {
        S432DA0_State m_state;
        NetRules m_rules;
    };
};
struct S434820_Net { u8 pad[PMR_NETTYPEPAIR_C]; void* m_c; };
struct S434820_Mgr { u8 pad[PMR_NETPROC_GAME_MESSAGEPAIRS]; S434820_Net* m_1b04; };
class GameSettings_Process { public: u32 GetCodeVariable(u32 code, u32 index, u32 c, u32 d, u32 e); };
class NetStateManager_Lobby
{
public:
    u32 GetUnlockedCharacters() const;
    int DoSelectCharacter(S432DA0_Entry* e, bool forward, u32 mask);
    void SendEvent(NetGameEvent::Event* ev, int player);
};

// FUNCTION: PMR 0x00434820 // PSP: NetStateManager::OnRemoteConnect(int)
void NetStateManager::OnRemoteConnect(int player)
{
    if (!PMR_GROUP.m_0)
        return;
    if ((m_stateID != 2 && m_stateID != 3) || PMR_GROUP.m_438)
    {
        sbi::SingletonPtr<sbi::Log>() << sbi::startl << "Disconnecting client " << player << " for connecting during a non-accepting state" << sbi::endl;
        C434820_Msg msg(0);
        void* to = ((S434820_Mgr*)m_network)->m_1b04->m_c;
        if (to)
            msg.Send(to, S435A10_Players(player));
    }
    else
    {
        for (int i = 0; i < 4; i++)
        {
            S432DA0_Entry* e = &PMR_GROUP.m_entries[i];
            if (e->m_0)
            {
                strlcpy(e->m_state.m_name2, PMR_GROUP.m_entries[i].m_name, 0x80);
                e->m_state.m_flags |= 8;
                C434820_Msg msg(1);
                msg.m_state = e->m_state;
                void* to = ((S434820_Mgr*)m_network)->m_1b04->m_c;
                if (to)
                    msg.Send(to, S435A10_Players(player));
            }
        }
        if (m_516)
        {
            C434820_Msg msg(2);
            msg.m_rules = *(NetRules*)m_51c;
            void* to = ((S434820_Mgr*)m_network)->m_1b04->m_c;
            if (to)
                msg.Send(to, S435A10_Players(player));
        }
        S432DA0_Entry& s = PMR_GROUP.m_entries[player];
        s.m_0 = 1;
        s.m_1 = 1;
        s.m_state.m_0 = player;
        s.m_state.m_83 = 0;
        s.m_state.m_84 = 0;
        s.m_state.m_flags = 0;
        PMR_GROUP.Commit();
    }
}

// FUNCTION: PMR 0x004349F0 // PSP: NetStateManager::OnRemoteDisconnect(int)
void NetStateManager::OnRemoteDisconnect(int player)
{
    if (player == PMR_GROUP.m_4) {
        sbi::SingletonPtr<sbi::Log>() << sbi::startl << "Disconnecting since the host has left " << sbi::endl;
        PMR_GROUP.m_c = 1;
    }
    S432DA0_Entry& e = PMR_GROUP.m_entries[player];
    e.m_0 = 0;
    e.m_1 = 0;
    if (!PMR_GROUP.m_438)
        PMR_GROUP.Number();
    PMR_GROUP.Commit();
}

// FUNCTION: PMR 0x00434A40 // PSP: NetStateManager::OnMessage(int, int, sbi::net::MessageReader*)
void NetStateManager::OnMessage(int from, int player, sbi::net::MessageReader* reader)
{
    NetGameEvent::Event ev;
    ev.Receive(reader);
    switch (ev.m_tag) {
    case 0:
        if (m_d1) {
            NetTrace("Received group disconnect signal from host");
            PMR_GROUP.m_c = 1;
        }
        break;
    case 1:
        if (m_d1) {
            S432DA0_Entry& e = PMR_GROUP.m_entries[ev.State().m_0];
            e.m_0 = 1;
            e.m_1 = 1;
            e.m_state = ev.State();
            PMR_GROUP.Commit();
        }
        break;
    case 2: {
        u32 id = ev.Rules().m_id;
        if (m_510 != id)
            m_516 = 0;
        if (!m_516) {
            m_518 = 1;
            *(NetRules*)m_51c = ev.Rules();
            m_516 = 1;
        } else {
            m_518 = 1;
            *(NetRules*)m_51c = ev.Rules();
        }
        m_510 = id;
        break;
    }
    case 6: {
        int maxPlayers = ((GameSettings_Process*)m_settings)->GetCodeVariable(0xCD, 0, 0, 0, 0);
        if (m_d1 && PMR_GROUP.m_0 && PMR_GROUP.m_428 < maxPlayers && PMR_GROUP.m_entries[player].m_0 && m_516 && m_stateID == 3
            && ev.m_id == m_510) {
            S432DA0_Entry& e = PMR_GROUP.m_entries[player];
            int idx = e.m_state.m_83;
            if (!PMR_GROUP.m_438)
                idx = PMR_GROUP.GetFreePlayerIndex();
            int ch = ((GameSettings_Process*)m_settings)->GetCodeVariable(0x19D, idx + 1, 0, 0, 0);
            if (ch <= 0)
                ch = 1;
            int c = PMR_GROUP.GetFreeCharacterIndex(ch, false, ((const NetStateManager_Lobby*)this)->GetUnlockedCharacters());
            S432DA0_State* st = &e.m_state;
            st->SetIds(player, idx, c);
            st->m_flags = 1;
            st->SetName(ev.m_name);
            strlcpy(e.m_name, ev.m_name, 0x80);
            e.m_1 = 1;
            PMR_GROUP.Commit();
        } else {
            sbi::SingletonPtr<sbi::Log>() << sbi::startl << "Disconnecting client " << player << "for trying to join an invalid session" << sbi::endl;
            NetGameEvent::Event reply;
            reply.m_tag = 0;
            ((NetStateManager_Lobby*)this)->SendEvent(&reply, player);
        }
        break;
    }
    case 7:
        if (PMR_GROUP.m_0 && m_d1 && m_516) {
            S432DA0_Entry& e = PMR_GROUP.m_entries[player];
            e.m_state.m_flags &= ~1;
            e.m_1 = 1;
            if (!PMR_GROUP.m_438)
                PMR_GROUP.Number();
            PMR_GROUP.Commit();
        }
        break;
    case 8:
        if (PMR_GROUP.m_0 && m_d1)
            ((NetStateManager_Lobby*)this)->DoSelectCharacter(&PMR_GROUP.m_entries[player], ev.m_85 != 0, ev.m_88);
        break;
    case 9:
        if (PMR_GROUP.m_0 && m_d1) {
            S432DA0_Entry& e = PMR_GROUP.m_entries[player];
            e.m_state.SetFlag2(ev.m_84 != 0);
            e.m_1 = 1;
            PMR_GROUP.Commit();
        }
        break;
    case 3:
        if (m_d1 && !PMR_GROUP.m_0 && m_stateID == 3)
            m_548 = 1;
        break;
    case 10:
        if (m_d1 && PMR_GROUP.m_0) {
            S432DA0_Entry& e = PMR_GROUP.m_entries[player];
            e.m_state.m_flags |= 4;
            e.m_1 = 1;
            PMR_GROUP.Commit();
        }
        break;
    case 4:
        if (m_d1 && !PMR_GROUP.m_0 && m_stateID == 4) {
            m_549 = 1;
            m_54c = ev.m_8c;
        }
        break;
    case 11:
        if (m_d1 && PMR_GROUP.m_0) {
            S432DA0_Entry& e = PMR_GROUP.m_entries[player];
            e.m_state.m_flags |= 0x10;
            e.m_1 = 1;
            PMR_GROUP.Commit();
        }
        break;
    case 5:
        if (m_d1 && !PMR_GROUP.m_0 && m_stateID == 5)
            m_550 = 1;
        break;
    default:
        NetTrace("Unhandled network game event");
        break;
    }
}

#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(S435A10_Mgr, m_1b04) == 0x23F8 && __builtin_offsetof(S4345B0_Mgr, m_1b04) == 0x23F8
              && __builtin_offsetof(S4345B0_Mgr, m_40) == 0x60 && __builtin_offsetof(S435A10_Net, m_c) == 0x10),
              "gs_range1.cpp's Network_Process_Game views (pmr/NetworkProcessView.h)");
#endif
