// FMOD 3 replacement of the enhanced build: the 22 FSOUND functions the game calls
// (src/lib4ad/sound_fmod.cpp), with FMOD 3.75's names, signatures and the semantics the game
// relies on, on our own software mixer (audio/Mixer.h) and decoders (audio/Pcm.h, audio/Vorbis.h).
// The audio device is the platform's (IPlatform::OpenAudio, SDL3 audio stream); no FMOD code.
//
// Included by sound_fmod.cpp under PMR_ENHANCED in place of its fmod.dll import declarations
// (hooks/11-audio.patch), so it uses plain C types only.
//
// What the game uses (sound_fmod.cpp):
//   music  FSOUND_Stream_Open("Streams\\Win32\\<name>.ogg", FSOUND_HW2D | FSOUND_2D |
//          FSOUND_LOOP_NORMAL), Stream_PlayEx(FSOUND_FREE, .., paused), SetVolume (0-255),
//          SetPaused, IsPlaying, StopSound, Stream_Close. Ogg Vorbis, looping.
//   sounds FSOUND_Sample_Load(FSOUND_FREE, <memory>, FSOUND_HW2D | FSOUND_LOADRAW |
//          FSOUND_LOADMEMORY | FSOUND_SIGNED | FSOUND_MONO | FSOUND_16BITS | LOOP_OFF or LOOP_NORMAL,
//          0, <bytes>); PlaySoundEx(FSOUND_FREE, .., paused = 1), SetVolume, SetPaused,
//          SetFrequency (descriptor rate x pitch), SetPan, GetPaused, SetCurrentPosition(0),
//          IsPlaying (SoundUpdate frees finished channels), StopSound, Sample_Free.
//   system GetVersion (>= 3.75), SetOutput(FSOUND_OUTPUT_DSOUND), SetSpeakerMode, Init(44100, 32,
//          0), SetSFXMasterVolume(255), Update, Close, GetError (FMOD_ERRORS codes).
//
// Channel handles are as FMOD 3.6+: the channel index in the low 12 bits and a reuse count above,
// so a handle kept after its sound ended (and its channel was reused) is rejected: IsPlaying and
// GetPaused return 0, the setters fail with FMOD_ERR_INVALID_PARAM. A plain index (< 4096) is
// accepted too. Thread safety: every call and the device's mix callback take one lock.
#pragma once

#if defined(_WIN32) && !defined(_WIN64)
#define FSOUND_API __stdcall
#else
#define FSOUND_API
#endif

struct FSOUND_SAMPLE;
struct FSOUND_STREAM;

enum
{
    FSOUND_FREE = -1,
    FSOUND_UNMANAGED = -2,
    FSOUND_ALL = -3,
    FSOUND_STEREOPAN = -1
};

// Mode flags (FMOD 3.75 fmod.h values).
enum
{
    FSOUND_LOOP_OFF = 0x00000001,
    FSOUND_LOOP_NORMAL = 0x00000002,
    FSOUND_LOOP_BIDI = 0x00000004,
    FSOUND_8BITS = 0x00000008,
    FSOUND_16BITS = 0x00000010,
    FSOUND_MONO = 0x00000020,
    FSOUND_STEREO = 0x00000040,
    FSOUND_UNSIGNED = 0x00000080,
    FSOUND_SIGNED = 0x00000100,
    FSOUND_HW3D = 0x00001000,
    FSOUND_2D = 0x00002000,
    FSOUND_LOADMEMORY = 0x00008000,
    FSOUND_LOADRAW = 0x00010000,
    FSOUND_FORCEMONO = 0x00040000,
    FSOUND_HW2D = 0x00080000
};

enum
{
    FSOUND_OUTPUT_NOSOUND = 0,
    FSOUND_OUTPUT_DSOUND = 2,
    FSOUND_SPEAKERMODE_MONO = 2,
    FSOUND_SPEAKERMODE_STEREO = 4,
    FSOUND_SPEAKERMODE_SURROUND = 5
};

// FMOD_ERRORS
enum
{
    FMOD_ERR_NONE = 0,
    FMOD_ERR_BUSY = 1,
    FMOD_ERR_UNINITIALIZED = 2,
    FMOD_ERR_INIT = 3,
    FMOD_ERR_ALLOCATED = 4,
    FMOD_ERR_PLAY = 5,
    FMOD_ERR_FILE_NOTFOUND = 9,
    FMOD_ERR_FILE_FORMAT = 10,
    FMOD_ERR_FILE_BAD = 11,
    FMOD_ERR_MEMORY = 12,
    FMOD_ERR_INVALID_PARAM = 14,
    FMOD_ERR_CHANNEL_ALLOC = 16
};

#ifdef __cplusplus
extern "C" {
#endif

int FSOUND_API FSOUND_GetError(void);
float FSOUND_API FSOUND_GetVersion(void);
signed char FSOUND_API FSOUND_SetOutput(int outputtype);
signed char FSOUND_API FSOUND_SetSpeakerMode(unsigned int speakermode);
signed char FSOUND_API FSOUND_Init(int mixrate, int maxsoftwarechannels, unsigned int flags);
void FSOUND_API FSOUND_Close(void);
void FSOUND_API FSOUND_Update(void);
void FSOUND_API FSOUND_SetSFXMasterVolume(int volume);

FSOUND_SAMPLE* FSOUND_API FSOUND_Sample_Load(int index, const char* name_or_data, unsigned int inputmode, int offset, int length);
void FSOUND_API FSOUND_Sample_Free(FSOUND_SAMPLE* sptr);
int FSOUND_API FSOUND_PlaySoundEx(int channel, FSOUND_SAMPLE* sptr, void* dsp, signed char startpaused);

FSOUND_STREAM* FSOUND_API FSOUND_Stream_Open(const char* name_or_data, unsigned int mode, int offset, int length);
signed char FSOUND_API FSOUND_Stream_Close(FSOUND_STREAM* stream);
int FSOUND_API FSOUND_Stream_PlayEx(int channel, FSOUND_STREAM* stream, void* dsp, signed char startpaused);

signed char FSOUND_API FSOUND_StopSound(int channel);
signed char FSOUND_API FSOUND_IsPlaying(int channel);
signed char FSOUND_API FSOUND_SetPaused(int channel, signed char paused);
signed char FSOUND_API FSOUND_GetPaused(int channel);
signed char FSOUND_API FSOUND_SetVolume(int channel, int vol);
signed char FSOUND_API FSOUND_SetPan(int channel, int pan);
signed char FSOUND_API FSOUND_SetFrequency(int channel, int freq);
signed char FSOUND_API FSOUND_SetCurrentPosition(int channel, unsigned int offset);

#ifdef __cplusplus
}

namespace pmr { namespace enh { namespace audio {

// The platform's audio output (registered by the SDL3 runtime at start-up). FSOUND_Init opens it
// at the game's mix rate with `mix` as the callback (interleaved stereo float); without one,
// FSOUND_Init still succeeds and nothing is heard (MixFrames can be called directly).
struct OutputDevice
{
    void* user;
    bool (*open)(void* user, int rate, void (*mix)(void* mixUser, float* out, int frames), void* mixUser);
    void (*close)(void* user);
};
void SetOutputDevice(const OutputDevice* device);

// Mixes `frames` frames of interleaved stereo float (the device callback; tests call it directly).
void MixFrames(float* out, int frames);
// Number of mixer voices FSOUND_Init creates for `maxsoftwarechannels` (FMOD's hardware 2D voices
// come on top of the software ones: the game's 32 sound channels plus its 2 music streams).
int VoicesForChannels(int maxsoftwarechannels);

} } }
#endif
