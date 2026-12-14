#include "pmr/types.h"
#include "pmr/TimeHandler.h"
#include "pmr/RandomNumberGenerator.h"
#include "pmr/ViewManager_Process.h"
#include "PMR/agents/d2c_things.h"
#include "pmr/TypeRegistrationObject.h"
#if defined(__LP64__) || defined(_WIN64)
#include "pmr/PackOwnership.h"
#endif

struct WGX_TileBase { u8 pad0[8]; Thing_Base* m_thing; };
class Tiles_Process
{
public:
    WGX_TileBase* GetTileByID(u32 type, u32 id);
};

class Script_Emitter
{
public:
    u32 m_count;
    __w64 unsigned int* m_things;
    u8 m_mode;
    u8 m_hasSpawnLimit;
    u8 m_alwaysInRange;
    u8 padb;
    u32 m_spawnLimit;
    int m_delayBase;
    int m_delayRange;
    float m_speedScale;
    __w64 unsigned int m_sound;
    float m_range;
};

// The header every thing's init data starts with.
struct ThingInitHeader
{
    int m_team;
    __w64 unsigned int m_4;
#if !(defined(__LP64__) || defined(_WIN64))
    u8 pad8[0x10 - 8];
#endif
};
#if !defined(_MSC_VER)
static_assert(sizeof(ThingInitHeader) == 0x10, "ThingInitHeader: the init data's members start at +0x10");
#endif

// Init_Internal's data.
struct Emitter_InitData : public ThingInitHeader
{
    Vector m_pos;
    Quaternion m_rotation;
    u8 pad30[0x40 - 0x30];
    Script_Emitter* m_script;
    Player_Base* m_player;
    float m_range;
};

struct SoundSequence_InitData : public ThingInitHeader
{
    Vector* m_pos;
    __w64 unsigned int m_sequence;
    u8 m_flag;
    u8 m_19;
};

// The spawned thing's init data.
struct Emitter_SpawnData : public ThingInitHeader
{
    Vector_Base m_pos;
    Quaternion m_rotation;
    Vector_Base m_velocity;
    Vector_Base m_spin;
    __w64 unsigned int m_thingType;
    Player_Base* m_player;
    float m_speedScale;
    float m_5c;
    u8 pad60[4];
    u8 m_flag;
};

// DYNINIT: PMR 0x004F6F60
TypeRegistrationObject Thing_Emitter::m_TypeID(1, "Thing_Emitter");

// FUNCTION: PMR 0x00486E20 // PSP: Thing_Emitter::Init_Internal(void*)
char Thing_Emitter::Init_Internal(void* data)
{
    Emitter_InitData* d = (Emitter_InitData*)data;
    m_shape = 0;
    m_rotation = d->m_rotation;
    *(Vector*)GetMatrix()->m[3] = d->m_pos;
    GetMatrix()->m[3][3] = 1.0f;
    Matrix& m = *GetMatrix();
    m.FromQuaternion_(m_rotation, 1.0f);
    m_script = d->m_script;
    m_timer = 0;
    m_pPlayer = d->m_player;
    if ((m_range = d->m_range) == 0.0f)
        m_range = d->m_script->m_range;
    m_intensity = 1.0f;
    m_targetIntensity = 1.0f;
    m_intensityRate = 0.0f;
    Script_Emitter* script = m_script;
    if (script->m_hasSpawnLimit)
        m_spawnsLeft = script->m_spawnLimit;
    else
        m_spawnsLeft = 0;
    if (!script->m_mode)
        m_index = RandomAdd_s32(0, script->m_count);
    m_thingFlags |= 0x1028;
    m_sound = 0;
    m_moved = 0;
    return true;
}

// FUNCTION: PMR 0x00486F20 // PSP: Thing_Emitter::Release_Internal()
void Thing_Emitter::Release_Internal()
{
    if (m_sound)
    {
        m_sound->Release();
        m_sound = 0;
    }
    if (m_d0 != -1 && m_pThingManager->m_pTiles)
    {
        WGX_TileBase* tile = m_pThingManager->m_pTiles->GetTileByID(14, m_d0);
        m_d0 = -1;
        tile->m_thing = 0;
    }
}

#if defined(_WIN64)
void Thing_Emitter::InvalidateRange(long long a, long long b)
#else
// FUNCTION: PMR 0x00486F70 // PSP: Thing_Emitter::InvalidateRange(long, long)
void Thing_Emitter::InvalidateRange(long a, long b)
#endif
{
#if defined(__LP64__) || defined(_WIN64)
    if (DataPack_RangeHas64(a, b, m_script))
#else
    if ((long)m_script >= a && (long)m_script < b)
#endif
        Release();
}

