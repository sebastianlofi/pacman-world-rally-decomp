#include "audio/Mixer.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <utility>

namespace pmr { namespace enh { namespace audio {

BufferSource::BufferSource(const float* pcm, uint32_t frames, int channels, LoopMode loop, uint32_t loopStart,
                           uint32_t loopEnd)
    : m_pcm(pcm), m_frames(frames), m_channels(channels), m_loop(loop)
{
    if (loopEnd == 0 || loopEnd > frames)
        loopEnd = frames;
    if (loopStart >= loopEnd)
        loopStart = 0;
    m_loopStart = loopStart;
    m_loopEnd = loopEnd;
    if (m_loop == LoopMode::Bidi && m_loopEnd - m_loopStart < 2)
        m_loop = LoopMode::Normal;
}

bool BufferSource::Next(float frame[2])
{
    if (m_pos >= m_frames)
        return false;
    const float* s = m_pcm + (size_t)m_pos * (size_t)m_channels;
    frame[0] = s[0];
    frame[1] = m_channels > 1 ? s[1] : s[0];
    switch (m_loop) {
    case LoopMode::Off:
        m_pos++;
        break;
    case LoopMode::Normal:
        m_pos++;
        if (m_pos >= m_loopEnd)
            m_pos = m_loopStart;
        break;
    case LoopMode::Bidi:
        if (!m_backwards) {
            if (m_pos + 1 >= m_loopEnd) {
                m_backwards = true;
                m_pos--;
            } else {
                m_pos++;
            }
        } else {
            if (m_pos <= m_loopStart) {
                m_backwards = false;
                m_pos++;
            } else {
                m_pos--;
            }
        }
        break;
    }
    return true;
}

bool BufferSource::Seek(uint32_t frame)
{
    if (frame > m_frames)
        return false;
    m_pos = frame;
    m_backwards = false;
    return true;
}

PanSteps PanTable(int pan)
{
    if (pan < 0)
        return PanSteps{ 255, 255 };
    if (pan > 255)
        pan = 255;
    // floor(256 * sqrt(x / 256)) = floor(sqrt(256 * x)): an integer square root, exact
    auto isqrt = [](int n) {
        int r = (int)std::sqrt((double)n);
        while (r * r > n)
            r--;
        while ((r + 1) * (r + 1) <= n)
            r++;
        return r;
    };
    return PanSteps{ isqrt(256 * (255 - pan)), isqrt(256 * pan) };
}

PanSteps VoiceSteps(int volume, int pan, int master, bool mono)
{
    volume = std::clamp(volume, 0, 255);
    master = std::clamp(master, 0, 255);
    PanSteps p = PanTable(mono ? 128 : pan);
    // FMOD 3.75: the master volume scales the channel volume first; each step truncates (measured, Mixer.h)
    int v = volume * master / 255;
    return PanSteps{ p.left * v / 255, p.right * v / 255 };
}

PanGains PanLaw(int pan)
{
    PanSteps p = PanTable(pan);
    return PanGains{ (float)p.left / 256.0f, (float)p.right / 256.0f };
}

PanGains VoiceGains(int volume, int pan, int master, bool mono)
{
    PanSteps p = VoiceSteps(volume, pan, master, mono);
    return PanGains{ (float)p.left / 256.0f, (float)p.right / 256.0f };
}

Mixer::~Mixer()
{
    for (Voice& v : m_voices)
        Release(v);
}

void Mixer::Init(int rate, int voices)
{
    for (Voice& v : m_voices)
        Release(v);
    m_rate = rate > 0 ? rate : 44100;
    m_voices.assign((size_t)(voices > 0 ? voices : 1), Voice());
    m_master = 255;
    m_mono = false;
}

int Mixer::FindFree() const
{
    for (size_t i = 0; i < m_voices.size(); i++)
        if (!m_voices[i].active)
            return (int)i;
    return -1;
}

void Mixer::Release(Voice& v)
{
    if (v.owns)
        delete v.source;
    v.source = nullptr;
    v.owns = false;
    v.active = false;
    v.paused = false;
}

void Mixer::UpdateStep(Voice& v)
{
    v.step = ((uint64_t)(uint32_t)v.freq << 32) / (uint64_t)m_rate;
}

void Mixer::Prime(Voice& v)
{
    v.frac = 0;
    v.sourceEnded = false;
    if (!v.source->Next(v.prev)) {
        v.prev[0] = v.prev[1] = 0.0f;
        v.cur[0] = v.cur[1] = 0.0f;
        v.sourceEnded = true;
        v.active = false;
        return;
    }
    if (!v.source->Next(v.cur)) {
        v.cur[0] = v.cur[1] = 0.0f;
        v.sourceEnded = true;
    }
}

void Mixer::Start(int voice, PcmSource* source, bool owns, int freq, int volume, int pan, bool paused)
{
    if (!Valid(voice))
        return;
    Voice& v = m_voices[(size_t)voice];
    Release(v);
    v.source = source;
    v.owns = owns;
    v.active = source != nullptr;
    v.paused = paused;
    v.volume = std::clamp(volume, 0, 255);
    v.group = kGroupEffects;
    v.pan = pan < 0 ? -1 : std::min(pan, 255);
    v.freq = std::clamp(freq, 100, 705600);
    UpdateStep(v);
    if (v.active)
        Prime(v);
    if (!v.active)
        Release(v);
}

void Mixer::Stop(int voice)
{
    if (Valid(voice))
        Release(m_voices[(size_t)voice]);
}

bool Mixer::IsPlaying(int voice) const { return Valid(voice) && m_voices[(size_t)voice].active; }
bool Mixer::IsPaused(int voice) const { return Valid(voice) && m_voices[(size_t)voice].paused; }
int Mixer::Volume(int voice) const { return Valid(voice) ? m_voices[(size_t)voice].volume : 0; }
int Mixer::Pan(int voice) const { return Valid(voice) ? m_voices[(size_t)voice].pan : 0; }
int Mixer::Frequency(int voice) const { return Valid(voice) ? m_voices[(size_t)voice].freq : 0; }
PcmSource* Mixer::Source(int voice) const { return Valid(voice) ? m_voices[(size_t)voice].source : nullptr; }

void Mixer::SetPaused(int voice, bool paused)
{
    if (Valid(voice))
        m_voices[(size_t)voice].paused = paused;
}

void Mixer::SetVolume(int voice, int volume)
{
    if (Valid(voice))
        m_voices[(size_t)voice].volume = std::clamp(volume, 0, 255);
}

void Mixer::SetPan(int voice, int pan)
{
    if (Valid(voice))
        m_voices[(size_t)voice].pan = pan < 0 ? -1 : std::min(pan, 255);
}

void Mixer::SetFrequency(int voice, int freq)
{
    if (!Valid(voice))
        return;
    Voice& v = m_voices[(size_t)voice];
    v.freq = std::clamp(freq, 100, 705600);
    UpdateStep(v);
}

bool Mixer::SetPosition(int voice, uint32_t frame)
{
    if (!Valid(voice) || !m_voices[(size_t)voice].active)
        return false;
    Voice& v = m_voices[(size_t)voice];
    if (!v.source->Seek(frame))
        return false;
    Prime(v);
    if (!v.active)
        Release(v);
    return true;
}

VoiceStats Mixer::TakeStats(int voice)
{
    VoiceStats st;
    if (Valid(voice))
        std::swap(st, m_voices[(size_t)voice].stats);
    return st;
}

void Mixer::SetMasterVolume(int volume) { m_master = std::clamp(volume, 0, 255); }
void Mixer::SetMono(bool mono) { m_mono = mono; }

void Mixer::SetGroup(int voice, int group)
{
    if (Valid(voice) && group >= 0 && group < kGroups)
        m_voices[(size_t)voice].group = group;
}

void Mixer::SetGroupGain(int group, float gain)
{
    if (group >= 0 && group < kGroups)
        m_groupGain[group] = std::clamp(gain, 0.0f, 1.0f);
}

void Mixer::Mix(float* out, int frames)
{
    std::memset(out, 0, sizeof(float) * 2 * (size_t)(frames > 0 ? frames : 0));
    const float kFrac = 1.0f / 4294967296.0f;
    for (Voice& v : m_voices) {
        if (!v.active || v.paused)
            continue;
        PanGains pg = VoiceGains(v.volume, v.pan, m_master, m_mono);
        float gl = pg.left, gr = pg.right;
        const float user = m_groupGain[v.group];   // the music / SFX volume (1.0: FMOD's law unchanged)
        if (user != 1.0f) {
            gl *= user;
            gr *= user;
        }
        for (int f = 0; f < frames; f++) {
            float t = (float)v.frac * kFrac;
            float l = v.prev[0] + (v.cur[0] - v.prev[0]) * t;
            float r = v.prev[1] + (v.cur[1] - v.prev[1]) * t;
            out[2 * f] += l * gl;
            out[2 * f + 1] += r * gr;
            if (m_stats) {
                v.stats.frames++;
                v.stats.in[0] += (double)l * l;
                v.stats.in[1] += (double)r * r;
                v.stats.out[0] += (double)(l * gl) * (l * gl);
                v.stats.out[1] += (double)(r * gr) * (r * gr);
            }
            uint64_t acc = (uint64_t)v.frac + v.step;
            v.frac = (uint32_t)acc;
            for (uint64_t adv = acc >> 32; adv > 0; adv--) {
                if (v.sourceEnded) {
                    Release(v);
                    break;
                }
                v.prev[0] = v.cur[0];
                v.prev[1] = v.cur[1];
                if (!v.source->Next(v.cur)) {
                    v.cur[0] = v.cur[1] = 0.0f;
                    v.sourceEnded = true;
                }
            }
            if (!v.active)
                break;
        }
    }
    for (int f = 0; f < frames; f++) {
        out[2 * f] = std::clamp(out[2 * f], -1.0f, 1.0f);
        out[2 * f + 1] = std::clamp(out[2 * f + 1], -1.0f, 1.0f);
    }
}

} } }
