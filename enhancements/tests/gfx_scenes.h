// Reference scenes for the renderer tests, issued as GL 1.x calls on a GlContext the way the game's
// draw code issues them (the decomp function each part imitates is named). Rendered through the
// software reference (RefRaster) and through the SDL_GPU backend, then compared pixel by pixel.
#pragma once

#include <cmath>
#include <cstdint>
#include <vector>

#include "gfx/GlContext.h"

namespace gfxtest {

using namespace pmr::gfx;
namespace G = pmr::gfx::gl;

constexpr int kW = 128, kH = 128;

// Gfx::Viewport_PC::_SetProjectionMatrix (0x004C4B20): gluPerspective, read back, z row negated (the game's
// eye space looks down +z), loaded again.
inline void GameProjection(GlContext& gl, double fovy, double aspect, double n, double f)
{
    gl.MatrixMode(G::PROJECTION);
    gl.LoadIdentity();
    gl.Perspective(fovy, aspect, n, f);
    float m[16];
    gl.GetFloatv(G::PROJECTION_MATRIX, m);
    m[10] = -m[10];
    m[11] = -m[11];
    gl.LoadMatrixf(m);
    gl.MatrixMode(G::MODELVIEW);
}

// Display4BF480::Init (0x004BF480) default state + a clear like Display_PC::_ClearBuffer (0x004C3080).
inline void BeginFrame(GlContext& gl, float r, float g, float b)
{
    gl.ShadeModel(G::SMOOTH);
    gl.ClearColor(r, g, b, 0);
    gl.ClearDepth(1.0);
    gl.Enable(G::DEPTH_TEST);
    gl.DepthFunc(G::LEQUAL);
    gl.PixelStorei(G::UNPACK_ALIGNMENT, 1);
    gl.Viewport(0, 0, kW, kH);
    gl.Clear(G::COLOR_BUFFER_BIT | G::DEPTH_BUFFER_BIT | G::STENCIL_BUFFER_BIT);
    // RenderStateManager::Event_BeginScene (0x004C2F40): depth "ZCMP 0" = GL_LESS, cull CW = glCullFace(BACK)
    gl.DepthFunc(G::LESS);
    gl.CullFace(G::BACK);
    gl.Enable(G::CULL_FACE);
}

inline void Tri(GlContext& gl, const float* a, const float* b, const float* c)
{
    gl.Vertex3fv(a);
    gl.Vertex3fv(b);
    gl.Vertex3fv(c);
}

// 1. Fogged, lit triangles: directional + point light as LightState4C2B30::SetLights (0x004C2B30), global
//    ambient, colour material as ShaderManager_GL::_Draw_Light (0x004C1B60), linear and EXP2 fog
//    (Viewport_PC::_SetFogMode 0x004C49C0), back-face culling.
inline void SceneFoggedLit(GlContext& gl)
{
    BeginFrame(gl, 0.35f, 0.45f, 0.6f);
    GameProjection(gl, 60.0, 1.0, 1.0, 100.0);
    gl.LoadIdentity();   // view = identity (the lights are set with the view matrix loaded)
    const float black[4] = {0, 0, 0, 1};
    const float dif0[4] = {0.9f, 0.8f, 0.7f, 1};
    const float dir0[4] = {0.3f, 0.5f, -0.8f, 0};
    const float dif1[4] = {0.4f, 0.6f, 1.0f, 1};
    const float pos1[4] = {2.0f, 1.0f, 5.0f, 1};
    const float att[2] = {0.0f, 0.25f};
    gl.Lightfv(G::LIGHT0, G::DIFFUSE, dif0);
    gl.Lightfv(G::LIGHT0, G::POSITION, dir0);
    gl.Enable(G::LIGHT0);
    gl.Lightfv(G::LIGHT0 + 1, G::AMBIENT, black);
    gl.Lightfv(G::LIGHT0 + 1, G::DIFFUSE, dif1);
    gl.Lightfv(G::LIGHT0 + 1, G::POSITION, pos1);
    gl.Lightfv(G::LIGHT0 + 1, G::LINEAR_ATTENUATION, att);
    gl.Enable(G::LIGHT0 + 1);
    const float amb[4] = {0.25f, 0.2f, 0.3f, 1};
    gl.LightModelfv(G::LIGHT_MODEL_AMBIENT, amb);
    gl.Enable(G::LIGHTING);

    const float fogColor[4] = {0.35f, 0.45f, 0.6f, 1};
    gl.Fogfv(G::FOG_COLOR, fogColor);
    gl.Fogi(G::FOG_MODE, (int)G::LINEAR);
    gl.Fogf(G::FOG_START, 4.0f);
    gl.Fogf(G::FOG_END, 16.0f);
    gl.Enable(G::FOG);

    // world matrix: a small rotation about y (as Viewport::SetWorldMatrix + _SetWorldMatrix 0x004C3130 load it)
    const float c = std::cos(0.3f), s = std::sin(0.3f);
    const float world[16] = {c, 0, -s, 0, 0, 1, 0, 0, s, 0, c, 0, 0, 0, 0, 1};
    gl.LoadMatrixf(world);

    // colour-material lit triangle (mask[1] branch of _Draw_Light), receding from z = 3 to z = 15
    gl.Enable(G::COLOR_MATERIAL);
    gl.ColorMaterial(G::FRONT, G::AMBIENT_AND_DIFFUSE);
    gl.Color4ub(220, 190, 90, 255);
    gl.Begin(G::TRIANGLES);
    gl.Normal3f(0.0f, 0.2f, -1.0f); gl.Vertex3f(-2.5f, -1.5f, 3.0f);
    gl.Normal3f(0.6f, 0.0f, -0.8f); gl.Vertex3f(1.5f, -2.0f, 4.0f);
    gl.Normal3f(-0.3f, 0.8f, -0.5f); gl.Vertex3f(-0.5f, 3.0f, 15.0f);
    gl.End();
    gl.Color4ub(255, 255, 255, 255);   // white goes into the material too (still enabled)
    gl.Disable(G::COLOR_MATERIAL);

    // lit triangle with a colour array and colour material off: the material is now white (GL keeps it)
    static const float pos[] = {0.5f, -2.5f, 5.0f, 3.5f, -2.0f, 7.0f, 2.0f, 2.5f, 9.0f};
    static const float nrm[] = {0, 0, -1, 0.5f, 0.5f, -0.7f, -0.2f, -0.4f, -0.9f};
    static const uint8_t col[] = {255, 0, 0, 255, 0, 255, 0, 255, 0, 0, 255, 255};
    gl.EnableClientState(G::VERTEX_ARRAY);
    gl.VertexPointer(3, G::FLOAT, 12, pos);
    gl.EnableClientState(G::NORMAL_ARRAY);
    gl.NormalPointer(G::FLOAT, 12, nrm);
    gl.EnableClientState(G::COLOR_ARRAY);
    gl.ColorPointer(4, G::UNSIGNED_BYTE, 4, col);
    gl.DrawArrays(G::TRIANGLES, 0, 3);
    gl.DisableClientState(G::COLOR_ARRAY);
    gl.DisableClientState(G::NORMAL_ARRAY);
    gl.DisableClientState(G::VERTEX_ARRAY);

    // a back-facing triangle: culled
    gl.Begin(G::TRIANGLES);
    gl.Normal3f(0, 0, -1);
    gl.Vertex3f(-3.0f, 1.0f, 6.0f);
    gl.Vertex3f(-3.5f, 2.5f, 6.0f);
    gl.Vertex3f(-1.5f, 1.0f, 6.0f);
    gl.End();

    // unlit, EXP2-fogged Gouraud quad (QUADS -> (0,1,2), (0,2,3))
    gl.Disable(G::LIGHTING);
    gl.Fogi(G::FOG_MODE, (int)G::EXP2);
    gl.Fogf(G::FOG_DENSITY, 0.12f);
    gl.LoadIdentity();
    gl.Begin(G::QUADS);
    gl.Color4ub(255, 40, 40, 255); gl.Vertex3f(-3.0f, -3.0f, 6.0f);
    gl.Color4ub(40, 255, 40, 255); gl.Vertex3f(-1.0f, -3.0f, 8.0f);
    gl.Color4ub(40, 40, 255, 255); gl.Vertex3f(-1.0f, -1.2f, 10.0f);
    gl.Color4ub(250, 250, 250, 255); gl.Vertex3f(-3.0f, -1.2f, 7.0f);
    gl.End();
    gl.Disable(G::FOG);
}

// A 16x16 RGBA texture: colour from the texel position, alpha a horizontal ramp with a few holes.
inline std::vector<uint8_t> TestTexture()
{
    std::vector<uint8_t> t(16 * 16 * 4);
    for (int y = 0; y < 16; y++)
        for (int x = 0; x < 16; x++) {
            uint8_t* p = &t[(y * 16 + x) * 4];
            p[0] = (uint8_t)(x * 16 + 8);
            p[1] = (uint8_t)(y * 16 + 8);
            p[2] = (uint8_t)(((x ^ y) & 1) ? 230 : 60);
            p[3] = (uint8_t)(((x / 4 + y / 4) % 3 == 0) ? 20 : x * 17);
        }
    return t;
}

// 2. 2D / HUD path: ortho as Viewport_PC::_EnableOrthoMode (0x004C4C30), z = 0 vertices like the GL 2D routines
//    (0x004BFC90 DrawQuads, 0x004BF9E0 DrawRects); an alpha-tested quad (GL_GREATER 0.7 as the sprite pass
//    0x004C15E0); the two-pass alpha draw of MeshRenderer DrawPrimAlpha (0x004C1320: depth-only alpha-tested
//    pass, then LEQUAL blended pass without depth writes); mipmaps from gluBuild2DMipmaps (0x004C0200).
inline void SceneAlphaHud(GlContext& gl)
{
    BeginFrame(gl, 0.1f, 0.1f, 0.12f);
    gl.Disable(G::CULL_FACE);
    gl.MatrixMode(G::PROJECTION);
    gl.LoadIdentity();
    gl.Ortho(0, kW, kH, 0, 0.0, 100.0);   // y down like the game's 2D views
    gl.MatrixMode(G::MODELVIEW);
    gl.LoadIdentity();

    uint32_t tex = 0;
    gl.GenTextures(1, &tex);
    gl.BindTexture(G::TEXTURE_2D, tex);
    gl.TexParameteri(G::TEXTURE_2D, G::TEXTURE_MAG_FILTER, (int)G::LINEAR);
    gl.TexParameteri(G::TEXTURE_2D, G::TEXTURE_MIN_FILTER, (int)G::LINEAR_MIPMAP_NEAREST);
    const std::vector<uint8_t> img = TestTexture();
    gl.Build2DMipmaps(G::TEXTURE_2D, 4, 16, 16, G::RGBA, G::UNSIGNED_BYTE, img.data());
    gl.TexEnvf(G::TEXTURE_ENV, G::TEXTURE_ENV_MODE, (float)G::MODULATE);
    gl.Enable(G::TEXTURE_2D);

    // alpha-tested quad, no depth test (HUD). Placed so that no pixel centre samples an alpha within a few
    // 1/256 steps of the 0.7 reference: GPUs filter with 8-bit sub-texel weights, the reference in float, and
    // a fragment that close to the threshold may go either way (on the original hardware as well).
    gl.Disable(G::DEPTH_TEST);
    gl.AlphaFunc(G::GREATER, 0.7f);
    gl.Enable(G::ALPHA_TEST);
    gl.Begin(G::QUADS);
    gl.Color4ub(255, 255, 255, 255);
    gl.TexCoord2f(0, 0); gl.Vertex2f(6.0f, 6.2f);
    gl.TexCoord2f(1, 0); gl.Vertex2f(70.0f, 6.2f);
    gl.TexCoord2f(1, 1); gl.Vertex2f(70.0f, 70.2f);
    gl.TexCoord2f(0, 1); gl.Vertex2f(6.0f, 70.2f);
    gl.End();
    gl.Disable(G::ALPHA_TEST);

    // DrawPrimAlpha two-pass: pass 1 depth only with the alpha test, pass 2 blended LEQUAL without depth writes
    gl.Enable(G::DEPTH_TEST);
    gl.DepthFunc(G::LESS);
    auto quad = [&]() {
        gl.Begin(G::QUADS);
        gl.TexCoord2f(0, 0); gl.Vertex3f(50.4f, 40.3f, -10.0f);
        gl.TexCoord2f(2, 0); gl.Vertex3f(122.4f, 52.3f, -30.0f);
        gl.TexCoord2f(2, 2); gl.Vertex3f(118.4f, 122.3f, -50.0f);
        gl.TexCoord2f(0, 2); gl.Vertex3f(46.4f, 110.3f, -20.0f);
        gl.End();
    };
    gl.Color4ub(255, 160, 80, 200);
    gl.ColorMask(false, false, false, false);
    gl.AlphaFunc(G::GREATER, 0.7f);
    gl.Enable(G::ALPHA_TEST);
    quad();
    gl.ColorMask(true, true, true, true);
    gl.Disable(G::ALPHA_TEST);
    gl.DepthFunc(G::LEQUAL);
    gl.DepthMask(false);
    gl.Enable(G::BLEND);
    gl.BlendFunc(G::SRC_ALPHA, G::ONE_MINUS_SRC_ALPHA);   // blend mode 5 (FogBlend4C2A20::SetMode 0x004C2A20)
    quad();
    gl.DepthMask(true);
    gl.DepthFunc(G::LESS);

    // untextured Gouraud quad and integer glyph rects (DrawRects 0x004BF9E0: glVertex2i)
    gl.Disable(G::TEXTURE_2D);
    gl.Disable(G::DEPTH_TEST);
    gl.Begin(G::QUADS);
    gl.Color4ub(255, 0, 0, 255); gl.Vertex2f(8.5f, 80.5f);
    gl.Color4ub(0, 255, 0, 160); gl.Vertex2f(44.5f, 84.5f);
    gl.Color4ub(0, 0, 255, 255); gl.Vertex2f(40.5f, 120.5f);
    gl.Color4ub(255, 255, 0, 60); gl.Vertex2f(4.5f, 116.5f);
    gl.End();
    gl.Disable(G::BLEND);
    gl.Enable(G::TEXTURE_2D);
    gl.TexEnvf(G::TEXTURE_ENV, G::TEXTURE_ENV_MODE, (float)G::REPLACE);
    gl.Begin(G::QUADS);
    for (int i = 0; i < 4; i++) {
        const int x = 80 + i * 11, y = 6;
        gl.TexCoord2f(i * 0.25f, 0); gl.Vertex2i(x, y);
        gl.TexCoord2f(i * 0.25f + 0.25f, 0); gl.Vertex2i(x + 10, y);
        gl.TexCoord2f(i * 0.25f + 0.25f, 0.5f); gl.Vertex2i(x + 10, y + 20);
        gl.TexCoord2f(i * 0.25f, 0.5f); gl.Vertex2i(x, y + 20);
    }
    gl.End();
    gl.TexEnvf(G::TEXTURE_ENV, G::TEXTURE_ENV_MODE, (float)G::MODULATE);
    gl.Disable(G::TEXTURE_2D);
}

// 3. Coplanar surfaces. part 1: a decal on a sloped plane with glPolygonOffset(-1, -1) and GL_LESS.
//    part 2: the game's own multi-pass technique (MeshRenderer DrawEnvMap 0x004C1D50): the same geometry drawn
//    again with GL_LEQUAL, additive blending, sphere-map texgen and a texture matrix. Neither may z-fight.
//    mask: bit 0 base plane, bit 1 decal, bit 2 env base pass, bit 3 env second pass, bit 4 decal without
//    the offset (negative control: it must lose against the base)
inline void SceneCoplanar(GlContext& gl, int mask = 0xF)
{
    BeginFrame(gl, 0, 0, 0);
    GameProjection(gl, 70.0, 1.0, 0.5, 200.0);
    gl.LoadIdentity();
    gl.Disable(G::CULL_FACE);
    auto plane = [&](float x0, float x1, float y0, float y1) {
        // sloped: z grows with y (the floor seen at a grazing angle) -> a large depth slope
        gl.Begin(G::QUADS);
        gl.Vertex3f(x0, y0, 4.0f + (y0 + 3.0f) * 3.0f);
        gl.Vertex3f(x1, y0, 4.0f + (y0 + 3.0f) * 3.0f);
        gl.Vertex3f(x1, y1, 4.0f + (y1 + 3.0f) * 3.0f);
        gl.Vertex3f(x0, y1, 4.0f + (y1 + 3.0f) * 3.0f);
        gl.End();
    };
    if (mask & 1) {
        gl.Color4ub(110, 110, 110, 255);
        plane(-3.0f, -0.2f, -3.0f, 2.0f);
    }
    if (mask & 2) {
        gl.PolygonOffset(-1.0f, -1.0f);
        if (!(mask & 16))
            gl.Enable(G::POLYGON_OFFSET_FILL);
        gl.Color4ub(230, 30, 30, 255);
        plane(-2.4f, -0.8f, -2.2f, 1.1f);
        gl.Disable(G::POLYGON_OFFSET_FILL);
    }
    // env-mapped object: a curved strip with normals
    auto strip = [&]() {
        gl.Begin(G::TRIANGLE_STRIP);
        for (int i = 0; i <= 8; i++) {
            const float a = -0.9f + i * 0.225f;
            const float x = 0.3f + 2.4f * (i / 8.0f), z = 7.0f + 2.0f * std::sin(a);
            gl.Normal3f(std::sin(a), 0.0f, -std::cos(a));
            gl.Vertex3f(x, -2.5f, z + 3.0f);
            gl.Normal3f(std::sin(a), 0.3f, -std::cos(a));
            gl.Vertex3f(x, 2.0f, z);
        }
        gl.End();
    };
    if (mask & 4) {
        gl.Color4ub(40, 70, 160, 255);
        strip();
    }
    if (mask & 8) {
        uint32_t tex = 0;
        gl.GenTextures(1, &tex);
        gl.BindTexture(G::TEXTURE_2D, tex);
        gl.TexParameteri(G::TEXTURE_2D, G::TEXTURE_MAG_FILTER, (int)G::LINEAR);
        gl.TexParameteri(G::TEXTURE_2D, G::TEXTURE_MIN_FILTER, (int)G::LINEAR_MIPMAP_LINEAR);
        const std::vector<uint8_t> img = TestTexture();
        gl.Build2DMipmaps(G::TEXTURE_2D, 3, 16, 16, G::RGBA, G::UNSIGNED_BYTE, img.data());   // RGB internal
        gl.Enable(G::TEXTURE_2D);
        gl.DepthFunc(G::LEQUAL);
        gl.Enable(G::BLEND);
        gl.BlendFunc(G::SRC_ALPHA, G::ONE);   // blend mode 2 (additive)
        gl.Color4ub(255, 255, 255, 140);
        gl.MatrixMode(G::TEXTURE);
        gl.TexGeni(G::S, G::TEXTURE_GEN_MODE, (int)G::SPHERE_MAP);
        gl.TexGeni(G::T, G::TEXTURE_GEN_MODE, (int)G::SPHERE_MAP);
        gl.Enable(G::TEXTURE_GEN_S);
        gl.Enable(G::TEXTURE_GEN_T);
        gl.PushMatrix();
        const float texm[16] = {1, 0, 0, 0, 0, -1, 0, 0, 0, 0, 1, 0, 0.25f, 0.1f, 0, 1};
        gl.LoadMatrixf(texm);
        gl.MatrixMode(G::MODELVIEW);
        strip();
        gl.MatrixMode(G::TEXTURE);
        gl.PopMatrix();
        gl.MatrixMode(G::MODELVIEW);
        gl.Disable(G::TEXTURE_GEN_S);
        gl.Disable(G::TEXTURE_GEN_T);
        gl.Disable(G::BLEND);
        gl.Disable(G::TEXTURE_2D);
        gl.DepthFunc(G::LESS);
    }
}

// 4. Stencil shadow volume as ShaderManager_GL_NV draws it: _Begin_Shadow (0x004C0680), the NV extrusion program
//    through Shadow4C2740::DrawVolume (0x004C2740) twice (cull front + INCR on depth fail, cull back + DECR,
//    DrawShadowVolume 0x004C0D10), _End_Shadow (0x004C06D0): screen quad at z = -1000, black alpha 0x40, stencil
//    NOTEQUAL 0, blend mode 5.
inline void SceneStencilShadow(GlContext& gl)
{
    BeginFrame(gl, 0.2f, 0.2f, 0.25f);
    GameProjection(gl, 60.0, 1.0, 1.0, 100.0);
    gl.LoadIdentity();
    // ground and a wall
    gl.Begin(G::QUADS);
    gl.Color4ub(90, 170, 90, 255);   // counter-clockwise on screen: front facing
    gl.Vertex3f(-6.0f, -1.5f, 2.5f);
    gl.Vertex3f(6.0f, -1.5f, 2.5f);
    gl.Vertex3f(6.0f, -1.5f, 20.0f);
    gl.Vertex3f(-6.0f, -1.5f, 20.0f);
    gl.Color4ub(170, 150, 120, 255);
    gl.Vertex3f(-6.0f, -1.5f, 14.0f);
    gl.Vertex3f(6.0f, -1.5f, 14.0f);
    gl.Vertex3f(6.0f, 6.0f, 14.0f);
    gl.Vertex3f(-6.0f, 6.0f, 14.0f);
    gl.End();

    // the occluder: a cube with smooth normals (8 corners, 12 triangles)
    static const float corner[8][3] = {{-1, -1, -1}, {1, -1, -1}, {1, 1, -1}, {-1, 1, -1},
                                       {-1, -1, 1},  {1, -1, 1},  {1, 1, 1},  {-1, 1, 1}};
    static const int tris[12][3] = {{0, 2, 1}, {0, 3, 2}, {4, 5, 6}, {4, 6, 7}, {0, 1, 5}, {0, 5, 4},
                                    {3, 7, 6}, {3, 6, 2}, {0, 4, 7}, {0, 7, 3}, {1, 2, 6}, {1, 6, 5}};
    std::vector<float> pos, nrm;
    for (const auto& t : tris)
        for (int k = 2; k >= 0; k--) {   // reversed: outward faces counter-clockwise on screen (the game's
                                         // eye space is mirrored by the z-negated projection)
            const float* c = corner[t[k]];
            pos.push_back(c[0] * 0.8f);
            pos.push_back(c[1] * 0.8f);
            pos.push_back(c[2] * 0.8f);
            const float l = std::sqrt(3.0f);
            nrm.push_back(c[0] / l);
            nrm.push_back(c[1] / l);
            nrm.push_back(c[2] / l);
        }
    const float world[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, -0.5f, 0.3f, 8.0f, 1};
    gl.LoadMatrixf(world);
    // the lit cube itself
    gl.Color4ub(200, 200, 60, 255);
    gl.EnableClientState(G::VERTEX_ARRAY);
    gl.VertexPointer(3, G::FLOAT, 12, pos.data());
    gl.DrawArrays(G::TRIANGLES, 0, 36);
    gl.DisableClientState(G::VERTEX_ARRAY);

    // _Begin_Shadow
    gl.DepthMask(false);
    gl.DepthFunc(G::LEQUAL);
    gl.Enable(G::STENCIL_TEST);
    gl.ColorMask(false, false, false, false);
    gl.StencilFunc(G::ALWAYS, 1, 0xFFFFFFFFu);
    // the program (ShaderManager_GL_NV::_InitShadowShader): c[31] = (extrude, threshold, 1, 1)
    gl.DefineProgramNV(1, 1);
    gl.ProgramParameter4fNV(G::VERTEX_PROGRAM_NV, 31, 25.0f, 0.00001f, 1.0f, 1.0f);
    // light in object space (Shadow4C2740::DrawVolume: InvTransform of the world light position)
    gl.ProgramParameter4fNV(G::VERTEX_PROGRAM_NV, 30, -2.0f, 3.5f, -7.0f, 1.0f);
    gl.Enable(G::VERTEX_PROGRAM_NV);
    gl.BindProgramNV(G::VERTEX_PROGRAM_NV, 1);
    gl.EnableClientState(G::VERTEX_ATTRIB_ARRAY0_NV);
    gl.EnableClientState(G::VERTEX_ATTRIB_ARRAY0_NV + 1);
    gl.VertexAttribPointerNV(0, 3, G::FLOAT, 12, pos.data());
    gl.VertexAttribPointerNV(1, 3, G::FLOAT, 12, nrm.data());
    gl.CullFace(G::FRONT);
    gl.StencilOp(G::KEEP, G::INCR, G::KEEP);
    gl.DrawArrays(G::TRIANGLES, 0, 36);
    gl.CullFace(G::BACK);
    gl.StencilOp(G::KEEP, G::DECR, G::KEEP);
    gl.DrawArrays(G::TRIANGLES, 0, 36);
    gl.DisableClientState(G::VERTEX_ATTRIB_ARRAY0_NV);
    gl.DisableClientState(G::VERTEX_ATTRIB_ARRAY0_NV + 1);
    gl.Disable(G::VERTEX_PROGRAM_NV);

    // _End_Shadow
    gl.ColorMask(true, true, true, true);
    gl.MatrixMode(G::PROJECTION);
    gl.LoadIdentity();
    gl.Ortho(0, kW, kH, 0, 0.0, 2000.0);
    gl.MatrixMode(G::MODELVIEW);
    gl.LoadIdentity();
    gl.Disable(G::DEPTH_TEST);
    gl.Disable(G::CULL_FACE);
    gl.Color4ub(0, 0, 0, 0x40);
    gl.Enable(G::BLEND);
    gl.BlendFunc(G::SRC_ALPHA, G::ONE_MINUS_SRC_ALPHA);
    gl.StencilFunc(G::NOTEQUAL, 0, 0xFFFFFFFFu);
    gl.StencilOp(G::KEEP, G::KEEP, G::KEEP);
    gl.Begin(G::QUADS);
    gl.Vertex3i(0, 0, -1000);
    gl.Vertex3i(kW, 0, -1000);
    gl.Vertex3i(kW, kH, -1000);
    gl.Vertex3i(0, kH, -1000);
    gl.End();
    gl.Disable(G::BLEND);
    gl.Disable(G::STENCIL_TEST);
    gl.DepthMask(true);
    gl.Enable(G::DEPTH_TEST);
    gl.DepthFunc(G::LESS);
}

// Comparison of two RGBA8 top-down images.
struct DiffStats {
    int over3 = 0;    // pixels with a channel difference > 3
    int over32 = 0;   // > 32 (a different surface / colour, not rounding)
    int maxDiff = 0;
};

inline DiffStats Diff(const std::vector<uint8_t>& a, const std::vector<uint8_t>& b)
{
    DiffStats d;
    for (size_t i = 0; i + 3 < a.size() && i + 3 < b.size(); i += 4) {
        int m = 0;
        for (int c = 0; c < 3; c++)   // RGB: the alpha channel of the target is not displayed
            m = std::max(m, std::abs((int)a[i + c] - (int)b[i + c]));
        d.maxDiff = std::max(d.maxDiff, m);
        if (m > 3)
            d.over3++;
        if (m > 32)
            d.over32++;
    }
    return d;
}

// Pixels whose colour is close to (r, g, b).
inline int CountColor(const std::vector<uint8_t>& img, int r, int g, int b, int tol)
{
    int n = 0;
    for (size_t i = 0; i + 3 < img.size(); i += 4)
        if (std::abs(img[i] - r) <= tol && std::abs(img[i + 1] - g) <= tol && std::abs(img[i + 2] - b) <= tol)
            n++;
    return n;
}

}  // namespace gfxtest
