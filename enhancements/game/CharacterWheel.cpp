#include "game/CharacterWheel.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace pmr { namespace enh { namespace character_select {

using namespace iface;

namespace {

const uint32_t kKartCode = 0x19D;   // the player's kart (the confirm rules' SetCodeVariable)
const uint32_t kLockCode = 0x82F;   // GetCV_1P_CHAR_SELECTION_WHEEL_CHARACTER_LOCKED (slot)
const uint8_t kActionOps = 11;      // ActionRec::type: run an operation list
const uint16_t kOpSetCode = 1;      // OpRec::type: SetCodeVariable
const int kPcVars = 40;
const int kVarSlot = 1;             // imageIndex_A
const int kVarUnused = 32;          // `unused`: imageIndex_P in the copy
const int kVarLockedFront = 39;     // b_activeCharacterLocked (= b_available:A): imageIndex_Q in the copy
const int kVarAvailableA = 16;      // b_available:A
const int kVarAvailableP = 40, kVarAvailableQ = 41;
const int kPcRing = kWheelPcSlots;  // 15 places
const int kRing = kWheelSlots;      // 17 places

const ElementRec* El(const ScriptInterface* p, uint32_t i)
{
    return static_cast<const ElementRec*>(p->elements) + i;
}

int FindEl(const ScriptInterface* p, const char* name)
{
    if (!p || !p->elements)
        return -1;
    for (uint32_t i = 0; i < p->elementCount; i++) {
        const char* n = El(p, i)->name;
        if (n && std::strcmp(n, name) == 0)
            return (int)i;
    }
    return -1;
}

const ShaderAnimRec* SpriteAnim(const ElementRec* e)
{
    if (!e || e->kind != 0 || !e->data)
        return nullptr;
    return static_cast<const ShaderAnimRec*>(static_cast<const SpriteRec*>(e->data)->anim);
}

const EventTracksRec* EventTracks(const ElementRec* e, uint32_t value)
{
    const EventRec* ev = static_cast<const EventRec*>(e->events);
    for (uint32_t i = 0; ev && i < e->eventCount; i++)
        if (ev[i].value == value && ev[i].tracks)
            return static_cast<const EventTracksRec*>(ev[i].tracks);
    return nullptr;
}

bool IsVarTest(const TestRec* t, int var)
{
    return t && ((t->aKind == 1 && t->a == var) || (t->bKind == 1 && t->b == var));
}

// The slot of a confirm rule (a test "variable 1 == constant"), 0 when none.
const TestRec* SlotTest(const RuleRec& r)
{
    const RuleCondRec* c = static_cast<const RuleCondRec*>(r.conditions);
    for (uint32_t i = 0; c && i < r.conditionCount; i++) {
        const TestRec* t = static_cast<const TestRec*>(c[i].test);
        if (c[i].type == 2 && t && t->aKind == 1 && t->a == kVarSlot && t->op == 2 && t->bKind == 0)
            return t;
    }
    return nullptr;
}

// The SetCodeVariable(0x19D) operation of a rule's actions (null when none): action index, op index.
const SoundOpRec* KartSet(const RuleRec& r, uint32_t* action, uint32_t* op)
{
    const ActionRec* acts = static_cast<const ActionRec*>(r.actions);
    for (uint32_t a = 0; acts && a < r.actionCount; a++) {
        const OpsRec* ops = acts[a].type == kActionOps ? static_cast<const OpsRec*>(acts[a].arg) : nullptr;
        const OpRec* list = ops ? static_cast<const OpRec*>(ops->ops) : nullptr;
        for (uint32_t k = 0; list && k < ops->count; k++) {
            const SoundOpRec* s = list[k].type == kOpSetCode ? static_cast<const SoundOpRec*>(list[k].arg) : nullptr;
            if (s && s->query && s->value && static_cast<const CodeQuery*>(s->query)->code == kKartCode &&
                !static_cast<const ValueRec*>(s->value)->isVar) {
                *action = a;
                *op = k;
                return s;
            }
        }
    }
    return nullptr;
}

// A place on the ring: position and size.
struct Place
{
    float x, y, w, h;
};

// The PC ring (15 places, closed) at fraction u (0 <= u < 15) of the way round.
Place RingAt(const Place* pc, float u)
{
    while (u < 0)
        u += kPcRing;
    while (u >= kPcRing)
        u -= kPcRing;
    const int i0 = (int)u, i1 = (i0 + 1) % kPcRing;
    const float f = u - (float)i0;
    const Place& a = pc[i0];
    const Place& b = pc[i1];
    return Place{ a.x + (b.x - a.x) * f, a.y + (b.y - a.y) * f, a.w + (b.w - a.w) * f, a.h + (b.h - a.h) * f };
}

// The 17-place ring: place p (taken modulo 17) along the PC ring.
Place NewPlace(const Place* pc, int p)
{
    p = ((p % kRing) + kRing) % kRing;
    return RingAt(pc, (float)p * kPcRing / kRing);
}

char LetterOfRing(int p)
{
    if (p < 8)
        return (char)('A' + p);
    if (p == 8)
        return 'P';
    if (p == 9)
        return 'Q';
    return (char)('I' + (p - 10));
}

int RingOfLetter(char l)
{
    if (l == 'P')
        return 8;
    if (l == 'Q')
        return 9;
    return l <= 'H' ? l - 'A' : l - 'I' + 10;
}

int ImageVar(char l)
{
    return l == 'P' ? kVarUnused : l == 'Q' ? kVarLockedFront : kVarSlot + (l - 'A');
}

int LockVar(char l)
{
    return l == 'P' ? kVarAvailableP : l == 'Q' ? kVarAvailableQ : kVarAvailableA + (l - 'A');
}

const char* const kSeriesFormat[3] = { "Character_Select_Border_%c", "Character_Wheel_%c_locked", "Character_Wheel_%c" };
const char* const kNewNames[2][3] = {
    { "Character_Select_Border_P", "Character_Wheel_P_locked", "Character_Wheel_P" },
    { "Character_Select_Border_Q", "Character_Wheel_Q_locked", "Character_Wheel_Q" },
};
const char* const kBarNames[3] = { "stat_accel", "stat_speed", "stat_grip" };
// The model elements the new slots' models copy (Ms. Pac-Man, slot 15: no character voice action) and their names.
const char* const kModelTemplate[2] = { "vehicle15(msPacMan)_loop", "vehicle15(msPacMan)_selected" };
const char* const kModelNames[2][2] = {
    { "vehicle16(mrDriller)_loop", "vehicle16(mrDriller)_selected" },
    { "vehicle17(mappy)_loop", "vehicle17(mappy)_selected" },
};
// Driver animation states (Script_PMR_Kart_Model's motion entries).
const uint32_t kStateIdle = 0, kStateDriveIdle = 8, kStateItemPickup = 20, kStateRaceWon = 30;

const MotionRec* MotionOf(const void* m)
{
    return static_cast<const MotionRec*>(m);
}

} // namespace

