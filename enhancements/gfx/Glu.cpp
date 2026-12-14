// Portions follow the SGI OpenGL Sample Implementation GLU (project.c, mipmap.c, quad.c), used under
// SGI Free Software License B 2.0:
//   SGI FREE SOFTWARE LICENSE B (Version 2.0, Sept. 18, 2008)
//   Copyright (C) 1991-2000 Silicon Graphics, Inc. All Rights Reserved.
//
//   Permission is hereby granted, free of charge, to any person obtaining a
//   copy of this software and associated documentation files (the "Software"),
//   to deal in the Software without restriction, including without limitation
//   the rights to use, copy, modify, merge, publish, distribute, sublicense,
//   and/or sell copies of the Software, and to permit persons to whom the
//   Software is furnished to do so, subject to the following conditions:
//
//   The above copyright notice including the dates of first publication and
//   either this permission notice or a reference to
//   http://oss.sgi.com/projects/FreeB/
//   shall be included in all copies or substantial portions of the Software.
//
//   THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
//   OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
//   FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL
//   SILICON GRAPHICS, INC. BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY,
//   WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF
//   OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
//   SOFTWARE.
//
//   Except as contained in this notice, the name of Silicon Graphics, Inc.
//   shall not be used in advertising or otherwise to promote the sale, use or
//   other dealings in this Software without prior written authorization from
//   Silicon Graphics, Inc.

// GLU replacement (see Glu.h).
#include "gfx/Glu.h"

#include <cmath>
#include <cstring>

