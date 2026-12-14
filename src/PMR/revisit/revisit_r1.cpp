#include "pmr/types.h"

struct C42BCF0_Flags
{
    u32 low : 8;
    u32 dirty : 1;
    u32 rest : 23;
    void MarkDirty() { dirty = 1; }
};

class C42BCF0
{
public:
    C42BCF0_Flags m_0;
    C42BCF0_Flags m_4;
    u8 pad8[0x10];
    s8 m_18;

    void SetValue(s8 v);
};

// FUNCTION: PMR 0x0042BCF0
void C42BCF0::SetValue(s8 v)
{
    m_0.MarkDirty();
    m_4.MarkDirty();
    if (v >= 8)
        v = 8;
    else if (v <= -7)
        v = -7;
    m_18 = v;
}

struct C42BF70_Link
{
    u32 m_p;
    C42BF70_Link() { m_p = 0; }
};

class C42BF70
{
public:
    u32 m_0;
    C42BF70_Link m_4;
    u32 m_8;
    u32 m_c;
    u32 m_10;
    int m_14;
    u8 m_18;
    u8 m_19;
    u32 m_1c;

    C42BF70();
};

// FUNCTION: PMR 0x0042BF70
C42BF70::C42BF70()
{
    m_0 = 0;
    m_4.m_p = 0;
    m_10 = 0xFFFF;
    m_8 = 0;
    m_c = 0;
    m_14 = -1;
    m_18 = 0;
    m_19 = 0;
    m_1c = 0;
}
