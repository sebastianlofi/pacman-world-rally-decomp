// FMOD 3 API on our mixer (see Fsound.h).
#include "audio/Fsound.h"

#include "audio/Mixer.h"
#include "audio/Pcm.h"
#include "audio/Vorbis.h"
#include "game/AudioVolume.h"
#include "game/HookApi.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <memory>
#include <mutex>
#include <vector>

using pmr::enh::audio::BufferSource;
using pmr::enh::audio::LoopMode;
using pmr::enh::audio::Mixer;
using pmr::enh::audio::PcmSource;
using pmr::enh::audio::VorbisDecoder;

struct FSOUND_SAMPLE
{
    std::vector<float> pcm;
    int channels = 1;
    int rate = 44100;
    uint32_t frames = 0;
    LoopMode loop = LoopMode::Off;
    uint32_t loopStart = 0, loopEnd = 0;
    int logId = 0;                   // PMR_ENH_AUDIO_LOG's number for it (developer builds)
};

struct FSOUND_STREAM
{
    std::vector<uint8_t> file;       // encoded data (Ogg Vorbis)
    std::unique_ptr<VorbisDecoder> vorbis;
    std::vector<float> pcm;          // WAV / raw streams, decoded at open
    int channels = 2;
    int rate = 44100;
    LoopMode loop = LoopMode::Off;
    int voice = -1;
};

