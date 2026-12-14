#include "pmr/types.h"
#include "pmr/Memory.h"
#include "pmr/Process_Base.h"
#include "pmr/Color.h"
#include "pmr/ViewSize.h"
#line 7 "C:\\Projects_PMR\\BSLibs\\Engine\\Processes\\VertexColorSequence_Process.cpp"

class ProcessManager { public: Process_Base* GetProcess(u32 id); };

class World_Process { public: u32 GetTilesOfType(u32 key, void* first, u32 flags, u32* stride); };
struct VcsObject { u8 pad[PMR_VIEW_SIZE(0x30, 0x40)]; class VertexColorSeq* m_30; u8 pad34[PMR_VIEW_SIZE(4, 8)]; __w64 unsigned int m_38; u8 pad3c[PMR_VIEW_SIZE(0x70 - 0x3C, 0xA8 - 0x58)]; };
struct Script_ColorKey_ARRAY;
struct ColorFrame { u8 pad0[0x24]; Color m_color; u8 pad28[4]; };
struct WGX_TileVertexColorSeq_Ref { u8 pad[8]; u32 m_8; };
struct WGX_TileVertexColorSeq
{
    u8 pad0[0xC];
    u16 m_c;
    u8 pade[0x20 - 0xE];
    Script_ColorKey_ARRAY* m_keys;
    WGX_TileVertexColorSeq_Ref* m_24;
};
struct VcsSequence { WGX_TileVertexColorSeq* m_data; ColorFrame m_frame; u8 m_active; u8 pad31[3]; };
class VertexColorSeq;
class WGX_TileQuadrant { public: u8 pad[PMR_VIEW_SIZE(0x30, 0x40)]; VertexColorSeq* m_vertexColorSeq; };
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(VcsObject, m_30) == 0x40 && __builtin_offsetof(VcsObject, m_38) == 0x50 && sizeof(VcsObject) == 0xA8
              && __builtin_offsetof(WGX_TileQuadrant, m_vertexColorSeq) == 0x40), "VcsObject / WGX_TileQuadrant: the type-2 tile natively");
#endif
void ExtractColorKey(Script_ColorKey_ARRAY* keys, ColorFrame* frame, float dt);
void VertexColorSequence_Process_UpdateVertices_(u32 count, VertexColorSeq** seqs, u32 nseq, VcsSequence* tiles);
extern float g_fDeltaTimeMS;

class VertexColorSequence_Process : public Process_Base
{
public:
    VertexColorSequence_Process();
    void Destroy();
    virtual ~VertexColorSequence_Process();
    bool Create(u32 count, u32 capacity);
    virtual void ProcessAdded(ProcessManager* mgr, Process_Base* p);
    void UpdateVertices();
    virtual void Heartbeat(ProcessManager* mgr);
    virtual void Render(ProcessManager* mgr);
    virtual void ProcessRemoved(ProcessManager* mgr, Process_Base* p);
    void AddVertices(VertexColorSeq* v);
    virtual bool Shutdown(ProcessManager* mgr);
    virtual bool Startup(ProcessManager* mgr);
    void RemoveVertices(VertexColorSeq* v);
    int GetLightIndex(WGX_TileVertexColorSeq* seq);
    void GetLightColor(u32 i, Color* out);
    virtual void RefreshingQuadrantPack(WGX_TileQuadrant* q);
    virtual void ReleasingQuadrantPack(WGX_TileQuadrant* q);

    World_Process* m_scene;
    VcsSequence* m_20;
    VertexColorSeq** m_24;
    u8* m_28;
    VcsObject* m_2c;
    u32 m_30;
    u32 m_34;
    u32 m_38;
    u32 m_3c;
    u32 m_capacity;
};

// FUNCTION: PMR 0x0045E880 // PSP: VertexColorSequence_Process::VertexColorSequence_Process()
VertexColorSequence_Process::VertexColorSequence_Process() : Process_Base(0x128B7D7A, "VertexColorSeq")
{
    m_20 = 0;
    m_24 = 0;
}

// FUNCTION: PMR 0x0045E8B0 // PSP: VertexColorSequence_Process::Destroy()
void VertexColorSequence_Process::Destroy()
{
    if (m_24) {
        sbi::Memory::Deallocate((void*)m_24);
        m_24 = 0;
    }
    if (m_20) {
        sbi::Memory::Deallocate((void*)m_20);
        m_20 = 0;
    }
}

// FUNCTION: PMR 0x0045E8F0 // PSP: VertexColorSequence_Process::ProcessAdded(ProcessManager*, Process_Base*)
void VertexColorSequence_Process::ProcessAdded(ProcessManager* mgr, Process_Base* p)
{
    if (p == this)
        m_scene = (World_Process*)mgr->GetProcess(0x128C8D77);
    else if (p->m_id == 0x128C8D77)
        m_scene = (World_Process*)p;
    if (!m_active && m_scene)
        m_active = 1;
}

// FUNCTION: PMR 0x0045E930 // PSP: VertexColorSequence_Process::ProcessRemoved(ProcessManager*, Process_Base*)
void VertexColorSequence_Process::ProcessRemoved(ProcessManager* mgr, Process_Base* p)
{
    if (p == this || p->m_id == 0x128C8D77)
        m_active = 0;
}

// FUNCTION: PMR 0x0045E950 // PSP: VertexColorSequence_Process::Render(ProcessManager*)
void VertexColorSequence_Process::Render(ProcessManager* mgr)
{
}

