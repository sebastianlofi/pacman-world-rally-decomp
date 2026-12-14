#include "lib4ad/music.hh"
#include <string.h>

#include "fmod.h"

void* AllocMem(u32 size);
void FreeMem(void* p);
void DebugPrintf(const char* fmt, ...);

static char* FMOD_ErrorString(int errcode)
{
    switch (errcode) {
    case 0: return "No errors";
    case 1: return "Cannot call this command after FSOUND_Init.  Call FSOUND_Close first.";
    case 2: return "This command failed because FSOUND_Init was not called";
    case 5: return "Playing the sound failed.";
    case 3: return "Error initializing output device.";
    case 4: return "The output device is already in use and cannot be reused.";
    case 6: return "Soundcard does not support the features needed for this soundsystem (16bit stereo output)";
    case 7: return "Error setting cooperative level for hardware.";
    case 8: return "Error creating hardware sound buffer.";
    case 9: return "File not found";
    case 10: return "Unknown file format";
    case 11: return "Error loading file";
    case 12: return "Not enough memory ";
    case 13: return "The version number of this file format is not supported";
    case 14: return "An invalid parameter was passed to this function";
    case 15: return "Tried to use an EAX command on a non EAX enabled channel or output.";
    case 16: return "Failed to allocate a new channel";
    case 17: return "Recording not supported on this device";
    case 18: return "Required Mediaplayer codec is not installed";
    }
    return "Unknown error";
}

static __forceinline void ReportError()
{
    DebugPrintf("FMOD error! (%d) %s\n", FSOUND_GetError(), FMOD_ErrorString(FSOUND_GetError()));
}

// FUNCTION: PMR 0x004ADDCD sym=?Test@?$BitSet@$0CA@@@QAE_NI@Z
template <int N> struct BitSet {
    u8 m_bits[(N + 7) / 8];
    bool Test(u32 i) { return (m_bits[i >> 3] & (1 << (i & 7))) != 0; }
    void Set(u32 i) { m_bits[i >> 3] |= (u8)(1 << (i & 7)); }
    void Clear(u32 i) { m_bits[i >> 3] &= (u8)~(1 << (i & 7)); }
    void ClearAll() { memset(m_bits, 0, sizeof(m_bits)); }
};

struct SampleSlot {
    FSOUND_SAMPLE* m_handle;
    const char* m_data;
    int m_length;
    u32 m_rate;
    bool m_looped;
    u8 m_refs;
};

struct ChannelSlot {
    SampleSlot* m_sample;
    int m_channel;
    int m_volume;
    int m_group;
};

struct SampleDesc {
    const char* m_data;
    int m_length;
    int m_loop;
    u32 m_rate;
};

ChannelSlot g_channels[32];
float g_groupVolume[6];
SampleSlot g_samples[300];
float g_sfxVolume;
BitSet<32> g_channelUsed;
BitSet<300> g_sampleUsed;
int g_speakerMode = 1;

int FindBit(void* bits, u32 first, u32 last, int value);

// FUNCTION: PMR 0x004ADD47
bool SoundStartup()
{
    float version = FSOUND_GetVersion();
    if (version < 3.75f)
        return false;
    if (!FSOUND_SetOutput(2)) {
        ReportError();
        return false;
    }
    return true;
}

// FUNCTION: PMR 0x004ADD94
void SoundSetSpeakerMode(int mode)
{
    switch (mode) {
    case 0:
        FSOUND_SetSpeakerMode(2);
        break;
    case 1:
        FSOUND_SetSpeakerMode(4);
        break;
    case 2:
    case 3:
        mode = 4;
    case 4:
        FSOUND_SetSpeakerMode(5);
        break;
    }
    g_speakerMode = mode;
}

// FUNCTION: PMR 0x004ADDCA
bool SoundAlwaysFalse()
{
    return false;
}

void AudioLib_Destroy_() {}
void AudioLib_DestroySong_() {}

