// The functions the hook points in the decomp sources call (enhancements/hooks/*.patch).
//
// This is the only enhancements header that game sources include, and only inside
// `#ifdef PMR_ENHANCED` blocks. It uses plain C types so it compiles in any game translation unit
// (no STL, no SDL, no game types). Implementations:
//   game/HookApi.cpp                   pure logic (pmr_enh_core): aspect, FOV, split screen,
//                                      code variables, paths, frame timing, prompt text
//   platform/sdl3/RuntimeSDL3.cpp      everything that needs the platform (pmr_enh_sdl3):
//                                      start-up, window, events, swap, keyboard, pads, rumble
// The hook names (ENH-HOOK tags) are listed in game/Hooks.h.
#pragma once

#ifndef PMR_ENHANCED
#error "game/HookApi.h is only included inside #ifdef PMR_ENHANCED blocks"
#endif

namespace pmr { namespace enh { namespace hooks {

// ---- platform-main, settings-defaults, save-root (01-platform-main.patch) --------------------
// Platform start-up in place of the D3D8 / colour-depth / sticky-keys checks of WinMain_47CF20:
// SDL3, enhancements.ini, the game folder (working directory), Settings.ini written from the
// settings when the launcher never ran, button maps regenerated. False = quit.
bool Startup(const char* cmdLine);
// The per-platform main() passes its arguments to WinMain_47CF20 as one command line (the game
// parses "-logfile", "-nosound", "-s WxH", "-b 16|32", "-w" from it).
const char* CommandLine(int argc, char** argv);
void Shutdown();
// Replaces SHGetSpecialFolderPathA(CSIDL_PERSONAL): the folder the game puts
// "Pac-Man World Rally\<profile>\*.sav" and Settings.ini in (the platform's user data folder).
const char* SaveRoot();
// Message loop replacement: handles window, keyboard and pad events. False = quit requested.
bool PumpEvents();
// OpenFile_475000: the game's path (backslashes, any case) -> an existing native path (reads) or
// a native path (writes). Returns `name` unchanged when nothing better is found.
const char* ResolveFilePath(const char* name, bool forWrite, char* buf, int bufSize);

// ---- window-create, gl-context, display-resize, aspect-0.75 (02-window-and-resize.patch) -----
// Creates the SDL3 window and GL context (Display4BF480::Init). Returns an opaque window handle
// (stored where the HWND was), null on failure. `bpp` is 16 or 32 as configured.
void* CreateGameWindow(int width, int height, int bpp, bool fullscreen);
void DestroyGameWindow();
// Gfx::Display_GL::_SwapBuffers (0x004BF2E0): SwapBuffers(m_dc). Draws the queued prompt glyph
// images first (glyph-resolve).
void Present();
// Display aspect the engine stores (height / width): the window's shape instead of 0.75.
float WindowAspect(int width, int height);
// Once per frame: a coalesced drawable resize to apply through Gfx::Display::Resize / _Resize
// (C4B8940::Set / Display4B8790::ApplyMode) and the split layout. False = nothing to do.
bool TakeDisplayResize(int* width, int* height, float* engineAspect);

// ---- widescreen-var, view-fov (03-widescreen-fov.patch) -------------------------------------
// Code variable 0x6F (Widescreen_Mode_On/Off): true = remember the value but leave the aspect
// to the window (enhanced: the window shape decides).
bool KeepWindowAspect();
// Gfx::Viewport::SetProjectionAngle: designed horizontal half-FOV (radians, for 4:3) and the
// view's size in pixels -> the half-FOV to store and the projection scales. False = use the
// original formula (e.g. a zero-size view).
bool ViewProjection(float designHalfFov43, int viewW, int viewH, float* halfFovX, float* scaleX, float* scaleY);
// Gfx::Viewport::BuildViewFrustum (0x004B9740, view-frustum): the side planes' half-angles of the projection drawn
// (the view's projection scales); a scale <= 0 (not set yet) falls back to the designed half-angle.
void FrustumHalfAngles(float designHalf, float scaleX, float scaleY, float* halfX, float* halfY);
// Gfx::Viewport::BuildWorldToScreenMatrix_ (0x004B9590, view-frustum): the x / y scales of WorldTo2DSpace's matrix,
// so its 640x480 coordinates are the ones the 2D draws use in that view (pixelsPerUnit = the view's 2D scale,
// m_screenScale; <= 0 = the per-axis 640 x 480 stretch).
void ScreenProjectionScales(float scaleX, float scaleY, int viewW, int viewH, float pixelsPerUnitX, float pixelsPerUnitY,
                            float* rowX, float* rowY);
// Gfx::Viewport::WorldTo2DSpace (0x004B90D0, view-2d-extent): the view that projects notes its size and 2D scale
// (pixelsPerUnit <= 0: ortho / screen-space views, the original 640 x 480); Screen2DBounds then gives the on-screen
// rectangle of that projection in its 2D units, { left, top, right, bottom }, for the screen tests right after it
// (coronas, flares, attached glows: Coronas_Process::Render, Motion / Thing_Base::DrawStatelessSlaves,
// Thing_Attach::DrawCorona). The original tests [0, 640] x [0, 480], the 4:3 band of a wide view.
void NoteScreen2DView(int viewW, int viewH, float pixelsPerUnitX, float pixelsPerUnitY);
void Screen2DBounds(float* bounds);

// ---- split-screen-layout, split-screen-hud (04-split-screen.patch) --------------------------
// State_Game::InitGame: view-manager layout for the number of human players (1, 2|3, 4, 5).
int SplitLayoutForPlayers(int humans);
// Thing_PMR_Kart::GetInterfaceOffsets: HUD style (1 full, 2 half, 3|4 quarter) and offset in
// 640x480 units for the stored layout and the view slot.
int SplitHudForSlot(int storedLayout, int slot, int* offsetX, int* offsetY);

// ---- four-players (14-four-players.patch) --------------------------------------------------------
// C45C380::SetLayout (0x0045C380), case 4 (three players): true = enable view 4 at the free
// bottom-right quarter for the race overview (setting "3 Player Fourth Screen"); the original
// leaves it off (black). State_Game::InitGame (0x00417CC0) then gives it a camera stack on a kart
// nobody drives, and State_Game::Heartbeat (0x00419A40) re-targets it with OverviewKartFor.
bool SplitOverviewView(int layout);
// The kart (1-based index into the race's players) the overview camera follows this frame:
// `positions` = race position per kart (0 = none / finished), `human` = driven by a local player.
int OverviewKartFor(const int* positions, const unsigned char* human, int count, unsigned nowMs);
// GameSettings_Process::ButtonMapSection_ (0x0046AB90): the binding group for a section name
// ("BUTTONMAP KEYBOARD3"): keyboards 1-4 -> groups 0-3, joysticks 1-4 -> groups 4-7 (one per
// player); -1 = not supported (the original's error path).
int ButtonMapGroup(const char* section);
// GameSettings_Process_Game::DeviceAttached (0x00413AF0): the binding group for a device of type
// `deviceType` (0 keyboard, 2 joystick) attached to input set `set`; -1 = none.
int ButtonMapForDevice(int set, int deviceType, const char* deviceName);
// IO::InputManager Create_ (0x00476660): how many input sets get the keyboard (original 2).
int KeyboardInputSets();
// GameSettings_Process::CreateButtonMaps (0x00444CF0): false = skip PMR.exe's built-in defaults.
bool UseBuiltInButtonMaps();
// GameSettings_Process::GetCodeVariable (0x00446240), case 0xD3 (the interface's `number_of_controllers`; original:
// IO::InputManager::ConnectedSeqInputSets, which reads 4 once every input set has the keyboard): the local players
// that have an input device, counted from player 1 while consecutive (game/SplitScreen.h LeadingPlayersWithDevices).
unsigned LocalPlayersWithDevices();
// Index of the build-type variable (code variable 0x25A) of the main menu page (Script_Interface `script`), -1 for
// any other page. On the main menu, Race goes to the number-of-players page when that variable is not 2 (the
// consoles' path; PC Gold builds skip it): InterfaceManager_Process::ValueCheck (0x00456230) lets it read 1 while
// two or more players have a device.
int InterfaceMultiplayerVar(const void* script);
int InterfaceMultiplayerValue(int value);
struct InterfaceMultiplayerScope
{
    int* m_slot;
    int m_saved;
    InterfaceMultiplayerScope(const void* script, int* vars) : m_slot(0), m_saved(0)
    {
        int i = InterfaceMultiplayerVar(script);
        if (i < 0 || !vars)
            return;
        int v = InterfaceMultiplayerValue(vars[i]);
        if (v != vars[i]) {
            m_slot = &vars[i];
            m_saved = vars[i];
            vars[i] = v;
        }
    }
    ~InterfaceMultiplayerScope()
    {
        if (m_slot)
            *m_slot = m_saved;
    }
private:
    InterfaceMultiplayerScope(const InterfaceMultiplayerScope&);
    InterfaceMultiplayerScope& operator=(const InterfaceMultiplayerScope&);
};
// Game::Loop (0x00406DE0), once per frame: true = the bindings or the players' devices changed since the engine read
// its button maps; the game then reloads them (EnhReloadButtonMaps, GameSettings_Process_Game_.cpp): every map
// emptied, ButtonMapLine(0..) fed to GameSettings_Process::ButtonMapSection_ (`*key` null: a section start,
// "BUTTONMAP KEYBOARD1") and ButtonMapPair (key = action, value = key / button name) as Game::Init's INI reader
// does with Settings.ini, then every attached device's map set again (DeviceAttached -> IO::InputSet::SetButtonMap
// rebuilds the set's button table). So a rebinding acts at once, not at the next start.
bool TakeButtonMapReload();
bool ButtonMapLine(int i, const char** section, const char** key, const char** value);
// Developer builds (PMR_ENH_VIEW_LOG=<file>): ViewManager_Process::Heartbeat (0x0045CAF0), once per frame: the
// player mode (layout), the camera stack count and kViewProbeValues ints per view (game/SplitScreen.h).
void ProbeViews(int playerMode, int cameras, const int* views, int viewCount);

// ---- frame-timer, game-loop (05-frame-timing.patch) -----------------------------------------
// TimeHandler_Throttle (0x0047D480): waits until the frame may start, sleeping instead of busy-waiting. Frame
// Rate Limit 1..60: the original minimum frame time `ms` (Game +0x19C) and the cap. Off / above 60: the cap only,
// and the frame runs the logic only when `ms` of the logic clock have passed (game/FrameTiming.h LogicClock).
void WaitFrame(int ms);
// Game::Loop (0x00406DE0), after the wait: false = this frame runs no logic (Off / above 60, between two logic
// steps): the loop returns without running the game's state machine.
bool LogicFrame();
// World_Process::World_Render (0x0044C560): true while a frame between two logic steps draws the race again
// (Off / above 60): the draw then streams nothing, as the logic step's own draw already did.
bool DrawOnlyFrame();
// TimeHandler_Heartbeat (0x0047D1C0): the frame time in whole milliseconds, carrying the fraction to the next
// frame (the original drops it, so its ms timers run about 4 % slow at 60 Hz). With the fixed logic step it is
// measured on the logic clock: 17 ms per logic frame, as at 60.
unsigned FrameDeltaMs();
unsigned long long TicksNs();
// interp-state (05-frame-timing.patch; game/Interpolation.h): Off / above 60, a drawn frame shows the scene blended
// between the last two logic steps. State_Game's draw: InterpFrameBegin before the scene is recorded, InterpFrameEnd
// after it is drawn (no-ops at 1..60). ThingManager_Process::Render names the Thing whose shapes are recorded
// (`matrix` = its 4x4 matrix); SceneManager tags each recorded shape state with it; the shader manager draws a
// state with InterpWorldMatrix(state, its matrix) (the matrix itself unless the state is a moving Thing's).
// InterpCamera: view `view`'s camera for the draw (false = draw `camera` as it is).
void InterpFrameBegin();
void InterpFrameEnd();
void InterpThingBegin(const void* thing, const float* matrix);
void InterpThingEnd();
void InterpTagState(const void* state);
const void* InterpWorldMatrix(const void* state, const void* matrix);
bool InterpCamera(int view, const float* camera, float* out);

// ---- input-devices, force-feedback, button-maps (06-input.patch) ----------------------------
// C4773B0::Poll: the 256-byte DirectInput key state from SDL3's keyboard state.
void PollKeyboard(unsigned char state[256]);
// C478400::Update: the 0x50-byte DIJOYSTATE of pad slot 0-3 from SDL3. False = not connected.
bool PollJoystick(int slot, void* diJoyState);
// C4785E0::EnumDevices: bit per connected pad slot (hot-plug through SDL3 events).
unsigned ConnectedPadMask();
// C478400::PlayConstantForce: DirectInput-style force (-10000..10000), duration in ms.
void RumbleConstant(int slot, int force, unsigned durationMs);
void RumbleStop(int slot);

// ---- code-variables (07-options-code-variables.patch) ---------------------------------------
// GameSettings_Process::SetCodeVariable / GetCodeVariable: true = the code was ours (0xE000-0xE0FF).
bool SetCodeVariable(unsigned code, unsigned index, unsigned value);
bool GetCodeVariable(unsigned code, unsigned index, unsigned* out);

// ---- audio-volume (21-audio-volume.patch; game/AudioVolume.h) -------------------------------
// `channel` 0 = music (code variable 0xCF, AudioLib's `which` 0), 1 = SFX (0xD0, `which` 1). The profile holds the
// original's linear percent; the menu shows and steps the port's fine value 0..100 (enhancements.ini [Audio]).
// SetCodeVariable case 0xCF / 0xD0: the menu's new value; returns the percent the profile stores.
unsigned AudioVolumeSet(int channel, unsigned value);
// GetCodeVariable case 0xCF / 0xD0: the value the menu shows (number and bar) while the profile holds `percent`.
unsigned AudioVolumeGet(int channel, unsigned percent);
// GameSettings_Process::ProcessAdded (`loaded` false: the fresh profile's Settings.ini values) and LoadProfile (true:
// the loaded save's values): decides or converts the fine values (both channels together: the original's defaults
// 80 / 100 become 50 / 50) and updates the profile's percents where they change.
void AudioVolumeProfiles(unsigned char* music, unsigned char* sfx, bool loaded);
// ButtonAction's volume actions (22 music, 23 SFX): the value after one step of `delta` (the page's -10 / +10, or
// the front end's "Default" deltas).
int AudioVolumeStep(int channel, int value, int delta);
// AudioLib_SetMasterVolume_ (0x004ADECE): the factor the original's g_musicVolume / g_sfxVolume gets for
// `volume` (0..0x7FFF); `fromProfile` = the caller's first argument is 0 (the profile's volume, not a fade). Sets the
// mixer's user gain for the channel.
float AudioMasterVolume(int fromProfile, int channel, unsigned volume);
// InterfaceManager_Process::ProcessInput (0x00456370): whether a key rule runs this frame. `state` = the button's
// IO::InputSet state (3 pressed this frame, 2 held); `firstAction` = the type of the rule's first action: the volume
// rows (22 / 23) repeat while held, every other rule runs on the press only (the original).
bool MenuButtonGo(const void* rule, int firstAction, int state);

// ---- hud-scale, hud-origin, hud-draw, split-screen-menus (08-hud-anchoring.patch) -----------
// Cam4B9470::SetRect (0x004B9470): logical (640x480) -> pixel scales of a view of w x h pixels:
// one uniform scale min(w / 640, h / 480), or the original per-axis stretch (HUD Layout setting).
void LogicalScale(int viewW, int viewH, float* scaleX, float* scaleY);
// The 2D draw routines (0x004BF8C0, 0x004BF9E0, 0x004BFC90, 0x004BFF30): adds the offset that
// centres the 640x480 box in the view to the view origin (zero for the stretched mapping).
void AddLogicalOrigin(int viewW, int viewH, float scaleX, float scaleY, float* originX, float* originY);
// InterfaceObject::Render (0x00474780): one interface object about to be drawn. `in` / `out` are
// its absolute logical position and size {x, y, w, h} (parent and SetOffset included); kind 0 =
// sprite (w, h = size), 1 = text (w, h = scale), 2 = the race map image in split screen (a sprite; `in` includes
// the course's split-screen offset as the original's HUD style draws it, RaceMapOffsets), 3 = boxed text (w, h = its box: placed
// like a sprite, drawn at the anchoring's uniform factor, never widened as a bar). `element` / `groupElement` are its and its
// group root's Script_Elements records, `iface` its InterfaceData slot, `menu` = the interface
// has selectable parts. False = draw it unchanged.
bool HudPlace(const void* element, const void* groupElement, const void* iface, int kind, int menu,
              int hasOffset, float offX, float offY, const float in[4], float out[4]);
// InterfaceObject::Render (0x00474780): a particle emitter (object kind 4) about to draw its particles
// (InterfaceManager_Process::DrawEmitter 0x00454A00). Arguments as HudPlace's; (x, y) its absolute logical position.
// Until HudEmitterEnd, HudEmitterPoint maps a particle quad's corner from the design units the particles live in to
// where the emitter's interface is placed (game/HudHooks.h HudAnchors::EmitterMap): the centred group's offset and
// HUD size for a menu (the selection sparkle on the selected row), its unit's anchor otherwise. False = unchanged.
bool HudEmitterBegin(const void* element, const void* groupElement, const void* iface, int menu, int hasOffset,
                     float offX, float offY, float x, float y);
void HudEmitterEnd();
void HudEmitterPoint(float* x, float* y);
// InterfaceObject::Render: true = draw this element (its Script_Elements record) dimmed (the Options menu's
// Resolution row while windowed: game/OptionsPages.h MenuElementDimmed).
bool MenuElementDimmed(const void* element);
// The race map image (Script_Elements type 0x25) in split-screen layout `mode` (the game rules' mode = the view
// layout, game/SplitScreen.h): the offset DrawStandardImage / DrawMapBlip add (`drawn`, the engine's own switch on
// the mode) and the one the original gives the HUD style the layout uses (`authored`). `a4` / `a8`: the course's
// offsets (World data +0xA4 / +0xA8). False (both zero) outside split screen.
bool RaceMapOffsets(int mode, float a4, float a8, float drawn[2], float authored[2]);

// ---- logo-skip, movie-skip, title-start (09-intro-skip.patch) --------------------------------
// Asked every frame while a skippable item shows (kind 1 = timed interface screen, id = its slot;
// kind 3 = State_Movie, id = the state). True once when a key or button pressed while it showed
// asks to skip it, and during boot at once after one press skipped a boot item (the boot latch,
// game/IntroSkip.h).
bool SkipRequested(int kind, unsigned id);
// InterfaceManager_Process::MoveInterface (0x00457D10), boot only: a screen that runs alone with no
// 0x401 timer (the copyright notice). `script` is the slot's Script_Interface, `vars` / `varCount`
// its variables, `id` its slot. When the script is timed by a timer variable and a skip is asked
// for, sets that variable to where the script's own timer rules fire (game/IntroSkip.h
// FindScriptTimerEnd).
void SkipScriptTimer(const void* script, int* vars, unsigned varCount, unsigned id);
// State_TitleScreen::Initialize (0x0041E560): the title screen starts; boot is over (ends the boot
// latch for good).
void TitleScreenStarted();

// ---- movie-player (16-movie-player.patch; movie/MoviePlayer.h EnhancedFMVideo) -------------------
// PSP FMVideo on PC: InitMovie (0x0041C930) and Heartbeat (0x0041C940) of the PC's empty FMVideo,
// and its ReleaseMovie as State_Movie::Heartbeat (0x0041C7C0) calls it (slot 2; the PC's empty
// function is shared, so the hook sits at the call). A movie that is not installed (no PSP image,
// no FFmpeg at import) behaves like the PC original: InitMovie succeeds, Heartbeat reports 3
// (finished) at once, nothing is shown and no message appears. While one plays, Present draws it
// over the frame and its sound plays beside the game's mixer.
bool MovieInit(const char* name, float aspect, int displayScale, int flags);
int MovieHeartbeat();   // 0 idle, 1 playing, 2 paused, 3 finished
void MovieRelease();

// ---- interface-overlay (10-options-overlay.patch) --------------------------------------------
// InterfaceManager_Process::CreateInterface (0x004577E0): the Script_Interface to create instead of
// `script` (itself when no enhancement page replaces it; game/OptionsOverlay.h).
const void* OverlayInterface(const void* script);
// DataPack_Base::ReleaseDataPack (0x004A3880), 32-bit builds: the pack's data block [begin, begin + size) is released
// (packs are relocated in place there, every page record of the pack lies in it); the overlays of pages in it end
// with it, so a page a later pack puts at the same address is never created as the old copy. The 64-bit loader drops
// them itself, by record ownership (port/DataPackLoad64.cpp DataPack_ReleaseLoadedPack64).
void InterfacePackReleased(const void* begin, unsigned size);

// ---- cpu-roster (11-cpu-roster.patch) ----------------------------------------------------------
// State_ProgressionManager::LoadWorldProcess (0x0041C9F0), state 7: the AI karts of `slots` CPU
// players from the kart pack's entry ids (`taken`: humans' karts and locked characters, updated).
// Each slot gets a random free AI kart instead of the first one (game/CpuRoster.h). `seed` is one
// draw of the game's RandomNumberGenerator.
void PickCpuKarts(const unsigned* ids, unsigned count, char* taken, unsigned slots, unsigned* out, unsigned seed);

// ---- character-lock, psp-unlocks (12-psp-characters.patch) ---------------------------------------
// True = definitive content ([Content] Mode, default): Mappy (16) and Mr. Driller (14) are no longer
// forced locked, and the PSP's unlock rules for them apply (gold in all five cups on Normal / Hard).
bool DefinitiveContent();
// content-unlocks: the definitive unlock rules against the installed content (game/Unlocks.h:
// Mappy / Mr. Driller on all five cup golds, Subterranean Speedway with the Watermelon trigger, the
// time trial / letter hunt / clockbuster level chains; Nightmare keeps the PC rule). State-based, so
// State_Game::Heartbeat (0x00419A40) runs it after a gold and GameSettings_Process::LoadProfile
// (0x004455F0) after a profile loads: content added later unlocks at once, nothing is locked again.
// `get` / `set` reach the game's code variables (GetCodeVariable(code, index, 0, difficulty, 0) /
// SetCodeVariable(code, index, value, 0, 0, 0)). Returns the number of unlocks; 0 in Original mode.
typedef unsigned (*CodeVariableGet)(void* settings, unsigned code, unsigned index, unsigned difficulty);
typedef void (*CodeVariableSet)(void* settings, unsigned code, unsigned index, unsigned value);
int ApplyContentUnlocks(CodeVariableGet get, CodeVariableSet set, void* settings);
// wheel-models (game/CharacterWheel.h): the 1P wheel's slots 16 / 17 show Mr. Driller's / Mappy's race kart and
// driver while the wheel is open. DataPack_PTR::Init (0x004678B0) hands over the file streaming's kart pack access:
// `load` loads and initialises Kart pack entry `kart` (group 0, the race karts' group; synchronous) and returns its
// record (-1: none free / failed), `script` is DataPack_Base::GetScript(entry, kart) (the kart's ThingScriptRef),
// `release` queues the entry's release (FileStreaming_Process::ReleaseDataPack). Null functions: no access.
typedef int (*KartPackLoadFn)(unsigned kart);
typedef void* (*KartPackScriptFn)(int record, unsigned kart);
typedef void (*KartPackReleaseFn)(int record);
void SetKartPacks(KartPackLoadFn load, KartPackScriptFn script, KartPackReleaseFn release);
// InterfaceManager_Process::ReleaseInterface (0x00456E90), after the slot's objects are released (model elements'
// motions included): the slot's Script_Interface.
void InterfaceReleased(const void* script);

// ---- platform-branch (18-platform-branch.patch; game/PlatformBranch.h) ---------------------------
// Index of the page's platform variable (the kind-1 variable on code variable 0x258) in the variable
// table of the Script_Interface `script`; -1 = none, or Original mode (nothing changes).
int InterfacePlatformVar(const void* script);
// The value that variable reads (`pcValue`: what GetCodeVariable gave, 0 on PC) while the condition
// of Script_Elements `element` is evaluated (InterfaceManager_Process::CheckConditions 0x00455CE0),
// or for a test of the page's rules (`element` null; InterfaceManager_Process::ValueCheck 0x00456230).
// 4 (PSP) only for the elements / pages of an installed PSP feature in Definitive mode.
int InterfacePlatform(const void* script, const void* element, int pcValue);
// True = the element stays hidden (InterfaceObject +0x208 set): an entry whose content is missing
// (the Challenges page's Clockbuster entry without the converted *_L2 packs).
bool InterfaceElementHidden(const void* element);
// The page variable set for one evaluation and restored afterwards (CheckConditions / ValueCheck
// construct it at their start; `vars` is the InterfaceData's variable array, +0xA8 on PC).
struct InterfacePlatformScope
{
    int* m_slot;
    int m_saved;
    InterfacePlatformScope(const void* script, const void* element, int* vars) : m_slot(0), m_saved(0)
    {
        int i = InterfacePlatformVar(script);
        if (i < 0 || !vars)
            return;
        int v = InterfacePlatform(script, element, vars[i]);
        if (v != vars[i]) {
            m_slot = &vars[i];
            m_saved = vars[i];
            vars[i] = v;
        }
    }
    ~InterfacePlatformScope()
    {
        if (m_slot)
            *m_slot = m_saved;
    }
private:
    InterfacePlatformScope(const InterfacePlatformScope&);
    InterfacePlatformScope& operator=(const InterfacePlatformScope&);
};

// ---- languages (19-languages.patch; game/Language.h) -------------------------------------------
// InterfaceObject::SetText (0x0046E3A0): the text to show for the interface's English `text` in the
// chosen language (`[Content] Language`, code variable 0xE030; English = `text` itself). The result
// stays valid for the whole run.
const char* LocalizeText(const char* text);
// FontManager::Add (0x004BE030), before it returns the new font `slot`: a character map and glyphs
// for the PSP's accented letters. `style` = Add's case argument, texW x texH = the sheet's size,
// `originalMap` = the 0x80-entry map Add built. True: use `*map` (0x100 entries, the header's map
// size becomes 0x100) and, when `*glyphs` is not null, `*glyphCount` glyphs of 0x18 bytes
// (Gfx::FontGlyph) in place of the header's. Accented letters a sheet has no cells for draw as their
// plain letters.
bool FontLayout(unsigned slot, int style, int texW, int texH, float charW, float charH, float glyphW,
                const unsigned short* originalMap, const unsigned short** map, const void** glyphs, unsigned* glyphCount);
// TextureManager::Load (0x004BA420): the header to register for pack texture `header` (`headerSize`
// bytes, its name, its pixel pointer at `dataOffset`): a font sheet with the PSP's accented cells
// (content/fonts, Definitive mode with the PSP languages installed), else `header` itself.
const void* TextureOverride(const void* header, unsigned headerSize, const char* name, unsigned dataOffset);

// ---- glyph-resolve (15-glyph-resolve.patch; game/PromptArt.h) ---------------------------------
// Text with the prompt placeholders '{' / '}' expanded for the player's device; returns `text`
// itself when nothing changes. The result is valid until the next call.
const char* ExpandPromptText(const char* text, int player);
// Gfx::Text::Print_ (0x004B6C30), PrintBlt_ (0x004B6760), GetPrintSize_ (0x004B6A20): the text to
// lay out (8-bit, or UTF-16 when `wide`) with player 1's prompts resolved. `keepArt` = the caller
// draws images (Print_ with an unrotated box): placeholders with a generated glyph stay in the text.
// Returns `text` itself when nothing changes; else valid until the next call.
const void* ResolvePromptText(const void* text, bool wide, bool keepArt);
// Print_ / PrintBlt_ / GetPrintSize_ (Gfx::Text::m_font): true if '{' / '}' are prompt placeholders in that
// font, i.e. it is not a FontManager::Add font of another charset than the prompt fonts' (style 1, "...@#$^{}").
// The text fonts (style 0) have '{' and '}' too, as other marks: the copyright line's "WORLD RALLY{" is the
// registered mark there, not a confirm button. Fonts not made by Add (pack headers, AddFont) count as
// prompt fonts, as before. The styles come from FontLayout (every Add).
bool PromptFont(unsigned font);
// FontManager::Remove (0x004BE3E0) when a slot is freed, FontManager::Add of a pack header (0x004BE380) for the slot
// it takes, FontManager::Reset (0x004BE010) for slots 1-15: the slot is no longer an Add font, so PromptFont treats it
// as a prompt font again until the next FontLayout for it (a reused slot does not keep an old Add font's style).
void FontSlotCleared(unsigned slot);
// Print_: true = the placeholder `c` is drawn as an image (its font quad is collapsed and its cell
// handed to QueuePromptGlyph after the alignment).
bool PromptGlyphArt(unsigned c);
// The placeholder's final cell {x0, y0, x1, y1} (pixels relative to the view's origin: the text's sprite batch is
// dynamic, drawn unscaled), the view's logical -> pixel scale (unused: the cell is scaled already), its origin, and
// its size in pixels (unused). The image is drawn over the frame before it is presented.
void QueuePromptGlyph(unsigned c, const float cell[4], float scaleX, float scaleY, float originX, float originY,
                      int viewW, int viewH);

// ---- cheats (22-cheats.patch; game/Cheats.h) ---------------------------------------------------------
// GameSettings_Process::GetCodeVariable (0x00446240), every code it hands to GetCodeVariable_Internal: the answer
// `value` (the real one) or, for a lock code an unlock cheat covers, "open" (game/Cheats.h LockValue). `get` reads a
// code's real value (GetCodeVariable_Internal) for the derived answers. Nothing is ever written.
unsigned CheatLockValue(unsigned code, unsigned index, unsigned difficulty, unsigned value, CodeVariableGet get,
                        void* settings);
// The game's own unlock rules read the real lock state while a scope is open (State_Game::Heartbeat 0x00419A40, the
// race results; ApplyContentUnlocks opens one itself), so a race won with a cheat on unlocks what it would unlock.
void BeginLockTruth();
void EndLockTruth();
struct LockTruthScope
{
    LockTruthScope() { BeginLockTruth(); }
    ~LockTruthScope() { EndLockTruth(); }
private:
    LockTruthScope(const LockTruthScope&);
    LockTruthScope& operator=(const LockTruthScope&);
};

// ---- split-screen-content (23-split-screen-content.patch; game/SplitScreenContent.h) -----------------------------
// The sites where the original cuts the world of a 2-4 player race (the values of splitcontent::Site).
enum SplitScreenSite
{
    kSplitDestructibleLod = 0,   // Thing_Destructible::Move_Internal (0x004845E0): draw distance x2
    kSplitDestructibleShow = 1,  // Tiles_Process::RenderQuadrantManagedTile (0x0045BD20): preview radius / 2
    kSplitParticleUpdate = 2,    // Particles_Process::MoveParticleGX (0x00463D50): update step as at twice the distance
    kSplitKartDetail = 3,        // Thing_PMR_Kart::PreMove_Internal (0x00426080): near-camera range 165 / 125, not 200
};
// True = the original's split-screen reduction at `site` applies (Split-Screen Content = Reduced, or [Content] Mode =
// Original). The hooks ask only where the original applies it (more than one view), so developer builds count, per
// site, how often a reduction was due and how often it was applied (NoteSplitScreenContent).
bool SplitScreenCut(int site);
// State_ProgressionManager::LoadWorldProcess (0x0041C9F0) state 7: the race's kart limit for `humans` local players
// (the original: 6 with more than one, 8 with one; Full: 8).
unsigned RaceKartLimit(unsigned humans);
// Triggers_Process::TestConditions (0x004524A0): a condition list is evaluated; `singlePlayerOnly` = it tests network
// play or the cinecam option (the pellet cinecam). Nested lists keep the outer list's mark.
void BeginLevelConditions(bool singlePlayerOnly);
void EndLevelConditions();
struct LevelConditionScope
{
    explicit LevelConditionScope(bool singlePlayerOnly) { BeginLevelConditions(singlePlayerOnly); }
    ~LevelConditionScope() { EndLevelConditions(); }
private:
    LevelConditionScope(const LevelConditionScope&);
    LevelConditionScope& operator=(const LevelConditionScope&);
};
// Triggers_Process::TestValueCheck (0x004512C0): the value of code variable `code` a level-logic condition reads
// (`value` = the game's). Full: the human count reads 1 outside a single-player-only list.
float LevelCodeValue(unsigned code, float value);
// True for the code variables that mark a condition list as the single-player pellet cinecam's (network play
// 0x84B, the cinecam option 0x847).
bool LevelCodeSinglePlayerOnly(unsigned code);
// Developer builds: one content-log line with each site's counts since the last call (`when` names the moment).
void NoteSplitScreenContent(const char* when);

// ---- developer-only probes (hook set 20 dev-probe, game objects built with PMR_ENH_DEVELOPER) ----
// The seed for srand (WinMain_47CF20, RandomNumberGenerator_Init 0x0049D4A0): PMR_ENH_SEED in developer
// builds, else `timeSeed` (the original's time(0)).
unsigned RandomSeed(unsigned timeSeed);
// State_Game::Heartbeat, once per game frame in a race: the frame's g_iDeltaTimeMS and kProbeKartValues
// floats per kart and kProbeWorldValues ints of the world (see game/Probe.h). PMR_ENH_PROBE=<file> gets one line
// per 250 ms of game time and an event line per state change.
void ProbeRace(int deltaMs, const float* karts, int count, const int* world, int worldCount);

} } }