const char* MotionName(const void* motion)
{
    return motion && MotionOf(motion)->name ? MotionOf(motion)->name : "";
}

bool MotionShapes(const void* motion, uint32_t* models, uint32_t* attached)
{
    const MotionModelSetRec* set = motion ? static_cast<const MotionModelSetRec*>(MotionOf(motion)->modelSet) : nullptr;
    if (!set)
        return false;
    *models = set->modelCount;
    *attached = set->attachCount;
    return set->modelCount + set->attachCount > 0;
}

KartMotions FindKartMotions(const void* scriptRef)
{
    KartMotions out;
    const KartScriptRefRec* ref = static_cast<const KartScriptRefRec*>(scriptRef);
    const KartScriptRec* kart = ref ? static_cast<const KartScriptRec*>(ref->script) : nullptr;
    const KartModelRec* model = kart ? static_cast<const KartModelRec*>(kart->model) : nullptr;
    if (!model || !model->motions)
        return out;
    const KartMotionEntryRec* entries = static_cast<const KartMotionEntryRec*>(model->motions);
    // The first motion of a state that draws a model and starts nothing else.
    auto first = [&](uint32_t state) -> const void* {
        for (uint32_t i = 0; i < model->motionCount; i++) {
            const KartMotionSetRec* set = static_cast<const KartMotionSetRec*>(entries[i].set);
            if (entries[i].state != state || !set || !set->motions)
                continue;
            for (uint32_t j = 0; j < set->count; j++) {
                const void* m = static_cast<void* const*>(set->motions)[j];
                uint32_t a = 0, b = 0;
                if (m && !MotionOf(m)->slaves.count && MotionShapes(m, &a, &b))
                    return m;
            }
        }
        return nullptr;
    };
    for (uint32_t state : { kStateIdle, kStateDriveIdle })
        if (const void* m = first(state))
            out.loop[out.loopCount++] = m;
    out.selected = first(kStateItemPickup);
    if (!out.selected)
        out.selected = first(kStateRaceWon);
    return out;
}

int WheelBar(float gridBar)
{
    return (int)std::lround(5.0f + (gridBar - 5.0f) * 100.0f / 58.0f);
}

ExtraSlot ReadExtraSlot(const ScriptInterface* faces, const ScriptInterface* details, uint32_t kart)
{
    ExtraSlot x;
    x.kart = kart;
    if (!faces || !details)
        return x;
    char name[32];
    std::snprintf(name, sizeof(name), "unselectedFace_%u", (unsigned)kart);
    int i = FindEl(faces, name);
    const ShaderAnimRec* a = i >= 0 ? SpriteAnim(El(faces, (uint32_t)i)) : nullptr;
    if (!a || !a->count || !a->frames)
        return x;
    x.portrait = a->frames[0];
    i = FindEl(details, "name");
    a = i >= 0 ? SpriteAnim(El(details, (uint32_t)i)) : nullptr;
    if (!a || a->count <= kart || !a->frames)
        return x;
    x.logo = a->frames[kart];
    for (int b = 0; b < 3; b++) {
        i = FindEl(details, kBarNames[b]);
        const EventTracksRec* t = i >= 0 ? EventTracks(El(details, (uint32_t)i), kart) : nullptr;
        if (!t || t->scaleCount < 2 || !t->scale)
            return x;
        x.bars[b] = WheelBar(static_cast<const VectorKeyRec*>(t->scale)[t->scaleCount - 1].value[0]);
    }
    i = FindEl(details, "weight_class");
    const ElementRec* w = i >= 0 ? El(details, (uint32_t)i) : nullptr;
    const TextRec* text = w && w->kind == 1 ? static_cast<const TextRec*>(w->data) : nullptr;
    const TextListRec* list = text ? static_cast<const TextListRec*>(text->list) : nullptr;
    if (!list || list->count <= kart || !list->entries)
        return x;
    x.weight = static_cast<const TextEntryRec*>(list->entries)[kart];
    x.ok = true;
    return x;
}

