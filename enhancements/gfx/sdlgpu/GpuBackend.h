// SDL_GPU backend for the GL 1.x tracker: Vulkan, Metal or Direct3D 12 through SDL3's GPU API.
//
// Frame model: draws are recorded (pipeline key, uniform blocks, vertex range, texture) and replayed in
// Flush() as one copy pass (vertices, textures) plus render passes into an offscreen colour + depth/stencil
// target at the game's resolution. Present() makes that target opaque (MakeOpaque) and scales it into the
// window's swapchain; ReadPixels() downloads it (tests, screenshots). GL clears with full masks become
// render-pass load ops; masked or scissored clears become a full-screen draw with the same masks (GL semantics).
#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include <SDL3/SDL_gpu.h>

#include "gfx/FFPipeline.h"
#include "gfx/FFState.h"

struct SDL_Window;

namespace pmr::gfx {

class GpuBackend : public IBackend {
public:
    struct Config {
        int width = 640;
        int height = 480;
        uint8_t sampleCount = 1;        // opt-in MSAA (1 = original)
        bool forceExactDepth = false;   // emulate D24 even when the device has D24S8
        bool debug = false;             // SDL_GPU debug mode / validation
        // Metal only: run the hand-written MSL (MslSource()) instead of the shadercross MSL compiled from
        // the same HLSL as SPIR-V / DXIL (the default; the tests render both and compare).
        bool handWrittenMsl = false;
    };

    // The shader formats this build can feed (for SDL_CreateGPUDevice when the game creates the device).
    static SDL_GPUShaderFormat ShaderFormats();
    // Creates a device with no window (tests). Fails (nullptr, *err set) when no backend can run the shaders.
    static std::unique_ptr<GpuBackend> CreateHeadless(const Config& cfg, std::string* err);
    // Uses an existing device (the game: the device that claimed the window).
    static std::unique_ptr<GpuBackend> Create(SDL_GPUDevice* device, const Config& cfg, std::string* err);
    ~GpuBackend() override;

    void Clear(const ClearOp& op) override;
    void Draw(const FFState& s, const Vertex* v, uint32_t count) override;
    void TextureChanging(const TextureObject& t) override;
    void TextureDeleted(uint32_t name) override;

    bool Flush();                                   // submit the recorded work
    bool ReadPixels(std::vector<uint8_t>* rgbaTopDown);   // flush, wait, download the colour target
    bool Present(SDL_Window* window);               // MakeOpaque, flush and blit into the window's swapchain
    // Sets the colour target's alpha to 1 everywhere (a full-screen draw that writes alpha only; the colours
    // stay). The game's GL window ignored destination alpha at SwapBuffers, and the game leaves alpha 0 wherever
    // it only cleared the frame (clear colour 0,0,0,0) or drew additively. A compositor that honours the
    // swapchain's alpha shows what is behind the picture there: on macOS the copyright screen and the 4:3 box
    // of the title screen came out white. Present() calls it; a caller that reads the frame back
    // as shown (ReadPixels) calls it first.
    void MakeOpaque();
    bool Resize(int width, int height);             // new offscreen size (contents undefined)

    bool ExactDepth() const { return opt_.exactDepth; }
    const char* DriverName() const;
    const char* ShaderKind() const { return shaderKind_; }   // which shader code the device runs
    SDL_GPUTextureFormat DepthFormat() const { return depthFormat_; }
    size_t PipelineCount() const { return pipelines_.size(); }
    int Width() const { return width_; }
    int Height() const { return height_; }

private:
    GpuBackend() = default;
    bool Init(SDL_GPUDevice* device, bool owns, const Config& cfg, std::string* err);
    bool CreateTargets(std::string* err);
    bool CreateShaders(std::string* err);
    SDL_GPUGraphicsPipeline* Pipeline(const PipelineKey& k);
    SDL_GPUSampler* Sampler(const TextureObject* t);
    struct GpuTex;
    GpuTex* EnsureTexture(SDL_GPUCopyPass* pass, const TextureObject& t, std::vector<SDL_GPUTransferBuffer*>* temps);
    void RecordFullScreenClear(const ClearOp& op);

    struct Cmd {
        enum Kind : uint8_t { DRAW, CLEAR } kind = DRAW;
        PipelineKey key;
        uint32_t firstVertex = 0, vertexCount = 0;
        uint32_t uniformIndex = 0;
        SDL_GPUViewport viewport{};
        SDL_Rect scissor{};
        uint8_t stencilRef = 0;
        const TextureObject* tex = nullptr;   // nullptr: white
        // CLEAR (load-op clear of the next render pass)
        uint32_t clearMask = 0;
        SDL_FColor clearColor{};
        float clearDepth = 1.0f;
        uint8_t clearStencil = 0;
    };
    struct GpuTex {
        SDL_GPUTexture* texture = nullptr;
        uint64_t generation = ~0ull;
        int width = 0, height = 0, levels = 0;
    };
    struct KeyHash {
        size_t operator()(const PipelineKey& k) const { return k.Hash(); }
    };

    SDL_GPUDevice* device_ = nullptr;
    bool ownsDevice_ = false;
    PipelineOptions opt_;
    bool debug_ = false;
    bool handWrittenMsl_ = false;
    const char* shaderKind_ = "none";
    int width_ = 0, height_ = 0;
    SDL_GPUTextureFormat colorFormat_ = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    SDL_GPUTextureFormat depthFormat_ = SDL_GPU_TEXTUREFORMAT_INVALID;
    SDL_GPUTexture* color_ = nullptr;       // single-sample colour (resolve target with MSAA)
    SDL_GPUTexture* msaaColor_ = nullptr;
    SDL_GPUTexture* depth_ = nullptr;
    SDL_GPUTexture* white_ = nullptr;
    SDL_GPUShader* vs_ = nullptr;
    SDL_GPUShader* fs_ = nullptr;
    SDL_GPUShader* fsExact_ = nullptr;
    SDL_GPUBuffer* vertexBuffer_ = nullptr;
    uint32_t vertexCapacity_ = 0;
    bool whiteUploaded_ = false;
    bool targetsInitialised_ = false;

    std::unordered_map<PipelineKey, SDL_GPUGraphicsPipeline*, KeyHash> pipelines_;
    std::unordered_map<uint32_t, SDL_GPUSampler*> samplers_;
    std::unordered_map<uint32_t, GpuTex> textures_;
    std::vector<SDL_GPUTexture*> deadTextures_;

    std::vector<Cmd> cmds_;
    std::vector<Vertex> vertices_;
    std::vector<VSUniforms> vsUniforms_;
    std::vector<FSUniforms> fsUniforms_;
};

}  // namespace pmr::gfx
