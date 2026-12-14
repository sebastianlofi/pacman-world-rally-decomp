// Ogg Vorbis I decoder for the music streams (Streams\Win32\*.ogg) of the enhanced build.
//
// Our own implementation of the Xiph.Org Vorbis I specification (Ogg framing, codebooks, floor 1,
// residues 0/1/2, channel coupling, IMDCT, windowed overlap-add); no third-party code. The PC
// streams are libVorbis 1.1 (20050304) encodes: 44.1 / 48 kHz stereo and one 15 kHz mono file,
// floor type 1 only. Floor type 0 (only written by pre-1.0 encoders) is rejected at Open.
//
// The whole file is kept in memory by the caller; output is interleaved float, nominal +-1.
#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

namespace pmr { namespace enh { namespace audio {

class VorbisDecoder
{
public:
    VorbisDecoder();
    ~VorbisDecoder();
    VorbisDecoder(const VorbisDecoder&) = delete;
    VorbisDecoder& operator=(const VorbisDecoder&) = delete;

    // `data` must stay valid while the decoder is used. False = not an Ogg Vorbis I stream (or a
    // feature the decoder does not support, see Error()).
    bool Open(const uint8_t* data, size_t size);
    int Channels() const;
    int Rate() const;
    // Up to `frames` frames of interleaved float; returns the frames written, 0 at the end.
    int Read(float* out, int frames);
    // Back to the first sample.
    bool Rewind();
    // Length in frames from the last page's granule position (0 if unknown).
    uint64_t TotalFrames() const;
    const char* Error() const;

    // The inverse MDCT used by the decoder (n = block size, power of two >= 16): n/2 coefficients
    // in, n samples out, y[i] = sum_k X[k] cos(2pi/n (i + 1/2 + n/4)(k + 1/2)). Exposed for tests.
    static void InverseMdct(int n, const float* in, float* out);
    // floor1_inverse_dB_table of the specification.
    static float InverseDb(int i);

private:
    struct Impl;
    std::unique_ptr<Impl> m;
};

// Decodes a whole Ogg Vorbis file into interleaved float (for FSOUND_Sample_Load of an .ogg).
bool DecodeVorbisAll(const uint8_t* data, size_t size, std::vector<float>* pcm, int* channels, int* rate);

} } }
