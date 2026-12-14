#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/Vector.h"
#include "pmr/Matrix.h"
#include <math.h>

class Player_Base
{
public:
    u8 pad[PMR_VIEW_SIZE(0x1C, 0x38)];
    Player_Base* m_next;
    Player_Base* m_prev;
};

class TypeRegistrationObject
{
public:
    unsigned int m_id;
    int m_hash;
    TypeRegistrationObject(unsigned int type, char* name);
};

extern float g_fDeltaTimeSec;

class Camera
{
public:
    Camera()
    {
        m_matrix = Matrix_Base::m_identity;
        m_fov = 0.98f;
        m_blend = 1.0f;
        m_flags = 0;
    }
    virtual bool IsOfType(u32 type) = 0;
    virtual u32 GetTypeID() = 0;
    virtual Player_Base* GetPlayer() { return 0; }
    virtual void Heartbeat();
#if defined(_MSC_VER) && !defined(__clang__)
    virtual void Activate() { m_flags |= 3; m_blend = 0.0f; }
#else
    virtual void Activate();
#endif
    virtual void Deactivate();

    static float s_blendSpeed;

    Matrix m_matrix;
    float m_fov;
    float m_blend;
    u32 m_flags;
    u8 pad5c[4];
};

float Camera::s_blendSpeed = 1.0f;

void Camera::Heartbeat()
{
    float step = s_blendSpeed * g_fDeltaTimeSec;
    if (m_flags & 2) {
        m_blend = step + m_blend;
        if (m_blend > 1.0f)
            m_blend = 1.0f;
    } else {
        m_blend = m_blend - step;
        if (m_blend < 0.0f)
            m_blend = 0.0f;
    }
}

class PlayerCamera : public Camera
{
public:
    PlayerCamera() { m_player = 0; }
    virtual Player_Base* GetPlayer();
#if defined(_MSC_VER) && !defined(__clang__)
    virtual void Activate() { Camera::Activate(); m_player = 0; }
#else
    virtual void Activate();
#endif
    virtual void SetPlayer(Player_Base* p);
    Player_Base* m_player;
};

class StaticCamera : public Camera
{
public:
    virtual bool IsOfType(u32 type);
    virtual u32 GetTypeID();
    virtual void Heartbeat();
    static StaticCamera* GetInactiveObject();
    static TypeRegistrationObject m_TypeID;
    static StaticCamera saPool[4];
};

class TACCamera : public Camera
{
public:
    virtual bool IsOfType(u32 type);
    virtual u32 GetTypeID();
    virtual void Heartbeat();
    virtual void Activate();
    static TACCamera* GetInactiveObject();
    static TypeRegistrationObject m_TypeID;
    static TACCamera saPool[4];
    float m_60;
    u8 pad64[PMR_VIEW_SIZE(0x70 - 0x64, 0x80 - 0x64)];
};

class SimpleCamera : public PlayerCamera
{
public:
    virtual bool IsOfType(u32 type);
    virtual u32 GetTypeID();
    virtual void Heartbeat();
    static SimpleCamera* GetInactiveObject();
    static TypeRegistrationObject m_TypeID;
    static SimpleCamera saPool[4];
};

class BlendHelperCamera : public PlayerCamera
{
public:
    virtual bool IsOfType(u32 type);
    virtual u32 GetTypeID();
    virtual void Heartbeat();
    virtual void Activate();
    static BlendHelperCamera* GetInactiveObject();
    static TypeRegistrationObject m_TypeID;
    static BlendHelperCamera saPool[4];
    Vector m_velocity;
};

class OrbitCamera : public PlayerCamera
{
public:
    virtual bool IsOfType(u32 type);
    virtual u32 GetTypeID();
    virtual void Heartbeat();
    virtual void Activate();
    static OrbitCamera* GetInactiveObject();
    static TypeRegistrationObject m_TypeID;
    static OrbitCamera saPool[4];
    Vector m_70;
    float m_80;
};

class RailCamera : public PlayerCamera
{
public:
    virtual bool IsOfType(u32 type);
    virtual u32 GetTypeID();
    virtual void Heartbeat();
    RailCamera() { m_track = 0; }
    static RailCamera* GetInactiveObject();
    static TypeRegistrationObject m_TypeID;
    static RailCamera saPool[4];
    void* m_track;
    u32 m_camVertex;
    u32 m_segment;
    u8 pad7c[4];
};

// DYNINIT: PMR 0x004F6770
TypeRegistrationObject StaticCamera::m_TypeID(2, "StaticCamera");
// DYNINIT: PMR 0x004F6790
TypeRegistrationObject SimpleCamera::m_TypeID(2, "SimpleCamear");
// DYNINIT: PMR 0x004F67B0
TypeRegistrationObject OrbitCamera::m_TypeID(2, "OrbitCamera");
// DYNINIT: PMR 0x004F67D0
TypeRegistrationObject TACCamera::m_TypeID(2, "TACCamera");
// DYNINIT: PMR 0x004F67F0
TypeRegistrationObject BlendHelperCamera::m_TypeID(2, "BlendHelperCamera");
// DYNINIT: PMR 0x004F6810
TypeRegistrationObject RailCamera::m_TypeID(2, "RailCamera");
// DYNINIT: PMR 0x004F6830
StaticCamera StaticCamera::saPool[4];
// DYNINIT: PMR 0x004F6880
SimpleCamera SimpleCamera::saPool[4];
// DYNINIT: PMR 0x004F68D0
OrbitCamera OrbitCamera::saPool[4];
// DYNINIT: PMR 0x004F6920
TACCamera TACCamera::saPool[4];
// DYNINIT: PMR 0x004F6970
BlendHelperCamera BlendHelperCamera::saPool[4];
// DYNINIT: PMR 0x004F69C0
RailCamera RailCamera::saPool[4];

