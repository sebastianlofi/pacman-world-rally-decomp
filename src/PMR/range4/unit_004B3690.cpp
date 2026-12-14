#include "pmr/types.h"
#include "pmr/GFX_Base.h"
#include "pmr/Matrix.h"
#include "PMR/agents/d3v_gfx_pc.h"   // Gfx::Gfx_Event
#include <string.h>

// Win32 imports (user32.dll).
extern "C" __declspec(dllimport) long __stdcall ChangeDisplaySettingsA(void* mode, u32 flags);
extern "C" __declspec(dllimport) int __stdcall MessageBoxA(void* wnd, const char* text, const char* caption, u32 type);

// Two handle tables (1000 small and 10 large entries); Reset clears every live entry's owner
// back-pointer and wipes both tables.
struct HandleA4B3310 { u32* m_owner; u32 m_used; u32 m_8, m_c, m_10; };
struct HandleB4B3310 { u32* m_owner; u32 m_used; u32 m_8, m_c, m_10, m_14, m_18; };
class Handles4B3310 {
public:
    HandleA4B3310 m_a[1000];
    HandleB4B3310 m_b[10];
    u32 m_4f38;
    u32 m_4f3c;
    u32 m_bCount;
    u32 m_aCount;
    void Reset();
    void Update(u32 dt);
};
// FUNCTION: PMR 0x004B3310
void Handles4B3310::Reset()
{
    u32 n;
    HandleB4B3310* b = m_b;
    for (n = 0; n < m_bCount; b++) {
        if (b->m_used) {
            if (b->m_owner)
                *b->m_owner = 0;
            n++;
        }
    }
    HandleA4B3310* a = m_a;
    for (n = 0; n < m_aCount; a++) {
        if (a->m_used) {
            if (a->m_owner)
                *a->m_owner = 0;
            n++;
        }
    }
    m_bCount = 0;
    m_aCount = 0;
    m_4f3c = 0x80000000;
    m_4f38 = 0x40000000;
    memset(m_a, 0, sizeof(m_a));
    memset(m_b, 0, sizeof(m_b));
}

// FUNCTION: PMR 0x004B33B0
void Handles4B3310::Update(u32 dt)
{
    u32 n;
    HandleB4B3310* b = m_b;
    for (n = 0; n < m_bCount; b++) {
        if (b->m_used) {
            if (b->m_used == 1) {
                b->m_c++;
                b->m_14 += b->m_18;
                if (b->m_14 > b->m_10)
                    b->m_14 -= b->m_10;
                b->m_18 = (u32)(((float)b->m_c / (float)b->m_8) * (float)b->m_10);
                if (b->m_18 > b->m_10)
                    b->m_18 = b->m_10;
            } else if (b->m_used == 2) {
                b->m_c += dt;
                b->m_14 += b->m_18;
                if (b->m_14 > b->m_10)
                    b->m_14 -= b->m_10;
                b->m_18 = (u32)(((float)b->m_c / (float)b->m_8) * (float)b->m_10);
                if (b->m_18 > b->m_10)
                    b->m_18 = b->m_10;
            } else if (b->m_used == 3) {
                b->m_18 = b->m_8;
                b->m_14 += b->m_8;
                if (b->m_14 > b->m_10)
                    b->m_14 -= b->m_10;
            }
            n++;
        }
    }
    HandleA4B3310* a = m_a;
    for (n = 0; n < m_aCount; a++) {
        if (a->m_used) {
            if (a->m_used == 1)
                a->m_c += 1;
            else if (a->m_used == 2)
                a->m_c += dt;
            if (a->m_c < a->m_8) {
                if (a->m_10 & 2)
                    a->m_10 = 0;
            } else {
                a->m_10 = 1;
                a->m_c -= a->m_8;
            }
            n++;
        }
    }
}