template <class T> T* Wheel17::Keep(const T* src, size_t count, size_t total)
{
    std::shared_ptr<T> p(new T[total ? total : 1](), std::default_delete<T[]>());
    if (src && count)
        std::memcpy(static_cast<void*>(p.get()), src, count * sizeof(T));
    m_keep.push_back(p);
    return p.get();
}

bool Wheel17::Fail(const char* what)
{
    m_error = what;
    return false;
}

// A copy of a model element's condition with its slot test `imageIndex_A == from` as `== to` (null: no such test).
void* Wheel17::SlotCondition(void* cond, int from, int to)
{
    const ConditionRec* c = static_cast<const ConditionRec*>(cond);
    if (!c || !c->items || !c->count)
        return nullptr;
    ConditionRec* nc = Keep(*c);
    TermRec* nt = Keep(static_cast<const TermRec*>(c->items), c->count, c->count);
    nc->items = nt;
    int found = 0;
    for (uint32_t i = 0; i < c->count; i++) {
        const VarCompareRec* k = nt[i].type == 6 ? static_cast<const VarCompareRec*>(nt[i].data) : nullptr;
        if (!k || k->var != kVarSlot || k->isVar || k->value != from)
            continue;
        VarCompareRec* nk = Keep(*k);
        nk->value = to;
        nt[i].data = nk;
        found++;
    }
    return found == 1 ? nc : nullptr;
}

// The four model elements of slots 16 / 17, appended to the copy: Ms. Pac-Man's loop / selected elements with their own
// names, slot tests and model records (no clips until SetModels).
bool Wheel17::AddModels(int loopTemplate, int selectedTemplate)
{
    const int tpl[2] = { loopTemplate, selectedTemplate };
    for (int x = 0; x < 2; x++)
        for (int sel = 0; sel < 2; sel++) {
            ElementRec e = *El(m_original, (uint32_t)tpl[sel]);
            const ModelRec* src = static_cast<const ModelRec*>(e.data);
            if (e.kind != 3 || !src || !src->count || !src->clips || e.parent >= 0)
                return Fail("Ms. Pac-Man's wheel model element is not a model");
            e.name = kModelNames[x][sel];
            e.condition = SlotCondition(e.condition, kWheelPcSlots, kWheelPcSlots + 1 + x);
            if (!e.condition)
                return Fail("Ms. Pac-Man's wheel model element has no slot test");
            e.condition = RemapCondition(e.condition, kVarLockedFront, kVarAvailableA);
            ModelRec* model = Keep(*src);
            ModelClipRec* clips = Keep<ModelClipRec>(nullptr, 0, KartMotions::kMaxLoop);
            const void* sound = static_cast<const ModelClipRec*>(src->clips)[0].sound;
            for (int k = 0; k < KartMotions::kMaxLoop; k++)
                clips[k].sound = const_cast<void*>(sound);
            model->count = 0;
            model->clips = clips;
            model->mode = 0;   // a random clip of the list each time one ends, as the PC's loops
            e.data = model;
            m_modelEl[x][sel] = (int)m_elements.size();
            m_model[x][sel] = model;
            m_clips[x][sel] = clips;
            m_elements.push_back(e);
        }
    return true;
}

bool Wheel17::SetModels(int extra, const KartMotions& motions)
{
    if (extra < 0 || extra > 1 || !m_model[extra][0] || !motions.Ok())
        return false;
    for (int k = 0; k < motions.loopCount; k++)
        m_clips[extra][0][k].clip = const_cast<void*>(motions.loop[k]);
    m_model[extra][0]->count = (uint32_t)motions.loopCount;
    m_clips[extra][1][0].clip = const_cast<void*>(motions.selected);
    m_model[extra][1]->count = 1;
    return true;
}

void Wheel17::ClearModels()
{
    for (int x = 0; x < 2; x++)
        for (int sel = 0; sel < 2; sel++)
            if (m_model[x][sel]) {
                m_model[x][sel]->count = 0;
                for (int k = 0; k < KartMotions::kMaxLoop; k++)
                    m_clips[x][sel][k].clip = nullptr;
            }
}

