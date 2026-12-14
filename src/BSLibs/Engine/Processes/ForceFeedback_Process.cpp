#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/Memory.h"
#include "pmr/Process_Base.h"
#include "pmr/TimeHandler.h"
#include <math.h>
#include "pmr/Singleton.h"
#line 9 "C:\\Projects_PMR\\BSLibs\\Engine\\Processes\\ForceFeedback_Process.cpp"

class ProcessManager;

class ForceFeedbackBase : public Process_Base
{
public:
    ForceFeedbackBase(u32 id, const char* name) : Process_Base(id, name) { ((ForceFeedbackBase*&)Singleton<ForceFeedback_Process>::pSingleton) = this; }
};

void* operator new(size_t size, const char* file, int line);
#include "pmr/Matrix.h"
#include "pmr/Plane.h"

// Script data (the blast definitions): an effect (device effect type + its parameter block), a blast's effect keys
// and their F32 track form (FFEffectIntensity / FFEffectPeriod).
struct Script_FFEffect { u8 m_type; u8 pad[3]; const u8* m_data; u16 m_duration; };
struct Script_Blast_FFEffect { const Script_FFEffect* m_input; u8 m_a; u8 m_b; u8 pad[2]; float m_time; };
struct Script_Blast_FFEffect_ARRAY { u32 m_count; Script_Blast_FFEffect* m_keys; };
struct Script_Blast { u8 pad[PMR_VIEW_SIZE(0x18, 0x30)]; u32 m_18; Script_Blast_FFEffect_ARRAY* m_keys; u8 m_curve[PMR_VIEW_SIZE(8, 0x10)]; };
#if !defined(_MSC_VER) && defined(__LP64__)
static_assert(__builtin_offsetof(Script_Blast, m_keys) == 0x38 && __builtin_offsetof(Script_Blast, m_curve) == 0x40, "Script_Blast natively");
#endif
struct Script_F32Key { float m_value; u8 m_a; u8 m_b; u8 pad[2]; float m_time; };
struct Script_F32Key_ARRAY { u32 m_count; Script_F32Key* m_keys; };
struct F32Frame { u8 pad[8]; float m_pos; u16 m_key0; u16 m_key1; };
void ExtractF32Key(Script_F32Key_ARRAY* keys, F32Frame* frame, float dt);

class ForceFeedback_Process : public ForceFeedbackBase
{
public:
    struct FFSlot { int m_0; int m_4; u32 m_8; };   // device effect id, blast index, key index
    struct FFDevice
    {
        Matrix m_matrix;
        int m_effect;
        int m_device;
        FFSlot m_slots[15];
        int m_extra[15];
        u8 pad138[0x140 - 0x138];
    };
    struct Blast
    {
        Script_Blast* m_source;
        float m_near;
        float m_far;
        u8 padc[0x1C - 0xC];
        u8 m_1c;
        u8 pad1d[3];
        float m_strength;
        u8 pad24[0x30 - 0x24];
        u8 m_30;
        u8 pad31[0x40 - 0x31];
        float m_40;
        u8 pad44[0x50 - 0x44];
        u8 m_50;
        u8 pad51[0x60 - 0x51];
        Vector m_pos;
        int m_70;
        u8 pad74[0x80 - 0x74];
    };

