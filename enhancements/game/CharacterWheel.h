// The single-player character wheel with 17 slots: the PC's 3D wheel plus Mr. Driller and Mappy (Definitive mode;
// content/README.md). Built from the PC wheel page at run time and shown in its place through the
// interface-overlay hook (game/OptionsOverlay.h, registered by game/CharacterSelect.cpp).
//
// The PC wheel page (Intrface.xpc, the page `player_1` of the 1P container shows; 88 elements, 40 variables):
//  - `imageIndex_A` (variable 1, 1..15, wraps) is the slot in front. The right / left rules step it.
//    `imageIndex_B..O` (variables 2..15) are kind-8 variables: imageIndex_A + 1..14, wrapping at 15.
//  - 15 places on an ellipse, ring order A (front, centre) B C ... H (back, right) I (back, left) ... O (front, left).
//    Each place is three elements: `Character_Select_Border_X`, `Character_Wheel_X_locked` (lock art) and
//    `Character_Wheel_X` (the portrait: a sprite whose frame is the place's slot variable). A turn plays the elements'
//    events 1 / 2 (fired by the direction variable): every element moves to its neighbour's place and size in 200 ms,
//    then the slot value changes and the elements snap back with the new pictures.
//  - `b_available:A..O` (variables 16..30) and `b_activeCharacterLocked` (39) read code variable 0x82F
//    (GameSettings_Process_Game::GetCV_1P_CHAR_SELECTION_WHEEL_CHARACTER_LOCKED 0x0040E700: slot -> kart's lock, 15
//    cases) for the place's slot; 39 is the same query as 16.
//  - Rules 4..18: on confirm, slot N sets the player's kart (code 0x19D) to the slot's kart (slot 9: 1000 = random).
//  - The centre shows the slot's kart and driver (`vehicleN(...)_loop / _selected`, 3D model elements), the name logo
//    (`charcterTextLogo`, frames by slot) and the stats window (`int_statsWindow`: a child page whose bar elements have
//    one event per slot, the bar length, and whose weight class is a text list by slot).
//
// Wheel17 is a copy of that page with 17 places. An interface slot has 42 variables at most (InterfaceData::m_vars[0x2A]),
// so: `imageIndex_P` takes variable 32 (`unused`: nothing reads it), `imageIndex_Q` takes 39 (`b_activeCharacterLocked`,
// whose readers now read 16, the same query), `b_available:P / Q` are the new 40 / 41. The places:
//  - ring order A..H (0..7), P (8), Q (9), I..O (10..16): P and Q go between H and I at the back, so the PC's slots keep
//    their order and slots 16 (Mr. Driller, kart 14) and 17 (Mappy, kart 16) follow Ms. Pac-Man (15);
//  - every place is re-placed along the PC ring (the 15 places as a closed polyline, place p at 15 p / 17), the turn
//    events go to the new neighbours' places; A stays where it is;
//  - the elements are drawn back to front as on the PC (the 16 non-front places sorted by height, then the rest);
//  - portraits and the name logo get frames 16 / 17 (Mr. Driller's / Mappy's portrait from the face grid, their name
//    logos from the grid's details window); the stats window gets events 16 / 17 (the bar lengths from the grid's details
//    window: wheel bar = 5 + (grid bar - 5) * 100 / 58, the PC's own relation between the two windows) and weight classes;
//  - two more confirm rules: slot 16 -> kart 14, slot 17 -> kart 16. The lock query for slots 16 / 17 is the hook
//    `wheel-slots` (hooks/12-psp-characters.patch, GetCV_1P_CHAR_SELECTION_WHEEL_CHARACTER_LOCKED).
//  - the centre's 3D kart and driver: four model elements, copies of Ms. Pac-Man's `vehicle15(msPacMan)_loop / _selected`
//    (same place, size, camera and sounds) shown for slots 16 / 17. The PC data has wheel models for the PC characters
//    only, so they play Mr. Driller's / Mappy's race motions from their own Kart.xpc entries (14 / 16): the kart and
//    driver model set of the race (a race motion's Script_MotionModelSet, the same kind of set the PC wheel's motions
//    use, e.g. Pac-Man's race and wheel sets are alike: 11 shapes, 44 attached), loop = idle and driving idle, selected
//    = the item pickup cheer (Mr. Driller) / the race-won loop (Mappy), motions without slaves (no race sounds or
//    effects). game/CharacterSelect.cpp loads the two Kart pack entries when the wheel page is created and releases
//    them when it is released (hooks `wheel-models`), so nothing stays loaded outside the wheel.
// Element records, fonts, textures and the PC characters' models are shared with the PC page.
#pragma once

#include "game/InterfaceRecords.h"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace pmr { namespace enh { namespace character_select {

const int kWheelSlots = 17;     // slots 1..17
const int kWheelPcSlots = 15;

