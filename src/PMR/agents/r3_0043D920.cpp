#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include <math.h>

struct GrVec { float x, y, z; };
struct GrGrid
{
    float m_ox, m_oy, m_oz;
    u8 padc[PMR_VIEW_SIZE(0x28 - 0xC, 0x2C - 0xC)];
    float m_sx, m_sy, m_sz;
    int m_nx, m_ny, m_nz;
};
struct GrCell;
class GrCells { public: GrCell* Lookup(int x, int y, int z); };
class World_Process { public: GrGrid* World_GetCollisionGrid(); void Touch(); };
bool CellRaycast_4AAF90(const GrVec* from, const GrVec* dir, GrCell* cell, float* t, void* hit);

extern int g_dummy;
class GrWorld
{
public:
    u8 pad0[PMR_VIEW_SIZE(0x18, 0x1C)];
    u8 m_18;
    u8 pad19[PMR_VIEW_SIZE(0x24 - 0x19, 0x30 - 0x1D)];
    World_Process* m_24;
    u8 pad28[PMR_VIEW_SIZE(0x5C - 0x28, 0x70 - 0x38)];
    GrCells m_5c;
    bool Raycast(const GrVec* from, const GrVec* dir, float* t, void* hit);
};

// FUNCTION: PMR 0x0043D920
bool GrWorld::Raycast(const GrVec* from, const GrVec* dir, float* t, void* hit)
{
    bool r = false;
    if (m_18) {
        GrGrid* g = m_24->World_GetCollisionGrid();
        if (g) {
            int nx = g->m_nx;
            int ny = g->m_ny;
            int nz = g->m_nz;
            float ox = g->m_ox;
            float oy = g->m_oy;
            float oz = g->m_oz;
            float sx = g->m_sx;
            float sy = g->m_sy;
            float sz = g->m_sz;
            m_24->Touch();
            float tmax = *t;
            int ix = (int)((from->x - ox) / sx);
            int iy = (int)((from->y - oy) / sy);
            int iz = (int)((from->z - oz) / sz);
            if (CellRaycast_4AAF90(from, dir, m_5c.Lookup(ix, iy, iz), t, hit)) {
                r = true;
            } else {
                float tx, ty, tz;
                tx = ty = tz = *t;
                if (dir->x >= 0.0f) {
                    if (ix < nx - 1 && dir->x != 0.0f)
                        tx = ((float)(ix + 1) * sx - from->x + ox) / dir->x;
                } else if (ix > 0) {
                    tx = ((float)ix * sx - from->x + ox) / dir->x;
                }
                if (dir->y >= 0.0f) {
                    if (iy < ny - 1 && dir->y != 0.0f)
                        ty = ((float)(iy + 1) * sy - from->y + oy) / dir->y;
                } else if (iy > 0) {
                    ty = ((float)iy * sy - from->y + oy) / dir->y;
                }
                if (dir->z >= 0.0f) {
                    if (iz < nz - 1 && dir->z != 0.0f)
                        tz = ((float)(iz + 1) * sz - from->z + oz) / dir->z;
                } else if (iz > 0) {
                    tz = ((float)iz * sz - from->z + oz) / dir->z;
                }
                float dx, dy, dz;
                if (dir->x != 0.0f)
                    dx = fabsf(sx / dir->x);
                else
                    dx = *t;
                if (dir->y != 0.0f)
                    dy = fabsf(sy / dir->y);
                else
                    dy = *t;
                if (dir->z != 0.0f)
                    dz = fabsf(sz / dir->z);
                else
                    dz = *t;
                while (tx < tmax || ty < tmax || tz < tmax) {
                    int cx, cy, cz;
                    if (tx <= tz && tx <= ty) {
                        tx += dx;
                        if (dir->x >= 0.0f) {
                            ix++;
                            cx = ix;
                            ix = (int)(float)ix;
                            if (ix >= nx)
                                tx = tmax;
                        } else {
                            ix--;
                            cx = ix;
                            ix = (int)(float)ix;
                            if (ix <= 0)
                                tx = tmax;
                        }
                        if (cx < 0 || cx >= nx)
                            continue;
                        if (CellRaycast_4AAF90(from, dir, m_5c.Lookup(cx, iy, iz), t, hit)) {
                            r = true;
                            break;
                        }
                    } else if (tz <= ty && tz <= tx) {
                        tz += dz;
                        if (dir->z >= 0.0f) {
                            iz++;
                            cz = iz;
                            iz = (int)(float)iz;
                            if (iz >= nz)
                                tz = tmax;
                        } else {
                            iz--;
                            cz = iz;
                            iz = (int)(float)iz;
                            if (iz <= 0)
                                tz = tmax;
                        }
                        if (cz < 0 || cz >= nz)
                            continue;
                        if (CellRaycast_4AAF90(from, dir, m_5c.Lookup(ix, iy, cz), t, hit)) {
                            r = true;
                            break;
                        }
                    } else {
                        ty += dy;
                        if (dir->y >= 0.0f) {
                            iy++;
                            cy = iy;
                            iy = (int)(float)iy;
                            if (iy >= ny)
                                ty = tmax;
                        } else {
                            iy--;
                            cy = iy;
                            iy = (int)(float)iy;
                            if (iy <= 0)
                                ty = tmax;
                        }
                        if (cy < 0 || cy >= ny)
                            continue;
                        if (CellRaycast_4AAF90(from, dir, m_5c.Lookup(ix, cy, iz), t, hit)) {
                            r = true;
                            break;
                        }
                    }
                }
            }
        }
    }
    return r;
}

#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(GrGrid, m_sx) == 0x2C && __builtin_offsetof(GrGrid, m_nx) == 0x38
              && __builtin_offsetof(GrWorld, m_18) == 0x1C && __builtin_offsetof(GrWorld, m_24) == 0x30
              && __builtin_offsetof(GrWorld, m_5c) == PMR_COLLISIONS_MANAGER + PMR_COLLMGR_GRID), "GrGrid / GrWorld natively");
#endif
