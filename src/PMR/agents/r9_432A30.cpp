#include "pmr/types.h"
#include "pmr/Matrix.h"
#include "pmr/ThingManager_Process.h"
#include "pmr/ViewSize.h"
#include "pmr/VSlots.h"

struct S432A30_Spawn
{
    int m_0;
    __w64 int m_4;
    u8 pad8[0x10 - 2 * sizeof(void*)];
    __w64 int m_type;
    Vector m_pos;
    Quaternion_Base m_rot;
    Quaternion_Base m_40;
    u8 pad50[PMR_KARTSPAWN_PLAYER - 0x50];
    __w64 int m_58;
    u8 m_5c;
};
struct S432A30_Kind { __w64 int m_0; u8 m_4; };
struct S432A30_Created { u8 pad[PMR_THING_D0]; int m_d0; };
#if defined(_MSC_VER)
typedef Vector S432A30_Pos;
#else
struct S432A30_Pos { float x, y, z, w; operator Vector() const { Vector v; v.x = x; v.y = y; v.z = z; v.w = w; return v; } };
#endif
struct S432A30_Obj
{
    int m_0;
    u8 pad4[4];
    S432A30_Created* m_8;
    u8 padc[PMR_TILE(0x20) - 8 - sizeof(void*)];
    S432A30_Pos m_20;
    float m_30, m_34, m_38;
    u8 pad3c[PMR_BWCAR(0x40) - PMR_TILE(0x3C)];
    S432A30_Kind* m_40;
};
#if !defined(_MSC_VER)
static_assert(__builtin_offsetof(S432A30_Spawn, m_type) == PMR_KARTSPAWN_SCRIPT && __builtin_offsetof(S432A30_Spawn, m_58) == PMR_KARTSPAWN_PLAYER
              && __builtin_offsetof(S432A30_Spawn, m_5c) == PMR_KARTSPAWN_PASSIVE && __builtin_offsetof(S432A30_Spawn, m_4) == sizeof(void*)
              && __builtin_offsetof(S432A30_Obj, m_30) == PMR_TILE(0x30) && __builtin_offsetof(S432A30_Obj, m_40) == PMR_BWCAR(0x40),
              "kart spawn record / WGX_Tile_BW_Car (pmr/ViewSize.h)");
#endif
class C432A30
{
public:
    u8 pad0[PMR_TILES_THINGMANAGER];
    ThingManager_Process* m_28;
    S432A30_Created* Spawn(S432A30_Obj* o);
};

// FUNCTION: PMR 0x00432A30
S432A30_Created* C432A30::Spawn(S432A30_Obj* o)
{
    S432A30_Created* c = o->m_8;
    if (c == 0 && o->m_40->m_4 == 4)
    {
        S432A30_Spawn s;
        s.m_pos = o->m_20;
        s.m_pos.y += 10.0f;
        s.m_58 = 0;
        s.m_type = o->m_40->m_0;
        s.m_40.Identity();
        s.m_5c = 0;
        s.m_0 = 0;
        s.m_4 = 0;
        Matrix m;
        m(o->m_34, o->m_30, o->m_38);
        s.m_rot = m;
        c = (S432A30_Created*)m_28->CreateThing(0, 0x18721B16, &s);
        if (c)
        {
            o->m_8 = c;
            c->m_d0 = o->m_0;
        }
    }
    return c;
}
