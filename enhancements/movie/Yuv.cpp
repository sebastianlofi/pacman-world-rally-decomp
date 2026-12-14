#include "movie/Yuv.h"

#include "movie/MoviePlayer.h"

namespace pmr { namespace enh { namespace movie {

namespace {

inline uint8_t Clamp8(int v) { return (uint8_t)(v < 0 ? 0 : v > 255 ? 255 : v); }

// BT.601 in 16.16 fixed point: R = Y + 1.402 Cr, G = Y - 0.344136 Cb - 0.714136 Cr, B = Y + 1.772 Cb
// (full range); limited range scales Y by 255/219 and Cb / Cr by 255/224 first.
struct Coeffs
{
    int ys, yo, rv, gu, gv, bu;
};
const Coeffs kFull = { 65536, 0, 91881, 22554, 46802, 116130 };
const Coeffs kLimited = { 76309, 16, 104597, 25675, 53279, 132201 };

inline void Convert(const Coeffs& k, int y, int cb, int cr, uint8_t* out)
{
    int yy = (y - k.yo) * k.ys + 32768;
    int u = cb - 128, v = cr - 128;
    out[0] = Clamp8((yy + k.rv * v) >> 16);
    out[1] = Clamp8((yy - k.gu * u - k.gv * v) >> 16);
    out[2] = Clamp8((yy + k.bu * u) >> 16);
}

} // namespace

void YuvPixelToRgb(int y, int cb, int cr, bool fullRange, uint8_t rgb[3])
{
    Convert(fullRange ? kFull : kLimited, y, cb, cr, rgb);
}

void YuvToRgba(const VideoFrame& f, uint8_t* rgba, int stride)
{
    const Coeffs& k = f.fullRange ? kFull : kLimited;
    for (int row = 0; row < f.height; row++) {
        const uint8_t* y = f.y + (size_t)row * f.strideY;
        const uint8_t* u = f.u + (size_t)(row / 2) * f.strideU;
        const uint8_t* v = f.v + (size_t)(row / 2) * f.strideV;
        uint8_t* o = rgba + (size_t)row * stride;
        for (int x = 0; x < f.width; x++, o += 4) {
            Convert(k, y[x], u[x / 2], v[x / 2], o);
            o[3] = 255;
        }
    }
}

} } }