// A copy of an element condition with variable `from` read as `to` (the condition itself when it does not read it).
void* Wheel17::RemapCondition(void* cond, int from, int to)
{
    const ConditionRec* c = static_cast<const ConditionRec*>(cond);
    if (!c || !c->items || !c->count)
        return cond;
    const TermRec* terms = static_cast<const TermRec*>(c->items);
    auto reads = [&](const TermRec& t) {
        if (t.type == 6 && t.data) {
            const VarCompareRec* k = static_cast<const VarCompareRec*>(t.data);
            return k->var == from || (k->isVar && k->value == from);
        }
        if (t.type == 1 && t.data) {
            const VarRefRec* r = static_cast<const VarRefRec*>(t.data);
            return !r->indirect && r->index == from;
        }
        return false;
    };
    bool any = false;
    for (uint32_t i = 0; i < c->count; i++)
        any = any || reads(terms[i]);
    if (!any)
        return cond;
    ConditionRec* nc = Keep(*c);
    TermRec* nt = Keep(terms, c->count, c->count);
    nc->items = nt;
    for (uint32_t i = 0; i < c->count; i++) {
        if (!reads(nt[i]))
            continue;
        if (nt[i].type == 6) {
            VarCompareRec* k = Keep(*static_cast<const VarCompareRec*>(nt[i].data));
            if (k->var == from)
                k->var = (uint8_t)to;
            if (k->isVar && k->value == from)
                k->value = to;
            nt[i].data = k;
        } else {
            VarRefRec* r = Keep(*static_cast<const VarRefRec*>(nt[i].data));
            r->index = to;
            nt[i].data = r;
        }
    }
    return nc;
}

bool Wheel17::BuildVariables()
{
    const VarTable* vt = m_original->vars;
    if (!vt || !vt->defs || vt->count != (uint32_t)kPcVars)
        return Fail("the wheel page does not have the PC's 40 variables");
    const VarDef* defs = vt->defs;
    auto named = [&](int v, const char* n) { return defs[v].name && std::strcmp(defs[v].name, n) == 0; };
    if (!named(kVarSlot, "imageIndex_A") || !named(kVarUnused, "unused") || !named(kVarLockedFront, "b_activeCharacterLocked") ||
        !named(ImageVar('H'), "imageIndex_H") || !named(kVarAvailableA, "b_available:A"))
        return Fail("the wheel page's variables are not the PC's");
    const CodeQuery* lockQuery = static_cast<const CodeQuery*>(defs[kVarAvailableA].payload);
    if (defs[kVarAvailableA].kind != kVarCode || !lockQuery || lockQuery->code != kLockCode || !lockQuery->args ||
        !lockQuery->args->aIsVar || lockQuery->args->a != kVarSlot)
        return Fail("b_available:A is not the lock query of variable 1");
    const CodeQuery* frontQuery = static_cast<const CodeQuery*>(defs[kVarLockedFront].payload);
    if (defs[kVarLockedFront].kind != kVarCode || !frontQuery || frontQuery->code != kLockCode || !frontQuery->args ||
        !frontQuery->args->aIsVar || frontQuery->args->a != kVarSlot)
        return Fail("b_activeCharacterLocked is not the lock query of variable 1");
    m_defs.assign(defs, defs + kPcVars);
    m_defs.resize(kPcVars + 2);
    m_defs[kVarSlot].max = kWheelSlots;
    // imageIndex_X = imageIndex_A + the place's ring number (ops: [set variable 1] [add k]).
    auto offset = [&](VarDef& d, int k) {
        const VarCalcListRec* l = static_cast<const VarCalcListRec*>(d.payload);
        const VarCalcRec* ops = l ? static_cast<const VarCalcRec*>(l->ops) : nullptr;
        if (d.kind != kVarOps || !ops || l->count != 2 || ops[0].op != 4 || !ops[0].src || ops[0].value != kVarSlot ||
            ops[1].op != 0 || ops[1].src)
            return false;
        VarCalcListRec* nl = Keep(*l);
        VarCalcRec* no = Keep(ops, 2, 2);
        no[1].value = k;
        nl->ops = no;
        d.payload = nl;
        d.max = kWheelSlots;
        return true;
    };
    m_defs[kVarUnused] = defs[ImageVar('H')];
    m_defs[kVarUnused].name = "imageIndex_P";
    m_defs[kVarLockedFront] = defs[ImageVar('H')];
    m_defs[kVarLockedFront].name = "imageIndex_Q";
    for (char l = 'B'; l <= 'Q'; l++)
        if (!offset(m_defs[ImageVar(l)], RingOfLetter(l)))
            return Fail("an imageIndex variable is not imageIndex_A + k");
    // b_available:P / Q: the lock query of their places' slots.
    for (int i = 0; i < 2; i++) {
        VarDef& d = m_defs[kPcVars + i];
        d = defs[kVarAvailableA];
        d.name = i ? "b_available:Q" : "b_available:P";
        CodeQuery* q = Keep(*lockQuery);
        CodeArgs* a = Keep(*lockQuery->args);
        a->a = ImageVar(i ? 'Q' : 'P');
        q->args = a;
        d.payload = q;
    }
    m_vars.count = (uint32_t)m_defs.size();
    m_vars.defs = m_defs.data();
    return true;
}

