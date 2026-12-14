#include "pmr/types.h"
#include "pmr/VSlots.h"
#include "pmr/TimeHandler.h"
#include "pmr/RandomNumberGenerator.h"
#include "pmr/Thing_SoundSequence.h"
#include "pmr/Players_Process.h"
#include "PMR/agents/d2c_things.h"
#include "pmr/TypeRegistrationObject.h"
#if defined(__LP64__) || defined(_WIN64)
#include "pmr/PackOwnership.h"
#endif

enum AudioParam { AUDIOPARAM_POSITION = 5 };
struct Script_SoundKey_ARRAY { u32 m_count; void* m_keys; };
struct SoundFrame { u32 m_0; };
class SoundManager
{
public:
    void SetSoundSource(int source, AudioParam param, void* value);
    void StopSoundSource(int source);
    bool IsSoundSourceActive(int source);
    char IsSoundSourceLooping(int source);
};
int ExtractSoundKey(SoundManager* mgr, Script_SoundKey_ARRAY* keys, SoundFrame* frame, Vector* pos, float dt,
                    int* sources);
#if defined(_MSC_VER)
typedef Script_SoundKey_ARRAY Script_SoundKey_ARRAYP;
#else
#pragma pack(push, 4)
struct Script_SoundKey_ARRAYP { u32 m_count; void* m_keys; };
#pragma pack(pop)
inline int ExtractSoundKey(SoundManager* mgr, Script_SoundKey_ARRAYP* keys, SoundFrame* frame, Vector* pos, float dt, int* sources)
{
    Script_SoundKey_ARRAY n;
    n.m_count = keys->m_count;
    n.m_keys = keys->m_keys;
    return ExtractSoundKey(mgr, &n, frame, pos, dt, sources);
}
#endif

// The sound sequence script.
struct Script_Sound_Sequence
{
    u32 m_delay;
    int m_delayRandom;
    u8 m_overlap;
    u8 m_conditional;
    u8 m_maxInstances;
    u8 padb;
    Script_SoundKey_ARRAYP m_keys;
};
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(Script_Sound_Sequence, m_keys.m_keys) == 0x10 && sizeof(Script_Sound_Sequence) == 0x18),
              "pmr/PackRecords_Script.h Script_Sound_Sequence: m_keyCount +0x0C, m_keys +0x10");
#endif

struct SoundSequence_Condition
{
    virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void V3(); virtual void V4();
    virtual bool Test();
};

// Init_Internal's data.
struct SoundSequence_InitData
{
    u32 m_0;
    __w64 unsigned int m_4;
#if !(defined(__LP64__) || defined(_WIN64))
    u32 m_8;
    u32 m_C;
#endif
    Vector* m_position;
    Script_Sound_Sequence* m_script;
    char m_attached;
    char m_tracking;
};
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(SoundSequence_InitData, m_4) == 8 && __builtin_offsetof(SoundSequence_InitData, m_position) == 0x10
              && __builtin_offsetof(SoundSequence_InitData, m_attached) == 0x20), "SoundSequence_InitData natively (the init header's master at +8)");
#endif

static inline bool ThingFlag(const Thing_Base* t, int bit) { return ((t->m_thingFlags >> bit) & 1) != 0; }
static inline void SetTranslation(Matrix* m, const Vector& v) { Vector* p = (Vector*)m->m[3]; *p = v; }

__declspec(noinline) Thing_Base* Thing_SoundSequence_Play(ThingManager_Process* tm, Script_Sound_Sequence* script,
                                                          Vector* pos, char flag, Player_Base* player);

// DYNINIT: PMR 0x004F7000
TypeRegistrationObject Thing_SoundSequence::m_TypeID(1, "Thing_SoundSequence");

// FUNCTION: PMR 0x0048D6C0 // PSP: Thing_SoundSequence_Play(ThingManager_Process*, Script_Sound_Sequence*, Vector*, char, Player_Base*)
Thing_Base* Thing_SoundSequence_Play(ThingManager_Process* tm, Script_Sound_Sequence* script, Vector* pos, char flag,
                                     Player_Base* player)
{
    SoundSequence_Condition* cond = (SoundSequence_Condition*)player;
    if (tm->m_pPlayers && !script->m_overlap && (u32)tm->m_pPlayers->GetHumanCount() > 1)
        return 0;
    if (script->m_conditional && (!cond || !cond->Test()))
        return 0;
    SoundSequence_InitData msg;
    if (pos)
    {
        msg.m_position = pos;
        msg.m_attached = flag;
    }
    else
    {
        msg.m_position = &Vector_Base::m_zero;
        msg.m_attached = 0;
    }
    msg.m_script = script;
    msg.m_tracking = 0;
    msg.m_0 = 0;
    msg.m_4 = 0;
    return tm->CreateThing(0, 0x129960A8, &msg);
}