// FUNCTION: PMR 0x0044D320 // PSP: static StaticCamera::GetInactiveObject()
StaticCamera* StaticCamera::GetInactiveObject()
{
    for (u32 i = 0; i < 4; i++) {
        if ((saPool[i].m_flags & 1) == 0) {
            saPool[i].m_flags |= 1;
            return &saPool[i];
        }
    }
    return 0;
}

// FUNCTION: PMR 0x0044D360 // PSP: static SimpleCamera::GetInactiveObject()
SimpleCamera* SimpleCamera::GetInactiveObject()
{
    for (u32 i = 0; i < 4; i++) {
        if ((saPool[i].m_flags & 1) == 0) {
            saPool[i].m_flags |= 1;
            return &saPool[i];
        }
    }
    return 0;
}

// FUNCTION: PMR 0x0044D3A0 // PSP: static OrbitCamera::GetInactiveObject()
OrbitCamera* OrbitCamera::GetInactiveObject()
{
    for (u32 i = 0; i < 4; i++) {
        if ((saPool[i].m_flags & 1) == 0) {
            saPool[i].m_flags |= 1;
            return &saPool[i];
        }
    }
    return 0;
}

// FUNCTION: PMR 0x0044D420 // PSP: static BlendHelperCamera::GetInactiveObject()
BlendHelperCamera* BlendHelperCamera::GetInactiveObject()
{
    for (u32 i = 0; i < 4; i++) {
        if ((saPool[i].m_flags & 1) == 0) {
            saPool[i].m_flags |= 1;
            return &saPool[i];
        }
    }
    return 0;
}

// FUNCTION: PMR 0x0044D480 // PSP: CalcSmoothBlend(float)
float CalcSmoothBlend(float t)
{
    if (t < 0.0f)
        return 0.0f;
    if (t > 1.0f)
        return 1.0f;
    return 0.5f - cosf(t * 3.1415925f) * 0.5f;
}

// FUNCTION: PMR 0x0044D520 // PSP: TACCamera::Activate()
void TACCamera::Activate()
{
    Camera::Activate();
    m_60 = 0.0f;
}

// FUNCTION: PMR 0x0044D9B0 // PSP: StaticCamera::Heartbeat()
void StaticCamera::Heartbeat()
{
    Camera::Heartbeat();
}

// FUNCTION: PMR 0x0044DB40 // PSP: BlendHelperCamera::Heartbeat()
void BlendHelperCamera::Heartbeat()
{
    Camera::Heartbeat();
    m_matrix.m[3][0] += m_velocity.x * g_fDeltaTimeSec;
    m_matrix.m[3][1] += m_velocity.y * g_fDeltaTimeSec;
    m_matrix.m[3][2] += m_velocity.z * g_fDeltaTimeSec;
}

// FUNCTION: PMR 0x0044ECA0 // PSP: SimpleCamera::GetTypeID()
u32 SimpleCamera::GetTypeID() { return m_TypeID.m_id + 2; }

// FUNCTION: PMR 0x0044ECB0 // PSP: SimpleCamera::IsOfType(unsigned int)
bool SimpleCamera::IsOfType(u32 type) { return m_TypeID.m_id + 2 == type; }

// FUNCTION: PMR 0x0044ECD0 // PSP: BlendHelperCamera::GetTypeID()
u32 BlendHelperCamera::GetTypeID() { return m_TypeID.m_id + 2; }

// FUNCTION: PMR 0x0044ECE0 // PSP: BlendHelperCamera::IsOfType(unsigned int)
bool BlendHelperCamera::IsOfType(u32 type) { return m_TypeID.m_id + 2 == type; }

// FUNCTION: PMR 0x0044ED00 // PSP: BlendHelperCamera::Activate()
void BlendHelperCamera::Activate()
{
    PlayerCamera::Activate();
    m_velocity = Vector_Base::m_zero;
}

// FUNCTION: PMR 0x0044ED20 // PSP: OrbitCamera::GetTypeID()
u32 OrbitCamera::GetTypeID() { return m_TypeID.m_id + 2; }

// FUNCTION: PMR 0x0044ED30 // PSP: OrbitCamera::IsOfType(unsigned int)
bool OrbitCamera::IsOfType(u32 type) { return m_TypeID.m_id + 2 == type; }

// FUNCTION: PMR 0x0044ED50 // PSP: OrbitCamera::Activate()
void OrbitCamera::Activate()
{
    PlayerCamera::Activate();
    m_80 = 0.0f;
    m_70.Zero();
}

// FUNCTION: PMR 0x0044ED70 // PSP: RailCamera::GetTypeID()
u32 RailCamera::GetTypeID() { return m_TypeID.m_id + 2; }

// FUNCTION: PMR 0x0044ED80 // PSP: RailCamera::IsOfType(unsigned int)
bool RailCamera::IsOfType(u32 type) { return m_TypeID.m_id + 2 == type; }

// FUNCTION: PMR 0x0044EDA0 // PSP: StaticCamera::GetTypeID()
u32 StaticCamera::GetTypeID() { return m_TypeID.m_id + 2; }

// FUNCTION: PMR 0x0044EDB0 // PSP: StaticCamera::IsOfType(unsigned int)
bool StaticCamera::IsOfType(u32 type) { return m_TypeID.m_id + 2 == type; }

// FUNCTION: PMR 0x0044EDD0 // PSP: TACCamera::GetTypeID()
u32 TACCamera::GetTypeID() { return m_TypeID.m_id + 2; }

// FUNCTION: PMR 0x0044EDE0 // PSP: TACCamera::IsOfType(unsigned int)
bool TACCamera::IsOfType(u32 type) { return m_TypeID.m_id + 2 == type; }
