#include "gfx/GlMath.h"

#include <cmath>
#include <cstring>

namespace pmr::gfx {

void MatMul(float out[16], const float a[16], const float b[16])
{
    float r[16];
    for (int c = 0; c < 4; c++)
        for (int row = 0; row < 4; row++)
            r[c * 4 + row] = a[0 * 4 + row] * b[c * 4 + 0] + a[1 * 4 + row] * b[c * 4 + 1] +
                             a[2 * 4 + row] * b[c * 4 + 2] + a[3 * 4 + row] * b[c * 4 + 3];
    std::memcpy(out, r, sizeof(r));
}

void MatIdentity(float m[16])
{
    for (int i = 0; i < 16; i++)
        m[i] = (i % 5 == 0) ? 1.0f : 0.0f;
}

void MatTransform(float out[4], const float m[16], const float v[4])
{
    float r[4];
    for (int row = 0; row < 4; row++)
        r[row] = m[0 + row] * v[0] + m[4 + row] * v[1] + m[8 + row] * v[2] + m[12 + row] * v[3];
    std::memcpy(out, r, sizeof(r));
}

void NormalMatrix(float out[9], const float m[16])
{
    // upper 3x3, a[row][col]
    const double a00 = m[0], a10 = m[1], a20 = m[2];
    const double a01 = m[4], a11 = m[5], a21 = m[6];
    const double a02 = m[8], a12 = m[9], a22 = m[10];
    const double c00 = a11 * a22 - a12 * a21, c01 = a12 * a20 - a10 * a22, c02 = a10 * a21 - a11 * a20;
    const double c10 = a02 * a21 - a01 * a22, c11 = a00 * a22 - a02 * a20, c12 = a01 * a20 - a00 * a21;
    const double c20 = a01 * a12 - a02 * a11, c21 = a02 * a10 - a00 * a12, c22 = a00 * a11 - a01 * a10;
    const double det = a00 * c00 + a01 * c01 + a02 * c02;
    if (det == 0.0) {
        std::memset(out, 0, sizeof(float) * 9);
        return;
    }
    const double inv = 1.0 / det;
    // inverse = adj / det where adj[i][j] = cofactor[j][i]; inverse transpose = cofactor / det.
    // out is column-major: out[col * 3 + row] = cof[row][col] / det.
    const double cof[3][3] = {{c00, c01, c02}, {c10, c11, c12}, {c20, c21, c22}};
    for (int col = 0; col < 3; col++)
        for (int row = 0; row < 3; row++)
            out[col * 3 + row] = (float)(cof[row][col] * inv);
}

bool MatInverse(float out[16], const float m[16])
{
    double inv[16], det;
    const float* a = m;
    inv[0] = a[5] * a[10] * a[15] - a[5] * a[11] * a[14] - a[9] * a[6] * a[15] + a[9] * a[7] * a[14] +
             a[13] * a[6] * a[11] - a[13] * a[7] * a[10];
    inv[4] = -a[4] * a[10] * a[15] + a[4] * a[11] * a[14] + a[8] * a[6] * a[15] - a[8] * a[7] * a[14] -
             a[12] * a[6] * a[11] + a[12] * a[7] * a[10];
    inv[8] = a[4] * a[9] * a[15] - a[4] * a[11] * a[13] - a[8] * a[5] * a[15] + a[8] * a[7] * a[13] +
             a[12] * a[5] * a[11] - a[12] * a[7] * a[9];
    inv[12] = -a[4] * a[9] * a[14] + a[4] * a[10] * a[13] + a[8] * a[5] * a[14] - a[8] * a[6] * a[13] -
              a[12] * a[5] * a[10] + a[12] * a[6] * a[9];
    inv[1] = -a[1] * a[10] * a[15] + a[1] * a[11] * a[14] + a[9] * a[2] * a[15] - a[9] * a[3] * a[14] -
             a[13] * a[2] * a[11] + a[13] * a[3] * a[10];
    inv[5] = a[0] * a[10] * a[15] - a[0] * a[11] * a[14] - a[8] * a[2] * a[15] + a[8] * a[3] * a[14] +
             a[12] * a[2] * a[11] - a[12] * a[3] * a[10];
    inv[9] = -a[0] * a[9] * a[15] + a[0] * a[11] * a[13] + a[8] * a[1] * a[15] - a[8] * a[3] * a[13] -
             a[12] * a[1] * a[11] + a[12] * a[3] * a[9];
    inv[13] = a[0] * a[9] * a[14] - a[0] * a[10] * a[13] - a[8] * a[1] * a[14] + a[8] * a[2] * a[13] +
              a[12] * a[1] * a[10] - a[12] * a[2] * a[9];
    inv[2] = a[1] * a[6] * a[15] - a[1] * a[7] * a[14] - a[5] * a[2] * a[15] + a[5] * a[3] * a[14] +
             a[13] * a[2] * a[7] - a[13] * a[3] * a[6];
    inv[6] = -a[0] * a[6] * a[15] + a[0] * a[7] * a[14] + a[4] * a[2] * a[15] - a[4] * a[3] * a[14] -
             a[12] * a[2] * a[7] + a[12] * a[3] * a[6];
    inv[10] = a[0] * a[5] * a[15] - a[0] * a[7] * a[13] - a[4] * a[1] * a[15] + a[4] * a[3] * a[13] +
              a[12] * a[1] * a[7] - a[12] * a[3] * a[5];
    inv[14] = -a[0] * a[5] * a[14] + a[0] * a[6] * a[13] + a[4] * a[1] * a[14] - a[4] * a[2] * a[13] -
              a[12] * a[1] * a[6] + a[12] * a[2] * a[5];
    inv[3] = -a[1] * a[6] * a[11] + a[1] * a[7] * a[10] + a[5] * a[2] * a[11] - a[5] * a[3] * a[10] -
             a[9] * a[2] * a[7] + a[9] * a[3] * a[6];
    inv[7] = a[0] * a[6] * a[11] - a[0] * a[7] * a[10] - a[4] * a[2] * a[11] + a[4] * a[3] * a[10] +
             a[8] * a[2] * a[7] - a[8] * a[3] * a[6];
    inv[11] = -a[0] * a[5] * a[11] + a[0] * a[7] * a[9] + a[4] * a[1] * a[11] - a[4] * a[3] * a[9] -
              a[8] * a[1] * a[7] + a[8] * a[3] * a[5];
    inv[15] = a[0] * a[5] * a[10] - a[0] * a[6] * a[9] - a[4] * a[1] * a[10] + a[4] * a[2] * a[9] +
              a[8] * a[1] * a[6] - a[8] * a[2] * a[5];
    det = a[0] * inv[0] + a[1] * inv[4] + a[2] * inv[8] + a[3] * inv[12];
    if (det == 0.0)
        return false;
    det = 1.0 / det;
    for (int i = 0; i < 16; i++)
        out[i] = (float)(inv[i] * det);
    return true;
}

void OrthoMatrix(double o[16], double l, double r, double b, double t, double n, double f)
{
    for (int i = 0; i < 16; i++)
        o[i] = 0.0;
    o[0] = 2.0 / (r - l);
    o[5] = 2.0 / (t - b);
    o[10] = -2.0 / (f - n);
    o[12] = -(r + l) / (r - l);
    o[13] = -(t + b) / (t - b);
    o[14] = -(f + n) / (f - n);
    o[15] = 1.0;
}

void FrustumMatrix(double o[16], double l, double r, double b, double t, double n, double f)
{
    for (int i = 0; i < 16; i++)
        o[i] = 0.0;
    o[0] = 2.0 * n / (r - l);
    o[5] = 2.0 * n / (t - b);
    o[8] = (r + l) / (r - l);
    o[9] = (t + b) / (t - b);
    o[10] = -(f + n) / (f - n);
    o[11] = -1.0;
    o[14] = -2.0 * f * n / (f - n);
}

bool PerspectiveMatrix(double o[16], double fovy, double aspect, double zNear, double zFar)
{
    const double ymax = zNear * std::tan(fovy * 3.14159265358979323846 / 360.0);
    const double ymin = -ymax;
    const double l = ymin * aspect, r = ymax * aspect;
    if (zNear <= 0.0 || zFar <= 0.0 || l == r || ymin == ymax || zNear == zFar)
        return false;
    FrustumMatrix(o, l, r, ymin, ymax, zNear, zFar);
    return true;
}

std::vector<uint8_t> HalveRGBA(const std::vector<uint8_t>& src, int w, int h, int* nw, int* nh, MipRounding r)
{
    const int ow = w > 1 ? w / 2 : 1;
    const int oh = h > 1 ? h / 2 : 1;
    *nw = ow;
    *nh = oh;
    std::vector<uint8_t> out((size_t)ow * oh * 4);
    auto px = [&](int x, int y, int c) -> unsigned { return src[((size_t)y * w + x) * 4 + c]; };
    for (int y = 0; y < oh; y++) {
        for (int x = 0; x < ow; x++) {
            for (int c = 0; c < 4; c++) {
                unsigned v;
                if (w > 1 && h > 1) {
                    const unsigned a = px(2 * x, 2 * y, c), b = px(2 * x + 1, 2 * y, c);
                    const unsigned d = px(2 * x, 2 * y + 1, c), e = px(2 * x + 1, 2 * y + 1, c);
                    if (r == MipRounding::Glu12Ushort)
                        v = ((a * 257 + b * 257 + d * 257 + e * 257 + 2) / 4) >> 8;
                    else
                        v = (a + b + d + e + 2) / 4;
                } else {
                    // one dimension is already 1: average along the other
                    const int x0 = w > 1 ? 2 * x : x, y0 = h > 1 ? 2 * y : y;
                    const int x1 = w > 1 ? 2 * x + 1 : x, y1 = h > 1 ? 2 * y + 1 : y;
                    const unsigned a = px(x0, y0, c), b = px(x1, y1, c);
                    if (r == MipRounding::Glu12Ushort)
                        v = ((a * 257 + b * 257 + 1) / 2) >> 8;
                    else
                        v = (a + b) / 2;
                }
                out[((size_t)y * ow + x) * 4 + c] = (uint8_t)v;
            }
        }
    }
    return out;
}

}  // namespace pmr::gfx
