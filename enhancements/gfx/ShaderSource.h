// Source of the fixed-function-equivalent shaders. One body (the GL 1.x vertex and fragment stage math)
// written in the common subset of MSL and HLSL behind a few macros, with a thin entry-point wrapper per
// language:
//   - HlslSource() is the shipped source: SDL_shadercross compiles it offline (target pmr_enh_ffgl_shaders,
//     gfx/sdlgpu/make_shaders.cpp) with DXC into SPIR-V (Vulkan) and DXIL (Direct3D 12) and translates that
//     SPIR-V into MSL (Metal) with SPIRV-Cross; the three are embedded from gfx/ShaderBlobs.inc
//     (EmbeddedShaders), so every backend runs code from one compiler;
//   - MslSource() is the hand-written MSL entry points over the same body: the cross-check of the generated
//     MSL in pmr_enh_ffgl_gpu_tests, and Metal's fallback when the blobs are stale.
// See gfx/README.md "Shaders per backend".
// Entry points: ff_vs (vertex), ff_fs (fragment), ff_fs_exact (fragment that writes 24-bit-quantised depth
// with GL's polygon offset formula; for float depth targets).
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace pmr::gfx {

std::string MslSource();
std::string HlslSource();

// FNV-1a 64 of a shader text (ties the embedded byte code to the source it was compiled from).
uint64_t ShaderSourceHash(const std::string& src);

struct ShaderCode {
    const uint8_t* code;
    size_t size;   // bytes passed to SDL_CreateGPUShader (MSL: the text without its terminating NUL)
    const char* entry;
};
struct ShaderSet {
    ShaderCode vs, fs, fsExact;
};
using SpirvShaders = ShaderSet;

enum class ShaderFormat { Spirv, Dxil, Msl };

// HlslSource() compiled by SDL_shadercross (gfx/ShaderBlobs.inc), or nullptr when that byte code was compiled
// from a different HlslSource() (run the pmr_enh_ffgl_shaders target; pmr_enh_ffgl_tests fails until then).
const ShaderSet* EmbeddedShaders(ShaderFormat f);
bool EmbeddedShadersMatchSource();
inline const ShaderSet* EmbeddedSpirv() { return EmbeddedShaders(ShaderFormat::Spirv); }
inline bool EmbeddedSpirvMatchesSource() { return EmbeddedShadersMatchSource(); }

}  // namespace pmr::gfx
