#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/Log.h"
#include "pmr/TimeHandler.h"
#include <string.h>
#include "pmr/Singleton.h"
#include "pmr/GameSettings_Process.h"
#include "pmr/ThingManager_Process.h"
#include "pmr/InterfaceManager_Process.h"
#include "pmr/Thing_SoundSequence.h"

#define VSLOTS4(a) virtual void a##0(); virtual void a##1(); virtual void a##2(); virtual void a##3();
#define VSLOTS16(a) VSLOTS4(a##0) VSLOTS4(a##1) VSLOTS4(a##2) VSLOTS4(a##3)

struct C454370_Event { u8 m_value; u8 pad[3]; void* m_tracks; u32 m_8; };   // Script_Ele_Event
struct C454370_Key { u32 m_type; void* m_trigger; u32 m_time; };          // Script_Interface_Triggers (m_8)
struct C454370_Anim                                                         // Script_Ele_Button_Info
{
    u8 m_trigger; u8 pad1[3]; u32 m_4; u32 m_8; void* m_c; u32 m_10; void* m_14; u32 m_18; void* m_1c;
    u32 m_keyCount;
    C454370_Key* m_keys;
};
struct C454370_PartDef                                                      // Script_Elements
{
    const char* m_name;
    int m_id;
    void* m_8;
    int m_c;
    u8 pad10[3];
    u8 m_class;
    void* m_14;
    void* m_18;
    u8 m_animated;
    u8 pad1d[3];
    C454370_Anim* m_anim;
    u8 pad24[8];
    void* m_2c; void* m_30; void* m_34;
    u8 m_38[0xC];
    u32 m_eventCount;
    C454370_Event* m_events;
};
typedef InterfaceData C454370_Slot;
struct C454370_Time { C454370_Time(float a, float b) : m_0(a), m_4(b) {} C454370_Time(const C454370_Time& o) { memcpy(this, &o, 8); } C454370_Time& operator=(const C454370_Time& o) { m_0 = o.m_0; m_4 = o.m_4; return *this; } float m_0, m_4; };
typedef InterfaceTimer C454370_Timer;
typedef InterfaceMark C454370_Mark;
struct C454370_RefDef { u8 pad[4]; u8 m_4; u8 pad5[0xB]; float m_10, m_14; };
typedef InterfaceRef C454370_Ref;
extern "C" float RandomAdd(float lo, float hi);
class C454370_Target { public: virtual void V0(); virtual void V1(); virtual u8* GetFrame(); };
struct C454370_MsgData { u8 pad[8]; C454370_Target* m_target; };
struct C454370_Msg { u8 m_type; u8 pad[3]; C454370_MsgData* m_data; };
struct C454370_VarDef { const char* m_name; u8 m_type; u8 m_hasMinVar;
 u8 m_hasMaxVar; u8 m_wrap; int m_8; void* m_c; int m_min; int m_minVar; int m_max; int m_maxVar; u8 m_20; u8 pad21[3]; };
struct C454370_VarTable { u32 m_count; C454370_VarDef* m_defs; };
struct C454370_Rule;
struct C454370_Script { u8 m_notify; u8 pad1; u16 m_kind; C454370_VarTable* m_vars; u32 m_ruleCount; C454370_Rule* m_rules; u32 m_priority;
    u32 m_14, m_18; void* m_sound; u32 m_20; __w64 unsigned int m_24, m_28; u32 m_fadeCount; void* m_fade; __w64 unsigned int m_34; };
struct C454370_RuleList { u8 m_0; u8 pad1[sizeof(void*) == 8 ? 0x37 : 0x1F]; u32 m_count; C454370_Rule* m_rules; };
struct C454370_Globals { u8 pad[sizeof(void*) == 8 ? 0x38 : 0x20]; C454370_RuleList* m_rules; };
struct C454370_Owner { u8 pad[sizeof(void*) == 8 ? 0x2F0 : 0x230]; C454370_Globals* m_globals; };
struct C454370_Ctx { u8 pad[0x70]; C454370_Script* m_script2; u8 pad74[0xA8 - 0x74]; int m_vars[1]; };
int Wrap_s32(int v, int lo, int hi);
struct C454370_Test { u8 m_aKind; u8 m_op; u8 m_bKind; u8 pad3; int m_a; __w64 unsigned int m_aExpr; int m_b; __w64 unsigned int m_bExpr; };
struct C454370_Cond { u8 m_type; u8 pad[PMR_VIEW_SIZE(3, 0x7)]; C454370_Test* m_arg; };
struct C454370_Action { u8 pad[sizeof(void*) == 8 ? 0x38 : 0x24]; };
struct C454370_Trigger { u8 m_0; u8 m_mode; u8 pad2[6]; u32 m_var; };
struct C454370_Rule { u32 m_type; C454370_Trigger* m_trigger; u8 pad8[4]; u32 m_condCount; C454370_Cond* m_conds; u32 m_actionCount; C454370_Action* m_actions;
    C454370_Action* Action(u32 i) { return &m_actions[i]; } };
class World_Process;
struct C454370_ExprArgs { u8 m_aVar; u8 m_bVar; u8 pad2[2]; int m_a; int m_b; };
struct C454370_Expr { u32 m_kind; C454370_ExprArgs* m_args; };
typedef InterfaceBlock C454370_Block;
struct C454370_BlockUser { u8 pad[0x284]; u32 m_block; };
inline u8 TestOn(InterfaceManager_Process* m, const C454370_Test* t, C454370_Slot* s) { return m->TestCond(t, s); }
inline void InterfaceManager_Process::StartTimerP(__w64 unsigned int id, bool queued, const C456B30_Ops* ops, const C454370_Time* t, __w64 unsigned int e) { InterfacePlay(id, queued, ops, *t, e); }

// FUNCTION: PMR 0x004561D0
int InterfaceManager_Process::Evaluate(C454370_Slot* s, C454370_Expr* e)
{
    int a = e->m_args->m_a;
    int b = e->m_args->m_b;
    if (e->m_args->m_aVar)
        a = s->m_vars[e->m_args->m_a];
    if (e->m_args->m_bVar)
        b = s->m_vars[e->m_args->m_b];
    return GameSettings()->GetCodeVariable(e->m_kind, a, 0, b, 0);
}

// FUNCTION: PMR 0x00453C40
void InterfaceManager_Process::RemoveOrder(u32 slot)
{
    for (u32 i = 0; i < m_orderCount; i++) {
        if (m_order[i] == slot) {
            m_orderCount--;
            for (; i < m_orderCount; i++)
                m_order[i] = m_order[i + 1];
            return;
        }
    }
}

