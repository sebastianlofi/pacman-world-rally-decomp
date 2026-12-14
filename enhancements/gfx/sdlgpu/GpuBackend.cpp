#include "gfx/sdlgpu/GpuBackend.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <cstring>

#include "gfx/GlMath.h"
#include "gfx/ShaderSource.h"

namespace pmr::gfx {

namespace {

SDL_GPUCompareOp CompareOp(uint8_t glFuncMinusNever) { return (SDL_GPUCompareOp)(SDL_GPU_COMPAREOP_NEVER + glFuncMinusNever); }
SDL_GPUStencilOp StencilOp(uint8_t code) { return (SDL_GPUStencilOp)(SDL_GPU_STENCILOP_KEEP + code); }
SDL_GPUBlendFactor BlendFactor(uint8_t code)
{
    if (code == BF_SRC_ALPHA_SATURATE)
        return SDL_GPU_BLENDFACTOR_SRC_ALPHA_SATURATE;
    return (SDL_GPUBlendFactor)(SDL_GPU_BLENDFACTOR_ZERO + code);
}

SDL_GPUSampleCount SampleCountEnum(uint8_t n)
{
    switch (n) {
    case 2: return SDL_GPU_SAMPLECOUNT_2;
    case 4: return SDL_GPU_SAMPLECOUNT_4;
    case 8: return SDL_GPU_SAMPLECOUNT_8;
    default: return SDL_GPU_SAMPLECOUNT_1;
    }
}

void Fail(std::string* err, const char* what)
{
    if (err) {
        *err = what;
        *err += ": ";
        *err += SDL_GetError();
    }
}

}  // namespace

SDL_GPUShaderFormat GpuBackend::ShaderFormats()
{
    // SPIR-V / DXIL / MSL compiled offline by SDL_shadercross when they match the shader text (gfx/README.md,
    // "Shaders per backend"); the hand-written MSL source always.
    return SDL_GPU_SHADERFORMAT_MSL |
           (EmbeddedShadersMatchSource() ? SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_DXIL : 0);
}

std::unique_ptr<GpuBackend> GpuBackend::CreateHeadless(const Config& cfg, std::string* err)
{
    if (!SDL_WasInit(SDL_INIT_VIDEO) && !SDL_InitSubSystem(SDL_INIT_VIDEO)) {
        Fail(err, "SDL_InitSubSystem(VIDEO)");
        return nullptr;
    }
    SDL_GPUDevice* dev = SDL_CreateGPUDevice(ShaderFormats(), cfg.debug, nullptr);
    if (!dev) {
        Fail(err, EmbeddedShadersMatchSource()
                      ? "SDL_CreateGPUDevice (SPIR-V / DXIL / MSL)"
                      : "SDL_CreateGPUDevice (MSL only: gfx/ShaderBlobs.inc is out of date, run pmr_enh_ffgl_shaders)");
        return nullptr;
    }
    std::unique_ptr<GpuBackend> b(new GpuBackend());
    if (!b->Init(dev, true, cfg, err))
        return nullptr;
    return b;
}

std::unique_ptr<GpuBackend> GpuBackend::Create(SDL_GPUDevice* device, const Config& cfg, std::string* err)
{
    std::unique_ptr<GpuBackend> b(new GpuBackend());
    if (!b->Init(device, false, cfg, err))
        return nullptr;
    return b;
}

bool GpuBackend::Init(SDL_GPUDevice* device, bool owns, const Config& cfg, std::string* err)
{
    device_ = device;
    ownsDevice_ = owns;
    debug_ = cfg.debug;
    handWrittenMsl_ = cfg.handWrittenMsl;
    width_ = cfg.width;
    height_ = cfg.height;
    const SDL_GPUSampleCount sc = SampleCountEnum(cfg.sampleCount);
    auto depthOk = [&](SDL_GPUTextureFormat f) {
        return SDL_GPUTextureSupportsFormat(device_, f, SDL_GPU_TEXTURETYPE_2D,
                                            SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET) &&
               SDL_GPUTextureSupportsSampleCount(device_, f, sc);
    };
    if (depthOk(SDL_GPU_TEXTUREFORMAT_D24_UNORM_S8_UINT)) {
        depthFormat_ = SDL_GPU_TEXTUREFORMAT_D24_UNORM_S8_UINT;   // the original's 24-bit depth + 8-bit stencil
    } else if (depthOk(SDL_GPU_TEXTUREFORMAT_D32_FLOAT_S8_UINT)) {
        depthFormat_ = SDL_GPU_TEXTUREFORMAT_D32_FLOAT_S8_UINT;
    } else {
        if (err)
            *err = "no depth-stencil format with 8 stencil bits";
        return false;
    }
    opt_.exactDepth = cfg.forceExactDepth || depthFormat_ != SDL_GPU_TEXTUREFORMAT_D24_UNORM_S8_UINT;
    opt_.sampleCount = SDL_GPUTextureSupportsSampleCount(device_, colorFormat_, sc) ? cfg.sampleCount : 1;
    if (opt_.sampleCount == 0)
        opt_.sampleCount = 1;
    return CreateShaders(err) && CreateTargets(err);
}

GpuBackend::~GpuBackend()
{
    if (!device_)
        return;
    SDL_WaitForGPUIdle(device_);
    for (auto& p : pipelines_)
        SDL_ReleaseGPUGraphicsPipeline(device_, p.second);
    for (auto& s : samplers_)
        SDL_ReleaseGPUSampler(device_, s.second);
    for (auto& t : textures_)
        SDL_ReleaseGPUTexture(device_, t.second.texture);
    for (SDL_GPUTexture* t : {color_, msaaColor_, depth_, white_})
        if (t)
            SDL_ReleaseGPUTexture(device_, t);
    if (vertexBuffer_)
        SDL_ReleaseGPUBuffer(device_, vertexBuffer_);
    for (SDL_GPUShader* s : {vs_, fs_, fsExact_})
        if (s)
            SDL_ReleaseGPUShader(device_, s);
    if (ownsDevice_)
        SDL_DestroyGPUDevice(device_);
}

const char* GpuBackend::DriverName() const { return device_ ? SDL_GetGPUDeviceDriver(device_) : "none"; }

bool GpuBackend::CreateShaders(std::string* err)
{
    // The device's format, in the order SDL prefers them: SPIR-V (Vulkan), DXIL (Direct3D 12), MSL (Metal).
    // All three are SDL_shadercross output of HlslSource(); Metal can also run the hand-written MSL.
    const SDL_GPUShaderFormat formats = SDL_GetGPUShaderFormats(device_);
    const std::string handMsl = MslSource();
    const ShaderCode hand[3] = {{(const uint8_t*)handMsl.c_str(), handMsl.size(), "ff_vs"},
                                {(const uint8_t*)handMsl.c_str(), handMsl.size(), "ff_fs"},
                                {(const uint8_t*)handMsl.c_str(), handMsl.size(), "ff_fs_exact"}};
    const ShaderSet handSet = {hand[0], hand[1], hand[2]};
    const ShaderSet* set = nullptr;
    SDL_GPUShaderFormat format = SDL_GPU_SHADERFORMAT_INVALID;
    if ((formats & SDL_GPU_SHADERFORMAT_SPIRV) && EmbeddedShaders(ShaderFormat::Spirv)) {
        set = EmbeddedShaders(ShaderFormat::Spirv);
        format = SDL_GPU_SHADERFORMAT_SPIRV;
        shaderKind_ = "SPIR-V (shadercross)";
    } else if ((formats & SDL_GPU_SHADERFORMAT_DXIL) && EmbeddedShaders(ShaderFormat::Dxil)) {
        set = EmbeddedShaders(ShaderFormat::Dxil);
        format = SDL_GPU_SHADERFORMAT_DXIL;
        shaderKind_ = "DXIL (shadercross)";
    } else if ((formats & SDL_GPU_SHADERFORMAT_MSL) && !handWrittenMsl_ && EmbeddedShaders(ShaderFormat::Msl)) {
        set = EmbeddedShaders(ShaderFormat::Msl);
        format = SDL_GPU_SHADERFORMAT_MSL;
        shaderKind_ = "MSL (shadercross)";
    } else if (formats & SDL_GPU_SHADERFORMAT_MSL) {
        set = &handSet;
        format = SDL_GPU_SHADERFORMAT_MSL;
        shaderKind_ = "MSL (hand-written)";
    } else {
        if (err)
            *err = "the device takes none of this build's shader formats (gfx/ShaderBlobs.inc out of date?)";
        return false;
    }
    auto make = [&](const ShaderCode& code, SDL_GPUShaderStage stage, Uint32 samplers) {
        SDL_GPUShaderCreateInfo ci;
        std::memset(&ci, 0, sizeof(ci));
        ci.code = code.code;
        ci.code_size = code.size;
        ci.entrypoint = code.entry;
        ci.format = format;
        ci.stage = stage;
        ci.num_samplers = samplers;
        ci.num_uniform_buffers = 1;
        return SDL_CreateGPUShader(device_, &ci);
    };
    vs_ = make(set->vs, SDL_GPU_SHADERSTAGE_VERTEX, 0);
    fs_ = make(set->fs, SDL_GPU_SHADERSTAGE_FRAGMENT, 1);
    fsExact_ = make(set->fsExact, SDL_GPU_SHADERSTAGE_FRAGMENT, 1);
    if (!vs_ || !fs_ || !fsExact_) {
        Fail(err, "SDL_CreateGPUShader");
        return false;
    }
    return true;
}

bool GpuBackend::CreateTargets(std::string* err)
{
    SDL_GPUTextureCreateInfo ci;
    std::memset(&ci, 0, sizeof(ci));
    ci.type = SDL_GPU_TEXTURETYPE_2D;
    ci.format = colorFormat_;
    ci.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
    ci.width = (Uint32)width_;
    ci.height = (Uint32)height_;
    ci.layer_count_or_depth = 1;
    ci.num_levels = 1;
    ci.sample_count = SDL_GPU_SAMPLECOUNT_1;
    color_ = SDL_CreateGPUTexture(device_, &ci);
    if (opt_.sampleCount > 1) {
        ci.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET;
        ci.sample_count = SampleCountEnum(opt_.sampleCount);
        msaaColor_ = SDL_CreateGPUTexture(device_, &ci);
    }
    ci.format = depthFormat_;
    ci.usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET;
    ci.sample_count = SampleCountEnum(opt_.sampleCount);
    depth_ = SDL_CreateGPUTexture(device_, &ci);
    if (!white_) {
        ci.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
        ci.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;
        ci.width = ci.height = 1;
        ci.sample_count = SDL_GPU_SAMPLECOUNT_1;
        white_ = SDL_CreateGPUTexture(device_, &ci);
    }
    if (!color_ || !depth_ || !white_ || (opt_.sampleCount > 1 && !msaaColor_)) {
        Fail(err, "SDL_CreateGPUTexture (targets)");
        return false;
    }
    targetsInitialised_ = false;
    return true;
}

bool GpuBackend::Resize(int width, int height)
{
    Flush();
    SDL_WaitForGPUIdle(device_);
    for (SDL_GPUTexture** t : {&color_, &msaaColor_, &depth_})
        if (*t) {
            SDL_ReleaseGPUTexture(device_, *t);
            *t = nullptr;
        }
    width_ = width;
    height_ = height;
    return CreateTargets(nullptr);
}

SDL_GPUGraphicsPipeline* GpuBackend::Pipeline(const PipelineKey& k)
{
    auto it = pipelines_.find(k);
    if (it != pipelines_.end())
        return it->second;

    SDL_GPUVertexBufferDescription vb;
    std::memset(&vb, 0, sizeof(vb));
    vb.slot = 0;
    vb.pitch = sizeof(Vertex);
    vb.input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX;
    SDL_GPUVertexAttribute attrs[4] = {
        {0, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, (Uint32)offsetof(Vertex, pos)},
        {1, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, (Uint32)offsetof(Vertex, tex)},
        {2, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, (Uint32)offsetof(Vertex, normal)},
        {3, 0, SDL_GPU_VERTEXELEMENTFORMAT_UBYTE4_NORM, (Uint32)offsetof(Vertex, color)},
    };

    SDL_GPUColorTargetDescription ct;
    std::memset(&ct, 0, sizeof(ct));
    ct.format = colorFormat_;
    ct.blend_state.enable_blend = k.blend != 0;
    ct.blend_state.src_color_blendfactor = k.blend ? BlendFactor(k.blendSrc) : SDL_GPU_BLENDFACTOR_ONE;
    ct.blend_state.dst_color_blendfactor = k.blend ? BlendFactor(k.blendDst) : SDL_GPU_BLENDFACTOR_ZERO;
    ct.blend_state.src_alpha_blendfactor = ct.blend_state.src_color_blendfactor;   // GL 1.x: one factor pair
    ct.blend_state.dst_alpha_blendfactor = ct.blend_state.dst_color_blendfactor;
    ct.blend_state.color_blend_op = SDL_GPU_BLENDOP_ADD;
    ct.blend_state.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
    ct.blend_state.enable_color_write_mask = true;
    ct.blend_state.color_write_mask = (SDL_GPUColorComponentFlags)(((k.colorMask & 1) ? SDL_GPU_COLORCOMPONENT_R : 0) |
                                                                   ((k.colorMask & 2) ? SDL_GPU_COLORCOMPONENT_G : 0) |
                                                                   ((k.colorMask & 4) ? SDL_GPU_COLORCOMPONENT_B : 0) |
                                                                   ((k.colorMask & 8) ? SDL_GPU_COLORCOMPONENT_A : 0));

    SDL_GPUGraphicsPipelineCreateInfo ci;
    std::memset(&ci, 0, sizeof(ci));
    ci.vertex_shader = vs_;
    ci.fragment_shader = k.exactDepth ? fsExact_ : fs_;
    ci.vertex_input_state.vertex_buffer_descriptions = &vb;
    ci.vertex_input_state.num_vertex_buffers = 1;
    ci.vertex_input_state.vertex_attributes = attrs;
    ci.vertex_input_state.num_vertex_attributes = 4;
    ci.primitive_type = k.prim == 0 ? SDL_GPU_PRIMITIVETYPE_POINTLIST
                        : k.prim == 1 ? SDL_GPU_PRIMITIVETYPE_LINELIST
                                      : SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    ci.rasterizer_state.fill_mode = k.fillLine ? SDL_GPU_FILLMODE_LINE : SDL_GPU_FILLMODE_FILL;
    ci.rasterizer_state.cull_mode = k.cull == 1 ? SDL_GPU_CULLMODE_FRONT : k.cull == 2 ? SDL_GPU_CULLMODE_BACK
                                                                                       : SDL_GPU_CULLMODE_NONE;
    ci.rasterizer_state.front_face = k.frontCCW ? SDL_GPU_FRONTFACE_COUNTER_CLOCKWISE : SDL_GPU_FRONTFACE_CLOCKWISE;
    ci.rasterizer_state.enable_depth_bias = k.depthBias != 0;
    ci.rasterizer_state.depth_bias_constant_factor = k.biasConstant;
    ci.rasterizer_state.depth_bias_slope_factor = k.biasSlope;
    ci.rasterizer_state.enable_depth_clip = true;   // GL clips at near / far
    ci.multisample_state.sample_count = SampleCountEnum(k.sampleCount);
    ci.depth_stencil_state.enable_depth_test = k.depthTest != 0;
    ci.depth_stencil_state.enable_depth_write = k.depthWrite != 0;
    ci.depth_stencil_state.compare_op = k.depthTest ? CompareOp(k.depthFunc) : SDL_GPU_COMPAREOP_ALWAYS;
    ci.depth_stencil_state.enable_stencil_test = k.stencilTest != 0;
    SDL_GPUStencilOpState so;
    so.fail_op = StencilOp(k.stencilFail);
    so.depth_fail_op = StencilOp(k.stencilZFail);
    so.pass_op = StencilOp(k.stencilZPass);
    so.compare_op = k.stencilTest ? CompareOp(k.stencilFunc) : SDL_GPU_COMPAREOP_ALWAYS;
    ci.depth_stencil_state.front_stencil_state = so;
    ci.depth_stencil_state.back_stencil_state = so;   // GL 1.x: one stencil state for both faces
    ci.depth_stencil_state.compare_mask = k.stencilReadMask;
    ci.depth_stencil_state.write_mask = k.stencilWriteMask;
    ci.target_info.color_target_descriptions = &ct;
    ci.target_info.num_color_targets = 1;
    ci.target_info.depth_stencil_format = depthFormat_;
    ci.target_info.has_depth_stencil_target = true;

    SDL_GPUGraphicsPipeline* p = SDL_CreateGPUGraphicsPipeline(device_, &ci);
    if (!p)
        SDL_Log("pmr gfx: SDL_CreateGPUGraphicsPipeline failed: %s", SDL_GetError());
    pipelines_[k] = p;
    return p;
}

SDL_GPUSampler* GpuBackend::Sampler(const TextureObject* t)
{
    gl::Enum minF = t ? t->minFilter : gl::NEAREST, magF = t ? t->magFilter : gl::NEAREST;
    gl::Enum ws = t ? t->wrapS : gl::REPEAT, wt = t ? t->wrapT : gl::REPEAT;
    const uint32_t key = ((minF - gl::NEAREST) & 0xFFF) | (((magF - gl::NEAREST) & 0xF) << 12) |
                         ((ws == gl::REPEAT ? 1u : 0u) << 16) | ((wt == gl::REPEAT ? 1u : 0u) << 17);
    auto it = samplers_.find(key);
    if (it != samplers_.end())
        return it->second;
    SDL_GPUSamplerCreateInfo ci;
    std::memset(&ci, 0, sizeof(ci));
    ci.mag_filter = magF == gl::NEAREST ? SDL_GPU_FILTER_NEAREST : SDL_GPU_FILTER_LINEAR;
    bool mip = true;
    switch (minF) {
    case gl::NEAREST: ci.min_filter = SDL_GPU_FILTER_NEAREST; mip = false; break;
    case gl::LINEAR: ci.min_filter = SDL_GPU_FILTER_LINEAR; mip = false; break;
    case gl::NEAREST_MIPMAP_NEAREST: ci.min_filter = SDL_GPU_FILTER_NEAREST; ci.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_NEAREST; break;
    case gl::LINEAR_MIPMAP_NEAREST: ci.min_filter = SDL_GPU_FILTER_LINEAR; ci.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_NEAREST; break;
    case gl::NEAREST_MIPMAP_LINEAR: ci.min_filter = SDL_GPU_FILTER_NEAREST; ci.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_LINEAR; break;
    default: ci.min_filter = SDL_GPU_FILTER_LINEAR; ci.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_LINEAR; break;
    }
    // GL_CLAMP is sampled as CLAMP_TO_EDGE (no border colour in SDL_GPU; gfx/README.md 2.4).
    ci.address_mode_u = ws == gl::REPEAT ? SDL_GPU_SAMPLERADDRESSMODE_REPEAT : SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    ci.address_mode_v = wt == gl::REPEAT ? SDL_GPU_SAMPLERADDRESSMODE_REPEAT : SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    ci.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_REPEAT;
    ci.min_lod = 0.0f;
    ci.max_lod = mip ? 1000.0f : 0.0f;
    SDL_GPUSampler* s = SDL_CreateGPUSampler(device_, &ci);
    samplers_[key] = s;
    return s;
}

GpuBackend::GpuTex* GpuBackend::EnsureTexture(SDL_GPUCopyPass* pass, const TextureObject& t,
                                              std::vector<SDL_GPUTransferBuffer*>* temps)
{
    GpuTex& g = textures_[t.name];
    if (g.texture && g.generation == t.generation)
        return &g;
    const int levels = t.LevelCount();
    const int w = t.levels[0].width, h = t.levels[0].height;
    if (!g.texture || g.width != w || g.height != h || g.levels != levels) {
        if (g.texture)
            SDL_ReleaseGPUTexture(device_, g.texture);
        SDL_GPUTextureCreateInfo ci;
        std::memset(&ci, 0, sizeof(ci));
        ci.type = SDL_GPU_TEXTURETYPE_2D;
        ci.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
        ci.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;
        ci.width = (Uint32)w;
        ci.height = (Uint32)h;
        ci.layer_count_or_depth = 1;
        ci.num_levels = (Uint32)levels;
        g.texture = SDL_CreateGPUTexture(device_, &ci);
        g.width = w;
        g.height = h;
        g.levels = levels;
    }
    size_t total = 0;
    for (int i = 0; i < levels; i++)
        total += t.levels[i].rgba.size();
    SDL_GPUTransferBufferCreateInfo tci;
    std::memset(&tci, 0, sizeof(tci));
    tci.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
    tci.size = (Uint32)total;
    SDL_GPUTransferBuffer* tb = SDL_CreateGPUTransferBuffer(device_, &tci);
    uint8_t* dst = (uint8_t*)SDL_MapGPUTransferBuffer(device_, tb, false);
    size_t off = 0;
    for (int i = 0; i < levels; i++) {
        std::memcpy(dst + off, t.levels[i].rgba.data(), t.levels[i].rgba.size());
        off += t.levels[i].rgba.size();
    }
    SDL_UnmapGPUTransferBuffer(device_, tb);
    off = 0;
    for (int i = 0; i < levels; i++) {
        SDL_GPUTextureTransferInfo src;
        std::memset(&src, 0, sizeof(src));
        src.transfer_buffer = tb;
        src.offset = (Uint32)off;
        SDL_GPUTextureRegion r;
        std::memset(&r, 0, sizeof(r));
        r.texture = g.texture;
        r.mip_level = (Uint32)i;
        r.w = (Uint32)t.levels[i].width;
        r.h = (Uint32)t.levels[i].height;
        r.d = 1;
        SDL_UploadToGPUTexture(pass, &src, &r, false);
        off += t.levels[i].rgba.size();
    }
    temps->push_back(tb);
    g.generation = t.generation;
    return &g;
}

void GpuBackend::TextureChanging(const TextureObject& t)
{
    for (const Cmd& c : cmds_)
        if (c.tex == &t) {
            Flush();
            return;
        }
}

void GpuBackend::TextureDeleted(uint32_t name)
{
    for (const Cmd& c : cmds_)
        if (c.tex && c.tex->name == name) {
            Flush();
            break;
        }
    auto it = textures_.find(name);
    if (it != textures_.end()) {
        SDL_ReleaseGPUTexture(device_, it->second.texture);
        textures_.erase(it);
    }
}

void GpuBackend::Draw(const FFState& s, const Vertex* v, uint32_t count)
{
    if (!count)
        return;
    const PipelineKey key = MakePipelineKey(s, opt_);
    if (key.cull == 3)
        return;   // GL_FRONT_AND_BACK culling: no polygons
    Cmd c;
    c.kind = Cmd::DRAW;
    c.key = key;
    c.firstVertex = (uint32_t)vertices_.size();
    c.vertexCount = count;
    c.uniformIndex = (uint32_t)vsUniforms_.size();
    vsUniforms_.emplace_back();
    fsUniforms_.emplace_back();
    MakeUniforms(s, opt_, &vsUniforms_.back(), &fsUniforms_.back());
    // GL window coordinates have the origin at the bottom left; SDL_GPU targets at the top left. NDC is
    // y-up in both, so only the rectangles move.
    c.viewport.x = (float)s.viewport[0];
    c.viewport.y = (float)(height_ - (s.viewport[1] + s.viewport[3]));
    c.viewport.w = (float)s.viewport[2];
    c.viewport.h = (float)s.viewport[3];
    c.viewport.min_depth = 0.0f;
    c.viewport.max_depth = 1.0f;
    if (s.scissorTest) {
        int x0 = std::max(0, s.scissor[0]), y0 = std::max(0, height_ - (s.scissor[1] + s.scissor[3]));
        int x1 = std::min(width_, s.scissor[0] + s.scissor[2]), y1 = std::min(height_, height_ - s.scissor[1]);
        c.scissor = SDL_Rect{x0, y0, std::max(0, x1 - x0), std::max(0, y1 - y0)};
        if (c.scissor.w == 0 || c.scissor.h == 0)
            return;
    } else {
        c.scissor = SDL_Rect{0, 0, width_, height_};
    }
    c.stencilRef = (uint8_t)(s.stencilRef & 0xFF);
    c.tex = (s.texturing && s.tex) ? s.tex : nullptr;
    vertices_.insert(vertices_.end(), v, v + count);
    cmds_.push_back(c);
}

void GpuBackend::Clear(const ClearOp& op)
{
    uint32_t mask = op.mask;
    const bool anyColor = op.colorMask[0] || op.colorMask[1] || op.colorMask[2] || op.colorMask[3];
    if (!anyColor)
        mask &= ~gl::COLOR_BUFFER_BIT;
    if (!op.depthMask)
        mask &= ~gl::DEPTH_BUFFER_BIT;
    if ((op.stencilWriteMask & 0xFF) == 0)
        mask &= ~gl::STENCIL_BUFFER_BIT;
    if (!mask)
        return;
    const bool partialColor = (mask & gl::COLOR_BUFFER_BIT) &&
                              !(op.colorMask[0] && op.colorMask[1] && op.colorMask[2] && op.colorMask[3]);
    const bool partialStencil = (mask & gl::STENCIL_BUFFER_BIT) && (op.stencilWriteMask & 0xFF) != 0xFF;
    const bool partialRect = op.scissorTest && (op.scissor[0] > 0 || op.scissor[1] > 0 ||
                                                op.scissor[0] + op.scissor[2] < width_ ||
                                                op.scissor[1] + op.scissor[3] < height_);
    if (partialColor || partialStencil || partialRect) {
        ClearOp q = op;
        q.mask = mask;
        RecordFullScreenClear(q);
        return;
    }
    Cmd c;
    c.kind = Cmd::CLEAR;
    c.clearMask = mask;
    c.clearColor = SDL_FColor{op.color.x, op.color.y, op.color.z, op.color.w};
    c.clearDepth = (float)op.depth;
    c.clearStencil = (uint8_t)(op.stencil & 0xFF);
    cmds_.push_back(c);
}

void GpuBackend::RecordFullScreenClear(const ClearOp& op)
{
    FFState q;
    MatIdentity(q.modelview);
    MatIdentity(q.projection);
    MatIdentity(q.texture);
    MatIdentity(q.mvpRows);
    std::memset(q.normalMatrix, 0, sizeof(q.normalMatrix));
    q.normalMatrix[0] = q.normalMatrix[4] = q.normalMatrix[8] = 1.0f;
    q.prim = Prim::Triangles;
    q.viewport[0] = 0; q.viewport[1] = 0; q.viewport[2] = width_; q.viewport[3] = height_;
    q.scissorTest = op.scissorTest;
    std::memcpy(q.scissor, op.scissor, sizeof(q.scissor));
    for (int i = 0; i < 4; i++)
        q.colorMask[i] = (op.mask & gl::COLOR_BUFFER_BIT) ? op.colorMask[i] : false;
    q.depthTest = (op.mask & gl::DEPTH_BUFFER_BIT) != 0;
    q.depthFunc = gl::ALWAYS;
    q.depthMask = true;
    q.stencilTest = (op.mask & gl::STENCIL_BUFFER_BIT) != 0;
    q.stencilFunc = gl::ALWAYS;
    q.stencilRef = op.stencil;
    q.stencilZPass = gl::REPLACE_OP;
    q.stencilWriteMask = op.stencilWriteMask;
    const float z = (float)(2.0 * op.depth - 1.0);
    Vertex v[6];
    const float xy[6][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, -1}, {1, 1}, {-1, 1}};
    for (int i = 0; i < 6; i++) {
        std::memset(&v[i], 0, sizeof(Vertex));
        v[i].pos[0] = xy[i][0]; v[i].pos[1] = xy[i][1]; v[i].pos[2] = z; v[i].pos[3] = 1;
        v[i].tex[3] = 1;
        for (int k = 0; k < 4; k++)
            v[i].color[k] = (uint8_t)std::lround(std::min(1.0f, std::max(0.0f, (&op.color.x)[k])) * 255.0f);
    }
    Draw(q, v, 6);
}

