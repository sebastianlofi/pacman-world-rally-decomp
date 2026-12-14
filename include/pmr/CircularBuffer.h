#ifndef PMR_CIRCULARBUFFER_H
#define PMR_CIRCULARBUFFER_H

#include "pmr/types.h"

namespace sbi {

template <class T> void CircularBufferCopy(T* first, T* last, const T* src)
{
    for (; first != last; first++, src++)
        *first = *src;
}

template <class T, int N> class CircularBuffer
{
public:
    CircularBuffer() { m_data = m_buf; m_tail = m_buf; m_head = m_buf; m_capacity = N + 1; }
    u32 Count()
    {
        if (!m_data)
            return 0;
        int n = (int)(m_tail - m_head);
        if (n >= 0)
            return n;
        return m_capacity + n;
    }
    T* At(int i)
    {
        if (!m_data)
            return 0;
        if (i < 0)
            i += m_capacity;
        return m_data + (u32)((m_head - m_data) + i) % (u32)m_capacity;
    }
    // The end of the readable run that starts at the head.
    T* ReadEnd()
    {
        if (!m_data)
            return 0;
        T* p = m_tail;
        if (p < m_head)
            p = m_data + m_capacity;
        return p;
    }
    // The end of the writable run that starts at the tail.
    T* WriteEnd()
    {
        if (!m_data)
            return 0;
        T* p = At(m_capacity - 1);
        if (p < m_tail)
            p = m_data + m_capacity;
        return p;
    }
    void SkipRead(int n)
    {
        if (m_data)
            m_head = At(n);
    }
    void SkipWrite(int n)
    {
        if (m_data)
            m_tail = At(Count() + n);
    }
    u32 Read(T* out, u32 n);
    u32 Write(const T* in, u32 n);

    T* m_data;
    int m_capacity;
    T* m_head;
    T* m_tail;
    T m_buf[N + 1];
};

template <class T, int N> u32 CircularBuffer<T, N>::Read(T* out, u32 n)
{
    if (!m_data)
        return 0;
    u32 done = 0;
    while (done < n)
    {
        T* head = m_head;
        if (head == ReadEnd())
            break;
        u32 k = (u32)(ReadEnd() - head);
        if (k > n - done)
            k = n - done;
        CircularBufferCopy(out + done, out + done + k, m_head);
        SkipRead(k);
        done += k;
    }
    return done;
}

template <class T, int N> u32 CircularBuffer<T, N>::Write(const T* in, u32 n)
{
    if (!m_data)
        return 0;
    u32 done = 0;
    while (done < n)
    {
        T* tail = m_tail;
        if (tail == WriteEnd())
            break;
        u32 k = (u32)(WriteEnd() - tail);
        if (k > n - done)
            k = n - done;
        CircularBufferCopy(tail, tail + k, in + done);
        SkipWrite(k);
        done += k;
    }
    return done;
}

}

#endif
