#ifndef PMR_NETGROUP_H
#define PMR_NETGROUP_H
#include "pmr/types.h"

struct NetGroupMember
{
    u8 m_0;
    u8 m_1;
    char m_name[0x81];
    u8 m_83;
    u8 m_84;
    u8 pad85[0x80];
    u8 m_105;
};

class NetGroup
{
public:
    bool m_0;
    int m_4;
    int m_8;
    u8 m_c;
    NetGroupMember m_entries[4];
    u8 m_425;
    int m_428;
    int m_42c;
    int m_430;
    int m_434;
    u8 m_438;
    __declspec(noinline) void Reset();
    void Destroy();
    void Number();
    int FirstFreeNumber();
    void UpdateMemberCounts();
    int NextFree(int cur, bool forward, u32 mask);
};

#endif
