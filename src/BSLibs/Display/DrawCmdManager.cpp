#include "pmr/types.h"
#include "pmr/ViewSize.h"

namespace Gfx {

class Gfx_Event
{
public:
    Gfx_Event(int priority) { Add_(priority); }
    virtual ~Gfx_Event();
    virtual void Event_Initialize();
    virtual void Event_BeginScene();
    virtual void Event_DrawScene();
    virtual void Event_EndScene();
    void Add_(int priority);
};

struct TexOffset { float x, y; };
bool operator!=(const TexOffset& a, const TexOffset& b);

struct DrawCmdMask
{
    u32 m_v;
    void operator|=(u32 x) { m_v |= x; }
    void operator&=(u32 x) { m_v &= x; }
    DrawCmdMask& operator=(const DrawCmdMask& o) { m_v = o.m_v; return *this; }
};
struct DrawCmdRGB
{
    u32 m_rgb : 24;
    u32 m_hi : 8;
    void SetRGB(u32 c) { m_rgb = c; }
};
struct DrawCmdValue { u32 v; DrawCmdValue& operator=(DrawCmdValue o) { v = o.v; return *this; } };

struct DrawCmd
{
    DrawCmdMask m_set;
    DrawCmdMask m_on;
    TexOffset m_vec;
    DrawCmdValue m_tex;
    union {
        u32 m_color;
        DrawCmdRGB m_col;       // state 5
        struct { u8 m_r, m_g, m_b, m_a; };
    };
    union {
        struct {
            u8 m_18;
            s8 m_19;
        };
        u32 m_18w;
    };
    DrawCmdValue m_1c;

    DrawCmd();
    DrawCmd(const DrawCmd& o);
    DrawCmd(const DrawCmd& a, const DrawCmd& b);
    DrawCmd& operator=(const DrawCmd& o) { m_set = o.m_set; m_on = o.m_on; m_vec = o.m_vec; m_tex = o.m_tex; m_color = o.m_color; m_18w = o.m_18w; m_1c = o.m_1c; return *this; }
    bool operator!=(const DrawCmd& o) const;
    bool Merge(const DrawCmd* o);

    unsigned __int64& All() { return *(unsigned __int64*)this; }
    bool Spec(int b) const { return (m_set.m_v >> b) & 1; }
    bool On(int b) const { return (m_on.m_v >> b) & 1; }
    void Set(u32 bit) { All() |= ((unsigned __int64)bit << 32) | bit; }
    void Clear(u32 bit) { All() &= ~(((unsigned __int64)bit << 32) | bit); }
    void SetTex(DrawCmdValue t) { Set(1); m_tex = t; }
    void ClearTex() { Clear(1); m_tex.v = 0xFFFF; }
    void SetVec(const TexOffset& v) { Set(2); m_vec = v; }
    void ClearVec() { Clear(2); }
    void SetRGB(u32 c) { Set(0x20); m_col.SetRGB(c); }
    void ClearRGB() { Clear(0x20); m_col.m_rgb = 0xFFFFFF; }
    void SetA(u8 a) { Set(0x40); m_a = a; }
    void ClearA() { Clear(0x40); m_a = 0xFF; }
    void Clear18() { Clear(0x100); m_18 = 0; }
    void Set18(u8 v);
    void Set19(int v) { Set(0x80); m_19 = v; }
    void Clear19() { Clear(0x80); m_19 = 0; }
    void SetBlend(bool a, bool b);

    static u32 mask[];
};

struct SphereMapState
{
    u32 m_flags;
    u32 m_4;
    float m_scaleU;
    float m_scaleV;
    u16 m_texture;
    u16 m_textureAlpha;
    u16 m_textureAlt;
    u16 m_16;
    SphereMapState() { m_textureAlt = 0xFFFF; m_textureAlpha = 0xFFFF; m_texture = 0xFFFF; m_flags = 0; }
    SphereMapState& operator=(const SphereMapState& o)
    {
        m_flags = o.m_flags;
        m_scaleU = o.m_scaleU;
        m_scaleV = o.m_scaleV;
        m_texture = o.m_texture;
        m_textureAlpha = o.m_textureAlpha;
        m_textureAlt = o.m_textureAlt;
        return *this;
    }
};

class DrawCmdManager : public Gfx_Event
{
public:
    DrawCmdManager();
    virtual void Event_BeginScene();
    const DrawCmd* GetCurrentDrawCmd() const;
    bool Pop(u32 n);
    u32 GetCurrentSphereMapIndex() const;
    const SphereMapState* GetSphereMap(u32 index) const;
    void SetDefaultSphereMap(const SphereMapState& s);
    const DrawCmd* AddDrawCmd(const DrawCmd& cmd);
    void SetSphereMap(const SphereMapState& s);
    bool Push(const DrawCmd& cmd);

