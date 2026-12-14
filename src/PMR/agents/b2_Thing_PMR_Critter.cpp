#include "pmr/types.h"

#define PMR_V1(n) virtual void n();
#define PMR_V4(n) PMR_V1(n##0) PMR_V1(n##1) PMR_V1(n##2) PMR_V1(n##3)
#define PMR_V16(n) PMR_V4(n##0) PMR_V4(n##1) PMR_V4(n##2) PMR_V4(n##3)

#if defined(_MSC_VER)
struct ThingType { u8 pad0[0x10]; u32 m_typeHash; };

enum CRITTER_ACTION_DAMAGE_TARGET_PMR_KARTEFFECT { KARTEFFECT_NONE };

class Thing_Base
{
public:
    PMR_V16(a) PMR_V4(b0) PMR_V4(b1) PMR_V4(b2) PMR_V1(c0) PMR_V1(c1)
    virtual int GetHitPoints();
    virtual void SetHitPoints(int hitPoints, Thing_Base* from);
    u8 pad4[0xC];
    ThingType* m_type;
};
class Thing_PMR_Kart : public Thing_Base
{
public:
    PMR_V16(d) PMR_V16(e) PMR_V16(f) PMR_V1(g0) PMR_V1(g1)
    virtual void SetKartEffect(Thing_Base* from, CRITTER_ACTION_DAMAGE_TARGET_PMR_KARTEFFECT effect, void* data);
};

struct CritterKartEffect { CRITTER_ACTION_DAMAGE_TARGET_PMR_KARTEFFECT m_effect; void* m_data; };
struct Script_Cr_Action_DamageTarget
{
    int m_damage;
    int m_kartEffect;
    CritterKartEffect* m_effect;
};
struct Script_Cr_Action
{
    int m_type;
    u8 pad4[4];
    Script_Cr_Action_DamageTarget* m_damageTarget;
};

class Thing_PMR_Critter : public Thing_Base
{
public:
    virtual bool ExecuteAction_Internal(Script_Cr_Action* action);
    u8 m_14[0x178 - 0x14];
    Thing_Base* m_target;
};

class Script_Event;
class Thing_EventSequence_Game : public Thing_Base
{
public:
    virtual void HandleEvent(Script_Event* event, float time);
};

#else
#include "pmr/ThingManager_Process.h"
#include "PMR/agents/d3v_things.h"
struct Script_Cr_Action { u32 m_op; u8 m_arg; u8 m_5[3]; void* m_data; };
struct Script_Cr_Damage { s32 m_damage; u32 m_react; void* m_status; };
struct CritterKartEffect { u32 m_effect; void* m_data; };
#endif

// FUNCTION: PMR 0x0041E8D0
void Thing_EventSequence_Game::HandleEvent(Script_Event* event, float time)
{
}

// FUNCTION: PMR 0x0041E980 // STANDIN: emitted through a dead if (0) reference in ExecuteAction_Internal
static float Clamp_f32(float v, float lo, float hi)
{
    if (v >= hi)
        return hi;
    if (v <= lo)
        return lo;
    return v;
}

// FUNCTION: PMR 0x0041E9B0 // STANDIN: emitted through a dead if (0) reference in ExecuteAction_Internal; name unknown
static s8 Clamp_s8(s8 v, s8 lo, s8 hi)
{
    if (v >= hi)
        return hi;
    if (v <= lo)
        return lo;
    return v;
}

// FUNCTION: PMR 0x0041E8E0
bool Thing_PMR_Critter::ExecuteAction_Internal(Script_Cr_Action* action)
{
#if defined(_MSC_VER)
    bool result = false;
    if (action->m_type == 0x12)
    {
        Thing_Base* target = m_target;
        if (target)
        {
            Script_Cr_Action_DamageTarget* damage = action->m_damageTarget;
            target->SetHitPoints(target->GetHitPoints() - damage->m_damage, this);
            switch (damage->m_kartEffect)
            {
            case 1:
                if (target->m_type->m_typeHash == 0x18721B16)
                    static_cast<Thing_PMR_Kart*>(target)->SetKartEffect(this, damage->m_effect->m_effect, damage->m_effect->m_data);
                break;
            }
            if (0)
                Clamp_f32(0.0f, 0.0f, 0.0f);
            if (0)
                Clamp_s8(0, 0, 0);
            result = true;
        }
    }
#else
    bool result = false;
    if (action->m_op == 0x12)
    {
        Thing_Base* target = m_anim.m_target.m_pThing;
        if (target)
        {
            Script_Cr_Damage* damage = (Script_Cr_Damage*)action->m_data;
            target->SetHitPoints(target->GetHitPoints() - damage->m_damage, this);
            switch (damage->m_react)
            {
            case 1:
                if (target->m_pThingTypeData->m_type == 0x18721B16)
                {
                    CritterKartEffect* effect = (CritterKartEffect*)damage->m_status;
                    static_cast<Thing_PMR_Kart*>(target)->SetKartEffect(this,
                        (CRITTER_ACTION_DAMAGE_TARGET_PMR_KARTEFFECT)effect->m_effect, effect->m_data);
                }
                break;
            }
            if (0)
                Clamp_f32(0.0f, 0.0f, 0.0f);
            if (0)
                Clamp_s8(0, 0, 0);
            result = true;
        }
    }
#endif
    return result;
}
