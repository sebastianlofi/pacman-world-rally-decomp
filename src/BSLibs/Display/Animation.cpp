#include "pmr/types.h"
#include "pmr/Vector.h"
#include "pmr/Matrix.h"
#include "pmr/Plane.h"
#include "pmr/GfxAnim.h"

void DistancePlane4(const Plane* planes, const Vector& point, float* out);

namespace Gfx {
void CL_Aux(const AnimationData* data, float t, AnimNode* nodes, u32 frame, float* values);
void AnimExtractKeyFrame_NonCompound(const AnimationData* data, float t, AnimNode* nodes);
void AnimExtractKeyFrame_CompoundLinear(const AnimationData* data, float t, AnimNode* nodes);
void AnimExtractKeyFrame_CompoundLinearFixed(const AnimationData* data, float t, AnimNodeEx* nodes);
void AnimExtractKeyFrame_CompoundLinearFixed(const AnimationData* data, float t, AnimNode* nodes);
void AnimCombineKeyFrame_CompoundLinearFixed(const AnimationData* data, float t, AnimNode* nodes);
u32 GetFlag2(u32* bits, int index);
void AnimExtractKeyFrame_CompoundHybrid(const AnimationData* data, float t, AnimNode* nodes);
void AnimExtractKeyFrame_Hybrid(const AnimationData* data, float t, AnimNode* nodes);
void AnimExtractKeyFrame_Compound(const AnimationData* data, float t, AnimNode* nodes);
} // namespace Gfx

// FUNCTION: PMR 0x004BC240 // PSP: Gfx::BinarySearchF32Array(float*, float, unsigned int)
u32 Gfx::BinarySearchF32Array(float* times, float t, u32 count)
{
    if (count != 0) {
        u32 step = count >> 1;
        u32 i = step;
        step >>= 1;
        for (;;) {
            if (t <= times[i]) {
                if (t >= times[i - 1]) {
                    i--;
                    break;
                }
                i -= step;
            } else if (t > times[i]) {
                if (t <= times[i + 1])
                    break;
                i += step;
            }
            step >>= 1;
            if (step == 0)
                step = 1;
        }
        return i;
    }
    return 0;
}

// The NonCompound clip is a stream of channel records (type 0: constant, type 3: piecewise cubic keys) that are
// evaluated in order into a value buffer; per-bone masks then say which pose components take the next value.
// Cubic segment valid up to t: ((t*a + b)*t + c)*t + d.
struct AnimStreamKey { float t, a, b, c, d; };

// FUNCTION: PMR 0x004BC2B0 // PSP: Gfx::AnimExtractKeyFrame_NonCompound(const Gfx::AnimationData*, float, Gfx::AnimNode*)
void Gfx::AnimExtractKeyFrame_NonCompound(const AnimationData* clip, float t, AnimNode* out)
{
    AnimNode* pose = out;
    u32 count = clip->m_nodeCount;
    u16* masks = clip->m_masks;
    float values[448];
    float* p = values;
    int k = 0;
    const u8* s = clip->m_stream;
    if (t < clip->m_start)
        t = clip->m_start;
    if (t > clip->m_end)
        t = clip->m_end;
    for (u32 n = clip->m_constCount; n > 0; n--) {
        switch (*s++) {
        case 3: {
            s++;
            u16 keys = *(const u16*)s;
            s += 2;
            for (u32 j = 0; j < keys; j++) {
                const AnimStreamKey* key = (const AnimStreamKey*)s;
                s += sizeof(AnimStreamKey);
                if (j == keys - 1 || t <= key->t) {
                    *p++ = ((t * key->a + key->b) * t + key->c) * t + key->d;
                    s += (keys - j - 1) * sizeof(AnimStreamKey);
                    break;
                }
            }
            break;
        }
        case 0:
            s += 3;
            *p++ = *(const float*)s;
            s += 4;
            break;
        }
    }
    const float* v = values;
    if (clip->m_flags & 1) {
        u16 bits = *masks;
        for (u32 i = 0; i < count; i++) {
            if (bits & 1)
                pose->pos.x = *v++;
            if (bits & 2)
                pose->pos.y = *v++;
            if (bits & 4)
                pose->pos.z = *v++;
            if (bits & 8)
                pose->rot.w = *v++;
            if (bits & 0x10)
                pose->rot.x = *v++;
            if (bits & 0x20)
                pose->rot.y = *v++;
            if (bits & 0x40)
                pose->rot.z = *v++;
            bits = *++masks;
            pose++;
        }
    } else {
        for (u32 i = 0; i < count; i++) {
            u16 bits = masks[i];
            if (bits & 1)
                out[i].pos.x = values[k++];
            if (bits & 2)
                out[i].pos.y = values[k++];
            if (bits & 4)
                out[i].pos.z = values[k++];
            if (bits & 8)
                k++;
            if (bits & 0x10)
                k++;
            if (bits & 0x20)
                k++;
        }
    }
}

