#ifndef PMR_GFXANIM_H
#define PMR_GFXANIM_H

#include "pmr/types.h"
#include "pmr/GfxTypes.h"
#include "pmr/Vector.h"
#include "pmr/Plane.h"

namespace Gfx {

struct AnimNode
{
    Quaternion rot;
    Vector3 pos;
    u8 m_children;
    u8 m_pop;
    u8 m_skip;
    u8 m_1f;
    AnimNode& operator=(const AnimNode& o)
    {
        rot = o.rot;
        pos.x = o.pos.x; pos.y = o.pos.y; pos.z = o.pos.z;
        m_children = o.m_children; m_pop = o.m_pop; m_skip = o.m_skip; m_1f = o.m_1f;
        return *this;
    }
};

struct AnimNodeEx
{
    Quaternion rot;
    Vector3 pos;
    u8 m_1c;
    u8 m_flags[4];
    float m_24;
    u8 pad28[8];
    float m_30[4];
};

// Four cubic polynomials (one per output component), evaluated against (t^3, t^2, t, 1) by DistancePlane4.
struct AnimCubicKey
{
    Plane m_poly[4];
};

struct AnimCurveTrack
{
    u8 m_type;
    u8 pad1;
    u16 m_count;
    float* m_times;
    AnimCubicKey* m_keys;
    AnimCurveTrack* m_next;
    Quaternion m_value;
};

struct AnimRemap
{
    u32 m_constCount;
    u8 pad4[4];
    s8* m_animOfs;
    s8* m_constOfs;
};

struct AnimLinearKey
{
    float m_value;
    float m_slope;
};
struct AnimCompoundLinearFixed
{
    u32 m_constCount;
    u32 m_linCount;
    u32 m_quatCount;
    s16* m_constOfs;
    s16* m_quatOfs;
    s16* m_linOfs;
    float* m_consts;
    union {
        float* m_lin;
        AnimLinearKey* m_linKeys;
    };
    s8* m_quat;
};

// Clip header shared by all sampler kinds.
struct AnimationData
{
    int m_type;
    u32 m_flags;
    float m_start;
    float m_end;
    u32 m_nodeCount;
    u32 m_constCount;
    u32* m_animBits;
    u16* m_masks;
    float* m_times;
    union {
        const u8* m_stream;
        float* m_frames;
        u8* m_frameData;
        AnimCurveTrack* m_tracks;
    };
    u32 m_frameCount;
    float* m_consts;
    u32 m_animCount;
    union {
        AnimRemap* m_remap;
        AnimCompoundLinearFixed* m_compound;
    };
};

u32 BinarySearchF32Array(float* times, float t, u32 count);
void AnimExtractKeyFrame(const AnimationData* data, float t, AnimNode* nodes);
void AnimCombineKeyFrame(const AnimationData* data, float t, AnimNode* nodes, u32 count);
void AnimTraverseHeirarchyToMatrices(const AnimNode* nodes, u32 count, Matrix* out);

} // namespace Gfx

#endif
