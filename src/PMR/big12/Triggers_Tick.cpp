#include "pmr/types.h"
#include "pmr/ViewSize.h"

extern "C" int RandomAdd_s32(int lo, int hi);
extern "C" float RandomAdd(float lo, float hi);

// Script variable (kinds 0/2 = random int, 1 = random float, 3 = bound source, 4 = copy).
struct TrigBind { u32 m_0; void* m_source; };
struct TrigVar
{
    u8 pad[PMR_VIEW_SIZE(8, 0x10)];
    u8 m_kind;
    u8 pad9[3];
    union { TrigBind* m_bind; float* m_src; };
    float m_lo;
    float m_hi;
    u8 pad18[8];
    float m_value;
};
struct TrigNode
{
    u8 pad[0xA];
    u8 m_parentCount;
    u8 padb;
    TrigNode* m_parents[31];
    u8 pad88[PMR_VIEW_SIZE(8, 0x10)];
    u32 m_childCount;
    TrigNode** m_children;
};
struct TrigMsg
{
    u32 m_state;
    u8 pad4[PMR_VIEW_SIZE(8, 0xC)];
    const char* m_name;
    u8 m_10[PMR_VIEW_SIZE(8, 0x10)];
    u8 m_18[PMR_VIEW_SIZE(4, 0x10)];
};
#if defined(_MSC_VER)
struct TrigList { u32 m_count; TrigMsg** m_items; };
#else
struct TrigItems32 { u32 v; operator TrigMsg**() const { return (TrigMsg**)(unsigned long long)v; } };
struct TrigList { u32 m_count; TrigItems32 m_items; };
#endif
struct TrigFlag { u8 m_on; };
struct TrigTables
{
    u32 m_varCount;
    TrigVar** m_vars;
    u32 m_nodeCount;
    TrigNode** m_nodes;
    u8 pad10[8];
    TrigList m_objects;
    u8 pad20[8];
    TrigList m_startup;
    u8 pad30[8];
    TrigList m_named;
    TrigList m_kartsB;
    TrigList m_kartsA;
    TrigList m_flags;
    TrigList m_items2;
};
#if defined(_MSC_VER)
typedef u32 TrigTile;
typedef u32 TrigQueryFlags;
#else
typedef void* TrigTile;
typedef bool TrigQueryFlags;
#endif
class ActionManager_Process
{
public:
    void SetPaused(TrigFlag v);
    bool AddActions(void* data, void* ctx);
    TrigTile GetSelectedTACTile(void* source, int* iter, void* filter);
    void QueryCodeVariable(TrigBind* b, TrigTile v, float* value, TrigQueryFlags flags);
};
struct TrigScript { u8 pad[PMR_VIEW_SIZE(0x18, 0x30)]; TrigTables* m_tables; };      // WorldData::m_tac
struct TrigLevel { u8 pad[PMR_VIEW_SIZE(0x2C, 0x40)]; TrigScript* m_script; };       // World_Process::m_world
class ProcessManager { public: void SaveAllProcesses(); };

class Triggers_Process
{
public:
#if !defined(_MSC_VER)
    virtual ~Triggers_Process();
    virtual void ProcessAdded(ProcessManager* mgr, class Process_Base* p);
#endif
    virtual void Heartbeat(ProcessManager* mgr);
    void Variables_Update();
    void MissionObjectives_Update();
    void MissionTarget_Update();
    bool TestConditions(void* filter, u32 a, void* ctx);
    bool Test450ED0(const char* name, __w64 unsigned int a);
    bool TestValueCheck(const char* name, __w64 unsigned int a);
    void* Find451130(const char* name, __w64 unsigned int a);
    void* TestTileWithinAngle(const char* name, __w64 unsigned int a);
    void* TestVolumeTrigger(const char* name, __w64 unsigned int a);
    void* TestDamageTaken(const char* name, __w64 unsigned int a, TrigQueryFlags b);