// FUNCTION: PMR 0x00456DC0 // PSP: InterfaceManager_Process::InterfacePlay(Script_Interface*, char, TACScript_InterfaceData*, Vector2, Player_Base*)
void InterfaceManager_Process::InterfacePlay(__w64 unsigned int id, bool queued, const C456B30_Ops* ops, C454370_Time t, __w64 unsigned int e)
{
    int slot = -1;
    if (queued) {
        AddTimer(id, ops, t, e);
    } else {
        slot = CreateInterface(id, e, 0, 0);
        if (t.m_0 != 0.0f || t.m_4 != 0.0f) {
            C454370_Slot* s = &m_slots[slot];
            s->m_92 = 1;
            s->m_60 = t.m_0;
            s->m_64 = t.m_4;
            s->m_68 = 0;
        }
    }
    InterfaceUpdateData(slot, ops);
}

// Debug outline of a rectangle: four coloured lines.
struct C454D10_Vec2 { float x, y; C454D10_Vec2& operator=(const C454D10_Vec2& o) { memcpy(this, &o, 8); return *this; } };
struct C454D10_Line { C454D10_Vec2 a, b; u32 ca, cb; void Set(const C454D10_Vec2& p, const C454D10_Vec2& q, u32 c) { ca = c; cb = c; a = p; b = q; }
 void Set2(C454D10_Vec2 p, C454D10_Vec2 q, u32 c) { a = p; b = q; ca = c; cb = c; } };
struct C454A00_Vtx;
namespace Gfx { class GFX_Base { public: void* CreateLine(u32 a, u32 b, u32 c, u32 d); C454A00_Vtx* CreateQuadFlat(u32 a, u32 tex, u32 c, u32 d, u32 e, u32 f); }; }
void InterfaceManager_Process::DrawRect(const C454D10_Vec2* p, float w, float h, u32 color)
{
    C454D10_Line* l = (C454D10_Line*)Singleton<Gfx::GFX_Base>::pSingleton->CreateLine(4, 5, 10, 0);
    C454D10_Vec2 o = *p;
    l[0].ca = color; l[0].cb = color;
    l[1].ca = color; l[1].cb = color;
    l[2].ca = color; l[2].cb = color;
    l[3].ca = color; l[3].cb = color;
    C454D10_Vec2 tr = o;
    tr.x += w;
    C454D10_Vec2 bl = o;
    bl.y += h;
    C454D10_Vec2 br = o;
    br.x += w;
    br.y += h;
    l[0].a = o;
    l[0].b = tr;
    l[1].a = o;
    l[1].b = bl;
    l[2].a = br;
    l[2].b = tr;
    l[3].a = br;
    l[3].b = bl;
}

struct C454370_Rules { u32 m_count; C454370_Rule* m_rules; };
namespace IO { class InputManager { public: int GetButtonState(u32 owner, u32 type); }; }
// FUNCTION: PMR 0x00456370 // PSP: InterfaceManager_Process::ProcessInput(InterfaceData*, InterfaceObject*, Script_Interface_Triggers_ARRAY*, char)
int InterfaceManager_Process::ProcessInput(C454370_Slot* s, InterfaceObject* p, const C454370_Rules* list, bool force)
{
    if (p && p->m_208)
        return 1;
    for (u32 i = 0; i < list->m_count; i++) {
        C454370_Rule* r = &list->m_rules[i];
        int go;
        if (r->m_type == 0x400) {
            if (s->m_script2->m_kind != 8)
                continue;
            bool ok = true;
            u32 n = s->m_used;
            for (u32 j = 0; j < n; j++) {
                if (!ok)
                    break;
                if (s->m_parts[j].m_type == 6 && s->m_parts[j].m_partDef->m_c == 3) {
                    C454370_Slot* t = &m_slots[s->m_parts[j].m_child];
                    if (!t->m_varCount || t->m_vars[0] != 1)
                        ok = false;
                }
            }
            if (!ok)
                continue;
            go = 1;
        } else if (r->m_type == 0x402) {
            if (!TestOn(this, (const C454370_Test*)r->m_trigger, s))
                continue;
            go = 1;
        } else {
            if (!force)
                continue;
            go = Singleton<IO::InputManager>::pSingleton->GetButtonState(s->m_16c, r->m_type) == 3;
            if (!go)
                continue;
        }
        if (!RunRule(s, (__w64 unsigned int)p, r, go))
            return 0;
    }
    return 1;
}

struct C454370_Set;
class FileStreaming_Process { public: void ReleaseDataPack(int id, u32 b, u32 c); int LoadDataPack(__w64 int key, u32 a, int b, char c, int d);
    C454370_Set* InitializeDataPack(int q, u32 a, char b); __w64 int GetScript(C454370_Set* s, int id); };
class ThingManager;
struct C453F40_Desc;
struct C4564F0_Obj { u8 pad[0x20]; C453F40_Desc* m_desc; u8 pad24[0x10]; u32 m_34; };
struct C4564F0_Entry { C4564F0_Obj* m_obj; u8 pad4[0xC]; int m_key; int m_id; u32 m_18; u8 pad1c[0x10]; };
struct C4564F0_List { u32 m_count; C4564F0_Entry* m_entries; };
struct C4564F0_Item { u8 pad[PMR_VIEW_SIZE(0x254, 0x32C)]; u32 m_entry; u8 pad258[8]; __w64 int m_thing; __w64 unsigned int m_fx; };
// FUNCTION: PMR 0x004564F0 // PSP: InterfaceManager_Process::PlayNextDigitalSoundPack(InterfaceObject*, Script_Ele_Dialog*, Player_Base*)
void InterfaceManager_Process::PlayNextDigitalSoundPack(C4564F0_Item* it, const C4564F0_List* list, __w64 unsigned int arg)
{
    FileStreaming_Process* things = FileStreaming();
    bool released = false;
    if (it->m_thing) {
        Thing_SoundSequence_Stop(Singleton<ThingManager_Process>::pSingleton, (Thing_Base*)it->m_fx);
        things->ReleaseDataPack(m_queries[m_queryTail - 1].m_id, m_c94b0, 0);
        released = true;
        it->m_thing = 0;
    }
    if (m_queryTail == 15)
        m_queryTail = 0;
    it->m_thing = things->GetScript(m_queries[m_queryTail].m_set, list->m_entries[it->m_entry].m_id);
    if (it->m_thing)
        it->m_fx = (__w64 unsigned int)Thing_SoundSequence_Play(FxCtx(), (Script_Sound_Sequence*)it->m_thing, 0, 0, (Player_Base*)arg);
    int mode = 1;
    m_queryTail += 1;
    if (released) {
        for (; m_queryNext < list->m_count; m_queryNext++) {
            if (list->m_entries[m_queryNext].m_key)
                break;
        }
        if (m_queryNext < list->m_count) {
            if (GetCurrentGameState() == 4)
                mode = 3;
            C4564F0_Entry* e = &list->m_entries[m_queryNext];
            int q = things->LoadDataPack(e->m_key, m_c94b0, e->m_id, 0, mode);
            C454370_Set* set = things->InitializeDataPack(q, m_c94b0, 1);
            if (m_queryHead == 15)
                m_queryHead = 0;
            m_queries[m_queryHead].m_id = q;
            m_queries[m_queryHead].m_set = set;
            m_queryNext += 1;
            m_queryHead += 1;
        }
    }
}

