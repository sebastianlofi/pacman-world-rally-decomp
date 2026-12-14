#include "pmr/types.h"
#include "pmr/TimeHandler.h"
#include "pmr/Matrix.h"
#include <string.h>
struct __declspec(align(16)) SoundListener0
{
    Quaternion m_rot;
    Quaternion m_60;
    Vector m_axisX;
    Vector m_axisY;
    Vector m_axisZ;
    Matrix_Base m_xform;
};
#define PMR_SOUND_LISTENER SoundListener0
#include "pmr/SoundManager.h"
#line 17 "C:\\Projects_PMR\\BSLibs\\Engine\\Core\\SoundManager.cpp"

void* operator new[](size_t size, const char* file, int line);
void operator delete(void* p, const char* file, int line);

char SndLibInit_4AD401();
StreamingAudio* CreateMusicManager();

struct SoundVoice
{
    Vector m_pos;
    Vector m_10;
    float m_volume;
    u32 m_24;
    u32 m_sample;
    int m_handle;
    u32 m_used;
    float m_minDist;
    float m_maxDist;
    u8 pad3C[0x4C - 0x3C];
    u8 m_4C;
    u8 m_4D;
    u8 m_4E;
    u8 m_group;
    u8 m_priority;
    u8 pad51[0x60 - 0x51];
    SoundVoice();
};
struct SoundChannel
{
    u32 m_0;
    union {
        float m_volume;
        SoundFade m_fades[3];
    };
};
bool AudioLib_Init(u8 output);
extern "C" void AudioLib_SetMasterVolume(int a, int b, int volume);
extern "C" void SndSetMusicVolume_4AD56E(int volume);

void Sound_ReleaseSample(u32 sample);
void AudioLib_ReleaseVoice(u32 channel);

// FUNCTION: PMR 0x0049E160 // PSP: SoundManager::LoadAudioSample(signed char*, unsigned int)
int SoundManager::LoadAudioSample(signed char* data, unsigned int size)
{
    return 0;
}

// FUNCTION: PMR 0x0049E170 // PSP: SoundManager::DestroyAudioSample(int)
void SoundManager::DestroyAudioSample(int sample)
{
    Sound_ReleaseSample(sample);
}

// FUNCTION: PMR 0x0049E2A0 // PSP: SoundManager::StopAudioSample(int)
void SoundManager::StopAudioSample(int voice)
{
    AudioLib_ReleaseVoice(voice);
}

// FUNCTION: PMR 0x0049EB10
u8 SoundManager::CreateSoundManager(int voices, int channels)
{
    DestroySoundManager();
    if (SndLibInit_4AD401() == 1) {
        m_voiceCount = voices;
        m_channelCount = channels;
        m_voices = new (__FILE__, 0x59) SoundVoice[voices];
        m_channels = new (__FILE__, 0x5A) SoundChannel[channels];
        m_2A6 = false;
        m_10 = 0;
    }
    u8 ok;
    if (m_voices && m_channels)
        ok = true;
    else
        ok = false;
    m_lib = CreateMusicManager();
    u8 open = m_lib != 0;
    open &= ok;
    return open;
}

// FUNCTION: PMR 0x0049E750 // PSP: SoundManager::Reset()
void SoundManager::Reset()
{
    u8 output = 0;
    if (m_10)
        output = m_10->GetOutputType();
    AudioLib_Init(output);
    memset(m_listener, 0, sizeof(m_listener));
    m_listener[0] = 1.0f;
    m_listeners[0].m_rot = m_listeners[0].m_60.Identity();
    m_listeners[0].m_axisX(1.0f, 0.0f, 0.0f, 1.0f);
    m_listeners[0].m_axisY(0.0f, 1.0f, 0.0f, 1.0f);
    m_listeners[0].m_axisZ(0.0f, 0.0f, 1.0f, 1.0f);
    m_listeners[0].m_xform.Identity();
    m_29C = 0;
    memset(m_voices, 0, m_voiceCount * sizeof(SoundVoice));
    int i;
    for (i = 0; i < m_voiceCount; i++)
    {
        m_voices[i].m_handle = -1;
        m_voices[i].m_24 = 0;
        m_voices[i].m_4E = 1;
    }
    m_nextVoice = 0;
    memset(m_channels, 0, m_channelCount * sizeof(SoundChannel));
    for (i = 0; i < m_channelCount; i++)
    {
        m_channels[i].m_volume = 1.0f;
        m_channels[i].m_0 = 1;
    }
    m_2A4 = 0;
}

