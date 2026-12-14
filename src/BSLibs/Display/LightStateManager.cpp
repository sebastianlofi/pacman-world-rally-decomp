#include "pmr/types.h"
#include "pmr/Color.h"
#include "pmr/Vector.h"
#include "pmr/GFX_Base.h"
#include "PMR/agents/d3v_gfx_pc.h"

namespace Gfx {

struct Light
{
    LightType m_type;
    Color m_color;
    Vector_Base m_pos;
    Vector_Base m_dir;
};

class RenderStateManager
{
public:
    void SetLightStates(Light* lights, unsigned int count);
};

class LightStateManager : public Gfx_Event
{
public:
    LightStateManager();
    virtual ~LightStateManager();
    virtual void Event_BeginScene();
    virtual void Event_DrawScene();

    void AddLight(Color c);
    void AddLight(Color c, const Vector3& dir);
    void AddLight(Color c, const Vector3& pos, float range);
    void AddLight(Color c, const Vector3& pos, float range, const Vector3& dir, float angle);
    void AddLight(LightType type, Color c, const Vector3& pos, float range, const Vector3& dir, float angle);
    void NewLightState();
    u32 GetLightState();
    void SetLightRenderState(unsigned int state, bool force);

    Light m_lights[0x800];
    u32 m_count;
    u32 m_first;
    u32 m_current;
};

} // namespace Gfx

// FUNCTION: PMR 0x004BA4C0 // PSP: Gfx::LightStateManager::~LightStateManager()
Gfx::LightStateManager::~LightStateManager()
{
}

// FUNCTION: PMR 0x004BA4D0 // PSP: Gfx::LightStateManager::Event_BeginScene()
void Gfx::LightStateManager::Event_BeginScene()
{
    m_first = 0;
    m_count = 0;
    m_current = 0xFFFFFFFF;
}

// FUNCTION: PMR 0x004BA4F0 // PSP: Gfx::LightStateManager::Event_DrawScene()
void Gfx::LightStateManager::Event_DrawScene()
{
}

// FUNCTION: PMR 0x004BA500 // PSP: Gfx::LightStateManager::NewLightState()
void Gfx::LightStateManager::NewLightState()
{
    m_first = m_count;
}

// FUNCTION: PMR 0x004BA510 // PSP: Gfx::LightStateManager::GetLightState()
u32 Gfx::LightStateManager::GetLightState()
{
    u32 n = m_count - m_first;
    u32 result = 0;
    if (n)
        result = (n << 16) | m_first;
    return result;
}

// FUNCTION: PMR 0x004BA530 // PSP: Gfx::LightStateManager::SetLightRenderState(unsigned int, bool)
void Gfx::LightStateManager::SetLightRenderState(unsigned int state, bool force)
{
    if (force || m_current != state) {
        m_current = state;
        GFX_Base::m_pRenderStateManager->SetLightStates(&m_lights[(u16)state], state >> 16);
    }
}

// FUNCTION: PMR 0x004BA580 // PSP: Gfx::LightStateManager::AddLight(Color)
void Gfx::LightStateManager::AddLight(Color c)
{
    m_lights[m_count].m_type = (LightType)3;
    m_lights[m_count].m_color = c;
    m_count++;
}

// FUNCTION: PMR 0x004BA5C0 // PSP: Gfx::LightStateManager::AddLight(Color, const Vector3&)
void Gfx::LightStateManager::AddLight(Color c, const Vector3& dir)
{
    m_lights[m_count].m_type = (LightType)0;
    m_lights[m_count].m_color = c;
    m_lights[m_count].m_dir = dir;
    m_lights[m_count].m_dir.Normalize();
    m_count++;
}

// FUNCTION: PMR 0x004BA630 // PSP: Gfx::LightStateManager::AddLight(Color, const Vector3&, float)
void Gfx::LightStateManager::AddLight(Color c, const Vector3& pos, float range)
{
    m_lights[m_count].m_type = (LightType)1;
    m_lights[m_count].m_color = c;
    Vector v;
    v(pos.x, pos.y, pos.z, range);
    m_lights[m_count].m_pos = v;
    m_count++;
}

// FUNCTION: PMR 0x004BA6B0 // PSP: Gfx::LightStateManager::AddLight(Color, const Vector3&, float, const Vector3&, float)
void Gfx::LightStateManager::AddLight(Color c, const Vector3& pos, float range, const Vector3& dir, float angle)
{
    m_lights[m_count].m_type = (LightType)2;
    m_lights[m_count].m_color = c;
    Vector v;
    v(pos.x, pos.y, pos.z, range);
    m_lights[m_count].m_pos = v;
    v(dir.x, dir.y, dir.z, angle);
    m_lights[m_count].m_dir = v;
    m_lights[m_count].m_dir.Normalize();
    m_count++;
}

// FUNCTION: PMR 0x004BA780 // PSP: Gfx::LightStateManager::AddLight(Gfx::LightType, Color, const Vector3&, float, const Vector3&, float)
void Gfx::LightStateManager::AddLight(LightType type, Color c, const Vector3& pos, float range, const Vector3& dir, float angle)
{
    m_lights[m_count].m_type = type;
    m_lights[m_count].m_color = c;
    Vector v;
    v(pos.x, pos.y, pos.z, range);
    m_lights[m_count].m_pos = v;
    v(dir.x, dir.y, dir.z, angle);
    m_lights[m_count].m_dir = v;
    m_lights[m_count].m_dir.Normalize();
    m_count++;
}

// FUNCTION: PMR 0x004BA850 // PSP: Gfx::LightStateManager::LightStateManager()
Gfx::LightStateManager::LightStateManager() : Gfx_Event(0)
{
}

// FUNCTION: PMR 0x004BA870 sym=??_GLightStateManager@Gfx@@UAEPAXI@Z