bool Wheel17::BuildRules(const ExtraSlot* slots[2])
{
    const RuleRec* rules = static_cast<const RuleRec*>(m_original->rules);
    if (!rules || !m_original->ruleCount)
        return Fail("the wheel page has no rules");
    m_rules.assign(rules, rules + m_original->ruleCount);
    // The readers of b_activeCharacterLocked read b_available:A (the same query).
    for (RuleRec& r : m_rules) {
        const RuleCondRec* c = static_cast<const RuleCondRec*>(r.conditions);
        bool any = false;
        for (uint32_t i = 0; c && i < r.conditionCount; i++)
            any = any || (c[i].type == 2 && IsVarTest(static_cast<const TestRec*>(c[i].test), kVarLockedFront));
        if (!any)
            continue;
        RuleCondRec* nc = Keep(c, r.conditionCount, r.conditionCount);
        for (uint32_t i = 0; i < r.conditionCount; i++) {
            if (nc[i].type != 2 || !IsVarTest(static_cast<const TestRec*>(nc[i].test), kVarLockedFront))
                continue;
            TestRec* t = Keep(*static_cast<const TestRec*>(nc[i].test));
            if (t->aKind == 1 && t->a == kVarLockedFront)
                t->a = kVarAvailableA;
            if (t->bKind == 1 && t->b == kVarLockedFront)
                t->b = kVarAvailableA;
            nc[i].test = t;
        }
        r.conditions = nc;
    }
    // Slot -> kart: the confirm rules. The first one is the template of slots 16 / 17.
    const RuleRec* tmpl = nullptr;
    for (const RuleRec& r : m_rules) {
        const TestRec* t = SlotTest(r);
        uint32_t a, k;
        const SoundOpRec* set = t ? KartSet(r, &a, &k) : nullptr;
        if (!set || t->b < 1 || t->b > kWheelPcSlots)
            continue;
        m_kartOfSlot[t->b] = static_cast<const ValueRec*>(set->value)->value;
        if (!tmpl)
            tmpl = &r;
    }
    for (int s = 1; s <= kWheelPcSlots; s++)
        if (!m_kartOfSlot[s])
            return Fail("a PC slot has no confirm rule");
    const RuleRec t = *tmpl;   // m_rules grows below
    for (int i = 0; i < 2; i++) {
        const int slot = kWheelPcSlots + 1 + i;
        RuleRec r = t;
        RuleCondRec* nc = Keep(static_cast<const RuleCondRec*>(t.conditions), t.conditionCount, t.conditionCount);
        for (uint32_t c = 0; c < t.conditionCount; c++) {
            const TestRec* test = static_cast<const TestRec*>(nc[c].test);
            if (nc[c].type == 2 && test && test->aKind == 1 && test->a == kVarSlot && test->op == 2 && test->bKind == 0) {
                TestRec* nt = Keep(*test);
                nt->b = slot;
                nc[c].test = nt;
            }
        }
        r.conditions = nc;
        uint32_t ai, oi;
        const SoundOpRec* set = KartSet(t, &ai, &oi);
        ActionRec* acts = Keep(static_cast<const ActionRec*>(t.actions), t.actionCount, t.actionCount);
        const OpsRec* ops = static_cast<const OpsRec*>(acts[ai].arg);
        OpsRec* nops = Keep(*ops);
        OpRec* list = Keep(static_cast<const OpRec*>(ops->ops), ops->count, ops->count);
        SoundOpRec* nset = Keep(*set);
        ValueRec* v = Keep(*static_cast<const ValueRec*>(set->value));
        v->value = slots[i]->kart;
        nset->value = v;
        list[oi].arg = nset;
        nops->ops = list;
        acts[ai].arg = nops;
        r.actions = acts;
        m_rules.push_back(r);
        m_kartOfSlot[slot] = slots[i]->kart;
    }
    return true;
}

