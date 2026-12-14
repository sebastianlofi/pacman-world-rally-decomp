#include "pmr/types.h"
#include "pmr/Vector.h"
#include "pmr/ViewSize.h"
#include "pmr/Memory.h"
#include "pmr/Process_Base.h"
#include "pmr/TimeHandler.h"
#include "pmr/Singleton.h"
#include <math.h>
#include <string.h>
#if defined(_MSC_VER)
typedef int VolBspRadius;
#else
typedef float VolBspRadius;
#endif
#line 16 "C:\\Projects_PMR\\BSLibs\\Engine\\Processes\\Volumes_Process.cpp"

class ProcessManager { public: Process_Base* GetProcess(u32 id); };

class VSoundSource { public: virtual void v0(); virtual void v1(); virtual void v2(); virtual u16 GetC(); virtual float GetA(); virtual float GetB();
    virtual void v6(); virtual bool HasA(); };
#include "pmr/SoundManager.h"
extern "C" void AudioLib_SetReverb(int which, int a, int b, int c);

struct FogColor { u8 r, g, b, a; };
namespace Gfx { class GFX_Base { public: void SetFog(int mode, float fogNear, float fogFar, FogColor color); }; }

struct BSPN0;
bool BSPN0_CollideWithVector(BSPN0* b, const Vector* p, VolBspRadius flags);
extern "C" void* Shape_HitsSegment(BSPN0* box, BSPN0* last, const Vector* a, const Vector* b);
struct VolumeFog { u8 m_mode; u8 pad1[3]; float m_near; float m_far; u32 m_color; };
// Sound setting of a kind-2 volume: channel 0 (mode 0), channel 1 (mode 1) or both (other modes).
struct VolumeSound { int m_mode; u16 m_a, m_b, m_c; };
struct VGlowDef;
#if defined(_MSC_VER)
typedef Vector VolumeCenter;
#else
struct VolumeCenter
{
    float x, y, z, w;
    operator Vector() const { Vector v; v.x = x; v.y = y; v.z = z; v.w = w; return v; }
};
#endif
struct WGX_TileVolume
{
    u8 pad0[PMR_VOLUME_ACTIVE];
    u16 m_active;
    u8 padE[PMR_VOLUME_SHAPE - PMR_VOLUME_ACTIVE - 2];
    int m_shape;
    u32 m_type;
    u8 pad28[8];
    VolumeCenter m_center;
    float m_near;
    float m_range;
    BSPN0* m_box;
    union { VolumeFog* m_fog; VolumeSound* m_sound; VGlowDef* m_glow; };
    bool Hit(const Vector* from, const Vector* to) { bool r = false; if (m_active == 1 && !m_shape) r = Shape_HitsSegment(m_box, 0, from, to) != 0; return r; }
};
#if !defined(_MSC_VER) || defined(__clang__)
static_assert(__builtin_offsetof(WGX_TileVolume, m_active) == PMR_VOLUME_ACTIVE && __builtin_offsetof(WGX_TileVolume, m_shape) == PMR_VOLUME_SHAPE
              && __builtin_offsetof(WGX_TileVolume, m_center) == PMR_VOLUME_CENTER && __builtin_offsetof(WGX_TileVolume, m_near) == PMR_VOLUME_NEAR
              && __builtin_offsetof(WGX_TileVolume, m_box) == PMR_VOLUME_BOX && __builtin_offsetof(WGX_TileVolume, m_fog) == PMR_VOLUME_PARAMS
              && sizeof(WGX_TileVolume) == PMR_SIZEOF_WGX_TileVolume, "WGX_TileVolume view (pmr/ViewSize.h)");