// FUNCTION: PMR 0x00453CA0 // PSP: InterfaceManager_Process::GetInterfaceObjects(unsigned int)
InterfaceObject* InterfaceManager_Process::GetInterfaceObjects(u32 n)
{
    u32 i;
    for (i = 0; m_c1cc4 > 0 && i < m_c1cc4 - 1; i++) {
        if (m_blocks[i].m_freed) {
            u32 sum = 0;
            u32 j;
            for (j = i + 1; j < m_c1cc4; j++) {
                if (!m_blocks[j].m_freed && m_blocks[j].m_size)
                    break;
                sum += m_blocks[j].m_size;
                memset(&m_blocks[j], 0, sizeof(C454370_Block));
            }
            m_blocks[i].m_size += sum;
            i = j - 1;
        }
    }
    u32 count = m_c1cc4;
    u32 k;
    for (k = 0; k < m_c1cc4; k++) {
        if (m_blocks[k].m_freed && m_blocks[k].m_size >= n) {
        if (k + 1 < count && (m_blocks[k + 1].m_freed || !m_blocks[k + 1].m_size)) {
            u32 idx = m_blocks[k].m_offset;
            InterfaceObject* p = &m_parts[idx];
            m_blocks[k].m_freed = 0;
            p->m_block = idx;
            m_blocks[k + 1].m_offset = m_blocks[k].m_offset + n;
            m_blocks[k + 1].m_size = m_blocks[k].m_size - n;
            m_blocks[k].m_size = n;
            m_blocks[k + 1].m_freed = 1;
            return p;
        }
        m_blocks[k].m_freed = 0;
        u32 idx = m_blocks[k].m_offset;
        InterfaceObject* p = &m_parts[idx];
        p->m_block = idx;
        return p;
        }
    }
    if (count + n > 800) {
        sbi::SingletonPtr<sbi::Log>() << sbi::startl << "RAN OUT OF INTERFACES!!!" << sbi::endl;
        return 0;
    }
    if (count >= 80)
        return 0;
    u32 idx = m_c1cc0;
    InterfaceObject* p = &m_parts[idx];
    p->m_block = idx;
    m_blocks[m_c1cc4].m_offset = idx;
    m_blocks[m_c1cc4].m_size = n;
    m_blocks[m_c1cc4].m_freed = 0;
    m_c1cc0 += n;
    m_c1cc4 += 1;
    return p;
}

struct C455AF0_Sets { u32 m_count; C4564F0_List* m_lists; u32 m_var; };
struct C455AF0_Holder { u8 pad[PMR_VIEW_SIZE(0x22C, 0x2E8)]; C455AF0_Sets* m_sets; };
struct C454370_Set { u8 pad[PMR_DATAPACK_SNDSIZE]; u32 m_count; };
struct C451840_Info { u8 pad[PMR_VIEW_SIZE(0x8C, 0xC8)]; float m_8c, m_90, m_94, m_98; };
class World_Process { public: C451840_Info* World_GetWorldData(); };
// FUNCTION: PMR 0x00455AF0 // PSP: InterfaceManager_Process::PreprocessInterface(InterfaceData*)
void InterfaceManager_Process::PreprocessInterface(C454370_Slot* s)
{
    FileStreaming_Process* things = FileStreaming();
    m_queryHead = 0;
    m_queryTail = 0;
    m_queryNext = 0;
    C455AF0_Holder* h = (C455AF0_Holder*)s->m_sets;
    if (h) {
        C455AF0_Sets* sets = h->m_sets;
        u32 idx = s->m_vars[sets->m_var];
        u32 total = 0;
        if (idx >= sets->m_count)
            idx = sets->m_count - 1;
        if (!sets->m_count)
            return;
        C4564F0_List* l = &sets->m_lists[idx];
        for (u32 i = 0; i < l->m_count; i++) {
            if (l->m_entries[i].m_obj) {
                if (!l->m_entries[i].m_obj->m_desc)
                    continue;
                l->m_entries[i].m_obj->m_34 = AddFont(l->m_entries[i].m_obj->m_desc);
            }
            if (!l->m_entries[i].m_18 && l->m_entries[i].m_key && m_queryHead < 15 && total < 1000000) {
                int mode = 1;
                if (GetCurrentGameState() == 4)
                    mode = 3;
                int q = things->LoadDataPack(l->m_entries[i].m_key, m_c94b0, l->m_entries[i].m_id, 0, mode);
                C454370_Set* set = things->InitializeDataPack(q, m_c94b0, 1);
                m_queries[m_queryHead].m_id = q;
                m_queries[m_queryHead].m_set = set;
                m_queryHead += 1;
                total += set->m_count;
                m_queryNext = i + 1;
            }
        }
    }
    m_queryTail = 0;
    s->m_15c = 0;
    s->m_160 = 0;
    C451840_Info* info = World()->World_GetWorldData();
    for (u32 j = 0; j < s->m_used; j++) {
        if (s->m_parts[j].m_partDef->m_c == 0x25 && info) {
            s->m_15c = &s->m_parts[j];
            s->m_164 = -(info->m_94 * info->m_8c);
            s->m_168 = -((1.0f - info->m_90) * info->m_98);
        }
    }
}

