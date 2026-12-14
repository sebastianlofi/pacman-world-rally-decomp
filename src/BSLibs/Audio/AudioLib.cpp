#include "lib4ad/music.hh"
#include "pmr/TimeHandler.h"
#include <string.h>

bool g_soundInitialised;
bool g_soundEnabled;

bool SoundStartup();
bool SoundOpen(int output);
void SoundClose();
void SoundUpdate();
void AudioLib_SetMasterVolume_(int unused, int which, u32 volume);
void SoundSetSpeakerMode(int mode);
struct SampleDesc;
int SoundLoadSample(const SampleDesc* desc);
void AudioLib_ReleaseVoice_(u32 channel);
void SoundReleaseSample(u32 sample);
bool SoundIsSampleLooped(u32 sample);
int AudioLib_GetVoice_(u32 sample, int a, int b, u32 c, u32 d, u32 e);
int SoundChannelCommand(u32 channel, int cmd);
int AudioLib_SetAllVoicesState_(int kind, int cmd);
bool AudioLib_SetVoiceVolume_(u32 channel, u32 volume);
bool AudioLib_SetVoicePosition_(u32 channel, int pan);
bool AudioLib_SetVoicePitch_(u32 channel);
bool SoundAlwaysFalse();

// FUNCTION: PMR 0x004AD401
bool Sound_Init()
{
    if (!g_soundInitialised) {
        g_soundEnabled = false;
        if (SoundStartup())
            g_soundInitialised = true;
    }
    return g_soundInitialised;
}

// FUNCTION: PMR 0x004AD427
void Sound_Shutdown()
{
    if (g_soundInitialised == true) {
        if (g_soundEnabled)
            SoundClose();
        AudioLib_Destroy_();
        g_soundInitialised = false;
    }
    g_soundEnabled = false;
}

// FUNCTION: PMR 0x004AD452 // PSP: AudioLib_Init
bool AudioLib_Init(int output)
{
    if (g_soundInitialised == true) {
        if (g_soundEnabled) {
            SoundClose();
            g_soundEnabled = false;
        }
        g_soundEnabled = SoundOpen(output);
    }
    return g_soundEnabled;
}

// FUNCTION: PMR 0x004AD485
void Sound_Update()
{
    if (g_soundEnabled)
        SoundUpdate();
}

// FUNCTION: PMR 0x004AD494 // PSP: AudioLib_SetMasterVolume
void AudioLib_SetMasterVolume(int unused, int which, u32 volume)
{
    if (g_soundEnabled)
        AudioLib_SetMasterVolume_(unused, which, volume);
}

// FUNCTION: PMR 0x004AD4A3
void Sound_SetSpeakerMode(int mode)
{
    if (g_soundEnabled)
        SoundSetSpeakerMode(mode);
}

// FUNCTION: PMR 0x004AD4B2
int Sound_LoadSample(const SampleDesc* desc)
{
    int r = 0;
    if (g_soundEnabled)
        r = SoundLoadSample(desc);
    return r;
}

// FUNCTION: PMR 0x004AD4C2
void Sound_ReleaseSample(u32 sample)
{
    if (g_soundEnabled)
        SoundReleaseSample(sample);
}

// FUNCTION: PMR 0x004AD4D1
bool Sound_IsSampleLooped(u32 sample)
{
    bool r = false;
    if (g_soundEnabled)
        r = SoundIsSampleLooped(sample);
    return r;
}

// FUNCTION: PMR 0x004AD4E1
int Sound_PlaySample(u32 sample, int a, int b, u32 c, u32 d, u32 e)
{
    int r = 0;
    if (g_soundEnabled && sample > 0)
        r = AudioLib_GetVoice_(sample, a, b, c, d, e);
    return r;
}

// FUNCTION: PMR 0x004AD4FB // PSP: AudioLib_ReleaseVoice
void AudioLib_ReleaseVoice(u32 channel)
{
    if (g_soundEnabled)
        AudioLib_ReleaseVoice_(channel);
}

// FUNCTION: PMR 0x004AD50A // PSP: AudioLib_SetAllVoicesState
int AudioLib_SetAllVoicesState(int kind, int cmd)
{
    int r = 4;
    if (g_soundEnabled)
        r = AudioLib_SetAllVoicesState_(kind, cmd);
    return r;
}

// FUNCTION: PMR 0x004AD51C // PSP: AudioLib_SetVoiceState
int AudioLib_SetVoiceState(u32 channel, int cmd)
{
    int r = 4;
    if (g_soundEnabled)
        r = SoundChannelCommand(channel, cmd);
    return r;
}

// FUNCTION: PMR 0x004AD52E // PSP: AudioLib_SetVoiceVolume
bool AudioLib_SetVoiceVolume(u32 channel, u32 volume)
{
    bool r = false;
    if (g_soundEnabled)
        r = AudioLib_SetVoiceVolume_(channel, volume);
    return r;
}

// FUNCTION: PMR 0x004AD53E // PSP: AudioLib_SetVoicePosition
bool AudioLib_SetVoicePosition(u32 channel, int pan)
{
    bool r = false;
    if (g_soundEnabled)
        r = AudioLib_SetVoicePosition_(channel, pan);
    return r;
}

// FUNCTION: PMR 0x004AD54E // PSP: AudioLib_SetVoiceReverb or AudioLib_SetVoicePitch (identical PC wrappers, ICF-folded)
bool Sound_IsChannelValid(u32 channel)
{
    bool r = false;
    if (g_soundEnabled)
        r = AudioLib_SetVoicePitch_(channel);
    return r;
}

// FUNCTION: PMR 0x004AD55E
bool Sound_AlwaysFalse()
{
    bool r = false;
    if (g_soundEnabled)
        r = SoundAlwaysFalse();
    return r;
}

// FUNCTION: PMR 0x004AD56E // PSP: one of AudioLib_DestroySong / SetSongPitch / SetSongTempo / SetSongPoint (empty PC wrappers, ICF-folded)
void Sound_Nop()
{
    if (g_soundEnabled)
        AudioLib_DestroySong_();
}

// FUNCTION: PMR 0x004AD57D // PSP: AudioLib_SetSongState
int AudioLib_SetSongState(int cmd)
{
    return AudioLib_SetAllVoicesState(0, cmd);
}
