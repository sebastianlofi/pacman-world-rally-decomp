#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/Vector.h"
#include "pmr/Matrix.h"
#include <math.h>

class Thing_Base;

class TypeRegistrationObject
{
public:
    unsigned int m_id;
    int m_hash;
    TypeRegistrationObject(unsigned int type, char* name);
};
class Thing_Base { public: virtual void V0(); virtual void V1(); virtual Matrix* GetMatrix(); };
class Player_Base { public: u8 pad[PMR_VIEW_SIZE(0x44, 0x68)]; Thing_Base* m_thing; };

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
    virtual void Activate();
    virtual void Deactivate();

    Matrix m_matrix;
    float m_fov;
    float m_blend;
    u32 m_flags;
    u8 pad5c[4];
};

class PlayerCamera : public Camera
{
public:
    PlayerCamera() { m_player = 0; }
    virtual Player_Base* GetPlayer();
    virtual void Activate();
    virtual void SetPlayer(Player_Base* player);
    Player_Base* m_player;
};

class PMRKartCamera : public PlayerCamera
{
public:
    virtual bool IsOfType(u32 type);
    virtual u32 GetTypeID();
    virtual void Heartbeat();
    virtual void Activate();
    virtual void SetPlayer(Player_Base* player);
    static PMRKartCamera* GetInactiveObject();
    static TypeRegistrationObject m_TypeID;
    static PMRKartCamera saPool[4];
    u8 pad70[4] PMR_VIEW_ALIGN16;
    float m_yaw;
    u8 pad78[0xB0 - 0x78];
};
#if !defined(_MSC_VER) || defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(__builtin_offsetof(PMRKartCamera, m_yaw) == 0x74 && sizeof(PMRKartCamera) == 0xB0, "PMRKartCamera: m_yaw where the heartbeat reads it");
#pragma clang diagnostic pop
#endif

// DYNINIT: PMR 0x004F66D0
TypeRegistrationObject PMRKartCamera::m_TypeID(2, "PMRKartCamera");
// DYNINIT: PMR 0x004F66F0
PMRKartCamera PMRKartCamera::saPool[4];

// FUNCTION: PMR 0x0042C3A0
void Camera::Activate()
{
    m_flags |= 3;
    m_blend = 0.0f;
}

// FUNCTION: PMR 0x0042D080
void Camera::Deactivate()
{
    m_flags = 0;
    m_blend = 0.0f;
}

// FUNCTION: PMR 0x0042D090
Player_Base* PlayerCamera::GetPlayer()
{
    return m_player;
}

// FUNCTION: PMR 0x0042D060
void PlayerCamera::SetPlayer(Player_Base* player)
{
    m_player = player;
}

// FUNCTION: PMR 0x0042D070
void PlayerCamera::Activate()
{
    Camera::Activate();
    m_player = 0;
}

// FUNCTION: PMR 0x0042C890 // STANDIN: emitted through a dead if (0) reference in GetInactiveObject; name unknown
static float Max_f32(float a, float b)
{
    return a > b ? a : b;
}

// FUNCTION: PMR 0x0042C3F0
PMRKartCamera* PMRKartCamera::GetInactiveObject()
{
    if (0)
        Max_f32(0.0f, 0.0f);
    for (u32 i = 0; i < 4; i++) {
        if ((saPool[i].m_flags & 1) == 0) {
            saPool[i].m_flags |= 1;
            return &saPool[i];
        }
    }
    return 0;
}

// FUNCTION: PMR 0x0042C620
void PMRKartCamera::SetPlayer(Player_Base* player)
{
    m_player = player;
    if (player)
    {
        Thing_Base* thing = player->m_thing;
        if (thing)
            m_yaw = (float)atan2(thing->GetMatrix()->m[2][2], thing->GetMatrix()->m[2][0]);
    }
}

// FUNCTION: PMR 0x0042D100
u32 PMRKartCamera::GetTypeID() { return m_TypeID.m_id + 2; }

// FUNCTION: PMR 0x0042D110
bool PMRKartCamera::IsOfType(u32 type) { return m_TypeID.m_id + 2 == type; }

// FUNCTION: PMR 0x0042C600
void ApproachLimitHacked(float& value, float target, float rate)
{
    value += (target - value) * g_fDeltaTimeSec * rate;
}
