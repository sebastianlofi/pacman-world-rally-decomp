#include "pmr/ViewSize.h"
#line 3 "C:\\Projects_PMR\\BSLibs\\Engine\\Processes\\ThingLights_Process.cpp"
#include "pmr/types.h"
#include "pmr/Color.h"
#include "pmr/Memory.h"
#include "pmr/Process_Base.h"
#include "pmr/Singleton.h"
#include "pmr/ThingManager_Process.h"
#include <string.h>

#define VSLOTS4(a) virtual void a##0(); virtual void a##1(); virtual void a##2(); virtual void a##3();
#define VSLOTS16(a) VSLOTS4(a##0) VSLOTS4(a##1) VSLOTS4(a##2) VSLOTS4(a##3)

class __declspec(align(16)) SpVec { public: void Set(const void* p); float x, y, z, w; };
class ProcessManager { public: Process_Base* GetProcess(u32 id); };

union TuColor { struct { u8 r, g, b, a; }; u32 v; TuColor() {} TuColor(u8 r_, u8 g_, u8 b_, u8 a_) { r = r_; g = g_; b = b_; a = a_; } };
struct TuRect { TuRect(float x, float y, float w, float h); float x, y, w, h; };
struct __declspec(align(16)) TuCmd
{
    TuCmd(const void* src);
    u8 m_type;
    u8 m_1[3];
    u32 m_flags;
    TuColor m_color;
    u32 m_c;
    TuRect m_rect;
    float m_uv[4];
    u32 m_tex;
    u32 m_34[3];
};
namespace Gfx { class GFX_Base
{
public:
    void AddAmbientLight(TuColor c);
    void AddDirectionalLight(TuColor c, const TuRect& r);
#if defined(_MSC_VER)
    void AddSpotLight(TuColor c, const void* uv, u32 tex, const TuRect& r, u32 flags);
#else
    void AddSpotLight(TuColor c, const void* uv, float range, const TuRect& r, float angle);
#endif
    void NewLightState();
}; }
struct TuOverrideItem { u8 m_data[0x40]; };
struct TuOverride { u32 m_count; TuOverrideItem* m_items; u8 pad8[PMR_VIEW_SIZE(0x2C, 0x40)]; TuColor* m_color; TuColor* m_fill; u8 pad3c[PMR_VIEW_SIZE(4, 8)]; TuRect* m_rect; };   // WorldGameHeader (m_30[1], [2], [4])
class World_Process
{
public:
    u32 GetTilesOfType(u32 key, void* first, u32 size, u32* stride);
    u8 pad[PMR_VIEW_SIZE(0x2C, 0x40)];
    TuOverride** m_override;
};
struct TuFrame { u8 pad[0x20]; SpVec m_dir; float m_pos[4]; };
class Thing_Base
{
public:
    virtual void F0(); virtual void F1(); virtual TuFrame* GetFrame();
    virtual void a00(); virtual void a01(); virtual void a02(); virtual void a03(); virtual void a10(); virtual void a11();
#if !defined(_MSC_VER)
    virtual ~Thing_Base();
#endif
    virtual void a12(); virtual void a13(); virtual void a20(); virtual void a21(); virtual void a22(); virtual void a23(); virtual void a30(); virtual void a31(); virtual void a32(); virtual void a33(); VSLOTS4(b) virtual void b4(); virtual void b5(); virtual u32 GetLightPeriod();
    u8 pad4[PMR_VIEW_SIZE(0x14, 0x28)]; ThingManager_Process* m_world; u8 pad1c[PMR_VIEW_SIZE(0xCC - 0x1C, 0xD4)]; u32 m_lightSlot;
};
struct LightDef { u8 pad[0x10]; u8 m_r, m_g, m_b; u8 pad13; u32 m_seq; u8 m_kind; u8 m_negative; };
struct TuVolume { u8 pad[PMR_VOLUME_SHAPE]; int m_fade; u8 pad24[PMR_VOLUME_NEAR - PMR_VOLUME_SHAPE - 4]; float m_near; float m_far;
                  u8 pad48[PMR_VOLUME_PARAMS - PMR_VOLUME_NEAR - 8]; LightDef* m_def; };
