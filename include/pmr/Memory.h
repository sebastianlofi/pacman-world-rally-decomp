#ifndef PMR_MEMORY_H
#define PMR_MEMORY_H

namespace sbi {

class Memory
{
public:
    enum Heap { };

    static void* Allocate(unsigned int size, const char* file, unsigned int line, unsigned int align);
    static void Deallocate(void* p);
    static void Init_();
    static void PrintDetails(Heap heap);
#if defined(PMR_MEMORY_MANAGER) || defined(PMR_MEMORY_HEAP_API)
    static void InitHeap(Heap heap, void* base, unsigned int size);
    static void ResetHeap(Heap heap);
    static void ReleaseHeap(Heap heap);
#endif
#if defined(PMR_MEMORY_MANAGER)
    static void* CustomAllocate(unsigned int size, const char* file, unsigned int line, int heap, unsigned int align);
    class Manager;
#endif

    static bool gInit;
};

} // namespace sbi

#if defined(PMR_MEMORY_MANAGER) || defined(PMR_MEMORY_HEAP_API)
void* operator new(size_t size, const char* file, unsigned int line, sbi::Memory::Heap heap);
#endif

void __cdecl operator delete[](void* p) throw();

#endif
