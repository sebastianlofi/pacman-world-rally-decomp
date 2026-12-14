#include "pmr/types.h"
#include "pmr/Matrix.h"
#include "pmr/TimeHandler.h"
#include <math.h>

struct KcBones { Matrix* m_mats; };
struct KcSkel { u32 m_count; };
struct KcModel { u8 pad0[0x10]; KcSkel* m_skel; };

struct KcRopeRec
{
    Vector m_vel;
    Vector m_ofs;
    float m_len;
    float m_rad;
    u8 pad28[8];
};

class ChainMotion
{
public:
    u8 pad0[0x10];
    KcModel* m_10;
    u8 m_14;
    u8 m_15;
    u8 pad16[2];
    KcBones* m_18;
    u8 pad1c[0xE4];
    KcRopeRec m_recs[8];
    Vector m_end;
    Matrix* m_290;
    u8 pad294[0xC];
    Vector m_2a0;
    float m_2b0;
    u8 pad2b4[0xC];
    Matrix* m_2c0;
    u32 m_2c4;
    float m_2c8;
    float m_2cc;

    Matrix* Bone(u32 i) { return (m_18 && i < m_15) ? &m_18->m_mats[i] : 0; }
    void Move();
};

// FUNCTION: PMR 0x00446EC0 // PSP: ChainMotion::Move()
void ChainMotion::Move()
{
    KcSkel* sk = m_10->m_skel;
    *Bone(0) = *m_2c0;
    u32 i;
    for (i = 1; i < sk->m_count; i++) {
        m_recs[i].m_vel.y -= g_fDeltaTimeSec  * m_2c8;
        m_recs[i].m_vel.x -= m_recs[i].m_vel.x * m_2cc * g_fDeltaTimeSec ;
        m_recs[i].m_vel.y -= m_recs[i].m_vel.y * m_2cc * g_fDeltaTimeSec ;
        m_recs[i].m_vel.z -= m_recs[i].m_vel.z * (g_fDeltaTimeSec  * m_2cc);
        Bone(i)->m[3][0] = g_fDeltaTimeSec  * m_recs[i].m_vel.x + Bone(i)->m[3][0];
        Bone(i)->m[3][1] = g_fDeltaTimeSec  * m_recs[i].m_vel.y + Bone(i)->m[3][1];
        Bone(i)->m[3][2] = g_fDeltaTimeSec  * m_recs[i].m_vel.z + Bone(i)->m[3][2];
    }
    if (m_2c4 & 1) {
        m_recs[sk->m_count].m_vel.y -= g_fDeltaTimeSec  * m_2c8;
        m_recs[sk->m_count].m_vel.x -= m_recs[sk->m_count].m_vel.x * (g_fDeltaTimeSec  * m_2cc);
        m_recs[sk->m_count].m_vel.y -= m_recs[sk->m_count].m_vel.y * (g_fDeltaTimeSec  * m_2cc);
        m_recs[sk->m_count].m_vel.z -= m_recs[sk->m_count].m_vel.z * m_2cc * g_fDeltaTimeSec ;
        m_end.x = g_fDeltaTimeSec  * m_recs[sk->m_count].m_vel.x + m_end.x;
        m_end.y = g_fDeltaTimeSec  * m_recs[sk->m_count].m_vel.y + m_end.y;
        m_end.z = g_fDeltaTimeSec  * m_recs[sk->m_count].m_vel.z + m_end.z;
    }
    {
    Vector anchor;
    anchor.Transform(m_2a0, *m_290);
    for (i = 1; i < sk->m_count; i++) {
        Vector d(Bone(i)->m[3][0] - anchor.x, Bone(i)->m[3][1] - anchor.y, Bone(i)->m[3][2] - anchor.z, 1.0f);
        float lsq = d.MagnitudeSquared();
        if (lsq < (m_recs[i].m_rad + m_2b0) * (m_recs[i].m_rad + m_2b0)) {
            float s = (m_recs[i].m_rad + m_2b0) / sqrtf(lsq);
            d.x *= s;
            d.y *= s;
            d.z *= s;
            Bone(i)->m[3][0] = d.x + anchor.x;
            Bone(i)->m[3][1] = d.y + anchor.y;
            Bone(i)->m[3][2] = d.z + anchor.z;
        }
    }
    }
    for (i = 1; i < sk->m_count; i++) {
        Vector d(Bone(i)->m[3][0] - Bone(i - 1)->m[3][0], Bone(i)->m[3][1] - Bone(i - 1)->m[3][1],
                Bone(i)->m[3][2] - Bone(i - 1)->m[3][2], 1.0f);
        float l = d.Magnitude();
        d.x = d.x * (1.0f / l);
        d.y = d.y * (1.0f / l);
        d.z = (1.0f / l) * d.z;
        m_recs[i].m_vel.Flatten(d);
        Bone(i)->m[3][0] = d.x * m_recs[i].m_len + Bone(i - 1)->m[3][0];
        Bone(i)->m[3][1] = d.y * m_recs[i].m_len + Bone(i - 1)->m[3][1];
        Bone(i)->m[3][2] = d.z * m_recs[i].m_len + Bone(i - 1)->m[3][2];
    }
    if (m_2c4 & 1) {
        Vector d(m_end.x - Bone(sk->m_count - 1)->m[3][0], m_end.y - Bone(sk->m_count - 1)->m[3][1],
                m_end.z - Bone(sk->m_count - 1)->m[3][2], 1.0f);
        float s = 1.0f / d.Magnitude();
        d.x *= s;
        d.y *= s;
        d.z *= s;
        m_recs[i].m_vel.Flatten(d);
        m_end.x = d.x * m_recs[sk->m_count].m_len + Bone(sk->m_count - 1)->m[3][0];
        m_end.y = d.y * m_recs[sk->m_count].m_len + Bone(sk->m_count - 1)->m[3][1];
        m_end.z = d.z * m_recs[sk->m_count].m_len + Bone(sk->m_count - 1)->m[3][2];
    }
    for (i = 0; i < sk->m_count - 1; i++) {
        Vector dir(Bone(i + 1)->m[3][0] - Bone(i)->m[3][0], Bone(i + 1)->m[3][1] - Bone(i)->m[3][1],
                  Bone(i + 1)->m[3][2] - Bone(i)->m[3][2], 1.0f);
        float s = 1.0f / m_recs[i + 1].m_len;
        dir.x *= s;
        dir.y *= s;
        dir.z *= s;
        Vector cur;
        cur.TransformOrientation(m_recs[i + 1].m_ofs, *Bone(i));
        s = 1.0f / m_recs[i + 1].m_len;
        cur.x *= s;
        cur.y *= s;
        cur.z *= s;
        Vector axis;
        axis.Cross(cur, dir);
        float len = axis.Magnitude();
        if (len > 0.0001f) {
            s = 1.0f / len;
            axis.x *= s;
            axis.y *= s;
            axis.z *= s;
            Quaternion q;
            q(axis, len);
            Matrix m(q);
            Bone(i)->Multiply3x3(m);
        }
        switch ((m_2c4 >> 1) & 3) {
        case 0:
            (Vector&)Bone(i + 1)->m[0] = (Vector&)Bone(i)->m[0];
            ((Vector&)Bone(i + 1)->m[1]).Cross((Vector&)Bone(i)->m[2], (Vector&)Bone(i)->m[0]);
            break;
        case 1:
            ;
        case 2:
            (Vector&)Bone(i + 1)->m[2] = (Vector&)Bone(i)->m[2];
            ((Vector&)Bone(i + 1)->m[0]).Cross((Vector&)Bone(i)->m[1], (Vector&)Bone(i)->m[2]);
            break;
        }
    }
    if (m_2c4 & 1) {
        Vector dir(m_end.x - Bone(sk->m_count - 1)->m[3][0], m_end.y - Bone(sk->m_count - 1)->m[3][1],
                  m_end.z - Bone(sk->m_count - 1)->m[3][2], 1.0f);
        dir.x /= m_recs[sk->m_count].m_len;
        dir.y /= m_recs[sk->m_count].m_len;
        dir.z /= m_recs[sk->m_count].m_len;
        Vector cur;
        cur.TransformOrientation(m_recs[sk->m_count].m_ofs, *Bone(sk->m_count - 1));
        cur.x /= m_recs[sk->m_count].m_len;
        cur.y /= m_recs[sk->m_count].m_len;
        cur.z /= m_recs[sk->m_count].m_len;
        Vector axis;
        axis.Cross(cur, dir);
        float len = axis.Magnitude();
        if (len > 0.0001f) {
            float s = 1.0f / len;
            axis.x *= s;
            axis.y *= s;
            axis.z *= s;
            Quaternion q;
            q(axis, len);
            Matrix m(q);
            Bone(sk->m_count - 1)->Multiply3x3(m);
        }
    }
}