// FUNCTION: PMR 0x0048D760 // PSP: Thing_SoundSequence_PlayQueued(ThingManager_Process*, Script_Sound_Sequence*, Vector*)
Thing_Base* Thing_SoundSequence_PlayQueued(ThingManager_Process* tm, Script_Sound_Sequence* script, Vector* pos)
{
    Thing_SoundSequence* inst = 0;
    ThingTypeData* type = tm->GetThingTypeData(0x129960A8);
    if (type)
    {
        inst = (Thing_SoundSequence*)Thing_SoundSequence_Play(tm, script, pos, 0, 0);
        if (inst)
        {
            u32 n = type->m_thingCount;
            for (u32 i = 0; i < n; i++)
            {
                Thing_SoundSequence* e = (Thing_SoundSequence*)(type->m_pThings + i * type->m_thingSize);
                if (!(e->m_thingFlags & 3) && e->m_isLinkOwner && !e->m_linked)
                {
                    e->m_linked = e;
                    inst->m_isLinked = 1;
                    break;
                }
            }
            inst->m_isLinkOwner = 1;
            inst->m_linked = 0;
        }
    }
    return inst;
}

// FUNCTION: PMR 0x0048D800 // PSP: Thing_SoundSequence_Stop(ThingManager_Process*, Thing_Base*)
void Thing_SoundSequence_Stop(ThingManager_Process*, Thing_Base* thing)
{
    if (thing)
        thing->Release();
}

// FUNCTION: PMR 0x0048D810 // PSP: Thing_SoundSequence_ClearQueue(ThingManager_Process*)
void Thing_SoundSequence_ClearQueue(ThingManager_Process* tm)
{
    ThingTypeData* type = tm->GetThingTypeData(0x129960A8);
    if (type)
    {
        for (u32 i = 0; i < type->m_thingCount; i++)
        {
            Thing_SoundSequence* item = (Thing_SoundSequence*)(type->m_pThings + type->m_thingSize * i);
            if ((item->m_thingFlags & 3) == 0 && item->m_isLinkOwner)
            {
                item->m_isLinkOwner = 0;
                item->m_linked = 0;
                item->Release();
            }
        }
    }
}

// FUNCTION: PMR 0x0048D870 // PSP: Thing_SoundSequence_GetTotalElementsInQueue(ThingManager_Process*)
int Thing_SoundSequence_GetTotalElementsInQueue(ThingManager_Process* tm)
{
    int n = 0;
    ThingTypeData* type = tm->GetThingTypeData(0x129960A8);
    if (type)
    {
        for (u32 i = 0; i < type->m_thingCount; i++)
        {
            u8* p = type->m_pThings + i * type->m_thingSize;
            if ((p[0x30] & 3) == 0 && p[0x168] != 0)
                n++;
        }
    }
    return n;
}

// FUNCTION: PMR 0x0048D8C0 // PSP: Thing_SoundSequence::Move_Internal(char)
void Thing_SoundSequence::Move_Internal(char paused)
{
    if (paused && !m_paused)
        return;
    bool playing = false;
    if (m_isLinked)
        return;
    if (!ThingFlag(this, 20))
    {
        if (m_delay < 0)
        {
            Release();
            return;
        }
        m_delay -= g_iDeltaTimeMS;
    }
    Vector* follow = m_attachPosition;
    if (follow)
        *(Vector*)GetMatrix()->m[3] = PMR_LOAD_VEC(follow);
    if (!m_finished)
    {
        int sources[4];
        int n = ExtractSoundKey(m_soundManager, &m_script->m_keys, (SoundFrame*)&m_keyState, (Vector*)GetMatrix()->m[3],
                                g_fDeltaTimeMS * m_rate, sources);
        if (n > 0)
        {
            for (int i = 0; i < n; i++)
            {
                u32 j;
                for (j = 0; j < 4; j++)
                {
                    if (m_sources[j] == -1)
                    {
                        m_sources[j] = sources[i];
                        goto next;
                    }
                }
                m_soundManager->StopSoundSource(sources[i]);
            next:;
            }
        }
        else if (n == -2 && !m_isLinkOwner)
            m_finished = 1;
    }
    if (m_tracking == 1 || m_attachPosition)
    {
        int* v = m_sources;
        for (int k = 4; k != 0; k--, v++)
        {
            if (*v != -1)
            {
                if (!m_soundManager->IsSoundSourceLooping(*v) && !m_soundManager->IsSoundSourceActive(*v))
                {
                    m_soundManager->StopSoundSource(*v);
                    *v = -1;
                }
                else
                {
                    m_soundManager->SetSoundSource(*v, AUDIOPARAM_POSITION, GetMatrix()->m[3]);
                    playing = true;
                }
            }
        }
    }
    else
    {
        int* v = m_sources;
        for (int k = 4; k != 0; k--, v++)
        {
            if (*v != -1)
            {
                if (!m_soundManager->IsSoundSourceLooping(*v) && !m_soundManager->IsSoundSourceActive(*v))
                {
                    m_soundManager->StopSoundSource(*v);
                    *v = -1;
                }
                else
                    playing = true;
            }
        }
    }
    if (!playing && m_finished && ThingFlag(this, 20) && !m_isLinkOwner)
        Release();
}

