// HUD and menu anchoring: nothing stretched, nothing left in a 4:3 box.
//
// The game authors every interface (HUD and menus) in a 640x480 space and stretches it per axis
// (Display4B8790::UpdateScale, Cam4B9470::SetRect 0x004B9470). Interfaces are moved as a whole by
// InterfaceManager_Process::SetOffset (PSP name, PC 0x00453A30); the authoring safe frame is 20
// units (InterfaceManager_Process::RenderSafeFrames, 0x00454DE0: 640x480 and 600x440 boxes).
//
// Rules:
//  1. uniform scale s = min(cellW / designW, cellH / designH): elements keep their aspect;
//  2. each element is anchored to its natural edge/corner and keeps its authored distance to it;
//  3. optional extra safe-area inset and a maximum HUD aspect for ultrawide;
//  4. backgrounds Cover (images) or StretchFill (fades, solid fills, bars);
//  5. menus are placed as one centred group; their backgrounds use rule 4.
//
// Hooks (enhancements/hooks/08-hud-anchoring.patch; the engine side is described in
// game/HudHooks.h): hud-scale makes the 2D scale uniform, hud-origin centres the 640x480 box,
// hud-draw (InterfaceObject::Render, 0x00474780) moves each object to where AnchorTransform puts
// it (classification by position: ClassifyAnchor; AnchorForElement needs the element names, which
// the hook does not read yet).
// Split screen: game/SplitScreen.h HudCellForSlot gives each player's design and target cell.
#pragma once

namespace pmr { namespace enh {

struct RectF
{
    float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
    RectF() {}
    RectF(float ax, float ay, float aw, float ah) : x(ax), y(ay), w(aw), h(ah) {}
    float Right() const { return x + w; }
    float Bottom() const { return y + h; }
    float CenterX() const { return x + w * 0.5f; }
    float CenterY() const { return y + h * 0.5f; }
};

enum class Anchor
{
    Auto = 0,         // classify from the authored position (ClassifyAnchor)
    TopLeft, Top, TopRight,
    Left, Center, Right,
    BottomLeft, Bottom, BottomRight,
    Cover,            // background image: scale to cover the cell, centred, cropped
    StretchFill,      // fades, darkening, solid fills: fill the cell (no visible aspect)
    Projected3D,      // follows a 3D position (name tags, position arrows): leave alone
};

// Default widest region the HUD corners use (w / h): 2.4 = every "21:9" panel (1680x720 2.33, 2560x1080 2.37,
// 3440x1440 2.39, 3840x1600 2.4) gets the HUD in its real corners; wider screens (32:9) keep the corner clusters
// inside a centred 2.4 region so they stay in view.
const float kHudMaxAspectDefault = 2.4f;

struct HudParams
{
    float safeAreaPercent = 0.0f;  // extra inset, percent of the anchoring region's width/height
    float hudMaxAspect = kHudMaxAspectDefault;  // corner elements stay inside a centred region of this aspect; <= 0 off
    float uiScale = 1.0f;          // GUI / HUD scale on top of the uniform fit (anchored and centred groups)
};

// The GUI / HUD scale factor: `percent` 50..150, or 0 = auto. Auto keeps the HUD at a sensible
// physical size: the 640x480 layout fills the height up to 1080 display points (window pixels /
// display scale) and shrinks above that (a 1440-point window: 0.75), never below 0.6.
float HudScaleFactor(int percent, int windowHeightPx, float displayScale);

// p' = p * scale + offset (per axis), in target pixels.
struct Transform2D
{
    float sx = 1.0f, sy = 1.0f;
    float tx = 0.0f, ty = 0.0f;
    float MapX(float x) const { return x * sx + tx; }
    float MapY(float y) const { return y * sy + ty; }
    RectF Map(const RectF& r) const { return RectF(MapX(r.x), MapY(r.y), r.w * sx, r.h * sy); }
};

// The 640x480 design space and the 20-unit authoring safe frame.
const float kDesignW = 640.0f;
const float kDesignH = 480.0f;
const float kDesignSafeMargin = 20.0f;

// Original behaviour: per-axis stretch of the design cell onto the target cell.
Transform2D StretchTransform(const RectF& designCell, const RectF& targetCell);

// Nine-way classification: an edge / corner anchor for an element within kEdgeBand of that edge,
// else centred on that axis. Part of the cell next to each edge (1/6: at 16:9 that is the width the 4:3 box gains on each side)
// in which an element counts as anchored to that edge.
const float kEdgeBand = 1.0f / 6.0f;
// byThirds: the band is a third of the cell (the race HUD's unboxed texts, whose width is unknown: the pieces
// of a counter such as "1" "/" "3" stay on one side).
Anchor ClassifyAnchor(const RectF& element, const RectF& designCell, bool byThirds = false);

// In-race HUD parts (corner clusters): the HUD is four corner clusters whose parts lie anywhere in their quarter
// (the race timer's left end at x 425, the speed arc at 194), so each part goes to the edge of the half its centre
// lies in, keeping its distance to that edge: every part of a cluster moves by the same amount and the cluster keeps
// its internal layout. A part whose centre is within kCentreBand of the cell's middle (centre messages, start lights,
// item roulette) is centred on that axis; one centred horizontally is placed vertically by the edge band
// (ClassifyAnchor) as before. Horizontally, a part with a width must also reach the middle line
// (a small icon near the middle belongs to its side's cluster); a point (unboxed text) is centred by the band alone.
const float kCentreBand = 1.0f / 10.0f;
Anchor ClassifyCorner(const RectF& element, const RectF& designCell);

// Transform for one element (or a group that must move together, e.g. place number + suffix +
// ring: pass the group's bounding box). `anchor` must not be Auto (classify first).
Transform2D AnchorTransform(const RectF& element, const RectF& designCell, const RectF& targetCell,
                            Anchor anchor, const HudParams& params);

// Convenience: the element's rectangle in target pixels.
RectF PlaceElement(const RectF& element, const RectF& designCell, const RectF& targetCell,
                   Anchor anchor, const HudParams& params);

// Menu screens: the whole interface centred with a uniform scale (backgrounds handled per element).
Transform2D MenuGroupTransform(const RectF& designCell, const RectF& targetCell, float uiScale = 1.0f);

// Known element names from the interface data (identifiers, not display text) -> anchor.
// Returns Anchor::Auto when the name is not in the table. Matching is by prefix,
// case-insensitive.
Anchor AnchorForElement(const char* elementName);

} }