    void UpdateObject(TrigMsg* m)
    {
        const char* name = m->m_name;
        if (m->m_state != 2) {
            void* obj = TestDamageTaken(name, 0, 0);
            if (obj && TestConditions(m->m_10, 0, obj)) {
                if (m->m_state == 1)
                    m->m_state = m_sink->AddActions(m->m_18, obj) ? 0 : 2;
            } else {
                m->m_state = 1;
            }
        }
    }
    void UpdateStartup(TrigMsg* m)
    {
        const char* name = m->m_name;
        if (m->m_state != 2) {
            if (m_enabled && m->m_name[0] == 0) {
                if (TestConditions(m->m_10, 0, 0))
                    m_sink->AddActions(m->m_18, 0);
            }
            m->m_state = 2;
        }
    }
    void UpdateNamed(TrigMsg* m)
    {
        const char* name = m->m_name;
        if (m->m_state != 2) {
            if (Test450ED0(name, 0) && TestConditions(m->m_10, 0, 0)) {
                if (m->m_state == 1)
                    m->m_state = m_sink->AddActions(m->m_18, 0) ? 0 : 2;
            } else {
                m->m_state = 1;
            }
        }
    }
    void UpdateFlag(TrigMsg* m)
    {
        const char* name = m->m_name;
        if (m->m_state != 2) {
            if (TestValueCheck(name, 0) && TestConditions(m->m_10, 0, 0)) {
                if (m->m_state == 1)
                    m->m_state = m_sink->AddActions(m->m_18, 0) ? 0 : 2;
            } else {
                m->m_state = 1;
            }
        }
    }
    void UpdateKartA(TrigMsg* m)
    {
        const char* name = m->m_name;
        if (m->m_state != 2) {
            void* obj = Find451130(name, 0);
            if (obj && TestConditions(m->m_10, 0, obj)) {
                if (m->m_state == 1)
                    m->m_state = m_sink->AddActions(m->m_18, obj) ? 0 : 2;
            } else {
                m->m_state = 1;
            }
        }
    }
    void UpdateKartB(TrigMsg* m)
    {
        const char* name = m->m_name;
        if (m->m_state != 2) {
            void* obj = TestTileWithinAngle(name, 0);
            if (obj && TestConditions(m->m_10, 0, obj)) {
                if (m->m_state == 1)
                    m->m_state = m_sink->AddActions(m->m_18, obj) ? 0 : 2;
            } else {
                m->m_state = 1;
            }
        }
    }
    void UpdateItem(TrigMsg* m)
    {
        const char* name = m->m_name;
        if (m->m_state != 2) {
            void* obj = TestVolumeTrigger(name, 0);
            if (obj && TestConditions(m->m_10, 0, obj)) {
                if (m->m_state == 1)
                    m->m_state = m_sink->AddActions(m->m_18, obj) ? 0 : 2;
            } else {
                m->m_state = 1;
            }
        }
    }

    u8 pad4[PMR_TRIGGERS_ACTIVE - sizeof(void*)];
    u8 m_enabled;
    u8 pad19[PMR_TRIGGERS_MGR - PMR_TRIGGERS_ACTIVE - 1];
    ProcessManager* m_owner;
    void* pad24;
    TrigLevel* m_level;
    ActionManager_Process* m_sink;
    void* pad30;
    u8 m_paused;
    u8 pad35;
    u8 m_started;
    u8 pad37;
    TrigTables* m_tables;
};

