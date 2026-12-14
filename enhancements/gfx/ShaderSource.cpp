#include "gfx/ShaderSource.h"

namespace pmr::gfx {

namespace {

// ---------------------------------------------------------------------------------------------------
// The common body. Matrices are GL column-major (MUL(m, v) = m * v with v a column vector).
// Every formula follows the GL 1.x specification; RefRaster.cpp implements the same equations on the
// CPU independently. The position is computed by the same instructions for every fixed-function draw
// (one vertex shader for all states), which keeps GL's multi-pass invariance.
const char* kCommon = R"FF(
struct VSLight {
    float4 ambient; float4 diffuse; float4 specular;
    float4 position;   // eye space
    float4 spot;       // xyz direction, w exponent
    float4 atten;      // k0, k1, k2, cos(cutoff) or -2
    float4 misc;       // x enabled
};

struct VSU {
    float4x4 mv;
    float4x4 proj;
    float4x4 texm;
    float4 mvpRows[4];
    float4 nm[3];
    float4 mode;       // lighting, colour material, normalize, local viewer
    float4 mode2;      // texgen S, texgen T, vertex program
    float4 matAmbient; float4 matDiffuse; float4 matSpecular; float4 matEmission;
    float4 matShininess;
    float4 lightModelAmbient;
    float4 planeS; float4 planeT;
    float4 vp30; float4 vp31;
    VSLight lights[8];
};

struct FSU {
    float4 tex;        // env mode, texturing, base RGBA
    float4 texEnvColor;
    float4 fog;        // mode, density, start, end
    float4 fogColor;
    float4 alpha;      // func, ref
    float4 depth;      // offset on, factor, units * 2^-24
};

struct FFV {
    float4 pos;
    float4 color;
    float4 tex;
    float fogc;
};

float3 ff_norm3(float3 v)
{
    float l = sqrt(dot(v, v));
    if (l > 0.0)
        v = v / l;
    return v;
}

float3 ff_eye_normal(CREF(VSU) u, float3 n)
{
    float3 e = u.nm[0].xyz * n.x + u.nm[1].xyz * n.y + u.nm[2].xyz * n.z;
    if (u.mode.z > 0.5)
        e = ff_norm3(e);
    return e;
}

// GL 1.x 2.13.1 lighting equation, one-sided, single colour.
float4 ff_lighting(CREF(VSU) u, float4 eye, float3 n, float4 vc)
{
    float4 ma = u.matAmbient;
    float4 md = u.matDiffuse;
    float4 ms = u.matSpecular;
    float4 me = u.matEmission;
    float cm = u.mode.y;
    if (cm == 1.0) {
        ma = vc;
    } else if (cm == 2.0) {
        md = vc;
    } else if (cm == 3.0) {
        ma = vc;
        md = vc;
    } else if (cm == 4.0) {
        ms = vc;
    } else if (cm == 5.0) {
        me = vc;
    }
    float3 V = eye.xyz;
    if (eye.w != 0.0 && eye.w != 1.0)
        V = V / eye.w;
    float3 c = me.xyz + ma.xyz * u.lightModelAmbient.xyz;
    for (int i = 0; i < 8; i++) {
        if (u.lights[i].misc.x < 0.5)
            continue;
        float4 P = u.lights[i].position;
        float3 VP;
        float att = 1.0;
        if (P.w != 0.0) {
            VP = P.xyz / P.w - V;
            float d = sqrt(dot(VP, VP));
            if (d > 0.0)
                VP = VP / d;
            att = 1.0 / (u.lights[i].atten.x + u.lights[i].atten.y * d + u.lights[i].atten.z * d * d);
        } else {
            VP = ff_norm3(P.xyz);
        }
        float spot = 1.0;
        if (u.lights[i].atten.w > -1.5) {
            float x = -dot(VP, ff_norm3(u.lights[i].spot.xyz));
            spot = 0.0;
            if (x >= u.lights[i].atten.w)
                spot = (u.lights[i].spot.w == 0.0) ? 1.0 : pow(max(x, 0.0), u.lights[i].spot.w);
        }
        float ndotl = dot(n, VP);
        float specF = 0.0;
        if (ndotl > 0.0) {
            float3 h = VP + float3(0.0, 0.0, 1.0);
            if (u.mode.w > 0.5)
                h = VP + ff_norm3(-V);
            h = ff_norm3(h);
            float nh = max(dot(n, h), 0.0);
            specF = (u.matShininess.x == 0.0) ? 1.0 : pow(nh, u.matShininess.x);
        }
        c = c + att * spot * (ma.xyz * u.lights[i].ambient.xyz + max(ndotl, 0.0) * md.xyz * u.lights[i].diffuse.xyz +
                              specF * ms.xyz * u.lights[i].specular.xyz);
    }
    return float4(saturate(c), saturate(md.w));
}

FFV ff_vertex(CREF(VSU) u, float4 pos, float4 color, float4 tex, float3 normal)
{
    FFV o;
    float4 eye = MUL(u.mv, pos);
    if (u.mode2.z > 0.5) {
        // NV_vertex_program shadow-volume extrusion (ShaderManager_GL_NV), instruction by instruction.
        float4 R4 = float4(normal, 1.0);
        float4 R1 = pos;
        float4 R0 = -u.vp30 + R1;
        R0.w = dot(R0.xyz, R0.xyz);
        R0.w = rsqrt(abs(R0.w));
        R0 = R0 * R0.w;
        R1.x = dot(R4.xyz, R0.xyz);
        float sge = (R1.x >= u.vp31.y) ? 1.0 : 0.0;
        float4 R2 = float4(sge, sge, sge, sge);
        R2.w = R2.x * u.vp31.x;
        float4 R3 = R2.w * R0;
        R3 = R3 * R2;
        R3.w = u.vp31.y;
        R1 = R3 + pos;
        o.pos = float4(dot(R1, u.mvpRows[0]), dot(R1, u.mvpRows[1]), dot(R1, u.mvpRows[2]), dot(R1, u.mvpRows[3]));
        o.color = float4(0.0, 0.0, 0.0, 1.0);
        o.tex = float4(0.0, 0.0, 0.0, 1.0);
        o.fogc = 0.0;
    } else {
        o.pos = MUL(u.proj, eye);
        float3 n = float3(0.0, 0.0, 1.0);
        if (u.mode.x > 0.5 || u.mode2.x > 2.5 || u.mode2.y > 2.5)
            n = ff_eye_normal(u, normal);
        if (u.mode.x > 0.5)
            o.color = ff_lighting(u, eye, n, color);
        else
            o.color = color;
        float4 tc = tex;
        if (u.mode2.x > 2.5 || u.mode2.y > 2.5) {
            float3 uu = ff_norm3(eye.xyz);
            float nu = dot(n, uu);
            float3 r = uu - 2.0 * n * nu;
            float m = 2.0 * sqrt(r.x * r.x + r.y * r.y + (r.z + 1.0) * (r.z + 1.0));
            if (u.mode2.x > 2.5)
                tc.x = r.x / m + 0.5;
            if (u.mode2.y > 2.5)
                tc.y = r.y / m + 0.5;
        }
        if (u.mode2.x > 0.5 && u.mode2.x < 1.5)
            tc.x = dot(u.planeS, pos);
        if (u.mode2.x > 1.5 && u.mode2.x < 2.5)
            tc.x = dot(u.planeS, eye);
        if (u.mode2.y > 0.5 && u.mode2.y < 1.5)
            tc.y = dot(u.planeT, pos);
        if (u.mode2.y > 1.5 && u.mode2.y < 2.5)
            tc.y = dot(u.planeT, eye);
        o.tex = MUL(u.texm, tc);
        o.fogc = abs(eye.z);
    }
    // GL clip space z in [-w, w] -> [0, w]: window depth (z / w) * 0.5 + 0.5 as GL's default depth range.
    o.pos.z = 0.5 * (o.pos.z + o.pos.w);
    return o;
}

// GL 1.x 3.8.9 texture environment (one unit), base format RGB or RGBA.
float4 ff_texenv(CREF(FSU) f, float4 c, float4 t)
{
    if (f.tex.y < 0.5)
        return c;
    bool rgba = f.tex.z > 0.5;
    float m = f.tex.x;
    if (m == 1.0) {
        c.xyz = t.xyz;
        if (rgba)
            c.w = t.w;
    } else if (m == 2.0) {
        if (rgba)
            c.xyz = c.xyz * (1.0 - t.w) + t.xyz * t.w;
        else
            c.xyz = t.xyz;
    } else if (m == 3.0) {
        c.xyz = c.xyz * (float3(1.0, 1.0, 1.0) - t.xyz) + f.texEnvColor.xyz * t.xyz;
        if (rgba)
            c.w = c.w * t.w;
    } else {
        c.xyz = c.xyz * t.xyz;
        if (rgba)
            c.w = c.w * t.w;
    }
    return c;
}

// GL 1.x 3.10 fog: c = |z_eye| interpolated, factor per fragment, RGB only.
float4 ff_fog(CREF(FSU) f, float4 c, float fogc)
{
    if (f.fog.x < 0.5)
        return c;
    float fz;
    if (f.fog.x < 1.5) {
        fz = (f.fog.w - fogc) / (f.fog.w - f.fog.z);
    } else if (f.fog.x < 2.5) {
        fz = exp(-f.fog.y * fogc);
    } else {
        float d = f.fog.y * fogc;
        fz = exp(-d * d);
    }
    fz = saturate(fz);
    c.xyz = fz * c.xyz + (1.0 - fz) * f.fogColor.xyz;
    return c;
}

// GL 1.x 4.1.4 alpha test.
bool ff_alpha_pass(CREF(FSU) f, float a)
{
    float fn = f.alpha.x;
    float r = f.alpha.y;
    if (fn < 0.5) return true;
    if (fn < 1.5) return false;
    if (fn < 2.5) return a < r;
    if (fn < 3.5) return a == r;
    if (fn < 4.5) return a <= r;
    if (fn < 5.5) return a > r;
    if (fn < 6.5) return a != r;
    return a >= r;
}

// Window depth with GL's polygon offset (o = factor * max(|dz/dx|, |dz/dy|) + units * 2^-24), clamped and
// quantised to a 24-bit depth buffer's steps.
float ff_exact_depth(CREF(FSU) f, float z, float slope)
{
    if (f.depth.x > 0.5)
        z = z + f.depth.y * slope + f.depth.z;
    z = saturate(z);
    return floor(z * 16777215.0 + 0.5) / 16777215.0;
}
)FF";

const char* kMslPrelude = R"FF(#include <metal_stdlib>
using namespace metal;
#define CREF(T) constant T&
#define MUL(m, v) ((m) * (v))
)FF";