namespace {

using namespace pmr::enh::audio;

const int kHandleShift = 12;
const int kIndexMask = (1 << kHandleShift) - 1;
const int kSoftwareVoices = 32;   // FMOD's hardware 2D voices on top of the software channels

struct State
{
    std::mutex lock;
    Mixer mixer;
    bool initialised = false;
    int output = FSOUND_OUTPUT_DSOUND;
    int error = FMOD_ERR_NONE;
    bool deviceOpen = false;
    const OutputDevice* device = nullptr;
    std::vector<uint32_t> generation;
    std::vector<FSOUND_SAMPLE*> samples;
    std::vector<FSOUND_STREAM*> streams;
    std::vector<int> voiceSample;    // per voice: logId of the sample it plays, -1 a stream (PMR_ENH_AUDIO_LOG)
    int nextLogId = 0;
};

State& S()
{
    static State s;
    return s;
}

signed char Fail(int code)
{
    S().error = code;
    return 0;
}

// Handle -> voice index (-1 = invalid or stale).
int VoiceOf(int handle)
{
    State& s = S();
    if (handle < 0)
        return -1;
    int index = handle & kIndexMask;
    if (index >= s.mixer.VoiceCount())
        return -1;
    uint32_t gen = (uint32_t)handle >> kHandleShift;
    if (gen != 0 && gen != s.generation[(size_t)index])
        return -1;
    return index;
}

int NewHandle(int voice)
{
    State& s = S();
    uint32_t& g = s.generation[(size_t)voice];
    g = (g % 0x7FFFFu) + 1;
    return (int)((g << kHandleShift) | (uint32_t)voice);
}

void StopVoice(int voice)
{
    State& s = S();
    for (FSOUND_STREAM* st : s.streams)
        if (st->voice == voice)
            st->voice = -1;
    s.mixer.Stop(voice);
}

// Apply `fn` to one channel or, for FSOUND_ALL, to every voice.
template <typename Fn>
signed char ForChannel(int channel, Fn fn)
{
    State& s = S();
    if (!s.initialised)
        return Fail(FMOD_ERR_UNINITIALIZED);
    if (channel == FSOUND_ALL) {
        for (int v = 0; v < s.mixer.VoiceCount(); v++)
            fn(v);
        return 1;
    }
    int v = VoiceOf(channel);
    if (v < 0)
        return Fail(FMOD_ERR_INVALID_PARAM);
    return fn(v) ? 1 : Fail(FMOD_ERR_INVALID_PARAM);
}

LoopMode LoopFromMode(unsigned mode, LoopMode fallback)
{
    if (mode & FSOUND_LOOP_BIDI)
        return LoopMode::Bidi;
    if (mode & FSOUND_LOOP_NORMAL)
        return LoopMode::Normal;
    if (mode & FSOUND_LOOP_OFF)
        return LoopMode::Off;
    return fallback;
}

// The bytes a Sample_Load / Stream_Open call names: memory (FSOUND_LOADMEMORY) or a file
// (the game's path, resolved like OpenFile_475000: native separators, case-insensitive).
bool LoadBytes(const char* nameOrData, unsigned mode, int offset, int length, std::vector<uint8_t>* out, int* error)
{
    if (!nameOrData) {
        *error = FMOD_ERR_INVALID_PARAM;
        return false;
    }
    if (mode & FSOUND_LOADMEMORY) {
        if (length <= 0) {
            *error = FMOD_ERR_INVALID_PARAM;
            return false;
        }
        const uint8_t* p = (const uint8_t*)nameOrData + (offset > 0 ? offset : 0);
        out->assign(p, p + length);
        return true;
    }
    char path[1024];
    const char* native = pmr::enh::hooks::ResolveFilePath(nameOrData, false, path, (int)sizeof(path));
    std::ifstream f(native, std::ios::binary);
    if (!f) {
        *error = FMOD_ERR_FILE_NOTFOUND;
        return false;
    }
    f.seekg(0, std::ios::end);
    std::streamoff size = f.tellg();
    std::streamoff start = offset > 0 ? offset : 0;
    if (start > size)
        start = size;
    std::streamoff len = size - start;
    if (length > 0 && length < len)
        len = length;
    f.seekg(start);
    out->resize((size_t)len);
    if (len > 0 && !f.read((char*)out->data(), len)) {
        *error = FMOD_ERR_FILE_BAD;
        return false;
    }
    return true;
}

// Decodes raw / WAV / Ogg Vorbis bytes into a sample's PCM.
bool DecodeSample(const std::vector<uint8_t>& bytes, unsigned mode, FSOUND_SAMPLE* s, int* error)
{
    if (mode & FSOUND_LOADRAW) {
        int bits = (mode & FSOUND_8BITS) ? 8 : 16;
        int ch = (mode & FSOUND_STEREO) ? 2 : 1;
        bool isSigned = bits == 16 ? !(mode & FSOUND_UNSIGNED) : (mode & FSOUND_SIGNED) != 0;
        DecodeRawPcm(bytes.data(), bytes.size(), bits, isSigned, ch, &s->pcm);
        s->channels = ch;
        s->rate = 44100;   // FMOD's default for raw data; the game sets the rate per voice
        return true;
    }
    WavInfo wi;
    if (DecodeWav(bytes.data(), bytes.size(), &s->pcm, &wi)) {
        s->channels = wi.channels;
        s->rate = wi.rate;
        s->loopStart = wi.loopStart;
        s->loopEnd = wi.loopEnd;
        return true;
    }
    if (bytes.size() >= 4 && std::memcmp(bytes.data(), "OggS", 4) == 0) {
        int ch = 0, rate = 0;
        if (DecodeVorbisAll(bytes.data(), bytes.size(), &s->pcm, &ch, &rate) && ch >= 1 && ch <= 2) {
            s->channels = ch;
            s->rate = rate;
            return true;
        }
    }
    *error = FMOD_ERR_FILE_FORMAT;
    return false;
}

void ForceMono(std::vector<float>* pcm, int* channels)
{
    if (*channels != 2)
        return;
    size_t frames = pcm->size() / 2;
    for (size_t i = 0; i < frames; i++)
        (*pcm)[i] = ((*pcm)[2 * i] + (*pcm)[2 * i + 1]) * 0.5f;
    pcm->resize(frames);
    *channels = 1;
}

// Pulls a stream's frames, decoding Ogg Vorbis on demand; loops back to the start when the
// stream's loop mode says so.
class StreamSource : public PcmSource
{
public:
    explicit StreamSource(FSOUND_STREAM* s) : m_s(s) {}
    int Channels() const override { return m_s->channels; }

