#include "content/convert/GeVertex.h"

#include "content/Bytes.h"

#include <cmath>
#include <cstring>

namespace pmr { namespace enh { namespace content {

static uint32_t Align(uint32_t v, uint32_t a) { return a > 1 ? (v + a - 1) / a * a : v; }
static uint32_t ElemSize(int fmt) { return fmt == 1 ? 1u : fmt == 2 ? 2u : fmt == 3 ? 4u : 0u; }

GeLayout GeVertexLayout(uint32_t vt)
{
    GeLayout l;
    l.vtype = vt;
    l.tex = (int)((vt >> kGeTexShift) & 3);
    l.color = (int)((vt >> kGeColorShift) & 7);
    l.normal = (int)((vt >> kGeNormalShift) & 3);
    l.pos = (int)((vt >> kGePosShift) & 3);
    l.weight = (int)((vt >> kGeWeightShift) & 3);
    l.index = (int)((vt >> kGeIndexShift) & 3);
    l.weights = l.weight ? (int)((vt >> kGeWeightCountShift) & 7) + 1 : 0;
    int morphs = (int)((vt >> kGeMorphCountShift) & 7) + 1;
    uint32_t off = 0, maxAlign = 1;
    if (l.weight) {
        uint32_t a = ElemSize(l.weight);
        off = Align(off, a);
        l.offWeight = off;
        off += a * (uint32_t)l.weights;
        maxAlign = a > maxAlign ? a : maxAlign;
    }
    if (l.tex) {
        uint32_t a = ElemSize(l.tex);
        off = Align(off, a);
        l.offTex = off;
        off += 2 * a;
        maxAlign = a > maxAlign ? a : maxAlign;
    }
    if (l.color) {
        uint32_t a = l.color == 7 ? 4u : 2u;
        off = Align(off, a);
        l.offColor = off;
        off += a;
        maxAlign = a > maxAlign ? a : maxAlign;
    }
    if (l.normal) {
        uint32_t a = ElemSize(l.normal);
        off = Align(off, a);
        l.offNormal = off;
        off += 3 * a;
        maxAlign = a > maxAlign ? a : maxAlign;
    }
    if (l.pos) {
        uint32_t a = ElemSize(l.pos);
        off = Align(off, a);
        l.offPos = off;
        off += 3 * a;
        maxAlign = a > maxAlign ? a : maxAlign;
    }
    l.size = Align(off, maxAlign);
    l.valid = l.pos != 0 && l.index == 0 && morphs == 1 && !(vt & kGeThrough) && (l.color == 0 || l.color >= 4);
    return l;
}

static float F32(const uint8_t* p)
{
    uint32_t u = Le32(p);
    float f;
    std::memcpy(&f, &u, 4);
    return f;
}

// Signed component (normals, positions).
static float Signed(const uint8_t* p, int fmt)
{
    if (fmt == 1)
        return (float)(int8_t)p[0] / 128.0f;
    if (fmt == 2)
        return (float)(int16_t)Le16(p) / 32768.0f;
    return F32(p);
}

// Unsigned component (texture coordinates, weights).
static float Unsigned(const uint8_t* p, int fmt)
{
    if (fmt == 1)
        return (float)p[0] / 128.0f;
    if (fmt == 2)
        return (float)Le16(p) / 32768.0f;
    return F32(p);
}

static uint8_t Expand(uint32_t v, int bits) { return (uint8_t)(bits == 4 ? v * 17 : bits == 5 ? (v << 3) | (v >> 2) : (v << 2) | (v >> 4)); }

bool DecodeGeVertices(const uint8_t* p, size_t avail, const GeLayout& lay, uint32_t count, const GeScale& sc, std::vector<GeVertex>& out)
{
    if (!lay.valid || !lay.size || (uint64_t)lay.size * count > avail)
        return false;
    uint32_t es;
    for (uint32_t i = 0; i < count; i++) {
        const uint8_t* v = p + (size_t)lay.size * i;
        GeVertex g;
        g.raw = v;
        if (lay.weight) {
            es = ElemSize(lay.weight);
            for (int k = 0; k < lay.weights && k < 8; k++)
                g.weight[k] = Unsigned(v + lay.offWeight + es * (uint32_t)k, lay.weight);
        }
        if (lay.tex) {
            es = ElemSize(lay.tex);
            for (int k = 0; k < 2; k++) {
                float t = Unsigned(v + lay.offTex + es * (uint32_t)k, lay.tex);
                g.uv[k] = t * sc.uv[k];
            }
        }
        if (lay.color) {
            const uint8_t* c = v + lay.offColor;
            if (lay.color == 7) {
                std::memcpy(g.rgba, c, 4);
            } else {
                uint32_t w = Le16(c);
                if (lay.color == 6) {   // ABGR4444: R in the low nibble
                    for (int k = 0; k < 4; k++)
                        g.rgba[k] = Expand((w >> (4 * k)) & 15, 4);
                } else if (lay.color == 5) {   // ABGR5551
                    g.rgba[0] = Expand(w & 31, 5);
                    g.rgba[1] = Expand((w >> 5) & 31, 5);
                    g.rgba[2] = Expand((w >> 10) & 31, 5);
                    g.rgba[3] = (w >> 15) ? 255 : 0;
                } else {   // BGR5650
                    g.rgba[0] = Expand(w & 31, 5);
                    g.rgba[1] = Expand((w >> 5) & 63, 6);
                    g.rgba[2] = Expand((w >> 11) & 31, 5);
                    g.rgba[3] = 255;
                }
            }
        }
        if (lay.normal) {
            es = ElemSize(lay.normal);
            float n[3], len = 0;
            for (int k = 0; k < 3; k++) {
                n[k] = Signed(v + lay.offNormal + es * (uint32_t)k, lay.normal);
                len += n[k] * n[k];
            }
            len = std::sqrt(len);
            for (int k = 0; k < 3; k++)
                g.normal[k] = len > 0 ? n[k] / len : 0.0f;
        }
        es = ElemSize(lay.pos);
        for (int k = 0; k < 3; k++) {
            const uint8_t* c = v + lay.offPos + es * (uint32_t)k;
            if (lay.pos == 3) {
                g.pos[k] = F32(c);
            } else if (!sc.sourceExact) {
                g.pos[k] = Signed(c, lay.pos) * sc.pos[k];
            } else {
                int q = lay.pos == 1 ? (int)(int8_t)c[0] : (int)(int16_t)Le16(c);
                float full = lay.pos == 1 ? 127.0f : 32767.0f;
                float x = q > 0 ? (float)q + 0.5f : q < 0 ? (float)q - 0.5f : 0.0f;
                g.pos[k] = x / full * sc.pos[k];
            }
        }
        out.push_back(g);
    }
    return true;
}

bool GeSamePosition(const GeLayout& lay, const GeVertex& a, const GeVertex& b)
{
    uint32_t n = 3 * ElemSize(lay.pos);
    return a.raw && b.raw && std::memcmp(a.raw + lay.offPos, b.raw + lay.offPos, n) == 0;
}

bool GeTriangulate(int prim, const std::vector<GeVertex>& v, size_t first, size_t count, const GeLayout& lay, std::vector<uint32_t>& tris)
{
    if (first + count > v.size())
        return false;
    if (prim == 3) {
        for (size_t t = 0; t + 3 <= count; t += 3)
            for (size_t k = 0; k < 3; k++)
                tris.push_back((uint32_t)(t + k));
        return true;
    }
    if (prim != 4)
        return false;
    for (size_t t = 0; t + 2 < count; t++) {
        size_t a = t, b = t + 1, c = t + 2;
        if (t & 1) {
            a = t + 1;
            b = t;
        }
        const GeVertex &va = v[first + a], &vb = v[first + b], &vc = v[first + c];
        if (GeSamePosition(lay, va, vb) || GeSamePosition(lay, vb, vc) || GeSamePosition(lay, va, vc))
            continue;
        tris.push_back((uint32_t)a);
        tris.push_back((uint32_t)b);
        tris.push_back((uint32_t)c);
    }
    return true;
}

} } }
