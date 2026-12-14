#include "gfx/GlContext.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace pmr::gfx {

namespace {

constexpr gl::Enum kOutside = 0xFFFF;

// Texture generations are unique across contexts, so a backend's cache keyed by (name, generation) never
// mistakes a texture of an earlier context for the current one.
uint64_t g_generation = 0;
uint64_t NextGeneration() { return ++g_generation; }
constexpr size_t kStackDepth[3] = {32, 8, 8};   // GL minimums are 32 / 2 / 2; NV drivers had more
constexpr size_t kAttribStackDepth = 16;          // GL's minimum

int StackIndex(gl::Enum mode)
{
    switch (mode) {
    case gl::MODELVIEW: return 0;
    case gl::PROJECTION: return 1;
    case gl::TEXTURE: return 2;
    default: return -1;
    }
}

Vec4 V4(const float* p) { return Vec4{p[0], p[1], p[2], p[3]}; }

uint8_t FloatToUb(float f)
{
    // GL's float -> unsigned byte colour conversion: clamp, scale by 255, round to nearest.
    f = std::min(1.0f, std::max(0.0f, f));
    return (uint8_t)std::lround(f * 255.0f);
}

float ReadComponent(const uint8_t* p, gl::Enum type, int i, bool normalizeInts)
{
    switch (type) {
    case gl::FLOAT: { float f; std::memcpy(&f, p + 4 * i, 4); return f; }
    case gl::DOUBLE: { double d; std::memcpy(&d, p + 8 * i, 8); return (float)d; }
    case gl::UNSIGNED_BYTE: return normalizeInts ? p[i] / 255.0f : (float)p[i];
    case gl::BYTE: return normalizeInts ? (2.0f * (int8_t)p[i] + 1.0f) / 255.0f : (float)(int8_t)p[i];
    case gl::SHORT: { int16_t s; std::memcpy(&s, p + 2 * i, 2); return normalizeInts ? (2.0f * s + 1.0f) / 65535.0f : (float)s; }
    case gl::UNSIGNED_SHORT: { uint16_t s; std::memcpy(&s, p + 2 * i, 2); return normalizeInts ? s / 65535.0f : (float)s; }
    case gl::INT: { int32_t s; std::memcpy(&s, p + 4 * i, 4); return normalizeInts ? (2.0f * s + 1.0f) / 4294967295.0f : (float)s; }
    case gl::UNSIGNED_INT: { uint32_t s; std::memcpy(&s, p + 4 * i, 4); return normalizeInts ? s / 4294967295.0f : (float)s; }
    default: return 0.0f;
    }
}

int TypeSize(gl::Enum type)
{
    switch (type) {
    case gl::BYTE: case gl::UNSIGNED_BYTE: return 1;
    case gl::SHORT: case gl::UNSIGNED_SHORT: return 2;
    case gl::DOUBLE: return 8;
    default: return 4;
    }
}

uint64_t Fnv1aNoSpace(const uint8_t* text, int len)
{
    uint64_t h = 0xcbf29ce484222325ull;
    for (int i = 0; i < len && text[i]; i++) {
        const uint8_t c = text[i];
        if (c == ' ' || c == '\t' || c == '\n' || c == '\r')
            continue;
        h = (h ^ c) * 0x100000001b3ull;
    }
    return h;
}

}  // namespace

// ------------------------------------------------------------------------------------------------
// TextureObject

bool TextureObject::Complete() const
{
    if (levels.empty() || levels[0].width <= 0 || levels[0].height <= 0)
        return false;
    if (!MipmapFilter())
        return true;
    int w = levels[0].width, h = levels[0].height;
    for (size_t i = 1;; i++) {
        if (w == 1 && h == 1)
            return true;
        w = std::max(1, w / 2);
        h = std::max(1, h / 2);
        if (i >= levels.size() || levels[i].width != w || levels[i].height != h)
            return false;
    }
}

int TextureObject::LevelCount() const
{
    if (!MipmapFilter())
        return 1;
    int n = 1, w = levels[0].width, h = levels[0].height;
    while (w > 1 || h > 1) {
        w = std::max(1, w / 2);
        h = std::max(1, h / 2);
        n++;
    }
    return n;
}

// ------------------------------------------------------------------------------------------------

GlContext::GlContext(IBackend* backend) : backend_(backend)
{
    for (int i = 0; i < 3; i++) {
        stacks_[i].assign(1, std::vector<float>(16));
        MatIdentity(stacks_[i][0].data());
    }
    MatrixChanged();
    // GL defaults that differ per light: LIGHT0 is white diffuse / specular.
    s_.lights[0].diffuse = Vec4{1, 1, 1, 1};
    s_.lights[0].specular = Vec4{1, 1, 1, 1};
    strings_[0] = "pmr-enhanced";
    strings_[1] = "SDL_GPU fixed-function emulation";
    strings_[2] = "1.3.0";
    strings_[3] = "";
}

GlContext::~GlContext()
{
    // A deferring backend may still hold draws that read these texture objects.
    if (backend_)
        for (auto& t : textures_)
            backend_->TextureDeleted(t.first);
}

void GlContext::SetStrings(std::string vendor, std::string renderer, std::string version, std::string extensions)
{
    strings_[0] = std::move(vendor);
    strings_[1] = std::move(renderer);
    strings_[2] = std::move(version);
    strings_[3] = std::move(extensions);
}

void GlContext::Error(gl::Enum e)
{
    if (error_ == gl::NO_ERROR)
        error_ = e;
}

gl::Enum GlContext::GetError()
{
    gl::Enum e = error_;
    error_ = gl::NO_ERROR;
    return e;
}

const char* GlContext::GetString(gl::Enum name) const
{
    switch (name) {
    case gl::VENDOR: return strings_[0].c_str();
    case gl::RENDERER: return strings_[1].c_str();
    case gl::VERSION: return strings_[2].c_str();
    case gl::EXTENSIONS: return strings_[3].c_str();
    default: return nullptr;
    }
}

// ------------------------------------------------------------------------------------------------
// Capabilities

void GlContext::Enable(gl::Enum cap)
{
    if (cap >= gl::LIGHT0 && cap < gl::LIGHT0 + 8) {
        lightEnabled_[cap - gl::LIGHT0] = true;
        return;
    }
    switch (cap) {
    case gl::CULL_FACE: s_.cullFace = true; break;
    case gl::LIGHTING: s_.lighting = true; break;
    case gl::COLOR_MATERIAL:
        s_.colorMaterial = true;
        ApplyColorMaterial();   // GL: enabling it copies the current colour into the material at once
        break;
    case gl::FOG: s_.fog = true; break;
    case gl::DEPTH_TEST: s_.depthTest = true; break;
    case gl::STENCIL_TEST: s_.stencilTest = true; break;
    case gl::NORMALIZE: s_.normalize = true; break;
    case gl::RESCALE_NORMAL: s_.normalize = true; break;   // equivalent for the uniform scales it is meant for
    case gl::ALPHA_TEST: s_.alphaTest = true; break;
    case gl::BLEND: s_.blend = true; break;
    case gl::SCISSOR_TEST: s_.scissorTest = true; break;
    case gl::TEXTURE_GEN_S: texGenS_ = true; break;
    case gl::TEXTURE_GEN_T: texGenT_ = true; break;
    case gl::TEXTURE_2D: texture2D_ = true; break;
    case gl::POLYGON_OFFSET_FILL: polygonOffsetFill_ = true; break;
    case gl::POLYGON_OFFSET_LINE: polygonOffsetLine_ = true; break;
    case gl::POLYGON_OFFSET_POINT: polygonOffsetPoint_ = true; break;
    case gl::VERTEX_PROGRAM_NV: vertexProgramEnabled_ = true; break;
    case gl::DITHER: case gl::TEXTURE_GEN_R: case gl::TEXTURE_GEN_Q: case gl::VERTEX_SHADER_EXT: break;
    default: Error(gl::INVALID_ENUM); break;
    }
}

