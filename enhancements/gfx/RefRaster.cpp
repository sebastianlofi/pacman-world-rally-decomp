#include "gfx/RefRaster.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "gfx/GlMath.h"

namespace pmr::gfx {

namespace {

constexpr float kPi = 3.14159265358979323846f;
constexpr double kDepthMax = 16777215.0;   // 2^24 - 1

float Clamp01(float v) { return std::min(1.0f, std::max(0.0f, v)); }
float Dot3(const float* a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
void Normalize3(float* v)
{
    const float l = std::sqrt(Dot3(v, v));
    if (l > 0.0f) {
        v[0] /= l; v[1] /= l; v[2] /= l;
    }
}

bool Compare(gl::Enum func, double a, double b)
{
    switch (func) {
    case gl::NEVER: return false;
    case gl::LESS: return a < b;
    case gl::EQUAL: return a == b;
    case gl::LEQUAL: return a <= b;
    case gl::GREATER: return a > b;
    case gl::NOTEQUAL: return a != b;
    case gl::GEQUAL: return a >= b;
    default: return true;
    }
}

uint8_t StencilOpApply(gl::Enum op, uint8_t cur, int ref)
{
    switch (op) {
    case gl::KEEP: return cur;
    case gl::ZERO: return 0;
    case gl::REPLACE_OP: return (uint8_t)(ref & 0xFF);
    case gl::INCR: return cur == 255 ? 255 : (uint8_t)(cur + 1);   // GL 1.x INCR / DECR saturate
    case gl::DECR: return cur == 0 ? 0 : (uint8_t)(cur - 1);
    case gl::INVERT: return (uint8_t)~cur;
    default: return cur;
    }
}

float BlendFactor(gl::Enum f, int c, const float* src, const float* dst)
{
    switch (f) {
    case gl::ZERO: return 0.0f;
    case gl::ONE: return 1.0f;
    case gl::SRC_COLOR: return src[c];
    case gl::ONE_MINUS_SRC_COLOR: return 1.0f - src[c];
    case gl::DST_COLOR: return dst[c];
    case gl::ONE_MINUS_DST_COLOR: return 1.0f - dst[c];
    case gl::SRC_ALPHA: return src[3];
    case gl::ONE_MINUS_SRC_ALPHA: return 1.0f - src[3];
    case gl::DST_ALPHA: return dst[3];
    case gl::ONE_MINUS_DST_ALPHA: return 1.0f - dst[3];
    case gl::SRC_ALPHA_SATURATE: return c == 3 ? 1.0f : std::min(src[3], 1.0f - dst[3]);
    default: return 0.0f;
    }
}

int WrapCoord(int i, int size, gl::Enum wrap)
{
    if (wrap == gl::REPEAT) {
        i %= size;
        return i < 0 ? i + size : i;
    }
    return std::min(size - 1, std::max(0, i));   // CLAMP_TO_EDGE (and GL_CLAMP, see header)
}

void SampleLevel(const TextureObject& t, int level, gl::Enum filter, float s, float tt, float out[4])
{
    const TextureLevel& L = t.levels[level];
    const float u = s * L.width, v = tt * L.height;
    auto texel = [&](int i, int j, float* o) {
        i = WrapCoord(i, L.width, t.wrapS);
        j = WrapCoord(j, L.height, t.wrapT);
        const uint8_t* p = &L.rgba[((size_t)j * L.width + i) * 4];
        for (int c = 0; c < 4; c++)
            o[c] = p[c] / 255.0f;
    };
    if (filter == gl::NEAREST) {
        texel((int)std::floor(u), (int)std::floor(v), out);
        return;
    }
    const float uu = u - 0.5f, vv = v - 0.5f;
    const int i0 = (int)std::floor(uu), j0 = (int)std::floor(vv);
    const float a = uu - i0, b = vv - j0;
    float t00[4], t10[4], t01[4], t11[4];
    texel(i0, j0, t00);
    texel(i0 + 1, j0, t10);
    texel(i0, j0 + 1, t01);
    texel(i0 + 1, j0 + 1, t11);
    for (int c = 0; c < 4; c++)
        out[c] = (1 - a) * (1 - b) * t00[c] + a * (1 - b) * t10[c] + (1 - a) * b * t01[c] + a * b * t11[c];
}

}  // namespace

void RefSampleTexture(const TextureObject& t, float s, float tt, float lambda, float out[4])
{
    const gl::Enum minF = t.minFilter, magF = t.magFilter;
    // c = 0.5 when magnifying with LINEAR and minifying with NEAREST_MIPMAP_NEAREST / NEAREST_MIPMAP_LINEAR
    const float c = (magF == gl::LINEAR && (minF == gl::NEAREST_MIPMAP_NEAREST || minF == gl::NEAREST_MIPMAP_LINEAR))
                        ? 0.5f : 0.0f;
    if (lambda <= c) {
        SampleLevel(t, 0, magF, s, tt, out);
        return;
    }
    if (!t.MipmapFilter()) {
        SampleLevel(t, 0, minF, s, tt, out);
        return;
    }
    const int q = t.LevelCount() - 1;
    const gl::Enum levelFilter =
        (minF == gl::NEAREST_MIPMAP_NEAREST || minF == gl::NEAREST_MIPMAP_LINEAR) ? gl::NEAREST : gl::LINEAR;
    if (minF == gl::NEAREST_MIPMAP_NEAREST || minF == gl::LINEAR_MIPMAP_NEAREST) {
        int d = lambda <= 0.5f ? 0 : (int)std::ceil(lambda + 0.5f) - 1;
        d = std::min(d, q);
        SampleLevel(t, d, levelFilter, s, tt, out);
        return;
    }
    int d1 = (int)std::floor(lambda);
    if (d1 >= q) {
        SampleLevel(t, q, levelFilter, s, tt, out);
        return;
    }
    const int d2 = d1 + 1;
    const float f = lambda - std::floor(lambda);
    float a[4], b[4];
    SampleLevel(t, d1, levelFilter, s, tt, a);
    SampleLevel(t, d2, levelFilter, s, tt, b);
    for (int i = 0; i < 4; i++)
        out[i] = (1 - f) * a[i] + f * b[i];
}

RefRaster::RefRaster(int width, int height)
    : w_(width), h_(height), color_((size_t)width * height * 4, 0), depth_((size_t)width * height, 0xFFFFFF),
      stencil_((size_t)width * height, 0)
{
}

std::vector<uint8_t> RefRaster::ColorTopDown() const
{
    std::vector<uint8_t> out(color_.size());
    for (int y = 0; y < h_; y++)
        std::memcpy(&out[(size_t)y * w_ * 4], &color_[(size_t)(h_ - 1 - y) * w_ * 4], (size_t)w_ * 4);
    return out;
}

void RefRaster::Clear(const ClearOp& op)
{
    const uint32_t d = (uint32_t)std::lround(op.depth * kDepthMax);
    uint8_t c[4];
    for (int i = 0; i < 4; i++)
        c[i] = (uint8_t)std::lround(Clamp01((&op.color.x)[i]) * 255.0f);
    for (int y = 0; y < h_; y++) {
        for (int x = 0; x < w_; x++) {
            if (op.scissorTest && (x < op.scissor[0] || y < op.scissor[1] || x >= op.scissor[0] + op.scissor[2] ||
                                   y >= op.scissor[1] + op.scissor[3]))
                continue;
            const size_t i = (size_t)y * w_ + x;
            if (op.mask & gl::COLOR_BUFFER_BIT)
                for (int k = 0; k < 4; k++)
                    if (op.colorMask[k])
                        color_[i * 4 + k] = c[k];
            if ((op.mask & gl::DEPTH_BUFFER_BIT) && op.depthMask)
                depth_[i] = d;
            if (op.mask & gl::STENCIL_BUFFER_BIT)
                stencil_[i] = (uint8_t)((stencil_[i] & ~op.stencilWriteMask) | (op.stencil & op.stencilWriteMask));
        }
    }
}

// ------------------------------------------------------------------------------------------------
// Vertex stage (GL 1.x 2.10 - 2.11, NV_vertex_program for the shadow program)

RefRaster::PV RefRaster::ProcessVertex(const FFState& s, const Vertex& v)
{
    PV o;
    float eye[4];
    MatTransform(eye, s.modelview, v.pos);
    if (s.vertexProgram == 1) {
        // The shadow-volume extrusion program, instruction by instruction (registers R0..R4, v[0], v[1]).
        const float* c30 = &s.programParam30.x;
        const float* c31 = &s.programParam31.x;
        float R0[4], R1[4], R2[4], R3[4], R4[4];
        const float v0[4] = {v.pos[0], v.pos[1], v.pos[2], v.pos[3]};
        R4[0] = v.normal[0]; R4[1] = v.normal[1]; R4[2] = v.normal[2]; R4[3] = 1.0f;
        for (int i = 0; i < 4; i++) R1[i] = v0[i];
        for (int i = 0; i < 4; i++) R0[i] = -c30[i] + R1[i];
        R0[3] = Dot3(R0, R0);
        R0[3] = 1.0f / std::sqrt(std::fabs(R0[3]));
        { const float w = R0[3]; for (int i = 0; i < 4; i++) R0[i] = R0[i] * w; }
        R1[0] = Dot3(R4, R0);
        { const float sge = R1[0] >= c31[1] ? 1.0f : 0.0f; for (int i = 0; i < 4; i++) R2[i] = sge; }
        R2[3] = R2[0] * c31[0];
        for (int i = 0; i < 4; i++) R3[i] = R2[3] * R0[i];
        for (int i = 0; i < 4; i++) R3[i] = R3[i] * R2[i];
        R3[3] = c31[1];
        for (int i = 0; i < 4; i++) R1[i] = R3[i] + v0[i];
        for (int r = 0; r < 4; r++)
            o.clip[r] = R1[0] * s.mvpRows[r * 4 + 0] + R1[1] * s.mvpRows[r * 4 + 1] + R1[2] * s.mvpRows[r * 4 + 2] +
                        R1[3] * s.mvpRows[r * 4 + 3];
        o.color[0] = o.color[1] = o.color[2] = 0.0f;
        o.color[3] = 1.0f;   // o[COL0] is not written by the program
        for (int i = 0; i < 4; i++) o.tex[i] = 0.0f;
        o.fogc = 0.0f;
        return o;
    }
    MatTransform(o.clip, s.projection, eye);

    float vc[4];
    for (int i = 0; i < 4; i++)
        vc[i] = v.color[i] / 255.0f;

    if (s.lighting) {
        float n[3];
        for (int r = 0; r < 3; r++)
            n[r] = s.normalMatrix[0 * 3 + r] * v.normal[0] + s.normalMatrix[1 * 3 + r] * v.normal[1] +
                   s.normalMatrix[2 * 3 + r] * v.normal[2];
        if (s.normalize)
            Normalize3(n);
        Vec4 ma = s.material.ambient, md = s.material.diffuse, ms = s.material.specular, me = s.material.emission;
        if (s.colorMaterial) {
            const Vec4 c{vc[0], vc[1], vc[2], vc[3]};
            switch (s.colorMaterialMode) {
            case gl::AMBIENT: ma = c; break;
            case gl::DIFFUSE: md = c; break;
            case gl::AMBIENT_AND_DIFFUSE: ma = md = c; break;
            case gl::SPECULAR: ms = c; break;
            case gl::EMISSION: me = c; break;
            default: break;
            }
        }
        float V[3] = {eye[0], eye[1], eye[2]};
        if (eye[3] != 0.0f && eye[3] != 1.0f)
            for (int i = 0; i < 3; i++) V[i] /= eye[3];
        float col[3];
        const float* mA = &ma.x; const float* mD = &md.x; const float* mS = &ms.x; const float* mE = &me.x;
        const float* gA = &s.lightModelAmbient.x;
        for (int c = 0; c < 3; c++)
            col[c] = mE[c] + mA[c] * gA[c];
        for (int li = 0; li < 8; li++) {
            const LightState& L = s.lights[li];
            if (!L.enabled)
                continue;
            float VP[3], att = 1.0f;
            if (L.position.w != 0.0f) {
                for (int i = 0; i < 3; i++)
                    VP[i] = (&L.position.x)[i] / L.position.w - V[i];
                const float d = std::sqrt(Dot3(VP, VP));
                if (d > 0.0f)
                    for (int i = 0; i < 3; i++) VP[i] /= d;
                att = 1.0f / (L.k0 + L.k1 * d + L.k2 * d * d);
            } else {
                for (int i = 0; i < 3; i++)
                    VP[i] = (&L.position.x)[i];
                Normalize3(VP);
            }
            float spot = 1.0f;
            if (L.spotCutoff != 180.0f) {
                float sd[3] = {L.spotDirection.x, L.spotDirection.y, L.spotDirection.z};
                Normalize3(sd);
                const float x = -Dot3(VP, sd);
                spot = x >= std::cos(L.spotCutoff * kPi / 180.0f) ? std::pow(std::max(x, 0.0f), L.spotExponent) : 0.0f;
            }
            const float ndotl = Dot3(n, VP);
            float specF = 0.0f;
            if (ndotl > 0.0f) {
                float hv[3];
                if (s.localViewer) {
                    float e[3] = {-V[0], -V[1], -V[2]};
                    Normalize3(e);
                    for (int i = 0; i < 3; i++) hv[i] = VP[i] + e[i];
                } else {
                    hv[0] = VP[0]; hv[1] = VP[1]; hv[2] = VP[2] + 1.0f;
                }
                Normalize3(hv);
                const float nh = std::max(Dot3(n, hv), 0.0f);
                specF = s.material.shininess == 0.0f ? 1.0f : std::pow(nh, s.material.shininess);
            }
            const float* lA = &L.ambient.x; const float* lD = &L.diffuse.x; const float* lS = &L.specular.x;
            for (int c = 0; c < 3; c++)
                col[c] += att * spot *
                          (mA[c] * lA[c] + std::max(ndotl, 0.0f) * mD[c] * lD[c] + specF * mS[c] * lS[c]);
        }
        for (int c = 0; c < 3; c++)
            o.color[c] = Clamp01(col[c]);
        o.color[3] = Clamp01(md.w);
    } else {
        for (int i = 0; i < 4; i++)
            o.color[i] = vc[i];
    }

    float tc[4] = {v.tex[0], v.tex[1], v.tex[2], v.tex[3]};
    if (s.texGenModeS == gl::SPHERE_MAP || s.texGenModeT == gl::SPHERE_MAP) {
        float u[3] = {eye[0], eye[1], eye[2]};
        Normalize3(u);
        float n[3];
        for (int r = 0; r < 3; r++)
            n[r] = s.normalMatrix[0 * 3 + r] * v.normal[0] + s.normalMatrix[1 * 3 + r] * v.normal[1] +
                   s.normalMatrix[2 * 3 + r] * v.normal[2];
        if (s.normalize)
            Normalize3(n);
        const float nu = Dot3(n, u);
        const float rr[3] = {u[0] - 2.0f * n[0] * nu, u[1] - 2.0f * n[1] * nu, u[2] - 2.0f * n[2] * nu};
        const float m = 2.0f * std::sqrt(rr[0] * rr[0] + rr[1] * rr[1] + (rr[2] + 1.0f) * (rr[2] + 1.0f));
        if (s.texGenModeS == gl::SPHERE_MAP) tc[0] = rr[0] / m + 0.5f;
        if (s.texGenModeT == gl::SPHERE_MAP) tc[1] = rr[1] / m + 0.5f;
    }
    auto planeGen = [&](gl::Enum mode, const Vec4& p, float* dst) {
        if (mode == gl::OBJECT_LINEAR)
            *dst = p.x * v.pos[0] + p.y * v.pos[1] + p.z * v.pos[2] + p.w * v.pos[3];
        else if (mode == gl::EYE_LINEAR)
            *dst = p.x * eye[0] + p.y * eye[1] + p.z * eye[2] + p.w * eye[3];
    };
    planeGen(s.texGenModeS, s.texGenPlaneS, &tc[0]);
    planeGen(s.texGenModeT, s.texGenPlaneT, &tc[1]);
    MatTransform(o.tex, s.texture, tc);
    o.fogc = std::fabs(eye[2]);
    return o;
}

// ------------------------------------------------------------------------------------------------
// Clipping, primitive assembly

namespace {

struct ClipV {
    RefRaster::PV p;
};

RefRaster::PV Lerp(const RefRaster::PV& a, const RefRaster::PV& b, float t)
{
    RefRaster::PV o;
    for (int i = 0; i < 4; i++) {
        o.clip[i] = a.clip[i] + t * (b.clip[i] - a.clip[i]);
        o.color[i] = a.color[i] + t * (b.color[i] - a.color[i]);
        o.tex[i] = a.tex[i] + t * (b.tex[i] - a.tex[i]);
    }
    o.fogc = a.fogc + t * (b.fogc - a.fogc);
    return o;
}

float PlaneDist(const RefRaster::PV& p, int plane)
{
    const float* c = p.clip;
    switch (plane) {
    case 0: return c[3] + c[0];
    case 1: return c[3] - c[0];
    case 2: return c[3] + c[1];
    case 3: return c[3] - c[1];
    case 4: return c[3] + c[2];
    default: return c[3] - c[2];
    }
}

std::vector<RefRaster::PV> ClipPolygon(std::vector<RefRaster::PV> poly)
{
    for (int plane = 0; plane < 6 && !poly.empty(); plane++) {
        std::vector<RefRaster::PV> out;
        for (size_t i = 0; i < poly.size(); i++) {
            const RefRaster::PV& a = poly[i];
            const RefRaster::PV& b = poly[(i + 1) % poly.size()];
            const float da = PlaneDist(a, plane), db = PlaneDist(b, plane);
            if (da >= 0)
                out.push_back(a);
            if ((da >= 0) != (db >= 0))
                out.push_back(Lerp(a, b, da / (da - db)));
        }
        poly.swap(out);
    }
    return poly;
}

}  // namespace

RefRaster::WV RefRaster::ToWindow(const FFState& s, const PV& p) const
{
    WV o;
    const float iw = 1.0f / p.clip[3];
    const float nx = p.clip[0] * iw, ny = p.clip[1] * iw, nz = p.clip[2] * iw;
    o.x = (nx + 1.0f) * 0.5f * s.viewport[2] + s.viewport[0];
    o.y = (ny + 1.0f) * 0.5f * s.viewport[3] + s.viewport[1];
    o.z = nz * 0.5f + 0.5f;
    o.invW = iw;
    for (int i = 0; i < 4; i++) {
        o.color[i] = p.color[i];
        o.tex[i] = p.tex[i];
    }
    o.fogc = p.fogc;
    return o;
}

void RefRaster::Draw(const FFState& s, const Vertex* v, uint32_t count)
{
    if (s.prim == Prim::Triangles) {
        for (uint32_t i = 0; i + 3 <= count; i += 3)
            DrawTriangle(s, ProcessVertex(s, v[i]), ProcessVertex(s, v[i + 1]), ProcessVertex(s, v[i + 2]));
    } else if (s.prim == Prim::Lines) {
        for (uint32_t i = 0; i + 2 <= count; i += 2)
            DrawLine(s, ProcessVertex(s, v[i]), ProcessVertex(s, v[i + 1]));
    } else {
        for (uint32_t i = 0; i < count; i++) {
            const PV p = ProcessVertex(s, v[i]);
            if (PlaneDist(p, 0) < 0 || PlaneDist(p, 1) < 0 || PlaneDist(p, 2) < 0 || PlaneDist(p, 3) < 0 ||
                PlaneDist(p, 4) < 0 || PlaneDist(p, 5) < 0)
                continue;
            const WV w = ToWindow(s, p);
            float tex[4];
            for (int k = 0; k < 4; k++)
                tex[k] = w.tex[k];
            Fragment(s, (int)std::floor(w.x), (int)std::floor(w.y), w.z, w.color, tex, w.fogc, 0.0f);
        }
    }
}

void RefRaster::DrawTriangle(const FFState& s, const PV& a, const PV& b, const PV& c)
{
    std::vector<PV> poly = ClipPolygon({a, b, c});
    if (poly.size() < 3)
        return;
    std::vector<WV> wv;
    for (const PV& p : poly)
        wv.push_back(ToWindow(s, p));
    // Facing from the signed area in window coordinates (GL 2.13.1 / 3.5.1).
    double area = 0;
    for (size_t i = 0; i < wv.size(); i++) {
        const WV& p = wv[i];
        const WV& q = wv[(i + 1) % wv.size()];
        area += (double)p.x * q.y - (double)q.x * p.y;
    }
    const bool ccw = area > 0;
    const bool front = s.frontFace == gl::CCW ? ccw : !ccw;
    if (s.cullFace) {
        if (s.cullFaceMode == gl::FRONT_AND_BACK)
            return;
        if (s.cullFaceMode == gl::FRONT && front)
            return;
        if (s.cullFaceMode == gl::BACK && !front)
            return;
    }
    if (s.polygonMode == gl::LINE) {
        for (size_t i = 0; i < wv.size(); i++)
            RasterLine(s, wv[i], wv[(i + 1) % wv.size()]);
        return;
    }
    for (size_t i = 1; i + 1 < wv.size(); i++) {
        const WV t[3] = {wv[0], wv[i], wv[i + 1]};
        RasterTriangle(s, t);
    }
}

void RefRaster::RasterTriangle(const FFState& s, const WV* in)
{
    // Rasterise in display coordinates (y down, row 0 at the top), then store at the GL row.
    struct P { double x, y; };
    P p[3];
    WV v[3] = {in[0], in[1], in[2]};
    for (int i = 0; i < 3; i++)
        p[i] = P{v[i].x, (double)h_ - v[i].y};
    auto edge = [](const P& a, const P& b, double x, double y) { return (b.x - a.x) * (y - a.y) - (b.y - a.y) * (x - a.x); };
    double area = edge(p[0], p[1], p[2].x, p[2].y);
    if (area == 0)
        return;
    if (area < 0) {   // make the order clockwise on screen (interior positive)
        std::swap(p[1], p[2]);
        std::swap(v[1], v[2]);
        area = -area;
    }
    auto topLeft = [](const P& a, const P& b) { return (a.y == b.y && b.x > a.x) || (b.y < a.y); };
    const bool tl[3] = {topLeft(p[1], p[2]), topLeft(p[2], p[0]), topLeft(p[0], p[1])};

    // Window depth plane z(x, y) in display coordinates, for interpolation and the polygon offset slope.
    const double z0 = v[0].z, z1 = v[1].z, z2 = v[2].z;
    const double dzdx = ((z1 - z0) * (p[2].y - p[0].y) - (z2 - z0) * (p[1].y - p[0].y)) /
                        ((p[1].x - p[0].x) * (p[2].y - p[0].y) - (p[2].x - p[0].x) * (p[1].y - p[0].y));
    const double dzdy = ((z2 - z0) * (p[1].x - p[0].x) - (z1 - z0) * (p[2].x - p[0].x)) /
                        ((p[1].x - p[0].x) * (p[2].y - p[0].y) - (p[2].x - p[0].x) * (p[1].y - p[0].y));
    double offset = 0;
    if (s.polygonOffset)
        offset = s.offsetFactor * std::max(std::fabs(dzdx), std::fabs(dzdy)) + s.offsetUnits * (1.0 / 16777216.0);

    const int minX = std::max(0, (int)std::floor(std::min({p[0].x, p[1].x, p[2].x})));
    const int maxX = std::min(w_ - 1, (int)std::ceil(std::max({p[0].x, p[1].x, p[2].x})));
    const int minY = std::max(0, (int)std::floor(std::min({p[0].y, p[1].y, p[2].y})));
    const int maxY = std::min(h_ - 1, (int)std::ceil(std::max({p[0].y, p[1].y, p[2].y})));

    // Perspective-correct attribute at display position (x, y) (also outside the triangle, for derivatives).
    auto interp = [&](double x, double y, float* col, float* tex, float* fogc) {
        const double b0 = edge(p[1], p[2], x, y) / area;
        const double b1 = edge(p[2], p[0], x, y) / area;
        const double b2 = edge(p[0], p[1], x, y) / area;
        const double w0 = b0 * v[0].invW, w1 = b1 * v[1].invW, w2 = b2 * v[2].invW;
        const double sum = w0 + w1 + w2;
        for (int i = 0; i < 4; i++) {
            if (col)
                col[i] = (float)((w0 * v[0].color[i] + w1 * v[1].color[i] + w2 * v[2].color[i]) / sum);
            if (tex)
                tex[i] = (float)((w0 * v[0].tex[i] + w1 * v[1].tex[i] + w2 * v[2].tex[i]) / sum);
        }
        if (fogc)
            *fogc = (float)((w0 * v[0].fogc + w1 * v[1].fogc + w2 * v[2].fogc) / sum);
    };

    for (int y = minY; y <= maxY; y++) {
        for (int x = minX; x <= maxX; x++) {
            const double cx = x + 0.5, cy = y + 0.5;
            const double e0 = edge(p[1], p[2], cx, cy), e1 = edge(p[2], p[0], cx, cy), e2 = edge(p[0], p[1], cx, cy);
            if (e0 < 0 || e1 < 0 || e2 < 0)
                continue;
            if ((e0 == 0 && !tl[0]) || (e1 == 0 && !tl[1]) || (e2 == 0 && !tl[2]))
                continue;
            const double b0 = e0 / area, b1 = e1 / area, b2 = e2 / area;
            double z = b0 * z0 + b1 * z1 + b2 * z2 + offset;
            z = std::min(1.0, std::max(0.0, z));
            float col[4], tex[4], fogc;
            interp(cx, cy, col, tex, &fogc);
            float lambda = 0.0f;
            if (s.texturing && s.tex) {
                float tx[4], ty[4];
                interp(cx + 1.0, cy, nullptr, tx, nullptr);
                interp(cx, cy + 1.0, nullptr, ty, nullptr);
                const float W = (float)s.tex->levels[0].width, H = (float)s.tex->levels[0].height;
                const float u0 = tex[0] / tex[3] * W, v0 = tex[1] / tex[3] * H;
                const float dudx = tx[0] / tx[3] * W - u0, dvdx = tx[1] / tx[3] * H - v0;
                const float dudy = ty[0] / ty[3] * W - u0, dvdy = ty[1] / ty[3] * H - v0;
                const float rho = std::max(std::sqrt(dudx * dudx + dvdx * dvdx), std::sqrt(dudy * dudy + dvdy * dvdy));
                lambda = rho > 0 ? std::log2(rho) : -1000.0f;
            }
            Fragment(s, x, h_ - 1 - y, (float)z, col, tex, fogc, lambda);
        }
    }
}

void RefRaster::DrawLine(const FFState& s, const PV& a, const PV& b)
{
    // Clip the segment (parametric against the six planes).
    float t0 = 0, t1 = 1;
    for (int plane = 0; plane < 6; plane++) {
        const float da = PlaneDist(a, plane), db = PlaneDist(b, plane);
        if (da < 0 && db < 0)
            return;
        if (da < 0)
            t0 = std::max(t0, da / (da - db));
        else if (db < 0)
            t1 = std::min(t1, da / (da - db));
    }
    if (t0 > t1)
        return;
    RasterLine(s, ToWindow(s, Lerp(a, b, t0)), ToWindow(s, Lerp(a, b, t1)));
}

void RefRaster::RasterLine(const FFState& s, const WV& a, const WV& b)
{
    // Diamond-exit approximation: one fragment per pixel centre crossed along the major axis.
    const float dx = b.x - a.x, dy = b.y - a.y;
    const bool xMajor = std::fabs(dx) >= std::fabs(dy);
    const float len = xMajor ? dx : dy;
    if (len == 0)
        return;
    const float start = xMajor ? a.x : a.y, end = xMajor ? b.x : b.y;
    const int i0 = (int)std::ceil(std::min(start, end) - 0.5f), i1 = (int)std::ceil(std::max(start, end) - 0.5f);
    for (int i = i0; i < i1; i++) {
        const float t = ((i + 0.5f) - start) / len;
        if (t < 0 || t > 1)
            continue;
        const float px = a.x + t * dx, py = a.y + t * dy;
        // perspective-correct weight
        const float wa = (1 - t) * a.invW, wb = t * b.invW, sum = wa + wb;
        float col[4], tex[4];
        for (int k = 0; k < 4; k++) {
            col[k] = (wa * a.color[k] + wb * b.color[k]) / sum;
            tex[k] = (wa * a.tex[k] + wb * b.tex[k]) / sum;
        }
        const float fogc = (wa * a.fogc + wb * b.fogc) / sum;
        const float z = a.z + t * (b.z - a.z);
        const int x = xMajor ? i : (int)std::floor(px);
        const int y = xMajor ? (int)std::floor(py) : i;
        Fragment(s, x, y, z, col, tex, fogc, 0.0f);
    }
}

// ------------------------------------------------------------------------------------------------
// Per-fragment (GL 1.x 3.8 texturing, 3.9 fog, 4.1 per-fragment operations)

void RefRaster::Fragment(const FFState& s, int x, int y, float z, const float colorIn[4], const float tex[4], float fogc,
                         float lambda)
{
    if (x < 0 || y < 0 || x >= w_ || y >= h_)
        return;
    if (s.scissorTest && (x < s.scissor[0] || y < s.scissor[1] || x >= s.scissor[0] + s.scissor[2] ||
                          y >= s.scissor[1] + s.scissor[3]))
        return;
    float c[4];
    for (int i = 0; i < 4; i++)
        c[i] = Clamp01(colorIn[i]);

    if (s.texturing && s.tex) {
        float t[4];
        RefSampleTexture(*s.tex, tex[0] / tex[3], tex[1] / tex[3], lambda, t);
        const bool rgba = s.tex->baseFormat == gl::RGBA;
        switch (s.texEnvMode) {
        case gl::REPLACE:
            c[0] = t[0]; c[1] = t[1]; c[2] = t[2];
            if (rgba) c[3] = t[3];
            break;
        case gl::DECAL:
            for (int i = 0; i < 3; i++)
                c[i] = rgba ? c[i] * (1 - t[3]) + t[i] * t[3] : t[i];
            break;
        case gl::BLEND: {
            const float* cc = &s.texEnvColor.x;
            for (int i = 0; i < 3; i++)
                c[i] = c[i] * (1 - t[i]) + cc[i] * t[i];
            if (rgba) c[3] = c[3] * t[3];
            break;
        }
        default:   // MODULATE
            for (int i = 0; i < 3; i++)
                c[i] = c[i] * t[i];
            if (rgba) c[3] = c[3] * t[3];
            break;
        }
    }

    if (s.fog) {
        float f;
        switch (s.fogMode) {
        case gl::LINEAR: f = (s.fogEnd - fogc) / (s.fogEnd - s.fogStart); break;
        case gl::EXP: f = std::exp(-s.fogDensity * fogc); break;
        default: { const float d = s.fogDensity * fogc; f = std::exp(-d * d); break; }
        }
        f = Clamp01(f);
        const float* fc = &s.fogColor.x;
        for (int i = 0; i < 3; i++)
            c[i] = f * c[i] + (1 - f) * fc[i];
    }

    if (s.alphaTest && !Compare(s.alphaFunc, c[3], s.alphaRef))
        return;

    const size_t idx = (size_t)y * w_ + x;
    if (s.stencilTest) {
        const uint32_t m = s.stencilValueMask & 0xFF;
        const bool pass = Compare(s.stencilFunc, (double)((uint32_t)s.stencilRef & m), (double)(stencil_[idx] & m));
        if (!pass) {
            const uint8_t nv = StencilOpApply(s.stencilFail, stencil_[idx], s.stencilRef);
            stencil_[idx] = (uint8_t)((stencil_[idx] & ~s.stencilWriteMask) | (nv & s.stencilWriteMask));
            return;
        }
    }
    const uint32_t zq = (uint32_t)std::lround((double)z * kDepthMax);
    if (s.depthTest) {
        const bool pass = Compare(s.depthFunc, zq, depth_[idx]);
        if (!pass) {
            if (s.stencilTest) {
                const uint8_t nv = StencilOpApply(s.stencilZFail, stencil_[idx], s.stencilRef);
                stencil_[idx] = (uint8_t)((stencil_[idx] & ~s.stencilWriteMask) | (nv & s.stencilWriteMask));
            }
            return;
        }
        if (s.depthMask)
            depth_[idx] = zq;
    }
    if (s.stencilTest) {
        const uint8_t nv = StencilOpApply(s.stencilZPass, stencil_[idx], s.stencilRef);
        stencil_[idx] = (uint8_t)((stencil_[idx] & ~s.stencilWriteMask) | (nv & s.stencilWriteMask));
    }

    uint8_t* d = &color_[idx * 4];
    float out[4];
    if (s.blend) {
        const float dst[4] = {d[0] / 255.0f, d[1] / 255.0f, d[2] / 255.0f, d[3] / 255.0f};
        for (int i = 0; i < 4; i++)
            out[i] = Clamp01(c[i] * BlendFactor(s.blendSrc, i, c, dst) + dst[i] * BlendFactor(s.blendDst, i, c, dst));
    } else {
        for (int i = 0; i < 4; i++)
            out[i] = c[i];
    }
    for (int i = 0; i < 4; i++)
        if (s.colorMask[i])
            d[i] = (uint8_t)std::lround(out[i] * 255.0f);
}

}  // namespace pmr::gfx
