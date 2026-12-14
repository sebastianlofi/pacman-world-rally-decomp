// Tests of the FMOD 3 replacement (decoders, mixer, FSOUND API) and the GLU replacement.
// tests/data/sine_440_660.ogg: 0.5 s of a 440 Hz (left) / 660 Hz (right) sine at amplitude 0.25,
// 22050 Hz, stereo with channel coupling, made with ffmpeg's own (experimental) Vorbis encoder:
//   ffmpeg -f lavfi -i sine=frequency=440:sample_rate=22050:duration=0.5
//          -f lavfi -i sine=frequency=660:sample_rate=22050:duration=0.5
//          -filter_complex "[0][1]amerge=inputs=2,volume=2" -c:a vorbis -strict -2 -q:a 3 out.ogg
// (The decoder was also checked against ffmpeg's decoder on all 19 PC music streams: same length,
// largest difference 7e-7. Game data is not part of the tests.)
#include "audio/Fsound.h"
#include "audio/Mixer.h"
#include "audio/Pcm.h"
#include "audio/Vorbis.h"
#include "game/AudioVolume.h"
#include "gfx/Glu.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

using namespace pmr::enh;

static int g_failed = 0;
static int g_checks = 0;

#define CHECK(cond) do { g_checks++; if (!(cond)) { g_failed++; std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); } } while (0)
#define NEAR(a, b, eps) CHECK(std::fabs((double)(a) - (double)(b)) <= (eps))

static const double kPi = 3.14159265358979323846;