void GlContext::Disable(gl::Enum cap)
{
    if (cap >= gl::LIGHT0 && cap < gl::LIGHT0 + 8) {
        lightEnabled_[cap - gl::LIGHT0] = false;
        return;
    }
    switch (cap) {
    case gl::CULL_FACE: s_.cullFace = false; break;
    case gl::LIGHTING: s_.lighting = false; break;
    case gl::COLOR_MATERIAL: s_.colorMaterial = false; break;
    case gl::FOG: s_.fog = false; break;
    case gl::DEPTH_TEST: s_.depthTest = false; break;
    case gl::STENCIL_TEST: s_.stencilTest = false; break;
    case gl::NORMALIZE: case gl::RESCALE_NORMAL: s_.normalize = false; break;
    case gl::ALPHA_TEST: s_.alphaTest = false; break;
    case gl::BLEND: s_.blend = false; break;
    case gl::SCISSOR_TEST: s_.scissorTest = false; break;
    case gl::TEXTURE_GEN_S: texGenS_ = false; break;
    case gl::TEXTURE_GEN_T: texGenT_ = false; break;
    case gl::TEXTURE_2D: texture2D_ = false; break;
    case gl::POLYGON_OFFSET_FILL: polygonOffsetFill_ = false; break;
    case gl::POLYGON_OFFSET_LINE: polygonOffsetLine_ = false; break;
    case gl::POLYGON_OFFSET_POINT: polygonOffsetPoint_ = false; break;
    case gl::VERTEX_PROGRAM_NV: vertexProgramEnabled_ = false; break;
    case gl::DITHER: case gl::TEXTURE_GEN_R: case gl::TEXTURE_GEN_Q: case gl::VERTEX_SHADER_EXT: break;
    default: Error(gl::INVALID_ENUM); break;
    }
}

bool GlContext::IsEnabled(gl::Enum cap) const
{
    if (cap >= gl::LIGHT0 && cap < gl::LIGHT0 + 8)
        return lightEnabled_[cap - gl::LIGHT0];
    switch (cap) {
    case gl::CULL_FACE: return s_.cullFace;
    case gl::LIGHTING: return s_.lighting;
    case gl::COLOR_MATERIAL: return s_.colorMaterial;
    case gl::FOG: return s_.fog;
    case gl::DEPTH_TEST: return s_.depthTest;
    case gl::STENCIL_TEST: return s_.stencilTest;
    case gl::ALPHA_TEST: return s_.alphaTest;
    case gl::BLEND: return s_.blend;
    case gl::SCISSOR_TEST: return s_.scissorTest;
    case gl::TEXTURE_2D: return texture2D_;
    case gl::TEXTURE_GEN_S: return texGenS_;
    case gl::TEXTURE_GEN_T: return texGenT_;
    case gl::POLYGON_OFFSET_FILL: return polygonOffsetFill_;
    case gl::VERTEX_PROGRAM_NV: return vertexProgramEnabled_;
    default: return false;
    }
}

void GlContext::BlendFunc(gl::Enum src, gl::Enum dst) { s_.blendSrc = src; s_.blendDst = dst; }
void GlContext::DepthFunc(gl::Enum func) { s_.depthFunc = func; }
void GlContext::DepthMask(bool flag) { s_.depthMask = flag; }
void GlContext::ColorMask(bool r, bool g, bool b, bool a)
{
    s_.colorMask[0] = r; s_.colorMask[1] = g; s_.colorMask[2] = b; s_.colorMask[3] = a;
}
void GlContext::AlphaFunc(gl::Enum func, float ref)
{
    s_.alphaFunc = func;
    s_.alphaRef = std::min(1.0f, std::max(0.0f, ref));   // GL clamps the reference to [0, 1]
}
void GlContext::StencilFunc(gl::Enum func, int ref, uint32_t mask)
{
    s_.stencilFunc = func; s_.stencilRef = ref; s_.stencilValueMask = mask;
}
void GlContext::StencilOp(gl::Enum fail, gl::Enum zfail, gl::Enum zpass)
{
    s_.stencilFail = fail; s_.stencilZFail = zfail; s_.stencilZPass = zpass;
}
void GlContext::StencilMask(uint32_t mask) { s_.stencilWriteMask = mask; }
void GlContext::CullFace(gl::Enum mode) { s_.cullFaceMode = mode; }
void GlContext::FrontFace(gl::Enum mode) { s_.frontFace = mode; }
void GlContext::PolygonMode(gl::Enum face, gl::Enum mode)
{
    // Only FRONT_AND_BACK is tracked (the game's only use: _Draw_WireFrame 0x004C1100, DrawBoxes 0x004C13F0).
    if (face == gl::FRONT_AND_BACK || face == gl::FRONT)
        s_.polygonMode = mode;
}
void GlContext::PolygonOffset(float factor, float units) { s_.offsetFactor = factor; s_.offsetUnits = units; }
void GlContext::ShadeModel(gl::Enum mode) { s_.shadeModel = mode; }
void GlContext::Hint(gl::Enum, gl::Enum) {}
void GlContext::PixelStorei(gl::Enum pname, int param)
{
    if (pname == gl::UNPACK_ALIGNMENT) {
        if (param != 1 && param != 2 && param != 4 && param != 8) {   // GL: anything else is refused
            Error(gl::INVALID_VALUE);
            return;
        }
        unpackAlignment_ = param;
    }
}

// ------------------------------------------------------------------------------------------------
// Attribute stack

void GlContext::PushAttrib(uint32_t mask)
{
    if (beginMode_ != kOutside) {
        Error(gl::INVALID_OPERATION);
        return;
    }
    if (attribStack_.size() >= kAttribStackDepth) {
        Error(gl::STACK_OVERFLOW);
        return;
    }
    AttribSnapshot a;
    a.mask = mask;
    a.s = s_;
    a.texture2D = texture2D_;
    std::copy(lightEnabled_, lightEnabled_ + 8, a.lightEnabled);
    a.polygonOffsetFill = polygonOffsetFill_;
    a.polygonOffsetLine = polygonOffsetLine_;
    a.polygonOffsetPoint = polygonOffsetPoint_;
    a.texGenS = texGenS_;
    a.texGenT = texGenT_;
    a.vertexProgramEnabled = vertexProgramEnabled_;
    a.texGenModeS = texGenModeS_;
    a.texGenModeT = texGenModeT_;
    a.matrixMode = matrixMode_;
    a.objPlaneS = objPlaneS_;
    a.objPlaneT = objPlaneT_;
    a.eyePlaneS = eyePlaneS_;
    a.eyePlaneT = eyePlaneT_;
    a.clearColor = clearColor_;
    a.material = material_;
    std::memcpy(a.curColor, curColor_, sizeof(a.curColor));
    std::memcpy(a.curTex, curTex_, sizeof(a.curTex));
    std::memcpy(a.curNormal, curNormal_, sizeof(a.curNormal));
    std::memcpy(a.curColorUb, curColorUb_, sizeof(a.curColorUb));
    a.clearDepth = clearDepth_;
    a.clearStencil = clearStencil_;
    a.boundTexture = boundTexture_;
    attribStack_.push_back(a);
}

