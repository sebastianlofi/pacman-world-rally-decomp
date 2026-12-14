// Tests for the intro movie code (enhancements/movie/): the PSMF demuxer on PSMF files built here
// (synthetic H.264 / ATRAC3plus framing, no real pictures or sound), the player's timing on a
// synthetic decoder, the FMVideo interface, the skip rule, the colour conversion, our baseline JPEG
// decoder on hand-made streams (tests/jpeg_fixtures.h) and the converted movie file. No game data.
#include "game/IntroSkip.h"
#include "movie/Jpeg.h"
#include "movie/MovieFile.h"
#include "movie/MoviePlayer.h"
#include "movie/Psmf.h"
#include "movie/Yuv.h"

#include "movie_fakes.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

using namespace pmr::enh;
using namespace pmr::enh::movie;
using movie_test::FakeOutput;
using movie_test::SyntheticDecoder;

static int g_failed = 0;
static int g_checks = 0;
#define CHECK(cond) do { g_checks++; if (!(cond)) { g_failed++; std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); } } while (0)

#include "jpeg_fixtures.h"
#include "psmf_fixtures.h"

#include <filesystem>

using namespace psmf_test;

// ---------------------------------------------------------------------------------------------

static void TestHeader()
{
    Synthetic s = BuildPsmf();
    PsmfHeader h;
    std::string err;
    CHECK(ParsePsmfHeader(s.file.data(), s.file.size(), &h, &err));
    CHECK(h.version == "0015");
    CHECK(h.streamOffset == 0x800);
    CHECK(h.streamSize == s.file.size() - 0x800);
    CHECK(h.startPts == 90000);
    CHECK(h.endPts == 0x23F11);
    CHECK(h.streams.size() == 2);
    CHECK(h.streams[0].kind == PsmfStreamKind::Avc && h.streams[0].width == 480 && h.streams[0].height == 272);
    CHECK(h.streams[1].kind == PsmfStreamKind::Atrac3Plus && h.streams[1].channels == 2 && h.streams[1].sampleRate == 44100);

    Bytes bad = s.file;
    bad[0] = 'X';
    CHECK(!ParsePsmfHeader(bad.data(), bad.size(), &h, &err));
    CHECK(err.find("PSMF") != std::string::npos);
    bad = s.file;
    bad[0x81] = 200;   // stream table longer than the header
    CHECK(!ParsePsmfHeader(bad.data(), bad.size(), &h, &err));
}

static void TestTimestamps()
{
    const int64_t v[] = { 0, 1, 90000, 85069, 5996901, (1ll << 33) - 1 };
    for (int64_t t : v) {
        Bytes b = Ts(2, t);
        CHECK(ReadPesTimestamp(b.data()) == t);
    }
}

static void TestProgramStreamMpeg1()
{
    Bytes ps = { 0, 0, 1, 0xBA, 0x21, 0x00, 0x01, 0x00, 0x01, 0x80, 0x00, 0x01 };   // MPEG-1 pack
    Bytes body = { 0xFF, 0xFF, 0x40, 0x00 };                                         // stuffing, STD buffer
    Append(body, Ts(2, 12345));
    Append(body, { 'a', 'b', 'c' });
    Append(ps, RawPacket(0xE0, body));
    Bytes both;
    Append(both, Ts(3, 500));
    Append(both, Ts(1, 400));
    Append(both, { 'x' });
    Append(ps, RawPacket(0xC0, both));
    Append(ps, RawPacket(0xE0, { 0x0F, 'd', 'e' }));
    Append(ps, { 0, 0, 1, 0xB9 });
    ProgramStreamReader r(ps.data(), ps.size(), 0);
    PesPacket p;
    CHECK(r.Next(&p) && p.streamId == 0xE0 && p.pts == 12345 && p.payloadSize == 3 && std::memcmp(p.payload, "abc", 3) == 0);
    CHECK(r.Next(&p) && p.streamId == 0xC0 && p.pts == 500 && p.dts == 400 && p.payloadSize == 1);
    CHECK(r.Next(&p) && p.pts == kNoPts && p.payloadSize == 2 && p.payload[0] == 'd');
    CHECK(!r.Next(&p) && r.Error().empty());
    CHECK(r.Packs() == 1);

    Bytes junk = ps;
    junk.resize(junk.size() - 4);
    Append(junk, { 0x12, 0x34, 0x56, 0x78 });
    ProgramStreamReader j(junk.data(), junk.size(), 0);
    while (j.Next(&p)) {
    }
    CHECK(!j.Error().empty());

    Bytes cut = { 0, 0, 1, 0xE0, 0x00, 0x40, 0x81, 0x00 };   // length past the end
    ProgramStreamReader c(cut.data(), cut.size(), 0);
    CHECK(!c.Next(&p) && !c.Error().empty());
}