    ForceFeedback_Process();
    virtual ~ForceFeedback_Process();
    virtual void ProcessAdded(ProcessManager* mgr, Process_Base* p);
    virtual void Heartbeat(ProcessManager* mgr);
    virtual bool Shutdown(ProcessManager* mgr);
    virtual bool Startup(ProcessManager* mgr);
    virtual void ProcessRemoved(ProcessManager* mgr, Process_Base* p);
    void Destroy();
    bool Create(u32 count);
    bool AddFFDevice(int set);
    bool RemoveFFDevice(u32 set, u32 time);
    void SetFFDeviceMatrix(u32 set, const Matrix* m);
    void Play(Script_Blast* blast, const Vector* pos);
    void Play(const Script_FFEffect* in, int set, __w64 unsigned int pos);
    static u32 FFEffectIntensity(const Script_Blast_FFEffect_ARRAY* keys, F32Frame* frame);
    static void FFEffectPeriod(const Script_Blast_FFEffect_ARRAY* keys, F32Frame* frame);
    static int GetEffectSubType(const Script_FFEffect* in);
    int CreateEffect(int set, const Script_FFEffect* in) const;
    __declspec(noinline) static u16 CalcConstantDirection(FFDevice& dev, struct Script_FFConstantEffect* d, const Vector* target);
    __declspec(noinline) static void StartEffect(FFDevice* c, int id, const Script_FFEffect* in, __w64 unsigned int pos);
    void StartEffect(FFDevice* c, int id, const Script_FFEffect* in, float strength, Blast* eff) const;
    void SwitchEffect(FFDevice* c, int slot, int input, const Script_Blast_FFEffect* keys);
    void DestroyAll(FFDevice* c, int effect);
    void ApplyIntensity(FFDevice* c, int effect, int input);

    Blast* m_effects;
    u32 m_effectCount;
    u8 m_enabled;
    u8 pad25[0x30 - 0x25];
    FFDevice m_channels[4];
};

namespace IO { class InputManager
{
public:
    int FFCreateEffect(int owner, int channel);
    int FFDestroyEffect(int owner, int id);
    bool FFIsPlaying(int owner, int id);
    void FFStartConstant(int owner, int id, u16 duration, int a, u16 strength, u16 dir, int b, int c, int d, int e);
#if defined(_MSC_VER)
    void FFStartPeriodic(int owner, int id, u16 duration, int a, u16 strength, int b, u16 level, int c, int d, int e, int f, int g, int h);
#else
    bool FFStartPeriodic(int item, u32 effect, u16 time, u16 delay, u16 magnitude, s16 angle, u16 period,
                         u16 phase, s16 offset, u16 attackTime, u16 fadeTime, u16 attack, u16 fade);
#endif
    void FFStartCondition(int owner, int id, u16 duration, int a, int b, int c, u16 period0, u16 period1, u16 mag0, u16 mag1);
}; }

// FUNCTION: PMR 0x004657A0 // PSP: ForceFeedback_Process::Destroy()
void ForceFeedback_Process::Destroy()
{
    if (m_effects) {
        operator delete[](m_effects);
        m_effects = 0;
    }
}

// FUNCTION: PMR 0x004657C0 // PSP: ForceFeedback_Process::ProcessAdded(ProcessManager*, Process_Base*)
void ForceFeedback_Process::ProcessAdded(ProcessManager* mgr, Process_Base* p)
{
    if (p == this)
        m_active = 1;
}

// FUNCTION: PMR 0x004657D0 // PSP: ForceFeedback_Process::AddFFDevice(IO::InputSetID)
bool ForceFeedback_Process::AddFFDevice(int set)
{
    for (u32 i = 0; i < 4; i++) {
        if (m_channels[i].m_effect == -2) {
            for (int j = 0; j < 15; j++) {
                m_channels[i].m_slots[j].m_4 = -1;
                m_channels[i].m_slots[j].m_0 = -1;
                m_channels[i].m_extra[j] = -1;
            }
            m_channels[i].m_effect = set;
            return true;
        }
        if (m_channels[i].m_effect == set)
            break;
    }
    return false;
}

// FUNCTION: PMR 0x00465850 // PSP: ForceFeedback_Process::RemoveFFDevice(IO::InputSetID, unsigned int)
bool ForceFeedback_Process::RemoveFFDevice(u32 set, u32 time)
{
    for (u32 i = 0; i < 4; i++) {
        if ((u32)m_channels[i].m_effect == set) {
            m_channels[i].m_device = time;
            return true;
        }
    }
    return false;
}

