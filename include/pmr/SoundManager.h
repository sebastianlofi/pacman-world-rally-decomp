#ifndef PMR_SOUNDMANAGER_H
#define PMR_SOUNDMANAGER_H

#include "pmr/types.h"
#include "pmr/Process_Base.h"
#include "pmr/Singleton.h"

class ProcessManager;
class StreamingAudio;
struct SoundVoice;
struct SoundChannel;
struct SoundSettings49E450;
struct Entry49E240;
struct Entry49E210;
struct Channel49E1C0;
struct Channel49DFF0;
class VSoundSource;

// A volume fade (current, target, remaining time).
struct SoundFade
{
    float m_cur;
    float m_target;
    float m_time;
};

class SoundOutput
{
public:
    virtual float GetScale0(); virtual float GetScale1(); virtual float GetScale2();
    virtual void V3(); virtual void V4();
    virtual void V5(); virtual void V6();
    virtual u8 GetOutputType();
};

struct __declspec(align(16)) SoundListenerData { float m_f[0x24]; };
#ifndef PMR_SOUND_LISTENER
#define PMR_SOUND_LISTENER SoundListenerData
#endif

class SoundManager
{
public:
    SoundManager();
    virtual ~SoundManager();
    void DestroySoundManager();
    void MusicHearbeat();
    void StreamingAudioHeartbeat();
    void SetSoundSource(int voice, int param, const void* value);
    int LoadAudioSample(signed char* data, unsigned int size);
    void DestroyAudioSample(int sample);
    void SetTotalListeners(u32 n);
    void PlaySoundSource(int voice);
    void StopSoundSource(int voice);
    bool IsSoundSourceActive(int voice);
    u8 IsSoundSourceLooping(int voice);
    int PlayAudioSample(int sample, u32 volume, u32 pitch, int group, u32 flag);
    void StopAudioSample(int voice);
    void SetAudioSample(u32 h, int param, u32 value);
    void Pause(char pause);
    void LoadSong(__w64 unsigned int a, __w64 unsigned int b);
    void PlaySong();
    void MusicChange(SoundSettings49E450* s);
    void Reset();
    int CreateSoundSource(u8 group, u8 flag);
    void SetSoundListener(int listener, int param, const void* value);
    u8 CreateSoundManager(int voices, int channels);
    void SFX_ProcessSource(int voice);
    void SFX_Heartbeat();
    void SetSoundOutput(SoundOutput* o) { m_output = o; }
    Channel49DFF0* Channels();

    union {
        SoundOutput* m_output;
        SoundOutput* m_10;
        VSoundSource* m_source;
    };
    union {
        SoundFade m_fades[3];
        float m_listener[12];
        float m_14;                 // the sound volume (m_fades[0].m_cur)
    };
    union {
        SoundVoice* m_voices;
        __w64 unsigned int m_44;
        Entry49E240* m_entries;
        Entry49E210* m_activeEntries;
        Channel49E1C0* m_stopEntries;
        Channel49DFF0* m_params;
    };
    union {
        SoundChannel* m_channels;
        __w64 unsigned int m_48;
    };
    u8 pad4C[0x50 - 0x4C];
    PMR_SOUND_LISTENER m_listeners[4];
    union {
        StreamingAudio* m_lib;
        __w64 unsigned int m_290;
    };
    union { int m_voiceCount; u32 m_294; };
    union { int m_channelCount; u32 m_298; };
    union { u32 m_29C; u32 m_29c; };
    union { int m_nextVoice; int m_2A0; };
    union { u16 m_2A4; s16 m_pause; u16 m_2a4; };
    union { u8 m_2A6; u8 m_2a6; };
    u8 pad2a7[0x2B0 - 0x2A7];
};

class SoundManager_Process : public SoundManager, public Process_Base, public Singleton<SoundManager_Process>
{
public:
    SoundManager_Process();
    void Destroy();
    virtual ~SoundManager_Process();
    u8 Create(u32 voices, u32 channels);
    virtual void ProcessAdded(ProcessManager* mgr, Process_Base* p);
    virtual void ProcessRemoved(ProcessManager* mgr, Process_Base* p);
    virtual bool Shutdown(ProcessManager* mgr);
    virtual bool Startup(ProcessManager* mgr);
    virtual void Heartbeat(ProcessManager* mgr);
};

#if !defined(_MSC_VER)
#include <stddef.h>
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(sizeof(PMR_SOUND_LISTENER) == 0x90 && alignof(PMR_SOUND_LISTENER) == 16, "listener view: 0x90 bytes, 16-aligned");
static_assert(sizeof(void*) != 8 || offsetof(SoundManager, m_voices) == 0x40, "native SoundManager::m_voices");
static_assert(sizeof(void*) != 8 || offsetof(SoundManager, m_listeners) == 0x60, "native SoundManager::m_listeners");
static_assert(sizeof(void*) != 8 || offsetof(SoundManager, m_lib) == 0x2A0, "native SoundManager::m_lib");
static_assert(sizeof(void*) != 8 || sizeof(SoundManager) == 0x2D0, "native SoundManager size (Game.cpp's view)");
static_assert(sizeof(void*) != 8 || sizeof(SoundManager_Process) == 0x2F0, "native SoundManager_Process size (Game.cpp's view)");
#pragma clang diagnostic pop
#endif
PMR_OFFSET(SoundManager, m_output, 0x10);
PMR_OFFSET(SoundManager, m_voices, 0x44);
PMR_OFFSET(SoundManager, m_listeners, 0x50);
PMR_OFFSET(SoundManager, m_lib, 0x290);
PMR_OFFSET(SoundManager, m_29C, 0x29C);
PMR_OFFSET(SoundManager, m_2A6, 0x2A6);
PMR_SIZE(SoundManager, 0x2B0);

#endif
