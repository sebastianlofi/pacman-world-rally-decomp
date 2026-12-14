// Views of the interface-pack records the Options menu is built from (Intrface.xpc), as far as the
// decomp shows them. Names are the PSP build's class names; the layouts are the PC
// file's in the 32-bit build (the offsets are checked below when compiled for 32-bit x86) and the
// 64-bit pack loader's natively (pointer members pointer-sized, checked against the
// decomp's include/pmr/PackRecords_Script.h in game/InterfaceRecordsCheck.cpp). Pointers inside
// the records are fixed up by the pack loader, so in memory they are plain pointers.
//
// How a menu page works (PSP InterfaceManager_Process, src/PMR/range2*/):
//  - A page is a Script_Interface. InterfaceManager_Process::CreateInterface (0x004577E0) takes a
//    free InterfaceData slot (70 slots, 0x1A0 bytes), creates one InterfaceObject per element
//    (InterfaceObject::Initialize 0x00471200), sets its variables up (UpdateVariables 0x00455360),
//    starts the timer rule (rule type 0x401: the slot's +0x1C countdown) and focuses the
//    selectable element with the lowest priority.
//  - Elements (Script_Elements, 0x64 bytes) have a draw class (+0x13: 0 sprite / window, 1 text ...)
//    and its data (+0x18), a parent index (+0x1E), animation tracks (+0x34: position, rotation,
//    size / scale, colour, uv) and, when selectable (+0x1C), a Script_Ele_Button_Info (+0x20):
//    a priority byte, the neighbours for the four directions, variable operations per pressed key
//    (left / right on a value selector), actions run on entering the element (+0x10) and on a key
//    press (+0x18), and rules (+0x20). Input goes through InterfaceManager_Process::ProcessInput
//    (0x00456370) and ButtonAction (0x00458F60).
//  - Text elements point to a Script_Ele_Text whose +0x4 is a Script_Local_String; its first word is
//    the text in the current language (InterfaceObject::SetText 0x0046E3A0 copies that pointer). Font
//    from +0xC (InterfaceManager_Process::AddFont 0x00453F40). Drawn by InterfaceObject::RenderText
//    (0x0046D960) -> Gfx::Text::Print (0x004B76A0) -> Print_ / PrintBlt_ (0x004B6C30 / 0x004B6760).
//  - Values are the page's variables (Script_Variables: 0x24-byte definitions). Kind 1 is a "code
//    variable": UpdateVariables reads it with GameSettings_Process::GetCodeVariable(code, a, owner,
//    b, 0) on every refresh, and SetVar (0x004567D0) writes a change back with
//    GameSettings_Process::SetCodeVariable(code, a, value, owner, b, 0). Action lists (ExecuteActions
//    0x00457360, op 1) call SetCodeVariable directly. So a selector bound to a kind-1 variable whose
//    code is in 0xE000-0xE0FF reaches pmr::enh::options::HandleGet / HandleSet with no further hook.
//
// What the enhanced build does with this (game/OptionsOverlay.h): when CreateInterface is asked
// for a page (ENH-HOOK interface-overlay), it can substitute a copy of that page whose variable
// table is re-targeted to the enhancement codes and whose label strings are ours. Element records,
// fonts, sounds and textures are shared with the original page, so it looks and sounds the same.
#pragma once

#include <cstddef>
#include <cstdint>