struct F32KeyBuffer : Script_F32Key_ARRAY { Script_F32Key m_data[8]; };
// FUNCTION: PMR 0x00465890 // PSP: static ForceFeedback_Process::FFEffectIntensity(Script_Blast_FFEffect_ARRAY&, F32Frame&)
u32 ForceFeedback_Process::FFEffectIntensity(const Script_Blast_FFEffect_ARRAY* list, F32Frame* state)
{
    F32KeyBuffer c;
    c.m_count = list->m_count;
    if (c.m_count > 8)
        c.m_count = 8;
    c.m_keys = c.m_data;
    for (u32 i = 0; i < c.m_count; i++) {
        const Script_FFEffect* in = list->m_keys[i].m_input;
        switch (in->m_type) {
        case 1: c.m_keys[i].m_value = (float)((const u32*)in->m_data)[1] * 0.01f; break;
        case 2: c.m_keys[i].m_value = (float)((const int*)in->m_data)[0] * 0.01f; break;
        case 3: c.m_keys[i].m_value = (float)((const int*)in->m_data)[2] * 0.01f; break;
        }
        c.m_keys[i].m_a = list->m_keys[i].m_a;
        c.m_keys[i].m_b = list->m_keys[i].m_b;
        c.m_keys[i].m_time = list->m_keys[i].m_time;
    }
    ExtractF32Key(&c, state, g_fDeltaTimeMS );
    u32 k = state->m_key0;
    if (k < c.m_count && c.m_data[k].m_time - state->m_pos < state->m_pos - c.m_data[state->m_key1].m_time)

        return k;
    return state->m_key1;
}

// FUNCTION: PMR 0x004659D0 // PSP: static ForceFeedback_Process::FFEffectPeriod(Script_Blast_FFEffect_ARRAY&, F32Frame&)
void ForceFeedback_Process::FFEffectPeriod(const Script_Blast_FFEffect_ARRAY* list, F32Frame* state)
{
    F32KeyBuffer c;
    c.m_count = list->m_count;
    if (c.m_count > 8)
        c.m_count = 8;
    c.m_keys = c.m_data;
    float level = 0.0f;
    u32 i;
    for (i = 0; i < c.m_count; i++) {
        if (list->m_keys[i].m_input->m_type == 1) {
            level = (float)((const u32*)list->m_keys[i].m_input->m_data)[2];
            break;
        }
    }
    if (i == c.m_count)
        return;
    for (u32 j = 0; j < c.m_count; j++) {
        if (list->m_keys[j].m_input->m_type == 1) {
            c.m_keys[j].m_value = (float)((const u32*)list->m_keys[j].m_input->m_data)[2];
            level = c.m_keys[j].m_value;
        } else {
            c.m_keys[j].m_value = level;
        }
        c.m_keys[j].m_a = list->m_keys[j].m_a;
        c.m_keys[j].m_b = list->m_keys[j].m_b;
        c.m_keys[j].m_time = list->m_keys[j].m_time;
    }
    ExtractF32Key(&c, state, g_fDeltaTimeMS );
}

// FUNCTION: PMR 0x00465B10 // PSP: static ForceFeedback_Process::GetEffectSubType(const Script_FFEffect*)
int ForceFeedback_Process::GetEffectSubType(const Script_FFEffect* in)
{
    int r = -1;
    switch (in->m_type) {
    case 1:
        switch (*in->m_data) {
        case 1: return 1;
        case 2: return 2;
        case 3: return 3;
        case 4: return 4;
        case 5: r = 5; break;
        }
        break;
    case 2:
        return 0;
    case 3:
        switch (*in->m_data) {
        case 6: return 6;
        case 7: return 7;
        }
        break;
    }
    return r;
}

// FUNCTION: PMR 0x00465B90 // PSP: ForceFeedback_Process::ProcessRemoved(ProcessManager*, Process_Base*)
void ForceFeedback_Process::ProcessRemoved(ProcessManager* mgr, Process_Base* p)
{
    if (p == this && m_active == 1)
        m_active = 0;
}