bool GpuBackend::Flush()
{
    if (cmds_.empty() && whiteUploaded_ && targetsInitialised_)
        return true;
    SDL_GPUCommandBuffer* cb = SDL_AcquireGPUCommandBuffer(device_);
    if (!cb)
        return false;
    std::vector<SDL_GPUTransferBuffer*> temps;

    SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(cb);
    if (!whiteUploaded_) {
        SDL_GPUTransferBufferCreateInfo tci{SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, 4, 0};
        SDL_GPUTransferBuffer* tb = SDL_CreateGPUTransferBuffer(device_, &tci);
        uint8_t* p = (uint8_t*)SDL_MapGPUTransferBuffer(device_, tb, false);
        p[0] = p[1] = p[2] = p[3] = 255;
        SDL_UnmapGPUTransferBuffer(device_, tb);
        SDL_GPUTextureTransferInfo src{tb, 0, 0, 0};
        SDL_GPUTextureRegion r;
        std::memset(&r, 0, sizeof(r));
        r.texture = white_;
        r.w = r.h = r.d = 1;
        SDL_UploadToGPUTexture(copy, &src, &r, false);
        temps.push_back(tb);
        whiteUploaded_ = true;
    }
    if (!vertices_.empty()) {
        const uint32_t bytes = (uint32_t)(vertices_.size() * sizeof(Vertex));
        if (bytes > vertexCapacity_) {
            if (vertexBuffer_)
                SDL_ReleaseGPUBuffer(device_, vertexBuffer_);
            vertexCapacity_ = std::max(bytes, vertexCapacity_ * 2);
            SDL_GPUBufferCreateInfo bci{SDL_GPU_BUFFERUSAGE_VERTEX, vertexCapacity_, 0};
            vertexBuffer_ = SDL_CreateGPUBuffer(device_, &bci);
        }
        SDL_GPUTransferBufferCreateInfo tci{SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, bytes, 0};
        SDL_GPUTransferBuffer* tb = SDL_CreateGPUTransferBuffer(device_, &tci);
        void* p = SDL_MapGPUTransferBuffer(device_, tb, false);
        std::memcpy(p, vertices_.data(), bytes);
        SDL_UnmapGPUTransferBuffer(device_, tb);
        SDL_GPUTransferBufferLocation src{tb, 0};
        SDL_GPUBufferRegion dst{vertexBuffer_, 0, bytes};
        SDL_UploadToGPUBuffer(copy, &src, &dst, false);
        temps.push_back(tb);
    }
    for (const Cmd& c : cmds_)
        if (c.kind == Cmd::DRAW && c.tex)
            EnsureTexture(copy, *c.tex, &temps);
    SDL_EndGPUCopyPass(copy);

    SDL_GPURenderPass* pass = nullptr;
    uint32_t pendingClear = targetsInitialised_ ? 0 : (gl::COLOR_BUFFER_BIT | gl::DEPTH_BUFFER_BIT | gl::STENCIL_BUFFER_BIT);
    SDL_FColor clearColor{0, 0, 0, 0};
    float clearDepth = 1.0f;
    uint8_t clearStencil = 0;
    SDL_GPUGraphicsPipeline* curPipe = nullptr;
    SDL_GPUViewport curVp{};
    SDL_Rect curSc{};
    int curStencil = -1;
    SDL_GPUTexture* curTex = nullptr;
    SDL_GPUSampler* curSmp = nullptr;
    bool haveState = false;

    auto beginPass = [&]() {
        SDL_GPUColorTargetInfo ct;
        std::memset(&ct, 0, sizeof(ct));
        ct.texture = msaaColor_ ? msaaColor_ : color_;
        ct.load_op = (pendingClear & gl::COLOR_BUFFER_BIT) ? SDL_GPU_LOADOP_CLEAR : SDL_GPU_LOADOP_LOAD;
        ct.clear_color = clearColor;
        if (msaaColor_) {
            ct.store_op = SDL_GPU_STOREOP_RESOLVE_AND_STORE;
            ct.resolve_texture = color_;
        } else {
            ct.store_op = SDL_GPU_STOREOP_STORE;
        }
        SDL_GPUDepthStencilTargetInfo ds;
        std::memset(&ds, 0, sizeof(ds));
        ds.texture = depth_;
        ds.load_op = (pendingClear & gl::DEPTH_BUFFER_BIT) ? SDL_GPU_LOADOP_CLEAR : SDL_GPU_LOADOP_LOAD;
        ds.store_op = SDL_GPU_STOREOP_STORE;
        ds.stencil_load_op = (pendingClear & gl::STENCIL_BUFFER_BIT) ? SDL_GPU_LOADOP_CLEAR : SDL_GPU_LOADOP_LOAD;
        ds.stencil_store_op = SDL_GPU_STOREOP_STORE;
        ds.clear_depth = clearDepth;
        ds.clear_stencil = clearStencil;
        pass = SDL_BeginGPURenderPass(cb, &ct, 1, &ds);
        pendingClear = 0;
        targetsInitialised_ = true;
        haveState = false;
        curPipe = nullptr;
        curTex = nullptr;
        curSmp = nullptr;
        curStencil = -1;
        if (vertexBuffer_) {
            SDL_GPUBufferBinding vbind{vertexBuffer_, 0};
            SDL_BindGPUVertexBuffers(pass, 0, &vbind, 1);
        }
    };

    for (size_t ci = 0; ci < cmds_.size(); ci++) {
        const Cmd& c = cmds_[ci];
        if (c.kind == Cmd::CLEAR) {
            if (pass) {
                SDL_EndGPURenderPass(pass);
                pass = nullptr;
            }
            pendingClear |= c.clearMask;
            if (c.clearMask & gl::COLOR_BUFFER_BIT)
                clearColor = c.clearColor;
            if (c.clearMask & gl::DEPTH_BUFFER_BIT)
                clearDepth = c.clearDepth;
            if (c.clearMask & gl::STENCIL_BUFFER_BIT)
                clearStencil = c.clearStencil;
            continue;
        }
        SDL_GPUGraphicsPipeline* pipe = Pipeline(c.key);
        if (!pipe)
            continue;
        if (!pass)
            beginPass();
        if (pipe != curPipe) {
            SDL_BindGPUGraphicsPipeline(pass, pipe);
            curPipe = pipe;
        }
        if (!haveState || std::memcmp(&curVp, &c.viewport, sizeof(curVp)) != 0) {
            SDL_SetGPUViewport(pass, &c.viewport);
            curVp = c.viewport;
        }
        if (!haveState || std::memcmp(&curSc, &c.scissor, sizeof(curSc)) != 0) {
            SDL_SetGPUScissor(pass, &c.scissor);
            curSc = c.scissor;
        }
        haveState = true;
        if (curStencil != c.stencilRef) {
            SDL_SetGPUStencilReference(pass, c.stencilRef);
            curStencil = c.stencilRef;
        }
        SDL_GPUTexture* tex = c.tex ? textures_[c.tex->name].texture : white_;
        SDL_GPUSampler* smp = Sampler(c.tex);
        if (tex != curTex || smp != curSmp) {
            SDL_GPUTextureSamplerBinding tsb{tex, smp};
            SDL_BindGPUFragmentSamplers(pass, 0, &tsb, 1);
            curTex = tex;
            curSmp = smp;
        }
        SDL_PushGPUVertexUniformData(cb, 0, &vsUniforms_[c.uniformIndex], sizeof(VSUniforms));
        SDL_PushGPUFragmentUniformData(cb, 0, &fsUniforms_[c.uniformIndex], sizeof(FSUniforms));
        SDL_DrawGPUPrimitives(pass, c.vertexCount, 1, c.firstVertex, 0);
    }
    if (!pass && pendingClear)
        beginPass();   // clears with no draw after them
    if (pass)
        SDL_EndGPURenderPass(pass);
    const bool ok = SDL_SubmitGPUCommandBuffer(cb);
    for (SDL_GPUTransferBuffer* tb : temps)
        SDL_ReleaseGPUTransferBuffer(device_, tb);
    cmds_.clear();
    vertices_.clear();
    vsUniforms_.clear();
    fsUniforms_.clear();
    return ok;
}