// Each written component takes the next animated value when its m_animBits bit is set, else the next constant.
#define NEXT_VALUE(dst) \
    if (word & bit) dst = *v++; else dst = *c++; \
    bit <<= 1; \
    if (bit == 0) { word = *++bits; bit = 1; }

// FUNCTION: PMR 0x004BC820 // PSP: Gfx::CL_Aux(const Gfx::AnimationData*, float, Gfx::AnimNode*, unsigned int, float*)
void Gfx::CL_Aux(const AnimationData* clip, float t, AnimNode* out, u32 frame, float* values)
{
    u16* masks = clip->m_masks;
    u32 bones = clip->m_nodeCount;
    float* v = values;
    u32* bits = clip->m_animBits;
    u32 word = 0;
    u32 bit = 1;
    float* c = clip->m_consts;
    if (t < clip->m_start)
        t = clip->m_start;
    if (t > clip->m_end)
        t = clip->m_end;
    if (bits)
        word = *bits;
    if (clip->m_animCount) {
        float t0 = clip->m_times[frame];
        float inv = 1.0f / (clip->m_times[frame + 1] - t0);
        float* a = clip->m_frames + frame * clip->m_animCount;
        float* b = clip->m_frames + (frame + 1) * clip->m_animCount;
        for (u32 i = 0; i < clip->m_animCount; i++) {
            float v0 = a[i];
            float slope = (b[i] - v0) * inv;
            values[i] = slope * t + (v0 - t0 * slope);
        }
    }
    AnimNode* p = out;
    for (u32 i = 0; i < bones; i++) {
        u16 m = *masks;
        if (m & 1) { NEXT_VALUE(p->pos.x) }
        if (m & 2) { NEXT_VALUE(p->pos.y) }
        if (m & 4) { NEXT_VALUE(p->pos.z) }
        if (m & 8) { NEXT_VALUE(p->rot.w) }
        if (m & 0x10) { NEXT_VALUE(p->rot.x) }
        if (m & 0x20) { NEXT_VALUE(p->rot.y) }
        if (m & 0x40) { NEXT_VALUE(p->rot.z) }
        masks++;
        p++;
    }
}