// FUNCTION: PMR 0x004532D0 // PSP: Triggers_Process::Heartbeat(ProcessManager*)
void Triggers_Process::Heartbeat(ProcessManager* /*mgr*/)
{
    if (!m_enabled) {
        if (m_level && m_level->m_script && (m_tables = m_level->m_script->m_tables) != 0) {
            for (u32 i = 0; i < m_tables->m_varCount; i++) {
                TrigVar* v = m_tables->m_vars[i];
                switch (v->m_kind) {
                case 0: {
                    int r = RandomAdd_s32((int)v->m_lo, (int)v->m_hi);
                    v->m_value = (float)r;
                    break;
                }
                case 1:
                    v->m_value = RandomAdd(v->m_lo, v->m_hi);
                    break;
                case 2: {
                    int r = RandomAdd_s32((int)v->m_lo, (int)v->m_hi);
                    v->m_value = (float)r;
                    break;
                }
                case 3: {
                    TrigBind* b = v->m_bind;
                    TrigTile value = 0;
                    int iter = 0;
                    if (b->m_source)
                        value = m_sink->GetSelectedTACTile(b->m_source, &iter, 0);
                    m_sink->QueryCodeVariable(b, value, &v->m_value, 0);
                    break;
                }
                case 4:
                    v->m_value = *v->m_src;
                    break;
                }
            }
            if (m_sink)
                m_enabled = 1;
            for (u32 i = 0; i < m_tables->m_nodeCount; i++) {
                TrigNode* n = m_tables->m_nodes[i];
                for (u32 j = 0; j < m_tables->m_nodeCount; j++) {
                    TrigNode* p = m_tables->m_nodes[j];
                    for (u32 k = 0; k < p->m_childCount; k++) {
                        if (p->m_children[k] == n && n->m_parentCount < 31) {
                            n->m_parents[n->m_parentCount] = p;
                            n->m_parentCount++;
                        }
                    }
                }
            }
            TrigFlag paused;
            paused.m_on = m_paused;
            if (m_enabled && m_tables)
                m_sink->SetPaused(paused);
        }
        if (!m_enabled)
            return;
    }
    Variables_Update();
    if (!m_paused) {
        for (u32 i = 0; i < m_tables->m_objects.m_count; i++)
            UpdateObject(m_tables->m_objects.m_items[i]);
        for (u32 i = 0; i < m_tables->m_startup.m_count; i++)
            UpdateStartup(m_tables->m_startup.m_items[i]);
        for (u32 i = 0; i < m_tables->m_named.m_count; i++)
            UpdateNamed(m_tables->m_named.m_items[i]);
        for (u32 i = 0; i < m_tables->m_kartsA.m_count; i++)
            UpdateKartA(m_tables->m_kartsA.m_items[i]);
        for (u32 i = 0; i < m_tables->m_kartsB.m_count; i++)
            UpdateKartB(m_tables->m_kartsB.m_items[i]);
        for (u32 i = 0; i < m_tables->m_flags.m_count; i++)
            UpdateFlag(m_tables->m_flags.m_items[i]);
        for (u32 i = 0; i < m_tables->m_items2.m_count; i++)
            UpdateItem(m_tables->m_items2.m_items[i]);
    }
    MissionObjectives_Update();
    MissionTarget_Update();
    if (m_owner && !m_started) {
        m_owner->SaveAllProcesses();
        m_started = 1;
    }
}

#if !defined(_MSC_VER)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(__builtin_offsetof(Triggers_Process, m_enabled) == PMR_TRIGGERS_ACTIVE
              && __builtin_offsetof(Triggers_Process, m_owner) == PMR_TRIGGERS_MGR
              && __builtin_offsetof(Triggers_Process, m_level) == PMR_TRIGGERS_WORLD
              && __builtin_offsetof(Triggers_Process, m_sink) == PMR_TRIGGERS_ACTMGR
              && __builtin_offsetof(Triggers_Process, m_paused) == PMR_TRIGGERS_PAUSED
              && __builtin_offsetof(Triggers_Process, m_tables) == PMR_TRIGGERS_OBJECTIVES, "Triggers_Process view (pmr/ViewSize.h)");
static_assert(__builtin_offsetof(TrigTables, m_nodes) == 0x18 && __builtin_offsetof(TrigTables, m_objects) == 0x28 &&
              __builtin_offsetof(TrigTables, m_items2) == 0x68 && __builtin_offsetof(TrigVar, m_kind) == 0x10 &&
              __builtin_offsetof(TrigVar, m_bind) == 0x18 && __builtin_offsetof(TrigVar, m_value) == 0x30 &&
              __builtin_offsetof(TrigNode, m_parents) == 0x10 && __builtin_offsetof(TrigNode, m_childCount) == 0x118 &&
              __builtin_offsetof(TrigNode, m_children) == 0x120 && __builtin_offsetof(TrigMsg, m_name) == 0x10 &&
              __builtin_offsetof(TrigMsg, m_18) == 0x28, "the level script views (pmr/PackRecords_Course.h)");
#pragma clang diagnostic pop
#endif