    u32 m_4;
    DrawCmd m_cmds[0x200];
    u32 m_current;
    u32 m_count;
    u32 m_stack[16];
    u32 m_depth;
    const DrawCmd* m_currentCmd;
    SphereMapState m_sphereMaps[0x80];
    u32 m_sphereMapCount;
    u32 m_sphereMapIndex;
};

} // namespace Gfx

inline void DrawCmdManager_Elements_() { Gfx::DrawCmd c[1]; Gfx::SphereMapState s[1]; }

// GLOBAL: PMR 0x0050B8B8
u32 Gfx::DrawCmd::mask[3] = { 0x0000000C, 0x00000060, 0x00000600 };

// FUNCTION: PMR 0x004B5CD0 // PSP: Gfx::DrawCmdManager::Event_BeginScene()
void Gfx::DrawCmdManager::Event_BeginScene()
{
    m_current = 0;
    m_count = 1;
    m_sphereMapCount = 1;
    m_sphereMapIndex = 0;
}

// FUNCTION: PMR 0x004B5CF0 // PSP: Gfx::DrawCmdManager::GetCurrentDrawCmd() const
const Gfx::DrawCmd* Gfx::DrawCmdManager::GetCurrentDrawCmd() const
{
    return &m_cmds[m_current];
}

// FUNCTION: PMR 0x004B5D00 // PSP: Gfx::DrawCmdManager::Pop(unsigned int)
bool Gfx::DrawCmdManager::Pop(u32 n)
{
    if (n <= m_depth) {
        m_depth -= n;
        if (m_depth < 16) {
            m_current = m_stack[m_depth];
            m_currentCmd = m_current ? &m_cmds[m_current] : 0;
        }
        return true;
    }
    return false;
}

// FUNCTION: PMR 0x004B5D50 // PSP: Gfx::DrawCmdManager::GetCurrentSphereMapIndex() const
u32 Gfx::DrawCmdManager::GetCurrentSphereMapIndex() const
{
    return m_sphereMapIndex;
}

// FUNCTION: PMR 0x004B5D60 // PSP: Gfx::DrawCmdManager::GetSphereMap(unsigned int) const
const Gfx::SphereMapState* Gfx::DrawCmdManager::GetSphereMap(u32 index) const
{
    return &m_sphereMaps[index];
}

// FUNCTION: PMR 0x004B5D80 // STANDIN: emitted through a dead if (0) reference in SetDefaultSphereMap; name unknown
static s8 Clamp_s8(s8 v, s8 lo, s8 hi)
{
    if (v >= hi)
        return hi;
    if (v <= lo)
        return lo;
    return v;
}

// FUNCTION: PMR 0x004B5D90 // PSP: Gfx::DrawCmdManager::SetDefaultSphereMap(const Gfx::SphereMapState&)
void Gfx::DrawCmdManager::SetDefaultSphereMap(const SphereMapState& s)
{
    if (0)
        Clamp_s8(0, 0, 0);
    m_sphereMaps[0] = s;
}

// FUNCTION: PMR 0x004B5DE0 // PSP: Gfx::DrawCmd::DrawCmd(const Gfx::DrawCmd&)
Gfx::DrawCmd::DrawCmd(const DrawCmd& o)
{
    m_set.m_v = 0;
    m_on.m_v = 0;
    m_set = o.m_set;
    m_on = o.m_on;
    m_tex = o.m_tex;
    m_vec = o.m_vec;
    m_color = o.m_color;
    m_18w = o.m_18w;
    m_1c = o.m_1c;
}