// FUNCTION: PMR 0x00465BB0 // PSP: ForceFeedback_Process::Shutdown(ProcessManager*)
bool ForceFeedback_Process::Shutdown(ProcessManager* mgr)
{
    if (m_effects) {
        for (u32 i = 0; i < m_effectCount; i++)
            m_effects[i].m_source = 0;
    }
    return true;
}

// FUNCTION: PMR 0x00465C10 // STANDIN: emitted through a dead if (0) reference in Startup
static float Clamp_f32(float v, float lo, float hi)
{
    if (v >= hi)
        return hi;
    if (v <= lo)
        return lo;
    return v;
}

// FUNCTION: PMR 0x00465BE0 // PSP: ForceFeedback_Process::Startup(ProcessManager*)
bool ForceFeedback_Process::Startup(ProcessManager* mgr)
{
    if (0)
        Clamp_f32(0.0f, 0.0f, 0.0f);
    if (m_effects) {
        for (u32 i = 0; i < m_effectCount; i++)
            m_effects[i].m_source = 0;
    }
    return true;
}

// FUNCTION: PMR 0x00465C40 // PSP: ForceFeedback_Process::~ForceFeedback_Process()
ForceFeedback_Process::~ForceFeedback_Process()
{
    Destroy();
    ((ForceFeedbackBase*&)Singleton<ForceFeedback_Process>::pSingleton) = 0;
}

// FUNCTION: PMR 0x00465C80 // PSP: ForceFeedback_Process::SetFFDeviceMatrix(IO::InputSetID, const Matrix&)
void ForceFeedback_Process::SetFFDeviceMatrix(u32 set, const Matrix* m)
{
    for (u32 i = 0; i < 4; i++) {
        if ((u32)m_channels[i].m_effect == set) {
            m_channels[i].m_matrix = *m;
            return;
        }
    }
}

// FUNCTION: PMR 0x00465CC0 // PSP: ForceFeedback_Process::CreateEffect(IO::InputSetID, const Script_FFEffect*) const
int ForceFeedback_Process::CreateEffect(int set, const Script_FFEffect* in) const
{
    return Singleton<IO::InputManager>::pSingleton->FFCreateEffect(set, GetEffectSubType(in));
}

// FUNCTION: PMR 0x00465CE0 // PSP: ForceFeedback_Process::SwitchEffect(ForceFeedback_Process::FFDevice&, unsigned int, unsigned int, Script_Blast_FFEffect*)
void ForceFeedback_Process::SwitchEffect(FFDevice* c, int slot, int input, const Script_Blast_FFEffect* keys)
{
    const Script_FFEffect* in = keys[input].m_input;
    u32* cur = &c->m_slots[slot].m_8;
    if (GetEffectSubType(keys[*cur].m_input) != GetEffectSubType(in)) {
        Singleton<IO::InputManager>::pSingleton->FFDestroyEffect(c->m_effect, c->m_slots[slot].m_0);
        c->m_slots[slot].m_0 = Singleton<IO::InputManager>::pSingleton->FFCreateEffect(c->m_effect, GetEffectSubType(in));
        *cur = input;
    }
}

struct Script_FFConstantEffect { u8 pad[4]; u8 m_positional; u8 pad5[3]; u16 m_angle; };

// FUNCTION: PMR 0x00465D70 // PSP: static ForceFeedback_Process::CalcConstantDirection(ForceFeedback_Process::FFDevice&, Script_FFConstantEffect*, const Vector*)
u16 ForceFeedback_Process::CalcConstantDirection(FFDevice& dev, Script_FFConstantEffect* d, const Vector* target)
{

    if (!d->m_positional)
        return d->m_angle;
    const Matrix* l = &dev.m_matrix;
    Vector dir;
    Plane plane;
    dir.Sub(*(const Vector*)l->m[3], *target);
    plane(*(const Vector*)l->m[1], Vector_Base::m_zero);
    dir.Project(plane);
    dir.Normalize();
    return (u16)(180.0f - plane.Angle(*(const Vector*)l->m[2], dir));
}

struct FFPeriodic { u8 pad[4]; u32 m_period; };

