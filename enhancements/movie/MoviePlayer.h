// The enhanced build's movie player: what sits behind PSP FMVideo (the PC's FMVideo is the empty
// base class: InitMovie 0x0041C930 returns true, Heartbeat 0x0041C940 returns 3 = finished).
//
//   IMovieDecoder   a decoded movie: pictures in display order + interleaved 16-bit PCM. The
//                   decoder behind it is chosen in content/MOVIE.md ("Recommendation"); tests use a
//                   synthetic one.
//   IMovieOutput    where pictures and sound go: movie/sdl3/MovieOutputSDL3.h (an SDL texture and
//                   an SDL audio stream); in the relinked game the picture is drawn by the movie-player
//                   hook in the render path.
//   MoviePlayer     timing: the audio stream is the clock when there is one, else the caller's time;
//                   late pictures are dropped, early ones held.
//   EnhancedFMVideo the PSP FMVideo interface (InitMovie / ReleaseMovie / Pause / Heartbeat) on top,
//                   for the movie-player hook (hooks/16-movie-player.patch). State_Movie (0x0041C7C0)
//                   treats Heartbeat results 0 and 3 as "no movie running"; its own skip (Interface
//                   Accept after 10 frames, plus any button through game/IntroSkip.h's movie-skip hook)
//                   ends a movie by calling ReleaseMovie and asking for the next one.
//   RunMovieSkip    any button skips (edge-triggered like game/IntroSkip.h) where no State_Movie is
//                   around (the standalone loop in MovieOutputSDL3.h).
#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <string>

namespace pmr { namespace enh {
class IntroSkip;
namespace movie {

struct MovieInfo
{
    int width = 0, height = 0;          // picture size in pixels
    int sarWidth = 1, sarHeight = 1;    // sample aspect ratio
    bool fullRange = true;              // Y'CbCr range (the PSP intro: full, BT.601)
    int fpsNum = 30000, fpsDen = 1001;  // nominal picture rate
    int audioRate = 0;                  // 0 = no audio
    int audioChannels = 0;
    // Where the first sample plays relative to the first picture (microseconds; negative = the sound
    // starts first: the PSP intro's first audio frame is 4931 ticks (54.8 ms) before its first picture).
    int64_t audioOffsetUs = 0;
};

// One picture, planar Y'CbCr 4:2:0 (the PSP intro: full range, BT.601). The planes stay valid until
// the next NextFrame call.
struct VideoFrame
{
    int width = 0, height = 0;
    const uint8_t* y = nullptr;
    const uint8_t* u = nullptr;
    const uint8_t* v = nullptr;
    int strideY = 0, strideU = 0, strideV = 0;
    bool fullRange = true;
    int64_t timeUs = 0;                 // display time from the first picture
};

class IMovieDecoder
{
public:
    virtual ~IMovieDecoder() {}
    virtual const MovieInfo& Info() const = 0;
    // Next picture in display order. False at the end of the movie or on an error (Failed()).
    virtual bool NextFrame(VideoFrame* out) = 0;
    // Up to `frames` frames of interleaved PCM; returns how many were written, 0 at the end.
    virtual int ReadAudio(int16_t* out, int frames) = 0;
    virtual bool Failed() const { return false; }
};

class IMovieOutput
{
public:
    virtual ~IMovieOutput() {}
    // Prepares picture and sound for `info`. A false return means nothing can be shown.
    virtual bool Open(const MovieInfo& info) = 0;
    virtual void Close() = 0;
    // New picture to show from now on (upload; drawing happens in the caller's render pass).
    virtual void ShowFrame(const VideoFrame& f) = 0;
    // Audio: false from HasAudio() means the movie runs on the caller's clock (no device, or no
    // sound in the movie). QueueAudio takes interleaved PCM; AudioQueuedFrames is what is still
    // waiting to play; AudioPlayedFrames counts everything played since Open.
    virtual bool HasAudio() const = 0;
    virtual void QueueAudio(const int16_t* pcm, int frames) = 0;
    virtual int64_t AudioQueuedFrames() const = 0;
    virtual int64_t AudioPlayedFrames() const = 0;
    virtual void PauseAudio(bool paused) = 0;
};

// FMVideo Heartbeat results. State_Movie reads only 0 and 3 ("settled"); the others mean running.
enum class MovieState : int { Idle = 0, Playing = 1, Paused = 2, Finished = 3 };

class MoviePlayer
{
public:
    // How much sound to keep queued ahead of the clock.
    static const int kAudioLeadMs = 200;