namespace pmr { namespace enh { namespace glu {

namespace {

const double kPi = 3.14159265358979323846;

const unsigned GL_UNSIGNED_BYTE_ = 0x1401;
const unsigned GL_TRIANGLE_FAN_ = 0x0006;
const unsigned GL_QUAD_STRIP_ = 0x0008;
const unsigned GL_UNPACK_SWAP_BYTES_ = 0x0CF0;
const unsigned GL_UNPACK_ROW_LENGTH_ = 0x0CF2;
const unsigned GL_UNPACK_SKIP_ROWS_ = 0x0CF3;
const unsigned GL_UNPACK_SKIP_PIXELS_ = 0x0CF4;
const unsigned GL_UNPACK_ALIGNMENT_ = 0x0CF5;
const unsigned GL_MAX_TEXTURE_SIZE_ = 0x0D33;

// halve1Dimage_ubyte: a one-pixel-wide or one-pixel-high image, pairs averaged with truncation.
void Halve1D(int components, int width, int height, const uint8_t* in, uint8_t* out, int ysize)
{
    uint8_t* dest = out;
    if (height == 1) {
        int halfWidth = width / 2;
        const uint8_t* src = in;
        for (int j = 0; j < halfWidth; j++) {
            for (int k = 0; k < components; k++, src++)
                *dest++ = (uint8_t)((src[0] + src[components]) / 2);
            src += components;
        }
    } else {
        int halfHeight = height / 2;
        int padBytes = ysize - width * components;
        const uint8_t* src = in;
        for (int j = 0; j < halfHeight; j++) {
            for (int k = 0; k < components; k++, src++)
                *dest++ = (uint8_t)((src[0] + src[ysize]) / 2);
            src += padBytes;
            src += ysize;
        }
    }
}

} // namespace

GLFunctions& ActiveGL()
{
    static GLFunctions gl;
    return gl;
}

bool LoadGLFunctions(void* (*getProc)(const char* name), GLFunctions* gl)
{
    if (!getProc || !gl)
        return false;
    gl->MultMatrixd = (void(PMR_GL_APIENTRY*)(const double*))getProc("glMultMatrixd");
    gl->GetIntegerv = (void(PMR_GL_APIENTRY*)(unsigned, int*))getProc("glGetIntegerv");
    gl->PixelStorei = (void(PMR_GL_APIENTRY*)(unsigned, int))getProc("glPixelStorei");
    gl->TexImage2D = (void(PMR_GL_APIENTRY*)(unsigned, int, int, int, int, int, unsigned, unsigned, const void*))getProc(
        "glTexImage2D");
    gl->Begin = (void(PMR_GL_APIENTRY*)(unsigned))getProc("glBegin");
    gl->End = (void(PMR_GL_APIENTRY*)())getProc("glEnd");
    gl->Normal3f = (void(PMR_GL_APIENTRY*)(float, float, float))getProc("glNormal3f");
    gl->Vertex3f = (void(PMR_GL_APIENTRY*)(float, float, float))getProc("glVertex3f");
    return gl->MultMatrixd && gl->GetIntegerv && gl->PixelStorei && gl->TexImage2D && gl->Begin && gl->End &&
           gl->Normal3f && gl->Vertex3f;
}

// ---- gluPerspective ---------------------------------------------------------------------------

bool PerspectiveMatrix(double fovy, double aspect, double zNear, double zFar, double m[16])
{
    double radians = fovy / 2 * kPi / 180;
    double deltaZ = zFar - zNear;
    double sine = std::sin(radians);
    if (deltaZ == 0 || sine == 0 || aspect == 0)
        return false;
    double cotangent = std::cos(radians) / sine;
    for (int i = 0; i < 16; i++)
        m[i] = (i % 5 == 0) ? 1.0 : 0.0;
    m[0] = cotangent / aspect;
    m[5] = cotangent;
    m[10] = -(zFar + zNear) / deltaZ;
    m[11] = -1;
    m[14] = -2 * zNear * zFar / deltaZ;
    m[15] = 0;
    return true;
}

void Perspective(const GLFunctions& gl, double fovy, double aspect, double zNear, double zFar)
{
    double m[16];
    if (PerspectiveMatrix(fovy, aspect, zNear, zFar, m) && gl.MultMatrixd)
        gl.MultMatrixd(m);
}

// ---- gluBuild2DMipmaps ------------------------------------------------------------------------

int NearestPower(unsigned value)
{
    int i = 1;
    if (value == 0)
        return -1;
    for (;;) {
        if (value == 1)
            return i;
        if (value == 3)
            return i * 4;
        value >>= 1;
        i *= 2;
    }
}

int ComputeLog(unsigned value)
{
    int i = 0;
    if (value == 0)
        return -1;
    for (;;) {
        if (value & 1)
            return value == 1 ? i : -1;
        value >>= 1;
        i++;
    }
}

int ComponentsOf(unsigned format)
{
    switch (format) {
    case 0x1903:   // GL_RED
    case 0x1904:   // GL_GREEN
    case 0x1905:   // GL_BLUE
    case 0x1906:   // GL_ALPHA
    case 0x1909:   // GL_LUMINANCE
    case 0x1900:   // GL_COLOR_INDEX
    case 0x1901:   // GL_STENCIL_INDEX
    case 0x1902:   // GL_DEPTH_COMPONENT
        return 1;
    case 0x190A:   // GL_LUMINANCE_ALPHA
        return 2;
    case 0x1907:   // GL_RGB
    case 0x80E0:   // GL_BGR
        return 3;
    case 0x1908:   // GL_RGBA
    case 0x80E1:   // GL_BGRA
        return 4;
    default:
        return 0;
    }
}

void HalveImageUbyte(int components, int width, int height, const uint8_t* in, uint8_t* out, int ysize)
{
    if (width == 1 || height == 1) {
        Halve1D(components, width, height, in, out, ysize);
        return;
    }
    int newwidth = width / 2;
    int newheight = height / 2;
    int padBytes = ysize - width * components;
    uint8_t* s = out;
    const uint8_t* t = in;
    for (int i = 0; i < newheight; i++) {
        for (int j = 0; j < newwidth; j++) {
            for (int k = 0; k < components; k++) {
                s[0] = (uint8_t)((t[0] + t[components] + t[ysize] + t[ysize + components] + 2) / 4);
                s++;
                t++;
            }
            t += components;
        }
        t += padBytes;
        t += ysize;
    }
}

// scale_internal_ubyte: box filter from widthIn x heightIn to widthOut x heightOut, in float, the
// result truncated. It keeps GLU's quirk that the left / right edge columns of a box move one
// pixel to the right per row inside the box. Reads that GLU makes past the image edge (always
// with weight 0) are clamped to the edge here.
void ScaleImageUbyte(int components, int widthIn, int heightIn, const uint8_t* in, int widthOut, int heightOut,
                     uint8_t* out, int ysize)
{
    if (widthIn == widthOut * 2 && heightIn == heightOut * 2) {
        HalveImageUbyte(components, widthIn, heightIn, in, out, ysize);
        return;
    }
    auto px = [&](int x, int y, int k) -> float {
        if (x >= widthIn)
            x = widthIn - 1;
        if (y >= heightIn)
            y = heightIn - 1;
        return (float)in[(size_t)y * (size_t)ysize + (size_t)x * (size_t)components + (size_t)k];
    };
    float convy = (float)heightIn / heightOut;
    float convx = (float)widthIn / widthOut;
    int convyInt = (int)std::floor(convy);
    float convyFloat = convy - convyInt;
    int convxInt = (int)std::floor(convx);
    float convxFloat = convx - convxInt;
    float area = convx * convy;

    int lowyInt = 0;
    float lowyFloat = 0;
    int highyInt = convyInt;
    float highyFloat = convyFloat;
    for (int i = 0; i < heightOut; i++) {
        int lowxInt = 0;
        float lowxFloat = 0;
        int highxInt = convxInt;
        float highxFloat = convxFloat;
        for (int j = 0; j < widthOut; j++) {
            float totals[4] = { 0, 0, 0, 0 };
            if (highyInt > lowyInt && highxInt > lowxInt) {
                // first row
                float yPercent = 1 - lowyFloat;
                float percent = yPercent * (1 - lowxFloat);
                for (int k = 0; k < components; k++)
                    totals[k] += px(lowxInt, lowyInt, k) * percent;
                int l;
                for (l = lowxInt + 1; l < highxInt; l++)
                    for (int k = 0; k < components; k++)
                        totals[k] += px(l, lowyInt, k) * yPercent;
                percent = yPercent * highxFloat;
                for (int k = 0; k < components; k++)
                    totals[k] += px(highxInt, lowyInt, k) * percent;
                // last row
                yPercent = highyFloat;
                percent = yPercent * (1 - lowxFloat);
                for (int k = 0; k < components; k++)
                    totals[k] += px(lowxInt, highyInt, k) * percent;
                for (l = lowxInt + 1; l < highxInt; l++)
                    for (int k = 0; k < components; k++)
                        totals[k] += px(l, highyInt, k) * yPercent;
                percent = yPercent * highxFloat;
                for (int k = 0; k < components; k++)
                    totals[k] += px(highxInt, highyInt, k) * percent;
                // first and last column (GLU's left / right pointers advance a pixel per row)
                int drift = 0;
                for (int m = lowyInt + 1; m < highyInt; m++, drift++) {
                    for (int k = 0; k < components; k++)
                        totals[k] += px(lowxInt + drift, m, k) * (1 - lowxFloat) + px(highxInt + drift, m, k) * highxFloat;
                }
            } else if (highyInt > lowyInt) {
                float xPercent = highxFloat - lowxFloat;
                float percent = (1 - lowyFloat) * xPercent;
                for (int k = 0; k < components; k++)
                    totals[k] += px(lowxInt, lowyInt, k) * percent;
                int m;
                for (m = lowyInt + 1; m < highyInt; m++)
                    for (int k = 0; k < components; k++)
                        totals[k] += px(lowxInt, m, k) * xPercent;
                percent = xPercent * highyFloat;
                for (int k = 0; k < components; k++)
                    totals[k] += px(lowxInt, highyInt, k) * percent;
            } else if (highxInt > lowxInt) {
                float yPercent = highyFloat - lowyFloat;
                float percent = (1 - lowxFloat) * yPercent;
                for (int k = 0; k < components; k++)
                    totals[k] += px(lowxInt, lowyInt, k) * percent;
                int l;
                for (l = lowxInt + 1; l < highxInt; l++)
                    for (int k = 0; k < components; k++)
                        totals[k] += px(l, lowyInt, k) * yPercent;
                percent = yPercent * highxFloat;
                for (int k = 0; k < components; k++)
                    totals[k] += px(highxInt, lowyInt, k) * percent;
            } else {
                float percent = (highyFloat - lowyFloat) * (highxFloat - lowxFloat);
                for (int k = 0; k < components; k++)
                    totals[k] += px(lowxInt, lowyInt, k) * percent;
            }
            // body
            for (int m = lowyInt + 1; m < highyInt; m++)
                for (int l = lowxInt + 1; l < highxInt; l++)
                    for (int k = 0; k < components; k++)
                        totals[k] += px(l, m, k);
            uint8_t* o = out + ((size_t)j + (size_t)i * (size_t)widthOut) * (size_t)components;
            for (int k = 0; k < components; k++)
                o[k] = (uint8_t)(totals[k] / area);
            lowxInt = highxInt;
            lowxFloat = highxFloat;
            highxInt += convxInt;
            highxFloat += convxFloat;
            if (highxFloat > 1) {
                highxFloat -= 1.0f;
                highxInt++;
            }
        }
        lowyInt = highyInt;
        lowyFloat = highyFloat;
        highyInt += convyInt;
        highyFloat += convyFloat;
        if (highyFloat > 1) {
            highyFloat -= 1.0f;
            highyInt++;
        }
    }
}

std::vector<MipLevel> BuildMipmapLevels(const uint8_t* data, int width, int height, int components,
                                        const Unpack& unpack, int maxSize)
{
    std::vector<MipLevel> levels;
    if (width < 1 || height < 1 || components < 1)
        return levels;
    int newwidth = NearestPower((unsigned)width);
    int newheight = NearestPower((unsigned)height);
    if (maxSize > 0) {
        if (newwidth > maxSize)
            newwidth = maxSize;
        if (newheight > maxSize)
            newheight = maxSize;
    }
    int count = ComputeLog((unsigned)newwidth);
    int l2 = ComputeLog((unsigned)newheight);
    if (l2 > count)
        count = l2;
    int groupsPerLine = unpack.rowLength > 0 ? unpack.rowLength : width;
    int rowsize = groupsPerLine * components;
    int align = unpack.alignment > 0 ? unpack.alignment : 1;
    if (rowsize % align)
        rowsize += align - rowsize % align;
    const uint8_t* src = data + (size_t)unpack.skipRows * (size_t)rowsize + (size_t)unpack.skipPixels * (size_t)components;

    const uint8_t* cur;
    int curRow, cw, ch;
    if (width == newwidth && height == newheight) {
        MipLevel l0;
        l0.width = width;
        l0.height = height;
        levels.push_back(l0);   // uploaded from the caller's data
        cur = src;
        curRow = rowsize;
    } else {
        MipLevel l0;
        l0.width = newwidth;
        l0.height = newheight;
        l0.pixels.resize((size_t)newwidth * (size_t)newheight * (size_t)components);
        ScaleImageUbyte(components, width, height, src, newwidth, newheight, l0.pixels.data(), rowsize);
        levels.push_back(std::move(l0));
        cur = nullptr;
        curRow = newwidth * components;
    }
    cw = newwidth;
    ch = newheight;
    for (int level = 1; level <= count; level++) {
        if (!cur)
            cur = levels.back().pixels.data();
        MipLevel next;
        next.width = cw > 1 ? cw / 2 : 1;
        next.height = ch > 1 ? ch / 2 : 1;
        next.pixels.resize((size_t)next.width * (size_t)next.height * (size_t)components);
        HalveImageUbyte(components, cw, ch, cur, next.pixels.data(), curRow);
        levels.push_back(std::move(next));
        cur = levels.back().pixels.data();
        cw = levels.back().width;
        ch = levels.back().height;
        curRow = cw * components;
    }
    return levels;
}

int Build2DMipmaps(const GLFunctions& gl, unsigned target, int internalFormat, int width, int height, unsigned format,
                   unsigned type, const void* data)
{
    int components = ComponentsOf(format);
    if (components == 0 || type != GL_UNSIGNED_BYTE_)
        return GLU_INVALID_ENUM;
    if (width < 1 || height < 1)
        return GLU_INVALID_VALUE;
    Unpack u;
    int swapBytes = 0, maxSize = 0;
    gl.GetIntegerv(GL_UNPACK_ALIGNMENT_, &u.alignment);
    gl.GetIntegerv(GL_UNPACK_ROW_LENGTH_, &u.rowLength);
    gl.GetIntegerv(GL_UNPACK_SKIP_ROWS_, &u.skipRows);
    gl.GetIntegerv(GL_UNPACK_SKIP_PIXELS_, &u.skipPixels);
    gl.GetIntegerv(GL_UNPACK_SWAP_BYTES_, &swapBytes);
    gl.GetIntegerv(GL_MAX_TEXTURE_SIZE_, &maxSize);
    std::vector<MipLevel> levels = BuildMipmapLevels((const uint8_t*)data, width, height, components, u, maxSize);
    if (levels.empty())
        return GLU_OUT_OF_MEMORY;

    // as gluBuild2DMipmapLevelsCore: GL_UNPACK_ALIGNMENT stays the caller's throughout
    gl.PixelStorei(GL_UNPACK_SKIP_ROWS_, 0);
    gl.PixelStorei(GL_UNPACK_SKIP_PIXELS_, 0);
    gl.PixelStorei(GL_UNPACK_ROW_LENGTH_, 0);
    size_t level = 0;
    if (levels[0].pixels.empty()) {   // power of two: level 0 straight from the caller's image
        int groupsPerLine = u.rowLength > 0 ? u.rowLength : width;
        int rowsize = groupsPerLine * components;
        int align = u.alignment > 0 ? u.alignment : 1;
        if (rowsize % align)
            rowsize += align - rowsize % align;
        const uint8_t* src = (const uint8_t*)data + (size_t)u.skipRows * (size_t)rowsize +
                             (size_t)u.skipPixels * (size_t)components;
        gl.PixelStorei(GL_UNPACK_ROW_LENGTH_, u.rowLength);
        gl.TexImage2D(target, 0, internalFormat, width, height, 0, format, type, src);
        gl.PixelStorei(GL_UNPACK_ROW_LENGTH_, 0);
        level = 1;
    }
    gl.PixelStorei(GL_UNPACK_SWAP_BYTES_, 0);
    std::vector<uint8_t> padded;
    for (bool first = true; level < levels.size(); level++, first = false) {
        const MipLevel& l = levels[level];
        int rowBytes = l.width * components;
        int pad = u.alignment > 1 ? rowBytes % u.alignment : 0;
        // The first level GLU computes goes up tightly packed whatever the alignment (GLU's quirk:
        // skewed rows when they are not a multiple of it); later levels are padded to it.
        if (first || pad == 0) {
            gl.TexImage2D(target, (int)level, internalFormat, l.width, l.height, 0, format, type, l.pixels.data());
            continue;
        }
        int padRow = rowBytes + u.alignment - pad;
        padded.assign((size_t)padRow * (size_t)l.height, 0);
        for (int y = 0; y < l.height; y++)
            std::memcpy(&padded[(size_t)y * (size_t)padRow], &l.pixels[(size_t)y * (size_t)rowBytes], (size_t)rowBytes);
        gl.TexImage2D(target, (int)level, internalFormat, l.width, l.height, 0, format, type, padded.data());
    }
    gl.PixelStorei(GL_UNPACK_ALIGNMENT_, u.alignment);
    gl.PixelStorei(GL_UNPACK_SKIP_ROWS_, u.skipRows);
    gl.PixelStorei(GL_UNPACK_SKIP_PIXELS_, u.skipPixels);
    gl.PixelStorei(GL_UNPACK_ROW_LENGTH_, u.rowLength);
    gl.PixelStorei(GL_UNPACK_SWAP_BYTES_, swapBytes);
    return 0;
}

// ---- quadrics ---------------------------------------------------------------------------------

Quadric* NewQuadric()
{
    return new Quadric();
}

void DeleteQuadric(Quadric* q)
{
    delete q;
}

void Sphere(const GLFunctions& gl, Quadric* q, double radius, int slices, int stacks)
{
    const int kCache = 240;
    if (!q || !gl.Begin)
        return;
    if (slices >= kCache)
        slices = kCache - 1;
    if (stacks >= kCache)
        stacks = kCache - 1;
    if (slices < 2 || stacks < 1 || radius < 0.0)
        return;   // GLU_INVALID_VALUE (no error callback is ever set by the game)

    float sinCache1a[kCache] = {}, cosCache1a[kCache] = {};
    float sinCache2a[kCache] = {}, cosCache2a[kCache] = {};
    float sinCache1b[kCache] = {}, cosCache1b[kCache] = {};
    float sinCache2b[kCache] = {}, cosCache2b[kCache] = {};
    for (int i = 0; i < slices; i++) {
        float angle = (float)(2 * kPi * i / slices);
        sinCache1a[i] = (float)std::sin(angle);
        cosCache1a[i] = (float)std::cos(angle);
        sinCache2a[i] = sinCache1a[i];
        cosCache2a[i] = cosCache1a[i];
    }
    for (int j = 0; j <= stacks; j++) {
        float angle = (float)(kPi * j / stacks);
        sinCache2b[j] = (float)std::sin(angle);   // GLU_OUTSIDE
        cosCache2b[j] = (float)std::cos(angle);
        sinCache1b[j] = (float)(radius * std::sin(angle));
        cosCache1b[j] = (float)(radius * std::cos(angle));
    }
    sinCache1b[0] = 0;   // make sure it comes to a point
    sinCache1b[stacks] = 0;
    sinCache1a[slices] = sinCache1a[0];
    cosCache1a[slices] = cosCache1a[0];
    sinCache2a[slices] = sinCache2a[0];
    cosCache2a[slices] = cosCache2a[0];

    // GLU_FILL without texture coordinates: the poles as triangle fans.
    float sintemp2 = sinCache1b[1];
    float zHigh = cosCache1b[1];
    float sintemp3 = sinCache2b[1];
    float costemp3 = cosCache2b[1];
    gl.Normal3f(sinCache2a[0] * sinCache2b[0], cosCache2a[0] * sinCache2b[0], cosCache2b[0]);
    gl.Begin(GL_TRIANGLE_FAN_);
    gl.Vertex3f(0.0f, 0.0f, (float)radius);
    for (int i = slices; i >= 0; i--) {
        gl.Normal3f(sinCache2a[i] * sintemp3, cosCache2a[i] * sintemp3, costemp3);
        gl.Vertex3f(sintemp2 * sinCache1a[i], sintemp2 * cosCache1a[i], zHigh);
    }
    gl.End();

    sintemp2 = sinCache1b[stacks - 1];
    zHigh = cosCache1b[stacks - 1];
    sintemp3 = sinCache2b[stacks - 1];
    costemp3 = cosCache2b[stacks - 1];
    gl.Normal3f(sinCache2a[stacks] * sinCache2b[stacks], cosCache2a[stacks] * sinCache2b[stacks], cosCache2b[stacks]);
    gl.Begin(GL_TRIANGLE_FAN_);
    gl.Vertex3f(0.0f, 0.0f, (float)-radius);
    for (int i = 0; i <= slices; i++) {
        gl.Normal3f(sinCache2a[i] * sintemp3, cosCache2a[i] * sintemp3, costemp3);
        gl.Vertex3f(sintemp2 * sinCache1a[i], sintemp2 * cosCache1a[i], zHigh);
    }
    gl.End();

    // the bands between as quad strips
    for (int j = 1; j < stacks - 1; j++) {
        float zLow = cosCache1b[j];
        zHigh = cosCache1b[j + 1];
        float sintemp1 = sinCache1b[j];
        sintemp2 = sinCache1b[j + 1];
        sintemp3 = sinCache2b[j + 1];
        costemp3 = cosCache2b[j + 1];
        float sintemp4 = sinCache2b[j];
        float costemp4 = cosCache2b[j];
        gl.Begin(GL_QUAD_STRIP_);
        for (int i = 0; i <= slices; i++) {
            gl.Normal3f(sinCache2a[i] * sintemp3, cosCache2a[i] * sintemp3, costemp3);
            gl.Vertex3f(sintemp2 * sinCache1a[i], sintemp2 * cosCache1a[i], zHigh);
            gl.Normal3f(sinCache2a[i] * sintemp4, cosCache2a[i] * sintemp4, costemp4);
            gl.Vertex3f(sintemp1 * sinCache1a[i], sintemp1 * cosCache1a[i], zLow);
        }
        gl.End();
    }
}

} } }
