#include "pmr/types.h"
#include "pmr/Singleton.h"
#include "pmr/ViewSize.h"

struct KColor
{
    union { struct { u8 r, g, b, a; }; u32 rgba; };
    KColor() {}
    KColor(u8 r_, u8 g_, u8 b_, u8 a_) { r = r_; g = g_; b = b_; a = a_; }
    KColor& operator=(const KColor& o) { rgba = o.rgba; return *this; }
};
struct KV3 { float x, y, z; };
struct __declspec(align(16)) KV4 { float x, y, z, w; };
struct P3
{
    float x, y, z;
    P3& operator=(const P3& o) { x = o.x; y = o.y; z = o.z; return *this; }
};
struct UV
{
    u32 u, v;
    UV& operator=(const UV& o) { u = o.u; v = o.v; return *this; }
};
struct DbgVtx
{
    P3 p; KColor c; UV t;
    void SetPos(const KV4& s) { p.x = s.x; p.y = s.y; p.z = s.z; }
};
struct DbgTri { DbgVtx v[3]; u16 m_48; u16 pad4a; u32 m_4c; };
class DbgDraw
{
public:
    void DrawLine(const void* a, const void* b, KColor c);
    DbgTri* AllocTri();
};
inline DbgTri* NewTri(u16 f) { DbgTri* t = ((DbgDraw*&)Singleton<Gfx::GFX_Base>::pSingleton)->AllocTri(); t->m_4c = 0; t->m_48 = f; return t; }

struct KPoly
{
    KV3 m_n;
    u32 pad0c;
    KV4* m_verts;
    u32 m_nverts;
    u16 m_mark;
    u8 pad1a[6];
};
struct KCell { u8 pad0[PMR_VIEW_SIZE(0x28, 0x30)]; u32* m_list; u32 m_count; };
struct KGrid
{
    float m_ox, m_oy, m_oz;
    u8 pad0c[0x14];
    KCell* m_cells;
    u32 pad24;
    float m_dx, m_dy, m_dz;
    u32 m_nx, m_ny, m_nz;
    u32* m_index;
    u32 pad44;
    u32 m_npolys;
    KPoly* m_polys;
    u8 pad50[PMR_VIEW_SIZE(8, 0x10)];
    u32 m_58;
};
struct KGridRef { u32 m_0; KGrid* m_grid; };
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(KCell, m_list) == 0x30 && __builtin_offsetof(KCell, m_count) == 0x38 && sizeof(KCell) == 0x40
              && __builtin_offsetof(KGrid, m_polys) == 0x58 && __builtin_offsetof(KGrid, m_58) == 0x70 && sizeof(KPoly) == 0x28), "w2's collision grid views natively");
#endif

class World_Process
{
public:
    u8 pad0[sizeof(void*) == 8 ? 0x1C : 0x18];
    u8 m_18;
    u8 pad19[sizeof(void*) == 8 ? 0x23 : 0x13];
    KGridRef* m_2c;
    KGrid* Grid() { return m_2c->m_grid; }
    void World_ClearSweep();
    void Draw(u32 flags, int cell, u32* list, u32 count);
};

