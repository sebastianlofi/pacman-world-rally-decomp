// Developer-only trace of the content features (PMR_ENH_CONTENT_LOG=<file>, PMR_ENH_DEVELOPER builds):
// one line per event, "<frame> <ms> <what> ...", so a headless scripted run can be checked from a log instead of
// pictures: the installed content set at start-up, every game file the game opens (and whether it came from the
// converted packs), the CPU roster draw, the unlock rules' input and actions, the platform-branch decisions, the
// interface texts set (throttled per text), the prompt glyphs per player and the glyph images drawn, the setup
// screen's steps. Release builds compile it out (Enabled() is false, Printf does nothing).
//
// Header-only (inline functions with one static state per program), so any library can log without a build change.
#pragma once

#include <cstdint>

#if PMR_ENH_DEVELOPER
#include <chrono>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#endif

namespace pmr { namespace enh { namespace devlog {

#if PMR_ENH_DEVELOPER
struct LogState
{
    std::mutex mutex;
    FILE* file = nullptr;
    uint64_t frame = 0;
    std::chrono::steady_clock::time_point t0 = std::chrono::steady_clock::now();
    LogState()
    {
        const char* path = std::getenv("PMR_ENH_CONTENT_LOG");
        if (path && *path)
            file = std::fopen(path, "a");
    }
    ~LogState()
    {
        if (file)
            std::fclose(file);
    }
};

inline LogState& State()
{
    static LogState s;
    return s;
}

inline bool Enabled()
{
    return State().file != nullptr;
}

#if defined(__GNUC__) || defined(__clang__)
__attribute__((format(printf, 1, 2)))
#endif
inline void Printf(const char* fmt, ...)
{
    LogState& l = State();
    if (!l.file)
        return;
    std::lock_guard<std::mutex> lock(l.mutex);
    long long ms = (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - l.t0).count();
    std::fprintf(l.file, "%llu %lld ", (unsigned long long)l.frame, ms);
    va_list ap;
    va_start(ap, fmt);
    std::vfprintf(l.file, fmt, ap);
    va_end(ap);
    std::fputc('\n', l.file);
    std::fflush(l.file);
}

// The runtime counts frames (PumpEvents); every line carries the current one.
inline void NextFrame()
{
    State().frame++;
}
#else
inline bool Enabled() { return false; }
inline void Printf(const char*, ...) {}
inline void NextFrame() {}
#endif

} } }
