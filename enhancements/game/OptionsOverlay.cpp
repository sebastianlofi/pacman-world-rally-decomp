#include "game/OptionsOverlay.h"

#include <map>
#include <mutex>

namespace pmr { namespace enh {

namespace iface {

static const CodeQuery* QueryOf(const VarDef& d)
{
    return d.kind == kVarCode ? (const CodeQuery*)d.payload : nullptr;
}

int CodeVariables(const ScriptInterface* page, uint32_t* codes, int max)
{
    if (!page || !page->vars || !page->vars->defs)
        return 0;
    int n = 0;
    for (uint32_t i = 0; i < page->vars->count; i++) {
        const CodeQuery* q = QueryOf(page->vars->defs[i]);
        if (!q)
            continue;
        if (codes && n < max)
            codes[n] = q->code;
        n++;
    }
    return n;
}

bool QueriesCode(const ScriptInterface* page, uint32_t code)
{
    if (!page || !page->vars || !page->vars->defs)
        return false;
    for (uint32_t i = 0; i < page->vars->count; i++) {
        const CodeQuery* q = QueryOf(page->vars->defs[i]);
        if (q && q->code == code)
            return true;
    }
    return false;
}

bool IsAudioOptionsPage(const ScriptInterface* page)
{
    return QueriesCode(page, 0xCF) && QueriesCode(page, 0xD0);
}

bool HasSelectableElement(const ScriptInterface* page)
{
    if (!page || !page->elements)
        return false;
    const ElementRec* e = static_cast<const ElementRec*>(page->elements);
    for (uint32_t i = 0; i < page->elementCount; i++)
        if (e[i].selectable)
            return true;
    return false;
}

PageClone::PageClone(const ScriptInterface* original) : m_original(original), m_script(*original), m_vars()
{
    const VarTable* src = original->vars;
    uint32_t count = src ? src->count : 0;
    m_defs.assign(src && src->defs ? src->defs : nullptr, src && src->defs ? src->defs + count : nullptr);
    // Own copies of the code-variable payloads (they are what gets re-targeted).
    size_t codes = 0;
    for (const VarDef& d : m_defs)
        if (QueryOf(d))
            codes++;
    m_queries.reserve(codes);
    m_args.reserve(codes);
    for (VarDef& d : m_defs) {
        const CodeQuery* q = QueryOf(d);
        if (!q)
            continue;
        CodeQuery copy = *q;
        if (q->args) {
            m_args.push_back(*q->args);
            copy.args = &m_args.back();
        }
        m_queries.push_back(copy);
        d.payload = &m_queries.back();
    }
    m_vars.count = (uint32_t)m_defs.size();
    m_vars.defs = m_defs.empty() ? nullptr : m_defs.data();
    m_script.vars = src ? &m_vars : nullptr;
}

int PageClone::Retarget(uint32_t from, uint32_t to, int valueCount, bool wrap)
{
    int n = 0;
    for (VarDef& d : m_defs) {
        CodeQuery* q = d.kind == kVarCode ? (CodeQuery*)d.payload : nullptr;
        if (!q || q->code != from)
            continue;
        q->code = to;
        if (valueCount > 0) {
            d.hasMinVar = 0;
            d.hasMaxVar = 0;
            d.min = 0;
            d.max = valueCount - 1;
            d.wrap = wrap ? 1 : 0;
        }
        n++;
    }
    return n;
}

int PageClone::SetDynamic(uint32_t code)
{
    int n = 0;
    for (VarDef& d : m_defs) {
        const CodeQuery* q = d.kind == kVarCode ? (const CodeQuery*)d.payload : nullptr;
        if (q && q->code == code) {
            d.dynamic = 1;
            n++;
        }
    }
    return n;
}

} // namespace iface

static std::map<const void*, const void*>& Overlays()
{
    static std::map<const void*, const void*> m;
    return m;
}

// The registry is the game thread's, but a pack can also be released on the loading thread (DropInterfaceOverlays).
static std::mutex& OverlaysLock()
{
    static std::mutex m;
    return m;
}

void RegisterInterfaceOverlay(const void* original, const void* replacement)
{
    if (!original)
        return;
    std::lock_guard<std::mutex> g(OverlaysLock());
    if (replacement && replacement != original)
        Overlays()[original] = replacement;
    else
        Overlays().erase(original);
}

void ClearInterfaceOverlays()
{
    std::lock_guard<std::mutex> g(OverlaysLock());
    Overlays().clear();
}

const void* OverlayFor(const void* original)
{
    std::lock_guard<std::mutex> g(OverlaysLock());
    auto it = Overlays().find(original);
    return it == Overlays().end() ? original : it->second;
}

void DropInterfaceOverlays(bool (*released)(const void* original, void* ctx), void* ctx)
{
    if (!released)
        return;
    std::lock_guard<std::mutex> g(OverlaysLock());
    for (auto it = Overlays().begin(); it != Overlays().end();)
        it = released(it->first, ctx) ? Overlays().erase(it) : std::next(it);
}

} }
