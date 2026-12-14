// Hook points in the decomp sources (src/), by name. See README.md, "Hook-point rules".
//
// A hook in src/ is always:
//
//     #ifdef PMR_ENHANCED   // ENH-HOOK: <name> (enhancements/<file>)
//         ...call into enhancements/...
//     #else
//         ...the original source, unchanged...
//     #endif
//
// The matching build (MSVC 7.1, config/build.json) never defines PMR_ENHANCED and never sees
// this directory, so check.py keeps reporting the same result. `grep -rn "ENH-HOOK" src/` lists
// all hooks; the names below must match the tags.
//
// The hooks are kept as patches against the decomp sources in enhancements/hooks/ (applied by
// hooks.py when the game tree is built); they call the functions in game/HookApi.h.
#pragma once

#ifndef PMR_ENHANCED
#error "enhancements/ is only compiled in the enhanced build (PMR_ENHANCED); the matching build must not include it"
#endif

namespace pmr { namespace enh { namespace hooks {

// name                      where (decomp)                                              address
// platform-main             WinMain_47CF20, src/PMR/range3/gs_0046B000.cpp              0x0047CF20
// settings-defaults         WinMain_47CF20 / LoadDisplaySettings_47C950                0x0047CF20, 0x0047C950
// window-create             CreateWindows_47CAB0, src/PMR/range3/unit_00470000.cpp      0x0047CAB0
// gl-context                Display4BF480::Init, src/PMR/big34/gs_big34.cpp             0x004BF480
// window-events             WndProc_47CBC0 (not decompiled yet)                         0x0047CBC0
// display-resize            C4B8940::Set / Display4B8790::ApplyMode                     0x004B8940, 0x004B8A10
// aspect-0.75               0.75f in CreateWindows_47CAB0                               0x0047CAB0
// widescreen-var            case 0x6F in GameSettings_Process::SetCodeVariable          0x00445AC0
// view-fov                  Gfx::Viewport::SetProjectionAngle                           0x004B9B80
// hud-scale                 Cam4B9470::SetRect (uniform logical scale)                  0x004B9470
// hud-origin                2D draw routines (640x480 box centred in the view)          0x004BF8C0, 0x004BF9E0, 0x004BFC90, 0x004BFF30
// hud-draw                  InterfaceObject::Render (anchor per object and group)    0x00474780
// split-screen-layout       State_Game::InitGame                                        0x00417CC0
// split-screen-views        C45C380::SetLayout                                          0x0045C380
// split-screen-hud          Thing_PMR_Kart::GetInterfaceOffsets / Move_Internal         0x004221A0, 0x00427AF0
// split-screen-menus        hud-draw: SetOffset interfaces anchored in their player's view 0x00474780
// logo-skip                 InterfaceManager_Process::MoveInterface (timed screens)     0x00457D10
// movie-skip                State_Movie::Heartbeat                                      0x0041C7C0
// sequence-skip             ActionManager_Process::ChangeMode area                      0x00437B20
// frame-timer               WaitFrame_47D480, writer of g_frameMs_869B6C                0x0047D480
// game-loop                 Game::Loop                                                  0x00406DE0
// interp-state              Thing / camera transform updates                            0x00427AF0...
// input-devices             DirectInput devices, src/PMR/range3/unit_00478400.cpp       0x00478400...
// force-feedback            IO::InputManager::FF*, ForceFeedback_Process                0x00475F30...
// button-maps               ButtonMapRead / GameSettings_Process::ButtonMapSection_     0x004459C0, 0x0046AB90
// four-players              ButtonMapSection_ (groups 0-7 per player), DeviceAttached   0x0046AB90, 0x00413AF0
//                           (map per set), InputManager Create_ (keyboard in sets 0-3), 0x00476660, 0x00444CF0
//                           CreateButtonMaps (no built-in defaults), SetLayout case 4   0x0045C380, 0x0045C230
//                           (overview view 4), SetPlayerMode (no listener), State_Game  0x00417CC0, 0x00419A40
//                           InitGame / Heartbeat (overview camera)
// glyph-resolve             Gfx::Text::Print_ / PrintBlt_ / GetPrintSize_, '{' / '}'    0x004B6C30, 0x004B6760, 0x004B6A20
// code-variables            GameSettings_Process::SetCodeVariable / GetCodeVariable     0x00445AC0, 0x00446240
// interface-overlay         InterfaceManager_Process::CreateInterface (page substitution) 0x004577E0
// cpu-roster                State_ProgressionManager::LoadWorldProcess, state 7 (CPU karts) 0x0041C9F0
// character-lock            case 0x82E in GameSettings_Process_Game::SetCodeVariable_Internal 0x004108C0
// psp-unlocks               cup-gold unlocks in State_Game::Heartbeat                   0x00419A40
// content-unlocks           game/Unlocks.h rules after a gold and after LoadProfile      0x00419A40, 0x004455F0
// content-path              OpenFile_475000: converted packs (content/packs) first       0x00475000
// movie-player              FMVideo::InitMovie / Heartbeat, ReleaseMovie in State_Movie  0x0041C930, 0x0041C940, 0x0041C7C0
// platform-branch           interface conditions on code variable 0x258 (PSP menu items) 0x00455CE0, 0x00456230
// save-root                 SetSaveRoot_4762D0 call in WinMain_47CF20                   0x0047CF20
// files                     OpenFile_475000                                             0x00475000
// audio-backend             src/lib4ad/sound_fmod.cpp                                   0x004AD916...
// audio-volume              music / SFX 0..100 (game/AudioVolume.h): Set/GetCodeVariable  0x00445AC0, 0x00446240,
//                           0xCF / 0xD0, ProcessAdded + LoadProfile (profile percent),   0x004450A0, 0x004455F0,
//                           ButtonAction 22 / 23 (steps), ProcessInput (key repeat),     0x00458F60, 0x00456370,
//                           AudioLib_SetMasterVolume_ (the gain to our mixer)            0x004ADECE
// split-screen-content      2-4 players keep the 1-player world (game/SplitScreenContent.h): 0x004845E0, 0x0045BD20,
//                           destructible LOD / preview, GX emitter step, kart detail       0x00463D50, 0x00426080,
//                           range, the race's kart limit, the level logic's human count   0x0041C9F0, 0x004524A0,
//                           (Triggers_Process TestConditions / TestValueCheck)           0x004512C0
// (network)                 no hook: net/RtimeStub.cpp defines the RTIME SDK entry points 0x004D16C0...

} } }