void GlContext::PopAttrib()
{
    if (beginMode_ != kOutside) {
        Error(gl::INVALID_OPERATION);
        return;
    }
    if (attribStack_.empty()) {
        Error(gl::STACK_UNDERFLOW);
        return;
    }
    const AttribSnapshot a = attribStack_.back();
    attribStack_.pop_back();
    const FFState& o = a.s;
    const uint32_t m = a.mask;
    if (m & gl::CURRENT_BIT) {
        std::memcpy(curColor_, a.curColor, sizeof(curColor_));
        std::memcpy(curColorUb_, a.curColorUb, sizeof(curColorUb_));
        std::memcpy(curTex_, a.curTex, sizeof(curTex_));
        std::memcpy(curNormal_, a.curNormal, sizeof(curNormal_));
    }
    if (m & (gl::ENABLE_BIT | gl::POLYGON_BIT)) {
        s_.cullFace = o.cullFace;
        polygonOffsetFill_ = a.polygonOffsetFill;
        polygonOffsetLine_ = a.polygonOffsetLine;
        polygonOffsetPoint_ = a.polygonOffsetPoint;
    }
    if (m & gl::POLYGON_BIT) {
        s_.cullFaceMode = o.cullFaceMode;
        s_.frontFace = o.frontFace;
        s_.polygonMode = o.polygonMode;
        s_.offsetFactor = o.offsetFactor;
        s_.offsetUnits = o.offsetUnits;
    }
    if (m & (gl::ENABLE_BIT | gl::LIGHTING_BIT)) {
        s_.lighting = o.lighting;
        s_.colorMaterial = o.colorMaterial;
        std::copy(a.lightEnabled, a.lightEnabled + 8, lightEnabled_);
    }
    if (m & gl::LIGHTING_BIT) {
        for (int i = 0; i < 8; i++)
            s_.lights[i] = o.lights[i];
        s_.lightModelAmbient = o.lightModelAmbient;
        s_.localViewer = o.localViewer;
        s_.colorMaterialMode = o.colorMaterialMode;
        s_.shadeModel = o.shadeModel;
        material_ = a.material;
    }
    if (m & (gl::ENABLE_BIT | gl::FOG_BIT))
        s_.fog = o.fog;
    if (m & gl::FOG_BIT) {
        s_.fogMode = o.fogMode;
        s_.fogDensity = o.fogDensity;
        s_.fogStart = o.fogStart;
        s_.fogEnd = o.fogEnd;
        s_.fogColor = o.fogColor;
    }
    if (m & (gl::ENABLE_BIT | gl::DEPTH_BUFFER_BIT))
        s_.depthTest = o.depthTest;
    if (m & gl::DEPTH_BUFFER_BIT) {
        s_.depthFunc = o.depthFunc;
        s_.depthMask = o.depthMask;
        clearDepth_ = a.clearDepth;
    }
    if (m & (gl::ENABLE_BIT | gl::STENCIL_BUFFER_BIT))
        s_.stencilTest = o.stencilTest;
    if (m & gl::STENCIL_BUFFER_BIT) {
        s_.stencilFunc = o.stencilFunc;
        s_.stencilRef = o.stencilRef;
        s_.stencilValueMask = o.stencilValueMask;
        s_.stencilWriteMask = o.stencilWriteMask;
        s_.stencilFail = o.stencilFail;
        s_.stencilZFail = o.stencilZFail;
        s_.stencilZPass = o.stencilZPass;
        clearStencil_ = a.clearStencil;
    }
    if (m & (gl::ENABLE_BIT | gl::COLOR_BUFFER_BIT)) {
        s_.alphaTest = o.alphaTest;
        s_.blend = o.blend;
    }
    if (m & gl::COLOR_BUFFER_BIT) {
        s_.alphaFunc = o.alphaFunc;
        s_.alphaRef = o.alphaRef;
        s_.blendSrc = o.blendSrc;
        s_.blendDst = o.blendDst;
        for (int i = 0; i < 4; i++)
            s_.colorMask[i] = o.colorMask[i];
        clearColor_ = a.clearColor;
    }
    if (m & gl::VIEWPORT_BIT)
        std::memcpy(s_.viewport, o.viewport, sizeof(s_.viewport));
    if (m & (gl::ENABLE_BIT | gl::TRANSFORM_BIT))
        s_.normalize = o.normalize;
    if (m & gl::TRANSFORM_BIT)
        matrixMode_ = a.matrixMode;
    if (m & (gl::ENABLE_BIT | gl::SCISSOR_BIT))
        s_.scissorTest = o.scissorTest;
    if (m & gl::SCISSOR_BIT)
        std::memcpy(s_.scissor, o.scissor, sizeof(s_.scissor));
    if (m & (gl::ENABLE_BIT | gl::TEXTURE_BIT)) {
        texture2D_ = a.texture2D;
        texGenS_ = a.texGenS;
        texGenT_ = a.texGenT;
    }
    if (m & gl::TEXTURE_BIT) {
        // A texture deleted while the attributes were pushed is not bound again (GL binds 0 then).
        boundTexture_ = a.boundTexture == 0 || textures_.count(a.boundTexture) ? a.boundTexture : 0;
        s_.texEnvMode = o.texEnvMode;
        s_.texEnvColor = o.texEnvColor;
        texGenModeS_ = a.texGenModeS;
        texGenModeT_ = a.texGenModeT;
        objPlaneS_ = a.objPlaneS;
        objPlaneT_ = a.objPlaneT;
        eyePlaneS_ = a.eyePlaneS;
        eyePlaneT_ = a.eyePlaneT;
    }
    if (m & gl::ENABLE_BIT)
        vertexProgramEnabled_ = a.vertexProgramEnabled;
}

// ------------------------------------------------------------------------------------------------
// Fog, lighting

void GlContext::Fogi(gl::Enum pname, int param)
{
    if (pname == gl::FOG_MODE)
        s_.fogMode = (gl::Enum)param;
    else
        Fogf(pname, (float)param);
}

void GlContext::Fogf(gl::Enum pname, float param)
{
    switch (pname) {
    case gl::FOG_MODE: s_.fogMode = (gl::Enum)param; break;
    case gl::FOG_DENSITY: s_.fogDensity = param; break;
    case gl::FOG_START: s_.fogStart = param; break;
    case gl::FOG_END: s_.fogEnd = param; break;
    default: Error(gl::INVALID_ENUM); break;
    }
}

void GlContext::Fogfv(gl::Enum pname, const float* p)
{
    if (pname == gl::FOG_COLOR) {
        for (int i = 0; i < 4; i++) {
            const float c = std::min(1.0f, std::max(0.0f, p[i]));   // GL clamps the fog colour
            (&s_.fogColor.x)[i] = c;
        }
    } else {
        Fogf(pname, p[0]);
    }
}