// FUNCTION: PMR 0x004BCAB0 // PSP: Gfx::AnimExtractKeyFrame_CompoundLinear(const Gfx::AnimationData*, float, Gfx::AnimNode*)
void Gfx::AnimExtractKeyFrame_CompoundLinear(const AnimationData* clip, float t, AnimNode* out)
{
    float values[448];
    if (t < clip->m_start)
        t = clip->m_start;
    if (t > clip->m_end)
        t = clip->m_end;
    u32 frame = BinarySearchF32Array(clip->m_times, t, clip->m_frameCount);
    if (clip->m_flags & 0x80) {
        if (clip->m_animCount) {
            u32 at = 0;
            s8* ofs = clip->m_remap->m_animOfs;
            float t0 = clip->m_times[frame];
            float inv = 1.0f / (clip->m_times[frame + 1] - t0);
            float* a = clip->m_frames + frame * clip->m_animCount;
            float* b = clip->m_frames + (frame + 1) * clip->m_animCount;
            for (u32 i = 0; i < clip->m_animCount; i++) {
                float v0 = a[i];
                float slope = (b[i] - v0) * inv;
                at += *ofs++ * 4;
                *(float*)((u8*)&out[at >> 6] + (at & 0x3F)) = slope * t + (v0 - t0 * slope);
            }
        }
        u32 at = 0;
        if (clip->m_remap->m_constCount) {
            float* c = clip->m_consts;
            s8* ofs = clip->m_remap->m_constOfs;
            for (u32 i = 0; i < clip->m_remap->m_constCount; i++) {
                at += *ofs++ * 4;
                *(float*)((u8*)&out[at >> 6] + (at & 0x3F)) = *c++;
            }
        }
    } else
        CL_Aux(clip, t, out, frame, values);
}

// FUNCTION: PMR 0x004BCC40 // PSP: Gfx::AnimExtractKeyFrame_CompoundLinearFixed(const Gfx::AnimationData*, float, Gfx::AnimNodeEx*)
void Gfx::AnimExtractKeyFrame_CompoundLinearFixed(const AnimationData* data, float t, AnimNodeEx* out)
{
    AnimCompoundLinearFixed* r = data->m_compound;
    if (t < data->m_start)
        t = data->m_start;
    if (t > data->m_end)
        t = data->m_end;
    u32 frame = BinarySearchF32Array(data->m_times, t, data->m_frameCount);
    if (r->m_constCount) {
        float* p = (float*)out;
        float* c = r->m_consts;
        s16* ofs = r->m_constOfs;
        for (u32 i = 0; i < r->m_constCount; i++) {
            p += *ofs;
            *p = *c;
            ofs++;
            c++;
        }
    }
    u32 n = r->m_linCount;
    if (n) {
        float t0 = data->m_times[frame];
        float* p = (float*)out;
        s16* ofs = r->m_linOfs;
        float* d = r->m_lin + n * frame * 2;
        for (u32 i = 0; i < r->m_linCount; i++) {
            float slope = d[i * 2 + 1];
            p += *ofs++;
            *p = slope * t + (d[i * 2] - t0 * slope);
        }
    }
    if (r->m_quatCount) {
        float* p = (float*)out;
        s16* ofs = r->m_quatOfs;
        float t0 = data->m_times[frame];
        float inv = 1.0f / (data->m_times[frame + 1] - t0);
        u32 nq = r->m_quatCount >> 2;
        s8* d = r->m_quat + nq * frame * 8;
        for (u32 i = 0; i < r->m_quatCount >> 2; i++) {
            p += *ofs++;
            {
                float a = d[i * 8 + 0];
                float b = d[i * 8 + 1];
                float v0 = a * (1.0f / 128.0f);
                float v1 = b * (1.0f / 128.0f);
                float slope = (v1 - v0) * inv;
                p[0] = slope * t + (v0 - t0 * slope);
            }
            {
                float a = d[i * 8 + 2];
                float b = d[i * 8 + 3];
                float v0 = a * (1.0f / 128.0f);
                float v1 = b * (1.0f / 128.0f);
                float slope = (v1 - v0) * inv;
                p[1] = slope * t + (v0 - t0 * slope);
            }
            {
                float a = d[i * 8 + 4];
                float b = d[i * 8 + 5];
                float v0 = a * (1.0f / 128.0f);
                float v1 = b * (1.0f / 128.0f);
                float slope = (v1 - v0) * inv;
                p[2] = slope * t + (v0 - t0 * slope);
            }
            {
                float a = d[i * 8 + 6];
                float b = d[i * 8 + 7];
                float v0 = a * (1.0f / 128.0f);
                float v1 = b * (1.0f / 128.0f);
                float slope = (v1 - v0) * inv;
                p[3] = slope * t + (v0 - t0 * slope);
            }
        }
    }
}

