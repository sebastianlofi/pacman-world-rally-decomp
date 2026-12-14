#include "pmr/types.h"
#include "pmr/Singleton.h"
#include "pmr/Memory.h"
#include <string.h>

void* operator new(size_t size, const char* file, int line);
int File_Open(unsigned int device, const char* path, unsigned int mode, int* size);
int File_Read(int file, int size, void* dst);
void File_Close(int file);

class INIParser : public Singleton<INIParser>
{
public:
    typedef void (*ValueFn)(const char* key, const char* value);
    typedef void (*SectionFn)(const char* section);
    struct Callback
    {
        char m_name[0x40];
        ValueFn m_onValue;
        SectionFn m_onEnter;
        SectionFn m_onLeave;
    };
    struct Pair
    {
        char m_section[0x40];
        char m_key[0x40];
        char m_value[0x80];
    };
    struct PairDB
    {
        Pair m_pairs[64];
        int m_count;
        PairDB* m_next;
        PairDB() { m_count = 0; m_next = 0; }
        void DestroyNext();
    };

    INIParser();
    ~INIParser();
    void AddCallback(const char* name, ValueFn onValue, SectionFn onEnter, SectionFn onLeave);
    __declspec(noinline) int NewSection(const char* name, int prev, const char* section);
    __declspec(noinline) void AddPair(const char* section, const char* key, const char* value);
    bool Parse(const char* name);

    Callback m_callbacks[8];
    PairDB* m_pairs;
};

// FUNCTION: PMR 0x0047D510 // PSP: INIParser::PairDB::DestroyNext()
void INIParser::PairDB::DestroyNext()
{
    if (m_next)
    {
        m_next->DestroyNext();
        delete m_next;
    }
}

static inline void ToUpper(char* p)
{
    while (*p)
    {
        if (*p >= 'a' && *p <= 'z')
            *p &= ~0x20;
        p++;
    }
}

// FUNCTION: PMR 0x0047D540 // PSP: INIParser::AddCallback(const char*, void (*)(const char*, const char*), void (*)(const char*), void (*)(const char*))
void INIParser::AddCallback(const char* name, ValueFn onValue, SectionFn onEnter, SectionFn onLeave)
{
    for (int i = 0; i < 8; i++)
    {
        if (m_callbacks[i].m_onValue == 0)
        {
            strncpy(m_callbacks[i].m_name, name, 0x40);
            m_callbacks[i].m_name[0x3F] = 0;
            ToUpper(m_callbacks[i].m_name);
            m_callbacks[i].m_onValue = onValue;
            m_callbacks[i].m_onEnter = onEnter;
            m_callbacks[i].m_onLeave = onLeave;
            return;
        }
    }
}

// FUNCTION: PMR 0x0047D5B0 // PSP: INIParser::NewSection(const char*, int, const char*)
int INIParser::NewSection(const char* name, int prev, const char* section)
{
    if (prev != -1 && m_callbacks[prev].m_onLeave)
        m_callbacks[prev].m_onLeave(section);
    if (!name)
        return -1;
    for (int i = 0; i < 8; i++)
    {
        if (m_callbacks[i].m_onValue && strncmp(name, m_callbacks[i].m_name, strlen(m_callbacks[i].m_name)) == 0)
        {
            if (m_callbacks[i].m_onEnter)
                m_callbacks[i].m_onEnter(name);
            return i;
        }
    }
    return -1;
}

// FUNCTION: PMR 0x0047D650 // PSP: INIParser::AddPair(const char*, const char*, const char*)
void INIParser::AddPair(const char* section, const char* key, const char* value)
{
    if (!m_pairs)
        m_pairs = new ("C:\\Projects_PMR\\BSLibs\\Core\\INIParser.cpp", 0xE7) PairDB;
    if (m_pairs->m_count == 64) {
        PairDB* b = new ("C:\\Projects_PMR\\BSLibs\\Core\\INIParser.cpp", 0xEC) PairDB;
        b->m_next = m_pairs;
        m_pairs = b;
    }
    PairDB* b = m_pairs;
    Pair* e = &b->m_pairs[b->m_count++];
    strncpy(e->m_section, section, 0x40);
    e->m_section[0x3F] = 0;
    strncpy(e->m_key, key, 0x40);
    e->m_key[0x3F] = 0;
    strncpy(e->m_value, value, 0x80);
    e->m_value[0x7F] = 0;
}

// FUNCTION: PMR 0x0047D740 sym=??1?$Singleton@VINIParser@@@@QAE@XZ

// FUNCTION: PMR 0x0047D750 // PSP: INIParser::INIParser()
INIParser::INIParser()
{
    for (int i = 0; i < 8; i++)
        m_callbacks[i].m_onValue = 0;
    m_pairs = 0;
}

// FUNCTION: PMR 0x0047D790 // PSP: INIParser::~INIParser()
INIParser::~INIParser()
{
    if (m_pairs)
    {
        m_pairs->DestroyNext();
        delete m_pairs;
    }
}

// FUNCTION: PMR 0x0047D810 // PSP: INIParser::Parse(const char*)
bool INIParser::Parse(const char* name)
{
    int size;
    int file = File_Open(0, name, 2, &size);
    if (file < 0)
        return false;
    int sz = size + 0x40;
    void* mem = operator new(sz, "C:\\Projects_PMR\\BSLibs\\Core\\INIParser.cpp", 0x67);
    char* buf = (char*)(((size_t)mem + 0x3F) & ~0x3F);
    int n = File_Read(file, size, buf);
    File_Close(file);
    *((char*)(((size_t)mem + 0x3F) & ~0x3F) + n) = 0;
    for (int i = 0; i < n; i++)
    {
        if (buf[i] >= 'a' && buf[i] <= 'z')
            buf[i] &= ~0x20;
    }
    int mode = -1;
    name = 0;
    char* line = buf;
    for (;;)
    {
        switch (*line)
        {
        case 0:
        case '\n':
        case '\r':
        case ';':
            break;
        case '[':
        {
            size_t e = strcspn(line, "]\r\n");
            if (line[e] != ']')
                goto fail;
            line[e] = 0;
            mode = NewSection(line + 1, mode, name);
            name = line + 1;
            line += e + 1;
            break;
        }
        default:
        {
            size_t e = strcspn(line, "=\r\n");
            if (line[e] != '=')
            {
                if (strspn(line, " \t") != e)
                    goto fail;
                break;
            }
            while (line[e - 1] == ' ' || line[e - 1] == '\t')
                e--;
            line[e] = 0;
            char* value = line + e + 1 + strspn(line + e + 1, " =\t");
            if (*value == '\r' || *value == '\n' || *value == 0)
                goto fail;
            size_t l = strcspn(value, "\r\n");
            while (value[l - 1] == ' ' || value[l - 1] == '\t')
                l--;
            char* end = value + l;
            char saved = *end;
            *end = 0;
            if (mode != -1)
                m_callbacks[mode].m_onValue(line, value);
            AddPair(name, line, value);
            *end = saved;
            line = end;
            break;
        }
        }
        line = strchr(line, '\n');
        if (!line || !++line)
            break;
    }
    NewSection(0, mode, name);
    operator delete[](mem);
    return true;
fail:
    operator delete[](buf);
    return false;
}