void GlContext::Lightf(gl::Enum light, gl::Enum pname, float param)
{
    // glLightf takes the scalar parameters only; the vector ones would read past `param`.
    switch (pname) {
    case gl::SPOT_EXPONENT: case gl::SPOT_CUTOFF: case gl::CONSTANT_ATTENUATION: case gl::LINEAR_ATTENUATION:
    case gl::QUADRATIC_ATTENUATION: {
        const float v[4] = {param, 0.0f, 0.0f, 0.0f};
        Lightfv(light, pname, v);
        break;
    }
    default: Error(gl::INVALID_ENUM); break;
    }
}

void GlContext::Lightfv(gl::Enum light, gl::Enum pname, const float* p)
{
    if (light < gl::LIGHT0 || light >= gl::LIGHT0 + 8) {
        Error(gl::INVALID_ENUM);
        return;
    }
    LightState& l = s_.lights[light - gl::LIGHT0];
    const float* mv = stacks_[0].back().data();
    switch (pname) {
    case gl::AMBIENT: l.ambient = V4(p); break;
    case gl::DIFFUSE: l.diffuse = V4(p); break;
    case gl::SPECULAR: l.specular = V4(p); break;
    case gl::POSITION: {
        float e[4];
        MatTransform(e, mv, p);   // GL: transformed by the modelview current at the call
        l.position = V4(e);
        break;
    }
    case gl::SPOT_DIRECTION: {
        const float d[4] = {p[0], p[1], p[2], 0.0f};
        float e[4];
        MatTransform(e, mv, d);   // upper 3x3 only (w = 0)
        l.spotDirection = Vec4{e[0], e[1], e[2], 0};
        break;
    }
    case gl::SPOT_EXPONENT: l.spotExponent = p[0]; break;
    case gl::SPOT_CUTOFF: l.spotCutoff = p[0]; break;
    case gl::CONSTANT_ATTENUATION: l.k0 = p[0]; break;
    // Only the first value is read: LightState4C2B30::SetLights (0x004C2B30) passes {0.0, 0.25} here, so the
    // point lights' linear attenuation is 0 in the original too.
    case gl::LINEAR_ATTENUATION: l.k1 = p[0]; break;
    case gl::QUADRATIC_ATTENUATION: l.k2 = p[0]; break;
    default: Error(gl::INVALID_ENUM); break;
    }
}

void GlContext::LightModelfv(gl::Enum pname, const float* p)
{
    switch (pname) {
    case gl::LIGHT_MODEL_AMBIENT: s_.lightModelAmbient = V4(p); break;
    case gl::LIGHT_MODEL_LOCAL_VIEWER: s_.localViewer = p[0] != 0.0f; break;
    case gl::LIGHT_MODEL_TWO_SIDE: break;   // not used by the game; one-sided lighting only
    default: Error(gl::INVALID_ENUM); break;
    }
}

void GlContext::Materialfv(gl::Enum face, gl::Enum pname, const float* p)
{
    if (face == gl::BACK)
        return;   // one-sided lighting: back material is never used
    switch (pname) {
    case gl::AMBIENT: material_.ambient = V4(p); break;
    case gl::DIFFUSE: material_.diffuse = V4(p); break;
    case gl::AMBIENT_AND_DIFFUSE: material_.ambient = material_.diffuse = V4(p); break;
    case gl::SPECULAR: material_.specular = V4(p); break;
    case gl::EMISSION: material_.emission = V4(p); break;
    case gl::SHININESS: material_.shininess = p[0]; break;
    default: Error(gl::INVALID_ENUM); break;
    }
}

void GlContext::ColorMaterial(gl::Enum face, gl::Enum mode)
{
    (void)face;
    s_.colorMaterialMode = mode;
    if (s_.colorMaterial)
        ApplyColorMaterial();
}

void GlContext::ApplyColorMaterial()
{
    if (!s_.colorMaterial)
        return;
    const Vec4 c = V4(curColor_);
    switch (s_.colorMaterialMode) {
    case gl::AMBIENT: material_.ambient = c; break;
    case gl::DIFFUSE: material_.diffuse = c; break;
    case gl::AMBIENT_AND_DIFFUSE: material_.ambient = material_.diffuse = c; break;
    case gl::SPECULAR: material_.specular = c; break;
    case gl::EMISSION: material_.emission = c; break;
    default: break;
    }
}

// ------------------------------------------------------------------------------------------------
// Textures

void GlContext::GenTextures(int n, uint32_t* names)
{
    for (int i = 0; i < n; i++) {
        while (textures_.count(nextTextureName_))
            nextTextureName_++;
        names[i] = nextTextureName_;
        auto t = std::make_unique<TextureObject>();
        t->name = nextTextureName_;
        textures_[nextTextureName_] = std::move(t);
        nextTextureName_++;
    }
}

void GlContext::DeleteTextures(int n, const uint32_t* names)
{
    for (int i = 0; i < n; i++) {
        auto it = textures_.find(names[i]);
        if (names[i] == 0 || it == textures_.end())
            continue;
        if (backend_)
            backend_->TextureDeleted(names[i]);
        textures_.erase(it);
        if (boundTexture_ == names[i])
            boundTexture_ = 0;   // GL: deleting the bound texture binds 0
    }
}

TextureObject* GlContext::BoundObject()
{
    auto it = textures_.find(boundTexture_);
    if (it == textures_.end()) {
        auto t = std::make_unique<TextureObject>();
        t->name = boundTexture_;
        TextureObject* p = t.get();
        textures_[boundTexture_] = std::move(t);
        return p;
    }
    return it->second.get();
}

void GlContext::BindTexture(gl::Enum target, uint32_t name)
{
    if (target != gl::TEXTURE_2D) {
        Error(gl::INVALID_ENUM);
        return;
    }
    boundTexture_ = name;
    BoundObject();   // binding an unused name creates the object
}

void GlContext::TexParameteri(gl::Enum target, gl::Enum pname, int param)
{
    if (target != gl::TEXTURE_2D) {
        Error(gl::INVALID_ENUM);
        return;
    }
    TextureObject* t = BoundObject();
    if (backend_)
        backend_->TextureChanging(*t);
    switch (pname) {
    case gl::TEXTURE_MIN_FILTER: t->minFilter = (gl::Enum)param; break;
    case gl::TEXTURE_MAG_FILTER: t->magFilter = (gl::Enum)param; break;
    case gl::TEXTURE_WRAP_S: t->wrapS = (gl::Enum)param; break;
    case gl::TEXTURE_WRAP_T: t->wrapT = (gl::Enum)param; break;
    default: Error(gl::INVALID_ENUM); return;
    }
    t->generation = NextGeneration();
}

