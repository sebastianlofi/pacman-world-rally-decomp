#include "pmr/types.h"
#include "pmr/Singleton.h"

#if defined(_MSC_VER)
struct Vector_Base { float x, y, z, w; void Set(const Vector_Base* v); };
#else
struct alignas(16) Vector_Base { float x, y, z, w; void Set(const Vector_Base* v); };
#endif
struct Entry4A9C20 { Vector_Base m_0; Vector_Base m_10; int m_20; int m_24; int m_28; u8 pad[4]; };
namespace CollisionLib { struct CollisionPair; struct CollisionTriPair; }
extern CollisionLib::CollisionPair* m_pCollisionPairCache;
extern int m_iMaxCollisionPairs;
extern CollisionLib::CollisionTriPair* m_pCollisionTriPairCache;
extern int m_iMaxCollisionTriPairs;
// FUNCTION: PMR 0x004A9C20
bool Find4A9C20(int a, int b, Vector_Base* p, Vector_Base* q)
{
    for (u32 i = 0; i < ((u32&)m_iMaxCollisionTriPairs); i++) {
        if (a == ((Entry4A9C20*&)m_pCollisionTriPairCache)[i].m_24 && b == ((Entry4A9C20*&)m_pCollisionTriPairCache)[i].m_20) {
            p->Set(&((Entry4A9C20*&)m_pCollisionTriPairCache)[i].m_0);
            q->Set(&((Entry4A9C20*&)m_pCollisionTriPairCache)[i].m_10);
            ((Entry4A9C20*&)m_pCollisionTriPairCache)[i].m_28 = 0;
            return true;
        }
    }
    return false;
}
