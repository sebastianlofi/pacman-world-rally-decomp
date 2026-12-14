#include "game/OptionsPages.h"

#include "game/FrameTiming.h"
#include "game/DisplayConfirm.h"
#include "game/InterfaceRecords.h"
#include "game/Language.h"
#include "game/OptionsMenu.h"
#include "game/OptionsOverlay.h"
#include "game/Settings.h"

#include <chrono>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <algorithm>
#include <deque>
#include <memory>
#include <set>
#include <string>
#include <vector>
#if PMR_ENH_DEVELOPER && defined(_WIN32)
#include <windows.h>
#endif

namespace pmr { namespace enh { namespace options_pages {

// ---- developer log -----------------------------------------------------------------------------------------------

#if PMR_ENH_DEVELOPER
namespace {
FILE* LogFile()
{
    static FILE* f = [] {
        const char* path = std::getenv("PMR_ENH_MENU_LOG");
        return path && *path ? std::fopen(path, "w") : nullptr;
    }();
    return f;
}
unsigned long long LogMs()
{
    static const auto t0 = std::chrono::steady_clock::now();
    return (unsigned long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
}
}

bool MenuLogEnabled()
{
    return LogFile() != nullptr;
}

void MenuLog(const char* fmt, ...)
{
    FILE* f = LogFile();
    if (!f)
        return;
    std::fprintf(f, "%8llu ", LogMs());
    va_list ap;
    va_start(ap, fmt);
    std::vfprintf(f, fmt, ap);
    va_end(ap);
    std::fputc('\n', f);
    std::fflush(f);
}
#else
bool MenuLogEnabled()
{
    return false;
}
void MenuLog(const char*, ...) {}
#endif

bool Unchanged(uint32_t code, uint32_t index, uint32_t value)
{
    switch (code) {
    case options::kWindowMode:
    case options::kResolution:
    case options::kVSync:
    case options::kFrameCap:
    case options::kHudScale:
    case options::kLanguage:
    case options::kCheatUnlock:
    case options::kSplitScreenContent: {
        uint32_t now = 0;
        return options::HandleGet(code, index, &now) && now == value;
    }
    default:
        return false;
    }
}

void NoteSetCodeVariable(uint32_t code, uint32_t index, uint32_t value, bool handled)
{
    if (!handled || !MenuLogEnabled())
        return;
    const EnhancedSettings& s = Settings();
    uint32_t now = 0;
    options::HandleGet(code, index, &now);
    char text[64] = "";
    options::ValueText(code, now, text, sizeof text);
    MenuLog("set 0x%X[%u] = %u -> reads %u (%s) | windowMode %d size %dx%d resolution candidate %d frameCap %d (game lock %s) vsync %d "
            "hudScale %d language %s (Localize(\"Display\") = \"%s\") | confirm %s",
            code, index, value, now, text, (int)s.windowMode, s.width, s.height, options::ResolutionCandidate(), s.frameCap,
            GameFrameLockFor(s.frameCap) ? "on" : "lifted", s.vsync, s.hudScale, language::LanguageSettingName(language::Current()),
            language::Localize("Display"), GetDisplayConfirm().Remembering() ? "series open" : "-");
}

void NoteDisplayResize(int width, int height)
{
    MenuLog("display resize handed to the game: %dx%d (settings %dx%d, window mode %d)", width, height, Settings().width,
            Settings().height, (int)Settings().windowMode);
}

void NoteHudScale(float factor, int screenHeight)
{
    static float last = -1.0f;
    if (factor == last || !MenuLogEnabled())
        return;
    last = factor;
    MenuLog("HUD scale factor in use: %.3f (HudScale %d, screen height %d)", factor, Settings().hudScale, screenHeight);
}

// defined below (the records)
void SyncResolutionRowsImpl();
bool ResolutionRowRecord(const void* element);

void SyncResolutionRows()
{
    SyncResolutionRowsImpl();
}

bool MenuElementDimmed(const void* element)
{
    return element && options::ResolutionFollowsWindow() && ResolutionRowRecord(element);
}

std::vector<int> RowsToHide(const std::vector<int>& rows, int controller, const std::vector<int>& keep)
{
    std::vector<int> hide;
    for (int r : rows)
        if (std::find(keep.begin(), keep.end(), r) == keep.end())
            hide.push_back(r);
    if (controller >= 0 && std::find(keep.begin(), keep.end(), controller) == keep.end() &&
        std::find(hide.begin(), hide.end(), controller) == hide.end())
        hide.push_back(controller);
    return hide;
}

// The page records (game/InterfaceRecords.h) in the layout the game reads them: the PC file's on x86-32, the 64-bit pack
// loader's natively (checked against the decomp's records in game/InterfaceRecordsCheck.cpp).
// Every offset and size below comes from those views, so the 32-bit build keeps the values it has always used (asserted
// at the end of the block) and the native build gets the translator's.
// The constants the 32-bit build always had stay `const size_t` objects; the ones added for the native build are
// enumerators, which are not objects, so a 32-bit -O0 (developer) object keeps its .rdata byte for byte.

namespace {

// ---- record layout (decomp InterfaceObject.cpp, gs_range2b.cpp, script_00454370.cpp; pmr/PackRecords_Script.h) --------

using iface::ActionRec;
using iface::ButtonInfoRec;
using iface::ConditionRec;
using iface::ElementRec;
using iface::LocalStringRec;
using iface::OpRec;
using iface::OpsRec;
using iface::PanelRec;
using iface::RuleRec;
using iface::SoundOpRec;
using iface::TextEntryRec;
using iface::TextListRec;
using iface::TextRec;
using iface::ValueRec;
using iface::VarOpRec;

// Script_Elements (0x64 bytes; natively 0x90)
const size_t kElName = offsetof(ElementRec, name);              // const char*
const size_t kElCond = offsetof(ElementRec, condition);         // condition record (CheckConditions 0x00455CE0)
const size_t kElKind = offsetof(ElementRec, kind);              // draw class: 1 text, 14 element manager
const size_t kElData = offsetof(ElementRec, data);              // class data (Script_Ele_Text*, manager grid)
const size_t kElSelectable = offsetof(ElementRec, selectable);
const size_t kElInfo = offsetof(ElementRec, buttonInfo);        // Script_Ele_Button_Info*
const size_t kElParent = offsetof(ElementRec, parent);          // int16
// Script_Ele_Text: +0 text kind (0 plain, 1 list chosen by a variable, 3 formatted number), +4 Script_Local_String*,
// +8 the list (kind 1), +0xC font / style link. A copy takes the word after the record too: InterfaceObject's text view
// reads it as "the mode-2 font" (+0x20; natively +0x30).
const size_t kTextSize = sizeof(TextRec) + sizeof(void*);
const size_t kTextLocal = offsetof(TextRec, string);
const size_t kTextList = offsetof(TextRec, list);
// List of a kind-1 text: { u32 count; {Script_Local_String*, u32} items[]; u8 enabled; u8; u16 variable }
const size_t kListSize = sizeof(TextListRec);
enum : size_t { kListItems = offsetof(TextListRec, entries) };
enum : size_t { kListVar = offsetof(TextListRec, variable) };
enum : size_t { kItemSize = sizeof(TextEntryRec) };
// Script_Ele_Button_Info: +0 priority, +1 / +2 the neighbours up / down (by priority), +3 / +4 left / right, +8 / +0xC
// variable operations per key (0x18 bytes each: u32 variable, u8 op[4], int value[4]), +0x10 / +0x18 action lists run
// on entering / on a key, +0x20 rules {count, rules}. A copy takes the record up to its last pointer (0x28; natively 0x48).
const size_t kInfoSize = offsetof(ButtonInfoRec, u28);
enum : size_t { kInfoUp = offsetof(ButtonInfoRec, up) };
enum : size_t { kInfoDown = offsetof(ButtonInfoRec, down) };
enum : size_t { kInfoKeyCount = offsetof(ButtonInfoRec, keyCount) };
enum : size_t { kInfoKeys = offsetof(ButtonInfoRec, keys) };
enum : size_t { kInfoRuleCount = offsetof(ButtonInfoRec, ruleCount) };
enum : size_t { kInfoRules = offsetof(ButtonInfoRec, rules) };
const size_t kVarOpSize = sizeof(VarOpRec);
enum : size_t { kVarOpOp = offsetof(VarOpRec, op) };
enum : size_t { kVarOpValue = offsetof(VarOpRec, value) };
// Rule (Script_Interface_Triggers): +0 trigger type (0xE confirm, 0xF back, 0x402 test), +0xC / +0x10 conditions,
// +0x14 / +0x18 actions.
const size_t kRuleSize = sizeof(RuleRec);
enum : size_t { kRuleTrigger = offsetof(RuleRec, trigger) };
enum : size_t { kRuleCondCount = offsetof(RuleRec, conditionCount) };
enum : size_t { kRuleConds = offsetof(RuleRec, conditions) };
enum : size_t { kRuleActCount = offsetof(RuleRec, actionCount) };
enum : size_t { kRuleActs = offsetof(RuleRec, actions) };
// Action (Script_Interface_Action): +0 type (1 = go to the page at +4), +0x18 sound sequence, +0x1C / +0x20 page-variable
// steps (a count and a 32-bit word natively).
const size_t kActionSize = sizeof(ActionRec);
enum : size_t { kActArg = offsetof(ActionRec, arg) };
enum : size_t { kActSound = offsetof(ActionRec, sound) };
enum : size_t { kActStepCount = offsetof(ActionRec, stepCount) };
enum : size_t { kActSteps = offsetof(ActionRec, steps) };
const uint32_t kTriggerConfirm = 0xE;
const uint32_t kTriggerBack = 0xF;
// Element manager grid data (Script_Ele_Panel; InterfaceObject's Grid46E4E0, 0x118 bytes, natively 0x120): the cell
// positions are written while the page is laid out, so every copy of a page gets its own.
const size_t kGridSize = offsetof(PanelRec, u118);
// The records a Confirm that sets a code variable is made of (SetCode): operation type 1's argument is the two pointers
// of a Script_Ele_SoundOp, the operation list the head of a Script_Ele_Actions_ARRAY.
enum : size_t { kSoundOpSize = offsetof(SoundOpRec, u08) };
enum : size_t { kOpsSize = offsetof(OpsRec, u08) };

#if UINTPTR_MAX == 0xFFFFFFFFu
static_assert(kElName == 0x00 && kElCond == 0x08 && kElKind == 0x13 && kElData == 0x18 && kElSelectable == 0x1C && kElInfo == 0x20 &&
              kElParent == 0x1E, "Script_Elements: the PC offsets");
static_assert(kTextSize == 0x24 && kTextLocal == 0x04 && kTextList == 0x08 && kListSize == 0x0C && kListItems == 4 && kListVar == 0xA &&
              kItemSize == 8, "Script_Ele_Text and its list: the PC offsets");
static_assert(kInfoSize == 0x28 && kInfoUp == 1 && kInfoDown == 2 && kInfoKeyCount == 8 && kInfoKeys == 0xC && kInfoRuleCount == 0x20 &&
              kInfoRules == 0x24 && kVarOpSize == 0x18 && kVarOpOp == 4 && kVarOpValue == 8, "Script_Ele_Button_Info: the PC offsets");
static_assert(kRuleSize == 0x1C && kRuleTrigger == 4 && kRuleCondCount == 0xC && kRuleConds == 0x10 && kRuleActCount == 0x14 &&
              kRuleActs == 0x18, "rules: the PC offsets");
static_assert(kActionSize == 0x24 && kActArg == 4 && kActSound == 0x18 && kActStepCount == 0x1C && kActSteps == 0x20,
              "actions: the PC offsets");
static_assert(kGridSize == 0x118 && kSoundOpSize == 8 && kOpsSize == 8 && sizeof(ConditionRec) == 12 && sizeof(LocalStringRec) == 16 &&
              sizeof(iface::CodeArgs) == 12 && sizeof(iface::CodeQuery) == 8 && sizeof(ValueRec) == 8 && sizeof(OpRec) == 12 &&
              offsetof(OpRec, type) == 4 && offsetof(OpRec, arg) == 8 && offsetof(ValueRec, value) == 4 &&
              offsetof(iface::CodeQuery, args) == 4, "the records the pages allocate: the PC sizes");
#endif

template <class T> T Rd(const void* base, size_t off)
{
    T v;
    std::memcpy(&v, (const uint8_t*)base + off, sizeof(T));
    return v;
}
template <class T> void Wr(void* base, size_t off, T v)
{
    std::memcpy((uint8_t*)base + off, &v, sizeof(T));
}

// Memory of the pages we build: kept for the whole run (the game holds pointers into it while a page shows).
class Arena
{
public:
    uint8_t* Alloc(size_t n)
    {
        m_blocks.emplace_back(new uint8_t[n ? n : 1]());
        return m_blocks.back().get();
    }
    uint8_t* Copy(const void* src, size_t n)
    {
        uint8_t* p = Alloc(n);
        if (src)
            std::memcpy(p, src, n);
        return p;
    }
    // A Script_Local_String: the text in the current language comes first (the rest stays zero).
    const void* LocalString(const std::string& text)
    {
        m_strings.push_back(text);
        uint8_t* p = Alloc(sizeof(LocalStringRec));
        Wr<const char*>(p, 0, m_strings.back().c_str());
        return p;
    }
    // One whose text lives elsewhere and may change (the Resolution row's window entry, options::WindowSizeText).
    const void* LocalStringRef(const char* text)
    {
        uint8_t* p = Alloc(sizeof(LocalStringRec));
        Wr<const char*>(p, 0, text);
        return p;
    }
    void Keep(iface::PageClone* c) { m_clones.emplace_back(c); }

private:
    std::vector<std::unique_ptr<uint8_t[]>> m_blocks;
    std::deque<std::string> m_strings;
    std::vector<std::unique_ptr<iface::PageClone>> m_clones;
};

Arena& Mem()
{
    static Arena a;
    return a;
}

const uint8_t* Elements(const iface::ScriptInterface* page)
{
    return (const uint8_t*)page->elements;
}

const char* ElName(const iface::ScriptInterface* page, int i)
{
    return Rd<const char*>(Elements(page) + i * iface::kElementSize, kElName);
}

int FindElement(const iface::ScriptInterface* page, const char* name)
{
    if (!page || !page->elements)
        return -1;
    for (uint32_t i = 0; i < page->elementCount && i < 256; i++) {
        const char* n = ElName(page, (int)i);
        if (n && std::strcmp(n, name) == 0)
            return (int)i;
    }
    return -1;
}

// The rows of an Options page (front end: Save / Load / Sound / Pac-Mobile Camera / Autosave / Widescreen / Controller /
// Tips; pause menu in a race: Sound Mode / Music / SFX / Pac-Mobile Camera / Autosave / Controller), read from the
// records: the children of the element manager `elementManager_options`, the console-only `..._Controller` row.
struct OptionsLayout
{
    const iface::ScriptInterface* page = nullptr;
    const void* elements = nullptr;   // to see a reloaded pack
    int manager = -1;
    int controller = -1;              // hidden on PC; becomes "Enhancements"
    int title = -1;                   // a plain text child of the manager that is not a row or a value ("OPTIONS")
    std::vector<int> rows;            // the other selectable children, in element (= screen) order
    std::vector<int> selectors;       // the rows with a value list stepped by left / right
    std::vector<int> bars;            // sprite children (slider bars)
    std::vector<int> value, var;      // per element: its value text / page variable (-1)
    const uint8_t* confirmRule = nullptr;    // a row's rule: confirm -> go to a page
    const uint8_t* confirmAction = nullptr;
    const uint8_t* backRule = nullptr;       // the page's rule: back -> go to a page (else made from confirmRule)
    const uint8_t* backAction = nullptr;
    const uint8_t* popRule = nullptr;        // the pause menu's: back -> pop (the pages it opens are pushed)
};

const uint8_t* Info(const iface::ScriptInterface* page, int el)
{
    return Rd<const uint8_t*>(Elements(page) + el * iface::kElementSize, kElInfo);
}

// The page variable a selector row steps with left / right (its variable operation that is not a "set").
int SelectorVar(const iface::ScriptInterface* page, int el)
{
    const uint8_t* info = Info(page, el);
    if (!info)
        return -1;
    uint32_t n = Rd<uint32_t>(info, kInfoKeyCount);
    const uint8_t* ops = Rd<const uint8_t*>(info, kInfoKeys);
    for (uint32_t k = 0; ops && k < n; k++) {
        const uint8_t* o = ops + k * kVarOpSize;
        if (o[kVarOpOp + 2] != 4 && o[kVarOpOp + 3] != 4 && (Rd<int>(o, kVarOpValue + 8) != 0 || Rd<int>(o, kVarOpValue + 12) != 0))
            return (int)Rd<uint32_t>(o, 0);
    }
    return -1;
}

// The text element that shows page variable `var` from a list.
int ValueElement(const iface::ScriptInterface* page, int var)
{
    for (uint32_t i = 0; i < page->elementCount; i++) {
        const uint8_t* e = Elements(page) + i * iface::kElementSize;
        if (e[kElKind] != 1)
            continue;
        const uint8_t* t = Rd<const uint8_t*>(e, kElData);
        if (!t || t[0] != 1)
            continue;
        const uint8_t* list = Rd<const uint8_t*>(t, kTextList);
        if (list && Rd<uint16_t>(list, kListVar) == var)
            return (int)i;
    }
    return -1;
}

uint32_t VarCode(const iface::ScriptInterface* page, int var)
{
    if (!page->vars || var < 0 || (uint32_t)var >= page->vars->count)
        return 0;
    const iface::VarDef& d = page->vars->defs[var];
    if (d.kind != iface::kVarCode || !d.payload)
        return 0;
    return ((const iface::CodeQuery*)d.payload)->code;
}

// The first rule of `info` / of a page with trigger `type` and one "go to page" action.
bool GoToRule(uint32_t count, const uint8_t* rules, uint32_t type, const uint8_t** rule, const uint8_t** action)
{
    for (uint32_t i = 0; rules && i < count; i++) {
        const uint8_t* r = rules + i * kRuleSize;
        const uint8_t* a = Rd<const uint8_t*>(r, kRuleActs);
        if (Rd<uint32_t>(r, 0) == type && Rd<uint32_t>(r, kRuleActCount) == 1 && a && a[0] == 1 && Rd<const void*>(a, kActArg)) {
            *rule = r;
            *action = a;
            return true;
        }
    }
    return false;
}

bool EndsWith(const char* s, const char* tail)
{
    size_t n = std::strlen(s), m = std::strlen(tail);
    return n >= m && std::strcmp(s + n - m, tail) == 0;
}

bool ReadLayout(const iface::ScriptInterface* page, OptionsLayout* o)
{
    if (!page || !page->elements || !page->vars || page->elementCount > 256)
        return false;
    o->page = page;
    o->elements = page->elements;
    o->manager = FindElement(page, "elementManager_options");
    if (o->manager < 0 || Elements(page)[o->manager * iface::kElementSize + kElKind] != 14)
        return false;
    int n = (int)page->elementCount;
    o->value.assign(n, -1);
    o->var.assign(n, -1);
    std::vector<bool> isValue(n, false);
    for (int i = 0; i < n; i++) {
        const uint8_t* e = Elements(page) + i * iface::kElementSize;
        if (Rd<int16_t>(e, kElParent) != o->manager || !e[kElSelectable] || !Rd<const void*>(e, kElInfo))
            continue;
        const char* name = ElName(page, i);
        if (name && EndsWith(name, "_Controller")) {
            o->controller = i;
            continue;
        }
        o->rows.push_back(i);
        int v = SelectorVar(page, i);
        int val = v >= 0 ? ValueElement(page, v) : -1;
        if (v < 0) {   // pause menu: left / right are rules running scripts; the value is the next list text
            for (int j = i + 1; j < n; j++) {
                const uint8_t* f = Elements(page) + j * iface::kElementSize;
                if (Rd<int16_t>(f, kElParent) != o->manager || f[kElSelectable])
                    break;
                const uint8_t* t = Rd<const uint8_t*>(f, kElData);
                const uint8_t* list = f[kElKind] == 1 && t && t[0] == 1 ? Rd<const uint8_t*>(t, kTextList) : nullptr;
                if (list) {
                    v = Rd<uint16_t>(list, kListVar);
                    val = j;
                    break;
                }
            }
        }
        if (val >= 0 && VarCode(page, v)) {
            o->var[i] = v;
            o->value[i] = val;
            isValue[val] = true;
            o->selectors.push_back(i);
        }
        const uint8_t* info = Info(page, i);
        if (!o->confirmRule)
            GoToRule(Rd<uint32_t>(info, kInfoRuleCount), Rd<const uint8_t*>(info, kInfoRules), kTriggerConfirm, &o->confirmRule, &o->confirmAction);
    }
    if (o->controller >= 0 && !o->confirmRule) {
        const uint8_t* info = Info(page, o->controller);
        GoToRule(Rd<uint32_t>(info, kInfoRuleCount), Rd<const uint8_t*>(info, kInfoRules), kTriggerConfirm, &o->confirmRule, &o->confirmAction);
    }
    for (int i = 0; i < n; i++) {
        const uint8_t* e = Elements(page) + i * iface::kElementSize;
        if (Rd<int16_t>(e, kElParent) != o->manager || e[kElSelectable])
            continue;
        if (e[kElKind] == 0) {   // a slider bar and what hangs on it
            o->bars.push_back(i);
            for (int j = i + 1; j < n; j++)
                if (Rd<int16_t>(Elements(page) + j * iface::kElementSize, kElParent) == i)
                    o->bars.push_back(j);
        }
        const uint8_t* t = Rd<const uint8_t*>(e, kElData);
        if (e[kElKind] == 1 && !isValue[i] && t && t[0] == 0 && o->title < 0)
            o->title = i;
    }
    GoToRule(page->ruleCount, (const uint8_t*)page->rules, kTriggerBack, &o->backRule, &o->backAction);
    if (!o->backRule) {   // the pause menu's Options page goes back by popping (action type 2): our pages too
        for (uint32_t k = 0; page->rules && k < page->ruleCount; k++) {
            const uint8_t* r = (const uint8_t*)page->rules + k * kRuleSize;
            const uint8_t* a = Rd<const uint8_t*>(r, kRuleActs);
            if (Rd<uint32_t>(r, 0) == kTriggerBack && Rd<uint32_t>(r, kRuleActCount) == 1 && a && a[0] == 2)
                o->popRule = r;
        }
        if (!o->popRule)
            return false;
    }
    return o->controller >= 0 && o->rows.size() >= 4 && o->selectors.size() >= 3 && o->confirmRule;
}

// ---- building a page -----------------------------------------------------------------------------------------------

struct Row
{
    int el = -1;                       // the row (selectable text element)
    int value = -1;                    // selector: its value text
    int var = -1;                      // selector: its page variable
    std::string label;                 // our text
    uint32_t code = 0;                 // selector: enhancement code variable
    const void* opens = nullptr;       // button: the page Confirm opens
    uint32_t setCode = 0;              // button: the code variable Confirm sets (to setValue), instead of opening a page
    uint32_t setValue = 0;
};

class PageBuilder
{
public:
    PageBuilder(const OptionsLayout& o) : m_o(o), m_clone(new iface::PageClone(o.page))
    {
        Mem().Keep(m_clone);
        m_h = const_cast<iface::ScriptInterface*>(m_clone->Script());
        m_els = Mem().Copy(o.page->elements, o.page->elementCount * iface::kElementSize);
        m_h->elements = m_els;
        // The manager lays its children out into its grid record while the page is drawn: own copy.
        uint8_t* m = El(o.manager);
        Wr<void*>(m, kElData, Mem().Copy(Rd<const void*>(m, kElData), kGridSize));
    }
    const iface::ScriptInterface* Script() const { return m_h; }