const char* kMslEntries = R"FF(
struct FFVIn {
    float4 pos [[attribute(0)]];
    float4 tex [[attribute(1)]];
    float3 normal [[attribute(2)]];
    float4 color [[attribute(3)]];
};

struct FFVOut {
    float4 pos [[position]];
    float4 color;
    float4 tex;
    float fogc;
    float psize [[point_size]];
};

vertex FFVOut ff_vs(FFVIn in [[stage_in]], constant VSU& u [[buffer(0)]])
{
    FFV v = ff_vertex(u, in.pos, in.color, in.tex, in.normal);
    FFVOut o;
    o.pos = v.pos;
    o.color = v.color;
    o.tex = v.tex;
    o.fogc = v.fogc;
    o.psize = 1.0;
    return o;
}

float4 ff_shade(constant FSU& f, FFVOut in, texture2d<float> t0, sampler s0)
{
    float4 t = t0.sample(s0, in.tex.xy / in.tex.w);
    float4 c = ff_texenv(f, saturate(in.color), t);
    return ff_fog(f, c, in.fogc);
}

fragment float4 ff_fs(FFVOut in [[stage_in]], constant FSU& f [[buffer(0)]], texture2d<float> t0 [[texture(0)]],
                      sampler s0 [[sampler(0)]])
{
    float4 c = ff_shade(f, in, t0, s0);
    if (!ff_alpha_pass(f, c.w))
        discard_fragment();
    return c;
}