// FUNCTION: PMR 0x00486F90 // PSP: Thing_Emitter::InCameraRange(float, char*)
bool Thing_Emitter::InCameraRange(float range, char* visible)
{
    *visible = true;
    ViewManager_Process* views = m_pThingManager->m_pViewManager;
    if (views)
    {
        if (!views->IsPointInFrontofCamera((Vector*)GetMatrix()->m[3], 45.0f, &m_cameraDistSq))
            *visible = false;
    }
    if (m_script->m_alwaysInRange)
        *visible = true;
    if (range * range > m_cameraDistSq)
        return true;
    return false;
}

// FUNCTION: PMR 0x00487000 // PSP: Thing_Emitter::SetIntensity(float, unsigned int)
void Thing_Emitter::SetIntensity(float target, u32 frames)
{
    float d = target - m_intensity;
    m_targetIntensity = target;
    if (frames > 0)
        d /= (float)frames;
    m_intensityRate = d;
}

// FUNCTION: PMR 0x00487040 // PSP: Thing_Emitter::SlaveMove_Internal(Matrix*, Vector*, PosDataCache*)
void Thing_Emitter::SlaveMove_Internal(Matrix* m, Vector* v, PosDataCache* c)
{
    SlaveMove_TransformQuaternionOnly(m, v, c);
}

// FUNCTION: PMR 0x00487050 // PSP: Thing_Emitter::SlaveTransform(const Matrix*)
void Thing_Emitter::SlaveTransform(const Matrix* m)
{
    SlaveTransformQuaternionOnly(m);
}

static inline Thing_Base* Parent(Thing_Base* t) { return t->m_pParent; }

// FUNCTION: PMR 0x00487060 // PSP: Thing_Emitter::Move_Internal(char)
void Thing_Emitter::Move_Internal(char paused)
{
    if (paused)
        return;
    bool near;
    {
        Thing_Base* inst = m_sound;
        char visible = false;
        m_moved = 1;
        near = InCameraRange(m_range, &visible);
        if (inst) {
            if (!near) {
                inst->Release();
                m_sound = 0;
            }
        } else if (near && m_script->m_sound) {
            SoundSequence_InitData msg;
            msg.m_19 = 0;
            msg.m_pos = (Vector*)GetMatrix()->m[3];
            msg.m_flag = 0;
            msg.m_sequence = m_script->m_sound;
            msg.m_team = m_team;
            msg.m_4 = 0;
            Thing_Base* s = m_pThingManager->CreateThing(Parent(this), 0x129960A8, &msg);
            if (s)
                m_sound = s;
        }
        if (!visible)
            return;
    }
    if (m_intensity > m_targetIntensity) {
        m_intensity = g_fDeltaTimeMS * m_intensityRate + m_intensity;
        if (m_intensity < m_targetIntensity)
            m_intensity = m_targetIntensity;
    } else if (m_intensity < m_targetIntensity) {
        m_intensity = g_fDeltaTimeMS * m_intensityRate + m_intensity;
        if (m_intensity > m_targetIntensity)
            m_intensity = m_targetIntensity;
    }
    Script_Emitter* d = m_script;
    u32 ms;
    if (d->m_speedScale > 0.0f) {
        float f = GetVelocity()->Magnitude() * d->m_speedScale + 1.0f;
        ms = (u32)(g_fDeltaTimeMS * f);
    } else
        ms = g_iDeltaTimeMS;
    if (!d->m_count)
        return;
    bool done = false;
    while (!done) {
        if (m_intensity == 0.0f) {
            done = true;
            continue;
        }
        if (m_timer > 0) {
            if (ms <= m_timer) {
                m_timer -= ms;
                return;
            }
            ms -= m_timer;
        }
        int r = RandomAdd_s32(m_script->m_delayBase, m_script->m_delayRange);
        m_timer = (int)((float)(u32)r * (1.0f - m_intensity)) + r;
        Script_Emitter* e = m_script;
        if (e->m_count) {
            if (e->m_mode == 1)
                m_index = RandomAdd_s32(0, e->m_count);
            else if (e->m_mode == 2) {
                if (++m_index >= e->m_count)
                    m_index = 0;
            }
            m_thingType = m_script->m_things[m_index];
        }
        if (m_thingType && near) {
            Emitter_SpawnData msg;
            msg.m_thingType = m_thingType;
            msg.m_pos = *(Vector*)GetMatrix()->m[3];
            msg.m_rotation = m_rotation;
            msg.m_velocity = *GetVelocity();
            msg.m_player = m_pPlayer;
            msg.m_speedScale = m_script->m_speedScale;
            msg.m_5c = 0.0f;
            msg.m_spin.Zero();
            msg.m_flag = (m_thingFlags >> 27) & 1;
            msg.m_team = m_team;
            msg.m_4 = 0;
            if (!m_pThingManager->CreateThing(m_pParent, 0x129960A0, &msg))
                m_spawnsLeft = 1;
        }
        if (m_spawnsLeft > 0) {
            if (m_spawnsLeft == 1) {
                Release();
                return;
            }
            m_spawnsLeft--;
        }
    }
}
