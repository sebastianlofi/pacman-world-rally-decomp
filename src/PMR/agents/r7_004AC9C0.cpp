#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include <math.h>

class __declspec(align(16)) VecC9C0
{
public:
    float x, y, z, w;
    void Set(float x, float y, float z, float w);
};
struct NodeC9C0 { u8 pad[PMR_VIEW_SIZE(0x30, 0x40)]; };
struct HitC9C0 { u8 pad[PMR_VIEW_SIZE(0x80, 0xA0)]; float m_time; };
struct GridC9C0
{
    float m_min[3];
    u8 pad0c[0x14];
    NodeC9C0* m_nodes;
    u8 pad24[4];
    float m_cell[3];
    int m_nx;
    int m_ny;
    int m_nz;
    int* m_index;
    int Nx() const { return m_nx; }
};
struct DebugC9C0 { u8 pad[0x90]; VecC9C0 m_cell; };
namespace CollisionLib { class ActorGridInfo
{
public:
    void GetMinMax(VecC9C0* min, VecC9C0* max);
    bool CollideWithCell(NodeC9C0* node, const VecC9C0* dir, float t, HitC9C0* hit);
}; }
void UpdateSweepFlag();

namespace CollisionLib { class CollisionGridContainer
{
public:
    GridC9C0* m_grid;
    __w64 unsigned int m_4;     // (CollisionManager::m_20, a pointer)
    PMR_PTR32(DebugC9C0*) m_debug;
    NodeC9C0* Cell(int x, int y, int z)
    {
        GridC9C0* g = m_grid;
        if (g && x >= 0 && x < g->m_nx && y >= 0 && y < g->m_ny && z >= 0 && z < g->m_nz)
            return &g->m_nodes[g->m_index[y * g->Nx() * g->m_nz + z * g->Nx() + x]];
        return 0;
    }
    bool ActorCollidesWithGrid(ActorGridInfo* shape, const VecC9C0* d, float t, HitC9C0* hit);
}; }

