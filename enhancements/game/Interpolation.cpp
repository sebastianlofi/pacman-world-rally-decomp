#include "game/Interpolation.h"
#include "game/FrameTiming.h"

#include <cmath>

namespace pmr { namespace enh {

void QuatFromMatrix3(const float in[9], float q[4], float* scaleOut)
{
    // Uniform scale = length of the first row.
    float s = std::sqrt(in[0] * in[0] + in[1] * in[1] + in[2] * in[2]);
    if (scaleOut)
        *scaleOut = s;
    float inv = s > 0.0f ? 1.0f / s : 1.0f;
    float m[9];
    for (int i = 0; i < 9; i++)
        m[i] = in[i] * inv;
    // Row-major rotation that maps row vectors: v' = v * M. Its quaternion is that of M^T in the
    // column-vector convention, so read the transposed elements.
    float m00 = m[0], m01 = m[3], m02 = m[6];
    float m10 = m[1], m11 = m[4], m12 = m[7];
    float m20 = m[2], m21 = m[5], m22 = m[8];
    float tr = m00 + m11 + m22;
    if (tr > 0.0f) {
        float k = std::sqrt(tr + 1.0f) * 2.0f;
        q[3] = 0.25f * k;
        q[0] = (m21 - m12) / k;
        q[1] = (m02 - m20) / k;
        q[2] = (m10 - m01) / k;
    } else if (m00 > m11 && m00 > m22) {
        float k = std::sqrt(1.0f + m00 - m11 - m22) * 2.0f;
        q[3] = (m21 - m12) / k;
        q[0] = 0.25f * k;
        q[1] = (m01 + m10) / k;
        q[2] = (m02 + m20) / k;
    } else if (m11 > m22) {
        float k = std::sqrt(1.0f + m11 - m00 - m22) * 2.0f;
        q[3] = (m02 - m20) / k;
        q[0] = (m01 + m10) / k;
        q[1] = 0.25f * k;
        q[2] = (m12 + m21) / k;
    } else {
        float k = std::sqrt(1.0f + m22 - m00 - m11) * 2.0f;
        q[3] = (m10 - m01) / k;
        q[0] = (m02 + m20) / k;
        q[1] = (m12 + m21) / k;
        q[2] = 0.25f * k;
    }
}

void Matrix3FromQuat(const float q[4], float s, float m[9])
{
    float x = q[0], y = q[1], z = q[2], w = q[3];
    // Column-vector rotation R, stored transposed (row-major, row vectors).
    float r00 = 1 - 2 * (y * y + z * z), r01 = 2 * (x * y - z * w), r02 = 2 * (x * z + y * w);
    float r10 = 2 * (x * y + z * w), r11 = 1 - 2 * (x * x + z * z), r12 = 2 * (y * z - x * w);
    float r20 = 2 * (x * z - y * w), r21 = 2 * (y * z + x * w), r22 = 1 - 2 * (x * x + y * y);
    m[0] = r00 * s; m[1] = r10 * s; m[2] = r20 * s;
    m[3] = r01 * s; m[4] = r11 * s; m[5] = r21 * s;
    m[6] = r02 * s; m[7] = r12 * s; m[8] = r22 * s;
}

void MulAffine(const float a[16], const float b[16], float out[16])
{
    float r[16];
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            r[i * 4 + j] = a[i * 4 + 0] * b[0 * 4 + j] + a[i * 4 + 1] * b[1 * 4 + j] + a[i * 4 + 2] * b[2 * 4 + j] +
                           a[i * 4 + 3] * b[3 * 4 + j];
    for (int i = 0; i < 16; i++)
        out[i] = r[i];
}

bool InvertAffine(const float m[16], float out[16])
{
    // [A 0; t 1]^-1 = [A^-1 0; -t A^-1 1] (row vectors).
    const float a = m[0], b = m[1], c = m[2], d = m[4], e = m[5], f = m[6], g = m[8], h = m[9], k = m[10];
    const float c00 = e * k - f * h, c01 = -(d * k - f * g), c02 = d * h - e * g;
    const float det = a * c00 + b * c01 + c * c02;
    if (std::fabs(det) < 1e-12f)
        return false;
    const float id = 1.0f / det;
    float r[16];
    r[0] = c00 * id; r[1] = (c * h - b * k) * id; r[2] = (b * f - c * e) * id; r[3] = 0.0f;
    r[4] = c01 * id; r[5] = (a * k - c * g) * id; r[6] = (c * d - a * f) * id; r[7] = 0.0f;
    r[8] = c02 * id; r[9] = (b * g - a * h) * id; r[10] = (a * e - b * d) * id; r[11] = 0.0f;
    for (int j = 0; j < 3; j++)
        r[12 + j] = -(m[12] * r[0 * 4 + j] + m[13] * r[1 * 4 + j] + m[14] * r[2 * 4 + j]);
    r[15] = 1.0f;
    for (int i = 0; i < 16; i++)
        out[i] = r[i];
    return true;
}

static float Det3(const float m[16])
{
    return m[0] * (m[5] * m[10] - m[6] * m[9]) - m[1] * (m[4] * m[10] - m[6] * m[8]) + m[2] * (m[4] * m[9] - m[5] * m[8]);
}

// The 3x3 axes as a rotation and a uniform scale (row 0 flipped for a mirrored basis).
static void Decompose(const float m[16], bool mirror, float q[4], float* scale)
{
    float r[9] = { m[0], m[1], m[2], m[4], m[5], m[6], m[8], m[9], m[10] };
    if (mirror)
        r[0] = -r[0], r[1] = -r[1], r[2] = -r[2];
    QuatFromMatrix3(r, q, scale);
}

void BlendAffine(const float a[16], const float b[16], float t, float out[16])
{
    const bool mirror = Det3(b) < 0.0f;
    float qa[4], qb[4], q[4], sa = 1.0f, sb = 1.0f;
    Decompose(a, mirror, qa, &sa);
    Decompose(b, mirror, qb, &sb);
    Slerp(qa, qb, t, q);
    float r[9];
    Matrix3FromQuat(q, Lerp(sa, sb, t), r);
    if (mirror)
        r[0] = -r[0], r[1] = -r[1], r[2] = -r[2];
    for (int i = 0; i < 3; i++) {
        out[i * 4 + 0] = r[i * 3 + 0];
        out[i * 4 + 1] = r[i * 3 + 1];
        out[i * 4 + 2] = r[i * 3 + 2];
        out[i * 4 + 3] = b[i * 4 + 3];
    }
    for (int j = 0; j < 3; j++)
        out[12 + j] = Lerp(a[12 + j], b[12 + j], t);
    out[15] = b[15];
}

// Angle between the rotations of two matrices (radians).
static float TurnAngle(const float a[16], const float b[16])
{
    const bool mirror = Det3(b) < 0.0f;
    if ((Det3(a) < 0.0f) != mirror)
        return 10.0f;
    float qa[4], qb[4], s;
    Decompose(a, mirror, qa, &s);
    Decompose(b, mirror, qb, &s);
    float d = std::fabs(qa[0] * qb[0] + qa[1] * qb[1] + qa[2] * qb[2] + qa[3] * qb[3]);
    return d >= 1.0f ? 0.0f : 2.0f * std::acos(d);
}

void DrawInterpolation::BeginFrame(bool active, uint32_t step, float alpha)
{
    m_active = active;
    m_step = step;
    m_alpha = alpha < 0.0f ? 0.0f : alpha > 1.0f ? 1.0f : alpha;
    m_current = -1;
    m_corrections.clear();
    m_stateTags.clear();
    m_stateSlots.clear();
    if (m_world.empty())
        m_world.resize(kWorldRing);
    m_worldUsed = 0;
    if (!active) {
        Clear();
        return;
    }
    if ((step & 63) == 0)   // Things gone for a while (released, out of view)
        for (auto it = m_things.begin(); it != m_things.end();)
            it = m_step - it->second.step > 8 ? m_things.erase(it) : std::next(it);
}

void DrawInterpolation::EndFrame()
{
    m_active = false;
    m_current = -1;
}

void DrawInterpolation::Clear()
{
    m_things.clear();
    for (Track& t : m_cameras)
        t.valid = false;
}

bool DrawInterpolation::Blend(Track& t, const float cur[16], float out[16]) const
{
    if (!t.valid || t.step != m_step) {
        const bool continued = t.valid && t.step + 1 == m_step;
        for (int i = 0; i < 16; i++) {
            t.prev[i] = continued ? t.cur[i] : cur[i];
            t.cur[i] = cur[i];
        }
        t.step = m_step;
        t.valid = true;
        const float dx = t.cur[12] - t.prev[12], dy = t.cur[13] - t.prev[13], dz = t.cur[14] - t.prev[14];
        if (dx * dx + dy * dy + dz * dz > kSnapDistance * kSnapDistance || TurnAngle(t.prev, t.cur) > kSnapAngle)
            for (int i = 0; i < 16; i++)
                t.prev[i] = t.cur[i];
    } else {
        for (int i = 0; i < 16; i++)
            t.cur[i] = cur[i];   // drawn twice in one step (the matrix cannot have changed: no logic ran)
    }
    bool moved = false;
    for (int i = 0; i < 16 && !moved; i++)
        moved = t.prev[i] != t.cur[i];
    if (!moved || m_alpha >= 1.0f)
        return false;
    BlendAffine(t.prev, t.cur, m_alpha, out);
    return true;
}

void DrawInterpolation::ThingBegin(uintptr_t thing, const float m[16])
{
    m_current = -1;
    if (!m_active || !thing || !m)
        return;
    float blended[16], inv[16], corr[16];
    if (!Blend(m_things[thing], m, blended) || !InvertAffine(m, inv))
        return;
    MulAffine(inv, blended, corr);
    m_current = (int)(m_corrections.size() / 16);
    m_corrections.insert(m_corrections.end(), corr, corr + 16);
}

void DrawInterpolation::TagState(uintptr_t state)
{
    if (m_active && m_current >= 0)
        m_stateTags[state] = m_current;
}

const float* DrawInterpolation::WorldMatrix(uintptr_t state, const float* m)
{
    if (!m_active || m_stateTags.empty())
        return nullptr;
    auto tag = m_stateTags.find(state);
    if (tag == m_stateTags.end())
        return nullptr;
    auto slot = m_stateSlots.find(state);
    if (slot != m_stateSlots.end())
        return m_world[slot->second].m;
    if (m_worldUsed >= kWorldRing)
        return nullptr;   // more than the ring holds in one frame: the rest drawn where they are
    static const float kIdentity[16] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };
    const int i = m_worldNext;
    m_worldNext = (m_worldNext + 1) % kWorldRing;
    m_worldUsed++;
    MulAffine(m ? m : kIdentity, &m_corrections[(size_t)tag->second * 16], m_world[i].m);
    m_stateSlots[state] = i;
    return m_world[i].m;
}

bool DrawInterpolation::Camera(int view, const float cur[16], float out[16])
{
    if (!m_active || view < 0 || view >= 8)
        return false;
    return Blend(m_cameras[view], cur, out);
}

DrawInterpolation& GetDrawInterpolation()
{
    static DrawInterpolation d;
    return d;
}

} }
