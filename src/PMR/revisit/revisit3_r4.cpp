#include "pmr/types.h"
#include "pmr/Color.h"
#include <string.h>

struct Flags4BAB90 { u32 bits; void Set(u32 f) { bits |= f; } };
struct BufHeader4BAB90
{
    int m_count;
    int m_a;
    int m_b;
    int m_c;
    Flags4BAB90 m_flags;
    int m_type;
    u8 pad[8];
};

struct Prim4BA8D0;
namespace Gfx { class Interface
{
public:
    Prim4BA8D0* Create_(int pool, u32 size);
    void* Create1(int count, int a, int b, int c, int pool, bool dynamic, bool wide);
    void* Create4(int count, int a, int b, int c, int pool, bool dynamic);
}; }

void* Gfx::Interface::Create4(int count, int a, int b, int c, int pool, bool dynamic)
{
    BufHeader4BAB90* h = (BufHeader4BAB90*)Create_(pool, count * 64);
    if (!h)
        return 0;
    h->m_a = a;
    h->m_type = 4;
    h->m_count = count;
    h->m_b = b;
    h->m_c = c;
    h->m_flags.bits = 4;
    h->m_flags.Set(0x18);
    if (dynamic)
        h->m_flags.Set(1);
    return h + 1;
}