// FUNCTION: PMR 0x004AC9C0 // PSP: CollisionLib::CollisionGridContainer::ActorCollidesWithGrid(const CollisionLib::ActorGridInfo&, const Vector&, float, CollisionLib::CollisionInfo*) // STANDIN: dead stores x0=y1=y0=z0=0 set reload order
bool CollisionLib::CollisionGridContainer::ActorCollidesWithGrid(ActorGridInfo* shape, const VecC9C0* d, float t, HitC9C0* hit)
{
    bool found = false;
    if (!m_grid) return false;
    UpdateSweepFlag();

    VecC9C0 dir;
    if (fabs(d->x) > 0.01f) dir.x = d->x; else dir.x = 0.0f;
    if (fabs(d->y) > 0.01f) dir.y = d->y; else dir.y = 0.0f;
    if (fabs(d->z) > 0.01f) dir.z = d->z; else dir.z = 0.0f;

    VecC9C0 min, max;
    shape->GetMinMax(&min, &max);

    int x0, x1, y0, y1, z0, z1;
    x0 = 0; y1 = 0; y0 = 0; z0 = 0;
    x0 = (int)((min.x - m_grid->m_min[0]) * (1.0f / m_grid->m_cell[0]));
    x1 = (int)((max.x - m_grid->m_min[0]) * (1.0f / m_grid->m_cell[0]));
    y0 = (int)((min.y - m_grid->m_min[1]) * (1.0f / m_grid->m_cell[1]));
    y1 = (int)((max.y - m_grid->m_min[1]) * (1.0f / m_grid->m_cell[1]));
    z0 = (int)((min.z - m_grid->m_min[2]) * (1.0f / m_grid->m_cell[2]));
    z1 = (int)((max.z - m_grid->m_min[2]) * (1.0f / m_grid->m_cell[2]));

    int x, y, z, px, py, pz;
    for (x = x0; x <= x1; x++) {
        for (y = y0; y <= y1; y++) {
            for (z = z0; z <= z1; z++) {
                if (shape->CollideWithCell(Cell(x, y, z), &dir, t, hit)) {
                    if (m_debug)
                        m_debug->m_cell.Set((float)x, (float)y, (float)z, 1.0f);
                    if (!hit)
                        return true;
                    t = hit->m_time;
                    found = true;
                }
            }
        }
    }
    if (!found) {
    float tx, ty, tz; tx = ty = tz = t;
    if (dir.x >= 0.0f) {
        if (x1 < m_grid->m_nx - 1 && dir.x != 0.0f)
            tx = ((float)(x1 + 1) * m_grid->m_cell[0] - min.x + m_grid->m_min[0]) / dir.x;
    } else if (x0 > 0) {
        tx = ((float)x0 * m_grid->m_cell[0] - min.x + m_grid->m_min[0]) / dir.x;
    }
    if (dir.y >= 0.0f) {
        if (y1 < m_grid->m_ny - 1 && dir.y != 0.0f)
            ty = ((float)(y1 + 1) * m_grid->m_cell[1] - min.y + m_grid->m_min[1]) / dir.y;
    } else if (y0 > 0) {
        ty = ((float)y0 * m_grid->m_cell[1] - min.y + m_grid->m_min[1]) / dir.y;
    }
    if (dir.z >= 0.0f) {
        if (z1 < m_grid->m_nz - 1 && dir.z != 0.0f)
            tz = ((float)(z1 + 1) * m_grid->m_cell[2] - min.z + m_grid->m_min[2]) / dir.z;
    } else if (z0 > 0) {
        tz = ((float)z0 * m_grid->m_cell[2] - min.z + m_grid->m_min[2]) / dir.z;
    }

    float spanX = (max.x - min.x) / m_grid->m_cell[0];
    float spanY = (max.y = min.y) / m_grid->m_cell[1];
    float spanZ = (max.z - min.z) / m_grid->m_cell[2];
    float dtx, dty, dtz;
    if (dir.x != 0.0f) dtx = (float)fabs(m_grid->m_cell[0] / dir.x); else dtx = t;
    if (dir.y != 0.0f) dty = (float)fabs(m_grid->m_cell[1] / dir.y); else dty = t;
    if (dir.z != 0.0f) dtz = (float)fabs(m_grid->m_cell[2] / dir.z); else dtz = t;

    while (!found) {
        if (!(tx < t || ty < t || tz < t)) break;
        if (tx <= tz && tx <= ty) {
            tx += dtx;
            if (dir.x > 0.0f) { x1++; px = x1; x0 = (int)((float)x1 - spanX); if (x1 >= m_grid->m_nx) tx = t; } else { x0--; px = x0; x1 = (int)((float)x0 + spanX); if (x0 <= 0) tx = t; }
            if (px >= 0 && px < m_grid->m_nx) {
                for (y = y0; y <= y1; y++) {
                    for (z = z0; z <= z1; z++) {
                        if (shape->CollideWithCell(Cell(px, y, z), &dir, t, hit)) {
                            if (m_debug)
                        m_debug->m_cell.Set((float)px, (float)y, (float)z, 1.0f);
                            return true;
                        }
                    }
                }
            }
        } else if (tz <= tx && tz <= ty) {
            tz += dtz;
            if (dir.z > 0.0f) { z1++; pz = z1; z0 = (int)((float)z1 - spanZ); if (z1 >= m_grid->m_nz) tz = t; } else { z0--; pz = z0; z1 = (int)((float)z0 + spanZ); if (z0 <= 0) tz = t; }
            if (pz >= 0 && pz < m_grid->m_nz) {
                for (x = x0; x <= x1; x++) {
                    for (y = y0; y <= y1; y++) {
                        if (shape->CollideWithCell(Cell(x, y, pz), &dir, t, hit)) {
                            if (m_debug)
                        m_debug->m_cell.Set((float)x, (float)y, (float)pz, 1.0f);
                            return true;
                        }
                    }
                }
            }
        } else {
            ty += dty;
            if (dir.y > 0.0f) { y1++; py = y1; y0 = (int)((float)y1 - spanY); if (y1 >= m_grid->m_ny) ty = t; } else { y0--; py = y0; y1 = (int)((float)y0 + spanY); if (y0 <= 0) ty = t; }
            if (py >= 0 && py < m_grid->m_ny) {
                for (x = x0; x <= x1; x++) {
                    for (z = z0; z <= z1; z++) {
                        if (shape->CollideWithCell(Cell(x, py, z), &dir, t, hit)) {
                            if (m_debug)
                        m_debug->m_cell.Set((float)x, (float)py, (float)z, 1.0f);
                            return true;
                        }
                    }
                }
            }
        }
    }
    }
    return found;
}
