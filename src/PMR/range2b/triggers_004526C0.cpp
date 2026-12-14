#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/VSlots.h"
#include "pmr/Matrix.h"
#include "pmr/math_util.h"
#include "pmr/ThingManager_Process.h"
#include <math.h>

#define VSLOTS4(a) virtual void a##0(); virtual void a##1(); virtual void a##2(); virtual void a##3();
#define VSLOTS16(a) VSLOTS4(a##0) VSLOTS4(a##1) VSLOTS4(a##2) VSLOTS4(a##3)

struct C45B350_Entry { u32 m_id; u8 pad4[8]; u16 m_state; };
class Tiles_Process { public: C45B350_Entry* GetTileByID(u32 key, u32 id); };
class ActionManager_Process { public: void Reset();
    bool AddActions(void* data, void* ctx); bool Accept(void* ctx, u32 filter); struct C4526C0_Found* GetSelectedTACTile(const char* name, u32* iter, __w64 unsigned int a);
    void QueryCodeVariable(struct C4526C0_Bound* b, struct C4526C0_Found* f, float* value, u32 flags); };
struct C4526C0_Cond { u8 m_type; };
struct C4526C0_Def { C4526C0_Cond* m_cond; u32 m_filter; u8 m_any; };
struct C4526C0_ThingType { u8 pad[PMR_VIEW_SIZE(0x10, 0x20)]; u32 m_hash; };
struct C4526C0_Thing { u8 pad[PMR_VIEW_SIZE(0x10, 0x20)]; C4526C0_ThingType* m_type; u8 pad14[0x150 - 0x14]; u32 m_150; u8 pad154[0x20C - 0x154]; u8 m_20c; };
struct C4526C0_Var { u8 pad[PMR_VIEW_SIZE(0x10, 0x20)]; u32 m_value; u32 m_prev; };   // (TACScript_Action: m_runs / m_runsInit)
struct C4526C0_VarList { u32 m_count; C4526C0_Var* m_vars; void Commit() { for (int i = 0; i < m_count; i++) m_vars[i].m_prev = m_vars[i].m_value; }
    void Restore() { for (u32 i = 0; i < m_count; i++) m_vars[i].m_value = m_vars[i].m_prev; } };
#if defined(_MSC_VER)
typedef C4526C0_VarList C4526C0_OwnVars;
#else
struct C4526C0_OwnVars { u32 m_count; u32 m_vars32;
    void Restore() { C4526C0_VarList l; l.m_count = m_count; l.m_vars = (C4526C0_Var*)(unsigned long long)m_vars32; l.Restore(); } };
#endif
struct C4526C0_Msg;
struct C4526C0_Event { u32 m_type; C4526C0_Msg* m_msg; };
struct C4526C0_EventList { u32 m_count; const C4526C0_Event* m_events; };
struct C4526C0_Link { int m_type; C4526C0_Msg* m_msg; };
struct C4526C0_Links { u32 m_runs; u8 pad4[4]; union { u8 m_8[8]; C4526C0_VarList m_vars; };
    union { struct { u32 m_count; C4526C0_Link* m_links; }; C4526C0_EventList m_events; }; };