class Volumes_Process : public Process_Base
{
public:
    int GetVolumeCellIndex(const void* pos);
    u32 GetNumVolumesOfTypeByCell(int kind, int group);
    TuVolume* GetVolumeTypeByIndexByCell(int kind, u32 i, int group);
    bool IsPointWithinVolume(const void* pos, TuVolume* v, float* dist);
};
class Lights_Process : public Process_Base { public: void Submit(const void* pos); };
struct ThingLightEntry
{
    u32 m_steps;
    u32 m_step;
    Thing_Base* m_thing;
    TuColor m_ambient;
    TuColor m_ambientTarget;
    TuColor m_ambientDelta;
    TuColor m_diffuse;
    TuColor m_diffuseTarget;
    TuColor m_diffuseDelta;
    u8 m_dirty;
    u8 pad25[3];
    ThingLightEntry& operator=(const ThingLightEntry& o);
};
extern "C" float DotProduct(const LightDef* l, const SpVec* d);

#if defined(_MSC_VER)
struct LightObject { u8 pad[0x24]; int m_type; u8 pad28[0x24]; LightDef* m_def; };
#else
struct LightObject { u32 m_id; u16 m_tileType; u16 m_6; void* m_thing; u32 m_c, m_10, m_14, m_18; void* m_radarBlip;
                     s32 m_shape; int m_type; u32 m_28[2]; float m_center[4]; float m_near, m_range; void* m_box; LightDef* m_def; };
#endif
struct LightSequence { u8 m_data[0x30]; };
class VertexColorSequence_Process : public Process_Base
{
public:
    u8 pad1c[4];
    void* m_20;
    void* m_24;
    LightSequence* m_28;
    u32 GetLightIndex(const LightSequence* s);
    void GetLightColor(u32 seq, TuColor* out);
};
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || __builtin_offsetof(VertexColorSequence_Process, m_28) == 0x38,
              "VertexColorSequence_Process::m_28 natively (VertexColorSequence_Process.cpp)");
#endif

class ThingLights_Process : public Process_Base
{
public:
    ThingLights_Process();
    virtual ~ThingLights_Process();
    virtual void ProcessAdded(ProcessManager* mgr, Process_Base* p);
    virtual bool Shutdown(ProcessManager* mgr);
    virtual bool Startup(ProcessManager* mgr);
    virtual void ProcessRemoved(ProcessManager* mgr, Process_Base* p);
    void Destroy();
    bool Create(u32 lightCount, u32 thingCount);
    bool AddThing(Thing_Base* t, u32 period);
    bool RemoveThing(Thing_Base* t);
    void LightThing(Thing_Base* t);
    LightDef* Light(u32 i) { return m_lights[i]; }
    u8 m_r, m_g, m_b;
    u8 pad1f;
    Lights_Process* m_pLights;
    Volumes_Process* m_volumes;
    Process_Base* m_28;
    VertexColorSequence_Process* m_vcs;
    LightDef** m_lights;
    ThingLightEntry* m_entries;
    LightObject* m_objects;
    u32 m_objectCount;
    int m_capacity;
    u32 m_count;
    int m_48;
    u32 m_lightCount;
    u32 m_phase;
    u8 m_hasLights;
};

// FUNCTION: PMR 0x0045F380 // PSP: ThingLights_Process::ThingLights_Process()
ThingLights_Process::ThingLights_Process() : Process_Base(0x128BA4B0, "Thing Lights")
{
    m_lights = 0;
    m_entries = 0;
}

// FUNCTION: PMR 0x0045F3B0 // PSP: ThingLights_Process::Destroy()
void ThingLights_Process::Destroy()
{
    if (m_lights) {
        sbi::Memory::Deallocate(m_lights);
        m_lights = 0;
    }
    if (m_entries) {
        sbi::Memory::Deallocate(m_entries);
        m_entries = 0;
    }
}