// Draws the script refs (sprites) owned by an item: a quad around the ref's anchor, rotated by its angle.
#if defined(_MSC_VER)
struct C454A00_Item { u8 pad[0x250]; u32 m_owner; u8 pad254[0x3C]; u32 m_290; };
#else
struct C454A00_Item { u8 pad[0x328]; u32 m_owner; u8 pad254[0x4C]; u32 m_290; };
#endif
struct C454A00_Vtx { float x, y, u, v; };
// FUNCTION: PMR 0x00454A00 // PSP: InterfaceManager_Process::DrawEmitter(InterfaceObject*)
void InterfaceManager_Process::DrawEmitter(const C454A00_Item* it)
{
    u32 owner = it->m_owner;
    for (u32 i = 0; i < 300; i++) {
        C454370_Ref* r = &m_refs[i];
        if (r->m_active && r->m_owner == owner) {
            u32 e = r->m_92 ? 0 : it->m_290;
            C454A00_Vtx* q = Singleton<Gfx::GFX_Base>::pSingleton->CreateQuadFlat(1, r->m_90, r->m_3c, r->m_def->m_4, e, 0);
            q[0].u = 0.0f;
            q[0].v = 0.0f;
            q[1].u = 1.0f;
            q[1].v = 0.0f;
            q[2].u = 1.0f;
            q[2].v = 1.0f;
            q[3].u = 0.0f;
            q[3].v = 1.0f;
            float ox = r->m_def->m_10 * r->m_w * 0.5f;
            ox += r->m_w * 0.5f;
            ox = -ox;
            float oy = r->m_def->m_14 * r->m_h * 0.5f;
            oy += r->m_h * 0.5f;
            oy = -oy;
            q[0].x = ox;
            q[0].y = oy;
            q[1].x = ox + r->m_w;
            q[1].y = oy;
            q[2].x = ox + r->m_w;
            q[2].y = oy + r->m_h;
            q[3].x = ox;
            q[3].y = oy + r->m_h;
            if (r->m_angle != 0.0f) {
                float s, c;
                SinCos(r->m_angle, &s, &c);
                for (int k = 0; k < 4; k++) {
                    float x = q[k].x;
                    float y = q[k].y;
                    q[k].x = x * c - y * s + r->m_x;
                    q[k].y = x * s + y * c + r->m_y;
                }
            } else {
                for (int k = 0; k < 4; k++) {
                    q[k].x += r->m_x;
                    q[k].y += r->m_y;
                }
            }
        }
    }
}

struct C457360_Src2 { u8 pad[sizeof(void*) == 8 ? 0x60 : 0x34]; u32 m_owner; };
struct C457360_Src { u8 pad[PMR_PLAYER_THING]; C457360_Src2* m_44; };
struct C457360_Val { u8 m_isVar; u8 pad[3]; u32 m_value; };
struct C457360_Pair { u8 m_aVar, m_bVar; u8 pad[2]; u32 m_a, m_b; };
struct C457360_SoundDef { u32 m_id; C457360_Pair* m_args; };
struct C457360_SoundOp { C457360_SoundDef* m_def; C457360_Val* m_val; };
struct C457360_VarOp { u32 m_var; u8 m_op; u8 m_isVar; u16 m_value; u8 m_flag; };
struct C457360_PartOp { u32 m_part; u8 m_mode; u8 m_valKind; u8 pad[2]; u32 m_value; };
struct C457360_Op { __w64 unsigned int m_0; u16 m_type; u8 pad6[PMR_VIEW_SIZE(2, 0x6)]; void* m_arg; };
struct C457360_Ops { u32 m_count; C457360_Op* m_ops; };
// FUNCTION: PMR 0x00457360 // PSP: InterfaceManager_Process::ExecuteActions(InterfaceData*, Script_Ele_Actions_ARRAY*)
void InterfaceManager_Process::ExecuteActions(C454370_Slot* s, const C457360_Ops* ops)
{
    for (u32 i = 0; i < ops->m_count; i++) {
        const C457360_Op* op = &ops->m_ops[i];
        switch (op->m_type) {
        case 2: {
            const C457360_PartOp* a = (const C457360_PartOp*)op->m_arg;
            u32 phase = 0;
            if (a->m_part >= s->m_used)
                break;
            InterfaceObject* p = &s->m_parts[a->m_part];
            switch (a->m_mode) {
            case 0: phase = 0; break;
            case 1: phase = 1; break;
            case 2: phase = 2; break;
            case 3: phase = 3; break;
            case 4:
                if (p->m_208) {
                    p->m_208 = 0;
                    p->Reset();
                    p->m_20c = 1;
                }
                continue;
            case 5:
                p->m_208 = 1;
                continue;
            }
            u32 v;
            if (a->m_valKind == 10)
                v = s->m_vars[a->m_value];
            else
                v = a->m_value;
            p->SetState(s, phase, v);
            break;
        }
        case 1: {
            const C457360_SoundOp* a = (const C457360_SoundOp*)op->m_arg;
            u32 owner = 0;
            if (s->m_8 && s->m_8->m_44)
                owner = s->m_8->m_44->m_owner;
            C457360_SoundDef* d = a->m_def;
            u32 x;
            if (d->m_args->m_aVar)
                x = s->m_vars[d->m_args->m_a];
            else
                x = d->m_args->m_a;
            u32 y;
            if (d->m_args->m_bVar)
                y = s->m_vars[d->m_args->m_b];
            else
                y = d->m_args->m_b;
            u32 z;
            if (a->m_val->m_isVar)
                z = s->m_vars[a->m_val->m_value];
            else
                z = a->m_val->m_value;
            if (GameSettings())
                GameSettings()->SetCodeVariable(d->m_id, x, z, owner, y, 0);
            break;
        }
        case 0: {
            const C457360_VarOp* a = (const C457360_VarOp*)op->m_arg;
            u32 var = a->m_var;
            int v = a->m_value;
            int cur = s->m_vars[var];
            if (a->m_isVar)
                v = s->m_vars[v];
            switch (a->m_op) {
            case 4: SetVar(s, var, v); break;
            case 0: SetVar(s, var, cur + v); break;
            case 1: SetVar(s, var, cur - v); break;
            case 2: SetVar(s, var, cur * v); break;
            case 3: SetVar(s, var, cur / v); break;
            case 6: SetVar(s, var, 1); break;
            case 7: SetVar(s, var, 0); break;
            }
            if (a->m_flag) {
                C454370_VarDef* d = &s->m_script2->m_vars->m_defs[a->m_var];
                if (d->m_type == 7) {
                    u8* p = (u8*)d->m_c;
                    if (a->m_flag == 1)
                        *p = 0;
                    else
                        *p = 1;
                }
            }
            UpdateVariables(s, (u8)0, (C455360_Ctx*)0, (u8)0);
            ClampVariable(s, a->m_var);
            break;
        }
        case 3:
            if (op->m_arg)
                Thing_SoundSequence_Play(FxCtx(), (Script_Sound_Sequence*)op->m_arg, 0, 0, s->m_player);
            break;
        case 100: {
            __w64 unsigned int id = (__w64 unsigned int)ops->m_ops[i].m_arg;
            const C456B30_Ops* next = (const C456B30_Ops*)ops->m_ops[i].m_0;
            C454370_Time t(0.0f, 0.0f);
            int k = FindSlot(id);
            if (k != -1)
                Remove(k);
            StartTimerP(id, 0, next, &t, (__w64 unsigned int)s->m_8);
            break;
        }
        case 101: {
            int k = FindSlot((__w64 unsigned int)op->m_arg);
            if (k != -1)
                Remove(k);
            break;
        }
        }
    }
}

