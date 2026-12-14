#include "pmr/types.h"
#define PMR_MEMORY_MANAGER
#include "pmr/Memory.h"
#include <stdio.h>

extern "C" void* __cdecl malloc(size_t size);
extern "C" void __cdecl free(void* p);
extern "C" __declspec(dllimport) void* __stdcall CreateMutexA(void* attr, int owner, const char* name);
extern "C" __declspec(dllimport) u32 __stdcall WaitForSingleObject(void* h, u32 ms);
extern "C" __declspec(dllimport) int __stdcall ReleaseMutex(void* h);
__w64 unsigned int* AlignAndTag(__w64 unsigned int base, u32 align);

namespace sbi {

struct MemoryBlock
{
    size_t m_size;
    MemoryBlock* m_prev;
    MemoryBlock* m_next;
};

class MemoryBlockList
{
public:
    MemoryBlock* m_freeTail;
    MemoryBlock* m_freeHead;
    MemoryBlock* m_usedHead;
    MemoryBlock* m_usedTail;
    u8* m_base;
    u8* m_end;
    void* SysAllocate(u32 size);
    void SysDeallocate(void* p) { free(p); }
    void* Allocate(u32 size);
    void Deallocate(void* p);
};

class Memory::Manager
{
public:
    __w64 unsigned int m_0;
    __w64 unsigned int m_sysBlocks;
    __w64 unsigned int m_8;
    MemoryBlockList m_blocks;
    void* (MemoryBlockList::*m_allocate)(u32 size);
    void (MemoryBlockList::*m_deallocate)(void* p);

    void Release();
    bool Deallocate(const void* p);
    void PrintDetails() const;
    void Reset(bool keep);
    void* Allocate(u32 size, const char* file, u32 line, u32 heap, u32 align);
    void Init(u8* base, u32 size, bool managed);
};

} // namespace sbi

// GLOBAL: PMR 0x0080D940
void* g_memoryMutex;                    // "sbi::MemoryManager"
// GLOBAL: PMR 0x0080D944
sbi::Memory::Manager* g_heapByType[5];
// GLOBAL: PMR 0x0080D958
sbi::Memory::Manager g_heaps[5];
// GLOBAL: PMR 0x0080DA34
bool sbi::Memory::gInit;

// FUNCTION: PMR 0x00478D50
void* sbi::MemoryBlockList::SysAllocate(u32 size)
{
    return malloc(size);
}

// FUNCTION: PMR 0x00478D60
__w64 unsigned int* AlignAndTag(__w64 unsigned int base, u32 align)
{
#if defined(_MSC_VER)
    __w64 unsigned int p = base + align + 3;
#else
    __w64 unsigned int p = base + align + sizeof(__w64 unsigned int) - 1;
#endif
    __w64 unsigned int* r = (__w64 unsigned int*)(p - p % align);
    r[-1] = base;
    return r;
}

// FUNCTION: PMR 0x00478D80 // PSP: sbi::Memory::Manager::Release()
void sbi::Memory::Manager::Release()
{
    m_0 = 0;
    m_sysBlocks = 0;
    m_8 = 0;
    m_blocks.m_freeTail = 0;
    m_blocks.m_freeHead = 0;
    m_blocks.m_usedHead = 0;
    m_blocks.m_usedTail = 0;
    m_blocks.m_base = 0;
    m_blocks.m_end = 0;
    m_allocate = 0;
    m_deallocate = 0;
}

// FUNCTION: PMR 0x00478DB0 // PSP: sbi::Memory::Manager::Deallocate(const void*, sbi::Memory::Type)
bool sbi::Memory::Manager::Deallocate(const void* p)
{
    if (p != 0)
    {
        MemoryBlockList* b = &m_blocks;
        if ((u8*)p < b->m_base)
            return false;
        if ((u8*)p >= b->m_end)
            return false;
        (b->*m_deallocate)(((void**)p)[-1]);
    }
    return true;
}

// FUNCTION: PMR 0x00478DE0 // PSP: sbi::Memory::Manager::PrintDetails() const
void sbi::Memory::Manager::PrintDetails() const
{
    printf("You must #define TRACK_MEMORY in PlatformGlobals.h\n");
}

