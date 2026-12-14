#ifndef LIB4AD_SBINET_MESSAGE_HH
#define LIB4AD_SBINET_MESSAGE_HH

#include "lib4ad/sbinet.hh"
#include "pmr/MessageFormatter.h"
#include <string.h>

class sbi::net::MessageReader {
public:
    virtual ~MessageReader() {}
    virtual unsigned int Read(char* dst, unsigned int n) = 0;
};

namespace sbi {
namespace net {
namespace impl {
class MessageReader : public sbi::net::MessageReader {
public:
    MessageReader(u8* buf) : m_cur(buf) {}
    virtual ~MessageReader() {}
    virtual unsigned int Read(char* dst, unsigned int n)
    {
        memcpy(dst, m_cur, n);
        m_cur += n;
        return n;
    }
    u8* m_cur;
};

class MessageFormatter : public sbi::net::MessageFormatter {
public:
    MessageFormatter();
    virtual ~MessageFormatter() {}
#if defined(_MSC_VER)
    virtual void Read(sbi::net::MessageReader* r, signed char& v);
    virtual void Read(sbi::net::MessageReader* r, unsigned char& v);
    virtual void Read(sbi::net::MessageReader* r, short& v);
    virtual void Read(sbi::net::MessageReader* r, unsigned short& v);
    virtual void Read(sbi::net::MessageReader* r, int& v);
    virtual void Read(sbi::net::MessageReader* r, unsigned int& v);
    virtual void Read(sbi::net::MessageReader* r, float& v);
    virtual void Read(sbi::net::MessageReader* r, char* s, unsigned int size);
    virtual void Write(signed char v, char*& p);
    virtual void Write(unsigned char v, char*& p);
    virtual void Write(short v, char*& p);
    virtual void Write(unsigned short v, char*& p);
    virtual void Write(int v, char*& p);
    virtual void Write(unsigned int v, char*& p);
    virtual void Write(float v, char*& p);
    virtual void Write(const char* s, char*& p, char* const& end);
#else
    virtual void Read(sbi::net::MessageReader* r, char* s, unsigned int size);
    virtual void Read(sbi::net::MessageReader* r, float& v);
    virtual void Read(sbi::net::MessageReader* r, unsigned int& v);
    virtual void Read(sbi::net::MessageReader* r, int& v);
    virtual void Read(sbi::net::MessageReader* r, unsigned short& v);
    virtual void Read(sbi::net::MessageReader* r, short& v);
    virtual void Read(sbi::net::MessageReader* r, unsigned char& v);
    virtual void Read(sbi::net::MessageReader* r, signed char& v);
    virtual void Write(const char* s, char*& p, char* const& end);
    virtual void Write(float v, char*& p);
    virtual void Write(unsigned int v, char*& p);
    virtual void Write(int v, char*& p);
    virtual void Write(unsigned short v, char*& p);
    virtual void Write(short v, char*& p);
    virtual void Write(unsigned char v, char*& p);
    virtual void Write(signed char v, char*& p);
#endif
};
} // namespace impl
} // namespace net
} // namespace sbi

#endif