    MoviePlayer() = default;
    ~MoviePlayer();
    MoviePlayer(const MoviePlayer&) = delete;
    MoviePlayer& operator=(const MoviePlayer&) = delete;

    // Takes the decoder; `out` must outlive the playback. False if the output cannot open.
    bool Start(std::unique_ptr<IMovieDecoder> decoder, IMovieOutput* out, uint64_t nowNs);
    void Stop();                                  // closes the output; state Idle
    void Skip() { Stop(); m_state = MovieState::Finished; }
    void Pause(bool paused, uint64_t nowNs);
    // Advances to `nowNs` (caller's monotonic clock): queues sound, shows the due picture.
    MovieState Update(uint64_t nowNs);
    MovieState State() const { return m_state; }

    // For tests and the hook's diagnostics.
    int64_t ClockUs() const { return m_clockUs; }
    int FramesShown() const { return m_shown; }
    int FramesDropped() const { return m_dropped; }

private:
    int64_t WallUs(uint64_t nowNs) const;
    void FeedAudio();

    std::unique_ptr<IMovieDecoder> m_dec;
    IMovieOutput* m_out = nullptr;
    MovieState m_state = MovieState::Idle;
    MovieInfo m_info;
    bool m_audio = false;            // the output plays sound: it is the clock
    bool m_audioEnded = false;
    bool m_videoEnded = false;
    bool m_havePending = false;      // m_pending decoded but not yet due
    VideoFrame m_pending;
    uint64_t m_startNs = 0;
    uint64_t m_pausedAtNs = 0;
    uint64_t m_pausedTotalNs = 0;
    int64_t m_clockUs = 0;
    int64_t m_audioQueuedTotal = 0;  // frames handed to the output
    bool m_wallOffsetSet = false;    // after the last sample: wall clock + offset continues the clock
    int64_t m_wallOffsetUs = 0;
    int64_t m_endUs = 0;             // end of the last picture shown or dropped
    int m_shown = 0, m_dropped = 0;
};

// Opens a movie by the name the game asks for ("Intro"); nullptr = no such movie installed.
typedef std::function<std::unique_ptr<IMovieDecoder>(const std::string& name)> MovieOpener;

// PSP FMVideo's interface on top of MoviePlayer, for the movie-player hook (InitMovie 0x0041C930,
// ReleaseMovie, Pause, Heartbeat 0x0041C940 on PC). A movie that is not installed behaves like the
// PC's empty FMVideo: InitMovie succeeds and Heartbeat reports Finished at once.
class EnhancedFMVideo
{
public:
    // `skipAtStart` (optional): asked by InitMovie; true = the movie is not opened and reports finished at once,
    // as a missing one (game/IntroSkip.h: a press during boot ends every boot item, a movie that starts after it
    // included, so not even State_Movie's first 11 frames of it are shown or heard).
    EnhancedFMVideo(MovieOpener opener, IMovieOutput* out, std::function<uint64_t()> clockNs,
                    std::function<bool()> skipAtStart = std::function<bool()>())
        : m_opener(std::move(opener)), m_out(out), m_clockNs(std::move(clockNs)), m_skipAtStart(std::move(skipAtStart)) {}

    bool InitMovie(const char* name, float aspect, int displayScale, int flags);
    void ReleaseMovie();
    void Pause(bool pause);
    int Heartbeat();

    bool Playing() const { return m_player.State() == MovieState::Playing || m_player.State() == MovieState::Paused; }
    const MoviePlayer& Player() const { return m_player; }

private:
    MovieOpener m_opener;
    IMovieOutput* m_out;
    std::function<uint64_t()> m_clockNs;
    std::function<bool()> m_skipAtStart;
    MoviePlayer m_player;
    bool m_missing = false;          // the last InitMovie found nothing: report Finished
};

// Where the picture goes in an output of outW x outH pixels: as large as fits, aspect kept
// (width * sar : height), centred; the rest stays black.
struct FitRect
{
    float x = 0, y = 0, w = 0, h = 0;
};
FitRect FitPicture(const MovieInfo& info, int outW, int outH);

// Any-button skip outside State_Movie (edge-triggered: a button already held when the movie
// starts does not skip it). Call once per frame; true = skip now.
bool RunMovieSkip(IntroSkip& skip, bool anyButtonDown);

} } }