struct C4526C0_Done { u8 pad[4]; union { u8 m_4[4]; C4526C0_VarList m_vars; }; };
inline float DotW(const Vector& a, const Vector& b) { return DotProduct(a, b); }
struct C4526C0_ZoneDef { const char* m_name; u8 m_mode; u8 pad5[3]; void* m_volume; };
class C4526C0_Item
{
public:
    virtual void a0(); virtual void a1(); virtual Matrix* GetMatrix(); virtual Vector* GetVelocity();
    VSLOTS4(b) VSLOTS4(c) VSLOTS4(d) VSLOTS4(e) VSLOTS4(f) VSLOTS4(g) virtual void h0(); virtual void h1();
    virtual int GetCount();
    virtual void h3();
    virtual int GetMaxCount();
};
struct C4526C0_CountDef { union { int m_count; float m_percent; }; const char* m_name; u8 m_kind; };
struct C4526C0_Found { u8 pad[8]; C4526C0_Item* m_item; u16 m_state; };
class Collisions_Process { public: bool RayHitsTerrainAndObjects(u32 mask, const void* from, void* to, float* frac, void* hit, u32 flags, bool fast); };
struct C4526C0_Msg;
struct C4526C0_Source { u8 pad[PMR_VIEW_SIZE(0x20, 0x30)]; float m_value; };
struct C4526C0_Compare { u8 m_op; u8 m_kind; u8 pad2[2]; float m_value; C4526C0_Source* m_source; C4526C0_Msg* m_default; };
struct C4526C0_Msg { u32 m_state; u32 m_4; u8 m_8; u8 pad9[3]; union { const char* m_name; C4526C0_Def* m_def; C4526C0_ZoneDef* m_zone; C4526C0_Compare* m_cmp; C4526C0_CountDef* m_countDef; }; u8 m_10[PMR_VIEW_SIZE(8, 0x10)]; union { u8 m_18[4]; C4526C0_VarList m_vars; }; u8 pad20[PMR_VIEW_SIZE(0x90 - 0x20, 0x118 - 0x38)];
    u32 m_depCount; C4526C0_Msg** m_deps; u8 pad98[PMR_VIEW_SIZE(4, 8)]; C4526C0_OwnVars m_ownVars; union { C4526C0_Links* m_links; int* m_counter; }; C4526C0_Done* m_done;
    void Reset() { m_vars.Restore(); m_state = 0; } };
// Event filter (the 6-argument trigger handlers).
struct C4526C0_Other { u8 pad[4]; u16 m_type; u8 pad6[PMR_VIEW_SIZE(0x38 - 6, 0x40 - 6)]; u32 m_owner; };
struct C4526C0_Spec { u32 m_value; u8 m_kind; };
struct C4526C0_Filter { u32 m_filter; union { C4526C0_Spec* m_spec; u32 m_filter2; }; u8 pad8; u8 m_kind; u8 m_any; };
struct C4526C0_Msg6 { u32 m_state; u8 pad4[PMR_VIEW_SIZE(8, 0xC)]; C4526C0_Filter* m_def; u8 m_10[PMR_VIEW_SIZE(8, 0x10)]; u8 m_18[PMR_VIEW_SIZE(4, 0x10)]; };
class Triggers_Process { public:
    virtual void a0(); PMR_VDTOR_2ND virtual void a1(); virtual void a2(); virtual void a3(); VSLOTS4(b) virtual void c0(); virtual void c1(); virtual void c2();
    virtual const char* GetPairName(const struct C4526C0_Pair* d, __w64 unsigned int a);
    virtual bool MatchPair(const struct C4526C0_Pair* d, __w64 unsigned int a, struct C4526C0_Found* g);
    virtual bool MatchOne(const struct C4526C0_Pair* d, __w64 unsigned int a, struct C4526C0_Found* f);
    virtual bool Accept5(u32 a, C4526C0_Thing* b, C4526C0_Msg6* m, void* ctx, C4526C0_Other* other);
    virtual bool Accept6(u32 a, u32 b, u32 c, C4526C0_Msg6* m, void* ctx, C4526C0_Other* other);
    u8 pad4[PMR_TRIGGERS_ACTIVE - sizeof(void*)]; u8 m_enabled; u8 pad19[PMR_TRIGGERS_THINGMGR - PMR_TRIGGERS_ACTIVE - 1]; ThingManager_Process* m_world; void* pad28; ActionManager_Process* m_sink;
    void* pad30; u8 m_disabled; u8 pad35[3]; struct C4526C0_MsgSet* m_msgs;
    u8 pad3c[sizeof(void*)]; void* m_40; u8 pad44[sizeof(void*)]; void* m_48; u8 pad4c[sizeof(void*)]; void* m_50; u8 pad54[sizeof(void*)]; void* m_58; u8 pad5c[sizeof(void*)]; void* m_60;   // MissionTarget[5]
    void Forget(class C452DD0_Obj* o);
    void ThingPickedUp(class C452DD0_Obj* a, class C452DD0_Obj* b);
    void MissionObjectives_Update();
    bool CommitVars();
    bool RestoreVars();
    void EventTrigger_ActiveCounter(C4526C0_Msg* m);
    void OnContact3(class C452DD0_Obj* a, class C452DD0_Obj* b, __w64 unsigned int c);   // c: Thing_WildCard's item pointer
    Tiles_Process* Net();
    C4526C0_MsgSet* Msgs() { return m_msgs; }