// FUNCTION: PMR 0x004B5E30 // PSP: Gfx::DrawCmdManager::AddDrawCmd(const Gfx::DrawCmd&)
const Gfx::DrawCmd* Gfx::DrawCmdManager::AddDrawCmd(const DrawCmd& cmd)
{
    m_current = m_count++;
    m_cmds[m_current] = cmd;
    return &m_cmds[m_current];
}

// FUNCTION: PMR 0x004B5EA0 // PSP: Gfx::DrawCmdManager::SetSphereMap(const Gfx::SphereMapState&)
void Gfx::DrawCmdManager::SetSphereMap(const SphereMapState& s)
{
    m_sphereMapIndex = m_sphereMapCount++;
    m_sphereMaps[m_sphereMapIndex] = s;
}

// FUNCTION: PMR 0x004B5F00 // PSP: Gfx::DrawCmd::DrawCmd(const Gfx::DrawCmd&, const Gfx::DrawCmd&)
Gfx::DrawCmd::DrawCmd(const DrawCmd& a, const DrawCmd& b)
{
    m_set.m_v = 0;
    m_on.m_v = 0;
    m_set.m_v = a.m_set.m_v | b.m_set.m_v;
    m_on.m_v = (a.m_on.m_v & ~b.m_set.m_v) | b.m_on.m_v;
    m_tex = a.m_tex;
    m_vec = a.m_vec;
    m_color = a.m_color;
    m_18 = a.m_18;
    m_19 = a.m_19;
    m_1c = a.m_1c;
    if (b.On(0))
        m_tex = b.m_tex;
    if (b.On(1))
        m_vec = b.m_vec;
    if (b.On(5)) {
        m_r = b.m_r;
        m_g = b.m_g;
        m_b = b.m_b;
    }
    if (b.On(6))
        m_a = b.m_a;
    if (b.On(8))
        m_18 = b.m_18;
    if (b.On(7))
        m_19 = b.m_19;
    if (b.m_on.m_v & mask[2])
        m_1c = b.m_1c;
}

inline void Gfx::DrawCmd::SetBlend(bool a, bool b)
{
    m_set.m_v |= 0xC;
    if (a) m_on.m_v |= 4; else m_on.m_v &= ~4;
    if (b) m_on.m_v |= 8; else m_on.m_v &= ~8;
}

// FUNCTION: PMR 0x004B5FF0 // PSP: Gfx::DrawCmd::Merge(const Gfx::DrawCmd&)
bool Gfx::DrawCmd::Merge(const DrawCmd* o)
{
    if (!o)
        return false;
    bool changed = false;
    if (o->Spec(0)) {
        if (o->On(0) || On(0)) {
            if (!o->On(0)) {
                ClearTex();
                changed = true;
            } else if (!On(0) || o->m_tex.v != m_tex.v) {
                SetTex(o->m_tex);
                changed = true;
            }
        }
    }
    if (*(const u8*)&m_on.m_v & 1) {
        if (o->Spec(1)) {
            if (o->On(1) || On(1)) {
                if (!o->On(1)) {
                    ClearVec();
                    changed = true;
                } else if (!On(1) || m_vec != o->m_vec) {
                    SetVec(o->m_vec);
                    changed = true;
                }
            }
        }
        if (o->m_set.m_v & mask[0]) {
            u32 on = o->m_on.m_v;
            if (mask[0] & (m_on.m_v ^ on)) {
                SetBlend((on >> 2) & 1, (on >> 3) & 1);
                changed = true;
            }
        }
    } else if (On(1) || (mask[0] & m_on.m_v)) {
        Clear(2);
        Clear(0xC);
        changed = true;
    }
    if (o->Spec(4) && o->On(4) != On(4)) {
        if (o->On(4))
            Set(0x10);
        else
            Clear(0x10);
        changed = true;
    }
    if (o->Spec(5)) {
        if (o->On(5) || On(5)) {
            if (!o->On(5)) {
                ClearRGB();
                changed = true;
            } else if (!On(5) || o->m_col.m_rgb != m_col.m_rgb) {
                SetRGB(o->m_color);
                changed = true;
            }
        }
    }
    if (o->Spec(6)) {
        if (o->On(6) || On(6)) {
            if (!o->On(6)) {
                ClearA();
                changed = true;
            } else if (!On(6) || o->m_a != m_a) {
                SetA(o->m_a);
                changed = true;
            }
        }
    }
    if (o->Spec(8)) {
        if (o->On(8) || On(8)) {
            if (!o->On(8)) {
                Clear18();
                changed = true;
            } else if (!On(8) || o->m_18 != m_18) {
                Set18(o->m_18);
                changed = true;
            }
        }
    }
    if (o->Spec(7)) {
        if (o->On(7) || On(7)) {
            if (!o->On(7)) {
                Clear19();
                changed = true;
            } else if (!On(7) || o->m_19 != m_19) {
                Set19(o->m_19);
                changed = true;
            }
        }
    }
    if (o->m_set.m_v & mask[2]) {
        if ((o->m_on.m_v & mask[2]) || (m_on.m_v & mask[2])) {
            if (!(o->m_on.m_v & mask[2])) {
                m_set.m_v &= ~mask[2];
                m_on.m_v &= ~mask[2];
                changed = true;
            } else if (!(m_on.m_v & mask[2]) || o->m_1c.v != m_1c.v) {
                m_set.m_v |= mask[2];
                m_on &= ~mask[2];
                m_on |= o->m_on.m_v & mask[2];
                m_1c = o->m_1c;
                changed = true;
            }
        }
    }
    if (o->Spec(11) && o->On(11) != On(11)) {
        if (o->On(11))
            m_set.m_v |= 0x800;
        else
            m_set.m_v &= ~0x800;
        m_on &= ~0x800;
        changed = true;
    }
    if (o->Spec(24) && o->On(24) != On(24)) {
        if (o->On(24))
            Set(0x1000000);
        else
            Clear(0x1000000);
        changed = true;
    }
    if (o->Spec(25) && o->On(25) != On(25)) {
        if (o->On(25))
            Set(0x2000000);
        else
            Clear(0x2000000);
        changed = true;
    }
    return changed;
}

