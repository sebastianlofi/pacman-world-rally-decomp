// FFState -> (pipeline key, uniform blocks) for the GPU backend. Pure logic (no SDL), unit-tested.
//
// Split of the GL state:
//   - fixed-function hardware state that modern APIs bake into a pipeline object (topology, fill, cull,
//     depth / stencil / blend, colour mask, depth bias, sample count) -> PipelineKey, cached;
//   - everything the fixed-function vertex and fragment stages compute (transforms, lighting, texgen,
//     texture environment, fog, alpha test) -> uniform blocks read by one vertex shader and one fragment
//     shader that implement those stages for every state ("uber-shader"). One vertex shader for every draw
//     is also what keeps multi-pass rendering (LEQUAL re-draws of the same geometry) depth-invariant.
#pragma once

#include <cstddef>
#include <cstdint>

#include "gfx/FFState.h"

namespace pmr::gfx {

struct PipelineOptions {
    // Emulate a 24-bit depth buffer on a float depth target: the fragment shader applies the polygon offset
    // with GL's formula and quantises depth to 2^24 - 1 steps (same ties as D24). On when the device has no
    // D24S8 (Apple GPUs, AMD on Vulkan); hardware depth bias otherwise.
    bool exactDepth = false;
    uint8_t sampleCount = 1;   // 1 = no MSAA (original); 2 / 4 / 8 opt-in
};

struct PipelineKey {
    uint8_t prim = 2;           // 0 points, 1 lines, 2 triangles
    uint8_t fillLine = 0;       // glPolygonMode(GL_LINE)
    uint8_t cull = 0;           // 0 none, 1 front, 2 back, 3 front and back (draw nothing)
    uint8_t frontCCW = 1;
    uint8_t depthTest = 0, depthWrite = 0, depthFunc = 0;   // depthFunc = GL func - GL_NEVER
    uint8_t stencilTest = 0, stencilFunc = 0;
    uint8_t stencilFail = 0, stencilZFail = 0, stencilZPass = 0;   // StencilOpCode
    uint8_t stencilReadMask = 0, stencilWriteMask = 0;
    uint8_t blend = 0, blendSrc = 0, blendDst = 0;   // BlendCode
    uint8_t colorMask = 0xF;    // bit 0 R .. bit 3 A
    uint8_t depthBias = 0;      // hardware bias (not in exactDepth mode)
    uint8_t exactDepth = 0;
    uint8_t sampleCount = 1;
    uint8_t pad = 0;
    float biasConstant = 0, biasSlope = 0;

    bool operator==(const PipelineKey& o) const;
    size_t Hash() const;
};

enum StencilOpCode : uint8_t { SOP_KEEP, SOP_ZERO, SOP_REPLACE, SOP_INCR_CLAMP, SOP_DECR_CLAMP, SOP_INVERT };
enum BlendCode : uint8_t {
    BF_ZERO, BF_ONE, BF_SRC_COLOR, BF_ONE_MINUS_SRC_COLOR, BF_DST_COLOR, BF_ONE_MINUS_DST_COLOR, BF_SRC_ALPHA,
    BF_ONE_MINUS_SRC_ALPHA, BF_DST_ALPHA, BF_ONE_MINUS_DST_ALPHA, BF_SRC_ALPHA_SATURATE
};

PipelineKey MakePipelineKey(const FFState& s, const PipelineOptions& o);

// Uniform blocks. Only float4 / float4x4 members, so the C++ layout equals the MSL, HLSL (cbuffer,
// column_major) and SPIR-V (std140) layouts. Matrices are GL column-major as stored.
struct alignas(16) VSLight {
    float ambient[4], diffuse[4], specular[4];
    float position[4];      // eye space
    float spot[4];          // xyz direction (eye space), w exponent
    float atten[4];         // k0, k1, k2, cos(cutoff) (-2 when cutoff = 180: no spot)
    float misc[4];          // x enabled
};

struct alignas(16) VSUniforms {
    float mv[16];
    float proj[16];
    float texm[16];
    float mvpRows[16];      // rows of P * MV (NV program c[4..7])
    float nm[12];           // normal matrix columns (xyz)
    float mode[4];          // x lighting, y colour material (0 off, 1 ambient, 2 diffuse, 3 ambient+diffuse,
                            // 4 specular, 5 emission), z normalize, w local viewer
    float mode2[4];         // x texgen S, y texgen T (0 off, 1 object linear, 2 eye linear, 3 sphere map),
                            // z vertex program (0 fixed function, 1 shadow extrusion)
    float matAmbient[4], matDiffuse[4], matSpecular[4], matEmission[4];
    float matShininess[4];
    float lightModelAmbient[4];
    float planeS[4], planeT[4];
    float vp30[4], vp31[4];
    VSLight lights[8];
};

struct alignas(16) FSUniforms {
    float tex[4];           // x env mode (0 modulate, 1 replace, 2 decal, 3 blend), y texturing, z base RGBA
    float texEnvColor[4];
    float fog[4];           // x mode (0 off, 1 linear, 2 exp, 3 exp2), y density, z start, w end
    float fogColor[4];
    float alpha[4];         // x func (0 always / test off, 1 never, 2 less, 3 equal, 4 lequal, 5 greater,
                            // 6 notequal, 7 gequal), y reference
    float depth[4];         // exactDepth: x polygon offset on, y factor, z units * 2^-24
};

static_assert(sizeof(VSLight) == 112, "VSLight layout");
static_assert(sizeof(VSUniforms) == 256 + 48 + 16 * 12 + 8 * 112, "VSUniforms layout");
static_assert(sizeof(FSUniforms) == 96, "FSUniforms layout");

void MakeUniforms(const FFState& s, const PipelineOptions& o, VSUniforms* vs, FSUniforms* fs);

}  // namespace pmr::gfx
