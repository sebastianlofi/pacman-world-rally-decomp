#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/Matrix.h"
#include <math.h>
#include "pmr/Singleton.h"
#include "pmr/GFX_Base.h"
#include "pmr/Color.h"
#include "pmr/ThingManager_Process.h"

#if !defined(_MSC_VER)
extern "C"
#endif
bool Timer_Interrupt163();
struct FxQuad { float x, y, size, angle; };
namespace Gfx { struct Sprite { Vector3 pos; float size; float angle; Color color; u8 pad18[4]; u16 texture; u8 pad1e; u8 flags; }; }
struct PMR_VIEW_ALIGN16 FxHit { u8 pad[PMR_SIZEOF_CollisionInfo]; };
class Collisions_Process { public: bool RayHitsTerrainAndObjects(u32 mask, const Vector* from, const Vector* dir, float* frac, FxHit* hit, u32 b, bool c); };
struct FxRange { float m_near, m_far; };
struct FxCone { Vector m_axis; float m_angle; };
struct FxDef
{
    u8 m_0;
    u8 m_kind;
    u8 m_2;
    u8 m_blend;
    u8 pad4[4];
    FxRange* m_range;
    u8 padc[4];
    u32* m_tex;
    u8 pad14[4];
    u8 m_occlude;
    u8 m_19;
    u8 m_enabled;
    u8 m_1b;
    FxCone* m_cone;
    u32 m_20;
    float* m_24;
    u32 m_28;
    float* m_2c;
    u8 pad30[4];
    ::Color* m_color;
    ::Color GetColor() const { return *m_color; }
};
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(FxDef, m_occlude) == 0x24 && __builtin_offsetof(FxDef, m_enabled) == 0x26 && __builtin_offsetof(FxDef, m_cone) == 0x28
              && __builtin_offsetof(FxDef, m_color) == 0x58), "FxDef = the translated Script_Attach natively");
#endif
struct FxItem
{
    u8 m_type;
    u8 pad1[PMR_VIEW_SIZE(3, 0x7)];
    FxDef* m_def;
    u8 pad8[PMR_VIEW_SIZE(8, 0xC)];
    Vector m_pos;
    u8 pad20[PMR_VIEW_SIZE(0x20, 0x20)];
};
struct FxList { u32 m_count; FxItem* m_items; };
class Thing_Base
{
public:
    virtual void V0(); virtual void V1();
    virtual Matrix* GetMatrix();
    u8 pad4[PMR_VIEW_SIZE(0x14, 0x28)];
    ThingManager_Process* m_18;
    u8 pad1c[PMR_VIEW_SIZE(0x30 - 0x1C, 0x24)];
    u32 m_30;
    u8 pad34[0x44 - 0x34];
    u32 m_44;
    void DrawStatelessSlaves(FxList* fx);
};

