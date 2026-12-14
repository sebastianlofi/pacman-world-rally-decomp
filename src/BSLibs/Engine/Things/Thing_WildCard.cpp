#include "pmr/types.h"
#include "pmr/TimeHandler.h"
#include "pmr/Singleton.h"
#include "pmr/GameSettings_Process.h"
#include "pmr/Player.h"
#include "PMR/agents/d2c_things.h"
#include <math.h>
#include "pmr/TypeRegistrationObject.h"
#if defined(__LP64__) || defined(_WIN64)
#include "pmr/PackOwnership.h"
#endif

namespace IO {
class InputManager
{
public:
    int GetButtonState(int set, u32 button);
};
}
class Triggers_Process { public: void ThingDropped(Thing_Base* thing, Thing_Base* by, u32* item); };
class Script_Slave_ARRAY { public: u32 m_count; void* m_data; u32 m_8; };
namespace Gfx { class AnimNode { public: AnimNode(); Quaternion m_rot; Vector m_pos; }; }

struct Script_ItemFire { u32 m_stepTime; u32 m_repeatTime; u8 pad8[4]; Script_Slave_ARRAY m_slaves; };
struct Script_ItemData
{
    u32 m_0;
    u32 m_motionCount;
    Script_Motion** m_motions;
    u8 m_fireMode;
    u8 m_scaled;
    u16 m_rootBone;
    Script_ItemFire* m_fire;
    u8 pad14[0x18 - 0x14];
    int m_shotCount;
    s16 m_maxCount;
    u8 pad1E[2];
    s16 m_refill;
    u8 pad22[2];
    int m_refillTime;
    u8 pad28;
    u8 m_aim;
};
struct Script_Item { Script_ItemData* m_data; };

// Init_Internal's data.
struct WildCard_InitData
{
    u8 pad0[0x10];
    Vector m_pos;
    Player_Base* m_player;
};

static inline void SetRotation(Matrix* m, const Quaternion& q) { m->FromQuaternion_(q, 1.0f); }

// DYNINIT: PMR 0x004F7060
TypeRegistrationObject Thing_WildCard::m_TypeID(1, "Thing_WildCard");

// FUNCTION: PMR 0x0048FD80 // PSP: Thing_WildCard::Init_Internal(void*)
char Thing_WildCard::Init_Internal(void* data)
{
    WildCard_InitData* init = (WildCard_InitData*)data;
    *(Vector*)GetMatrix()->m[3] = init->m_pos;
    m_ef0 = 0;
    SetPlayer(init->m_player);
    m_current = 0;
    m_noFire = 0;
    for (int i = 0; i < 12; i++)
    {
        m_states[i].m_count = 0;
        m_states[i].m_timer = -1;
        m_states[i].Release();
        m_states[i].m_pThingManager = m_pThingManager;
        m_states[i].m_102 = 0;
        m_states[i].m_roll = 0;
        m_states[i].m_item = 0;
        m_level[i] = 0;
    }
    m_target = 0;
    m_ef4 = 0;
    m_altButtons = 0;
    m_targetDist = -1.0f;
    return true;
}

// FUNCTION: PMR 0x0048FE30 // PSP: Thing_WildCard::Release_Internal()
void Thing_WildCard::Release_Internal()
{
    if (m_pThingManager->m_pMotions)
    {
        for (u32 i = 0; i < 12; i++)
            m_states[i].Release();
    }
}

// FUNCTION: PMR 0x0048FE70 // PSP: Thing_WildCard::Draw_Internal()
char Thing_WildCard::Draw_Internal()
{
    if (m_states[m_current].m_script && m_pThingManager->m_pMotions)
    {
        if (m_states[m_current].m_item->m_data->m_scaled && m_states[m_current].m_blend < 1.0f)
        {
            Matrix scale;
            scale.Matrix_Base::operator=(Matrix_Base::m_identity);
            Matrix move;
            move.Matrix_Base::operator=(Matrix_Base::m_identity);
            scale.m[0][0] = scale.m[1][1] = scale.m[2][2] = m_states[m_current].m_blend;
            *(Vector*)scale.m[3] = *(Vector*)GetMatrix()->m[3];
            move.m[3][0] = -scale.m[3][0];
            move.m[3][1] = -scale.m[3][1];
            move.m[3][2] = -scale.m[3][2];
            Matrix m;
            m.Multiply(move, scale);
            m_states[m_current].Draw2(&m, 0);
            return true;
        }
        m_states[m_current].m_blend = 1.0f;
        m_states[m_current].Draw(0);
    }
    return true;
}

