#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/Matrix.h"
#include "pmr/ThingManager_Process.h"

struct TpLoc
{
    u8 pad0[PMR_P2P_MATRIX];
    PmrRecordMatrix m_mtx;
    __w64 int m_fx;
    u8 pad64[PMR_P2P_RADIUS - PMR_P2P_FX - sizeof(void*)];
    float m_radius;
    int m_count;
    u8 m_flags;
    u8 pad7d[3];
    int* m_targets;
    int m_damage;
};
#if !defined(_MSC_VER) || defined(__clang__)
static_assert(__builtin_offsetof(TpLoc, m_mtx) == PMR_P2P_MATRIX && __builtin_offsetof(TpLoc, m_fx) == PMR_P2P_FX
              && __builtin_offsetof(TpLoc, m_radius) == PMR_P2P_RADIUS && __builtin_offsetof(TpLoc, m_count) == PMR_P2P_RADIUS + 4
              && __builtin_offsetof(TpLoc, m_flags) == PMR_P2P_RADIUS + 8 && __builtin_offsetof(TpLoc, m_targets) == PMR_P2P_TARGETS
              && __builtin_offsetof(TpLoc, m_damage) == PMR_P2P_TARGETS + sizeof(void*), "TpLoc view (pmr/ViewSize.h)");
#endif

#if defined(__LP64__) || defined(_WIN64)
static inline Vector P2pPos(const PmrRecordMatrix& m) { Vector v; __builtin_memcpy((void*)&v, m.m[3], sizeof v); return v; }
#define PMR_P2P_POS(mtx) P2pPos(mtx)
#else
#define PMR_P2P_POS(mtx) ((Vector&)(mtx).m[3])
#endif

class World_Process
{
public:
    u8 pad0[PMR_WORLD_DATA];
    __w64 int m_2c;
    u32 GetTotalTilesOfType(u32 key, u32 unused);
    TpLoc* GetTileOfType(u32 key, u32 index, u32 unused);
};

struct TpMsg
{
    u32 m_0;
    u32 m_4;
    u8 pad8[8];
    Vector m_pos;
    Quaternion_Base m_rot;
    Vector3 m_vel;
    u8 pad3c[4];
    Quaternion_Base m_q;
    __w64 int m_fx;
    __w64 unsigned int m_54;   // (its Player_Base*)
    u32 m_58;
    u32 m_5c;
    u8 pad60[4];
    u8 m_64;
    u8 pad65[11];
};

extern "C" int RandomNumberGenerator_GetRandomInteger(int lo, int hi);

class Thing_Base
{
public:
    virtual void V0();
    virtual void V1();
    virtual Matrix* GetMatrix();
    virtual Vector* GetVel();
    virtual void V10(); virtual void V14(); virtual void V18(); virtual void V1C();
    virtual void V20();
#if !defined(_MSC_VER)
    virtual ~Thing_Base();
#endif
    virtual void V24(); virtual void V28(); virtual void V2C();
    virtual void V30(); virtual void V34(); virtual void V38(); virtual void V3C();
    virtual void V40(); virtual void V44(); virtual void V48(); virtual void V4C();
    virtual void V50(); virtual void V54(); virtual void V58(); virtual void V5C();
    virtual void V60(); virtual void V64(); virtual void V68(); virtual void V6C();
    virtual void V70(); virtual void V74();
    virtual int GetHP();
    virtual void SetHP(int hp, int b);
    u8 pad10[PMR_VIEW_SIZE(0x18 - 0x10, 0x28)];
    ThingManager_Process* m_18;
    u8 pad1c[PMR_VIEW_SIZE(0x30 - 0x1C, 0x24)];
    union { u32 m_30; struct { u8 m_30pad[3]; u8 m_33; }; };
    u32 m_34;
    u8 pad38[PMR_VIEW_SIZE(0xA0 - 0x38, 0x7C)];
    Quaternion m_a0;
    bool CollideWithPointToPoints(TpLoc** out);
    World_Process* Pool() { return m_18->m_pWorld; }
    Vector* Pos() { return (Vector*)GetMatrix()->m[3]; }
    bool Flag22() { return (m_30 >> 22) & 1; }
};

