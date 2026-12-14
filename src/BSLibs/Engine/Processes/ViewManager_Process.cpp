#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/Vector.h"
#include "pmr/Matrix.h"
#include "pmr/Process_Base.h"
#include "pmr/TimeHandler.h"
#include "pmr/Singleton.h"
#include "pmr/GFX_Base.h"
#include "pmr/ThingManager_Process.h"
#include "pmr/Players_Process.h"
#include "pmr/ViewManager_Process.h"
#line 13 "C:\\Projects_PMR\\BSLibs\\Engine\\Processes\\ViewManager_Process.cpp"

class ProcessManager { public: Process_Base* GetProcess(u32 id); };

#include "pmr/SoundManager.h"

class Thing_Base;
class Player_Base;
class Camera
{
public:
    virtual void V0(); virtual void V1(); virtual void V2(); virtual void V3();
    virtual void Activate();
    virtual void V5();
    virtual void Attach(Player_Base* player);
};
class Thing_Base
{
public:
    virtual void V0(); virtual void V1();
    virtual Matrix* GetMatrix();
    virtual Vector* GetVelocity();
    virtual void V4(); virtual void V5(); virtual void V6(); virtual void V7(); virtual void V8();
#if !defined(_MSC_VER)
    virtual ~Thing_Base();
#endif
    virtual void V9();
    virtual void V10(); virtual void V11(); virtual void V12(); virtual void V13(); virtual void V14(); virtual void V15();
    virtual void V16(); virtual void V17(); virtual void V18(); virtual void V19(); virtual void V20(); virtual void V21();
    virtual void V22(); virtual void V23(); virtual void V24(); virtual void V25(); virtual void V26(); virtual void V27();
    virtual void V28(); virtual void V29(); virtual void V30(); virtual void V31(); virtual void V32(); virtual void V33();
    virtual void V34(); virtual void V35(); virtual void V36(); virtual void V37(); virtual void V38(); virtual void V39();
    virtual void V40(); virtual void V41(); virtual void V42(); virtual void V43(); virtual void V44(); virtual void V45();
    virtual void V46(); virtual void V47(); virtual void V48(); virtual void V49(); virtual void V50(); virtual void V51();
    virtual void V52(); virtual void V53(); virtual void V54(); virtual void V55(); virtual void V56(); virtual void V57();
    virtual void V58(); virtual void V59(); virtual void V60(); virtual void V61();
    virtual Camera* GetStartingPlayerCamera();
};
class Player_Base
{
public:
    void RefreshInterface();
    u8 pad[PMR_VIEW_SIZE(0x1C, 0x38)];
    Player_Base* m_next;
    u8 pad20[PMR_VIEW_SIZE(0x44 - 0x20, 0x28)];
    Thing_Base* m_thing;
    u32 m_flags;
};
namespace CollisionLib { struct CollisionInfo; }
class Collisions_Process
{
public:
    char RayHitsTerrain_Aux3(const Vector* from, const Vector* to, float* t, CollisionLib::CollisionInfo* info);
};
struct Script_Blast { u8 pad[PMR_VIEW_SIZE(0x10, 0x20)]; int m_duration; void* m_ampKeys; u8 pad18[PMR_VIEW_SIZE(8, 0x10)]; u8 m_radiusKeys[4]; };

extern "C" void ExtractPointKey(const void* keys, void* out, float dt);
extern "C" void ExtractF32Key(const void* keys, void* out, float dt);
extern "C" float RandomAdd(float base, float range);

inline Gfx::GFX_Base* GFX() { return Singleton<Gfx::GFX_Base>::pSingleton; }

// FUNCTION: PMR 0x0045C070 // PSP: ViewManager_Process::RayHitsTerrainAndObjects_CameraSpecial(Vector*, Vector*, float*, CollisionLib::CollisionInfo*)
char ViewManager_Process::RayHitsTerrainAndObjects_CameraSpecial(Vector* from, Vector* to, float* t, CollisionLib::CollisionInfo* info)
{
    char r = 0;
    if (m_thingManager && m_thingManager->m_pCollisions)
        r = m_thingManager->m_pCollisions->RayHitsTerrain_Aux3(from, to, t, info);
    return r;
}