    void OnEvent6(__w64 unsigned int a, __w64 unsigned int b, __w64 unsigned int c, void* ctx, C4526C0_Other* other, C4526C0_Msg6* m);
    void ThingPickedUpTest(__w64 unsigned int a, C4526C0_Thing* b, void* ctx, C4526C0_Other* other, C4526C0_Msg6* m);
    bool TestConditions(const struct C4526C0_CondList* list, u32 mode, void* ctx);
    bool TestMOActiveCounter(C4526C0_Msg* m, const C4526C0_Compare* c, __w64 unsigned int a);
    void Propagate(C4526C0_Msg* m);
    __declspec(noinline) void Handle(C4526C0_Msg* m);
    __declspec(noinline) u8 CompareCount(const C4526C0_Compare* c);
    u32 CountActive();
    bool Test450ED0(const char* name, __w64 unsigned int a);
    u8 TestTilesRemaining(const struct C4526C0_CountCmp* d, __w64 unsigned int a);
    u8 TestValueCheck(const struct C4526C0_ValueCmp* d, __w64 unsigned int a);
    C4526C0_Found* Find451130(const struct C4526C0_Pair* d, __w64 unsigned int a);
    C4526C0_Found* TestTileWithinAngle(const struct C4526C0_AngleDef* d, __w64 unsigned int a);
    __declspec(noinline) C4526C0_Found* TestVolumeTrigger(const C4526C0_ZoneDef* def, __w64 unsigned int a);
    __declspec(noinline) C4526C0_Found* TestDamageTaken(const C4526C0_CountDef* def, __w64 unsigned int a, bool none);
    __declspec(noinline) void Update452980(C4526C0_Msg* m); __declspec(noinline) void Update4527A0(C4526C0_Msg* m);
    __declspec(noinline) void Update452800(C4526C0_Msg* m); __declspec(noinline) void ValueCompareTrigger(C4526C0_Msg* m);
    __declspec(noinline) void Update452860(C4526C0_Msg* m); __declspec(noinline) void TileWithinAngleTrigger(C4526C0_Msg* m);
    __declspec(noinline) void VolumeTrigger(C4526C0_Msg* m); __declspec(noinline) void Update452650(C4526C0_Msg* m);
#if defined(_MSC_VER)
    void MissionObjective_TestTriggers(C4526C0_EventList list);
#else
    void MissionObjective_TestTriggers(u32 count, const C4526C0_Event* events);
#endif
    __declspec(noinline) void OnThing(C4526C0_Thing* t, void* ctx, C4526C0_Msg* m);
};
struct C4526C0_MsgList { u32 m_0, m_4; u32 m_count; C4526C0_Msg** m_items; u32 Count() { return m_count; } C4526C0_Msg* Get(u32 i) { return m_items[i]; } };
struct C4526C0_List { u32 m_count; C4526C0_Msg** m_items; u32 Count() { return m_count; } C4526C0_Msg* Get(u32 i) { return m_items[i]; } };
#if defined(_MSC_VER)
typedef C4526C0_List C4526C0_List32;
#else
struct C4526C0_List32 { u32 m_count; u32 m_items32; u32 Count() { return m_count; }
    C4526C0_Msg* Get(u32 i) { return ((C4526C0_Msg**)(unsigned long long)m_items32)[i]; } };
#endif
struct C4526C0_MsgSet { u8 pad[PMR_VIEW_SIZE(8, 0x10)]; C4526C0_List m_active; C4526C0_List32 m_10; C4526C0_List32 m_things; C4526C0_List32 m_contacts; C4526C0_List32 m_28; C4526C0_List32 m_30;
    C4526C0_List32 m_38; C4526C0_List32 m_40; C4526C0_List32 m_48; C4526C0_List32 m_50; C4526C0_List32 m_58; };
