#include "pmr/types.h"
#include "pmr/Singleton.h"
#include "pmr/MotionView.h"

class Vector3
{
public:
    float x, y, z;
    void operator*=(float s);
    void ScaleAdd(const Vector3& v, float s);
};
class Matrix_Base;
#if defined(_MSC_VER)
class Vector
#else
class alignas(16) Vector
#endif
{
public:
    float x, y, z, w;
    Vector() {}
    Vector(float x_, float y_, float z_, float w_);
    __declspec(noinline) Vector& operator=(const Vector& o);
    void Transform(const Vector3& v, const Matrix_Base& m);
};
class __declspec(align(16)) Quaternion
{
public:
    float x, y, z, w;
    Quaternion() {}
    __declspec(noinline) Quaternion& operator=(const Quaternion& o);
    Quaternion& SetFromMatrix(const Matrix_Base& m);
    void SetProduct(const Quaternion& a, const Quaternion& b);
};
float PaDot4(const Quaternion& a, const Quaternion& b);
#if defined(_MSC_VER)
class Matrix_Base
#else
class alignas(16) Matrix_Base
#endif
{
public:
    Vector3 r0; float w0;
    Vector3 r1; float w1;
    Vector3 r2; float w2;
    Vector r3;
    __declspec(noinline) void FromQuaternion_(const Quaternion& q, float scale);
    void Transform(const Matrix_Base& m);
    bool Invert(const Matrix_Base& m);
};
class PaMatCopy : public Matrix_Base { public: void Set(const Matrix_Base& m); };
class PaXform : public Matrix_Base { public: PaXform(const Quaternion& q, float scale); };
inline void PaLerp3(Vector3& d, const Vector3& a, const Vector3& b, float s, float t)
{
    d.x = s * a.x + t * b.x;
    d.y = s * a.y + t * b.y;
    d.z = s * a.z + t * b.z;
}
inline void PaLerp4(Quaternion& d, const Quaternion& a, const Quaternion& b, float s, float t)
{
    d.x = s * a.x + t * b.x;
    d.y = s * a.y + t * b.y;
    d.z = s * a.z + t * b.z;
    d.w = s * a.w + t * b.w;
}
struct PaKeyVal { Quaternion q; Vector3 p; };
struct PaKey
{
    Quaternion q;
    Vector3 p;
    u8 m_children;
    u8 m_up;
    u8 m_skip;
    u8 pad1f;
};
struct PaBlendKey { Vector3 p; float pad; Quaternion q; };
struct PaBlend { float m_rate; u32 m_4; float m_start; u32 m_c; PaBlendKey m_keys[1]; };
struct PaDef { u8 pad[PMR_SCRIPTMOTION_MASTER]; u32* m_count; u8 pad14[PMR_SCRIPTMOTION_BLENDSCALE - PMR_SCRIPTMOTION_MASTER - sizeof(void*)]; float m_24; };   // Script_Motion
struct PaBones { Matrix_Base* m_mats; };
class PaModifier { public: virtual void Apply(PaKey* k); u32 m_index; };
class PaConstraint { public: virtual bool Apply(Matrix_Base* m); virtual bool Wants(u32 bone); };
struct PaSound { u32* m_ref; __w64 unsigned int m_id; u32 m_8; float m_vol; };
class PaAudio { public: void Call(__w64 unsigned int id, float vol, PaKey* pose, u32 ref); };
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(PaSound, m_id) == 8 && __builtin_offsetof(PaSound, m_vol) == 0x14),
              "PaSound: b3_Misc.cpp's DifferenceAnimModifier natively");
#endif

class Motion
{
public:
#if defined(_MSC_VER)
    u8 pad[0x10];
    PaDef* m_def;
    u8 pad14[2];
    u8 m_flags;
    u8 pad17;
    PaBones* m_bones;
    u8 pad1c[0xC];
    PaBlend* m_blend;
    u8 pad2c[4];
    float m_time;
    u8 pad34[0x10];
    u32 m_conCount;
    u8 pad48[4];
    PaConstraint** m_cons;
    u8 pad50[0x34];
    u32 m_modCount;
    u8 pad88[4];
    PaModifier** m_mods;
    u8 pad90[0x2C];
    u32 m_sndCount;
    u8 padc0[4];
    PaSound** m_snds;
    u8 padc8[0x18];
    float m_scale[3];
#else
    u8 pad[PMR_MOTION_SCRIPT];
    PaDef* m_def;
    u8 pad14[2];
    u8 m_flags;
    u8 pad17;
    float m_time;
    PaBones* m_bones;
    u8 pad1c[PMR_MOTION_BLEND - PMR_MOTION_SLAVES];
    PaBlend* m_blend;
    u8 pad2c[PMR_MOTION_BONECTL + PMR_ARRAY_COUNT - PMR_MOTION_SCENE];
    u32 m_conCount;
    u8 pad48[PMR_ARRAY_DATA - PMR_ARRAY_COUNT - 4];
    PaConstraint** m_cons;
    u8 pad50[PMR_MOTION_LOCALCTL - PMR_MOTION_BONECTL - PMR_ARRAY_DATA - 8 + PMR_ARRAY_COUNT];
    u32 m_modCount;
    u8 pad88[PMR_ARRAY_DATA - PMR_ARRAY_COUNT - 4];
    PaModifier** m_mods;
    u8 pad90[PMR_MOTION_DIFFMODS - PMR_MOTION_LOCALCTL - PMR_ARRAY_DATA - 8 + PMR_ARRAY_COUNT];
    u32 m_sndCount;
    u8 padc0[PMR_ARRAY_DATA - PMR_ARRAY_COUNT - 4];
    PaSound** m_snds;
    u8 padc8[PMR_MOTION_SCALE - PMR_MOTION_DIFFMODS - PMR_ARRAY_DATA - 8];
    float m_scale[3];
#endif
    void ExtractBlendedKeyFrame(PaKey* out);
    void Update(const Vector* pos, const Quaternion* rot, PaKey* pose, const float* ofs);
};