static void TestRbspAndSps()
{
    const uint8_t esc[] = { 0x00, 0x00, 0x03, 0x01, 0x00, 0x00, 0x03, 0x00, 0x05 };
    Bytes r = NalToRbsp(esc, sizeof(esc));
    CHECK((r == Bytes{ 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x05 }));

    SpsDesc d;
    Bytes nal = BuildSps(d);
    H264Sps s;
    CHECK(ParseH264Sps(nal.data(), nal.size(), &s));
    CHECK(s.valid && s.profile == 77 && s.level == 21);
    CHECK(s.width == 480 && s.height == 272 && s.codedHeight == 272);
    CHECK(s.pocType == 2 && s.maxRefFrames == 1 && s.frameMbsOnly);
    CHECK(s.fullRange && s.matrix == 6 && s.sarWidth == 1 && s.sarHeight == 1);
    CHECK(s.numUnitsInTick == 4004 && s.timeScale == 240000 && s.fixedFrameRate);

    SpsDesc hd;   // High profile 1920x1080: 68 macroblock rows cropped by 8 lines
    hd.profile = 100;
    hd.level = 40;
    hd.mbw = 120;
    hd.mbh = 68;
    hd.cropBottom = 4;
    hd.poc = 0;
    hd.fullRange = false;
    hd.timing = false;
    nal = BuildSps(hd);
    CHECK(ParseH264Sps(nal.data(), nal.size(), &s));
    CHECK(s.profile == 100 && s.width == 1920 && s.height == 1080 && s.codedHeight == 1088);
    CHECK(s.pocType == 0 && !s.fullRange && s.timeScale == 0);

    Bytes notSps = { 0x68, 0xCE, 0x38, 0x80 };
    CHECK(!ParseH264Sps(notSps.data(), notSps.size(), &s));
}

static void TestAccessUnits()
{
    Bytes sps = BuildSps(SpsDesc());
    Bytes es;
    std::vector<size_t> offs;
    for (int i = 0; i < 4; i++) {
        offs.push_back(es.size());
        Append(es, Picture(i, sps, 40));
    }
    std::vector<VideoUnit> u = SplitAccessUnits(es.data(), es.size());
    CHECK(u.size() == 4);
    for (size_t i = 0; i < u.size() && i < 4; i++) {
        CHECK(u[i].offset == offs[i]);
        CHECK(u[i].idr == (i == 0));
    }
    CHECK(u.size() == 4 && u[3].offset + u[3].size == es.size());

    // Without delimiters: a new picture starts at SPS / PPS / SEI after a slice, or at a slice
    // with first_mb_in_slice == 0; a second slice of the same picture (first_mb != 0) does not.
    Bytes noAud;
    Append(noAud, { 0, 0, 1 });
    Append(noAud, sps);
    Append(noAud, { 0, 0, 1, 0x65, 0x88, 1, 2, 3 });        // picture 0, slice 0
    Append(noAud, { 0, 0, 1, 0x65, 0x40, 1, 2, 3 });        // picture 0, second slice (first_mb = 1)
    size_t second = noAud.size();
    Append(noAud, { 0, 0, 1, 0x06, 0x05, 1, 2, 0x80 });     // SEI: picture 1
    Append(noAud, { 0, 0, 1, 0x41, 0x9A, 4, 5, 6 });
    size_t third = noAud.size();
    Append(noAud, { 0, 0, 0, 1, 0x41, 0x9A, 7, 8, 9 });     // picture 2 (4-byte start code)
    u = SplitAccessUnits(noAud.data(), noAud.size());
    CHECK(u.size() == 3);
    if (u.size() == 3) {
        CHECK(u[0].offset == 0 && u[0].idr);
        CHECK(u[1].offset == second && !u[1].idr);
        CHECK(u[2].offset == third && u[2].size == noAud.size() - third);
    }
}

static void TestDemux()
{
    Synthetic s = BuildPsmf();
    DemuxedMovie m;
    std::string err;
    CHECK(DemuxPsmf(s.file.data(), s.file.size(), &m, &err));
    if (!err.empty())
        std::printf("  demux: %s\n", err.c_str());
    CHECK(m.videoStream == 0 && m.audioStream == 1);
    CHECK(m.video == s.video);
    CHECK(m.videoUnits.size() == (size_t)kPictures);
    CHECK(m.sps.valid && m.sps.width == 480 && m.sps.height == 272 && m.sps.fullRange);
    CHECK(m.frameDuration == 3003);
    if (m.videoUnits.size() == (size_t)kPictures) {
        CHECK(m.videoUnits[0].idr && !m.videoUnits[1].idr);
        CHECK(m.videoUnits[0].pts == 90000 && m.videoUnits[0].dts == 90000 - 3003);
        CHECK(m.videoUnits[1].pts == kNoPts && m.videoUnits[2].pts == kNoPts);
        CHECK(m.videoUnits[3].pts == 90000 + 3 * 3003);
        for (int i = 0; i < kPictures; i++) {
            CHECK(m.videoUnits[i].offset == s.pictureOffsets[i]);
            CHECK(m.videoUnits[i].displayPts == 90000 + i * 3003);
        }
    }
    CHECK(m.audio == s.audioPayload);
    CHECK(m.audioUnits.size() == (size_t)kAudioFrames);
    CHECK(m.atrac.params[0] == 0x28 && m.atrac.params[1] == 0x5C);
    CHECK(m.atrac.sampleRate == 44100 && m.atrac.channels == 2 && m.atrac.frameBytes == kAt3Bytes);
    if (m.audioUnits.size() == (size_t)kAudioFrames) {
        CHECK(m.audioUnits[0].pts == 85069 && m.audioUnits[3].pts == 97608);
        CHECK(m.audioUnits[1].pts == kNoPts);
        CHECK(m.audioUnits[1].displayPts == 85069 + 4180);   // 2048 samples at 44.1 kHz = 4179.6 ticks
        CHECK(m.audioUnits[2].displayPts == 85069 + 8359);
        CHECK(m.audioUnits[4].displayPts == 97608 + 4180);
        CHECK(m.audioUnits[2].offset == 2 * (size_t)kAt3Bytes);
    }

    // The RIFF form decoders read.
    Bytes w = MakeAtrac3PlusWav(m);
    CHECK(w.size() == 12 + 8 + 52 + 8 + m.audio.size());
    if (w.size() > 80) {
        CHECK(std::memcmp(w.data(), "RIFF", 4) == 0 && std::memcmp(w.data() + 8, "WAVEfmt ", 8) == 0);
        CHECK(w[16] == 52 && w[20] == 0xFE && w[21] == 0xFF && w[22] == 2);
        CHECK(w[24] == 0x44 && w[25] == 0xAC);                  // 44100
        CHECK(w[32] == (kAt3Bytes & 0xFF) && w[33] == (kAt3Bytes >> 8));   // block align = one frame
        CHECK(w[36] == 34);                                     // cbSize
        CHECK(w[44] == 0xBF && w[45] == 0xAA && w[59] == 0x62); // ATRAC3plus sub-format
        CHECK(w[60] == 1 && w[62] == 0x28 && w[63] == 0x5C);
        CHECK(std::memcmp(w.data() + 72, "data", 4) == 0);
        CHECK(std::memcmp(w.data() + 80, m.audio.data(), m.audio.size()) == 0);
    }

    // Video only.
    Synthetic v = BuildPsmf(false);
    DemuxedMovie mv;
    CHECK(DemuxPsmf(v.file.data(), v.file.size(), &mv, &err));
    CHECK(mv.audioStream < 0 && mv.audio.empty() && mv.videoUnits.size() == (size_t)kPictures);
    CHECK(MakeAtrac3PlusWav(mv).empty());

    // Damage is reported, not skipped.
    Synthetic c = BuildPsmf(true, true);
    CHECK(!DemuxPsmf(c.file.data(), c.file.size(), &mv, &err));
    CHECK(err.find("ATRAC3plus") != std::string::npos);
    Bytes cut = s.file;
    cut[0x800 + 200] ^= 0xFF;   // somewhere inside the program stream: lengths / start codes break
    cut[0x800 + 3] = 0x00;      // the first pack's start code
    CHECK(!DemuxPsmf(cut.data(), cut.size(), &mv, &err));
}

