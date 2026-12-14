#include "pmr/types.h"
#include "pmr/TimeHandler.h"
#include "pmr/Singleton.h"
#include "pmr/Color.h"
#include "pmr/GFX_Base.h"
#include "pmr/RandomNumberGenerator.h"
#include "pmr/Player.h"
#include "pmr/ViewManager_Process.h"
#include "PMR/agents/d2c_things.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "pmr/TypeRegistrationObject.h"

class GameSettings_Process { public: char IsGamePaused();  u32 GetCodeVariable(u32 id, u32 index, u32 c, u32 d, u32 e);  };
class Collisions_Process { public: bool IsTargetInLineOfSight(Vector* from, Vector* to, char a, u32 b); };
struct WGX_TileBase { u32 m_id; u16 m_type; u16 m_6; void* m_thing; u16 m_state; u8 m_flags; };
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || __builtin_offsetof(WGX_TileBase, m_flags) == 0x12, "WGX_TileBase::m_state.m_flags natively (the translated tile record)");
#endif
class Tiles_Process { public: WGX_TileBase* GetTileByID(u32 type, u32 id); };

union ReticuleColor { u32 v; struct { u8 r, g, b, a; }; };
struct Script_Radar_Blip_Key { u8 m_char; u8 pad1[3]; float m_before; float m_after; };
struct Script_Radar_Blip_Font
{
    u16 m_texture;
    u8 pad2[6];
    u8 m_width;
    u8 m_height;
    u8 m_count;
    u8 padB;
    float m_spacing;
    u8 pad10[0x1C - 0x10];
    float* m_size;
    u32 m_numKeys;
    Script_Radar_Blip_Key* m_keys;
};
// A text label of a reticule display.
struct Script_Radar_Blip_Label
{
    Script_Radar_Blip_Font* m_font;
    u8 m_blend;
    u8 pad5[3];
    float m_sx;
    float m_sy;
    int m_x;
    int m_y;
    union { ReticuleColor* m_color; u32 m_count; };
    ReticuleColor* m_colors;
};
// The health bar of a reticule display.
struct Script_Radar_Blip_Bar
{
    u32 m_tex;
    u8 m_blend;
    u8 m_vertical;
    u8 pad6[2];
    ReticuleColor* m_fill;
    ReticuleColor* m_back;
    u32 m_w;
    u32 m_h;
    int m_x;
    int m_y;
};
struct Script_Radar_Blip_ReticuleDisplay
{
    u32 m_tex;
    u8 m_blend;
    u8 m_firstFrame;
    u8 m_lastFrame;
    u8 m_needVisible;
    ReticuleColor* m_color;
    u32 m_frameTime;
    float m_size;
    float m_d0;
    float m_d1;
    float m_d2;
    float m_d3;
    u8 m_needHidden;
    u8 m_edge;
    u8 m_hasDist;
    u8 m_extra;
    Script_Radar_Blip_Label* m_dist;
    union { Script_Radar_Blip_Bar* m_bar; Script_Radar_Blip_Label* m_pct; };
    u8 m_hasTag;
    u8 pad31[3];
    Script_Radar_Blip_Label* m_tag;
};
struct ReticuleFade { int m_in; int m_hold; int m_out; };   // ms
struct Script_Radar_Blip_ReticuleDisplay_ARRAY
{
    u32 m_count;
    Script_Radar_Blip_ReticuleDisplay* m_displays;
    u8 m_mode;
    u8 m_flat;
    u8 m_kind;
    u8 m_fade;
    Script_Radar_Blip_ReticuleDisplay_ARRAY* m_second;
    ReticuleFade* m_fadeTimes;
    u8 m_facing;
};
// Reference to the script's display set: points at the pointer the script holds.
struct ReticuleRef
{
    Script_Radar_Blip_ReticuleDisplay_ARRAY** m_pp;
    Script_Radar_Blip_ReticuleDisplay_ARRAY* operator->() const { return *m_pp; }
    Script_Radar_Blip_ReticuleDisplay_ARRAY* Get() const { return *m_pp; }
};
struct Script_Radar_Blip_Part
{
    u8 pad0[5];
    u8 m_first;
    u8 m_last;
    u8 pad7[PMR_VIEW_SIZE(0xC - 7, 0x10 - 7)];
    u32 m_frameTime;
    u8 pad10[PMR_VIEW_SIZE(0x18 - 0x10, 0x20 - 0x14)];
    u8 m_first2;
    u8 m_last2;
    u8 pad1A[2];
    u32 m_frameTime2;
};
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(Script_Radar_Blip_Part, m_frameTime) == 0x10
              && __builtin_offsetof(Script_Radar_Blip_Part, m_first2) == 0x20
              && __builtin_offsetof(Script_Radar_Blip_Part, m_frameTime2) == 0x24), "Script_Radar_Blip_Part natively");
#endif
class Script_Radar_Blip
{
public:
    u8 pad0[3];
    u8 m_on;
    Script_Radar_Blip_Part* m_partA;
    Script_Radar_Blip_Part* m_partB;
    Script_Radar_Blip_ReticuleDisplay_ARRAY* m_reticule;
    ReticuleRef Ref() { ReticuleRef r; r.m_pp = &m_reticule; return r; }
};