    bool Next(float frame[2]) override
    {
        if (m_pos >= m_count && !Refill())
            return false;
        const float* f = m_buf.data() + m_pos * (size_t)m_s->channels;
        frame[0] = f[0];
        frame[1] = m_s->channels > 1 ? f[1] : f[0];
        m_pos++;
        return true;
    }

    bool Seek(uint32_t frame) override
    {
        m_count = m_pos = 0;
        m_pcmPos = 0;
        if (m_s->vorbis && !m_s->vorbis->Rewind())
            return false;
        float skip[2];
        for (uint32_t i = 0; i < frame; i++)
            if (!Next(skip))
                return false;
        return true;
    }

private:
    bool Refill()
    {
        for (int attempt = 0; attempt < 2; attempt++) {
            size_t n = Read();
            if (n > 0) {
                m_count = n;
                m_pos = 0;
                return true;
            }
            if (m_s->loop == LoopMode::Off)
                return false;
            if (m_s->vorbis)
                m_s->vorbis->Rewind();
            m_pcmPos = 0;
        }
        return false;
    }

    size_t Read()
    {
        const size_t kChunk = 2048;
        size_t ch = (size_t)m_s->channels;
        m_buf.resize(kChunk * ch);
        if (m_s->vorbis)
            return (size_t)m_s->vorbis->Read(m_buf.data(), (int)kChunk);
        size_t frames = m_s->pcm.size() / ch;
        size_t n = std::min(kChunk, frames - std::min(frames, m_pcmPos));
        std::memcpy(m_buf.data(), m_s->pcm.data() + m_pcmPos * ch, n * ch * sizeof(float));
        m_pcmPos += n;
        return n;
    }

    FSOUND_STREAM* m_s;
    std::vector<float> m_buf;
    size_t m_count = 0, m_pos = 0;
    size_t m_pcmPos = 0;
};

void MixThunk(void*, float* out, int frames)
{
    MixFrames(out, frames);
}

void CloseLocked()
{
    State& s = S();
    for (int v = 0; v < s.mixer.VoiceCount(); v++)
        s.mixer.Stop(v);
    for (FSOUND_SAMPLE* p : s.samples)
        delete p;
    s.samples.clear();
    for (FSOUND_STREAM* p : s.streams)
        delete p;
    s.streams.clear();
    s.initialised = false;
}

#if PMR_ENH_DEVELOPER
// PMR_ENH_AUDIO_LOG=<file> (developer builds): what every voice contributed to the mix, for per-effect
// pan / volume checks in a running game. One "seg" line per run of mixed blocks in which a voice kept its sample,
// volume, pan and master volume: "seg <first frame> <frames> v<voice> s<sample> ch<channels> vol <v> pan <p>
// master <m> in <sum of squares L R> out <sum of squares L R>" (in = the interpolated source before volume / pan,
// out = what the voice added to each side; pan -1 = FSOUND_STEREOPAN). Also "sample <id> ch <n> rate <hz> frames
// <n>" per loaded sample and "mono <0|1>" per speaker-mode change. Frames count the mix output (Mixer::Rate()).
struct AudioLog
{
    FILE* file = nullptr;
    uint64_t mixed = 0;
    struct Seg
    {
        bool open = false;
        int sample = 0, channels = 0, volume = 0, pan = 0, master = 0;
        uint64_t start = 0;
        VoiceStats st;
    };
    std::vector<Seg> segs;

