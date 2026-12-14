#include "content/Sound.h"

#include <algorithm>
#include <cmath>

namespace pmr { namespace enh { namespace content {

std::vector<SoundDesc> ReadSounds(const PackFile& pack, const PackFile::Entry& e)
{
    std::vector<SoundDesc> out;
    uint32_t n = e.H(kH_SoundCount), off = e.H(kH_SoundDescs);
    if (e.soundData.empty() || (uint64_t)off + (uint64_t)n * 0x20 > e.soundData.size())
        return out;
    bool big = pack.bigEndian;
    for (uint32_t i = 0; i < n; i++) {
        const uint8_t* p = e.soundData.data() + off + 0x20 * i;
        SoundDesc d;
        d.data = Rd32(p, big);
        d.size = Rd32(p + 4, big);
        d.loop = Rd32(p + 8, big);
        d.rate = Rd32(p + 12, big);
        d.w10 = Rd32(p + 16, big);
        d.volume = Rd16(p + 20, big);
        d.flags = Rd16(p + 22, big);
        d.w18 = Rd32(p + 24, big);
        d.w1c = Rd32(p + 28, big);
        out.push_back(d);
    }
    return out;
}

void WriteSound(const PackFile& pack, PackFile::Entry& e, size_t index, const SoundDesc& d)
{
    uint32_t n = e.H(kH_SoundCount), off = e.H(kH_SoundDescs);
    if (index >= n || (uint64_t)off + (uint64_t)n * 0x20 > e.soundData.size())
        return;
    bool big = pack.bigEndian;
    uint8_t* p = e.soundData.data() + off + 0x20 * index;
    Put32(p, d.data, big);
    Put32(p + 4, d.size, big);
    Put32(p + 8, d.loop, big);
    Put32(p + 12, d.rate, big);
    Put32(p + 16, d.w10, big);
    if (big) {
        p[20] = (uint8_t)(d.volume >> 8); p[21] = (uint8_t)d.volume;
        p[22] = (uint8_t)(d.flags >> 8); p[23] = (uint8_t)d.flags;
    } else {
        p[20] = (uint8_t)d.volume; p[21] = (uint8_t)(d.volume >> 8);
        p[22] = (uint8_t)d.flags; p[23] = (uint8_t)(d.flags >> 8);
    }
    Put32(p + 24, d.w18, big);
    Put32(p + 28, d.w1c, big);
}

std::vector<int16_t> DecodePsAdpcm(const uint8_t* p, size_t size)
{
    static const int f0[5] = { 0, 60, 115, 98, 122 };
    static const int f1[5] = { 0, 0, -52, -55, -60 };
    std::vector<int16_t> out;
    out.reserve(size / 16 * 28);
    int s1 = 0, s2 = 0;
    for (size_t o = 0; o + 16 <= size; o += 16) {
        int pred = (p[o] >> 4) & 0x0F, shift = p[o] & 0x0F;
        int flags = p[o + 1];
        if (pred > 4)
            pred = 0;
        if (shift > 12)
            shift = 9;
        for (int i = 0; i < 28; i++) {
            int nib = (p[o + 2 + i / 2] >> ((i & 1) * 4)) & 0x0F;
            int v = (int16_t)(nib << 12) >> shift;
            v += (s1 * f0[pred] + s2 * f1[pred] + 32) >> 6;
            v = std::max(-32768, std::min(32767, v));
            s2 = s1;
            s1 = v;
            out.push_back((int16_t)v);
        }
        if (flags & 1)
            break;
    }
    return out;
}

std::vector<int16_t> ReadPcm16(const uint8_t* p, size_t size, bool bigEndian)
{
    std::vector<int16_t> out(size / 2);
    for (size_t i = 0; i < out.size(); i++)
        out[i] = (int16_t)(bigEndian ? Be16(p + 2 * i) : Le16(p + 2 * i));
    return out;
}

double Correlation(const std::vector<int16_t>& a, const std::vector<int16_t>& b, int maxLag)
{
    double best = 0;
    for (int lag = -maxLag; lag <= maxLag; lag++) {
        double sab = 0, saa = 0, sbb = 0;
        for (size_t i = 0; i < a.size(); i++) {
            long j = (long)i + lag;
            if (j < 0 || j >= (long)b.size())
                continue;
            sab += (double)a[i] * b[(size_t)j];
            saa += (double)a[i] * a[i];
            sbb += (double)b[(size_t)j] * b[(size_t)j];
        }
        if (saa > 0 && sbb > 0)
            best = std::max(best, sab / std::sqrt(saa * sbb));
    }
    return best;
}

} } }