// FUNCTION: PMR 0x00465DF0 // PSP: ForceFeedback_Process::StartEffect(ForceFeedback_Process::FFDevice&, unsigned int, Script_FFEffect*, float, const ForceFeedback_Process::Blast&) const
void ForceFeedback_Process::StartEffect(FFDevice* c, int id, const Script_FFEffect* in, float strength, Blast* eff) const
{
    u16 duration = in->m_duration;
    if (duration == 0)
        duration = 0xFFFF;
    switch (in->m_type) {
    case 1:
        Singleton<IO::InputManager>::pSingleton->FFStartPeriodic(c->m_effect, id, duration, 0, (u16)(strength * 65535.0f), 0, (u16)eff->m_40, 0, 0, 0, 0, 0, 0);
        break;
    case 2: {
        u16 dir = CalcConstantDirection(*c, (Script_FFConstantEffect*)in->m_data, &eff->m_pos);
        Singleton<IO::InputManager>::pSingleton->FFStartConstant(c->m_effect, id, duration, 0, (u16)(strength * 32767.0f), dir, 0, 0, 0, 0);
        break;
    }

    case 3: {
        u16 mag = (u16)(strength * 32767.0f);
        u16 period = (u16)((float)((const FFPeriodic*)in->m_data)->m_period * 655.35f);
        Singleton<IO::InputManager>::pSingleton->FFStartCondition(c->m_effect, id, duration, 0, 0, 0, period, period, mag, mag);
        break;
    }
    }
}

// Starts a device effect from its definition (strengths in percent).
struct FFConstantDef { u8 pad[4]; u32 m_percent; u16 m_level; };
struct FFDirectionalDef { int m_percent; };
struct FFPeriodicDef { u8 pad[4]; u32 m_period; int m_percent; };
// FUNCTION: PMR 0x00465F10 // PSP: static ForceFeedback_Process::StartEffect(ForceFeedback_Process::FFDevice&, unsigned int, const Script_FFEffect*, const Vector*)
void ForceFeedback_Process::StartEffect(FFDevice* c, int id, const Script_FFEffect* in, __w64 unsigned int pos)
{
    u16 duration = in->m_duration;
    if (duration == 0)
        duration = 0xFFFF;
    switch (in->m_type) {
    case 1: {
        const FFConstantDef* d = (const FFConstantDef*)in->m_data;
        float s = (float)d->m_percent * 0.01f;
        Singleton<IO::InputManager>::pSingleton->FFStartPeriodic(c->m_effect, id, duration, 0, (u16)(s * 65535.0f), 0, d->m_level, 0, 0, 0, 0, 0, 0);
        break;
    }
    case 2: {
        const FFDirectionalDef* d = (const FFDirectionalDef*)in->m_data;
        float s = (float)d->m_percent * 0.01f;
        u16 mag = (u16)(s * 32767.0f);
        u16 dir = CalcConstantDirection(*c, (Script_FFConstantEffect*)d, (const Vector*)pos);
        Singleton<IO::InputManager>::pSingleton->FFStartConstant(c->m_effect, id, duration, 0, mag, dir, 0, 0, 0, 0);
        break;
    }
    case 3: {
        const FFPeriodicDef* d = (const FFPeriodicDef*)in->m_data;
        float s = (float)d->m_percent * 0.01f;
        u16 mag = (u16)(s * 32767.0f);
        float p = (float)d->m_period * 0.01f;
        u16 period = (u16)(p * 65535.0f);
        Singleton<IO::InputManager>::pSingleton->FFStartCondition(c->m_effect, id, duration, 0, 0, 0, period, period, mag, mag);
        break;
    }
    }
}