// FUNCTION: PMR 0x0045F3F0 // PSP: ThingLights_Process::ProcessAdded(ProcessManager*, Process_Base*)
void ThingLights_Process::ProcessAdded(ProcessManager* mgr, Process_Base* p)
{
    if (p == this) {
        m_vcs = (VertexColorSequence_Process*)mgr->GetProcess(0x128B7D7A);
        m_28 = mgr->GetProcess(0x128ABB0F);
        m_volumes = (Volumes_Process*)mgr->GetProcess(0x128B7E56);
        m_pLights = (Lights_Process*)mgr->GetProcess(0x128AB8F9);
    } else {
        switch (p->m_id) {
        case 0x128B7D7A:
            m_vcs = (VertexColorSequence_Process*)p;
            break;
        case 0x128AB8F9:
            m_pLights = (Lights_Process*)p;
            break;
        case 0x128ABB0F:
            m_28 = p;
            break;
        case 0x128B7E56:
            m_volumes = (Volumes_Process*)p;
            break;
        }
    }
    if (!m_active && m_vcs && m_28 && m_volumes && m_pLights) {
        World_Process* scene = (World_Process*)mgr->GetProcess(0x128C8D77);
        if (scene) {
            u32 r = 0;
            u32 g = 0;
            u32 b = 0;
            m_objectCount = scene->GetTilesOfType(8, &m_objects, 0x50, 0);
            m_lightCount = 0;
            m_count = 0;
            m_hasLights = 0;
            m_phase = 0;
            memset(m_entries, 0, m_capacity * sizeof(ThingLightEntry));
            for (u32 i = 0; i < (u32)m_capacity; i++)
                m_entries[i].m_thing = 0;
            for (u32 j = 0; j < m_objectCount; j++) {
                if (m_objects[j].m_type == 6) {
                    LightDef* d = m_objects[j].m_def;
                    m_hasLights = 1;
                    if (d->m_kind == 1) {
                        m_lights[m_lightCount] = d;
                        m_lightCount++;
                    } else if (d->m_kind == 2) {
                        r += d->m_r;
                        g += d->m_g;
                        b += d->m_b;
                    } else if (d->m_kind == 3) {
                        LightSequence* sq = &m_vcs->m_28[d->m_seq];
                        d->m_seq = m_vcs->GetLightIndex(sq);
                    }
                }
            }
            if (r > 255)
                m_r = 255;
            else
                m_r = (u8)r;
            if (g > 255)
                m_g = 255;
            else
                m_g = (u8)g;
            if (b > 255)
                m_b = 255;
            else
                m_b = (u8)b;
            m_active = 1;
        }
    }
}

// FUNCTION: PMR 0x0045F600 // PSP: ThingLights_Process::ProcessRemoved(ProcessManager*, Process_Base*)
void ThingLights_Process::ProcessRemoved(ProcessManager* mgr, Process_Base* p)
{
    if (p == this) {
        m_active = 0;
    } else {
        switch (p->m_id) {
        case 0x128B7D7A:
            m_vcs = 0;
            m_active = 0;
            break;
        case 0x128AB8F9:
            m_pLights = 0;
            m_active = 0;
            break;
        case 0x128ABB0F:
            m_28 = 0;
            m_active = 0;
            break;
        case 0x128B7E56:
            m_volumes = 0;
            m_active = 0;
            break;
        case 0x128C8D77:
            m_objects = 0;
            m_objectCount = 0;
            m_active = 0;
            break;
        }
    }
}

// FUNCTION: PMR 0x0045F680 // PSP: ThingLights_Process::AddThing(Thing_Base*, unsigned int)
bool ThingLights_Process::AddThing(Thing_Base* t, u32 period)
{
    if (m_count >= (u32)m_capacity) {
        t->m_lightSlot = -1;
        return false;
    }
    if ((u32)t->m_lightSlot < m_count && m_entries[t->m_lightSlot].m_thing == t) {
        m_entries[t->m_lightSlot].m_dirty = 1;
        return true;
    }
    m_entries[m_count].m_thing = t;
    m_entries[m_count].m_steps = period;
    m_entries[m_count].m_step = m_phase % period;
    m_entries[m_count].m_dirty = 1;
    t->m_lightSlot = m_count;
    m_count++;
    m_phase += 5;
    if (m_phase == (u32)-1)
        m_phase = 0;
    return true;
}

