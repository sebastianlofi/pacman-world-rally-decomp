// All enhancement settings in one place. Every field is reachable from the in-game Options menu
// (game/OptionsMenu.h) and stored in enhancements.ini in the user data folder; values that the
// original also reads (resolution, bit depth, shadows, movies, button maps) are mirrored into the
// game's Settings.ini, which the enhanced build writes itself (there is no launcher).
#pragma once

#include "display/DisplayMath.h"
#include "display/HudLayout.h"
#include "game/AudioVolume.h"
#include "game/Cheats.h"
#include "game/Language.h"
#include "input/Bindings.h"
#include "platform/Platform.h"

#include <cstdint>
#include <string>

namespace pmr { namespace enh {

enum class SplitOrientation { Vertical = 0, Horizontal = 1 };   // Vertical = left/right
// What the free fourth quarter of a three-player split shows (game/SplitScreen.h).
enum class ThreePlayerView { Black = 0, Overview = 1 };

// Bindings are per local player (input/Bindings.h): keyboard[p] / gamepad[p] / devices[p] are
// player p + 1. The engine reads them as [ButtonMap Keyboard1..4] / [ButtonMap Joystick1..4].
const int kKeyboardSets = kMaxLocalPlayers;
const int kGamepadSets = kMaxLocalPlayers;

struct EnhancedSettings
{
    EnhancedSettings();

    // [Display]
    platform::WindowMode windowMode = platform::WindowMode::Windowed;
    int width = 1280;                 // windowed size or fullscreen mode
    int height = 720;
    int display = 0;
    int vsync = 1;                    // 0 off, 1 on, -1 adaptive
    int frameCap = 60;                // 0 = off, else frames per second; 1..60 keep the game's own
                                      // 60 Hz lock, Off / above 60 lift it (FrameTiming.h GameFrameLockFor)
    float hudSafeArea = 0.0f;         // percent
    float hudMaxAspect = kHudMaxAspectDefault;   // 0 = HUD uses the full width (display/HudLayout.h)
    bool hudStretch = false;          // true = the original per-axis stretch of HUD and menus
    int hudScale = 0;                 // GUI / HUD scale in percent (50..150); 0 = auto from the window
                                      // height and the display's scale (HudScaleFactor)
    bool shadows = true;              // mirrored to Settings.ini
    // [Gameplay]
    SplitOrientation twoPlayerSplit = SplitOrientation::Vertical;   // enhanced default
    ThreePlayerView threePlayerView = ThreePlayerView::Black;       // original: the quarter stays black
    bool splitScreenFull = true;      // SplitScreenContent = Full (default) | Reduced: with 2-4 players the world
                                      // keeps, spawns and runs what it does with one (game/SplitScreenContent.h);
                                      // applies in Definitive mode only (Original = the retail PC game)
    // [Controls]
    FaceMapping nintendoLayout = FaceMapping::ByLabel;   // A confirms on Nintendo / GameCube pads
    float rumble = 1.0f;              // 0..1
    BindingSet keyboard[kMaxLocalPlayers];      // [Bindings Keyboard<n>]: only player 1 has a preset
    BindingSet gamepad[kMaxLocalPlayers];       // [Bindings Gamepad<n>]
    PlayerDevices devices[kMaxLocalPlayers];    // [Player<n>] Keyboard = On|Off, Controller = Auto|None|1..4
    // [Audio] MusicVolume / SfxVolume 0..100 on the perceptual curve, VolumeVersion = 2 (game/AudioVolume.h). Written
    // only once a value is decided (the first profile, a menu change), so an older install's save is converted first.
    volume::State volume;
    // [Content]
    bool definitiveContent = true;    // Mode = Definitive (default) | Original: the other versions'
                                      // exclusives (content/README.md); Original = retail PC rules
    language::Language language = language::Language::English;   // Language = English | French | German |
                                      // Italian | Spanish: the PSP's text (game/Language.h); used in
                                      // Definitive mode with the PSP languages installed, else English
    // [Cheats] UnlockEverything / UnlockTracks / UnlockCharacters, all off by default (game/Cheats.h: the unlocks
    // are a runtime answer, the save is never changed)
    cheats::CheatSettings cheats;
    // [Paths]
    std::string gameDir;              // the player's own install; empty = search (common/Paths.h)
    // Intros always play; any button skips (no setting by design).
};

EnhancedSettings& Settings();         // the live settings
void LoadSettings(const Ini& ini, EnhancedSettings* s);
void SaveSettings(const EnhancedSettings& s, Ini* ini);
// "Reset to defaults" for one player's device: its start state (InitialBindings: the game's original map for the
// device type, except that the keyboards of players 2-4 start unbound); a player 2-4 whose keyboard
// is on gets their own keyboard layout instead (input/Bindings.h DefaultKeyboardBindings).
void ResetBindings(EnhancedSettings* s, int player, DeviceKind device);
// Turns player `player`'s keyboard on or off; turned on with nothing bound, it gets the player's own layout
// (GiveKeyboardLayoutIfEmpty). Returns true if the player's keyboard bindings changed (the maps must be rewritten).
bool SetPlayerKeyboard(EnhancedSettings* s, int player, bool on);

// Settings.ini as the original reads it ([Display Settings] in LoadDisplaySettings_47C950,
// 0x0047C950; [ButtonMap ...] through ButtonMapRead 0x004459C0). Writes Resolution / BitDepth /
// Shadows, keeps Movies and Position, and regenerates the button-map sections from the players'
// bindings and devices (WritePlayerButtonMaps). Other sections and comments in the file are kept.
void MirrorToGameSettingsIni(const EnhancedSettings& s, Ini* settingsIni);
// True if Settings.ini lacks what the game needs ([Display Settings] or any button map), i.e. the
// launcher never ran: the enhanced start-up then writes it from the settings (no launcher).
bool GameSettingsIniNeedsDefaults(const Ini& settingsIni);

// Saving after menu changes: settings are written once the player has stopped changing them for
// `quietMs` (so scrolling through a value list does not write the file at every step).
class SaveDebouncer
{
public:
    explicit SaveDebouncer(uint32_t quietMs = 750) : m_quietMs(quietMs) {}
    void MarkDirty(uint64_t nowMs) { m_dirty = true; m_last = nowMs; }
    // True once per batch of changes, when it is time to write.
    bool ShouldSave(uint64_t nowMs);
    // Forces the pending write (leaving the menu, quitting).
    bool Flush() { bool d = m_dirty; m_dirty = false; return d; }
    bool Dirty() const { return m_dirty; }
private:
    uint32_t m_quietMs;
    uint64_t m_last = 0;
    bool m_dirty = false;
};

} }
