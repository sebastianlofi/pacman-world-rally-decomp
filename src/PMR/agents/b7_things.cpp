#include "b7_thing.h"
#include "pmr/TimeHandler.h"
#include "pmr/Singleton.h"
#include "pmr/GFX_Base.h"
#if defined(__LP64__) || defined(_WIN64)
#include "pmr/PackOwnership.h"
#endif

static inline void SetTranslation(Matrix* m, const Vector& v) { Vector* p = (Vector*)m->m[3]; *p = v; }
static inline const Matrix* ThingXform(Thing_Base* t) { return t->IsSlave() ? &t->m_slaveMatrix : t->GetMatrix(); }

struct Script_ItemData;

extern "C" int RandomAdd_s32(int base, int range);

struct Script_Motion_Thing { u8 m_mode; u8 pad1[3]; int m_time; };
struct ThingMotionInit
{
    u8 pad0[0x20];
    Vector m_position;
    Quaternion m_rotation;
    Script_Motion* m_motion;
    Script_Slave_ARRAY* m_slaves;
    Script_Motion_Thing* m_script;
};

class TypeRegistrationObject
{
public:
    unsigned int m_id;
    int m_hash;
    TypeRegistrationObject(unsigned int type, char* name);
};
class Thing_Motion : public Thing_Base
{
public:
    virtual bool IsOfType(u32 id);
    virtual u32 GetTypeID();
    virtual Matrix* GetBoneMatrix(u32 bone);
    virtual Script_Physical_Properties* GetScriptPhysicalProperties();
#if defined(_WIN64)
    virtual void InvalidateRange(long long a, long long b);
#else
    virtual void InvalidateRange(long a, long b);
#endif
    virtual Thing_Base* ParseSlaveListOnThingListGetByType(u32 type);
    virtual u32 GetSlaveArrays_Internal(Thing_Base** out, u32 max);
    virtual void Move_Internal(char a);
    virtual void SlaveChangeMode_RadarBlip(u8 mode, Script_Radar_Blip* blip);
    virtual u32 GetWorldTileType() { return (u32)-1; }
    virtual char Init_Internal(void* data);
    virtual void Release_Internal();
    virtual char Draw_Internal();
    static TypeRegistrationObject m_TypeID;
    Thing_Motion();
    virtual ~Thing_Motion();
    Motion m_motion;
    Script_Motion_Thing* m_script;
    int m_timer;
    void* m_motionsProcess;
};

// FUNCTION: PMR 0x0049D080 // PSP: Thing_Motion::Thing_Motion()
Thing_Motion::Thing_Motion()
{
    m_motionsProcess = 0;
}

// FUNCTION: PMR 0x0049D0F0 // STANDIN: Motion::~Motion() declared throw() // PSP: Thing_Motion::~Thing_Motion()
Thing_Motion::~Thing_Motion()
{
}
// FUNCTION: PMR 0x0049D1A0 sym=??_GThing_Motion@@UAEPAXI@Z
// FUNCTION: PMR 0x0049D190 sym=??_EThing_Motion@@W7AEPAXI@Z

// FUNCTION: PMR 0x0049CDF0
void Thing_Motion::Move_Internal(char a)
{
    if (!a)
    {
        m_motion.BuildMatricesWorld(&m_rotation, (Vector*)GetMatrix()->m[3], 1.0f);
        char done = m_motion.Heartbeat(this, GetVelocity(), 0);
        if (m_script)
        {
            switch (m_script->m_mode)
            {
            case 0:
                if (done)
                {
                    Script_Motion* s = m_motion.m_script;
                    if (s->m_32 && s->m_38 && !s->m_3c)
                        Release();
                    else if (!s->m_38)
                        Release();
                }
                break;
            case 2:
                m_timer -= g_iDeltaTimeMS ;
                if (m_timer < 0)
                    Release();
                break;
            }
        }
    }
}