struct C4526C0_World2 { u8 pad[PMR_VIEW_SIZE(0xF8, 0x158)]; Tiles_Process* m_net; };
inline Tiles_Process* Triggers_Process::Net() { return ((C4526C0_World2*)m_world)->m_net; }
class C452DD0_Obj { public: VSLOTS4(a0) VSLOTS4(a1) virtual void a20(); PMR_THING_DTOR_SLOTS virtual void a21(); virtual void a22(); virtual void a23(); VSLOTS4(a3) virtual void b0(); virtual void b1(); virtual u32 GetKey(); u8 pad4[PMR_THING_D0 - sizeof(void*)]; u32 m_netId; };   // Thing_Base (GetWorldTileType, m_d0)

// FUNCTION: PMR 0x00452EF0 // PSP: Triggers_Process::ThingPickedUp(Thing_Base*, Thing_Base*)
void Triggers_Process::ThingPickedUp(C452DD0_Obj* a, C452DD0_Obj* b)
{
    if (m_enabled && !m_disabled) {
        Tiles_Process* net = ((C4526C0_World2*)m_world)->m_net;
        if (net) {
            u32 ida = a->m_netId;
            C45B350_Entry* ea = net->GetTileByID(a->GetKey(), ida);
            u32 idb = b->m_netId;
            C45B350_Entry* eb = Net()->GetTileByID(b->GetKey(), idb);
            if (ea) {
                for (u32 i = 0; i < Msgs()->m_active.Count(); i++) {
                    C4526C0_Msg* m = Msgs()->m_active.Get(i);
                    if (m->m_state == 1) {
                        for (u32 j = 0; j < m->m_links->m_count; j++) {
                            if (m->m_links->m_links[j].m_type == 0x642)
                                ThingPickedUpTest((__w64 unsigned int)a, (C4526C0_Thing*)b, ea, (C4526C0_Other*)eb, (C4526C0_Msg6*)m->m_links->m_links[j].m_msg);
                        }
                    }
                }
                for (u32 k = 0; k < Msgs()->m_contacts.Count(); k++)
                    ThingPickedUpTest((__w64 unsigned int)a, (C4526C0_Thing*)b, ea, (C4526C0_Other*)eb, (C4526C0_Msg6*)Msgs()->m_contacts.Get(k));
            }
        }
    }
}

// FUNCTION: PMR 0x00453030
void Triggers_Process::OnContact3(C452DD0_Obj* a, C452DD0_Obj* b, __w64 unsigned int c)
{
    if (m_enabled && !m_disabled) {
        Tiles_Process* net = ((C4526C0_World2*)m_world)->m_net;
        if (net) {
            u32 ida = a->m_netId;
            C45B350_Entry* ea = net->GetTileByID(a->GetKey(), ida);
            u32 idb = b->m_netId;
            C45B350_Entry* eb = Net()->GetTileByID(b->GetKey(), idb);
            if (ea) {
                for (u32 i = 0; i < Msgs()->m_active.Count(); i++) {
                    C4526C0_Msg* m = Msgs()->m_active.Get(i);
                    if (m->m_state == 1) {
                        for (u32 j = 0; j < m->m_links->m_count; j++) {
                            if (m->m_links->m_links[j].m_type == 0x642)
                                OnEvent6((__w64 unsigned int)a, (__w64 unsigned int)b, c, ea, (C4526C0_Other*)eb, (C4526C0_Msg6*)m->m_links->m_links[j].m_msg);
                        }
                    }
                }
                for (u32 k = 0; k < Msgs()->m_contacts.Count(); k++)
                    OnEvent6((__w64 unsigned int)a, (__w64 unsigned int)b, c, ea, (C4526C0_Other*)eb, (C4526C0_Msg6*)Msgs()->m_contacts.Get(k));
            }
        }
    }
}

