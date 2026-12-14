#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/Memory.h"
#include "pmr/TimeHandler.h"
#include "pmr/NetTrace.h"
#include "pmr/SignalConnection.h"
#include <string.h>
#include "pmr/Singleton.h"
#include "pmr/Process_Base.h"
#include "pmr/MatchMaker.h"
#include "pmr/Players_Process.h"
#include "pmr/InterfaceManager_Process.h"

#define VSLOTS4(a) virtual void a##0(); virtual void a##1(); virtual void a##2(); virtual void a##3();
#define VSLOTS16(a) VSLOTS4(a##0) VSLOTS4(a##1) VSLOTS4(a##2) VSLOTS4(a##3)

class Process { public: Process(u32 id, const char* name); virtual ~Process() {} u8 m_base[0x18]; };

// FUNCTION: PMR 0x004545F0 // PSP: InterfaceManager_Process::ResetInterfaceCallbackData()
void InterfaceManager_Process::ResetInterfaceCallbackData()
{
    m_c2094 = 0;
    m_c2098 = 0;
}

// FUNCTION: PMR 0x004545D0 // PSP: InterfaceManager_Process::GetInterfaceCallbackData(char*, Script_Interface**)
void InterfaceManager_Process::GetInterfaceCallbackData(u8* b, __w64 unsigned int* a)
{
    *a = m_c2094;
    *b = m_c2098;
}

struct C451840_Frame { u8 pad[0x30]; Vector m_pos; };
class C451840_Obj
{
public:
    virtual void V0(); virtual void V1(); virtual C451840_Frame* GetFrame();
    virtual void V3(); virtual void V4(); virtual void V5(); virtual void V6(); virtual void V7();
    virtual void V8(); PMR_THING_DTOR_SLOTS virtual void V9(); virtual void V10(); virtual void V11(); virtual void V12();
    virtual void V13(); virtual void V14(); virtual void V15(); virtual void V16(); virtual void V17();
    virtual u32 GetKey();
    virtual void V19(); virtual void V20(); virtual void V21(); virtual void V22(); virtual void V23();
    virtual void V24(); virtual void V25(); virtual void V26(); virtual void V27(); virtual void V28();
    virtual void V29();
    virtual int GetValue();
    virtual void V31();
    virtual int GetMax();
    u8 pad4[PMR_THING_TYPEDATA - sizeof(void*)];
    struct Type { u8 pad[PMR_VIEW_SIZE(0x10, 0x20)]; u32 m_hash; }* m_type;
    u8 pad14[PMR_THING_D0 - PMR_THING_TYPEDATA - sizeof(void*)];
    u32 m_id;
};
struct C451840_Node { u8 pad[PMR_PLAYER_THING]; C451840_Obj* m_obj; };
#if !defined(_MSC_VER) || defined(__clang__)
static_assert(__builtin_offsetof(C451840_Node, m_obj) == PMR_PLAYER_THING, "C451840_Node: Player_Base");
#endif
struct C451840_Slot { u8 m_state; u8 pad1[3]; C451840_Obj* m_obj; };
class GameSettings_Process { public: u32 GetCodeVariable(u32 kind, u32 a, u32 b, u32 c, u32 d); };
struct WGX_TileBase;
class Tiles_Process;
struct C451840_Ctx { u8 pad[PMR_VIEW_SIZE(0xF8, 0x158)]; Tiles_Process* m_net; u8 padfc[PMR_VIEW_SIZE(4, 0x8)]; GameSettings_Process* m_counter; };
class Triggers_Process_4
{
public:
    u8 pad[PMR_TRIGGERS_THINGMGR];
    C451840_Ctx* m_ctx;
    u8 pad28[PMR_TRIGGERS_PLAYERS - PMR_TRIGGERS_THINGMGR - sizeof(void*)];
    Players_Process* m_list;
    u8 pad34[PMR_TRIGGERS_TARGETS - PMR_TRIGGERS_PLAYERS - sizeof(void*)];
    C451840_Slot m_slots[8];
    bool MissionTarget_IsTargetValid(u32 i);
    bool MissionTarget_IsTargetNew(u32 i);
    float MissionTarget_GetDistanceSquared(u32 i);
    int MissionTarget_GetHPS(u32 i, u8 raw);
    void MissionTarget_CalculateNewTarget(int i);
    void MissionTarget_Update();
};
// FUNCTION: PMR 0x00451840 // PSP: Triggers_Process::MissionTarget_IsTargetNew(unsigned int)
bool Triggers_Process_4::MissionTarget_IsTargetNew(u32 i)
{
    if (MissionTarget_IsTargetValid(i) && m_slots[i].m_state == 1)
        return true;
    return false;
}

// FUNCTION: PMR 0x00451870 // PSP: Triggers_Process::MissionTarget_GetDistanceSquared(unsigned int)
float Triggers_Process_4::MissionTarget_GetDistanceSquared(u32 i)
{
    float d = 0.0f;
    if (MissionTarget_IsTargetValid(i)) {
        C451840_Node* n = (C451840_Node*)m_list->GetPlayerByNum(i);
        if (n) {
            C451840_Obj* o = n->m_obj;
            if (o)
                d = o->GetFrame()->m_pos.DistanceSquared(m_slots[i].m_obj->GetFrame()->m_pos);
        }
    }
    return d;
}

// FUNCTION: PMR 0x004518E0 // PSP: Triggers_Process::MissionTarget_GetHPS(unsigned int, unsigned char)
int Triggers_Process_4::MissionTarget_GetHPS(u32 i, u8 raw)
{
    int v = 0;
    if (MissionTarget_IsTargetValid(i) && m_slots[i].m_obj->m_type->m_hash != 0x129B0D7B) {
        v = m_slots[i].m_obj->GetValue();
        if (!raw && m_slots[i].m_obj->GetMax())
            return (int)((float)v / (float)m_slots[i].m_obj->GetMax() * 100.0f);
    }
    return v;
}

// FUNCTION: PMR 0x004522A0 // PSP: Triggers_Process::MissionTarget_Update()
void Triggers_Process_4::MissionTarget_Update()
{
    for (u32 i = 1; i <= m_ctx->m_counter->GetCodeVariable(0xDA, 0, 0, 0, 0); i++) {
        if (!MissionTarget_IsTargetValid(i))
            MissionTarget_CalculateNewTarget(i);
        else if (m_slots[i].m_state)
            m_slots[i].m_state = 0;
    }
}

class C4500F0_T { public: void SetValue(u8 v); };
struct C4515F0_Sub { u8 pad[2]; u8 m_2; u8 m_3; };
struct C4515F0_Item { u8 pad[PMR_VIEW_SIZE(8, 0x10)]; u8 m_kind; u8 pad9; u8 m_a; u8 padb; C4515F0_Sub* m_sub; u8 pad10[0x10]; u32 m_20; u32 m_24; u8 m_28; };
struct C4515F0_Value { u32 m_current; u32 m_saved; };
struct C4515F0_List { u32 m_count; C4515F0_Item** m_items; u32 m_valueCount; C4515F0_Value** m_values; };
class Thing_Base;
struct TACScript_Trigger;
struct TACScript_T_TileStatus;
class Triggers_Process : public Process_Base, public Process_Serializer
{
public:
    Triggers_Process();
    ~Triggers_Process();
    virtual void ProcessAdded(ProcessManager* mgr, Process_Base* p);
    virtual void Heartbeat(ProcessManager* mgr);
    virtual bool Shutdown(ProcessManager* mgr);
    virtual bool Startup(ProcessManager* mgr);
    virtual void ProcessRemoved(ProcessManager* mgr, Process_Base* p);
    virtual Process_Serializer* GetSerializeInterface() { return this; }
    virtual int GetRestorePriority();
    virtual WGX_TileBase* TestTileStatus_Internal_GetTileSelection(TACScript_T_TileStatus* t, WGX_TileBase* tile) { return 0; }
    virtual char TestTileStatus_Internal_Comparison(TACScript_T_TileStatus* t, WGX_TileBase* a, WGX_TileBase* b) { return false; }
    virtual char TestTileStatus_Internal_TriggerType(TACScript_T_TileStatus* t, WGX_TileBase* a, WGX_TileBase* b) { return false; }
    virtual char ThingPickedUp_Internal(Thing_Base* thing, Thing_Base* by, TACScript_Trigger* trigger, WGX_TileBase* a, WGX_TileBase* b);
    virtual char ThingDropped_Internal(Thing_Base* thing, Thing_Base* by, u32* count, TACScript_Trigger* trigger, WGX_TileBase* a, WGX_TileBase* b);
    u8 pad20[PMR_TRIGGERS_ACTMGR - PMR_VIEW_SIZE(0x20, 0x28)];
    C4500F0_T* m_target;
    void* pad30;
    u8 m_value;
    u8 pad35[3];
    union { u32 m_38; C4515F0_List* m_list; };
    void PauseTACSystem(u8 v);
    virtual bool SaveProcess();
    virtual bool RestoreProcess();
    bool CommitVars();
    bool RestoreVars();
    bool MissionObjectives_RestoreState();
    void SaveValues()
    {
        CommitVars();
        for (u32 i = 0; i < m_list->m_valueCount; i++) {
            C4515F0_Value* v = m_list->m_values[i];
            v->m_saved = v->m_current;
        }
    }
};
// FUNCTION: PMR 0x00451CE0 // PSP: Triggers_Process::Triggers_Process()
Triggers_Process::Triggers_Process() : Process_Base(0x128C3ECC, "Triggers") {}

// FUNCTION: PMR 0x00451D10 // PSP: Triggers_Process::~Triggers_Process()
Triggers_Process::~Triggers_Process() {}

// FUNCTION: PMR 0x004500F0 // PSP: Triggers_Process::PauseTACSystem(char)
void Triggers_Process::PauseTACSystem(u8 v)
{
    m_value = v;
    if (m_active && m_38)
        m_target->SetValue(v);
}

class InterfaceManager_Process_2 { public: void Update(u32 a, u32 i); void PauseAllInterface(u32 a); };
// FUNCTION: PMR 0x00453A00 // PSP: InterfaceManager_Process::PauseAllInterface(unsigned int)
void InterfaceManager_Process_2::PauseAllInterface(u32 a)
{
    for (u32 i = 0; i < 0x46; i++)
        Update(a, i);
}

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
struct C454370_Time { C454370_Time(const C454370_Time& o) : m_0(o.m_0), m_4(o.m_4) {} C454370_Time& operator=(const C454370_Time& o) { m_0 = o.m_0; m_4 = o.m_4; return *this; } u32 m_0, m_4; };
struct C454370_Range { float m_min, m_max; };
extern "C" float RandomAdd(float lo, float hi);
class C454370_Target { public: virtual void V0(); virtual void V1(); virtual u8* GetFrame(); };
struct C454370_MsgData { u8 pad[8]; C454370_Target* m_target; };
struct C454370_Msg { u8 m_type; u8 pad[3]; C454370_MsgData* m_data; };
struct C454370_VarDef { const char* m_name; u8 m_type; u8 m_hasMinVar;
 u8 m_hasMaxVar; u8 m_wrap; int m_8; void* m_c; int m_min; int m_minVar; int m_max; int m_maxVar; u8 m_20; u8 pad21[3]; };