// FUNCTION: PMR 0x0045F730 // PSP: ThingLights_Process::Shutdown(ProcessManager*)
bool ThingLights_Process::Shutdown(ProcessManager* mgr)
{
    return true;
}

// FUNCTION: PMR 0x0045F740 // PSP: ThingLights_Process::Startup(ProcessManager*)
bool ThingLights_Process::Startup(ProcessManager* mgr)
{
    return true;
}

// FUNCTION: PMR 0x0045F750 // PSP: ThingLights_Process::~ThingLights_Process()
ThingLights_Process::~ThingLights_Process()
{
    Destroy();
}

// FUNCTION: PMR 0x0045F7C0 // PSP: ThingLights_Process::Create(unsigned int, unsigned int)
bool ThingLights_Process::Create(u32 lightCount, u32 thingCount)
{
    Destroy();
    m_lights = (LightDef**)sbi::Memory::Allocate(lightCount * sizeof(LightDef*), __FILE__, 0x61, 0x20);
    m_entries = (ThingLightEntry*)sbi::Memory::Allocate(thingCount * sizeof(ThingLightEntry), __FILE__, 0x62, 0x20);
    bool ok = m_lights && m_entries;
    if (ok) {
        m_capacity = thingCount;
        m_48 = lightCount;
        m_objects = 0;
        m_objectCount = 0;
    }
    return ok;
}

// FUNCTION: PMR 0x0045F860 // PSP: ThingLights_Process::RemoveThing(Thing_Base*)
bool ThingLights_Process::RemoveThing(Thing_Base* t)
{
    bool r = false;
    if (m_active) {
        u32 n = m_count;
        if ((u32)t->m_lightSlot <= n && m_entries[t->m_lightSlot].m_thing == t) {
            m_count = n - 1;
            m_entries[t->m_lightSlot] = m_entries[m_count];
            Thing_Base* moved = m_entries[t->m_lightSlot].m_thing;
            if (moved)
                moved->m_lightSlot = t->m_lightSlot;
            r = true;
        }
        t->m_lightSlot = -1;
    }
    return r;
}

