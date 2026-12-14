#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/Plane.h"
#include "pmr/Matrix.h"
#include "pmr/math_util.h"

class AimingNodeController
{
public:
    u8 pad[PMR_VIEW_SIZE(4, 8)];
    u8 m_active;
    u8 pad5[0x1C - 5];
    float m_baseYaw;
    u8 pad20[4];
    float m_pitch;
    float m_yaw;
    u8 pad2c[PMR_VIEW_SIZE(4, 0x10)];
    Vector m_target;
    void CalculateAngles(const Matrix& matrix);
};
// FUNCTION: PMR 0x00449670 // PSP: AimingNodeController::CalculateAngles(const Matrix&)
void AimingNodeController::CalculateAngles(const Matrix& matrix)
{
    const Matrix* m = &matrix;
    if (!m_active) {
        m_pitch = 0;
        m_yaw = 0;
        return;
    }
    Vector d;
    d.Sub(m_target, (Vector&)m->m[3]);
    Vector p;
    p.Flatten(d, (Vector&)m->m[1]);
    p.Normalize();
    float c = DotProduct((Vector&)m->m[2], p);
    float v;
    if (c >= 1.0f)
        v = 1.0f;
    else if (c <= -1.0f)
        v = -1.0f;
    else
        v = c;
    float yaw = SafeAcos(v) * 57.295776f;
    Vector cr;
    cr.Cross((Vector&)m->m[2], p);
    {
        Plane plane;
        plane((Vector&)m->m[1], Vector_Base::m_zero);
        if (cr.Distance(plane) < 0.0f)
            yaw = -yaw;
    }
    while (yaw > 180.0f)
        yaw -= 360.0f;
    while (yaw < -180.0f)
        yaw += 360.0f;
    m_yaw = yaw;
    Quaternion q;
    q((Vector&)m->m[1], m_baseYaw * 0.017453292f);
    Quaternion q2;
    q2 = *m;
    q *= q2;
    Matrix xf(q);
    p.Flatten(d, (Vector&)xf.m[0]);
    p.Normalize();
    c = DotProduct((Vector&)xf.m[2], p);
    if (c >= 1.0f)
        v = 1.0f;
    else if (c <= -1.0f)
        v = -1.0f;
    else
        v = c;
    float pitch = SafeAcos(v) * 57.295776f;
    cr.Cross((Vector&)xf.m[2], p);
    {
        Plane plane;
        plane((Vector&)xf.m[0], Vector_Base::m_zero);
        if (cr.Distance(plane) < 0.0f)
            pitch = -pitch;
    }
    m_pitch = pitch;
}
