// Split-screen content (Options > Enhancements > Frame Rate > Split-Screen Content; enhancements.ini
// [Gameplay] SplitScreenContent = Full | Reduced; hook set 23, hooks/23-split-screen-content.patch).
//
// With two to four local players the original game keeps, spawns and runs less than with one player. Full
// (the enhanced default) removes every such cut that is a hardware budget, so a split-screen race has the 1-player
// race's world; Reduced, and [Content] Mode = Original, keep the original's behaviour. The sites are in hook set 23
// (hooks/23-split-screen-content.patch).
//
// The cuts this setting removes (PC addresses, PSP names):
//   kSplitDestructibleLod   Thing_Destructible::Move_Internal (0x004845E0): with more than one view the camera
//                           distance of the draw-distance test counts double (squared x4), so destructibles drop to
//                           their LOD (slaves released) at half the 1-player distance
//   kSplitDestructibleShow  Tiles_Process::RenderQuadrantManagedTile (0x0045BD20): the destructible preview of a
//                           group tile is drawn only within half its radius
//   kSplitParticleUpdate    Particles_Process::MoveParticleGX (0x00463D50): the full update step of a GX particle
//                           emitter waits as if the camera were twice as far away
//   kSplitKartDetail        Thing_PMR_Kart::PreMove_Internal (0x00426080): the near-camera detail range of a kart
//                           (suspension, wheels, animation; m_134 bit 25 "no camera near") is 165 with two views,
//                           125 with three or four, instead of 200
//   kSplitRaceKarts         State_ProgressionManager::LoadWorldProcess (0x0041C9F0), state 7: with more than one human
//                           a race has at most 6 karts (1 player: 8), so 2 players race 4 CPUs and 4 players 2
//   kSplitLevelPlayerCount  the level logic's conditions on the human count (code variable 0xDA, Triggers_Process::
//                           TestValueCheck 0x004512C0): the course scripts hide or leave off scenery for 2+ players
//                           (JS_L1 "3&4multi": model group 69, the head hunters and two dinosaurs; RM_L1 "retro": the
//                           giant Pac-Man and Ms. Pac-Man stay off). Full: such a condition reads 1. Not in a
//                           condition list that also tests (itself or in a nested list) network play (0x84B) or the
//                           cinecam option (0x847): that is
//                           the single-player pellet cinecam, which freezes every kart and takes the camera.
#pragma once

#include <cstdint>

namespace pmr { namespace enh { namespace splitcontent {

enum Site
{
    kSplitDestructibleLod = 0,
    kSplitDestructibleShow,
    kSplitParticleUpdate,
    kSplitKartDetail,
    kSplitRaceKarts,
    kSplitLevelPlayerCount,
    kSiteCount
};

inline const char* SiteName(int site)
{
    static const char* const kNames[kSiteCount] = { "destructible LOD", "destructible preview", "particle update",
                                                    "kart detail range", "race karts", "level player count" };
    return site >= 0 && site < kSiteCount ? kNames[site] : "?";
}

// The level-logic code variables (GameSettings_Process::GetCodeVariable).
const uint32_t kCodeHumanPlayers = 0xDA;   // number of local human players
const uint32_t kCodeCinecamOff = 0x847;    // the cinecam option
const uint32_t kCodeNetworkGame = 0x84B;   // a network game

// Full content applies: the setting is Full and [Content] Mode is Definitive (Original = the retail PC game).
inline bool Full(bool settingFull, bool definitiveMode)
{
    return settingFull && definitiveMode;
}

// The race's kart limit at load (LoadWorldProcess state 7): the original's 6 with more than one human, 8 with one;
// Full: 8 always.
inline uint32_t RaceKartLimit(uint32_t humans, bool full)
{
    return humans > 1 && !full ? 6u : 8u;
}

// A level-logic condition's value of `code` (`value` as the game read it). Full: the human count reads 1 (the
// 1-player world) unless the condition list tests network play or the cinecam option (`singlePlayerOnly`).
inline float LevelCodeValue(uint32_t code, float value, bool full, bool singlePlayerOnly)
{
    if (full && !singlePlayerOnly && code == kCodeHumanPlayers && value > 1.0f)
        return 1.0f;
    return value;
}

// A condition list is "single player only" (the pellet cinecam) when it tests network play or the cinecam option.
inline bool SinglePlayerOnlyCode(uint32_t code)
{
    return code == kCodeNetworkGame || code == kCodeCinecamOff;
}

} } }