// FUNCTION: PMR 0x0045C090 // PSP: ViewManager_Process::GetPlayerCameraStack(Player_Base*)
CameraStack* ViewManager_Process::GetPlayerCameraStack(Player_Base* player)
{
    for (u32 i = 0; i < 5; i++) {
        if (m_cameraStacks[i].HasPlayer(player))
            return &m_cameraStacks[i];
    }
    return 0;
}

// FUNCTION: PMR 0x0045C0E0 // PSP: ViewManager_Process::GetTotalCameras()
int ViewManager_Process::GetTotalCameras()
{
    int n = 0;
    for (int i = 0; i < 5; i++)
        if (m_cameraStacks[i].GetNumCameras())
            n++;
    return n;
}

// FUNCTION: PMR 0x0045C110 // PSP: ViewManager_Process::Destroy()
void ViewManager_Process::Destroy()
{
}

// FUNCTION: PMR 0x0045C120 // PSP: ViewManager_Process::ProcessRemoved(ProcessManager*, Process_Base*)
void ViewManager_Process::ProcessRemoved(ProcessManager* mgr, Process_Base* p)
{
    if (p == this) {
        if (m_active) {
            m_cameraStacks[0].Reset();
            m_cameraStacks[1].Reset();
            m_cameraStacks[2].Reset();
            m_cameraStacks[3].Reset();
            m_cameraStacks[4].Reset();
            m_viewStack[0] = &m_cameraStacks[0];
            m_viewStack[1] = &m_cameraStacks[0];
            m_viewStack[2] = &m_cameraStacks[0];
            m_viewStack[3] = &m_cameraStacks[0];
            m_viewStack[4] = &m_cameraStacks[0];
            if (m_soundManager)
                m_soundManager->SetTotalListeners(0);
        }
        m_active = 0;
    } else {
        switch (p->m_id) {
        case 0x128C8D77:
            m_world = 0;
            break;
        case 0x128BA3DA:
            m_navPoints = 0;
            break;
        case 0x128B7E56:
            m_volumes = 0;
            break;
        case 0x128ABB0F:
            m_thingManager = 0;
            break;
        case 0x128ABB0E:
            m_players = 0;
            break;
        case 0x128AB8F6:
            m_soundManager = 0;
            break;
        }
    }
}

// FUNCTION: PMR 0x0045C230 // PSP: ViewManager_Process::CreateCamera(Gfx::ViewIndex, Player_Base*, Thing_Base*, float)
void ViewManager_Process::CreateCamera(Gfx::ViewIndex view, Player_Base* player, Thing_Base* emitter, float distance)
{
    if (m_numCameras < 5) {
        CameraStack* g = &m_cameraStacks[m_numCameras];
        m_numCameras++;
        if (m_soundManager)
            m_soundManager->SetTotalListeners(m_numCameras);
        g->Init();
        if (player) {
            Camera* c = player->m_thing->GetStartingPlayerCamera();
            c->Activate();
            c->Attach(player);
            g->Push(c, true);
        }
        m_viewStack[view] = g;
        if (m_players) {
            for (Player_Base* n = m_players->m_players.m_head; n; n = n->m_next)
                n->m_flags &= ~1;
            for (u32 i = 0; i < m_numCameras; i++) {
                Player_Base* n = m_cameraStacks[i].GetPlayer();
                if (n)
                    n->m_flags |= 1;
            }
        }
        if (player)
            player->RefreshInterface();
        g->m_emitter = emitter;
        g->m_emitterDistance = distance;
    }
}

// FUNCTION: PMR 0x0045C330 // PSP: ViewManager_Process::EnableView(Gfx::ViewIndex, bool)
void ViewManager_Process::EnableView(Gfx::ViewIndex view, bool on)
{
    GFX()->SetViewportState(view, on);
}

// FUNCTION: PMR 0x0045C340 // PSP: ViewManager_Process::SetViewDimensions(Gfx::ViewIndex, unsigned int, unsigned int, unsigned int, unsigned int, Gfx::ViewScale)
void ViewManager_Process::SetViewDimensions(Gfx::ViewIndex view, u32 x, u32 y, u32 w, u32 h, Gfx::ViewScale scale)
{
    GFX()->SetCurrentViewport(view);
    GFX()->SetViewportSize(x, y, w, h, scale);
}

