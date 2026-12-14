// Drawing between logic steps (hook set 05 frame-timer / game-loop / interp-state).
//
// With Frame Rate Limit Off or above 60 the logic steps every 17 ms (game/FrameTiming.h LogicClock) and the frames in
// between only draw. Every drawn frame shows the scene `alpha` (0..1) of the way from the previous logic step to the
// last one. Nothing the logic reads is changed: the game records its scene as always, with the logic's cameras (so
// culling, the karts' "drawn" flags and everything else the render pass leaves behind for the logic are those of the
// 60 setting), and the blend is applied only where the recorded scene is drawn:
//   - cameras: each view's camera matrix is blended between the last two steps for the draw and put back after it;
//   - Things (karts, items, critters, movers, debris, ...): ThingManager_Process::Render names the Thing it draws;
//     every shape it records (its own matrix, a skinned model's world-space bones, its slaves) gets the Thing's
//     correction  C = inverse(current) * blend(previous, current, alpha), applied to the shape's world matrix when
//     the shader manager draws it.
// A Thing or camera that moved further in one step than kSnapDistance (a respawn, a teleport, a camera cut), turned
// by more than kSnapAngle, or was not drawn on the previous step (new, re-used, culled) is drawn where it is.
#pragma once

#include <cstdint>
#include <unordered_map>
#include <vector>

namespace pmr { namespace enh {

// Rotation part of a row-major 3x3 matrix (the engine's Matrix_Base rows 0-2, xyz) <-> quaternion.
// The matrix may carry a uniform scale; it is removed and returned through `scaleOut`.
void QuatFromMatrix3(const float m[9], float q[4], float* scaleOut);
void Matrix3FromQuat(const float q[4], float scale, float m[9]);

// The engine's 4x4 matrices: row-major, row vectors (v' = v * M), rows 0-2 the axes, row 3 the position.
// out = a * b (a applied first).
void MulAffine(const float a[16], const float b[16], float out[16]);
// Inverse of an affine matrix (last column 0, 0, 0, 1). False if singular.
bool InvertAffine(const float m[16], float out[16]);
// Position and scale lerped, rotation slerped (shortest path); a mirrored basis (negative determinant, as the
// engine's cameras have) stays mirrored.
void BlendAffine(const float a[16], const float b[16], float t, float out[16]);

class DrawInterpolation
{
public:
    static constexpr float kSnapDistance = 40.0f;    // world units moved in one logic step
    static constexpr float kSnapAngle = 1.0f;        // radians turned in one logic step (57 degrees)

    // Once per drawn frame, before the scene is recorded. `active` = the fixed logic step runs (Off / above 60);
    // `step` counts logic steps; `alpha` = how far this frame is past the last one (0..1).
    void BeginFrame(bool active, uint32_t step, float alpha);
    void EndFrame();
    bool Active() const { return m_active; }

    // ThingManager_Process::Render: the Thing about to record its shapes (`m` = its matrix now), then none.
    void ThingBegin(uintptr_t thing, const float m[16]);
    void ThingEnd() { m_current = -1; }
    // SceneManager: a shape state was recorded (by the current Thing, if any).
    void TagState(uintptr_t state);
    // ShaderManager: the world matrix to draw `state` with: nullptr = `m` itself (not a moving Thing's shape).
    const float* WorldMatrix(uintptr_t state, const float* m);
    // The camera of view `view` for the draw: false = draw `cur` as it is.
    bool Camera(int view, const float cur[16], float out[16]);

    size_t Things() const { return m_things.size(); }
    void Clear();

private:
    struct Track
    {
        uint32_t step = 0;
        bool valid = false;
        float prev[16];
        float cur[16];
    };
    // Updates `t` with the state of step m_step; returns true and the blended matrix when it moved.
    bool Blend(Track& t, const float cur[16], float out[16]) const;

    bool m_active = false;
    uint32_t m_step = 0;
    float m_alpha = 1.0f;
    std::unordered_map<uintptr_t, Track> m_things;
    Track m_cameras[8];
    int m_current = -1;                                  // index into m_corrections, -1 = none
    std::vector<float> m_corrections;                    // 16 floats each
    std::unordered_map<uintptr_t, int> m_stateTags;      // state -> correction
    std::unordered_map<uintptr_t, int> m_stateSlots;     // state -> m_world slot
    struct alignas(16) Mat { float m[16]; };
    // Corrected world matrices: a ring that runs on across frames, as the engine's own matrix ring
    // (SceneManager +m_matrices) does, because a view keeps the pointer of the world matrix it set last and sets
    // it again only for a different pointer.
    static constexpr int kWorldRing = 0x1000;
    std::vector<Mat> m_world;
    int m_worldNext = 0;
    int m_worldUsed = 0;                                 // this frame
};

DrawInterpolation& GetDrawInterpolation();

} }