// FUNCTION: PMR 0x00466050 // PSP: ForceFeedback_Process::DestroyAll(ForceFeedback_Process::FFDevice&, unsigned int)
void ForceFeedback_Process::DestroyAll(FFDevice* c, int effect)
{
    for (u32 i = 0; i < 15; i++) {
        FFSlot* b = &c->m_slots[i];
        if (b->m_4 == effect) {
            if (b->m_0 != -1 && Singleton<IO::InputManager>::pSingleton->FFDestroyEffect(c->m_effect, b->m_0))
                b->m_0 = -1;
            if (b->m_0 == -1)
                b->m_4 = -1;
        }
    }
}

// FUNCTION: PMR 0x004660B0 // PSP: ForceFeedback_Process::Play(const Script_FFEffect*, IO::InputSetID, const Vector*)
void ForceFeedback_Process::Play(const Script_FFEffect* in, int set, __w64 unsigned int pos)
{
    for (u32 i = 0; i < 4; i++) {
        if (m_channels[i].m_effect == set) {
            for (int j = 0; j < 15; j++) {
                if (m_channels[i].m_extra[j] == -1) {
                    int id = Singleton<IO::InputManager>::pSingleton->FFCreateEffect(set, GetEffectSubType(in));
                    m_channels[i].m_extra[j] = id;
                    if (id != -1)
                        StartEffect(&m_channels[i], id, in, pos);
                    return;
                }
            }
            return;
        }
    }
}

// FUNCTION: PMR 0x00466160 // PSP: ForceFeedback_Process::Play(Script_Blast*, const Vector&)
void ForceFeedback_Process::Play(Script_Blast* src, const Vector* pos)
{
    if (m_enabled) {
        for (u32 i = 0; i < m_effectCount; i++) {
            if (m_effects[i].m_source == 0) {
                m_effects[i].m_source = src;
                m_effects[i].m_1c = 1;
                m_effects[i].m_30 = 1;
                m_effects[i].m_50 = 1;
                m_effects[i].m_pos = *pos;
                m_effects[i].m_70 = src->m_18;
                return;
            }
        }
    }
}

// FUNCTION: PMR 0x004661E0 // PSP: ForceFeedback_Process::ForceFeedback_Process()
ForceFeedback_Process::ForceFeedback_Process() : ForceFeedbackBase(0x128AB8F3, "ForceFeedback")
{
    m_effects = 0;
    m_enabled = 1;
    for (int i = 0; i < 4; i++) {
        m_channels[i].m_effect = -2;
        m_channels[i].m_device = -1;
    }
}

// FUNCTION: PMR 0x00466240 // PSP: ForceFeedback_Process::Create(unsigned int)
bool ForceFeedback_Process::Create(u32 count)
{
    bool r = true;
    if (m_effects) {
        operator delete[](m_effects);
        m_effects = 0;
    }
    m_effects = (Blast*)operator new(count * sizeof(Blast), __FILE__, 74);
    if (!m_effects) {
        r = false;
    } else {
        m_effectCount = count;
        for (u32 i = 0; i < m_effectCount; i++)
            m_effects[i].m_source = 0;
    }
    return r;
}

// FUNCTION: PMR 0x004662C0 // PSP: ForceFeedback_Process::ApplyIntensity(ForceFeedback_Process::FFDevice&, unsigned int, unsigned int)
void ForceFeedback_Process::ApplyIntensity(FFDevice* c, int effect, int input)
{
    if (c->m_effect == -2)
        return;
    float d = (*(const Vector*)c->m_matrix.m[3]).DistanceSquared(m_effects[effect].m_pos);
    if (d > m_effects[effect].m_far * m_effects[effect].m_far) {
        DestroyAll(c, effect);
        return;
    }
    float s = 1.0f;
    if (m_effects[effect].m_far != m_effects[effect].m_near)
        s = (m_effects[effect].m_far - sqrtf(d)) / (m_effects[effect].m_far - m_effects[effect].m_near);
    s *= m_effects[effect].m_strength;
    if (s >= 1.0f)
        s = 1.0f;
    else if (s <= -1.0f)
        s = -1.0f;
    u32 free = 15;
    u32 i;
    for (i = 0; i < 15; i++) {
        if (c->m_slots[i].m_4 == effect) {
            if (c->m_slots[i].m_0 == -1)
                return;
            if (input != c->m_slots[i].m_8)
                SwitchEffect(c, i, input, m_effects[effect].m_source->m_keys->m_keys);
            if (c->m_slots[i].m_0 == -1)
                return;
            StartEffect(c, c->m_slots[i].m_0, m_effects[effect].m_source->m_keys->m_keys[input].m_input, s, &m_effects[effect]);
            return;
        }
        if (c->m_slots[i].m_4 == -1)
            free = i;
    }
    if (i == 15 && free != 15) {
        c->m_slots[free].m_4 = effect;
        c->m_slots[free].m_8 = input;
        int id = CreateEffect(c->m_effect, m_effects[effect].m_source->m_keys->m_keys[input].m_input);
        c->m_slots[free].m_0 = id;
        if (id != -1)
            StartEffect(c, id, m_effects[effect].m_source->m_keys->m_keys[input].m_input, s, &m_effects[effect]);
    }
}

