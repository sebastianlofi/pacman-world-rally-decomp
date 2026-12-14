#include "pmr/types.h"
#include "pmr/GameSettings_Process.h"
#include "pmr/ViewSize.h"

struct SlotOwner { u8 pad[PMR_PLAYER_THING]; __w64 unsigned int m_44; };

struct VarRef { u8 m_indirect; u8 pad[3]; int m_index; };
struct QueryArgs { u8 m_aIsVar; u8 m_bIsVar; u8 pad[2]; int m_a; int m_b; };
struct QueryRef { int m_code; QueryArgs* m_args; };
struct VarCompare { u8 m_var; u8 m_op; u8 m_isVar; u8 pad; int m_value; };
struct Term { u8 m_type; u8 pad[3]; void* m_data; int m_value; };
struct Condition { u8 m_type; u8 m_needsRules; u8 pad[2]; u32 m_count; Term* m_terms; };
struct Script_Elements { const char* m_name; u32 m_4; Condition* m_cond; };

#include "pmr/InterfaceManager_Process.h"

// FUNCTION: PMR 0x00455CE0 // PSP: InterfaceManager_Process::CheckConditions(InterfaceData*, InterfaceObject*)
void InterfaceManager_Process::CheckConditions(InterfaceData* s, InterfaceObject* p)
{
    if (!p || !p->m_228)
        return;
    Condition* c = p->m_def->m_cond;
    if (!c)
        return;
    if (p->m_parent && p->m_parent->m_on) {
        p->m_on = 1;
        return;
    }
    if (c->m_needsRules && GameSettings() && GameSettings()->GetCodeVariable(0x7E8, 0, 0, 0, 0)) {
        p->m_on = 1;
        return;
    }
    if (m_frozen) {
        p->m_on = 0;
        return;
    }
    c = p->m_def->m_cond;
    char prev = p->m_on;
    u8 type = c->m_type;
    bool invert;
    if (type == 1 || type == 2)
        invert = true;
    else
        invert = false;
    bool all, result;
    if (type == 0 || type == 1)
        all = true;
    else
        all = false;
    if (all)
        result = true;
    else
        result = false;
    for (u32 i = 0; i < c->m_count; i++) {
        bool ok = true;
        switch (c->m_terms[i].m_type) {
        case 1: {
            VarRef* r = (VarRef*)c->m_terms[i].m_data;
            if (r->m_indirect) {
                if (s->m_vars[s->m_vars[r->m_index]] != c->m_terms[i].m_value)
                    ok = false;
            } else {
                if (s->m_vars[r->m_index] != c->m_terms[i].m_value)
                    ok = false;
            }
            break;
        }
        case 2: {
            QueryRef* q = (QueryRef*)c->m_terms[i].m_data;
            QueryArgs* a = q->m_args;
            int va, vb;
            if (a->m_aIsVar)
                va = s->m_vars[a->m_a];
            else
                va = a->m_a;
            if (a->m_bIsVar)
                vb = s->m_vars[a->m_b];
            else
                vb = a->m_b;
            if (GameSettings()) {
                if (GameSettings()->GetCodeVariable(q->m_code, va, 0, vb, 0) != c->m_terms[i].m_value)
                    ok = false;
            }
            break;
        }
        case 3:
        case 4:
            ok = false;
            break;
        case 5:
            if (((SlotOwner*)s->m_player) && ((SlotOwner*)s->m_player)->m_44)
                ok = false;
            break;
        case 6: {
            VarCompare* k = (VarCompare*)c->m_terms[i].m_data;
            int* vars = s->m_vars;
            int v = k->m_value;
            if (k->m_isVar)
                v = s->m_vars[v];
            switch (k->m_op) {
            case 2: if (vars[k->m_var] != v) ok = false; break;
            case 0: if (vars[k->m_var] <= v) ok = false; break;
            case 1: if (vars[k->m_var] >= v) ok = false; break;
            case 3: if (vars[k->m_var] < v) ok = false; break;
            case 4: if (vars[k->m_var] > v) ok = false; break;
            case 5: if (vars[k->m_var] == v) ok = false; break;
            case 7: if (vars[k->m_var] == 0) ok = false; break;
            case 8: if (vars[k->m_var] != 0) ok = false; break;
            }
            break;
        }
        }
        if (all) {
            if (!ok) {
                result = false;
                break;
            }
        } else if (ok) {
            result = true;
            break;
        }
    }
    if (p->m_type == 6) {
        InterfaceData* child = &m_slots[p->m_child];
        if (result) {
            if (invert) {
                if (child->m_state == 1) {
                    SetLoadState(child, 0);
                off:
                    UpdateVariables(s, (u32)0, (__w64 unsigned int)0, (u32)0);
                    for (u32 j = 0; j < child->m_count; j++)
                        CheckConditions(child, &child->m_parts[j]);
                }
            } else if (child->m_state != 1) {
                SetLoadState(child, 1);
            }
        } else if (invert) {
            if (child->m_state != 1)
                SetLoadState(child, 1);
        } else if (child->m_state == 1) {
            SetLoadState(child, 0);
            goto off;
        }
    }
    if (result)
        p->m_on = !invert;
    else
        p->m_on = invert;
    if (prev != p->m_on) {
        p->Reset();
        p->m_changed = 1;
        if (p->m_type == 6) {
            InterfaceData* child = &m_slots[p->m_child];
            child->m_180 = 1;
            if (!p->m_on)
                child->m_95 = 0;
        }
    }
}