// FUNCTION: PMR 0x00449100 // PSP: Motion::Update(const Vector*, Quaternion*, Gfx::AnimNode*, const Vector*)
void Motion::Update(const Vector* pos, const Quaternion* rot, PaKey* pose, const float* ofs)
{
    u32 count = *m_def->m_count;
    PaKey* keys = pose;
    PaKey buf[64];
    if (!keys) {
        ExtractBlendedKeyFrame(buf);
        keys = buf;
    }
    u32 i;
    if (m_blend) {
        float t = (m_time - m_blend->m_start) / (m_def->m_24 * m_blend->m_rate);
        float inv = 1.0f - t;
        for (i = 0; i < count; i++) {
            PaKey* k = &keys[i];
            float w = t;
            if (PaDot4(k->q, m_blend->m_keys[i].q) < 0.0f)
                w = t * -1.0f;
            PaKeyVal v;
            v.q.x = w * k->q.x + inv * m_blend->m_keys[i].q.x;
            v.q.y = w * k->q.y + inv * m_blend->m_keys[i].q.y;
            v.q.z = w * k->q.z + inv * m_blend->m_keys[i].q.z;
            v.q.w = w * k->q.w + inv * m_blend->m_keys[i].q.w;
            PaLerp3(v.p, keys[i].p, m_blend->m_keys[i].p, t, inv);
            k->q = v.q;
            k->p = v.p;
        }
    }
    PaBones* bones = m_bones;
    Vector posStack[64];
    Quaternion quatStack[64];
    PaKey* k;
    Vector* sp = posStack;
    Quaternion* sq = quatStack;
    for (i = 0; i < m_modCount; i++) {
        PaModifier* mod = m_mods[i];
        mod->Apply(&pose[mod->m_index]);
    }
    for (i = 0; i < m_sndCount; i++) {
        PaSound* s = m_snds[i];
        if (s->m_vol != 0.0f)
            ((PaAudio*&)Singleton<Gfx::GFX_Base>::pSingleton)->Call(s->m_id, s->m_vol, pose, *s->m_ref);
    }
    Matrix_Base* mat = bones->m_mats;
    Quaternion q;
    Quaternion qa;
    q = *rot;
    float scale = 1.0f;
    if (!(m_flags & 0x80))
        scale = m_scale[0];
    PaXform xf(*rot, scale);
    xf.r3 = *pos;
    if (ofs) {
        ((Vector3&)xf.r3).ScaleAdd(xf.r0, ofs[0]);
        ((Vector3&)xf.r3).ScaleAdd(xf.r1, ofs[1]);
        ((Vector3&)xf.r3).ScaleAdd(xf.r2, ofs[2]);
    }
    Vector p(0.0f, 0.0f, 0.0f, 1.0f);
    p.Transform(keys[0].p, xf);
    k = keys;
    for (i = 0; i < count; i++) {
        qa.SetProduct(q, k->q);
        q = qa;
        mat->FromQuaternion_(qa, scale);
        mat->r3 = p;
        mat->r3.w = 1.0f;
        for (u32 j = 0; j < m_conCount; j++) {
            if (m_cons[j]->Wants(i) && m_cons[j]->Apply(mat))
                q.SetFromMatrix(*mat);
        }
        if (k->m_children) {
            u32 n = k->m_children - 1;
            p.Transform(k[1].p, *mat);
            if (n) {
                PaKey* c = k + 1;
                c += c->m_skip;
                *sq = q;
                sq++;
                sp += n;
                Vector* d = sp;
                while (n > 0) {
                    d--;
                    d->Transform(c->p, *mat);
                    c += c->m_skip;
                    n--;
                }
            }
        } else {
            if (sp != posStack)
                sp--;
            p = *sp;
            sq -= k->m_up + 1;
            q = *sq;
            sq++;
        }
        k++;
        mat++;
    }
    if (m_flags & 0x80) {
        PaMatCopy m;
        m.Set(xf);
        Matrix_Base im;
        im.Invert(xf);
        m.r0 *= m_scale[0];
        m.r1 *= m_scale[1];
        m.r2 *= m_scale[2];
        im.Transform(m);
        for (i = 0; i < count; i++)
            bones->m_mats[i].Transform(im);
    }
}

#if !defined(_MSC_VER)
#include <stddef.h>
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(Motion, m_flags) == PMR_MOTION_FLAGS + 2 && offsetof(Motion, m_time) == PMR_MOTION_TIME
              && offsetof(Motion, m_bones) == PMR_MOTION_BONES && offsetof(Motion, m_blend) == PMR_MOTION_BLEND
              && offsetof(Motion, m_conCount) == PMR_MOTION_BONECTL + PMR_ARRAY_COUNT && offsetof(Motion, m_cons) == PMR_MOTION_BONECTL + PMR_ARRAY_DATA
              && offsetof(Motion, m_modCount) == PMR_MOTION_LOCALCTL + PMR_ARRAY_COUNT && offsetof(Motion, m_mods) == PMR_MOTION_LOCALCTL + PMR_ARRAY_DATA
              && offsetof(Motion, m_sndCount) == PMR_MOTION_DIFFMODS + PMR_ARRAY_COUNT && offsetof(Motion, m_snds) == PMR_MOTION_DIFFMODS + PMR_ARRAY_DATA
              && offsetof(Motion, m_scale) == PMR_MOTION_SCALE, "Motion (pmr/MotionView.h)");
#pragma clang diagnostic pop
#endif