struct FFDepthOut {
    float4 color [[color(0)]];
    float depth [[depth(any)]];
};

fragment FFDepthOut ff_fs_exact(FFVOut in [[stage_in]], constant FSU& f [[buffer(0)]],
                                texture2d<float> t0 [[texture(0)]], sampler s0 [[sampler(0)]])
{
    float z = in.pos.z;
    float slope = max(abs(dfdx(z)), abs(dfdy(z)));
    FFDepthOut o;
    o.color = ff_shade(f, in, t0, s0);
    if (!ff_alpha_pass(f, o.color.w))
        discard_fragment();
    o.depth = ff_exact_depth(f, z, slope);
    return o;
}
)FF";

const char* kHlslPrelude = R"FF(// HLSL for SDL_shadercross / DXC (SPIR-V and DXIL). SDL_GPU register spaces: vertex uniforms
// b0 space1; fragment textures / samplers t0 / s0 space2; fragment uniforms b0 space3.
#define CREF(T) T
#define MUL(m, v) mul(m, v)
)FF";

const char* kHlslEntries = R"FF(
cbuffer VSBlock : register(b0, space1) { VSU gVS; };
cbuffer FSBlock : register(b0, space3) { FSU gFS; };
Texture2D<float4> gTex0 : register(t0, space2);
SamplerState gSmp0 : register(s0, space2);