static std::vector<uint8_t> ReadFile(const std::string& path)
{
    std::ifstream f(path, std::ios::binary);
    return std::vector<uint8_t>((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
}

static std::string Fixture()
{
    return std::string(PMR_ENH_TEST_DATA) + "/sine_440_660.ogg";
}

// Least-squares fit of a sine of `freq` to x[0..n) (stride `stride`): amplitude and SNR in dB.
static void FitSine(const float* x, int n, int stride, double freq, double rate, double* amp, double* snrDb)
{
    double ss = 0, sc = 0, cc = 0, xs = 0, xc = 0;
    for (int i = 0; i < n; i++) {
        double s = std::sin(2 * kPi * freq * i / rate), c = std::cos(2 * kPi * freq * i / rate);
        double v = x[(size_t)i * (size_t)stride];
        ss += s * s;
        sc += s * c;
        cc += c * c;
        xs += v * s;
        xc += v * c;
    }
    double det = ss * cc - sc * sc;
    double a = (xs * cc - xc * sc) / det, b = (xc * ss - xs * sc) / det;
    double sig = 0, err = 0;
    for (int i = 0; i < n; i++) {
        double m = a * std::sin(2 * kPi * freq * i / rate) + b * std::cos(2 * kPi * freq * i / rate);
        double v = x[(size_t)i * (size_t)stride];
        sig += m * m;
        err += (v - m) * (v - m);
    }
    *amp = std::sqrt(a * a + b * b);
    *snrDb = 10 * std::log10(sig / (err > 0 ? err : 1e-30));
}

// ---------------------------------------------------------------------------------------------

static void TestImdct()
{
    for (int n : { 64, 256, 2048 }) {
        std::vector<float> in((size_t)n / 2), fast((size_t)n), ref((size_t)n);
        unsigned seed = 12345u + (unsigned)n;
        for (float& v : in) {
            seed = seed * 1103515245u + 12345u;
            v = (float)((int)(seed >> 16) % 2001 - 1000) / 1000.0f;
        }
        audio::VorbisDecoder::InverseMdct(n, in.data(), fast.data());
        double maxErr = 0, maxRef = 0;
        for (int i = 0; i < n; i++) {
            double s = 0;
            for (int k = 0; k < n / 2; k++)
                s += in[(size_t)k] * std::cos(2 * kPi / n * (i + 0.5 + n / 4.0) * (k + 0.5));
            maxErr = std::fmax(maxErr, std::fabs(s - fast[(size_t)i]));
            maxRef = std::fmax(maxRef, std::fabs(s));
        }
        CHECK(maxErr <= maxRef * 1e-5);
    }
}

static void TestVorbis()
{
    // floor1_inverse_dB_table: printed values of the specification
    NEAR(audio::VorbisDecoder::InverseDb(0) / 1.0649863e-07, 1.0, 1e-6);
    NEAR(audio::VorbisDecoder::InverseDb(1) / 1.1341951e-07, 1.0, 1e-6);
    NEAR(audio::VorbisDecoder::InverseDb(253), 0.88168307, 1e-7);
    NEAR(audio::VorbisDecoder::InverseDb(254), 0.9389798, 1e-7);
    CHECK(audio::VorbisDecoder::InverseDb(255) == 1.0f);

    std::vector<uint8_t> file = ReadFile(Fixture());
    CHECK(file.size() == 4778);
    audio::VorbisDecoder d;
    CHECK(d.Open(file.data(), file.size()));
    CHECK(d.Channels() == 2);
    CHECK(d.Rate() == 22050);
    CHECK(d.TotalFrames() == 11072);   // the last page's granule position
    std::vector<float> pcm;
    int ch = 0, rate = 0;
    CHECK(audio::DecodeVorbisAll(file.data(), file.size(), &pcm, &ch, &rate));
    CHECK(pcm.size() == 11072u * 2u);   // trimmed to the granule position
    if (pcm.size() >= 11000 * 2) {
        double amp, snr;
        FitSine(pcm.data() + 2000 * 2, 8000, 2, 440.0, 22050.0, &amp, &snr);
        NEAR(amp, 0.25, 0.01);
        CHECK(snr > 30.0);
        // The left channel against ffmpeg's own decoder (values it outputs for this file). The
        // right (coupled) channel is not checked: ffmpeg's experimental encoder does not reproduce
        // its input there (neither decoder gets a 660 Hz sine back) and the two decoders read it
        // differently, while they agree to 7e-7 on both channels of all libVorbis-encoded streams.
        const struct { int frame; float left; } ref[] = {
            { 0, -0.00286955805f }, { 1, 0.0178939551f }, { 100, -0.0117430668f }, { 1000, -0.0742138848f },
            { 3001, -0.167085662f }, { 5555, -0.204472125f }, { 7000, -0.229288951f }, { 9999, -0.045163393f },
            { 11071, -0.00708295451f } };
        for (const auto& r : ref)
            NEAR(pcm[(size_t)r.frame * 2], r.left, 2e-6);
        float peak = 0.0f;
        for (size_t i = 1; i < pcm.size(); i += 2)
            peak = std::fmax(peak, std::fabs(pcm[i]));
        CHECK(peak > 0.1f && peak < 0.5f);
    }
    // Rewind gives the same samples again; Read in odd-sized pieces gives the same stream.
    std::vector<float> again(pcm.size());
    CHECK(d.Rewind());
    size_t got = 0;
    for (int piece = 1; got < again.size() / 2; piece = piece * 3 % 997 + 1) {
        int n = d.Read(again.data() + got * 2, std::min<int>(piece, (int)(again.size() / 2 - got)));
        if (n <= 0)
            break;
        got += (size_t)n;
    }
    CHECK(got == pcm.size() / 2);
    CHECK(again == pcm);
    float tail[16];
    CHECK(d.Read(tail, 8) == 0);
    // not Vorbis / damaged
    std::vector<uint8_t> bad(file.begin(), file.begin() + 100);
    audio::VorbisDecoder b;
    CHECK(!b.Open(bad.data(), bad.size()));
    const char junk[] = "RIFF....WAVEfmt nothing here at all, certainly not an Ogg stream......";
    CHECK(!b.Open((const uint8_t*)junk, sizeof(junk)));
    // a flipped byte in the (only) audio page fails its CRC: the page is skipped, not decoded;
    // in the setup page it makes the stream unreadable
    std::vector<uint8_t> hurt = file;
    hurt[3405 + 27 + 12 + 100] ^= 0x40;
    std::vector<float> hurtPcm;
    CHECK(audio::DecodeVorbisAll(hurt.data(), hurt.size(), &hurtPcm, &ch, &rate));
    CHECK(hurtPcm.empty());
    hurt = file;
    hurt[3000] ^= 0x40;
    CHECK(!b.Open(hurt.data(), hurt.size()));
}

static void TestPcm()
{
    const uint8_t raw16[] = { 0x00, 0x00, 0xFF, 0x7F, 0x00, 0x80, 0x00, 0x40 };
    std::vector<float> pcm;
    audio::DecodeRawPcm(raw16, sizeof(raw16), 16, true, 1, &pcm);
    CHECK(pcm.size() == 4);
    NEAR(pcm[0], 0.0, 0);
    NEAR(pcm[1], 32767.0 / 32768.0, 1e-7);
    NEAR(pcm[2], -1.0, 0);
    NEAR(pcm[3], 0.5, 0);
    const uint8_t raw8[] = { 0, 128, 255 };
    audio::DecodeRawPcm(raw8, sizeof(raw8), 8, false, 1, &pcm);
    NEAR(pcm[0], -1.0, 0);
    NEAR(pcm[1], 0.0, 0);
    NEAR(pcm[2], 127.0 / 128.0, 1e-7);

    // RIFF WAVE, 16-bit stereo, 3 frames, smpl loop 1..2
    std::vector<uint8_t> wav;
    auto u32 = [&wav](uint32_t v) { for (int i = 0; i < 4; i++) wav.push_back((uint8_t)(v >> (8 * i))); };
    auto u16 = [&wav](uint32_t v) { wav.push_back((uint8_t)v); wav.push_back((uint8_t)(v >> 8)); };
    auto tag = [&wav](const char* t) { wav.insert(wav.end(), t, t + 4); };
    tag("RIFF"); u32(0); tag("WAVE");
    tag("fmt "); u32(16); u16(1); u16(2); u32(32000); u32(32000 * 4); u16(4); u16(16);
    tag("data"); u32(12);
    for (int v : { 0, 16384, -16384, 8192, 32767, -32768 }) u16((uint32_t)(uint16_t)(int16_t)v);
    tag("smpl"); u32(60); for (int i = 0; i < 7; i++) u32(0); u32(1); u32(0); u32(0); u32(0); u32(1); u32(2); u32(0); u32(0);
    audio::WavInfo wi;
    CHECK(audio::DecodeWav(wav.data(), wav.size(), &pcm, &wi));
    CHECK(wi.channels == 2 && wi.rate == 32000);
    CHECK(pcm.size() == 6);
    NEAR(pcm[1], 0.5, 0);
    NEAR(pcm[2], -0.5, 0);
    CHECK(wi.loopStart == 1 && wi.loopEnd == 3);
}

// ---------------------------------------------------------------------------------------------

// FMOD 3.75's int16 output for a full-scale (32767) DC sample: 32767 * gain / 256, truncated (fmodref.c)
static int FullScale(int steps)
{
    return 32767 * steps / 256;
}

static void TestPanLaw()
{
    // FMOD 3.75's software mixer, bit for bit (Mixer.h; measured with the game's fmod.dll).
    // The pan table: floor(256 * sqrt((255 - pan) / 256)), floor(256 * sqrt(pan / 256)).
    audio::PanSteps t = audio::PanTable(128);
    CHECK(t.left == 180 && t.right == 181);
    t = audio::PanTable(0);
    CHECK(t.left == 255 && t.right == 0);
    t = audio::PanTable(255);
    CHECK(t.left == 0 && t.right == 255);
    t = audio::PanTable(64);
    CHECK(t.left == 221 && t.right == 128);
    t = audio::PanTable(1);
    CHECK(t.left == 254 && t.right == 16);
    t = audio::PanTable(-1);   // FSOUND_STEREOPAN
    CHECK(t.left == 255 && t.right == 255);
    bool table = true;   // the integer square root is the floor of the float law at every pan
    for (int p = 0; p < 256; p++) {
        t = audio::PanTable(p);
        table = table && t.left == (int)std::floor(256.0 * std::sqrt((255 - p) / 256.0)) &&
                t.right == (int)std::floor(256.0 * std::sqrt(p / 256.0));
    }
    CHECK(table);
    audio::PanGains g = audio::PanLaw(128);
    CHECK(g.left == 180.0f / 256.0f && g.right == 181.0f / 256.0f);

    // measured: int16 output of a full-scale mono sample (stereo speaker mode unless `mono`)
    struct Ref { int vol, pan, master; bool mono; int left, right; };
    const Ref ref[] = {
        // volume 255
        { 255, 0, 255, false, 32639, 0 },      { 255, 64, 255, false, 28287, 16383 },
        { 255, 128, 255, false, 23039, 23167 }, { 255, 192, 255, false, 16127, 28287 },
        { 255, 255, 255, false, 0, 32639 },     { 255, -1, 255, false, 32639, 32639 },
        // both off their ends: the pan gain is truncated before the volume scales it; a single truncation
        // floor(256 * law * volume / 255) is one step high at these
        { 233, 65, 255, false, 25727, 14847 },  { 41, 136, 255, false, 3455, 3711 },
        { 123, 73, 255, false, 13183, 8319 },   { 124, 131, 255, false, 11007, 11263 },
        { 157, 203, 255, false, 8959, 17791 },  { 182, 148, 255, false, 14975, 17663 },
        { 197, 171, 255, false, 14335, 20607 }, { 226, 189, 255, false, 14591, 24831 },
        { 235, 143, 255, false, 19839, 22527 }, { 5, 37, 255, false, 511, 127 },
        { 254, 128, 255, false, 22911, 23039 }, { 47, 64, 255, false, 5119, 2943 },
        { 1, 128, 255, false, 0, 0 },
        // the master volume scales the channel volume first
        { 255, 128, 128, false, 11519, 11519 }, { 254, 1, 47, false, 5759, 255 },
        // volumes above 255 are 255
        { 300, 128, 255, false, 23039, 23167 },
        // FSOUND_SPEAKERMODE_MONO: every voice at pan 128
        { 255, 0, 255, true, 23039, 23167 },    { 100, 64, 255, true, 8959, 8959 },
        { 255, -1, 255, true, 23039, 23167 },
    };
    for (const Ref& r : ref) {
        audio::PanSteps s = audio::VoiceSteps(r.vol, r.pan, r.master, r.mono);
        if (FullScale(s.left) != r.left || FullScale(s.right) != r.right)
            std::printf("  vol %d pan %d master %d mono %d: %d %d, FMOD %d %d\n", r.vol, r.pan, r.master, (int)r.mono,
                        FullScale(s.left), FullScale(s.right), r.left, r.right);
        CHECK(FullScale(s.left) == r.left);
        CHECK(FullScale(s.right) == r.right);
        audio::PanGains vg = audio::VoiceGains(r.vol, r.pan, r.master, r.mono);
        CHECK(vg.left == (float)s.left / 256.0f && vg.right == (float)s.right / 256.0f);
    }
    // the game's AudioLib_SetVoicePosition_: (pan >> 8) + 0x80 for pan -32768..32767
    CHECK(((-32768) >> 8) + 0x80 == 0 && (32767 >> 8) + 0x80 == 255 && (0 >> 8) + 0x80 == 128);
}

static void TestMixer()
{
    const int rate = 44100;
    std::vector<float> ramp(64);
    for (size_t i = 0; i < ramp.size(); i++)
        ramp[i] = (float)i / 128.0f;
    std::vector<float> out(2 * 200);
    audio::Mixer m;
    m.Init(rate, 4);

    // full volume, unpanned (FSOUND_STEREOPAN): FMOD's 255 / 256 on both sides
    const float kUnpanned = 255.0f / 256.0f;
    m.Start(0, new audio::BufferSource(ramp.data(), 64, 1, audio::LoopMode::Off, 0, 0), true, rate, 255, -1, false);
    m.Mix(out.data(), 64);
    bool same = true;
    for (int i = 0; i < 64; i++)
        same = same && out[2 * i] == ramp[(size_t)i] * kUnpanned && out[2 * i + 1] == ramp[(size_t)i] * kUnpanned;
    CHECK(same);
    CHECK(!m.IsPlaying(0));   // one-shot finished, voice freed
    CHECK(m.FindFree() == 0);

    // volume 128/255, pan hard left: 255 * 128 / 255 = 128 / 256 (FMOD's integer law)
    m.Start(1, new audio::BufferSource(ramp.data(), 64, 1, audio::LoopMode::Off, 0, 0), true, rate, 128, 0, false);
    m.Mix(out.data(), 10);
    CHECK(out[2 * 9] == ramp[9] * 0.5f);
    m.SetVolume(1, 200);   // 255 * 200 / 255 = 200: 200 / 256
    m.SetPan(1, 64);       // 221 * 200 / 255 = 173.3, 128 * 200 / 255 = 100.4: truncated
    m.Mix(out.data(), 1);
    CHECK(out[0] == ramp[10] * (173.0f / 256.0f) && out[1] == ramp[10] * (100.0f / 256.0f));
    CHECK(out[2 * 9 + 1] == 0.0f);
    m.Stop(1);

    // pitch: twice the rate skips every other frame
    m.Start(0, new audio::BufferSource(ramp.data(), 64, 1, audio::LoopMode::Off, 0, 0), true, 2 * rate, 255, -1, false);
    m.Mix(out.data(), 40);
    bool skip = true;
    for (int i = 0; i < 32; i++)
        skip = skip && std::fabs(out[2 * i] - ramp[(size_t)(2 * i)] * kUnpanned) < 1e-7;
    CHECK(skip);
    CHECK(!m.IsPlaying(0));
    // half the rate interpolates linearly between frames
    m.Start(0, new audio::BufferSource(ramp.data(), 64, 1, audio::LoopMode::Off, 0, 0), true, rate / 2, 255, -1, false);
    m.Mix(out.data(), 20);
    NEAR(out[2 * 6], ramp[3] * kUnpanned, 1e-7);
    NEAR(out[2 * 7], (ramp[3] + ramp[4]) / 2 * kUnpanned, 1e-7);
    m.Stop(0);
    // 22050 Hz sample at a 44100 Hz mix (the game's sounds): 2 output frames per sample frame
    m.Start(0, new audio::BufferSource(ramp.data(), 64, 1, audio::LoopMode::Off, 0, 0), true, 22050, 255, -1, false);
    int frames = 0;
    while (m.IsPlaying(0) && frames < 1000) {
        m.Mix(out.data(), 1);
        frames++;
    }
    CHECK(frames == 128);

    // looping repeats; bidi runs back and forth
    m.Start(2, new audio::BufferSource(ramp.data(), 4, 1, audio::LoopMode::Normal, 0, 0), true, rate, 255, -1, false);
    m.Mix(out.data(), 12);
    CHECK(out[2 * 0] == ramp[0] * kUnpanned && out[2 * 4] == ramp[0] * kUnpanned && out[2 * 7] == ramp[3] * kUnpanned &&
          out[2 * 11] == ramp[3] * kUnpanned);
    CHECK(m.IsPlaying(2));
    m.Start(2, new audio::BufferSource(ramp.data(), 4, 1, audio::LoopMode::Bidi, 0, 0), true, rate, 255, -1, false);
    m.Mix(out.data(), 9);
    const int bidi[9] = { 0, 1, 2, 3, 2, 1, 0, 1, 2 };
    bool bd = true;
    for (int i = 0; i < 9; i++)
        bd = bd && out[2 * i] == ramp[(size_t)bidi[i]] * kUnpanned;
    CHECK(bd);
    m.Stop(2);

    // pause holds the position; SetPosition restarts
    m.Start(3, new audio::BufferSource(ramp.data(), 64, 1, audio::LoopMode::Off, 0, 0), true, rate, 255, -1, false);
    m.Mix(out.data(), 5);
    m.SetPaused(3, true);
    m.Mix(out.data(), 5);
    CHECK(out[0] == 0.0f && out[8] == 0.0f);
    m.SetPaused(3, false);
    m.Mix(out.data(), 1);
    CHECK(out[0] == ramp[5] * kUnpanned);
    CHECK(m.SetPosition(3, 0));
    m.Mix(out.data(), 1);
    CHECK(out[0] == ramp[0] * kUnpanned);
    m.Stop(3);

    // stereo source, master volume, mono speaker mode, clipping
    const float st[4] = { 0.5f, -0.25f, 0.5f, -0.25f };
    m.SetMasterVolume(51);   // channel volume 255 * 51 / 255 = 51; 255 * 51 / 255 = 51 / 256
    m.Start(0, new audio::BufferSource(st, 2, 2, audio::LoopMode::Normal, 0, 0), true, rate, 255, -1, false);
    m.Mix(out.data(), 2);
    CHECK(out[0] == 0.5f * (51.0f / 256.0f));
    CHECK(out[1] == -0.25f * (51.0f / 256.0f));
    // FMOD 3.75's mono speaker mode plays every voice at pan 128, channels apart (measured: fmodref.c FMSPK=2):
    // 180 * 51 / 255 = 36, 181 * 51 / 255 = 36.2
    m.SetMono(true);
    m.Mix(out.data(), 1);
    CHECK(out[0] == 0.5f * (36.0f / 256.0f));
    CHECK(out[1] == -0.25f * (36.0f / 256.0f));
    m.SetMono(false);
    m.SetMasterVolume(255);
    m.Start(1, new audio::BufferSource(st, 2, 2, audio::LoopMode::Normal, 0, 0), true, rate, 255, -1, false);
    m.Start(2, new audio::BufferSource(st, 2, 2, audio::LoopMode::Normal, 0, 0), true, rate, 255, -1, false);
    m.Mix(out.data(), 1);
    CHECK(out[0] == 1.0f);   // 1.5 * 255 / 256 clipped, as FMOD clips the sum (no limiter)
    NEAR(out[1], -0.75 * 255 / 256.0, 1e-7);
}

// ---------------------------------------------------------------------------------------------
// FSOUND API as sound_fmod.cpp drives it (no audio device: MixFrames pulls the mix).

// The music / SFX volume (game/AudioVolume.h): a float gain per voice group after FMOD's integer law.
static void TestMixerGroupGain()
{
    const int rate = 44100;
    std::vector<float> tone(64);
    for (size_t i = 0; i < tone.size(); i++)
        tone[i] = 0.5f * std::sin(0.3f * (float)i);
    std::vector<float> ref(2 * 64), out(2 * 64);
    audio::Mixer a;
    a.Init(rate, 2);
    a.Start(0, new audio::BufferSource(tone.data(), 64, 1, audio::LoopMode::Off, 0, 0), true, rate, 200, 90, false);
    a.Mix(ref.data(), 64);
    // gain 1.0 (the volume at 100) is the law bit for bit; each fine value scales the voice by exactly Gain(v)
    const int values[] = { 100, 50, 5, 0 };
    for (int vol : values) {
        for (int group = 0; group < audio::Mixer::kGroups; group++) {
            audio::Mixer m;
            m.Init(rate, 2);
            m.Start(0, new audio::BufferSource(tone.data(), 64, 1, audio::LoopMode::Off, 0, 0), true, rate, 200, 90, false);
            m.SetGroup(0, group);
            const float g = volume::Gain(vol);
            m.SetGroupGain(group, g);
            m.SetGroupGain(1 - group, 0.5f);   // the other group's volume does not reach this voice
            m.Mix(out.data(), 64);
            bool scaled = true;
            for (size_t i = 0; i < out.size(); i++)
                scaled = scaled && (vol == 100 ? out[i] == ref[i] : std::fabs(out[i] - ref[i] * g) <= 1e-7f);
            CHECK(scaled);
        }
    }
    // Start puts a voice back into the effects group
    audio::Mixer m;
    m.Init(rate, 2);
    m.Start(0, new audio::BufferSource(tone.data(), 64, 1, audio::LoopMode::Off, 0, 0), true, rate, 200, 90, false);
    m.SetGroup(0, audio::Mixer::kGroupMusic);
    m.Start(0, new audio::BufferSource(tone.data(), 64, 1, audio::LoopMode::Off, 0, 0), true, rate, 200, 90, false);
    m.SetGroupGain(audio::Mixer::kGroupMusic, 0.0f);
    m.Mix(out.data(), 64);
    CHECK(out == ref);
    m.SetGroupGain(audio::Mixer::kGroupMusic, 7.0f);
    CHECK(m.GroupGain(audio::Mixer::kGroupMusic) == 1.0f && m.GroupGain(5) == 1.0f);
}

static void TestFsound()
{
    CHECK(FSOUND_GetVersion() >= 3.75f);
    CHECK(FSOUND_SetOutput(FSOUND_OUTPUT_DSOUND));
    CHECK(FSOUND_Sample_Load(FSOUND_FREE, "x", 0, 0, 0) == nullptr);
    CHECK(FSOUND_GetError() == FMOD_ERR_UNINITIALIZED);
    CHECK(FSOUND_Init(44100, 32, 0));
    CHECK(FSOUND_SetSpeakerMode(FSOUND_SPEAKERMODE_STEREO));
    FSOUND_SetSFXMasterVolume(255);

    // a raw 16-bit mono sample from memory, as SoundLoadSample loads the pack's sounds
    std::vector<int16_t> raw(100);
    for (size_t i = 0; i < raw.size(); i++)
        raw[i] = (int16_t)(i * 300);
    FSOUND_SAMPLE* s = FSOUND_Sample_Load(FSOUND_FREE, (const char*)raw.data(), 0x98131, 0, (int)(raw.size() * 2));
    CHECK(s != nullptr);
    FSOUND_SAMPLE* looped = FSOUND_Sample_Load(FSOUND_FREE, (const char*)raw.data(), 0x98131 + 1, 0, (int)(raw.size() * 2));
    CHECK(looped != nullptr);

    // AudioLib_GetVoice_: paused start, volume, unpause, frequency = rate * pitch / 65535
    int ch = FSOUND_PlaySoundEx(FSOUND_FREE, s, nullptr, 1);
    CHECK(ch >= 4096);
    CHECK(FSOUND_IsPlaying(ch));
    CHECK(FSOUND_GetPaused(ch));
    CHECK(FSOUND_SetVolume(ch, (int)(511.0f * 1.0f * 1.0f)));   // the game's 0..511 volume
    CHECK(FSOUND_SetPaused(ch, 0));
    CHECK(FSOUND_SetFrequency(ch, (int)(65535.0f / 65535.0f * 22050.0f)));
    CHECK(FSOUND_SetPan(ch, (0 >> 8) + 0x80));
    std::vector<float> out(2 * 256);
    audio::MixFrames(out.data(), 10);
    const double cl = 180.0 / 256.0, cr = 181.0 / 256.0;   // pan 128, volume 511 = 255 (Mixer.h)
    NEAR(out[2 * 0], raw[0] / 32768.0 * cl, 1e-6);
    NEAR(out[2 * 2], raw[1] / 32768.0 * cl, 1e-6);       // 22050 Hz: each frame twice (interpolated)
    NEAR(out[2 * 3], (raw[1] + raw[2]) / 65536.0 * cl, 1e-6);
    NEAR(out[2 * 3 + 1], (raw[1] + raw[2]) / 65536.0 * cr, 1e-6);

    // SoundChannelCommand: 4 = pause and rewind, 5 = rewind and resume
    CHECK(FSOUND_SetPaused(ch, 1));
    CHECK(FSOUND_SetCurrentPosition(ch, 0));
    audio::MixFrames(out.data(), 4);
    CHECK(out[2 * 3] == 0.0f);
    CHECK(FSOUND_SetCurrentPosition(ch, 0) && FSOUND_SetPaused(ch, 0));
    audio::MixFrames(out.data(), 1);
    NEAR(out[0], raw[0] / 32768.0 * cl, 1e-6);

    // runs to its end; SoundUpdate then sees IsPlaying == 0
    audio::MixFrames(out.data(), 256);
    CHECK(!FSOUND_IsPlaying(ch));
    // the channel is reused: the old handle is stale
    int ch2 = FSOUND_PlaySoundEx(FSOUND_FREE, looped, nullptr, 0);
    CHECK(ch2 >= 4096 && ch2 != ch && (ch2 & 0xFFF) == (ch & 0xFFF));
    CHECK(!FSOUND_IsPlaying(ch));
    CHECK(!FSOUND_SetVolume(ch, 10));
    CHECK(FSOUND_GetError() == FMOD_ERR_INVALID_PARAM);
    audio::MixFrames(out.data(), 256);
    CHECK(FSOUND_IsPlaying(ch2));   // LOOP_NORMAL keeps playing
    CHECK(FSOUND_StopSound(ch2));
    CHECK(!FSOUND_IsPlaying(ch2));

    // 32 game channels plus the two music streams fit
    std::vector<int> handles;
    for (int i = 0; i < 34; i++)
        handles.push_back(FSOUND_PlaySoundEx(FSOUND_FREE, looped, nullptr, 1));
    bool allOk = true;
    for (int h : handles)
        allOk = allOk && h >= 4096;
    CHECK(allOk);
    CHECK(FSOUND_SetPaused(FSOUND_ALL, 1));
    CHECK(FSOUND_StopSound(FSOUND_ALL));
    CHECK(!FSOUND_IsPlaying(handles[0]));

    // music: FmodStream::OpenImpl / PlayImpl (game path with backslashes, any case)
    std::error_code ec;
    std::filesystem::path cwd = std::filesystem::current_path(ec);
    std::filesystem::current_path(PMR_ENH_TEST_DATA, ec);
    FSOUND_STREAM* st = FSOUND_Stream_Open("..\\data\\Sine_440_660.ogg", 0x82002, 0, 0);
    CHECK(st != nullptr);
    CHECK(FSOUND_Stream_Open("Streams\\Win32\\missing.ogg", 0x82002, 0, 0) == nullptr);
    CHECK(FSOUND_GetError() == FMOD_ERR_FILE_NOTFOUND);
    std::filesystem::current_path(cwd, ec);
    int sc = FSOUND_Stream_PlayEx(FSOUND_FREE, st, nullptr, 1);
    CHECK(sc >= 4096);
    CHECK(FSOUND_SetVolume(sc, (int)(1.0f * 1.0f * 255.0f)));
    CHECK(FSOUND_SetPaused(sc, 0));
    // 11072 frames at 22050 Hz = 22144 frames at 44100 Hz; it loops past the end
    std::vector<float> music(2 * 30000);
    audio::MixFrames(music.data(), 30000);
    CHECK(FSOUND_IsPlaying(sc));
    double amp, snr;
    FitSine(music.data() + 2 * 4000, 16000, 2, 440.0, 44100.0, &amp, &snr);
    NEAR(amp, 0.25, 0.01);
    CHECK(snr > 30.0);
    std::vector<float> fromFile;
    int fch = 0, frate = 0;
    std::vector<uint8_t> file = ReadFile(Fixture());
    audio::DecodeVorbisAll(file.data(), file.size(), &fromFile, &fch, &frate);
    // frame 1 of the second pass (each frame twice at 2x), unpanned: FMOD's 255 / 256
    NEAR(music[2 * 22146], fromFile[2] * (255.0f / 256.0f), 1e-6);
    CHECK(FSOUND_SetPaused(sc, 1));                    // AudioStream::Pause
    audio::MixFrames(music.data(), 8);
    CHECK(music[0] == 0.0f && music[15] == 0.0f);
    CHECK(FSOUND_StopSound(sc));                       // AudioStream::Stop
    CHECK(!FSOUND_IsPlaying(sc));
    CHECK(FSOUND_Stream_Close(st));                    // AudioStream::Unload

    FSOUND_Sample_Free(s);
    FSOUND_Sample_Free(looped);
    FSOUND_Close();
    CHECK(!FSOUND_IsPlaying(ch2));
    CHECK(FSOUND_Init(22050, 8, 0));                   // Sound_Init after a restart
    CHECK(FSOUND_PlaySoundEx(FSOUND_FREE, nullptr, nullptr, 0) == -1);
    FSOUND_Close();
}

// ---------------------------------------------------------------------------------------------
// GLU

struct GlRecorder
{
    struct Call
    {
        std::string name;
        int a = 0, b = 0, c = 0, d = 0;
        const void* p = nullptr;
        float f[3] = { 0, 0, 0 };
    };
    std::vector<Call> calls;
    int pixelStore[0x10] = {};   // GL_UNPACK_* 0x0CF0..0x0CF5 by low nibble
    int maxTexture = 2048;
};
static GlRecorder* g_rec = nullptr;

static void PMR_GL_APIENTRY RecMultMatrixd(const double*) { g_rec->calls.push_back({ "MultMatrixd" }); }
static void PMR_GL_APIENTRY RecGetIntegerv(unsigned pname, int* v)
{
    *v = pname == 0x0D33 ? g_rec->maxTexture : g_rec->pixelStore[pname & 0xF];
}
static void PMR_GL_APIENTRY RecPixelStorei(unsigned pname, int v)
{
    g_rec->pixelStore[pname & 0xF] = v;
    GlRecorder::Call c;
    c.name = "PixelStorei";
    c.a = (int)pname;
    c.b = v;
    g_rec->calls.push_back(c);
}
static void PMR_GL_APIENTRY RecTexImage2D(unsigned, int level, int, int w, int h, int, unsigned, unsigned, const void* p)
{
    GlRecorder::Call c;
    c.name = "TexImage2D";
    c.a = level;
    c.b = w;
    c.c = h;
    c.d = g_rec->pixelStore[5];
    c.p = p;
    g_rec->calls.push_back(c);
}
static void PMR_GL_APIENTRY RecBegin(unsigned mode)
{
    GlRecorder::Call c;
    c.name = "Begin";
    c.a = (int)mode;
    g_rec->calls.push_back(c);
}
static void PMR_GL_APIENTRY RecEnd() { g_rec->calls.push_back({ "End" }); }
static void PMR_GL_APIENTRY RecNormal(float x, float y, float z)
{
    GlRecorder::Call c;
    c.name = "Normal";
    c.f[0] = x;
    c.f[1] = y;
    c.f[2] = z;
    g_rec->calls.push_back(c);
}
static void PMR_GL_APIENTRY RecVertex(float x, float y, float z)
{
    GlRecorder::Call c;
    c.name = "Vertex";
    c.f[0] = x;
    c.f[1] = y;
    c.f[2] = z;
    g_rec->calls.push_back(c);
}

static glu::GLFunctions RecorderGL()
{
    glu::GLFunctions gl;
    gl.MultMatrixd = &RecMultMatrixd;
    gl.GetIntegerv = &RecGetIntegerv;
    gl.PixelStorei = &RecPixelStorei;
    gl.TexImage2D = &RecTexImage2D;
    gl.Begin = &RecBegin;
    gl.End = &RecEnd;
    gl.Normal3f = &RecNormal;
    gl.Vertex3f = &RecVertex;
    return gl;
}

static void TestGlu()
{
    CHECK(glu::NearestPower(1) == 1 && glu::NearestPower(2) == 2 && glu::NearestPower(3) == 4);
    CHECK(glu::NearestPower(5) == 4 && glu::NearestPower(6) == 8 && glu::NearestPower(7) == 8);
    CHECK(glu::NearestPower(12) == 16 && glu::NearestPower(96) == 128 && glu::NearestPower(100) == 128);
    CHECK(glu::NearestPower(640) == 512 && glu::NearestPower(256) == 256);
    CHECK(glu::ComputeLog(1) == 0 && glu::ComputeLog(256) == 8 && glu::ComputeLog(6) == -1);

    // gluPerspective as b10_viewport.cpp calls it
    double m[16];
    CHECK(glu::PerspectiveMatrix(90.0, 2.0, 1.0, 101.0, m));
    NEAR(m[0], 0.5, 1e-12);
    NEAR(m[5], 1.0, 1e-12);
    NEAR(m[10], -102.0 / 100.0, 1e-12);
    CHECK(m[11] == -1.0 && m[15] == 0.0);
    NEAR(m[14], -2.0 * 101.0 / 100.0, 1e-12);
    CHECK(m[1] == 0 && m[4] == 0 && m[8] == 0 && m[12] == 0 && m[13] == 0);
    CHECK(!glu::PerspectiveMatrix(60.0, 1.0, 5.0, 5.0, m));
    CHECK(!glu::PerspectiveMatrix(60.0, 0.0, 1.0, 5.0, m));

    // 2x2 box with rounding; one-pixel-wide images average pairs with truncation
    const uint8_t q[16] = { 1, 0, 0, 0,  2, 0, 1, 255,
                            2, 0, 1, 255, 2, 1, 1, 255 };
    uint8_t o[4];
    glu::HalveImageUbyte(4, 2, 2, q, o, 8);
    CHECK(o[0] == 2 && o[1] == 0 && o[2] == 1 && o[3] == 191);   // (7+2)/4, (1+2)/4, (3+2)/4, (765+2)/4
    const uint8_t row[4] = { 1, 2, 3, 4 };
    uint8_t h[2];
    glu::HalveImageUbyte(1, 4, 1, row, h, 4);
    CHECK(h[0] == 1 && h[1] == 3);
    // a column with 4-byte row alignment (RGB, 1 pixel wide: 3 data + 1 pad byte per row)
    const uint8_t col[8] = { 10, 20, 30, 99, 11, 21, 33, 99 };
    uint8_t hc[3];
    glu::HalveImageUbyte(3, 1, 2, col, hc, 4);
    CHECK(hc[0] == 10 && hc[1] == 20 && hc[2] == 31);

    // gluBuild2DMipmaps(GL_TEXTURE_2D, 3, 2, 2, GL_RGB, GL_UNSIGNED_BYTE, ..) with the default
    // alignment 4: rows of 6 bytes + 2 padding
    GlRecorder rec;
    g_rec = &rec;
    rec.pixelStore[5] = 4;
    glu::GLFunctions gl = RecorderGL();
    const uint8_t rgb[16] = { 0, 10, 20, 2, 12, 22, 77, 77, 4, 14, 24, 6, 16, 26, 77, 77 };
    CHECK(glu::Build2DMipmaps(gl, 0x0DE1, 3, 2, 2, 0x1907, 0x1401, rgb) == 0);
    std::vector<GlRecorder::Call> tex;
    for (const GlRecorder::Call& c : rec.calls)
        if (c.name == "TexImage2D")
            tex.push_back(c);
    CHECK(tex.size() == 2);
    if (tex.size() == 2) {
        CHECK(tex[0].a == 0 && tex[0].b == 2 && tex[0].c == 2 && tex[0].p == rgb && tex[0].d == 4);
        CHECK(tex[1].a == 1 && tex[1].b == 1 && tex[1].c == 1 && tex[1].d == 4);   // alignment never changed
        const uint8_t* l1 = (const uint8_t*)tex[1].p;
        (void)l1;   // the buffer is gone after the call; check through BuildMipmapLevels
    }
    CHECK(rec.pixelStore[5] == 4);   // restored
    glu::Unpack up;
    std::vector<glu::MipLevel> lv = glu::BuildMipmapLevels(rgb, 2, 2, 3, up, 2048);
    CHECK(lv.size() == 2 && lv[1].pixels.size() == 3);
    if (lv.size() == 2)
        CHECK(lv[1].pixels[0] == 3 && lv[1].pixels[1] == 13 && lv[1].pixels[2] == 23);
    // 8x2 RGBA -> 8x2, 4x1, 2x1, 1x1 (the 1-D halving takes over)
    std::vector<uint8_t> img(8 * 2 * 4);
    for (size_t i = 0; i < img.size(); i++)
        img[i] = (uint8_t)(i * 7);
    lv = glu::BuildMipmapLevels(img.data(), 8, 2, 4, up, 2048);
    CHECK(lv.size() == 4);
    if (lv.size() == 4) {
        CHECK(lv[1].width == 4 && lv[1].height == 1 && lv[2].width == 2 && lv[3].width == 1 && lv[3].height == 1);
        CHECK(lv[1].pixels[0] == (uint8_t)((img[0] + img[4] + img[32] + img[36] + 2) / 4));
        CHECK(lv[2].pixels[0] == (uint8_t)((lv[1].pixels[0] + lv[1].pixels[4]) / 2));
    }
    // non-power-of-two: 3x3 goes to 4x4 first; clamped by GL_MAX_TEXTURE_SIZE
    std::vector<uint8_t> nine(9, 200);
    lv = glu::BuildMipmapLevels(nine.data(), 3, 3, 1, glu::Unpack{ 1, 0, 0, 0 }, 2048);
    CHECK(lv.size() == 3 && lv[0].width == 4 && lv[0].pixels[5] >= 199 && lv[2].pixels[0] >= 199);
    std::vector<uint8_t> big(64 * 64, 9);
    lv = glu::BuildMipmapLevels(big.data(), 64, 64, 1, glu::Unpack{ 1, 0, 0, 0 }, 16);
    CHECK(lv.size() == 5 && lv[0].width == 16 && lv[0].pixels[100] >= 8);
    CHECK(glu::Build2DMipmaps(gl, 0x0DE1, 4, 2, 2, 0x1908, 0x1406, rgb) == glu::GLU_INVALID_ENUM);
    CHECK(glu::Build2DMipmaps(gl, 0x0DE1, 4, 0, 2, 0x1908, 0x1401, rgb) == glu::GLU_INVALID_VALUE);

    // gluSphere(q, r, 16, 16) as the debug sphere list draws it
    rec.calls.clear();
    glu::Quadric* quad = glu::NewQuadric();
    glu::Sphere(gl, quad, 2.0, 16, 16);
    glu::DeleteQuadric(quad);
    int begins = 0, fans = 0, strips = 0, vertices = 0;
    bool onSphere = true, normalsOut = true;
    float lastN[3] = { 0, 0, 0 };
    for (const GlRecorder::Call& c : rec.calls) {
        if (c.name == "Begin") {
            begins++;
            fans += c.a == 6;
            strips += c.a == 8;
        } else if (c.name == "Normal") {
            std::memcpy(lastN, c.f, sizeof(lastN));
        } else if (c.name == "Vertex") {
            vertices++;
            double r = std::sqrt(c.f[0] * c.f[0] + c.f[1] * c.f[1] + c.f[2] * c.f[2]);
            onSphere = onSphere && std::fabs(r - 2.0) < 1e-5;
            double nl = std::sqrt(lastN[0] * lastN[0] + lastN[1] * lastN[1] + lastN[2] * lastN[2]);
            double dot = (lastN[0] * c.f[0] + lastN[1] * c.f[1] + lastN[2] * c.f[2]) / (r * nl);
            normalsOut = normalsOut && std::fabs(nl - 1.0) < 1e-5 && dot > 0.999;
        }
    }
    CHECK(begins == 16 && fans == 2 && strips == 14);
    CHECK(vertices == 2 * (1 + 17) + 14 * 2 * 17);
    CHECK(onSphere);
    CHECK(normalsOut);
    // the north fan starts at the pole and runs from slice 16 down to 0
    bool northFirst = false;
    for (size_t i = 0; i + 1 < rec.calls.size(); i++) {
        if (rec.calls[i].name == "Begin") {
            northFirst = rec.calls[i + 1].name == "Vertex" && rec.calls[i + 1].f[2] == 2.0f;
            break;
        }
    }
    CHECK(northFirst);
    g_rec = nullptr;
}

// Mixer::EnableStats / TakeStats (PMR_ENH_AUDIO_LOG): per voice, the source's and the output's sums of
// squares; their ratio is the applied gain squared
static void TestMixerStats()
{
    std::vector<float> dc(256, 0.5f);
    std::vector<float> out(2 * 100);
    audio::Mixer m;
    m.Init(44100, 2);
    m.Start(0, new audio::BufferSource(dc.data(), 256, 1, audio::LoopMode::Off, 0, 0), true, 44100, 200, 64, false);
    m.Mix(out.data(), 100);
    CHECK(m.TakeStats(0).frames == 0);   // off by default
    m.EnableStats(true);
    m.Mix(out.data(), 100);
    audio::VoiceStats st = m.TakeStats(0);
    audio::PanGains g = audio::VoiceGains(200, 64, 255, false);   // 173 / 256, 100 / 256
    CHECK(st.frames == 100);
    NEAR(st.in[0], 100 * 0.25, 1e-6);
    NEAR(std::sqrt(st.out[0] / st.in[0]), g.left, 1e-7);
    NEAR(std::sqrt(st.out[1] / st.in[1]), g.right, 1e-7);
    CHECK(g.left == 173.0f / 256.0f && g.right == 100.0f / 256.0f);
    CHECK(m.TakeStats(0).frames == 0);   // taken
    m.Mix(out.data(), 100);              // the last 56 frames, then the voice ends
    st = m.TakeStats(0);
    CHECK(!m.IsPlaying(0) && st.frames == 56);   // the stats of a voice that ended stay until taken
}

int main()
{
    TestImdct();
    TestVorbis();
    TestPcm();
    TestPanLaw();
    TestMixer();
    TestMixerStats();
    TestMixerGroupGain();
    TestFsound();
    TestGlu();
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