// FUNCTION: PMR 0x0044AD70
void World_Process::Draw(u32 flags, int cell, u32* list, u32 count)
{
    if (!m_18 || !m_2c)
        return;
    KColor col(255, 255, 255, 255);
    u32 i;
    u32 j;
    KV4 a, b;
    if (cell >= (int)(Grid()->m_nz * Grid()->m_ny * Grid()->m_nx) || cell < 0)
        cell = 0;
    if (Grid()->m_58 == 1)
        return;
    World_ClearSweep();
    if (!(flags & 8)) {
        col.r = 255;
        col.g = 255;
        col.b = 255;
        for (i = 0; i < Grid()->m_npolys; i++) {
            KPoly* p = &Grid()->m_polys[i];
            if (p->m_mark != 1) {
                j = 0;
                u32 k = 1;
                for (; j < p->m_nverts; j++) {
                    if (k >= p->m_nverts)
                        k = 0;
                    ((DbgDraw*&)Singleton<Gfx::GFX_Base>::pSingleton)->DrawLine(&p->m_verts[j], &p->m_verts[k], col);
                    k++;
                }
            }
        }
    }
    if ((flags & 1) && cell >= 0) {
        KColor red(255, 0, 0, 255);
        KGrid* g = Grid();
        KCell* c = &g->m_cells[g->m_index[cell]];
        for (i = 0; i < c->m_count; i++) {
            KPoly* p = &Grid()->m_polys[c->m_list[i]];
            p->m_mark = 1;
            j = 0;
            u32 k = 1;
            for (; j < p->m_nverts; j++) {
                if (k >= p->m_nverts)
                    k = 0;
                ((DbgDraw*&)Singleton<Gfx::GFX_Base>::pSingleton)->DrawLine(&p->m_verts[j], &p->m_verts[k], red);
                k++;
            }
            if (flags & 0x10) {
                a.x = (p->m_verts[2].x + p->m_verts[1].x + p->m_verts[0].x) * 0.33333334f;
                a.y = (p->m_verts[2].y + p->m_verts[1].y + p->m_verts[0].y) * 0.33333334f;
                a.z = (p->m_verts[2].z + p->m_verts[1].z + p->m_verts[0].z) * 0.33333334f;
                b.x = p->m_n.x * 2.5f + a.x;
                b.y = p->m_n.y * 2.5f + a.y;
                b.z = p->m_n.z * 2.5f + a.z;
                ((DbgDraw*&)Singleton<Gfx::GFX_Base>::pSingleton)->DrawLine(&a, &b, red);
            }
        }
    }
    col.r = 0;
    col.g = 255;
    col.b = 0;
    col.a = 75;
    for (i = 0; i < count; i++) {
        if (!list)
            break;
        KPoly* p = &Grid()->m_polys[list[i]];
        p->m_mark = 1;
        col.a = 75;
        if (!(i & 1)) {
            col.r = 0;
            col.g = 255;
            col.b = 0;
        } else {
            col.r = 255;
            col.g = 0;
            col.b = 255;
        }
        for (u32 j = 2; j < p->m_nverts; j++) {
            DbgTri* t;
            t = NewTri(0xFFFF);
            t->v[0].SetPos(p->m_verts[0]);
            t->v[1].SetPos(p->m_verts[j - 1]);
            t->v[2].SetPos(p->m_verts[j]);
            t->v[0].c = t->v[1].c = t->v[2].c = col;
        }
    }
    if (flags & 4) {
        KColor bc(255, 255, 0, 75);
        u32 n = Grid()->m_nz * Grid()->m_nx;
        u32 iy = (u32)cell / n;
        u32 r = (u32)cell % n;
        u32 iz = r / Grid()->m_nx;
        u32 ix = r % Grid()->m_nx;
        float x = (float)ix * Grid()->m_dx + Grid()->m_ox;
        float y = (float)iy * Grid()->m_dy + Grid()->m_oy;
        float z = (float)iz * Grid()->m_dz;
        z += Grid()->m_oz;
        DbgVtx c[4];
        c[0].p.x = x; c[0].p.y = y; c[0].p.z = z; c[0].c = bc;
        c[1].p.x = x + Grid()->m_dx; c[1].p.y = y; c[1].p.z = z; c[1].c = bc;
        c[2].p.x = x; c[2].p.y = y; c[2].p.z = z + Grid()->m_dz; c[2].c = bc;
        c[3].p.x = x + Grid()->m_dx; c[3].p.y = y; c[3].p.z = z + Grid()->m_dz; c[3].c = bc;
        DbgTri* t;
        t = ((DbgDraw*&)Singleton<Gfx::GFX_Base>::pSingleton)->AllocTri();
        t->m_4c = 0; t->m_48 = 0xFFFF; t->v[0] = c[0]; t->v[1] = c[2]; t->v[2] = c[1];
        t = ((DbgDraw*&)Singleton<Gfx::GFX_Base>::pSingleton)->AllocTri();
        t->m_4c = 0; t->m_48 = 0; t->v[0] = c[1]; t->v[1] = c[2]; t->v[2] = c[3];
        t = ((DbgDraw*&)Singleton<Gfx::GFX_Base>::pSingleton)->AllocTri();
        t->m_4c = 0; t->m_48 = 0xFFFF; t->v[0] = c[0]; t->v[1] = c[2]; t->v[2] = c[1];
        t->v[0].p.y += Grid()->m_dy; t->v[1].p.y += Grid()->m_dy; t->v[2].p.y += Grid()->m_dy;
        t = ((DbgDraw*&)Singleton<Gfx::GFX_Base>::pSingleton)->AllocTri();
        t->m_4c = 0; t->m_48 = 0; t->v[0] = c[1]; t->v[1] = c[2]; t->v[2] = c[3];
        t->v[0].p.y += Grid()->m_dy; t->v[1].p.y += Grid()->m_dy; t->v[2].p.y += Grid()->m_dy;
        t = ((DbgDraw*&)Singleton<Gfx::GFX_Base>::pSingleton)->AllocTri();
        t->m_4c = 0; t->m_48 = 0xFFFF; t->v[0] = c[0]; t->v[1] = c[1]; t->v[2] = c[1];
        t->v[2].p.y += Grid()->m_dy;
        t = ((DbgDraw*&)Singleton<Gfx::GFX_Base>::pSingleton)->AllocTri();
        t->m_4c = 0; t->m_48 = 0; t->v[0] = c[1]; t->v[1] = c[0]; t->v[2] = c[0];
        t->v[0].p.y += Grid()->m_dy; t->v[1].p.y += Grid()->m_dy;
        t = ((DbgDraw*&)Singleton<Gfx::GFX_Base>::pSingleton)->AllocTri();
        t->m_4c = 0; t->m_48 = 0xFFFF; t->v[0] = c[2]; t->v[1] = c[3]; t->v[2] = c[3];
        t->v[2].p.y += Grid()->m_dy;
        t = ((DbgDraw*&)Singleton<Gfx::GFX_Base>::pSingleton)->AllocTri();
        t->m_4c = 0; t->m_48 = 0; t->v[0] = c[3]; t->v[1] = c[2]; t->v[2] = c[2];
        t->v[0].p.y += Grid()->m_dy; t->v[1].p.y += Grid()->m_dy;
        t = ((DbgDraw*&)Singleton<Gfx::GFX_Base>::pSingleton)->AllocTri();
        t->m_4c = 0; t->m_48 = 0xFFFF; t->v[0] = c[1]; t->v[1] = c[3]; t->v[2] = c[3];
        t->v[2].p.y += Grid()->m_dy;
        t = ((DbgDraw*&)Singleton<Gfx::GFX_Base>::pSingleton)->AllocTri();
        t->m_4c = 0; t->m_48 = 0xFFFF; t->v[0] = c[3]; t->v[1] = c[1]; t->v[2] = c[1];
        t->v[0].p.y += Grid()->m_dy; t->v[1].p.y += Grid()->m_dy;
        t = ((DbgDraw*&)Singleton<Gfx::GFX_Base>::pSingleton)->AllocTri();
        t->m_4c = 0; t->m_48 = 0xFFFF; t->v[0] = c[0]; t->v[1] = c[2]; t->v[2] = c[2];
        t->v[2].p.y += Grid()->m_dy;
        t = ((DbgDraw*&)Singleton<Gfx::GFX_Base>::pSingleton)->AllocTri();
        t->m_4c = 0; t->m_48 = 0xFFFF; t->v[0] = c[2]; t->v[1] = c[0]; t->v[2] = c[0];
        t->v[0].p.y += Grid()->m_dy; t->v[1].p.y += Grid()->m_dy;
    }
    if (flags & 2) {
        u32 iy = (u32)cell / (Grid()->m_nz * Grid()->m_nx);
        float y = (float)iy * Grid()->m_dy + Grid()->m_oy;
        for (u32 ix = 0; ix < Grid()->m_nx; ix++) {
            u32 iz = 0;
            if (iz < Grid()->m_nz) {
                float fx = (float)ix;
                do {
                u32 n = Grid()->m_cells[Grid()->m_index[(Grid()->m_nz * iy + iz) * Grid()->m_nx + ix]].m_count;
                float x = fx * Grid()->m_dx + Grid()->m_ox;
                float z = (float)iz * Grid()->m_dz + Grid()->m_oz;
                if (n < 30) {
                    col.r = 0;
                    col.g = (u8)(n * 8);
                    col.b = 0;
                } else if (n < 60) {
                    col.r = 0;
                    col.g = 0;
                    col.b = (u8)(n * 2 + 0x7F);
                } else {
                    if (n >= 80)
                        n = 80;
                    col.r = (u8)(n + 0x7F);
                    col.g = 0;
                    col.b = 0;
                }
                DbgVtx c[4];
                c[0].p.x = x; c[0].p.y = y; c[0].p.z = z; c[0].c = col;
                c[1].p.x = x + Grid()->m_dx; c[1].p.y = y; c[1].p.z = z; c[1].c = col;
                c[2].p.x = x; c[2].p.y = y; c[2].p.z = z + Grid()->m_dz; c[2].c = col;
                c[3].p.x = x + Grid()->m_dx; c[3].p.y = y; c[3].p.z = z + Grid()->m_dz; c[3].c = col;
                DbgTri* t;
                t = NewTri(0xFFFF);
                t->v[0] = c[0]; t->v[1] = c[2]; t->v[2] = c[1];
                t = NewTri(0xFFFF);
                t->v[0] = c[1]; t->v[1] = c[2]; t->v[2] = c[3];
                } while (++iz < Grid()->m_nz);
            }
        }
    }
}
