#include "pmr/types.h"
#include "pmr/VSlots.h"
#include "pmr/NetStateManager.h"
#include "pmr/NetworkProcessView.h"

struct SelEntry433FA0
{
    u8 m_0;
    u8 m_1;
    char m_name[0x81];
    u8 m_83;
    u8 m_84;
    u8 pad85[0x80];
    u8 m_flags;
    bool Picked() { return (m_flags & 1) != 0; }
    void Unpick() { m_flags &= ~1; }
};
class SelGroup433FA0
{
public:
    u8 m_0;
    int m_4;
    int m_8;
    u8 m_c;
    SelEntry433FA0 m_entries[4];
    u8 m_425;
    int m_428;
    int m_42c;
    int m_430;
    int m_434;
    u8 m_438;
    __declspec(noinline) void UpdateMemberCounts();
};

void SelGroup433FA0::UpdateMemberCounts()
{
    m_434 = 0;
    m_430 = 0;
    m_42c = 0;
    m_428 = 0;
    for (int i = 0; i < 4; i++)
    {
        if (m_entries[i].m_0 && (m_entries[i].m_flags & 1))
        {
            m_428++;
            if (m_entries[i].m_flags & 2)
                m_42c++;
            if (m_entries[i].m_flags & 4)
                m_430++;
            if (m_entries[i].m_flags & 0x10)
                m_434++;
        }
    }
}

#define PMR_GROUP ((SelGroup433FA0&)m_group)

struct Rec433FA0 { int v[8]; };
struct Flag433FA0 { u8 v; Flag433FA0& operator=(u8 x) { v = x; return *this; } };
class View433FA0 { public: virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void Show(int on); };
struct Panel433FA0 { u8 pad[PMR_MATCHMAKER_ACTIVE]; View433FA0* m_view; };   // MatchMaker (m_10)
struct Mgr433FA0
{
    u8 pad[PMR_NETPROC_MATCHMAKER];
    Panel433FA0 m_44;
    Panel433FA0* GetPanel() { return m_44.m_view ? &m_44 : 0; }
};

class Sess433FA0 { public: Rec433FA0 GetSessionView() PMR_NATIVE_SYMBOL("_ZNK17NetStateManager_214GetSessionViewEv"); };
struct Rules433FA0
{
    Flag433FA0 m_hasRecord;
    u8 pad1[3];
    Rec433FA0 m_record;
    void Set(const Rec433FA0& r) { m_hasRecord = 1; m_record = r; }
};

// FUNCTION: PMR 0x00433FA0 // PSP: NetStateManager::OpCreateSession()
void NetStateManager::OpCreateSession()
{
    m_510++;
    m_514 = 0;
    ((Rules433FA0*)&m_518)->Set(((Sess433FA0*)this)->GetSessionView());
    m_516 = 1;
    for (int i = 0; i < 4; i++)
    {
        if (PMR_GROUP.m_entries[i].Picked())
        {
            PMR_GROUP.m_entries[i].Unpick();
            PMR_GROUP.m_entries[i].m_1 = 1;
        }
    }
    SelGroup433FA0* sel = &PMR_GROUP;
    sel->UpdateMemberCounts();
    sel->m_425 = 1;
    if (!m_group.m_438)
        ((Mgr433FA0*)m_network)->GetPanel()->m_view->Show(1);
}

#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(Mgr433FA0, m_44) == 0x68 && __builtin_offsetof(Panel433FA0, m_view) == 0x18),
              "Mgr433FA0 / Panel433FA0 (pmr/NetworkProcessView.h)");
#endif