// FUNCTION: PMR 0x0049E8B0 // PSP: SoundManager::CreateSoundSource(SoundSource_Group, unsigned char)
int SoundManager::CreateSoundSource(u8 group, u8 flag)
{
    int start = m_nextVoice;
    do
    {
        if (m_nextVoice < m_voiceCount && m_voices[m_nextVoice].m_used == 0)
        {
            m_voices[m_nextVoice].m_used = 0;
            m_voices[m_nextVoice].m_pos = m_voices[m_nextVoice].m_10.Zero();
            m_voices[m_nextVoice].m_sample = 0;
            m_voices[m_nextVoice].m_handle = -1;
            m_voices[m_nextVoice].m_volume = 1.0f;
            m_voices[m_nextVoice].m_24 = 0;
            m_voices[m_nextVoice].m_minDist = 100.0f;
            m_voices[m_nextVoice].m_maxDist = 500.0f;
            m_voices[m_nextVoice].m_4C = 0;
            m_voices[m_nextVoice].m_4D = 0;
            m_voices[m_nextVoice].m_4E = flag;
            m_voices[m_nextVoice].m_group = group;
            m_voices[m_nextVoice].m_priority = 100;
            if (m_voices[m_nextVoice].m_group >= 6)
                m_voices[m_nextVoice].m_group = 0;
            m_nextVoice++;
            return m_nextVoice - 1;
        }
        if (++m_nextVoice >= m_voiceCount)
            m_nextVoice = 0;
    } while (m_nextVoice != start);
    return -1;
}

// FUNCTION: PMR 0x0049DE20
void SoundManager::MusicHearbeat()
{
    if (m_2A4 != 0)
        return;
    if (m_fades[0].m_time > 0.0f && m_fades[0].m_cur != m_fades[0].m_target) {
        m_fades[0].m_cur = (m_fades[0].m_target - m_fades[0].m_cur) * (g_fDeltaTimeMS  / m_fades[0].m_time) + m_fades[0].m_cur;
        m_fades[0].m_time -= g_fDeltaTimeMS ;
        if (m_fades[0].m_cur < 0.0f)
            m_fades[0].m_cur = 0.0f;
        AudioLib_SetMasterVolume(1, 0, (int)(m_fades[0].m_cur * 32767.0f));
    }
    SoundFade& b = m_fades[1];
    if (b.m_time > 0.0f && b.m_cur != b.m_target) {
        b.m_cur = (g_fDeltaTimeMS  / b.m_time) * (b.m_target - b.m_cur) + b.m_cur;
        b.m_time -= g_fDeltaTimeMS ;
        if (b.m_cur < 0.0f)
            b.m_cur = 0.0f;
        SndSetMusicVolume_4AD56E((int)(b.m_cur * 65536.0f));
    }
    if (m_fades[2].m_time > 0.0f && m_fades[2].m_cur != m_fades[2].m_target) {
        m_fades[2].m_cur = (m_fades[2].m_target - m_fades[2].m_cur) * (g_fDeltaTimeMS  / m_fades[2].m_time) + m_fades[2].m_cur;
        m_fades[2].m_time -= g_fDeltaTimeMS ;
        if (m_fades[2].m_cur < 0.0f)
            m_fades[2].m_cur = 0.0f;
        SndSetMusicVolume_4AD56E((int)(m_fades[2].m_cur * 65536.0f));
    }
}