#endif
struct VolumeList { u32 m_count; WGX_TileVolume** m_volumes; };
struct VolumeGroup { VolumeList m_kinds[10]; };
// Spatial grid of volume groups: cell (x, y, z) holds a group index.
struct VolumeTable
{
    float m_origin[3];
    u8 padc[4];
    VolumeGroup* m_groups;
    int* m_cells;
    u8 pad18[8];
    float m_cellSize[3];
    int m_nx;
    int m_ny;
    int m_nz;
};
class World_Process { public: VolumeTable* GetTable(); u32 GetTilesOfType(u32 key, void* first, u32 a, u32* stride);
    u8 pad[PMR_WORLD_DATA]; void* m_2c; };
class ViewManager_Process_2 { public: u32 GetTotalCameras(); };

struct VGlowRgba { u8 r, g, b, a; VGlowRgba& operator=(const VGlowRgba& o) { memcpy(this, &o, 4); return *this; } };
struct VGlowParams { u32 m_spriteCount; u32* m_sprites; VGlowRgba* m_color; float m_sizeMin, m_sizeMax; float m_r0; float m_r1; VGlowRgba* m_tint; };
struct VGlowDef { u32 m_count; VGlowParams* m_params; };
struct VGlowPoint { u32 m_pos[3]; u32 m_c; u32 m_10; u32 m_sprite; float m_dist[4]; u8 pad28[8]; };
struct VGlowData { union { VGlowPoint m_points[640]; float m_f[640][12]; VGlowPoint m_p2[40][16]; float m_g[40][16][12]; }; u32 m_7800; int m_count; };
struct VGlowSprite { u32 m_pos[3]; u32 m_c; u32 m_10; VGlowRgba m_color; u8 pad18[6]; u8 m_view; u8 m_kind; };
namespace Gfx { class GFX_Base_2
{
public:
    void SetCurrentViewport(int i);
    int GetCurrentViewport();
    void SetOverlay(VGlowRgba c, int a, int b);
    const Vector* GetCameraPosition();
    VGlowSprite* Add3DSprite(u16 id);
}; }
extern "C" float RandomAdd(float base, float range);
extern "C" int RandomAdd_s32(int lo, int hi);

class Volumes_Process : public Process_Base
{
public:
    Volumes_Process();
    void Destroy();
    virtual ~Volumes_Process();
    bool Create(char alloc);
    virtual void ProcessAdded(ProcessManager* mgr, Process_Base* p);
    virtual void ProcessRemoved(ProcessManager* mgr, Process_Base* p);
    virtual bool Shutdown(ProcessManager* mgr);
    virtual bool Startup(ProcessManager* mgr);
    __declspec(noinline) int GetVolumeCellIndex(const Vector* pos);
    int GetNumVolumesOfType(u32 type);
    WGX_TileVolume* GetVolumeTypeByIndex(u32 type, int n);
    u32 GetNumVolumesOfTypeByCell(int type, int cell);
    WGX_TileVolume* GetVolumeTypeByIndexByCell(int type, u32 i, int cell);
    bool IsPointWithinVolume(const Vector* pos, WGX_TileVolume* v, float* distSq);
    bool IsSegmentWithinVolume(const Vector* a, const Vector* b, WGX_TileVolume* v, float* distSq);
    WGX_TileVolume* IsPointWithinTeleporter(const Vector* pos);
    WGX_TileVolume* IsPointWithinForceBox(const Vector* pos);
    WGX_TileVolume* IsPointWithinVolumesOfType(const Vector* pos, int kind);
    WGX_TileVolume* IsSegmentWithinVolumesOfType(const Vector* from, const Vector* to, int kind);
    void SetFogLevel(const Vector* pos, u32 color, u8 mode, float fogNear, float fogFar);
    virtual void Heartbeat(ProcessManager* mgr);
    virtual void Render(ProcessManager* mgr);
    void SetReverbLevel(const Vector* pos);