    void Hide(int el)
    {
        uint8_t* cond = Mem().Alloc(sizeof(ConditionRec));   // type 0 ("all"), no terms: true -> hidden
        Wr<void*>(El(el), kElCond, cond);
        El(el)[kElSelectable] = 0;
    }
    void Show(int el)
    {
        uint8_t* cond = Mem().Alloc(sizeof(ConditionRec));
        cond[0] = 1;                       // type 1 (all, inverted), no terms: shown
        Wr<void*>(El(el), kElCond, cond);
    }
    void Label(int el, const std::string& text)
    {
        uint8_t* t = Mem().Copy(Rd<const void*>(El(el), kElData), kTextSize);
        Wr<const void*>(t, kTextLocal, Mem().LocalString(text));
        Wr<void*>(El(el), kElData, t);
    }
    // A label whose text lives elsewhere and may change before the page is created again (the hub's Cheats row).
    void LabelRef(int el, const char* text)
    {
        uint8_t* t = Mem().Copy(Rd<const void*>(El(el), kElData), kTextSize);
        Wr<const void*>(t, kTextLocal, Mem().LocalStringRef(text));
        Wr<void*>(El(el), kElData, t);
    }
    void ValueList(int el, int var, const std::vector<std::string>& texts)
    {
        std::vector<const void*> strings;
        for (const std::string& t : texts)
            strings.push_back(Mem().LocalString(t));
        ValueStrings(el, var, strings);
    }
    void ValueStrings(int el, int var, const std::vector<const void*>& strings)
    {
        const uint8_t* orig = Rd<const uint8_t*>(El(el), kElData);
        uint8_t* t = Mem().Copy(orig, kTextSize);
        uint8_t* list = Mem().Copy(Rd<const void*>(orig, kTextList), kListSize);
        uint8_t* items = Mem().Alloc(kItemSize * (strings.empty() ? 1 : strings.size()));
        for (size_t i = 0; i < strings.size(); i++)
            Wr<const void*>(items, kItemSize * i, strings[i]);
        Wr<uint32_t>(list, 0, (uint32_t)strings.size());
        Wr<void*>(list, kListItems, items);
        Wr<uint16_t>(list, kListVar, (uint16_t)var);
        Wr<void*>(t, kTextList, list);
        Wr<void*>(El(el), kElData, t);
    }
    // Own button record: only the selector's own variable operation (no "options changed" flag: these settings
    // are not in the profile save), and a confirm rule for a button row.
    void Button(const Row& r)
    {
        const uint8_t* orig = Rd<const uint8_t*>(El(r.el), kElInfo);
        uint8_t* info = Mem().Copy(orig, kInfoSize);
        Wr<uint32_t>(info, kInfoKeyCount, 0);
        Wr<void*>(info, kInfoKeys, nullptr);
        if (r.var >= 0) {
            uint32_t n = Rd<uint32_t>(orig, kInfoKeyCount);
            const uint8_t* ops = Rd<const uint8_t*>(orig, kInfoKeys);
            for (uint32_t k = 0; k < n; k++)
                if (Rd<uint32_t>(ops + k * kVarOpSize, 0) == (uint32_t)r.var) {
                    Wr<uint32_t>(info, kInfoKeyCount, 1);
                    Wr<void*>(info, kInfoKeys, Mem().Copy(ops + k * kVarOpSize, kVarOpSize));
                }
            if (!Rd<uint32_t>(info, kInfoKeyCount)) {   // pause menu rows step by script rules: the front end's operation
                uint8_t* op = Mem().Alloc(kVarOpSize);   // left: subtract 1, right: add 1 (the variable wraps)
                Wr<uint32_t>(op, 0, (uint32_t)r.var);
                op[kVarOpOp + 2] = 1;
                Wr<int>(op, kVarOpValue + 8, 1);
                Wr<int>(op, kVarOpValue + 12, 1);
                Wr<uint32_t>(info, kInfoKeyCount, 1);
                Wr<void*>(info, kInfoKeys, op);
            }
        }
        Wr<uint32_t>(info, kInfoRuleCount, 0);
        Wr<void*>(info, kInfoRules, nullptr);
        if (r.opens) {
            Wr<uint32_t>(info, kInfoRuleCount, 1);
            Wr<void*>(info, kInfoRules, GoTo(m_o.confirmRule, m_o.confirmAction, r.opens));
        } else if (r.setCode) {
            Wr<uint32_t>(info, kInfoRuleCount, 1);
            Wr<void*>(info, kInfoRules, SetCode(m_o.confirmRule, m_o.confirmAction, r.setCode, r.setValue));
        }
        Wr<void*>(El(r.el), kElInfo, info);
    }
    void Link(int el, int up, int down)
    {
        uint8_t* info = Rd<uint8_t*>(El(el), kElInfo);
        info[kInfoUp] = Priority(up);
        info[kInfoDown] = Priority(down);
    }
    void BackTo(const void* page)
    {
        m_h->ruleCount = 1;
        if (m_o.popRule) {   // pop back to the page that opened this one
            m_h->rules = Mem().Copy(m_o.popRule, kRuleSize);
            return;
        }
        m_h->rules = GoTo(m_o.backRule, m_o.backAction, page);
    }
    bool Retarget(int var, uint32_t code, int count)
    {
        return m_clone->Retarget(VarCode(m_o.page, var), code, count, true) == 1;
    }
    void SetDynamic(int var) { m_clone->SetDynamic(VarCode(m_h, var)); }
    uint8_t Priority(int el) { return Rd<const uint8_t*>(El(el), kElInfo)[0]; }
    uint8_t* Record(int el) { return El(el); }

private:
    uint8_t* El(int i) { return m_els + i * iface::kElementSize; }
    static uint8_t* GoTo(const uint8_t* rule, const uint8_t* action, const void* page)
    {
        uint8_t* r = Mem().Copy(rule, kRuleSize);
        uint8_t* a = Mem().Copy(action, kActionSize);
        Wr<const void*>(a, kActArg, page);
        Wr<uint32_t>(r, kRuleCondCount, 0);
        Wr<void*>(r, kRuleConds, nullptr);
        Wr<uint32_t>(r, kRuleActCount, 1);
        Wr<void*>(r, kRuleActs, a);
        return r;
    }
    // Confirm sets a code variable: action type 11 runs a list of slot operations (InterfaceManager_Process::ButtonAction
    // 0x00458F60 case 11 -> ExecuteActions 0x00457360), and operation type 1 calls
    // GameSettings_Process::SetCodeVariable(code, a, value, owner, b) - through the code-variables hook for ours.
    static uint8_t* SetCode(const uint8_t* rule, const uint8_t* action, uint32_t code, uint32_t value)
    {
        uint8_t* args = Mem().Alloc(sizeof(iface::CodeArgs));   // {u8 aIsVar, bIsVar, pad[2]; int a, b}: index 0
        uint8_t* def = Mem().Alloc(sizeof(iface::CodeQuery));   // {u32 code; args*}
        Wr<uint32_t>(def, offsetof(iface::CodeQuery, code), code);
        Wr<void*>(def, offsetof(iface::CodeQuery, args), args);
        uint8_t* val = Mem().Alloc(sizeof(ValueRec));          // {u8 isVar, pad[3]; u32 value}
        Wr<uint32_t>(val, offsetof(ValueRec, value), value);
        uint8_t* arg = Mem().Alloc(kSoundOpSize);              // {def*, value*}
        Wr<void*>(arg, offsetof(SoundOpRec, query), def);
        Wr<void*>(arg, offsetof(SoundOpRec, value), val);
        uint8_t* op = Mem().Alloc(sizeof(OpRec));              // {u32; u16 type; pad[2]; void* arg}
        Wr<uint16_t>(op, offsetof(OpRec, type), 1);
        Wr<void*>(op, offsetof(OpRec, arg), arg);
        uint8_t* ops = Mem().Alloc(kOpsSize);                  // {u32 count; op*}
        Wr<uint32_t>(ops, offsetof(OpsRec, count), 1);
        Wr<void*>(ops, offsetof(OpsRec, ops), op);
        uint8_t* r = Mem().Copy(rule, kRuleSize);
        uint8_t* a = Mem().Copy(action, kActionSize);   // keeps the original's confirm sound (+0x18)
        a[0] = 11;
        a[1] = 0;
        Wr<void*>(a, kActArg, ops);
        Wr<uint32_t>(a, kActStepCount, 0);   // no page-variable steps
        Wr<iface::ActionStepsWord>(a, kActSteps, iface::ActionStepsWord());
        Wr<uint32_t>(r, kRuleCondCount, 0);
        Wr<void*>(r, kRuleConds, nullptr);
        Wr<uint32_t>(r, kRuleActCount, 1);
        Wr<void*>(r, kRuleActs, a);
        return r;
    }