// The transform in use: the slave matrix of a slave, else the thing's own.
static inline const Matrix* ThingXform(Thing_Base* t) { return t->IsSlave() ? &t->m_slaveMatrix : t->GetMatrix(); }

// Init_Internal's data.
struct RadarBlip_InitData
{
    u8 pad0[0x10];
    Script_Radar_Blip* m_defaultScript;
    Player_Base* m_player;
    u8 pad18[0x20 - 0x18];
    Vector m_pos;
};

// DYNINIT: PMR 0x004F6FE0
TypeRegistrationObject Thing_RadarBlip::m_TypeID(1, "Thing_RadarBlip");

// FUNCTION: PMR 0x0048B760 // PSP: Thing_RadarBlip::ReleaseReticuleInfo(ReticuleInfo*, Script_Radar_Blip_ReticuleDisplay_ARRAY*)
void Thing_RadarBlip::ReleaseReticuleInfo(ReticuleInfo* info, Script_Radar_Blip_ReticuleDisplay_ARRAY* displays)
{
    for (u16 i = 0; i < displays->m_count; i++)
    {
        ReticuleInfo* r = &info[i];
        if (r->m_font != -1)
            Singleton<Gfx::GFX_Base>::pSingleton->ReleaseFont(r->m_font);
        if (r->m_font2 != -1)
            Singleton<Gfx::GFX_Base>::pSingleton->ReleaseFont(r->m_font2);
        if (r->m_font3 != -1)
            Singleton<Gfx::GFX_Base>::pSingleton->ReleaseFont(r->m_font3);
    }
}

// FUNCTION: PMR 0x0048B7D0 // PSP: Thing_RadarBlip::SetHealthRatio(float)
void Thing_RadarBlip::SetHealthRatio(float ratio)
{
    if (ratio > 1.0f)
        ratio = 1.0f;
    if (ratio != m_healthRatio)
    {
        Script_Radar_Blip_ReticuleDisplay_ARRAY* displays;
        if (m_alpha != 0.0f && (displays = m_script->m_reticule) != 0 && displays->m_fadeTimes)
            m_fadeTime = displays->m_fadeTimes->m_in;
        else
            m_fadeTime = 0;
    }
    m_healthRatio = ratio;
}

// FUNCTION: PMR 0x0048B850 // PSP: Thing_RadarBlip::SlaveTransform(const Matrix*)
void Thing_RadarBlip::SlaveTransform(const Matrix* m)
{
    SlaveTransformQuaternionOnly(m);
}

// FUNCTION: PMR 0x0048B860 // PSP: Thing_RadarBlip::SlaveMove_Internal(Matrix*, Vector*, PosDataCache*)
void Thing_RadarBlip::SlaveMove_Internal(Matrix* m, Vector* v, PosDataCache* c)
{
    SlaveMove_TransformQuaternionOnly(m, v, c);
    if (m_pParent)
        m_direction = *(Vector*)ThingXform(m_pParent)->m[2];
    else
        m_direction = *(Vector*)m->m[2];
}

// A label font with its character spacings.
static __forceinline u32 AddLabelFont(Script_Radar_Blip_Font* f)
{
    u32 font = Singleton<Gfx::GFX_Base>::pSingleton->AddFont(f->m_texture, f->m_width, f->m_height, f->m_count, f->m_spacing, 0);
    for (u32 k = 0; k < f->m_numKeys; k++)
        Singleton<Gfx::GFX_Base>::pSingleton->SetCharacterSpacing(font, f->m_keys[k].m_char, f->m_keys[k].m_before, f->m_keys[k].m_after);
    return font;
}

// FUNCTION: PMR 0x0048B8E0 // PSP: Thing_RadarBlip::InitReticuleInfo(ReticuleInfo*, Script_Radar_Blip_ReticuleDisplay_ARRAY*)
void Thing_RadarBlip::InitReticuleInfo(ReticuleInfo* info, Script_Radar_Blip_ReticuleDisplay_ARRAY* displays)
{
    for (u16 i = 0; i < displays->m_count; i++) {
        ReticuleInfo* r = &info[i];
        r->m_frameTimer = 0;
        r->m_recheck = 0;
        memset(r->m_fade, 0, sizeof(r->m_fade));
        r->m_visible = 0;
        r->m_frame = displays->m_displays[i].m_firstFrame;
        r->m_font = -1;
        r->m_font2 = -1;
        r->m_font3 = -1;
        if (displays->m_displays[i].m_hasDist)
            r->m_font = AddLabelFont(displays->m_displays[i].m_dist->m_font);
        if (displays->m_displays[i].m_extra == 2)
            r->m_font2 = AddLabelFont(displays->m_displays[i].m_pct->m_font);
        if (displays->m_displays[i].m_hasTag)
            r->m_font3 = AddLabelFont(displays->m_displays[i].m_tag->m_font);
    }
}

