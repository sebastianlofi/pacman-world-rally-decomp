#include "pmr/types.h"
#include "pmr/KartLayout.h"
#include "pmr/VSlots.h"

extern "C" int RandomArraySelection(u32 n);

class GameSettings_Process { public: u32 GetCodeVariable(u32 code, u32 index, u32 c, u32 d, u32 e); };
struct AnimWorld { u8 pad0[PMR_THINGMANAGER_GAMESETTINGS]; GameSettings_Process* m_rules; };   // ThingManager_Process

struct AnimClip { u32 m_length; };
struct AnimGroup { u32 m_count; AnimClip** m_clips; };
struct AnimGroupRef { u32 m_0; AnimGroup* m_group; };
struct AnimBank { u8 pad[PMR_VIEW_SIZE(0x34, 0x50)]; AnimGroupRef* m_groups; };
struct KartAnimDef
{
    u8 pad0[8];
    int m_states[(PMR_KSCRIPT(0xBC) - 8) / 4];
    AnimBank* m_bank;
};

class KartDriver
{
public:
    virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void V3();
    virtual __w64 int IsHuman();
    u8 pad4[PMR_PLAYER_NUM - sizeof(void*)];
    int m_id;
    u8 pad50[PMR_VIEW_SIZE(0xAC - 0x50, 0xE8 - 0x78)];
    u16 m_item;
    u16 m_ae;
};
struct KartTarget { u8 pad0[0x1C]; int m_state; };

enum { ANIM_NONE = -1 };

class Thing_PMR_Kart
{
public:
    s16 DetermineMotionState(char active, char query, s16* clip);
    bool TestFlag(int bit) { return (m_flags >> bit) & 1; }
#if defined(_MSC_VER)
    bool HasState(int s) { return m_animDef->m_states[s] != -1; }
#else
    bool HasState(int s) { return *(const int*)((const u8*)m_animDef + (u32)(8 + 4 * (u32)s)) != -1; }
#endif
    __forceinline AnimGroup* Group(int s) { return m_animDef->m_bank->m_groups[m_animDef->m_states[s]].m_group; }
    GameSettings_Process* Rules() { return m_world->m_rules; }
    bool HasLeader() { return m_968 != 0; }

    u8 pad0[PMR_KPAD(0x0, 0x18)];
    AnimWorld* m_world;
    u8 pad1c[PMR_KPAD(0x1C, 0x28)];
    KartDriver* m_driver;
    u8 pad2c[PMR_KPAD(0x2C, 0x134)];
    union {
        u32 m_flags;
        struct { u32 m_f0 : 20; u32 m_lean : 1; u32 m_f21 : 11; };
    };
    KartAnimDef* m_animDef;
    u8 pad13c[PMR_KPAD(0x13C, 0x350)];
    s16 m_animState;
    u8 pad352[PMR_KPAD(0x352, 0x5B8)];
    int m_5b8;
    u8 pad5bc[PMR_KPAD(0x5BC, 0x8EC)];
    float m_steer;
    u8 pad8f0[0x8FC - 0x8F0];
    u32 m_8fc;
    u8 pad900[PMR_KPAD(0x900, 0x954)];
    float m_954;
    u8 pad958[PMR_KPAD(0x958, 0x960)];
    KartTarget* m_960;
    u8 pad964[PMR_KPAD(0x964, 0x968)];
    __w64 int m_968;
    u8 pad96c[PMR_KPAD(0x96C, 0x975)];
    u8 m_975;
    u8 pad976[0x9E4 - 0x976];
    int m_9e4;
    int m_9e8;
    int m_9ec;
};

