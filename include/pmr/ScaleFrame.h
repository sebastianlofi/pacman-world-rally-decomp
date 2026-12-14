#ifndef PMR_SCALEFRAME_H
#define PMR_SCALEFRAME_H
#include "pmr/types.h"

class Vector;
struct ScaleFrame
{
    float x, y, z, w;
    float m_rateX;
    float m_rateY;
    float m_rateZ;
    float m_time;
    u16 m_key;
    u8 pad22[2];
    u8 m_dirty;
    u8 m_ended;
    u8 pad26[0x30 - 0x26];
    Vector& Value() { return *(Vector*)this; }
};

#endif