// FUNCTION: PMR 0x0048BB50 // PSP: Thing_RadarBlip::Release_Internal()
void Thing_RadarBlip::Release_Internal()
{
    Script_Radar_Blip_ReticuleDisplay_ARRAY* displays = m_script->m_reticule;
    if (displays)
    {
        ReleaseReticuleInfo(m_reticuleInfo, displays);
        displays = m_script->m_reticule;
        if (displays->m_kind == 2)
            ReleaseReticuleInfo(&m_reticuleInfo[2], displays->m_second);
    }
}

// FUNCTION: PMR 0x0048BBA0 // PSP: Thing_RadarBlip::MoveReticuleInfo(ReticuleInfo*, Script_Radar_Blip_ReticuleDisplay_ARRAY*)
void Thing_RadarBlip::MoveReticuleInfo(ReticuleInfo* info, Script_Radar_Blip_ReticuleDisplay_ARRAY* displays)
{
    for (u16 i = 0; i < displays->m_count; i++) {
        u32 views = m_pThingManager->m_pViewManager->GetTotalCameras();
        ReticuleInfo* r = &info[i];
        if ((r->m_frameTimer += ((u16)g_iDeltaTimeMS)) > displays->m_displays[i].m_frameTime) do {
            r->m_frameTimer -= displays->m_displays[i].m_frameTime;
            r->m_frame++;
            if (r->m_frame > displays->m_displays[i].m_lastFrame)
                r->m_frame = displays->m_displays[i].m_firstFrame;
        } while (r->m_frameTimer > displays->m_displays[i].m_frameTime);
        for (u32 n = 0; n < views; n++)
            if (r->m_fade[n] > 0)
                r->m_fade[n] -= g_iDeltaTimeMS;
        r->m_recheck -= g_iDeltaTimeMS;
        if (r->m_recheck <= 0) {
            u32 prev = r->m_visible;
            r->m_visible = 0;
            for (u32 v = 0; v < views; v++) {
                if (!displays->m_displays[i].m_needVisible && !displays->m_displays[i].m_needHidden) {
                    r->m_visible |= 1 << v;
                    info[i].m_fade[v] = 0;
                } else {
                    Vector eye;
                    eye = Singleton<Gfx::GFX_Base>::pSingleton->GetCameraPosition((Gfx::ViewIndex)(views > 1 ? (u8)(v + 1) : (u8)v));
                    Collisions_Process* c = m_pThingManager->m_pCollisions;
                    if (c->IsTargetInLineOfSight(&eye, (Vector*)GetMatrix()->m[3], 1, 0)) {
                        r->m_visible |= 1 << v;
                        if (displays->m_displays[i].m_needVisible)
                            info[i].m_fade[v] = 0;
                        else if (!(prev & (1 << v)))
                            info[i].m_fade[v] = 800;
                    } else {
                        if (displays->m_displays[i].m_needHidden)
                            info[i].m_fade[v] = 0;
                        else if (prev & (1 << v))
                            info[i].m_fade[v] = 800;
                    }
                }
            }
            r->m_recheck = RandomAdd_s32(500, 250);
        }
    }
}

#if defined(_MSC_VER) && !defined(__clang__)
inline void Set(Vector2& v, float x, float y) { v.x = x; v.y = y; }
#else
inline void SetVector2(Vector2& v, float x, float y) { v.x = x; v.y = y; }
#endif
struct __declspec(align(16)) ScreenRect { float x0, y0, x1, y1; };
struct QuadVertex { float x, y, u, v; void SetUV(float u_, float v_) { u = u_; v = v_; } };
struct ShadedVertex { float x, y, u, v; u32 c; u32 pad; void SetUV(float u_, float v_) { u = u_; v = v_; } void Set(float x_, float y_) { x = x_; y = y_; } };
struct DisplayView { u32 m_0; u32 m_4; };
#if defined(_MSC_VER) && !defined(__clang__)
__declspec(noinline) inline Gfx::ViewIndex Gfx::GFX_Base::GetCurrentViewport() { return (ViewIndex)((DisplayView*)m_pDisplay)->m_4; }
#endif
namespace Gfx { struct Text
{
    u32 m_0;
    u32 m_font;
    u32 m_8;
    u32 m_blend;
    u32 m_view;
    u32 m_14, m_18, m_1c;
    int m_size;
    u32 m_24;
    float m_sx;
    float m_sy;
    u32 m_30, m_34, m_38, m_3c;
    float m_x;
    float m_y;
    u32 m_48, m_4c;
    Text(bool screen);
    float Print(const char* s) const;
}; }
static __forceinline bool IsBlocked(Script_Radar_Blip_ReticuleDisplay_ARRAY* info, ReticuleInfo* st, u32 j, u32 i)
{
    return (info->m_displays[j].m_needVisible && !(st[j].m_visible & (1 << i)))
        || (info->m_displays[j].m_needHidden && (st[j].m_visible & (1 << i)));
}
static __forceinline u16 FindDisplay(Script_Radar_Blip_ReticuleDisplay_ARRAY* info, float dist)
{
    u16 k;
    u32 n = info->m_count;
    for (k = 0; k < n; k++) {
        if (dist > info->m_displays[k].m_d0 && dist < info->m_displays[k].m_d3)
            break;
    }
    return k;
}