#define POSE_SLOT(out, at) (*(float*)((u8*)&(out)[(at) >> 6] + ((at) & 0x3F)))
// FUNCTION: PMR 0x004BCE90 // PSP: Gfx::AnimExtractKeyFrame_CompoundLinearFixed(const Gfx::AnimationData*, float, Gfx::AnimNode*)
void Gfx::AnimExtractKeyFrame_CompoundLinearFixed(const AnimationData* clip, float t, AnimNode* out)
{
    AnimCompoundLinearFixed* r = clip->m_compound;
    if (t < clip->m_start)
        t = clip->m_start;
    if (t > clip->m_end)
        t = clip->m_end;
    u32 frame = BinarySearchF32Array(clip->m_times, t, clip->m_frameCount);
    if (r->m_constCount) {
        float* c = r->m_consts;
        s16* ofs = r->m_constOfs;
        u32 at = 0;
        for (u32 i = 0; i < r->m_constCount; i++) {
            at += *ofs++ * 4;
            POSE_SLOT(out, at) = *c++;
        }
    }
    u32 n = r->m_linCount;
    if (n) {
        s16* ofs = r->m_linOfs;
        u32 at = 0;
        float t0 = clip->m_times[frame];
        float* d = r->m_lin + n * frame * 2;
        for (u32 i = 0; i < r->m_linCount; i++) {
            float slope = d[i * 2 + 1];
            at += *ofs++ * 4;
            POSE_SLOT(out, at) = slope * t + (d[i * 2] - t0 * slope);
        }
    }
    if (r->m_quatCount) {
        u32 at = 0;
        s16* ofs = r->m_quatOfs;
        float t0 = clip->m_times[frame];
        float inv = 1.0f / (clip->m_times[frame + 1] - t0);
        u32 nq = r->m_quatCount >> 2;
        s8* d = r->m_quat + nq * frame * 8;
        for (u32 i = 0; i < r->m_quatCount >> 2; i++) {
            int o = *ofs++;
            float a = d[i * 8 + 0];
            float b = d[i * 8 + 1];
            float v0 = a / 128.0f;
            float v1 = b / 128.0f;
            float slope = (v1 - v0) * inv;
            at += o * 4;
            out[at >> 6].rot.x = slope * t + (v0 - t0 * slope);
            {
                float a = d[i * 8 + 2];
                float b = d[i * 8 + 3];
                float v0 = a / 128.0f;
                float v1 = b / 128.0f;
                float slope = (v1 - v0) * inv;
                out[at >> 6].rot.y = slope * t + (v0 - t0 * slope);
            }
            {
                float a = d[i * 8 + 4];
                float b = d[i * 8 + 5];
                float v0 = a / 128.0f;
                float v1 = b / 128.0f;
                float slope = (v1 - v0) * inv;
                out[at >> 6].rot.z = slope * t + (v0 - t0 * slope);
            }
            {
                float a = d[i * 8 + 6];
                float b = d[i * 8 + 7];
                float v0 = a / 128.0f;
                float v1 = b / 128.0f;
                float slope = (v1 - v0) * inv;
                out[at >> 6].rot.w = slope * t + (v0 - t0 * slope);
            }
        }
    }
}

// FUNCTION: PMR 0x004BD120 // PSP: Gfx::GetFlag2(unsigned int*, int)
u32 Gfx::GetFlag2(u32* bits, int index)
{
    return bits[index / 32] & (1 << (index % 32));
}

