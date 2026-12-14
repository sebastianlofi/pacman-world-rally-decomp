// One gamepad's state, independent of SDL (filled by input/sdl3/GamepadsSDL3, read by the
// engine-facing conversion in input/EngineInput.h and by the tests).
#pragma once

#include "input/ControllerFamily.h"
#include "input/Glyphs.h"
#include "input/PadButton.h"

#include <cstdint>

namespace pmr { namespace enh {

struct PadState
{
    bool connected = false;
    uint32_t id = 0;                         // this connection (SDL instance id; a re-plugged or swapped pad gets a new one)
    ControllerInfo info;
    uint16_t vendor = 0, product = 0;
    uint64_t steamHandle = 0;                // != 0: Steam Input's virtual gamepad (SDL_GetGamepadSteamHandle)
    char name[64] = {};
    bool hidapi = false;                     // read by SDL's HIDAPI driver (not IOKit / GameController / evdev / XInput)
    bool buttons[kPadButtonCount] = {};      // positional; LeftTrigger / RightTrigger from the axes
    float axes[kPadAxisCount] = {};          // sticks -1..1 (Y down positive), triggers 0..1
    FaceLabel faceLabels[4] = {};            // printed labels of South / East / West / North (SDL3)
};

} }