extern "C" void ExtractPointKey(const void* keys, void* out, float dt);
// FUNCTION: PMR 0x004664D0 // PSP: ForceFeedback_Process::Heartbeat(ProcessManager*)
void ForceFeedback_Process::Heartbeat(ProcessManager* mgr)
{
    if (!m_active)
        return;
    int i;
    for (i = 0; i < 4; i++) {
        FFDevice* c = &m_channels[i];
        if (c->m_effect != -2 && c->m_device >= 0) {
            c->m_device -= g_iDeltaTimeMS;
            if (c->m_device < 0) {
                for (int j = 0; j < 15; j++) {
                    if (c->m_slots[j].m_0 != -1 && Singleton<IO::InputManager>::pSingleton->FFDestroyEffect(c->m_effect, c->m_slots[j].m_0)) {
                        c->m_slots[j].m_4 = -1;
                        c->m_slots[j].m_0 = -1;
                    }
                    if (c->m_extra[j] != -1 && Singleton<IO::InputManager>::pSingleton->FFDestroyEffect(c->m_effect, c->m_extra[j]))
                        c->m_extra[j] = -1;
                }
                c->m_effect = -2;
            }
        }
    }
    for (u32 e = 0; e < m_effectCount; e++) {
        if (m_effects[e].m_source) {
            ExtractPointKey(m_effects[e].m_source->m_curve, &m_effects[e].m_near, g_fDeltaTimeMS);
            if (m_effects[e].m_70 > 0) {
                m_effects[e].m_70 -= g_iDeltaTimeMS;
                if (m_effects[e].m_70 > 0) {
                    u32 k = FFEffectIntensity(m_effects[e].m_source->m_keys, (F32Frame*)&m_effects[e].m_strength);
                    FFEffectPeriod(m_effects[e].m_source->m_keys, (F32Frame*)&m_effects[e].m_40);
                    for (int c = 0; c < 4; c++)
                        ApplyIntensity(&m_channels[c], e, k);
                } else {
                    for (int c = 0; c < 4; c++)
                        DestroyAll(&m_channels[c], e);
                    m_effects[e].m_source = 0;
                }
            }
        }
    }
    for (i = 0; i < 4; i++) {
        if (m_channels[i].m_effect != -2) {
            for (int j = 0; j < 15; j++) {
                if (m_channels[i].m_extra[j] != -1 && !Singleton<IO::InputManager>::pSingleton->FFIsPlaying(m_channels[i].m_effect, m_channels[i].m_extra[j])
                    && Singleton<IO::InputManager>::pSingleton->FFDestroyEffect(m_channels[i].m_effect, m_channels[i].m_extra[j]))
                    m_channels[i].m_extra[j] = -1;
            }
        }
    }
}

// FUNCTION: PMR 0x00466700 sym=??_GForceFeedback_Process@@UAEPAXI@Z

#include "pmr/ViewSize.h"
PMR_VIEW_SIZE_CHECK(ForceFeedback_Process, PMR_SIZEOF_ForceFeedback_Process)
