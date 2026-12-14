#include "audio/Pcm.h"

#include <cstring>

namespace pmr { namespace enh { namespace audio {

namespace {

uint32_t Le16(const uint8_t* p) { return (uint32_t)p[0] | ((uint32_t)p[1] << 8); }
uint32_t Le32(const uint8_t* p) { return Le16(p) | (Le16(p + 2) << 16); }

} // namespace

void DecodeRawPcm(const uint8_t* data, size_t bytes, int bits, bool isSigned, int channels, std::vector<float>* pcm)
{
    pcm->clear();
    if (channels < 1)
        channels = 1;
    size_t bps = bits == 8 ? 1 : 2;
    size_t frames = bytes / (bps * (size_t)channels);
    pcm->resize(frames * (size_t)channels);
    float* o = pcm->data();
    size_t n = frames * (size_t)channels;
    if (bps == 1) {
        for (size_t i = 0; i < n; i++) {
            int v = isSigned ? (int)(int8_t)data[i] : (int)data[i] - 128;
            o[i] = (float)v / 128.0f;
        }
    } else {
        for (size_t i = 0; i < n; i++) {
            int v = (int)Le16(data + 2 * i);
            if (isSigned)
                v = (int)(int16_t)(uint16_t)v;
            else
                v -= 32768;
            o[i] = (float)v / 32768.0f;
        }
    }
}

bool DecodeWav(const uint8_t* data, size_t size, std::vector<float>* pcm, WavInfo* info)
{
    if (size < 12 || std::memcmp(data, "RIFF", 4) != 0 || std::memcmp(data + 8, "WAVE", 4) != 0)
        return false;
    int format = 0, channels = 0, bits = 0;
    uint32_t rate = 0;
    const uint8_t* body = nullptr;
    size_t bodySize = 0;
    WavInfo wi;
    size_t pos = 12;
    while (pos + 8 <= size) {
        const uint8_t* id = data + pos;
        size_t len = Le32(data + pos + 4);
        size_t start = pos + 8;
        size_t avail = size - start;
        if (len > avail)
            len = avail;   // truncated last chunk: take what is there
        if (std::memcmp(id, "fmt ", 4) == 0 && len >= 16) {
            format = (int)Le16(data + start);
            channels = (int)Le16(data + start + 2);
            rate = Le32(data + start + 4);
            bits = (int)Le16(data + start + 14);
            if (format == 0xFFFE && len >= 26)
                format = (int)Le16(data + start + 24);   // WAVE_FORMAT_EXTENSIBLE: sub-format GUID
        } else if (std::memcmp(id, "data", 4) == 0) {
            body = data + start;
            bodySize = len;
        } else if (std::memcmp(id, "smpl", 4) == 0 && len >= 36 + 24 && Le32(data + start + 28) > 0) {
            wi.loopStart = Le32(data + start + 36 + 8);
            wi.loopEnd = Le32(data + start + 36 + 12) + 1;   // inclusive end in the file
        }
        pos = start + len + (len & 1);
    }
    if (!body || channels < 1 || channels > 2 || rate == 0)
        return false;
    pcm->clear();
    if (format == 1 && (bits == 8 || bits == 16)) {
        DecodeRawPcm(body, bodySize, bits, bits == 16, channels, pcm);
    } else if (format == 1 && (bits == 24 || bits == 32)) {
        size_t bps = (size_t)bits / 8;
        size_t n = bodySize / bps / (size_t)channels * (size_t)channels;
        pcm->resize(n);
        for (size_t i = 0; i < n; i++) {
            const uint8_t* s = body + i * bps;
            int32_t v = bits == 24 ? (int32_t)(((uint32_t)s[0] << 8) | ((uint32_t)s[1] << 16) | ((uint32_t)s[2] << 24))
                                   : (int32_t)Le32(s);
            (*pcm)[i] = (float)((double)v / 2147483648.0);
        }
    } else if (format == 3 && bits == 32) {
        size_t n = bodySize / 4 / (size_t)channels * (size_t)channels;
        pcm->resize(n);
        for (size_t i = 0; i < n; i++) {
            uint32_t u = Le32(body + i * 4);
            float f;
            std::memcpy(&f, &u, 4);
            (*pcm)[i] = f;
        }
    } else {
        return false;   // ADPCM / compressed WAV: not used by the game
    }
    wi.channels = channels;
    wi.rate = (int)rate;
    *info = wi;
    return true;
}

} } }
