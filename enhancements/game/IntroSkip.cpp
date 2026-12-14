#include "game/IntroSkip.h"

#include "game/InterfaceRecords.h"

#include <climits>

namespace pmr { namespace enh {

// What the boot latch ends at once: the boot screens and a movie played during boot.
static bool BootItem(SkippableKind kind)
{
    return kind == SkippableKind::LogoInterface || kind == SkippableKind::BootScreen || kind == SkippableKind::Movie;
}

void IntroSkip::OnStart(SkippableKind kind, unsigned id)
{
    m_kind = kind;
    m_id = id;
    m_armed = false;
    m_polled = false;
}

bool IntroSkip::Poll(SkippableKind kind, unsigned id)
{
    if (kind == SkippableKind::BootScreen && !m_boot)
        return false;
    if (m_skipKind == kind && m_skipId == id) {
        m_skipKind = SkippableKind::None;
        return true;
    }
    if (m_bootSkip && BootItem(kind)) {
        if (kind != SkippableKind::Movie)
            return true;
        // State_Movie::Heartbeat (0x0041C7C0) takes a skip only after more than 10 frames without one (m_wait > 10;
        // a skip before that starts the count again): false for kMovieSkipGuard frames, then true once, and the
        // same again for the next movie of its list.
        if (m_latchMovieId != id) {
            m_latchMovieId = id;
            m_latchMovieFrames = 0;
        }
        if (++m_latchMovieFrames <= kMovieSkipGuard)
            return false;
        m_latchMovieFrames = 0;
        return true;
    }
    if (m_kind != kind || m_id != id) {
        OnStart(kind, id);
        m_polled = true;
    }
    m_seen = true;
    return false;
}

void IntroSkip::OnEnd(unsigned id)
{
    if (id == m_id) {
        m_kind = SkippableKind::None;
        m_armed = false;
    }
}

SkippableKind IntroSkip::Update(bool anyButtonDown, unsigned* idOut)
{
    if (m_boot) {
        // Any press that starts during boot latches "skip boot", also one between two boot items (the autosave
        // check, a fade, the boot load); a key held since start-up only once it was released and pressed again.
        if (!anyButtonDown)
            m_bootArmed = true;
        else if (m_bootArmed)
            m_bootSkip = true;
    }
    m_skipKind = SkippableKind::None;   // a skip nobody took last frame is dropped
    if (m_polled && !m_seen) {
        m_kind = SkippableKind::None;    // its hook stopped asking: the item ended
        m_polled = false;
    }
    m_seen = false;
    if (m_kind == SkippableKind::None)
        return SkippableKind::None;
    if (!m_armed) {
        if (!anyButtonDown)
            m_armed = true;
        return SkippableKind::None;
    }
    if (!anyButtonDown)
        return SkippableKind::None;
    SkippableKind k = m_kind;
    if (idOut)
        *idOut = m_id;
    m_skipKind = k;
    m_skipId = m_id;
    m_kind = SkippableKind::None;
    m_armed = false;
    m_polled = false;
    return k;
}

void IntroSkip::OnTitleScreen()
{
    m_boot = false;
    m_bootSkip = false;
    if (m_kind == SkippableKind::BootScreen)
        m_kind = SkippableKind::None;
    if (m_skipKind == SkippableKind::BootScreen)
        m_skipKind = SkippableKind::None;
}

IntroSkip& GetIntroSkip()
{
    static IntroSkip s;
    return s;
}

bool FindScriptTimerEnd(const void* script, const int* vars, unsigned varCount, unsigned* var, int* end)
{
    using namespace iface;
    const ScriptInterface* s = (const ScriptInterface*)script;
    if (!s || !vars || !s->vars || !s->vars->defs || !s->rules)
        return false;
    const RuleRec* rules = (const RuleRec*)s->rules;
    bool found = false, up = true;
    unsigned v = 0;
    int e = 0;
    for (uint32_t i = 0; i < s->ruleCount; i++) {
        const RuleRec& r = rules[i];
        if (r.type != 0x402 || !r.trigger)
            continue;
        const TestRec* t = (const TestRec*)r.trigger;
        if (t->aKind != 1 || t->bKind != 0 || t->a < 0)
            continue;
        unsigned idx = (unsigned)t->a;
        if (idx >= varCount || idx >= s->vars->count || (found && idx != v))
            continue;                    // (one timer: the first timer variable tested)
        const VarDef& d = s->vars->defs[idx];
        if (d.kind != kVarTimer || !d.payload)
            continue;
        const VarTimerRec* timer = (const VarTimerRec*)d.payload;
        if (timer->paused || timer->countUp > 1)
            continue;
        bool countUp = timer->countUp == 1;
        int target;
        if (countUp && t->op == 3)
            target = t->b;
        else if (countUp && t->op == 0 && t->b < INT_MAX)
            target = t->b + 1;
        else if (!countUp && t->op == 4)
            target = t->b;
        else if (!countUp && t->op == 1 && t->b > INT_MIN)
            target = t->b - 1;
        else
            continue;
        if (!found || (countUp ? target > e : target < e))
            e = target;
        found = true;
        v = idx;
        up = countUp;
    }
    if (!found || (up ? vars[v] >= e : vars[v] <= e))
        return false;
    *var = v;
    *end = e;
    return true;
}

} }
