// Software mixer of the enhanced build's FMOD 3 replacement (audio/Fsound.h): a fixed number of
// voices, each pulling frames from a PcmSource at its own frequency (linear interpolation), with
// FMOD's 0-255 volume and pan, pause, and a master volume. Output is interleaved stereo float at
// the mix rate; SDL3's audio stream converts it to the device (platform/sdl3/PlatformSDL3.cpp).
//
// Pan and volume law: FMOD 3.75's software mixer, bit for bit, measured with the
// game's own fmod.dll (fmodref.c). The game asks for FSOUND_HW2D voices, but no Windows since Vista has hardware
// DirectSound buffers, so FMOD mixes them in software. FMOD multiplies each sample by an integer gain per side, out
// of 256, made in truncating integer steps:
//   1. the pan table, constant power: left = floor(256 * sqrt((255 - pan) / 256)), right = floor(256 * sqrt(pan /
//      256)) (centre 128: 180 / 181, an edge 255 on its side and 0 on the other); FSOUND_STEREOPAN (-1), the default
//      of a stereo sound (the music streams): 255 on both sides, each channel to its own side;
//   2. the channel volume: volume (clamped to 0..255) times the SFX master volume / 255, truncated;
//   3. the pan table times that / 255, truncated.
// FSOUND_SPEAKERMODE_MONO plays every voice at pan 128 (a stereo sound keeps its two channels apart). The voices are
// summed and the sum clipped (no limiter). Measured at every volume x pan (66,048 points),
// at 3,521 master / volume / pan points, on stereo samples, streams and in the three speaker modes the game uses.
// What is not modelled: FMOD's per-voice truncation of each sample product to an integer (under 1
// LSB of 16 bits) and its resampler; the sources here are float.
#pragma once

#include <cstdint>
#include <vector>

namespace pmr { namespace enh { namespace audio {

// A source of PCM frames (one or two channels, float). Next() returns false after the last frame.
class PcmSource
{
public:
    virtual ~PcmSource() {}
    virtual int Channels() const = 0;
    virtual bool Next(float frame[2]) = 0;
    // Restart at `frame` (FSOUND_SetCurrentPosition). False = not possible.
    virtual bool Seek(uint32_t frame) = 0;
};

// Loop modes (FSOUND_LOOP_OFF / NORMAL / BIDI).
enum class LoopMode { Off, Normal, Bidi };

// Reads a PCM buffer owned elsewhere (a loaded sample), with looping.
class BufferSource : public PcmSource
{
public:
    BufferSource(const float* pcm, uint32_t frames, int channels, LoopMode loop, uint32_t loopStart, uint32_t loopEnd);
    int Channels() const override { return m_channels; }
    bool Next(float frame[2]) override;
    bool Seek(uint32_t frame) override;
    uint32_t Position() const { return m_pos; }
    const float* Data() const { return m_pcm; }

private:
    const float* m_pcm;
    uint32_t m_frames;
    int m_channels;
    LoopMode m_loop;
    uint32_t m_loopStart, m_loopEnd;   // [start, end) in frames
    uint32_t m_pos = 0;
    bool m_backwards = false;
};

// FMOD 3.75's integer gains, out of 256 (the law above).
struct PanSteps
{
    int left, right;
};
// Step 1: the pan table. pan < 0 = FSOUND_STEREOPAN.
PanSteps PanTable(int pan);
// Steps 1-3: what a voice's samples are multiplied by (/ 256) on each side; `mono` = FSOUND_SPEAKERMODE_MONO.
// pan table * (volume * master / 255) / 255, all integer.
PanSteps VoiceSteps(int volume, int pan, int master, bool mono);

struct PanGains
{
    float left, right;
};
// The pan table as gains (PanTable / 256): the law at volume and master volume 255.
PanGains PanLaw(int pan);
// VoiceSteps / 256: exact in float.
PanGains VoiceGains(int volume, int pan, int master, bool mono);

// What one voice contributed since the last TakeStats (developer measurements, Mixer::EnableStats): the summed
// squares of its interpolated source frames (before volume and pan) and of what it added to each output side.
struct VoiceStats
{
    uint64_t frames = 0;
    double in[2] = { 0, 0 };
    double out[2] = { 0, 0 };
};

class Mixer
{
public:
    Mixer() = default;
    ~Mixer();                                   // deletes the sources the voices own
    Mixer(const Mixer&) = delete;
    Mixer& operator=(const Mixer&) = delete;

    void Init(int rate, int voices);
    int Rate() const { return m_rate; }
    int VoiceCount() const { return (int)m_voices.size(); }

    // First voice that is not playing, -1 if none.
    int FindFree() const;
    // Starts `source` on `voice` (stops what was there). `owns` = delete the source when stopped.
    void Start(int voice, PcmSource* source, bool owns, int freq, int volume, int pan, bool paused);
    void Stop(int voice);
    bool IsPlaying(int voice) const;
    bool IsPaused(int voice) const;
    void SetPaused(int voice, bool paused);
    void SetVolume(int voice, int volume);      // 0-255
    void SetPan(int voice, int pan);            // 0-255, -1 = stereo pan
    void SetFrequency(int voice, int freq);     // Hz
    int Volume(int voice) const;
    int Pan(int voice) const;
    int Frequency(int voice) const;
    PcmSource* Source(int voice) const;
    // Seek the voice's source and restart its interpolation there.
    bool SetPosition(int voice, uint32_t frame);

    void SetMasterVolume(int volume);           // FSOUND_SetSFXMasterVolume, 0-255
    int MasterVolume() const { return m_master; }
    void SetMono(bool mono);                    // FSOUND_SPEAKERMODE_MONO: every voice at pan 128 (FMOD 3.75)
    // The port's music / SFX volume (game/AudioVolume.h): a float gain per voice group applied after FMOD's integer
    // law (1.0 = the law unchanged, bit for bit). Group 0 = sound effects (samples), 1 = music (streams); a voice is
    // in group 0 from Start until SetGroup.
    enum { kGroupEffects = 0, kGroupMusic = 1, kGroups = 2 };
    void SetGroup(int voice, int group);
    void SetGroupGain(int group, float gain);   // clamped to 0..1
    float GroupGain(int group) const { return group >= 0 && group < kGroups ? m_groupGain[group] : 1.0f; }

    // Writes `frames` frames of interleaved stereo float (clipped to +-1).
    void Mix(float* out, int frames);

    // Developer measurements: with stats on, Mix adds every
    // voice's contribution to its VoiceStats; TakeStats returns and clears them (also for a voice that ended).
    void EnableStats(bool on) { m_stats = on; }
    VoiceStats TakeStats(int voice);

private:
    struct Voice
    {
        PcmSource* source = nullptr;
        bool owns = false;
        bool active = false;
        bool paused = false;
        bool sourceEnded = false;
        int volume = 255;
        int group = kGroupEffects;
        int pan = 128;
        int freq = 44100;
        uint64_t step = 0;       // 32.32 source frames per output frame
        uint32_t frac = 0;       // 0.32 position between prev and cur
        float prev[2] = { 0, 0 };
        float cur[2] = { 0, 0 };
        VoiceStats stats;
    };
    void Prime(Voice& v);
    void Release(Voice& v);
    void UpdateStep(Voice& v);
    bool Valid(int voice) const { return voice >= 0 && voice < (int)m_voices.size(); }

    int m_rate = 44100;
    int m_master = 255;
    bool m_mono = false;
    bool m_stats = false;
    float m_groupGain[kGroups] = { 1.0f, 1.0f };
    std::vector<Voice> m_voices;
};

} } }