// FUNCTION: PMR 0x004ADDF2
bool SoundOpen(int output)
{
    if (!FSOUND_Init(44100, 32, 0)) {
        ReportError();
        return false;
    }
    g_sfxVolume = 1.0f;
    for (int i = 0; i < 6; i++)
        g_groupVolume[i] = 1.0f;
    g_sampleUsed.ClearAll();
    g_channelUsed.ClearAll();
    return true;
}

// FUNCTION: PMR 0x004ADE57
void SoundClose()
{
    g_sampleUsed.ClearAll();
    g_channelUsed.ClearAll();
    Singleton<StreamingAudio>::pSingleton->CloseAll();
    FSOUND_Close();
}

// FUNCTION: PMR 0x004ADE7F
void SoundUpdate()
{
    FSOUND_Update();
    for (u32 i = 0; i < 32; i++) {
        if (g_channelUsed.Test(i) && !FSOUND_IsPlaying(g_channels[i].m_channel)) {
            g_channels[i].m_channel = -1;
            g_channelUsed.Clear(i);
        }
    }
}

// FUNCTION: PMR 0x004ADECE // PSP: AudioLib_SetMasterVolume_
void AudioLib_SetMasterVolume_(int unused, int which, u32 volume)
{
    if (which == 0) {
        Singleton<StreamingAudio>::pSingleton->SetMasterVolume((float)volume / 32767.0f);
    } else {
        FSOUND_SetSFXMasterVolume(255);
        g_sfxVolume = (float)volume / 32767.0f;
        for (u32 i = 0; i < 32; i++) {
            if (g_channelUsed.Test(i))
                FSOUND_SetVolume(g_channels[i].m_channel,
                                 (int)((float)g_channels[i].m_volume * g_groupVolume[g_channels[i].m_group] * g_sfxVolume));
        }
    }
}

// FUNCTION: PMR 0x004ADF7A // PSP: AudioLib_ReleaseVoice_
void AudioLib_ReleaseVoice_(u32 channel)
{
    u32 c = channel - 1;
    if (c < 32 && g_channelUsed.Test(c)) {
        FSOUND_StopSound(g_channels[c].m_channel);
        g_channels[c].m_channel = -1;
        g_channelUsed.Clear(c);
    }
}

// FUNCTION: PMR 0x004ADFC5
int SoundLoadSample(const SampleDesc* desc)
{
    BitSet<300>* used = &g_sampleUsed;
    u32 i;
    for (i = 0; i < 300; i++) {
        if (used->Test(i) && g_samples[i].m_data == desc->m_data) {
            g_samples[i].m_refs++;
            return i + 1;
        }
    }
    i = FindBit(used, 0, 299, 0);
    if (i == -1)
        return 0;
    g_samples[i].m_handle = FSOUND_Sample_Load(-1, desc->m_data, 0x98131 + (desc->m_loop != -1), 0, desc->m_length);
    if (!g_samples[i].m_handle) {
        ReportError();
        return 0;
    }
    g_samples[i].m_data = desc->m_data;
    g_samples[i].m_length = desc->m_length;
    g_samples[i].m_rate = desc->m_rate;
    g_samples[i].m_looped = desc->m_loop != -1;
    g_samples[i].m_refs = 1;
    g_sampleUsed.Set(i);
    return i + 1;
}

// FUNCTION: PMR 0x004AE0BC
void SoundReleaseSample(u32 sample)
{
    u32 i = sample - 1;
    if (i < 300 && g_sampleUsed.Test(i)) {
        u8& refs = g_samples[i].m_refs;
        if (refs != 0 && --refs == 0) {
            FSOUND_Sample_Free(g_samples[i].m_handle);
            g_samples[i].m_handle = 0;
            g_sampleUsed.Clear(i);
        }
    }
}

// FUNCTION: PMR 0x004AE11C
bool SoundIsSampleLooped(u32 sample)
{
    u32 i = sample - 1;
    if (i < 300 && g_sampleUsed.Test(i))
        return g_samples[i].m_looped;
    return false;
}

// FUNCTION: PMR 0x004AE3F1 // PSP: AudioLib_SetVoicePitch_
bool AudioLib_SetVoicePitch_(u32 channel)
{
    u32 c = channel - 1;
    if (c < 32 && g_channelUsed.Test(c))
        return true;
    return false;
}