// ---------------------------------------------------------------------------------------------

static void TestYuv()
{
    uint8_t c[3];
    YuvPixelToRgb(128, 128, 128, true, c);
    CHECK(c[0] == 128 && c[1] == 128 && c[2] == 128);
    YuvPixelToRgb(255, 128, 128, true, c);
    CHECK(c[0] == 255 && c[1] == 255 && c[2] == 255);
    YuvPixelToRgb(0, 128, 128, true, c);
    CHECK(c[0] == 0 && c[1] == 0 && c[2] == 0);
    YuvPixelToRgb(16, 128, 128, false, c);
    CHECK(c[0] == 0 && c[1] == 0 && c[2] == 0);
    YuvPixelToRgb(235, 128, 128, false, c);
    CHECK(c[0] == 255 && c[1] == 255 && c[2] == 255);
    YuvPixelToRgb(76, 85, 255, true, c);   // full-range red
    CHECK(c[0] >= 253 && c[1] <= 1 && c[2] <= 1);
    YuvPixelToRgb(150, 44, 21, true, c);   // full-range green (0, 255, 0)
    CHECK(c[0] <= 1 && c[1] >= 253 && c[2] <= 2);

    const uint8_t y[8] = { 0, 255, 128, 128, 10, 20, 30, 40 };
    const uint8_t u[2] = { 128, 85 }, v[2] = { 128, 255 };
    VideoFrame f;
    f.width = 4;
    f.height = 2;
    f.y = y;
    f.u = u;
    f.v = v;
    f.strideY = 4;
    f.strideU = f.strideV = 2;
    f.fullRange = true;
    uint8_t rgba[2 * 20];
    std::memset(rgba, 0xEE, sizeof(rgba));
    YuvToRgba(f, rgba, 20);
    CHECK(rgba[0] == 0 && rgba[3] == 255);
    CHECK(rgba[4] == 255 && rgba[5] == 255 && rgba[6] == 255);
    CHECK(rgba[8] >= 250 && rgba[9] <= 60);   // chroma of the right half applies
    CHECK(rgba[16] == 0xEE);                  // stride padding untouched
    CHECK(rgba[20] == 10 && rgba[23] == 255); // second row, grey
}

static void TestFit()
{
    MovieInfo i;
    i.width = 480;
    i.height = 272;
    FitRect r = FitPicture(i, 1920, 1080);
    CHECK(r.h == 1080.0f && r.w > 1905.0f && r.w < 1906.0f && r.x > 7.0f && r.x < 7.1f && r.y == 0.0f);
    r = FitPicture(i, 640, 480);
    CHECK(r.w == 640.0f && r.h > 362.6f && r.h < 362.7f && r.x == 0.0f && r.y > 58.6f && r.y < 58.7f);
    i.sarWidth = 2;   // anamorphic: twice as wide
    r = FitPicture(i, 1920, 1080);
    CHECK(r.w == 1920.0f && r.h > 543.0f && r.h < 545.0f);
    i.width = 0;
    r = FitPicture(i, 1920, 1080);
    CHECK(r.w == 0.0f);
}

// ---------------------------------------------------------------------------------------------

static const uint64_t kT0 = 5000000000ull;
static uint64_t Ms(int ms) { return kT0 + (uint64_t)ms * 1000000ull; }

