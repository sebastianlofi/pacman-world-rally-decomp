#include "pmr/types.h"

// FUNCTION: PMR 0x0047DAB0 // PSP: strlcpy
size_t strlcpy(char* dst, const char* src, u32 siz)
{
    char* d = dst;
    const char* s = src;
    u32 n = siz;
    if (n != 0)
    {
        while (--n != 0)
        {
            if ((*d++ = *s++) == '\0')
                break;
        }
    }
    if (n == 0)
    {
        if (siz != 0)
            *d = '\0';
        while (*s++)
            ;
    }
    return s - src - 1;
}