// FUNCTION: PMR 0x0045F8E0 // PSP: ThingLights_Process::LightThing(Thing_Base*)
void ThingLights_Process::LightThing(Thing_Base* t)
{
    TuOverride** ov = t->m_world->m_pWorld->m_override;
    ThingLightEntry* e = 0;
    bool added = false;
    if (m_hasLights && m_volumes) {
        TuColor c = (TuColor&)Color::black;
        u32 slot = t->m_lightSlot;
        if (slot < m_count && m_entries[slot].m_thing == t) {
            e = &m_entries[slot];
        } else if (AddThing(t, t->GetLightPeriod())) {
            e = &m_entries[t->m_lightSlot];
            added = true;
        }
        float r = m_r;
        float g = m_g;
        float b = m_b;
        if (e) {
        if (!added && !e->m_dirty) {
            if (e->m_step != e->m_steps) {
                e->m_step++;
                goto step;
            }
        }
        {
            u32 i;
            int group = m_volumes->GetVolumeCellIndex(t->GetFrame()->m_pos);
            u32 count = m_volumes->GetNumVolumesOfTypeByCell(6, group);
            e->m_dirty = 0;
            if (e->m_step == e->m_steps)
                e->m_step = 0;
            for (i = 0; i < count; i++) {
                TuVolume* v = m_volumes->GetVolumeTypeByIndexByCell(6, i, group);
                float dist;
                if (m_volumes->IsPointWithinVolume(t->GetFrame()->m_pos, v, &dist)) {
                    LightDef* d = v->m_def;
                    if (v->m_fade && !(dist < v->m_near)) {
                        float f = 1.0f - (dist - v->m_near) / (v->m_far - v->m_near);
                        if (d->m_kind == 3) {
                            TuColor s;
                            m_vcs->GetLightColor(d->m_seq, &s);
                            r += s.r * f;
                            g += s.g * f;
                            b += s.b * f;
                        } else if (d->m_negative) {
                            r -= d->m_r * f;
                            g -= d->m_g * f;
                            b -= d->m_b * f;
                        } else {
                            r += d->m_r * f;
                            g += d->m_g * f;
                            b += d->m_b * f;
                        }
                    } else {
                        if (d->m_kind == 3) {
                            TuColor s;
                            m_vcs->GetLightColor(d->m_seq, &s);
                            r += s.r;
                            g += s.g;
                            b += s.b;
                        } else if (d->m_negative) {
                            r -= d->m_r;
                            g -= d->m_g;
                            b -= d->m_b;
                        } else {
                            r += d->m_r;
                            g += d->m_g;
                            b += d->m_b;
                        }
                    }
                }
            }
            u32 n = e->m_steps;
            if (n != (u32)-1 && n != 1) {
                TuColor* o = &e->m_ambientTarget;
                if (r < 0.0f) o->r = 0; else if (r > 255.0f) o->r = 0xFF; else o->r = (u8)r;
                if (g < 0.0f) o->g = 0; else if (g > 255.0f) o->g = 0xFF; else o->g = (u8)g;
                if (b < 0.0f) o->b = 0; else if (b > 255.0f) o->b = 0xFF; else o->b = (u8)b;
                e->m_ambientDelta.r = (u8)(e->m_ambient.r > e->m_ambientTarget.r ? (e->m_ambient.r - e->m_ambientTarget.r) / n : (e->m_ambientTarget.r - e->m_ambient.r) / n);
                e->m_ambientDelta.g = (u8)(e->m_ambient.g > e->m_ambientTarget.g ? (e->m_ambient.g - e->m_ambientTarget.g) / n : (e->m_ambientTarget.g - e->m_ambient.g) / n);
                e->m_ambientDelta.b = (u8)(e->m_ambient.b > e->m_ambientTarget.b ? (e->m_ambient.b - e->m_ambientTarget.b) / n : (e->m_ambientTarget.b - e->m_ambient.b) / n);
            } else {
                if (r < 0.0f) e->m_ambient.r = 0; else if (r > 255.0f) e->m_ambient.r = 0xFF; else e->m_ambient.r = (u8)r;
                if (g < 0.0f) e->m_ambient.g = 0; else if (g > 255.0f) e->m_ambient.g = 0xFF; else e->m_ambient.g = (u8)g;
                if (b < 0.0f) e->m_ambient.b = 0; else if (b > 255.0f) e->m_ambient.b = 0xFF; else e->m_ambient.b = (u8)b;
            }
            r = 100.0f;
            b = 100.0f;
            g = 100.0f;
            for (u32 j = 0; j < m_lightCount; j++) {
                SpVec dir;
                dir.Set(&t->GetFrame()->m_dir);
                float f = DotProduct(Light(j), &dir);
                if (!(f <= 0.0f)) {
                    r += Light(j)->m_r * f;
                    g += Light(j)->m_g * f;
                    b += Light(j)->m_b * f;
                }
            }
            if (e->m_steps != (u32)-1 && e->m_steps != 1) {
                if (r < 0.0f) e->m_diffuseTarget.r = 0; else if (r > 255.0f) e->m_diffuseTarget.r = 0xFF; else e->m_diffuseTarget.r = (u8)r;
                if (g < 0.0f) e->m_diffuseTarget.g = 0; else if (g > 255.0f) e->m_diffuseTarget.g = 0xFF; else e->m_diffuseTarget.g = (u8)g;
                if (b < 0.0f) e->m_diffuseTarget.b = 0; else if (b > 255.0f) e->m_diffuseTarget.b = 0xFF; else e->m_diffuseTarget.b = (u8)b;
                e->m_diffuseDelta.r = (u8)(e->m_diffuse.r > e->m_diffuseTarget.r ? (e->m_diffuse.r - e->m_diffuseTarget.r) / e->m_steps : (e->m_diffuseTarget.r - e->m_diffuse.r) / e->m_steps);
                e->m_diffuseDelta.g = (u8)(e->m_diffuse.g > e->m_diffuseTarget.g ? (e->m_diffuse.g - e->m_diffuseTarget.g) / e->m_steps : (e->m_diffuseTarget.g - e->m_diffuse.g) / e->m_steps);
                e->m_diffuseDelta.b = (u8)(e->m_diffuse.b > e->m_diffuseTarget.b ? (e->m_diffuse.b - e->m_diffuseTarget.b) / e->m_steps : (e->m_diffuseTarget.b - e->m_diffuse.b) / e->m_steps);
            } else {
                if (r < 0.0f) e->m_diffuse.r = 0; else if (r > 255.0f) e->m_diffuse.r = 0xFF; else e->m_diffuse.r = (u8)r;
                if (g < 0.0f) e->m_diffuse.g = 0; else if (g > 255.0f) e->m_diffuse.g = 0xFF; else e->m_diffuse.g = (u8)g;
                if (b < 0.0f) e->m_diffuse.b = 0; else if (b > 255.0f) e->m_diffuse.b = 0xFF; else e->m_diffuse.b = (u8)b;
            }
        }
    step:
        if (e->m_steps != (u32)-1 && e->m_steps != 1) {
            if (e->m_ambient.v != e->m_ambientTarget.v) {
                TuColor* a = &e->m_ambient;
                if (e->m_step == e->m_steps) {
                    a->v = e->m_ambientTarget.v;
                } else {
                    if (a->r < e->m_ambientTarget.r) a->r += e->m_ambientDelta.r; else a->r -= e->m_ambientDelta.r;
                    if (a->g < e->m_ambientTarget.g) a->g += e->m_ambientDelta.g; else a->g -= e->m_ambientDelta.g;
                    if (a->b < e->m_ambientTarget.b) a->b += e->m_ambientDelta.b; else a->b -= e->m_ambientDelta.b;
                }
            }
            if (e->m_diffuse.v != e->m_diffuseTarget.v) {
                if (e->m_step == e->m_steps) {
                    e->m_diffuse.v = e->m_diffuseTarget.v;
                } else {
                    if (e->m_diffuse.r < e->m_diffuseTarget.r) e->m_diffuse.r += e->m_diffuseDelta.r; else e->m_diffuse.r -= e->m_diffuseDelta.r;
                    if (e->m_diffuse.g < e->m_diffuseTarget.g) e->m_diffuse.g += e->m_diffuseDelta.g; else e->m_diffuse.g -= e->m_diffuseDelta.g;
                    if (e->m_diffuse.b < e->m_diffuseTarget.b) e->m_diffuse.b += e->m_diffuseDelta.b; else e->m_diffuse.b -= e->m_diffuseDelta.b;
                }
            }
        }
        Singleton<Gfx::GFX_Base>::pSingleton->NewLightState();
        Singleton<Gfx::GFX_Base>::pSingleton->AddAmbientLight(e->m_diffuse);
        m_pLights->Submit(t->GetFrame()->m_pos);
        } else {
            c.r = (u8)(r >= 255.0f ? 255.0f : (r <= 0.0f ? 0.0f : r));
            c.g = (u8)(g >= 255.0f ? 255.0f : (g <= 0.0f ? 0.0f : g));
            c.b = (u8)(b >= 255.0f ? 255.0f : (b <= 0.0f ? 0.0f : b));
            Singleton<Gfx::GFX_Base>::pSingleton->NewLightState();
            Singleton<Gfx::GFX_Base>::pSingleton->AddAmbientLight(c);
            m_pLights->Submit(t->GetFrame()->m_pos);
        }
    } else {
        Singleton<Gfx::GFX_Base>::pSingleton->NewLightState();
        if (ov && *ov) {
            if ((*ov)->m_count) {
                for (u32 i = 0; i < (*ov)->m_count; i++) {
                    TuCmd cmd(&(*ov)->m_items[i]);
                    switch (cmd.m_type) {
                    case 0:
                        Singleton<Gfx::GFX_Base>::pSingleton->AddDirectionalLight(cmd.m_color, cmd.m_rect);
                        break;
                    case 2:
#if defined(_MSC_VER)
                        Singleton<Gfx::GFX_Base>::pSingleton->AddSpotLight(cmd.m_color, cmd.m_uv, cmd.m_tex, cmd.m_rect, cmd.m_flags);
#else
                        {
                            float range, angle;
                            __builtin_memcpy(&range, &cmd.m_tex, 4);
                            __builtin_memcpy(&angle, &cmd.m_flags, 4);
                            Singleton<Gfx::GFX_Base>::pSingleton->AddSpotLight(cmd.m_color, cmd.m_uv, range, cmd.m_rect, angle);
                        }
#endif
                        break;
                    case 3:
                        Singleton<Gfx::GFX_Base>::pSingleton->AddAmbientLight(cmd.m_color);
                        break;
                    }
                }
            } else {
                Singleton<Gfx::GFX_Base>::pSingleton->AddAmbientLight(*(*ov)->m_color);
                Singleton<Gfx::GFX_Base>::pSingleton->AddDirectionalLight(*(*ov)->m_fill, *(*ov)->m_rect);
            }
        } else {
            Singleton<Gfx::GFX_Base>::pSingleton->AddAmbientLight(TuColor(0xC0, 0xC0, 0xC0, 0xFF));
            { TuRect rc(0.0f, 0.5f, -0.866f, 1.0f); Singleton<Gfx::GFX_Base>::pSingleton->AddDirectionalLight(TuColor(0xE7, 0xE7, 0xE7, 0xFF), rc); }
            { TuRect rc(0.7f, 0.5f, 0.866f, 1.0f); Singleton<Gfx::GFX_Base>::pSingleton->AddDirectionalLight(TuColor(0xA0, 0xA0, 0xA0, 0xFF), rc); }
        }
    }
}

