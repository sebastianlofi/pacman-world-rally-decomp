// Force feedback -> gamepad rumble.
//
// The original drives DirectInput effects: IO::InputManager::FFStartConstant / FFStartPeriodic /
// FFStartCondition (PSP names, PC 0x00476060 / 0x004760C0 / 0x00476130), the DIEFFECT setup in
// 0x004787F0 and neighbours (src/PMR/range3/unit_00478400.cpp), scheduled by
// ForceFeedback_Process (src/BSLibs/Engine/Processes/ForceFeedback_Process.cpp). Pads through
// SDL3 have two rumble motors (and trigger motors on some), so effects are mapped to motor
// strengths here.
//
// Hook (enhancements/hooks/06-input.patch, force-feedback): C478400::PlayConstantForce
// (0x00477F50) calls hooks::RumbleConstant, which sends RumbleFromConstant through
// SDL_RumbleGamepad. The periodic / condition effects (0x004788B0, 0x00478B10) are not hooked
// yet; RumbleFromPeriodic is ready for them.
#pragma once

#include <cstdint>

namespace pmr { namespace enh {

struct RumbleCommand
{
    uint16_t low = 0;        // low-frequency (left, heavy) motor 0..65535
    uint16_t high = 0;       // high-frequency (right, light) motor 0..65535
    uint32_t durationMs = 0; // 0 = until stopped (re-sent while the effect plays)
};

// DirectInput magnitudes are -10000..10000; `gain` is the player's rumble strength 0..1.
RumbleCommand RumbleFromConstant(int magnitude, uint32_t durationMs, float gain);
// Periodic effects: short periods feel like the light motor, long periods like the heavy one.
RumbleCommand RumbleFromPeriodic(int magnitude, uint32_t periodUs, uint32_t durationMs, float gain);

} }