struct C456B30_Op { u8 m_var; u8 m_op; u8 pad[2]; int m_value; };
#if defined(_MSC_VER)
struct C456B30_Ops { u32 m_targetCount; u32* m_targets; u32 m_count; C456B30_Op* m_ops; const C456B30_Op& Op(u32 i) const { return m_ops[i]; } };
#else
struct C456B30_Ops { u32 m_targetCount; const char*** m_targets; u32 m_count; C456B30_Op* m_ops; const C456B30_Op& Op(u32 i) const { return m_ops[i]; } };
#endif
struct C456B30_PartDef { u8 m_kind; u8 m_target; };
// FUNCTION: PMR 0x00456B30 // PSP: InterfaceManager_Process::InterfaceUpdateData(unsigned int, TACScript_InterfaceData*)
void InterfaceManager_Process::InterfaceUpdateData(u32 slot, const C456B30_Ops* ops)
{
    if (slot < 0x46 && ops) {
        C454370_Slot* s = &m_slots[slot];
        for (u32 i = 0; i < ops->m_count; i++) {
            u32 var = ops->Op(i).m_var;
            int v = ops->Op(i).m_value;
            if (var < s->m_varCount) {
                u8 type = s->m_script2->m_vars->m_defs[var].m_type;
                if (type == 0 || type == 7) {
                    int cur = s->m_vars[var];
                    switch (ops->m_ops[i].m_op) {
                    case 4: SetVar(s, var, v); break;
                    case 0: SetVar(s, var, cur + v); break;
                    case 1: SetVar(s, var, cur - v); break;
                    case 2: SetVar(s, var, cur * v); break;
                    case 3:
                        if (v != 0)
                            SetVar(s, var, cur / v);
                        break;
                    }
                    ClampVar((C454370_Ctx*)s, var);
                }
            }
        }
        for (u32 j = 0; j < s->m_used; j++) {
            InterfaceObject* p = &s->m_parts[j];
            if (p->m_type == 5) {
                const C456B30_PartDef* d = (const C456B30_PartDef*)p->m_22c;
                if (d->m_kind == 2 && d->m_target < ops->m_targetCount)
                    p->SetText(ops->m_targets[d->m_target]);
            }
        }
    }
}

#if 0
int InterfaceManager_Process::RunRule(C454370_Slot* s, __w64 unsigned int a, C454370_Rule* r, u16 b)
{
    u8 ok = true;
    s->m_91 = 0;
    u32 i = 0;
    for (; i < r->m_condCount && ok == true; i++) {
        ok = false;
        switch (r->m_conds[i].m_type) {
        case 0:
            ok = true;
            break;
        case 1:
            ok = false;
            break;
        case 2:
            ok = TestOn(this, r->m_conds[i].m_arg, s);
            break;
        }
    }
    if (ok == true) {
        for (i = 0; i < r->m_actionCount; i++)
            ButtonAction(s, a, r, &r->m_actions[i], b);
    }
    return 1;
}
#endif

struct C4567D0_Item { int m_id; u8 pad4[PMR_VIEW_SIZE(0x1C, 0x2C)]; float m_value; };
struct C4567D0_List { u32 m_count; C4567D0_Item** m_items; };
struct C4567D0_Sub { u8 pad[PMR_VIEW_SIZE(0x18, 0x30)]; C4567D0_List* m_list; };   // WorldData::m_tac
struct C4567D0_World { u8 pad[PMR_VIEW_SIZE(0x2C, 0x40)]; C4567D0_Sub* m_2c; };   // World_Process::m_2c
struct C4567D0_Link { u8 m_0; u8 m_part; u8 m_2; u8 m_var; };
#if 0
void InterfaceManager_Process::SetVar(C454370_Slot* s, u32 var, int value)
{
    if (var < 42 && var < s->m_script2->m_vars->m_count) {
        int before = s->m_vars[var];
        s->m_vars[var] = value;
        ClampVariable(s, var);
        C454370_VarDef* d = &s->m_script2->m_vars->m_defs[var];
        switch (d->m_type) {
        case 9: {
            const C4567D0_Link* l = (const C4567D0_Link*)d->m_c;
            if (l->m_part < s->m_used) {
                C454370_Slot* o = &m_slots[s->m_parts[l->m_part].m_child];
                if (o && !o->m_95)
                    SetVar(o, l->m_var, value);
            }
            break;
        }
        case 4: {
            C4567D0_World* w = (C4567D0_World*)World();
            if (w && w->m_2c && w->m_2c->m_list) {
                for (u32 i = 0; i < w->m_2c->m_list->m_count; i++) {
                    C4567D0_Item* it = w->m_2c->m_list->m_items[i];
                    if (it->m_id == s->m_script2->m_vars->m_defs[var].m_8)
                        it->m_value = (float)s->m_vars[var];
                }
            }
            break;
        }
        case 1: {
            u32 owner = 0;
            if (s->m_8 && s->m_8->m_44)
                owner = s->m_8->m_44->m_owner;
            C457360_SoundDef* sd = (C457360_SoundDef*)d->m_c;
            u32 x = sd->m_args->m_a;
            u32 y = sd->m_args->m_b;
            if (sd->m_args->m_aVar)
                x = s->m_vars[sd->m_args->m_a];
            if (sd->m_args->m_bVar)
                y = s->m_vars[sd->m_args->m_b];
            if (GameSettings())
                GameSettings()->SetCodeVariable(sd->m_id, x, s->m_vars[var], owner, y, 0);
            break;
        }
        }
        UpdateVariables(s, (u8)0, (C455360_Ctx*)0, (u8)0);
        if (s->m_script2->m_notify && s->m_vars[var] != before)
            OnVarChanged(s, var, before, s->m_vars[var]);
    }
}
#endif