namespace pmr { namespace enh { namespace iface {

// Arguments of a code-variable access: `a` and `b` are constants or (aIsVar / bIsVar) indices of
// other variables of the same page.
struct CodeArgs
{
    uint8_t aIsVar;
    uint8_t bIsVar;
    uint8_t pad2[2];
    int32_t a;
    int32_t b;
};

struct CodeQuery           // payload of a kind-1 variable (and of action op 1)
{
    uint32_t code;
    CodeArgs* args;
};

enum VarKind : uint8_t
{
    kVarDefault = 0,       // a plain value with a default
    kVarCode = 1,          // GameSettings_Process::Get/SetCodeVariable
    kVarSlotByte = 2,
    kVarOwnerPriority = 3,
    kVarWorldItem = 4,
    kVarRandom = 5,
    kVarContext = 6,
    kVarTimer = 7,
    kVarOps = 8,
    kVarLinked = 9,
};

struct VarDef              // 0x24 bytes on PC (ClampVariable / SetVar read the bounds)
{
    const char* name;      // +0x00 e.g. "Platform_(0-PC_1-PS2_2-GCN_3-XBOX_4-PSP)"
    uint8_t kind;          // +0x04 VarKind
    uint8_t hasMinVar;     // +0x05 min is a variable index
    uint8_t hasMaxVar;     // +0x06
    uint8_t wrap;          // +0x07 a selector wraps around
    int32_t defaultValue;  // +0x08
    void* payload;         // +0x0C (CodeQuery* for kVarCode)
    int32_t min;           // +0x10
    int32_t minVar;        // +0x14
    int32_t max;           // +0x18
    int32_t maxVar;        // +0x1C
    uint8_t dynamic;       // +0x20 re-read every refresh
    uint8_t pad21[3];
};

struct VarTable
{
    uint32_t count;
    VarDef* defs;
};

struct NameRecord          // Script_Interface +0x38
{
    const char* name;
    uint32_t id;
};

struct LocalString         // Script_Local_String: the text in the current language comes first
{
    const char* text;
};

#if UINTPTR_MAX == 0xFFFFFFFFu
struct ScriptInterface     // Script_Interface (header 0x4C bytes on PC)
{
    uint8_t notify;        // +0x00 run "variable changed" rules
    uint8_t mode;          // +0x01
    uint16_t kind;         // +0x02 (8 and 7 have special callbacks in CreateInterface)
    VarTable* vars;        // +0x04
    uint32_t ruleCount;    // +0x08
    void* rules;           // +0x0C (0x1C bytes each; type 0x401 = timer)
    uint32_t priority;     // +0x10 render order
    uint8_t pad14[8];
    uint32_t sound;        // +0x1C
    uint32_t u20;          // +0x20
    uint8_t pad24[8];
    uint8_t curve[0xC];    // +0x2C fade curve keys
    NameRecord* name;      // +0x38
    float fadeVolume;      // +0x3C
    uint8_t pad40[4];
    uint32_t elementCount; // +0x44
    void* elements;        // +0x48 Script_Elements, 0x64 bytes each
};
#else
// Natively the pack translator's Script_Interface (the natural layout of the decomp's include/pmr/PackRecords_Script.h:
// every pointer member pointer-sized, so the members after the first pointer move; 0x88 bytes on x86_64 / arm64).
// Checked against that record in game/InterfaceRecordsCheck.cpp.
struct ScriptInterface
{
    uint8_t notify;        // +0x00
    uint8_t mode;          // +0x01
    uint16_t kind;         // +0x02
    VarTable* vars;        // +0x08
    uint32_t ruleCount;    // +0x10
    void* rules;           // +0x18 (RuleRec)
    uint32_t priority;     // +0x20
    uint8_t pad14[8];      // +0x24
    void* sound;           // +0x30 Script_Sound_Sequence*
    uint32_t u20;          // +0x38
    void* sound24;         // +0x40
    void* sound28;         // +0x48
    uint32_t fadeCount;    // +0x50
    void* fade;            // +0x58
    void* sound34;         // +0x60
    NameRecord* name;      // +0x68
    float fadeVolume;      // +0x70
    uint8_t pad40[4];      // +0x74
    uint32_t elementCount; // +0x78
    void* elements;        // +0x80 Script_Elements (ElementRec), 0x90 bytes each
};
#endif

// ---- the records an Options page is built from, in the layout the game reads them -----------------------------------
//
// Each is the natural layout of the decomp's record (include/pmr/PackRecords_Script.h; its PSP / stand-in name in the
// comment, offsets of the PC file): on x86-32 that is the file's layout (asserted below: the offsets the 32-bit build
// has always used), natively the pack translator's (pointer members pointer-sized), checked against the decomp's records
// in game/InterfaceRecordsCheck.cpp, which is compiled wherever the decomp's include/ is known (every native game build).

struct ElementRec          // Script_Elements (0x64 / native 0x90)
{
    const char* name;      // +0x00
    uint32_t u4;
    void* condition;       // +0x08 ConditionRec* (InterfaceManager_Process::CheckConditions 0x00455CE0), null = always
    uint32_t type;
    uint16_t u10;
    uint8_t u12;
    uint8_t kind;          // +0x13 draw class: 0 sprite / window, 1 text, 14 element manager
    void* u14;
    void* data;            // +0x18 class data (TextRec* for text, PanelRec* for an element manager)
    uint8_t selectable;    // +0x1C
    uint8_t anchor;
    int16_t parent;        // +0x1E
    void* buttonInfo;      // +0x20 ButtonInfoRec*
    float alignX, alignY;
    void* align;
    void* u30;
    void* tracks;          // +0x34
    uint8_t u38[0xC];
    uint32_t eventCount;   // +0x44
    void* events;          // +0x48
    uint8_t first[0x18];   // +0x4C
};

struct VectorKeyRec        // Script_VectorKey (0x20 in both builds): one key of a position / rotation / scale track
{
    float value[4];        // +0x00 x, y, z, w (a position: design units)
    uint8_t ease;
    uint8_t loop;
    uint16_t u12;
    float duration;        // +0x14
    uint8_t u18[8];
};

struct TracksRec           // Script_Ele_Tracks (0x30 / 0x58): an element's animation tracks (ElementRec::tracks)
{
    uint32_t positionCount;
    void* position;        // VectorKeyRec[positionCount]
    uint32_t rotationCount;
    void* rotation;
    uint32_t scaleCount;
    void* scale;           // VectorKeyRec[scaleCount] (the size)
    uint32_t colorCount;
    void* color;
    uint32_t uvCount;
    void* uv;
    uint8_t u28[8];
};

struct EventTracksRec      // Script_Ele_EventTracks (0x40 / 0x78): the tracks an element event plays
{
    uint32_t actionCount;
    void* actions;
    uint32_t positionCount;  // +0x08
    void* position;          // +0x0C VectorKeyRec[positionCount]
    uint32_t rotationCount;
    void* rotation;
    uint32_t scaleCount;
    void* scale;
    uint32_t colorCount;
    void* color;
    uint32_t uvCount;
    void* uv;
    void* u30;
    uint8_t u34[0xC];
};

struct EventRec            // Script_Ele_Event (0xC / 0x18): ElementRec::events[eventCount]
{
    uint32_t u0;
    void* tracks;          // +0x04 EventTracksRec*
    uint32_t value;        // +0x08 the event's number: in the character grid 4 = the PSP layout (the platform number),
                           //       on the player-cursor tags the kart
};

struct ConditionRec        // Script_Interface_ButtonCondition (0xC / 0x10): type 0 with no terms = true
{
    uint32_t mode;
    uint32_t count;
    void* items;
};

struct LocalStringRec      // Script_Local_String (0x10 / 0x18): the text in the current language first
{
    const char* text;
    uint8_t u4[0xC];
};

struct TextRec             // Script_Ele_Text (0x20 / 0x30)
{
    uint8_t source;        // +0x00 0 plain, 1 a list chosen by a variable, 3 a formatted number
    uint8_t u1;
    uint8_t indirect;
    uint8_t u3;
    void* string;          // +0x04 LocalStringRec*
    void* list;            // +0x08 TextListRec* (source 1)
    void* font;            // +0x0C
    uint8_t u10[0x10];
};

struct TextEntryRec        // Script_Ele_TextEntry (8 / 0x10)
{
    void* string;          // LocalStringRec*
    uint32_t u4;
};

struct TextListRec         // Script_Ele_TextList (0xC / 0x18): { count, entries, flags } (the flags word is its m_8)
{
    uint32_t count;
    void* entries;         // TextEntryRec[count]
    uint8_t enabled;       // +0x08
    uint8_t u9;
    uint16_t variable;     // +0x0A the page variable that picks the entry
};

// A button's variable operation per key (left / right on a value selector): 0x18 bytes of plain data in both builds
// (Script_Ele_Button_Info::m_keys is copied as bytes by the translator): u32 variable, u8 op[4], int value[4].
struct VarOpRec
{
    uint32_t variable;
    uint8_t op[4];         // +0x04 per key; 4 = "set"
    int32_t value[4];      // +0x08
};

struct ButtonInfoRec       // Script_Ele_Button_Info (0x30 / 0x50)
{
    uint8_t priority;      // +0x00
    uint8_t up, down;      // +0x01 / +0x02 the neighbours (by priority)
    uint8_t left;          // +0x03
    uint32_t u4;
    uint32_t keyCount;     // +0x08
    void* keys;            // +0x0C VarOpRec[keyCount]
    uint32_t enterCount;   // +0x10
    void* enter;
    uint32_t pressCount;   // +0x18
    void* press;
    uint32_t ruleCount;    // +0x20
    void* rules;           // +0x24 RuleRec[ruleCount]
    uint8_t u28[8];
};

struct RuleRec             // Script_Interface_Triggers (0x1C / 0x30)
{
    uint32_t type;         // +0x00 0xE confirm, 0xF back, 0x402 a test
    void* trigger;
    uint32_t u08;
    uint32_t conditionCount;   // +0x0C
    void* conditions;          // +0x10
    uint32_t actionCount;      // +0x14
    void* actions;             // +0x18 ActionRec[actionCount]
};

// Script_Interface_Action (0x24 / 0x38). Its +0x1C / +0x20 (the page-variable steps, InterfaceManager_Process::ButtonAction
// 0x00458F60's m_opCount / m_ops) are plain bytes natively: no pointer of the PC packs is there, the translator copies
// them and the native ButtonAction reads a 32-bit word (decomp gs_range2b.cpp C458F60_Ptr32).
#if UINTPTR_MAX == 0xFFFFFFFFu
typedef void* ActionStepsWord;
#else
typedef uint32_t ActionStepsWord;
#endif
struct ActionRec
{
    uint8_t type;          // +0x00 1 go to the page at +4, 2 pop, 11 run an operation list (+4)
    uint8_t flags;
    uint16_t u2;
    void* arg;             // +0x04 Script_Interface* / OpsRec*
    void* u08;
    uint8_t uc[0xC];
    void* sound;           // +0x18 Script_Sound_Sequence*
    uint32_t stepCount;    // +0x1C
    ActionStepsWord steps; // +0x20
};

struct OpRec               // Script_Ele_Op (0xC / 0x18): ExecuteActions 0x00457360, type 1 = SetCodeVariable
{
    void* u0;
    uint16_t type;         // +0x04
    uint16_t u6;
    void* arg;             // +0x08 (type 1: SoundOpRec*)
};

struct OpsRec              // Script_Ele_Actions_ARRAY (0x10 / 0x18)
{
    uint32_t count;
    void* ops;             // OpRec[count]
    uint8_t u08[8];
};

struct ValueRec            // Script_Value (8): a constant or (isVar) a page variable index
{
    uint8_t isVar;
    uint8_t pad1[3];
    uint32_t value;
};

struct TestRec             // Script_Interface_Test (0x14 / 0x20): the test of a 0x402 rule (InterfaceManager_Process::TestCond
{                          // 0x00456230): each side a constant (kind 0), a page variable (1) or a code query (2)
    uint8_t aKind;
    uint8_t op;            // 0 >, 1 <, 2 ==, 3 >=, 4 <=, 5 !=, 7 the left side as a flag, 8 the left side zero
    uint8_t bKind;
    uint8_t u3;
    int32_t a;             // +0x04 constant or variable index
    void* aQuery;          // +0x08 CodeQuery* (kind 2)
    int32_t b;
    void* bQuery;
};

struct VarTimerRec         // Script_VarPair as the payload of a kind-7 (timer) variable: UpdateVariables (0x00455360)
{                          // adds (countUp 1) or subtracts (0) the frame time every frame while it is not paused
    uint8_t paused;
    uint8_t countUp;
    uint8_t u2[6];
};

struct SoundOpRec          // Script_Ele_SoundOp (0x10 / 0x18): operation type 1's argument
{
    void* query;           // CodeQuery*
    void* value;           // ValueRec*
    uint8_t u08[8];
};

struct PanelRec            // Script_Ele_Panel (0x120 / 0x128): an element manager's grid, laid out while the page draws
{
    uint8_t u0[0x114];
    void* u114;
    uint8_t u118[8];
};

// ---- the records the 1P character wheel is built from (game/CharacterWheel.h) ---------------------------------------

struct RuleCondRec         // Script_Interface_Condition (8 / 0x10): RuleRec::conditions[conditionCount]
{
    uint32_t type;         // 0 true, 1 false, 2 the test at `test`
    void* test;            // TestRec*
};

struct VarCalcRec          // Script_VarOp (0xC / 0x10): one step of a kind-8 variable (UpdateVariables 0x00455360)
{
    uint8_t op;            // 4 set, 0 add
    uint8_t src;           // 1: `value` is a page variable index, 0: a constant
    uint8_t pad2[2];
    int32_t value;         // +0x04
    void* u8;
};

struct VarCalcListRec      // Script_VarOps (8 / 0x10): a kind-8 variable's payload
{
    uint32_t count;
    void* ops;             // VarCalcRec[count]
};

struct TermRec             // Script_Interface_ButtonCondition_Item (0xC / 0x18): ConditionRec::items[count]
{                          // (InterfaceManager_Process::CheckConditions 0x00455CE0 reads the type as a byte)
    uint8_t type;          // 1 a variable (data VarRefRec), 2 a code query, 6 a variable comparison (VarCompareRec)
    uint8_t pad1[3];
    void* data;            // +0x04
    int32_t value;         // +0x08 the value types 1 / 2 compare with
};

struct VarCompareRec       // a type-6 term's data (8 in both builds)
{
    uint8_t var;           // the page variable
    uint8_t op;            // as TestRec::op
    uint8_t isVar;         // `value` is a page variable index
    uint8_t pad3;
    int32_t value;
};

struct VarRefRec           // a type-1 term's data (8 in both builds)
{
    uint8_t indirect;
    uint8_t pad1[3];
    int32_t index;
};

struct SpriteRec           // Script_Ele_Sprite (0x10 / 0x20): a sprite element's data
{
    uint32_t u0;
    void* texture;
    void* anim;            // +0x08 ShaderAnimRec*: the frames
    uint32_t uc;
};

struct ShaderAnimRec       // ShaderAnim (decomp include/pmr/PackRecords.h; 0x18 / 0x20)
{
    uint32_t count;
    uint32_t* frames;      // texture handles (fixed up by the pack loader)
    uint8_t random;
    uint8_t mode;
    uint8_t a;
    uint8_t restart;
    uint32_t start;
    uint8_t select[4];     // [0] 1 = the frame is a page variable, [2] that variable
    uint32_t duration;
};

struct ChildInterfaceRec   // Script_Ele_Interface (0x10 / 0x18): a kind-6 / 7 element's data, the page it shows
{
    void* page;            // ScriptInterface*
    uint32_t u4;
    uint32_t count;
    void* items;           // VarStepRec[count]: the child's variables set from this page's
};

struct VarStepRec          // 0xC in both builds
{
    uint32_t childVar;
    uint8_t fromVar;       // `value` is a variable of this page
    uint8_t pad5[3];
    int32_t value;
};

struct ModelClipRec        // Script_Ele_ModelClip (8 / 0x10)
{
    void* clip;            // Script_Motion*
    void* sound;
};

struct ModelRec            // Script_Ele_Model (0x1C / 0x30): a kind-3 (3D model) element's data
{
    uint32_t count;
    void* clips;           // ModelClipRec[count]
    uint8_t mode;
    uint8_t var;
    uint8_t a[2];
    uint32_t actionCount;
    void* actions;
    uint8_t u14[8];
};

// A kart pack entry's records (Kart.xpc, group 0, entry = kart; include/pmr/PackRecords_Script.h / _Thing.h), down to
// its driver motions: DataPack_Base::GetScript(pack, kart) -> KartScriptRefRec -> KartScriptRec -> KartModelRec ->
// motion entries (an animation state and the motions played in it) -> MotionRec. Only the members read here.
struct KartScriptRefRec    // ThingScriptRef
{
    void* script;          // KartScriptRec*
    uint8_t type;
    uint8_t u5[0xB];
};

struct KartScriptRec       // Script_PMR_Kart (its head)
{
    uint32_t refs;
    uint8_t u4[0xAC];
    void* master;          // Gfx::AnimModelMaster*
    void* handling;
    void* engine;
    void* model;           // KartModelRec*
};

struct KartModelRec        // Script_PMR_Kart_Model (its head)
{
    void* skeleton;
    void* bones;           // Script_Motion*
    void* a8;
    void* ac;
    void* a10;
    uint32_t u14;
    void* a18;
    float f1c[5];
    uint32_t motionCount;
    void* motions;         // KartMotionEntryRec[motionCount]
};

struct KartMotionEntryRec  // Script_PMR_Kart_MotionEntry
{
    uint32_t state;        // the driver's animation state (0 idle, 8 driving idle, 20 item pickup, 30 race won, ...)
    void* set;             // KartMotionSetRec*
};

struct KartMotionSetRec    // Script_PMR_Kart_MotionSet
{
    uint32_t count;
    void* motions;         // MotionRec*[count]
    uint32_t u8;
    uint32_t uc;
};

struct MotionRec           // Script_Motion (its head): what a model element's clip points to
{
    uint32_t u0;
    const char* name;
    void* modelSet;        // MotionModelSetRec*: the kart and driver shapes Motion::Draw draws (0x004488F0)
    void* anim;
    void* master;
    uint32_t modelCount;
    void* models;
    uint32_t attachCount;
    void* attach;
    float blendScale;
    struct { uint32_t count; void* data; uint32_t u8; } slaves;   // Script_Slave_ARRAY: sounds / effects the motion starts
};

struct MotionModelSetRec   // Script_MotionModelSet
{
    void* master;
    uint32_t modelCount;
    void* models;
    uint32_t attachCount;
    void* attach;
};

const size_t kElementSize = sizeof(ElementRec);
const size_t kElemName = offsetof(ElementRec, name);            // const char*: the element's name ("i_4_challenges_(PSP)")
const size_t kElemCondition = offsetof(ElementRec, condition);  // Condition* (CheckConditions 0x00455CE0), null = always
const size_t kElemTextInfo = offsetof(ElementRec, data);        // class data (Script_Ele_Text* for text elements)
const size_t kElemClass = offsetof(ElementRec, kind);           // 0 sprite / window, 1 text
const size_t kElemSelectable = offsetof(ElementRec, selectable);
const size_t kElemButtonInfo = offsetof(ElementRec, buttonInfo);
const size_t kTextLocalString = offsetof(TextRec, string);      // Script_Ele_Text +0x4: Script_Local_String*

#if UINTPTR_MAX != 0xFFFFFFFFu
static_assert(sizeof(ScriptInterface) == 0x88 && offsetof(ScriptInterface, vars) == 0x08 && offsetof(ScriptInterface, rules) == 0x18 &&
              offsetof(ScriptInterface, name) == 0x68 && offsetof(ScriptInterface, elementCount) == 0x78 &&
              offsetof(ScriptInterface, elements) == 0x80, "Script_Interface natively");
static_assert(sizeof(ElementRec) == 0x90 && offsetof(ElementRec, condition) == 0x10 && offsetof(ElementRec, kind) == 0x1F &&
              offsetof(ElementRec, data) == 0x28 && offsetof(ElementRec, selectable) == 0x30 && offsetof(ElementRec, parent) == 0x32 &&
              offsetof(ElementRec, buttonInfo) == 0x38, "Script_Elements natively");
static_assert(sizeof(TextListRec) == 0x18 && offsetof(TextListRec, variable) == 0x12, "text list natively");
static_assert(sizeof(TestRec) == 0x20 && offsetof(TestRec, b) == 0x10, "Script_Interface_Test natively");
static_assert(sizeof(ActionRec) == 0x38 && offsetof(ActionRec, sound) == 0x28 && offsetof(ActionRec, stepCount) == 0x30 &&
              offsetof(ActionRec, steps) == 0x34, "Script_Interface_Action natively");
static_assert(sizeof(ShaderAnimRec) == 0x20 && offsetof(ShaderAnimRec, select) == 0x18, "ShaderAnim natively");
static_assert(sizeof(TermRec) == 0x18 && offsetof(TermRec, data) == 8 && offsetof(TermRec, value) == 0x10, "condition term natively");
#else
// The PC file layout of the records above: the offsets the 32-bit build has always used.
static_assert(sizeof(ElementRec) == 0x64 && offsetof(ElementRec, condition) == 0x08 && offsetof(ElementRec, kind) == 0x13 &&
              offsetof(ElementRec, data) == 0x18 && offsetof(ElementRec, selectable) == 0x1C && offsetof(ElementRec, parent) == 0x1E &&
              offsetof(ElementRec, buttonInfo) == 0x20 && offsetof(ElementRec, first) == 0x4C, "Script_Elements");
static_assert(sizeof(ConditionRec) == 0xC && sizeof(LocalStringRec) == 0x10, "condition / local string");
static_assert(sizeof(EventRec) == 0xC && offsetof(EventRec, value) == 8 && sizeof(EventTracksRec) == 0x40 &&
              offsetof(EventTracksRec, position) == 0xC, "Script_Ele_Event / Script_Ele_EventTracks");
static_assert(sizeof(TracksRec) == 0x30 && offsetof(TracksRec, position) == 4 && offsetof(TracksRec, scale) == 0x14 &&
              sizeof(VectorKeyRec) == 0x20, "Script_Ele_Tracks / Script_VectorKey");
static_assert(sizeof(TextRec) == 0x20 && offsetof(TextRec, string) == 0x04 && offsetof(TextRec, list) == 0x08, "Script_Ele_Text");
static_assert(sizeof(TextEntryRec) == 8 && sizeof(TextListRec) == 0xC && offsetof(TextListRec, variable) == 0xA, "text list");
static_assert(sizeof(VarOpRec) == 0x18 && offsetof(VarOpRec, value) == 8, "variable operation");
static_assert(sizeof(ButtonInfoRec) == 0x30 && offsetof(ButtonInfoRec, keyCount) == 8 && offsetof(ButtonInfoRec, keys) == 0xC &&
              offsetof(ButtonInfoRec, ruleCount) == 0x20 && offsetof(ButtonInfoRec, rules) == 0x24, "Script_Ele_Button_Info");
static_assert(sizeof(RuleRec) == 0x1C && offsetof(RuleRec, conditionCount) == 0xC && offsetof(RuleRec, conditions) == 0x10 &&
              offsetof(RuleRec, actionCount) == 0x14 && offsetof(RuleRec, actions) == 0x18, "Script_Interface_Triggers");
static_assert(sizeof(ActionRec) == 0x24 && offsetof(ActionRec, arg) == 4 && offsetof(ActionRec, sound) == 0x18 &&
              offsetof(ActionRec, stepCount) == 0x1C && offsetof(ActionRec, steps) == 0x20, "Script_Interface_Action");
static_assert(sizeof(OpRec) == 0xC && offsetof(OpRec, type) == 4 && offsetof(OpRec, arg) == 8, "Script_Ele_Op");
static_assert(sizeof(OpsRec) == 0x10 && sizeof(ValueRec) == 8 && sizeof(SoundOpRec) == 0x10, "operation records");
static_assert(sizeof(TestRec) == 0x14 && offsetof(TestRec, a) == 4 && offsetof(TestRec, b) == 0xC && sizeof(VarTimerRec) == 8,
              "Script_Interface_Test / timer payload");
static_assert(sizeof(PanelRec) == 0x120, "Script_Ele_Panel");
static_assert(sizeof(RuleCondRec) == 8 && sizeof(VarCalcRec) == 0xC && sizeof(VarCalcListRec) == 8 && sizeof(TermRec) == 0xC &&
              sizeof(SpriteRec) == 0x10 && sizeof(ShaderAnimRec) == 0x18 && offsetof(ShaderAnimRec, select) == 0x10 &&
              sizeof(ChildInterfaceRec) == 0x10 && sizeof(ModelClipRec) == 8 && sizeof(ModelRec) == 0x1C &&
              offsetof(ModelRec, actionCount) == 0xC, "the wheel's records");
static_assert(kElementSize == 0x64 && kElemName == 0 && kElemCondition == 0x08 && kElemTextInfo == 0x18 && kElemClass == 0x13 &&
              kElemSelectable == 0x1C && kElemButtonInfo == 0x20 && kTextLocalString == 0x04, "the element constants");
static_assert(sizeof(VarDef) == 0x24, "Script_Variables definition is 0x24 bytes on PC");
static_assert(offsetof(VarDef, kind) == 0x04, "VarDef kind");
static_assert(offsetof(VarDef, payload) == 0x0C, "VarDef payload");
static_assert(offsetof(VarDef, max) == 0x18, "VarDef max");
static_assert(offsetof(VarDef, dynamic) == 0x20, "VarDef dynamic flag");
static_assert(offsetof(ScriptInterface, vars) == 0x04, "Script_Interface vars");
static_assert(offsetof(ScriptInterface, name) == 0x38, "Script_Interface name record");
static_assert(offsetof(ScriptInterface, elementCount) == 0x44, "Script_Interface element count");
static_assert(sizeof(ScriptInterface) == 0x4C, "Script_Interface header");
#endif

} } }