// Volume settings: per fade a target and a time (0 = set now, scaled by the output and applied);
// optionally reset the channel groups, then the per-channel (or all-channel) fades.
struct SoundFadeSpec { float m_target; float m_time; };
struct SoundChannelSpec
{
    u8 m_all;
    u8 m_index;
    u8 m_group;
    u8 pad3;
    SoundFadeSpec* m_fades;
};
struct SoundSettings49E450
{
    u32 m_count;
    SoundChannelSpec* m_channels;
    SoundFadeSpec m_fades[3];
    u8 m_reset;
    u8 m_21;
    u8 pad22[2];
    u8* m_24;
};
extern "C" void SndReset_4AD56E(u8 a, u8 b);

// FUNCTION: PMR 0x0049E710 // STANDIN: emitted through a dead if (0) reference in SoundManager::ApplySettings
static float Clamp_f32(float v, float lo, float hi)
{
    if (v >= hi)
        return hi;
    if (v <= lo)
        return lo;
    return v;
}

// FUNCTION: PMR 0x0049E450
void SoundManager::MusicChange(SoundSettings49E450* s)
{
    if (0)
        Clamp_f32(0.0f, 0.0f, 0.0f);
    if (m_2A4 != 0 || !m_2A6)
        return;
    if (s->m_fades[0].m_time == 0.0f) {
        m_fades[0].m_cur = s->m_fades[0].m_target;
        if (m_10)
            m_fades[0].m_cur *= m_10->GetScale0();
        AudioLib_SetMasterVolume(1, 0, (int)(m_fades[0].m_cur * 32767.0f));
    } else
        m_fades[0].m_target = s->m_fades[0].m_target;
    m_fades[0].m_time = s->m_fades[0].m_time;
    if (s->m_fades[1].m_time == 0.0f) {
        m_fades[1].m_cur = s->m_fades[1].m_target;
        if (m_10)
            m_fades[1].m_cur *= m_10->GetScale1();
        SndSetMusicVolume_4AD56E((int)(m_fades[1].m_cur * 65536.0f));
    } else
        m_fades[1].m_target = s->m_fades[1].m_target;
    m_fades[1].m_time = s->m_fades[1].m_time;
    if (s->m_fades[2].m_time == 0.0f) {
        m_fades[2].m_cur = s->m_fades[2].m_target;
        if (m_10)
            m_fades[2].m_cur *= m_10->GetScale2();
        SndSetMusicVolume_4AD56E((int)(m_fades[2].m_cur * 65536.0f));
    } else
        m_fades[2].m_target = s->m_fades[2].m_target;
    m_fades[2].m_time = s->m_fades[2].m_time;
    if (s->m_reset == 1) {
        SndReset_4AD56E(s->m_21, *s->m_24);
        for (u32 i = 0; i < 15; i++)
            m_channels[i].m_0 = 0;
    }
    for (u32 e = 0; e < s->m_count; e++) {
        u32 last;
        u32 first;
        if (s->m_channels[e].m_all) {
            first = 0;
            last = m_channelCount;
        } else {
            first = s->m_channels[e].m_index;
            last = s->m_channels[e].m_index + 1;
        }
        for (u32 c = first; c < last; c++) {
            m_channels[c].m_0 = s->m_channels[e].m_group;
            if (s->m_channels[e].m_fades[0].m_time == 0.0f)
                m_channels[c].m_fades[0].m_cur = s->m_channels[e].m_fades[0].m_target;
            else
                m_channels[c].m_fades[0].m_target = s->m_channels[e].m_fades[0].m_target;
            m_channels[c].m_fades[0].m_time = s->m_channels[e].m_fades[0].m_time;
            if (s->m_channels[e].m_fades[1].m_time == 0.0f)
                m_channels[c].m_fades[1].m_cur = s->m_channels[e].m_fades[1].m_target;
            else
                m_channels[c].m_fades[1].m_target = s->m_channels[e].m_fades[1].m_target;
            m_channels[c].m_fades[1].m_time = s->m_channels[e].m_fades[1].m_time;
            if (s->m_channels[e].m_fades[2].m_time == 0.0f)
                m_channels[c].m_fades[2].m_cur = s->m_channels[e].m_fades[2].m_target;
            else
                m_channels[c].m_fades[2].m_target = s->m_channels[e].m_fades[2].m_target;
            m_channels[c].m_fades[2].m_time = s->m_channels[e].m_fades[2].m_time;
        }
    }
}