static void TestPlayerVideoClock()
{
    FakeOutput out;
    MoviePlayer p;
    CHECK(p.Start(std::unique_ptr<IMovieDecoder>(new SyntheticDecoder(16, 8, 10, 30, 1, 0, 0)), &out, Ms(0)));
    CHECK(out.open && p.State() == MovieState::Playing);
    CHECK(p.Update(Ms(0)) == MovieState::Playing);
    CHECK((out.shownY == std::vector<int>{ 16 }));
    p.Update(Ms(10));
    CHECK(out.shownY.size() == 1);   // picture 1 is due at 33.3 ms
    p.Update(Ms(40));
    CHECK((out.shownY == std::vector<int>{ 16, 17 }));
    p.Update(Ms(200));               // pictures 2-5 are late: dropped, 6 (200 ms) shown
    CHECK(out.shownY.size() == 3 && out.shownY.back() == 22);
    CHECK(p.FramesDropped() == 4 && p.ClockUs() == 200000);
    p.Update(Ms(330));
    CHECK(out.shownY.back() == 25 && p.State() == MovieState::Playing);   // last picture, until 333.3 ms
    CHECK(p.Update(Ms(334)) == MovieState::Finished);
    CHECK(!out.open && out.closes == 1);
    CHECK(p.Update(Ms(400)) == MovieState::Finished);
    CHECK(p.FramesShown() == 4);
}

static void TestPlayerAudioClock()
{
    // The sound is the clock: 1000 Hz, starting 50 ms before the first picture.
    FakeOutput out;
    out.audio = true;
    SyntheticDecoder* d = new SyntheticDecoder(16, 8, 3, 10, 1, 1000, 3000);
    d->MutableInfo().audioOffsetUs = -50000;
    MoviePlayer p;
    CHECK(p.Start(std::unique_ptr<IMovieDecoder>(d), &out, Ms(0)));
    CHECK(out.pcm.size() == 1024);   // one chunk covers the 200 ms lead
    p.Update(Ms(500));               // wall time does not matter while sound plays
    CHECK(out.shownY.empty() && p.ClockUs() == -50000);
    out.Play(40);
    p.Update(Ms(500));
    CHECK(out.shownY.empty() && p.ClockUs() == -10000);
    out.Play(10);
    p.Update(Ms(500));
    CHECK((out.shownY == std::vector<int>{ 16 }));
    out.Play(150);
    p.Update(Ms(500));
    CHECK(out.shownY.size() == 2 && p.ClockUs() == 150000);
    CHECK(out.pcm.size() == 1024);
    out.Play(700);                   // 124 frames left queued: below the lead, one more chunk
    p.Update(Ms(500));
    CHECK(out.pcm.size() == 2048);
    CHECK(p.FramesDropped() == 1);   // picture 2 (200-300 ms) passed while the clock jumped to 850 ms
    for (int i = 0; i < 20 && p.State() == MovieState::Playing; i++) {
        out.Play(500);
        p.Update(Ms(500 + i));
    }
    CHECK(p.State() == MovieState::Finished);   // the sound outlasts the pictures
    CHECK(out.pcm.size() == 3000);
    bool ordered = true;
    for (size_t i = 0; i < out.pcm.size(); i++)
        ordered = ordered && out.pcm[i] == (int16_t)i;
    CHECK(ordered);
}

static void TestPlayerAudioEndsFirst()
{
    // 100 ms of sound, 500 ms of pictures: after the last sample the wall clock carries on.
    FakeOutput out;
    out.audio = true;
    MoviePlayer p;
    CHECK(p.Start(std::unique_ptr<IMovieDecoder>(new SyntheticDecoder(16, 8, 5, 10, 1, 1000, 100)), &out, Ms(0)));
    p.Update(Ms(0));
    CHECK(out.shownY.size() == 1);
    out.Play(100);
    p.Update(Ms(150));   // clock = 100 ms (the sound), wall 150 ms: offset -50 ms from now on
    CHECK(out.shownY.size() == 2 && p.ClockUs() == 100000);
    p.Update(Ms(250));
    CHECK(out.shownY.size() == 3 && p.ClockUs() == 200000);
    CHECK(p.Update(Ms(560)) == MovieState::Finished);
}

static void TestPlayerPauseAndErrors()
{
    FakeOutput out;
    out.audio = true;   // the movie has no sound: the wall clock runs it anyway
    MoviePlayer p;
    CHECK(p.Start(std::unique_ptr<IMovieDecoder>(new SyntheticDecoder(16, 8, 10, 30, 1, 0, 0)), &out, Ms(0)));
    p.Update(Ms(0));
    p.Pause(true, Ms(10));
    CHECK(p.State() == MovieState::Paused && !out.paused);   // no sound in this movie: device untouched
    CHECK(p.Update(Ms(500)) == MovieState::Paused && out.shownY.size() == 1);
    p.Pause(false, Ms(510));
    p.Update(Ms(540));   // 540 - 500 paused = 40 ms
    CHECK(out.shownY.size() == 2 && p.ClockUs() == 40000);

    FakeOutput a;
    a.audio = true;
    MoviePlayer q;
    CHECK(q.Start(std::unique_ptr<IMovieDecoder>(new SyntheticDecoder(16, 8, 10, 30, 1, 1000, 1000)), &a, Ms(0)));
    q.Pause(true, Ms(1));
    CHECK(a.paused);
    q.Pause(false, Ms(2));
    CHECK(!a.paused);

    FakeOutput closed;
    closed.openOk = false;
    MoviePlayer r;
    CHECK(!r.Start(std::unique_ptr<IMovieDecoder>(new SyntheticDecoder(16, 8, 10, 30, 1, 0, 0)), &closed, Ms(0)));
    CHECK(r.State() == MovieState::Idle);
    CHECK(!r.Start(nullptr, &closed, Ms(0)));

    FakeOutput o2;
    SyntheticDecoder* d = new SyntheticDecoder(16, 8, 10, 30, 1, 0, 0);
    MoviePlayer s;
    CHECK(s.Start(std::unique_ptr<IMovieDecoder>(d), &o2, Ms(0)));
    s.Update(Ms(0));
    d->SetFail();
    CHECK(s.Update(Ms(100)) == MovieState::Finished && !o2.open);

    FakeOutput o3;
    MoviePlayer t;
    CHECK(t.Start(std::unique_ptr<IMovieDecoder>(new SyntheticDecoder(16, 8, 10, 30, 1, 0, 0)), &o3, Ms(0)));
    t.Skip();
    CHECK(t.State() == MovieState::Finished && !o3.open);
}

