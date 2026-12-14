#include "pmr/types.h"
#include "pmr/KartLayout.h"

extern "C" int RandomArraySelection(u32 n);

struct AnimClip { u32 m_length; };
struct AnimGroup { u32 m_count; AnimClip** m_clips; u8 m_loops; };
struct AnimGroupRef { u32 m_0; AnimGroup* m_group; };
struct AnimBank { u8 pad[PMR_VIEW_SIZE(0x34, 0x50)]; AnimGroupRef* m_groups; };
struct AnimStateDef { s16 m_group; u16 m_2; };
struct KartAnimDef
{
    u8 pad0[8];
    AnimStateDef m_states[0xE];
    int m_40;
    u8 pad44[PMR_KSCRIPT(0xBC) - PMR_KSCRIPT(0x44)];
    AnimBank* m_bank;
};

class Motion { public: void Init(AnimClip* clip, bool restart); };

class Thing_PMR_Kart
{
public:
    void SelectMotionState(bool active, s16 state);
    s16 DetermineMotionState(bool active, int mode, int* clip);
    bool TestFlag(int bit) { return (m_flags >> bit) & 1; }

    u8 pad0[PMR_KPAD(0x0, 0x134)];
    union {
        u32 m_flags;
        struct { u32 m_f0 : 21; u32 m_noLoop : 1; u32 m_f22 : 10; };
    };
    KartAnimDef* m_animDef;
    u8 pad13c[PMR_KPAD(0x13C, 0x250)];
    Motion m_anim;
    u8 pad251[PMR_KPAD(0x251, 0x350)];
    s16 m_animState;
    u8 pad352[PMR_KPAD(0x352, 0x975)];
    u8 m_975;
    u8 pad976[0x9E8 - 0x976];
    int m_9e8;
    u8 pad9ec[PMR_KPAD(0x9EC, 0xA00)];
    u32 m_a00;
    u32 m_a04;
};

// FUNCTION: PMR 0x0041F2D0 // PSP: Thing_PMR_Kart::SelectMotionState(char, short)
void Thing_PMR_Kart::SelectMotionState(bool active, s16 state)
{
    s16 s = state;
    int clip = -1;
    bool useClip = false;
    if (s == -1) {
        s = m_animState;
        switch (s) {
        case 1:
            if (!active) return;
            s = 2;
            break;
        case 2:
            s = DetermineMotionState(active, 1, &clip);
            if (s == -1) return;
            if (s != 2) s = 3;
            break;
        case 4:
            if (!active) return;
            s = 5;
            break;
        case 5:
            s = DetermineMotionState(active, 1, &clip);
            if (s == -1) return;
            if (s != 5) s = 6;
            break;
        case 0xC: {
            if (!active) return;
            s = 0xD;
            int g = m_animDef->m_40;
            if (g != -1) {
                u32 n = m_animDef->m_bank->m_groups[g].m_group->m_count;
                if (n > 0) {
                    int k = RandomArraySelection(n);
                    if (m_9e8 > 0 && m_animDef->m_bank->m_groups[m_animDef->m_40].m_group->m_clips[k]->m_length < (u32)m_9e8) {
                        s = 0xE;
                        clip = k;
                        useClip = true;
                    }
                }
            }
            break;
        }
        case 0xD:
        case 0xE:
            s = DetermineMotionState(active, 1, &clip);
            if (s == -1) return;
            if (s == 0xD || s == 0xE) {
                int g = m_animDef->m_40;
                if (g != -1) {
                    u32 n = m_animDef->m_bank->m_groups[g].m_group->m_count;
                    if (n > 0) {
                        int k = RandomArraySelection(n);
                        if (m_9e8 > 0 && m_animDef->m_bank->m_groups[m_animDef->m_40].m_group->m_clips[k]->m_length < (u32)m_9e8) {
                            s = 0xE;
                            clip = k;
                            useClip = true;
                        }
                    }
                }
            } else {
                s = 0xF;
            }
            break;
        case 0x21:
            if (!active) return;
            s = 0x22;
            break;
        case 0x22:
            s = DetermineMotionState(active, 1, &clip);
            if (s == -1) return;
            if (s != 0x22) s = 0x23;
            break;
        case 0x24:
            if (!active) return;
            s = 0x25;
            break;
        case 0x25:
            s = DetermineMotionState(active, 1, &clip);
            if (s == -1) return;
            if (s != 0x25) s = 0x26;
            break;
        case 0x16:
            if (!active) return;
            s = 0x17;
            break;
        case 0x17:
            s = DetermineMotionState(active, 1, &clip);
            if (s == -1) return;
            if (s != 0x17) s = 0x18;
            break;
        case 0x1D:
            if (!active) return;
            s = 0x1E;
            break;
        case 0x1E:
        case 0x20:
            if (!active) return;
            break;
        case 0x1F:
            if (!active) return;
            s = 0x20;
            break;
        case 0x19:
        case 0x1A:
        case 0x1B:
        case 0x1C:
            if (!active) return;
            useClip = true;
            m_975 = 0;
            s = DetermineMotionState(active, 0, &clip);
            m_a04 = m_a00;
            break;
        case 9:
            if (!active) return;
            useClip = true;
            s = DetermineMotionState(active, 0, &clip);
            break;
        case 0: case 3: case 6: case 7: case 8: case 0xA: case 0xB:
        case 0xF: case 0x10: case 0x11: case 0x12: case 0x13: case 0x14: case 0x15:
        case 0x18: case 0x23: case 0x26:
            useClip = true;
            s = DetermineMotionState(active, 0, &clip);
            break;
        default:
            return;
        }
        if (s == -1) return;
    }
    bool restart;
    if (m_animState == s || TestFlag(25))
        restart = false;
    else
        restart = true;
    m_animState = s;
    s16 group = m_animDef->m_states[s].m_group;
    s16 k;
    if (!useClip)
        k = RandomArraySelection(m_animDef->m_bank->m_groups[group].m_group->m_count);
    else
        k = clip;
    m_anim.Init(m_animDef->m_bank->m_groups[group].m_group->m_clips[k], restart);
    if (m_animDef->m_bank->m_groups[group].m_group->m_loops)
        m_noLoop = 0;
    else
        m_noLoop = 1;
    if (m_975 == 5) {
        s16 cur = m_animState;
        if (cur != 0x1A && cur != 0x19 && cur != 0x1C && cur != 0x1B) {
            m_a04 = m_a00;
            m_975 = 0;
        }
    }
}

PMR_KOFFSET(Thing_PMR_Kart, m_animDef, 0x138); PMR_KOFFSET(Thing_PMR_Kart, m_975, 0x975); PMR_KOFFSET(Thing_PMR_Kart, m_a04, 0xA04);
