#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include <string.h>
#include "pmr/GameSettings_Process.h"
#include "pmr/InterfaceManager_Process.h"

typedef InterfaceData C454370_Slot;
struct C454370_VarDef { const char* m_name; u8 m_type; u8 m_hasMinVar;
 u8 m_hasMaxVar; u8 m_wrap; int m_8; void* m_c; int m_min; int m_minVar; int m_max; int m_maxVar; u8 m_20; u8 pad21[3]; };
struct C454370_VarTable { u32 m_count; C454370_VarDef* m_defs; };   // Script_Variable_ARRAY
struct C454370_Rule;
struct C454370_Script { u8 m_notify; u8 pad1; u16 m_kind; C454370_VarTable* m_vars; u32 m_ruleCount; C454370_Rule* m_rules; u32 m_priority; };   // Script_Interface
struct C457360_Src2 { u8 pad[sizeof(void*) == 8 ? 0x60 : 0x34]; u32 m_owner; };
struct C457360_Src { u8 pad[PMR_PLAYER_THING]; C457360_Src2* m_44; };
struct C457360_Pair { u8 m_aVar, m_bVar; u8 pad[2]; u32 m_a, m_b; };   // Script_CodeArgs
struct C457360_SoundDef { u32 m_id; C457360_Pair* m_args;   // Script_CodeQuery
    struct ArgsRef { C457360_Pair* p; }; ArgsRef ArgsP() { ArgsRef r; r.p = m_args; return r; } };
struct C4567D0_Item { int m_id; u8 pad4[sizeof(void*) == 8 ? 0x2C : 0x1C]; float m_value; };
struct C4567D0_List { u32 m_count; C4567D0_Item** m_items; };
struct C4567D0_Sub { u8 pad[sizeof(void*) == 8 ? 0x30 : 0x18]; C4567D0_List* m_list; };
struct C4567D0_World { u8 pad[sizeof(void*) == 8 ? 0x40 : 0x2C]; C4567D0_Sub* m_2c; };
struct C4567D0_Link { u8 m_0; u8 m_part; u8 m_2; u8 m_var; };

// FUNCTION: PMR 0x004567D0 // PSP: InterfaceManager_Process::SetInterfaceVariable(InterfaceData*, unsigned int, int) // STANDIN: case 1 identical arms (owner, aVar on value, bVar index local), struct-returning args accessor, reads through d->m_c
void InterfaceManager_Process::SetInterfaceVariable(C454370_Slot* s, u32 var, int value)
{
    if (var < 42 && var < s->m_script2->m_vars->m_count) {
        int before = s->m_vars[var];
        s->m_vars[var] = value;
        ClampVariable(s, var);
        if (s) {
            C454370_VarDef* d = &s->m_script2->m_vars->m_defs[var];
            switch (d->m_type) {
            case 9: {
                const C4567D0_Link* l = (const C4567D0_Link*)d->m_c;
                if (l->m_part < s->m_used) {
                    C454370_Slot* o = &m_slots[s->m_parts[l->m_part].m_child];
                    if (o && !o->m_95)
                        SetInterfaceVariable(o, l->m_var, value);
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
                C457360_SoundDef* sd = (C457360_SoundDef*)d->m_c;
                u32 owner; C457360_Src* m8;
                owner = 0;
                if (value && d->m_wrap) m8 = s->m_8; else m8 = s->m_8;
                if (m8 && m8->m_44)
                    owner = m8->m_44->m_owner;
                u32 x = sd->ArgsP().p->m_a;
                u32 y = sd->m_args->m_b;
                if (sd->m_args->m_aVar) {
                    if (value) x = s->m_vars[((C457360_SoundDef*)d->m_c)->m_args->m_a];
                    else x = s->m_vars[((C457360_SoundDef*)d->m_c)->m_args->m_a];
                }
                if (((C457360_SoundDef*)d->m_c)->m_args->m_bVar) {
                    u32 b = ((C457360_SoundDef*)d->m_c)->m_args->m_b;
                    if (s && ((C457360_SoundDef*)d->m_c)->m_args->m_aVar) y = s->m_vars[b];
                    else y = s->m_vars[b];
                }
                if (GameSettings())
                    GameSettings()->SetCodeVariable(sd->m_id, x, s->m_vars[var], owner, y, 0);
                break;
            }
            }
        }
        UpdateVariables(s, (u8)0, (C455360_Ctx*)0, (u8)0);
        if (s->m_script2->m_notify) {
            int cur = s->m_vars[var];
            if (cur != before)
                OnVarChanged(s, var, before, cur);   // CheckValueChangedTriggers
        }
    }
}

#if !defined(_MSC_VER)
#include <stddef.h>
#include "pmr/PackRecords_Script.h"
#include "pmr/PackRecords_Course.h"
#include "pmr/Player.h"
#include "pmr/Thing_Base.h"
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(sizeof(C454370_VarDef) == sizeof(Script_Variable) && offsetof(C454370_VarDef, m_type) == offsetof(Script_Variable, m_kind)
              && offsetof(C454370_VarDef, m_wrap) == offsetof(Script_Variable, m_wrap) && offsetof(C454370_VarDef, m_8) == offsetof(Script_Variable, m_default)
              && offsetof(C454370_VarDef, m_c) == offsetof(Script_Variable, m_payload), "Script_Variable");
static_assert(offsetof(C454370_VarTable, m_defs) == offsetof(Script_Variable_ARRAY, m_variables), "Script_Variable_ARRAY");
static_assert(offsetof(C454370_Script, m_vars) == offsetof(Script_Interface, m_variables), "Script_Interface");
static_assert(sizeof(C457360_Pair) == sizeof(Script_CodeArgs) && offsetof(C457360_Pair, m_a) == offsetof(Script_CodeArgs, m_a)
              && offsetof(C457360_Pair, m_b) == offsetof(Script_CodeArgs, m_b), "Script_CodeArgs");
static_assert(offsetof(C457360_SoundDef, m_args) == offsetof(Script_CodeQuery, m_args), "Script_CodeQuery");
static_assert(sizeof(WGX_TileBase) == PMR_SIZEOF_WGX_TileBase && offsetof(WGX_Tile_BW_Car, m_script) == PMR_BWCAR(0x40)
              && offsetof(WGX_Tile_BW_Car, m_44) == PMR_BWCAR(0x44) && offsetof(WGX_Tile_BW_Car, m_78) == PMR_BWCAR(0x78),
              "WGX tiles (pmr/ViewSize.h PMR_TILE)");
static_assert(offsetof(C457360_Src, m_44) == offsetof(Player_Base, m_thing) && offsetof(C457360_Src2, m_owner) == offsetof(Thing_Base, m_team), "Player_Base / Thing_Base");
static_assert(offsetof(C4567D0_Sub, m_list) == offsetof(WorldData, m_tac) && offsetof(C4567D0_List, m_items) == offsetof(TACScript_Root, m_variables)
              && offsetof(C4567D0_Item, m_value) == offsetof(TACScript_Variable, m_value), "WorldData / TACScript_Root / TACScript_Variable");
static_assert(sizeof(void*) != 8 || offsetof(C4567D0_World, m_2c) == 0x40, "World_Process m_2c");
#pragma clang diagnostic pop
#endif
