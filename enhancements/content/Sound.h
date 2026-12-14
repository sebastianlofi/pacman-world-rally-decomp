// Sound effects stored in a pack's sound block (FORMATS.md, "Sound block"): descriptors and
// sample decoding. PC (and GameCube) store 16-bit PCM; the PSP stores PlayStation ADPCM ("VAG"
// frames, 16 bytes -> 28 samples), which the importer decodes to 16-bit PCM for the PC.
#pragma once

#include "content/Bytes.h"
#include "content/Pack.h"

#include <vector>

namespace pmr { namespace enh { namespace content {

// Sound descriptor (0x20 bytes, in the sound data at header word kH_SoundDescs).
struct SoundDesc
{
    uint32_t data = 0;      // offset of the samples in the sound data (relocated at load)
    uint32_t size = 0;      // bytes
    uint32_t loop = 0;      // 0xFFFFFFFF = no loop (every retail sound)
    uint32_t rate = 0;      // Hz (22050 in the course packs)
    uint32_t w10 = 0;
    uint16_t volume = 0;    // 0x7FFF
    uint16_t flags = 0;     // 0x0010 on every platform
    uint32_t w18 = 0, w1c = 0;
};

std::vector<SoundDesc> ReadSounds(const PackFile& pack, const PackFile::Entry& e);
void WriteSound(const PackFile& pack, PackFile::Entry& e, size_t index, const SoundDesc& d);

// PlayStation ADPCM: decodes `size` bytes of 16-byte frames to PCM. Stops at an end flag (bit 0
// of the flag byte) after that frame. Returns the samples.
std::vector<int16_t> DecodePsAdpcm(const uint8_t* p, size_t size);

// PC / GameCube PCM16 of a descriptor (`bigEndian` for the GameCube).
std::vector<int16_t> ReadPcm16(const uint8_t* p, size_t size, bool bigEndian);

// Normalised correlation of two sample runs (best of small lags), for the oracle comparison.
double Correlation(const std::vector<int16_t>& a, const std::vector<int16_t>& b, int maxLag = 64);

} } }
