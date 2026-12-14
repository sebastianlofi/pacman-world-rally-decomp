#include "pmr/types.h"
#include "pmr/InterfaceManager_Process.h"

struct C458F60_Action { u8 pad[sizeof(void*) == 8 ? 0x38 : 0x24]; };
struct R3ActionArray { C458F60_Action* p; };
struct R3Cond { u8 m_type; u8 pad[3]; C454370_Test* m_arg; };
struct C4577E0_Rule
{
    u32 m_type;
    void* m_trigger;
    u8 pad8[4];
    u32 m_condCount;
    R3Cond* m_conds;
    u32 m_actionCount;
    R3ActionArray m_actions;
    R3ActionArray Actions() const { return m_actions; }
};

static inline u8 TestOn(InterfaceManager_Process* m, const C454370_Test* t, InterfaceData* s) { return m->TestCond(t, s); }

// FUNCTION: PMR 0x00459FD0 // PSP: InterfaceManager_Process::PlayEvent(InterfaceData*, InterfaceObject*, Script_Interface_Triggers*, unsigned short)
int InterfaceManager_Process::PlayEvent(InterfaceData* s, InterfaceObject* part, C4577E0_Rule* r, u16 b)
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
            ButtonAction(s, part, (__w64 unsigned int)r, &r->Actions().p[i], b);
    }
    return 1;
}

#if !defined(_MSC_VER)
#include <stddef.h>
#include "pmr/PackRecords_Script.h"
static_assert(sizeof(C458F60_Action) == sizeof(Script_Interface_Action), "Script_Interface_Action");
static_assert(sizeof(R3Cond) == sizeof(Script_Interface_Condition) && offsetof(R3Cond, m_arg) == offsetof(Script_Interface_Condition, m_arg), "Script_Interface_Condition");
static_assert(offsetof(C4577E0_Rule, m_trigger) == offsetof(Script_Interface_Triggers, m_trigger), "Script_Interface_Triggers::m_trigger");
static_assert(offsetof(C4577E0_Rule, m_condCount) == offsetof(Script_Interface_Triggers, m_conditionCount), "Script_Interface_Triggers::m_conditionCount");
static_assert(offsetof(C4577E0_Rule, m_conds) == offsetof(Script_Interface_Triggers, m_conditions), "Script_Interface_Triggers::m_conditions");
static_assert(offsetof(C4577E0_Rule, m_actionCount) == offsetof(Script_Interface_Triggers, m_actionCount), "Script_Interface_Triggers::m_actionCount");
static_assert(offsetof(C4577E0_Rule, m_actions) == offsetof(Script_Interface_Triggers, m_actions), "Script_Interface_Triggers::m_actions");
static_assert(sizeof(C4577E0_Rule) == sizeof(Script_Interface_Triggers), "Script_Interface_Triggers");
#endif