// FUNCTION: PMR 0x0045C380 // PSP: ViewManager_Process::SetPlayerMode(ViewManager_PlayerMode)
void ViewManager_Process::SetPlayerMode(ViewManager_PlayerMode mode)
{
    if (m_active) {
        int w, h;
        GFX()->GetDisplaySize(&w, &h);
        int hw = w / 2;
        int hh = h / 2;
        switch (mode) {
        case 1:
            GFX()->SetViewportState((Gfx::ViewIndex)0, 1);
            GFX()->SetViewportState((Gfx::ViewIndex)1, 0);
            GFX()->SetViewportState((Gfx::ViewIndex)2, 0);
            GFX()->SetViewportState((Gfx::ViewIndex)3, 0);
            GFX()->SetViewportState((Gfx::ViewIndex)4, 0);
            m_playerMode = (ViewManager_PlayerMode)1;
            break;
        case 2:
            GFX()->SetViewportState((Gfx::ViewIndex)0, 0);
            SetViewDimensions((Gfx::ViewIndex)1, 0, 0, w, hh, (Gfx::ViewScale)2);
            SetViewDimensions((Gfx::ViewIndex)2, 0, hh, w, hh, (Gfx::ViewScale)2);
            GFX()->SetViewportState((Gfx::ViewIndex)3, 0);
            GFX()->SetViewportState((Gfx::ViewIndex)4, 0);
            m_playerMode = (ViewManager_PlayerMode)2;
            break;
        case 3:
            GFX()->SetViewportState((Gfx::ViewIndex)0, 0);
            SetViewDimensions((Gfx::ViewIndex)1, 0, 0, hw, h, (Gfx::ViewScale)1);
            SetViewDimensions((Gfx::ViewIndex)2, hw, 0, hw, h, (Gfx::ViewScale)1);
            GFX()->SetViewportState((Gfx::ViewIndex)3, 0);
            GFX()->SetViewportState((Gfx::ViewIndex)4, 0);
            m_playerMode = (ViewManager_PlayerMode)3;
            break;
        case 4:
            GFX()->SetViewportState((Gfx::ViewIndex)0, 0);
            SetViewDimensions((Gfx::ViewIndex)1, 0, 0, hw, hh, (Gfx::ViewScale)0);
            SetViewDimensions((Gfx::ViewIndex)2, hw, 0, hw, hh, (Gfx::ViewScale)0);
            SetViewDimensions((Gfx::ViewIndex)3, 0, hh, hw, hh, (Gfx::ViewScale)0);
            GFX()->SetViewportState((Gfx::ViewIndex)4, 0);
            m_playerMode = (ViewManager_PlayerMode)4;
            break;
        case 5:
            GFX()->SetViewportState((Gfx::ViewIndex)0, 0);
            SetViewDimensions((Gfx::ViewIndex)1, 0, 0, hw, hh, (Gfx::ViewScale)0);
            SetViewDimensions((Gfx::ViewIndex)2, hw, 0, hw, hh, (Gfx::ViewScale)0);
            SetViewDimensions((Gfx::ViewIndex)3, 0, hh, hw, hh, (Gfx::ViewScale)0);
            SetViewDimensions((Gfx::ViewIndex)4, hw, hh, hw, hh, (Gfx::ViewScale)0);
            m_playerMode = (ViewManager_PlayerMode)5;
            break;
        }
        GFX()->SetCurrentViewport((Gfx::ViewIndex)0);
    }
}

// FUNCTION: PMR 0x0045C5E0 // PSP: ViewManager_Process::GetCameraByIndex(unsigned int)
CameraStack* ViewManager_Process::GetCameraByIndex(u32 i)
{
    CameraStack* r = 0;
    if (i < m_numCameras)
        r = &m_cameraStacks[i];
    return r;
}

// FUNCTION: PMR 0x0045C600 // PSP: ViewManager_Process::PauseCameras(char)
void ViewManager_Process::PauseCameras(char pause)
{
    m_paused = pause;
}

// FUNCTION: PMR 0x0045C610 // PSP: ViewManager_Process::ResizeWindow(int, int)
void ViewManager_Process::ResizeWindow(int w, int h)
{
    SetPlayerMode(m_playerMode);
}