bool Wheel17::BuildElements(const ExtraSlot* slots[2])
{
    const uint32_t n = m_original->elementCount;
    // The 15 PC places, three elements each.
    int idx[kPcRing][3];
    Place rest[3][kPcRing], from[3][kPcRing];
    for (int p = 0; p < kPcRing; p++) {
        for (int s = 0; s < 3; s++) {
            char name[40];
            std::snprintf(name, sizeof(name), kSeriesFormat[s], 'A' + p);
            idx[p][s] = FindEl(m_original, name);
            if (idx[p][s] < 0)
                return Fail("a wheel place element is missing");
            const ElementRec* e = El(m_original, (uint32_t)idx[p][s]);
            const TracksRec* t = static_cast<const TracksRec*>(e->tracks);
            const EventTracksRec* e1 = EventTracks(e, 1);
            const EventTracksRec* e2 = EventTracks(e, 2);
            if (!t || !t->positionCount || !t->position || !t->scaleCount || !t->scale || !e1 || !e2 || e1->positionCount != 2 ||
                e1->scaleCount != 2 || e2->positionCount != 2 || e2->scaleCount != 2)
                return Fail("a wheel place element has no place or no turn events");
            const VectorKeyRec* pk = static_cast<const VectorKeyRec*>(t->position);
            const VectorKeyRec* sk = static_cast<const VectorKeyRec*>(t->scale);
            rest[s][p] = Place{ pk[0].value[0], pk[0].value[1], sk[0].value[0], sk[0].value[1] };
            pk = static_cast<const VectorKeyRec*>(e1->position);
            sk = static_cast<const VectorKeyRec*>(e1->scale);
            from[s][p] = Place{ pk[0].value[0], pk[0].value[1], sk[0].value[0], sk[0].value[1] };
        }
        if (p && (El(m_original, (uint32_t)idx[p][1])->parent != idx[p][0] || El(m_original, (uint32_t)idx[p][2])->parent != idx[p][0]))
            return Fail("a wheel portrait is not a child of its border");
    }
    const int wheelA = idx[0][2];
    const int logo = FindEl(m_original, "charcterTextLogo");
    const int statsWindow = FindEl(m_original, "int_statsWindow");
    if (logo < 0 || statsWindow < 0)
        return Fail("the name logo or the stats window is missing");
    // Every frame list gets slots 16 / 17.
    const uint32_t portraits[2] = { slots[0]->portrait, slots[1]->portrait };
    const uint32_t logos[2] = { slots[0]->logo, slots[1]->logo };
    auto withFrames = [&](const ElementRec& e, const uint32_t extra[2], int var) -> void* {
        const ShaderAnimRec* a = SpriteAnim(&e);
        if (!a || !a->frames || a->count != (uint32_t)kWheelPcSlots + 1 || a->select[0] != 1)
            return nullptr;
        SpriteRec* ns = Keep(*static_cast<const SpriteRec*>(e.data));
        ShaderAnimRec* na = Keep(*a);
        uint32_t* f = Keep(a->frames, a->count, a->count + 2);
        f[a->count] = extra[0];
        f[a->count + 1] = extra[1];
        na->count = a->count + 2;
        na->frames = f;
        if (var >= 0)
            na->select[2] = (uint8_t)var;
        ns->anim = na;
        return ns;
    };
    // A place's base track at another place (every key by the same offset / factor).
    auto moveTo = [&](const void* tracks, const Place& to) -> void* {
        const TracksRec* t = static_cast<const TracksRec*>(tracks);
        TracksRec* nt = Keep(*t);
        VectorKeyRec* pk = Keep(static_cast<const VectorKeyRec*>(t->position), t->positionCount, t->positionCount);
        VectorKeyRec* sk = Keep(static_cast<const VectorKeyRec*>(t->scale), t->scaleCount, t->scaleCount);
        const float dx = to.x - pk[0].value[0], dy = to.y - pk[0].value[1];
        const float fx = sk[0].value[0] ? to.w / sk[0].value[0] : 1.0f, fy = sk[0].value[1] ? to.h / sk[0].value[1] : 1.0f;
        for (uint32_t k = 1; k < t->positionCount; k++) {
            pk[k].value[0] += dx;
            pk[k].value[1] += dy;
        }
        for (uint32_t k = 1; k < t->scaleCount; k++) {
            sk[k].value[0] *= fx;
            sk[k].value[1] *= fy;
        }
        pk[0].value[0] = to.x;
        pk[0].value[1] = to.y;
        sk[0].value[0] = to.w;
        sk[0].value[1] = to.h;
        nt->position = pk;
        nt->scale = sk;
        return nt;
    };
    // The turn events: from the place to the next (event 1) / previous (event 2) place.
    auto turns = [&](const ElementRec& e, const Place& own, const Place& next, const Place& prev) -> void* {
        EventRec* ev = Keep(static_cast<const EventRec*>(e.events), e.eventCount, e.eventCount);
        for (uint32_t j = 0; j < e.eventCount; j++) {
            if ((ev[j].value != 1 && ev[j].value != 2) || !ev[j].tracks)
                continue;
            const EventTracksRec* t = static_cast<const EventTracksRec*>(ev[j].tracks);
            EventTracksRec* nt = Keep(*t);
            VectorKeyRec* pk = Keep(static_cast<const VectorKeyRec*>(t->position), 2, 2);
            VectorKeyRec* sk = Keep(static_cast<const VectorKeyRec*>(t->scale), 2, 2);
            const Place& to = ev[j].value == 1 ? next : prev;
            pk[0].value[0] = own.x; pk[0].value[1] = own.y;
            pk[1].value[0] = to.x;  pk[1].value[1] = to.y;
            sk[0].value[0] = own.w; sk[0].value[1] = own.h;
            sk[1].value[0] = to.w;  sk[1].value[1] = to.h;
            nt->position = pk;
            nt->scale = sk;
            ev[j].tracks = nt;
        }
        return ev;
    };

    // Draw order: what comes before the first place element, the 16 back places sorted by height (back first), the rest.
    std::vector<int> isPlace(n, 0);
    int first = (int)n;
    for (int p = 1; p < kPcRing; p++)
        for (int s = 0; s < 3; s++) {
            isPlace[(size_t)idx[p][s]] = 1;
            first = std::min(first, idx[p][s]);
        }
    struct Back { int ring; char letter; float y; };
    std::vector<Back> back;
    for (int p = 1; p < kRing; p++)
        back.push_back(Back{ p, LetterOfRing(p), NewPlace(rest[0], p).y });
    std::stable_sort(back.begin(), back.end(), [](const Back& a, const Back& b) { return a.y < b.y; });
    std::vector<int> newIndex(n, -1);
    m_elements.clear();
    m_elements.reserve(n + 10);
    for (int i = 0; i < first; i++)
        if (!isPlace[(size_t)i]) {
            newIndex[(size_t)i] = (int)m_elements.size();
            m_elements.push_back(*El(m_original, (uint32_t)i));
        }
    m_places.clear();
    for (const Back& b : back) {
        const bool isNew = b.letter == 'P' || b.letter == 'Q';
        const int pc = isNew ? 'H' - 'A' : b.letter - 'A';   // P / Q are copies of H's elements
        WheelPlace wp = {};
        wp.letter = b.letter;
        wp.ring = b.ring;
        wp.imageVar = ImageVar(b.letter);
        wp.lockVar = LockVar(b.letter);
        const int border = (int)m_elements.size();
        for (int s = 0; s < 3; s++) {
            const int at = (int)m_elements.size();
            if (!isNew)
                newIndex[(size_t)idx[pc][s]] = at;
            m_elements.push_back(*El(m_original, (uint32_t)idx[pc][s]));
            ElementRec& e = m_elements.back();
            if (isNew) {
                e.name = kNewNames[b.letter - 'P'][s];
                e.condition = RemapCondition(e.condition, LockVar('H'), wp.lockVar);
            }
            if (s)
                e.parent = (int16_t)border;
            e.tracks = moveTo(e.tracks, NewPlace(rest[s], b.ring));
            e.events = turns(e, NewPlace(from[s], b.ring), NewPlace(from[s], b.ring + 1), NewPlace(from[s], b.ring - 1));
            if (s == 2 && !(e.data = withFrames(e, portraits, wp.imageVar)))
                return Fail("a wheel portrait has no frame list by slot");
        }
        wp.border = border;
        wp.locked = border + 1;
        wp.wheel = border + 2;
        m_places.push_back(wp);
    }
    // The rest, and the new slots' model elements after Ms. Pac-Man's (the last PC character's).
    const int modelLoop = FindEl(m_original, kModelTemplate[0]), modelSelected = FindEl(m_original, kModelTemplate[1]);
    const int modelsAfter = modelLoop >= 0 && modelSelected >= 0 ? std::max(modelLoop, modelSelected) : -1;
    for (uint32_t i = (uint32_t)first; i < n; i++) {
        if (!isPlace[i]) {
            newIndex[i] = (int)m_elements.size();
            m_elements.push_back(*El(m_original, i));
        }
        if ((int)i == modelsAfter && !AddModels(modelLoop, modelSelected))
            return false;
    }
    // Parents by the new indices (the new places' children are set above).
    for (uint32_t i = 0; i < n; i++) {
        if (newIndex[i] < 0)
            continue;
        ElementRec& e = m_elements[(size_t)newIndex[i]];
        if (!isPlace[i] && e.parent >= 0 && (uint32_t)e.parent < n)
            e.parent = (int16_t)newIndex[(size_t)e.parent];
        e.condition = RemapCondition(e.condition, kVarLockedFront, kVarAvailableA);
    }
    // The front place (its own place; turn events to the new neighbours), the front portrait and the name logo.
    WheelPlace front = {};
    front.letter = 'A';
    front.imageVar = kVarSlot;
    front.lockVar = kVarAvailableA;
    for (int s = 0; s < 3; s++) {
        ElementRec& e = m_elements[(size_t)newIndex[(size_t)idx[0][s]]];
        e.events = turns(e, NewPlace(from[s], 0), NewPlace(from[s], 1), NewPlace(from[s], -1));
    }
    front.border = newIndex[(size_t)idx[0][0]];
    front.locked = newIndex[(size_t)idx[0][1]];
    front.wheel = newIndex[(size_t)idx[0][2]];
    m_places.insert(m_places.begin(), front);
    ElementRec& a = m_elements[(size_t)newIndex[(size_t)wheelA]];
    if (!(a.data = withFrames(a, portraits, -1)))
        return Fail("the front portrait has no frame list by slot");
    ElementRec& l = m_elements[(size_t)newIndex[(size_t)logo]];
    if (!(l.data = withFrames(l, logos, -1)))
        return Fail("the name logo has no frame list by slot");
    // The stats window shows the copy's stats page, its lock flag from b_available:A.
    ElementRec& w = m_elements[(size_t)newIndex[(size_t)statsWindow]];
    const ChildInterfaceRec* child = (w.kind == 6 || w.kind == 7) ? static_cast<const ChildInterfaceRec*>(w.data) : nullptr;
    if (!child || !child->page)
        return Fail("the stats window is not a child page");
    ChildInterfaceRec* nc = Keep(*child);
    VarStepRec* steps = Keep(static_cast<const VarStepRec*>(child->items), child->items ? child->count : 0, child->count);
    for (uint32_t i = 0; child->items && i < child->count; i++)
        if (steps[i].fromVar && steps[i].value == kVarLockedFront)
            steps[i].value = kVarAvailableA;
    nc->items = steps;
    nc->page = &m_stats;
    w.data = nc;
    if (!BuildStats(static_cast<const ScriptInterface*>(child->page), slots))
        return false;
    for (WheelPlace& p : m_places) {
        const Place b = NewPlace(rest[0], p.ring);
        p.x = b.x;
        p.y = b.y;
        p.size = b.w;
        p.angle = 360.0f * (float)p.ring / (float)kRing;
    }
    std::sort(m_places.begin(), m_places.end(), [](const WheelPlace& x, const WheelPlace& y) { return x.ring < y.ring; });
    return true;
}

