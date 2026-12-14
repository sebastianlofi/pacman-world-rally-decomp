#include "pmr/types.h"
#include "pmr/KartLayout.h"
#include "pmr/GameSettings_Process.h"

static inline u32 GetCodeVariable(GameSettings_Process* gs, int code, int a) { return gs->GetCodeVariable(code, a, 0, 0, 0); }
#include <string.h>
#include <math.h>

struct KartGame { u8 pad0[PMR_VIEW_SIZE(0x100, 0x168)]; GameSettings_Process* m_settings; };
class Player_Base { public: u8 pad0[PMR_VIEW_SIZE(0x48, 0x70)]; u32 m_flags; bool TestFlag(int bit) { return (m_flags >> bit) & 1; } };

struct KartBoost { u8 pad0[8]; float m_8; u8 padC[0x14 - 0xC]; float m_14; };
struct KartBoostSet { u8 pad0[PMR_VIEW_SIZE(0x14, 0x18)]; u32 m_count; KartBoost* m_boost; };
struct KartHudSet { void* m_small[3]; void* m_large[3]; };
struct KartSpeedSrc { float* m_speed; };
struct Script_PMR_Kart
{
    u8 pad0[PMR_KSCRIPT(0xB4)];
    KartSpeedSrc* m_speedSrc;
    u8 padB8[PMR_KSCRIPT(0xC0) - PMR_KSCRIPT(0xB8)];
    KartBoostSet* m_boosts;
    u8 padC4[PMR_KSCRIPT(0xC8) - PMR_KSCRIPT(0xC4)];
    KartHudSet* m_hud;
};
struct KartItem { u8 pad0[PMR_VIEW_SIZE(0xC, 0x18)]; u16 m_C; u8 padE[2]; u32 m_10; };

class ThingInterfaceInfo
{
public:
    u8 pad0[PMR_VIEW_SIZE(8, 0x10)];   // m_pThing, m_4
    void* m_hudSet;
    int m_x;
    int m_y;
    u8 pad14[4];
    u32 m_speed;
    u32 m_boost;
    u8 pad20[4];
    u8 m_24;
    u8 pad25[3];
    u32 m_item;
    u16 m_itemCount;
    u8 pad2E[2];
    void* m_kartHud;
};

struct KartHudState { u32 data[0x15]; u32 m_54; };

class Thing_PMR_Kart
{
public:
#if !defined(_MSC_VER)
    virtual u32 GetWorldTileType();
#endif
    virtual void GetInterfaceInfo_Internal(ThingInterfaceInfo* info);
    u8 pad4[PMR_KPAD(0x4, 0x18)];
    KartGame* m_game;
    u8 pad1C[PMR_KPAD(0x1C, 0x28)];
    Player_Base* m_player;
    u8 pad2C[PMR_KPAD(0x2C, 0x134)];
    u32 m_flags;
    Script_PMR_Kart* m_script;
    u8 pad13C[PMR_KPAD(0x13C, 0x8EC)];
    float m_speed;
    u8 pad8F0[0x90C - 0x8F0];
    KartItem* m_item;
    u8 pad910[PMR_KPAD(0x910, 0x94C)];
    u32 m_speedHold;
    u32 m_shownSpeed;
    u8 pad954[PMR_KPAD(0x954, 0x977)];
    u8 m_977;
    u8 pad978[PMR_KPAD(0x978, 0xA34)];
    KartHudState m_hudState;
    bool TestFlag(int bit) { return (m_flags >> bit) & 1; }
    u32 GetInterfaceOffsets(int* x, int* y);
};

