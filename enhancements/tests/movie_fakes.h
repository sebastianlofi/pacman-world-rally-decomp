// Synthetic movie decoder and a recording output for the movie player tests (no game data).
#pragma once

#include "movie/MoviePlayer.h"

#include <algorithm>
#include <cstdint>
#include <vector>

namespace movie_test {

using namespace pmr::enh::movie;

// `frames` pictures of w x h, flat colour (Y = 16 + picture index, Cb = 90, Cr = 200), and
// `audioFrames` PCM frames whose left sample is the frame index (mod 32768).
class SyntheticDecoder : public IMovieDecoder
{
public:
    SyntheticDecoder(int w, int h, int frames, int fpsNum, int fpsDen, int audioRate, int audioFrames)
        : m_frames(frames), m_audioFrames(audioFrames)
    {
        m_info.width = w;
        m_info.height = h;
        m_info.fpsNum = fpsNum;
        m_info.fpsDen = fpsDen;
        m_info.audioRate = audioRate;
        m_info.audioChannels = audioRate ? 2 : 0;
        m_y.resize((size_t)w * h);
        m_u.resize((size_t)(w / 2) * (h / 2));
        m_v.resize(m_u.size());
    }
    MovieInfo& MutableInfo() { return m_info; }
    const MovieInfo& Info() const override { return m_info; }
    bool NextFrame(VideoFrame* out) override
    {
        if (m_next >= m_frames || m_fail)
            return false;
        std::fill(m_y.begin(), m_y.end(), (uint8_t)(16 + (m_next & 0xFF)));
        std::fill(m_u.begin(), m_u.end(), (uint8_t)90);
        std::fill(m_v.begin(), m_v.end(), (uint8_t)200);
        VideoFrame f;
        f.width = m_info.width;
        f.height = m_info.height;
        f.y = m_y.data();
        f.u = m_u.data();
        f.v = m_v.data();
        f.strideY = m_info.width;
        f.strideU = f.strideV = m_info.width / 2;
        f.fullRange = m_info.fullRange;
        f.timeUs = (int64_t)m_next * 1000000 * m_info.fpsDen / m_info.fpsNum;
        *out = f;
        m_next++;
        return true;
    }
    int ReadAudio(int16_t* out, int frames) override
    {
        int n = 0;
        for (; n < frames && m_audioPos < m_audioFrames; n++, m_audioPos++) {
            out[n * 2] = (int16_t)(m_audioPos & 0x7FFF);
            out[n * 2 + 1] = 0;
        }
        return n;
    }
    bool Failed() const override { return m_fail; }
    void SetFail() { m_fail = true; }

private:
    MovieInfo m_info;
    int m_frames, m_audioFrames;
    int m_next = 0, m_audioPos = 0;
    bool m_fail = false;
    std::vector<uint8_t> m_y, m_u, m_v;
};

// Records what the player does. The test moves the "device" with Play(n).
class FakeOutput : public IMovieOutput
{
public:
    bool openOk = true, audio = false;
    bool open = false, paused = false;
    int opens = 0, closes = 0;
    std::vector<int> shownY;          // first luma byte of each picture shown (= 16 + index)
    std::vector<int16_t> pcm;         // left samples queued
    int64_t played = 0;

    bool Open(const MovieInfo&) override { opens++; open = openOk; return openOk; }
    void Close() override { if (open) closes++; open = false; }
    void ShowFrame(const VideoFrame& f) override { shownY.push_back(f.y[0]); }
    bool HasAudio() const override { return audio; }
    void QueueAudio(const int16_t* p, int frames) override { for (int i = 0; i < frames; i++) pcm.push_back(p[i * 2]); }
    int64_t AudioQueuedFrames() const override { return (int64_t)pcm.size() - played; }
    int64_t AudioPlayedFrames() const override { return played; }
    void PauseAudio(bool p) override { paused = p; }
    void Play(int64_t frames) { played += frames; if (played > (int64_t)pcm.size()) played = (int64_t)pcm.size(); }
};

}
