#include "pmr/types.h"

// FUNCTION: PMR 0x0047DF80 // PSP: UTF8ToANSI(char*, const char*)
int UTF8ToANSI(char* out, const char* in)
{
    int n = 0;
    while (*in)
    {
        n++;
        u8 c = *in;
        if (!(c & 0x80))
        {
            *out++ = c;
            in++;
        }
        else
        {
            *out++ = 0x7F;
            in++;
            if (c > 0xC1)
            {
                if (c <= 0xDF)
                {
                    if (in[0] & 0x80)
                        in++;
                }
                else if (c <= 0xEF)
                {
                    if ((in[0] & 0x80) && (in[1] & 0x80))
                        in += 2;
                }
                else if (c <= 0xF4)
                {
                    if ((in[0] & 0x80) && (in[1] & 0x80) && (in[2] & 0x80))
                        in += 3;
                }
            }
        }
    }
    *out = 0;
    return n;
}