static __forceinline void Pick(Thing_RadarBlip* blip, u32 i, float dist, Script_Radar_Blip_ReticuleDisplay_ARRAY*& info, ReticuleInfo*& st, u8& mode, u8& alt)
{
    ReticuleRef h = blip->m_script->Ref();
    if (h->m_second && (blip->m_edgeMask & (1 << i)) && h->m_kind == 2) {
        info = blip->m_script->Ref()->m_second;
        st = &blip->m_reticuleInfo[2];
        mode = info->m_mode;
        alt = 1;
        if (FindDisplay(info, dist) >= info->m_count) {
            info = blip->m_script->Ref().Get();
            st = blip->m_reticuleInfo;
            alt = 0;
            mode = info->m_mode;
        }
    } else {
        info = blip->m_script->Ref().Get();
        st = blip->m_reticuleInfo;
        mode = info->m_mode;
        if (info->m_second) {
            if (FindDisplay(info, dist) >= info->m_count) {
                info = blip->m_script->Ref()->m_second;
                st = &blip->m_reticuleInfo[2];
                alt = 1;
                mode = info->m_mode;
            }
        }
    }
}

// FUNCTION: PMR 0x0048BE00 // PSP: Thing_RadarBlip::DrawReticule() // STANDIN: 16 dead for(z<0) loops in front of Pick
void Thing_RadarBlip::DrawReticule()
{
    if (!m_script->m_on || !m_script->m_reticule || !m_showReticule || !m_pThingManager->m_pViewManager)
        return;
    if (m_pThingManager->m_pGameSettings->IsGamePaused())
        return;
    if (!m_pThingManager->m_pGameSettings->GetCodeVariable(0x19B, 0, 0, 0, 0))
        return;
        Player_Base* owner = m_pPlayer;
    Vector pos;
    pos.Add(m_pos, m_offset);
    u32 count = m_pThingManager->m_pViewManager->GetTotalCameras();
    u32 saved = Singleton<Gfx::GFX_Base>::pSingleton->GetCurrentViewport();
    u32 cur = saved;
    for (u32 i = 0; i < count; i++) {
        u32 v = count > 1 ? i + 1 : i;
        u8 alt = 0;
        if (owner && !owner->m_remote && owner->GetPlayerHuman() && owner->m_playerNum == (int)(i + 1))
            continue;
        if (cur != v) {
            Singleton<Gfx::GFX_Base>::pSingleton->SetCurrentViewport((Gfx::ViewIndex)v);
            cur = v;
        }
        if (m_script->m_reticule->m_facing) {
            Vector fwd, side, up;
            Singleton<Gfx::GFX_Base>::pSingleton->GetCameraOrientation((Gfx::ViewIndex)v, &fwd, &side, &up);
            if (DotProduct(m_direction, fwd) > 0.0f)
                continue;
        }
        float dist = Singleton<Gfx::GFX_Base>::pSingleton->GetCameraPosition((Gfx::ViewIndex)v).Distance(pos);
        Script_Radar_Blip_ReticuleDisplay_ARRAY* info;
        ReticuleInfo* st;
        u8 mode;
        for (int z0 = 0; z0 < 0; z0++) m_showReticule++; for (int z1 = 0; z1 < 0; z1++) m_showReticule++; for (int z2 = 0; z2 < 0; z2++) m_showReticule++; for (int z3 = 0; z3 < 0; z3++) m_showReticule++;
        for (int z4 = 0; z4 < 0; z4++) m_showReticule++; for (int z5 = 0; z5 < 0; z5++) m_showReticule++; for (int z6 = 0; z6 < 0; z6++) m_showReticule++; for (int z7 = 0; z7 < 0; z7++) m_showReticule++;
        for (int z8 = 0; z8 < 0; z8++) m_showReticule++; for (int z9 = 0; z9 < 0; z9++) m_showReticule++; for (int z10 = 0; z10 < 0; z10++) m_showReticule++; for (int z11 = 0; z11 < 0; z11++) m_showReticule++;
        for (int z12 = 0; z12 < 0; z12++) m_showReticule++; for (int z13 = 0; z13 < 0; z13++) m_showReticule++; for (int z14 = 0; z14 < 0; z14++) m_showReticule++; for (int z15 = 0; z15 < 0; z15++) m_showReticule++;
        Pick(this, i, dist, info, st, mode, alt);
        if (mode == 1 && m_selected[i] != -1) {
            s16 s = m_selected[i];
            if (s >= (s16)info->m_count
                || (st[s].m_fade[i] <= 0 && IsBlocked(info, st, s, i))
                || dist <= info->m_displays[s].m_d0 || dist >= info->m_displays[s].m_d3)
                m_selected[i] = -1;
        }
        for (u16 j = 0; j < info->m_count; j++) {
            if (m_selected[i] != -1 && mode == 1 && m_selected[i] != j)
                continue;
            int* timer = &st[j].m_fade[i];
            if (*timer <= 0 && IsBlocked(info, st, j, i))
                continue;
            if (dist <= info->m_displays[j].m_d0 || dist >= info->m_displays[j].m_d3)
                continue;
            m_selected[i] = j;
            ReticuleColor color = *info->m_displays[j].m_color;
            float fade = 1.0f;
            float scale = 1.0f;
            float aspect = Singleton<Gfx::GFX_Base>::pSingleton->GetViewportRelativeAspect();
            Vector2 half;
            half.x = info->m_displays[j].m_size;
            if (dist < info->m_displays[j].m_d1) {
                fade = (dist - info->m_displays[j].m_d0) / (info->m_displays[j].m_d1 - info->m_displays[j].m_d0);
            } else if (dist > info->m_displays[j].m_d2) {
                fade = (info->m_displays[j].m_d3 - dist) / (info->m_displays[j].m_d3 - info->m_displays[j].m_d2);
                half.x *= 0.5f; half.x *= fade + 1.0f;
                scale = half.x / info->m_displays[j].m_size;
            } else if ((info->m_displays[j].m_needVisible && !(st[j].m_visible & (1 << i))) || (info->m_displays[j].m_needHidden && (st[j].m_visible & (1 << i)))) {
                fade = (float)*timer * 0.00125f;
            }
            if (info->m_displays[j].m_blend == 5) {
                color.a = (u8)((float)color.a * fade);
            } else {
                color.r = (u8)((float)color.r * fade);
                color.g = (u8)((float)color.g * fade);
                color.b = (u8)((float)color.b * fade);
            }
            half.x = half.x * 0.5f;
            half.y = half.x * aspect;
            Vector scr;
            Singleton<Gfx::GFX_Base>::pSingleton->WorldToProjectedSpace(pos, &scr);
            if (!m_script->m_reticule->m_flat) {
                if (scr.z < 0.0f || scr.x < -scr.z || scr.x > scr.z || scr.y < -scr.z || scr.y > scr.z) {
                    float m = fabsf(scr.z / scr.x);
                    float m2 = fabsf(scr.z / scr.y);
                    if (!(m < m2))
                        m = m2;
                    scr.x = scr.x * m;
                    scr.y = m * scr.y;
                    if (scr.z < 0.0f)
                        scr.z = -scr.z;
                }
            }
            Vector2 p;
            Singleton<Gfx::GFX_Base>::pSingleton->ProjectedTo2DSpace(scr, &p);
            if (m_script->m_reticule->m_flat) {
                if (scr.z < 0.0f) {
                    p.y = 480.0f;
                    p.x = 640.0f - p.x;
                } else if (-scr.z > scr.x || scr.x > scr.z) {
                    float t = 1.0f - fabsf(scr.z / scr.x);
                    p.y = (480.0f - p.y) * t * t + p.y;
                }
            }
            Vector2 lo;
            Vector2 hi;
            lo.Sub(p, half);
            hi.Add(p, half);
            ScreenRect sr;
            Singleton<Gfx::GFX_Base>::pSingleton->GetInterfaceRect((Vector*)&sr);
            u8 side = 0;
            u8 bit = (u8)(1 << i);
            m_edgeMask &= ~bit;
            if (lo.x < sr.x0) {
                hi.x += sr.x0 - lo.x;
                lo.x = sr.x0;
                side = 1;
                m_edgeMask |= 1 << i;
            } else if (hi.x > sr.x1) {
                lo.x -= hi.x - sr.x1;
                hi.x = sr.x1;
                side = 2;
                m_edgeMask |= 1 << i;
            }
            if (lo.y < sr.y0) {
                hi.y += sr.y0 - lo.y;
                lo.y = sr.y0;
                side = 3;
                m_edgeMask |= bit;
            } else if (hi.y > sr.y1) {
                lo.y -= hi.y - sr.y1;
                hi.y = sr.y1;
                side = 4;
                m_edgeMask |= bit;
            }
            // Drawn when the icon is unclamped (near set) or clamped and not suppressed (alternate set).
            if ((alt == 0 && !(m_edgeMask & (1 << i)))
                || (alt == 1 && (m_edgeMask & (1 << i)) && !m_pThingManager->m_pGameSettings->GetCodeVariable(0x198, 0, 0, 0, 0))) {
                QuadVertex* q = (QuadVertex*)Singleton<Gfx::GFX_Base>::pSingleton->CreateQuadFlat(1, info->m_displays[j].m_tex, (Color&)color, (Gfx::BlendMode)info->m_displays[j].m_blend, 10, 0);
                q[0].x = lo.x;
                q[0].y = lo.y;
#if defined(_MSC_VER) && !defined(__clang__)
                Set(*(Vector2*)&q[1], hi.x, lo.y);
#else
                SetVector2(*(Vector2*)&q[1], hi.x, lo.y);
#endif
                q[2].x = hi.x;
                q[2].y = hi.y;
#if defined(_MSC_VER) && !defined(__clang__)
                Set(*(Vector2*)&q[3], lo.x, hi.y);
#else
                SetVector2(*(Vector2*)&q[3], lo.x, hi.y);
#endif
                p.Add(lo, half);
                ReticuleInfo* e = &st[j];
                float tu = (float)(e->m_frame & 3) * 0.25f;
                float tv = (float)(e->m_frame >> 2) * 0.25f;
                u8 sd = !info->m_displays[j].m_edge ? 2 : side;
                switch (sd) {
                case 1:
                    q[0].SetUV(tu + 0.25f, tv + 0.25f);
                    q[1].SetUV(tu, tv + 0.25f);
                    q[2].SetUV(tu, tv);
                    q[3].SetUV(tu + 0.25f, tv);
                    break;
                case 2:
                    q[0].SetUV(tu, tv);
                    q[1].SetUV(tu + 0.25f, tv);
                    q[2].SetUV(tu + 0.25f, tv + 0.25f);
                    q[3].SetUV(tu, tv + 0.25f);
                    break;
                case 3:
                    q[0].SetUV(tu + 0.25f, tv);
                    q[1].SetUV(tu + 0.25f, tv + 0.25f);
                    q[2].SetUV(tu, tv + 0.25f);
                    q[3].SetUV(tu, tv);
                    break;
                case 4:
                    q[0].SetUV(tu, 0.25f + tv);
                    q[1].SetUV(tu, tv);
                    q[2].SetUV(tu + 0.25f, tv);
                    q[3].SetUV(tu + 0.25f, 0.25f + tv);
                    break;
                default:
                    q[0].SetUV(tu, tv);
                    q[1].SetUV(tu + 0.25f, tv);
                    q[2].SetUV(tu + 0.25f, tv + 0.25f);
                    q[3].SetUV(tu, tv + 0.25f);
                    break;
                }
                Gfx::Text td(false);
                td.m_view = v;
                if (info->m_displays[j].m_hasDist) {
                    Script_Radar_Blip_ReticuleDisplay* it = &info->m_displays[j];
                    color = *it->m_dist->m_color;
                    color.a = (u8)((float)color.a * fade);
                    Singleton<Gfx::GFX_Base>::pSingleton->SetTextColor((Color&)color);
                    char buf[52];
                    sprintf(buf, "%d", (int)dist);
                    Script_Radar_Blip_Label*& dl = info->m_displays[j].m_dist;
                    td.m_x = (float)dl->m_x + p.x;
                    td.m_y = (float)dl->m_y * aspect * scale + p.y;
                    td.m_sx = dl->m_sx;
                    td.m_sy = aspect * dl->m_sy;
                    td.m_font = e->m_font;
                    td.m_size = (int)*dl->m_font->m_size;
                    td.m_blend = dl->m_blend;
                    td.Print(buf);
                }
                if (info->m_displays[j].m_hasTag && owner) {
                    char tag[3];
                    char n = (char)owner->m_playerNum;
                    tag[0] = 'P';
                    tag[1] = n + '0';
                    tag[2] = 0;
                    if (info->m_displays[j].m_tag->m_count) {
                        color = info->m_displays[j].m_tag->m_colors[0];
                        if (info->m_displays[j].m_tag->m_count > (u32)n)
                            color = info->m_displays[j].m_tag->m_colors[n];
                        color.a = (u8)((float)color.a * fade);
                        Singleton<Gfx::GFX_Base>::pSingleton->SetTextColor((Color&)color);
                        Script_Radar_Blip_Label*& tl = info->m_displays[j].m_tag;
                        td.m_x = (float)tl->m_x + p.x;
                        td.m_y = (float)tl->m_y * aspect * scale + p.y;
                        td.m_sx = tl->m_sx;
                        td.m_sy = aspect * tl->m_sy;
                        td.m_font = e->m_font3;
                        td.m_size = (int)*tl->m_font->m_size;
                        td.m_blend = tl->m_blend;
                        td.Print(tag);
                    }
                }
                if (m_alpha != 0.0f) {
                    switch (info->m_displays[j].m_extra) {
                    case 2:
                        if (owner && owner->m_thing) {
                            Script_Radar_Blip_Label* l = m_script->m_reticule->m_displays[j].m_pct;
                            color = *l->m_color;
                            ReticuleColor c;
                            c.r = color.r;
                            c.g = color.g;
                            c.b = color.b;
                            c.a = (u8)((float)color.a * m_alpha * fade);
                            Singleton<Gfx::GFX_Base>::pSingleton->SetTextColor((Color&)c);
                            char buf[52];
                            sprintf(buf, "%d", (int)(m_healthRatio * 100.0f));
                            td.m_font = e->m_font2;
                            td.m_blend = info->m_displays[j].m_dist->m_blend;
                            td.m_size = (int)*l->m_font->m_size;
                            td.m_sx = l->m_sx;
                            td.m_sy = aspect * l->m_sy;
                            Singleton<Gfx::GFX_Base>::pSingleton->GetPrintRect(buf, td.m_font, (float)td.m_size, &td.m_x, &td.m_y);
                            td.m_x = td.m_x * (l->m_sx * 0.5f);
                            td.m_x = (float)l->m_x + p.x - td.m_x;
                            td.m_y = (float)l->m_y * aspect + p.y;
                            td.Print(buf);
                        }
                        break;
                    case 1: {
                        Script_Radar_Blip_Bar* b = m_script->m_reticule->m_displays[j].m_bar;
                        float h = (float)b->m_h * aspect;
                        float w = (float)b->m_w;
                        p.x = ((float)b->m_x - (float)b->m_w * 0.5f) + p.x;
                        p.y = p.y - ((float)b->m_y * aspect * scale - h * 0.5f);
                        color = *b->m_back;
                        color.a = (u8)((float)color.a * m_alpha * fade);
                        ShadedVertex* q = (ShadedVertex*)Singleton<Gfx::GFX_Base>::pSingleton->CreateQuadShaded(2, b->m_tex, (Gfx::BlendMode)b->m_blend, 10, 0);
                        q[0].Set(p.x, p.y);
                        q[1].Set(w + p.x, p.y);
                        q[2].Set(w + p.x, h + p.y);
                        q[3].Set(p.x, h + p.y);
                        q[0].SetUV(0.0f, 0.0f);
                        q[1].SetUV(1.0f, 0.0f);
                        q[2].SetUV(1.0f, 1.0f);
                        q[3].SetUV(0.0f, 1.0f);
                        q[0].c = q[1].c = q[2].c = q[3].c = color.v;
                        if (!b->m_vertical) {
                            float fw = (float)b->m_w * m_healthRatio;
                            color = *b->m_fill;
                            color.a = (u8)((float)color.a * m_alpha * fade);
                            q[4].Set(fw + p.x, p.y);
                            q[5].Set((float)b->m_w + p.x, p.y);
                            q[6].Set((float)b->m_w + p.x, h + p.y);
                            q[7].Set(fw + p.x, h + p.y);
                            q[4].SetUV(m_healthRatio, 0.0f);
                            q[5].SetUV(1.0f, 0.0f);
                            q[6].SetUV(1.0f, 1.0f);
                            q[7].SetUV(m_healthRatio, 1.0f);
                        } else {
                            float fh = (1.0f - m_healthRatio) * (float)b->m_h;
                            color = *b->m_fill;
                            color.a = (u8)((float)color.a * m_alpha * fade);
                            q[4].Set(p.x, p.y);
                            q[5].Set(w + p.x, p.y);
                            q[6].Set(w + p.x, p.y + fh);
                            q[7].Set(p.x, fh + p.y);
                            q[4].SetUV(0.0f, 0.0f);
                            q[5].SetUV(1.0f, 0.0f);
                            q[6].SetUV(1.0f, 1.0f - m_healthRatio);
                            q[7].SetUV(0.0f, 1.0f - m_healthRatio);
                        }
                        q[4].c = q[5].c = q[6].c = q[7].c = color.v;
                        break;
                    }
                    }
                }
            }
        }
    }
    if (cur != saved)
        Singleton<Gfx::GFX_Base>::pSingleton->SetCurrentViewport((Gfx::ViewIndex)saved);
}

