#include "pmr/types.h"
#include "pmr/TimeHandler.h"
#include "pmr/Singleton.h"
#include "pmr/GFX_Base.h"
#include "pmr/Thing_Destructible.h"
#include "pmr/Script_Destructible.h"

namespace Gfx {
struct AnimationData { int m_type; u32 m_flags; float m_start; float m_end; };
struct AnimNodePos
{
    float x, y, z;
    AnimNodePos& operator=(const AnimNodePos& o) { x = o.x; y = o.y; z = o.z; return *this; }
};
struct AnimNode
{
    Quaternion rot;
    AnimNodePos pos;
    u8 m_flags[4];
};
struct AnimModelMaster { u32 m_boneCount; const char* m_name; u32 m_8; u32 m_c; AnimNode* m_nodes; };
}
class Motions_Process { public: static Gfx::AnimModelMaster s_singleNodeMaster; };

static inline bool ThingFlag(const Thing_Base* t, int bit) { return ((t->m_thingFlags >> bit) & 1) != 0; }

// FUNCTION: PMR 0x00486850 // PSP: Thing_Destructible_Movable::Init_Internal(void*)
char Thing_Destructible_Movable::Init_Internal(void* data)
{
    Thing_Destructible_InitData* init = (Thing_Destructible_InitData*)data;
    bool r = false;
    if (Thing_Destructible_PhysicalObject::Init_Internal(init))
    {
        m_frozen = 0;
        m_thingFlags = (m_thingFlags & ~0x8410) | 0x12000;
        if (!ThingFlag(this, 12))
            m_thingFlags |= 0x400;
        m_canSettle = 0;
        m_pTrack = init->m_pTrack;
        m_trackTime = 0.0f;
        m_trackSpeed = init->m_trackSpeed;
        r = true;
        m_trackMatrix = *GetMatrix();
    }
    return r;
}

// FUNCTION: PMR 0x004868D0 // PSP: Thing_Destructible_Movable::DynamicRotation(float)
void Thing_Destructible_Movable::DynamicRotation(float t)
{
    if (!m_rotationDone)
    {
        m_rotationDone = 1;
        Quaternion q;
        q = m_trackRotation;
        Matrix mat;
        mat.FromQuaternion_(q, 1.0f);
        mat.m[3][0] = GetMatrix()->m[3][0];
        mat.m[3][1] = GetMatrix()->m[3][1];
        mat.m[3][2] = GetMatrix()->m[3][2];
        m_rotation = q;
        Matrix* m = GetMatrix();
        *m = mat;
    }
}

// FUNCTION: PMR 0x00486970 // PSP: Thing_Destructible_Movable::GetTrackPos(float, Vector*)
void Thing_Destructible_Movable::GetTrackPos(float t, Vector* pos)
{
    Gfx::AnimNode* src = Motions_Process::s_singleNodeMaster.m_nodes;
    Gfx::AnimNode node;
    node = *src;
    Singleton<Gfx::GFX_Base>::pSingleton->AnimExtractKeyFrame(m_pTrack, t, &node, 1);
    pos->Transform((const Vector&)node.pos, m_trackMatrix);
}

// FUNCTION: PMR 0x00486A00 // PSP: Thing_Destructible_Movable::GetTrackPosRot(float, Vector*, Quaternion*)
void Thing_Destructible_Movable::GetTrackPosRot(float t, Vector* pos, Quaternion* rot)
{
    Gfx::AnimNode* src = Motions_Process::s_singleNodeMaster.m_nodes;
    Gfx::AnimNode node;
    node = *src;
    Singleton<Gfx::GFX_Base>::pSingleton->AnimExtractKeyFrame(m_pTrack, t, &node, 1);
    pos->Transform((const Vector&)node.pos, m_trackMatrix);
    Matrix m(node.rot);
    m *= m_trackMatrix;
    *rot = m;
}

// FUNCTION: PMR 0x00486AB0 // PSP: Thing_Destructible_Movable::PreMove_Internal(char)
void Thing_Destructible_Movable::PreMove_Internal(char reset)
{
    if (reset || m_frozen)
    {
        GetVelocity()->Zero();
        m_trackRotation = m_rotation;
        m_angularVelocity.Zero();
        return;
    }
    if (m_trackRamping)
    {
        if (m_rampTime > g_iDeltaTimeMS)
        {
            m_rampTime -= g_iDeltaTimeMS;
            m_trackSpeed += (float)g_iDeltaTimeMS * m_rampRate;
        }
        else
        {
            m_trackSpeed = m_rampSpeed;
            m_trackRamping = false;
        }
    }
    float t = g_fDeltaTimeSec * m_trackSpeed + m_trackTime;
    m_trackTime = t;
    const Gfx::AnimationData* track = m_pTrack;
    if (t > track->m_end)
    {
        if (m_trackLoop)
        {
            m_trackTime = t - (track->m_end - track->m_start);
            GetTrackPos(m_pTrack->m_start, (Vector*)GetMatrix()->m[3]);
        }
        else
            m_trackTime = track->m_end;
    }
    Quaternion rot;
    Vector pos;
    GetTrackPosRot(m_trackTime, &pos, &rot);
    if (ThingFlag(this, 10))
    {
        Matrix* xf = GetMatrix();
        GetVelocity()->x = (pos.x - xf->m[3][0]) / g_fDeltaTimeSec;
        GetVelocity()->y = (pos.y - GetMatrix()->m[3][1]) / g_fDeltaTimeSec;
        GetVelocity()->z = (pos.z - GetMatrix()->m[3][2]) / g_fDeltaTimeSec;
        m_trackRotation = rot;
        Matrix m1;
        m1.FromQuaternion_(rot, 1.0f);
        Matrix m2;
        m2.Transpose3x3(*GetMatrix());
        Matrix m3;
        m3.Multiply3x3(m2, m1);
        Quaternion q;
        q = m3;
        Vector aa;
        static_cast<Vector_Base&>(aa) = q;   // the axis and angle of q
        aa.w /= g_fDeltaTimeSec;
        m_angularVelocity.Scale(aa, aa.w);
        m_rotationDone = false;
    }
    else
    {
        Matrix& x = *GetMatrix();
        x.FromQuaternion_(rot, 1.0f);
        Vector& p = *(Vector*)GetMatrix()->m[3];
        p = pos;
        m_rotation = rot;
        m_trackRotation = rot;
        m_rotationDone = false;
    }
}

// FUNCTION: PMR 0x00486D70 // PSP: Thing_Destructible_Movable::GetTrackRot(float, Quaternion*)
void Thing_Destructible_Movable::GetTrackRot(float t, Quaternion* rot)
{
    if (m_pTrack)
    {
        Gfx::AnimNode* src = Motions_Process::s_singleNodeMaster.m_nodes;
        Gfx::AnimNode node;
        node = *src;
        Singleton<Gfx::GFX_Base>::pSingleton->AnimExtractKeyFrame(m_pTrack, t, &node, 1);
        Matrix m(node.rot);
        m *= m_trackMatrix;
        *rot = m;
    }
}
