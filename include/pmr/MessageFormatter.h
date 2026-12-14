#ifndef PMR_MESSAGEFORMATTER_H
#define PMR_MESSAGEFORMATTER_H
namespace sbi { namespace net {
class MessageReader;
class MessageFormatter
{
public:
    virtual ~MessageFormatter() {}
#if defined(_MSC_VER)
    virtual void Read(MessageReader* r, signed char& v) = 0;
    virtual void Read(MessageReader* r, unsigned char& v) = 0;
    virtual void Read(MessageReader* r, short& v) = 0;
    virtual void Read(MessageReader* r, unsigned short& v) = 0;
    virtual void Read(MessageReader* r, int& v) = 0;
    virtual void Read(MessageReader* r, unsigned int& v) = 0;
    virtual void Read(MessageReader* r, float& v) = 0;
    virtual void Read(MessageReader* r, char* s, unsigned int size) = 0;
    virtual void Write(signed char v, char*& p) = 0;
    virtual void Write(unsigned char v, char*& p) = 0;
    virtual void Write(short v, char*& p) = 0;
    virtual void Write(unsigned short v, char*& p) = 0;
    virtual void Write(int v, char*& p) = 0;
    virtual void Write(unsigned int v, char*& p) = 0;
    virtual void Write(float v, char*& p) = 0;
    virtual void Write(const char* s, char*& p, char* const& end) = 0;
#else
    virtual void Read(MessageReader* r, char* s, unsigned int size) = 0;
    virtual void Read(MessageReader* r, float& v) = 0;
    virtual void Read(MessageReader* r, unsigned int& v) = 0;
    virtual void Read(MessageReader* r, int& v) = 0;
    virtual void Read(MessageReader* r, unsigned short& v) = 0;
    virtual void Read(MessageReader* r, short& v) = 0;
    virtual void Read(MessageReader* r, unsigned char& v) = 0;
    virtual void Read(MessageReader* r, signed char& v) = 0;
    virtual void Write(const char* s, char*& p, char* const& end) = 0;
    virtual void Write(float v, char*& p) = 0;
    virtual void Write(unsigned int v, char*& p) = 0;
    virtual void Write(int v, char*& p) = 0;
    virtual void Write(unsigned short v, char*& p) = 0;
    virtual void Write(short v, char*& p) = 0;
    virtual void Write(unsigned char v, char*& p) = 0;
    virtual void Write(signed char v, char*& p) = 0;
#endif
};
} }
#endif