#if defined(_WIN64)
void Thing_WildCard::InvalidateRange(long long a, long long b)
#else
// FUNCTION: PMR 0x0048FFD0 // PSP: Thing_WildCard::InvalidateRange(long, long)
void Thing_WildCard::InvalidateRange(long a, long b)
#endif
{
    WildCardState* s = m_states;
    for (int n = 12; n != 0; n--)
    {
#if defined(__LP64__) || defined(_WIN64)
        if (DataPack_RangeHas64(a, b, s->m_item))
#else
        if ((long)s->m_item >= a && (long)s->m_item < b)
#endif
            Release();
        s++;
    }
}

// FUNCTION: PMR 0x00490010 // PSP: Thing_WildCard::Add(Script_Item*, unsigned int)
void Thing_WildCard::Add(Script_Item* item, unsigned int count)
{
    u8 slot = m_current;
    for (u32 i = 0; i < 12; i++)
    {
        if (m_states[i].m_item && m_states[i].m_item->m_data == item->m_data)
        {
            if (m_states[i].m_count == 0)
            {
                m_states[i].m_state = 1;
                m_states[i].m_30 = m_states[i].m_script->m_38[1];
            }
            m_states[i].m_count += count;
            if (m_states[i].m_count > item->m_data->m_maxCount)
                m_states[i].m_count = item->m_data->m_maxCount;
            if (m_current != i)
            {
                m_current = (u8)i;
                m_states[i].m_blend = 0.0f;
            }
            return;
        }
        if (!m_states[i].m_item || !m_states[i].m_script)
            slot = (u8)i;
    }
    Motion* motion = &m_states[slot];
    if (item->m_data->m_motionCount)
        m_states[slot].m_script = item->m_data->m_motions[0];
    else
        m_states[slot].m_script = 0;
    m_states[slot].m_fireTime = 0;
    m_states[slot].m_stepTime = 0;
    m_level[slot] = 0;
    m_states[slot].m_count = count;
    if (m_states[slot].m_count > item->m_data->m_maxCount)
        m_states[slot].m_count = item->m_data->m_maxCount;
    m_states[slot].m_item = item;
    if (m_pThingManager->m_pMotions)
        motion->Init(motion->m_script, 0);
    Script_Motion* script = motion->m_script;
    if (script)
    {
        if (script->m_33)
        {
            m_states[slot].m_30 = script->m_3c[0];
            m_states[slot].m_state = 2;
        }
        else
            m_states[slot].m_30 = script->m_38[1];
        m_states[slot].m_14 = 1;
        m_states[slot].m_blend = 0.0f;
        m_states[slot].m_roll = 0.0f;
        m_current = slot;
    }
}

// FUNCTION: PMR 0x004901C0 // PSP: Thing_WildCard::TurretControls()
void Thing_WildCard::TurretControls()
{
}

// FUNCTION: PMR 0x004901D0 // PSP: Thing_WildCard::Upgrade(int, Script_Item*)
void Thing_WildCard::Upgrade(int delta, Script_Item* item)
{
    for (int i = 0; i < 12; i++) {
        if (!m_states[i].m_item || (item && m_states[i].m_item != item))
            continue;
        int old = m_level[i];
        u32 n = delta + old;
        if ((int)n < 0)
            n = 0;
        if (n == old)
            continue;
        m_level[i] = n;
        if (n >= m_states[i].m_item->m_data->m_motionCount) {
            n = m_states[i].m_item->m_data->m_motionCount - 1;
            if (old >= (int)m_states[i].m_item->m_data->m_motionCount || old == n)
                continue;
        }
        m_states[i].m_script = m_states[i].m_item->m_data->m_motions[n];
        if (m_pThingManager->m_pMotions) {
            Motion* l = &m_states[i];
            l->Init(l->m_script, false);
        }
        Script_Motion* c = m_states[i].m_script;
        if (c->m_33) {
            m_states[i].m_30 = *c->m_3c;
            m_states[i].m_state = 2;
        } else
            m_states[i].m_30 = c->m_38[1];
        m_states[i].m_14 = 1;
        m_states[i].m_blend = 1.0f;
        m_states[i].m_roll = 0.0f;
    }
}