// FUNCTION: PMR 0x0041EBA0 // PSP: Thing_PMR_Kart::DetermineMotionState(char, char, short*)
s16 Thing_PMR_Kart::DetermineMotionState(char active, char query, s16* clip)
{
    KartDriver* drv = m_driver;
    s16 s = -1;
    bool haveClip = false;
    if (drv && (Rules()->GetCodeVariable(0x7D5, 0, 0, 0, 0)
                || (drv->IsHuman() && m_world->m_rules->GetCodeVariable(2000, drv->m_id, 0, 0, 0)))
        && !m_975) {
        if (drv->m_ae == 1) {
            if (HasState(0x1D))
                s = 0x1D;
        } else if (HasState(0x1F)) {
            s = 0x1F;
        }
    }
    if (s == -1) {
        bool leader = false;
        switch (Rules()->GetCodeVariable(0x7E9, 0, 0, 0, 0)) {
        case 0: case 1: case 2: case 3: case 4: case 5:
            leader = HasLeader();
            break;
        case 6: case 7: case 8: case 9: case 10: case 11:
            leader = HasLeader();
            break;
        }
        if (leader && HasState(9))
            s = 9;
    }
    if (s == -1) {
        switch (m_975) {
        case 1:
            if (HasState(0x19))
                s = 0x19;
            haveClip = true;
            *clip = RandomArraySelection(m_animDef->m_bank->m_groups[m_animDef->m_states[s]].m_group->m_count);
            if (!query) {
                m_975 = 5;
                m_8fc = Group(s)->m_clips[*clip]->m_length;
            }
            goto norec;
        case 2:
            if (HasState(0x1A))
                s = 0x1A;
            break;
        case 3:
            if (HasState(0x1C))
                s = 0x1C;
            break;
        case 4:
            if (HasState(0x1B))
                s = 0x1B;
            break;
        default:
            goto norec;
        }
        haveClip = true;
        *clip = RandomArraySelection(m_animDef->m_bank->m_groups[m_animDef->m_states[s]].m_group->m_count);
        if (!query) {
            m_975 = 5;
            m_8fc = Group(s)->m_clips[*clip]->m_length;
        }
    norec:;
    }
    switch (1) {
    case 1:
        if (s == -1) {
            s16 cur = m_animState;
            if (cur == 0xC || cur == 0xD || cur == 0xE) {
                if (!active)
                    return -1;
                if (m_9e8 > 0 && (m_960 || !m_5b8) && HasState(0xD))
                    s = 0xD;
            } else if (cur == 0xF) {
                if (!active)
                    return -1;
            } else if (m_960 && m_960->m_state != cur && HasState(m_960->m_state)) {
                s = (s16)m_960->m_state;
            }
            if (s == -1) {
                if (m_animState == 0x21 || m_animState == 0x22) {
                    if (!active)
                        return -1;
                    if (TestFlag(18) && m_954 > 0.0f && HasState(0x22))
                        s = 0x22;
                } else if (m_animState == 0x23) {
                    if (!active)
                        return -1;
                } else if (TestFlag(18) && m_954 > 0.0f && HasState(0x21)) {
                    s = 0x21;
                }
                if (s == -1) {
                    if (m_animState == 0x24 || m_animState == 0x25) {
                        if (!active)
                            return -1;
                        if (TestFlag(18) && m_954 < 0.0f && HasState(0x25))
                            s = 0x25;
                    } else if (m_animState == 0x26) {
                        if (!active)
                            return -1;
                    } else if (TestFlag(18) && m_954 < 0.0f && HasState(0x24)) {
                        s = 0x24;
                    }
                    if (s == -1) {
                        if (!active) {
                            if (m_animState == 0x13 || m_animState == 0x12 || m_animState == 0x11 || m_animState == 0x10)
                                return -1;
                        }
                        if (m_9ec <= 0 && m_driver) {
                            KartDriver* d = m_driver;
                            switch (d->m_item) {
                            case 1:
                                if (HasState(0x13))
                                    s = 0x13;
                                break;
                            case 2:
                                if (HasState(0x12))
                                    s = 0x12;
                                break;
                            case 3:
                                if (HasState(0x11))
                                    s = 0x11;
                                break;
                            case 4:
                                if (HasState(0x10))
                                    s = 0x10;
                                break;
                            }
                            if (s != -1 && !query) {
                                d->m_item = 0;
                                m_9ec = 1000;
                            }
                        }
                        break;
                    }
                }
                if (m_driver)
                    m_driver->m_item = 0;
                m_lean = 0;
            }
        }
        if (!query && m_driver)
            m_driver->m_item = 0;
    }
    if (s == -1) {
        if (!active && m_animState == 0x14)
            return -1;
        if (TestFlag(20)) {
            m_flags &= ~0x100000;
            int g = m_animDef->m_states[0x14];
            if (g != -1 && m_animDef->m_bank->m_groups[g].m_group->m_count > 0)
                s = 0x14;
        }
    }
    if (s == -1) {
        if (TestFlag(20))
            m_flags &= ~0x100000;
        if (m_steer < 0.0f) {
            s16 cur = m_animState;
            if (cur == 0x16 || cur == 3 || cur == 0x18 || cur == 0x17) {
                if (!active)
                    return -1;
                if (HasState(0x17))
                    s = 0x17;
            } else if (HasState(0x16)) {
                s = 0x16;
            }
        } else if (m_steer > 0.0f) {
            if (!active) {
                s16 cur = m_animState;
                if (cur == 0x18 || cur == 3 || cur == 8)
                    return -1;
            }
            if (HasState(8))
                s = 8;
        }
    }
    if (s == -1) {
        s = 2;
        if (!active) {
            if (m_animState == s)
                return -1;
            if (m_animState == 1)
                return -1;
        }
        bool idle = true;
        if (m_9e4 > 30000) {
            KartAnimDef* def = m_animDef;
            int g = def->m_states[1];
            if (g != -1 && def->m_bank->m_groups[g].m_group->m_count > 0) {
                s = 2;
                if (m_animState == s) {
                    if (def->m_states[2] != -1)
                        idle = false;
                } else {
                    s = 1;
                    idle = false;
                }
            }
        }
        if (idle) {
            if (!active && m_animState == 0)
                return -1;
            s = 0;
        }
    }
    if (!haveClip)
        *clip = RandomArraySelection(m_animDef->m_bank->m_groups[m_animDef->m_states[s]].m_group->m_count);
    return s;
}

PMR_KOFFSET(Thing_PMR_Kart, m_animDef, 0x138); PMR_KOFFSET(Thing_PMR_Kart, m_960, 0x960); PMR_KOFFSET(Thing_PMR_Kart, m_9ec, 0x9EC);
#if !defined(_MSC_VER)
static_assert(__builtin_offsetof(KartDriver, m_id) == PMR_PLAYER_NUM && __builtin_offsetof(KartDriver, m_item) == 0xE8, "KartDriver (pmr/Player.h Player_PMR_TrackLogic natively)");
#endif