static void TestFMVideo()
{
    uint64_t now = Ms(0);
    FakeOutput out;
    int opened = 0;
    EnhancedFMVideo fm(
        [&](const std::string& name) -> std::unique_ptr<IMovieDecoder> {
            opened++;
            if (name != "Intro")
                return nullptr;
            return std::unique_ptr<IMovieDecoder>(new SyntheticDecoder(16, 8, 3, 30, 1, 0, 0));
        },
        &out, [&]() { return now; });

    // State_Movie's loop: Heartbeat first (0 or 3 = free), then ReleaseMovie + InitMovie(next).
    CHECK(fm.Heartbeat() == 0);
    CHECK(fm.InitMovie("Other", 0.0f, 1, 0));   // not installed: like the PC's empty FMVideo
    CHECK(fm.Heartbeat() == 3 && !fm.Playing());
    fm.ReleaseMovie();
    CHECK(fm.Heartbeat() == 0);
    CHECK(fm.InitMovie("Intro", 0.0f, 1, 0));
    CHECK(fm.Playing() && out.open);
    CHECK(fm.Heartbeat() == 1);
    fm.Pause(true);
    now = Ms(1000);
    CHECK(fm.Heartbeat() == 2);
    fm.Pause(false);
    now = Ms(1050);
    CHECK(fm.Heartbeat() == 1 && out.shownY.size() == 2);
    now = Ms(1200);
    CHECK(fm.Heartbeat() == 3 && !out.open);
    // A skip: State_Movie releases the running movie.
    CHECK(fm.InitMovie("Intro", 0.0f, 1, 0));
    CHECK(fm.Heartbeat() == 1);
    fm.ReleaseMovie();
    CHECK(!out.open && fm.Heartbeat() == 0);
    CHECK(opened == 3);
}

static void TestSkip()
{
    IntroSkip s;
    CHECK(!RunMovieSkip(s, true));    // held when the movie started
    CHECK(!RunMovieSkip(s, true));
    CHECK(!RunMovieSkip(s, false));   // released: armed
    CHECK(!RunMovieSkip(s, false));
    CHECK(RunMovieSkip(s, true));     // pressed again: skip
    IntroSkip t;
    CHECK(!RunMovieSkip(t, false));
    CHECK(RunMovieSkip(t, true));
}

// ---------------------------------------------------------------------------------------------
// Baseline JPEG decoder

// Decodes `spec` + `coef` and compares every visible sample of every plane with the reference.
static int CompareJpeg(const jpeg_test::Spec& spec, const jpeg_test::CoefFn& coef, const char* what, bool* stuffed = nullptr)
{
    Bytes j = jpeg_test::Encode(spec, coef, stuffed);
    JpegDecoder d;
    JpegImage img;
    std::string err;
    bool ok = d.Decode(j.data(), j.size(), &img, &err);
    CHECK(ok);
    if (!ok) {
        std::printf("  %s: %s\n", what, err.c_str());
        return 999;
    }
    CHECK(img.width == spec.width && img.height == spec.height && img.components == (int)spec.comps.size());
    int maxDiff = 0;
    for (int c = 0; c < img.components; c++) {
        const JpegImage::Plane& p = img.planes[c];
        CHECK(p.width == spec.PlaneW(c) && p.height == spec.PlaneH(c));
        for (int y = 0; y < p.height; y++)
            for (int x = 0; x < p.width; x++) {
                int diff = std::abs((int)p.data[(size_t)y * p.stride + x] - jpeg_test::Reference(spec, coef, c, x, y));
                maxDiff = diff > maxDiff ? diff : maxDiff;
            }
    }
    if (maxDiff > 1)
        std::printf("  %s: largest difference from the reference IDCT %d\n", what, maxDiff);
    return maxDiff;
}

