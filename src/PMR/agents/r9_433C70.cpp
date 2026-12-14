#include "pmr/types.h"
#include "pmr/VSlots.h"

class C433C70;
struct S433C70_Rec
{
    u8 m_0;
    u32 m_4;
    C433C70* m_owner;
    u32 m_c;
    S433C70_Rec();
};
class C433C70_Target
{
public:
    virtual void v0(); PMR_VDTOR_2ND
    virtual void Add(S433C70_Rec* r);
};
class C433C70
{
public:
    void* pad0[2];
    u8 m_8[8];
    C433C70_Target* m_target;
    int m_state;
    void Attach(C433C70_Target* t);
};
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || __builtin_offsetof(C433C70, m_target) == 0x18, "C433C70: AdhocConnector::m_platform natively");
#endif

// FUNCTION: PMR 0x00433C70
void C433C70::Attach(C433C70_Target* t)
{
    m_target = t;
    m_state = 1;
    S433C70_Rec rec;
    rec.m_owner = this;
    C433C70_Target*& target = t;
    target->Add(&rec);
}