// FUNCTION: PMR 0x00453180 // PSP: Triggers_Process::MissionObjectives_Update()
void Triggers_Process::MissionObjectives_Update()
{
    for (u32 i = 0; i < Msgs()->m_active.Count(); i++) {
        C4526C0_Msg* m = Msgs()->m_active.Get(i);
        switch (m->m_state) {
        case 2:
            if (m->m_8 == 1) {
                m_sink->AddActions(m->m_done->m_4, 0);
                for (u32 k = 0; k < Msgs()->m_active.Count(); k++) {
                    C4526C0_Msg* x = Msgs()->m_active.Get(k);
                    x->m_4 = x->m_state;
                }
                m->m_8 = 0;
            }
            break;
        case 0: {
            bool blocked = false;
            if (m->m_8 == 1)
                m->m_8 = blocked;
            for (u32 j = 0; j < m->m_depCount && !blocked; j++) {
                if (m->m_deps[j]->m_state != 2)
                    blocked = true;
            }
            if (blocked)
                break;
            m->m_state = 1;
            m->m_8 = 1;
        }
        case 1:
            if (m->m_8 == 1) {
                m_sink->AddActions(m->m_links->m_8, 0);
                m->m_links->m_runs++;
                EventTrigger_ActiveCounter(m);
                for (u32 k = 0; k < m->m_links->m_count; k++)
                    m->m_links->m_links[k].m_msg->m_state = 0;
                m->m_8 = 0;
            }
#if defined(_MSC_VER)
            MissionObjective_TestTriggers(m->m_links->m_events);
#else
            MissionObjective_TestTriggers(m->m_links->m_events.m_count, m->m_links->m_events.m_events);
#endif
            break;
        }
    }
}

// Condition list: mode 0 = all must hold, 1 = any, 2 = none. Condition types 1..14 (7..9 are nested lists).
struct C4526C0_CondItem { u32 m_type; __w64 unsigned int m_4; void* m_arg; };
struct C4526C0_CondList { u32 m_count; C4526C0_CondItem* m_items; };
// FUNCTION: PMR 0x004524A0 // PSP: Triggers_Process::TestConditions(TACScript_Condition_ARRAY*, TRIGGER_CONDITION_OP, WGX_TileBase*)
bool Triggers_Process::TestConditions(const C4526C0_CondList* list, u32 mode, void* ctx)
{
    if (m_enabled) {
        for (u32 i = 0; i < list->m_count; i++) {
            const C4526C0_CondItem* c = &list->m_items[i];
            u8 r = true;
            switch (c->m_type) {
            case 1:
                r = TestDamageTaken((const C4526C0_CountDef*)c->m_arg, (__w64 unsigned int)ctx, 1) != 0;
                break;
            case 13:
                r = TestMOActiveCounter(0, (const C4526C0_Compare*)c->m_arg, 0);
                break;
            case 2:
                r = Test450ED0((const char*)c->m_arg, (__w64 unsigned int)ctx);
                break;
            case 14:
                r = CompareCount((const C4526C0_Compare*)c->m_arg);
                break;
            case 3:
                r = Find451130((const C4526C0_Pair*)c->m_arg, (__w64 unsigned int)ctx) != 0;
                break;
            case 4:
                r = TestTileWithinAngle((const C4526C0_AngleDef*)c->m_arg, (__w64 unsigned int)ctx) != 0;
                break;
            case 12:
                r = TestTilesRemaining((const C4526C0_CountCmp*)c->m_arg, (__w64 unsigned int)ctx) != 0;
                break;
            case 5:
                r = TestValueCheck((const C4526C0_ValueCmp*)c->m_arg, (__w64 unsigned int)ctx);
                break;
            case 6:
                r = TestVolumeTrigger((const C4526C0_ZoneDef*)c->m_arg, (__w64 unsigned int)ctx) != 0;
                break;
            case 7:
                r = TestConditions((const C4526C0_CondList*)c->m_arg, 0, ctx);
                break;
            case 8:
                r = TestConditions((const C4526C0_CondList*)c->m_arg, 1, ctx);
                break;
            case 9:
                r = TestConditions((const C4526C0_CondList*)c->m_arg, 2, ctx);
                break;
            case 10:
                r = true;
                break;
            case 11:
                r = false;
                break;
            }
            switch (mode) {
            case 0:
                if (!r)
                    return false;
                break;
            case 1:
                if (r)
                    return true;
                break;
            case 2:
                if (r)
                    return false;
                break;
            }
        }
    }
    return true;
}

