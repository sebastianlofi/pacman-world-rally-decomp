#ifndef PMR_FORCEFEEDBACKMODEL_H
#define PMR_FORCEFEEDBACKMODEL_H
#include "pmr/types.h"

class ForceFeedbackModel
{
public:
    // The model's one periodic effect: DirectInput effect handle, its type and the parameters it was started with.
    struct Periodic
    {
        int m_handle;
        int m_type;
        u16 m_a;
        u16 m_b;
        u16 m_c;
        bool IsSame(int type, u16 a, u16 b, u16 c);
    };
    ForceFeedbackModel(int inputSetID);
    virtual void StartPeriodic(int type, u16 a, u16 b, u16 c);
    virtual bool IsPlaying(int what);
    virtual bool StopEffect(int what);
    int m_inputSetID;
    Periodic m_periodic;
};

// The driving model's effects, by the index IsPlaying / StopEffect / GetEffectID take: 1 spring, 2 constant,
// 3 damper, 4 front collision, 5 side collision, 6 dirt road, 7 bumpy road, 8 slippery road, 9 surface,
// 10 airborne (StartAirborne stops the running effects and remembers them; StopEffect(10) restarts them).
class DrivingFFModel : public ForceFeedbackModel
{
public:
    struct Spring
    {
        int m_handle;
        s16 m_a;
        u16 m_b;
        s16 m_c;
        bool IsSame(s16 a, u16 b, s16 c);
    };
    struct Surface
    {
        int m_handle;
        int m_type;
        u16 m_a, m_b;
        bool IsSame(int type, u16 a, u16 b);
    };

    DrivingFFModel(int inputSetID);
    virtual bool IsPlaying(int what);
    virtual bool StopEffect(int what);
    virtual void StartSpring(s16 a, u16 b, s16 c);
    virtual void StartConstant(s16 force, s16 angle);
    virtual void StartDamper(s16 v);
    virtual void SideCollision(s16 force);
    virtual void FrontCollision(u16 force);
    virtual void StartDirtRoad(u16 v);
    virtual void StartBumpyRoad(u16 v);
    virtual void StartSlipperyRoad(u16 v);
    virtual void StartSurface(int type, u16 a, u16 b);
    virtual void StartAirborne();

    int GetEffectID(int what);
    bool SlipperyRoad_WasPlaying(int what);
    void SlipperyRoad_WasPlaying(int what, bool v);
    bool Airborne_WasPlaying(int what);
    void Airborne_WasPlaying(int what, bool v);
    void PauseAllEffects(bool pause);

    Spring m_spring;
    int m_constant;
    s16 m_constantForce;
    s16 m_constantAngle;
    int m_damper;
    s16 m_damperValue;
    u8 pad32[2];
    int m_side;
    s16 m_sideForce;
    u8 pad3a[2];
    int m_front;
    u16 m_frontForce;
    u8 pad42[2];
    int m_dirtRoad;
    u16 m_dirtRoadValue;
    u8 pad4a[2];
    int m_bumpyRoad;
    u16 m_bumpyRoadValue;
    u8 pad52[2];
    int m_slipperyRoad;
    u16 m_slipperyRoadValue;
    bool m_slipperySpring;
    bool m_slipperyDamper;
    Surface m_surface;
    bool m_airborne;
    bool m_airborneSpring;
    bool m_airborneConstant;
    bool m_airborneDamper;
    bool m_airborneDirtRoad;
    bool m_airborneBumpyRoad;
    bool m_airborneSlippery;
    bool m_airborneSurface;
};

#endif