    void SetFog(u32 color, u8 mode, float fogNear, float fogFar);
    bool FogDiffers(const VolumeFog& f) { return f.m_color != m_fogColor || m_fogMode != f.m_mode || m_fogNear != f.m_near || m_fogFar != f.m_far; }
    __forceinline void SetFogC(const VolumeFog& f)
    {
        if (FogDiffers(f)) {
            Singleton<Gfx::GFX_Base>::pSingleton->SetFog(f.m_mode, f.m_near, f.m_far, *(FogColor*)&f.m_color);
            m_fogColor = f.m_color;
            m_fogMode = f.m_mode;
            m_fogNear = f.m_near;
            m_fogFar = f.m_far;
        }
    }

    World_Process* m_scene;
    SoundManager_Process* m_sound;
    ViewManager_Process_2* m_view;
    WGX_TileVolume* m_28;
    union { u32 m_fogColor; u8 m_fogRgba[4]; };
    float m_fogNear;
    float m_fogFar;
    u32 m_38;
    u16 m_3c, m_3e, m_40;
    u16 m_42, m_44, m_46;
    VGlowData* m_48;
    u8 m_dirty;
    u8 m_fogMode;
};

// FUNCTION: PMR 0x0045D490 // PSP: Volumes_Process::Destroy()
void Volumes_Process::Destroy()
{
    if (m_48) {
        sbi::Memory::Deallocate(m_48);
        m_48 = 0;
    }
}

// FUNCTION: PMR 0x0045D4B0 // PSP: Volumes_Process::ProcessAdded(ProcessManager*, Process_Base*)
void Volumes_Process::ProcessAdded(ProcessManager* mgr, Process_Base* p)
{
    if (p == this) {
        AudioLib_SetReverb(0, 0, 0, 0);
        AudioLib_SetReverb(1, 0, 0, 0);
        m_sound = static_cast<SoundManager_Process*>(mgr->GetProcess(0x128AB8F6));
        m_view = (ViewManager_Process_2*)mgr->GetProcess(0x128AB965);
        m_scene = (World_Process*)mgr->GetProcess(0x128C8D77);
    } else {
        switch (p->m_id) {
        case 0x128C8D77:
            m_scene = (World_Process*)p;
            break;
        case 0x128AB965:
            m_view = (ViewManager_Process_2*)p;
            break;
        case 0x128AB8F6:
            m_sound = static_cast<SoundManager_Process*>(p);
            break;
        }
    }
}

// FUNCTION: PMR 0x0045D550 // PSP: Volumes_Process::ProcessRemoved(ProcessManager*, Process_Base*)
void Volumes_Process::ProcessRemoved(ProcessManager* mgr, Process_Base* p)
{
    if (p == this) {
        m_28 = 0;
        m_active = 0;
    } else {
        switch (p->m_id) {
        case 0x128C8D77:
            m_scene = 0;
            m_active = 0;
            break;
        case 0x128AB965:
            m_view = 0;
            break;
        case 0x128AB8F6:
            m_sound = 0;
            break;
        }
    }
}

// FUNCTION: PMR 0x0045D5A0 // PSP: Volumes_Process::GetVolumeCellIndex(Vector*)
int Volumes_Process::GetVolumeCellIndex(const Vector* pos)
{
    if (m_active && m_scene) {
        VolumeTable* t = m_scene->GetTable();
        if (t) {
            int x = (int)((pos->x - t->m_origin[0]) / t->m_cellSize[0]);
            int y = (int)((pos->y - t->m_origin[1]) / t->m_cellSize[1]);
            int z = (int)((pos->z - t->m_origin[2]) / t->m_cellSize[2]);
            if (x >= 0 && x < t->m_nx && y >= 0 && y < t->m_ny && z >= 0 && z < t->m_nz)
                return t->m_cells[y * t->m_nx * t->m_nz + z * t->m_nx + x];
        }
    }
    return 0;
}

// FUNCTION: PMR 0x0045D690 // PSP: Volumes_Process::GetNumVolumesOfType(unsigned int)
int Volumes_Process::GetNumVolumesOfType(u32 type)
{
    int n = 0;
    for (u32 i = 0; i < m_38; i++)
        if (m_28[i].m_type == type)
            n++;
    return n;
}