// FUNCTION: PMR 0x00478DF0
void* sbi::MemoryBlockList::Allocate(u32 size)
{
#if defined(_MSC_VER)
    size = (size + 3) / 4 * 4;
#else
    size = (size + (u32)sizeof(void*) - 1) / (u32)sizeof(void*) * (u32)sizeof(void*);
#endif
    sbi::MemoryBlock* b;
    for (b = m_freeTail; b; b = b->m_next) {
        if (b->m_size >= size)
            break;
    }
    if (!b)
        return 0;
    if (b->m_size > size + sizeof(sbi::MemoryBlock)) {
        sbi::MemoryBlock* rest = (sbi::MemoryBlock*)((u8*)b + size + sizeof(sbi::MemoryBlock));
        rest->m_size = b->m_size - size - sizeof(sbi::MemoryBlock);
        rest->m_prev = b->m_prev;
        rest->m_next = b->m_next;
        if (rest->m_prev)
            rest->m_prev->m_next = rest;
        else
            m_freeTail = rest;
        if (rest->m_next)
            rest->m_next->m_prev = rest;
        else
            m_freeHead = rest;
        b->m_size = size;
    } else {
        if (b->m_prev)
            b->m_prev->m_next = b->m_next;
        else
            m_freeTail = b->m_next;
        if (b->m_next)
            b->m_next->m_prev = b->m_prev;
        else
            m_freeHead = b->m_prev;
    }
    if (m_usedTail)
        m_usedTail->m_next = b;
    else
        m_usedHead = b;
    b->m_prev = m_usedTail;
    b->m_next = 0;
    m_usedTail = b;
    return b + 1;
}

// FUNCTION: PMR 0x00478EB0
void sbi::MemoryBlockList::Deallocate(void* p)
{
#if defined(_MSC_VER)
    sbi::MemoryBlock* b = (sbi::MemoryBlock*)((u8*)p - 12);
#else
    sbi::MemoryBlock* b = (sbi::MemoryBlock*)((u8*)p - sizeof(sbi::MemoryBlock));
#endif
    if (b->m_prev)
        b->m_prev->m_next = b->m_next;
    else
        m_usedHead = b->m_next;
    if (b->m_next)
        b->m_next->m_prev = b->m_prev;
    else
        m_usedTail = b->m_prev;

    size_t size = b->m_size;
    sbi::MemoryBlock* end = (sbi::MemoryBlock*)((u8*)p + size);
    sbi::MemoryBlock* above = 0;
    sbi::MemoryBlock* cur;
    for (cur = m_freeHead; cur > b; cur = cur->m_prev)
    {
        if (end == cur)
            break;
        above = cur;
    }
    if (end == cur)
    {
#if defined(_MSC_VER)
        b->m_size = cur->m_size + 12 + size;
#else
        b->m_size = cur->m_size + sizeof(sbi::MemoryBlock) + size;
#endif
        b->m_prev = cur->m_prev;
        b->m_next = cur->m_next;
        if (b->m_next)
            b->m_next->m_prev = b;
        else
            m_freeHead = b;
    }
    else if (above)
    {
        b->m_prev = above->m_prev;
        b->m_next = above;
        above->m_prev = b;
    }
    else if (m_freeHead)
    {
        b->m_prev = m_freeHead;
        b->m_next = 0;
        m_freeHead = b;
    }
    else
    {
        m_freeTail = b;
        m_freeHead = b;
        b->m_prev = 0;
        b->m_next = 0;
        return;
    }

    if (b->m_prev)
    {
#if defined(_MSC_VER)
        if ((u8*)b->m_prev + b->m_prev->m_size + 12 == (u8*)b)
#else
        if ((u8*)b->m_prev + b->m_prev->m_size + sizeof(sbi::MemoryBlock) == (u8*)b)
#endif
        {
#if defined(_MSC_VER)
            b->m_prev->m_size += b->m_size + 12;
#else
            b->m_prev->m_size += b->m_size + sizeof(sbi::MemoryBlock);
#endif
            b->m_prev->m_next = b->m_next;
            if (b->m_next)
                b->m_next->m_prev = b->m_prev;
            else
                m_freeHead = b->m_prev;
        }
        else
            b->m_prev->m_next = b;
    }
    else
        m_freeTail = b;
}