// FUNCTION: PMR 0x004BD150 // PSP: CopyAnimNodeToEx
void CopyAnimNodeToEx(Gfx::AnimNodeEx* dst, const Gfx::AnimNode* src)
{
    dst->rot = src->rot;
    Vector3* d = &dst->pos;
    const Vector3* s = &src->pos;
    d->x = s->x;
    d->y = s->y;
    d->z = s->z;
    dst->m_flags[0] = src->m_children;
    dst->m_flags[1] = src->m_pop;
    dst->m_flags[2] = src->m_skip;
    dst->m_flags[3] = src->m_1f;
    dst->m_1c = 0;
    dst->m_30[0] = 0.0f;
    dst->m_30[1] = 0.0f;
    dst->m_30[2] = 0.0f;
    dst->m_30[3] = 0.0f;
    dst->m_24 = 1.2217305f;
}

// FUNCTION: PMR 0x004BD1B0 // PSP: CopyAnimNodeToExArray
void CopyAnimNodeToExArray(Gfx::AnimNodeEx* dst, const Gfx::AnimNode* src, u32 count)
{
    for (u32 i = 0; i < count; i++)
        CopyAnimNodeToEx(&dst[i], &src[i]);
}

#define NEXT_VALUE_C(dst) \
    if (word & bit) dst = *v++; else dst = *c++; \
    bit <<= 1; \
    if (bit == 0) { bit = 1; word = *++bits; }

// FUNCTION: PMR 0x004BD230 // PSP: Gfx::AnimExtractKeyFrame_Compound(const Gfx::AnimationData*, float, Gfx::AnimNode*)
void Gfx::AnimExtractKeyFrame_Compound(const AnimationData* clip, float t, AnimNode* out)
{
    Vector tp;
    float values[448];
    u16* masks = clip->m_masks;
    u32 bones = clip->m_nodeCount;
    u32* bits = clip->m_animBits;
    u32 word = 0;
    u32 bit = 1;
    if (t < clip->m_start)
        t = clip->m_start;
    if (t > clip->m_end)
        t = clip->m_end;
    if (bits)
        word = *bits;
    float* times = clip->m_times;
    if (times) {
        u32 frame = 0;
        float* c = clip->m_consts;
        float* v = values;
        u32 i;
        for (i = 1; i < clip->m_frameCount; i++, times++) {
            if (t <= times[1]) {
                frame = i - 1;
                break;
            }
        }
        if (clip->m_flags & 0x40)
            t = (t - clip->m_times[i - 1]) / (clip->m_times[i] - clip->m_times[i - 1]);
        float t2 = t * t;
        tp.x = t2 * t;
        tp.y = t2;
        tp.z = t;
        tp.w = 1.0f;
        u8* key = clip->m_frameData + clip->m_animCount * frame * 16;
        if (clip->m_animCount < 8) {
            for (u32 k = 0; k < clip->m_animCount; k++)
                values[k] = tp.Distance(*(const Plane*)(key + k * 16));
        } else {
            u32 cnt = (clip->m_animCount >> 2) + 1;
            for (u32 k = 0; k < cnt; k++)
                DistancePlane4((const Plane*)(key + k * 0x40), tp, values + k * 4);
        }
        AnimNode* p = out;
        for (u32 b = 0; b < bones; b++) {
            u16 m = *masks;
            if (m & 1) { NEXT_VALUE_C(p->pos.x) }
            if (m & 2) { NEXT_VALUE_C(p->pos.y) }
            if (m & 4) { NEXT_VALUE_C(p->pos.z) }
            if (m & 8) { NEXT_VALUE_C(p->rot.w) }
            if (m & 0x10) { NEXT_VALUE_C(p->rot.x) }
            if (m & 0x20) { NEXT_VALUE_C(p->rot.y) }
            if (m & 0x40) { NEXT_VALUE_C(p->rot.z) }
            masks++;
            p++;
        }
    }
}