    void Write(int voice, const Seg& g)
    {
        std::fprintf(file, "seg %llu %llu v%d s%d ch%d vol %d pan %d master %d in %.6g %.6g out %.6g %.6g\n",
                     (unsigned long long)g.start, (unsigned long long)g.st.frames, voice, g.sample, g.channels,
                     g.volume, g.pan, g.master, g.st.in[0], g.st.in[1], g.st.out[0], g.st.out[1]);
    }
    // after every Mix: (lock held)
    void AfterMix(State& s, int frames)
    {
        if (segs.size() != (size_t)s.mixer.VoiceCount())
            segs.assign((size_t)s.mixer.VoiceCount(), Seg());
        for (int v = 0; v < s.mixer.VoiceCount(); v++) {
            Seg& g = segs[(size_t)v];
            VoiceStats st = s.mixer.TakeStats(v);
            if (st.frames) {
                PcmSource* src = s.mixer.Source(v);
                Seg k;
                k.sample = (size_t)v < s.voiceSample.size() ? s.voiceSample[(size_t)v] : 0;
                k.channels = src ? src->Channels() : 0;
                k.volume = s.mixer.Volume(v);
                k.pan = s.mixer.Pan(v);
                k.master = s.mixer.MasterVolume();
                bool same = g.open && g.sample == k.sample && g.channels == k.channels && g.volume == k.volume &&
                            g.pan == k.pan && g.master == k.master && g.start + g.st.frames >= mixed;
                if (!same) {
                    if (g.open)
                        Write(v, g);
                    k.open = true;
                    k.start = mixed;
                    g = k;
                }
                g.st.frames += st.frames;
                for (int c = 0; c < 2; c++) {
                    g.st.in[c] += st.in[c];
                    g.st.out[c] += st.out[c];
                }
            }
            if (g.open && (!s.mixer.IsPlaying(v) || s.mixer.IsPaused(v) || !st.frames)) {
                Write(v, g);
                g.open = false;
            }
        }
        uint64_t before = mixed;
        mixed += (uint64_t)frames;
        if (before / 44100 != mixed / 44100)
            std::fflush(file);   // about once a second: a killed run keeps its log
    }
};
AudioLog& ALog()
{
    static AudioLog l;
    return l;
}
#endif

} // namespace

namespace pmr { namespace enh { namespace audio {

void SetOutputDevice(const OutputDevice* device)
{
    std::lock_guard<std::mutex> g(S().lock);
    S().device = device;
}

void MixFrames(float* out, int frames)
{
    State& s = S();
    std::lock_guard<std::mutex> g(s.lock);
    if (!s.initialised) {
        std::memset(out, 0, sizeof(float) * 2 * (size_t)(frames > 0 ? frames : 0));
        return;
    }
    // the music / SFX volume of the Options menu (game/AudioVolume.h), set by the master-volume hook
    s.mixer.SetGroupGain(Mixer::kGroupEffects, pmr::enh::volume::UserGain(pmr::enh::volume::kSfx));
    s.mixer.SetGroupGain(Mixer::kGroupMusic, pmr::enh::volume::UserGain(pmr::enh::volume::kMusic));
    s.mixer.Mix(out, frames);
#if PMR_ENH_DEVELOPER
    if (ALog().file)
        ALog().AfterMix(s, frames);
#endif
}

int VoicesForChannels(int maxsoftwarechannels)
{
    return std::clamp(maxsoftwarechannels, 1, 1024) + kSoftwareVoices;
}

} } }

