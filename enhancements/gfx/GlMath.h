// Column-major 4x4 matrix helpers with OpenGL 1.x semantics (float math, as the GL matrix stacks), and the
// GLU matrix / mipmap functions the game calls (gluPerspective, gluBuild2DMipmaps).
#pragma once

#include <cstdint>
#include <vector>

namespace pmr::gfx {

// out = a * b (column-major, GL's glMultMatrix order: the current matrix a is post-multiplied by b).
void MatMul(float out[16], const float a[16], const float b[16]);
void MatIdentity(float m[16]);
// out = m * v (column vector).
void MatTransform(float out[4], const float m[16], const float v[4]);
// Inverse transpose of the upper 3x3 (column-major 3x3 out). A singular matrix gives zeros.
void NormalMatrix(float out[9], const float m[16]);
// General 4x4 inverse (for eye-linear texgen planes and NV inverse matrices). Returns false if singular.
bool MatInverse(float out[16], const float m[16]);

// glOrtho / gluPerspective as matrices (computed in double like the GL / GLU entry points take them,
// then rounded to float when multiplied into the float matrix stack).
void OrthoMatrix(double out[16], double l, double r, double b, double t, double n, double f);
// glFrustum's matrix.
void FrustumMatrix(double out[16], double l, double r, double b, double t, double n, double f);
// gluPerspective in the GLU 1.2 form (glu32.dll lineage): glFrustum(-ymax * aspect, ymax * aspect, -ymax,
// ymax, n, f) with ymax = n * tan(fovy * pi / 360) -- the same as the shared GLU replacement (gfx/Glu.h,
// library pmr_enh_glu) that the game build links. Returns false for a degenerate frustum (GL ignores it).
bool PerspectiveMatrix(double out[16], double fovy, double aspect, double zNear, double zFar);

// How gluBuild2DMipmaps averages 2x2 texel blocks (GlContext::Build2DMipmaps; the game build gets its
// mipmaps from the shared GLU replacement gfx/Glu.h, which uses the first form). Both per component.
enum class MipRounding {
    // SGI sample implementation halveImage_ubyte / halve1Dimage_ubyte (glu32, libGLU, Apple's GLU):
    // (a + b + c + d + 2) / 4 on bytes; one-pixel-wide images (a + b) / 2.
    Glu13Byte,
    // Alternative rounding (gfx/README.md 2.4): bytes widened to ushort
    // (x * 257), averaged with + 2, narrowed with >> 8; 1-wide images (a + b + 1) / 2 in that domain.
    Glu12Ushort,
};

// Next level of a mipmap chain from an RGBA8 image (w x h, both powers of two or 1). Returns the
// halved image; size out in nw / nh.
std::vector<uint8_t> HalveRGBA(const std::vector<uint8_t>& src, int w, int h, int* nw, int* nh, MipRounding r);

}  // namespace pmr::gfx