// FUNCTION: PMR 0x0045D6C0 // PSP: Volumes_Process::GetVolumeTypeByIndex(unsigned int, unsigned int)
WGX_TileVolume* Volumes_Process::GetVolumeTypeByIndex(u32 type, int n)
{
    WGX_TileVolume* found = 0;
    int left = n;
    for (u32 i = 0; i < m_38; i++) {
        if (found)
            break;
        WGX_TileVolume* e = &m_28[i];
        if (e->m_type == type) {
            if (left == 0)
                found = e;
            else
                left--;
        }
    }
    return found;
}

// FUNCTION: PMR 0x0045D720 // PSP: Volumes_Process::GetNumVolumesOfTypeByCell(unsigned int, unsigned int)
u32 Volumes_Process::GetNumVolumesOfTypeByCell(int type, int cell)
{
    u32 n = 0;
    if (m_active && m_scene) {
        VolumeTable* t = m_scene->GetTable();
        if (t)
            n = ((VolumeList*)t->m_groups)[type + cell * 10].m_count;
    }
    return n;
}

// FUNCTION: PMR 0x0045D760 // PSP: Volumes_Process::GetVolumeTypeByIndexByCell(unsigned int, unsigned int, unsigned int)
WGX_TileVolume* Volumes_Process::GetVolumeTypeByIndexByCell(int type, u32 i, int cell)
{
    WGX_TileVolume* v = 0;
    if (m_scene) {
        VolumeTable* t = m_scene->GetTable();
        if (t)
            v = ((VolumeList*)t->m_groups)[type + cell * 10].m_volumes[i];
    }
    return v;
}

// FUNCTION: PMR 0x0045D7A0 // PSP: Volumes_Process::IsPointWithinVolume(Vector*, WGX_TileVolume*, float*)
bool Volumes_Process::IsPointWithinVolume(const Vector* pos, WGX_TileVolume* v, float* distSq)
{
    bool r = false;
    if (v->m_active == 1)
    {
        switch (v->m_shape)
        {
        case 0:
            r = BSPN0_CollideWithVector(v->m_box, pos, 0);
            break;
        case 1:
        {
            Vector d;
            d.Sub(*pos, v->m_center);
            float l = d.MagnitudeSquared();
            if (distSq)
                *distSq = l;
            if (l < v->m_range)
                r = true;
            break;
        }
        }
    }
    return r;
}

// FUNCTION: PMR 0x0045D820 // PSP: Volumes_Process::IsSegmentWithinVolume(Vector*, Vector*, WGX_TileVolume*, float*)
bool Volumes_Process::IsSegmentWithinVolume(const Vector* a, const Vector* b, WGX_TileVolume* v, float* distSq)
{
    bool r = false;
    if (v->m_active == 1) {
        switch (v->m_shape) {
        case 0:
            r = Shape_HitsSegment(v->m_box, 0, a, b) != 0;
            break;
        }
    }
    return r;
}

// FUNCTION: PMR 0x0045D860 // PSP: Volumes_Process::IsPointWithinForceBox(Vector*)
WGX_TileVolume* Volumes_Process::IsPointWithinForceBox(const Vector* pos)
{
    WGX_TileVolume* found = 0;
    float info;
    int g = GetVolumeCellIndex(pos);
    u32 n = GetNumVolumesOfTypeByCell(1, g);
    for (u32 i = 0; i < n && !found; i++) {
        WGX_TileVolume* v = GetVolumeTypeByIndexByCell(1, i, g);
        if (IsPointWithinVolume(pos, v, &info))
            found = v;
    }
    return found;
}

