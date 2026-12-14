#ifndef PMR_OSHAPEHOLDERS_H
#define PMR_OSHAPEHOLDERS_H

#include "pmr/types.h"

namespace CollisionLib { class OBox; }
struct OConvexHull;
class ConvexHull;

class OBoxHolder
{
public:
    CollisionLib::OBox* m_items;
    u32 m_count;
    OBoxHolder();
    ~OBoxHolder();
    void Destroy();
    void Init();
    CollisionLib::OBox* Get();
    void Free(CollisionLib::OBox* box);
    bool Create(u32 count);
};

class OConvexHullHolder
{
public:
    OConvexHull* m_items;
    u32 m_count;
    OConvexHullHolder();
    ~OConvexHullHolder();
    void Destroy();
    void Init();
    OConvexHull* Get(ConvexHull* owner);
    void Release(OConvexHull* hull);
    bool Create(u32 count);
};

#endif
