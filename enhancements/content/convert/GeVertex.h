// PSP GE vertex decoding for the PSP -> PC model conversion (content/FORMATS.md, "Models").
//
// The PSP draws a mesh batch with sceGuDrawArray(prim, vtype, count, 0, vertices)
// (Gfx::ShaderManager_PSP::RenderGeometry 0x000E85D4): interleaved vertices whose layout is the
// GE vertex type word. Component order in a vertex: weights, texture coordinates, colour, normal,
// position; each component aligned to its own element size, the vertex to the largest one.
// Quantised values are fractions (8-bit / 128, 16-bit / 32768), positions and texture
// coordinates scaled by the mesh's dequantisation floats (PSP mesh M+0x4C / M+0x58).
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace pmr { namespace enh { namespace content {

// GE vertex type bits (sceGuDrawArray `vtype`).
enum GeVtype : uint32_t
{
    kGeTexShift = 0,      // 0 none, 1 8-bit, 2 16-bit, 3 float (2 components, unsigned)
    kGeColorShift = 2,    // 0 none, 4 BGR5650, 5 ABGR5551, 6 ABGR4444, 7 ABGR8888
    kGeNormalShift = 5,   // 0 none, 1 8-bit, 2 16-bit, 3 float (signed)
    kGePosShift = 7,      // 1 8-bit, 2 16-bit, 3 float (signed)
    kGeWeightShift = 9,   // 0 none, 1 8-bit, 2 16-bit, 3 float (unsigned)
    kGeIndexShift = 11,   // 0 none, 1 8-bit, 2 16-bit (not used by the game's meshes)
    kGeWeightCountShift = 14,  // weights - 1 (3 bits)
    kGeMorphCountShift = 18,   // morph targets - 1 (3 bits)
    kGeThrough = 1u << 23,
};

struct GeLayout
{
    uint32_t vtype = 0;
    int tex = 0, color = 0, normal = 0, pos = 0, weight = 0, index = 0;
    int weights = 0;                 // number of weights (0 without)
    uint32_t offWeight = 0, offTex = 0, offColor = 0, offNormal = 0, offPos = 0;
    uint32_t size = 0;               // vertex stride in bytes
    bool valid = false;              // false: indices, morphing or through mode (not supported)
};

GeLayout GeVertexLayout(uint32_t vtype);

struct GeScale
{
    float pos[3] = { 1, 1, 1 };      // quantised positions: fraction of these (see sourceExact)
    float uv[2] = { 1, 1 };          // texture coordinates (after the 8 / 16-bit fraction)
    // Positions: true reconstructs the source value the game's tool quantised (it truncated
    // x / scale * 32767 (8-bit: 127), so (q +- 0.5) / 32767 * scale is within half a step); false
    // gives what the GE draws (q / 32768 * scale, up to two steps off the source).
    bool sourceExact = true;
};

struct GeVertex
{
    float pos[3] = { 0, 0, 0 };
    float normal[3] = { 0, 0, 0 };
    float uv[2] = { 0, 0 };
    uint8_t rgba[4] = { 255, 255, 255, 255 };
    float weight[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };
    const uint8_t* raw = nullptr;    // the encoded vertex (for degenerate detection)
};

// Decodes `count` vertices at `p` (`avail` bytes). False if they do not fit or the type is not
// supported.
bool DecodeGeVertices(const uint8_t* p, size_t avail, const GeLayout& lay, uint32_t count, const GeScale& scale,
                      std::vector<GeVertex>& out);

// True if two vertices of the layout have the same encoded position.
bool GeSamePosition(const GeLayout& lay, const GeVertex& a, const GeVertex& b);

// Primitive -> triangle list: `prim` 3 (triangles) or 4 (triangle strip; odd triangles swap
// their first two vertices, as the GE does). Degenerate strip triangles (two vertices with the
// same encoded position: the joins between strips) are dropped. Appends vertex indices
// (relative to `first`) to `tris`. Other primitives give false.
bool GeTriangulate(int prim, const std::vector<GeVertex>& v, size_t first, size_t count, const GeLayout& lay,
                   std::vector<uint32_t>& tris);

} } }