// FUNCTION: PMR 0x0049CE90 // PSP: Thing_Motion::Draw_Internal()
char Thing_Motion::Draw_Internal()
{
    if (m_pThingManager->m_pThingLights)
        m_pThingManager->m_pThingLights->LightThing(this);
    if (m_motion.m_bones)
        m_motion.Draw(0);
    return true;
}

// FUNCTION: PMR 0x0049CEC0
Thing_Base* Thing_Motion::ParseSlaveListOnThingListGetByType(u32 type)
{
    return m_motion.m_slaves.GetByType(type);
}

// FUNCTION: PMR 0x0049CED0
Script_Physical_Properties* Thing_Motion::GetScriptPhysicalProperties()
{
    return 0;
}

// FUNCTION: PMR 0x0049CEE0 // PSP: Thing_Motion::Init_Internal(void*)
char Thing_Motion::Init_Internal(void* data)
{
    ThingMotionInit* d = (ThingMotionInit*)data;
    char r = false;
    m_motionsProcess = m_pThingManager->m_pMotions;
    if (m_motionsProcess) {
        *(Vector*)GetMatrix()->m[3] = d->m_position;
        m_rotation = d->m_rotation;
        Matrix& m = *GetMatrix();
        m.FromQuaternion_(m_rotation, 1.0f);
        m_motion.Release();
        m_motion.m_pThingManager = m_pThingManager;
        m_motion.Init(d->m_motion, 0);
        m_motion.BuildMatricesWorld(&m_rotation, (Vector*)GetMatrix()->m[3], 1.0f);
        if (d->m_slaves)
            m_motion.InitAllSlavesNow(this, d->m_slaves, 0xFF, 0);
        Script_Motion_Thing* e = d->m_script;
        m_script = e;
        if (e) {
            switch (e->m_mode) {
            case 2:
                m_timer = e->m_time;
                break;
            }
        }
        r = true;
    }
    return r;
}

// FUNCTION: PMR 0x0049CFC0 // PSP: Thing_Motion::Release_Internal()
void Thing_Motion::Release_Internal()
{
    if (m_motionsProcess)
    {
        m_motion.Release();
        m_motionsProcess = 0;
    }
}

// FUNCTION: PMR 0x0049CFF0
u32 Thing_Motion::GetSlaveArrays_Internal(Thing_Base** out, u32 max)
{
    out[0] = m_motion.m_slaves.m_pLast;
    return 1;
}

#if defined(_WIN64)
void Thing_Motion::InvalidateRange(long long a, long long b)
#else
// FUNCTION: PMR 0x0049D010
void Thing_Motion::InvalidateRange(long a, long b)
#endif
{
#if defined(__LP64__) || defined(_WIN64)
    if (DataPack_RangeHas64(a, b, m_motion.m_script))
#else
    if ((long)m_motion.m_script >= a && (long)m_motion.m_script < b)
#endif
        Release();
}

// FUNCTION: PMR 0x0049D030 // PSP: Thing_Motion::SlaveChangeMode_RadarBlip(unsigned char, Script_Radar_Blip*)
void Thing_Motion::SlaveChangeMode_RadarBlip(u8 mode, Script_Radar_Blip* blip)
{
    if (m_motion.m_script)
    {
        for (Thing_Base* t = m_motion.m_slaves.m_pLast; t; t = t->m_pPrev)
            t->SlaveChangeMode_RadarBlip(mode, blip);
    }
    Thing_Base::SlaveChangeMode_RadarBlip(mode, blip);
}

// DYNINIT: PMR 0x004F70A0
TypeRegistrationObject Thing_Motion::m_TypeID(1, "Thing_Motion");

// FUNCTION: PMR 0x0049D130
u32 Thing_Motion::GetTypeID() { return m_TypeID.m_id + 1; }
// FUNCTION: PMR 0x0049D140
bool Thing_Motion::IsOfType(u32 id) { return m_TypeID.m_id + 1 == id; }

// FUNCTION: PMR 0x0049D160
Matrix* Thing_Motion::GetBoneMatrix(u32 bone)
{
    if (m_motion.m_bones && bone < m_motion.m_boneCount)
        return &m_motion.m_bones->m_matrices[bone];
    return 0;
}