struct FFVIn {
    float4 pos : TEXCOORD0;
    float4 tex : TEXCOORD1;
    float3 normal : TEXCOORD2;
    float4 color : TEXCOORD3;
};

struct FFVOut {
    float4 color : TEXCOORD0;
    float4 tex : TEXCOORD1;
    float fogc : TEXCOORD2;
    float4 pos : SV_Position;
};

FFVOut ff_vs(FFVIn i)
{
    FFV v = ff_vertex(gVS, i.pos, i.color, i.tex, i.normal);
    FFVOut o;
    o.pos = v.pos;
    o.color = v.color;
    o.tex = v.tex;
    o.fogc = v.fogc;
    return o;
}

float4 ff_shade(FFVOut i)
{
    float4 t = gTex0.Sample(gSmp0, i.tex.xy / i.tex.w);
    float4 c = ff_texenv(gFS, saturate(i.color), t);
    return ff_fog(gFS, c, i.fogc);
}

float4 ff_fs(FFVOut i) : SV_Target0
{
    float4 c = ff_shade(i);
    if (!ff_alpha_pass(gFS, c.w))
        discard;
    return c;
}

struct FFDepthOut {
    float4 color : SV_Target0;
    float depth : SV_Depth;
};

FFDepthOut ff_fs_exact(FFVOut i)
{
    float z = i.pos.z;
    float slope = max(abs(ddx(z)), abs(ddy(z)));
    FFDepthOut o;
    o.color = ff_shade(i);
    if (!ff_alpha_pass(gFS, o.color.w))
        discard;
    o.depth = ff_exact_depth(gFS, z, slope);
    return o;
}
)FF";

}  // namespace

std::string MslSource() { return std::string(kMslPrelude) + kCommon + kMslEntries; }

std::string HlslSource() { return std::string(kHlslPrelude) + kCommon + kHlslEntries; }

uint64_t ShaderSourceHash(const std::string& src)
{
    uint64_t h = 0xcbf29ce484222325ull;
    for (const char c : src) {
        h ^= (uint8_t)c;
        h *= 0x100000001b3ull;
    }
    return h;
}

}  // namespace pmr::gfx