void GlContext::TexImage2D(gl::Enum target, int level, int internalFormat, int width, int height, int border,
                           gl::Enum format, gl::Enum type, const void* pixels)
{
    if (target != gl::TEXTURE_2D || type != gl::UNSIGNED_BYTE || border != 0 || level < 0 || width < 0 ||
        height < 0) {
        Error(target != gl::TEXTURE_2D || type != gl::UNSIGNED_BYTE ? gl::INVALID_ENUM : gl::INVALID_VALUE);
        return;
    }
    int srcComps;
    switch (format) {
    case gl::RGB: srcComps = 3; break;
    case gl::RGBA: srcComps = 4; break;
    case gl::LUMINANCE: srcComps = 1; break;
    case gl::LUMINANCE_ALPHA: srcComps = 2; break;
    case gl::ALPHA: srcComps = 1; break;
    default: Error(gl::INVALID_ENUM); return;
    }
    gl::Enum base;
    switch (internalFormat) {
    case 3: case gl::RGB: base = gl::RGB; break;
    case 4: case gl::RGBA: base = gl::RGBA; break;
    default: Error(gl::INVALID_VALUE); return;   // the game only uses 3 / 4 / GL_RGB / GL_RGBA
    }
    TextureObject* t = BoundObject();
    if (backend_)
        backend_->TextureChanging(*t);
    if ((size_t)level >= t->levels.size())
        t->levels.resize(level + 1);
    TextureLevel& L = t->levels[level];
    L.width = width;
    L.height = height;
    L.rgba.assign((size_t)width * height * 4, 0);
    if (pixels) {
        const uint8_t* src = (const uint8_t*)pixels;
        const size_t row = (size_t)width * srcComps;
        const size_t pitch = (row + unpackAlignment_ - 1) / unpackAlignment_ * unpackAlignment_;
        for (int y = 0; y < height; y++) {
            const uint8_t* s = src + pitch * y;
            uint8_t* d = &L.rgba[(size_t)y * width * 4];
            for (int x = 0; x < width; x++, d += 4, s += srcComps) {
                switch (format) {
                case gl::RGB: d[0] = s[0]; d[1] = s[1]; d[2] = s[2]; d[3] = 255; break;
                case gl::RGBA: d[0] = s[0]; d[1] = s[1]; d[2] = s[2]; d[3] = s[3]; break;
                case gl::LUMINANCE: d[0] = d[1] = d[2] = s[0]; d[3] = 255; break;
                case gl::LUMINANCE_ALPHA: d[0] = d[1] = d[2] = s[0]; d[3] = s[1]; break;
                case gl::ALPHA: d[0] = d[1] = d[2] = 0; d[3] = s[0]; break;
                }
            }
        }
    }
    if (base == gl::RGB)
        for (size_t i = 3; i < L.rgba.size(); i += 4)
            L.rgba[i] = 255;   // RGB internal format: alpha reads as 1
    if (level == 0)
        t->baseFormat = base;
    t->generation = NextGeneration();
}

void GlContext::TexEnvf(gl::Enum target, gl::Enum pname, float param)
{
    if (target != gl::TEXTURE_ENV || pname != gl::TEXTURE_ENV_MODE) {
        Error(gl::INVALID_ENUM);
        return;
    }
    s_.texEnvMode = (gl::Enum)param;
}

void GlContext::TexEnvfv(gl::Enum target, gl::Enum pname, const float* p)
{
    if (target == gl::TEXTURE_ENV && pname == gl::TEXTURE_ENV_COLOR)
        s_.texEnvColor = V4(p);
    else
        TexEnvf(target, pname, p[0]);
}

void GlContext::TexGeni(gl::Enum coord, gl::Enum pname, int param)
{
    if (pname != gl::TEXTURE_GEN_MODE) {
        Error(gl::INVALID_ENUM);
        return;
    }
    if (coord == gl::S)
        texGenModeS_ = (gl::Enum)param;
    else if (coord == gl::T)
        texGenModeT_ = (gl::Enum)param;
}

void GlContext::TexGenfv(gl::Enum coord, gl::Enum pname, const float* p)
{
    if (pname == gl::TEXTURE_GEN_MODE) {
        TexGeni(coord, pname, (int)p[0]);
        return;
    }
    Vec4 plane = V4(p);
    if (pname == gl::EYE_PLANE) {
        // GL stores the eye plane multiplied by the inverse of the modelview current at the call.
        float inv[16];
        if (MatInverse(inv, stacks_[0].back().data())) {
            const float in[4] = {p[0], p[1], p[2], p[3]};
            float o[4];
            for (int c = 0; c < 4; c++)
                o[c] = in[0] * inv[c * 4 + 0] + in[1] * inv[c * 4 + 1] + in[2] * inv[c * 4 + 2] + in[3] * inv[c * 4 + 3];
            plane = V4(o);
        }
        (coord == gl::S ? eyePlaneS_ : eyePlaneT_) = plane;
    } else if (pname == gl::OBJECT_PLANE) {
        (coord == gl::S ? objPlaneS_ : objPlaneT_) = plane;
    }
}

const TextureObject* GlContext::Texture(uint32_t name) const
{
    auto it = textures_.find(name);
    return it == textures_.end() ? nullptr : it->second.get();
}

// ------------------------------------------------------------------------------------------------
// Matrices

float* GlContext::Top(gl::Enum mode)
{
    const int i = StackIndex(mode);
    return stacks_[i < 0 ? 0 : i].back().data();
}

const float* GlContext::CurrentMatrix(gl::Enum mode) const
{
    const int i = StackIndex(mode);
    return stacks_[i < 0 ? 0 : i].back().data();
}

void GlContext::MatrixChanged()
{
    const float* mv = stacks_[0].back().data();
    const float* p = stacks_[1].back().data();
    std::memcpy(s_.modelview, mv, sizeof(s_.modelview));
    std::memcpy(s_.projection, p, sizeof(s_.projection));
    std::memcpy(s_.texture, stacks_[2].back().data(), sizeof(s_.texture));
    NormalMatrix(s_.normalMatrix, mv);
    float mvp[16];
    MatMul(mvp, p, mv);
    for (int r = 0; r < 4; r++)
        for (int c = 0; c < 4; c++)
            s_.mvpRows[r * 4 + c] = mvp[c * 4 + r];
}

void GlContext::MatrixMode(gl::Enum mode)
{
    if (StackIndex(mode) < 0) {
        Error(gl::INVALID_ENUM);
        return;
    }
    matrixMode_ = mode;
}

void GlContext::LoadIdentity()
{
    MatIdentity(Top(matrixMode_));
    MatrixChanged();
}

void GlContext::LoadMatrixf(const float* m)
{
    std::memcpy(Top(matrixMode_), m, sizeof(float) * 16);
    MatrixChanged();
}

void GlContext::MultMatrixf(const float* m)
{
    float* t = Top(matrixMode_);
    MatMul(t, t, m);
    MatrixChanged();
}

void GlContext::MultMatrixd(const double* m)
{
    float f[16];
    for (int i = 0; i < 16; i++)
        f[i] = (float)m[i];
    MultMatrixf(f);
}

void GlContext::PushMatrix()
{
    auto& st = stacks_[StackIndex(matrixMode_)];
    if (st.size() >= kStackDepth[StackIndex(matrixMode_)]) {
        Error(gl::STACK_OVERFLOW);
        return;
    }
    st.push_back(st.back());
}

void GlContext::PopMatrix()
{
    auto& st = stacks_[StackIndex(matrixMode_)];
    if (st.size() <= 1) {
        Error(gl::STACK_UNDERFLOW);
        return;
    }
    st.pop_back();
    MatrixChanged();
}

