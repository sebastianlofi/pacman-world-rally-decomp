// Developer-only capture of the mixer's output (PMR_ENH_DEVELOPER builds): PMR_ENH_AUDIO_CAPTURE=<file.wav>
// writes every block the platform's audio stream asks the mixer for, as 16-bit PCM stereo, so music, effects
// and panning can be checked without playing anything (run with SDL_AUDIO_DRIVER=dummy: SDL still pulls the
// stream at the real rate). The header's sizes are rewritten after every block, so the file stays valid when
// the process is killed.
#pragma once
#include <cstdint>
#include <cstdio>
#include <string>

namespace pmr { namespace enh {

class WavCapture
{
public:
    ~WavCapture() { Close(); }
    // Opens (truncates) the file; a later Open with the same rate keeps appending to an open file.
    bool Open(const std::string& path, int sampleRate, int channels);
    // Interleaved float samples (-1..1, clipped), `frames` frames of `channels` samples.
    void Write(const float* samples, int frames);
    void Close();
    bool IsOpen() const { return m_file != nullptr; }
    uint64_t Frames() const { return m_frames; }

private:
    void WriteHeader();
    std::FILE* m_file = nullptr;
    int m_rate = 0;
    int m_channels = 0;
    uint64_t m_frames = 0;
};

} }
