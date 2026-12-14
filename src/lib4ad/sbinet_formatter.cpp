#include "lib4ad/sbinet_message.hh"

#if defined(_MSC_VER)
extern "C" {
__declspec(dllimport) u32 __stdcall htonl(u32 v);
__declspec(dllimport) u32 __stdcall ntohl(u32 v);
__declspec(dllimport) u16 __stdcall htons(u16 v);
__declspec(dllimport) u16 __stdcall ntohs(u16 v);
}
#else
#include <arpa/inet.h>
#endif

u32 strlcpy(char* dst, const char* src, u32 siz);

namespace sbi {
namespace net {
class Library {
public:
    static unsigned short NetToHost(unsigned short v);
    static unsigned int NetToHost(unsigned int v);
    static unsigned short HostToNet(unsigned short v);
    static unsigned int HostToNet(unsigned int v);
};
} // namespace net
} // namespace sbi

// FUNCTION: PMR 0x004AEED0 sym=?NetToHost@Library@net@sbi@@SAGG@Z
unsigned short sbi::net::Library::NetToHost(unsigned short v)
{
    return htons(v);
}

// FUNCTION: PMR 0x004AEEE0 sym=?NetToHost@Library@net@sbi@@SAII@Z
unsigned int sbi::net::Library::NetToHost(unsigned int v)
{
    return ntohl(v);
}

// FUNCTION: PMR 0x004AEEF0 sym=?HostToNet@Library@net@sbi@@SAGG@Z
unsigned short sbi::net::Library::HostToNet(unsigned short v)
{
    return ntohs(v);
}

// FUNCTION: PMR 0x004AEF00 sym=?HostToNet@Library@net@sbi@@SAII@Z
unsigned int sbi::net::Library::HostToNet(unsigned int v)
{
    return htonl(v);
}

// FUNCTION: PMR 0x004AEF10 sym=?Read@MessageFormatter@impl@net@sbi@@UAEXPAVMessageReader@34@AAC@Z
void sbi::net::impl::MessageFormatter::Read(sbi::net::MessageReader* r, signed char& v)
{
    r->Read((char*)&v, 1);
}

// FUNCTION: PMR 0x004AEF30 sym=?Read@MessageFormatter@impl@net@sbi@@UAEXPAVMessageReader@34@AAE@Z
void sbi::net::impl::MessageFormatter::Read(sbi::net::MessageReader* r, unsigned char& v)
{
    r->Read((char*)&v, 1);
}

// FUNCTION: PMR 0x004AEF50 sym=?Read@MessageFormatter@impl@net@sbi@@UAEXPAVMessageReader@34@AAF@Z
void sbi::net::impl::MessageFormatter::Read(sbi::net::MessageReader* r, short& v)
{
    r->Read((char*)&v, 2);
    v = htons(v);
}

// FUNCTION: PMR 0x004AEF80 sym=?Read@MessageFormatter@impl@net@sbi@@UAEXPAVMessageReader@34@AAG@Z
void sbi::net::impl::MessageFormatter::Read(sbi::net::MessageReader* r, unsigned short& v)
{
    r->Read((char*)&v, 2);
    v = htons(v);
}

// FUNCTION: PMR 0x004AEFB0 sym=?Read@MessageFormatter@impl@net@sbi@@UAEXPAVMessageReader@34@AAH@Z
void sbi::net::impl::MessageFormatter::Read(sbi::net::MessageReader* r, int& v)
{
    r->Read((char*)&v, 4);
    v = ntohl(v);
}

// FUNCTION: PMR 0x004AEFD0 sym=?Read@MessageFormatter@impl@net@sbi@@UAEXPAVMessageReader@34@AAI@Z
void sbi::net::impl::MessageFormatter::Read(sbi::net::MessageReader* r, unsigned int& v)
{
    r->Read((char*)&v, 4);
    v = ntohl(v);
}

// FUNCTION: PMR 0x004AEFF0
void sbi::net::impl::MessageFormatter::Read(sbi::net::MessageReader* r, float& v)
{
    r->Read((char*)&v, 4);
}

// FUNCTION: PMR 0x004AF010
void sbi::net::impl::MessageFormatter::Read(sbi::net::MessageReader* r, char* s, unsigned int size)
{
    for (int ok = r->Read(s, 1); ok; ok = r->Read(s, 1)) {
        if (*s++ == 0)
            break;
    }
}

// FUNCTION: PMR 0x004AF050 sym=?Write@MessageFormatter@impl@net@sbi@@UAEXCAAPAD@Z
void sbi::net::impl::MessageFormatter::Write(signed char v, char*& p)
{
    *p = v;
    p += 1;
}

// FUNCTION: PMR 0x004AF070 sym=?Write@MessageFormatter@impl@net@sbi@@UAEXEAAPAD@Z
void sbi::net::impl::MessageFormatter::Write(unsigned char v, char*& p)
{
    *p = v;
    p += 1;
}

// FUNCTION: PMR 0x004AF090 sym=?Write@MessageFormatter@impl@net@sbi@@UAEXFAAPAD@Z
void sbi::net::impl::MessageFormatter::Write(short v, char*& p)
{
    *(short*)p = Library::HostToNet((unsigned short)v);
    p += 2;
}

// FUNCTION: PMR 0x004AF0B0 sym=?Write@MessageFormatter@impl@net@sbi@@UAEXGAAPAD@Z
void sbi::net::impl::MessageFormatter::Write(unsigned short v, char*& p)
{
    *(unsigned short*)p = Library::HostToNet(v);
    p += 2;
}

// FUNCTION: PMR 0x004AF0D0 sym=?Write@MessageFormatter@impl@net@sbi@@UAEXHAAPAD@Z
void sbi::net::impl::MessageFormatter::Write(int v, char*& p)
{
    *(int*)p = Library::HostToNet((unsigned int)v);
    p += 4;
}

// FUNCTION: PMR 0x004AF0F0 sym=?Write@MessageFormatter@impl@net@sbi@@UAEXIAAPAD@Z
void sbi::net::impl::MessageFormatter::Write(unsigned int v, char*& p)
{
    *(unsigned int*)p = Library::HostToNet(v);
    p += 4;
}

// FUNCTION: PMR 0x004AF110
void sbi::net::impl::MessageFormatter::Write(float v, char*& p)
{
    *(float*)p = v;
    p += 4;
}

// FUNCTION: PMR 0x004AF130
void sbi::net::impl::MessageFormatter::Write(const char* s, char*& p, char* const& end)
{
#if defined(_MSC_VER) && !defined(__clang__)
    p += strlcpy(p, s, end - p) + 1;
#else
    p += strlcpy(p, s, (u32)(end - p)) + 1;
#endif
}
