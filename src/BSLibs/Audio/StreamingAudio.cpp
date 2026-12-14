#include "lib4ad/music.hh"
#include "pmr/TimeHandler.h"
#include <string.h>

// FUNCTION: PMR 0x004AD58B
AudioStream::~AudioStream() {}

// FUNCTION: PMR 0x004AD595 // PSP: AudioStream::Play()
void AudioStream::Play()
{
    if (m_state != 1 && m_state == 2) {
        PlayImpl();
        m_state = 1;
    }
}

// FUNCTION: PMR 0x004AD5B3 // PSP: AudioStream::Stop()
void AudioStream::Stop()
{
    if (m_state != 2 && m_state != 0) {
        StopImpl();
        m_state = 2;
    }
}

// FUNCTION: PMR 0x004AD5D0 // PSP: AudioStream::Pause(bool)
void AudioStream::Pause(bool paused)
{
    if (paused) {
        if (m_state == 1) {
            PauseImpl(true);
            m_state = 3;
        }
    } else if (m_state == 3) {
        PauseImpl(false);
        m_state = 1;
    }
}

// FUNCTION: PMR 0x004AD60A
void AudioStream::SetVolume(float volume)
{
    if (volume != m_volume) {
        m_volume = volume;
        ApplyVolume();
    }
}

// FUNCTION: PMR 0x004AD629 // PSP: StreamingAudio::GetStream(unsigned int)
AudioStream* StreamingAudio::GetStream(int i)
{
    return m_streams[i];
}

// FUNCTION: PMR 0x004AD634 // PSP: StreamingAudio::PauseAll(bool)
void StreamingAudio::PauseAll(bool paused)
{
    if (paused) {
        for (u32 i = 0; i < 2; i++) {
            if (m_streams[i] && m_streams[i]->m_state == 1) {
                m_paused[i] = true;
                m_streams[i]->Pause(true);
            }
        }
    } else {
        for (u32 i = 0; i < 2; i++) {
            m_paused[i] = false;
            if (m_streams[i] && m_streams[i]->m_state == 3)
                m_streams[i]->Pause(false);
        }
    }
}

// FUNCTION: PMR 0x004AD696
AudioStream::AudioStream()
{
    m_volume = 1.0f;
    m_4 = -1;
    m_state = 0;
    m_loop = 0;
    m_fadeOut = 0;
    m_fadeIn = 0;
    m_fadeTime = 0;
}

// FUNCTION: PMR 0x004AD6D8 // PSP: AudioStream::Unload()
void AudioStream::Unload()
{
    if (m_state != 0) {
        Stop();
        CloseImpl();
        m_state = 0;
    }
}

// FUNCTION: PMR 0x004AD6F3
StreamingAudio::StreamingAudio()
{
    memset(m_paused, 0, sizeof(m_paused));
}

// FUNCTION: PMR 0x004AD70B
StreamingAudio::~StreamingAudio() {}

// FUNCTION: PMR 0x004AD6BC sym=??_GAudioStream@@UAEPAXI@Z
// FUNCTION: PMR 0x004AD8D4 sym=??_GStreamingAudio@@UAEPAXI@Z
// FUNCTION: PMR 0x004AD592 sym=?PauseImpl@AudioStream@@UAEX_N@Z

// GLOBAL: PMR 0x0050B6A0
StreamLoop AudioStream::FLAG_LOOP(1);

// FUNCTION: PMR 0x004AD719 // PSP: AudioStream::Load(const char*, float, Set<AudioStream::PlaybackFlags>)
void AudioStream::Load(const char* name, float volume, StreamLoop loop)
{
    if (m_state != 0) {
        Stop();
        Unload();
    }
    strncpy(m_name, name, 0x40);
    m_volume = volume;
    m_loop = loop;
    if (OpenImpl())
        m_state = 2;
}

// FUNCTION: PMR 0x004AD764
void AudioStream::FadeTo(const char* name, int fadeOut, int fadeIn)
{
    if (fadeOut < 1)
        fadeOut = 1;
    if (fadeIn < 1)
        fadeIn = 1;
    m_fadeVolume = m_volume;
    m_fadeTime = 0;
    m_fadeOut = fadeOut;
    m_fadeIn = fadeIn;
    strncpy(m_next, name, 0x40);
    if (m_state != 1) {
        m_fadeOut = 0;
        Load(m_next, 0.0f, m_loop);
        Play();
        m_fadeTime = 0;
        SetVolume(0.0f);
    }
}

// FUNCTION: PMR 0x004AD7DF
void AudioStream::Update()
{
    if (m_state == 1) {
        if (m_fadeOut > 0) {
            m_fadeTime += g_iDeltaTimeMS ;
            if (m_fadeTime > m_fadeOut) {
                m_fadeOut = 0;
                Load(m_next, 0.0f, m_loop);
                Play();
                m_fadeTime = 0;
                SetVolume(0.0f);
            } else {
                float volume = ((float)(m_fadeOut - m_fadeTime)) / ((float)m_fadeOut) * m_fadeVolume;
                SetVolume(volume);
            }
        } else if (m_fadeIn > 0) {
            m_fadeTime += g_iDeltaTimeMS ;
            if (m_fadeTime > m_fadeIn) {
                m_fadeIn = 0;
                m_fadeTime = 0;
                SetVolume(m_fadeVolume);
            } else {
                float volume = ((float)m_fadeTime) / ((float)m_fadeIn) * m_fadeVolume;
                SetVolume(volume);
            }
        }
    } else if (m_state == 2) {
        if (m_fadeOut != 0 || m_fadeIn != 0) {
            m_fadeOut = 0;
            m_fadeIn = 0;
            m_fadeTime = 0;
            SetVolume(m_fadeVolume);
        }
    }
}

// FUNCTION: PMR 0x004AD8F0
void StreamingAudio::Update()
{
    for (int i = 0; i < 2; i++) {
        if (m_streams[i])
            m_streams[i]->Update();
    }
    UpdateImpl();
}
