// Reference software implementation of the OpenGL 1.x pipeline math for the state the game uses: the
// oracle the SDL_GPU backend is compared with (tests/test_gfx.cpp). Written from the GL 1.x
// specification (chapters 2.10-2.13 transform / lighting / clipping, 3.x rasterisation, texturing,
// fog, 4.1 per-fragment operations), not from the shaders, so a shader bug shows up as a difference.
//
// Conventions: framebuffer row 0 is the bottom row (GL window coordinates); colour RGBA8, depth 24-bit
// unsigned, stencil 8-bit. Pixel centres at (x + 0.5, y + 0.5).
// Decisions the specification leaves to the implementation (documented in gfx/README.md):
//   - colours and texture coordinates interpolate perspective-correctly; fog distance c = |z_eye| per
//     vertex, fog factor per fragment;
//   - polygon offset r = 2^-24 (24-bit depth);
//   - GL_CLAMP samples like GL_CLAMP_TO_EDGE (what NVIDIA drivers did; the game's art expects it);
//   - edge ownership: top-left rule in the image as displayed (y down), i.e. GL's top edge is the edge
//     with the larger window y.
#pragma once

#include <cstdint>
#include <vector>

#include "gfx/FFState.h"

namespace pmr::gfx {

class RefRaster : public IBackend {
public:
    RefRaster(int width, int height);

    void Clear(const ClearOp& op) override;
    void Draw(const FFState& s, const Vertex* v, uint32_t count) override;

    int Width() const { return w_; }
    int Height() const { return h_; }
    // RGBA8, top row first (the layout a GPU readback has), for comparisons.
    std::vector<uint8_t> ColorTopDown() const;
    const uint8_t* Pixel(int x, int yFromBottom) const { return &color_[((size_t)yFromBottom * w_ + x) * 4]; }
    uint32_t Depth(int x, int yFromBottom) const { return depth_[(size_t)yFromBottom * w_ + x]; }
    uint8_t Stencil(int x, int yFromBottom) const { return stencil_[(size_t)yFromBottom * w_ + x]; }

    // Per-vertex results (public for unit tests of the vertex stage).
    struct PV {
        float clip[4];
        float color[4];
        float tex[4];
        float fogc;
    };
    static PV ProcessVertex(const FFState& s, const Vertex& v);

private:
    struct WV {   // window-space vertex
        float x, y, z, invW;
        float color[4];
        float tex[4];
        float fogc;
    };
    void DrawTriangle(const FFState& s, const PV& a, const PV& b, const PV& c);
    void RasterTriangle(const FFState& s, const WV* v);
    void DrawLine(const FFState& s, const PV& a, const PV& b);
    void RasterLine(const FFState& s, const WV& a, const WV& b);
    void Fragment(const FFState& s, int x, int y, float z, const float color[4], const float tex[4], float fogc,
                  float lambda);
    WV ToWindow(const FFState& s, const PV& p) const;

    int w_, h_;
    std::vector<uint8_t> color_;
    std::vector<uint32_t> depth_;
    std::vector<uint8_t> stencil_;
};

// GL 1.x texture lookup (filters, mipmap selection, wrap) on a complete texture; result RGBA in [0, 1].
void RefSampleTexture(const TextureObject& t, float s, float tt, float lambda, float out[4]);

}  // namespace pmr::gfx