static inline float CombineComponent(s8 k0, s8 k1, float t0, float inv, float t)
{
    float a = k0;
    float b = k1;
    float v0 = a / 128.0f;
    float v1 = b / 128.0f;
    float slope = (v1 - v0) * inv;
    return slope * t + (v0 - t0 * slope);
}

// FUNCTION: PMR 0x004BD5B0 // PSP: Gfx::AnimCombineKeyFrame_CompoundLinearFixed(const Gfx::AnimationData*, float, Gfx::AnimNode*)
void Gfx::AnimCombineKeyFrame_CompoundLinearFixed(const AnimationData* clip, float t, AnimNode* out)
{
    AnimCompoundLinearFixed* tr = clip->m_compound;
    if (t < clip->m_start)
        t = clip->m_start;
    if (t > clip->m_end)
        t = clip->m_end;
    u32 i;
    u32 key = BinarySearchF32Array(clip->m_times, t, clip->m_frameCount);
    u32 ofs = 0;
    if (tr->m_constCount != 0)
    {
        const float* src = tr->m_consts;
        const s16* index = tr->m_constOfs;
        Quaternion q;
        q = Quaternion_Base::m_identity;
        u32 bone = 0;
        for (i = 0; i < tr->m_constCount; i++)
        {
            ofs += *index * 4;
            u32 comp = ofs & 0x3F;
            u32 b = ofs >> 6;
            if (b > bone)
                out[bone].rot *= q;
            bone = b;
            if ((comp >> 2) < 4)
                (&q.x)[comp >> 2] = *src;
            else
                *(float*)((u8*)out + b * 0x20 + comp) += *src;
            index++;
            src++;
        }
        out[bone].rot *= q;
    }
    u32 linCount = tr->m_linCount;
    if (linCount != 0)
    {
        u32 o = 0;
        const s16* index = tr->m_linOfs;
        float t0 = clip->m_times[key];
        const AnimLinearKey* keys = tr->m_linKeys + linCount * key;
        for (i = 0; i < tr->m_linCount; i++)
        {
            float slope = keys[i].m_slope;
            o += *index++ * 4;
            u32 b = o >> 6;
            u32 c = o & 0x3F;
            *(float*)((u8*)out + (b * 0x20 + c)) += slope * t + (keys[i].m_value - t0 * slope);
        }
    }
    if (tr->m_quatCount != 0)
    {
        u32 n = tr->m_quatCount >> 2;
        const s16* index = tr->m_quatOfs;
        u32 ofs = 0;
        float t0 = clip->m_times[key];
        float inv = 1.0f / (clip->m_times[key + 1] - t0);
        const s8* k = tr->m_quat + n * key * 8;
        for (i = 0; i < tr->m_quatCount >> 2; i++)
        {
            ofs += *index++ * 4;
            Quaternion q;
            q.x = CombineComponent(k[i * 8], k[i * 8 + 1], t0, inv, t);
            q.y = CombineComponent(k[i * 8 + 2], k[i * 8 + 3], t0, inv, t);
            q.z = CombineComponent(k[i * 8 + 4], k[i * 8 + 5], t0, inv, t);
            q.w = CombineComponent(k[i * 8 + 6], k[i * 8 + 7], t0, inv, t);
            out[ofs >> 6].rot *= q;
        }
    }
}