// FUNCTION: PMR 0x0045C620 // PSP: ViewManager_Process::AddCameraShake(Vector*, Script_Blast*)
void ViewManager_Process::AddCameraShake(Vector* pos, Script_Blast* blast)
{
    int oldest = 0;
    int slot = -1;
    for (int i = 0; i < 8; i++) {
        if (m_shakes[i].m_time <= 0) {
            slot = i;
            break;
        }
        if ((u32)m_shakes[i].m_elapsed > (u32)m_shakes[oldest].m_elapsed)
            oldest = i;
    }
    if (slot == -1)
        slot = oldest;
    m_shakes[slot].m_elapsed = 0;
    m_shakes[slot].m_time = blast->m_duration;
    m_shakes[slot].m_pos = *pos;
    m_shakes[slot].m_blast = blast;
    m_shakes[slot].m_50 = 1;
    m_shakes[slot].m_3c = 1;
}

// FUNCTION: PMR 0x0045C6C0 // PSP: ViewManager_Process::ResetAllCameras()
bool ViewManager_Process::ResetAllCameras()
{
    CameraStack* g = m_cameraStacks;
    for (int n = 5; n != 0; n--) {
        g->Reset();
        g++;
    }
    m_viewStack[0] = m_cameraStacks;
    m_viewStack[1] = m_cameraStacks;
    m_viewStack[2] = m_cameraStacks;
    m_viewStack[3] = m_cameraStacks;
    m_viewStack[4] = m_cameraStacks;
    m_numCameras = 0;
    return true;
}

// FUNCTION: PMR 0x0045C720 // PSP: ViewManager_Process::SaveProcess()
bool ViewManager_Process::SaveProcess()
{
    return true;
}

// FUNCTION: PMR 0x0045C730 // PSP: ViewManager_Process::RestoreProcess()
bool ViewManager_Process::RestoreProcess()
{
    return true;
}

// FUNCTION: PMR 0x0045C740 // PSP: ViewManager_Process::Shutdown(ProcessManager*)
bool ViewManager_Process::Shutdown(ProcessManager* mgr)
{
    ResetAllCameras();
    return true;
}

// FUNCTION: PMR 0x0045C750 // PSP: ViewManager_Process::Startup(ProcessManager*)
bool ViewManager_Process::Startup(ProcessManager* mgr)
{
    return true;
}

// FUNCTION: PMR 0x0045C760 // PSP: ViewManager_Process::GetClosestCameraStack(Vector&)
CameraStack* ViewManager_Process::GetClosestCameraStack(Vector& pos)
{
    float best = 3.4028235e38f;
    u32 found = 5;
    for (u32 i = 0; i < 5; i++) {
        if (m_cameraStacks[i].GetNumCameras()) {
            Matrix m;
            m = m_cameraStacks[i].m_matrix;
            float d = pos.DistanceSquared((Vector&)m.m[3]);
            if (d < best) {
                best = d;
                found = i;
            }
        }
    }
    if (found == 5)
        return 0;
    return &m_cameraStacks[found];
}

// FUNCTION: PMR 0x0045C800 // PSP: ViewManager_Process::GetPlayerViewMatrix(Player_Base*, Matrix*)
bool ViewManager_Process::GetPlayerViewMatrix(Player_Base* player, Matrix* out)
{
    CameraStack* stack = GetPlayerCameraStack(player);
    if (stack) {
        *out = stack->m_matrix;
        return true;
    }
    return false;
}

// FUNCTION: PMR 0x0045C830 // PSP: ViewManager_Process::ViewManager_Process()
ViewManager_Process::ViewManager_Process() : Process_Base(0x128AB965, "ViewManager") {}

// FUNCTION: PMR 0x0045C8B0 // PSP: ViewManager_Process::~ViewManager_Process()
ViewManager_Process::~ViewManager_Process()
{
    Destroy();
}

// FUNCTION: PMR 0x0045C910 // PSP: ViewManager_Process::Create(unsigned int)
bool ViewManager_Process::Create(u32 views)
{
    bool ok = false;
    m_mgr = 0;
    if (views <= 5)
        ok = true;
    return ok;
}

