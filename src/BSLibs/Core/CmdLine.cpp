#include "pmr/types.h"
#include <string.h>

struct Token
{
    const char* begin;
    const char* end;
    Token() {}
};

class CSpan47E230;
// The tokenizer: escape, delimiter and quote character sets and the text [m_begin, m_end).
struct Reader47E010
{
    const char* m_escapes;
    const char* m_4;
    const char* m_8;
    const char* m_begin;
    const char* m_end;
    Token Next(const char** cursor);
    CSpan47E230 Begin();
};

// Token iterator: the current token, the rest of the text and the tokenizer's character sets.
class CSpan47E230
{
public:
    Token m_tok;
    const char* m_cur;
    const char* m_end;
    const char* m_escapes;
    const char* m_14;
    const char* m_18;
    CSpan47E230(const Token& tok, const char* cur, const char* end, const char* esc, const char* quotes, const char* delims)
    {
        m_tok = tok;
        m_cur = cur;
        m_end = end;
        m_escapes = esc;
        m_14 = quotes;
        m_18 = delims;
    }
    bool IsEnd() const { return m_tok.begin == 0 && m_tok.end == 0; }
    CSpan47E230* Update();
    void CopyTo(char* out, u32 size);
};

namespace sbi {
class __declspec(novtable) CmdLine
{
public:
    CmdLine() {}
#if defined(_MSC_VER)
    virtual bool Get(const char* name) const = 0;
    virtual bool Get(const char* name, char* out, u32 size) const = 0;
    virtual bool Get(int index, char* out, u32 size) const = 0;
#else
    virtual bool Get(int index, char* out, u32 size) const = 0;
    virtual bool Get(const char* name, char* out, u32 size) const = 0;
    virtual bool Get(const char* name) const = 0;
#endif
    static CmdLine* s_pInstance;
};
}

class CmdLineImpl : public sbi::CmdLine
{
public:
    CmdLineImpl(const char* text);
#if defined(_MSC_VER)
    virtual bool Get(const char* name) const;
    virtual bool Get(const char* name, char* out, u32 size) const;
    virtual bool Get(int index, char* out, u32 size) const;
#else
    virtual bool Get(int index, char* out, u32 size) const;
    virtual bool Get(const char* name, char* out, u32 size) const;
    virtual bool Get(const char* name) const;
#endif
    CSpan47E230 Find(const char* name) const;
    const char* m_text;
    Reader47E010 m_tokens;
};

// FUNCTION: PMR 0x0047C1D0 // PSP: CmdLineImpl::CmdLineImpl(int, const char**) (the PC takes the whole string)
CmdLineImpl::CmdLineImpl(const char* text)
{
    m_text = text;
    const char* end = text ? text + strlen(text) : 0;
    m_tokens.m_begin = text;
    m_tokens.m_escapes = "";
    m_tokens.m_4 = "\t\n\v\f\r ";
    m_tokens.m_8 = "'\"";
    m_tokens.m_end = end;
}

// FUNCTION: PMR 0x0047C300
inline CSpan47E230 Reader47E010::Begin()
{
    const char* cur = m_begin;
    Token tok = Next(&cur);
    return CSpan47E230(tok, cur, m_end, m_escapes, m_8, m_4);
}

// FUNCTION: PMR 0x0047C360
inline CSpan47E230* CSpan47E230::Update()
{
    Reader47E010 r;
    r.m_escapes = m_escapes;
    r.m_4 = m_18;
    r.m_8 = m_14;
    r.m_begin = m_cur;
    r.m_end = m_end;
    m_tok = r.Next(&m_cur);
    return this;
}

// FUNCTION: PMR 0x0047C400
inline CSpan47E230 CmdLineImpl::Find(const char* name) const
{
    if (*name == '-')
        name++;
    CSpan47E230 it = ((Reader47E010&)m_tokens).Begin();
    while (!it.IsEnd())
    {
        char buf[100];
        it.CopyTo(buf, sizeof(buf));
        if (buf[0] == '-' && _stricmp(buf + 1, name) == 0)
            break;
        it.Update();
    }
    return it;
}

// FUNCTION: PMR 0x0047C230 sym=?Get@CmdLineImpl@@UBE_NHPADI@Z // PSP: CmdLineImpl::Get(int, char*, unsigned int) const
inline bool CmdLineImpl::Get(int index, char* out, u32 size) const
{
    int n = 0;
    bool option = false;
    for (CSpan47E230 it = ((Reader47E010&)m_tokens).Begin(); !it.IsEnd(); )
    {
        char buf[100];
        it.CopyTo(buf, sizeof(buf));
        if (buf[0] == '-')
        {
            option = true;
            it.Update();
            continue;
        }
        if (!option)
        {
            if (n == index)
            {
                it.CopyTo(out, size);
                return true;
            }
            n++;
        }
        option = false;
        it.Update();
    }
    return false;
}

// FUNCTION: PMR 0x0047C3B0 sym=?Get@CmdLineImpl@@UBE_NPBD@Z // PSP: CmdLineImpl::Get(const char*) const
inline bool CmdLineImpl::Get(const char* name) const
{
    return !Find(name).IsEnd();
}

// FUNCTION: PMR 0x0047C4E0 sym=?Get@CmdLineImpl@@UBE_NPBDPADI@Z // PSP: CmdLineImpl::Get(const char*, char*, unsigned int) const
inline bool CmdLineImpl::Get(const char* name, char* out, u32 size) const
{
    CSpan47E230 it = Find(name);
    if (!it.IsEnd())
    {
        if (size > 0)
            *out = 0;
        if (!it.Update()->IsEnd())
        {
            char c[2];
            it.CopyTo(c, sizeof(c));
            if (c[0] != '-')
                it.CopyTo(out, size);
        }
        return true;
    }
    return false;
}