// FUNCTION: PMR 0x004243F0 // PSP: Thing_PMR_Kart::GetInterfaceInfo_Internal(ThingInterfaceInfo*)
void Thing_PMR_Kart::GetInterfaceInfo_Internal(ThingInterfaceInfo* info)
{
    Player_Base* player = m_player;
    memset(&m_hudState, 0, sizeof(m_hudState));
    info->m_kartHud = &m_hudState;
#if defined(_MSC_VER)
    m_hudState.m_54 = GetCodeVariable(m_game->m_settings, 0x7E2, (int)m_player);
#else
    // Original bug: the player pointer is passed where GetCV_PLAYER_FREEZE_TIMER wants the player number (1-8),
    // so it reads 0.
    m_hudState.m_54 = GetCodeVariable(m_game->m_settings, 0x7E2, (int)(sptr)m_player);
#endif
    info->m_speed = (u32)fabsf(*m_script->m_speedSrc->m_speed * m_speed);
    if (TestFlag(17) && info->m_speed < m_shownSpeed)
    {
        if (++m_speedHold > 15)
        {
            m_flags &= ~0x20000;
            m_speedHold = 0;
            m_shownSpeed = info->m_speed;
        }
        else
            info->m_speed = m_shownSpeed;
    }
    else if (TestFlag(17))
    {
        m_speedHold = 0;
        m_shownSpeed = info->m_speed;
    }
    if (!(TestFlag(17)) && info->m_speed > m_shownSpeed)
    {
        if (++m_speedHold > 15)
        {
            m_flags |= 0x20000;
            m_speedHold = 0;
            m_shownSpeed = info->m_speed;
        }
        else
            info->m_speed = m_shownSpeed;
    }
    else if (!(TestFlag(17)))
    {
        m_speedHold = 0;
        m_shownSpeed = info->m_speed;
    }
    KartBoostSet* boosts = m_script->m_boosts;
    if (boosts->m_count > 1 && boosts->m_boost->m_14 != 0.0f)
        info->m_boost = (int)fabsf(m_speed / boosts->m_boost->m_14 * 100.0f);
    else if (boosts->m_count == 1 && boosts->m_boost->m_8 != 0.0f)
        info->m_boost = (int)fabsf(m_speed / boosts->m_boost->m_8 * 100.0f);
    if (info->m_boost > 100)
        info->m_boost = 100;
    if (player && player->TestFlag(9))
    {
        u32 mode = m_game->m_settings->GetCodeVariable(0x7E9, 0, 0, 0, 0);
        u32 layout = GetInterfaceOffsets(&info->m_x, &info->m_y);
        switch (mode)
        {
        case 0: case 4: case 5: case 9: case 10: case 11:
            if (layout > 1)
            {
                if (layout == 2)
                    info->m_hudSet = m_script->m_hud->m_small[1];
                else
                    info->m_hudSet = m_script->m_hud->m_small[2];
            }
            else
                info->m_hudSet = m_script->m_hud->m_small[0];
            break;
        case 1: case 2: case 3: case 6: case 7: case 8:
            if (layout > 1)
            {
                if (layout == 2)
                    info->m_hudSet = m_script->m_hud->m_large[1];
                else
                    info->m_hudSet = m_script->m_hud->m_large[2];
            }
            else
                info->m_hudSet = m_script->m_hud->m_large[0];
            break;
        }
    }
    if (TestFlag(19))
    {
        if (m_item)
        {
            info->m_item = m_item->m_10;
            info->m_itemCount = m_item->m_C;
        }
    }
    else if (m_977)
    {
        info->m_24 = 1;
        m_977 = 0;
    }
}

PMR_KOFFSET(Thing_PMR_Kart, m_flags, 0x134);
#if !defined(_MSC_VER)
static_assert(sizeof(ThingInterfaceInfo) == 0x48 && __builtin_offsetof(ThingInterfaceInfo, m_kartHud) == 0x40, "ThingInterfaceInfo natively");
static_assert(__builtin_offsetof(KartItem, m_C) == 0x18 && __builtin_offsetof(KartItem, m_10) == 0x1C, "KartItem: Script_KartItem natively");
#endif
 PMR_KOFFSET(Thing_PMR_Kart, m_speedHold, 0x94C); PMR_KOFFSET(Thing_PMR_Kart, m_hudState, 0xA34);