// What a new slot shows, read from the face grid (portrait) and its details window (name logo, stat bars, weight class).
struct ExtraSlot
{
    uint32_t kart = 0;
    uint32_t portrait = 0;            // texture handle
    uint32_t logo = 0;                // texture handle
    int bars[3] = { 0, 0, 0 };        // accel, speed, grip: the wheel's bar lengths
    iface::TextEntryRec weight = {};  // the weight class text
    bool ok = false;
};

// Reads kart `kart`'s pictures and values from the face grid page and the grid's details page.
ExtraSlot ReadExtraSlot(const iface::ScriptInterface* faces, const iface::ScriptInterface* details, uint32_t kart);
// The wheel's bar length for a bar length of the grid's details window.
int WheelBar(float gridBar);

// The race motions a new slot's model elements play, from the kart's Kart.xpc entry (iface::KartScriptRefRec, the
// entry's script). Motions with slaves are left out.
struct KartMotions
{
    static const int kMaxLoop = 4;
    const void* loop[kMaxLoop] = {};   // iface::MotionRec*: idle (state 0) and driving idle (state 8)
    int loopCount = 0;
    const void* selected = nullptr;    // the item pickup cheer (state 20) or else the race-won loop (state 30)
    bool Ok() const { return loopCount > 0 && selected; }
};
KartMotions FindKartMotions(const void* scriptRef);
const char* MotionName(const void* motion);
// The shapes a motion draws (its model set: shapes, attached shapes); false when it has none.
bool MotionShapes(const void* motion, uint32_t* models, uint32_t* attached);

// One place of the wheel, for the log.
struct WheelPlace
{
    char letter;
    int ring;                 // 0 = front
    int imageVar;             // the slot variable
    int lockVar;              // b_available
    float x, y, size;         // the border's place (design units, 640x480) and size
    float angle;              // degrees around the ring, 0 = front
    int border, locked, wheel;   // element indices in the copy
};

class Wheel17
{
public:
    // `wheel`: the PC wheel page; `driller`, `mappy`: the new slots' data (ReadExtraSlot for karts 14 / 16).
    Wheel17(const iface::ScriptInterface* wheel, const ExtraSlot& driller, const ExtraSlot& mappy);
    Wheel17(const Wheel17&) = delete;
    Wheel17& operator=(const Wheel17&) = delete;
    bool Ok() const { return m_ok; }
    const std::string& Error() const { return m_error; }
    const iface::ScriptInterface* Script() const { return &m_script; }
    const iface::ScriptInterface* Stats() const { return &m_stats; }
    const iface::ScriptInterface* Original() const { return m_original; }
    const void* OriginalElements() const { return m_originalElements; }
    const std::vector<WheelPlace>& Places() const { return m_places; }
    // Slot -> kart as the copy's confirm rules set it (0: no rule).
    uint32_t KartOfSlot(int slot) const { return slot >= 1 && slot <= kWheelSlots ? m_kartOfSlot[slot] : 0; }
    // The new slots' model elements (`extra` 0 = slot 16, 1 = slot 17): their indices in the copy (-1: the page has no
    // Ms. Pac-Man model elements to copy, the slots show no model) and what they play. SetModels points them at a kart's
    // motions; ClearModels empties them (nothing drawn), as when the copy is built.
    int ModelElement(int extra, bool selected) const { return extra >= 0 && extra < 2 ? m_modelEl[extra][selected ? 1 : 0] : -1; }
    bool HasModels() const { return m_modelEl[0][0] >= 0; }
    bool SetModels(int extra, const KartMotions& motions);
    void ClearModels();
    const iface::ModelRec* Model(int extra, bool selected) const { return extra >= 0 && extra < 2 ? m_model[extra][selected ? 1 : 0] : nullptr; }

private:
    template <class T> T* Keep(const T* src, size_t count, size_t total);
    template <class T> T* Keep(const T& v) { return Keep(&v, 1, 1); }
    bool Fail(const char* what);
    void* RemapCondition(void* cond, int from, int to);
    void* SlotCondition(void* cond, int from, int to);
    bool AddModels(int loopTemplate, int selectedTemplate);
    bool BuildVariables();
    bool BuildRules(const ExtraSlot* slots[2]);
    bool BuildElements(const ExtraSlot* slots[2]);
    bool BuildStats(const iface::ScriptInterface* stats, const ExtraSlot* slots[2]);

    bool m_ok = false;
    std::string m_error;
    const iface::ScriptInterface* m_original;
    const void* m_originalElements;
    iface::ScriptInterface m_script;
    iface::ScriptInterface m_stats;
    iface::VarTable m_vars, m_statsVars;
    std::vector<iface::VarDef> m_defs, m_statsDefs;
    std::vector<iface::ElementRec> m_elements, m_statsElements;
    std::vector<iface::RuleRec> m_rules;
    std::vector<std::shared_ptr<void>> m_keep;   // every other record of the copies
    std::vector<WheelPlace> m_places;
    uint32_t m_kartOfSlot[kWheelSlots + 1] = {};
    int m_modelEl[2][2] = { { -1, -1 }, { -1, -1 } };
    iface::ModelRec* m_model[2][2] = {};
    iface::ModelClipRec* m_clips[2][2] = {};
};

} } }