// FUNCTION: PMR 0x004B6390 // PSP: Gfx::DrawCmd::operator!=(const Gfx::DrawCmd&) const
bool Gfx::DrawCmd::operator!=(const DrawCmd& o) const
{
    if (m_on.m_v != o.m_on.m_v)
        return true;
    if (On(0)) {
        if (m_tex.v != o.m_tex.v)
            return true;
        if (On(1) && m_vec != o.m_vec)
            return true;
    }
    if (On(6) && m_a != o.m_a)
        return true;
    if (On(5) && ((o.m_color ^ m_color) & 0xFFFFFF))
        return true;
    if (On(8) && m_18 != o.m_18)
        return true;
    if (On(7) && m_19 != o.m_19)
        return true;
    if ((mask[2] & m_on.m_v) && m_1c.v != o.m_1c.v)
        return true;
    return false;
}

inline Gfx::DrawCmd::DrawCmd()
{
    All() = 0; m_on.m_v = 0; m_tex.v = 0xFFFF; m_vec.x = 0; m_vec.y = 0; m_color = 0xFFFFFFFF; m_18 = 0; m_19 = 0; m_1c.v = 0;
}

PMR_VIEW_SIZE_CHECK(Gfx::DrawCmdManager, PMR_SIZEOF_DrawCmdManager)

// FUNCTION: PMR 0x004B6440 // PSP: Gfx::DrawCmdManager::DrawCmdManager()
Gfx::DrawCmdManager::DrawCmdManager() : Gfx_Event(0)
{
    m_current = 0;
    m_count = 0;
    m_depth = 0;
    m_currentCmd = 0;
}

// FUNCTION: PMR 0x004B64E0 // PSP: Gfx::DrawCmdManager::Push(const Gfx::DrawCmd&)
bool Gfx::DrawCmdManager::Push(const DrawCmd& cmd)
{
    if (m_depth < 16) {
        m_stack[m_depth] = m_current;
        if (m_depth) {
            DrawCmd tmp(m_cmds[m_depth - 1], cmd);
            AddDrawCmd(tmp);
        } else
            AddDrawCmd(cmd);
        m_currentCmd = &m_cmds[m_current];
        m_depth++;
        return true;
    }
    m_depth++;
    return false;
}
// FUNCTION: PMR 0x004B6570 sym=?SetBlend@DrawCmd@Gfx@@QAEX_N0@Z
// FUNCTION: PMR 0x004B65A0 sym=??1DrawCmdManager@Gfx@@UAE@XZ
