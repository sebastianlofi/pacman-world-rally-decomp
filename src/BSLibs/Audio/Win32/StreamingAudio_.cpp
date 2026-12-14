#include "lib4ad/music.hh"
#include <string.h>

#include "fmod.h"

void* AllocMem(u32 size);
void FreeMem(void* p);
void DebugPrintf(const char* fmt, ...);
void Nop();

// FUNCTION: PMR 0x004AD916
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

class FmodStream : public AudioStream {
public:
    FmodStream();
    virtual ~FmodStream();
    virtual bool OpenImpl();
    virtual void CloseImpl();
    virtual void PlayImpl();
    virtual void StopImpl();
    virtual void PauseImpl(bool paused);
    virtual void ApplyVolume();

    FSOUND_STREAM* m_stream;
    int m_channel;
};

// FUNCTION: PMR 0x004AD9E6
FmodStream::FmodStream()
{
    m_stream = 0;
    m_channel = -1;
}

// FUNCTION: PMR 0x004ADA06
FmodStream::~FmodStream()
{
    Unload();
}

// FUNCTION: PMR 0x004ADA3E
bool FmodStream::OpenImpl()
{
    char path[260];
    strcpy(path, "Streams\\Win32\\");
    strcat(path, m_name);
    strcat(path, ".ogg");
    m_stream = FSOUND_Stream_Open(path, 0x82002, 0, 0);
    if (!m_stream) {
        ReportError();
        return false;
    }
    return true;
}

// FUNCTION: PMR 0x004ADAFD
void FmodStream::CloseImpl()
{
    if (m_stream) {
        FSOUND_Stream_Close(m_stream);
        m_stream = 0;
        m_channel = -1;
    }
}

float g_musicVolume = 1.0f;

// FUNCTION: PMR 0x004ADB20
void FmodStream::PlayImpl()
{
    m_channel = FSOUND_Stream_PlayEx(-1, m_stream, 0, 1);
    FSOUND_SetVolume(m_channel, (int)(g_musicVolume * m_volume * 255.0f));
    FSOUND_SetPaused(m_channel, 0);
}

// FUNCTION: PMR 0x004ADB68
void FmodStream::StopImpl()
{
    if (m_channel != -1) {
        if (FSOUND_IsPlaying(m_channel))
            FSOUND_StopSound(m_channel);
        m_channel = -1;
    }
}

// FUNCTION: PMR 0x004ADB94
void FmodStream::PauseImpl(bool paused)
{
    if (m_channel != -1)
        FSOUND_SetPaused(m_channel, paused);
}

// FUNCTION: PMR 0x004ADBAC
void FmodStream::ApplyVolume()
{
    if (m_channel != -1)
        FSOUND_SetVolume(m_channel, (int)(g_musicVolume * m_volume * 255.0f));
}

class FmodMusicManager : public StreamingAudio {
public:
    FmodMusicManager(int unused);
    virtual ~FmodMusicManager();

    bool m_ready;
};

// FUNCTION: PMR 0x004ADBD5
FmodMusicManager::FmodMusicManager(int unused)
{
    m_ready = false;
    g_musicVolume = 1.0f;
    for (u32 i = 0; i < 2; i++) {
        FmodStream* s = new FmodStream;
        s->m_4 = i;
        m_streams[i] = s;
    }
    m_ready = true;
}

// FUNCTION: PMR 0x004ADC51
FmodMusicManager::~FmodMusicManager()
{
    for (int i = 0; i < 2; i++) {
        if (m_streams[i])
            delete m_streams[i];
    }
}

// FUNCTION: PMR 0x004ADCA0
void StreamingAudio::SetMasterVolume(float volume)
{
    g_musicVolume = volume;
    for (int i = 0; i < 2; i++)
        m_streams[i]->ApplyVolume();
}

// FUNCTION: PMR 0x004ADCC4
void StreamingAudio::CloseAll()
{
    for (int i = 0; i < 2; i++)
        m_streams[i]->Unload();
}

// FUNCTION: PMR 0x004ADCDC
StreamingAudio* CreateMusicManager()
{
    return new FmodMusicManager(0);
}

// FUNCTION: PMR 0x004ADD0F sym=??_GFmodStream@@UAEPAXI@Z
// FUNCTION: PMR 0x004ADD2B sym=??_GFmodMusicManager@@UAEPAXI@Z