// FUNCTION: PMR 0x00455780 // PSP: InterfaceManager_Process::SetLoadState(InterfaceData*, unsigned int)
void InterfaceManager_Process::SetLoadState(C454370_Slot* s, u32 mode)
{
    if (s->m_linked && s->m_97) {
        C454370_Slot* p = &m_slots[s->m_parent];
        if (s->m_4 == p->m_4)
            return;
        mode = p->m_4;
    }
    s->m_14 = 0;
    if (s->m_18)
        Thing_SoundSequence_Stop(FxCtx(), (Thing_Base*)s->m_18);
    s->m_18 = 0;
    switch (mode) {
    case 2: {
        s->m_4 = 2;
        for (u32 i = 0; i < s->m_used; i++) {
            s->m_parts[i].SetState(s, 1, 0);
            if (s->m_parts[i].m_type == 6) {
                if (m_slots[s->m_parts[i].m_child].m_97)
                    SetLoadState(&m_slots[s->m_parts[i].m_child], 2);
                m_slots[s->m_parts[i].m_child].m_95 = s->m_parts[i].m_208;
            }
        }
        if (s->m_owner_c)
            SetObjectReactive(s, 0, s->m_owner_c->m_globals->m_rules->m_0);
        __w64 unsigned int id = s->m_script2->m_28;
        if (id)
            s->m_18 = (__w64 unsigned int)Thing_SoundSequence_Play(FxCtx(), (Script_Sound_Sequence*)id, 0, 0, s->m_player);
        break;
    }
    case 1: {
        s->m_4 = 1;
        for (u32 i = 0; i < s->m_used; i++) {
            s->m_parts[i].SetState(s, 5, 0);
            if (s->m_parts[i].m_type == 6) {
                if (m_slots[s->m_parts[i].m_child].m_97)
                    SetLoadState(&m_slots[s->m_parts[i].m_child], 1);
                m_slots[s->m_parts[i].m_child].m_95 = s->m_parts[i].m_208;
            }
        }
        s->m_14 = s->m_script2->m_18;
        __w64 unsigned int id = s->m_script2->m_34;
        if (id)
            s->m_18 = (__w64 unsigned int)Thing_SoundSequence_Play(FxCtx(), (Script_Sound_Sequence*)id, 0, 0, s->m_player);
        break;
    }
    case 0: {
        s->m_4 = 0;
        for (u32 i = 0; i < s->m_used; i++) {
            s->m_parts[i].SetState(s, 4, 0);
            if (s->m_parts[i].m_type == 6) {
                if (m_slots[s->m_parts[i].m_child].m_97)
                    SetLoadState(&m_slots[s->m_parts[i].m_child], 0);
                m_slots[s->m_parts[i].m_child].m_95 = s->m_parts[i].m_208;
            }
        }
        s->m_14 = s->m_script2->m_14;
        __w64 unsigned int id = s->m_script2->m_24;
        if (id)
            s->m_18 = (__w64 unsigned int)Thing_SoundSequence_Play(FxCtx(), (Script_Sound_Sequence*)id, 0, 0, s->m_player);
        break;
    }
    }
}

// FUNCTION: PMR 0x00453E80 // PSP: InterfaceManager_Process::AddInterfaceToRender(unsigned int, unsigned int)
void InterfaceManager_Process::AddInterfaceToRender(u32 slot, u32 priority)
{
    u32 n = m_orderCount;
    if (n == 0) {
        m_order[n] = slot;
        m_orderCount++;
        return;
    }
    u32 at = 0xFFFFFFFF;
    for (u32 i = 0; i < m_orderCount; i++) {
        if (priority > m_slots[m_order[i]].m_script2->m_priority) {
            at = i;
            break;
        }
    }
    if (at != 0xFFFFFFFF) {
        for (u32 j = n; j > at; j--)
            m_order[j] = m_order[j - 1];
        m_order[at] = slot;
        m_orderCount++;
        return;
    }
    m_order[n] = slot;
    m_orderCount++;
}

// FUNCTION: PMR 0x00454FB0 // PSP: InterfaceManager_Process::Create(EngineProcesses*, unsigned int, unsigned int, unsigned int)
int InterfaceManager_Process::Create(__w64 unsigned int scene, u32 b, u32 c, u32 d)
{
    m_c1cc0 = 0;
    m_c1cc4 = 0;
    m_c2088 = 0;
    m_c208c = 0;
    m_c2094 = 0;
    m_c2098 = 0;
    m_orderCount = 0;
    m_c937c = 0;
    m_c9380 = 0;
    m_c9384 = 1;
    m_c9488 = 0;
    m_c9489 = 0;
    m_c948a = 0;
    m_c948b = 0;
    m_c948c = 0;
    m_c948d = 0;
    m_c9490 = 0;
    m_target = 0;
    m_c9498 = 0;
    m_c949c = 0;
    m_c94a0 = 0;
    m_c94a4 = 0;
    m_c94a8 = 0;
    m_c94ac = 0;
    m_c94b0 = c;
    m_c94b4 = d;
    m_c94b8 = b;
    m_20 = 0;
    m_c94bc = 1;
    m_processes = (EngineProcesses*)scene;
    return 1;
}

