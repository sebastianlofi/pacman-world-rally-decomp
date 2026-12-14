// CPU opponents: which karts the AI drives (always on in the enhanced build).
//
// The original (State_ProgressionManager::LoadWorldProcess, PC 0x0041C9F0, state 7; the same code
// on the PSP at 0x0001DE64, GameCube and PS2) lists the kart pack's entries sorted by their
// directory word +0x10, which is the entry's byte size (FileStreaming_Process::GetDataPackIDs,
// sort type 2), marks the human players' karts and every character whose code variable 0x82E
// reads 1 (locked) as taken, and then gives each CPU slot the FIRST free AI kart (ids 101-116)
// in that order. The CPU field is therefore always the same few characters: the smallest AI kart
// packs (on the PC, with Pac-Man as the human and nothing unlocked: Blinky, Inky, Pac-Devil,
// Erwin, Pinky, Pac-Man Jr., Clyde; Ms. Pac-Man, Spooky and Toc-Man never race as CPU).
//
// The enhanced build keeps everything except that order: the same exclusions (humans' karts,
// locked characters; network games unchanged) and the same fallback when there are more slots
// than free karts, but each slot draws a random free kart, so every unlocked character can be
// an opponent. Mappy (16) and Mr. Driller (14) take part once they are unlocked (hook set
// 12-psp-characters). No option: this is how the enhanced build always behaves.
#pragma once

#include <cstdint>

namespace pmr { namespace enh {

// ids / count: the kart pack's entry ids in the original's order (1-16 player karts, 101-116
// the AI versions). taken[i] != 0: entry i is not available (a human's kart or locked); updated
// for the karts handed out. Writes `slots` kart ids to `out`. `seed` comes from the game's own
// random generator (one draw per race), so a replay of the same seed gives the same field.
void PickCpuKarts(const uint32_t* ids, uint32_t count, char* taken, uint32_t slots, uint32_t* out, uint32_t seed);

// The draw itself, without the developer log (PickCpuKarts = this + game/DevLog.h's "cpu-roster" line).
void PickCpuKartsImpl(const uint32_t* ids, uint32_t count, char* taken, uint32_t slots, uint32_t* out, uint32_t seed);

// The original selection (first free AI kart in pack order), for tests and comparison.
void PickCpuKartsOriginal(const uint32_t* ids, uint32_t count, char* taken, uint32_t slots, uint32_t* out);

} }
