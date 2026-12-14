#include "pmr/types.h"
#include "pmr/Vector.h"
#include <string.h>
#include "pmr/GameSettings_Process.h"
#include "pmr/ThingList.h"
#include "pmr/ViewSize.h"

struct ListEntry451C10
{
    u32 m_0;
    u32 m_4;
    u32 m_8;
};
struct ActionManager_Process
{
    ListEntry451C10* GetSelectedTACTile(void* key, u32* iter, void* filter);
};

class C451C10
{
public:
    u8 pad0[0x2C];
    ActionManager_Process* m_2c;
    u8 pad30[0x34];
    void* m_64;
    int CountActive();
};

// FUNCTION: PMR 0x00451C10
int C451C10::CountActive()
{
    u32 iter = 0;
    int n = 0;
    if (m_64 != 0)
    {
        ListEntry451C10* e = m_2c->GetSelectedTACTile(m_64, &iter, 0);
        while (e != 0)
        {
            if (e->m_8 != 0)
                n++;
            e = m_2c->GetSelectedTACTile(m_64, &iter, 0);
        }
    }
    return n;
}

u8 IsKeyed_474FF0(u32 device);
void Flush_4763A0();

// FUNCTION: PMR 0x004457F0
u8 GameSettings_Process::FormatMemoryCard()
{
    int state = GetMemoryCardStatus(m_state.m_memoryCardPort, 1);
    m_state.m_269a = 0;
    if (state == 6 || state == 4 || state == 7)
    {
        u32 port = m_state.m_memoryCardPort;
        m_state.m_269a = IsKeyed_474FF0(port + 10);
        m_2c62 = 1;
        m_2c63 = 1;
        m_2c64 = 1;
        if (m_state.m_269a)
            Flush_4763A0();
        GetMemoryCardStatus(m_state.m_memoryCardPort, 1);
    }
    return m_state.m_269a;
}

struct Node443040
{
    u8 pad0[0xC];
    u16 m_c;
    u8 padE[PMR_NAVPOINT_CHANCE - 0xE];
    u8 m_chance;
    u8 pad4D[PMR_NAVPOINT_FLAGS - PMR_NAVPOINT_CHANCE - 1];
    u32 m_flags;
    __w64 unsigned int m_5c;
    u8 pad60[PMR_SIZEOF_NavPoint - PMR_NAVPOINT_PARENT - sizeof(void*)];
    Node443040& ClearFlags(u32 f) { m_flags &= ~f; return *this; }
};
struct NodeSet443040
{
    Node443040* m_nodes;
    u32 m_count;
};
extern "C" u32 RandomNumberGenerator_GetRandomInteger(u32 lo, u32 hi);

class Nav443040
{
public:
    u8 pad0[PMR_NAVPROC_HOLDER];
    NodeSet443040* m_set;
    u8 m_allEnabled;
    u8 pad2d[3];
    Node443040* m_open;
    Node443040* m_closed;
    Node443040& GetNode(u32 i) { return m_set->m_nodes[i]; }
    void ResetNodes();
};
#if !defined(_MSC_VER) || defined(__clang__)
static_assert(sizeof(Node443040) == PMR_SIZEOF_NavPoint && __builtin_offsetof(Node443040, m_chance) == PMR_NAVPOINT_CHANCE
              && __builtin_offsetof(Node443040, m_flags) == PMR_NAVPOINT_FLAGS && __builtin_offsetof(Node443040, m_5c) == PMR_NAVPOINT_PARENT
              && __builtin_offsetof(Nav443040, m_set) == PMR_NAVPROC_HOLDER && __builtin_offsetof(Nav443040, m_open) == PMR_NAVPROC_OPEN
              && __builtin_offsetof(Nav443040, m_closed) == PMR_NAVPROC_CLOSED, "Nav443040: NavPoints_Process, NavPoint (pmr/ViewSize.h)");
#endif

// FUNCTION: PMR 0x00443040
void Nav443040::ResetNodes()
{
    if (m_set)
    {
        u32 lo = 1;
        m_open = 0;
        m_closed = 0;
        if (m_allEnabled)
        {
            lo = 100;
            m_allEnabled = 0;
        }
        for (u32 i = 0; i < m_set->m_count; i++)
        {
            u32 r = RandomNumberGenerator_GetRandomInteger(lo, 100);
            if (GetNode(i).m_c != 0 && GetNode(i).m_chance >= r)
                GetNode(i).m_flags |= 1;
            else
                GetNode(i).m_flags &= ~1;
            GetNode(i).ClearFlags(6);
            GetNode(i).m_5c = 0;
        }
    }
}