struct C455360_Ctx { u8 pad[PMR_VIEW_SIZE(0x14, 0x20)]; int m_14; u8 pad18[PMR_VIEW_SIZE(0x34 - 0x18, 0x48 - 0x24)]; };   // ThingInterfaceInfo
struct C455360_Args { u8 m_aVar; u8 m_bVar; u8 pad2[2]; int m_a; int m_b; };
struct C455360_Query { u32 m_code; C455360_Args* m_args; };
struct C455360_Range { int m_lo, m_hi; };
struct C455360_Timer { u8 m_paused; u8 m_dir; };
struct C455360_Op { u8 m_op; u8 m_src; u8 pad2[2]; u32 m_value; u8 pad8[PMR_VIEW_SIZE(4, 8)]; };
struct C455360_Ops { u32 m_count; C455360_Op* m_ops; };
extern "C" int RandomAdd_s32(int lo, int hi);
// FUNCTION: PMR 0x00455360 // PSP: InterfaceManager_Process::UpdateVariables(InterfaceData*, char, ThingInterfaceInfo*, char)
void InterfaceManager_Process::UpdateVariables(C454370_Slot* s, u8 all, C455360_Ctx* ctx, u8 tick)
{
    for (u32 i = 0; i < s->m_varCount; i++) {
        if (!all && !s->m_script2->m_vars->m_defs[i].m_20)
            continue;
        switch (s->m_script2->m_vars->m_defs[i].m_type) {
        case 0:
            if (all)
                s->m_vars[i] = s->m_script2->m_vars->m_defs[i].m_8;
            break;
        case 1: {
            C455360_Query* q = (C455360_Query*)s->m_script2->m_vars->m_defs[i].m_c;
            u32 owner = 0;
            if (s->m_8 && s->m_8->m_44)
                owner = s->m_8->m_44->m_owner;
            if (GameSettings()) {
                int a = q->m_args->m_a;
                int b = q->m_args->m_b;
                if (q->m_args->m_aVar)
                    a = s->m_vars[q->m_args->m_a];
                if (q->m_args->m_bVar)
                    b = s->m_vars[q->m_args->m_b];
                s->m_vars[i] = GameSettings()->GetCodeVariable(q->m_code, a, owner, b, 0);
            } else
                s->m_vars[i] = 0;
            break;
        }
        case 2:
            s->m_vars[i] = s->m_96;
            break;
        case 3:
            if (s->m_owner_c)
                s->m_vars[i] = s->m_owner_c->m_globals->m_rules->m_0;
            else
                s->m_vars[i] = 0;
            break;
        case 4: {
            C4567D0_World* w = (C4567D0_World*)World();
            if (w && w->m_2c && w->m_2c->m_list) {
                s->m_vars[i] = 0;
                for (u32 k = 0; k < w->m_2c->m_list->m_count; k++) {
                    C4567D0_Item* it = w->m_2c->m_list->m_items[k];
                    if (it->m_id == s->m_script2->m_vars->m_defs[i].m_8)
                        s->m_vars[i] = (int)it->m_value;
                }
            }
            break;
        }
        case 5: {
            C455360_Range* r = (C455360_Range*)s->m_script2->m_vars->m_defs[i].m_c;
            s->m_vars[i] = RandomAdd_s32(r->m_lo, r->m_hi);
            break;
        }
        case 6: {
            C455360_Ctx local;
            if (!ctx) {
                if (!all || !s->m_fill2)
                    break;
                s->m_fill2(this, &local);
                ctx = &local;
            }
            if (*(u16*)s->m_script2->m_vars->m_defs[i].m_c == 1000)
                s->m_vars[i] = ctx->m_14;
            break;
        }
        case 7: {
            C455360_Timer* t = (C455360_Timer*)s->m_script2->m_vars->m_defs[i].m_c;
            if (all)
                s->m_vars[i] = s->m_script2->m_vars->m_defs[i].m_8;
            if (!t->m_paused && tick) {
                int ms = g_iDeltaTimeMS ;
                switch (t->m_dir) {
                case 0:
                    s->m_vars[i] -= ms;
                    break;
                case 1:
                    s->m_vars[i] += ms;
                    break;
                }
            }
            break;
        }
        case 8: {
            C455360_Ops* ops = (C455360_Ops*)s->m_script2->m_vars->m_defs[i].m_c;
            for (u32 k = 0; k < ops->m_count; k++) {
                C455360_Op* o = &ops->m_ops[k];
                int x = 0;
                switch (o->m_src) {
                case 0:
                    x = o->m_value;
                    break;
                case 1:
                case 2:
                    if ((int)o->m_value < (int)s->m_varCount)
                        x = s->m_vars[o->m_value];
                    break;
                case 3:
                    if ((u32)s->m_vars[i] < s->m_varCount)
                        x = s->m_vars[s->m_vars[i]];
                    break;
                }
                switch (o->m_op) {
                case 4:
                    s->m_vars[i] = x;
                    break;
                case 0:
                    s->m_vars[i] += x;
                    break;
                case 1:
                    s->m_vars[i] -= x;
                    break;
                case 2:
                    s->m_vars[i] *= x;
                    break;
                case 3:
                    s->m_vars[i] /= x;
                    break;
                }
            }
            break;
        }
        case 9: {
            const C4567D0_Link* l = (const C4567D0_Link*)s->m_script2->m_vars->m_defs[i].m_c;
            s->m_vars[i] = 0;
            if (l->m_part < s->m_used) {
                C454370_Slot* o = &m_slots[s->m_parts[l->m_part].m_child];
                if (o && !o->m_95)
                    s->m_vars[i] = o->m_vars[l->m_var];
            }
            break;
        }
        }
        int old = s->m_vars[i];
        ClampVariable(s, i);
        if (all && s->m_vars[i] != old)
            SetVar(s, i, s->m_vars[i]);
    }
}

struct C4566E0_Def { u8 pad[3]; u8 m_3; };
class Thing_RadarBlip
{
public:
    void DrawReticule();
    bool Hidden() { return (m_flags >> 1) & 1; }
    u8 pad[sizeof(void*) == 8 ? 0x5C : 0x30];
    u32 m_flags;
    u8 pad34[sizeof(void*) == 8 ? 0x178 - 0x60 : 0x130 - 0x34];
    C4566E0_Def* m_def;
    u8 pad134[sizeof(void*) == 8 ? 0x26E - 0x180 : 0x21E - 0x134];
    u8 m_21e;
    u8 pad21f[sizeof(void*) == 8 ? 0x290 - 0x26F : 0x240 - 0x21F];
};
static inline ThingManager_Process* Things4566E0(InterfaceEngine* s) { InterfaceEngine_Things* c = s; return (ThingManager_Process*)c->m_things; }
// FUNCTION: PMR 0x004566E0 // PSP: InterfaceManager_Process::RenderReticules()
void InterfaceManager_Process::RenderReticules()
{
    if (!World()->World_GetWorldData())
        return;
    ThingTypeData* pool = Things4566E0(m_scene)->GetThingTypeData(0x129A4AB6);
    if (!pool)
        return;
    Thing_RadarBlip* items = (Thing_RadarBlip*)pool->m_pThings;
    for (u32 i = 0; i < pool->m_thingCount; i++) {
        Thing_RadarBlip* it = &items[i];
        if (!it->Hidden() && it->m_def->m_3 && it->m_21e)
            it->DrawReticule();
    }
}

// FUNCTION: PMR 0x00455270 // PSP: InterfaceManager_Process::ProcessAdded(ProcessManager*, Process_Base*)
void InterfaceManager_Process::ProcessAdded(ProcessManager* a, Process_Base*)
{
    if (!m_active) {
        InterfaceEngine_Things* c = m_scene;
        if (c->m_things) {
            InterfaceEngine_FileStreaming* sa = m_scene;
            if (sa->m_fileStreaming) {
                InterfaceEngine_World* sb = m_scene;
                if (sb->m_world) {
                    m_20 = (__w64 unsigned int)a;
                    m_c1cc0 = 0;
                    m_c1cc4 = 0;
                    m_orderCount = 0;
                    m_c2088 = 0;
                    for (u32 i = 0; i < 0x46; i++) {
                        m_slots[i].m_index = (u8)i;
                        m_slots[i].m_used = 0;
                        m_slots[i].m_index = (u8)i;
                    }
                    m_target = 0;
                    m_c9498 = 0;
                    m_c94a0 = 0;
                    m_c94a4 = -1;
                    m_c94a8 = 0;
                    m_params[0] = 0;
                    m_params[1] = 0;
                    m_params[2] = 0;
                    memset(m_timers, 0, sizeof(m_timers));
                    ResetMarks();
                    m_c9385 = 1;
                    m_active = 1;
                }
            }
        }
    }
}