static void TestJpegLayouts()
{
    bool stuffed = false, any = false;
    // 4:2:0 (the converter's output), odd size: the last MCU column / row is partly outside.
    jpeg_test::Spec s420 = jpeg_test::MakeSpec(37, 21, 2, 2);
    CHECK(CompareJpeg(s420, jpeg_test::RandomCoefs(1), "4:2:0", &stuffed) <= 1);
    any |= stuffed;
    // 4:2:2 with a restart marker after every 2 MCUs (RST0..7 wrap round).
    jpeg_test::Spec s422 = jpeg_test::MakeSpec(64, 40, 2, 1);
    s422.restart = 2;
    CHECK(CompareJpeg(s422, jpeg_test::RandomCoefs(2), "4:2:2 + DRI", &stuffed) <= 1);
    any |= stuffed;
    // 4:4:4 with 16-bit quantisation tables.
    jpeg_test::Spec s444 = jpeg_test::MakeSpec(24, 16, 1, 1);
    s444.q16 = true;
    for (int k = 0; k < 64; k++)
        s444.q[0][k] = (uint16_t)(k == 5 ? 300 : 1 + k % 3);
    CHECK(CompareJpeg(s444, jpeg_test::RandomCoefs(3), "4:4:4 + 16-bit DQT", &stuffed) <= 1);
    any |= stuffed;
    // Grey.
    jpeg_test::Spec grey = jpeg_test::MakeSpec(19, 9, 1, 1, 1);
    CHECK(CompareJpeg(grey, jpeg_test::RandomCoefs(4), "grey", &stuffed) <= 1);
    any |= stuffed;
    // 4:2:0 in three scans (one component each; the luma grid is not a whole number of MCUs).
    jpeg_test::Spec sep = jpeg_test::MakeSpec(24, 24, 2, 2);
    sep.interleaved = false;
    sep.restart = 3;
    CHECK(CompareJpeg(sep, jpeg_test::RandomCoefs(5), "non-interleaved", &stuffed) <= 1);
    any |= stuffed;
    // SOF1 (extended sequential, Huffman, 8-bit) decodes the same way.
    jpeg_test::Spec ext = jpeg_test::MakeSpec(16, 16, 2, 2);
    ext.sof = 0xC1;
    CHECK(CompareJpeg(ext, jpeg_test::RandomCoefs(6), "SOF1") <= 1);
    // The coded data held 0xFF bytes (stuffed as FF 00) somewhere.
    CHECK(any);

    // A flat picture decodes to its levels.
    Bytes flat = jpeg_test::FlatPicture(32, 16, 200, 60, 180);
    JpegDecoder d;
    JpegImage img;
    std::string err;
    CHECK(d.Decode(flat.data(), flat.size(), &img, &err));
    CHECK(img.planes[0].data[0] == 200 && img.planes[1].data[0] == 60 && img.planes[2].data[0] == 180);
    CHECK(img.planes[0].data[(size_t)15 * img.planes[0].stride + 31] == 200);
    // The decoder keeps working across pictures of different layouts.
    CHECK(CompareJpeg(s422, jpeg_test::RandomCoefs(7), "4:2:2 again") <= 1);

    // Header facts.
    JpegHeader h;
    Bytes j = jpeg_test::Encode(s422, jpeg_test::RandomCoefs(2));
    CHECK(ReadJpegHeader(j.data(), j.size(), &h, &err) && h.width == 64 && h.height == 40 && h.components == 3 && h.sof == 0);
    CHECK(h.h[0] == 2 && h.v[0] == 1 && h.h[1] == 1 && h.v[2] == 1);
}

static void TestJpegErrors()
{
    jpeg_test::Spec s = jpeg_test::MakeSpec(16, 16, 2, 2);
    JpegDecoder d;
    JpegImage img;
    std::string err;
    auto refused = [&](const Bytes& b, const char* text) {
        err.clear();
        bool ok = d.Decode(b.data(), b.size(), &img, &err);
        CHECK(!ok);
        CHECK(err.find(text) != std::string::npos);
        if (err.find(text) == std::string::npos)
            std::printf("  expected \"%s\", got \"%s\"\n", text, err.c_str());
    };
    jpeg_test::Spec prog = s;
    prog.sof = 0xC2;
    refused(jpeg_test::Encode(prog, jpeg_test::RandomCoefs(1)), "progressive");
    jpeg_test::Spec arith = s;
    arith.sof = 0xC9;
    refused(jpeg_test::Encode(arith, jpeg_test::RandomCoefs(1)), "arithmetic");
    jpeg_test::Spec p12 = s;
    p12.precision = 12;
    refused(jpeg_test::Encode(p12, jpeg_test::RandomCoefs(1)), "8-bit");
    refused(Bytes{ 0x00, 0x01, 0x02, 0x03 }, "SOI");

    Bytes good = jpeg_test::Encode(s, jpeg_test::RandomCoefs(1));
    CHECK(d.Decode(good.data(), good.size(), &img, &err));
    // Cut inside the coded data: the decoder notices that it ran out.
    Bytes cut(good.begin(), good.begin() + (ptrdiff_t)(good.size() - 60));
    JpegDecoder fresh;
    CHECK(!fresh.Decode(cut.data(), cut.size(), &img, &err));
    // No Huffman tables (a fresh decoder has none).
    Bytes noDht;
    for (size_t i = 0; i < good.size();) {
        if (good[i] == 0xFF && good[i + 1] == 0xC4) {
            i += 2 + (size_t)((good[i + 2] << 8) | good[i + 3]);
            continue;
        }
        if (good[i] == 0xFF && good[i + 1] == 0xDA) {
            noDht.insert(noDht.end(), good.begin() + (ptrdiff_t)i, good.end());
            break;
        }
        noDht.push_back(good[i++]);
    }
    JpegDecoder fresh2;
    err.clear();
    CHECK(!fresh2.Decode(noDht.data(), noDht.size(), &img, &err));
    CHECK(err.find("Huffman") != std::string::npos);
    // Damage anywhere: an error or a picture, never a crash (run under the sanitizers).
    uint32_t seed = 12345;
    int failures = 0;
    for (int i = 0; i < 400; i++) {
        Bytes bad = good;
        for (int k = 0; k < 1 + i % 4; k++) {
            seed = seed * 1103515245u + 12345u;
            bad[(seed >> 8) % bad.size()] ^= (uint8_t)(1 + ((seed >> 20) & 0x7F));
        }
        if (i % 7 == 0)
            bad.resize(bad.size() / 2 + (seed % (bad.size() / 2)));
        JpegDecoder dd;
        if (!dd.Decode(bad.data(), bad.size(), &img, &err))
            failures++;
    }
    CHECK(failures > 0);
}