// FUNCTION: PMR 0x0045D920 // PSP: Volumes_Process::IsPointWithinTeleporter(Vector*)
WGX_TileVolume* Volumes_Process::IsPointWithinTeleporter(const Vector* pos)
{
    float info;
    int g = GetVolumeCellIndex(pos);
    u32 n = GetNumVolumesOfTypeByCell(7, g);
    for (u32 i = 0; i < n; i++) {
        WGX_TileVolume* v = GetVolumeTypeByIndexByCell(7, i, g);
        if (IsPointWithinVolume(pos, v, &info))
            return v;
    }
    return 0;
}

// FUNCTION: PMR 0x0045D9D0 // PSP: Volumes_Process::IsPointWithinVolumesOfType(Vector*, unsigned int)
WGX_TileVolume* Volumes_Process::IsPointWithinVolumesOfType(const Vector* pos, int kind)
{
    WGX_TileVolume* found = 0;
    float info;
    int g = GetVolumeCellIndex(pos);
    u32 n = GetNumVolumesOfTypeByCell(kind, g);
    for (u32 i = 0; i < n && !found; i++) {
        WGX_TileVolume* v = GetVolumeTypeByIndexByCell(kind, i, g);
        if (IsPointWithinVolume(pos, v, &info))
            found = v;
    }
    return found;
}

// FUNCTION: PMR 0x0045DA90 // PSP: Volumes_Process::IsSegmentWithinVolumesOfType(Vector*, Vector*, unsigned int)
WGX_TileVolume* Volumes_Process::IsSegmentWithinVolumesOfType(const Vector* from, const Vector* to, int kind)
{
    WGX_TileVolume* found = 0;
    u32 i;
    int g = GetVolumeCellIndex(from);
    u32 n = GetNumVolumesOfTypeByCell(kind, g);
    for (i = 0; i < n && !found; i++) {
        WGX_TileVolume* v = GetVolumeTypeByIndexByCell(kind, i, g);
        if (v->Hit(from, to))
            found = v;
    }
    if (!found && (i = GetVolumeCellIndex(to)) != (u32)g) {
        g = i;
        n = GetNumVolumesOfTypeByCell(kind, g);
        for (i = 0; i < n && !found; i++) {
            WGX_TileVolume* v = GetVolumeTypeByIndexByCell(kind, i, g);
            if (v->Hit(from, to))
                found = v;
        }
    }
    return found;
}

// FUNCTION: PMR 0x0045DC40 // PSP: Volumes_Process::SetReverbLevel(Vector*)
void Volumes_Process::SetReverbLevel(const Vector* pos)
{
    if (m_sound) {
        VSoundSource* src = m_sound->m_source;
        if (src) {
            float info;
            int g = GetVolumeCellIndex(pos);
            u32 n = GetNumVolumesOfTypeByCell(2, g);
            for (u32 i = 0; i < n; i++) {
                WGX_TileVolume* v = GetVolumeTypeByIndexByCell(2, i, g);
                if (IsPointWithinVolume(pos, v, &info)) {
                    VolumeSound* s = v->m_sound;
                    if (s->m_mode == 0) {
                        if (s->m_a == m_42 && s->m_b == m_44 && s->m_c == m_46)
                            return;
                        AudioLib_SetReverb(0, s->m_a, s->m_b, s->m_c);
                        m_42 = s->m_a;
                        m_44 = s->m_b;
                        m_46 = s->m_c;
                        return;
                    } else if (s->m_mode == 1) {
                        if (s->m_a == m_3c && s->m_b == m_3e && s->m_c == m_40)
                            return;
                        AudioLib_SetReverb(1, s->m_a, s->m_b, s->m_c);
                        m_3c = s->m_a;
                        m_3e = s->m_b;
                        m_40 = s->m_c;
                        return;
                    } else {
                        if (s->m_a != m_42 || s->m_b != m_44 || s->m_c != m_46) {
                            AudioLib_SetReverb(0, s->m_a, s->m_b, s->m_c);
                            m_42 = s->m_a;
                            m_44 = s->m_b;
                            m_46 = s->m_c;
                        }
                        if (s->m_a == m_3c && s->m_b == m_3e && s->m_c == m_40)
                            return;
                        AudioLib_SetReverb(1, s->m_a, s->m_b, s->m_c);
                        m_3c = s->m_a;
                        m_3e = s->m_b;
                        m_40 = s->m_c;
                        return;
                    }
                }
            }
            u16 a = !src->HasA() ? 0 : (u16)(src->GetA() * 32767.0f);
            u16 b = (u16)(src->GetB() * 32767.0f);
            u16 c = src->GetC();
            if (m_dirty || a != m_42 || b != m_44 || c != m_46) {
                AudioLib_SetReverb(0, a, b, c);
                m_42 = a;
                m_44 = b;
                m_46 = c;
            }
            if (m_dirty || a != m_3c || b != m_3e || c != m_40) {
                AudioLib_SetReverb(1, a, b, c);
                m_3c = a;
                m_3e = b;
                m_40 = c;
            }
            m_dirty = 0;
        }
    }
}

