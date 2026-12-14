// Developer-only game-state probe (PMR_ENH_PROBE=<file>, PMR_ENH_DEVELOPER builds; hook set 20 dev-probe): one
// line per 250 ms of game time while a race runs, for the frame-rate tests (tests/fps/README.md), plus event lines
// at frame resolution (a kart leaves / touches the ground, turbo on / off, respawn timer, lap, item, an item box
// hidden / shown again, the race timer starting). Reads only.
#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace pmr { namespace enh {

// Floats per kart handed over by the State_Game::Heartbeat hook (code variables of
// GameSettings_Process_Game::GetCodeVariable and the kart Thing's matrix / velocity / state):
enum ProbeKartValue
{
    kProbeId,          // player id (code variable argument)
    kProbeRacePos,     // 0x7DA PLAYER_RACE_POSITION
    kProbeLaps,        // 0x7D9 PLAYER_LAPS_COMPLETED
    kProbeRaceTime,    // 0x7DD PLAYER_RACE_TIME
    kProbeX, kProbeY, kProbeZ,        // Thing_Base +0x90 (matrix translation)
    kProbeVX, kProbeVY, kProbeVZ,     // Thing_Base +0xB0 m_velocity
    kProbeTurbo,       // 0x7D1 PLAYER_IN_TURBO
    kProbeWeapon,      // 0x7D4 PLAYER_HASWEAPON
    kProbeSlide,       // 0x804 PLAYER_POWERSLIDE_LEVEL
    kProbeAnim,        // 0x7E1 PLAYER_CURRENT_KART_ANIMATION_STATE
    kProbeLocal,       // 1 = a local human player
    kProbeWheels,      // Thing_PMR_Kart +0x5B8: wheels touching the ground (suspension step); 0 = in the air
    kProbeRespawn,     // Thing_PMR_Kart +0x958: respawn timer, ms left (1500 when armed)
    kProbeTeleport,    // 0x7D2 PLAYER_TELEPORTING
    kProbeKartValues
};

// Ints of the world handed over with the karts: [kProbeParticles] active particles (Particles_Process
// GetTotalActive), then per slot of the Thing_Item pool its respawn timer (+0x170, ms left, 0 = shown / unused)
// and its lifetime (+0x174, ms left, 0 = forever): an item box either waits out its respawn timer or switches to a
// script with a lifetime (Thing_Item::DoPickup / Move_Internal), or is released and comes back from its world tile
// (the item boxes: Tiles_Process respawns the tile); the tile ids of the live items show the boxes leaving and
// coming back ("tile T hidden 1 / 0").
enum ProbeWorldValue
{
    kProbeParticles,
    kProbeItemSlots = 0xA0,
    kProbeItemsFirst,                                         // respawn timers
    kProbeItemLifeFirst = kProbeItemsFirst + kProbeItemSlots,   // lifetimes
    kProbeItemTileFirst = kProbeItemLifeFirst + kProbeItemSlots,   // world tile (+0xD0) of a live item, -1 none
    kProbeWorldValues = kProbeItemTileFirst + kProbeItemSlots   // (-2 = slot released)
};

class ProbeAccumulator
{
public:
    explicit ProbeAccumulator(unsigned periodMs = 250) : m_period(periodMs), m_nextMs(periodMs) {}
    // One game frame. Returns true and fills `line` when a period of game time is complete. With `events`,
    // the frame's state changes are appended to it, one line each ("ev wall W game G ...").
    bool Frame(uint64_t wallMs, int deltaMs, const float* karts, int count, std::string* line,
               const int* world = nullptr, int worldCount = 0, std::string* events = nullptr);
    uint64_t GameMs() const { return m_gameMs; }

private:
    struct KartState { int air = 0, turbo = 0, respawn = 0, lap = 0, weapon = 0, slide = 0, teleport = 0, nonfinite = 0; };
    unsigned m_period;
    uint64_t m_gameMs = 0;
    uint64_t m_nextMs;
    int m_frames = 0, m_min = 0, m_max = 0, m_zero = 0;
    int64_t m_sum = 0;
    int64_t m_particleSum = 0;
    bool m_raceStarted = false;
    std::map<int, KartState> m_karts;
    std::vector<int> m_items, m_life, m_tiles;
    bool m_tilesSeen = false;
};

} }