// FUNCTION: PMR 0x004AE3B4 // PSP: AudioLib_SetVoicePosition_
bool AudioLib_SetVoicePosition_(u32 channel, int pan)
{
    u32 c = channel - 1;
    if (c < 32 && g_channelUsed.Test(c)) {
        FSOUND_SetPan(g_channels[c].m_channel, (pan >> 8) + 0x80);
        return true;
    }
    return false;
}

// FUNCTION: PMR 0x004AE350 // PSP: AudioLib_SetVoiceVolume_
bool AudioLib_SetVoiceVolume_(u32 channel, u32 volume)
{
    u32 c = channel - 1;
    if (c < 32 && g_channelUsed.Test(c)) {
        int v = volume >> 7;
        g_channels[c].m_volume = v;
        FSOUND_SetVolume(g_channels[c].m_channel, (int)((float)v * g_groupVolume[g_channels[c].m_group] * g_sfxVolume));
        return true;
    }
    return false;
}

// FUNCTION: PMR 0x004AE148 // PSP: AudioLib_GetVoice_
int AudioLib_GetVoice_(u32 sample, int type, int mode, u32 volume, u32 pitch, int group)
{
    u32 s = sample - 1;
    if (s < 300 && g_sampleUsed.Test(s) && type == 1) {
        int c = FindBit(&g_channelUsed, 0, 31, 0);
        if (c != -1) {
            int ch = FSOUND_PlaySoundEx(-1, g_samples[s].m_handle, 0, 1);
            g_channels[c].m_channel = ch;
            if (ch == -1) {
                ReportError();
            } else {
                g_channelUsed.Set(c);
                g_channels[c].m_sample = &g_samples[s];
                int v = volume >> 7;
                g_channels[c].m_volume = v;
                g_channels[c].m_group = group;
                FSOUND_SetVolume(ch, (int)((float)v * g_groupVolume[group] * g_sfxVolume));
                if (mode == 2 || mode == 5)
                    FSOUND_SetPaused(g_channels[c].m_channel, 0);
                float rate = (float)g_samples[s].m_rate;
                FSOUND_SetFrequency(g_channels[c].m_channel, (int)((float)pitch / 65535.0f * rate));
                return c + 1;
            }
        }
    }
    return 0;
}

// FUNCTION: PMR 0x004AE29E
int SoundChannelCommand(u32 channel, int cmd)
{
    u32 c = channel - 1;
    if (c < 32 && g_channelUsed.Test(c)) {
        switch (cmd) {
        case 1:
            if (!FSOUND_IsPlaying(g_channels[c].m_channel))
                return 4;
            return FSOUND_GetPaused(g_channels[c].m_channel) ? 3 : 2;
        case 2:
            FSOUND_SetPaused(g_channels[c].m_channel, 0);
            break;
        case 3:
            FSOUND_SetPaused(g_channels[c].m_channel, 1);
            break;
        case 4:
            FSOUND_SetPaused(g_channels[c].m_channel, 1);
            FSOUND_SetCurrentPosition(g_channels[c].m_channel, 0);
            break;
        case 5:
            FSOUND_SetCurrentPosition(g_channels[c].m_channel, 0);
            FSOUND_SetPaused(g_channels[c].m_channel, 0);
            break;
        }
        return cmd;
    }
    return 0;
}

// FUNCTION: PMR 0x004AE410 // PSP: AudioLib_SetAllVoicesState_
int AudioLib_SetAllVoicesState_(int kind, int cmd)
{
    if (kind == 0) {
        switch (cmd) {
        case 3:
        case 4:
            Singleton<StreamingAudio>::pSingleton->PauseAll(true);
            break;
        case 2:
            Singleton<StreamingAudio>::pSingleton->PauseAll(false);
            break;
        }
    } else {
        for (u32 i = 0; i < 32; i++)
            SoundChannelCommand(i + 1, cmd);
    }
    return cmd;
}
