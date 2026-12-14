# Hook patches

The game-side half of the enhancements: small edits to the decomp sources, each inside
`#ifdef PMR_ENHANCED` with the original code as the `#else` branch, that call into
`enhancements/` through one header, [game/HookApi.h](../game/HookApi.h). They are kept as
patches; the published `src/` stays the matching source. The native game build
(`-DPMR_GAME=ON`) applies them to a copy of the sources (`port/game_tree.py`, which runs
`hooks.py apply`). The rules a hook follows are in
[the main README](../README.md#hook-point-rules).

| File | What it does |
| --- | --- |
| `00-includes.patch` | The HookApi include for every file the hook sets touch. |
| `01-platform-main.patch` | Start directly on SDL3: entry point, start-up checks, save root, message loop, file paths; no pack is released while the loading thread still reads it. |
| `02-window-and-resize.patch` | SDL3 window and GL context, window-shaped aspect, live resize. |
| `03-widescreen-fov.patch` | Hor+ / Vert+ projection per view; the widescreen option no longer forces 16:9 / 4:3; the logic keeps the original's 4:3 culling. |
| `04-split-screen.patch` | Left/right two-player split (enhanced default) with the quarter HUD in each half. |
| `05-frame-timing.patch` | Frame wait without busy-waiting, frame cap; Off and caps above 60 draw at the cap, blended between logic steps, while the logic keeps the 60 setting's fixed 17 ms step. |
| `06-input.patch` | Keyboard and gamepads through SDL3, hot-plug, rumble. |
| `07-options-code-variables.patch` | Enhancement settings as code variables 0xE000-0xE0FF for the Options menu. |
| `08-hud-anchoring.patch` | HUD and menus keep their shape: uniform 2D scale, centred 640x480 box, objects anchored to their edges. |
| `09-intro-skip.patch` | Any key or button skips logo screens and movies; one press during boot skips every boot screen up to the title (they still play by default). |
| `10-options-overlay.patch` | Enhancement pages in the Options menu: a registered page is created in place of the original. |
| `11-cpu-roster.patch` | Every unlocked character can race as a CPU opponent (random free AI kart per slot; locked ones stay out). |
| `12-psp-characters.patch` | Mappy and Mr. Driller can be unlocked as on the PSP (no forced lock; gold in all five cups on Normal / Hard); the definitive unlock rules run against the installed content after every gold. |
| `13-audio.patch` | FMOD 3 replaced by our mixer on the platform's audio stream (no fmod.dll). |
| `14-four-players.patch` | Four local players: one keyboard and one controller map per player, the keyboard in every input set, no built-in defaults; three players get a race overview in the fourth quarter. |
| `15-glyph-resolve.patch` | Button prompts follow the player's device: '{' / '}' become the bound button's generated glyph image or its label (in the prompt fonts only: the text fonts' '{' is the registered mark). |
| `16-movie-player.patch` | The intro movie plays where the PSP plays it (State_Movie through FMVideo); not installed = nothing shown, no message. |
| `17-definitive-content.patch` | Definitive content: the unlock rules run when a profile loads, so content added later unlocks at once. |
| `18-platform-branch.patch` | The menu entries of the PSP content (Challenges, Letter Hunt, Clockbuster, arenas 3-4, the 16th level, the four-race Classic Cup, Mappy / Mr. Driller) from the interface's own PSP branch, element by element. |
| `19-languages.patch` | The PSP's French, German, Italian and Spanish text in the menus, with the PSP fonts' accented letters (Definitive mode, PSP languages imported). |
| `20-dev-probe.patch` | Developer builds only (PMR_ENH_DEVELOPER): a fixed random seed (PMR_ENH_SEED) and a per-frame race state probe (PMR_ENH_PROBE) for the frame-rate tests; release builds compile none of it. |
| `21-audio-volume.patch` | Music and SFX volume 0..100 in steps of 5 on a perceptual curve (default 50), held left / right repeats; the profile keeps the original's linear percent (game/AudioVolume.h). |
| `22-cheats.patch` | Cheats (Options > Enhancements > Cheats, game/Cheats.h): unlocks as a runtime answer to the game's lock questions (the save is never changed). |
| `23-split-screen-content.patch` | Split-screen content (Options > Enhancements > Frame Rate, game/SplitScreenContent.h): with 2-4 players the world keeps, spawns and runs what it does with one (draw distances, update steps, kart detail range, 8 karts, the level logic's player-count scenery cuts); Reduced and Original mode keep the original's cuts. |
| `hooks.py` | The hook definitions and the generator of the patches above |

The network needs no patch: the enhanced build links [net/RtimeStub.cpp](../net/RtimeStub.cpp)
(every RTIME SDK entry point the game calls, reporting "no network"); `python3 -I
enhancements/net/rtime_entry_points.py check <decomp>` checks that it covers every SDK function
the decomp declares. GLU needs none either (`gfx/GluApi.cpp` defines the GLU names).

```bash
# in the repository root (or the decomp repository)
python3 -I enhancements/hooks/hooks.py apply . <dest>     # every hook set: the patched files into <dest>
git apply enhancements/hooks/00-includes.patch            # or one set by hand: 00-includes first,
git apply enhancements/hooks/05-frame-timing.patch        # then the set
# after the decomp moved or renamed code (hooks are found by function address and anchor text)
python3 -I enhancements/hooks/hooks.py check    <root>    # every hook set still applies
python3 -I enhancements/hooks/hooks.py generate <root>    # rewrite the patches
python3 -I enhancements/hooks/hooks.py table    <root>    # the table below
```

## How hooks.py finds a hook

Each hook names its function by address: the file is the one with that `// FUNCTION: PMR 0x...`
annotation (so a function that moves to another file is followed), and every anchor is searched
only inside that function. Anchors are exact lines or regular expressions (`R(...)`, where the
decomp renames globals, members or casts), or the function's own braces (`OPEN`, `END`, `BODY`);
new helpers go before a function's annotation comment (`FN(addr)`). `check` also looks up every
global, member and address-named function the enhanced code uses (`g_*`, `m_*`, `*_XXXXXX`) in the
patched file, so a rename that would only break the enhanced compile fails the check too.

Every inserted block is followed by a `#line` mark (`// ENH-LINE`), so the original lines after it
keep their numbers: the engine's debug `new (__FILE__, __LINE__)` puts line numbers into the code.

`button-maps` needs no source change: `hooks::Startup` writes the `[ButtonMap ...]` sections of
Settings.ini from the bindings before `Game::Init` reads them, and a rebinding in game reaches the
engine at once (`EnhReloadButtonMaps` / `EnhReattachButtonMaps`, patch 14).

## Hooks in the patches

Generated by `hooks.py table`. The address is the key `hooks.py` finds the function by.

| Patch | Source file | Function (address) | ENH-HOOK |
| --- | --- | --- | --- |
| 01 | `src/PMR/range3/gs_0046B000.cpp` | WinMain; main (new); OpenFile_475000 (0x0047CF20, 0x00475000) | platform-main, settings-defaults, save-root, files, content-path |
| 01 | `src/PMR/Win32/GameSettings_Process_Game_.cpp` | LoadSettings (Game::Init: Settings.ini) (0x00413C70) | save-root |
| 01 | `src/BSLibs/Engine/Processes/FileStreaming_Process.cpp` | FileStreaming_Process::ReleaseAllDataPacks (0x00467B60) | quit-while-loading |
| 02 | `src/PMR/range3/unit_00470000.cpp` | CreateWindows_47CAB0 (0x0047CAB0) | aspect-0.75, window-create |
| 02 | `src/BSLibs/Display/PC/Display_GL.cpp` | Display4BF480::Init (Gfx::Display_GL, GL context set-up); Gfx::Display_GL::~Display_GL, _SwapBuffers, SetFocus (0x004BF480, 0x004BF350, 0x004BF2E0, 0x004BF460) | gl-context |
| 02 | `src/BSLibs/Display/Viewport.cpp` | EnhSetViewIndex (new, before Gfx::Viewport::Viewport) (0x004B9ED0) | gl-context |
| 02 | `src/BSLibs/Display/Display.cpp` | EnhApplyDisplayResize (new, after Gfx::Display::Event_EndScene) (0x004B8A10) | display-resize |
| 02 | `src/BSLibs/Engine/Processes/ViewManager_Process.cpp` | ViewManager_Process::SetPlayerMode (the screen layout); EnhRelayoutViews (new) (0x0045C380) | split-screen-views |
| 02 | `src/PMR/Game.cpp` | Game::Loop (0x00406DE0) | display-resize, split-screen-views |
| 03 | `src/BSLibs/Display/Viewport.cpp` | Gfx::Viewport::SetProjectionAngle (0x004B9B80) | view-fov |
| 03 | `src/BSLibs/Display/Viewport.cpp` | Gfx::Viewport::BuildViewFrustum, BuildWorldToScreenMatrix_, WorldTo2DSpace (0x004B9740, 0x004B9590, 0x004B90D0) | view-frustum, view-2d-extent |
| 03 | `src/BSLibs/Engine/Processes/Coronas_Process.cpp` | Coronas_Process::Render (0x00469D80) | view-2d-extent |
| 03 | `src/PMR/agents/r2_439100.cpp` | Thing_Base::DrawStatelessSlaves (corona slaves) (0x00439100) | view-2d-extent |
| 03 | `src/PMR/range2/unit_00440000.cpp` | Motion::DrawStatelessSlaves (corona slaves) (0x00448B80) | view-2d-extent |
| 03 | `src/BSLibs/Engine/Things/Thing_Attach.cpp` | Thing_Attach::DrawCorona (0x00482240) | view-2d-extent |
| 03 | `src/BSLibs/Display/Viewport.cpp` | Gfx::Viewport::FrustumSphereTest, BuildViewFrustum, Viewport; EnhLogicFrustum (new) (0x004B8E80, 0x004B9740, 0x004B9ED0) | logic-frustum |
| 03 | `src/BSLibs/Engine/Processes/Thing_Base.cpp` | Thing_Base::Draw, SlaveDraw, Release; EnhDrawOnly, EnhKeepThing, EnhGiveBackThing (new) (0x0043A640, 0x0043B4D0, 0x0043C9D0) | logic-frustum |
| 03 | `src/BSLibs/Engine/Core/Random.cpp` | EnhRandomKeep (new, after RandomAdd) (0x0049D320) | logic-frustum |
| 03 | `src/BSLibs/Engine/Processes/ThingManager_Process.cpp` | ThingManager_Process::Render (the original's gather for the logic; the drawn frustum's extra Things draw-only) (0x0043F5D0) | logic-frustum |
| 03 | `src/BSLibs/Engine/Processes/Tiles_Process.cpp` | Tiles_Process::RenderQuadrantManagedTile, the destructible preview's frustum test (0x0045BD20) | logic-frustum |
| 03 | `src/PMR/range1/unit_00420000.cpp` | Thing_PMR_Kart::Draw_Internal (a kart the logic did not pose is posed draw-only for its draw) (0x004292D0) | logic-frustum |
| 03 | `src/PMR/big12/Kart_Update.cpp` | EnhKartDrawPose, EnhKartDrawPoseEnd (new, after Thing_PMR_Kart::Move_Internal) (0x00427AF0) | logic-frustum |
| 03 | `src/PMR/big12/Settings.cpp` | GameSettings_Process::SetCodeVariable / GetCodeVariable, case 0x6F (0x00445AC0, 0x00446240) | widescreen-var |
| 03 | `src/PMR/range2/gs_range2.cpp` | GameSettings_Process::LoadProfile, the profile's widescreen aspect (0x004455F0) | widescreen-var |
| 04 | `src/PMR/State_Game.cpp` | State_Game::InitGame (decomp State_Game_2) (0x00417CC0) | split-screen-layout |
| 04 | `src/PMR/range1/unit_00420000.cpp` | Thing_PMR_Kart::GetInterfaceOffsets (decomp Thing_PMR_Kart_26) (0x004221A0) | split-screen-hud |
| 05 | `src/BSLibs/Core/Win32/TimeHandler_.cpp` | TimeHandler_Throttle (PSP name; the frame wait) (0x0047D480) | frame-timer |
| 05 | `src/BSLibs/Core/Win32/TimeHandler_.cpp` | TimeHandler_Init, TimeHandler_Heartbeat (PSP names) (0x0047D180, 0x0047D1C0) | frame-timer |
| 05 | `src/PMR/Game.cpp` | Game::Loop (0x00406DE0) | game-loop |
| 05 | `src/PMR/State_Game.cpp` | State_Game::Heartbeat (its draw); EnhStateGameDrawOnly (new) (0x00419A40) | interp-state, game-loop |
| 05 | `src/BSLibs/Engine/Core/Random.cpp` | EnhRandomState (new, after RandomNumberGenerator_GetRandomFloat) (0x0049D2F0) | game-loop |
| 05 | `src/PMR/range2/unit_00440000.cpp` | World_Process::World_Render (0x0044C560) | game-loop |
| 05 | `src/PMR/range4/unit_004B2000.cpp` | EnhIntervalState (new, after sbi::DistributedInterval's Reset) (0x004B32D0) | game-loop |
| 05 | `src/BSLibs/Display/GFX.cpp` | EnhInterpolateCameras (new, after Gfx::GFX_Base::GetCameraPosition(Gfx::ViewIndex)) (0x004B43D0) | interp-state |
| 05 | `src/BSLibs/Engine/Processes/ThingManager_Process.cpp` | ThingManager_Process::Render (0x0043F5D0) | interp-state |
| 05 | `src/BSLibs/Display/SceneManager.cpp` | Gfx::SceneManager::DrawShape (the four that record a shape state) (0x004BBE90, 0x004BC000, 0x004BC090, 0x004BC120) | interp-state |
| 05 | `src/BSLibs/Display/ShaderManager.cpp` | Gfx::ShaderManager::_DrawSceneSky, _DrawSceneOpaque, _DrawSceneShadows, _DrawSceneAlpha (0x004C3C70, 0x004C3DC0, 0x004C3E50, 0x004C3ED0) | interp-state |
| 05 | `src/BSLibs/Display/PC/ShaderManager_GL.cpp` | Gfx::ShaderManager_GL::_Draw_Shadow (0x004C0D10) | interp-state |
| 06 | `src/PMR/range3/unit_00478400.cpp` | IO::KeyboardDI::Poll, C4785E0::EnumDevices, IO::JoystickDI::Update, IO::JoystickDI::FFStartConstant / FFDestroyEffect / FFStartPeriodic / FFStartCondition / FFStopEffect / FFIsPlaying (0x00477570, 0x004786E0, 0x00477870, 0x00477F50, 0x00477E70, 0x004780A0, 0x00478230, 0x00478380, 0x004783B0) | input-devices, force-feedback |
| 06 | `src/PMR/range3/gs_0046B000.cpp` | IO::JoystickDI::FFCreateEffect (0x00477C40) | force-feedback |
| 07 | `src/PMR/big12/Settings.cpp` | GameSettings_Process::SetCodeVariable / GetCodeVariable (0x00445AC0, 0x00446240) | code-variables |
| 08 | `src/BSLibs/Display/Viewport.cpp` | Gfx::Viewport::SetSize (the logical scales) (0x004B9470) | hud-scale |
| 08 | `src/BSLibs/Display/PC/Interface_PC.cpp` | EnhLogicalOrigin (new); Gfx::Interface_PC::DrawTriFan, DrawLine, DrawQuadS, DrawBitBlt (0x004BFF30, 0x004BF8C0, 0x004BFC90, 0x004BF9E0) | hud-origin |
| 08 | `src/BSLibs/Display/Text.cpp` | Gfx::Text::Text(const Gfx::Text&) (the screen-unit copy Print draws) (0x004B66A0) | hud-origin |
| 08 | `src/BSLibs/Engine/Processes/InterfaceObject.cpp` | EnhHudBegin / EnhHudEnd, EnhRaceMap, EnhRadar*, EnhBlipMapApply, EnhTextScale (new); InterfaceObject::RenderText, InterfaceObject::DrawMapBlip, InterfaceObject::DrawRadar, InterfaceObject::Render (0x0046D960, 0x004706C0, 0x00473B60, 0x00474780) | hud-draw, split-screen-menus |
| 08 | `src/PMR/range2b/script_00454370.cpp` | InterfaceManager_Process::DrawEmitter (0x00454A00) | hud-draw |
| 09 | `src/PMR/range2b/gs_range2b.cpp` | EnhOnlyInterface (new); InterfaceManager_Process::MoveInterface (0x00457D10) | logo-skip |
| 09 | `src/PMR/State_Movie.cpp` | State_Movie::Heartbeat (0x0041C7C0) | movie-skip |
| 09 | `src/PMR/State_TitleScreen.cpp` | State_TitleScreen::Initialize (0x0041E560) | title-start |
| 10 | `src/PMR/range2b/gs_range2b.cpp` | InterfaceManager_Process::CreateInterface (0x004577E0) | interface-overlay |
| 10 | `src/BSLibs/Engine/Core/DataGamePackLoad_Base.cpp` | DataPack_Base::ReleaseDataPack (0x004A3880) | interface-overlay |
| 11 | `src/PMR/agents/r11_gs.cpp` | State_ProgressionManager::LoadWorldProcess, state 7 (the CPU karts) (0x0041C9F0) | cpu-roster |
| 12 | `src/PMR/GameSettings_Process_Game.cpp` | GameSettings_Process_Game::SetCodeVariable_Internal, case 0x82E (0x004108C0) | character-lock |
| 12 | `src/PMR/GameSettings_Process_Game.cpp` | GameSettings_Process_Game::GetMEMCARD_CHARACTER_LOCKED_MODE (0x0040E6D0) | character-lock |
| 12 | `src/PMR/GameSettings_Process_Game.cpp` | GameSettings_Process_Game::GetCV_1P_CHAR_SELECTION_WHEEL_CHARACTER_LOCKED (0x0040E700) | wheel-slots |
| 12 | `src/BSLibs/Engine/Processes/FileStreaming_Process.cpp` | EnhKartPackLoad / EnhKartPackScript / EnhKartPackRelease (new); static DataPack_PTR::Init (0x004678B0) | wheel-models |
| 12 | `src/PMR/range2b/gs_range2b.cpp` | InterfaceManager_Process::ReleaseInterface (0x00456E90) | wheel-models |
| 12 | `src/PMR/State_Game.cpp` | State_Game::Heartbeat, cup-gold character unlocks (0x00419A40) | psp-unlocks, content-unlocks |
| 13 | `src/BSLibs/Audio/Win32/fmod.h` | the fmod.dll import declarations (used by the Win32 audio units, 0x004AD916..0x004AE455) (0x004F3660..0x004F36DE) | audio-backend |
| 14 | `src/BSLibs/Engine/Processes/Win32/GameSettings_Process_.cpp` | GameSettings_Process::ButtonMapSection_ (0x0046AB90) | four-players |
| 14 | `src/PMR/agents/b3_GameSettings.cpp` | EnhReloadButtonMaps (new, after GameSettings_Process::ButtonMapPair) (0x004459C0) | four-players |
| 14 | `src/PMR/Win32/GameSettings_Process_Game_.cpp` | EnhReattachButtonMaps (new); GameSettings_Process_Game::DeviceAttached (0x00413AF0) | four-players |
| 14 | `src/PMR/agents/w5_InputManager.cpp` | IO::InputManagerPC::Create_ (PSP IO::InputManagerPSP::Create_) (0x00476660) | four-players |
| 14 | `src/PMR/range2/unit_00440000.cpp` | GameSettings_Process::CreateButtonMaps (0x00444CF0) | four-players |
| 14 | `src/PMR/Game.cpp` | Game::Loop (0x00406DE0) | four-players |
| 14 | `src/PMR/big12/Settings.cpp` | GameSettings_Process::GetCodeVariable, case 0xD3 (0x00446240) | four-players |
| 14 | `src/PMR/range2/unit_00450000.cpp` | InterfaceManager_Process::ValueCheck (decomp TestCond) (0x00456230) | four-players |
| 14 | `src/BSLibs/Engine/Processes/ViewManager_Process.cpp` | ViewManager_Process::Heartbeat (0x0045CAF0) | four-players |
| 14 | `src/BSLibs/Engine/Processes/ViewManager_Process.cpp` | ViewManager_Process::SetPlayerMode, case 4 (three players) (0x0045C380) | four-players |
| 14 | `src/BSLibs/Engine/Processes/ViewManager_Process.cpp` | ViewManager_Process::CreateCamera (0x0045C230) | four-players |
| 14 | `src/PMR/agents/b2_PMRKartCamera.cpp` | PMRKartCamera::GetInactiveObject (the kart camera pool) (0x0042C3F0) | four-players |
| 14 | `src/PMR/State_Game.cpp` | State_Game::InitGame (decomp State_Game_2) (0x00417CC0) | four-players |
| 14 | `src/PMR/State_Game.cpp` | EnhOverviewFollow (new); State_Game::Heartbeat (0x00419A40) | four-players |
| 15 | `src/BSLibs/Display/Text.cpp` | Gfx::Text::Print_ (0x004B6C30) | glyph-resolve |
| 15 | `src/BSLibs/Display/Text.cpp` | Gfx::Text::PrintBlt_ (bitmap fonts) (0x004B6760) | glyph-resolve |
| 15 | `src/BSLibs/Display/Text.cpp` | Gfx::Text::GetPrintSize_ (0x004B6A20) | glyph-resolve |
| 15 | `src/BSLibs/Display/FontManager.cpp` | Gfx::FontManager::Remove (0x004BE3E0) | glyph-resolve |
| 15 | `src/BSLibs/Display/FontManager.cpp` | Gfx::FontManager::Add (pack-header font) (0x004BE380) | glyph-resolve |
| 15 | `src/BSLibs/Display/FontManager.cpp` | Gfx::FontManager::Reset (0x004BE010) | glyph-resolve |
| 16 | `src/PMR/State_Movie.cpp` | FMVideo::InitMovie, FMVideo::Heartbeat (the PC's empty movie player) (0x0041C930, 0x0041C940) | movie-player |
| 16 | `src/PMR/State_Movie.cpp` | State_Movie::Heartbeat, the ReleaseMovie call (0x0041C7C0) | movie-player |
| 17 | `src/PMR/range2/gs_range2.cpp` | GameSettings_Process::LoadProfile (0x004455F0) | content-unlocks |
| 18 | `src/PMR/big12/ScriptMgr_EvalPart.cpp` | InterfaceManager_Process::CheckConditions (0x00455CE0) | platform-branch |
| 18 | `src/PMR/range2/unit_00450000.cpp` | InterfaceManager_Process::ValueCheck (decomp TestCond) (0x00456230) | platform-branch |
| 18 | `src/BSLibs/Engine/Processes/InterfaceObject.cpp` | InterfaceObject::Initialize (0x00471200) | platform-branch |
| 19 | `src/BSLibs/Engine/Processes/InterfaceObject.cpp` | InterfaceObject::SetText (0x0046E3A0) | languages |
| 19 | `src/BSLibs/Display/FontManager.cpp` | Gfx::FontManager::Add (0x004BE030) | languages |
| 19 | `src/BSLibs/Display/TextureManager.cpp` | Gfx::TextureManager::Load (0x004BA420) | languages |
| 20 | `src/BSLibs/Engine/Core/Random.cpp` | RandomNumberGenerator_Init (0x0049D4A0) | dev-probe |
| 20 | `src/PMR/State_Game.cpp` | State_Game::Heartbeat (0x00419A40) | dev-probe |
| 21 | `src/PMR/big12/Settings.cpp` | GameSettings_Process::SetCodeVariable / GetCodeVariable, case 0xCF / 0xD0 (0x00445AC0, 0x00446240) | audio-volume |
| 21 | `src/PMR/agents/r3_004450A0.cpp` | GameSettings_Process::ProcessAdded, a fresh profile's volumes from Settings.ini (0x004450A0) | audio-volume |
| 21 | `src/PMR/range2/gs_range2.cpp` | GameSettings_Process::LoadProfile, the loaded save's volumes (0x004455F0) | audio-volume |
| 21 | `src/PMR/range2b/gs_range2b.cpp` | InterfaceManager_Process::ButtonAction, actions 22 / 23 (music / SFX volume) (0x00458F60) | audio-volume |
| 21 | `src/PMR/range2b/script_00454370.cpp` | InterfaceManager_Process::ProcessInput (0x00456370) | audio-volume |
| 21 | `src/BSLibs/Audio/Win32/AudioLib_.cpp` | AudioLib_SetMasterVolume_ (0x004ADECE) | audio-volume |
| 22 | `src/PMR/big12/Settings.cpp` | EnhRealCodeVariable (new); GameSettings_Process::GetCodeVariable, the codes of GetCodeVariable_Internal (0x00446240) | cheats |
| 22 | `src/PMR/State_Game.cpp` | State_Game::Heartbeat, the race results (0x00419A40) | cheats |
| 23 | `src/BSLibs/Engine/Things/Thing_Destructible.cpp` | Thing_Destructible::Move_Internal, the draw-distance test (0x004845E0) | split-screen-content |
| 23 | `src/BSLibs/Engine/Processes/Tiles_Process.cpp` | Tiles_Process::RenderQuadrantManagedTile, the destructible preview's radius (0x0045BD20) | split-screen-content |
| 23 | `src/PMR/range2/unit_00460000.cpp` | Particles_Process::MoveParticleGX, the emitter's update step (0x00463D50) | split-screen-content |
| 23 | `src/PMR/big12/Kart_UpdateMain.cpp` | Thing_PMR_Kart::PreMove_Internal, the near-camera detail range (0x00426080) | split-screen-content |
| 23 | `src/PMR/agents/r11_gs.cpp` | State_ProgressionManager::LoadWorldProcess, state 7 (the race's kart limit) (0x0041C9F0) | split-screen-content |
| 23 | `src/PMR/range2b/triggers_004526C0.cpp` | Triggers_Process::TestConditions / TestValueCheck, the level logic's human count (0x004524A0) | split-screen-content |
