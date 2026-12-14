#ifndef BSLIBS_AUDIO_WIN32_FMOD_H
#define BSLIBS_AUDIO_WIN32_FMOD_H

#include "pmr/types.h"

struct FSOUND_SAMPLE;
struct FSOUND_STREAM;
extern "C" {
int __stdcall FSOUND_GetError();
FSOUND_STREAM* __stdcall FSOUND_Stream_Open(const char* name, u32 mode, int offset, int length);
signed char __stdcall FSOUND_Stream_Close(FSOUND_STREAM* stream);
signed char __stdcall FSOUND_SetPaused(int channel, signed char paused);
signed char __stdcall FSOUND_SetVolume(int channel, int volume);
int __stdcall FSOUND_Stream_PlayEx(int channel, FSOUND_STREAM* stream, void* dsp, signed char paused);
signed char __stdcall FSOUND_StopSound(int channel);
signed char __stdcall FSOUND_IsPlaying(int channel);
signed char __stdcall FSOUND_SetOutput(int outputtype);
float __stdcall FSOUND_GetVersion();
signed char __stdcall FSOUND_SetSpeakerMode(u32 mode);
signed char __stdcall FSOUND_Init(int mixrate, int maxchannels, u32 flags);
void __stdcall FSOUND_Close();
void __stdcall FSOUND_Update();
void __stdcall FSOUND_SetSFXMasterVolume(int volume);
FSOUND_SAMPLE* __stdcall FSOUND_Sample_Load(int index, const char* name, u32 mode, int offset, int length);
void __stdcall FSOUND_Sample_Free(FSOUND_SAMPLE* sample);
signed char __stdcall FSOUND_SetFrequency(int channel, int freq);
int __stdcall FSOUND_PlaySoundEx(int channel, FSOUND_SAMPLE* sample, void* dsp, signed char paused);
signed char __stdcall FSOUND_GetPaused(int channel);
signed char __stdcall FSOUND_SetCurrentPosition(int channel, u32 offset);
signed char __stdcall FSOUND_SetPan(int channel, int pan);
}

#endif