// FUNCTION: PMR 0x0048D180 // PSP: Thing_RadarBlip::ChangeScript(Script_Radar_Blip*)
void Thing_RadarBlip::ChangeScript(Script_Radar_Blip* script)
{
    if (!script)
        script = m_defaultScript;
    if (script != m_script)
    {
        if (m_script && m_script->m_reticule)
        {
            ReleaseReticuleInfo(m_reticuleInfo, m_script->m_reticule);
            Script_Radar_Blip_ReticuleDisplay_ARRAY* displays = m_script->m_reticule;
            if (displays->m_kind == 2)
                ReleaseReticuleInfo(&m_reticuleInfo[2], displays->m_second);
        }
        m_script = script;
        m_timerA = 0;
        m_timerA2 = 0;
        m_timerB = 0;
        if (script->m_partA)
        {
            m_frameA = script->m_partA->m_first;
            m_frameA2 = script->m_partA->m_first2;
        }
        if (script->m_partB)
            m_frameB = script->m_partB->m_first;
        if (!script->m_on)
            m_thingFlags |= 8;
        else
            m_thingFlags &= ~8;
        if (script->m_reticule)
        {
            memset(m_selected, 0xFF, sizeof(m_selected));
            m_edgeMask = 0;
            InitReticuleInfo(m_reticuleInfo, m_script->m_reticule);
            Script_Radar_Blip_ReticuleDisplay_ARRAY* displays = m_script->m_reticule;
            if (displays->m_kind == 2)
                InitReticuleInfo(&m_reticuleInfo[2], displays->m_second);
        }
    }
}