extern "C" {

int FSOUND_API FSOUND_GetError(void)
{
    std::lock_guard<std::mutex> g(S().lock);
    return S().error;
}

float FSOUND_API FSOUND_GetVersion(void)
{
    return 3.75f;
}

signed char FSOUND_API FSOUND_SetOutput(int outputtype)
{
    std::lock_guard<std::mutex> g(S().lock);
    if (S().initialised)
        return Fail(FMOD_ERR_BUSY);
    S().output = outputtype;
    return 1;
}

signed char FSOUND_API FSOUND_SetSpeakerMode(unsigned int speakermode)
{
    std::lock_guard<std::mutex> g(S().lock);
    S().mixer.SetMono(speakermode == FSOUND_SPEAKERMODE_MONO);
#if PMR_ENH_DEVELOPER
    if (ALog().file)
        std::fprintf(ALog().file, "mono %d\n", speakermode == FSOUND_SPEAKERMODE_MONO ? 1 : 0);
#endif
    return 1;
}

signed char FSOUND_API FSOUND_Init(int mixrate, int maxsoftwarechannels, unsigned int flags)
{
    (void)flags;
    State& s = S();
    const OutputDevice* device = nullptr;
    {
        std::lock_guard<std::mutex> g(s.lock);
        if (s.initialised)
            return Fail(FMOD_ERR_BUSY);
        s.mixer.Init(std::clamp(mixrate, 4000, 192000), VoicesForChannels(maxsoftwarechannels));
        s.generation.assign((size_t)s.mixer.VoiceCount(), 0);
        s.voiceSample.assign((size_t)s.mixer.VoiceCount(), 0);
#if PMR_ENH_DEVELOPER
        if (!ALog().file)
            if (const char* path = std::getenv("PMR_ENH_AUDIO_LOG"))
                if (*path)
                    ALog().file = std::fopen(path, "w");
        s.mixer.EnableStats(ALog().file != nullptr);
#endif
        s.error = FMOD_ERR_NONE;
        s.initialised = true;
        if (s.output != FSOUND_OUTPUT_NOSOUND)
            device = s.device;
    }
    // Open outside the lock: the device may call the mix callback at once.
    if (device && device->open) {
        if (!device->open(device->user, S().mixer.Rate(), &MixThunk, nullptr)) {
            std::lock_guard<std::mutex> g(s.lock);
            CloseLocked();
            return Fail(FMOD_ERR_INIT);
        }
        std::lock_guard<std::mutex> g(s.lock);
        s.deviceOpen = true;
    }
    return 1;
}

void FSOUND_API FSOUND_Close(void)
{
    State& s = S();
    const OutputDevice* device = nullptr;
    {
        std::lock_guard<std::mutex> g(s.lock);
        if (s.deviceOpen)
            device = s.device;
        s.deviceOpen = false;
    }
    if (device && device->close)
        device->close(device->user);   // stops the callback before the voices go
    std::lock_guard<std::mutex> g(s.lock);
    CloseLocked();
}

void FSOUND_API FSOUND_Update(void)
{
}

void FSOUND_API FSOUND_SetSFXMasterVolume(int volume)
{
    std::lock_guard<std::mutex> g(S().lock);
    S().mixer.SetMasterVolume(volume);
}

FSOUND_SAMPLE* FSOUND_API FSOUND_Sample_Load(int index, const char* name_or_data, unsigned int inputmode, int offset,
                                             int length)
{
    (void)index;   // FSOUND_FREE / FSOUND_UNMANAGED / a slot: we keep every sample in one list
    State& s = S();
    std::lock_guard<std::mutex> g(s.lock);
    if (!s.initialised) {
        Fail(FMOD_ERR_UNINITIALIZED);
        return nullptr;
    }
    std::vector<uint8_t> bytes;
    int err = FMOD_ERR_NONE;
    if (!LoadBytes(name_or_data, inputmode, offset, length, &bytes, &err)) {
        Fail(err);
        return nullptr;
    }
    std::unique_ptr<FSOUND_SAMPLE> smp(new FSOUND_SAMPLE);
    if (!DecodeSample(bytes, inputmode, smp.get(), &err)) {
        Fail(err);
        return nullptr;
    }
    if (inputmode & FSOUND_FORCEMONO)
        ForceMono(&smp->pcm, &smp->channels);
    smp->frames = (uint32_t)(smp->pcm.size() / (size_t)smp->channels);
    smp->loop = LoopFromMode(inputmode, smp->loopEnd > smp->loopStart ? LoopMode::Normal : LoopMode::Off);
    smp->logId = ++s.nextLogId;
#if PMR_ENH_DEVELOPER
    if (ALog().file)
        std::fprintf(ALog().file, "sample %d ch %d rate %d frames %u\n", smp->logId, smp->channels, smp->rate,
                     smp->frames);
#endif
    s.samples.push_back(smp.get());
    return smp.release();
}

void FSOUND_API FSOUND_Sample_Free(FSOUND_SAMPLE* sptr)
{
    State& s = S();
    std::lock_guard<std::mutex> g(s.lock);
    auto it = std::find(s.samples.begin(), s.samples.end(), sptr);
    if (it == s.samples.end())
        return;
    for (int v = 0; v < s.mixer.VoiceCount(); v++) {
        BufferSource* src = dynamic_cast<BufferSource*>(s.mixer.Source(v));
        if (src && src->Data() == sptr->pcm.data())
            s.mixer.Stop(v);
    }
    s.samples.erase(it);
    delete sptr;
}

int FSOUND_API FSOUND_PlaySoundEx(int channel, FSOUND_SAMPLE* sptr, void* dsp, signed char startpaused)
{
    (void)dsp;
    State& s = S();
    std::lock_guard<std::mutex> g(s.lock);
    if (!s.initialised) {
        Fail(FMOD_ERR_UNINITIALIZED);
        return -1;
    }
    if (!sptr || std::find(s.samples.begin(), s.samples.end(), sptr) == s.samples.end()) {
        Fail(FMOD_ERR_INVALID_PARAM);
        return -1;
    }
    int voice = channel == FSOUND_FREE ? s.mixer.FindFree() : (channel >= 0 ? (channel & kIndexMask) : -1);
    if (voice < 0 || voice >= s.mixer.VoiceCount()) {
        Fail(channel == FSOUND_FREE ? FMOD_ERR_CHANNEL_ALLOC : FMOD_ERR_INVALID_PARAM);
        return -1;
    }
    StopVoice(voice);
    PcmSource* src = new BufferSource(sptr->pcm.data(), sptr->frames, sptr->channels, sptr->loop, sptr->loopStart,
                                      sptr->loopEnd);
    // FMOD's default pan: 128 for a mono sound, FSOUND_STEREOPAN for a stereo one (measured, Mixer.h)
    s.mixer.Start(voice, src, true, sptr->rate, 255, sptr->channels > 1 ? -1 : 128, startpaused != 0);
    s.voiceSample[(size_t)voice] = sptr->logId;
    if (!s.mixer.IsPlaying(voice)) {   // empty sample
        Fail(FMOD_ERR_PLAY);
        return -1;
    }
    return NewHandle(voice);
}

FSOUND_STREAM* FSOUND_API FSOUND_Stream_Open(const char* name_or_data, unsigned int mode, int offset, int length)
{
    State& s = S();
    std::lock_guard<std::mutex> g(s.lock);
    if (!s.initialised) {
        Fail(FMOD_ERR_UNINITIALIZED);
        return nullptr;
    }
    std::unique_ptr<FSOUND_STREAM> st(new FSOUND_STREAM);
    int err = FMOD_ERR_NONE;
    if (!LoadBytes(name_or_data, mode, offset, length, &st->file, &err)) {
        Fail(err);
        return nullptr;
    }
    st->loop = LoopFromMode(mode, LoopMode::Off);
    if (st->file.size() >= 4 && std::memcmp(st->file.data(), "OggS", 4) == 0) {
        st->vorbis.reset(new VorbisDecoder);
        if (!st->vorbis->Open(st->file.data(), st->file.size()) || st->vorbis->Channels() > 2) {
            Fail(FMOD_ERR_FILE_FORMAT);
            return nullptr;
        }
        st->channels = st->vorbis->Channels();
        st->rate = st->vorbis->Rate();
    } else {
        FSOUND_SAMPLE tmp;
        if (!DecodeSample(st->file, mode, &tmp, &err)) {
            Fail(err);
            return nullptr;
        }
        st->pcm.swap(tmp.pcm);
        st->channels = tmp.channels;
        st->rate = tmp.rate;
        st->file.clear();
    }
    if (mode & FSOUND_FORCEMONO) {
        if (st->vorbis && st->channels == 2) {
            Fail(FMOD_ERR_FILE_FORMAT);   // not needed by the game
            return nullptr;
        }
        ForceMono(&st->pcm, &st->channels);
    }
    s.streams.push_back(st.get());
    return st.release();
}

signed char FSOUND_API FSOUND_Stream_Close(FSOUND_STREAM* stream)
{
    State& s = S();
    std::lock_guard<std::mutex> g(s.lock);
    auto it = std::find(s.streams.begin(), s.streams.end(), stream);
    if (it == s.streams.end())
        return Fail(FMOD_ERR_INVALID_PARAM);
    if (stream->voice >= 0)
        s.mixer.Stop(stream->voice);
    s.streams.erase(it);
    delete stream;
    return 1;
}

int FSOUND_API FSOUND_Stream_PlayEx(int channel, FSOUND_STREAM* stream, void* dsp, signed char startpaused)
{
    (void)dsp;
    State& s = S();
    std::lock_guard<std::mutex> g(s.lock);
    if (!s.initialised) {
        Fail(FMOD_ERR_UNINITIALIZED);
        return -1;
    }
    if (std::find(s.streams.begin(), s.streams.end(), stream) == s.streams.end()) {
        Fail(FMOD_ERR_INVALID_PARAM);
        return -1;
    }
    if (stream->voice >= 0)
        StopVoice(stream->voice);
    int voice = channel == FSOUND_FREE ? s.mixer.FindFree() : (channel >= 0 ? (channel & kIndexMask) : -1);
    if (voice < 0 || voice >= s.mixer.VoiceCount()) {
        Fail(channel == FSOUND_FREE ? FMOD_ERR_CHANNEL_ALLOC : FMOD_ERR_INVALID_PARAM);
        return -1;
    }
    StopVoice(voice);
    if (stream->vorbis)
        stream->vorbis->Rewind();   // a stopped stream plays again from the start
    // stereo music plays unpanned (FSOUND_STEREOPAN): the game never sets a stream's pan
    s.mixer.Start(voice, new StreamSource(stream), true, stream->rate, 255, stream->channels > 1 ? -1 : 128,
                  startpaused != 0);
    if (!s.mixer.IsPlaying(voice)) {
        Fail(FMOD_ERR_PLAY);
        return -1;
    }
    s.mixer.SetGroup(voice, Mixer::kGroupMusic);   // streams are the music (StreamingAudio): its volume
    stream->voice = voice;
    s.voiceSample[(size_t)voice] = -1;
    return NewHandle(voice);
}

signed char FSOUND_API FSOUND_StopSound(int channel)
{
    std::lock_guard<std::mutex> g(S().lock);
    return ForChannel(channel, [](int v) {
        StopVoice(v);
        return true;
    });
}

signed char FSOUND_API FSOUND_IsPlaying(int channel)
{
    std::lock_guard<std::mutex> g(S().lock);
    int v = VoiceOf(channel);
    return (S().initialised && v >= 0 && S().mixer.IsPlaying(v)) ? 1 : 0;
}

signed char FSOUND_API FSOUND_SetPaused(int channel, signed char paused)
{
    std::lock_guard<std::mutex> g(S().lock);
    return ForChannel(channel, [paused](int v) {
        S().mixer.SetPaused(v, paused != 0);
        return true;
    });
}

signed char FSOUND_API FSOUND_GetPaused(int channel)
{
    std::lock_guard<std::mutex> g(S().lock);
    int v = VoiceOf(channel);
    return (S().initialised && v >= 0 && S().mixer.IsPaused(v)) ? 1 : 0;
}

signed char FSOUND_API FSOUND_SetVolume(int channel, int vol)
{
    std::lock_guard<std::mutex> g(S().lock);
    return ForChannel(channel, [vol](int v) {
        S().mixer.SetVolume(v, vol);
        return true;
    });
}

signed char FSOUND_API FSOUND_SetPan(int channel, int pan)
{
    std::lock_guard<std::mutex> g(S().lock);
    return ForChannel(channel, [pan](int v) {
        S().mixer.SetPan(v, pan == FSOUND_STEREOPAN ? -1 : std::clamp(pan, 0, 255));
        return true;
    });
}

signed char FSOUND_API FSOUND_SetFrequency(int channel, int freq)
{
    std::lock_guard<std::mutex> g(S().lock);
    return ForChannel(channel, [freq](int v) {
        S().mixer.SetFrequency(v, freq);
        return true;
    });
}

signed char FSOUND_API FSOUND_SetCurrentPosition(int channel, unsigned int offset)
{
    std::lock_guard<std::mutex> g(S().lock);
    return ForChannel(channel, [offset](int v) { return S().mixer.SetPosition(v, offset); });
}

} // extern "C"