// FUNCTION: PMR 0x0045C930 // PSP: ViewManager_Process::ProcessAdded(ProcessManager*, Process_Base*)
void ViewManager_Process::ProcessAdded(ProcessManager* mgr, Process_Base* p)
{
    if (p == this) {
        m_mgr = mgr;
        m_thingManager = (ThingManager_Process*)m_mgr->GetProcess(0x128ABB0F);
        m_soundManager = static_cast<SoundManager_Process*>(m_mgr->GetProcess(0x128AB8F6));
        m_players = (Players_Process*)m_mgr->GetProcess(0x128ABB0E);
        m_volumes = m_mgr->GetProcess(0x128B7E56);
        m_navPoints = m_mgr->GetProcess(0x128BA3DA);
        m_world = m_mgr->GetProcess(0x128C8D77);
        ResetAllCameras();
        m_playerMode = VMPM_0;
        if (m_soundManager)
            m_soundManager->SetTotalListeners(0);
        m_paused = 0;
        for (int i = 0; i < 8; i++)
            m_shakes[i].m_time = 0;
        for (int j = 0; j < 5; j++) {
            m_shakeX[j] = 0.0f;
            m_shakeY[j] = 0.0f;
        }
        m_active = 1;
    } else {
        switch (p->m_id) {
        case 0x128C8D77:
            m_world = p;
            break;
        case 0x128BA3DA:
            m_navPoints = p;
            break;
        case 0x128B7E56:
            m_volumes = p;
            break;
        case 0x128ABB0F:
            m_thingManager = (ThingManager_Process*)p;
            break;
        case 0x128ABB0E:
            m_players = (Players_Process*)p;
            break;
        case 0x128AB8F6:
            m_soundManager = static_cast<SoundManager_Process*>(p);
            break;
        }
    }
}