bool GpuBackend::ReadPixels(std::vector<uint8_t>* out)
{
    if (!Flush())
        return false;
    const uint32_t bytes = (uint32_t)(width_ * height_ * 4);
    SDL_GPUTransferBufferCreateInfo tci{SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD, bytes, 0};
    SDL_GPUTransferBuffer* tb = SDL_CreateGPUTransferBuffer(device_, &tci);
    SDL_GPUCommandBuffer* cb = SDL_AcquireGPUCommandBuffer(device_);
    SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(cb);
    SDL_GPUTextureRegion r;
    std::memset(&r, 0, sizeof(r));
    r.texture = color_;
    r.w = (Uint32)width_;
    r.h = (Uint32)height_;
    r.d = 1;
    SDL_GPUTextureTransferInfo dst{tb, 0, (Uint32)width_, (Uint32)height_};
    SDL_DownloadFromGPUTexture(copy, &r, &dst);
    SDL_EndGPUCopyPass(copy);
    SDL_GPUFence* fence = SDL_SubmitGPUCommandBufferAndAcquireFence(cb);
    if (!fence) {
        SDL_ReleaseGPUTransferBuffer(device_, tb);
        return false;
    }
    SDL_WaitForGPUFences(device_, true, &fence, 1);
    SDL_ReleaseGPUFence(device_, fence);
    const uint8_t* p = (const uint8_t*)SDL_MapGPUTransferBuffer(device_, tb, false);
    out->assign(p, p + bytes);
    SDL_UnmapGPUTransferBuffer(device_, tb);
    SDL_ReleaseGPUTransferBuffer(device_, tb);
    return true;
}