// FUNCTION: PMR 0x0048D2A0 // PSP: Thing_RadarBlip::Init_Internal(void*)
char Thing_RadarBlip::Init_Internal(void* data)
{
    RadarBlip_InitData* init = (RadarBlip_InitData*)data;
    *(Vector*)GetMatrix()->m[3] = init->m_pos;
    m_defaultScript = init->m_defaultScript;
    m_script = 0;
    m_healthRatio = 1.0f;
    m_fadeTime = 1000000000;
    m_alpha = 1.0f;
    u8 shown = true;
    Thing_Base* parent = m_pParent;
    if (parent)
    {
        u32 id = parent->m_d0;
        Tiles_Process* tiles = m_pThingManager->m_pTiles;
        WGX_TileBase* tile = tiles->GetTileByID(parent->GetWorldTileType(), id);
        if (tile)
            shown = (tile->m_flags >> 3) & 1;
    }
    m_showA = shown;
    m_showB = shown;
    m_showReticule = shown;
    SetPlayer(init->m_player);
    ChangeScript(0);
    return true;
}

// FUNCTION: PMR 0x0048D350 // PSP: Thing_RadarBlip::Move_Internal(char)
void Thing_RadarBlip::Move_Internal(char a)
{
    if (a)
        return;
    if (!m_showA && !m_showB && !m_showReticule)
        return;
    Player_Base* player = m_pPlayer;
    Script_Radar_Blip* s = m_script;
    if (s->m_partB && m_showB)
    {
        m_timerB += ((u16)g_iDeltaTimeMS);
        while (m_timerB > m_script->m_partB->m_frameTime) {
            m_timerB -= s->m_partB->m_frameTime;
            m_frameB++;
            if (m_frameB > s->m_partB->m_last)
                m_frameB = s->m_partB->m_first;
        }
    }
    if (s->m_partA && m_showA)
    {
        m_timerA += ((u16)g_iDeltaTimeMS);
        while (m_timerA > m_script->m_partA->m_frameTime) {
            m_timerA -= s->m_partA->m_frameTime;
            m_frameA++;
            if (m_frameA > s->m_partA->m_last)
                m_frameA = s->m_partA->m_first;
        }
        m_timerA2 += ((u16)g_iDeltaTimeMS);
        while (m_timerA2 > m_script->m_partA->m_frameTime2) {
            m_timerA2 -= s->m_partA->m_frameTime2;
            m_frameA2++;
            if (m_frameA2 > s->m_partA->m_last2)
                m_frameA2 = s->m_partA->m_first2;
        }
    }
    if (s->m_reticule && m_showReticule)
    {
        if (s->m_reticule->m_fade)
        {
            m_fadeTime += g_iDeltaTimeMS;
            if (m_fadeTime > 1000000000)
                m_fadeTime = 1000000000;
            ReticuleFade* f = s->m_reticule->m_fadeTimes;
            if (f->m_in && m_fadeTime < f->m_in)
                m_alpha = (float)m_fadeTime / f->m_in;
            else if (m_fadeTime <= s->m_reticule->m_fadeTimes->m_in + s->m_reticule->m_fadeTimes->m_hold)
                m_alpha = 1.0f;
            else if (f->m_out && m_fadeTime <= s->m_reticule->m_fadeTimes->m_in + s->m_reticule->m_fadeTimes->m_hold + s->m_reticule->m_fadeTimes->m_out)
                m_alpha = 1.0f - (float)(m_fadeTime - s->m_reticule->m_fadeTimes->m_hold - s->m_reticule->m_fadeTimes->m_in) / s->m_reticule->m_fadeTimes->m_out;
            else
                m_alpha = 0.0f;
        }
        MoveReticuleInfo(m_reticuleInfo, s->m_reticule);
        if (m_script->m_reticule->m_kind == 2)
            MoveReticuleInfo(&m_reticuleInfo[2], m_script->m_reticule->m_second);
    }
    m_pos = *(Vector*)GetMatrix()->m[3];
    Thing_Base* thing;
    if (player && (thing = player->m_thing) != 0)
        m_heading = 1.5707964f - atan2(thing->GetMatrix()->m[2][0], thing->GetMatrix()->m[2][2]);
    else
        m_heading = 0.0f;
}

