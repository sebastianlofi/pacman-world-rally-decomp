// Aspect ratio and field-of-view math for widescreen, ultrawide and split-screen cells.
//
// Engine facts this reproduces:
//  - The display aspect is one float, height / width (g_81F174->m_aspect; 0.75 = 4:3).
//  - Gfx::Viewport::SetProjectionAngle (PSP name, PC 0x004B9B80) takes an angle in degrees, halves
//    it to radians (x 0.0087266462) as the horizontal half-FOV designed for 4:3, and when the
//    aspect is not exactly 0.75 widens it: fov = atan(tan(fov) / aspect * 0.75)  (Hor+).
//    Scales: x = 1 / tan(fov), y = x / aspect.
//  - Split views pass a zoom (Display4B8790::SetViewRect, 0x004B8790; Cam4B9470::SetRect,
//    0x004B9470): mode 1 multiplies the x scale, mode 2 divides the y scale.
//
// Enhanced rule (ComputeProjection): Hor+ for cells at least as wide as 4:3; Vert+ (keep the
// designed 4:3 horizontal FOV) for taller cells such as side-by-side split-screen halves. The aspect always
// follows the view's own size.
#pragma once

namespace pmr { namespace enh {

const float kAspect43 = 4.0f / 3.0f;          // width / height
const float kEngineAspect43 = 0.75f;          // height / width, as the engine stores it

struct ViewRect
{
    int x = 0, y = 0, w = 0, h = 0;   // pixels, origin top-left
};

struct Projection
{
    ViewRect viewport;    // where the 3D view is drawn: the whole cell
    float halfFovX = 0.0f;   // radians
    float halfFovY = 0.0f;
    float scaleX = 1.0f;     // 1 / tan(halfFovX): what the engine stores in the viewport's x scale
    float scaleY = 1.0f;     // 1 / tan(halfFovY)
};

// Height / width as the engine stores it. Pass this instead of the hard-coded 0.75f
// (hook aspect-0.75 in CreateWindows_47CAB0, 0x0047CAB0: enhancements/hooks/02-window-and-resize.patch;
// per-view Hor+ / Vert+ in Gfx::Viewport::SetProjectionAngle: 03-widescreen-fov.patch).
float EngineAspect(int width, int height);

// The engine's own correction from Gfx::Viewport::SetProjectionAngle, for tests and for checking
// the hook against the original: degrees in, corrected horizontal half-FOV (radians) out.
float EngineCorrectedHalfFov(float degrees, float engineAspect);

// Horizontal FOV (full angle, degrees) for a given aspect under Hor+, keeping the vertical FOV
// that `hfov43Deg` has at 4:3.
float HorPlusHorizontalFovDeg(float hfov43Deg, float aspectWidthOverHeight);

// Vertical FOV (full angle, degrees) that a 4:3 horizontal FOV implies.
float VerticalFovFromHorizontal43Deg(float hfov43Deg);

// Full rule: cell size in pixels, the game's designed 4:3 horizontal half-FOV in radians.
Projection ComputeProjection(int cellX, int cellY, int cellW, int cellH, float designHalfFovX43,
                             bool vertPlusForTallCells = true);

// Largest rectangle of the given aspect (w / h) centred in the cell.
ViewRect FitAspect(int cellX, int cellY, int cellW, int cellH, float aspect);

// The culling frustum of a view (Gfx::Viewport::BuildViewFrustum, 0x004B9740; hook view-frustum): the half-angles
// of the side planes of the projection actually drawn, from its scales (x = 1 / tan(halfX), y = 1 / tan(halfY)).
// The original builds them from the stored angle and the display ratio, which gives the same planes only while
// the stored angle is the drawn one; the enhanced view-fov keeps the designed 4:3 angle there, so a wide view
// culled everything outside the 4:3 field of view. A scale <= 0 (not set yet) falls back to `designHalf`.
void FrustumHalfAngles(float designHalf, float scaleX, float scaleY, float* halfX, float* halfY);

// WorldTo2DSpace's matrix (Gfx::Viewport::BuildWorldToScreenMatrix_, 0x004B9590; hook view-frustum): the x and y
// factors that turn view-space X / Z and Y / Z into the view's 640x480 2D units around (320, 240), for the
// projection drawn (scales) and the view's 2D scale (pixels per unit, m_screenScale: uniform with the anchored
// HUD, w / 640 and h / 480 in the original stretch; <= 0 = that stretch). So a world point lands where the 2D
// draws put the same unit (coronas, flares); the original's numbers (320 * x scale, 240 * y scale) come back for
// the stretch.
void ScreenProjectionScales(float scaleX, float scaleY, int viewW, int viewH, float pixelsPerUnitX,
                            float pixelsPerUnitY, float* rowX, float* rowY);
// The half-extent of a view in those 2D units around (320, 240): what is on screen is 320 +- halfX, 240 +- halfY
// (320 / 240 for the stretch or pixelsPerUnit <= 0, as the original's [0, 640] x [0, 480] screen tests assume).
void ScreenExtent2D(int viewW, int viewH, float pixelsPerUnitX, float pixelsPerUnitY, float* halfX, float* halfY);

} }
