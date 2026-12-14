#if !defined(__LP64__) && !defined(_WIN64)
// FUNCTION: PMR 0x004F36F0 // PSP: UpdatePointers(unsigned int*, unsigned int, void*)
void UpdatePointers(unsigned int* offsets, unsigned int count, void* base)
{
    for (unsigned int i = 0; i < count; i++) {
        unsigned int* p = (unsigned int*)((char*)base + offsets[i]);
        *p += (unsigned int)base;
    }
}
#endif