void GlContext::Ortho(double l, double r, double b, double t, double n, double f)
{
    if (l == r || b == t || n == f) {
        Error(gl::INVALID_VALUE);
        return;
    }
    double m[16];
    OrthoMatrix(m, l, r, b, t, n, f);
    MultMatrixd(m);
}

void GlContext::Frustum(double l, double r, double b, double t, double n, double f)
{
    if (n <= 0.0 || f <= 0.0 || l == r || b == t || n == f) {
        Error(gl::INVALID_VALUE);
        return;
    }
    double m[16];
    FrustumMatrix(m, l, r, b, t, n, f);
    MultMatrixd(m);
}

void GlContext::GetFloatv(gl::Enum pname, float* out) const
{
    switch (pname) {
    case gl::MODELVIEW_MATRIX: std::memcpy(out, stacks_[0].back().data(), 64); break;
    case gl::PROJECTION_MATRIX: std::memcpy(out, stacks_[1].back().data(), 64); break;
    case gl::TEXTURE_MATRIX: std::memcpy(out, stacks_[2].back().data(), 64); break;
    case gl::MAX_TEXTURE_MAX_ANISOTROPY_EXT: out[0] = 1.0f; break;   // the game only stores it
    default: out[0] = 0.0f; break;
    }
}

void GlContext::GetIntegerv(gl::Enum pname, int* out) const
{
    switch (pname) {
    case gl::MAX_TEXTURE_UNITS_ARB: out[0] = 1; break;   // one unit is emulated (the game uses one)
    case gl::MAX_TEXTURE_SIZE: out[0] = 2048; break;
    // GLU's gluBuild2DMipmaps reads the unpack alignment and sets it back when it is done: reported as 0, the next
    // TexImage2D divided by it (SIGFPE on x86_64; on arm64 every row read the first one)
    case gl::UNPACK_ALIGNMENT: out[0] = unpackAlignment_; break;
    case gl::MATRIX_MODE: out[0] = (int)matrixMode_; break;
    case gl::TEXTURE_BINDING_2D: out[0] = (int)boundTexture_; break;
    case gl::ATTRIB_STACK_DEPTH: out[0] = (int)attribStack_.size(); break;
    case gl::MAX_ATTRIB_STACK_DEPTH: out[0] = (int)kAttribStackDepth; break;
    default: out[0] = 0; break;
    }
}

// ------------------------------------------------------------------------------------------------
// Framebuffer

void GlContext::Viewport(int x, int y, int w, int h)
{
    s_.viewport[0] = x; s_.viewport[1] = y; s_.viewport[2] = w; s_.viewport[3] = h;
}

void GlContext::Scissor(int x, int y, int w, int h)
{
    s_.scissor[0] = x; s_.scissor[1] = y; s_.scissor[2] = w; s_.scissor[3] = h;
}

void GlContext::ClearColor(float r, float g, float b, float a)
{
    auto c = [](float v) { return std::min(1.0f, std::max(0.0f, v)); };
    clearColor_ = Vec4{c(r), c(g), c(b), c(a)};
}

void GlContext::ClearDepth(double d) { clearDepth_ = std::min(1.0, std::max(0.0, d)); }
void GlContext::ClearStencil(int s) { clearStencil_ = s; }

void GlContext::Clear(uint32_t mask)
{
    if (!backend_ || beginMode_ != kOutside)
        return;
    ClearOp op;
    op.mask = mask & (gl::COLOR_BUFFER_BIT | gl::DEPTH_BUFFER_BIT | gl::STENCIL_BUFFER_BIT);
    op.color = clearColor_;
    op.depth = clearDepth_;
    op.stencil = clearStencil_;
    for (int i = 0; i < 4; i++)
        op.colorMask[i] = s_.colorMask[i];
    op.depthMask = s_.depthMask;
    op.stencilWriteMask = s_.stencilWriteMask;
    op.scissorTest = s_.scissorTest;
    std::memcpy(op.scissor, s_.scissor, sizeof(op.scissor));
    backend_->Clear(op);
}

// ------------------------------------------------------------------------------------------------
// Immediate mode

void GlContext::Begin(gl::Enum mode)
{
    if (beginMode_ != kOutside || mode > gl::POLYGON) {
        Error(gl::INVALID_OPERATION);
        return;
    }
    beginMode_ = mode;
    immediate_.clear();
}

void GlContext::End()
{
    if (beginMode_ == kOutside) {
        Error(gl::INVALID_OPERATION);
        return;
    }
    const gl::Enum mode = beginMode_;
    beginMode_ = kOutside;
    EmitPrimitives(mode, immediate_);
}

void GlContext::Vertex4f(float x, float y, float z, float w)
{
    Vertex v;
    v.pos[0] = x; v.pos[1] = y; v.pos[2] = z; v.pos[3] = w;
    std::memcpy(v.tex, curTex_, sizeof(v.tex));
    std::memcpy(v.normal, curNormal_, sizeof(v.normal));
    std::memcpy(v.color, curColorUb_, 4);
    if (beginMode_ != kOutside)
        immediate_.push_back(v);
}

void GlContext::Color4ub(uint8_t r, uint8_t g, uint8_t b, uint8_t a)
{
    curColorUb_[0] = r; curColorUb_[1] = g; curColorUb_[2] = b; curColorUb_[3] = a;
    curColor_[0] = r / 255.0f; curColor_[1] = g / 255.0f; curColor_[2] = b / 255.0f; curColor_[3] = a / 255.0f;
    ApplyColorMaterial();
}

void GlContext::Color4f(float r, float g, float b, float a)
{
    curColor_[0] = r; curColor_[1] = g; curColor_[2] = b; curColor_[3] = a;
    for (int i = 0; i < 4; i++)
        curColorUb_[i] = FloatToUb(curColor_[i]);
    ApplyColorMaterial();
}

void GlContext::TexCoord4f(float s, float t, float r, float q)
{
    curTex_[0] = s; curTex_[1] = t; curTex_[2] = r; curTex_[3] = q;
}

void GlContext::Normal3f(float x, float y, float z)
{
    curNormal_[0] = x; curNormal_[1] = y; curNormal_[2] = z;
}

// ------------------------------------------------------------------------------------------------
// Arrays

void GlContext::EnableClientState(gl::Enum a)
{
    switch (a) {
    case gl::VERTEX_ARRAY: vertexArray_.enabled = true; break;
    case gl::COLOR_ARRAY: colorArray_.enabled = true; break;
    case gl::TEXTURE_COORD_ARRAY: texArray_.enabled = true; break;
    case gl::NORMAL_ARRAY: normalArray_.enabled = true; break;
    case gl::VERTEX_ATTRIB_ARRAY0_NV: attrib_[0].enabled = true; break;
    case gl::VERTEX_ATTRIB_ARRAY0_NV + 1: attrib_[1].enabled = true; break;
    default: break;   // other NV attribute arrays: not used
    }
}

void GlContext::DisableClientState(gl::Enum a)
{
    switch (a) {
    case gl::VERTEX_ARRAY: vertexArray_.enabled = false; break;
    case gl::COLOR_ARRAY: colorArray_.enabled = false; break;
    case gl::TEXTURE_COORD_ARRAY: texArray_.enabled = false; break;
    case gl::NORMAL_ARRAY: normalArray_.enabled = false; break;
    case gl::VERTEX_ATTRIB_ARRAY0_NV: attrib_[0].enabled = false; break;
    case gl::VERTEX_ATTRIB_ARRAY0_NV + 1: attrib_[1].enabled = false; break;
    default: break;
    }
}

