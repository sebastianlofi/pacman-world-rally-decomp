#include "audio/WavCapture.h"

#include <cmath>
#include <cstring>
#include <vector>

namespace pmr { namespace enh {

static void Put32(unsigned char* p, uint32_t v)
{
    p[0] = (unsigned char)v; p[1] = (unsigned char)(v >> 8); p[2] = (unsigned char)(v >> 16); p[3] = (unsigned char)(v >> 24);
}

static void Put16(unsigned char* p, uint16_t v)
{
    p[0] = (unsigned char)v; p[1] = (unsigned char)(v >> 8);
}

bool WavCapture::Open(const std::string& path, int sampleRate, int channels)
{
    if (m_file && sampleRate == m_rate && channels == m_channels)
        return true;   // the game reopened its output: keep one continuous file
    Close();
    if (path.empty() || sampleRate <= 0 || channels <= 0)
        return false;
    m_file = std::fopen(path.c_str(), "wb");
    if (!m_file)
        return false;
    m_rate = sampleRate;
    m_channels = channels;
    m_frames = 0;
    WriteHeader();
    return true;
}

void WavCapture::WriteHeader()
{
    unsigned char h[44];
    uint32_t data = (uint32_t)(m_frames * (uint64_t)m_channels * 2u);
    std::memcpy(h, "RIFF", 4);
    Put32(h + 4, 36u + data);
    std::memcpy(h + 8, "WAVEfmt ", 8);
    Put32(h + 16, 16);
    Put16(h + 20, 1);                                   // PCM
    Put16(h + 22, (uint16_t)m_channels);
    Put32(h + 24, (uint32_t)m_rate);
    Put32(h + 28, (uint32_t)(m_rate * m_channels * 2));
    Put16(h + 32, (uint16_t)(m_channels * 2));
    Put16(h + 34, 16);
    std::memcpy(h + 36, "data", 4);
    Put32(h + 40, data);
    std::fseek(m_file, 0, SEEK_SET);
    std::fwrite(h, 1, sizeof(h), m_file);
    std::fseek(m_file, 0, SEEK_END);
}

void WavCapture::Write(const float* samples, int frames)
{
    if (!m_file || !samples || frames <= 0)
        return;
    std::vector<unsigned char> buf((size_t)frames * (size_t)m_channels * 2u);
    for (size_t i = 0; i < (size_t)frames * (size_t)m_channels; i++) {
        float v = samples[i];
        if (!(v == v))
            v = 0.0f;
        v = v < -1.0f ? -1.0f : (v > 1.0f ? 1.0f : v);
        Put16(&buf[i * 2], (uint16_t)(int16_t)std::lround(v * 32767.0f));
    }
    std::fwrite(buf.data(), 1, buf.size(), m_file);
    m_frames += (uint64_t)frames;
    WriteHeader();
    std::fflush(m_file);
}

void WavCapture::Close()
{
    if (!m_file)
        return;
    WriteHeader();
    std::fclose(m_file);
    m_file = nullptr;
}

} }