    const OptionsLayout& m_o;
    iface::PageClone* m_clone;
    iface::ScriptInterface* m_h;
    uint8_t* m_els;
};

std::vector<std::string> ValueTexts(uint32_t code)
{
    std::vector<std::string> v;
    int n = options::ValueCount(code);
    for (int i = 0; i < n; i++) {
        char buf[64];
        if (!options::ValueText(code, (uint32_t)i, buf, sizeof buf))
            std::snprintf(buf, sizeof buf, "%d", i);
        v.push_back(buf);
    }
    return v;
}

// A page with up to three selectors (in the original's selector rows) and Back to `back`.
struct Selector
{
    const char* label;
    uint32_t code;
};

std::string Upper(const char* t)
{
    std::string u(t);
    for (char& c : u)
        if (c >= 'a' && c <= 'z')
            c = (char)(c - 'a' + 'A');
    return u;
}

// Hides the rows of `o` not in `keep` (with their value texts), the slider bars and the controller row unless it is
// kept (RowsToHide); the title (pause menu: "OPTIONS") shows `title`.
void HideUnused(PageBuilder& b, const OptionsLayout& o, const std::vector<int>& keep, const char* title)
{
    for (int r : RowsToHide(o.rows, o.controller, keep)) {
        b.Hide(r);
        if (r != o.controller && o.value[r] >= 0)
            b.Hide(o.value[r]);
    }
    for (int bar : o.bars)
        b.Hide(bar);
    if (o.title >= 0)
        b.Label(o.title, Upper(title));
}

void LinkRows(PageBuilder& b, const std::vector<int>& rows)
{
    for (size_t i = 0; i < rows.size(); i++)
        b.Link(rows[i], rows[(i + rows.size() - 1) % rows.size()], rows[(i + 1) % rows.size()]);
}

// The Resolution rows of the built Display pages (front end and pause menu): the row's and its value's element
// records (in our page copies). Windowed, the window size is the resolution: the row is made not selectable (the menu
// reads the record's flag when it moves) and both texts are drawn dimmed (hooks::MenuElementDimmed).
struct ResolutionRow
{
    uint8_t* row = nullptr;
    uint8_t* value = nullptr;
};
std::vector<ResolutionRow>& ResolutionRows()
{
    static std::vector<ResolutionRow> v;
    return v;
}

const iface::ScriptInterface* BuildSelectorPage(const OptionsLayout& o, const char* title, const std::vector<Selector>& sel,
                                                const void* back)
{
    PageBuilder b(o);
    std::vector<int> rows(o.selectors.begin(), o.selectors.begin() + (std::min)(sel.size(), o.selectors.size()));
    HideUnused(b, o, rows, title);
    for (size_t i = 0; i < rows.size(); i++) {
        Row r;
        r.el = rows[i];
        r.value = o.value[r.el];
        r.var = o.var[r.el];
        r.code = sel[i].code;
        std::vector<std::string> values = ValueTexts(sel[i].code);
        const bool resolution = r.code == options::kResolution;
        if (resolution)
            r.setCode = options::kResolutionApply;   // left / right pick a candidate, Confirm applies it
        b.Show(r.el);
        b.Show(r.value);
        b.Label(r.el, sel[i].label);
        if (resolution) {   // the last entry is the window's size, a text that follows the window
            std::vector<const void*> strings;
            for (size_t k = 0; k + 1 < values.size(); k++)
                strings.push_back(Mem().LocalString(values[k]));
            strings.push_back(Mem().LocalStringRef(options::WindowSizeText()));
            b.ValueStrings(r.value, r.var, strings);
        } else {
            b.ValueList(r.value, r.var, values);
        }
        b.Button(r);
        if (!b.Retarget(r.var, r.code, (int)values.size()))
            MenuLog("page %s: variable %d not re-targeted", title, r.var);
        if (resolution) {
            b.SetDynamic(r.var);   // re-read on every refresh: the candidate, the window size, the window mode
            ResolutionRow rr;
            rr.row = b.Record(r.el);
            rr.value = b.Record(r.value);
            ResolutionRows().push_back(rr);
            MenuLog("page %s: row 'Resolution' sets 0x%X on Confirm (left / right only choose)", title, options::kResolutionApply);
        }
        MenuLog("page %s: row '%s' code 0x%X, %d values (page variable %d)", title, sel[i].label, sel[i].code, (int)values.size(),
                r.var);
    }
    LinkRows(b, rows);
    b.BackTo(back);
    MenuLog("page %s built: %p", title, (const void*)b.Script());
    return b.Script();
}

} // namespace

void SyncResolutionRowsImpl()
{
    const uint8_t selectable = options::ResolutionFollowsWindow() ? 0 : 1;
    for (ResolutionRow& r : ResolutionRows())
        if (r.row[kElSelectable] != selectable) {
            r.row[kElSelectable] = selectable;
            MenuLog("Resolution row %p: %s", (void*)r.row, selectable ? "selectable (fullscreen / borderless)"
                                                                       : "not selectable, dimmed (windowed: the window size)");
        }
}

bool ResolutionRowRecord(const void* element)
{
    for (const ResolutionRow& r : ResolutionRows())
        if (element == r.row || element == r.value)
            return true;
    return false;
}

namespace {

struct Built
{
    OptionsLayout layout;
    const iface::ScriptInterface* options = nullptr;   // the copy registered in place of the original
    const iface::ScriptInterface* hub = nullptr;
    const iface::ScriptInterface* pages[5] = {};   // Display, Frame Rate, HUD Size, Language, Cheats (Controls: our own screen)
    std::set<const void*> ours;
};

std::deque<Built>& BuiltPages()
{
    static std::deque<Built> v;
    return v;
}

void LogValues(const char* when)
{
    if (!MenuLogEnabled())
        return;
    static const uint32_t codes[] = { options::kWindowMode, options::kResolution, options::kFrameCap,
                                      options::kVSync, options::kHudScale, options::kLanguage, options::kCheatUnlock,
                                      options::kSplitScreenContent };
    std::string line;
    for (uint32_t c : codes) {
        uint32_t v = 0;
        options::HandleGet(c, 0, &v);
        char buf[64] = "";
        options::ValueText(c, v, buf, sizeof buf);
        char item[128];
        std::snprintf(item, sizeof item, " 0x%X=%u(%s)", c, v, buf);
        line += item;
    }
    const EnhancedSettings& s = Settings();
    MenuLog("values %s:%s | settings windowMode %d size %dx%d frameCap %d vsync %d hudScale %d language %s (shown %s)",
            when, line.c_str(), (int)s.windowMode, s.width, s.height, s.frameCap, s.vsync, s.hudScale,
            language::LanguageSettingName(s.language), language::LanguageSettingName(language::Current()));
}

// The hub's Cheats row: "Cheats", or "Cheats (On)" while a cheat is on (the hub is created again every time it opens,
// so the row shows the state when the player comes back from the Cheats page).
char g_cheatsLabel[32] = "Cheats";
void RefreshCheatsLabel()
{
    std::snprintf(g_cheatsLabel, sizeof g_cheatsLabel, "%s", Settings().cheats.Any() ? "Cheats (On)" : "Cheats");
}

void Build(const OptionsLayout& o)
{
    BuiltPages().emplace_back();
    Built& bp = BuiltPages().back();
    bp.layout = o;
    const OptionsLayout& L = bp.layout;
    // The hub first (the pages go back to it), then the pages, then the hub's rows (they open the pages).
    PageBuilder hub(L);
    bp.hub = hub.Script();
    bp.pages[0] = BuildSelectorPage(L, "Display",
                                    { { "Window Mode", options::kWindowMode }, { "Resolution", options::kResolution } },
                                    bp.hub);
    // Split-Screen Content (game/SplitScreenContent.h) is the page's third row: what the original cut from 2-4 player
    // races for the consoles' frame rate.
    bp.pages[1] = BuildSelectorPage(L, "Frame Rate", { { "Frame Rate Limit", options::kFrameCap }, { "V-Sync", options::kVSync },
                                                       { "Split-Screen Content", options::kSplitScreenContent } },
                                    bp.hub);
    bp.pages[2] = BuildSelectorPage(L, "HUD Size", { { "HUD Size", options::kHudScale } }, bp.hub);
    bp.pages[3] = BuildSelectorPage(L, "Language", { { "Language", options::kLanguage } }, bp.hub);
    bp.pages[4] = BuildSelectorPage(L, "Cheats", { { "Unlock", options::kCheatUnlock } }, bp.hub);
    const int pageCount = 6;   // the four pages, the Controls screen (game/ControlsScreen.h) and Cheats
    // Hub rows: the button rows first (front end: Save / Load / Sound / Tips), then the others, in screen order.
    std::vector<int> rows;
    for (int r : L.rows)
        if (L.value[r] < 0 && (int)rows.size() < pageCount)
            rows.push_back(r);
    for (int r : L.rows)
        if (L.value[r] >= 0 && (int)rows.size() < pageCount)
            rows.push_back(r);
    std::sort(rows.begin(), rows.end());
    // Front end only: the console-only controller row becomes "Game Files", the game-files screen (add a PSP copy
    // later; options::kManageContent). Not in a race: the pause menu has no such row.
    const bool gameFiles = !L.popRule && L.controller >= 0 &&
                           std::find(rows.begin(), rows.end(), L.controller) == rows.end();
    // The pause menu's Options page has five rows: its controller row (no Game Files there) becomes Cheats.
    if ((int)rows.size() == pageCount - 1 && L.popRule && L.controller >= 0 &&
        std::find(rows.begin(), rows.end(), L.controller) == rows.end())
        rows.push_back(L.controller);
    std::vector<int> keep(rows);
    if (gameFiles) {
        keep.push_back(L.controller);
        std::sort(keep.begin(), keep.end());
    }
    std::sort(keep.begin(), keep.end());
    HideUnused(hub, L, keep, "Enhancements");
    const char* labels[6] = { "Display", "Frame Rate", "HUD Size", "Language", "Controls", "Cheats" };
    RefreshCheatsLabel();
    for (int i = 0; i < (int)rows.size(); i++) {
        Row r;
        r.el = rows[i];
        if (i < 4)
            r.opens = bp.pages[i];
        else if (i == 5)
            r.opens = bp.pages[4];
        else {   // Controls: Confirm opens our own screen over the menu (options::kControlsScreen)
            r.setCode = options::kControlsScreen;
            r.setValue = 1;
        }
        if (L.value[r.el] >= 0)
            hub.Hide(L.value[r.el]);   // a selector row used as a button
        hub.Show(r.el);
        if (i == 5)
            hub.LabelRef(r.el, g_cheatsLabel);
        else
            hub.Label(r.el, labels[i]);
        hub.Button(r);
    }
    if (rows.size() >= 6)
        MenuLog("page Enhancements: button 'Cheats' opens the Cheats page%s", rows[5] == L.controller ? " (the controller row)" : "");
    if (rows.size() >= 5)
        MenuLog("page Enhancements: button 'Controls' sets 0x%X (the Controls screen)", options::kControlsScreen);
    if (gameFiles) {
        Row r;
        r.el = L.controller;
        r.setCode = options::kManageContent;
        r.setValue = 1;
        hub.Show(r.el);
        hub.Label(r.el, "Game Files");
        hub.Button(r);
        MenuLog("page Enhancements: button 'Game Files' sets 0x%X (the controller row)", options::kManageContent);
    }
    LinkRows(hub, keep);
    hub.BackTo(o.page);   // the original Options page: the overlay creates our copy
    MenuLog("page Enhancements built: %p (Display %p, Frame Rate %p, HUD Size %p, Language %p, Cheats %p)", (const void*)bp.hub,
            (const void*)bp.pages[0], (const void*)bp.pages[1], (const void*)bp.pages[2], (const void*)bp.pages[3],
            (const void*)bp.pages[4]);
    // The Options page: the console-only controller row becomes "Enhancements" (its neighbours stay the original's;
    // the menu steps over the rows the PC hides).
    PageBuilder opt(L);
    Row e;
    e.el = L.controller;
    e.opens = bp.hub;
    opt.Show(e.el);
    opt.Label(e.el, "Enhancements");
    opt.Button(e);
    bp.options = opt.Script();
    bp.ours = { bp.options, bp.hub, bp.pages[0], bp.pages[1], bp.pages[2], bp.pages[3], bp.pages[4] };
    RegisterInterfaceOverlay(o.page, bp.options);
    MenuLog("overlay registered: Options %p -> %p (rows %d, selectors %d, controller el %d, title el %d, back rule %s)",
            (const void*)o.page, (const void*)bp.options, (int)L.rows.size(), (int)L.selectors.size(), L.controller, L.title,
            L.popRule ? "pop" : "go to");
    LogValues("at build");
}

#if PMR_ENH_DEVELOPER
// ---- PMR_ENH_MENU_DUMP=1: every page CreateInterface is asked for, as far as the records are known ------------------

bool Readable(const void* p, size_t n)
{
    if (!p || (uintptr_t)p < 0x10000)
        return false;
#ifdef _WIN32
    return !IsBadReadPtr(p, n);
#else
    (void)n;
    return true;
#endif
}

const char* Str(const void* p)
{
    const char* s = (const char*)p;
    for (int i = 0; i < 120; i++) {
        if (!Readable(s + i, 1))
            return "<bad>";
        if (!s[i])
            return s;
        if ((unsigned char)s[i] < 0x20)
            return "<bin>";
    }
    return "<long>";
}

void Hex(FILE* f, const void* p, size_t n)
{
    if (!Readable(p, n)) {
        std::fprintf(f, "<unreadable>");
        return;
    }
    const uint8_t* b = (const uint8_t*)p;
    for (size_t i = 0; i < n; i++)
        std::fprintf(f, "%02x%s", b[i], (i % 4 == 3 && i + 1 < n) ? " " : "");
}

void DumpPage(const iface::ScriptInterface* sc, int depth);

void DumpActions(FILE* f, const char* what, uint32_t count, const void* acts, std::vector<const void*>* next)
{
    if (!count)
        return;
    std::fprintf(f, "      %s actions %u @%p\n", what, count, acts);
    if (count > 64 || !Readable(acts, count * kActionSize))
        return;
    for (uint32_t i = 0; i < count; i++) {
        const uint8_t* a = (const uint8_t*)acts + i * kActionSize;
        const void* script = Rd<const void*>(a, kActArg);
        std::fprintf(f, "        act type %u flags %u m2 %u script %p sound %p ops %u | ", a[0], a[1], Rd<uint16_t>(a, 2), script,
                     Rd<const void*>(a, kActSound), Rd<uint32_t>(a, kActStepCount));
        Hex(f, a, kActionSize);
        std::fprintf(f, "\n");
        if ((a[0] == 1 || a[0] == 32) && Readable(script, sizeof(iface::ScriptInterface)))
            next->push_back(script);
    }
}

void DumpRules(FILE* f, const char* what, uint32_t count, const void* rules, std::vector<const void*>* next)
{
    if (!count)
        return;
    std::fprintf(f, "    %s rules %u @%p\n", what, count, rules);
    if (count > 64 || !Readable(rules, count * kRuleSize))
        return;
    for (uint32_t i = 0; i < count; i++) {
        const uint8_t* r = (const uint8_t*)rules + i * kRuleSize;
        std::fprintf(f, "      rule %u type 0x%x trig %p conds %u actions %u | ", i, Rd<uint32_t>(r, 0), Rd<const void*>(r, kRuleTrigger),
                     Rd<uint32_t>(r, kRuleCondCount), Rd<uint32_t>(r, kRuleActCount));
        Hex(f, r, kRuleSize);
        std::fprintf(f, "\n");
        DumpActions(f, "rule", Rd<uint32_t>(r, kRuleActCount), Rd<const void*>(r, kRuleActs), next);
    }
}

void DumpPage(const iface::ScriptInterface* sc, int depth)
{
    static FILE* f = [] {
        const char* d = std::getenv("PMR_ENH_MENU_DUMP");
        const char* path = std::getenv("PMR_ENH_MENU_LOG");
        if (!d || *d != '1' || !path || !*path)
            return (FILE*)nullptr;
        return std::fopen((std::string(path) + ".dump").c_str(), "w");
    }();
    static std::set<const void*> seen;
    if (!f || !sc || seen.count(sc) || depth > 3 || !Readable(sc, sizeof(iface::ScriptInterface)))
        return;
    seen.insert(sc);
    std::vector<const void*> next;
    std::fprintf(f, "PAGE %p notify %u mode %u kind %u prio %u rules %u elements %u depth %d\n", (const void*)sc, sc->notify, sc->mode,
                 sc->kind, sc->priority, sc->ruleCount, sc->elementCount, depth);
    if (Readable(sc->vars, sizeof(iface::VarTable)) && sc->vars->count < 256 && Readable(sc->vars->defs, sc->vars->count * sizeof(iface::VarDef))) {
        for (uint32_t i = 0; i < sc->vars->count; i++) {
            const iface::VarDef& d = sc->vars->defs[i];
            std::fprintf(f, "  var %u '%s' kind %u wrap %u def %d min %d max %d dyn %u", i, Str(d.name), d.kind, d.wrap, d.defaultValue,
                         d.min, d.max, d.dynamic);
            if (d.kind == iface::kVarCode && Readable(d.payload, sizeof(iface::CodeQuery)))
                std::fprintf(f, " code 0x%x", ((const iface::CodeQuery*)d.payload)->code);
            std::fprintf(f, "\n");
        }
    }
    DumpRules(f, "page", sc->ruleCount, sc->rules, &next);
    const uint8_t* els = (const uint8_t*)sc->elements;
    if (sc->elementCount < 512 && Readable(els, sc->elementCount * iface::kElementSize)) {
        for (uint32_t i = 0; i < sc->elementCount; i++) {
            const uint8_t* e = els + i * iface::kElementSize;
            const uint8_t* data = Rd<const uint8_t*>(e, kElData);
            const uint8_t* info = Rd<const uint8_t*>(e, kElInfo);
            const uint8_t* cond = Rd<const uint8_t*>(e, kElCond);
            std::fprintf(f, "  el %u '%s' kind %u data %p sel %u parent %d cond %u/%u info %p\n", i, Str(Rd<const char*>(e, kElName)),
                         e[kElKind], (const void*)data, e[kElSelectable], Rd<int16_t>(e, kElParent), Readable(cond, 8) ? cond[0] : 255u,
                         Readable(cond, 8) ? Rd<uint32_t>(cond, offsetof(ConditionRec, count)) : 0u, (const void*)info);
            if (e[kElKind] == 1 && Readable(data, kTextSize)) {
                const void* ls = Rd<const void*>(data, kTextLocal);
                std::fprintf(f, "    text kind %u '%s'", data[0], Readable(ls, sizeof(void*)) ? Str(Rd<const char*>(ls, 0)) : "-");
                const uint8_t* list = Rd<const uint8_t*>(data, kTextList);
                if (data[0] == 1 && Readable(list, kListSize)) {
                    uint32_t n = Rd<uint32_t>(list, 0);
                    const uint8_t* items = Rd<const uint8_t*>(list, kListItems);
                    std::fprintf(f, " list var %u:", Rd<uint16_t>(list, kListVar));
                    for (uint32_t k = 0; k < n && k < 32 && Readable(items + k * kItemSize, kItemSize); k++) {
                        const void* id = Rd<const void*>(items + k * kItemSize, 0);
                        std::fprintf(f, " '%s'", Readable(id, sizeof(void*)) ? Str(Rd<const char*>(id, 0)) : "-");
                    }
                }
                std::fprintf(f, "\n");
            }
            if (e[kElSelectable] && Readable(info, kInfoSize)) {
                std::fprintf(f, "    button pr %u up %u down %u ops %u | ", info[0], info[kInfoUp], info[kInfoDown], Rd<uint32_t>(info, kInfoKeyCount));
                Hex(f, info, kInfoSize);
                std::fprintf(f, "\n");
                DumpRules(f, "button", Rd<uint32_t>(info, kInfoRuleCount), Rd<const void*>(info, kInfoRules), &next);
            }
        }
    }
    std::fflush(f);
    for (const void* n : next)
        DumpPage((const iface::ScriptInterface*)n, depth + 1);
}
#endif

} // namespace

void OnCreateInterface(const void* script)
{
    if (!script)
        return;
    const iface::ScriptInterface* page = (const iface::ScriptInterface*)script;
#if PMR_ENH_DEVELOPER
    DumpPage(page, 0);
#endif
    for (Built& b : BuiltPages()) {
        if (b.ours.count(script)) {
            const char* name = script == b.options ? "Options (copy)" : script == b.hub ? "Enhancements"
                               : script == b.pages[0] ? "Display" : script == b.pages[1] ? "Frame Rate"
                               : script == b.pages[2] ? "HUD Size" : script == b.pages[3] ? "Language" : "Cheats";
            if (script == b.hub)
                RefreshCheatsLabel();
            MenuLog("create page %s %p%s", name, script, script == b.hub ? (std::string(" (row '") + g_cheatsLabel + "')").c_str() : "");
            options::ResetResolutionCandidate();   // the Resolution row starts at the size in use
            LogValues("on page create");
            return;
        }
        if (b.layout.page == page) {
            // Already built for this page; a pack loaded again at the same address is checked by its elements, and
            // a released pack's overlay is dropped with it (DropInterfaceOverlays): then the page is built again.
            if (page->elements == b.layout.elements && OverlayFor(page) == b.options) {
                MenuLog("create page Options %p: the copy %p is created", script, (const void*)b.options);
                return;
            }
            if (OverlayFor(page) == b.options)
                RegisterInterfaceOverlay(page, nullptr);
            b.layout.page = nullptr;
            b.ours.clear();
            MenuLog("overlay dropped: page %p changed", script);
        }
    }
    // The Options page has a variable bound to code 0x847 (Pac-Mobile Camera); look closer only at such pages.
    if (!iface::QueriesCode(page, 0x847))
        return;
    OptionsLayout o;
    if (!ReadLayout(page, &o)) {
        MenuLog("page %p queries 0x847 but has not the Options rows: no enhancement pages", script);
        return;
    }
    Build(o);
}

} } }