// FUNCTION: PMR 0x0045DED0 // PSP: Volumes_Process::Shutdown(ProcessManager*)
bool Volumes_Process::Shutdown(ProcessManager* mgr)
{
    AudioLib_SetReverb(0, 0, 0, 0);
    AudioLib_SetReverb(1, 0, 0, 0);
    return true;
}

// FUNCTION: PMR 0x0045DF00 // PSP: Volumes_Process::Startup(ProcessManager*)
bool Volumes_Process::Startup(ProcessManager* mgr)
{
    return true;
}

// FUNCTION: PMR 0x0045DF10 // PSP: Volumes_Process::Volumes_Process()
Volumes_Process::Volumes_Process() : Process_Base(0x128B7E56, "Volumes")
{
    m_48 = 0;
}

// FUNCTION: PMR 0x0045DF40 // PSP: Volumes_Process::~Volumes_Process() (Destroy inlined)
Volumes_Process::~Volumes_Process()
{
    Destroy();
}

// FUNCTION: PMR 0x0045DFA0 // PSP: Volumes_Process::Create(char)
bool Volumes_Process::Create(char alloc)
{
    if (m_48) {
        sbi::Memory::Deallocate(m_48);
        m_48 = 0;
    }
    m_38 = 0;
    m_28 = 0;
    if (alloc)
        m_48 = (VGlowData*)sbi::Memory::Allocate(0x7810, __FILE__, 0x6B, 0x20);
    return true;
}