#if defined(_WIN64)
void Thing_SoundSequence::InvalidateRange(long long a, long long b)
#else
// FUNCTION: PMR 0x0048DB00 // PSP: Thing_SoundSequence::InvalidateRange(long, long)
void Thing_SoundSequence::InvalidateRange(long a, long b)
#endif
{
#if defined(__LP64__) || defined(_WIN64)
    if (DataPack_RangeHas64(a, b, m_script))
#else
    if ((long)m_script >= a && (long)m_script < b)
#endif
    {
        for (int i = 0; i < 4; i++)
        {
            if (m_sources[i] >= 0)
                m_soundManager->StopSoundSource(m_sources[i]);
            m_sources[i] = -1;
        }
        Release();
    }
}

// FUNCTION: PMR 0x0048DB50 // PSP: Thing_SoundSequence::Init_Internal(void*)
char Thing_SoundSequence::Init_Internal(void* data)
{
    void* sound = m_pThingManager->m_pProcessManager;
    ThingTypeData* type = m_pThingManager->GetThingTypeData(0x129960A8);
    if (type && sound && (m_soundManager = (SoundManager*)m_pThingManager->m_pSoundManager) != 0)
    {
        SoundSequence_InitData* init = (SoundSequence_InitData*)data;
        GetMatrix()->Identity();
        SetTranslation(GetMatrix(), PMR_LOAD_VEC(init->m_position));
        if (init->m_attached)
            m_attachPosition = init->m_position;
        else
            m_attachPosition = 0;
        m_script = init->m_script;
        m_linked = 0;
        m_isLinkOwner = false;
        m_isLinked = false;
        m_finished = false;
        m_tracking = false;
        u8 maxInstances = m_script->m_maxInstances;
        if (maxInstances)
        {
            short count = 0;
            for (u32 i = 0; i < type->m_thingCount; i++)
            {
                Thing_SoundSequence* t = (Thing_SoundSequence*)(type->m_pThings + i * type->m_thingSize);
                if (!t->m_released && !t->m_flag1 && t != this && t->m_script == m_script)
                    count++;
            }
            if (count >= maxInstances)
                m_delay = -1;
            else
                m_delay = RandomAdd_s32(m_script->m_delay, m_script->m_delayRandom);
        }
        else
            m_delay = RandomAdd_s32(m_script->m_delay, m_script->m_delayRandom);
        if (m_script->m_delay == 0)
            m_thingFlags |= 0x100000;
        m_rate = 1.0f;
        if (m_script->m_delay && m_script->m_delayRandom)
            m_rate = 1.0f / ((float)m_delay / (float)m_script->m_delay);
        m_thingFlags |= 0xB028;
        m_148 = 1;
        if (((SoundSequence_InitData*)data)->m_tracking)
            m_tracking = true;
        for (u32 j = 0; j < 4; j++)
            m_sources[j] = -1;
        m_paused = m_pThingManager->m_paused != 0;
        return true;
    }
    m_script = 0;
    return false;
}

// FUNCTION: PMR 0x0048DD30 // PSP: Thing_SoundSequence::Release_Internal()
void Thing_SoundSequence::Release_Internal()
{
    if (m_script)
    {
        if (m_isLinkOwner && m_linked)
        {
            m_linked->m_isLinked = false;
            m_linked = 0;
        }
        for (u32 i = 0; i < 4; i++)
        {
            if (m_sources[i] >= 0 && m_soundManager->IsSoundSourceLooping(m_sources[i]))
                m_soundManager->StopSoundSource(m_sources[i]);
            m_sources[i] = -1;
        }
    }
}

// FUNCTION: PMR 0x0048DDB0 // PSP: Thing_SoundSequence::SlaveMove_Internal(Matrix*, Vector*, PosDataCache*)
void Thing_SoundSequence::SlaveMove_Internal(Matrix* m, Vector* v, PosDataCache* c)
{
    SlaveMove_TransformQuaternionOnly(m, v, c);
}

// FUNCTION: PMR 0x0048DDC0 // PSP: Thing_SoundSequence::SlaveTransform(const Matrix*)
void Thing_SoundSequence::SlaveTransform(const Matrix* m)
{
    SlaveTransformQuaternionOnly(m);
}

#include "pmr/ViewSize.h"
#if !defined(_MSC_VER)
static_assert(sizeof(Thing_SoundSequence) == PMR_SIZEOF_Thing_SoundSequence, "Thing_SoundSequence differs from pmr/ViewSize.h");
#endif