// FUNCTION: PMR 0x00460490 sym=??4ThingLightEntry@@QAEAAU0@ABU0@@Z
ThingLightEntry& ThingLightEntry::operator=(const ThingLightEntry& o)
{
    m_steps = o.m_steps; m_step = o.m_step; m_thing = o.m_thing; m_ambient.v = o.m_ambient.v;
    m_ambientTarget.v = o.m_ambientTarget.v; m_ambientDelta.v = o.m_ambientDelta.v; m_diffuse.v = o.m_diffuse.v;
    m_diffuseTarget.v = o.m_diffuseTarget.v; m_diffuseDelta.v = o.m_diffuseDelta.v; m_dirty = o.m_dirty;
    return *this;
}

struct C4604E0_Rgb { u8 r, g, b; };
struct C4604E0_Vec { C4604E0_Vec& operator=(const C4604E0_Vec& o); float x, y, z, w; };
struct C4604E0
{
    u8 m_0; C4604E0_Rgb m_rgb; u32 m_4; u32 m_8; u32 m_c;
    C4604E0_Vec m_10; C4604E0_Vec m_20;
    u32 m_30; u32 m_34; u32 m_38; u32 m_3c;
    C4604E0& operator=(const C4604E0& o);
};
// FUNCTION: PMR 0x004604E0 sym=??4C4604E0@@
C4604E0& C4604E0::operator=(const C4604E0& o)
{
    m_0 = o.m_0;
    m_rgb = o.m_rgb;
    m_4 = o.m_4;
    m_8 = o.m_8;
    m_c = o.m_c;
    m_10 = o.m_10;
    m_20 = o.m_20;
    m_30 = o.m_30;
    m_34 = o.m_34;
    m_38 = o.m_38;
    m_3c = o.m_3c;
    return *this;
}

// FUNCTION: PMR 0x00460550 sym=??_GThingLights_Process@@UAEPAXI@Z
