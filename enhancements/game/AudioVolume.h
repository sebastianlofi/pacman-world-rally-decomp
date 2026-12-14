// Music and SFX volume on a 0..100 scale with a perceptual curve, 50 by default.
//
// The original (code variables 0xCF music / 0xD0 SFX, GameSettings_Process::Set/GetCodeVariable 0x00445AC0 /
// 0x00446240): a percent 0..100 kept in the profile save (Profile_Data +0x35 music, +0x34 SFX), stepped by 10 on the
// Sound Settings page and the pause menu's Options page (interface actions 22 / 23 with deltas -10 / +10; the front
// end's "Default" on Confirm: music -100 then +80, SFX +50 +50), no key repeat. Applied LINEARLY:
// AudioLib_SetMasterVolume(0, which, percent * 0x7FFF / 100) -> g_musicVolume / g_sfxVolume = percent / 100, folded
// into FMOD's integer channel volume (0..255). A fresh profile takes Settings.ini [Audio] VolumeMusic = 80 /
// VolumeSoundFX = 100 (built-in defaults).
//
// Enhanced build (hook set 21-audio-volume):
//  - The value the menu shows and steps is the port's own fine value v (0..100, kept in enhancements.ini
//    [Audio] MusicVolume / SfxVolume, VolumeVersion = 2). Left / right step to the next multiple of 5 (no
//    fine-step modifier: the game's menus have none); holding the key repeats after 400 ms every 80 ms;
//    the front end's "Default" sets 50. A held key stops once the value is at 0 / 100 in its direction (no action,
//    so no click either); a fresh press at the limit runs the rule as in the original.
//  - Loudness: gain = (v / 100)^2 (amplitude; 50 = 0.25 = -12 dB, 5 = -52 dB, 0 silent, 100 = 1.0 = the
//    original's maximum exactly). The gain is applied in our mixer as a float per voice group (music = the streams,
//    SFX = the samples, menu sounds included: in the original they all went through g_sfxVolume), after FMOD's integer volume law, so low
//    settings are not lost to the 0..255 quantisation; the original's linear factor is 1.0 then.
//  - The profile byte keeps the ORIGINAL meaning (linear percent): it holds ProfilePercent(v) = the percent nearest
//    in loudness (at least 1 for v > 0), so the 32-bit game reading the same save plays it about as loud.
//  - A profile percent that does not belong to the fine value (Matches() false: a save written by the original
//    game or by builds before this one, Settings.ini [Audio] values that are not the built-in defaults) is
//    converted once to the nearest loudness on the new scale (NearestVolume); nothing stored anywhere = 50.
//    Exception: a profile or Settings.ini holding exactly the original's built-in defaults together (music 80 and
//    SFX 100: never changed) gets 50 / 50 (the user asked for 50 by default); the profile then holds 25 % / 25 %.
//    Because the profile byte never changes meaning, the conversion cannot run twice on a value of the new scale.
#pragma once

#include <cstdint>

namespace pmr { namespace enh { namespace volume {

enum Channel { kMusic = 0, kSfx = 1 };   // AudioLib_SetMasterVolume's `which`; code variables 0xCF / 0xD0

const int kMax = 100;
const int kDefault = 50;                 // fresh install
const int kStep = 5;
const int kSettingsVersion = 2;          // enhancements.ini [Audio] VolumeVersion: 0..100 on the squared curve
const int kOriginalDefault[2] = { 80, 100 };   // Settings.ini [Audio] VolumeMusic / VolumeSoundFX built-in defaults
const uint32_t kRepeatDelayMs = 400;     // a held left / right on a volume row repeats after this ...
const uint32_t kRepeatIntervalMs = 80;   // ... every this (0 to 100 in about 2 s)

// Amplitude gain of a fine value: (v / 100)^2, v clamped to 0..100.
float Gain(int v);
// The original's linear percent nearest in loudness to v (0 only for v = 0).
int ProfilePercent(int v);
// The fine value nearest in loudness to an original percent (the migration; percent clamped to 0..100).
int NearestVolume(int percent);
// True if the original percent `percent` belongs to the fine value `v` (written for it, or v is its nearest).
bool Matches(int percent, int v);
// One left / right press: delta < 0 / > 0 = the next multiple of kStep below / above (clamped to 0..100); |delta| >= 50
// (only the front end's "Default" actions use such deltas) = kDefault; 0 = unchanged.
int Step(int value, int delta);
// True if a held key's repeat of a step by `delta` from `value` must not run: the value is clamped in that direction
// (0 / 100), or the rule is the front end's "Default" (|delta| >= 50), or nothing was stepped yet (delta 0).
bool RepeatStops(int value, int delta);
// The original percent behind AudioLib_SetMasterVolume's argument (percent * 0x7FFF * 0.01f, truncated).
int PercentFromMaster(unsigned master);

// The fine values and, per channel, whether it is stored (enhancements.ini [Audio] with VolumeVersion 2, or decided
// this run).
struct State
{
    int value[2] = { kDefault, kDefault };
    bool stored[2] = { false, false };
    bool Stored() const { return stored[0] || stored[1]; }
};

enum class Source
{
    Stored,          // the stored fine value is used
    NewDefault,      // nothing stored anywhere: kDefault
    FromSettingsIni, // Settings.ini [Audio] holds a value other than the built-in default: converted
    Migrated,        // the profile's percent did not belong to the fine value: converted
    OldDefaults,     // the profile holds the original's built-in defaults (80 / 100) and no fine value of its own: 50
};
const char* SourceName(Source s);

// A fresh profile takes Settings.ini's values (GameSettings_Process::ProcessAdded 0x004450A0): percent[music / SFX]
// in = Settings.ini's, out = what the profile gets.
void OnProfileDefaults(State* s, int percent[2], Source why[2]);
// A profile was loaded (LoadProfile 0x004455F0): keep or convert the fine values. percent[music / SFX] in = the
// save's, out = what the profile holds from now on (changed only for OldDefaults).
void OnProfileLoaded(State* s, int percent[2], Source why[2]);
// The menu reads the value (GetCodeVariable 0xCF / 0xD0) while the profile holds `percent`: the fine value (converted
// first if the profile no longer matches it). `changed` = it was converted.
int OnRead(State* s, int channel, int percent, bool* changed);
// The menu writes `value` (SetCodeVariable): stores it (clamped) and returns the percent for the profile.
int OnSet(State* s, int channel, int value);

// The user gain our mixer applies to a voice group (set by the master-volume hook, read by audio/Fsound.cpp's mix).
void SetUserGain(int channel, float gain);
float UserGain(int channel);

// Key repeat for the volume rows: called with the button's IO::InputSet state (3 pressed this frame, 2 held,
// 1 released, 0 up) each time the menu evaluates the row's left / right rule. True = run the rule's actions now.
class MenuRepeat
{
public:
    // `stop` (RepeatStops): a due repeat does not run.
    bool Go(const void* rule, int state, uint64_t nowMs, bool stop = false);
private:
    const void* m_rule = nullptr;
    uint64_t m_next = 0;
};

} } }