// FUNCTION: PMR 0x00478FB0 // PSP: sbi::Memory::Manager::Reset(bool)
void sbi::Memory::Manager::Reset(bool keep)
{
    if (!keep && m_allocate == &sbi::MemoryBlockList::SysAllocate)
    {
        while (m_sysBlocks)
            Deallocate((void*)m_sysBlocks);
    }
    sbi::MemoryBlock* b = (sbi::MemoryBlock*)m_blocks.m_base;
#if defined(_MSC_VER) && !defined(__clang__)
    int words = ((__w64 unsigned int)m_blocks.m_end - (__w64 unsigned int)b) / 4;
#else
    int words = (int)(((__w64 unsigned int)m_blocks.m_end - (__w64 unsigned int)b) / 4);
#endif
    m_0 = 0;
    m_sysBlocks = 0;
    m_8 = 0;
#if defined(_MSC_VER)
    b->m_size = words * 4 - 12;
#else
    b->m_size = words * 4 - sizeof(sbi::MemoryBlock);
#endif
    b->m_prev = 0;
    b->m_next = 0;
    m_blocks.m_usedHead = 0;
    m_blocks.m_usedTail = 0;
    m_blocks.m_freeTail = b;
    m_blocks.m_freeHead = b;
}

// FUNCTION: PMR 0x00479020 // PSP: sbi::Memory::Manager::Allocate(unsigned int, const char*, unsigned int, unsigned int, sbi::Memory::Type)
void* sbi::Memory::Manager::Allocate(u32 size, const char* file, u32 line, u32 heap, u32 align)
{
    if (!size)
        return 0;
#if defined(_MSC_VER)
    void* p = (m_blocks.*m_allocate)(((size + 3) & ~3) + align + 4);
#else
    void* p = (m_blocks.*m_allocate)(((size + 3) & ~3) + align + (u32)sizeof(__w64 unsigned int));
#endif
    if (!p)
    {
        PrintDetails();
        return 0;
    }
    return AlignAndTag((__w64 unsigned int)p, align);
}

// FUNCTION: PMR 0x00479070 // PSP: sbi::Memory::Manager::Init(unsigned int, void*, unsigned int, unsigned int, bool)
void sbi::Memory::Manager::Init(u8* base, u32 size, bool managed)
{
    m_blocks.m_base = base;
    m_0 = 0;
    m_sysBlocks = 0;
    m_8 = 0;
    m_blocks.m_end = base + size;
    if (managed)
    {
        Reset(true);
        m_allocate = &sbi::MemoryBlockList::Allocate;
        m_deallocate = &sbi::MemoryBlockList::Deallocate;
    }
    else
    {
        m_allocate = &sbi::MemoryBlockList::SysAllocate;
        m_deallocate = &sbi::MemoryBlockList::SysDeallocate;
    }
}

// FUNCTION: PMR 0x004790C0 // PSP: sbi::Memory::Init_()
void sbi::Memory::Init_()
{
    g_memoryMutex = CreateMutexA(0, 0, "sbi::MemoryManager");
    WaitForSingleObject(g_memoryMutex, 0xFFFFFFFF);
    if (!sbi::Memory::gInit)
    {
        sbi::Memory::Manager** slot = g_heapByType;
        sbi::Memory::Manager* heap = g_heaps;
        for (int n = 5; n != 0; n--)
        {
            heap->Init((u8*)0xFFFFFFFF, 0, false);
            *slot = heap;
            heap++;
            slot++;
        }
        g_heaps[0].Init(0, 0xFFFFFFFF, false);
#if !defined(_MSC_VER)
        g_heaps[0].m_blocks.m_end = (u8*)~(__w64 unsigned int)0;
#endif
        g_heapByType[1] = &g_heaps[0];
        sbi::Memory::gInit = true;
    }
    ReleaseMutex(g_memoryMutex);
}

#if !defined(_MSC_VER)
extern "C" void C45A9D0_Fill(u32 v, void* p, u32 size) { sbi::Memory::InitHeap((sbi::Memory::Heap)v, p, size); }
#endif
// FUNCTION: PMR 0x00479150 // PSP: sbi::Memory::InitHeap(sbi::Memory::Heap, unsigned int, void*, unsigned int, unsigned int, bool)
void sbi::Memory::InitHeap(Heap heap, void* base, unsigned int size)
{
    if (!sbi::Memory::gInit)
        sbi::Memory::Init_();
    WaitForSingleObject(g_memoryMutex, 0xFFFFFFFF);
    sbi::Memory::Manager* m = &g_heaps[heap];
    m->Init((u8*)base, size, true);
    g_heapByType[heap] = m;
    ReleaseMutex(g_memoryMutex);
}