#if !defined(_MSC_VER)
#include <stddef.h>
#include "pmr/PackRecords_Script.h"
static_assert(sizeof(C454370_Test) == sizeof(Script_Interface_Test), "C454370_Test: Script_Interface_Test");
static_assert(offsetof(C4564F0_Item, m_entry) == offsetof(InterfaceObject, m_254) && offsetof(C4564F0_Item, m_thing) == offsetof(InterfaceObject, m_260)
              && offsetof(C4564F0_Item, m_fx) == offsetof(InterfaceObject, m_264), "C4564F0_Item: InterfaceObject");
static_assert(offsetof(C454370_Test, m_aExpr) == offsetof(Script_Interface_Test, m_aQuery) && offsetof(C454370_Test, m_bExpr) == offsetof(Script_Interface_Test, m_bQuery), "Script_Interface_Test queries");
static_assert(sizeof(C454370_Cond) == sizeof(Script_Interface_Condition), "C454370_Cond: Script_Interface_Condition");
static_assert(sizeof(C454370_Action) == sizeof(Script_Interface_Action), "C454370_Action: Script_Interface_Action");
static_assert(sizeof(C454370_Rule) == sizeof(Script_Interface_Triggers), "C454370_Rule: Script_Interface_Triggers");
static_assert(offsetof(C454370_Rule, m_conds) == offsetof(Script_Interface_Triggers, m_conditions), "Script_Interface_Triggers::m_conditions");
static_assert(offsetof(C454370_Rule, m_actions) == offsetof(Script_Interface_Triggers, m_actions), "Script_Interface_Triggers::m_actions");
static_assert(sizeof(C454370_Expr) == sizeof(Script_CodeQuery), "C454370_Expr: Script_CodeQuery");
static_assert(sizeof(C454370_VarDef) == sizeof(Script_Variable) && offsetof(C454370_VarDef, m_type) == offsetof(Script_Variable, m_kind)
              && offsetof(C454370_VarDef, m_min) == offsetof(Script_Variable, m_min) && offsetof(C454370_VarDef, m_maxVar) == offsetof(Script_Variable, m_maxVar)
              && offsetof(C454370_VarDef, m_20) == offsetof(Script_Variable, m_dynamic), "Script_Variable");
static_assert(sizeof(C454370_Event) == sizeof(Script_Ele_Event) && offsetof(C454370_Key, m_time) == offsetof(Script_Interface_Triggers, m_8)
              && offsetof(C454370_Anim, m_keyCount) == offsetof(Script_Ele_Button_Info, m_triggerCount) && offsetof(C454370_Anim, m_keys) == offsetof(Script_Ele_Button_Info, m_triggers), "button info");
static_assert(offsetof(C454370_PartDef, m_id) == offsetof(Script_Elements, m_4) && offsetof(C454370_PartDef, m_c) == offsetof(Script_Elements, m_type)
              && offsetof(C454370_PartDef, m_class) == offsetof(Script_Elements, m_kind) && offsetof(C454370_PartDef, m_animated) == offsetof(Script_Elements, m_selectable)
              && offsetof(C454370_PartDef, m_anim) == offsetof(Script_Elements, m_buttonInfo) && offsetof(C454370_PartDef, m_eventCount) == offsetof(Script_Elements, m_eventCount)
              && offsetof(C454370_PartDef, m_events) == offsetof(Script_Elements, m_events), "Script_Elements");
static_assert(offsetof(C454A00_Item, m_owner) == offsetof(InterfaceObject, m_250) && offsetof(C454A00_Item, m_290) == offsetof(InterfaceObject, m_290),
              "C454A00_Item: InterfaceObject");
static_assert(offsetof(Script_Interface, m_priority) == 0x20, "InterfaceData::m_70 (pmr/InterfaceManager_Process.h)");
static_assert(offsetof(C456B30_Ops, m_targets) == offsetof(Script_Ele_InterfaceData, m_strings) && offsetof(C456B30_Ops, m_count) == offsetof(Script_Ele_InterfaceData, m_opCount)
              && offsetof(C456B30_Ops, m_ops) == offsetof(Script_Ele_InterfaceData, m_ops) && sizeof(C456B30_Op) == 8, "Script_Ele_InterfaceData");
static_assert(offsetof(C454370_Owner, m_globals) == offsetof(InterfaceObject, m_partInfo) && offsetof(C454370_Globals, m_rules) == offsetof(Script_Elements, m_buttonInfo)
              && offsetof(C454370_RuleList, m_count) == offsetof(Script_Ele_Button_Info, m_triggerCount)
              && offsetof(C454370_RuleList, m_rules) == offsetof(Script_Ele_Button_Info, m_triggers), "InterfaceObject::m_partInfo / Script_Elements / Script_Ele_Button_Info");
static_assert(sizeof(C455360_Ops) == sizeof(Script_VarOps) && offsetof(C455360_Ops, m_ops) == offsetof(Script_VarOps, m_ops)
              && sizeof(C455360_Op) == sizeof(Script_VarOp) && offsetof(C455360_Op, pad8) == offsetof(Script_VarOp, m_8), "Script_VarOps / Script_VarOp");
static_assert(sizeof(C455360_Query) == sizeof(Script_CodeQuery) && offsetof(C455360_Query, m_args) == offsetof(Script_CodeQuery, m_args)
              && sizeof(C455360_Args) == sizeof(Script_CodeArgs) && sizeof(C455360_Range) == sizeof(Script_VarPair), "Script_CodeQuery / Script_CodeArgs / Script_VarPair");
#include "pmr/PackRecords_Course.h"
static_assert(offsetof(C451840_Info, m_8c) == offsetof(WorldGameHeader, m_8c) && offsetof(C451840_Info, m_98) == offsetof(WorldGameHeader, m_8c) + 0xC,
              "C451840_Info: WorldGameHeader");
static_assert(offsetof(C455AF0_Holder, m_sets) == offsetof(InterfaceObject, m_22c), "C455AF0_Holder: InterfaceObject's kind data");
#endif
