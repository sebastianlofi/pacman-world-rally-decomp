// PCM decoders of the FMOD 3 replacement: raw PCM (FSOUND_LOADRAW, the game's sound effects) and
// RIFF WAVE. Output is interleaved float, nominal +-1.
//
// The game's sound effects (sound descriptors of 0x20 bytes in the .xpc packs, loaded by
// SoundLoad 0x004ADFC5 with FSOUND_LOADMEMORY | FSOUND_LOADRAW | FSOUND_16BITS | FSOUND_MONO |
// FSOUND_SIGNED) are raw signed 16-bit little-endian mono PCM; their rate (mostly 22050 Hz) comes
// from the descriptor through FSOUND_SetFrequency.
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace pmr { namespace enh { namespace audio {

// Raw PCM: 8 or 16 bits, signed or unsigned, 1 or 2 channels, little-endian.
void DecodeRawPcm(const uint8_t* data, size_t bytes, int bits, bool isSigned, int channels, std::vector<float>* pcm);

// RIFF WAVE with PCM (8/16/24/32-bit integer) or IEEE float (32-bit) data, 1 or 2 channels.
// loopStart / loopEnd from a "smpl" chunk if present (else 0 / 0).
struct WavInfo
{
    int channels = 0;
    int rate = 0;
    uint32_t loopStart = 0, loopEnd = 0;
};
bool DecodeWav(const uint8_t* data, size_t size, std::vector<float>* pcm, WavInfo* info);

} } }
