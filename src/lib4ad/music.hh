#ifndef LIB4AD_MUSIC_HH
#define LIB4AD_MUSIC_HH

#include "pmr/types.h"
#include "pmr/TimeHandler.h"
#include "pmr/Singleton.h"

void DebugPrintf(const char* fmt, ...);
void AudioLib_Destroy_();
void AudioLib_DestroySong_();

struct StreamLoop {
    int m_value;
    StreamLoop() : m_value(0) {}
    StreamLoop(int v) : m_value(v) {}
    StreamLoop(const StreamLoop& o) : m_value(o.m_value) {}
};

class AudioStream {
public:
    AudioStream();
    virtual __declspec(noinline) ~AudioStream();
    virtual bool OpenImpl() { return false; }
    virtual void CloseImpl() {}
    virtual void PlayImpl() {}
    virtual void StopImpl() {}
    virtual void PauseImpl(bool paused) {}
    virtual void ApplyVolume() {}

    void Play();
    void Stop();
    void Pause(bool paused);
    void SetVolume(float volume);
    void Unload();
    void Load(const char* name, float volume, StreamLoop loop);
    static StreamLoop FLAG_LOOP;
    void FadeTo(const char* name, int fadeOut, int fadeIn);
    void Update();

    int m_4;
    float m_volume;
    int m_state;
    StreamLoop m_loop;
    char m_name[0x40];
    float m_fadeVolume;
    int m_fadeOut;
    int m_fadeIn;
    int m_fadeTime;
    char m_next[0x40];
};

class StreamingAudio : public Singleton<StreamingAudio> {
public:
    StreamingAudio();
    virtual ~StreamingAudio();
    virtual void UpdateImpl() {}

    AudioStream* GetStream(int i);
    void PauseAll(bool paused);
    void Update();
    void SetMasterVolume(float volume);
    void CloseAll();

    AudioStream* m_streams[2];
    bool m_paused[2];
};

extern float g_musicVolume;

#endif