// FUNCTION: PMR 0x004BD8D0 // PSP: Gfx::AnimExtractKeyFrame_CompoundHybrid(const Gfx::AnimationData*, float, Gfx::AnimNode*) // STANDIN: volatile read of m_animCount
void Gfx::AnimExtractKeyFrame_CompoundHybrid(const AnimationData* clip, float t, AnimNode* out)
{
    Vector tp;
    u32* bits = clip->m_animBits;
    if (t < clip->m_start)
        t = clip->m_start;
    if (t > clip->m_end)
        t = clip->m_end;
    u32 frame = BinarySearchF32Array(clip->m_times, t, clip->m_frameCount);
    float u = t - 0.5f * (clip->m_times[frame + 1] + clip->m_times[frame]);
    u32 ac = *(const volatile u32*)&clip->m_animCount;
    u8* d = clip->m_frameData + (clip->m_constCount + ac) * frame * 32;
    u32 n = 0;
    tp.x = u * u * u;
    tp.y = u * u;
    tp.z = u;
    tp.w = 1.0f;
    AnimNode* p = out;
    for (u32 i = 0; i < clip->m_nodeCount; i++) {
        if (clip->m_masks[i] & 7) {
            if ((1 << n++) & *bits) {
                u32 w = *(u32*)&p->m_children;
                DistancePlane4((const Plane*)d, tp, &p->pos.x);
                *(u32*)&p->m_children = w;
                d += 0x40;
            } else {
                const Vector* v = (const Vector*)(d + 0x10);
                p->pos.x = v->x;
                p->pos.y = v->y;
                p->pos.z = v->z;
                d += 0x20;
            }
            if (n == 32) {
                bits++;
                n = 0;
            }
        }
        if (clip->m_masks[i] & 0x78) {
            if ((1 << n++) & *bits) {
                DistancePlane4((const Plane*)d, tp, &p->rot.x);
                d += 0x40;
            } else {
                p->rot = *(const Quaternion*)(d + 0x10);
                d += 0x20;
            }
            if (n == 32) {
                bits++;
                n = 0;
            }
        }
        p++;
    }
}

// FUNCTION: PMR 0x004BDA70 // PSP: Gfx::AnimExtractKeyFrame_Hybrid(const Gfx::AnimationData*, float, Gfx::AnimNode*)
void Gfx::AnimExtractKeyFrame_Hybrid(const AnimationData* clip, float t, AnimNode* out)
{
    Vector tp;
    float t2 = t * t;
    u16* masks = clip->m_masks;
    tp.x = t * t2;
    AnimCurveTrack* tr = clip->m_tracks;
    u32 bit = 1;
    tp.y = t2;
    tp.z = t;
    tp.w = 1.0f;
    if (t < clip->m_start)
        t = clip->m_start;
    if (t > clip->m_end)
        t = clip->m_end;
    AnimNode* p = out;
    for (u32 i = 0; i < clip->m_nodeCount; i++) {
        if (*masks & 7) {
            if (tr->m_type == 3) {
                u32 w = *(u32*)&p->m_children;
                DistancePlane4(tr->m_keys[BinarySearchF32Array(tr->m_times, t, tr->m_count)].m_poly, tp, &p->pos.x);
                *(u32*)&p->m_children = w;
                tr = tr->m_next;
            } else {
                p->pos.x = tr->m_value.x;
                p->pos.y = tr->m_value.y;
                p->pos.z = tr->m_value.z;
                tr++;
            }
            if (++bit >= 32)
                bit &= 0x1F;
        }
        if (*masks++ & 0x78) {
            if (tr->m_type == 3) {
                DistancePlane4(tr->m_keys[BinarySearchF32Array(tr->m_times, t, tr->m_count)].m_poly, tp, &p->rot.x);
                tr = tr->m_next;
            } else {
                p->rot = tr->m_value;
                tr++;
            }
            if (++bit >= 32)
                bit &= 0x1F;
        }
        p++;
    }
}

// FUNCTION: PMR 0x004BDC00 // PSP: Gfx::AnimExtractKeyFrame(const Gfx::AnimationData*, float, Gfx::AnimNode*)
void Gfx::AnimExtractKeyFrame(const AnimationData* data, float t, AnimNode* nodes)
{
    u32 f = data->m_flags;
    if (f & 2) {
        if (f & 0x20) {
            switch (data->m_type) {
            case 5: AnimExtractKeyFrame_CompoundLinearFixed(data, t, nodes); break;
            case 1: AnimExtractKeyFrame_CompoundLinear(data, t, nodes); break;
            }
        } else if (f & 8) {
            AnimExtractKeyFrame_CompoundHybrid(data, t, nodes);
        } else {
            AnimExtractKeyFrame_Compound(data, t, nodes);
        }
    } else if (f & 8) {
        AnimExtractKeyFrame_Hybrid(data, t, nodes);
    } else {
        AnimExtractKeyFrame_NonCompound(data, t, nodes);
    }
}