struct C454370_VarTable { u32 m_count; C454370_VarDef* m_defs; };
struct C454370_Rule;
int Wrap_s32(int v, int lo, int hi);
struct C454370_Script { u8 m_notify; u8 pad1; u16 m_kind; C454370_VarTable* m_vars; u32 m_ruleCount; C454370_Rule* m_rules; u32 m_priority; };   // Script_Interface
struct C454370_RuleList { u8 pad[sizeof(void*) == 8 ? 0x38 : 0x20]; u32 m_count; C454370_Rule* m_rules; };   // Script_Ele_Button_Info
struct C454370_Globals { u8 pad[sizeof(void*) == 8 ? 0x38 : 0x20]; C454370_RuleList* m_rules; };         // Script_Elements
struct C454370_Owner { u8 pad[sizeof(void*) == 8 ? 0x2F0 : 0x230]; C454370_Globals* m_globals; };       // InterfaceObject
struct C454370_Test { u8 m_aKind; u8 m_op; u8 m_bKind; u8 pad3; int m_a; C454370_Expr* m_aExpr; int m_b; C454370_Expr* m_bExpr; };   // Script_Interface_Test
struct C454370_Cond { u8 m_type; u8 pad[3]; C454370_Test* m_arg; };
struct C454370_Action { u8 pad[sizeof(void*) == 8 ? 0x38 : 0x24]; };
struct C454370_Trigger { u8 m_0; u8 m_mode; u8 pad2[6]; u32 m_var; };
struct C454370_Rule { u32 m_type; C454370_Trigger* m_trigger; u8 pad8[4]; u32 m_condCount; C454370_Cond* m_conds; u32 m_actionCount; C454370_Action* m_actions; };   // Script_Interface_Triggers
typedef InterfaceBlock C454370_Block;
// FUNCTION: PMR 0x004544D0
void InterfaceManager_Process::SetTarget(C454370_Msg* m)
{
    void* target = 0;
    m_c94a0 = 0;
    switch (m->m_type) {
    case 1:
    case 10:
    case 13:
    case 15: {
        C454370_Target* t = m->m_data->m_target;
        if (t)
            target = t->GetFrame() + 0x30;
        break;
    }
    case 16:
        target = (u8*)m->m_data + 0x20;
        break;
    default:
        target = (void*)(__w64 int)SetTargetArrow_Internal((TACScript_A_SetTarget_Arrow*)m);
        break;
    }
    if (m_targetp != target) {
        m_targetp = target;
        m_c94a4 = -1;
        m_c949c = 0;
    }
}

// FUNCTION: PMR 0x00454220 // PSP: InterfaceManager_Process::AddToQueue(Script_Interface*, TACScript_InterfaceData*, Vector2, Player_Base*)
void InterfaceManager_Process::AddTimer(__w64 unsigned int id, const C456B30_Ops* b, C454370_Time t, __w64 unsigned int e)
{
    for (u32 i = 0; i < 10; i++) {
        if (!m_timers[i].m_active) {
            m_timers[i].m_active = id;
            m_timers[i].m_4 = e;
            m_timers[i].m_8 = (__w64 unsigned int)b;
            *(C454370_Time*)m_timers[i].m_pos = t;
            if (i == 0)
                InterfacePlay(id, 0, b, t, e);
            return;
        }
    }
}

// FUNCTION: PMR 0x004542B0
int InterfaceManager_Process::CountTimers()
{
    int n = 0;
    for (int i = 0; i < 10; i++)
        if (m_timers[i].m_active)
            n++;
    return n;
}

// FUNCTION: PMR 0x00454600 // PSP: InterfaceManager_Process::GetInterfaceObjectWithControlIDByIndex(unsigned int, unsigned int, unsigned int)
InterfaceObject* InterfaceManager_Process::FindPart(u32 slot, int nth, int kind)
{
    InterfaceObject* r = 0;
    if (slot < 0x46) {
        u32 n = m_slots[slot].m_used;
        if (n) {
            for (u32 i = 0; i < n; i++) {
                InterfaceObject* p = &m_slots[slot].m_parts[i];
                if (p->m_21c == kind && !p->m_208 && --nth == 0) {
                    r = &m_slots[slot].m_parts[i];
                    break;
                }
            }
        }
    }
    return r;
}

// FUNCTION: PMR 0x00453920 // PSP: InterfaceManager_Process::PauseInterface(unsigned int, unsigned int)
void InterfaceManager_Process::PauseInterface(u32 v, u32 i)
{
    m_slots[i].m_93 = v;
    for (u32 k = 0; k < m_slots[i].m_used; k++) {
        if (m_slots[i].m_parts[k].m_type == 6)
            PauseInterface(v, m_slots[i].m_parts[k].m_child);
    }
}

// FUNCTION: PMR 0x00454370 // PSP: InterfaceManager_Process::GetInterfaceID(Script_Interface*)
int InterfaceManager_Process::FindSlot(__w64 unsigned int id)
{
    for (u32 i = 0; i < 0x46; i++)
        if (m_slots[i].m_used > 0 && m_slots[i].m_id == id)
            return i;
    return -1;
}

// FUNCTION: PMR 0x00454930 // PSP: InterfaceManager_Process::MoveEmitter(InterfaceObject*, InterfaceData*)
void InterfaceManager_Process::MoveEmitter(InterfaceObject* item, InterfaceData* arg)
{
    C454370_Range* r = item->m_rate;
    u32 idx = item->m_index;
    m_marks[idx].m_4 -= g_iDeltaTimeMS;
    while (m_marks[idx].m_4 <= 0) {
        int more = item->AddParticle(arg);
        float rate = RandomAdd(r->m_min, r->m_max);
        if (rate == 0.0f)
            return;
        m_marks[idx].m_4 += (int)(1000.0f / rate);
        if (!more)
            return;
    }
}

// FUNCTION: PMR 0x004540F0
void InterfaceManager_Process::FireEvent(int slot, u32 value, int id)
{
    C454370_Slot* s = &m_slots[slot];
    if (s) {
        for (u32 i = 0; i < s->m_used; i++) {
            InterfaceObject* p = &s->m_parts[i];
            C454370_PartDef* d = p->m_partDef;
            for (u32 j = 0; j < d->m_eventCount; j++) {
                if (!d->m_anim && (id == -1 || id == d->m_id) && d->m_events[j].m_value == value) {
                    p->SetState(s, (int)value, 0);
                    break;
                }
            }
        }
    }
}

// FUNCTION: PMR 0x00454010 // PSP: InterfaceManager_Process::SetObjectReactive(InterfaceData*, unsigned int, unsigned int)
void InterfaceManager_Process::SetObjectReactive(C454370_Slot* s, u32 start, u32 stop)
{
    for (u32 i = 0; i < s->m_used; i++) {
        InterfaceObject* p = &s->m_parts[i];
        if (p->m_partDef->m_animated && p->m_228) {
            if (p->m_partDef->m_anim->m_trigger == start)
                p->SetState(s, 1, 0);
            if (p->m_partDef->m_anim->m_trigger == stop) {
                p->SetState(s, 2, 0);
                for (u32 j = 0; j < p->m_partDef->m_anim->m_keyCount; j++) {
                    if (p->m_partDef->m_anim->m_keys->m_time > 0) {
                        p->m_20b = 0;
                        p->m_248 = p->m_partDef->m_anim->m_keys->m_time;
                        break;
                    }
                }
            }
        }
    }
}

