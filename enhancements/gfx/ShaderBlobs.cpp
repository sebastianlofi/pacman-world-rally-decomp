// The embedded shader byte code: gfx/ShaderBlobs.inc, written by the pmr_enh_ffgl_shaders target
// (SDL_shadercross; gfx/sdlgpu/make_shaders.cpp). Kept apart from ShaderSource.cpp so the generator, which
// needs HlslSource(), builds even while the .inc is missing or out of date.
#include "gfx/ShaderSource.h"

namespace pmr::gfx {

namespace {
#include "gfx/ShaderBlobs.inc"

ShaderCode Code(const uint8_t* p, size_t n, const char* entry) { return {p, n, entry}; }
}  // namespace

bool EmbeddedShadersMatchSource() { return kShaderBlobsSourceHash == ShaderSourceHash(HlslSource()); }

const ShaderSet* EmbeddedShaders(ShaderFormat f)
{
    static const bool ok = EmbeddedShadersMatchSource();
    static const ShaderSet sets[3] = {
        {Code(kBlobSpirvVs, sizeof(kBlobSpirvVs), kBlobSpirvEntries[0]),
         Code(kBlobSpirvFs, sizeof(kBlobSpirvFs), kBlobSpirvEntries[1]),
         Code(kBlobSpirvFsExact, sizeof(kBlobSpirvFsExact), kBlobSpirvEntries[2])},
        {Code(kBlobDxilVs, sizeof(kBlobDxilVs), kBlobDxilEntries[0]),
         Code(kBlobDxilFs, sizeof(kBlobDxilFs), kBlobDxilEntries[1]),
         Code(kBlobDxilFsExact, sizeof(kBlobDxilFsExact), kBlobDxilEntries[2])},
        // The MSL arrays end in a NUL that is not part of the source size.
        {Code(kBlobMslVs, sizeof(kBlobMslVs) - 1, kBlobMslEntries[0]),
         Code(kBlobMslFs, sizeof(kBlobMslFs) - 1, kBlobMslEntries[1]),
         Code(kBlobMslFsExact, sizeof(kBlobMslFsExact) - 1, kBlobMslEntries[2])},
    };
    return ok ? &sets[(int)f] : nullptr;
}

}  // namespace pmr::gfx
