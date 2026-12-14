#ifndef PMR_VIEWMANAGER_PROCESS_H
#define PMR_VIEWMANAGER_PROCESS_H

#include "pmr/types.h"
#include "pmr/Vector.h"
#include "pmr/Matrix.h"
#include "pmr/Process_Base.h"
#include "pmr/GFX_Base.h"

class ProcessManager;
class Players_Process;
class ThingManager_Process;
class SoundManager;
class Thing_Base;
class Player_Base;
class Camera;
struct Script_Blast;
struct Vector2i;
namespace CollisionLib { struct CollisionInfo; }

class CameraStack
{
public:
    CameraStack();
    ~CameraStack() { Reset(); }
    void Init();
    int GetNumCameras();
    Player_Base* GetPlayer();
    bool HasPlayer(Player_Base* player);
    void Push(Camera* camera, bool snap);
    void Reset();
    void Heartbeat();
    u8 pad[sizeof(void*) == 8 ? 0xC0 : 0xA0];
    Matrix m_matrix;
    float m_fov;
    Thing_Base* m_emitter;
    float m_emitterDistance;
    u8 padec[4];
};
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(CameraStack, m_fov) == 0x100 && __builtin_offsetof(CameraStack, m_emitter) == 0x108), "native CameraStack layout (unit_00440000.cpp)");
#endif

enum ViewManager_PlayerMode { VMPM_0 };

struct CameraShake
{
    int m_time;
    int m_elapsed;
    u32 pad8[2];
    Vector m_pos;
    Script_Blast* m_blast;
    float m_outer;
    float m_inner;
    u32 pad2c[4];
    u8 m_3c;
    u8 pad3d[3];
    float m_amp;
    u32 pad44[3];
    u8 m_50;
    u8 pad51[0xF];
    float m_innerSq;
    float m_outerSq;
    u32 pad68[2];
};

class ViewManager_Process : public Process_Base, public Process_Serializer
{
public:
    ViewManager_Process();
    void Destroy();
    virtual ~ViewManager_Process();
    bool Create(u32 views);
    bool ResetAllCameras();
    virtual void ProcessAdded(ProcessManager* mgr, Process_Base* p);
    virtual void ProcessRemoved(ProcessManager* mgr, Process_Base* p);
    virtual bool Shutdown(ProcessManager* mgr);
    virtual bool Startup(ProcessManager* mgr);
    virtual bool SaveProcess();
    virtual bool RestoreProcess();
    virtual void Heartbeat(ProcessManager* mgr);
    virtual Process_Serializer* GetSerializeInterface() { return this; }
    virtual int GetRestorePriority() { return 1; }
    void EnableView(Gfx::ViewIndex view, bool on);
    void SetViewDimensions(Gfx::ViewIndex view, u32 x, u32 y, u32 w, u32 h, Gfx::ViewScale scale);
    void SetPlayerMode(ViewManager_PlayerMode mode);
    bool IsPointInFrontofCamera(Vector* pos, float fov, float* nearest);
    void PauseCameras(char pause);
    void ResizeWindow(int w, int h);
    void CreateCamera(Gfx::ViewIndex view, Player_Base* player, Thing_Base* emitter, float distance);
    CameraStack* GetCameraByIndex(u32 i);
    CameraStack* GetPlayerCameraStack(Player_Base* player);
    CameraStack* GetClosestCameraStack(Vector& pos);
    bool GetPlayerViewMatrix(Player_Base* player, Matrix* out);
    int GetTotalCameras();
    void AddCameraShake(Vector* pos, Script_Blast* blast);
    bool WorldTo2DSpace(Player_Base* player, const Vector& pos, Vector* out);
    bool Convert2DSpaceToWorldSpace(Player_Base* player, const Vector2i& pos, Vector* a, Vector* b);
    char RayHitsTerrainAndObjects_CameraSpecial(Vector* from, Vector* to, float* t, CollisionLib::CollisionInfo* info);
    void UpdateCameraEmitter(CameraStack* stack);

    CameraStack m_cameraStacks[5];
    CameraStack* m_viewStack[5];
    ProcessManager* m_mgr;
    Players_Process* m_players;
    SoundManager* m_soundManager;
    ThingManager_Process* m_thingManager;
    Process_Base* m_volumes;
    Process_Base* m_navPoints;
    Process_Base* m_world;
    u32 m_numCameras;
    ViewManager_PlayerMode m_playerMode;
    char m_paused;
    u8 pad509[0x510 - 0x509];
    CameraShake m_shakes[8];
    float m_shakeX[5];
    float m_shakeY[5];
};

#endif
