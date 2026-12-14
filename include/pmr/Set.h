#ifndef PMR_SET_H
#define PMR_SET_H

#include "pmr/types.h"

template <class T> struct Set
{
    u32 m_bits;
    Set() : m_bits(0) {}
    explicit Set(u32 bits) : m_bits(bits) {}
    Set(const Set& o) : m_bits(o.m_bits) {}
    Set& operator=(const Set& o) { m_bits = o.m_bits; return *this; }
    void Insert(T v) { m_bits |= 1 << v; }
    void Erase(T v) { m_bits &= ~(1 << v); }
    bool Contains(T v) const { return (m_bits & (1 << v)) != 0; }
    int Count() const
    {
        int n = 0;
        for (u32 v = m_bits; v; v >>= 1)
            n += v & 1;
        return n;
    }
};

#endif