// FUNCTION: PMR 0x0045E960 // PSP: VertexColorSequence_Process::AddVertices(VertexColorSeq*)
void VertexColorSequence_Process::AddVertices(VertexColorSeq* v)
{
    if (v)
        m_24[m_38++] = v;
}

// FUNCTION: PMR 0x0045E980 // PSP: VertexColorSequence_Process::RemoveVertices(VertexColorSeq*)
void VertexColorSequence_Process::RemoveVertices(VertexColorSeq* v)
{
    for (u32 i = 0; i < m_38; i++) {
        if (m_24[i] == v) {
            m_24[i] = m_24[--m_38];
            return;
        }
    }
}

// FUNCTION: PMR 0x0045E9C0 // PSP: VertexColorSequence_Process::UpdateVertices()
void VertexColorSequence_Process::UpdateVertices()
{
    VertexColorSequence_Process_UpdateVertices_(m_38, m_24, m_34, m_20);
}

// FUNCTION: PMR 0x0045E9E0 // PSP: VertexColorSequence_Process::GetLightIndex(WGX_TileVertexColorSeq*)
int VertexColorSequence_Process::GetLightIndex(WGX_TileVertexColorSeq* seq)
{
    int r = -1;
    for (u32 i = 0; i < m_34 && r == -1; i++)
        if (seq == m_20[i].m_data)
            r = i;
    return r;
}

// FUNCTION: PMR 0x0045EA20 // PSP: VertexColorSequence_Process::RefreshingQuadrantPack(WGX_TileQuadrant*)
void VertexColorSequence_Process::RefreshingQuadrantPack(WGX_TileQuadrant* q)
{
    if (m_active == 1 && q->m_vertexColorSeq)
        AddVertices(q->m_vertexColorSeq);
}

// FUNCTION: PMR 0x0045EA50 // PSP: VertexColorSequence_Process::ReleasingQuadrantPack(WGX_TileQuadrant*)
void VertexColorSequence_Process::ReleasingQuadrantPack(WGX_TileQuadrant* q)
{
    if (m_active == 1 && q->m_vertexColorSeq)
        RemoveVertices(q->m_vertexColorSeq);
}

// FUNCTION: PMR 0x0045EA70 // PSP: VertexColorSequence_Process::Shutdown(ProcessManager*)
bool VertexColorSequence_Process::Shutdown(ProcessManager*)
{
    if (m_scene) {
        m_30 = 0;
        m_34 = 0;
        m_28 = 0;
        m_2c = 0;
        m_38 = 0;
        m_30 = m_scene->GetTilesOfType(2, &m_2c, 0x70, 0);
        for (u32 i = 0; i < m_30; i++) {
            if (m_2c[i].m_38 == 0) {
                if (m_2c[i].m_30) {
                    m_24[m_38] = (VertexColorSeq*)m_2c[i].m_30;
                    m_38++;
                }
                break;
            }
        }
        m_34 = m_scene->GetTilesOfType(7, &m_28, 0x30, 0);
        if (m_34 > 0 && m_34 < m_capacity) {
            for (u32 i = 0; i < m_34; i++) {
                m_20[i].m_data = (WGX_TileVertexColorSeq*)(m_28 + i * 0x30);
                m_20[i].m_active = 1;
            }
        }
    }
    return true;
}

// FUNCTION: PMR 0x0045EB40 // PSP: VertexColorSequence_Process::Startup(ProcessManager*)
bool VertexColorSequence_Process::Startup(ProcessManager* mgr)
{
    return true;
}

// FUNCTION: PMR 0x0045EB50 // PSP: VertexColorSequence_Process::~VertexColorSequence_Process()
VertexColorSequence_Process::~VertexColorSequence_Process()
{
    Destroy();
}

// FUNCTION: PMR 0x0045EBC0 // PSP: VertexColorSequence_Process::Create(unsigned int, unsigned int)
bool VertexColorSequence_Process::Create(u32 count, u32 capacity)
{
    Destroy();
    m_24 = (VertexColorSeq**)sbi::Memory::Allocate(count * sizeof(VertexColorSeq*), __FILE__, 0x48, 0x20);
    m_20 = (VcsSequence*)sbi::Memory::Allocate(capacity * sizeof(VcsSequence), __FILE__, 0x49, 0x20);
    if (m_24) {
        m_capacity = capacity;
        m_3c = count;
        m_28 = 0;
        m_2c = 0;
        m_30 = 0;
        m_34 = 0;
        return true;
    }
    return false;
}

// FUNCTION: PMR 0x0045EC60 // PSP: VertexColorSequence_Process::Heartbeat(ProcessManager*)
void VertexColorSequence_Process::Heartbeat(ProcessManager* mgr)
{
    float dt = g_fDeltaTimeMS;
    for (u32 i = 0; i < m_34; i++)
        ExtractColorKey(m_20[i].m_data->m_keys, &m_20[i].m_frame, dt);
    UpdateVertices();
}

// FUNCTION: PMR 0x0045ECD0 // PSP: VertexColorSequence_Process::GetLightColor(unsigned int, Color*)
void VertexColorSequence_Process::GetLightColor(u32 i, Color* out)
{
    if (i < m_34) {
        VcsSequence* e = &m_20[i];
        if (e->m_data->m_c != 0 && (e->m_data->m_24 == 0 || e->m_data->m_24->m_8 != 0)) {
            *out = e->m_frame.m_color;
            return;
        }
        out->r = 0;
        out->g = 0;
        out->b = 0;
        out->a = 0;
    }
}

// FUNCTION: PMR 0x0045ED20 sym=??_GVertexColorSequence_Process@@UAEPAXI@Z
