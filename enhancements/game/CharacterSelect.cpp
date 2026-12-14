#include "game/CharacterSelect.h"
#include "game/DevLog.h"
#include "game/OptionsOverlay.h"
#include "game/Settings.h"

#include <algorithm>
#include <cstddef>
#include <cstring>
#include <memory>
#include <string>

namespace pmr { namespace enh { namespace character_select {

using namespace iface;

namespace {

const ElementRec* ElementAt(const ScriptInterface* page, uint32_t i)
{
    return reinterpret_cast<const ElementRec*>(static_cast<const unsigned char*>(page->elements) + i * kElementSize);
}

const char* NameOf(const ElementRec* e)
{
    const char* name;   // the records are kElementSize apart: copy the pointer out
    std::memcpy(&name, reinterpret_cast<const unsigned char*>(e) + kElemName, sizeof(name));
    return name;
}

int FindElement(const ScriptInterface* page, const char* name)
{
    if (!page || !page->elements)
        return -1;
    for (uint32_t i = 0; i < page->elementCount; i++) {
        const char* n = NameOf(ElementAt(page, i));
        if (n && std::strcmp(n, name) == 0)
            return (int)i;
    }
    return -1;
}

// The page an interface element (draw class 6 / 7, Script_Ele_Interface: the page pointer first) shows.
const ScriptInterface* ChildPage(const ScriptInterface* page, int element)
{
    if (element < 0)
        return nullptr;
    const ElementRec* e = ElementAt(page, (uint32_t)element);
    if ((e->kind != 6 && e->kind != 7) || !e->data)
        return nullptr;
    return *static_cast<const ScriptInterface* const*>(e->data);
}

const uint32_t kPlayersCode = 0xDA;   // number_of_human_players

} // namespace

bool IsWheelContainer(const ScriptInterface* page)
{
    if (!page || FindElement(page, "player_2") >= 0)
        return false;
    const ScriptInterface* child = ChildPage(page, FindElement(page, "player_1"));
    return child && FindElement(child, "Character_Wheel_A") >= 0;
}

bool IsGridContainer2P(const ScriptInterface* page)
{
    if (!page || FindElement(page, "player_3") >= 0)
        return false;
    const ScriptInterface* grid = ChildPage(page, FindElement(page, "int_background"));
    return grid && FindElement(grid, "unselectedFace_16") >= 0 && FindElement(grid, "unselectedFace_14") >= 0 &&
           ChildPage(page, FindElement(page, "player_1")) && ChildPage(page, FindElement(page, "player_2"));
}

bool UseGrid(const ContentSet& content, bool definitiveMode)
{
    return definitiveMode && (content.Has(ContentItem::Mappy) || content.Has(ContentItem::MrDriller));
}

bool UseWheel17(const ContentSet& content, bool definitiveMode)
{
    return definitiveMode && content.Has(ContentItem::Mappy) && content.Has(ContentItem::MrDriller);
}

namespace {

const uint32_t kPspEvent = 4;   // the platform number of the PSP (game/PlatformBranch.h kPlatformPsp)

template <class T> T FieldAt(const unsigned char* record, size_t offset)
{
    T v;
    std::memcpy(&v, record + offset, sizeof(v));
    return v;
}

template <class T> void SetFieldAt(unsigned char* record, size_t offset, T v)
{
    std::memcpy(record + offset, &v, sizeof(v));
}

// The first position key of the element's event `value`, null when it has none.
const VectorKeyRec* EventPosition(const unsigned char* record, uint32_t value)
{
    const uint32_t n = FieldAt<uint32_t>(record, offsetof(ElementRec, eventCount));
    const EventRec* ev = FieldAt<const EventRec*>(record, offsetof(ElementRec, events));
    for (uint32_t j = 0; ev && j < n; j++) {
        if (ev[j].value != value || !ev[j].tracks)
            continue;
        const EventTracksRec* t = static_cast<const EventTracksRec*>(ev[j].tracks);
        if (t->positionCount && t->position)
            return static_cast<const VectorKeyRec*>(t->position);
    }
    return nullptr;
}

// A grid element: "unselectedFace_<kart>" (faces page) / "link_<kart>" (cursor page). Other elements have events
// numbered 4 too (the tags: kart 4's place), they keep their places.
bool IsGridElement(const char* name)
{
    const char* digits = nullptr;
    if (name && std::strncmp(name, "unselectedFace_", 15) == 0)
        digits = name + 15;
    else if (name && std::strncmp(name, "link_", 5) == 0)
        digits = name + 5;
    if (!digits || !*digits)
        return false;
    for (const char* d = digits; *d; d++)
        if (*d < '0' || *d > '9')
            return false;
    return true;
}

// "<n>P_Cursor_nonPSP" -> "<n>P_Cursor_PSP"; empty when the name is not a PC player tag.
std::string PspTagName(const char* name)
{
    static const char kSuffix[] = "P_Cursor_nonPSP";
    const size_t n = name ? std::strlen(name) : 0, s = sizeof(kSuffix) - 1;
    if (n != s + 1 || name[0] < '1' || name[0] > '4' || std::strcmp(name + 1, kSuffix) != 0)
        return std::string();
    return std::string(1, name[0]) + "P_Cursor_PSP";
}

} // namespace

PspGridLayout::PspGridLayout(const ScriptInterface* page)
    : m_original(page), m_originalElements(page ? page->elements : nullptr), m_script()
{
    if (!page || !page->elements)
        return;
    m_script = *page;
    const unsigned char* src = static_cast<const unsigned char*>(page->elements);
    m_elements.assign(src, src + page->elementCount * kElementSize);
    m_tracks.reserve(page->elementCount);
    m_keys.reserve(page->elementCount);
    for (uint32_t i = 0; i < page->elementCount; i++) {
        unsigned char* rec = &m_elements[i * kElementSize];
        // A player tag: the PSP tag's events (one position per kart, the PSP grid's).
        const char* name = NameOf(reinterpret_cast<const ElementRec*>(rec));
        const std::string tag = PspTagName(name);
        if (!tag.empty()) {
            const int psp = FindElement(page, tag.c_str());
            if (psp >= 0) {
                const unsigned char* p = src + psp * kElementSize;
                SetFieldAt(rec, offsetof(ElementRec, eventCount), FieldAt<uint32_t>(p, offsetof(ElementRec, eventCount)));
                SetFieldAt(rec, offsetof(ElementRec, events), FieldAt<void*>(p, offsetof(ElementRec, events)));
                m_tags++;
            }
            continue;
        }
        // A grid element: moved to its PSP place (every position key by the same offset).
        if (!IsGridElement(name))
            continue;
        const VectorKeyRec* target = EventPosition(rec, kPspEvent);
        const TracksRec* tr = FieldAt<const TracksRec*>(rec, offsetof(ElementRec, tracks));
        if (!target || !tr || !tr->positionCount || !tr->position)
            continue;
        const VectorKeyRec* keys = static_cast<const VectorKeyRec*>(tr->position);
        const float dx = target->value[0] - keys[0].value[0], dy = target->value[1] - keys[0].value[1];
        if (dx == 0.0f && dy == 0.0f)
            continue;
        m_keys.emplace_back(keys, keys + tr->positionCount);
        for (VectorKeyRec& k : m_keys.back()) {
            k.value[0] += dx;
            k.value[1] += dy;
        }
        m_tracks.push_back(*tr);
        m_tracks.back().position = m_keys.back().data();
        SetFieldAt<const void*>(rec, offsetof(ElementRec, tracks), &m_tracks.back());
        m_moved++;
    }
    m_script.elements = m_elements.data();
}

namespace {

struct State
{
    const ScriptInterface* wheel = nullptr;     // the PC wheel page (shown by the 1P container's player_1)
    const ScriptInterface* faces = nullptr;     // the face grid page
    const ScriptInterface* links = nullptr;     // the cursor page
    std::unique_ptr<Wheel17> wheel17;
    std::unique_ptr<PspGridLayout> facesLayout, linksLayout;
    // The wheel's models of slots 16 / 17: the file streaming's kart pack access (hook wheel-models), the Kart pack
    // records loaded for karts 14 / 16 (-1: none) and the number of wheel slots open.
    KartPackLoad load = nullptr;
    KartPackScript script = nullptr;
    KartPackRelease release = nullptr;
    int records[2] = { -1, -1 };
    int open = 0;
};

State& St()
{
    static State s;
    return s;
}

void LogWheel(const Wheel17& w)
{
    devlog::Printf("charselect wheel: 17 slots, wheel page %p -> %p (%u elements, %u variables, %u rules), stats page -> %p",
                   (const void*)w.Original(), (const void*)w.Script(), w.Script()->elementCount, w.Script()->vars->count,
                   w.Script()->ruleCount, (const void*)w.Stats());
    for (int s = 1; s <= kWheelSlots; s++)
        devlog::Printf("charselect wheel: slot %2d -> kart %u", s, (unsigned)w.KartOfSlot(s));
    for (const WheelPlace& p : w.Places())
        devlog::Printf("charselect wheel: place %c ring %2d angle %6.1f slot var %2d lock var %2d border (%.1f, %.1f) size %.1f "
                       "elements %d/%d/%d", p.letter, p.ring, p.angle, p.imageVar, p.lockVar, p.x, p.y, p.size, p.border,
                       p.locked, p.wheel);
}

const uint32_t kExtraKarts[2] = { 14, 16 };   // Mr. Driller, Mappy: the wheel's slots 16 / 17

// The wheel page is created: Mr. Driller's and Mappy's Kart pack entries are loaded and the model elements of slots
// 16 / 17 play their race motions.
void LoadWheelModels(State& s)
{
    if (!s.wheel17 || !s.wheel17->HasModels() || !s.load || !s.script || !s.release)
        return;
    for (int x = 0; x < 2; x++) {
        if (s.records[x] >= 0)
            continue;
        const int record = s.load(kExtraKarts[x]);
        const KartMotions m = record >= 0 ? FindKartMotions(s.script(record, kExtraKarts[x])) : KartMotions();
        if (record >= 0 && !m.Ok())
            s.release(record);
        if (!m.Ok() || !s.wheel17->SetModels(x, m)) {
            if (devlog::Enabled())
                devlog::Printf("charselect wheel models: kart %u: %s", (unsigned)kExtraKarts[x],
                               record < 0 ? "no Kart pack record (none free or the entry is missing)" : "no motions found");
            continue;
        }
        s.records[x] = record;
        if (devlog::Enabled()) {
            for (int sel = 0; sel < 2; sel++) {
                const ModelRec* model = s.wheel17->Model(x, sel != 0);
                for (uint32_t k = 0; model && k < model->count; k++) {
                    const void* clip = static_cast<const ModelClipRec*>(model->clips)[k].clip;
                    uint32_t shapes = 0, attached = 0;
                    MotionShapes(clip, &shapes, &attached);
                    devlog::Printf("charselect wheel models: element %d %s clip %u: kart %u, Kart pack record %d, motion %s "
                                   "(%u shapes, %u attached)", s.wheel17->ModelElement(x, sel != 0),
                                   static_cast<const ElementRec*>(s.wheel17->Script()->elements)[s.wheel17->ModelElement(x, sel != 0)].name,
                                   (unsigned)k, (unsigned)kExtraKarts[x], record, MotionName(clip), (unsigned)shapes,
                                   (unsigned)attached);
                }
            }
        }
    }
}

// The last wheel page is released (its model objects are released with it): the models are emptied and the Kart pack
// entries released.
void ReleaseWheelModels(State& s)
{
    if (s.wheel17)
        s.wheel17->ClearModels();
    for (int x = 0; x < 2; x++) {
        if (s.records[x] < 0)
            continue;
        if (s.release)
            s.release(s.records[x]);
        if (devlog::Enabled())
            devlog::Printf("charselect wheel models: kart %u: Kart pack record %d released", (unsigned)kExtraKarts[x], s.records[x]);
        s.records[x] = -1;
    }
}

// The pages the players page's rules open (action type 1, the page pointer in the action's argument).
void RuleTargets(const ScriptInterface* page, const ScriptInterface** wheel, const ScriptInterface** twoPlayer)
{
    for (uint32_t r = 0; r < page->ruleCount && page->rules; r++) {
        const RuleRec& rule = static_cast<const RuleRec*>(page->rules)[r];
        for (uint32_t a = 0; a < rule.actionCount && rule.actions; a++) {
            const ActionRec& act = static_cast<const ActionRec*>(rule.actions)[a];
            if (act.type != 1 || !act.arg)
                continue;
            const ScriptInterface* target = static_cast<const ScriptInterface*>(act.arg);
            if (!*wheel && IsWheelContainer(target))
                *wheel = target;
            else if (!*twoPlayer && IsGridContainer2P(target))
                *twoPlayer = target;
        }
    }
}

// Drops the overlay of `old` (a page of an earlier players page) when `now` is another page and the overlay still
// leads to our copy `copy`.
void DropOwnOverlay(const ScriptInterface* old, const ScriptInterface* now, const void* copy)
{
    if (old && old != now && copy && OverlayFor(old) == copy)
        RegisterInterfaceOverlay(old, nullptr);
}

} // namespace

void SetKartPacks(KartPackLoad load, KartPackScript script, KartPackRelease release)
{
    State& s = St();
    s.load = load;
    s.script = script;
    s.release = release;
}

void OnReleaseInterface(const void* script)
{
    State& s = St();
    if (!script || !s.wheel17 || script != s.wheel17->Script() || s.open <= 0)
        return;
    if (--s.open == 0)
        ReleaseWheelModels(s);
}

void OnCreateInterface(const void* script)
{
    const ScriptInterface* page = static_cast<const ScriptInterface*>(script);
    State& st = St();
    // The wheel page itself (the overlay shows the copy): its models for slots 16 / 17.
    if (page && page == st.wheel && st.wheel17 && st.wheel17->Ok() && OverlayFor(page) == st.wheel17->Script()) {
        st.open++;
        LoadWheelModels(st);
        return;
    }
    if (!page || !QueriesCode(page, kPlayersCode) || !page->ruleCount)
        return;
    const ScriptInterface* wheelContainer = nullptr;
    const ScriptInterface* twoPlayer = nullptr;
    RuleTargets(page, &wheelContainer, &twoPlayer);
    if (!wheelContainer || !twoPlayer)
        return;
    State& s = St();
    const ScriptInterface* wheel = ChildPage(wheelContainer, FindElement(wheelContainer, "player_1"));
    const ScriptInterface* faces = ChildPage(twoPlayer, FindElement(twoPlayer, "int_background"));
    const ScriptInterface* links = ChildPage(twoPlayer, FindElement(twoPlayer, "player_1"));
    const ScriptInterface* details = links ? ChildPage(links, FindElement(links, "int_window_1p")) : nullptr;
    // A pack loaded again elsewhere: drop the overlays of the old pages, only while they are still ours (a released
    // pack's overlays are dropped with it, DropInterfaceOverlays, and its page addresses can be another page's since).
    DropOwnOverlay(s.wheel, wheel, s.wheel17 ? s.wheel17->Script() : nullptr);
    DropOwnOverlay(s.faces, faces, s.facesLayout ? s.facesLayout->Script() : nullptr);
    DropOwnOverlay(s.links, links, s.linksLayout ? s.linksLayout->Script() : nullptr);
    s.wheel = wheel;
    s.faces = faces;
    s.links = links;
    const ContentSet& content = Content::Current();
    const bool definitive = Settings().definitiveContent;
    // 1 player: the wheel with 17 slots.
    if (wheel && UseWheel17(content, definitive)) {
        // Also when the copy's overlay was dropped: its pack was released (the page at the same address is a page
        // loaded since, whose copy shares no records with the old one).
        const bool rebuilt = !s.wheel17 || s.wheel17->Original() != wheel || s.wheel17->OriginalElements() != wheel->elements
                             || (s.wheel17->Ok() && OverlayFor(wheel) != s.wheel17->Script());
        if (rebuilt) {
            ReleaseWheelModels(s);
            s.open = 0;
            s.wheel17.reset(new Wheel17(wheel, ReadExtraSlot(faces, details, 14), ReadExtraSlot(faces, details, 16)));
        }
        RegisterInterfaceOverlay(wheel, s.wheel17->Ok() ? s.wheel17->Script() : nullptr);
        if (rebuilt && devlog::Enabled()) {
            if (s.wheel17->Ok())
                LogWheel(*s.wheel17);
            else
                devlog::Printf("charselect wheel: the PC wheel (15 slots): %s", s.wheel17->Error().c_str());
        }
    } else if (wheel) {
        RegisterInterfaceOverlay(wheel, nullptr);
        if (devlog::Enabled())
            devlog::Printf("charselect wheel: the PC wheel %p (Original mode or no Mappy / Mr. Driller content)", (const void*)wheel);
    }
    // 2-4 players: the face grid in the PSP layout.
    if (!faces || !links || !UseGrid(content, definitive)) {
        if (faces)
            RegisterInterfaceOverlay(faces, nullptr);
        if (links)
            RegisterInterfaceOverlay(links, nullptr);
        return;
    }
    if (!s.facesLayout || s.facesLayout->Original() != faces || s.facesLayout->OriginalElements() != faces->elements
        || (s.facesLayout->Ok() && OverlayFor(faces) != s.facesLayout->Script()))
        s.facesLayout.reset(new PspGridLayout(faces));
    if (!s.linksLayout || s.linksLayout->Original() != links || s.linksLayout->OriginalElements() != links->elements
        || (s.linksLayout->Ok() && OverlayFor(links) != s.linksLayout->Script()))
        s.linksLayout.reset(new PspGridLayout(links));
    RegisterInterfaceOverlay(faces, s.facesLayout->Ok() ? s.facesLayout->Script() : nullptr);
    RegisterInterfaceOverlay(links, s.linksLayout->Ok() ? s.linksLayout->Script() : nullptr);
    if (devlog::Enabled())
        devlog::Printf("charselect grid: PSP grid layout: faces %p (%d moved), cursors %p (%d moved, %d player tags)",
                       (const void*)faces, s.facesLayout->Moved(), (const void*)links, s.linksLayout->Moved(),
                       s.linksLayout->Tags());
}

} } }