static void TestJpegSplit()
{
    Bytes a = jpeg_test::Encode(jpeg_test::MakeSpec(16, 16, 2, 2), jpeg_test::RandomCoefs(1));
    jpeg_test::Spec r = jpeg_test::MakeSpec(32, 16, 2, 2);
    r.restart = 1;
    Bytes b = jpeg_test::Encode(r, jpeg_test::RandomCoefs(2));
    Bytes c = jpeg_test::FlatPicture(16, 16, 10, 20, 30);
    Bytes all = a;
    Append(all, b);
    Append(all, c);
    std::vector<std::pair<size_t, size_t>> parts;
    std::string err;
    CHECK(SplitJpegStream(all.data(), all.size(), &parts, &err));
    CHECK(parts.size() == 3);
    if (parts.size() == 3) {
        CHECK(parts[0].first == 0 && parts[0].second == a.size());
        CHECK(parts[1].first == a.size() && parts[1].second == b.size());
        CHECK(parts[2].first == a.size() + b.size() && parts[2].second == c.size());
    }
    Bytes cut(all.begin(), all.end() - 1);
    CHECK(!SplitJpegStream(cut.data(), cut.size(), &parts, &err));
    Bytes junk = all;
    junk.push_back(0x00);
    CHECK(!SplitJpegStream(junk.data(), junk.size(), &parts, &err));
    CHECK(SplitJpegStream(all.data(), 0, &parts, &err) && parts.empty());
}

// ---------------------------------------------------------------------------------------------
// The converted movie file

static Bytes BuildMovie(MovieInfo& info, std::vector<Bytes>& pictures, std::vector<int16_t>& pcm, int64_t& frames)
{
    info = MovieInfo();
    info.width = 32;
    info.height = 16;
    info.fpsNum = 30000;
    info.fpsDen = 1001;
    info.audioRate = 44100;
    info.audioChannels = 2;
    info.audioOffsetUs = -54789;
    pictures.clear();
    for (int i = 0; i < 4; i++)
        pictures.push_back(jpeg_test::FlatPicture(32, 16, 40 + 30 * i, 100 + i, 150 - i));
    frames = 5000;
    pcm.resize((size_t)frames * 2);
    for (size_t i = 0; i < pcm.size(); i++)
        pcm[i] = (int16_t)((int)(i * 37) - 30000);
    std::vector<int64_t> times = { 0, 33367, 66733, 100100 };
    return WriteMovieFile(info, pictures, times, pcm.data(), frames);
}