// FUNCTION: PMR 0x0045DFF0 // PSP: Volumes_Process::Heartbeat(ProcessManager*)
void Volumes_Process::Heartbeat(ProcessManager* mgr)
{
    if (!m_active) {
        if (m_scene) {
            u8* c = m_fogRgba;
            c[0] = 0;
            c[1] = 0;
            c[2] = 0;
            c[3] = 0;
            m_fogNear = -1.0f;
            m_fogFar = -1.0f;
            m_3c = 0xFFFF;
            m_3e = 0xFFFF;
            m_40 = 100;
            m_42 = 0xFFFF;
            m_44 = 0xFFFF;
            m_46 = 100;
            m_fogMode = 0xFF;
            m_dirty = 1;
            m_38 = m_scene->GetTilesOfType(8, &m_28, 0x50, 0);
            if (m_scene->GetTable()) {
                m_active = 1;
                if (m_48) {
                    m_48->m_7800 = 0;
                    m_48->m_count = GetNumVolumesOfType(9);
                    if (m_48->m_count > 0) {
                        for (int i = 0; i < m_48->m_count; i++) {
                            if (i >= 40)
                                break;
                            WGX_TileVolume* vol = GetVolumeTypeByIndex(9, i);
                            if (vol->m_shape == 1) {
                                float r = (float)sqrt(vol->m_near);
                                for (u32 j = 0; j < vol->m_glow->m_count; j++) {
                                    if (j >= 16)
                                        break;
                                    float d = r + r;
                                    m_48->m_g[i][j][0] = RandomAdd(vol->m_center.x - r, d);
                                    m_48->m_g[i][j][1] = RandomAdd(vol->m_center.y - r, d);
                                    m_48->m_g[i][j][2] = RandomAdd(vol->m_center.z - r, d);
                                    m_48->m_p2[i][j].m_sprite = RandomAdd_s32(0, vol->m_glow->m_params->m_spriteCount);
                                    u32* sp = &m_48->m_p2[i][j].m_sprite;
                                    if (*sp >= vol->m_glow->m_params->m_spriteCount)
                                        *sp = vol->m_glow->m_params->m_spriteCount - 1;
                                    m_48->m_g[i][j][4] = RandomAdd(vol->m_glow->m_params->m_sizeMin, vol->m_glow->m_params->m_sizeMax);
                                }
                            }
                        }
                    }
                }
            }
        }
    } else {
        if (!m_scene || !m_scene->m_2c) {
            m_28 = 0;
            m_active = 0;
        } else if (m_view && m_48) {
        m_48->m_7800 -= g_iDeltaTimeMS ;
        if ((int)m_48->m_7800 <= 0) {
            m_48->m_7800 += 100;
            if (m_48->m_count > 0) {
                u32 n = m_view->GetTotalCameras();
                int vp = ((Gfx::GFX_Base_2*&)Singleton<Gfx::GFX_Base>::pSingleton)->GetCurrentViewport();
                for (u32 v = 0; v < n; v++) {
                    if (v >= 4)
                        break;
                    u8 view = n > 1 ? v + 1 : v;
                    ((Gfx::GFX_Base_2*&)Singleton<Gfx::GFX_Base>::pSingleton)->SetCurrentViewport(view);
                    Vector cam;
                    cam = *((Gfx::GFX_Base_2*&)Singleton<Gfx::GFX_Base>::pSingleton)->GetCameraPosition();
                    for (int i = 0; i < m_48->m_count; i++) {
                        if (i >= 40)
                            break;
                        WGX_TileVolume* vol = GetVolumeTypeByIndex(9, i);
                        if (vol->m_shape == 1) {
                            for (u32 j = 0; j < vol->m_glow->m_count; j++) {
                                if (j >= 16)
                                    break;
                                m_48->m_g[i][j][v + 6] = cam.DistanceSquared(*(const Vector*)m_48->m_g[i][j]);
                            }
                        }
                    }
                }
                ((Gfx::GFX_Base_2*&)Singleton<Gfx::GFX_Base>::pSingleton)->SetCurrentViewport(vp);
            }
        }
    }
    }
}