struct C4526C0_CountCmp { const char* m_name; u8 m_4; u8 m_filter; u8 m_op; u8 m_kind; float m_value; C4526C0_Source* m_source; };
// FUNCTION: PMR 0x00450F90 // PSP: Triggers_Process::TestTilesRemaining(TACScript_T_TilesRemaining*, WGX_TileBase*)
u8 Triggers_Process::TestTilesRemaining(const C4526C0_CountCmp* d, __w64 unsigned int a)
{
    u8 r = 0;
    if (m_enabled) {
        u32 iter = 0;
        float count = 0.0f;
        float v = 0.0f;
        C4526C0_Found* f = m_sink->GetSelectedTACTile(d->m_name, &iter, a);
        while (f) {
            switch (d->m_filter) {
            case 0:
                if (f->m_state != 0 && f->m_state != 3)
                    count += 1.0f;
                break;
            case 1:
                if (f->m_state != 0)
                    count += 1.0f;
                break;
            case 2:
                if (f->m_state != 3)
                    count += 1.0f;
                break;
            }
            f = m_sink->GetSelectedTACTile(d->m_name, &iter, a);
        }
        switch (d->m_kind) {
        case 0:
            v = d->m_value;
            break;
        case 1:
            v = d->m_source->m_value;
            break;
        }
        switch (d->m_op) {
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

struct C4526C0_PairDef0 { const char* m_name; const char* m_name2; u8 m_mode; };
struct C4526C0_PairDef1 { const char* m_name; u8 m_4; u8 m_mode; };
struct C4526C0_Pair { u8 m_kind; u8 pad[3]; union { C4526C0_PairDef0* m_def0; C4526C0_PairDef1* m_def1; }; };
// FUNCTION: PMR 0x00451130
C4526C0_Found* Triggers_Process::Find451130(const C4526C0_Pair* d, __w64 unsigned int a)
{
    if (m_enabled) {
        u32 iter = 0;
        const char* name;
        switch (d->m_kind) {
        case 0:
            name = d->m_def0->m_name;
            break;
        case 1:
            name = d->m_def1->m_name;
            break;
        default:
            name = GetPairName(d, a);
            break;
        }
        C4526C0_Found* f = m_sink->GetSelectedTACTile(name, &iter, a);
        while (f) {
            switch (d->m_kind) {
            case 0: {
                u32 iter2 = 0;
                C4526C0_Found* g = m_sink->GetSelectedTACTile(d->m_def0->m_name2, &iter2, a);
                while (g) {
                    C4526C0_Item* gi = g->m_item;
                    if (gi) {
                        C4526C0_Item* fi = f->m_item;
                        switch (d->m_def0->m_mode) {
                        case 0:
                            if (fi == gi)
                                return g;
                            break;
                        case 1:
                            if (fi && fi != gi)
                                return g;
                            break;
                        default:
                            if (MatchPair(d, a, g))
                                return g;
                            break;
                        }
                    }
                    g = m_sink->GetSelectedTACTile(d->m_def0->m_name2, &iter2, a);
                }
                break;
            }
            case 1:
                switch (d->m_def1->m_mode) {
                case 0:
                    if (!f->m_item)
                        return f;
                    break;
                case 1:
                    if (f->m_item)
                        return f;
                    break;
                }
                break;
            default:
                if (MatchOne(d, a, f))
                    return f;
                break;
            }
            f = m_sink->GetSelectedTACTile(name, &iter, a);
        }
    }
    return 0;
}

// Compares two float values: left = a source (kind 0) or a bound thing value (1), right = a constant (0), a
// source (1) or a bound thing value (2); ops as in CompareCount.
struct C4526C0_Bound { u32 m_0; const char* m_name; u8 pad8[PMR_VIEW_SIZE(0x18, 0x20)]; float m_value; };
struct C4526C0_ValueCmp { C4526C0_Bound* m_left; union { float m_value; C4526C0_Bound* m_right; }; u8 m_lkind; u8 m_op; u8 m_rkind; };
// FUNCTION: PMR 0x004512C0 // PSP: Triggers_Process::TestValueCheck(TACScript_T_ValueCheck*, WGX_TileBase*)
u8 Triggers_Process::TestValueCheck(const C4526C0_ValueCmp* d, __w64 unsigned int a)
{
    u8 r = 0;
    if (m_enabled) {
        float lhs = 0.0f;
        float rhs = 0.0f;
        u32 iter = 0;
        C4526C0_Found* f = 0;
        switch (d->m_lkind) {
        case 0:
            lhs = d->m_left->m_value;
            break;
        case 1:
            if (d->m_left->m_name)
                f = m_sink->GetSelectedTACTile(d->m_left->m_name, &iter, a);
            m_sink->QueryCodeVariable(d->m_left, f, &lhs, 0);
            break;
        }
        switch (d->m_rkind) {
        case 0:
            rhs = d->m_value;
            break;
        case 1:
            rhs = d->m_right->m_value;
            break;
        case 2:
            iter = 0;
            if (d->m_right->m_name)
                f = m_sink->GetSelectedTACTile(d->m_right->m_name, &iter, a);
            m_sink->QueryCodeVariable(d->m_right, f, &rhs, 0);
            break;
        }
        switch (d->m_op) {
        case 0:
            r = lhs > rhs;
            break;
        case 1:
            r = lhs < rhs;
            break;
        case 2:
            r = lhs == rhs;
            break;
        case 3:
            r = lhs >= rhs;
            break;
        case 4:
            r = lhs <= rhs;
            break;
        case 5:
            r = lhs != rhs;
            break;
        case 7:
            r = (u8)lhs;
            break;
        case 8:
            r = lhs == 0.0f;
            break;
        }
    }
    return r;
}

// FUNCTION: PMR 0x00450650
bool Triggers_Process::CommitVars()
{
    u32 i;
    for (i = 0; i < Msgs()->m_things.Count(); i++)
        Msgs()->m_things.Get(i)->m_vars.Commit();
    for (i = 0; i < Msgs()->m_contacts.Count(); i++)
        Msgs()->m_contacts.Get(i)->m_vars.Commit();
    for (i = 0; i < Msgs()->m_28.Count(); i++)
        Msgs()->m_28.Get(i)->m_vars.Commit();
    for (i = 0; i < Msgs()->m_38.Count(); i++)
        Msgs()->m_38.Get(i)->m_vars.Commit();
    for (i = 0; i < Msgs()->m_48.Count(); i++)
        Msgs()->m_48.Get(i)->m_vars.Commit();
    for (i = 0; i < Msgs()->m_40.Count(); i++)
        Msgs()->m_40.Get(i)->m_vars.Commit();
    for (i = 0; i < Msgs()->m_50.Count(); i++)
        Msgs()->m_50.Get(i)->m_vars.Commit();
    for (i = 0; i < Msgs()->m_58.Count(); i++)
        Msgs()->m_58.Get(i)->m_vars.Commit();
    for (i = 0; i < Msgs()->m_active.Count(); i++) {
        C4526C0_Msg* m = Msgs()->m_active.Get(i);
        m->m_links->m_vars.Commit();
        m->m_done->m_vars.Commit();
        for (u32 k = 0; k < m->m_links->m_vars.m_count; k++)
            for (u32 j = 0; j < m->m_links->m_count; j++)
                m->m_links->m_links[j].m_msg->m_vars.Commit();
    }
    return true;
}

// FUNCTION: PMR 0x00450970
bool Triggers_Process::RestoreVars()
{
    m_sink->Reset();
    u32 i;
    for (i = 0; i < Msgs()->m_things.Count(); i++)
        Msgs()->m_things.Get(i)->Reset();
    for (i = 0; i < Msgs()->m_contacts.Count(); i++)
        Msgs()->m_contacts.Get(i)->Reset();
    for (i = 0; i < Msgs()->m_28.Count(); i++)
        Msgs()->m_28.Get(i)->Reset();
    for (i = 0; i < Msgs()->m_38.Count(); i++)
        Msgs()->m_38.Get(i)->Reset();
    for (i = 0; i < Msgs()->m_48.Count(); i++)
        Msgs()->m_48.Get(i)->Reset();
    for (i = 0; i < Msgs()->m_40.Count(); i++)
        Msgs()->m_40.Get(i)->Reset();
    for (i = 0; i < Msgs()->m_50.Count(); i++)
        Msgs()->m_50.Get(i)->Reset();
    for (i = 0; i < Msgs()->m_58.Count(); i++)
        Msgs()->m_58.Get(i)->Reset();
    for (i = 0; i < Msgs()->m_active.Count(); i++) {
        C4526C0_Msg* m = Msgs()->m_active.Get(i);
        m->m_ownVars.Restore();
        m->m_links->m_vars.Restore();
        m->m_done->m_vars.Restore();
        for (u32 j = 0; j < m->m_links->m_count; j++)
            m->m_links->m_links[j].m_msg->Reset();
    }
    return true;
}

struct C4526C0_AngleDef { const char* m_name1; const char* m_name2; u8 m_los; u8 m_cone; u8 pada[2]; float m_min, m_max, m_angle, m_tol; };
// FUNCTION: PMR 0x00451E40 // PSP: Triggers_Process::TestTileWithinAngle(TACScript_T_TileWithinAngle*, WGX_TileBase*)
C4526C0_Found* Triggers_Process::TestTileWithinAngle(const C4526C0_AngleDef* d, __w64 unsigned int a)
{
    C4526C0_Found* f;
    if (m_enabled) {
        u32 it1 = 0;
        u32 it2 = 0;
        for (f = m_sink->GetSelectedTACTile(d->m_name1, &it1, a); f; f = m_sink->GetSelectedTACTile(d->m_name1, &it1, a)) {
            C4526C0_Item* fi = f->m_item;
            if (!fi)
                continue;
            it2 = 0;
            for (C4526C0_Found* g = m_sink->GetSelectedTACTile(d->m_name2, &it2, a); g; g = m_sink->GetSelectedTACTile(d->m_name2, &it2, a)) {
                C4526C0_Item* gi = g->m_item;
                if (!gi)
                    continue;
                Vector diff;
                diff.Sub((Vector&)gi->GetMatrix()->m[3], (Vector&)fi->GetMatrix()->m[3]);
                float dist = diff.MagnitudeSquared();
                if (dist < d->m_min * d->m_min || dist > d->m_max * d->m_max)
                    continue;
                if ((d->m_tol != 0.0f || d->m_angle != 0.0f) && d->m_tol != 180.0f) {
                    if (d->m_cone) {
                        float c = d->m_angle * 0.017453292f;
                        Vector dir;
                        dir = diff;
                        dir.Normalize();
                        if (DotW((Vector&)fi->GetMatrix()->m[2], dir) < (c = (float)cos(c)))
                            continue;
                    } else {
                        float target = d->m_angle;
                        float delta = SafeAcos(DotW((Vector&)fi->GetMatrix()->m[3], (Vector&)gi->GetMatrix()->m[3]));
                        while (target > 180.0f)
                            target -= 360.0f;
                        while (target < -180.0f)
                            target += 360.0f;
                        delta -= target;
                        while (delta > 180.0f)
                            delta -= 360.0f;
                        while (delta < -180.0f)
                            delta += 360.0f;
                        if (delta > d->m_tol || delta < -d->m_tol)
                            continue;
                    }
                }
                if (!d->m_los || !m_world || !m_world->m_pCollisions)
                    goto found;
                float frac = 1.0f;
                u32 mask = m_world->GetDOMMaskDefault(1);
                Collisions_Process* col = m_world->m_pCollisions;
                if (!col->RayHitsTerrainAndObjects(mask, (Vector*)fi->GetMatrix()->m[3], &diff, &frac, 0, 0, 0))
                    goto found;
            }
        }
    }
    return 0;
found:
    return f;
}

#if !defined(_MSC_VER)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(__builtin_offsetof(Triggers_Process, m_enabled) == PMR_TRIGGERS_ACTIVE
              && __builtin_offsetof(Triggers_Process, m_world) == PMR_TRIGGERS_THINGMGR
              && __builtin_offsetof(Triggers_Process, m_sink) == PMR_TRIGGERS_ACTMGR
              && __builtin_offsetof(Triggers_Process, m_disabled) == PMR_TRIGGERS_PAUSED
              && __builtin_offsetof(Triggers_Process, m_msgs) == PMR_TRIGGERS_OBJECTIVES
              && __builtin_offsetof(Triggers_Process, m_40) == PMR_TRIGGERS_TARGETS + sizeof(void*), "Triggers_Process view (pmr/ViewSize.h)");
#pragma clang diagnostic pop
#endif