static void TestMovieFile()
{
    MovieInfo info;
    std::vector<Bytes> pics;
    std::vector<int16_t> pcm;
    int64_t frames = 0;
    Bytes file = BuildMovie(info, pics, pcm, frames);
    size_t picBytes = 0;
    for (const Bytes& p : pics)
        picBytes += p.size();
    CHECK(file.size() == (size_t)kMovieHeaderSize + 4 * kMovieIndexEntrySize + picBytes + pcm.size() * 2);
    CHECK(std::memcmp(file.data(), "PMRMOVIE", 8) == 0 && file[8] == 1 && file[12] == 96);

    MovieFileDecoder d;
    std::string err;
    CHECK(d.OpenMemory(file, &err));
    const MovieInfo& i = d.Info();
    CHECK(i.width == 32 && i.height == 16 && i.fpsNum == 30000 && i.fpsDen == 1001 && i.fullRange);
    CHECK(i.audioRate == 44100 && i.audioChannels == 2 && i.audioOffsetUs == -54789 && d.Pictures() == 4);
    VideoFrame f;
    for (int n = 0; n < 4; n++) {
        CHECK(d.NextFrame(&f));
        CHECK(f.width == 32 && f.height == 16 && f.y[0] == 40 + 30 * n && f.y[(size_t)15 * f.strideY + 31] == 40 + 30 * n);
        CHECK(f.u[0] == 100 + n && f.v[(size_t)7 * f.strideV + 15] == 150 - n);
    }
    CHECK(f.timeUs == 100100);
    CHECK(!d.NextFrame(&f) && !d.Failed());
    std::vector<int16_t> got;
    std::vector<int16_t> buf(1500 * 2);
    int n;
    while ((n = d.ReadAudio(buf.data(), 1500)) > 0)
        got.insert(got.end(), buf.begin(), buf.begin() + n * 2);
    CHECK(got == pcm);

    // Written to a file: the same bytes; opened by name without regard to case.
    std::filesystem::path dir = std::filesystem::temp_directory_path() / "pmr_enh_movie_test";
    std::error_code ec;
    std::filesystem::remove_all(dir, ec);
    std::filesystem::create_directories(dir, ec);
    Bytes stream;
    std::vector<std::pair<size_t, size_t>> ranges;
    for (const Bytes& p : pics) {
        ranges.push_back(std::make_pair(stream.size(), p.size()));
        Append(stream, p);
    }
    Bytes pcmBytes;
    for (int16_t v : pcm) {
        pcmBytes.push_back((uint8_t)((uint16_t)v & 0xFF));
        pcmBytes.push_back((uint8_t)((uint16_t)v >> 8));
    }
    std::string path = (dir / "Intro.pmrmovie").string();
    CHECK(WriteMovieFile(path, info, stream.data(), ranges, { 0, 33367, 66733, 100100 }, pcmBytes.data(), pcmBytes.size(), &err));
    FILE* fp = std::fopen(path.c_str(), "rb");
    Bytes back(file.size() + 10);
    size_t rn = fp ? std::fread(back.data(), 1, back.size(), fp) : 0;
    if (fp)
        std::fclose(fp);
    back.resize(rn);
    CHECK(back == file);
    std::unique_ptr<IMovieDecoder> opened = OpenInstalledMovie(dir.string(), "INTRO", &err);
    CHECK(opened != nullptr);
    CHECK(OpenInstalledMovie(dir.string(), "Outro", &err) == nullptr);
    CHECK(InstalledMovieOpener(dir.string())("intro") != nullptr);

    // Played by the player (video clock, no sound device).
    if (opened) {
        FakeOutput out;
        MoviePlayer player;
        CHECK(player.Start(std::move(opened), &out, Ms(0)));
        for (int ms = 0; ms <= 400; ms += 10)
            player.Update(Ms(ms));
        CHECK(out.shownY.size() == 4 && out.shownY[0] == 40 && out.shownY[3] == 130);
        CHECK(player.State() == MovieState::Finished);
    }
    // FMVideo on top: the installed movie plays, a missing one behaves like the PC.
    {
        FakeOutput out;
        uint64_t now = Ms(0);
        EnhancedFMVideo fm(InstalledMovieOpener(dir.string()), &out, [&now]() { return now; });
        CHECK(fm.InitMovie("Intro", 1.0f, 0, 0) && fm.Playing());
        CHECK(fm.InitMovie("Nothing", 1.0f, 0, 0) && fm.Heartbeat() == 3);
    }
    std::filesystem::remove_all(dir, ec);

    // 4:2:2 and grey pictures reach the player as 4:2:0.
    jpeg_test::Spec s422 = jpeg_test::MakeSpec(16, 8, 2, 1);
    for (int k = 0; k < 64; k++)
        s422.q[0][k] = s422.q[1][k] = 1;
    jpeg_test::CoefFn chroma = [](int c, int bx, int, int k) { return k == 0 ? (c == 0 ? 0 : (c == 1 ? 40 + 80 * bx : -40 * bx)) : 0; };
    Bytes p422 = jpeg_test::Encode(s422, chroma);
    MovieInfo i2;
    i2.width = 16;
    i2.height = 8;
    Bytes f2 = WriteMovieFile(i2, { p422 }, { 0 }, nullptr, 0);
    MovieFileDecoder d2;
    CHECK(d2.OpenMemory(f2, &err) && d2.Info().audioRate == 0);
    CHECK(d2.NextFrame(&f));
    CHECK(f.strideU == 8 && f.u[0] == 128 + 5 && f.v[0] == 128 && f.y[0] == 128);   // DC 40 -> +5
    Bytes grey = jpeg_test::Encode(jpeg_test::MakeSpec(16, 8, 1, 1, 1), [](int, int, int, int) { return 0; });
    Bytes f3 = WriteMovieFile(i2, { grey }, { 0 }, nullptr, 0);
    MovieFileDecoder d3;
    CHECK(d3.OpenMemory(f3, &err) && d3.NextFrame(&f) && f.u[0] == 128 && f.v[5] == 128);
    int16_t dummy[4];
    CHECK(d3.ReadAudio(dummy, 2) == 0);

    // A picture of another size, a damaged picture: the decoder fails and says why.
    Bytes f4 = WriteMovieFile(i2, { jpeg_test::FlatPicture(32, 16, 1, 2, 3) }, { 0 }, nullptr, 0);
    MovieFileDecoder d4;
    CHECK(d4.OpenMemory(f4, &err) && !d4.NextFrame(&f) && d4.Failed() && d4.Error().find("size") != std::string::npos);
    Bytes f5 = WriteMovieFile(i2, { Bytes(40, 0x55) }, { 0 }, nullptr, 0);
    MovieFileDecoder d5;
    CHECK(d5.OpenMemory(f5, &err) && !d5.NextFrame(&f) && d5.Failed());

    // Headers that do not fit are refused when opening.
    Bytes bad = file;
    bad[0] = 'X';
    MovieFileDecoder e1;
    CHECK(!e1.OpenMemory(bad, &err));
    bad = file;
    bad[8] = 2;
    MovieFileDecoder e2;
    CHECK(!e2.OpenMemory(bad, &err) && err.find("version") != std::string::npos);
    bad = file;
    bad[36] = 200;   // more pictures than the index holds
    MovieFileDecoder e3;
    CHECK(!e3.OpenMemory(bad, &err));
    bad = file;
    bad[kMovieHeaderSize + kMovieIndexEntrySize + 8] = 0xFF;   // picture 1 runs past the end
    bad[kMovieHeaderSize + kMovieIndexEntrySize + 11] = 0x7F;
    MovieFileDecoder e4;
    CHECK(!e4.OpenMemory(bad, &err) && err.find("index entry 1") != std::string::npos);
    Bytes shortFile(file.begin(), file.end() - 10);
    MovieFileDecoder e5;
    CHECK(!e5.OpenMemory(shortFile, &err));
    MovieFileDecoder e6;
    CHECK(!e6.Open("/nonexistent/x.pmrmovie", &err));
}

int main()
{
    TestHeader();
    TestTimestamps();
    TestProgramStreamMpeg1();
    TestRbspAndSps();
    TestAccessUnits();
    TestDemux();
    TestYuv();
    TestFit();
    TestPlayerVideoClock();
    TestPlayerAudioClock();
    TestPlayerAudioEndsFirst();
    TestPlayerPauseAndErrors();
    TestFMVideo();
    TestSkip();
    TestJpegLayouts();
    TestJpegErrors();
    TestJpegSplit();
    TestMovieFile();
    std::printf("pmr_enh_movie_tests: %d checks, %d failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