// FUNCTION: PMR 0x004791B0 // PSP: sbi::Memory::ResetHeap(sbi::Memory::Heap)
void sbi::Memory::ResetHeap(Heap heap)
{
    if (!sbi::Memory::gInit)
        sbi::Memory::Init_();
    WaitForSingleObject(g_memoryMutex, 0xFFFFFFFF);
    g_heaps[heap].Reset(false);
    ReleaseMutex(g_memoryMutex);
}

// FUNCTION: PMR 0x00479200 // PSP: sbi::Memory::ReleaseHeap(sbi::Memory::Heap)
void sbi::Memory::ReleaseHeap(Heap heap)
{
    if (!sbi::Memory::gInit)
        sbi::Memory::Init_();
    WaitForSingleObject(g_memoryMutex, 0xFFFFFFFF);
    g_heaps[heap].Release();
    ReleaseMutex(g_memoryMutex);
}

// FUNCTION: PMR 0x00479250 // PSP: sbi::Memory::Allocate(unsigned int, const char*, unsigned int, unsigned int, sbi::Memory::Type)
void* sbi::Memory::Allocate(unsigned int size, const char* file, unsigned int line, unsigned int align)
{
    if (!sbi::Memory::gInit)
        sbi::Memory::Init_();
    WaitForSingleObject(g_memoryMutex, 0xFFFFFFFF);
    void* p = g_heaps[0].Allocate(size, file, line, 0, align);
    ReleaseMutex(g_memoryMutex);
    return p;
}

// FUNCTION: PMR 0x004792A0 // PSP: sbi::Memory::CustomAllocate(unsigned int, const char*, unsigned int, int, sbi::Memory::Type)
void* sbi::Memory::CustomAllocate(unsigned int size, const char* file, unsigned int line, int heap, unsigned int align)
{
    if (!sbi::Memory::gInit)
        sbi::Memory::Init_();
    WaitForSingleObject(g_memoryMutex, 0xFFFFFFFF);
    void* p = g_heapByType[heap]->Allocate(size, file, line, heap, align);
    ReleaseMutex(g_memoryMutex);
    return p;
}

// FUNCTION: PMR 0x00479300 // PSP: sbi::Memory::Deallocate(void*, sbi::Memory::Type)
void sbi::Memory::Deallocate(void* p)
{
    if (!sbi::Memory::gInit)
        sbi::Memory::Init_();
    WaitForSingleObject(g_memoryMutex, 0xFFFFFFFF);
    sbi::Memory::Manager** h = &g_heapByType[4];
    do
    {
        if ((*h)->Deallocate(p))
            break;
    } while (h-- != &g_heapByType[0]);
    ReleaseMutex(g_memoryMutex);
}

// FUNCTION: PMR 0x00479350 // PSP: sbi::Memory::PrintDetails(sbi::Memory::Heap)
void sbi::Memory::PrintDetails(Heap heap)
{
    if (!sbi::Memory::gInit)
        sbi::Memory::Init_();
    WaitForSingleObject(g_memoryMutex, 0xFFFFFFFF);
    g_heaps[heap].PrintDetails();
    ReleaseMutex(g_memoryMutex);
}

// FUNCTION: PMR 0x004793A0 sym=??2@YAPAXI@Z // PSP: operator new(unsigned int)
void* operator new(size_t size)
{
    return sbi::Memory::Allocate((unsigned int)size, 0, 0, 0x20);
}

// FUNCTION: PMR 0x004793C0 sym=??2@YAPAXIPBDH@Z // PSP: operator new[](unsigned int)
void* operator new(size_t size, const char* file, int line)
{
    return sbi::Memory::Allocate((unsigned int)size, file, line, 0x20);
}

// FUNCTION: PMR 0x004793E0 // PSP: operator new(unsigned int, const char*, unsigned int, sbi::Memory::Heap)
void* operator new(size_t size, const char* file, unsigned int line, sbi::Memory::Heap heap)
{
    return sbi::Memory::CustomAllocate((unsigned int)size, file, line, heap, 0x20);
}

// FUNCTION: PMR 0x00479400 sym=??3@YAXPAX@Z // PSP: operator delete(void*)
void operator delete(void* p)
{
    sbi::Memory::Deallocate(p);
}

inline void operator delete[](void* p) throw()
{
    sbi::Memory::Deallocate(p);
}

// FUNCTION: PMR 0x00479410 sym=??3@YAXPAXPBDH@Z
void operator delete(void* p, const char* file, int line)
{
    sbi::Memory::Deallocate(p);
}