void GlContext::VertexPointer(int size, gl::Enum type, int stride, const void* p)
{
    vertexArray_.size = size; vertexArray_.type = type; vertexArray_.stride = stride; vertexArray_.ptr = p;
}
void GlContext::ColorPointer(int size, gl::Enum type, int stride, const void* p)
{
    colorArray_.size = size; colorArray_.type = type; colorArray_.stride = stride; colorArray_.ptr = p;
}
void GlContext::TexCoordPointer(int size, gl::Enum type, int stride, const void* p)
{
    texArray_.size = size; texArray_.type = type; texArray_.stride = stride; texArray_.ptr = p;
}
void GlContext::NormalPointer(gl::Enum type, int stride, const void* p)
{
    normalArray_.size = 3; normalArray_.type = type; normalArray_.stride = stride; normalArray_.ptr = p;
}

void GlContext::FetchArrayVertex(int index, Vertex* v) const
{
    auto elem = [](const ArrayPtr& a, int i) {
        const int stride = a.stride ? a.stride : a.size * TypeSize(a.type);
        return (const uint8_t*)a.ptr + (size_t)stride * i;
    };
    // Position: with the NV program enabled, attribute 0 takes precedence (it aliases the vertex array).
    const ArrayPtr* posArray = (vertexProgramEnabled_ && attrib_[0].enabled) ? &attrib_[0] : &vertexArray_;
    v->pos[0] = v->pos[1] = v->pos[2] = 0;
    v->pos[3] = 1;
    if (posArray->enabled && posArray->ptr) {
        const uint8_t* p = elem(*posArray, index);
        for (int c = 0; c < posArray->size && c < 4; c++)
            v->pos[c] = ReadComponent(p, posArray->type, c, false);
    }
    if (texArray_.enabled && texArray_.ptr) {
        const uint8_t* p = elem(texArray_, index);
        v->tex[0] = 0; v->tex[1] = 0; v->tex[2] = 0; v->tex[3] = 1;
        for (int c = 0; c < texArray_.size && c < 4; c++)
            v->tex[c] = ReadComponent(p, texArray_.type, c, false);
    } else {
        std::memcpy(v->tex, curTex_, sizeof(v->tex));
    }
    // Normal slot: the fixed-function normal, or v[1] of the NV program (attribute 1).
    if (vertexProgramEnabled_) {
        v->normal[0] = v->normal[1] = v->normal[2] = 0;
        if (attrib_[1].enabled && attrib_[1].ptr) {
            const uint8_t* p = elem(attrib_[1], index);
            for (int c = 0; c < attrib_[1].size && c < 3; c++)
                v->normal[c] = ReadComponent(p, attrib_[1].type, c, false);
        }
    } else if (normalArray_.enabled && normalArray_.ptr) {
        const uint8_t* p = elem(normalArray_, index);
        for (int c = 0; c < 3; c++)
            v->normal[c] = ReadComponent(p, normalArray_.type, c, true);
    } else {
        std::memcpy(v->normal, curNormal_, sizeof(v->normal));
    }
    if (colorArray_.enabled && colorArray_.ptr && !vertexProgramEnabled_) {
        const uint8_t* p = elem(colorArray_, index);
        v->color[3] = 255;
        for (int c = 0; c < colorArray_.size && c < 4; c++) {
            if (colorArray_.type == gl::UNSIGNED_BYTE)
                v->color[c] = p[c];
            else
                v->color[c] = FloatToUb(ReadComponent(p, colorArray_.type, c, true));
        }
    } else {
        std::memcpy(v->color, curColorUb_, 4);
    }
}

void GlContext::DrawArrays(gl::Enum mode, int first, int count)
{
    // No backend (PMR_ENH_NO_GPU): Submit drops every primitive, so the vertices are not fetched at all.
    if (count <= 0 || mode > gl::POLYGON || !backend_)
        return;
    scratch_.resize(count);
    for (int i = 0; i < count; i++)
        FetchArrayVertex(first + i, &scratch_[i]);
    std::vector<Vertex> verts;
    verts.swap(scratch_);
    EmitPrimitives(mode, verts);
    scratch_.swap(verts);
}

void GlContext::DrawElements(gl::Enum mode, int count, gl::Enum type, const void* indices)
{
    if (count <= 0 || mode > gl::POLYGON || !indices || !backend_)
        return;
    std::vector<Vertex> verts(count);
    for (int i = 0; i < count; i++) {
        uint32_t idx;
        if (type == gl::UNSIGNED_SHORT)
            idx = ((const uint16_t*)indices)[i];
        else if (type == gl::UNSIGNED_INT)
            idx = ((const uint32_t*)indices)[i];
        else
            idx = ((const uint8_t*)indices)[i];
        FetchArrayVertex((int)idx, &verts[i]);
    }
    EmitPrimitives(mode, verts);
}

// ------------------------------------------------------------------------------------------------
// Primitive assembly

void GlContext::EmitPrimitives(gl::Enum mode, const std::vector<Vertex>& in)
{
    if (!backend_)
        return;   // immediate mode (glBegin / glEnd) without a backend: nothing to assemble
    const size_t n = in.size();
    std::vector<Vertex> out;
    Prim prim = Prim::Triangles;
    auto tri = [&](size_t a, size_t b, size_t c) {
        out.push_back(in[a]);
        out.push_back(in[b]);
        out.push_back(in[c]);
    };
    switch (mode) {
    case gl::POINTS:
        prim = Prim::Points;
        out = in;
        break;
    case gl::LINES:
        prim = Prim::Lines;
        out.assign(in.begin(), in.begin() + (n & ~size_t(1)));
        break;
    case gl::LINE_STRIP:
    case gl::LINE_LOOP:
        prim = Prim::Lines;
        for (size_t i = 0; i + 1 < n; i++) {
            out.push_back(in[i]);
            out.push_back(in[i + 1]);
        }
        if (mode == gl::LINE_LOOP && n >= 2) {
            out.push_back(in[n - 1]);
            out.push_back(in[0]);
        }
        break;
    case gl::TRIANGLES:
        for (size_t i = 0; i + 2 < n + 0 && i + 3 <= n; i += 3)
            tri(i, i + 1, i + 2);
        break;
    case gl::TRIANGLE_STRIP:
        for (size_t i = 0; i + 2 < n; i++) {
            if (i & 1)
                tri(i + 1, i, i + 2);   // GL keeps the winding of odd strip triangles
            else
                tri(i, i + 1, i + 2);
        }
        break;
    case gl::TRIANGLE_FAN:
    case gl::POLYGON:
        for (size_t i = 1; i + 1 < n; i++)
            tri(0, i, i + 1);
        break;
    case gl::QUADS:
        for (size_t i = 0; i + 4 <= n; i += 4) {
            tri(i, i + 1, i + 2);
            tri(i, i + 2, i + 3);
        }
        break;
    case gl::QUAD_STRIP:
        for (size_t i = 0; i + 4 <= n; i += 2) {
            // quad (2i, 2i+1, 2i+3, 2i+2)
            tri(i, i + 1, i + 3);
            tri(i, i + 3, i + 2);
        }
        break;
    default:
        return;
    }
    if (!out.empty())
        Submit(prim, out);
}

