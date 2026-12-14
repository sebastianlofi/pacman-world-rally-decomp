# Modern renderer: the game's OpenGL 1.x on SDL_GPU

The native builds draw through SDL3's GPU API (Vulkan; Metal on macOS; Direct3D 12
as the Windows fallback) instead of the game's OpenGL 1.x fixed-function path. It must look the same as
the original: same depth precision, ranges, near / far, depth functions, polygon offset, draw order,
per-vertex (Gouraud) lighting, fixed-function fog / alpha test / blending, texture filtering and mipmaps.
Improvements (MSAA, higher precision) are opt-in settings only.

What it is, tested headless on macOS (Metal) and Linux (Vulkan: RADV, lavapipe): a
GL 1.x state tracker that takes exactly the calls the game makes, a pipeline cache, one vertex and one fragment
shader that compute the fixed-function stages (precompiled to SPIR-V, DXIL and MSL by SDL_shadercross), an
SDL_GPU backend, the opengl32 entry points as a link-level shim, and a software implementation of the GL 1.x
math that the GPU output is compared with pixel by pixel. The native game links the shim in place of
opengl32; the device, caps and present go through hook set 02 (`gl-context`). Direct3D 12 has not been run
(the DXIL is built and signed, never executed).

| File | What |
| --- | --- |
| [GlEnums.h](GlEnums.h) | the GL / NV enum values used |
| [FFState.h](FFState.h) | `FFState` (everything a draw's fixed-function state resolves to), `Vertex` (48 bytes), `TextureObject`, `IBackend` |
| [GlContext.h](GlContext.h) / .cpp | the GL 1.x state tracker and command recorder (immediate mode, arrays, matrices, lights, textures, NV programs) |
| [GlMath.h](GlMath.h) / .cpp | GL matrix math, glOrtho / glFrustum / gluPerspective matrices, mipmap halving |
| [FFPipeline.h](FFPipeline.h) / .cpp | `FFState` -> `PipelineKey` (cached pipeline objects) + uniform blocks |
| [ShaderSource.h](ShaderSource.h) / .cpp | the fixed-function shaders: one body (MSL / HLSL common subset) + MSL and HLSL entry points |
| [ShaderBlobs.inc](ShaderBlobs.inc) / [ShaderBlobs.cpp](ShaderBlobs.cpp), [sdlgpu/make_shaders.cpp](sdlgpu/make_shaders.cpp) | the HLSL precompiled by SDL_shadercross to SPIR-V / DXIL / MSL (generated, committed; section 2.5) and its packer |
| [sdlgpu/GpuBackend.h](sdlgpu/GpuBackend.h) / .cpp | SDL_GPU backend: targets, pipeline / sampler / texture caches, frame recording, present, readback |
| [RefRaster.h](RefRaster.h) / .cpp | software GL 1.x pipeline (the test oracle), written from the specification |
| [glshim/GlShim.h](glshim/GlShim.h) / .cpp | the 67 opengl32 imports (+ WGL, + the NV procs of `wglGetProcAddress`) with C linkage on a `GlContext` |
| `Glu.h`, `GluApi.cpp` | the shared GLU replacement (separate work, library `pmr_enh_glu`): the 5 glu32 imports, drawing through gl* entry points |
| [../renderer.cmake](../renderer.cmake) | targets `pmr_enh_ffgl`, `pmr_enh_ffgl_shim`, `pmr_enh_ffgl_sdlgpu`, tests |
| [../tests/test_gfx.cpp](../tests/test_gfx.cpp), [test_gfx_gpu.cpp](../tests/test_gfx_gpu.cpp), [gfx_scenes.h](../tests/gfx_scenes.h) | tests (below) |

---

## 1. What the game does with OpenGL (inventory)

Names are the decomp's (PSP names where known); the address is the stable key. PMR.exe imports 67
functions from opengl32.dll and 5 from glu32.dll (`config/import_hints.tsv` in the decomp). The
NV_vertex_program, register-combiner, ARB multitexture / multisample / pixel-format and texture-compression
procs are fetched with `wglGetProcAddress`, but only the NV_vertex_program ones are ever called.

### 1.1 Call sites by class

| Class / function (address, decomp file) | GL calls | What it does |
| --- | --- | --- |
| `GLCaps4B8200::Probe` 0x004B8200 (`big34/gs_big34.cpp`) | wglCreateContext / MakeCurrent / DeleteContext, glGetString, wglGetProcAddress, glGetFloatv(MAX_ANISOTROPY), glGetIntegerv(MAX_TEXTURE_UNITS) | throw-away window + context; extension list; NV program procs (missing -> `InitSoftwareShaders` 0x004F3650 path); multitexture / combiners / compression procs stored, never called |
| `Display4BF480::Init` 0x004BF480 (`big34/gs_big34.cpp`) | wglCreateContext, wglMakeCurrent, glShadeModel(SMOOTH), glClearColor(0), glClearDepth(1), glEnable(DEPTH_TEST), glDepthFunc(LEQUAL), glMatrixMode, glPixelStorei(UNPACK_ALIGNMENT, 1), glHint(PERSPECTIVE_CORRECTION, NICEST), glViewport | window, pixel format **32 bpp: 24-bit depth, 8-bit stencil, 8-bit alpha** (16 bpp fallback: 16-bit depth, no stencil), default state, five views |
| `Display_PC::_SwapBuffers` 0x004BF2E0 (`range4/unit_004BC000.cpp`, `C4BF2E0::Select`) | SwapBuffers (gdi32), then `_ClearBuffer` | end of frame |
| `Display_PC::_ClearBuffer` 0x004C3080 | glClear(COLOR \| DEPTH \| STENCIL) | start of frame |
| `Display_PC::SetBackgroundColor` 0x004C30B0 | glClearColor | |
| `Display_PC::SetFocus` 0x004BF460, `~GLDisplay4BF350` 0x004BF350 | wglMakeCurrent, glClear(0x4100) x2 + SwapBuffers, wglDeleteContext | |
| `RenderStateManager_PC` vtable 0x005023B0 (`agents/b10_render.cpp`) | glEnable / glDisable(BLEND, LIGHTING, DEPTH_TEST, CULL_FACE, FOG), glDepthFunc, glDepthMask, glColorMask, glCullFace | cached setters; `Event_BeginScene` 0x004C2F40 resets every scene: blend mode 0, blend off, lighting off, colour writes on, **depth "ZCMP 0" = GL_LESS**, depth writes on, depth test on, cull CW (= glCullFace(BACK)), fog off, no lights, no texture, alpha ref 0x80 |
| `_SetZBufferCmp` 0x004C28E0 | glDepthFunc | game value -> GL: 0 LESS, 1 LEQUAL, 2 EQUAL, 3 GREATER, 4 GEQUAL, 5 NOTEQUAL, 6 NEVER (ALWAYS never used) |
| `_SetBlendMode` 0x004C2A20 (slot 6; `range4b/unit_004C0000b.cpp` `FogBlend4C2A20::SetMode`) | glBlendFunc, glFogfv(FOG_COLOR) | mode 0 / 1 / 4: ONE, ZERO, fog = view fog colour; **2: SRC_ALPHA, ONE (additive), fog black**; 3: ZERO, ONE_MINUS_SRC_COLOR, fog black; 5 / 6: SRC_ALPHA, ONE_MINUS_SRC_ALPHA, fog colour |
| `_SetLightStates` 0x004C2B30 (slot 15, `LightState4C2B30::SetLights`) | glPushMatrix, glLoadMatrixf(view), glLightfv, glLightModelfv, glEnable / glDisable(LIGHTi), glPopMatrix | type 0 directional (diffuse + position w = 0), 1 point (ambient black, diffuse, position w = 1, LINEAR_ATTENUATION from `{0.0, 0.25}` -> **0**: GL reads one value), 3 ambient (LIGHT_MODEL_AMBIENT), 2 off; LIGHT0..7, the rest disabled. Positions in eye space (view matrix loaded) |
| `Viewport_PC` vtable 0x00502464 (`agents/b10_viewport.cpp`) `_Activate` 0x004C4940 | glViewport, glScissor | GL y = display height - top - height. **GL_SCISSOR_TEST is never enabled**: glScissor has no effect |
| `_SetFogMode` 0x004C49C0 | glFogfv, glFogi, glFogf, glClearColor | fog colour also becomes the clear colour (black without fog); LINEAR start / end, EXP / EXP2 with `m_fogStart` as density |
| `_SetWorldMatrix` 0x004C3130 (`range4/unit_004BC000.cpp`) | glLoadMatrixf (through the IAT) | modelview = world x camera multiplied on the CPU, MVP kept for the CPU |
| `_SetProjectionMatrix` 0x004C4B20 | glLoadIdentity, glOrtho or gluPerspective, glGetFloatv(PROJECTION_MATRIX), glLoadMatrixf | perspective from `atan(1 / m_d4) * 114.59` degrees; then **m[10] and m[11] negated**: the game's eye space looks down +z (left-handed) |
| `_EnableOrthoMode` 0x004C4C30 | glOrtho(left, right, bottom, top, 0, far), glLoadIdentity | 2D: y down, z = 0 vertices lie exactly on the near plane |
| `TextureManager_PC` vtable 0x00502068: `GLTextureSet::Upload` 0x004C0200 (`range4/gs_range4.cpp`) | glGenTextures, glBindTexture, glTexParameteri, glTexImage2D, gluBuild2DMipmaps, glTexEnvf, glEnable(TEXTURE_2D) | RGB / RGBA 8-bit; DXT1 / DXT5 decompressed on the CPU; MAG_FILTER always LINEAR; MIN_FILTER from `_SetFilter` 0x004C3260 (0 NEAREST, 1 NEAREST_MIPMAP_NEAREST, 2 NEAREST_MIPMAP_LINEAR, 3 = 4 (falls through) LINEAR_MIPMAP_NEAREST, 5 LINEAR_MIPMAP_LINEAR); stored mip levels or gluBuild2DMipmaps; **GL_TEXTURE_ENV_MODE is set after every upload** (unit state, not per texture) |
| `_SetTexture` 0x004C0560, `_DestroyTexture` 0x004C0510 | glBindTexture, glEnable / glDisable(TEXTURE_2D), glDeleteTextures | id >= 0xFFFE = no texture |
| `C4C3220::ApplyWrap` 0x004C3220 (`SetClamp` 0x004BA230) | glTexParameteri(WRAP_S / T, CLAMP or REPEAT) | per texture object; DrawQuads sets it from the poly flags and resets it after |
| `ShaderManager_GL` vtable 0x005020B0 (`_GL_EXT` 0x00502128, `_GL_NV` 0x00502338) `_Draw_Base` 0x004C19F0 | glColor4ubv, glEnable/DisableClientState, glVertex / TexCoord / ColorPointer, glDrawArrays (`DrawPrim` 0x004C0900), glMatrixMode, glPopMatrix | unlit meshes; vertex colours or the material colour; scrolling-texture matrix (0x004C0DD0) |
| `_Draw_Light` 0x004C1B60 | + glEnable(COLOR_MATERIAL), glColorMaterial(FRONT, AMBIENT_AND_DIFFUSE), glNormalPointer | lit meshes. Material-colour branch: colour material on, glColor(diffuse), draw, **glColor(white) while still on**, off. Vertex-colour branch: colour material **off** -> lighting ignores the vertex colours and uses the material, which GL keeps at the last tracked value (white after the first material-colour draw; GL's default 0.2 / 0.8 before) |
| `_Draw_SphereMap` 0x004C1D50 | glTexGeni(S / T, SPHERE_MAP), glEnable(TEXTURE_GEN_S / T), texture matrix = camera rotation with the y column negated (+ scroll) | env-map second pass: **same geometry again with depth "ZCMP 1" = LEQUAL**, blend mode 2 (additive) or 0 |
| `MeshRenderer DrawPrimAlpha` 0x004C1320 | glAlphaFunc(GREATER, 0.7), glEnable / glDisable(ALPHA_TEST) | alpha-flagged materials: pass 1 depth only (colour writes off) with the alpha test, pass 2 blended with LEQUAL and no depth writes |
| `_Draw_Skin` 0x004C11D0 | (via slot 6) | CPU skinning into two 10,000-vertex buffers, then the normal path |
| `_Begin_Shadow` 0x004C0680 / `_End_Shadow` 0x004C06D0 (`agents/w3_shader_gl.cpp`) | glEnable(STENCIL_TEST), glColorMask, glStencilFunc, glStencilOp, glColor4ub, glBegin(QUADS), glVertex3i | shadows: depth writes off, LEQUAL, stencil ALWAYS 1; end: screen quad at z = -1000 in ortho, black alpha 0x40, blend mode 5, stencil NOTEQUAL 0 |
| `_Draw_Shadow` 0x004C0D10 (`agents/m3_004C0A60.cpp`) | glStencilOp | **z-fail**: cull front + INCR on depth fail, cull back + DECR on depth fail (INCR / DECR saturate) |
| `ShaderManager_GL_NV` `_InitShadowShader` 0x004C2540, `Shadow4C2740::DrawVolume` 0x004C2740 | glEnable(VERTEX_PROGRAM_NV), NV program procs, glEnable/DisableClientState(VERTEX_ATTRIB_ARRAY0/1_NV), glDrawArrays | !!VP1.0 program: vertices whose normal faces away from the light (N . L >= c[31].y = 1e-5) move c[31].x = 100 units along the light direction; light in object space in c[30]; output = tracked MVP x position (w ends up 1 + 1e-5) |
| `ShaderManager_GL_EXT` 0x004C23F0 / 0x004C2050, `C4C2450::BuildShader` 0x004C20A0 / `DrawLit` 0x004C2450 | EXT_vertex_shader procs | the same extrusion for ATI cards; its last swizzle passes `1` (not an EXT enum), so GL rejects it and w stays as computed |
| `ShaderManager_GL` debug / effects: `_Draw_WireFrame` 0x004C1100, `_Draw3DLines` 0x004C0E70, `LineBatch4C09C0::Draw` 0x004C09C0, `DrawSpheres` 0x004C0EE0 (gluSphere), `DrawBoxes` 0x004C13F0, `_Draw3DSprites` 0x004C15E0 (texture 6 twice, second pass alpha-tested), `_DrawGroupTriFlat / TriShaded / QuadFlat` 0x004C0B30 / 0x004C0BB0 / 0x004C0C40, `DrawTriangles` 0x004C0A60 | glPolygonMode(LINE), glBegin(LINES / TRIANGLES / QUADS), glVertex3fv, glColor3ubv / 4ubv, glTexCoord2f, glDrawElements(TRIANGLES, u16) | |
| `Gfx::Interface` PC overrides (`range4/unit_004C0000.cpp`): `DrawLines` 0x004BF8C0, `DrawRects` 0x004BF9E0, `DrawQuads` 0x004BFC90, `DrawFan` 0x004BFF30 | glBegin(LINES / QUADS / TRIANGLE_FAN), glColor4ubv, glTexCoord2f(v), glVertex2f / 2fv / 2i | the HUD / menus: logical 640x480 coordinates x view scale + origin; glyphs as integer rects |
| Draw order: `ShaderManager::_DrawScene` 0x004C46C0, buckets 0x004C3DC0, layers 0x004C3ED0, view lists 0x004C3C70, alpha list 0x004C3E50, batches `_DrawPrimGroupsView` 0x004C3FE0, `_DrawMiscItems_Post` 0x004C4150 | (state setters) | per view: opaque, alpha, shadows; then prim groups, then FX lines, sprites (cull off), lines, ortho 2D |

### 1.2 The state model in use

- **Enabled at some point:** DEPTH_TEST, CULL_FACE, BLEND, ALPHA_TEST, FOG, LIGHTING, LIGHT0..7, COLOR_MATERIAL,
  TEXTURE_2D, TEXTURE_GEN_S / T, STENCIL_TEST, VERTEX_PROGRAM_NV (or VERTEX_SHADER_EXT).
- **Never used:** polygon offset (no glPolygonOffset import), scissor test, NORMALIZE / RESCALE_NORMAL (normals
  are not renormalised: scaled world matrices change lighting, as in the original), two-sided lighting, local
  viewer, material specular / glMaterial (the material only changes through COLOR_MATERIAL), flat shading,
  multitexture, register combiners, dithering control (GL default on), glDepthRange, user clip planes.
- **Depth:** 24-bit with 8-bit stencil, range [0, 1], clear 1.0; functions LESS (default per scene) and LEQUAL
  (multi-pass); near / far per view from the game.
- **Vertex formats:** immediate mode (2D: position x scale + origin, RGBA8, uv; 3D records of 0x40 / 0x50 bytes;
  lines); arrays: positions float3 stride 12, normals float3 stride 12, uv float2 stride 8, colours RGBA8 stride 4;
  NV attributes 0 / 1 float3; indices u16.
- **Matrices:** modelview = world x camera (CPU), lights with the view matrix; projection from gluPerspective
  with the z row negated; ortho for 2D (y down) and the shadow quad; texture matrix for scrolling and env maps.

---

## 2. Design

### 2.1 Where it hooks

The draw code stays as it is. The enhanced build **links a replacement for opengl32** (library
`pmr_enh_ffgl_shim`: all 67 imports under their GL names, on top of a `GlContext`) and the shared GLU
replacement for glu32 (`pmr_enh_glu`, which draws through `ShimGetProcAddress`). That is the same
approach as the network stub (net/RtimeStub.cpp): no edit at any of the ~70 call sites, and the GL
semantics are emulated once, behind an interface that is a public specification and can be tested
against a reference implementation.

Class-level hooks are only needed where the GL context's *life cycle* is involved (patches still to be
written, all small):

| Hook | Where | What |
| --- | --- | --- |
| `gfx-device` | `Display4BF480::Init` 0x004BF480 (already replaced by patch 02's `hooks::CreateGameWindow`) | create the SDL_GPU device, claim the window, `GpuBackend::Create`, a `GlContext` on it, `SetShimContext`; the default-state GL calls after it run unchanged |
| `gfx-caps` | `GLCaps4B8200::Probe` 0x004B8200 | skip the throw-away Win32 window; caps = stencil yes, NV programs yes (the procs come from the shim's `wglGetProcAddress`), no S3TC / multisample / multitexture (the paths the game draws with anyway) |
| `gfx-present` | `Display_PC::_SwapBuffers` 0x004BF2E0 | `GpuBackend::Present(window)` instead of SwapBuffers, then `_ClearBuffer` as before |
| `display-resize` | `EnhApplyDisplayResize` (patch 02) | `GpuBackend::Resize` with the new back-buffer size |
| `gfx-shutdown` | `~GLDisplay4BF350` 0x004BF350 | destroy backend / device |

Why not replace the Gfx classes (`RenderStateManager_PC`, `Viewport_PC`, `ShaderManager_GL*`, ...) with
SDL_GPU subclasses: the look depends on GL's global-state interplay across those classes (the colour material
left white, the fog colour switched by the blend mode, texture env written by uploads, wrap modes left on
texture objects, default material until first tracked). A class-level port would have to re-derive each of
those by hand in ~60 functions; the emulation gets them from the GL rules, verified once. A class-level fast
path stays possible later for performance (e.g. `SetArrays` 0x004C0830 meshes into persistent GPU buffers).

On Windows the decomp declares the GL functions `__declspec(dllimport)`: the enhanced build either compiles
with dllimport removed (the compat header needed for macOS / Linux anyway) or defines the `__imp__glEnable@4`
pointers to the shim's functions.

### 2.2 Architecture

```
game draw code --gl*--> GlShim --> GlContext (GL 1.x state tracker + recorder)
                                      | FFState snapshot + object-space vertices (quads / strips / fans -> lists)
                                      v
                       IBackend:  GpuBackend (SDL_GPU)        RefRaster (software GL 1.x, tests)
                                   PipelineKey -> pipeline cache
                                   VSUniforms / FSUniforms -> one uber vertex + fragment shader
```

- `GlContext` keeps GL's state exactly as GL defines it (sticky, global, per texture object where GL says so)
  and resolves a draw's `FFState`: eye-space lights, normal matrix, MVP rows, texture completeness, the
  effective polygon-offset enable, the bound NV program kind.
- **Pipeline key** = the state modern APIs bake into pipeline objects: topology, fill mode, cull face / front face,
  depth test / write / function, stencil function / ops / masks, blend factors, colour mask, depth bias,
  sample count, exact-depth variant. Disabled stages are normalised so they do not multiply pipelines (the four
  test scenes need 10 pipelines).
- **Uniforms** = everything the fixed-function stages compute: matrices, lights, material, colour-material mode,
  texgen, texture env, fog, alpha test, NV program parameters. One vertex shader and one fragment shader read
  them for every state. Besides avoiding a permutation explosion, this is what makes multi-pass rendering
  depth-invariant: every fixed-function draw computes its position with the same compiled instructions, so the
  game's LEQUAL re-draws (env maps, alpha two-pass, sprites) land exactly on the first pass.
- **Frame model** (`GpuBackend`): draws are recorded and replayed at `Flush` as one copy pass (vertices into a
  growing vertex buffer, textures on first use or change) and render passes into an offscreen RGBA8 colour
  target + depth / stencil target at the game's resolution. Full-mask clears become load ops; masked or
  scissored clears become a full-screen draw with the same masks (GL semantics). `Present` sets the
  target's alpha to 1 (`MakeOpaque`: the game leaves alpha 0 where it only cleared or drew additively, the GL
  window ignored it, and macOS showed those areas white through the swapchain's alpha) and blits to the
  swapchain; `ReadPixels` downloads (tests, screenshots). A texture changed or deleted while recorded draws read
  it flushes first (GL's ordering).

### 2.3 The fixed-function shaders ([ShaderSource.cpp](ShaderSource.cpp))

Each formula follows the GL 1.x specification; RefRaster implements the same sections independently.

| Stage | GL 1.x | Shader |
| --- | --- | --- |
| Transform | 2.10: eye = MV x v, clip = P x eye | same two products (not a pre-multiplied MVP) |
| Normal | inverse transpose of MV's 3x3, no renormalisation unless NORMALIZE | `nm` columns from the tracker |
| Lighting | 2.13.1, one-sided, single colour: e + a x a_s + sum att x spot x (a x a_l + max(n.L, 0) d x d_l + f (n.h)^s s x s_l), alpha = material diffuse alpha, clamped | 8 lights; directional / point / spot; local viewer flag; colour material per vertex (ambient / diffuse / both / specular / emission) |
| Texture coordinates | 2.10.4 texgen (sphere map, object / eye linear) then the texture matrix; projective s/q, t/q per fragment | as GL |
| Fog coordinate | 3.10: c = eye distance; implementations used \|z_eye\| | `abs(eye.z)` per vertex, interpolated |
| Texture env | 3.8.13, base RGB or RGBA: MODULATE, REPLACE, DECAL, BLEND | all four x both formats (RGB textures: alpha 1 / fragment alpha kept) |
| Fog | LINEAR (e - c) / (e - s), EXP, EXP2, clamped, RGB only | factor per fragment |
| Alpha test | 4.1.4, eight functions, reference clamped to [0, 1] | `discard` |
| NV program | the game's !!VP1.0 extrusion program, instruction by instruction (RSQ of \|x\|, SGE, MOV R3.w) | selected by a uniform; the program is recognised by a hash of its text (`ClassifyProgramNV`), the text is not copied |
| Depth | window z = 0.5 z_ndc + 0.5 | clip z remapped (z + w) / 2 (SDL_GPU's [0, w] clip range), depth clip on |

Blending, depth / stencil tests and colour masks are pipeline state with GL's factors and ops (GL 1.x uses
one factor pair for colour and alpha, one stencil state for both faces; INCR / DECR saturate).

### 2.4 Exactness decisions

| Topic | Decision |
| --- | --- |
| Depth precision | D24_UNORM_S8 when the device has it (most Vulkan / D3D12 GPUs). Otherwise (Apple GPUs, AMD on Vulkan) D32_FLOAT_S8 with **exact-24 emulation**: the fragment shader adds GL's polygon offset (factor x max(\|dz/dx\|, \|dz/dy\|) + units x 2^-24) and quantises depth to 2^24 - 1 steps, so ties behave like a 24-bit buffer. Equal geometry (the game's multi-pass) never z-fights; coplanar *different* geometry without offset z-fights on every GPU, with a GPU-specific pattern (it did on the original's too) |
| Depth range / clipping | [0, 1], near / far from the game, GL clip volume via the z remap, depth clip on |
| Origin | GL viewport / scissor are bottom-left; SDL_GPU targets top-left with the same y-up NDC, so only the rectangles flip |
| Quads | split (0, 1, 2), (0, 2, 3) - the diagonal decides Gouraud interpolation of a quad |
| Interpolation | perspective-correct colours / texture coordinates / fog (what GL hardware of the time did with PERSPECTIVE_CORRECTION_HINT NICEST) |
| Colour targets | RGBA8 UNORM, no sRGB conversion, 8-bit blending; the 16 bpp mode of the original is not reproduced |
| Textures | RGBA8 (RGB expanded with alpha 1, base format kept for the texture env); filters and mip modes as GL; GL_CLAMP sampled as CLAMP_TO_EDGE (SDL_GPU has no border colour; NVIDIA drivers treated GL_CLAMP that way and the art expects it) |
| Mip selection | the GPU's LOD. GL's c = 0.5 magnification threshold (MAG LINEAR with MIN NEAREST_MIPMAP_*, the game's filter settings 1 / 2) is not reproduced yet: between LOD 0 and 0.5 those settings sample with the minification filter. Default settings are unaffected |
| Mipmaps | built by the shared GLU replacement (SGI `halveImage_ubyte`: (a + b + c + d + 2) / 4); `MipRounding::Glu12Ushort` kept as an alternative (what Windows' glu32 did is not settled) |
| Incomplete textures | GL 1.x rule: texturing off for the draw (a stored mip chain that stops before 1x1 is incomplete) |
| Lines / points | 1 pixel; the backends' line rules differ slightly from GL's diamond exit (debug lines only). glPolygonMode(LINE) on quads also draws the diagonal (debug boxes / wireframe only) |
| Fog distance | \|z_eye\| per vertex, factor per fragment |

### 2.5 Shaders per backend

**Decision: the shaders ship precompiled.** `HlslSource()` (the common body + HLSL entry points; SDL_GPU register
spaces: vertex uniforms b0 space1, fragment texture / sampler t0 / s0 space2, fragment uniforms b0 space3) is
compiled offline by **SDL_shadercross** into all three formats, and the results are committed as
`gfx/ShaderBlobs.inc` (our own code's build output; the build and the game need no shader compiler):

| Backend | Format | How it is produced | Checked |
| --- | --- | --- | --- |
| Vulkan (Windows / Linux) | SPIR-V | DXC (`-spirv`, vs_6_0 / ps_6_0) | `spirv-val --target-env vulkan1.0`; `pmr_enh_ffgl_gpu_tests` on RADV (RX 9070: D32F_S8, exact-depth emulation) and lavapipe (D24S8: hardware depth bias, plus the forced exact-depth run) |
| Direct3D 12 (Windows fallback) | DXIL | shadercross's route: that SPIR-V -> HLSL (SPIRV-Cross) -> DXC, signed by the open-source validator (`dxildll`) | `pmr_enh_ffgl_tests` checks the container signature; signatures / bindings inspected with `dxc -dumpbin` (TEXCOORD0..3 inputs, cb0 space1 / cb0 space3, t0 / s0 space2). **Not run on D3D12 yet** (no Windows machine) |
| Metal (macOS) | MSL | that SPIR-V -> MSL (SPIRV-Cross, MSL 1.2), compiled by the Metal driver at device creation | `pmr_enh_ffgl_gpu_tests`: same results as the hand-written MSL, and **pixel-identical** to it on all four scenes |

So all three backends run code from one compiler front end (DXC) and one SPIR-V module. The hand-written MSL
entry points (`MslSource()`) stay as the cross-check: the GPU test renders the suite with both on Metal and
compares them (`GpuBackend::Config::handWrittenMsl`), and Metal falls back to them if the blobs are stale.

- **Regenerating** (after any change to `ShaderSource.cpp`; `pmr_enh_ffgl_tests` fails while
  `gfx/ShaderBlobs.inc` was compiled from a different `HlslSource()`, and the backend then offers MSL only):
  build SDL_shadercross once outside the repository (`SDLSHADERCROSS_VENDORED=ON` builds its pinned DXC +
  SPIRV-Cross + SPIRV-Tools submodules; nothing of it is committed), then
  `cmake -DPMR_SHADERCROSS=<path>/shadercross -DPMR_SHADERCROSS_DESC="<versions>" <build>` and
  `cmake --build <build> --target pmr_enh_ffgl_shaders`. The target writes the HLSL (`pmr_make_shaders hlsl`), runs
  shadercross nine times (three entry points x three formats) and packs the results (`pmr_make_shaders inc`) with
  the source hash and the compiler versions. The output is deterministic (same bytes on a re-run). The blobs in
  the repository: SDL_shadercross 3.0.0 @ 1ff05be, its DXC 1.8.2502-SDL @ 2c84a1c, SPIRV-Cross @ 1a61695.
- **Why not compile at run time:** shadercross + DXC + SPIRV-Cross would add ~30 MB of libraries to every
  package and a compile step to every start, for shaders that only change with our source; precompiled blobs
  also make every player's driver run exactly the byte code the tests ran.
- **Selection** (`GpuBackend::CreateShaders`): SPIR-V if the device takes it, else DXIL, else MSL (shadercross),
  else the hand-written MSL. `GpuBackend::ShaderFormats()` (what the game passes to `SDL_CreateGPUDevice`) offers
  SPIR-V | DXIL | MSL, so SDL's own order gives Vulkan first and Direct3D 12 as the Windows fallback; Metal on
  macOS. A setting can force one (SDL's `SDL_GPU_DRIVER` hint).
- The fragment shaders also carry the (unused) vertex uniform block declaration in SPIR-V (`-fspv-preserve-bindings`);
  unused, so no descriptor is required for it.

### 2.6 Opt-in improvements (all off by default)

| Setting | State |
| --- | --- |
| MSAA 2x / 4x / 8x (`Config::sampleCount`) | implemented (resolve into the colour target); smoke-tested 4x |
| Exact-24 depth on D24 hardware too (`forceExactDepth`) | implemented |
| Higher-precision colour target (RGBA16F / RGB10A2) | to do (target format + pipeline key) |
| Anisotropic filtering, internal resolution scale | to do (sampler / target size; the 2D path scales already) |

---

## 3. Tests (`ctest`, macOS / Metal checked)

- `pmr_enh_ffgl_tests` (no GPU): GL semantics of the tracker (colour material persistence, light positions in eye
  space, the one-value attenuation read, quad / strip / loop assembly, current attributes for disabled arrays,
  DrawElements), texture completeness and gluBuild2DMipmaps levels, mip rounding variants, the game projection
  (z-negated gluPerspective), normal matrix, pipeline-key normalisation and uniforms, and the reference on the
  scenes (decal never loses, the LEQUAL pass lands everywhere, alpha-test cut-off, shadow present).
- `pmr_enh_ffgl_gpu_tests`: each scene through RefRaster and through SDL_GPU, compared per pixel (budget: > 3
  levels off on at most 0.5-1 % of pixels, > 32 on at most 0.2-0.4 %):

| Scene (decomp code it imitates) | Metal result (the same on RADV; lavapipe: coplanar max 5, 8 px > 3) |
| --- | --- |
| fogged_lit: directional + point light (0x004C2B30), global ambient, colour material (0x004C1B60) incl. the white material left behind, vertex-colour array, back-face culling, linear and EXP2 fog, Gouraud quad | 1 edge pixel differs |
| alpha_hud: ortho 2D with z = 0 on the near plane (0x004C4C30, 0x004BFC90), alpha test GREATER 0.7, the depth-only + LEQUAL blended two-pass (0x004C1320), gluBuild2DMipmaps texture, Gouraud quad with vertex alpha, glVertex2i glyph rects with REPLACE | max difference 1 |
| coplanar: decal with glPolygonOffset(-1, -1) on a sloped plane; env-map second pass (0x004C1D50: LEQUAL, additive, sphere-map texgen, texture matrix, RGB texture) | max difference 3 |
| stencil_shadow: z-fail volume through the NV extrusion program (0x004C2540 / 0x004C2740 / 0x004C0D10), darkening quad (0x004C06D0) | identical |
| shim_hud_fan: a DrawFan-style blended fan issued through the C entry points | identical |

  Plus on the GPU: the decal covers exactly the pixels it covers alone (586 / 586; without the offset 558 /
  586 on Metal, 537 on RADV, 0 on lavapipe's D24 - the check sees z-fighting), the LEQUAL second pass hits
  1077 / 1077 pixels, MSAA 4x keeps the decal. The suite runs once per shader build the device can take (Metal:
  shadercross MSL and hand-written MSL, then both compared: identical), and on D24S8 devices again with the
  exact-depth emulation forced. Linux needs no window: the test runs with SDL's offscreen video driver.

---

## 4. Open items

- Run `pmr_enh_ffgl_gpu_tests` on Direct3D 12 and on Vulkan with the validation layers.
- GL's c = 0.5 filter crossover for texture-filter settings 1 / 2 (shader-side LOD selection).
- HLSL point size (no points in the game).