void GpuBackend::MakeOpaque()
{
    ClearOp op;
    op.mask = gl::COLOR_BUFFER_BIT;
    op.color = Vec4{0.0f, 0.0f, 0.0f, 1.0f};
    op.colorMask[0] = op.colorMask[1] = op.colorMask[2] = false;
    op.colorMask[3] = true;
    op.scissorTest = false;
    RecordFullScreenClear(op);   // (not Clear: an alpha-only clear is always the full-screen draw)
}

bool GpuBackend::Present(SDL_Window* window)
{
    MakeOpaque();
    if (!Flush())
        return false;
    SDL_GPUCommandBuffer* cb = SDL_AcquireGPUCommandBuffer(device_);
    if (!cb)
        return false;
    SDL_GPUTexture* swap = nullptr;
    Uint32 sw = 0, sh = 0;
    if (!SDL_WaitAndAcquireGPUSwapchainTexture(cb, window, &swap, &sw, &sh) || !swap) {
        SDL_CancelGPUCommandBuffer(cb);
        return false;
    }
    SDL_GPUBlitInfo bi;
    std::memset(&bi, 0, sizeof(bi));
    bi.source.texture = color_;
    bi.source.w = (Uint32)width_;
    bi.source.h = (Uint32)height_;
    bi.destination.texture = swap;
    bi.destination.w = sw;
    bi.destination.h = sh;
    bi.load_op = SDL_GPU_LOADOP_DONT_CARE;
    bi.filter = (sw == (Uint32)width_ && sh == (Uint32)height_) ? SDL_GPU_FILTER_NEAREST : SDL_GPU_FILTER_LINEAR;
    SDL_BlitGPUTexture(cb, &bi);
    return SDL_SubmitGPUCommandBuffer(cb);
}

}  // namespace pmr::gfx
