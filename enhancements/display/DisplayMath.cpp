#include "display/DisplayMath.h"

#include <cmath>
#include <cstring>

namespace pmr { namespace enh {

static const float kDegToHalfRad = 0.0087266462f;   // the engine's constant (pi / 360)
static const float kPi = 3.14159265358979f;

float EngineAspect(int width, int height)
{
    if (width <= 0 || height <= 0)
        return kEngineAspect43;
    return (float)height / (float)width;
}

float EngineCorrectedHalfFov(float degrees, float engineAspect)
{
    float fov = degrees * kDegToHalfRad;
    unsigned bits;
    std::memcpy(&bits, &engineAspect, sizeof(bits));
    if (fov > 0.0f && bits != 0x3F400000u)   // exactly 0.75: no correction, as in the original
        fov = std::atan(std::tan(fov) / engineAspect * 0.75f);
    return fov;
}

float HorPlusHorizontalFovDeg(float hfov43Deg, float aspect)
{
    float half = hfov43Deg * kPi / 360.0f;
    float halfNew = std::atan(std::tan(half) * (aspect / kAspect43));
    return halfNew * 360.0f / kPi;
}

float VerticalFovFromHorizontal43Deg(float hfov43Deg)
{
    float half = hfov43Deg * kPi / 360.0f;
    return std::atan(std::tan(half) / kAspect43) * 360.0f / kPi;
}

ViewRect FitAspect(int cellX, int cellY, int cellW, int cellH, float aspect)
{
    ViewRect r;
    r.x = cellX;
    r.y = cellY;
    r.w = cellW;
    r.h = cellH;
    if (cellW <= 0 || cellH <= 0 || aspect <= 0.0f)
        return r;
    float cellAspect = (float)cellW / (float)cellH;
    if (cellAspect > aspect) {          // pillarbox
        r.w = (int)std::lround(cellH * aspect);
        r.x = cellX + (cellW - r.w) / 2;
    } else if (cellAspect < aspect) {   // letterbox
        r.h = (int)std::lround(cellW / aspect);
        r.y = cellY + (cellH - r.h) / 2;
    }
    return r;
}

void FrustumHalfAngles(float designHalf, float scaleX, float scaleY, float* halfX, float* halfY)
{
    float h = scaleX > 0.0f ? std::atan(1.0f / scaleX) : designHalf;
    float v = scaleY > 0.0f ? std::atan(1.0f / scaleY) : std::atan(std::tan(h) / kAspect43);
    if (halfX)
        *halfX = h;
    if (halfY)
        *halfY = v;
}

void ScreenProjectionScales(float scaleX, float scaleY, int viewW, int viewH, float pixelsPerUnitX,
                            float pixelsPerUnitY, float* rowX, float* rowY)
{
    float ux, uy;
    ScreenExtent2D(viewW, viewH, pixelsPerUnitX, pixelsPerUnitY, &ux, &uy);
    if (rowX)
        *rowX = scaleX * ux;
    if (rowY)
        *rowY = scaleY * uy;
}

void ScreenExtent2D(int viewW, int viewH, float pixelsPerUnitX, float pixelsPerUnitY, float* halfX, float* halfY)
{
    if (halfX)
        *halfX = pixelsPerUnitX > 0.0f && viewW > 0 ? (float)viewW * 0.5f / pixelsPerUnitX : 320.0f;
    if (halfY)
        *halfY = pixelsPerUnitY > 0.0f && viewH > 0 ? (float)viewH * 0.5f / pixelsPerUnitY : 240.0f;
}

Projection ComputeProjection(int cellX, int cellY, int cellW, int cellH, float designHalfFovX43,
                             bool vertPlusForTallCells)
{
    Projection p;
    p.viewport.x = cellX;
    p.viewport.y = cellY;
    p.viewport.w = cellW;
    p.viewport.h = cellH;
    if (cellW <= 0 || cellH <= 0)
        return p;

    float aspect = (float)cellW / (float)cellH;

    float tanX43 = std::tan(designHalfFovX43);
    float tanY43 = tanX43 / kAspect43;
    float tanX, tanY;
    if (aspect >= kAspect43 || !vertPlusForTallCells) {
        tanY = tanY43;                 // Hor+: keep vertical
        tanX = tanY * aspect;
    } else {
        tanX = tanX43;                 // Vert+: keep the designed horizontal FOV
        tanY = tanX / aspect;
    }
    p.halfFovX = std::atan(tanX);
    p.halfFovY = std::atan(tanY);
    p.scaleX = 1.0f / tanX;
    p.scaleY = 1.0f / tanY;
    return p;
}

} }