bool Wheel17::BuildStats(const ScriptInterface* stats, const ExtraSlot* slots[2])
{
    if (!stats->vars || !stats->vars->defs || stats->vars->count < 2 || !stats->vars->defs[1].name ||
        std::strcmp(stats->vars->defs[1].name, "Current_Element") != 0 || !stats->elements)
        return Fail("the stats page is not the PC's");
    m_stats = *stats;
    m_statsDefs.assign(stats->vars->defs, stats->vars->defs + stats->vars->count);
    m_statsDefs[1].max = kWheelSlots;
    m_statsVars.count = (uint32_t)m_statsDefs.size();
    m_statsVars.defs = m_statsDefs.data();
    m_stats.vars = &m_statsVars;
    m_statsElements.assign(El(stats, 0), El(stats, 0) + stats->elementCount);
    // The bars: events 16 / 17 (copies of event 1 with their own lengths).
    for (int b = 0; b < 3; b++) {
        const int i = FindEl(stats, kBarNames[b]);
        if (i < 0)
            return Fail("a stats bar is missing");
        ElementRec& e = m_statsElements[(size_t)i];
        const EventRec* ev = static_cast<const EventRec*>(e.events);
        const EventRec* one = nullptr;
        for (uint32_t j = 0; ev && j < e.eventCount; j++)
            if (ev[j].value == 1 && ev[j].tracks)
                one = &ev[j];
        const EventTracksRec* t = one ? static_cast<const EventTracksRec*>(one->tracks) : nullptr;
        if (!t || t->scaleCount < 2 || !t->scale)
            return Fail("a stats bar has no event for slot 1");
        EventRec* nev = Keep(ev, e.eventCount, e.eventCount + 2);
        for (int s = 0; s < 2; s++) {
            EventTracksRec* nt = Keep(*t);
            VectorKeyRec* sk = Keep(static_cast<const VectorKeyRec*>(t->scale), t->scaleCount, t->scaleCount);
            sk[t->scaleCount - 1].value[0] = (float)slots[s]->bars[b];
            nt->scale = sk;
            nev[e.eventCount + s] = *one;
            nev[e.eventCount + s].value = (uint32_t)(kWheelPcSlots + 1 + s);
            nev[e.eventCount + s].tracks = nt;
        }
        e.eventCount += 2;
        e.events = nev;
    }
    // The weight class: entries 16 / 17.
    const int wi = FindEl(stats, "weight_class");
    ElementRec* we = wi >= 0 ? &m_statsElements[(size_t)wi] : nullptr;
    const TextRec* text = we && we->kind == 1 ? static_cast<const TextRec*>(we->data) : nullptr;
    const TextListRec* list = text ? static_cast<const TextListRec*>(text->list) : nullptr;
    if (!list || !list->entries || list->count != (uint32_t)kWheelPcSlots + 1)
        return Fail("the stats page's weight class is not a list by slot");
    TextRec* nt = Keep(*text);
    TextListRec* nl = Keep(*list);
    TextEntryRec* entries = Keep(static_cast<const TextEntryRec*>(list->entries), list->count, list->count + 2);
    entries[list->count] = slots[0]->weight;
    entries[list->count + 1] = slots[1]->weight;
    nl->count = list->count + 2;
    nl->entries = entries;
    nt->list = nl;
    we->data = nt;
    m_stats.elements = m_statsElements.data();
    return true;
}

Wheel17::Wheel17(const ScriptInterface* wheel, const ExtraSlot& driller, const ExtraSlot& mappy)
    : m_original(wheel), m_originalElements(wheel ? wheel->elements : nullptr), m_script(), m_stats(), m_vars(), m_statsVars()
{
    const ExtraSlot* slots[2] = { &driller, &mappy };
    if (!wheel || !wheel->elements) {
        Fail("no wheel page");
        return;
    }
    if (!driller.ok || !mappy.ok) {
        Fail("Mr. Driller's or Mappy's pictures / values were not found in the face grid");
        return;
    }
    m_script = *wheel;
    if (!BuildVariables() || !BuildRules(slots) || !BuildElements(slots))
        return;
    m_script.vars = &m_vars;
    m_script.rules = m_rules.data();
    m_script.ruleCount = (uint32_t)m_rules.size();
    m_script.elements = m_elements.data();
    m_script.elementCount = (uint32_t)m_elements.size();
    m_ok = true;
}

} } }