// FUNCTION: PMR 0x0048D660 // PSP: Thing_RadarBlip::SlaveChangeMode_RadarBlip(unsigned char, Script_Radar_Blip*)
void Thing_RadarBlip::SlaveChangeMode_RadarBlip(u8 mode, Script_Radar_Blip* blip)
{
    switch (mode)
    {
    case 0:
        m_showA = false;
        m_showB = false;
        m_showReticule = false;
        break;
    case 1:
        m_showA = true;
        m_showB = true;
        m_showReticule = true;
        break;
    case 2:
        ChangeScript(blip);
        break;
    }
    Thing_Base::SlaveChangeMode_RadarBlip(mode, blip);
}

#if !defined(_MSC_VER)
#include <stddef.h>
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(sizeof(void*) != 8 || (offsetof(Thing_RadarBlip, m_script) == 0x178 && offsetof(Thing_RadarBlip, m_showReticule) == 0x26E
              && sizeof(Thing_RadarBlip) == 0x290), "native Thing_RadarBlip: update script_00454370.cpp's view");
#pragma clang diagnostic pop
#endif

#include "pmr/ViewSize.h"
#if !defined(_MSC_VER)
static_assert(sizeof(Thing_RadarBlip) == PMR_SIZEOF_Thing_RadarBlip, "Thing_RadarBlip differs from pmr/ViewSize.h");
#endif