// FUNCTION: PMR 0x004BDC60 // PSP: Gfx::AnimTraverseHeirarchyToMatrices(const Gfx::AnimNode*, unsigned int, Matrix*)
void Gfx::AnimTraverseHeirarchyToMatrices(const AnimNode* bones, u32 count, Matrix* out)
{
    Matrix* m = out;
    Vector posStack[64];
    Quaternion rotStack[64];
    Vector* ps = posStack;
    Quaternion* rs = rotStack;
    Quaternion q;
    q = Quaternion_Base::m_identity;
    Vector root;
    (Vector3&)root = bones->pos;
    for (u32 i = 0; i < count; i++) {
        const AnimNode* b = &bones[i];
        q *= b->rot;
        Quaternion t;
        t = q;
        m->FromQuaternion_(t, 1.0f);
        m->m[3][0] = root.x; m->m[3][1] = root.y; m->m[3][2] = root.z;
        if (b->m_children) {
            u32 n = b->m_children - 1;
            root.Transform((const Vector&)b[1].pos, *m);
            if (n) {
                const AnimNode* c = b + 1;
                c += c->m_skip;
                *rs = t;
                rs++;
                ps += n;
                Vector* p = ps;
                while (n > 0) {
                    (--p)->Transform((const Vector&)c->pos, *m);
                    c += c->m_skip;
                    n--;
                }
            }
        } else {
            ps--;
            root = *ps;
            rs -= b->m_pop + 1;
            q = *rs;
            rs++;
        }
        m++;
    }
}

// FUNCTION: PMR 0x004BDDE0 // PSP: Gfx::AnimCombineKeyFrame(const Gfx::AnimationData*, float, Gfx::AnimNode*, unsigned int)
void Gfx::AnimCombineKeyFrame(const AnimationData* clip, float t, AnimNode* out, u32 count)
{
    AnimNode local[64];
    if (clip->m_type == 5) {
        AnimCombineKeyFrame_CompoundLinearFixed(clip, t, out);
        return;
    }
    for (u32 i = 0; i < count; i++) {
        local[i].rot = Quaternion_Base::m_identity;
        float* q = &local[i].pos.x;
        q[0] = Vector3::m_zero.x;
        q[1] = Vector3::m_zero.y;
        q[2] = Vector3::m_zero.z;
    }
    u32 f = clip->m_flags;
    if (f & 2) {
        if (f & 0x20) {
            switch (clip->m_type) {
            case 1: AnimExtractKeyFrame_CompoundLinear(clip, t, local); break;
            case 5: AnimExtractKeyFrame_CompoundLinearFixed(clip, t, local); break;
            }
        } else if (f & 8) {
            AnimExtractKeyFrame_CompoundHybrid(clip, t, local);
        } else {
            AnimExtractKeyFrame_Compound(clip, t, local);
        }
    } else if (f & 8) {
        AnimExtractKeyFrame_Hybrid(clip, t, local);
    } else {
        AnimExtractKeyFrame_NonCompound(clip, t, local);
    }
    for (u32 i = 0; i < count; i++) {
        if (*(u32*)&local[i].rot.w != 0x3F800000 || local[i].rot.x != 0.0f || local[i].rot.y != 0.0f
            || local[i].rot.z != 0.0f)
            out[i].rot *= local[i].rot;
        out[i].pos.x += local[i].pos.x;
        out[i].pos.y += local[i].pos.y;
        out[i].pos.z += local[i].pos.z;
    }
}
