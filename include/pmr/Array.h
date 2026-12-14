#ifndef PMR_ARRAY_H
#define PMR_ARRAY_H

#include "pmr/types.h"
#include "pmr/Memory.h"

void* __cdecl operator new(size_t size, const char* file, int line);

#ifndef PMR_ARRAYTEMPLATE_FILE
#define PMR_ARRAYTEMPLATE_FILE "..\\..\\Utilities/ArrayTemplate.h"
#endif

template <class T> class Array
{
public:
    Array()
    {
        m_capacity = 0;
        m_count = 0;
        m_grow = 0x20;
        m_data = 0;
        m_static = false;
    }
    virtual ~Array()
    {
        if (!m_static)
            operator delete[](m_data);
        m_data = 0;
        m_count = 0;
        m_capacity = 0;
    }
    virtual char Grow(u32 count, char exact);
    virtual void CleanUp(char all)
    {
        if (!m_static)
            operator delete[](m_data);
        m_data = 0;
        if (all) {
            m_count = 0;
            m_capacity = 0;
        }
    }
    void SetStaticBuffer(T* buffer, u32 capacity)
    {
        if (m_count != 0)
            CleanUp(true);
        if (!m_static)
            operator delete[](m_data);
        m_data = buffer;
        m_capacity = buffer ? capacity : 0;
        m_count = 0;
        m_static = true;
    }
    char FindItem(const T& item, u32& index) const
    {
        for (u32 i = 0; i < m_count; i++)
            if (item == m_data[i]) {
                index = i;
                return true;
            }
        return false;
    }
    int AddItem()
    {
        if (m_count == m_capacity && !Grow(0, 0))
            return -1;
        m_count++;
        return m_count - 1;
    }
    void Add(const T& item)
    {
        int i = AddItem();
        if (i != -1)
            m_data[i] = item;
    }
    void SetBuffer(T* buffer, u32 capacity)
    {
        if (!m_static)
            operator delete[](m_data);
        m_static = true;
        m_data = buffer;
        m_count = 0;
        m_capacity = buffer ? capacity : 0;
    }
    void SetBuffer2(T* buffer, u32 capacity)
    {
        if (!m_static)
            operator delete[](m_data);
        m_data = buffer;
        m_capacity = buffer ? capacity : 0;
        m_static = true;
        m_count = 0;
    }
    void RemoveAt(u32 index, char ordered);
    void Remove(const T& item, char ordered);
    bool Contains(const T& item);
    int AddUnique(const T& item);
    u32 m_capacity;
    int m_count;
    u32 m_grow;
    T* m_data;
    bool m_static;
};

template <class T> inline char Array<T>::Grow(u32 count, char exact)
{
    if (m_static)
        return false;
    if (exact)
        m_capacity = m_count;
    else if (count == 0)
        m_capacity += m_grow;
    else
        m_capacity += count;
    T* data = new (PMR_ARRAYTEMPLATE_FILE, 0xFB) T[m_capacity];
    if (m_data) {
        for (u32 i = 0; i < m_count; i++)
            data[i] = m_data[i];
        CleanUp(0);
    }
    m_data = data;
    return true;
}

template <class T> void Array<T>::RemoveAt(u32 index, char ordered)
{
    if (--m_count != 0 && !ordered) {
        m_data[index] = m_data[m_count];
        return;
    }
    for (; index < (u32)m_count; index++)
        m_data[index] = m_data[index + 1];
}

template <class T> void Array<T>::Remove(const T& item, char ordered)
{
    bool done = false;
    for (u32 i = 0; i < (u32)m_count; i++) {
        if (!done && m_data[i] == item) {
            RemoveAt(i, ordered);
            i--;
            done = true;
        }
    }
}

template <class T> bool Array<T>::Contains(const T& item)
{
    for (u32 i = 0; i < (u32)m_count; i++) {
        if (item == m_data[i])
            return true;
    }
    return false;
}

template <class T> int Array<T>::AddUnique(const T& item)
{
    for (u32 i = 0; i < (u32)m_count; i++)
        if (item == m_data[i])
            return i;
    if (m_count == (int)m_capacity && !Grow(0, 0))
        return -1;
    m_count++;
    u32 idx = m_count - 1;
    if (idx != (u32)-1)
        m_data[idx] = item;
    return idx;
}

template <class T, int N, int F> class ArrayStatic : public Array<T>
{
public:
    ArrayStatic() { this->SetStaticBuffer(m_buffer, N); }
    virtual char Grow(u32 count, char exact) { return false; }
    virtual void CleanUp(char all)
    {
        this->m_data = 0;
        if (all) {
            this->m_count = 0;
            this->m_capacity = 0;
        }
    }
    T m_buffer[N];
};

#endif