const FFState& GlContext::ResolveState(Prim prim)
{
    s_.prim = prim;
    s_.material = material_;
    for (int i = 0; i < 8; i++)
        s_.lights[i].enabled = lightEnabled_[i];
    const TextureObject* t = Texture(boundTexture_);
    s_.tex = t;
    s_.texturing = texture2D_ && t && t->Complete();
    s_.texGenModeS = texGenS_ ? texGenModeS_ : 0;
    s_.texGenModeT = texGenT_ ? texGenModeT_ : 0;
    s_.texGenPlaneS = texGenModeS_ == gl::EYE_LINEAR ? eyePlaneS_ : objPlaneS_;
    s_.texGenPlaneT = texGenModeT_ == gl::EYE_LINEAR ? eyePlaneT_ : objPlaneT_;
    if (prim == Prim::Triangles && s_.polygonMode == gl::LINE)
        s_.polygonOffset = polygonOffsetLine_;
    else if (prim == Prim::Triangles && s_.polygonMode == gl::POINT)
        s_.polygonOffset = polygonOffsetPoint_;
    else
        s_.polygonOffset = prim == Prim::Triangles ? polygonOffsetFill_ : false;
    s_.vertexProgram = 0;
    if (vertexProgramEnabled_) {
        auto it = programs_.find(boundProgram_);
        s_.vertexProgram = it == programs_.end() ? -1 : it->second;
        s_.programParam30 = programParams_[30];
        s_.programParam31 = programParams_[31];
    }
    return s_;
}

void GlContext::Submit(Prim prim, const std::vector<Vertex>& v)
{
    if (!backend_)
        return;
    const FFState& s = ResolveState(prim);
    if (s.vertexProgram < 0)
        return;   // an unknown vertex program: nothing sensible to draw
    drawCount_++;
    backend_->Draw(s, v.data(), (uint32_t)v.size());
}

// ------------------------------------------------------------------------------------------------
// NV_vertex_program

int GlContext::ClassifyProgramNV(const uint8_t* text, int len)
{
    // FNV-1a 64 of the program text without white space: the shadow-volume extrusion program that
    // ShaderManager_GL_NV::_InitShadowShader (0x004C2540) loads. Its semantics are implemented by the
    // backends (vertexProgram == 1); the text itself is not reproduced here.
    return Fnv1aNoSpace(text, len) == 0x640eccacd8e68b0bull ? 1 : -1;
}

void GlContext::GenProgramsNV(int n, uint32_t* ids)
{
    for (int i = 0; i < n; i++) {
        ids[i] = nextProgram_++;
        programs_[ids[i]] = -1;
    }
}

void GlContext::LoadProgramNV(gl::Enum target, uint32_t id, int len, const uint8_t* program)
{
    if (target != gl::VERTEX_PROGRAM_NV)
        return;
    programs_[id] = ClassifyProgramNV(program, len);
}

void GlContext::BindProgramNV(gl::Enum target, uint32_t id)
{
    if (target == gl::VERTEX_PROGRAM_NV)
        boundProgram_ = id;
}

void GlContext::ProgramParameter4fNV(gl::Enum target, uint32_t index, float x, float y, float z, float w)
{
    if (target == gl::VERTEX_PROGRAM_NV && index < 96)
        programParams_[index] = Vec4{x, y, z, w};
}

void GlContext::TrackMatrixNV(gl::Enum, uint32_t, gl::Enum, gl::Enum)
{
    // The recognised program reads only c[4..7] = MODELVIEW_PROJECTION / IDENTITY, which FFState::mvpRows
    // always carries.
}

void GlContext::VertexAttribPointerNV(uint32_t index, int size, gl::Enum type, int stride, const void* p)
{
    if (index < 2) {
        attrib_[index].size = size; attrib_[index].type = type; attrib_[index].stride = stride;
        attrib_[index].ptr = p;
    }
}

// ------------------------------------------------------------------------------------------------
// GLU

void GlContext::Perspective(double fovy, double aspect, double zNear, double zFar)
{
    double m[16];
    if (PerspectiveMatrix(m, fovy, aspect, zNear, zFar))
        MultMatrixd(m);
}

int GlContext::Build2DMipmaps(gl::Enum target, int components, int width, int height, gl::Enum format,
                              gl::Enum type, const void* data)
{
    if (width < 1 || height < 1 || !data)
        return gl::INVALID_VALUE;
    // Level 0 through TexImage2D, then halve the RGBA copy (the textures the game passes are powers of
    // two: 1 << log2 sizes in GLTextureSet::Upload 0x004C0200, so GLU's gluScaleImage step never runs).
    TexImage2D(target, 0, components, width, height, 0, format, type, data);
    const TextureObject* t = Texture(boundTexture_);
    if (!t || t->levels.empty())
        return gl::INVALID_OPERATION;
    std::vector<uint8_t> img = t->levels[0].rgba;
    int w = width, h = height, level = 0;
    const int savedAlign = unpackAlignment_;
    unpackAlignment_ = 1;
    while (w > 1 || h > 1) {
        int nw, nh;
        img = HalveRGBA(img, w, h, &nw, &nh, mipRounding_);
        w = nw;
        h = nh;
        level++;
        TexImage2D(target, level, components, w, h, 0, gl::RGBA, gl::UNSIGNED_BYTE, img.data());
    }
    unpackAlignment_ = savedAlign;
    return 0;
}

void GlContext::Sphere(double radius, int slices, int stacks)
{
    // SGI GLU gluSphere, GLU_FILL / GLU_SMOOTH / GLU_OUTSIDE without texture coordinates: one triangle
    // fan cap per pole and quad strips between (only the debug sphere list 0x004C0EE0 draws it).
    const double pi = 3.14159265358979323846;
    auto vtx = [&](double theta, double rho) {
        const double x = -std::sin(theta) * std::sin(rho);
        const double y = std::cos(theta) * std::sin(rho);
        const double z = std::cos(rho);
        Normal3f((float)x, (float)y, (float)z);
        Vertex3f((float)(x * radius), (float)(y * radius), (float)(z * radius));
    };
    const double drho = pi / stacks, dtheta = 2.0 * pi / slices;
    Begin(gl::TRIANGLE_FAN);
    Normal3f(0, 0, 1);
    Vertex3f(0, 0, (float)radius);
    for (int j = 0; j <= slices; j++)
        vtx(j == slices ? 0.0 : j * dtheta, drho);
    End();
    for (int i = 1; i < stacks - 1; i++) {
        const double rho = i * drho;
        Begin(gl::QUAD_STRIP);
        for (int j = 0; j <= slices; j++) {
            const double theta = j == slices ? 0.0 : j * dtheta;
            vtx(theta, rho);
            vtx(theta, rho + drho);
        }
        End();
    }
    Begin(gl::TRIANGLE_FAN);
    Normal3f(0, 0, -1);
    Vertex3f(0, 0, (float)-radius);
    for (int j = slices; j >= 0; j--)
        vtx(j == slices ? 0.0 : j * dtheta, pi - drho);
    End();
}

}  // namespace pmr::gfx