// FUNCTION: PMR 0x004902D0 // PSP: Thing_WildCard::Jettison(unsigned char)
void Thing_WildCard::Jettison(u8 i)
{
    Script_Motion*& script = m_states[i].m_script;
    if (script)
    {
        if (m_pPlayer && m_pThingManager->m_pTriggers)
            m_pThingManager->m_pTriggers->ThingDropped(m_pPlayer->m_thing, 0, (u32*)m_states[i].m_item);
        m_states[i].m_item = 0;
        script = 0;
        for (u32 k = 0; k < 12; k++)
        {
            if (m_states[k].m_item && m_states[k].m_script)
            {
                m_current = (u8)k;
                m_states[k].m_blend = 0;
            }
        }
    }
}

// FUNCTION: PMR 0x00490370 // PSP: Thing_WildCard::SlaveMove_Internal(Matrix*, Vector*, PosDataCache*)
void Thing_WildCard::SlaveMove_Internal(Matrix* m, Vector* v, PosDataCache* c)
{
    SlaveMove_PreMove_Internal(m_pThingManager->m_paused, m, v, c);
}

// FUNCTION: PMR 0x004903A0 // PSP: Thing_WildCard::PreMove_Internal(char)
void Thing_WildCard::PreMove_Internal(char a)
{
}

// FUNCTION: PMR 0x004903B0 // PSP: Thing_WildCard::WildcardState_Heartbeat(Player_Base*, WildCardState*, Matrix*, Vector*)
void Thing_WildCard::WildcardState_Heartbeat(Player_Base* player, WildCardState* state, Matrix* m, Vector* pos)
{
    if (m_pThingManager->m_pMotions)
    {
        m_pThingManager->m_pSlaveOwner = player;
        state->HeartbeatA(0);
        if (state->m_state == 2 && (u32)state->m_count < (u32)state->m_item->m_data->m_shotCount)
            state->m_30 = state->m_script->m_3c[1];
        if (state->m_bones && state->m_bones->m_matrices)
        {
            Gfx::AnimNode nodes[64];
            state->ExtractBlendedKeyFrame(nodes);
            u8 aim = state->m_item->m_data->m_aim;
            if (aim == 1 || aim == 2)
            {
                Quaternion q;
                q.y = 0.0f;
                q.z = 0.0f;
                float a = state->m_roll * state->m_blend * 0.5f;
                q.w = (float)cos(a);
                q.x = (float)sin(a);
                Quaternion r;
                r.Multiply(q, nodes[state->m_item->m_data->m_rootBone].m_rot);
                nodes[state->m_item->m_data->m_rootBone].m_rot = r;
            }
            Quaternion rot;
            rot.Quaternion_Base::operator=(*m);
            state->Update((Vector*)m->m[3], &rot, nodes, 0);
        }
        state->BlendTriggerEvents(this, (Script_Slave_ARRAY*)state->m_script->m_slaves, pos);
        state->MoveSlaves(pos, 0);
        m_pThingManager->m_pSlaveOwner = 0;
    }
}

// FUNCTION: PMR 0x00490520 // PSP: Thing_WildCard::JettisonAll()
void Thing_WildCard::JettisonAll()
{
    for (u32 i = 0; i < 12; i++)
        Jettison(i);
}

// FUNCTION: PMR 0x00490540 // PSP: Thing_WildCard::JettisonItem(Script_Item*)
void Thing_WildCard::JettisonItem(Script_Item* item)
{
    for (u32 i = 0; i < 12; i++)
    {
        if (m_states[i].m_item == item)
            Jettison(i);
    }
}

