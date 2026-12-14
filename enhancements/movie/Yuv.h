// Y'CbCr 4:2:0 -> RGBA8 (BT.601, full or limited range), for outputs that cannot take a YUV
// texture (the game's GL 1.x path draws an RGBA texture). The SDL3 output lets SDL convert.
#pragma once

#include <cstdint>

namespace pmr { namespace enh { namespace movie {

struct VideoFrame;

// Writes f.width x f.height RGBA pixels (alpha 255) to `rgba`, `stride` bytes per row.
void YuvToRgba(const VideoFrame& f, uint8_t* rgba, int stride);

// One pixel (the same arithmetic), for tests.
void YuvPixelToRgb(int y, int cb, int cr, bool fullRange, uint8_t rgb[3]);

} } }