// FUNCTION: PMR 0x0043B8D0 // PSP: Thing_Base::CollideWithPointToPoints(WGX_TilePoint2Point**)
bool Thing_Base::CollideWithPointToPoints(TpLoc** out)
{
    static float fBumpOffset;
    u32 flags = m_30;
    bool teleported = (flags >> 25) & 1;
    m_30 = flags & ~0x2000000;
    if (m_18->m_pWorld->m_2c)
    {
        u32 n = m_18->m_pWorld->GetTotalTilesOfType(4, 0x90);
        for (u32 i = 0; i < n; i++)
        {
            TpLoc* l = m_18->m_pWorld->GetTileOfType(4, i, 0x90);
            if (!l->m_count)
                continue;
            if (l->m_flags & 4)
            {
                if (GetMatrix()->m[3][1] < l->m_mtx.m[3][1] || ((Vector&)GetMatrix()->m[3]).Magnitude() > 10000.0f)
                {
                hit:
                    if (out)
                        *out = 0;
                    if (!teleported)
                    {
                        Matrix old;
                        old = *GetMatrix();
                        Vector vel;
                        vel = *GetVel();
                        Vector neg;
                        neg.x = -l->m_mtx.m[3][0];
                        neg.y = -l->m_mtx.m[3][1];
                        neg.z = -l->m_mtx.m[3][2];
                        if (out)
                            *out = l;
                        int k = RandomNumberGenerator_GetRandomInteger(0, l->m_count);
                        TpLoc* dst = Pool()->GetTileOfType(4, l->m_targets[k], 0x90);
                        Matrix m;
                        m.Transpose3x3(l->m_mtx);
                        Vector t;
                        t.TransformOrientation(neg, m);
                        *(Vector3*)m.m[3] = *(Vector3*)&t;
                        old.Multiply(*GetMatrix(), m);
                        Vector* v = GetVel();
                        vel.TransformOrientation(*v, m);
                        if (l->m_damage)
                        {
                            if (!Flag22())
                                SetHP(GetHP() - l->m_damage, 0);
                            if (GetHP() < 1)
                                SetHP(1, 0);
                        }
                        if (dst->m_flags & 1)
                        {
                            GetMatrix()->Multiply(old, dst->m_mtx);
                            m_a0 = *GetMatrix();
                            Vector* v2 = GetVel();
                            v2->TransformOrientation(vel, dst->m_mtx);
                            if (!(dst->m_flags & 8))
                            {
                                GetMatrix()->m[3][0] = dst->m_mtx.m[3][0];
                                GetMatrix()->m[3][1] = dst->m_mtx.m[3][1];
                                GetMatrix()->m[3][2] = dst->m_mtx.m[3][2];
                            }
                        }
                        else
                        {
                            Matrix* x = GetMatrix();
                            *x = dst->m_mtx;
                            m_a0 = *GetMatrix();
                            if (dst->m_flags & 8)
                            {
                                Vector* p = (Vector*)GetMatrix()->m[3];
                                p->Transform((Vector&)old.m[3], dst->m_mtx);
                            }
                        }
                        if (!(dst->m_flags & 2))
                        {
                            GetVel()->x = 0.0f;
                            GetVel()->y = 0.0f;
                            GetVel()->z = 0.0f;
                        }
                        GetMatrix()->m[3][0] += fBumpOffset;
                        fBumpOffset += 0.1f;
                        if (fBumpOffset >= 1.0f)
                            fBumpOffset = 0.0f;
                        TpMsg msg;
                        if (dst->m_fx)
                        {
                            msg.m_fx = dst->m_fx;
                            msg.m_pos = PMR_P2P_POS(dst->m_mtx);
                            msg.m_rot = dst->m_mtx;
                            msg.m_vel.x = msg.m_vel.y = msg.m_vel.z = 0.0f;
                            msg.m_54 = 0;
                            msg.m_58 = 0;
                            msg.m_5c = 0;
                            msg.m_q.Identity();
                            msg.m_64 = (m_30 >> 27) & 1;
                            msg.m_0 = m_34;
                            msg.m_4 = 0;
                            m_18->CreateThing((Thing_Base*)this, 0x129960A0, &msg);
                        }
                        if (l->m_fx)
                        {
                            msg.m_fx = l->m_fx;
                            msg.m_pos = PMR_P2P_POS(l->m_mtx);
                            msg.m_rot = l->m_mtx;
                            msg.m_vel.x = msg.m_vel.y = msg.m_vel.z = 0.0f;
                            msg.m_54 = 0;
                            msg.m_58 = 0;
                            msg.m_5c = 0;
                            msg.m_q.Identity();
                            msg.m_64 = (m_30 >> 27) & 1;
                            msg.m_0 = m_34;
                            msg.m_4 = 0;
                            m_18->CreateThing((Thing_Base*)this, 0x129960A0, &msg);
                        }
                    }
                    m_33 |= 2;
                    return true;
                }
            }
            else
            {
                float r = l->m_radius;
                if (r * r > PMR_P2P_POS(l->m_mtx).DistanceSquared((Vector&)GetMatrix()->m[3]))
                    goto hit;
            }
        }
    }
    return false;
}
