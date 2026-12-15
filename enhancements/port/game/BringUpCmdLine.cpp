// Bring-up stand-in for the game's command line in the native game build (pmr_game).
//
// Why: WinMain (gs_0046B000) starts with InitCommandLine_47C580(cmdLine), which is SetCommandLine_47C580(u32)
// (revisit_r3) under another name: the command string's address travels as a u32, through Set_47C560(const u32*) and
// the C47C1D0 view, into CmdLineImpl's tokenizer, whose iterator (Pair47C360, w5_gs.cpp) keeps pointers as u32 too.
// On 64-bit every one of those truncates the pointer, so the link report puts the name under "registers differ" and
// the game stops there. And the Itanium vtable of the decomp's CmdLineImpl lists the three Get overloads in
// declaration order, while the game's callers (11 sites through sbi::CmdLine::s_pInstance) use MSVC's order, which
// is the reverse (vtable 0x004FF454).
//
// What: a native object with the same three slots in MSVC's order and the same meaning (options "-name", the word
// after an option, positional words that skip options and the word after each option), installed as
// sbi::CmdLine::s_pInstance. It goes when CmdLine.cpp has the real class with pointer-typed members and one
// declaration of the 0x0047C580 entry.
#include <strings.h>

#include <cstring>
#include <new>

namespace sbi { class CmdLine { public: static CmdLine* s_pInstance; }; }   // 0x0080DB3C (revisit_r3.cpp)

namespace {

class NativeCmdLine
{
public:
    // MSVC's slot order of vtable 0x004FF454 (overloads reversed).
    virtual bool Get(int index, char* out, unsigned size) const   // slot 0 (0x0047C230)
    {
        int n = 0;
        const char* p = m_text;
        Word w;
        bool skipNext = false;
        while (Next(&p, &w)) {
            if (w.len > 1 && w.s[0] == '-') {
                skipNext = true;
                continue;
            }
            if (skipNext) {
                skipNext = false;
                continue;
            }
            if (n++ == index)
                return Copy(w, out, size);
        }
        return false;
    }
    virtual bool Get(const char* name, char* out, unsigned size) const   // slot 1 (0x0047C4E0)
    {
        const char* p = m_text;
        Word w;
        while (Next(&p, &w)) {
            if (IsOption(w, name))
                return Next(&p, &w) && Copy(w, out, size);
        }
        return false;
    }
    virtual bool Get(const char* name) const   // slot 2 (0x0047C3B0)
    {
        const char* p = m_text;
        Word w;
        while (Next(&p, &w))
            if (IsOption(w, name))
                return true;
        return false;
    }

    explicit NativeCmdLine(const char* text) : m_text(text ? text : "") {}

private:
    struct Word { const char* s; size_t len; };
    static bool Next(const char** pp, Word* w)
    {
        const char* p = *pp;
        while (*p && std::strchr("\t\n\v\f\r ", *p))
            ++p;
        if (!*p)
            return false;
        if (*p == '"' || *p == '\'') {
            char q = *p++;
            w->s = p;
            while (*p && *p != q)
                ++p;
            w->len = static_cast<size_t>(p - w->s);
            if (*p)
                ++p;
        } else {
            w->s = p;
            while (*p && !std::strchr("\t\n\v\f\r ", *p))
                ++p;
            w->len = static_cast<size_t>(p - w->s);
        }
        *pp = p;
        return true;
    }
    static bool IsOption(const Word& w, const char* name)
    {
        // CmdLineImpl::Find accepts callers using either "file" or "-file".
        if (*name == '-')
            ++name;
        size_t n = std::strlen(name);
        return w.len == n + 1 && w.s[0] == '-' && strncasecmp(w.s + 1, name, n) == 0;
    }
    static bool Copy(const Word& w, char* out, unsigned size)
    {
        if (!out || size == 0)
            return false;
        size_t n = w.len < size - 1 ? w.len : size - 1;
        std::memcpy(out, w.s, n);
        out[n] = 0;
        return true;
    }
    const char* m_text;
};

alignas(NativeCmdLine) unsigned char g_storage[sizeof(NativeCmdLine)];
char g_text[1024];

}  // namespace

void InitCommandLine_47C580(const char* cmdLine)
{
    std::strncpy(g_text, cmdLine ? cmdLine : "", sizeof(g_text) - 1);
    NativeCmdLine* c = ::new (g_storage) NativeCmdLine(g_text);
    sbi::CmdLine::s_pInstance = reinterpret_cast<sbi::CmdLine*>(c);
}