// FUNCTION: PMR 0x0045E3C0 // PSP: Volumes_Process::Render(ProcessManager*)
void Volumes_Process::Render(ProcessManager* mgr)
{
    if (m_view && m_48 && m_48->m_count > 0) {
        u32 n = m_view->GetTotalCameras();
        int vp = ((Gfx::GFX_Base_2*&)Singleton<Gfx::GFX_Base>::pSingleton)->GetCurrentViewport();
        for (u32 v = 0; v < n; v++) {
            if (v >= 4)
                break;
            u8 cur = v;
            u8 view = n > 1 ? cur + 1 : cur;
            bool tinted = false;
            VGlowRgba c;
            VGlowRgba best;
            *(u32*)&best = 0;
            ((Gfx::GFX_Base_2*&)Singleton<Gfx::GFX_Base>::pSingleton)->SetCurrentViewport(view);
            Vector cam;
            cam = *((Gfx::GFX_Base_2*&)Singleton<Gfx::GFX_Base>::pSingleton)->GetCameraPosition();
            for (int i = 0; i < m_48->m_count; i++) {
                if (i >= 40)
                    break;
                WGX_TileVolume* vol = GetVolumeTypeByIndex(9, i);
                u32 j;
                for (j = 0; j < vol->m_glow->m_count; j++) {
                    if (j >= 16)
                        break;
                    float* d = &m_48->m_g[i][j][v + 6];
                    if (*d > vol->m_glow->m_params->m_r0 * vol->m_glow->m_params->m_r0) {
                        VGlowParams* p = vol->m_glow->m_params;
                        c = *p->m_color;
                        if (*d < vol->m_glow->m_params->m_r1 * vol->m_glow->m_params->m_r1) {
                            float r0 = vol->m_glow->m_params->m_r0 * vol->m_glow->m_params->m_r0;
                            float r1 = vol->m_glow->m_params->m_r1;
                            float t = (*d - r0) / (r1 * r1 - r0);
                            if (t >= 0.0f && t <= 1.0f)
                                c.a = (u8)(c.a * t);
                        }
                        VGlowPoint* pt = &m_48->m_p2[i][j];
                        VGlowSprite* s = ((Gfx::GFX_Base_2*&)Singleton<Gfx::GFX_Base>::pSingleton)->Add3DSprite(p->m_sprites[pt->m_sprite]);
                        VGlowPoint* q = &m_48->m_p2[i][j];
                        s->m_pos[0] = q->m_pos[0];
                        s->m_pos[1] = q->m_pos[1];
                        s->m_pos[2] = q->m_pos[2];
                        s->m_c = m_48->m_p2[i][j].m_10;
                        s->m_10 = 0;
                        s->m_color = c;
                        s->m_kind = 5;
                        s->m_view = cur;
                    }
                }
                if (m_48->m_g[i][j][v + 6] < vol->m_range) {
                    tinted = true;
                    c = *vol->m_glow->m_params->m_tint;
                    float f = (cam.DistanceSquared(vol->m_center) - vol->m_near) / vol->m_range;
                    if (f < 0.0f)
                        f = 0.0f;
                    else if (f > 1.0f)
                        f = 1.0f;
                    c.a = (u8)((1.0f - f) * (double)c.a);
                    if (c.a > best.a)
                        best = c;
                }
            }
            if (tinted)
                ((Gfx::GFX_Base_2*&)Singleton<Gfx::GFX_Base>::pSingleton)->SetOverlay(best, 5, 0);
        }
        ((Gfx::GFX_Base_2*&)Singleton<Gfx::GFX_Base>::pSingleton)->SetCurrentViewport(vp);
    }
}

inline void Volumes_Process::SetFog(u32 color, u8 mode, float fogNear, float fogFar)
{
    if (color != m_fogColor || m_fogMode != mode || m_fogNear != fogNear || m_fogFar != fogFar) {
        Singleton<Gfx::GFX_Base>::pSingleton->SetFog(mode, fogNear, fogFar, *(FogColor*)&color);
        m_fogColor = color;
        m_fogMode = mode;
        m_fogNear = fogNear;
        m_fogFar = fogFar;
    }
}
// FUNCTION: PMR 0x0045E700 // PSP: Volumes_Process::SetFogLevel(Vector*, Color, unsigned char, float, float)
void Volumes_Process::SetFogLevel(const Vector* pos, u32 color, u8 mode, float fogNear, float fogFar)
{
    float info;
    int g = GetVolumeCellIndex(pos);
    u32 n = GetNumVolumesOfTypeByCell(4, g);
    for (u32 i = 0; i < n; i++) {
        WGX_TileVolume* v = GetVolumeTypeByIndexByCell(4, i, g);
        if (IsPointWithinVolume(pos, v, &info)) {
            SetFogC(*v->m_fog);
            return;
        }
    }
    SetFog(color, mode, fogNear, fogFar);
}

// FUNCTION: PMR 0x0045E860 sym=??_GVolumes_Process@@UAEPAXI@Z