#if 0
void InterfaceManager_Process_4::Start(u32 a, u32)
{
    if (!m_active) {
        C454370_SceneC* c = m_scene;
        if (c->m_0) {
            C454370_SceneA* sa = m_scene;
            if (sa->m_0) {
                C454370_SceneB* sb = m_scene;
                if (sb->m_0) {
                    m_20 = a;
                    m_c1cc0 = 0;
                    m_c1cc4 = 0;
                    m_orderCount = 0;
                    m_c2088 = 0;
                    for (u32 i = 0; i < 0x46; i++)
                        m_slots[i].Init((u8)i);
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
#endif

// FUNCTION: PMR 0x00453B40 // PSP: InterfaceManager_Process::ReleaseInterfaceObjects(InterfaceObject*)
void InterfaceManager_Process::ReleaseInterfaceObjects(InterfaceObject* u)
{
    if (!u)
        return;
    int i;
    for (i = m_c1cc4 - 1; i >= 0; i--)
        if (m_blocks[i].m_offset == u->m_block)
            break;
    if (i == -1)
        return;
    if (m_blocks[i].m_offset + m_blocks[i].m_size == m_c1cc0) {
        m_c1cc0 -= m_blocks[i].m_size;
        m_c1cc4--;
        while (m_c1cc4 > 0) {
            if (!m_blocks[m_c1cc4 - 1].m_freed && m_blocks[m_c1cc4 - 1].m_size != 0)
                break;
            m_c1cc0 -= m_blocks[m_c1cc4 - 1].m_size;
            memset(&m_blocks[m_c1cc4 - 1], 0, sizeof(C454370_Block));
            m_c1cc4--;
        }
    } else {
        m_blocks[i].m_freed = 1;
    }
    u->m_block = (u32)-1;
}

// FUNCTION: PMR 0x004543A0 // PSP: InterfaceManager_Process::ClampVariable(InterfaceData*, unsigned int)
void InterfaceManager_Process::ClampVariable(InterfaceData* c, u32 i)
{
    C454370_VarTable* t = c->m_script2->m_vars;
    if (i < t->m_count) {
        C454370_VarDef* d = &t->m_defs[i];
        if (d->m_hasMinVar)
            d->m_min = c->m_vars[d->m_minVar];
        if (d->m_hasMaxVar)
            d->m_max = c->m_vars[d->m_maxVar];
        if (d->m_wrap)
            c->m_vars[i] = Wrap_s32(c->m_vars[i], d->m_min, d->m_max);
        else if (c->m_vars[i] > d->m_max)
            c->m_vars[i] = d->m_max;
        else if (c->m_vars[i] < d->m_min)
            c->m_vars[i] = d->m_min;
    }
}

#if 0
int InterfaceManager_Process_4::RunRule(C454370_Slot* s, u32 a, C454370_Rule* r, u16 b)
{
    bool ok = true;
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

// FUNCTION: PMR 0x0045A080 // PSP: InterfaceManager_Process::CheckValueChangedTriggers(InterfaceData*, unsigned int, int, int)
void InterfaceManager_Process::OnVarChanged(C454370_Slot* s, u32 var, int before, int after)
{
    for (u32 i = 0; i < s->m_script2->m_ruleCount; i++) {
        C454370_Rule* r = &s->m_script2->m_rules[i];
        if (r->m_type == 0x403 && r->m_trigger->m_var == var) {
            switch (r->m_trigger->m_mode) {
            case 2:
                if (after < before)
                    RunRule(s, 0, r, 0xFFFF);
                break;
            case 1:
                if (after > before)
                    RunRule(s, 0, r, 0xFFFF);
                break;
            case 0:
                RunRule(s, 0, r, 0xFFFF);
                break;
            }
        }
    }
    if (s->m_owner_c && s->m_owner_c->m_globals && s->m_owner_c->m_globals->m_rules) {
        for (u32 i = 0; i < s->m_owner_c->m_globals->m_rules->m_count; i++) {
            C454370_Rule* r = &s->m_owner_c->m_globals->m_rules->m_rules[i];
            if (r->m_type == 0x403 && r->m_trigger->m_var == var) {
                switch (r->m_trigger->m_mode) {
                case 2:
                    if (after < before)
                        RunRule(s, 0, r, 0xFFFF);
                    break;
                case 1:
                    if (after > before)
                        RunRule(s, 0, r, 0xFFFF);
                    break;
                case 0:
                    RunRule(s, 0, r, 0xFFFF);
                    break;
                }
            }
        }
    }
}

// FUNCTION: PMR 0x00456230
u8 InterfaceManager_Process::TestCond(const C454370_Test* t, C454370_Slot* s)
{
    u8 r = 0;
    int a = t->m_a;
    int b = t->m_b;
    if (t->m_aKind == 1)
        a = s->m_vars[a];
    else if (t->m_aKind == 2)
        a = Evaluate(s, t->m_aExpr);
    if (t->m_bKind == 1)
        b = s->m_vars[b];
    else if (t->m_bKind == 2)
        b = Evaluate(s, t->m_bExpr);
    switch (t->m_op) {
    case 0:
        r = a > b;
        break;
    case 1:
        r = a < b;
        break;
    case 2:
        r = a == b;
        break;
    case 3:
        r = a >= b;
        break;
    case 4:
        r = a <= b;
        break;
    case 5:
        r = a != b;
        break;
    case 7:
        r = (u8)a;
        break;
    case 8:
        r = a == 0;
        break;
    }
    return r;
}

// FUNCTION: PMR 0x00456A60 // PSP: InterfaceManager_Process::Render(ProcessManager*)
void InterfaceManager_Process::Render(ProcessManager* mgr)
{
    if (m_active) {
        if (m_c9385)
            RenderReticules();
        for (u32 i = 0; i < m_orderCount; i++) {
            C454370_Slot* s = &m_slots[m_order[i]];
            if (s->m_used && (s->m_4 != 1 || s->m_14) && !s->m_linked && !s->m_9a)
                RenderInterface(s);
        }
        if (m_c948d)
            RenderSafeFrames();
    }
}

// FUNCTION: PMR 0x00456B00 // PSP: InterfaceManager_Process::SetState(unsigned int, unsigned int)
void InterfaceManager_Process::SetState(u32 i, int arg)
{
    C454370_Slot* slot = &m_slots[i];
    if (slot)
        SetLoadState(slot, arg);
}

struct C4516C0_T { u8 pad[4]; u32 m_4; int m_8; u32 m_c; int m_10; int m_14; void SetMode(int mode) { if (mode != 2) m_14 = mode; } };
struct C4516C0_List { u8 pad[PMR_VIEW_SIZE(0x10, 0x20)]; u32 m_count; PMR_PTR32(C4516C0_T**) m_items; };   // TACScript_Root's first root trigger list
struct C4516C0_Params { int m_0; u32 m_4; int m_8; };
struct C4516C0_Cmd { int m_type; C4516C0_T* m_target; C4516C0_Params* m_params; u32 m_key; int m_mode; };
class C4516C0
{
public:
    u8 pad[PMR_TRIGGERS_OBJECTIVES];
    C4516C0_List* m_38;
    void Configure(C4516C0_T* t, int a, int b, int mode);
    void Apply(C4516C0_Cmd* c);
    static void SetMode(C4516C0_T* t, int mode) { if (t && mode != 2) t->m_14 = mode; }
};
// FUNCTION: PMR 0x004516C0
void C4516C0::Configure(C4516C0_T* t, int a, int b, int mode)
{
    if (t) {
        if (a)
            t->m_8 = a;
        if (b)
            t->m_10 = b;
        if (mode != 2)
            t->m_14 = mode;
    }
}

// FUNCTION: PMR 0x004516F0
void C4516C0::Apply(C4516C0_Cmd* c)
{
    if (c) {
        switch (c->m_type) {
        case 0:
            if (c->m_params)
                Configure(c->m_target, c->m_params->m_0, c->m_params->m_8, c->m_mode);
            break;
        case 1:
            for (u32 i = 0; i < m_38->m_count; i++) {
                C4516C0_T* t = m_38->m_items[i];
                if (t->m_4 == c->m_key)
                    t->SetMode(c->m_mode);
            }
            break;
        case 2:
            for (u32 i = 0; i < m_38->m_count; i++) {
                C4516C0_T* t = m_38->m_items[i];
                SetMode(t, c->m_mode);
            }
            break;
        }
    }
}

struct C457330_Pair { u32 m_a; u32 m_b; C457330_Pair(const C457330_Pair& o) : m_a(o.m_a), m_b(o.m_b) {} };
class InterfaceManager_Process_13 { public:
#if defined(_MSC_VER)
    void Emit(__w64 unsigned int a, u32 b, __w64 unsigned int c, C457330_Pair p, __w64 unsigned int d);
#else
    void Emit(__w64 unsigned int a, bool b, __w64 unsigned int c, C457330_Pair p, __w64 unsigned int d) PMR_NATIVE_SYMBOL("_ZN24InterfaceManager_Process13InterfacePlayEybPK11C456B30_Ops12C454370_Timey");
#endif
    void InterfacePlay(__w64 unsigned int a, u32 b, __w64 unsigned int c, C457330_Pair p, __w64 unsigned int d); };
// FUNCTION: PMR 0x00457330 // PSP: InterfaceManager_Process::InterfacePlay(Script_Interface*, char, Script_InterfaceData*, Vector2, Player_Base*)
void InterfaceManager_Process_13::InterfacePlay(__w64 unsigned int a, u32 b, __w64 unsigned int c, C457330_Pair p, __w64 unsigned int d)
{
    Emit(a, b, c, p, d);
}

// FUNCTION: PMR 0x00454330
bool InterfaceManager_Process::HasSlot(__w64 unsigned int id)
{
    for (u32 i = 0; i < 0x46; i++)
        if (m_slots[i].m_used > 0 && m_slots[i].m_id == id)
            return true;
    return false;
}

struct C451B70_Ref { __w64 unsigned int m_target; u32 m_4; };
class C451B70 { public: u8 pad[PMR_VIEW_SIZE(0x40, 0x68)]; C451B70_Ref m_refs[5]; void Forget(__w64 unsigned int target); };
// FUNCTION: PMR 0x00451B70
void C451B70::Forget(__w64 unsigned int target)
{
    if (m_refs[0].m_target == target) m_refs[0].m_target = 0;
    if (m_refs[1].m_target == target) m_refs[1].m_target = 0;
    if (m_refs[2].m_target == target) m_refs[2].m_target = 0;
    if (m_refs[3].m_target == target) m_refs[3].m_target = 0;
    if (m_refs[4].m_target == target) m_refs[4].m_target = 0;
}

// FUNCTION: PMR 0x00456D00 // PSP: InterfaceManager_Process::SetInterfaceVariable(unsigned int, unsigned int, int)
void InterfaceManager_Process::SetInterfaceVariable(u32 i, u32 a, int b)
{
    if (i < 0x46) {
        C454370_Slot* slot = &m_slots[i];
        if (slot->m_used)
            SetVar(slot, a, b);
    }
}

// FUNCTION: PMR 0x00454560 // PSP: InterfaceManager_Process::SetPlayerMessage(Script_Local_String*, unsigned int)
void InterfaceManager_Process::SetPlayerMessage(u32 v, int which)
{
    if (which == 0)
        m_params[0] = v;
    else if (which == 1)
        m_params[1] = v;
    else if (which == 2)
        m_params[2] = v;
}

// FUNCTION: PMR 0x00456C80 // PSP: InterfaceManager_Process::SetStateAllInterfaces(unsigned int)
void InterfaceManager_Process::SetStateAllInterfaces(u32 arg)
{
    for (int i = 0; i < 0x46; i++)
        if (m_slots[i].m_used > 0)
            SetState(i, arg);
}

// FUNCTION: PMR 0x00453A30 // PSP: InterfaceManager_Process::SetOffset(unsigned int, float, float)
void InterfaceManager_Process::SetOffset(u32 i, PmrIfOffset a, PmrIfOffset b)
{
    C454370_Slot* slot = &m_slots[i];
    slot->m_92 = 1;
    PMR_IF_OFFSET_X(slot) = a;
    PMR_IF_OFFSET_Y(slot) = b;
    slot->m_68 = 0;
}

// FUNCTION: PMR 0x004546E0 // PSP: InterfaceManager_Process::GetFreeEmitter(InterfaceObject*)
void InterfaceManager_Process::GetFreeEmitter(InterfaceObject* item)
{
    u32 i;
    for (i = 0; i < 0x18; i++)
        if (!m_marks[i].m_set)
            break;
    if (i == 0x18)
        i = 0;
    m_marks[i].m_set = 1;
    m_marks[i].m_4 = 0;
    item->m_index = i;
}

// FUNCTION: PMR 0x00454760
void InterfaceManager_Process::Unmark(InterfaceObject* item)
{
    u32 index = item->m_index;
    m_marks[index].m_set = 0;
    for (int i = 0; i < 300; i++)
        if (m_refs[i].m_owner == index)
            m_refs[i].m_active = 0;
}

// FUNCTION: PMR 0x00457CD0 // PSP: InterfaceManager_Process::ReleaseInterface(Script_Interface*)
void InterfaceManager_Process::ReleaseInterface(Script_Interface* id)
{
    int i = FindSlot((__w64 unsigned int)id);
    if (i != -1)
        ReleaseInterface((u32)i);
}

class C45B090_Obj { public: virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void Activate(); };
class C45B090_Src { public: virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void V3(); virtual void V4(); virtual C45B090_Obj* GetObject(); };
class C45B090
{
public:
    u32 m_0;
    C45B090_Src* m_src;
    C45B090_Obj* GetObject() { return m_src ? m_src->GetObject() : 0; }
    void Activate(u32 unused);
};
// FUNCTION: PMR 0x0045B090
void C45B090::Activate(u32)
{
    if (GetObject())
        GetObject()->Activate();
}

// FUNCTION: PMR 0x00454690
void InterfaceManager_Process::ResetMarks()
{
    InterfaceMark* f = m_marks;
    for (int n = 0x18; n != 0; n--) { f->m_set = 0; f++; }
    InterfaceRef* r = m_refs;
    for (int k = 300; k != 0; k--) { r->m_active = 0; r++; }
    m_d5100 = 0;
}

// FUNCTION: PMR 0x0045A250 sym=??_GGameSession@net@sbi@@UAEPAXI@Z
// FUNCTION: PMR 0x0045AF20
GameSession::GameSession()
{
    Reset();
}

struct C451670_Item { u8 pad[0x14]; u32 m_active; };
struct C451670_List { u8 pad[PMR_VIEW_SIZE(0x10, 0x20)]; u32 m_count; PMR_PTR32(C451670_Item**) m_items; };   // TACScript_Root's first root trigger list
class Triggers_Process_3 { public: u8 pad[PMR_TRIGGERS_OBJECTIVES]; C451670_List* m_list; C451670_Item* GetMissionDescription(u16 n); };
// FUNCTION: PMR 0x00451670 // PSP: Triggers_Process::GetMissionDescription(unsigned short)
C451670_Item* Triggers_Process_3::GetMissionDescription(u16 n)
{
    u32 k = 0;
    if (m_list && n < m_list->m_count) {
        for (u32 i = 0; i < m_list->m_count; i++) {
            C451670_Item* it = m_list->m_items[i];
            if (it && it->m_active) {
                if (k == n)
                    return it;
                k++;
            }
        }
    }
    return 0;
}

class C4526C0_Sink { public: bool Notify(void* data, void* ctx); bool Accept(void* ctx, __w64 unsigned int filter); struct C4526C0_Found* Next(const char* name, u32* iter, __w64 unsigned int a); };
struct C4526C0_Cond { u8 m_type; };
struct C4526C0_Def { C4526C0_Cond* m_cond; u32 m_filter; u8 m_any; };
struct C4526C0_ThingType { u8 pad[PMR_VIEW_SIZE(0x10, 0x20)]; u32 m_hash; };
struct C4526C0_Thing { u8 pad[PMR_VIEW_SIZE(0x10, 0x20)]; C4526C0_ThingType* m_type; u8 pad14[0x150 - 0x14]; u32 m_150; u8 pad154[0x20C - 0x154]; u8 m_20c; };
struct C4526C0_Msg;
struct C4526C0_Event { u32 m_type; C4526C0_Msg* m_msg; };
struct C4526C0_Link { int m_type; C4526C0_Msg* m_msg; };
struct C4526C0_Links { u8 pad[PMR_VIEW_SIZE(0x10, 0x18)]; u32 m_count; C4526C0_Link* m_links; };   // TACScript_MO_Activation
struct C4526C0_ZoneDef { const char* m_name; u8 m_mode; u8 pad5[PMR_VIEW_SIZE(3, 0x7)]; void* m_volume; };
struct C4526C0_Vel { float Length(); };
struct C4526C0_Xform { u8 pad[0x30]; u8 m_pos[0x10]; };
class C4526C0_Item
{
public:
    virtual void a0(); virtual void a1(); virtual C4526C0_Xform* GetXform(); virtual C4526C0_Vel* GetVelocity();
    VSLOTS4(b) VSLOTS4(c) VSLOTS4(d) VSLOTS4(e) VSLOTS4(f) VSLOTS4(g) virtual void h0(); virtual void h1();
    virtual int GetCount();
    virtual void h3();
    virtual int GetMaxCount();
};
struct C4526C0_CountDef { union { int m_count; float m_percent; }; const char* m_name; u8 m_kind; };
struct C4526C0_Found { u8 pad[8]; C4526C0_Item* m_item; };
struct C45D6C0_Entry;
class Volumes_Process { public: u8 pad[PMR_VIEW_SIZE(0x28, 0x38)]; C45D6C0_Entry* m_entries; u8 pad2c[0xC]; u32 m_count; C45D6C0_Entry* GetVolumeTypeByIndex(u32 id, int n); bool IsPointWithinVolume(const void* pos, void* volume, u32* info); };
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(Volumes_Process, m_entries) == 0x38 && __builtin_offsetof(Volumes_Process, m_count) == 0x4C), "Volumes_Process (Volumes_Process.cpp: m_28 / m_38) natively");
#endif
struct C4526C0_World { u8 pad[PMR_VIEW_SIZE(0xEC, 0x140)]; Volumes_Process* m_volumes; Volumes_Process* Volumes() { return m_volumes; } };
struct C4526C0_Msg;
struct C4526C0_Source { u8 pad[PMR_VIEW_SIZE(0x20, 0x30)]; float m_value; };
struct C4526C0_Compare { u8 m_op; u8 m_kind; u8 pad2[2]; float m_value; C4526C0_Source* m_source; C4526C0_Msg* m_default; };
struct C4526C0_Msg { u32 m_state; u8 pad4[PMR_VIEW_SIZE(8, 0xC)]; union { const char* m_name; C4526C0_Def* m_def; C4526C0_ZoneDef* m_zone; C4526C0_Compare* m_cmp; C4526C0_CountDef* m_countDef; }; u8 m_10[PMR_VIEW_SIZE(8, 0x10)]; u8 m_18[PMR_VIEW_SIZE(4, 0x10)]; u8 pad1c[PMR_VIEW_SIZE(0xA4 - 0x1C, 0x138 - 0x38)]; union { C4526C0_Links* m_links; int* m_counter; }; };
struct C4526C0_Other { u8 pad[4]; u16 m_type; u8 pad6[PMR_VIEW_SIZE(0x38 - 6, 0x40 - 6)]; u32 m_owner; };
struct C4526C0_Spec { u32 m_value; u8 m_kind; };
struct C4526C0_Filter { u32 m_filter; union { C4526C0_Spec* m_spec; u32 m_filter2; }; u8 pad8; u8 m_kind; u8 m_any; };
struct C4526C0_Msg6 { u32 m_state; u8 pad4[PMR_VIEW_SIZE(8, 0xC)]; C4526C0_Filter* m_def; u8 m_10[PMR_VIEW_SIZE(8, 0x10)]; u8 m_18[PMR_VIEW_SIZE(4, 0x10)]; };
class Triggers_Process_5 { public:
    virtual void a0(); PMR_VDTOR_2ND virtual void a1(); virtual void a2(); virtual void a3(); VSLOTS4(b) VSLOTS4(c) virtual void d0(); virtual void d1();
#if defined(_MSC_VER)
    virtual bool Accept5(u32 a, C4526C0_Thing* b, C4526C0_Msg6* m, void* ctx, C4526C0_Other* other);
    virtual bool Accept6(u32 a, u32 b, u32 c, C4526C0_Msg6* m, void* ctx, C4526C0_Other* other);
#else
    virtual bool Accept5(__w64 unsigned int a, C4526C0_Thing* b, C4526C0_Msg6* m, void* ctx, C4526C0_Other* other);
    virtual bool Accept6(__w64 unsigned int a, __w64 unsigned int b, __w64 unsigned int c, C4526C0_Msg6* m, void* ctx, C4526C0_Other* other);
#endif
    u8 pad4[PMR_TRIGGERS_ACTIVE - sizeof(void*)]; u8 m_enabled; u8 pad19[PMR_TRIGGERS_THINGMGR - PMR_TRIGGERS_ACTIVE - 1]; C4526C0_World* m_world; void* pad28; C4526C0_Sink* m_sink;
    void* pad30; u8 m_disabled; u8 pad35[3]; struct C4526C0_MsgSet* m_msgs;
    u8 pad3c[sizeof(void*)]; void* m_40; u8 pad44[sizeof(void*)]; void* m_48; u8 pad4c[sizeof(void*)]; void* m_50; u8 pad54[sizeof(void*)]; void* m_58; u8 pad5c[sizeof(void*)]; void* m_60;
    void Forget(class C452DD0_Obj* o);
    C4526C0_MsgSet* Msgs() { return m_msgs; }

    void OnEvent6(__w64 unsigned int a, __w64 unsigned int b, __w64 unsigned int c, void* ctx, C4526C0_Other* other, C4526C0_Msg6* m);
    void ThingPickedUpTest(__w64 unsigned int a, C4526C0_Thing* b, void* ctx, C4526C0_Other* other, C4526C0_Msg6* m);
    bool Check(void* p, u32 a, void* ctx);
    bool TestMOActiveCounter(C4526C0_Msg* m, const C4526C0_Compare* c, __w64 unsigned int a);
    void EventTrigger_ActiveCounter(C4526C0_Msg* m);
    __declspec(noinline) void Handle(C4526C0_Msg* m);
    __declspec(noinline) u8 CompareCount(const C4526C0_Compare* c);
    u32 CountActive();
    bool Test450ED0(const char* name, __w64 unsigned int a);
    bool Test450F90(const char* name, __w64 unsigned int a);
    bool Test4512C0(const char* name, __w64 unsigned int a);
    void* Find451130(const char* name, __w64 unsigned int a);
    void* Find451E40(const char* name, __w64 unsigned int a);
    __declspec(noinline) C4526C0_Found* TestVolumeTrigger(const C4526C0_ZoneDef* def, __w64 unsigned int a);
    __declspec(noinline) C4526C0_Found* TestDamageTaken(const C4526C0_CountDef* def, __w64 unsigned int a, bool none);
    __declspec(noinline) void Update452980(C4526C0_Msg* m); __declspec(noinline) void Update4527A0(C4526C0_Msg* m);
    __declspec(noinline) void Update452800(C4526C0_Msg* m); __declspec(noinline) void ValueCompareTrigger(C4526C0_Msg* m);
    __declspec(noinline) void Update452860(C4526C0_Msg* m); __declspec(noinline) void TileWithinAngleTrigger(C4526C0_Msg* m);
    __declspec(noinline) void VolumeTrigger(C4526C0_Msg* m); __declspec(noinline) void Update452650(C4526C0_Msg* m);
    void MissionObjective_TestTriggers(u32 count, const struct C4526C0_Event* events);
    __declspec(noinline) void OnThing(C4526C0_Thing* t, void* ctx, C4526C0_Msg* m);
};

// FUNCTION: PMR 0x00452160
u8 Triggers_Process_5::CompareCount(const C4526C0_Compare* c)
{
    u8 r = 0;
    if (m_enabled) {
        float count = (float)CountActive();
        float v = c->m_value;
        if (c->m_kind == 1)
            v = c->m_source->m_value;
        switch (c->m_op) {
        case 0:
            r = count > v;
            break;
        case 1:
            r = count < v;
            break;
        case 2:
            r = count == v;
            break;
        case 3:
            r = count >= v;
            break;
        case 4:
            r = count <= v;
            break;
        case 5:
            r = count != v;
            break;
        case 7:
            r = (u8)count;
            break;
        case 8:
            r = count == 0.0f;
            break;
        }
    }
    return r;
}

// FUNCTION: PMR 0x00450DC0 // PSP: Triggers_Process::TestMOActiveCounter(TACScript_MissionObjective*, TACScript_T_MissionObjectiveActiveCounter*, WGX_TileBase*)
bool Triggers_Process_5::TestMOActiveCounter(C4526C0_Msg* m, const C4526C0_Compare* c, __w64 unsigned int)
{
    bool r = false;
    if (m_enabled) {
        int value = 0;
        switch (c->m_kind) {
        case 1:
            value = (int)c->m_source->m_value;
            break;
        case 0:
            value = (int)c->m_value;
            break;
        }
        C4526C0_Msg* target = m ? m : c->m_default;
        switch (c->m_op) {
        case 0:
            r = *target->m_counter > value;
            break;
        case 1:
            r = *target->m_counter < value;
            break;
        case 2:
            r = *target->m_counter == value;
            break;
        case 3:
            r = *target->m_counter >= value;
            break;
        case 4:
            r = *target->m_counter <= value;
            break;
        case 5:
            r = *target->m_counter != value;
            break;
        }
    }
    return r;
}

// FUNCTION: PMR 0x00452CD0 // PSP: Triggers_Process::MissionObjective_TestTriggers(TACScript_MO_Trigger_ARRAY)
void Triggers_Process_5::MissionObjective_TestTriggers(u32 count, const C4526C0_Event* events)
{
    for (u32 i = 0; i < count; i++) {
        C4526C0_Msg* m = events[i].m_msg;
        switch (events[i].m_type) {
        case 0x640: Update452650(m); break;
        case 0xC: Update452980(m); break;
        case 0x644: Handle(m); break;
        case 0x648: Update4527A0(m); break;
        case 0x64A: Update452860(m); break;
        case 0x664: Update452800(m); break;
        case 0x650: TileWithinAngleTrigger(m); break;
        case 0x652: ValueCompareTrigger(m); break;
        case 0x654: VolumeTrigger(m); break;
        }
    }
}

// FUNCTION: PMR 0x00452B00 // PSP: Triggers_Process::ThingPickedUpTest(Thing_Base*, Thing_Base*, WGX_TileBase*, WGX_TileBase*, TACScript_Trigger*)
void Triggers_Process_5::ThingPickedUpTest(__w64 unsigned int a, C4526C0_Thing* b, void* ctx, C4526C0_Other* other, C4526C0_Msg6* m)
{
    C4526C0_Filter* d = m->m_def;
    if (d->m_any != 1)
        return;
    if (!m_sink->Accept(ctx, d->m_filter))
        return;
    switch (d->m_kind) {
    case 3: {
        C4526C0_Spec* sp = d->m_spec;
        switch (sp->m_kind) {
        case 1:
            if (!other)
                return;
            if (other->m_type != 0xF)
                return;
            if (!m_sink->Accept(other, sp->m_value))
                return;
            break;
        case 2:
            if (!b)
                return;
            if (b->m_type->m_hash != 0x129B0D7B)
                return;
            if (m->m_def->m_spec->m_value != b->m_150)
                return;
            break;
        default:
            return;
        }
        break;
    }
    case 4:
        if (!other)
            return;
        if (!m_sink->Accept(other, d->m_filter2))
            return;
        break;
    default:
        if (!Accept5(a, b, m, ctx, other))
            return;
        break;
    }
    if (Check(m->m_10, 0, ctx))
        m->m_state = m_sink->Notify(m->m_18, ctx) ? 0 : 2;
}

// FUNCTION: PMR 0x00452BF0
void Triggers_Process_5::OnEvent6(__w64 unsigned int a, __w64 unsigned int b, __w64 unsigned int c, void* ctx, C4526C0_Other* other, C4526C0_Msg6* m)
{
    C4526C0_Filter* d = m->m_def;
    if (d->m_any)
        return;
    if (!m_sink->Accept(ctx, d->m_filter))
        return;
    switch (d->m_kind) {
    case 3: {
        if (other && other->m_type != 0xF)
            return;
        C4526C0_Spec* sp = d->m_spec;
        switch (sp->m_kind) {
        case 1:
            if (!other)
                return;
            if (!m_sink->Accept(other, sp->m_value))
                return;
            break;
        case 2:
            if (c != sp->m_value) {
                if (!other)
                    return;
                if (sp->m_value == other->m_owner)
                    return;
            }
            break;
        default:
            return;
        }
        break;
    }
    case 4:
        if (!other)
            return;
        if (!m_sink->Accept(other, d->m_filter2))
            return;
        break;
    default:
        if (!Accept6(a, b, c, m, ctx, other))
            return;
        break;
    }
    if (Check(m->m_10, 0, ctx))
        m->m_state = m_sink->Notify(m->m_18, ctx) ? 0 : 2;
}

// FUNCTION: PMR 0x00452A40
void Triggers_Process_5::OnThing(C4526C0_Thing* t, void* ctx, C4526C0_Msg* m)
{
    C4526C0_Def* d = m->m_def;
    if (d->m_any) {
        Update452650(m);
        return;
    }
    u32 type = 0;
    if (t)
        type = t->m_type->m_hash;
    switch (d->m_cond->m_type) {
    case 2:
        if ((type == 0x129A4A7E || type == 0x129B5A1D) && t->m_20c)
            return;
        break;
    case 1:
        if (type != 0x129A4A7E && type != 0x129B5A1D)
            return;
        if (!t->m_20c)
            return;
        break;
    }
    if (m_sink->Accept(ctx, d->m_filter) && Check(m->m_10, 0, ctx))
        m->m_state = m_sink->Notify(m->m_18, ctx) ? 0 : 2;
}

// FUNCTION: PMR 0x004526C0
void Triggers_Process_5::Handle(C4526C0_Msg* m)
{
    const char* name = m->m_name;
    if (m->m_state != 2) {
        if (m_enabled && m->m_name[0] == 0) {
            if (Check(m->m_10, 0, 0))
                m_sink->Notify(m->m_18, 0);
        }
        m->m_state = 2;
    }
}

class C45A9D0_Src { public: virtual void V0(); virtual void V1(); virtual u32 GetIndex(); virtual void V3(); virtual void V4(); virtual void V5(); virtual void V6(); virtual void V7(); virtual void Close(u32 handle); };
struct C45A9D0_Node { u32 m_key; u8 pad4[0x10]; C45A9D0_Node* m_next; void Release(C45A9D0_Src* src); void Init(u32 key, u32 a, u32 c); };
extern "C" void* C45A9D0_Alloc(u32 size);
extern void* pEnginePool;

class NetworkProcessSlot;
// FUNCTION: PMR 0x0045AFF0 sym=??1?$SingleSlotSignal@VNetworkProcessSlot@@@sbi@@UAE@XZ // PSP: sbi::SingleSlotSignal<NetworkProcessSlot>::~SingleSlotSignal()
template sbi::SingleSlotSignal<NetworkProcessSlot>::~SingleSlotSignal();

// FUNCTION: PMR 0x00456680 // PSP: InterfaceManager_Process::RenderInterface(InterfaceData*)
void InterfaceManager_Process::RenderInterface(InterfaceData* o)
{
    if (!o->m_8f || !o->m_93) {
        UpdateVariables(o, 0, (C455360_Ctx*)0, 1);
        for (u32 i = 0; i < o->m_count; i++)
            o->m_parts[i].Render(o);
    }
}

class C455080_Input { public: virtual void a00(); PMR_VDTOR_2ND virtual void a01(); virtual void a02(); virtual void a03(); VSLOTS4(a1)
    virtual void a20(); virtual void a21(); virtual void a22(); PMR_GS_SERIALIZER_SLOTS virtual void a23(); VSLOTS4(a3)
    virtual void b0(); virtual void b1(); virtual void b2();
    virtual u32 GetDevice(u32 i); };
class C455080_Map { public: u16 Lookup(u32 action, u32 device); };
// FUNCTION: PMR 0x00455080 // PSP: InterfaceManager_Process::UpdateButtonValues()
void InterfaceManager_Process::UpdateButtonValues()
{
    for (u32 i = 0; i < 4; i++) {
        u32 dev = ((C455080_Input*&)Singleton<GameSettings_Process>::pSingleton)->GetDevice(i);
        for (u32 j = 0; j < 4; j++)
            m_prev[j][i] = ((C455080_Map*&)Singleton<IO::InputManager>::pSingleton)->Lookup(j, dev);
    }
}

class C451C80_Obj { public: VSLOTS4(a) VSLOTS4(b) virtual void c0(); PMR_THING_DTOR_SLOTS virtual void c1(); virtual void Notify(u32 msg, u32 arg); };
struct C451C80_Slot { u8 m_used; u8 pad[3]; C451C80_Obj* m_obj; };
class C451C80 { public: u8 pad[0x3C]; C451C80_Slot m_slots[5]; u32 m_64; void ResetSlots(); };
// FUNCTION: PMR 0x00451C80
void C451C80::ResetSlots()
{
    for (u32 i = 0; i < 5; i++) {
        if (m_slots[i].m_obj)
            m_slots[i].m_obj->Notify(2, 0);
    }
    for (u32 k = 0; k < 5; k++) {
        m_slots[k].m_used = 0;
        m_slots[k].m_obj = 0;
    }
    m_64 = 0;
}

// FUNCTION: PMR 0x004539A0 // PSP: InterfaceManager_Process::GetTotalActiveInterfaces()
int InterfaceManager_Process::GetTotalActiveInterfaces()
{
    int n = 0;
    for (u32 i = 0; i < 70; i++) {
        if (m_slots[i].m_used > 0)
            n++;
    }
    return n;
}

// FUNCTION: PMR 0x004547A0 // PSP: InterfaceManager_Process::GetFreeEmitterParticle()
Particle470C20* InterfaceManager_Process::GetFreeEmitterParticle()
{
    u32 idx = m_d5100;
    u32 n = 0;
    while (n++ < 300) {
        if (idx >= 300)
            idx = 0;
        if (m_refs[idx].m_active == 0)
            break;
        idx++;
    }
    if (n < 300)
        return (Particle470C20*)&m_refs[idx];
    return 0;
}

// FUNCTION: PMR 0x00457290 // PSP: InterfaceManager_Process::ReleaseAllInterfaces()
void InterfaceManager_Process::ReleaseAllInterfaces()
{
    for (u32 i = 0; i < 70; i++) {
        if (m_slots[i].m_used)
            ReleaseInterface(i);
    }
    m_c2088 = 0;
    m_target = 0;
    m_c9498 = 0;
    m_c94a0 = 0;
    m_c94a8 = 0;
    m_c94a4 = -1;
}

struct WGX_TileBase { u32 m_id; u8 pad4[PMR_VIEW_SIZE(8, 0xC)]; u16 m_state; };
class Tiles_Process { public: WGX_TileBase* GetTileByID(u32 type, u32 id); };

class C456770_Nav { public: int FindNearest(Vector* pos, int from, u32 a, float maxDist, const void* b); };
struct C456770_B0 { void* pad[0x2C / 4]; };
struct C456770_B1 { C456770_Nav* m_nav; };
struct C456770_Owner : public C456770_B0, public C456770_B1 {};
// FUNCTION: PMR 0x00456770
int InterfaceManager_Process::GetTargetNavPoint()
{
    if (m_c94a4 == -1 || m_countdown <= 0) {
        C456770_B1* b = (C456770_Owner*)m_processes;
        if (b->m_nav)
            m_c94a4 = b->m_nav->FindNearest((Vector*)m_target, m_c94a4, 0, 1e10f, 0);
        m_countdown = 300;
    }
    return m_c94a4;
}

// FUNCTION: PMR 0x004515F0 // PSP: Triggers_Process::RestoreProcess()
bool Triggers_Process::RestoreProcess()
{
    bool r = true;
    if (m_active) {
        for (u32 i = 0; i < m_list->m_count; i++) {
            C4515F0_Item* it = m_list->m_items[i];
            it->m_20 = it->m_24;
            it->m_a = it->m_28;
            if (it->m_kind == 2)
                it->m_sub->m_2 = it->m_sub->m_3;
        }
        RestoreVars();
        r = MissionObjectives_RestoreState();
    }
    return r;
}

// FUNCTION: PMR 0x00451580 // PSP: Triggers_Process::SaveProcess()
bool Triggers_Process::SaveProcess()
{
    if (m_active) {
        for (u32 i = 0; i < m_list->m_count; i++) {
            C4515F0_Item* it = m_list->m_items[i];
            it->m_24 = it->m_20;
            it->m_28 = it->m_a;
            if (it->m_kind == 2)
                it->m_sub->m_3 = it->m_sub->m_2;
        }
        SaveValues();
    }
    return true;
}

// FUNCTION: PMR 0x00452710 // PSP: Triggers_Process::EventTrigger_ActiveCounter(TACScript_MissionObjective*)
void Triggers_Process_5::EventTrigger_ActiveCounter(C4526C0_Msg* m)
{
    for (u32 i = 0; i < m->m_links->m_count; i++) {
        if (m->m_state != 1)
            return;
        C4526C0_Link* l = &m->m_links->m_links[i];
        C4526C0_Msg* t = l->m_msg;
        if (t->m_state != 2 && l->m_type == 11 && TestMOActiveCounter(m, t->m_cmp, 0) && Check(t->m_10, 0, 0)
            && !m_sink->Notify(t->m_18, 0))
            t->m_state = 2;
    }
}

// FUNCTION: PMR 0x00452980
void Triggers_Process_5::Update452980(C4526C0_Msg* m)
{
    C4526C0_Compare* cmp = m->m_cmp;
    if (m->m_state != 2) {
        if (CompareCount(cmp) && Check(m->m_10, 0, 0)) {
            if (m->m_state == 1)
                m->m_state = m_sink->Notify(m->m_18, 0) ? 0 : 2;
        } else {
            m->m_state = 1;
        }
    }
}

// FUNCTION: PMR 0x004527A0
void Triggers_Process_5::Update4527A0(C4526C0_Msg* m)
{
    const char* name = m->m_name;
    if (m->m_state != 2) {
        if (Test450ED0(name, 0) && Check(m->m_10, 0, 0)) {
            if (m->m_state == 1)
                m->m_state = m_sink->Notify(m->m_18, 0) ? 0 : 2;
        } else {
            m->m_state = 1;
        }
    }
}

// FUNCTION: PMR 0x00452800
void Triggers_Process_5::Update452800(C4526C0_Msg* m)
{
    const char* name = m->m_name;
    if (m->m_state != 2) {
        if (Test450F90(name, 0) && Check(m->m_10, 0, 0)) {
            if (m->m_state == 1)
                m->m_state = m_sink->Notify(m->m_18, 0) ? 0 : 2;
        } else {
            m->m_state = 1;
        }
    }
}

// FUNCTION: PMR 0x00452920 // PSP: Triggers_Process::ValueCompareTrigger(TACScript_Trigger*)
void Triggers_Process_5::ValueCompareTrigger(C4526C0_Msg* m)
{
    const char* name = m->m_name;
    if (m->m_state != 2) {
        if (Test4512C0(name, 0) && Check(m->m_10, 0, 0)) {
            if (m->m_state == 1)
                m->m_state = m_sink->Notify(m->m_18, 0) ? 0 : 2;
        } else {
            m->m_state = 1;
        }
    }
}

// FUNCTION: PMR 0x00452860
void Triggers_Process_5::Update452860(C4526C0_Msg* m)
{
    const char* name = m->m_name;
    if (m->m_state != 2) {
        void* obj = Find451130(name, 0);
        if (obj && Check(m->m_10, 0, obj)) {
            if (m->m_state == 1)
                m->m_state = m_sink->Notify(m->m_18, obj) ? 0 : 2;
        } else {
            m->m_state = 1;
        }
    }
}

// FUNCTION: PMR 0x004528C0 // PSP: Triggers_Process::TileWithinAngleTrigger(TACScript_Trigger*)
void Triggers_Process_5::TileWithinAngleTrigger(C4526C0_Msg* m)
{
    const char* name = m->m_name;
    if (m->m_state != 2) {
        void* obj = Find451E40(name, 0);
        if (obj && Check(m->m_10, 0, obj)) {
            if (m->m_state == 1)
                m->m_state = m_sink->Notify(m->m_18, obj) ? 0 : 2;
        } else {
            m->m_state = 1;
        }
    }
}

// FUNCTION: PMR 0x00450CA0 // PSP: Triggers_Process::TestDamageTaken(TACScript_T_DamageTaken*, WGX_TileBase*, char)
C4526C0_Found* Triggers_Process_5::TestDamageTaken(const C4526C0_CountDef* def, __w64 unsigned int a, bool none)
{
    if (m_enabled) {
        u32 iter = 0;
        for (C4526C0_Found* f = m_sink->Next(def->m_name, &iter, a); f; f = m_sink->Next(def->m_name, &iter, a)) {
            C4526C0_Item* it = f->m_item;
            if (it) {
                switch (def->m_kind) {
                case 2:
                    if ((float)(it->GetCount() * 100 / it->GetMaxCount()) <= def->m_percent)
                        return f;
                    break;
                case 1:
                    if (it->GetCount() <= def->m_count)
                        return f;
                    break;
                case 0:
                    if (none && it->GetCount() == 0)
                        return f;
                    break;
                }
            } else {
                if (none && def->m_kind == 0)
                    return f;
            }
        }
    }
    return 0;
}

// FUNCTION: PMR 0x00451490 // PSP: Triggers_Process::TestVolumeTrigger(TACScript_T_VolumeTrigger*, WGX_TileBase*)
C4526C0_Found* Triggers_Process_5::TestVolumeTrigger(const C4526C0_ZoneDef* def, __w64 unsigned int a)
{
    if (m_enabled) {
        u32 iter = 0;
        if (m_world->m_volumes) {
            C4526C0_Found* f = m_sink->Next(def->m_name, &iter, a);
            if (f) {
                do {
                    C4526C0_Item* it = f->m_item;
                    if (it) {
                        bool inside = m_world->Volumes()->IsPointWithinVolume(it->GetXform()->m_pos, def->m_volume, 0);
                        switch (def->m_mode) {
                        case 0:
                            break;
                        case 1:
                            inside = !inside;
                            break;
                        case 2:
                            if (inside && it->GetVelocity()->Length() < 10.0f)
                                return f;
                            continue;
                        default:
                            continue;
                        }
                        if (inside)
                            return f;
                    }
                } while ((f = m_sink->Next(def->m_name, &iter, a)) != 0);
            }
        }
    }
    return 0;
}

// FUNCTION: PMR 0x004529E0 // PSP: Triggers_Process::VolumeTrigger(TACScript_Trigger*)
void Triggers_Process_5::VolumeTrigger(C4526C0_Msg* m)
{
    C4526C0_ZoneDef* zone = m->m_zone;
    if (m->m_state != 2) {
        void* obj = TestVolumeTrigger(zone, 0);
        if (obj && Check(m->m_10, 0, obj)) {
            if (m->m_state == 1)
                m->m_state = m_sink->Notify(m->m_18, obj) ? 0 : 2;
        } else {
            m->m_state = 1;
        }
    }
}

// FUNCTION: PMR 0x00452650
void Triggers_Process_5::Update452650(C4526C0_Msg* m)
{
    C4526C0_CountDef* def = m->m_countDef;
    if (m->m_state != 2) {
        void* obj = TestDamageTaken(def, 0, 0);
        if (obj && Check(m->m_10, 0, obj)) {
            if (m->m_state == 1)
                m->m_state = m_sink->Notify(m->m_18, obj) ? 0 : 2;
        } else {
            m->m_state = 1;
        }
    }
}

// FUNCTION: PMR 0x0045B0D0
MatchMaker::MatchMaker() : m_8(0), m_engine(0), m_10(0)
{
    m_count = 0;
}

// FUNCTION: PMR 0x0045B1D0 sym=??_GMatchMaker@@UAEPAXI@Z
// FUNCTION: PMR 0x0045A270 sym=??1LobbySlot@net@sbi@@UAE@XZ
// FUNCTION: PMR 0x0045A280 sym=??_GLobbySlot@net@sbi@@UAEPAXI@Z
// FUNCTION: PMR 0x0045B150
MatchMaker::~MatchMaker()
{
    if (GetEngine())
        Stop();
}

#if defined(_MSC_VER)
struct C453F40_Key { u8 m_type; u8 pad1[3]; u32 m_4; u32 m_8; };
struct C453F40_Desc { u16 m_id; u8 pad2[6]; u8 m_8; u8 m_9; u8 m_a; u8 padb; u32 m_c; u8 pad10[0x10]; u32 m_keyCount; C453F40_Key* m_keys; };
#else
struct C453F40_Key { u8 m_type; u8 pad1[3]; float m_4; float m_8; };
struct C453F40_Desc { u16 m_id; u8 pad2[6]; u8 m_8; u8 m_9; u8 m_a; u8 padb; float m_c; u32 pad10[3]; float* m_size; u32 m_keyCount; C453F40_Key* m_keys; };
#endif
namespace Gfx { class GFX_Base
{
public:
#if defined(_MSC_VER)
    u32 AddFont(u16 id, float a, float b, u32 c, u32 d, u32 e);
    void SetCharacterSpacing(u32 h, u8 type, u32 a, u32 b);
#else
    u32 AddFont(u16 id, float a, float b, u32 c, float d, int e);
    void SetCharacterSpacing(u32 h, u8 type, float a, float b);
#endif
}; }
// FUNCTION: PMR 0x00453F40 // PSP: InterfaceManager_Process::AddFont(Script_Font*)
u32 InterfaceManager_Process::AddFont(const C453F40_Desc* d)
{
    u32 h = Singleton<Gfx::GFX_Base>::pSingleton->AddFont(d->m_id, d->m_8, d->m_9, d->m_a, d->m_c, 0);
    for (u32 i = 0; i < d->m_keyCount; i++) {
        const C453F40_Key& k = d->m_keys[i];
        Singleton<Gfx::GFX_Base>::pSingleton->SetCharacterSpacing(h, k.m_type, k.m_4, d->m_keys[i].m_8);
    }
    return h;
}

struct C454440_Def { u8 pad[sizeof(void*) == 8 ? 0x38 : 0x20]; const u8* m_kind; };
// FUNCTION: PMR 0x00454440 // PSP: InterfaceManager_Process::SetObjectReference(InterfaceData*, unsigned int, InterfaceObjectState)
void InterfaceManager_Process::SetObjectReference(InterfaceData* set, u32 kind, int mode)
{
    for (u32 i = 0; i < set->m_count; i++) {
        InterfaceObject* e = &set->m_parts[i];
        const u8* k = ((C454440_Def*)e->m_def)->m_kind;
        if (k && *k == kind) {
            if (e->m_mode != mode) {
                e->SetState(set, mode, 0);
                if (e->m_state == 5)
                    e->SetText(e->m_label.m_src);
            }
        } else {
            e->m_mode = 0;
            e->m_208 = 1;
        }
    }
}

// FUNCTION: PMR 0x00453A70 // PSP: InterfaceManager_Process::SetInput(unsigned int, IO::InputSetID)
void InterfaceManager_Process::SetInput(int i, u32 owner)
{
    m_slots[i].m_16c = owner;
    m_slots[i].m_94 = 1;
    for (u32 j = 0; j < m_slots[i].m_used; j++) {
        C454370_PartDef* d = m_slots[i].m_parts[j].m_partDef;
        if (d->m_class >= 6 && d->m_class <= 7 && d->m_c != 3)
            SetInput(m_slots[i].m_parts[j].m_child, owner);
    }
}

// FUNCTION: PMR 0x00457700 // PSP: InterfaceManager_Process::Backup_Key(InterfaceData*, Script_Interface_Triggers*, unsigned char)
void InterfaceManager_Process::Backup_Key(C454370_Slot* s, __w64 unsigned int, u8 flags)
{
    u8 depth = s->m_depth;
    if (s->m_linked) {
        s = &m_slots[s->m_parent];
        depth = s->m_depth;
    }
    if (depth == 0) {
        ReleaseAllInterfaces();
        SignalGameStateChange(IMST_0);
        return;
    }
    depth--;
    s->m_8c = 0;
    s->m_91 = 1;
    s->m_74 = s->m_stack.e[depth];
    s->m_depth = depth;
    s->m_8c = flags;
    SetLoadState(s, 1);
    if (s->m_8c & 1)
        s->m_14 = 0;
}

struct C450ED0_Holder { u8 pad[PMR_VIEW_SIZE(0x24, 0x30)]; InterfaceManager_Process* m_runner; };
struct C450ED0_Ctx { u8 pad[PMR_VIEW_SIZE(0xBC, 0xE0)]; C450ED0_Holder* m_holder; };
struct C450ED0_Clock { u8 pad[0xC]; float m_time; };
struct C450ED0_Timed { u8 pad[PMR_VIEW_SIZE(0x144, 0x198)]; C450ED0_Clock* m_clock; u8 pad148[4]; float m_end; };
struct C450ED0_Ref { u8 pad[8]; C450ED0_Timed* m_obj; };
struct C450ED0_Cond { u8 m_type; u8 pad[3]; __w64 unsigned int m_slot; C450ED0_Ref* m_ref; };   // TACScript_T_SequenceEnd (m_slot: its Script_Interface*)
int C450ED0_IsBusy(C450ED0_Ctx* ctx);
class C450ED0 { public: u8 pad[PMR_TRIGGERS_ACTIVE]; u8 m_active; u8 pad19[PMR_TRIGGERS_THINGMGR - PMR_TRIGGERS_ACTIVE - 1]; C450ED0_Ctx* m_ctx; bool Check(C450ED0_Cond* c, __w64 unsigned int unused); };
// FUNCTION: PMR 0x00450ED0
bool C450ED0::Check(C450ED0_Cond* c, __w64 unsigned int)
{
    bool r = false;
    if (m_active) {
        switch (c->m_type) {
        case 0: {
            C450ED0_Holder* h = m_ctx->m_holder;
            if (h && h->m_runner)
                r = !h->m_runner->HasSlot(c->m_slot);
            break;
        }
        case 1:
            r = m_ctx->m_holder->m_runner->CountTimers() == 0;
            break;
        case 2: {
            C450ED0_Timed* o = c->m_ref->m_obj;
            if (o) {
                if (o->m_clock->m_time - 1.0f <= o->m_end)
                    r = true;
                else
                    r = false;
            }
            break;
        }
        case 3:
            r = C450ED0_IsBusy(m_ctx) == 0;
            break;
        }
    }
    return r;
}

struct C450500_Rate { u8 m_mode; u8 pad1; u8 m_paused; u8 pad3; float m_perMs; };
struct C450500_Bind { u32 m_0; void* m_source; };
struct C450500_Var { u8 pad[PMR_VIEW_SIZE(8, 0x10)]; u8 m_kind; u8 pad9[3]; union { C450500_Rate* m_rate; C450500_Bind* m_bind; }; u8 pad10[0x10]; float m_value; };
struct C450500_Vars { u32 m_count; C450500_Var** m_items; };
#if defined(_MSC_VER)
typedef u32 C450500_Tile;
typedef u32 C450500_Flags;
#else
typedef void* C450500_Tile;
typedef bool C450500_Flags;
#endif
class C450500_Sink { public: C450500_Tile Read(void* source, u32* out, void* filter); void Write(C450500_Bind* b, C450500_Tile v, float* value, C450500_Flags flags); };
class Triggers_Process_2
{
public:
    u8 pad[PMR_TRIGGERS_ACTIVE];
    u8 m_active;
    u8 pad19[PMR_TRIGGERS_ACTMGR - PMR_TRIGGERS_ACTIVE - 1];
    C450500_Sink* m_sink;
    u8 pad30[PMR_TRIGGERS_OBJECTIVES - PMR_TRIGGERS_ACTMGR - sizeof(void*)];
    C450500_Vars* m_vars;
    void ClampWrapVariable(C450500_Var* v);
    void Variables_Update();
};
// FUNCTION: PMR 0x00450500 // PSP: Triggers_Process::Variables_Update()
void Triggers_Process_2::Variables_Update()
{
    if (m_active) {
        u32 dt = g_iDeltaTimeMS;
        for (u32 i = 0; i < m_vars->m_count; i++) {
            C450500_Var* v = m_vars->m_items[i];
            switch (v->m_kind) {
            case 3: {
                C450500_Tile value = 0;
                C450500_Bind* b = v->m_bind;
                u32 iter = 0;
                if (b->m_source)
                    value = m_sink->Read(b->m_source, &iter, 0);
                m_sink->Write(b, value, &v->m_value, 0);
                ClampWrapVariable(v);
                break;
            }
            case 2: {
                C450500_Rate* r = v->m_rate;
                if (r->m_paused)
                    break;
                switch (r->m_mode) {
                case 0:
                    v->m_value += (float)dt * r->m_perMs;
                    break;
                case 1:
                    v->m_value -= (float)dt * r->m_perMs;
                    break;
                }
                ClampWrapVariable(v);
                break;
            }
            }
        }
    }
}

struct C4526C0_MsgList { u32 m_0, m_4; u32 m_count; C4526C0_Msg** m_items; u32 Count() { return m_count; } C4526C0_Msg* Get(u32 i) { return m_items[i]; } };
#if defined(_MSC_VER)
struct C4526C0_MsgSet { C4526C0_MsgList m_active; C4526C0_MsgList m_things; };
#else
struct C4526C0_ObjList { u32 m_count; C4526C0_Msg** m_items; u32 Count() { return m_count; } C4526C0_Msg* Get(u32 i) { return m_items[i]; } };
struct C4526C0_List32 { u32 m_count; u32 m_items32; u32 Count() { return m_count; }
    C4526C0_Msg* Get(u32 i) { return ((C4526C0_Msg**)(unsigned long long)m_items32)[i]; } };
struct C4526C0_MsgSet { u8 pad[0x10]; C4526C0_ObjList m_active; u32 m_20, m_24; C4526C0_List32 m_things; };
#endif
struct C4526C0_World2 { u8 pad[PMR_VIEW_SIZE(0xF8, 0x158)]; Tiles_Process* m_net; };
class C452DD0_Obj { public: VSLOTS4(a0) VSLOTS4(a1) virtual void a20(); PMR_THING_DTOR_SLOTS virtual void a21(); virtual void a22(); virtual void a23(); VSLOTS4(a3) virtual void b0(); virtual void b1(); virtual u32 GetKey(); u8 pad4[PMR_THING_D0 - sizeof(void*)]; u32 m_netId; };   // Thing_Base (GetWorldTileType, m_d0)
// FUNCTION: PMR 0x00452DD0
void Triggers_Process_5::Forget(C452DD0_Obj* o)
{
    if (m_enabled && !m_disabled) {
        Tiles_Process* net = ((C4526C0_World2*)m_world)->m_net;
        if (net) {
            u32 id = o->m_netId;
            WGX_TileBase* e = net->GetTileByID(o->GetKey(), id);
            if (e) {
                u32 i = 0;
                if (i < Msgs()->m_active.Count()) {
                    do {
                        C4526C0_Msg* m = Msgs()->m_active.Get(i);
                        if (m->m_state == 1) {
                            for (u32 j = 0; j < m->m_links->m_count; j++) {
                                if (m->m_links->m_links[j].m_type == 0x640)
                                    OnThing((C4526C0_Thing*)o, e, m->m_links->m_links[j].m_msg);
                            }
                        }
                        i++;
                    } while (i < Msgs()->m_active.Count());
                }

                u32 k = 0;
                if (k < Msgs()->m_things.Count()) {
                    do {
                        OnThing((C4526C0_Thing*)o, e, Msgs()->m_things.Get(k));
                        k++;
                    } while (k < Msgs()->m_things.Count());
                }

                if (m_40 == o) m_40 = 0;
                if (m_48 == o) m_48 = 0;
                if (m_50 == o) m_50 = 0;
                if (m_58 == o) m_58 = 0;
                if (m_60 == o) m_60 = 0;
            }
        }
    }
}

#if defined(_MSC_VER)
struct C454800_Curve { u32 m_count; u8 pad[4]; };
struct C454800_Def { u8 pad[0x28]; int m_gravity; C454800_Curve m_color; C454800_Curve m_scale; };
#else
struct C454800_Curve { u32 m_count; void* m_keys; };
#pragma pack(push, 4)
struct C454800_CurveP { u32 m_count; void* m_keys; };
#pragma pack(pop)
struct C454800_Def { u8 pad[0x28]; int m_gravity; C454800_CurveP m_color; C454800_Curve m_scale; u32 m_3c; };
#endif
void ExtractColorKey(const C454800_Curve* c, void* state, float t);
void ExtractScaleKey(const C454800_Curve* c, void* state, float t);
#if !defined(_MSC_VER)
inline void ExtractColorKey(const C454800_CurveP* c, void* state, float t) { C454800_Curve n; n.m_count = c->m_count; n.m_keys = c->m_keys; ExtractColorKey(&n, state, t); }
#endif
struct C454800_Ref
{
    int m_time;
    u8 pad4[4];
    float m_x, m_y;
    float m_vx, m_vy;
    u8 m_colorState[0x38];
    u8 m_scaleState[0x30];
    float m_spin;
    float m_angle;
    u8 pad88[4];
    C454800_Def* m_def;
    u8 pad90[0x10];
    void SetAngle(float a) { m_angle = a; if (a >= 360.0f) m_angle = a - 360.0f; if (m_angle < 0.0f) m_angle += 360.0f; }

};
// FUNCTION: PMR 0x00454800 // PSP: InterfaceManager_Process::MoveAllParticles()
void InterfaceManager_Process::MoveAllParticles()
{
    float t = g_fDeltaTimeMS;
    int ms = g_iDeltaTimeMS;
    for (u32 i = 0; i < 300; i++) {
        if (((C454800_Ref*)m_refs)[i].m_time > ms) {
            ((C454800_Ref*)m_refs)[i].m_time -= ms;
            if (((C454800_Ref*)m_refs)[i].m_def->m_color.m_count)
                ExtractColorKey(&((C454800_Ref*)m_refs)[i].m_def->m_color, ((C454800_Ref*)m_refs)[i].m_colorState, t);
            if (((C454800_Ref*)m_refs)[i].m_def->m_scale.m_count)
                ExtractScaleKey(&((C454800_Ref*)m_refs)[i].m_def->m_scale, ((C454800_Ref*)m_refs)[i].m_scaleState, t);
            ((C454800_Ref*)m_refs)[i].m_vy += (float)((C454800_Ref*)m_refs)[i].m_def->m_gravity * t * 1e-6f;
            ((C454800_Ref*)m_refs)[i].m_x += t * ((C454800_Ref*)m_refs)[i].m_vx;
            ((C454800_Ref*)m_refs)[i].m_y += t * ((C454800_Ref*)m_refs)[i].m_vy;
            ((C454800_Ref*)m_refs)[i].m_angle += t * ((C454800_Ref*)m_refs)[i].m_spin;
            if (((C454800_Ref*)m_refs)[i].m_angle >= 360.0f)
                ((C454800_Ref*)m_refs)[i].m_angle -= 360.0f;
            if (((C454800_Ref*)m_refs)[i].m_angle < 0.0f)
                ((C454800_Ref*)m_refs)[i].m_angle += 360.0f;

        } else if (((C454800_Ref*)m_refs)[i].m_time != 0) {
            ((C454800_Ref*)m_refs)[i].m_time = 0;
            m_d5100 = i;
        }
    }
}

struct C456B30_Op { u8 m_var; u8 m_op; u8 pad[2]; int m_value; };
struct C456B30_Ops { u32 m_targetCount; u32* m_targets; u32 m_count; C456B30_Op* m_ops; const C456B30_Op& Op(u32 i) const { return m_ops[i]; } };
struct C456B30_PartDef { u8 m_kind; u8 m_target; };

#if 0
void InterfaceManager_Process_4::ApplyOps(u32 slot, const C456B30_Ops* ops)
{
    if (slot < 0x46 && ops) {
        C454370_Slot* s = &m_slots[slot];
        for (u32 i = 0; i < ops->m_count; i++) {
            u32 var = ops->Op(i).m_var;
            int v = ops->Op(i).m_value;
            if (var < s->m_varCount) {
                u8 type = s->m_script->m_vars->m_defs[var].m_type;
                if (type == 0 || type == 7) {
                    int cur = s->m_vars[var];
                    bool set = true;
                    switch (ops->m_ops[i].m_op) {
                    case 0: v = cur + v; break;
                    case 1: v = cur - v; break;
                    case 2: v = cur * v; break;
                    case 3:
                        if (v != 0)
                            v = cur / v;
                        else
                            set = false;
                        break;
                    case 4: break;
                    default: set = false; break;
                    }
                    if (set)
                        SetVar(s, var, v);
                    ClampVariable((C454370_Ctx*)s, var);
                }
            }
        }
        for (u32 j = 0; j < s->m_used; j++) {
            if (s->m_parts[j].m_type == 5) {
                const C456B30_PartDef* d = (const C456B30_PartDef*)s->m_parts[j].m_22c;
                if (d->m_kind == 2 && d->m_target < ops->m_targetCount)
                    s->m_parts[j].SetText(ops->m_targets[d->m_target]);
            }
        }
    }
}
#endif

#if !defined(_MSC_VER)
#include <stddef.h>
#include "pmr/PackRecords_Script.h"
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(C4526C0_Other, m_owner) == 0x40, "C4526C0_Other: WGX_TileItem::m_def natively");
static_assert(offsetof(C4515F0_Item, m_kind) == 0x10 && offsetof(C4515F0_Item, m_a) == 0x12 && offsetof(C4515F0_Item, m_sub) == 0x18
              && offsetof(C4515F0_Item, m_20) == 0x30 && offsetof(C4515F0_Item, m_24) == 0x34 && offsetof(C4515F0_Item, m_28) == 0x38, "C4515F0_Item: TACScript_Variable natively");
static_assert(sizeof(C454800_Ref) == sizeof(InterfaceRef) && offsetof(C454800_Ref, m_def) == offsetof(InterfaceRef, m_def), "InterfaceRef");
static_assert(sizeof(C454370_Event) == sizeof(Script_Ele_Event), "Script_Ele_Event");
static_assert(offsetof(C454800_Def, m_gravity) == offsetof(Script_Ele_Particle, m_28) && offsetof(C454800_Def, m_color) == offsetof(Script_Ele_Particle, m_colorCount)
              && offsetof(C454800_Def, m_color.m_keys) == offsetof(Script_Ele_Particle, m_colors) && offsetof(C454800_Def, m_scale) == offsetof(Script_Ele_Particle, m_sizeCount)
              && offsetof(C454800_Def, m_scale.m_keys) == offsetof(Script_Ele_Particle, m_sizes) && sizeof(C454800_Def) == sizeof(Script_Ele_Particle), "Script_Ele_Particle");
static_assert(offsetof(C454370_Key, m_time) == offsetof(Script_Interface_Triggers, m_8), "Script_Interface_Triggers m_8");
static_assert(offsetof(C454370_Anim, m_keyCount) == offsetof(Script_Ele_Button_Info, m_triggerCount)
              && offsetof(C454370_Anim, m_keys) == offsetof(Script_Ele_Button_Info, m_triggers), "Script_Ele_Button_Info");
static_assert(offsetof(C454370_PartDef, m_id) == offsetof(Script_Elements, m_4) && offsetof(C454370_PartDef, m_c) == offsetof(Script_Elements, m_type)
              && offsetof(C454370_PartDef, m_class) == offsetof(Script_Elements, m_kind) && offsetof(C454370_PartDef, m_animated) == offsetof(Script_Elements, m_selectable)
              && offsetof(C454370_PartDef, m_anim) == offsetof(Script_Elements, m_buttonInfo) && offsetof(C454370_PartDef, m_eventCount) == offsetof(Script_Elements, m_eventCount)
              && offsetof(C454370_PartDef, m_events) == offsetof(Script_Elements, m_events), "Script_Elements");
static_assert(sizeof(C454370_VarDef) == sizeof(Script_Variable) && offsetof(C454370_VarDef, m_type) == offsetof(Script_Variable, m_kind)
              && offsetof(C454370_VarDef, m_wrap) == offsetof(Script_Variable, m_wrap) && offsetof(C454370_VarDef, m_min) == offsetof(Script_Variable, m_min)
              && offsetof(C454370_VarDef, m_minVar) == offsetof(Script_Variable, m_minVar) && offsetof(C454370_VarDef, m_max) == offsetof(Script_Variable, m_max)
              && offsetof(C454370_VarDef, m_maxVar) == offsetof(Script_Variable, m_maxVar), "Script_Variable");
static_assert(offsetof(C454370_VarTable, m_defs) == offsetof(Script_Variable_ARRAY, m_variables), "Script_Variable_ARRAY");
static_assert(offsetof(C454370_Script, m_vars) == offsetof(Script_Interface, m_variables) && offsetof(C454370_Script, m_ruleCount) == offsetof(Script_Interface, m_triggerCount)
              && offsetof(C454370_Script, m_rules) == offsetof(Script_Interface, m_triggers), "Script_Interface");
static_assert(sizeof(C454370_Rule) == sizeof(Script_Interface_Triggers) && offsetof(C454370_Rule, m_trigger) == offsetof(Script_Interface_Triggers, m_trigger)
              && offsetof(C454370_Rule, m_condCount) == offsetof(Script_Interface_Triggers, m_conditionCount) && offsetof(C454370_Rule, m_conds) == offsetof(Script_Interface_Triggers, m_conditions)
              && offsetof(C454370_Rule, m_actionCount) == offsetof(Script_Interface_Triggers, m_actionCount) && offsetof(C454370_Rule, m_actions) == offsetof(Script_Interface_Triggers, m_actions), "Script_Interface_Triggers");
static_assert(sizeof(C454370_Action) == sizeof(Script_Interface_Action), "Script_Interface_Action");
static_assert(offsetof(C454370_Test, m_aExpr) == offsetof(Script_Interface_Test, m_aQuery) && offsetof(C454370_Test, m_b) == offsetof(Script_Interface_Test, m_b)
              && offsetof(C454370_Test, m_bExpr) == offsetof(Script_Interface_Test, m_bQuery), "Script_Interface_Test");
static_assert(offsetof(C454370_Owner, m_globals) == offsetof(InterfaceObject, m_def) && offsetof(C454370_Globals, m_rules) == offsetof(Script_Elements, m_buttonInfo)
              && offsetof(C454370_RuleList, m_count) == offsetof(Script_Ele_Button_Info, m_triggerCount) && offsetof(C454370_RuleList, m_rules) == offsetof(Script_Ele_Button_Info, m_triggers)
              && offsetof(C454440_Def, m_kind) == offsetof(Script_Elements, m_buttonInfo), "the context element's rules");
static_assert(offsetof(C456770_Owner, m_nav) == 2 * 0x2C, "EngineProcesses +0x2C");
static_assert(offsetof(C453F40_Desc, m_keyCount) == offsetof(Script_Font, m_glyphCount) && offsetof(C453F40_Desc, m_keys) == offsetof(Script_Font, m_glyphs), "Script_Font");
#pragma clang diagnostic pop
#endif

#if !defined(_MSC_VER)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(__builtin_offsetof(Triggers_Process, m_target) == PMR_TRIGGERS_ACTMGR
              && __builtin_offsetof(Triggers_Process, m_value) == PMR_TRIGGERS_PAUSED
              && __builtin_offsetof(Triggers_Process, m_list) == PMR_TRIGGERS_OBJECTIVES, "Triggers_Process view (pmr/ViewSize.h)");
#pragma clang diagnostic pop
#endif
