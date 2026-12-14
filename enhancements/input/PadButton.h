// Logical (positional) gamepad buttons and axes, independent of SDL. The numbering is also the
// button index the enhanced gamepad device reports to the engine's IO::InputSet, so the engine's
// existing button maps ([ButtonMap Joystick<n>]) work unchanged with these numbers.
// Face buttons are positional (South = bottom of the diamond), like SDL3's gamepad API.
#pragma once

namespace pmr { namespace enh {

enum class PadButton : int
{
    South = 0,       // Xbox A, PlayStation Cross, Nintendo B, GameCube A
    East,            // Xbox B, PlayStation Circle, Nintendo A, GameCube X
    West,            // Xbox X, PlayStation Square, Nintendo Y, GameCube B
    North,           // Xbox Y, PlayStation Triangle, Nintendo X, GameCube Y
    Back,            // View / Share / Create / Minus
    Guide,
    Start,           // Menu / Options / Plus
    LeftStick,
    RightStick,
    LeftShoulder,    // LB / L1 / L
    RightShoulder,   // RB / R1 / R
    DpadUp,
    DpadDown,
    DpadLeft,
    DpadRight,
    Misc1,           // Share (Series), Mic (PS5), Capture (Switch)
    RightPaddle1,    // back grips / paddles (Steam Controller, Steam Deck R4/R5, Elite)
    LeftPaddle1,
    RightPaddle2,
    LeftPaddle2,
    Touchpad,
    // Triggers as buttons (threshold), so they can be bound like the original's joystick buttons.
    LeftTrigger,     // LT / L2 / ZL
    RightTrigger,    // RT / R2 / ZR
    Count
};

enum class PadAxis : int
{
    LeftX = 0,
    LeftY,
    RightX,
    RightY,
    LeftTrigger,
    RightTrigger,
    Count
};

const int kPadButtonCount = (int)PadButton::Count;
const int kPadAxisCount = (int)PadAxis::Count;

// Stable config names ("South", "RightTrigger", ...). Null for out-of-range values.
const char* PadButtonName(PadButton b);
const char* PadAxisName(PadAxis a);
// Case-insensitive; false if unknown.
bool PadButtonFromName(const char* name, PadButton* out);
bool PadAxisFromName(const char* name, PadAxis* out);

} }