// FUNCTION: PMR 0x00490580 // PSP: Thing_WildCard::GetButtonPress(WildcardButton) const
bool Thing_WildCard::GetButtonPress(WildcardButton button) const
{
    const Player_Base* p = m_pPlayer;
    u32 key = Singleton<GameSettings_Process>::pSingleton->GetWildcardButton(button);
    u32 set = p->m_inputSet;
    return Singleton<IO::InputManager>::pSingleton->GetButtonState(set, key) == 3;
}

// FUNCTION: PMR 0x004905C0 // PSP: Thing_WildCard::GetButtonHeld(WildcardButton) const
bool Thing_WildCard::GetButtonHeld(WildcardButton button) const
{
    const Player_Base* p = m_pPlayer;
    u32 key = Singleton<GameSettings_Process>::pSingleton->GetWildcardButton(button);
    u32 set = p->m_inputSet;
    return Singleton<IO::InputManager>::pSingleton->GetButtonState(set, key) == 2;
}

// FUNCTION: PMR 0x00490DA0 // STANDIN: emitted through a dead if (0) reference in Thing_WildCard::Move_Internal
static float Clamp_f32(float v, float lo, float hi)
{
    if (v >= hi)
        return hi;
    if (v <= lo)
        return lo;
    return v;
}

// FUNCTION: PMR 0x00490600 // PSP: Thing_WildCard::Move_Internal(char)
void Thing_WildCard::Move_Internal(char a)
{
    if (0)
        Clamp_f32(0.0f, 0.0f, 0.0f);
    if (a)
        return;
    Player_Base* owner = m_pPlayer;
    if (owner && !(m_thingFlags & 1))
    {
        if (m_states[m_current].m_item && m_states[m_current].m_blend > 0.6f && m_states[m_current].WildCard_Fire())
        {
            if ((m_states[m_current].m_count < (s16)m_states[m_current].m_item->m_data->m_shotCount && !owner->HasUnlimitedAmmo()) || m_noFire)
                goto timer;
            if ((m_altButtons && GetButtonPress((WildcardButton)2)) || (!m_altButtons && GetButtonPress((WildcardButton)1)))
            {
                m_states[m_current].m_14 = 0;
                if (owner->HasUnlimitedAmmo() || m_states[m_current].m_count >= (s16)m_states[m_current].m_item->m_data->m_shotCount)
                {
                    if (m_states[m_current].m_item->m_data->m_fireMode == 2)
                    {
                        Script_ItemFire* fire = m_states[m_current].m_item->m_data->m_fire;
                        if (m_states[m_current].m_fireTime == 0)
                        {
                            InitAllSlavesNow(&fire->m_slaves, 0x14);
                            Upgrade(-1000, m_states[m_current].m_item);
                            m_states[m_current].m_fireTime = 1;
                        }
                        else
                        {
                            m_states[m_current].m_fireTime += g_iDeltaTimeMS;
                            m_states[m_current].m_stepTime += g_iDeltaTimeMS;
                            if (fire->m_repeatTime > 0 && m_states[m_current].m_fireTime >= fire->m_repeatTime)
                            {
                                m_slaves.ReleaseSlavesBySlaveType(0x14);
                                InitAllSlavesNow(&fire->m_slaves, 0x14);
                                Upgrade(-1000, m_states[m_current].m_item);
                                m_states[m_current].m_fireTime = 0;
                                m_states[m_current].m_stepTime = 0;
                            }
                            else if (m_states[m_current].m_stepTime >= fire->m_stepTime)
                            {
                                Upgrade(1, m_states[m_current].m_item);
                                m_states[m_current].m_stepTime = 0;
                            }
                        }
                    }
                    else
                    {
                        if (!owner->HasUnlimitedAmmo())
                            m_states[m_current].m_count -= (s16)m_states[m_current].m_item->m_data->m_shotCount;
                        else
                            m_states[m_current].m_count = m_states[m_current].m_item->m_data->m_maxCount;
                        m_states[m_current].m_30 = m_states[m_current].m_script->m_38[1];
                        m_states[m_current].m_state = 1;
                    }
                }
            }
            else if (m_states[m_current].m_item->m_data->m_fireMode == 2)
            {
                if (m_states[m_current].m_fireTime != 0)
                {
                    m_states[m_current].m_fireTime = 0;
                    m_states[m_current].m_stepTime = 0;
                    m_slaves.ReleaseSlavesBySlaveType(0x14);
                    if (!owner->HasUnlimitedAmmo())
                        m_states[m_current].m_count -= (s16)m_states[m_current].m_item->m_data->m_shotCount;
                    else
                        m_states[m_current].m_count = m_states[m_current].m_item->m_data->m_maxCount;
                    m_states[m_current].m_30 = m_states[m_current].m_script->m_38[1];
                    m_states[m_current].m_state = 1;
                }
                else
                {
                    Upgrade(-1000, m_states[m_current].m_item);
                }
            }
        timer:
            if (m_states[m_current].m_timer < 0)
            {
                m_states[m_current].m_timer = m_states[m_current].m_item->m_data->m_refillTime;
                m_states[m_current].m_count += m_states[m_current].m_item->m_data->m_refill;
                if (m_states[m_current].m_count > m_states[m_current].m_item->m_data->m_maxCount)
                    m_states[m_current].m_count = m_states[m_current].m_item->m_data->m_maxCount;
            }
            else
                m_states[m_current].m_timer -= (int)g_iDeltaTimeMS;
        }
        if (GetButtonHeld((WildcardButton)0))
        {
            WildCardState* l = &m_states[m_current];
            u8 prev = m_current;
            if (!l->m_script || l->m_state == 2 || l->m_script->m_38[0] + l->m_script->m_24 < l->m_30)
            {
                do
                {
                    if (++m_current > 24)
                        break;
                } while (!m_states[m_current % 12].m_script);
                m_current %= 12;
            }
            if (prev != m_current)
                m_states[m_current].m_blend = 0.0f;
        }
    }
    if (m_states[m_current].m_item)
    {
        u8 aim = m_states[m_current].m_item->m_data->m_aim;
        if (owner && owner->m_thing == this)
            aim = 1;
        m_states[m_current].m_blend += g_fDeltaTimeSec * 6.0f;
        if (m_states[m_current].m_blend > 1.0f)
            m_states[m_current].m_blend = 1.0f;
        if (aim == 3)
        {
            Thing_Base* target = m_target;
            if (target)
            {
                Vector pos(0.0f, 0.0f, 0.0f, 1.0f);
                if (target->GetHitPoints() < 0 || (u8)(target->m_thingFlags >> 1) & 1)
                {
                    m_target = 0;
                    m_targetDist = -1.0f;
                }
                else
                {
                    target->GetTargetingPosition(pos);
                    ((Vector*)GetMatrix()->m[2])->Sub(pos, *(Vector*)GetMatrix()->m[3]);
                    ((Vector*)GetMatrix()->m[0])->Cross(*(Vector*)GetMatrix()->m[1], *(Vector*)GetMatrix()->m[2]);
                    ((Vector*)GetMatrix()->m[1])->Cross(*(Vector*)GetMatrix()->m[2], *(Vector*)GetMatrix()->m[0]);
                    ((Vector*)GetMatrix()->m[2])->Normalize();
                    ((Vector*)GetMatrix()->m[1])->Normalize();
                    ((Vector*)GetMatrix()->m[0])->Normalize();
                    m_rotation = *GetMatrix();
                }
            }
        }
        if (m_states[m_current].m_script && m_states[m_current].m_blend < 1.0f)
        {
            Vector axis(1.0f, 0.0f, 0.0f, 1.0f);
            Quaternion q;
            q(axis, (m_states[m_current].m_blend - 1.0f) * 3.1415925f);
            Quaternion r;
            r.Multiply(m_rotation, q);
            SetRotation(GetMatrix(), r);
        }
        WildcardState_Heartbeat(owner, &m_states[m_current], GetMatrix(), GetVelocity());
    }
}

#if !defined(_MSC_VER)
static_assert(__builtin_offsetof(Thing_WildCard, m_altButtons) == PMR_WILDCARD_ALTBUTTONS, "Thing_WildCard differs from pmr/ViewSize.h");
#endif
