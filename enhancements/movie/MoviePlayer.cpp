#include "movie/MoviePlayer.h"

#include "game/IntroSkip.h"

#include <vector>

namespace pmr { namespace enh { namespace movie {

MoviePlayer::~MoviePlayer()
{
    Stop();
}

bool MoviePlayer::Start(std::unique_ptr<IMovieDecoder> decoder, IMovieOutput* out, uint64_t nowNs)
{
    Stop();
    if (!decoder || !out)
        return false;
    const MovieInfo& info = decoder->Info();
    if (info.width <= 0 || info.height <= 0 || info.fpsNum <= 0 || info.fpsDen <= 0 || !out->Open(info))
        return false;
    m_dec = std::move(decoder);
    m_out = out;
    m_info = info;
    m_audio = info.audioRate > 0 && info.audioChannels > 0 && out->HasAudio();
    m_audioEnded = !m_audio;
    m_videoEnded = false;
    m_havePending = false;
    m_startNs = nowNs;
    m_pausedAtNs = 0;
    m_pausedTotalNs = 0;
    // With sound the clock starts where the first sample plays (before the first picture when the
    // sound leads); without, at the first picture.
    m_clockUs = m_audio && info.audioOffsetUs < 0 ? info.audioOffsetUs : 0;
    m_audioQueuedTotal = 0;
    m_wallOffsetSet = false;
    m_wallOffsetUs = 0;
    m_endUs = 0;
    m_shown = m_dropped = 0;
    m_state = MovieState::Playing;
    FeedAudio();
    return true;
}

void MoviePlayer::Stop()
{
    if (m_out)
        m_out->Close();
    m_out = nullptr;
    m_dec.reset();
    m_havePending = false;
    m_state = MovieState::Idle;
}

void MoviePlayer::Pause(bool paused, uint64_t nowNs)
{
    if (paused && m_state == MovieState::Playing) {
        m_pausedAtNs = nowNs;
        m_state = MovieState::Paused;
        if (m_audio)
            m_out->PauseAudio(true);
    } else if (!paused && m_state == MovieState::Paused) {
        m_pausedTotalNs += nowNs - m_pausedAtNs;
        m_state = MovieState::Playing;
        if (m_audio)
            m_out->PauseAudio(false);
    }
}

int64_t MoviePlayer::WallUs(uint64_t nowNs) const
{
    return (int64_t)((nowNs - m_startNs - m_pausedTotalNs) / 1000);
}

void MoviePlayer::FeedAudio()
{
    if (!m_audio || m_audioEnded)
        return;
    const int64_t lead = (int64_t)m_info.audioRate * kAudioLeadMs / 1000;
    const int chunk = 1024;
    std::vector<int16_t> buf((size_t)chunk * m_info.audioChannels);
    while (m_out->AudioQueuedFrames() < lead) {
        int n = m_dec->ReadAudio(buf.data(), chunk);
        if (n <= 0) {
            m_audioEnded = true;
            break;
        }
        m_out->QueueAudio(buf.data(), n);
        m_audioQueuedTotal += n;
    }
}

MovieState MoviePlayer::Update(uint64_t nowNs)
{
    if (m_state != MovieState::Playing)
        return m_state;

    // The clock: the sound being played, then (after the last sample) the wall clock from there.
    const int64_t wall = WallUs(nowNs);
    int64_t clock = wall;
    if (m_audio) {
        bool drained = m_audioEnded && m_out->AudioQueuedFrames() == 0;
        if (!drained) {
            clock = m_out->AudioPlayedFrames() * 1000000 / m_info.audioRate + m_info.audioOffsetUs;
        } else {
            if (!m_wallOffsetSet) {
                m_wallOffsetUs = m_out->AudioPlayedFrames() * 1000000 / m_info.audioRate + m_info.audioOffsetUs - wall;
                m_wallOffsetSet = true;
            }
            clock = wall + m_wallOffsetUs;
        }
    }
    if (clock < m_clockUs)
        clock = m_clockUs;   // never backwards
    m_clockUs = clock;
    FeedAudio();

    // Pictures: drop the ones whose successor is already due, show the latest due one.
    const int64_t frameUs = (int64_t)1000000 * m_info.fpsDen / m_info.fpsNum;
    for (;;) {
        if (!m_havePending) {
            if (m_videoEnded)
                break;
            if (!m_dec->NextFrame(&m_pending)) {
                m_videoEnded = true;
                break;
            }
            m_havePending = true;
        }
        if (m_pending.timeUs > clock)
            break;
        m_havePending = false;
        if (m_pending.timeUs + frameUs <= clock) {
            m_dropped++;
            m_endUs = m_pending.timeUs + frameUs;
            continue;
        }
        m_out->ShowFrame(m_pending);
        m_shown++;
        m_endUs = m_pending.timeUs + frameUs;
        break;
    }

    bool audioDone = !m_audio || (m_audioEnded && m_out->AudioQueuedFrames() == 0);
    if ((m_videoEnded && !m_havePending && clock >= m_endUs && audioDone) || m_dec->Failed()) {
        Stop();
        m_state = MovieState::Finished;
    }
    return m_state;
}

// ------------------------------------------------------------------------------------------------

bool EnhancedFMVideo::InitMovie(const char* name, float aspect, int displayScale, int flags)
{
    (void)aspect;
    (void)displayScale;
    (void)flags;
    m_player.Stop();
    m_missing = true;
    if (m_skipAtStart && m_skipAtStart())
        return true;   // skipped before it started: nothing opened, Heartbeat reports finished
    std::unique_ptr<IMovieDecoder> dec = m_opener && name ? m_opener(name) : nullptr;
    if (dec && m_player.Start(std::move(dec), m_out, m_clockNs()))
        m_missing = false;
    return true;   // like the PC base: a missing movie is not an error (State_Movie would show one)
}

void EnhancedFMVideo::ReleaseMovie()
{
    m_player.Stop();
    m_missing = false;
}

void EnhancedFMVideo::Pause(bool pause)
{
    m_player.Pause(pause, m_clockNs());
}

int EnhancedFMVideo::Heartbeat()
{
    if (m_missing)
        return (int)MovieState::Finished;
    return (int)m_player.Update(m_clockNs());
}

FitRect FitPicture(const MovieInfo& info, int outW, int outH)
{
    FitRect r;
    if (info.width <= 0 || info.height <= 0 || outW <= 0 || outH <= 0)
        return r;
    const double sar = info.sarWidth > 0 && info.sarHeight > 0 ? (double)info.sarWidth / info.sarHeight : 1.0;
    const double aspect = info.width * sar / info.height;
    double w = outW, h = outW / aspect;
    if (h > outH) {
        h = outH;
        w = outH * aspect;
    }
    r.w = (float)w;
    r.h = (float)h;
    r.x = (float)((outW - w) / 2);
    r.y = (float)((outH - h) / 2);
    return r;
}

bool RunMovieSkip(IntroSkip& skip, bool anyButtonDown)
{
    skip.Poll(SkippableKind::Movie, 1);
    return skip.Update(anyButtonDown, nullptr) == SkippableKind::Movie;
}

} } }