// FUNCTION: PMR 0x0045CAF0 // PSP: ViewManager_Process::Heartbeat(ProcessManager*)
void ViewManager_Process::Heartbeat(ProcessManager* mgr)
{
    u32 i;
    if (m_active) {
        if (!m_paused) {
            for (i = 0; i < m_numCameras; i++)
                m_cameraStacks[i].Heartbeat();
        }
        for (int k = 0; k < 8; k++) {
            CameraShake* s = &m_shakes[k];
            if (s->m_time > 0) {
                if (s->m_time > (int)g_iDeltaTimeMS) {
                    s->m_time -= g_iDeltaTimeMS;
                    s->m_elapsed += g_iDeltaTimeMS;
                    ExtractPointKey(s->m_blast->m_radiusKeys, &s->m_outer, g_fDeltaTimeMS);
                    ExtractF32Key(s->m_blast->m_ampKeys, &s->m_amp, g_fDeltaTimeMS);
                    s->m_innerSq = s->m_inner * s->m_inner;
                    s->m_outerSq = s->m_outer * s->m_outer;
                } else {
                    s->m_time = 0;
                    s->m_blast = 0;
                }
            }
        }
        Gfx::ViewIndex saved = Singleton<Gfx::GFX_Base>::pSingleton->GetCurrentViewport();
        for (i = 0; i < 5; i++) {
            if (Singleton<Gfx::GFX_Base>::pSingleton->IsViewportEnabled((Gfx::ViewIndex)i)) {
                Singleton<Gfx::GFX_Base>::pSingleton->SetCurrentViewport((Gfx::ViewIndex)i);
                Matrix m;
                m = m_viewStack[i]->m_matrix;
                int best = -1;
                float bestDist = 3.4028235e+38f;
                Vector cam;
                cam = (Vector&)m.m[3];
                for (int k = 0; k < 8; k++) {
                    if (m_shakes[k].m_time > 0) {
                        float d = cam.DistanceSquared(m_shakes[k].m_pos);
                        if (d < m_shakes[k].m_innerSq && d < bestDist) {
                            bestDist = d;
                            best = k;
                        }
                    }
                }
                if (best >= 0 || m_shakeX[i] != 0.0f || m_shakeY[i] != 0.0f) {
                    Vector target;
                    target = (Vector&)m.m[2];
                    Matrix m2;
                    m2 = m;
                    target *= 10.0f;
                    target += (Vector&)m.m[3];
                    if (best >= 0) {
                        float amp = m_shakes[best].m_amp;
                        if (bestDist > m_shakes[best].m_outerSq && m_shakes[best].m_innerSq > m_shakes[best].m_outerSq)
                            amp = (1.0f - ((cam.Distance(m_shakes[best].m_pos) - m_shakes[best].m_outer) / m_shakes[best].m_inner - m_shakes[best].m_outer)) * amp;
                        m_shakeX[i] += RandomAdd(-m_shakes[best].m_amp, m_shakes[best].m_amp + m_shakes[best].m_amp) * g_fDeltaTimeSec;
                        m_shakeY[i] += RandomAdd(-m_shakes[best].m_amp, m_shakes[best].m_amp + m_shakes[best].m_amp) * g_fDeltaTimeSec;
                        if (m_shakeX[i] > amp)
                            m_shakeX[i] = amp;
                        if (m_shakeX[i] < -amp)
                            m_shakeX[i] = -amp;
                        if (m_shakeY[i] > amp)
                            m_shakeY[i] = amp;
                        if (m_shakeY[i] < -amp)
                            m_shakeY[i] = -amp;
                    } else {
                        if (m_shakeX[i] != 0.0f) {
                            if (m_shakeX[i] < 0.0f) {
                                m_shakeX[i] += g_fDeltaTimeSec * 5.0f;
                                if (m_shakeX[i] > 0.0f)
                                    m_shakeX[i] = 0;
                            } else {
                                m_shakeX[i] -= g_fDeltaTimeSec * 5.0f;
                                if (m_shakeX[i] < 0.0f)
                                    m_shakeX[i] = 0;
                            }
                        }
                        if (m_shakeY[i] != 0.0f) {
                            if (m_shakeY[i] < 0.0f) {
                                m_shakeY[i] += g_fDeltaTimeSec * 5.0f;
                                if (m_shakeY[i] > 0.0f)
                                    m_shakeY[i] = 0;
                            } else {
                                m_shakeY[i] -= g_fDeltaTimeSec * 5.0f;
                                if (m_shakeY[i] < 0.0f)
                                    m_shakeY[i] = 0;
                            }
                        }
                    }
                    m.m[3][0] += m.m[1][0] * m_shakeY[i];
                    m.m[3][1] += m.m[1][1] * m_shakeY[i];
                    m.m[3][2] += m.m[1][2] * m_shakeY[i];
                    m.m[3][0] += m.m[0][0] * m_shakeX[i];
                    m.m[3][1] += m.m[0][1] * m_shakeX[i];
                    m.m[3][2] += m.m[0][2] * m_shakeX[i];
                    target -= (Vector&)m.m[3];
                    target.Normalize();
                    (Vector&)m2.m[2] = target;
                    ((Vector&)m2.m[0]).Cross((Vector&)m2.m[1], (Vector&)m2.m[2]);
                    ((Vector&)m2.m[1]).Cross((Vector&)m2.m[2], (Vector&)m2.m[0]);
                    ((Vector&)m2.m[0]).Normalize();
                    ((Vector&)m2.m[1]).Normalize();
                    (Vector&)m2.m[3] = (Vector&)m.m[3];
                    m = m2;
                }
                Singleton<Gfx::GFX_Base>::pSingleton->SetCameraMatrix((Vector&)m.m[3], (Vector&)m.m[2], (Vector&)m.m[1], (Vector&)m.m[0]);
                Singleton<Gfx::GFX_Base>::pSingleton->SetProjectionAngle(m_viewStack[i]->m_fov * 57.295776f);
                u32 listener = i;
                if (listener)
                    listener--;
                if (m_soundManager) {
                    m_soundManager->SetSoundListener(listener, 5, (Vector*)m.m[3]);
                    m_soundManager->SetSoundListener(listener, 6, &Vector_Base::m_zero);
                    m_soundManager->SetSoundListener(listener, 7, (Vector*)m.m[0]);
                }
            }
        }
        Singleton<Gfx::GFX_Base>::pSingleton->SetCurrentViewport(saved);
    }
}

// FUNCTION: PMR 0x0045D070 // PSP: ViewManager_Process::UpdateCameraEmitter(CameraStack*)
void ViewManager_Process::UpdateCameraEmitter(CameraStack* stack)
{
    Thing_Base* t = 0;
    Matrix m;
    m = stack->m_matrix;
    if (m_players)
        t = stack->GetPlayer()->m_thing;
    if (m_thingManager) {
        Thing_Base* e = stack->m_emitter;
        if (e && t) {
            float d = stack->m_emitterDistance;
            e->GetMatrix()->m[3][0] = d * t->GetVelocity()->x + m.m[3][0];
            e->GetMatrix()->m[3][1] = d * t->GetVelocity()->y + m.m[3][1];
            e->GetMatrix()->m[3][2] = d * t->GetVelocity()->z + m.m[3][2];
        }
    }
}

