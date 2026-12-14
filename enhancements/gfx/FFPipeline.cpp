#include "gfx/FFPipeline.h"

#include <cmath>
#include <cstring>

namespace pmr::gfx {

namespace {

uint8_t StencilCode(gl::Enum op)
{
    switch (op) {
    case gl::ZERO: return SOP_ZERO;
    case gl::REPLACE_OP: return SOP_REPLACE;
    case gl::INCR: return SOP_INCR_CLAMP;
    case gl::DECR: return SOP_DECR_CLAMP;
    case gl::INVERT: return SOP_INVERT;
    default: return SOP_KEEP;
    }
}

uint8_t BlendCodeOf(gl::Enum f)
{
    switch (f) {
    case gl::ZERO: return BF_ZERO;
    case gl::ONE: return BF_ONE;
    case gl::SRC_COLOR: return BF_SRC_COLOR;
    case gl::ONE_MINUS_SRC_COLOR: return BF_ONE_MINUS_SRC_COLOR;
    case gl::DST_COLOR: return BF_DST_COLOR;
    case gl::ONE_MINUS_DST_COLOR: return BF_ONE_MINUS_DST_COLOR;
    case gl::SRC_ALPHA: return BF_SRC_ALPHA;
    case gl::ONE_MINUS_SRC_ALPHA: return BF_ONE_MINUS_SRC_ALPHA;
    case gl::DST_ALPHA: return BF_DST_ALPHA;
    case gl::ONE_MINUS_DST_ALPHA: return BF_ONE_MINUS_DST_ALPHA;
    case gl::SRC_ALPHA_SATURATE: return BF_SRC_ALPHA_SATURATE;
    default: return BF_ONE;
    }
}

float FuncCode(gl::Enum f)
{
    // GL_NEVER .. GL_ALWAYS -> 1 .. 8, ALWAYS mapped to 0 (no test)
    if (f < gl::NEVER || f >= gl::ALWAYS)
        return 0.0f;
    return (float)(f - gl::NEVER + 1);
}

void Copy4(float* d, const Vec4& v) { d[0] = v.x; d[1] = v.y; d[2] = v.z; d[3] = v.w; }

float TexGenCode(gl::Enum m)
{
    switch (m) {
    case gl::OBJECT_LINEAR: return 1;
    case gl::EYE_LINEAR: return 2;
    case gl::SPHERE_MAP: return 3;
    default: return 0;
    }
}

}  // namespace

bool PipelineKey::operator==(const PipelineKey& o) const { return std::memcmp(this, &o, sizeof(*this)) == 0; }

size_t PipelineKey::Hash() const
{
    uint64_t h = 0xcbf29ce484222325ull;
    const unsigned char* p = (const unsigned char*)this;
    for (size_t i = 0; i < sizeof(*this); i++)
        h = (h ^ p[i]) * 0x100000001b3ull;
    return (size_t)h;
}

PipelineKey MakePipelineKey(const FFState& s, const PipelineOptions& o)
{
    PipelineKey k;   // value-initialised: padding bytes are zero, so memcmp / hash are stable
    std::memset(static_cast<void*>(&k), 0, sizeof(k));
    k.prim = s.prim == Prim::Points ? 0 : s.prim == Prim::Lines ? 1 : 2;
    k.fillLine = (s.prim == Prim::Triangles && s.polygonMode == gl::LINE) ? 1 : 0;
    k.frontCCW = s.frontFace == gl::CCW ? 1 : 0;
    if (s.prim == Prim::Triangles && s.cullFace)
        k.cull = s.cullFaceMode == gl::FRONT ? 1 : s.cullFaceMode == gl::BACK ? 2 : 3;
    if (!s.cullFace)
        k.frontCCW = 1;   // irrelevant without culling: one pipeline
    if (s.depthTest) {
        k.depthTest = 1;
        k.depthWrite = s.depthMask ? 1 : 0;
        k.depthFunc = (uint8_t)(s.depthFunc - gl::NEVER);
    }
    if (s.stencilTest) {
        k.stencilTest = 1;
        k.stencilFunc = (uint8_t)(s.stencilFunc - gl::NEVER);
        k.stencilFail = StencilCode(s.stencilFail);
        k.stencilZFail = StencilCode(s.stencilZFail);
        k.stencilZPass = StencilCode(s.stencilZPass);
        k.stencilReadMask = (uint8_t)(s.stencilValueMask & 0xFF);
        k.stencilWriteMask = (uint8_t)(s.stencilWriteMask & 0xFF);
    }
    if (s.blend) {
        k.blend = 1;
        k.blendSrc = BlendCodeOf(s.blendSrc);
        k.blendDst = BlendCodeOf(s.blendDst);
    }
    k.colorMask = (uint8_t)((s.colorMask[0] ? 1 : 0) | (s.colorMask[1] ? 2 : 0) | (s.colorMask[2] ? 4 : 0) |
                            (s.colorMask[3] ? 8 : 0));
    k.exactDepth = o.exactDepth ? 1 : 0;
    k.sampleCount = o.sampleCount ? o.sampleCount : 1;
    if (s.polygonOffset && s.depthTest && !o.exactDepth && (s.offsetFactor != 0 || s.offsetUnits != 0)) {
        k.depthBias = 1;
        k.biasConstant = s.offsetUnits;
        k.biasSlope = s.offsetFactor;
    }
    return k;
}

void MakeUniforms(const FFState& s, const PipelineOptions& o, VSUniforms* vs, FSUniforms* fs)
{
    std::memset(vs, 0, sizeof(*vs));
    std::memset(fs, 0, sizeof(*fs));
    std::memcpy(vs->mv, s.modelview, 64);
    std::memcpy(vs->proj, s.projection, 64);
    std::memcpy(vs->texm, s.texture, 64);
    std::memcpy(vs->mvpRows, s.mvpRows, 64);
    for (int c = 0; c < 3; c++)
        for (int r = 0; r < 3; r++)
            vs->nm[c * 4 + r] = s.normalMatrix[c * 3 + r];

    vs->mode[0] = s.lighting ? 1.0f : 0.0f;
    if (s.colorMaterial) {
        switch (s.colorMaterialMode) {
        case gl::AMBIENT: vs->mode[1] = 1; break;
        case gl::DIFFUSE: vs->mode[1] = 2; break;
        case gl::AMBIENT_AND_DIFFUSE: vs->mode[1] = 3; break;
        case gl::SPECULAR: vs->mode[1] = 4; break;
        case gl::EMISSION: vs->mode[1] = 5; break;
        default: break;
        }
    }
    vs->mode[2] = s.normalize ? 1.0f : 0.0f;
    vs->mode[3] = s.localViewer ? 1.0f : 0.0f;
    vs->mode2[0] = TexGenCode(s.texGenModeS);
    vs->mode2[1] = TexGenCode(s.texGenModeT);
    vs->mode2[2] = (float)(s.vertexProgram > 0 ? s.vertexProgram : 0);
    Copy4(vs->matAmbient, s.material.ambient);
    Copy4(vs->matDiffuse, s.material.diffuse);
    Copy4(vs->matSpecular, s.material.specular);
    Copy4(vs->matEmission, s.material.emission);
    vs->matShininess[0] = s.material.shininess;
    Copy4(vs->lightModelAmbient, s.lightModelAmbient);
    Copy4(vs->planeS, s.texGenPlaneS);
    Copy4(vs->planeT, s.texGenPlaneT);
    Copy4(vs->vp30, s.programParam30);
    Copy4(vs->vp31, s.programParam31);
    for (int i = 0; i < 8; i++) {
        const LightState& L = s.lights[i];
        VSLight& d = vs->lights[i];
        Copy4(d.ambient, L.ambient);
        Copy4(d.diffuse, L.diffuse);
        Copy4(d.specular, L.specular);
        Copy4(d.position, L.position);
        d.spot[0] = L.spotDirection.x; d.spot[1] = L.spotDirection.y; d.spot[2] = L.spotDirection.z;
        d.spot[3] = L.spotExponent;
        d.atten[0] = L.k0; d.atten[1] = L.k1; d.atten[2] = L.k2;
        d.atten[3] = L.spotCutoff == 180.0f ? -2.0f : std::cos(L.spotCutoff * 3.14159265358979323846f / 180.0f);
        d.misc[0] = L.enabled ? 1.0f : 0.0f;
    }

    const bool texturing = s.texturing && s.tex;
    fs->tex[1] = texturing ? 1.0f : 0.0f;
    fs->tex[2] = (texturing && s.tex->baseFormat == gl::RGBA) ? 1.0f : 0.0f;
    switch (s.texEnvMode) {
    case gl::REPLACE: fs->tex[0] = 1; break;
    case gl::DECAL: fs->tex[0] = 2; break;
    case gl::BLEND: fs->tex[0] = 3; break;
    default: fs->tex[0] = 0; break;
    }
    Copy4(fs->texEnvColor, s.texEnvColor);
    if (s.fog) {
        fs->fog[0] = s.fogMode == gl::LINEAR ? 1.0f : s.fogMode == gl::EXP ? 2.0f : 3.0f;
        fs->fog[1] = s.fogDensity;
        fs->fog[2] = s.fogStart;
        fs->fog[3] = s.fogEnd;
    }
    Copy4(fs->fogColor, s.fogColor);
    if (s.alphaTest) {
        fs->alpha[0] = FuncCode(s.alphaFunc);
        fs->alpha[1] = s.alphaRef;
    }
    if (o.exactDepth && s.polygonOffset) {
        fs->depth[0] = 1.0f;
        fs->depth[1] = s.offsetFactor;
        fs->depth[2] = s.offsetUnits * (1.0f / 16777216.0f);
    }
}

}  // namespace pmr::gfx