// FUNCTION: PMR 0x00439100 // PSP: Thing_Base::DrawStatelessSlaves(Script_Slave_ARRAY*)
void Thing_Base::DrawStatelessSlaves(FxList* fx)
{
    int idx = -1;
    if ((u8)(m_30 >> 23) & 1) {
        Vector cam;
        const Vector* view = &Singleton<Gfx::GFX_Base>::pSingleton->GetCameraPosition();
        cam = *view;
        for (u32 i = 0; i < fx->m_count; i++) {
            FxItem* it = &fx->m_items[i];
            if (it->m_type != 6)
                continue;
            FxDef* def = it->m_def;
            if (!def->m_enabled)
                continue;
            float a = 0.0f;
            float b = 1.0f;
            if (def->m_20)
                a = *def->m_24;
            if (def->m_28)
                b = *def->m_2c;
            switch (def->m_kind) {
            case 1: {
                idx++;
                float near = def->m_range->m_near;
                float k = *def->m_2c * 0.5f;
                Vector wpos;
                Vector scr;
                Vector dir;
                float frac;
                FxHit hit;
                float depth;
                if (def->m_occlude && Timer_Interrupt163()) {
                    frac = 1.0f;
                    dir.Sub(wpos, cam);
                    m_30 |= 0x1000;
                    wpos.Transform(it->m_pos, *GetMatrix());
                    wpos.w = 1.0f;
                    Singleton<Gfx::GFX_Base>::pSingleton->WorldTo2DSpace(wpos, &scr);
                    depth = scr.w;
                    if (scr.w > 0.0f && scr.w < def->m_range->m_far && scr.x > -k && k + 640.0f > scr.x
                        && scr.y > -k && k + 480.0f > scr.y) {
                        Collisions_Process* coll = m_18->m_pCollisions;
                        if (coll) {
                            u32 mask = m_18->GetDOMMaskDefault(1);
                            if (coll->RayHitsTerrainAndObjects(mask, &cam, &dir, &frac, &hit, 0, 0)) {
                                m_44 &= ~(1 << idx);
                                continue;
                            } else {
                                m_44 |= 1 << idx;
                                m_30 &= ~0x1000;
                            }
                        }
                    }
                } else {
                    if (!(m_44 & (1 << idx)))
                        continue;
                    wpos.Transform(it->m_pos, *GetMatrix());
                    wpos.w = 1.0f;
                    Singleton<Gfx::GFX_Base>::pSingleton->WorldTo2DSpace(wpos, &scr);
                    depth = scr.w;
                    if (scr.w < 0.0f || scr.w > def->m_range->m_far || scr.x < -k || k + 640.0f < scr.x
                        || scr.y < -k || k + 480.0f < scr.y)
                        continue;
                }
                Color col;
                float f;
                if (def->m_cone) {
                    Vector to;
                    to.Sub(wpos, cam);
                    to.Normalize();
                    Vector axis;
                    FxCone* cone = def->m_cone;
                    axis.TransformOrientation(cone->m_axis, *GetMatrix());
                    float d = DotProduct(axis, to);
                    d = -d;
                    col = *def->m_color;
                    float c = cosf(def->m_cone->m_angle * 0.017453292f);
                    if (d < c)
                        continue;
                    f = (d - c) / (1.0f - c);
                    if (depth > near)
                        f *= 1.0f - (depth - def->m_range->m_near) / (def->m_range->m_far - def->m_range->m_near);
                    if (def->m_blend == 5) {
                        col.a = (u8)(def->m_color->a * f);
                    } else {
                        col.r = (u8)(def->m_color->r * f);
                        col.g = (u8)(def->m_color->g * f);
                        col.b = (u8)(def->m_color->b * f);
                    }
                } else {
                    Color plain;
                    plain = *def->m_color;
                    if (depth > near) {
                        f = 1.0f - (depth - def->m_range->m_near) / (def->m_range->m_far - def->m_range->m_near);
                        if (def->m_blend == 5) {
                            plain.a = (u8)(def->m_color->a * f);
                        } else {
                            plain.r = (u8)(def->m_color->r * f);
                            plain.g = (u8)(def->m_color->g * f);
                            plain.b = (u8)(def->m_color->b * f);
                        }
                    }
                    FxQuad* q = (FxQuad*)Singleton<Gfx::GFX_Base>::pSingleton->CreateSpriteRotated(1, *def->m_tex, plain, (Gfx::BlendMode)def->m_blend, 10, false);
                    q->x = scr.x;
                    q->y = scr.y;
                    q->size = *def->m_2c;
                    q->angle = *def->m_24;
                    break;
                }
                FxQuad* q = (FxQuad*)Singleton<Gfx::GFX_Base>::pSingleton->CreateSpriteRotated(1, *def->m_tex, col, (Gfx::BlendMode)def->m_blend, 10, false);
                q->x = scr.x;
                q->y = scr.y;
                q->size = *def->m_2c;
                q->angle = *def->m_24;
                break;
            }
            case 0: {
                Gfx::Sprite* l = Singleton<Gfx::GFX_Base>::pSingleton->Add3DSprite((u16)*def->m_tex);
                l->pos.Transform((const Vector3&)it->m_pos, *GetMatrix());
                l->size = b;
                l->angle = a;
                l->color = def->GetColor();
                l->flags = def->m_blend;
                l->pad1e = 0;
                break;
            }
            }
        }
    }
}