// FUNCTION: PMR 0x0045D140 // PSP: ViewManager_Process::IsPointInFrontofCamera(Vector*, float, float*)
bool ViewManager_Process::IsPointInFrontofCamera(Vector* pos, float fov, float* nearest)
{
    bool visible = false;
    if (fov > 180.0f)
        fov = 180.0f;
    float cosHalf = 1.0f - fov * (1.0f / 90.0f);
    for (u32 i = 0; i < 5; i++) {
        if (m_cameraStacks[i].GetNumCameras()) {
            Matrix m;
            m = m_cameraStacks[i].m_matrix;
            if (cosHalf > -1.0f) {
                Vector d;
                d.Sub(*pos, (Vector&)m.m[3]);
                float len = d.Magnitude();
                if (len > 0.0f) {
                    d.x /= len;
                    d.y /= len;
                    d.z /= len;
                    if (DotProduct(d, (Vector&)m.m[2]) > cosHalf)
                        visible = true;
                } else {
                    visible = true;
                }
            }
            float dist = ((Vector&)m.m[3]).DistanceSquared(*pos);
            if (i == 0 || dist < *nearest)
                *nearest = dist;
        }
    }
    return visible;
}

// FUNCTION: PMR 0x0045D270 // PSP: ViewManager_Process::WorldTo2DSpace(Player_Base*, const Vector&, Vector*)
bool ViewManager_Process::WorldTo2DSpace(Player_Base* player, const Vector& pos, Vector* out)
{
    Gfx::ViewIndex saved = GFX()->GetCurrentViewport();
    for (u32 i = 0; i < 5; i++) {
        if (m_cameraStacks[i].HasPlayer(player) && GFX()->IsViewportEnabled((Gfx::ViewIndex)i)) {
            GFX()->SetCurrentViewport((Gfx::ViewIndex)i);
            Matrix m;
            m = m_viewStack[i]->m_matrix;
            GFX()->SetCameraMatrix((Vector&)m.m[3], (Vector&)m.m[2], (Vector&)m.m[1], (Vector&)m.m[0]);
            GFX()->SetProjectionAngle(m_viewStack[i]->m_fov * 57.295776f);
            GFX()->WorldTo2DSpace(pos, out);
            GFX()->SetCurrentViewport(saved);
            return true;
        }
    }
    return false;
}

// FUNCTION: PMR 0x0045D360 // PSP: ViewManager_Process::Convert2DSpaceToWorldSpace(Player_Base*, const Vector2i&, Vector*, Vector*)
bool ViewManager_Process::Convert2DSpaceToWorldSpace(Player_Base* player, const Vector2i& pos, Vector* a, Vector* b)
{
    Gfx::ViewIndex saved = GFX()->GetCurrentViewport();
    for (u32 i = 0; i < 5; i++) {
        if (m_cameraStacks[i].HasPlayer(player) && GFX()->IsViewportEnabled((Gfx::ViewIndex)i)) {
            GFX()->SetCurrentViewport((Gfx::ViewIndex)i);
            Matrix m;
            m = m_viewStack[i]->m_matrix;
            GFX()->SetCameraMatrix((Vector&)m.m[3], (Vector&)m.m[2], (Vector&)m.m[1], (Vector&)m.m[0]);
            GFX()->SetProjectionAngle(m_viewStack[i]->m_fov * 57.295776f);
            GFX()->Convert2DSpaceToWorldSpace(pos, a, b);
            GFX()->SetCurrentViewport(saved);
            return true;
        }
    }
    return false;
}

// FUNCTION: PMR 0x0045D450 sym=??1CameraStack@@QAE@XZ
// FUNCTION: PMR 0x0045D460 sym=?GetRestorePriority@ViewManager_Process@@UAEHXZ
// FUNCTION: PMR 0x0045D470 sym=??_GViewManager_Process@@UAEPAXI@Z

#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (sizeof(CameraStack) == 0x120 && sizeof(ViewManager_Process) == 0xA70), "native ViewManager_Process size (Game.cpp's M45C830)");
#endif
#if !defined(_MSC_VER)
#include "pmr/ParticlesView.h"
static_assert(__builtin_offsetof(ViewManager_Process, m_playerMode) == PMR_VIEWMANAGER_PLAYERMODE, "ViewManager_Process::m_playerMode differs from pmr/ParticlesView.h");
#endif
