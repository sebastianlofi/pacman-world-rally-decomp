#include "pmr/types.h"
#include "pmr/Matrix.h"
#include "pmr/Sphere.h"
#include "pmr/GfxAnim.h"
#include "pmr/GFX_Base.h"
#include "pmr/Color.h"
#include "pmr/Set.h"
#include "pmr/Memory.h"
#include "pmr/Array.h"
#include "pmr/Process_Base.h"
#include "pmr/math_util.h"
#include "pmr/TimeHandler.h"
#include <string.h>
#include <math.h>
#include "pmr/Singleton.h"
#include "pmr/GameSettings_Process.h"
#include "pmr/ThingList.h"
#include "pmr/ThingManager_Process.h"
#include "pmr/NetworkProcessView.h"
#include "pmr/MotionView.h"

class Plane;

#define VSLOTS4(a) virtual void a##0(); virtual void a##1(); virtual void a##2(); virtual void a##3();
#define VSLOTS16(a) VSLOTS4(a##0) VSLOTS4(a##1) VSLOTS4(a##2) VSLOTS4(a##3)

struct C442F00_T { void* m_0; u32 m_value; };   // NavHolder
struct C442FD0_Node;
class NavPoints_Process { public: u8 pad[PMR_NAVPROC_HOLDER]; C442F00_T* m_ptr; u32 GetTotalNavPoints(); u32 FillPointerArrayPath(C442FD0_Node* head, C442FD0_Node** out, u32 max); };
// FUNCTION: PMR 0x00442F00 // PSP: NavPoints_Process::GetTotalNavPoints()
u32 NavPoints_Process::GetTotalNavPoints()
{
    if (m_ptr)
        return m_ptr->m_value;
    return 0;
}

// FUNCTION: PMR 0x00444CA0 // PSP: GameSettings_Process::PreSaveGameData()
bool GameSettings_Process::PreSaveGameData()
{
    m_state.m_269c = 0;
    return true;
}

class C444E50 { public: bool Query(int a, int b); };
// FUNCTION: PMR 0x00444E50
bool C444E50::Query(int, int)
{
    return false;
}

class C44A780 { public: u8 pad[PMR_VIEW_SIZE(0x30, 0x48)]; int m_count; void OnWrap(); void Increment(); };
// FUNCTION: PMR 0x0044A780
void C44A780::Increment()
{
    if (++m_count == 0)
        OnWrap();
}

struct Thing_Base_2;
class NavPoints_Process_2 { public: u8 pad[PMR_NAVPROC_ACTIVE]; u8 m_locked; u8 pad19[PMR_NAVPROC_2D - PMR_NAVPROC_ACTIVE - 1]; u8 m_value; void SetRaceTrackSupport(u8 v); };
// FUNCTION: PMR 0x00443490 // PSP: NavPoints_Process::SetRaceTrackSupport(char)
void NavPoints_Process_2::SetRaceTrackSupport(u8 v)
{
    if (!m_locked)
        m_value = v;
}

namespace Gfx { struct AnimFrame { Matrix* m_matrices; }; }
class Motion { public: u8 pad[PMR_MOTION_SLAVES]; ThingList m_member; void ReleaseSlaves(); void DrawSlaves(); void Update(const Vector* pos, const Quaternion* rot, Gfx::AnimNode* pose, const Vector* ofs); void SetFromMatrix(const Matrix* m, const Vector* ofs, Gfx::AnimNode* pose); void ReleaseSlavesByType(u8 kind); void Init(); void Upload(void* out); void Refresh(); };
// FUNCTION: PMR 0x00448040 // PSP: Motion::ReleaseSlaves()
void Motion::ReleaseSlaves()
{
    m_member.ReleaseAll();
    m_member.RemoveReleasedThings();
}

struct ControllerSettings { u32 m_0; u32 m_4; };
struct Profile_Data
{
    u8 pad0[0x2C];
    u32 m_2c;
    union {
        ControllerSettings m_controllers[1];
        struct {
            u32 m_30;
            u8 m_sfxVolume;
            u8 m_musicVolume;
        };
    };
    u8 pad38[0x78 - 0x38];
    u32 m_78[0x28];
};

// FUNCTION: PMR 0x004446A0 // PSP: GameSettings_Process::GetControllerSettings(unsigned int)
ControllerSettings* GameSettings_Process::GetControllerSettings(u32 pad)
{
    return &m_pProfileData->m_controllers[pad];
}

#if defined(_MSC_VER)
typedef u32 C44E070_Player;
#else
typedef void* C44E070_Player;
#endif
class C44E050_Item { public: virtual bool Ready(u32 t); virtual void V1(); virtual C44E070_Player Poll(); virtual void V3(); virtual void V4(); virtual void Release(); u8 pad[0x54 - sizeof(void*)]; float m_blend; u32 m_flags; };
class C44E050_Blend { public: void Reset(); };
struct C44E050_Owner { u8 pad[PMR_VIEW_SIZE(0x110, 0x188)]; ThingList m_list; };
struct C448F50_Entry;
struct C448F50_Out;
class Thing_Base { public: u8 pad[PMR_VIEW_SIZE(0x18, 0x30)]; C44E050_Owner* m_owner; void Release(); void SlaveMove(const C448F50_Entry* e, const Vector* pos, C448F50_Out* out); };
class CameraStack
{
public:
    C44E050_Item* m_slots[8];
    struct Rec { u32 m_0, m_4, m_8, m_c; } m_recs[8];
    C44E050_Blend m_blend;
    u8 pada1[0xE0 - 0xA1];
    float m_e0;
    Thing_Base* m_view;
    u32 GetNumCameras(); C44E070_Player GetPlayer(); bool Contains(C44E070_Player v); void LinkLast(bool snap); void ReturnToPlayerFromTAC(bool snap);
    CameraStack();
    void Reset();
    void Init();
    void LinkFirstReady(u32 t, bool snap);
    void Push(C44E050_Item* item, bool snap);
    void PushAndReplace(C44E050_Item* item, bool snap);
};
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(CameraStack, m_e0) == 0x100 && __builtin_offsetof(CameraStack, m_view) == 0x108), "native CameraStack layout (pmr/ViewManager_Process.h)");
#endif
// FUNCTION: PMR 0x0044E050 // PSP: CameraStack::GetNumCameras()
u32 CameraStack::GetNumCameras()
{
    u32 i;
    for (i = 0; i < 8; i++)
        if (!m_slots[i])
            break;
    return i;
}

// FUNCTION: PMR 0x0044E0F0 // PSP: CameraStack::Push(Camera*, bool)
void CameraStack::Push(C44E050_Item* item, bool snap)
{
    int n = GetNumCameras();
    item->m_flags |= 2;
    if (n != 0) {
        for (int k = 0; k < n; k++)
            m_slots[k]->m_flags &= ~2;
    }
    if (n == 0 || snap) {
        item->m_blend = 1.0f;
        for (int k = 0; k < n; k++)
            m_slots[k]->m_blend = 0.0f;
    }
    m_slots[n] = item;
    m_recs[n].m_0 = 0;
    m_recs[n].m_4 = 0;
    m_recs[n].m_8 = 0;
    m_recs[n].m_c = 0;
}

// FUNCTION: PMR 0x0044E1B0 // PSP: CameraStack::PushAndReplace(Camera*, bool)
void CameraStack::PushAndReplace(C44E050_Item* item, bool snap)
{
    int n = GetNumCameras();
    item->m_flags |= 2;
    if (n != 0) {
        for (int k = 0; k < n - 1; k++)
            m_slots[k]->m_flags &= ~2;
        m_slots[n - 1]->m_flags = (m_slots[n - 1]->m_flags & ~2) | 4;
    }
    if (snap) {
        item->m_blend = 1.0f;
        for (int k = 0; k < n; k++)
            m_slots[k]->m_blend = 0.0f;
    }
    m_slots[n] = item;
    m_recs[n].m_0 = 0;
    m_recs[n].m_4 = 0;
    m_recs[n].m_8 = 0;
    m_recs[n].m_c = 0;
}

// FUNCTION: PMR 0x0044DFD0
void CameraStack::Init()
{
    memset(m_slots, 0, sizeof(m_slots));
    m_blend.Reset();
    m_e0 = 0.98f;
    m_view = 0;
}

// FUNCTION: PMR 0x0044E010
CameraStack::CameraStack()
{
    Init();
}

// FUNCTION: PMR 0x0044E6E0 // PSP: CameraStack::Reset()
void CameraStack::Reset()
{
    u32 n = GetNumCameras();
    for (u32 i = 0; i < n; i++) {
        if (m_slots[i]) {
            m_slots[i]->Release();
            m_slots[i] = 0;
        }
    }
    m_blend.Reset();
    m_e0 = 0.98f;
    if (m_view) {
        C44E050_Owner* owner = m_view->m_owner;
        m_view->Release();
        owner->m_list.RemoveReleasedThings();
        m_view = 0;
    }
}

class C448B60 { public: u8 pad[PMR_MOTION_BONECTL + PMR_ARRAY_COUNT]; u32 m_44; u8 pad48[PMR_MOTION_LOCALCTL - PMR_MOTION_BONECTL - 4]; u32 m_84; u8 pad88[PMR_MOTION_DIFFMODS - PMR_MOTION_LOCALCTL - 4]; u32 m_bc; void Reset(); };
// FUNCTION: PMR 0x00448B60
void C448B60::Reset()
{
    m_44 = 0;
    m_84 = 0;
    m_bc = 0;
}

struct WorldScene_View { __w64 unsigned int m_handle; };   // the FileStreaming_Process*
struct WorldScene_Text { char* m_buffer; void SetText(const char* s) { strcpy(m_buffer + PMR_GS_NAME, s); } };
class WorldScene_Pad { public: void* pad[(0xC) / 4]; };
class WorldScene_Pad2a { public: void* pad[(0x24 - 0x10) / 4]; };
class WorldCam { public: u8 pad[PMR_VIEW_SIZE(0xA0, 0xC0)]; Matrix m_rot; };
class ViewManager_Process { public: WorldCam* GetCameraByIndex(int i); };
struct WorldScene_Views { ViewManager_Process* m_views; };
class WorldScene_Pad2 { public: void* pad[(0x38 - 0x28) / 4]; };
class WorldTriggers { public: u8 pad[PMR_TRIGGERS_PAUSED]; u8 m_disabled; void OnRemoved(void* obj); void Forget(void* obj); };
struct WorldNetEntry { u8 pad[8]; __w64 unsigned int m_8; u16 m_c; };
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || __builtin_offsetof(WorldNetEntry, m_c) == 0x10, "WorldNetEntry = WGX_TileBase natively (m_thing pointer-sized)");
#endif
struct WorldPickup;
class Tiles_Process { public: WorldNetEntry* GetTileByID(u32 key, u32 id); void* CreateTile(WorldPickup* r, bool force); void RenderQuadrantManagedTile(void* p); };
struct WorldScene_Triggers { WorldTriggers* m_triggers; };
class WorldScene_Pad3 { public: void* pad[(0x50 - 0x3C) / 4]; };
#if defined(_MSC_VER)
typedef u32 WcFogF;
#else
typedef float WcFogF;
#endif
class WorldCamMgr { public: void Setup(void* frustum); void SetFog(void* frustum, u32 color, u8 on, WcFogF a, WcFogF b); };
struct WorldScene_Cam { WorldCamMgr* m_cam; };
class SoundManager { public: void PlaySong(); };
struct WorldScene_Sky { SoundManager* m_sky; };
class WorldScene_Pad3b { public: void* pad[(0x64 - 0x58) / 4]; };
struct WorldScene_Net { Tiles_Process* m_net; };
class WorldScene_Pad4 { public: void* pad[(0x6C - 0x68) / 4]; };
#if defined(_MSC_VER)
class WorldGate { public: virtual void V0(); virtual void V1(); virtual void V2(); virtual bool IsOpen(); };
#else
class WorldGate { public: virtual ~WorldGate(); virtual void V1(); virtual void V2(); virtual bool IsOpen(); };
#endif
class Session { public: u8 pad[PMR_NETPROC_SESSION]; WorldGate* m_gate; };
class WorldScene_Pad5 { public: void* pad[(4) / 4]; };
struct WorldScene_Mode { Session* m_session; };
struct WorldScene_Spawn { void* m_spawn; };
struct EngineProcesses : public WorldScene_Pad, public WorldScene_View, public WorldScene_Pad2a, public WorldScene_Views, public WorldScene_Pad2, public WorldScene_Triggers,
                         public WorldScene_Pad3, public WorldScene_Cam, public WorldScene_Sky, public WorldScene_Pad3b, public WorldScene_Net,
                         public WorldScene_Pad4, public WorldScene_Text, public WorldScene_Pad5, public WorldScene_Mode,
                         public WorldScene_Spawn {};
// FUNCTION: PMR 0x00446D30
Session* GameSettings_Process::GetSession()
{
    return *(m_pEngineProcesses ? &m_pEngineProcesses->m_session : 0);
}

// FUNCTION: PMR 0x00444620
void GameSettings_Process::RefreshMemoryCardState()
{
    m_2c62 = 1;
    m_2c63 = 1;
    m_2c64 = 1;
}

struct C449C80_T { u8 pad[PMR_SCRIPTMOTION_BLENDSCALE]; PmrF32Arg m_id; };
class Motion_2 { public: u8 pad[PMR_MOTION_SCRIPT]; C449C80_T* m_owner; u8 Post(int type, PmrF32Arg id, __w64 unsigned int arg); u8 HeartbeatA(__w64 unsigned int arg); };
// FUNCTION: PMR 0x00449C80 // PSP: Motion::HeartbeatA(char*)
u8 Motion_2::HeartbeatA(__w64 unsigned int arg)
{
    return Post(2, m_owner->m_id, arg);
}

// FUNCTION: PMR 0x004447B0 // PSP: GameSettings_Process::ResetCurrentLevel()
void GameSettings_Process::ResetCurrentLevel()
{
    for (u32 i = 0; i < 8; i++) {
        m_state.m_2134[i] = 0;
        m_state.m_2154[i] = 0;
        m_state.m_2174[i] = 0;
        m_state.m_21b4[i] = 0;
    }
    m_state.m_268c = 1;
    ResetCurrentLevel_Internal();
}

// FUNCTION: PMR 0x004447F0 // PSP: GameSettings_Process::ResetGame()
void GameSettings_Process::ResetGame()
{
    m_state.m_2130 = 1;
    m_state.m_2662 = 0;
    m_state.m_2664 = 0;
    m_state.m_timeout = 300000;
    m_state.m_266c = 10;
    m_state.m_2670 = 1000;
    m_state.m_2674 = 3;
    m_state.m_2678 = 0;
    m_state.m_267c = 3;
    m_state.m_26a8 = -1;
    m_state.m_26ac = 0;
    m_state.m_26b0 = 0;
    ResetCurrentLevel();
    ResetGame_Internal();
}

// FUNCTION: PMR 0x00445930
char* GameSettings_Process::GetActiveMemoryCardLevelDetails()
{
    int last = m_state.m_memoryCardPort - 1;
    int count = GetMemoryCardStatus(m_state.m_memoryCardPort, 0);
    u32 index = m_state.m_currentSlot - 1;
    if (m_2ce8 != last || count != m_2ce4)
        m_2c64 = 1;
    if (m_2cec == index && !m_2c64) {
        m_changedText[0] = 0;
        m_state.m_26a0 = 0;
    } else {
        m_2ce8 = last;
        m_2cec = index;
        m_2ce4 = count;
        if (index >= 8 || count != 1)
            return 0;
    }
    return m_changedText;
}

// FUNCTION: PMR 0x00444CD0 // PSP: GameSettings_Process::RestartCurrentLevel()
void GameSettings_Process::RestartCurrentLevel()
{
    ResetCurrentLevel();
    RestartCurrentLevel_Internal();
    m_ready = 1;
}

// FUNCTION: PMR 0x00444F80 // PSP: GameSettings_Process::~GameSettings_Process()
GameSettings_Process::~GameSettings_Process() {}
// FUNCTION: PMR 0x00446D10 sym=??_GGameSettings_Process@@UAEPAXI@Z

// FUNCTION: PMR 0x00444480 // PSP: GameSettings_Process::Heartbeat(ProcessManager*)
void GameSettings_Process::Heartbeat(ProcessManager*) {}

// FUNCTION: PMR 0x004446C0 // PSP: GameSettings_Process::IsGamePaused()
char GameSettings_Process::IsGamePaused() { return m_state.m_paused; }

// FUNCTION: PMR 0x00444CB0 // PSP: GameSettings_Process::SetPause_Callback(void (*)(ProcessManager*, void*, char, char), void*)
void GameSettings_Process::SetPause_Callback(GameSettings_PauseCallback callback, void* data)
{
    m_pauseCallback = callback;
    m_pauseData = data;
}

struct NetTypePair { u32 m_0; u32 m_4; u32 m_8; __w64 unsigned int m_c; };
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || sizeof(NetTypePair) == 0x18, "unit_00440000.cpp: NetTypePair view (pmr/NetTypeLib.h)");
#endif
typedef NetTypePair NetMessagePair;
namespace sbi { namespace net {
class Engine;
class Connection { public: virtual void a0(); PMR_VDTOR_2ND virtual void a1(); virtual void a2(); virtual void a3(); VSLOTS4(b) virtual void c0(); virtual __w64 unsigned int Resolve(u32 id); virtual void c2(); virtual __w64 unsigned int Resolve2(u32 id); };   // CreateClass / CreateMessage: NetHandler*
} }
class NetTypeLibBase
{
public:
    NetTypeLibBase(NetTypePair* pairs, unsigned int count);
    virtual ~NetTypeLibBase() {}
    virtual void OnEngineStart(sbi::net::Engine* engine) = 0;
    u32 m_4; u32 m_8; NetTypePair* m_entries; u32 m_count;
    void OnConnectionStart(sbi::net::Connection* connection);
    void OnConnectionStop();
    void OnEngineStop();
};
// FUNCTION: PMR 0x0044CA60 // PSP: NetTypeLibBase::NetTypeLibBase(NetTypePair*, unsigned int)
NetTypeLibBase::NetTypeLibBase(NetTypePair* entries, unsigned int count)
{
    m_entries = entries;
    m_count = count;
}

// FUNCTION: PMR 0x0044CAC0 // PSP: NetTypeLibBase::OnConnectionStop()
void NetTypeLibBase::OnConnectionStop()
{
    for (u32 i = 0; i < m_count; i++)
        m_entries[i].m_c = 0;
}

// FUNCTION: PMR 0x0044CB10 // PSP: NetTypeLibBase::OnEngineStop()
void NetTypeLibBase::OnEngineStop()
{
    OnConnectionStop();
    for (u32 i = 0; i < m_count; i++)
        m_entries[i].m_8 = (u32)-1;
}

class NetMessageLibBase
{
public:
    NetMessageLibBase(NetMessagePair* pairs, unsigned int count);
    virtual ~NetMessageLibBase() {}
    virtual void OnEngineStart(sbi::net::Engine* engine) = 0;
    u32 m_4; u32 m_8; NetMessagePair* m_entries; u32 m_count;
    void OnConnectionStart(sbi::net::Connection* connection);
    void OnConnectionStop();
    void OnEngineStop();
};
// FUNCTION: PMR 0x0044CB60 // PSP: NetMessageLibBase::NetMessageLibBase(NetMessagePair*, unsigned int)
NetMessageLibBase::NetMessageLibBase(NetMessagePair* entries, unsigned int count)
{
    m_entries = entries;
    m_count = count;
}

// FUNCTION: PMR 0x0044CBC0 // PSP: NetMessageLibBase::OnConnectionStop()
void NetMessageLibBase::OnConnectionStop()
{
    for (u32 i = 0; i < m_count; i++)
        m_entries[i].m_c = 0;
}

// FUNCTION: PMR 0x0044CC40 // PSP: NetMessageLibBase::OnEngineStop()
void NetMessageLibBase::OnEngineStop()
{
    OnConnectionStop();
    for (u32 i = 0; i < m_count; i++)
        m_entries[i].m_8 = (u32)-1;
}

// FUNCTION: PMR 0x00444DC0 // PSP: GameSettings_Process::SaveProcess()
bool GameSettings_Process::SaveProcess()
{
    m_savedState = m_state;
    return true;
}

// FUNCTION: PMR 0x00444DE0 // PSP: GameSettings_Process::RestoreProcess()
bool GameSettings_Process::RestoreProcess()
{
    m_state = m_savedState;
    return true;
}

// FUNCTION: PMR 0x004444B0 // PSP: GameSettings_Process::GetLoadedProgression(int*, int*)
void GameSettings_Process::GetLoadedProgression(int* script, int* id)
{
    *script = m_progressionScript;
    *id = m_progressionScriptID;
}

extern "C" char* strlcpy(char* dst, const char* src, int size);
// FUNCTION: PMR 0x00444720 // PSP: GameSettings_Process::GetPlayerName(unsigned int) const
char* GameSettings_Process::GetPlayerName(u32 player) const
{
    char* r = 0;
    if (player > 0 && player <= 8)
        r = (char*)m_state.m_playerNames[player - 1];
    return r;
}

// FUNCTION: PMR 0x00444490 // PSP: GameSettings_Process::EndLevel(char, unsigned char)
void GameSettings_Process::EndLevel(char kind, u8 mode)
{
    m_ready = 0;
    m_endKind = kind;
    m_endMode = mode;
}

// FUNCTION: PMR 0x004444D0 // PSP: GameSettings_Process::SetProgressionScriptID(int, int)
void GameSettings_Process::SetProgressionScriptID(int script, int id)
{
    if (script >= 0)
        m_progressionScript = script;
    if (id >= 0)
        m_progressionScriptID = id;
}

struct C442F10_Item { u8 m_data[PMR_SIZEOF_NavPoint]; };
struct C442F10_List { C442F10_Item* m_items; int m_count; };
class NavPoints_Process_3 { public: u8 pad[PMR_NAVPROC_HOLDER]; C442F10_List* m_list; C442F10_Item* GetNavPoint(int i); };
// FUNCTION: PMR 0x00442F10 // PSP: NavPoints_Process::GetNavPoint(int)
C442F10_Item* NavPoints_Process_3::GetNavPoint(int i)
{
    C442F10_Item* r = 0;
    C442F10_List* list = m_list;
    if (list && i >= 0 && i < list->m_count)
        r = &list->m_items[i];
    return r;
}

struct C447FF0_T { u8 pad[PMR_SCRIPTMOTION_FLAGS + 3]; u8 m_flag; };
class Motion_3 { public: u8 pad[PMR_MOTION_SCRIPT]; C447FF0_T* m_owner; u8 m_14; u8 m_15; u8 m_16; bool WildCard_Fire(); };
// FUNCTION: PMR 0x00447FF0 // PSP: Motion::WildCard_Fire()
bool Motion_3::WildCard_Fire()
{
    bool r = false;
    if (m_owner) {
        if (m_owner->m_flag)
            r = (m_16 & 0xF) == 2;
        else
            r = m_14 > 1;
    }
    return r;
}

namespace Gfx { struct AnimModelMaster { u32 m_boneCount; const char* m_name; u32 m_8; u32 m_C; AnimNode* m_nodes; }; }
class Motions_Process : public Process_Base
{
public:
    Motions_Process();
#if defined(_MSC_VER) && !defined(__clang__)
    virtual ~Motions_Process() {}
#else
    virtual ~Motions_Process();
#endif
    virtual void ProcessAdded(ProcessManager* mgr, Process_Base* p);
    virtual bool Shutdown(ProcessManager* mgr);
    virtual bool Startup(ProcessManager* mgr);
    virtual void ProcessRemoved(ProcessManager* mgr, Process_Base* p);
    __w64 unsigned int m_1c;
    static Gfx::AnimModelMaster s_singleNodeMaster;
};
// FUNCTION: PMR 0x00446D90 sym=??1Motions_Process@@UAE@XZ
// FUNCTION: PMR 0x0044A700 sym=??_GMotions_Process@@UAEPAXI@Z
// FUNCTION: PMR 0x0044A5D0 // PSP: Motions_Process::Motions_Process()
Motions_Process::Motions_Process() : Process_Base(0x128C65F0, "Motions")
{
    m_1c = 0;
}
#if !defined(_MSC_VER) || defined(__clang__)
Motions_Process::~Motions_Process() {}
#endif

class C447D30_Node
{
public:
    virtual void V00(); virtual void V01(); virtual void V02(); virtual void V03();
    virtual void V04(); virtual void V05(); virtual void V06(); virtual void V07();
    virtual void V08(); PMR_THING_DTOR_SLOTS virtual void V09(); virtual void V10(); virtual void V11();
    virtual void V12(); virtual void V13(); virtual void V14(); virtual void V15();
    virtual void V16(); virtual void V17(); virtual void V18(); virtual void V19();
    virtual void V20(); virtual void V21(); virtual void V22(); virtual void V23();
    virtual void V24(u32 arg);
    u8 pad[PMR_THING_PREV - sizeof(void*)];
    C447D30_Node* m_next;
};
class C447D30 { public: u8 pad[PMR_MOTION_SLAVES + sizeof(void*)]; C447D30_Node* m_head; void Broadcast(u32 arg); };
// FUNCTION: PMR 0x00447D30
void C447D30::Broadcast(u32 arg)
{
    for (C447D30_Node* p = m_head; p; p = p->m_next)
        p->V24(arg);
}

struct C44F8C0_Item { u32 m_current; u32 m_previous; };
struct C44F8C0_List { u8 pad[PMR_VIEW_SIZE(8, 0x10)]; u32 m_count; C44F8C0_Item** m_items; };
struct C44FB00_State;
class Triggers_Process { public: u8 pad[PMR_TRIGGERS_OBJECTIVES]; C44F8C0_List* m_list; bool MissionObjectives_SaveState(); static void MissionObjectives_SetMoSavedState(C44FB00_State* s, int mode); };
// FUNCTION: PMR 0x0044F8C0 // PSP: Triggers_Process::MissionObjectives_SaveState()
bool Triggers_Process::MissionObjectives_SaveState()
{
    for (u32 i = 0; i < m_list->m_count; i++) {
        C44F8C0_Item* item = m_list->m_items[i];
        item->m_previous = item->m_current;
    }
    return true;
}

class C44CCB0_Holder;
struct Thing_Base_2
{
    virtual void a00(); virtual void a01();
    virtual Matrix* GetBody();
    virtual void a03();
    VSLOTS4(a1) virtual void a20();
#if !defined(_MSC_VER)
    virtual ~Thing_Base_2();
#endif
    virtual void a21(); virtual void a22(); virtual void a23(); VSLOTS4(a3) VSLOTS4(b0) VSLOTS4(b1) VSLOTS4(b2)
    virtual int GetVariant(); virtual void SetVariant(int v);
    virtual u32 GetSpawnArg();
    virtual void b33();
    virtual void c00();
    virtual void OnSpawn(u32 arg);
    virtual void c02(); virtual void c03();
    VSLOTS4(c1) VSLOTS4(c2)
    virtual void OnAttached();
    VSLOTS4(d0) VSLOTS4(d1)
    virtual void OnMoved(u32 arg);
    void SetState(u32 s);
    bool Init(u32 a, u32 b);
    void Release();
    u8 pad4[PMR_VIEW_SIZE(0x14, 0x28)];
    __w64 unsigned int m_18;
    Thing_Base_2* m_prev;
    Thing_Base_2* m_next;
    C44CCB0_Holder* m_holder;
    u8 pad28[PMR_VIEW_SIZE(8, 0xC)];
    u32 m_flags;
    u8 pad34[0x48 - 0x34];
    u16 m_kind;
    bool TestFlag(int bit) { return ((m_flags >> bit) & 1) != 0; }
};
struct C44A000_Def { u8 pad[PMR_SCRIPTMOTION_MASTER]; u32* m_partCount; };
struct C44A000_Part { u8 pad[0x30]; Vector m_offset; };
struct C44A000_Parts { C44A000_Part* m_parts; };
class Motion_4
{
public:
    u8 pad[PMR_MOTION_SCRIPT];
    C44A000_Def* m_def;
    u8 pad14[2];
    u8 m_flags;
    u8 pad17;
#if !defined(_MSC_VER)
    u8 m_time[4];
#endif
    C44A000_Parts* m_18;
    u8 pad1c[PMR_MOTION_SCALE - PMR_MOTION_BONES - sizeof(void*)];
    PmrF32Arg m_e0;
    void Play(__w64 unsigned int b, __w64 unsigned int a, __w64 unsigned int c, __w64 unsigned int d);   // (Vector*, Quaternion*, ...)
    void BuildMatricesWorld(__w64 unsigned int a, __w64 unsigned int b, PmrF32Arg c);
    float Reset();
};
// FUNCTION: PMR 0x0044A000 // PSP: Motion::BuildMatricesWorld(Quaternion*, Vector*, float)
void Motion_4::BuildMatricesWorld(__w64 unsigned int a, __w64 unsigned int b, PmrF32Arg c)
{
    if (m_18) {
        m_flags &= 0x7F;
        m_e0 = c;
        Play(b, a, 0, 0);
    }
}

// FUNCTION: PMR 0x0044E070 // PSP: CameraStack::GetPlayer()
C44E070_Player CameraStack::GetPlayer()
{
    for (u32 i = 0; i < 8; i++)
        if (m_slots[i] && m_slots[i]->Poll())
            return m_slots[i]->Poll();
    return 0;
}

// FUNCTION: PMR 0x00444740 // PSP: GameSettings_Process::SetPlayerName(unsigned int, const char*)
void GameSettings_Process::SetPlayerName(u32 player, const char* name)
{
    if (player > 0 && player <= 8)
        strlcpy(m_state.m_playerNames[player - 1], name, 0x80);
}

// FUNCTION: PMR 0x00444E20 // PSP: GameSettings_Process::SetMemcardDefaults(char)
void GameSettings_Process::SetMemcardDefaults(char)
{
    m_pProfileData->m_2c = 1;
    m_pProfileData->m_30 = 1;
    memset(m_pProfileData->m_78, 0, sizeof(m_pProfileData->m_78));
}

// Applies the music/effects volumes (percent) of the options block.
extern "C" void AudioLib_SetMasterVolume(int a, int channel, int volume);
extern "C" void C444870_Apply(u32 v);
extern "C" void C444870_Notify(void* owner);
// FUNCTION: PMR 0x00444870 // PSP: GameSettings_Process::ApplyDefaultGameData()
void GameSettings_Process::ApplyDefaultGameData()
{
    AudioLib_SetMasterVolume(0, 0, (int)((float)(m_pProfileData->m_musicVolume * 0x7FFF) * 0.01f));
    AudioLib_SetMasterVolume(0, 1, (int)((float)(m_pProfileData->m_sfxVolume * 0x7FFF) * 0.01f));
    C444870_Apply(m_pGlobalProfileData->m_c);
    C444870_Notify(this);
}

struct C442FD0_Node { u8 pad[PMR_NAVPOINT_PARENT]; C442FD0_Node* m_next; };
// FUNCTION: PMR 0x00442FD0 // PSP: NavPoints_Process::FillPointerArrayPath(NavPoint*, NavPoint**, unsigned int)
u32 NavPoints_Process::FillPointerArrayPath(C442FD0_Node* head, C442FD0_Node** out, u32 max)
{
    u32 n = 0;
    for (C442FD0_Node* p = head; p; p = p->m_next) {
        if (n >= max)
            return n;
        out[n] = p;
        n++;
    }
    if (n < max)
        out[n] = 0;
    return n;
}

struct C4498D0_Info { u8 pad[8]; PmrF32Arg m_8; };   // Gfx::AnimationData (m_start)
struct C4498D0_Item { u8 pad[PMR_SCRIPTMOTION_ANIM]; C4498D0_Info* m_info; };
class Motion_5 { public: u8 pad[PMR_MOTION_SCRIPT]; C4498D0_Item* m_current; void Leave(C4498D0_Item* item, PmrF32Arg info); void Refresh(); void Init(C4498D0_Item* item, bool notify); };
// FUNCTION: PMR 0x004498D0 // PSP: Motion::Init(Script_Motion*, char)
void Motion_5::Init(C4498D0_Item* item, bool notify)
{
    if (notify && m_current)
        Leave(item, item->m_info->m_8);
    m_current = item;
    Refresh();
}

// FUNCTION: PMR 0x00444440 // PSP: GameSettings_Process::ProcessRemoved(ProcessManager*, Process_Base*)
void GameSettings_Process::ProcessRemoved(ProcessManager*, Process_Base* p)
{
    u32 id = p->m_id;
    if (id == 0x17E8EF0B) {
        m_pProcessManager = 0;
        m_pThingManager = 0;
        m_active = 0;
    } else if (id == 0x128ABB0F) {
        m_pThingManager = 0;
    }
}

// FUNCTION: PMR 0x0044CA80 // PSP: NetTypeLibBase::OnConnectionStart(sbi::net::Connection*)
void NetTypeLibBase::OnConnectionStart(sbi::net::Connection* src)
{
    for (u32 i = 0; i < m_count; i++) {
        u32 id = m_entries[i].m_8;
        m_entries[i].m_c = src->Resolve(id);
    }
}

// FUNCTION: PMR 0x0044CB80 // PSP: NetMessageLibBase::OnConnectionStart(sbi::net::Connection*)
void NetMessageLibBase::OnConnectionStart(sbi::net::Connection* src)
{
    for (u32 i = 0; i < m_count; i++) {
        u32 id = m_entries[i].m_8;
        m_entries[i].m_c = src->Resolve2(id);
    }
}

struct C44A980_Frame { Vector m_pos; Vector m_dir; };
struct C44A980_T { void* m_0; C44A980_Frame* m_frame; };
class C44A980 { public: u8 pad[PMR_WORLD_DATA]; C44A980_T* m_ptr; bool GetFrame(Vector* pos, Vector* dir); };
// FUNCTION: PMR 0x0044A980
bool C44A980::GetFrame(Vector* pos, Vector* dir)
{
    bool r = false;
    if (m_ptr && m_ptr->m_frame) {
        if (pos)
            *pos = m_ptr->m_frame->m_pos;
        if (dir)
            *dir = m_ptr->m_frame->m_dir;
        r = true;
    }
    return r;
}

// FUNCTION: PMR 0x0044E0A0
bool CameraStack::Contains(C44E070_Player v)
{
    u32 n = GetNumCameras();
    for (u32 i = 0; i < n; i++) {
        if (m_slots[i]->Poll() == v)
            return true;
    }
    return false;
}

struct C442E50_List { void* m_0; u32 m_count; };
class C442E50_Sink { public: virtual void a0(); PMR_VDTOR_2ND virtual void a1(); virtual void a2(); virtual void a3(); VSLOTS4(b) VSLOTS4(c) virtual void d0(); virtual void d1(); virtual void Remove(u32 id); };
class C442E50 { public: u8 pad[PMR_NAVPROC_1C + sizeof(void*)]; C442E50_Sink* m_sink; void* m_24; C442E50_List* m_list;
    u8 pad2c[PMR_NAVPROC_HANDLES - PMR_NAVPROC_HOLDER - sizeof(void*)]; u32* m_items; void Release(); };
// FUNCTION: PMR 0x00442E50
void C442E50::Release()
{
    if (m_list) {
        if (m_items) {
            for (u32 i = 0; i < m_list->m_count; i++)
                m_sink->Remove(m_items[i]);
        }
        m_list = 0;
    }
}

namespace CollisionLib { class CollisionGrid; class CollisionProcess_Base; }
void SetCollisionGridStatic(CollisionLib::CollisionGrid* grid, CollisionLib::CollisionProcess_Base* process);
struct C44C250_Sub
{
    void* m_0; u8 pad[PMR_COLLMGR_OWNER - sizeof(void*)];
    CollisionLib::CollisionProcess_Base* m_10;      // m_owner
    CollisionLib::CollisionGrid* m_14;
    void* m_18;
    CollisionLib::CollisionGrid* m_1c;              // m_grid
    void Set(CollisionLib::CollisionGrid* v) { SetCollisionGridStatic(v, m_10); m_14 = v; m_1c = v; }
};
struct C44C250_Obj { u8 pad[PMR_COLLISIONS_MANAGER]; C44C250_Sub m_sub; };
struct C44C250_Inner { u8 pad[PMR_THINGMANAGER_COLLISIONS]; C44C250_Obj* m_obj; };
struct C44C250_B2 { C44C250_Inner* m_inner; };
struct C44C250_B1 { void* pad[0x78 / 4]; };
struct C44C250_Owner : public C44C250_B1, public C44C250_B2 {};
struct C44C250_T { void* m_0; CollisionLib::CollisionGrid* m_4; };   // the WorldLevel (World_Process::m_2c)
class World_Process_3 { public: u8 pad[sizeof(void*) == 8 ? 0x38 : 0x28]; C44C250_Owner* m_owner; C44C250_T* m_target; void World_SetCollisionGrid(CollisionLib::CollisionGrid* v); };
// FUNCTION: PMR 0x0044C250 // PSP: World_Process::World_SetCollisionGrid(CollisionLib::CollisionGrid*)
void World_Process_3::World_SetCollisionGrid(CollisionLib::CollisionGrid* v)
{
    if (m_target)
        m_target->m_4 = v;
    C44C250_B2* b = m_owner;
    b->m_inner->m_obj->m_sub.Set(v);
}

struct C443190_Node { u8 pad[PMR_NAVPOINT_FLAGS]; u32 m_flags; C443190_Node* m_next; C443190_Node* m_60; };
class C443190 { public: u8 pad[PMR_NAVPROC_CLOSED]; C443190_Node* m_head; void Remove(C443190_Node* node); };
// FUNCTION: PMR 0x00443190
void C443190::Remove(C443190_Node* node)
{
    C443190_Node* p = m_head;
    if (node == p) {
        m_head = p->m_60;
        node->m_flags &= ~4;
        return;
    }
    while (p->m_next) {
        if (p->m_next == node) {
            p->m_next = node->m_next;
            break;
        }
        p = p->m_next;
    }
    node->m_flags &= ~4;
}

// FUNCTION: PMR 0x004446D0 // PSP: GameSettings_Process::PauseGame(char, char)
void GameSettings_Process::PauseGame(char pause, char arg)
{
    if (m_pauseCallback)
        m_pauseCallback(m_pProcessManager, m_pauseData, pause, arg);
    m_state.m_paused = pause;
}

#if defined(_MSC_VER)
struct C44A6B0_T { u8 pad[0x24]; u32 m_24; u8 m_28[4]; };
#else
struct C44A6B0_T { u8 pad[PMR_SCRIPTMOTION_BLENDSCALE]; PmrF32Arg m_24; u8 pad4c[PMR_SCRIPTMOTION_SLAVES - PMR_SCRIPTMOTION_BLENDSCALE - 4]; u8 m_28[4]; };
#endif
class Motion_6 { public: u8 pad[PMR_MOTION_SCRIPT]; C44A6B0_T* m_target; u8 Send(u32 type, PmrF32Arg id, __w64 unsigned int arg); void Post(__w64 unsigned int a, void* b, __w64 unsigned int c); void Flush(__w64 unsigned int a, __w64 unsigned int b); u8 Heartbeat(__w64 unsigned int a, __w64 unsigned int b, __w64 unsigned int c); };
// FUNCTION: PMR 0x0044A6B0 // PSP: Motion::Heartbeat(Thing_Base*, Vector*, char*)
u8 Motion_6::Heartbeat(__w64 unsigned int a, __w64 unsigned int b, __w64 unsigned int c)
{
    u8 r = Send(2, m_target->m_24, c);
    Post(a, m_target->m_28, b);
    Flush(b, 0);
    return r;
}

struct C44AA50_Entry { u32 m_key; u32 m_refs; u32 m_value; __w64 unsigned int m_c; };
struct C44AA50_List { void* pad[0x10 / 4]; u32 m_count; C44AA50_Entry* m_entries; };   // WorldData (four pointers)
class World_Process_4 { public: u8 pad[sizeof(void*) == 8 ? 0x40 : 0x2C]; C44AA50_List* m_list; u32 GetTotalTilesOfType(u32 key, u32 unused); __w64 unsigned int GetTileOfType(u32 key, u32 index, u32 unused); };
// FUNCTION: PMR 0x0044AA50 // PSP: World_Process::GetTotalTilesOfType(unsigned int, unsigned int)
u32 World_Process_4::GetTotalTilesOfType(u32 key, u32 unused)
{
    u32 r = 0;
    C44AA50_List* l = m_list;
    if (l) {
        for (u32 i = 0; i < l->m_count; i++) {
            if (l->m_entries[i].m_refs > 0 && l->m_entries[i].m_key == key) {
                r = l->m_entries[i].m_value;
                break;
            }
        }
    }
    return r;
}

class Camera { public: static float s_blendSpeed; };
struct __declspec(align(16)) C44E3C0_Pose { u8 pad[0x14]; float m_angle; u8 pad18[8]; Matrix m_matrix; u8 pad60[0xB0 - 0x60]; };
class C44E3C0_Skeleton { public: VSLOTS4(a0) VSLOTS4(a1) virtual void a20(); PMR_THING_DTOR_SLOTS virtual void a21(); virtual void a22(); virtual void a23(); VSLOTS4(a3) VSLOTS4(b) virtual void c0(); virtual void c1(); virtual void c2(); virtual void GetPose(u32 bone, C44E3C0_Pose* out); };
struct C44E3C0_Owner { u8 pad[PMR_PLAYER_THING]; C44E3C0_Skeleton* m_skeleton; u8 pad48[PMR_PLAYER_CAMMODE - PMR_PLAYER_THING - sizeof(void*)]; u8 m_bone; };
#if !defined(_MSC_VER) || defined(__clang__)
static_assert(__builtin_offsetof(C44E3C0_Owner, m_skeleton) == PMR_PLAYER_THING && __builtin_offsetof(C44E3C0_Owner, m_bone) == PMR_PLAYER_CAMMODE, "C44E3C0_Owner: Player_Base");
#endif
class C44D4D0
{
public:
    u8 pad[0x10];
    Matrix m_matrix;
    float m_angle;
    float m_fade;
    u8 m_flags;
    u8 pad59[0x60 - 0x59];
    C44E3C0_Owner* m_owner;
    void UpdateFade();
    void Update();
};
// FUNCTION: PMR 0x0044D4D0
void C44D4D0::UpdateFade()
{
    float step = Camera::s_blendSpeed * g_fDeltaTimeSec;
    if (m_flags & 2) {
        m_fade = step + m_fade;
        if (m_fade > 1.0f)
            m_fade = 1.0f;
    } else {
        m_fade = m_fade - step;
        if (m_fade < 0.0f)
            m_fade = 0.0f;
    }
}

struct MotionAnim { u8 pad[PMR_SCRIPTMOTION_ANIM]; Gfx::AnimationData* m_anim; Gfx::AnimModelMaster* m_master; };
#if defined(_MSC_VER)
class Motion_7 { public: u8 pad[0x10]; MotionAnim* m_mesh; u8 pad14[0x30 - 0x14]; float m_time;
#else
class Motion_7 { public: u8 pad[PMR_MOTION_SCRIPT]; MotionAnim* m_mesh; u8 pad14[PMR_MOTION_TIME - PMR_MOTION_SCRIPT - sizeof(void*)]; float m_time;
#endif
    void ExtractBlendedKeyFrame(Gfx::AnimNode* out); };
// FUNCTION: PMR 0x00447F60 // PSP: Motion::ExtractBlendedKeyFrame(Gfx::AnimNode*)
void Motion_7::ExtractBlendedKeyFrame(Gfx::AnimNode* out)
{
    Gfx::AnimModelMaster* h = m_mesh->m_master;
    memcpy(out, h->m_nodes, h->m_boneCount * 32);
    Singleton<Gfx::GFX_Base>::pSingleton->AnimExtractKeyFrame(m_mesh->m_anim, m_time, out, h->m_boneCount);
}

#if defined(_MSC_VER)
class C448060_Node { public: VSLOTS16(a) VSLOTS4(b) VSLOTS4(c) VSLOTS4(d) virtual int GetIndex(); virtual void SetIndex(int i); void Apply(Matrix* m); u8 pad[0x18]; C448060_Node* m_next; };
class Motion_8 { public: u8 pad[0x18]; Gfx::AnimFrame* m_table; u8 pad1c[4]; C448060_Node* m_head; u8 pad24[8]; u32 m_2c; void DrawSlaves(); };
#else
class C448060_Node { public: VSLOTS4(a0) VSLOTS4(a1) virtual void a20(); PMR_THING_DTOR_SLOTS virtual void a21(); virtual void a22(); virtual void a23(); VSLOTS4(a3) VSLOTS4(b) VSLOTS4(c) VSLOTS4(d) virtual int GetIndex(); virtual void SetIndex(int i); void Apply(Matrix* m); u8 pad[PMR_THING_PREV - sizeof(void*)]; C448060_Node* m_next; };
class Motion_8 { public: u8 pad[PMR_MOTION_BONES]; Gfx::AnimFrame* m_table; ThingManager_Process* m_slaveMgr; C448060_Node* m_head; u8 pad30[PMR_MOTION_SCENE - PMR_MOTION_SLAVES - 2 * sizeof(void*)]; __w64 unsigned int m_2c; void DrawSlaves(); };
#endif
// FUNCTION: PMR 0x00448060 // PSP: Motion::DrawSlaves()
void Motion_8::DrawSlaves()
{
    if (m_2c) {
        for (C448060_Node* n = m_head; n; n = n->m_next) {
            int idx = n->GetIndex();
            n->SetIndex(-1);
            n->Apply(&m_table->m_matrices[idx]);
            n->SetIndex(idx);
        }
    }
}

struct C44A730_Slot { u8 pad[sizeof(void*) == 8 ? 0x1C : 0x18]; u16 m_count; u8 pad1a[sizeof(void*) == 8 ? 0xA : 6]; };
struct C44A730_Def { u8 pad[sizeof(void*) == 8 ? 0x54 : 0x48]; u32 m_numSlots; C44A730_Slot* m_slots; u8 pad50[sizeof(void*) == 8 ? 0x10 : 8]; u32 m_locked; };
struct C44A730_Inst { u32 m_0; C44A730_Def* m_def; };
class World_Process_5 { public: u8 pad[sizeof(void*) == 8 ? 0x40 : 0x2C]; C44A730_Inst* m_inst; u32 m_dirty; void World_ClearSweep(); };
// FUNCTION: PMR 0x0044A730 // PSP: World_Process::World_ClearSweep()
void World_Process_5::World_ClearSweep()
{
    if (m_inst) {
        if (m_inst->m_def->m_locked == 0) {
            for (u32 i = 0; i < m_inst->m_def->m_numSlots; i++)
                m_inst->m_def->m_slots[i].m_count = 0;
        }
        m_dirty = 1;
    }
}

class C44A030_Vec
{
public:
    virtual void V0();
#if !defined(_MSC_VER)
    virtual void V0b();
#endif
    virtual bool Grow(u32 a, u32 b);
    u32 m_capacity; u32 m_count; u32 m_c; __w64 unsigned int* m_data;
    int AddSlot() { if (m_count == m_capacity && !Grow(0, 0)) return -1; m_count++; return m_count - 1; }
    __forceinline bool Push(__w64 unsigned int v) { int i = AddSlot(); if (i != -1) m_data[i] = v; return i != -1 ? true : false; }
};
class C44A030 { public: u8 pad[PMR_MOTION_BONECTL]; C44A030_Vec m_vec; bool Add(__w64 unsigned int v); };
// FUNCTION: PMR 0x0044A030
bool C44A030::Add(__w64 unsigned int v) { return m_vec.Push(v); }

// FUNCTION: PMR 0x0044E300
void CameraStack::LinkLast(bool snap)
{
    u32 n = GetNumCameras();
    C44E050_Item* last = m_slots[n - 1];
    last->m_flags = (last->m_flags & ~2) | 4;
    m_slots[n - 2]->m_flags |= 2;
    if (snap) {
        m_slots[n - 2]->m_blend = 1.0f;
        m_slots[n - 1]->m_blend = 0.0f;
    }
}

class SoundManager_WorldSoundData
{
public:
    virtual float GetMusicVolume() = 0;
    virtual float GetMusicPitch() = 0;
    virtual float GetMusicBPM() = 0;
    virtual s16 GetReverbDelay() = 0;
    virtual float GetReverbVolume() = 0;
    virtual float GetReverbFeedback() = 0;
    virtual char GetMuteSound() = 0;
    virtual char GetReverbState() = 0;
};
class WorldObj
{
public:
    virtual void V0(); virtual void V1(); virtual void V2(); virtual void V3(); virtual void V4(); virtual void V5();
    virtual void V6(); virtual void V7(); virtual void V8(); PMR_THING_DTOR_SLOTS virtual void V9(); virtual void V10(); virtual void V11();
    virtual void V12(); virtual void V13(); virtual void V14(); virtual void V15(); virtual void V16(); virtual void V17();
    virtual u32 GetKey();
    u8 pad4[PMR_THING_D0 - sizeof(void*)];
    int m_netId;
};
class DynamicObjectManager_Process { public: int RegisterNewType(); };
void World_SetFog_(Color c);

struct WorldItem
{
    u8 pad[6]; u16 m_id; u8 pad8[PMR_VIEW_SIZE(0x20, 0x28) - 8]; PmrRecordMatrix m_matrix PMR_VIEW_PACKED4; u8 m_type; u8 pad61[3];
    sbi::Shape::Header* m_64; u32 m_frame; u32 m_mask;
};
#if !defined(_MSC_VER) || defined(__clang__)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(WorldItem, m_matrix) == 0x28 && __builtin_offsetof(WorldItem, m_64) == 0x70
              && __builtin_offsetof(WorldItem, m_mask) == 0x7C), "WorldItem: WGX_TileGX's native layout");
#endif
struct WorldList { u8 pad[8]; u32 m_count; void** m_items; };
struct WorldGroup { u8 pad[PMR_VIEW_SIZE(0x28, 0x30)]; u32 m_count; WorldItem** m_items; u8 pad30[PMR_VIEW_SIZE(8, 0x10)]; void* m_shape; u32 m_linkCount; u32* m_links; u8 pad44[PMR_VIEW_SIZE(8, 0x10)]; WorldList* m_list; u8 m_visible; u8 m_lit; u8 pad52[PMR_VIEW_SIZE(0x70 - 0x52, 0x26)]; };
class World_Process : public Process_Base, public SoundManager_WorldSoundData, public Process_Serializer,
                      public Singleton<World_Process>
{
public:
    World_Process();
    virtual ~World_Process();
    virtual void ProcessAdded(ProcessManager* mgr, Process_Base* p);
    virtual void Heartbeat(ProcessManager* mgr);
    virtual void Render(ProcessManager* mgr);
    virtual bool Shutdown(ProcessManager* mgr);
    virtual bool Startup(ProcessManager* mgr);
    virtual void ProcessRemoved(ProcessManager* mgr, Process_Base* p);
    virtual Process_Serializer* GetSerializeInterface();
    virtual int GetRestorePriority() { return 4; }
    virtual bool SaveProcess();
    virtual bool RestoreProcess();
    virtual float GetMusicVolume();
    virtual float GetMusicPitch();
    virtual float GetMusicBPM();
    virtual s16 GetReverbDelay();
    virtual float GetReverbVolume();
    virtual float GetReverbFeedback();
    virtual char GetMuteSound();
    virtual char GetReverbState();
    bool Init(EngineProcesses* processes);
    void World_Unload();
    void Mark(struct WorldGroup* g, int bit);
    void World_Refresh();
    void World_ThingKilled(WorldObj* o);
    Tiles_Process* Net() { WorldScene_Net* n = m_scene; return n->m_net; }
    WorldTriggers* Triggers() { WorldScene_Triggers* t = m_scene; return t->m_triggers; }
    SoundManager* Sky() { WorldScene_Sky* s = m_scene; return s->m_sky; }
    ViewManager_Process* Views() { WorldScene_Views* s = m_scene; return s->m_views; }
    void RenderQuadrant(WorldGroup* g);
    void World_Render();
    WorldCamMgr* Cam() { WorldScene_Cam* c = m_scene; return c->m_cam; }
    struct FileStreaming_Process* Stream() { WorldScene_View* v = m_scene; return (FileStreaming_Process*)v->m_handle; }
    Session* Mode() { WorldScene_Mode* s = m_scene; return s->m_session; }
    void* SpawnSys() { WorldScene_Spawn* s = m_scene; return s->m_spawn; }

    ProcessManager* m_mgr;
    EngineProcesses* m_scene;
    __w64 unsigned int m_2c; u32 m_30; __w64 unsigned int m_34, m_38, m_3c;
    u32 m_40, m_44, m_48; u8 m_4c; u8 pad4d[3]; int m_zone; u32 m_ids[(0xCC - 0x54) / 4]; u32 m_cc; u32 m_d0; int m_d4; u32 m_d8;
};
// FUNCTION: PMR 0x0044C990 sym=??_GWorld_Process@@UAEPAXI@Z
// FUNCTION: PMR 0x0044ACB0 // PSP: World_Process::World_Process()
World_Process::World_Process() : Process_Base(0x128C8D77, "WorldProcess")
{
    m_cc = 0;
    m_d8 = 0;
    m_2c = 0;
}

// FUNCTION: PMR 0x0044AD00 // PSP: World_Process::~World_Process()
World_Process::~World_Process() {}

// FUNCTION: PMR 0x0044AD20
bool World_Process::Init(EngineProcesses* processes)
{
    m_44 = 0;
    m_2c = 0;
    m_30 = 0;
    m_34 = 0;
    m_38 = 0;
    m_3c = 0;
    m_40 = 0;
    m_cc = 0;
    m_mgr = 0;
    m_4c = 0;
    m_48 = 1;
    m_scene = processes;
    m_zone = -1;
    m_d4 = 0;
    return true;
}

// FUNCTION: PMR 0x0044C540 // PSP: World_Process::ProcessRemoved(ProcessManager*, Process_Base*)
void World_Process::ProcessRemoved(ProcessManager*, Process_Base* who)
{
    if (who == this) {
        World_Unload();
        m_active = 0;
    }
}

// FUNCTION: PMR 0x0044BDD0 // PSP: World_Process::World_Unload()
void World_Process::World_Unload()
{
    m_2c = 0;
    m_34 = 0;
    m_38 = 0;
    m_3c = 0;
    World_SetFog_(Color(0, 0, 0, 0));
    EngineProcesses* scene = m_scene;
    WorldScene_Text* t = scene;
    if (t->m_buffer) {
        WorldScene_Text* t2 = scene;
        t2->SetText("");
    }
}

// FUNCTION: PMR 0x0044A8F0
void World_Process::Mark(WorldGroup* g, int bit)
{
    if (m_active && m_2c && g && g->m_visible && g->m_items) {
        for (u32 i = 0; i < g->m_count; i++) {
            WorldItem* it = g->m_items[i];
            if (it && it->m_64) {
                if (it->m_frame != m_d8)
                    it->m_mask = 0;
                g->m_items[i]->m_mask |= 1 << bit;
                g->m_items[i]->m_frame = m_d8;
            }
        }
    }
}

// FUNCTION: PMR 0x0044C110 // PSP: World_Process::World_ThingKilled(Thing_Base*)
void World_Process::World_ThingKilled(WorldObj* o)
{
    if (m_active && m_2c && Net()) {
        int id = o->m_netId;
        if (id != -1) {
            WorldNetEntry* e = Net()->GetTileByID(o->GetKey(), id);
            if (e) {
                if (Triggers() && !Triggers()->m_disabled) {
                    if (e->m_c) {
                        Triggers()->OnRemoved(o);
                        e->m_c = 3;
                    }
                    Triggers()->Forget(o);
                }
                e->m_8 = 0;
                o->m_netId = -1;
            }
        }
    }
}

// FUNCTION: PMR 0x0044C4C0 // PSP: World_Process::ProcessAdded(ProcessManager*, Process_Base*)
void World_Process::ProcessAdded(ProcessManager* mgr, Process_Base* p)
{
    if (p == this) {
        m_mgr = mgr;
        m_d0 = 0;
    } else if (p->m_id == 0x128B2EBC && m_d4 == 0) {
        m_d4 = ((DynamicObjectManager_Process*)p)->RegisterNewType();
    }
    if (!m_active) {
        WorldScene_View* v = m_scene;
        if (v->m_handle) {
            m_active = 1;
            ((World_Process_5*)this)->World_ClearSweep();
            m_cc = 0;
            World_Refresh();
        }
    }
}

struct C443DF0_Node { u8 m_data[PMR_SIZEOF_NavPoint]; };
struct C443DF0_List { C443DF0_Node* m_nodes; };
class NavPoints_Process_5 { public: u8 pad[PMR_NAVPROC_HOLDER]; C443DF0_List* m_list; void Prepare(); bool Link(C443DF0_Node* a, C443DF0_Node* b); C443DF0_Node* FindPath(int a, int b); };
// FUNCTION: PMR 0x00443DF0 // PSP: NavPoints_Process::FindPath(int, int)
C443DF0_Node* NavPoints_Process_5::FindPath(int a, int b)
{
    C443DF0_Node* r = 0;
    if (a != -1 && b != -1) {
        Prepare();
        if (Link(&m_list->m_nodes[a], &m_list->m_nodes[b]))
            r = &m_list->m_nodes[a];
        else
            r = 0;
    }
    return r;
}

class C44A080 { public: u8 pad[PMR_MOTION_LOCALCTL]; C44A030_Vec m_vec; bool Add(__w64 unsigned int v); };
// FUNCTION: PMR 0x0044A080
bool C44A080::Add(__w64 unsigned int v) { return m_vec.Push(v); }

// FUNCTION: PMR 0x00444640 // PSP: GameSettings_Process::SetMovieToPlay(char*, float, int)
void GameSettings_Process::SetMovieToPlay(char* name, float scale, int style)
{
    if (name) {
        strcpy(m_movieName, name);
        m_movieScale = scale;
        m_movieStyle = style;
    } else {
        m_movieName[0] = 0;
        m_movieScale = 0;
        m_movieStyle = 0;
    }
}

class Motion_9 { public: u8 pad[PMR_MOTION_DIFFMODS]; C44A030_Vec m_vec; bool AddDifferenceAnimModifier(__w64 unsigned int v); };
// FUNCTION: PMR 0x0044A0E0 // PSP: Motion::AddDifferenceAnimModifier(DifferenceAnimModifier*)
bool Motion_9::AddDifferenceAnimModifier(__w64 unsigned int v) { return m_vec.Push(v); }

// FUNCTION: PMR 0x00444D60 // PSP: GameSettings_Process::OverrideButtonMapEntries(int, int, unsigned int)
void GameSettings_Process::OverrideButtonMapEntries(int map, int gameButton, u32 physical)
{
    int g = -1;
    for (int i = 0; mButtonMapEntries[i].m_physical != -1; i++) {
        ButtonMapEntry* b = &mButtonMapEntries[i];
        if (b->m_game == 0x7FFFFFFF) {
            g++;
            if (g > map)
                return;
        } else if (map == g && (b->m_physical == physical || b->m_game == gameButton)) {
            b->m_game = 0x80000000;
        }
    }
}

struct C44C1F0_Tile; struct C44C1F0_Thing;
class C44C1F0_Target { public: C44C1F0_Thing* Apply(C44C1F0_Tile* a, u32 b); };
struct C44C1F0_Base0 { void* pad[0x64 / 4]; };
struct C44C1F0_BaseA { C44C1F0_Target* m_target; void* pad[0x10 / 4]; C44C1F0_Target* GetTarget() { return m_target; } };
struct C44C1F0_BaseB { void* m_ptr; };
struct C44C1F0_Owner : public C44C1F0_Base0, public C44C1F0_BaseA, public C44C1F0_BaseB {};
class World_Process_6 { public: u8 pad[sizeof(void*) == 8 ? 0x1C : 0x18]; u8 m_enabled; u8 pad19[sizeof(void*) == 8 ? 0x30 - 0x1D : 0x24 - 0x19]; __w64 unsigned int m_24; C44C1F0_Owner* m_owner; __w64 unsigned int m_2c; C44C1F0_Thing* World_CreateTile(C44C1F0_Tile* a, u32 b); };
// FUNCTION: PMR 0x0044C1F0 // PSP: World_Process::World_CreateTile(WGX_TileBase*, char)
C44C1F0_Thing* World_Process_6::World_CreateTile(C44C1F0_Tile* a, u32 b)
{
    C44C1F0_Thing* r = 0;
    if (m_enabled && m_2c) {
        C44C1F0_BaseA* x = m_owner;
        if (x->m_target && m_24) {
            C44C1F0_BaseB* y = m_owner;
            if (y->m_ptr) {
                C44C1F0_BaseA* z = m_owner;
                r = z->GetTarget()->Apply(a, b);
            }
        }
    }
    return r;
}

struct C44D530_Thing;
class ActionManager_Process { public: void Notify(void* data, __w64 unsigned int arg); void Exec(void* action, __w64 unsigned int arg); void GetPlayerTileInfo(C44D530_Thing* t, __w64 unsigned int a, __w64 unsigned int b); };
struct C44F860_Action { u8 m_data[PMR_VIEW_SIZE(0x18, 0x28)]; };
struct C44F860_ActionsA { u8 pad[4]; u8 m_done; u8 pad5[3]; u32 m_count; C44F860_Action* m_actions; };
struct C44F860_ActionsB { u8 m_done; u8 pad1[PMR_VIEW_SIZE(3, 7)]; u32 m_count; C44F860_Action* m_actions; };
struct C44F860_Node
{
    int m_state; int m_next; u8 m_8; u8 pad9[PMR_VIEW_SIZE(0x90 - 9, 0x118 - 9)];
    u32 m_count; C44F860_Node** m_children; u8 pad98[PMR_VIEW_SIZE(4, 0x8)]; u32 m_event; u8 pada0[4];
    C44F860_ActionsA* m_enter; C44F860_ActionsB* m_enter2;
};
struct C44F860_List { u8 pad[PMR_VIEW_SIZE(8, 0x10)]; u32 m_count; C44F860_Node** m_items; };
class Triggers_Process_2
{
public:
    u8 pad[PMR_TRIGGERS_ACTMGR]; ActionManager_Process* m_sink; u8 pad30[PMR_TRIGGERS_OBJECTIVES - PMR_TRIGGERS_ACTMGR - sizeof(void*)]; C44F860_List* m_nodes;
    bool MissionObjective_ActivateRespawnActions(C44F860_Node* n);
    bool MissionObjectives_RestoreState();
};
// FUNCTION: PMR 0x0044F860 // PSP: Triggers_Process::MissionObjective_ActivateRespawnActions(TACScript_MissionObjective*)
bool Triggers_Process_2::MissionObjective_ActivateRespawnActions(C44F860_Node* n)
{
    bool done = false;
    if (n->m_event > 0) {
        m_sink->Notify(&n->m_event, 0);
        done = true;
    }
    for (u32 i = 0; i < n->m_count; i++) {
        if (done)
            break;
        C44F860_Node* c = n->m_children[i];
        done = MissionObjective_ActivateRespawnActions(c);
    }
    return done;
}

class C4481A0 { public: u8 pad[PMR_MOTION_FLAGS + 2]; u8 m_flags; u8 pad17[PMR_MOTION_SCALE - PMR_MOTION_FLAGS - 3]; Vector m_scale; void SetScale(float x, float y, float z); };
// FUNCTION: PMR 0x004481A0
void C4481A0::SetScale(float x, float y, float z)
{
    if (x == y && x == z) {
        m_flags &= ~0x80;
        m_scale.x = x;
    } else {
        m_scale(x, y, z, 1.0f);
        m_flags |= 0x80;
    }
}

// FUNCTION: PMR 0x00446BE0 // PSP: GameSettings_Process::GetDefaultMemoryCardStatus(unsigned int*, char)
u32 GameSettings_Process::GetDefaultMemoryCardStatus(u32* status, char)
{
    m_2c6c = 2;
    m_2c62 = 0;
    u32 h = GetMemoryCardStatus(1, 1);
    m_2c70 = 1;
    m_2c6c = h;
    m_2c68 = h;
    SetCodeVariable(0x1F7, 0, 1, 0, 0, 0);
    *status = m_2c70;
    return m_2c6c;
}

// FUNCTION: PMR 0x0044A9E0 // PSP: World_Process::GetTileOfType(unsigned int, unsigned int, unsigned int)
__w64 unsigned int World_Process_4::GetTileOfType(u32 key, u32 index, u32 unused)
{
    __w64 unsigned int r = 0;
    C44AA50_List* l = m_list;
    if (l) {
        for (u32 i = 0; i < l->m_count; i++) {
            if (l->m_entries[i].m_refs > 0 && l->m_entries[i].m_key == key) {
                if (index < l->m_entries[i].m_value)
                    r = m_list->m_entries[i].m_refs * index + m_list->m_entries[i].m_c;
                break;
            }
        }
    }
    return r;
}

// FUNCTION: PMR 0x0044E280
void CameraStack::LinkFirstReady(u32 t, bool snap)
{
    int n = GetNumCameras();
    for (int i = n - 2; i >= 0; i--) {
        if (m_slots[i + 1]->Ready(t)) {
            m_slots[i + 1]->m_flags = (m_slots[i + 1]->m_flags & ~2) | 4;
            m_slots[i]->m_flags |= 2;
            if (snap) {
                m_slots[i + 1]->m_blend = 0.0f;
                m_slots[i]->m_blend = 1.0f;
            }
            return;
        }
    }
}

struct C44AAA0_Entry { u32 m_key; u32 m_stride; u32 m_count; u8* m_data; };
#if defined(_MSC_VER)
struct C44AAA0_Table { u8 pad[0x10]; u32 m_count; C44AAA0_Entry* m_entries; };
#else
struct C44AAA0_Table { void* pad[0x10 / 4]; u32 m_count; C44AAA0_Entry* m_entries; };
#endif
struct C44AAA0_Cond { u8 pad[PMR_VIEW_SIZE(0x38, 0x50)]; void* m_test; u8 pad3c[PMR_VIEW_SIZE(0x51 - 0x3C, 0x81 - 0x58)]; bool m_result; u8 pad52[PMR_VIEW_SIZE(0x70 - 0x52, 0xA8 - 0x82)]; };
#if defined(_MSC_VER)
typedef u32 C44A870_Pos;
typedef u32 C44A870_Radius;
typedef int C44C560_Radius;
#else
typedef const void* C44A870_Pos;
typedef float C44A870_Radius;
typedef float C44C560_Radius;
#endif
bool BSPN0_CollideWithVector(void* test, C44A870_Pos arg, C44A870_Radius flags);
#if defined(_MSC_VER)
class World_Process_7
{
public:
    u8 pad[0x2C];
    C44AAA0_Table* m_table;
    u8 pad30[0x50 - 0x30];
#else
class World_Process_7
{
public:
    u8 pad[sizeof(void*) == 8 ? 0x40 : 0x2C];
    C44AAA0_Table* m_table;
    u8 pad30[sizeof(void*) == 8 ? 0x78 - 0x48 : 0x50 - 0x30];
#endif
    int m_cond;
    u32 GetTilesOfType(u32 key, u8** first, u32 flags, u32* stride);
    bool IsInRenderedQuadrant(C44A870_Pos arg);
    C44AAA0_Entry* CondEntry() { return &m_table->m_entries[m_cond]; }
};
// FUNCTION: PMR 0x0044AAA0 // PSP: World_Process::GetTilesOfType(unsigned int, void**, unsigned int, unsigned int*)
u32 World_Process_7::GetTilesOfType(u32 key, u8** first, u32, u32* stride)
{
    u32 n = 0;
    C44AAA0_Table* t = m_table;
    if (t) {
        for (u32 i = 0; i < t->m_count; i++) {
            if (t->m_entries[i].m_stride > 0 && t->m_entries[i].m_key == key) {
                n = m_table->m_entries[i].m_count;
                *first = m_table->m_entries[i].m_data;
                if (stride)
                    *stride = m_table->m_entries[i].m_stride;
                break;
            }
        }
    }
    return n;
}

// Set of up to 30 ids: mode 0 adds (if absent), mode 1 removes (swap with last).
class World_Process_8
{
public:
    u8 pad[sizeof(void*) == 8 ? 0x1C : 0x18];
    u8 m_active;
    u8 pad19[sizeof(void*) == 8 ? 0x7C - 0x1D : 0x54 - 0x19];
    int m_ids[30];
    u32 m_count;
    void World_FilterGXTiles(int id, int mode);
};
// FUNCTION: PMR 0x0044A7F0 // PSP: World_Process::World_FilterGXTiles(unsigned int, TILE_MODES)
void World_Process_8::World_FilterGXTiles(int id, int mode)
{
    if (m_active) {
        u32 n = m_count;
        for (u32 i = 0; i < m_count; i++) {
            if (m_ids[i] == id) {
                switch (mode) {
                case 0:
                    return;
                case 1:
                    m_ids[i] = m_ids[n - 1];
                    m_count--;
                    return;
                }
            }
        }
        if (mode != 1 && n < 30) {
            m_ids[n] = id;
            m_count++;
        }
    }
}

// FUNCTION: PMR 0x0044A870 // PSP: World_Process::IsInRenderedQuadrant(const Vector&)
bool World_Process_7::IsInRenderedQuadrant(C44A870_Pos arg)
{
    bool r = true;
    if (m_cond != -1 && CondEntry()->m_count > 1) {
        r = false;
        u32 n = CondEntry()->m_count;
        C44AAA0_Cond* conds = (C44AAA0_Cond*)CondEntry()->m_data;
        for (u32 i = 0; i < n; i++) {
            if (r)
                break;
            if (!conds[i].m_test || BSPN0_CollideWithVector(conds[i].m_test, arg, 0))
                r = conds[i].m_result;
        }
    }
    return r;
}

class CVec3
{
public:
    CVec3() {}
    CVec3(const CVec3& o) { x = o.x; y = o.y; z = o.z; }
    CVec3& operator=(const CVec3& o) { x = o.x; y = o.y; z = o.z; return *this; }
    float x, y, z;
};
struct __declspec(align(16)) CVec3A : public CVec3 { CVec3A(float x_, float y_, float z_) { x = x_; y = y_; z = z_; } };
class __declspec(align(16)) CQuatA { public: void SetEuler(const CVec3A& angles); CQuatA& operator=(const CQuatA& o); float v[4]; };
class C446E40_Obj { public: u8 pad[0x10]; CVec3 m_pos; void SetRotation(const CQuatA& q); };
class C446E40 { public: void Rotate(C446E40_Obj* o, float yaw, float pitch); };
// FUNCTION: PMR 0x00446E40
void C446E40::Rotate(C446E40_Obj* o, float yaw, float pitch)
{
    CVec3A angles(yaw * 0.017453292f, pitch * 0.017453292f, 0.0f);
    CQuatA q;
    q.SetEuler(angles);
    CVec3 pos = o->m_pos;
    o->SetRotation(q);
    o->m_pos = pos;
}

#if defined(_MSC_VER)
struct GameInfo { u8 pad[0x80]; char m_path[0x14C - 0x80]; u32 m_size; };
#else
struct GameInfo { u8 pad[0x80]; char m_path[0x148 - 0x80]; char* m_data; u32 m_size; };
#endif
#if defined(_MSC_VER)
struct C4449F0_Buf { void* m_data; u32 m_kind; u32 m_size; u32 m_c; };
#else
struct C4449F0_Buf { u32 m_data; u32 m_kind; u32 m_size; u32 m_c; };
#endif
extern "C" void FileManager_SetProfileInfo(GameInfo* r);
extern "C" int File_Open(u32 a, const char* path, u32 mode, int* b);
#if defined(_MSC_VER)
extern "C" void* FileManager_GetCRC32(u32 size, u32* out);
#else
extern "C" u32 FileManager_GetCRC32(u32 size, const void* data);
static_assert(sizeof(C4449F0_Buf) == 0x10, "native save block header: 12 bytes before the data");
#endif
extern "C" int File_Write(int f, u32 size, C4449F0_Buf* buf);
extern "C" int File_Read(int f, u32 size, C4449F0_Buf* buf);
extern "C" void C4449F0_Close(int f);
// FUNCTION: PMR 0x004449F0 // PSP: GameSettings_Process::SaveProfileData(unsigned int, GameInfo*, void*)
bool GameSettings_Process::SaveProfileData(u32 a, GameInfo* r, void* data)
{
    C4449F0_Buf* out = (C4449F0_Buf*)data;
    bool ok = false;
    FileManager_SetProfileInfo(r);
    int f = File_Open(a, r->m_path, 5, 0);
    if (f != -2 && f != -1) {
        out->m_kind = 4;
        out->m_size = r->m_size;
        out->m_data = FileManager_GetCRC32(r->m_size - 12, &out->m_c);
        if (File_Write(f, out->m_size, out))
            ok = true;
        C4449F0_Close(f);
    }
    return ok;
}

// FUNCTION: PMR 0x00444950 // PSP: GameSettings_Process::LoadProfileData(unsigned int, GameInfo*, void*)
int GameSettings_Process::LoadProfileData(u32 a, GameInfo* r, void* data)
{
    C4449F0_Buf* buf = (C4449F0_Buf*)data;
    int result = 2;
    FileManager_SetProfileInfo(r);
    int f = File_Open(a, r->m_path, 0, 0);
    if (f == -2)
        return 1;
    if (f != -1) {
        result = 1;
        File_Read(f, r->m_size, buf);
        if (buf->m_kind == 4 && buf->m_size == r->m_size && buf->m_data == FileManager_GetCRC32(r->m_size - 12, &buf->m_c))
            result = 0;
        C4449F0_Close(f);
    }
    return result;
}

struct C43F9E0_ShapeDef { u8 m_type; u8 m_used; u8 pad2[PMR_VIEW_SIZE(0xE, 0x1E)]; float m_box[4]; u8 pad20[0x10]; float m_size; u8 pad34[0xC]; };
#if !defined(_MSC_VER)
static_assert(sizeof(C43F9E0_ShapeDef) == 0x50 && __builtin_offsetof(C43F9E0_ShapeDef, m_box) == 0x20 && __builtin_offsetof(C43F9E0_ShapeDef, m_size) == 0x40, "Script_Slave natively");
#endif
struct C43F9E0_ShapeSet { u32 m_count; C43F9E0_ShapeDef* m_defs; u32 m_8; };
extern "C" bool Timer_Interrupt300();

// FUNCTION: PMR 0x0044A600
float Motion_4::Reset()
{
    u32* count = m_def->m_partCount;
    Quaternion q;
    q = Quaternion_Base::m_identity;
    Vector p;
    p = Vector_Base::m_zero;
    if (m_18) {
        m_flags &= 0x7F;
        *(float*)&m_e0 = 1.0f;
        Play((__w64 unsigned int)&p, (__w64 unsigned int)&q, 0, 0);
    }
    float best = 0.0f;
    for (u32 i = 0; i < *count; i++) {
        float d = m_18->m_parts[i].m_offset.Magnitude();
        if (d > best)
            best = d;
    }
    return best;
}

class C44D530_Frame { public: virtual void V0(); virtual void V1(); virtual const Matrix* GetMatrix(); };
#if defined(_MSC_VER)
struct C44D530_Thing { u8 pad[4]; u16 m_type; u8 pad6[2]; C44D530_Frame* m_frame; u8 padc[0x14]; Vector m_pos; };
#define C44D530_POS(t) ((t)->m_pos)
#else
struct C44D530_Thing { u8 pad[4]; u16 m_type; u8 pad6[2]; C44D530_Frame* m_frame; u8 pad10[0x18]; float m_pos[4]; };
#define C44D530_POS(t) (Vector((t)->m_pos[0], (t)->m_pos[1], (t)->m_pos[2], (t)->m_pos[3]))
#endif
#if defined(_MSC_VER)
struct C44D530_Ref { C44D530_Thing* m_thing; u8 m_kind; u8 pad5[0xB]; Vector m_offset; };
#define C44D530_OFFSET(r) ((r)->m_offset)
#else
struct C44D530_Ref { C44D530_Thing* m_thing; u8 m_kind; u8 pad9[0xB]; float m_offset[4]; };
#define C44D530_OFFSET(r) (Vector((r)->m_offset[0], (r)->m_offset[1], (r)->m_offset[2], (r)->m_offset[3]))
#endif
class C44D530_Positions { public: const Vector* Find(C44D530_Thing* t); };
struct C44D530_Sub { u8 pad[PMR_TRIGGERS_ACTMGR]; ActionManager_Process* m_links; };   // Triggers_Process (m_actionManager)
struct C44D530_Ctx { u8 pad[PMR_VIEW_SIZE(0xD8, 0x118)]; C44D530_Sub* m_d8; u8 paddc[PMR_VIEW_SIZE(0xF8 - 0xDC, 0x38)]; C44D530_Positions* m_positions; };
struct C44D600_Mat { Vector m_10, m_20, m_30, m_pos; };   // the camera matrix by rows (side, up, forward, position)
struct C44D600_Orbit { float m_radius; float m_height; float m_speed; };
struct C44D600_Def { u8 m_0; u8 m_type; u8 pad2[6]; float m_8; C44D600_Orbit* m_orbit; void* m_from; void* m_to; };
float g_cineAngle;
class TypeRegistrationObject { public: unsigned int m_id; int m_hash; };
class TACCamera
{
public:
    u8 pad[0x10];
    C44D600_Mat m_mat;
    float m_fov;
    float m_blend;
    u8 m_flags;
    u8 pad59[0xB];
    void* m_ctx;
    C44D600_Def* m_def;
    void* m_self;
    void Heartbeat();
    static void TriggerCameraActionGetLocation(C44D530_Ctx* ctx, C44D530_Ref* ref, Vector* out, C44D530_Thing* self);
    static void TriggerCameraActionGetLocation(void* ctx, void* ref, Vector* out, void* self);
    static TACCamera* GetInactiveObject();

    static TypeRegistrationObject m_TypeID;
    static TACCamera saPool[4];
};

struct C44D3E0_Rec { u8 pad[0x58]; u32 m_flags; u8 pad5c[PMR_VIEW_SIZE(0x14, 0x24)]; };
// FUNCTION: PMR 0x0044D3E0 // PSP: static TACCamera::GetInactiveObject()
TACCamera* TACCamera::GetInactiveObject()
{
    for (u32 i = 0; i < 4; i++) {
        if ((((C44D3E0_Rec*)saPool)[i].m_flags & 1) == 0) {
            ((C44D3E0_Rec*)saPool)[i].m_flags |= 1;
            return (TACCamera*)&((C44D3E0_Rec*)saPool)[i];
        }
    }
    return 0;
}

// FUNCTION: PMR 0x0044E350 // PSP: CameraStack::ReturnToPlayerFromTAC(bool)
void CameraStack::ReturnToPlayerFromTAC(bool snap)
{
    for (int i = 6; i >= 0; i--) {
        if (m_slots[i + 1]) {
            if (!m_slots[i + 1]->Ready(TACCamera::m_TypeID.m_id + 2))
                return;
            m_slots[i + 1]->m_flags = (m_slots[i + 1]->m_flags & ~2) | 4;
            m_slots[i]->m_flags |= 2;
            if (snap) {
                m_slots[i]->m_blend = 1.0f;
                m_slots[i + 1]->m_blend = 0.0f;
            }
        }
    }
}

// FUNCTION: PMR 0x0044D530 // PSP: static TACCamera::TriggerCameraActionGetLocation(ThingManager_Process*, void*, Vector*, WGX_TileBase*)
void TACCamera::TriggerCameraActionGetLocation(C44D530_Ctx* ctx, C44D530_Ref* ref, Vector* out, C44D530_Thing* self)
{
    Vector offset;
    offset = C44D530_OFFSET(ref);
    Matrix m;
    m = Matrix_Base::m_identity;
    C44D530_Thing* t = ref->m_thing;
    if (ref->m_kind == 100)
        t = self;
    else if (t->m_type == 11 && ctx->m_d8 && ctx->m_d8->m_links)
        ctx->m_d8->m_links->GetPlayerTileInfo(t, 0, 0);
    C44D530_Frame* f;
    if (t && (f = t->m_frame) != 0) {
        m = *f->GetMatrix();
    } else if (ref->m_thing && ref->m_thing->m_type == 0x10) {
        *(Vector*)m.m[3] = C44D530_POS(ref->m_thing);
    } else if (t) {
        const Vector* p = ctx->m_positions->Find(t);
        if (p)
            *(Vector*)m.m[3] = *p;
    }
    out->Transform(offset, m);
}

// FUNCTION: PMR 0x0044D600 // PSP: TACCamera::Heartbeat()
void TACCamera::Heartbeat()
{
    if (m_flags & 2) {
        m_blend += g_fDeltaTimeSec * Camera::s_blendSpeed;
        if (m_blend > 1.0f)
            m_blend = 1.0f;
    } else {
        m_blend -= g_fDeltaTimeSec * Camera::s_blendSpeed;
        if (m_blend < 0.0f)
            m_blend = 0.0f;
    }
    switch (m_def->m_type) {
    case 1: {
        Vector up(0.0f, 1.0f, 0.0f, 1.0f);
        Vector target(0.0f, 0.0f, 0.0f, 1.0f);
        m_fov = m_def->m_8 * 0.017453292f;
        TriggerCameraActionGetLocation(m_ctx, m_def->m_from, &m_mat.m_pos, m_self);
        TriggerCameraActionGetLocation(m_ctx, m_def->m_to, &target, m_self);
        m_mat.m_30.Sub(target, m_mat.m_pos);
        m_mat.m_30.Normalize();
        m_mat.m_10.Cross(up, m_mat.m_30);
        m_mat.m_20.Cross(m_mat.m_30, m_mat.m_10);
        m_mat.m_10.Normalize();
        m_mat.m_20.Normalize();
        break;
    }
    case 2: {
        Vector target(0.0f, 0.0f, 0.0f, 1.0f);
        Vector centre(0.0f, 1.0f, 0.0f, 1.0f);
        Vector up(0.0f, 1.0f, 0.0f, 1.0f);
        m_fov = m_def->m_8;
        TriggerCameraActionGetLocation(m_ctx, m_def->m_from, &centre, m_self);
        TriggerCameraActionGetLocation(m_ctx, m_def->m_to, &target, m_self);
        C44D600_Def* def = m_def;
        g_cineAngle += g_fDeltaTimeSec * def->m_orbit->m_speed;
        if (g_cineAngle > 3.1415925f)
            g_cineAngle -= 6.283185f;
        m_mat.m_pos.x = (float)cos(g_cineAngle) * def->m_orbit->m_radius + centre.x;
        m_mat.m_pos.y = centre.y + def->m_orbit->m_height;
        m_mat.m_pos.z = (float)sin(g_cineAngle) * def->m_orbit->m_radius + centre.z;
        m_mat.m_30.Sub(target, m_mat.m_pos);
        m_mat.m_30.Normalize();
        m_mat.m_10.Cross(up, m_mat.m_30);
        m_mat.m_20.Cross(m_mat.m_30, m_mat.m_10);
        m_mat.m_10.Normalize();
        m_mat.m_20.Normalize();
        break;
    }
    case 3: {
        Vector to(0.0f, 0.0f, 0.0f, 0.0f);
        Vector from(1.0f, 1.0f, 1.0f, 0.0f);
        TriggerCameraActionGetLocation(m_ctx, m_def->m_from, &from, m_self);
        TriggerCameraActionGetLocation(m_ctx, m_def->m_to, &to, m_self);
        Vector pos;
        pos = from;
        Vector up(0.0f, 1.0f, 0.0f, 1.0f);
        Vector d;
        d.Sub(to, pos);
        float len = d.Magnitude();
        float inv = 1.0f / len;
        m_fov = (float)atan2(20.0, (double)len) * m_def->m_8 * 1.7453293f;
        if (m_fov > 2.6179938f)
            m_fov = 2.6179938f;
        m_mat.m_30.x = d.x * inv;
        m_mat.m_30.y = d.y * inv;
        m_mat.m_30.z = d.z * inv;
        m_mat.m_10.Cross(up, m_mat.m_30);
        m_mat.m_20.Cross(m_mat.m_30, m_mat.m_10);
        float s = 1.0f / m_mat.m_10.Magnitude();
        m_mat.m_10.x *= s;
        m_mat.m_10.y *= s;
        m_mat.m_10.z *= s;
        s = 1.0f / m_mat.m_20.Magnitude();
        m_mat.m_20.x *= s;
        m_mat.m_20.y *= s;
        m_mat.m_20.z *= s;
        m_mat.m_pos = pos;
        break;
    }
    }
}

class Motion_10
{
public:
    void ReleaseSlavesByType(u8 mask);
    void InitAllSlavesNow(__w64 unsigned int id, const C43F9E0_ShapeSet* set, u8 mask, __w64 unsigned int flags);
    void AddShapesLargerThan(__w64 unsigned int id, const C43F9E0_ShapeSet* set, u8 mask, float minSize);
    void BlendTriggerEvents(__w64 unsigned int id, const C43F9E0_ShapeSet* set, const Vector* pos);
    void TriggerEvents(__w64 unsigned int id, const C43F9E0_ShapeSet* set, const Vector* pos);
#if defined(_MSC_VER)
    u8 pad[0x10];
    struct Info { u8 pad[0x28]; u32 m_shapeCount; }* m_info;
    u8 pad14[8];
    u8 m_user[0x10];
    ThingManager_Process* m_collisions;
    u32 m_30;
    struct Range { float m_min, m_max; } m_range;
    u8 pad3c[0xF0 - 0x3C];
#else
    u8 pad[PMR_MOTION_SCRIPT];
    struct Info { u8 pad[PMR_SCRIPTMOTION_SLAVES]; u32 m_shapeCount; }* m_info;
    u8 pad14[4];
    u32 m_30;
    u8 pad18[PMR_MOTION_SLAVES - PMR_MOTION_BONES];
    u8 m_user[PMR_MOTION_SCENE - PMR_MOTION_SLAVES];   // the slave list (and the blend)
    ThingManager_Process* m_collisions;
    struct Range { float m_min, m_max; } m_range;
    u8 pad50[PMR_MOTION_PLAYER - PMR_MOTION_TIME2 - 8];
#endif
    Player_Base* m_pPlayer;
};
// FUNCTION: PMR 0x00448110 // PSP: Motion::InitAllSlavesNow(Thing_Base*, Script_Slave_ARRAY*, unsigned char, Script_Skeleton_Node_And_Offset_ARRAY*)
void Motion_10::InitAllSlavesNow(__w64 unsigned int id, const C43F9E0_ShapeSet* set, u8 mask, __w64 unsigned int flags)
{
    ReleaseSlavesByType(mask);
    for (u32 i = 0; i < set->m_count; i++) {
        Quaternion q;
        q = Quaternion_Base::m_identity;
        C43F9E0_ShapeDef* d = &set->m_defs[i];
        if (m_collisions)
            m_collisions->TriggerSlaves((Thing_Base*)id, (Thing_Base*)id, (ThingList*)m_user, (Script_Slave*)d, (Vector*)d->m_box, (Quaternion*)&q, &Vector_Base::m_zero, mask, (Script_Skeleton_Node_And_Offset_ARRAY*)flags);
    }
}

// FUNCTION: PMR 0x00447D60 // PSP: Motion::BlendTriggerEvents(Thing_Base*, Script_Slave_ARRAY*, Vector*)
void Motion_10::BlendTriggerEvents(__w64 unsigned int id, const C43F9E0_ShapeSet* set, const Vector* pos)
{
    Vector p(0.0f, 0.0f, 0.0f, 1.0f);
    if (pos)
        p = *pos;
    Range r = m_range;
    for (u32 i = 0; i < m_info->m_shapeCount; i++) {
        C43F9E0_ShapeDef* d = &set->m_defs[i];
        float size = d->m_size;
        if (r.m_min <= size && r.m_max > size) {
            Quaternion q;
            q = Quaternion_Base::m_identity;
            if (m_collisions)
                m_collisions->TriggerSlaves((Thing_Base*)id, (Thing_Base*)id, (ThingList*)m_user, (Script_Slave*)d, (Vector*)d->m_box, (Quaternion*)&q, (const Vector*)&p, 0xFF, 0);
        }
    }
}

// FUNCTION: PMR 0x00447E50 // PSP: Motion::TriggerEvents(Thing_Base*, Script_Slave_ARRAY*, Vector*)
void Motion_10::TriggerEvents(__w64 unsigned int id, const C43F9E0_ShapeSet* set, const Vector* pos)
{
    Vector p(0.0f, 0.0f, 0.0f, 1.0f);
    if (pos)
        p = *pos;
    Range r = m_range;
    if (m_pPlayer)
        m_collisions->m_pSlaveOwner = m_pPlayer;
    for (u32 i = 0; i < m_info->m_shapeCount; i++) {
        C43F9E0_ShapeDef* d = &set->m_defs[i];
        float size = d->m_size;
        if (r.m_min <= size && r.m_max > size) {
            Quaternion q;
            q = Quaternion_Base::m_identity;
            if (m_collisions)
                m_collisions->TriggerSlaves((Thing_Base*)id, (Thing_Base*)id, (ThingList*)m_user, (Script_Slave*)d, (Vector*)d->m_box, (Quaternion*)&q, (const Vector*)&p, 0xFF, 0);
        }
    }
    if (m_pPlayer)
        m_collisions->m_pSlaveOwner = 0;
}

// FUNCTION: PMR 0x00448AC0
void Motion_10::AddShapesLargerThan(__w64 unsigned int id, const C43F9E0_ShapeSet* set, u8 mask, float minSize)
{
    ReleaseSlavesByType(mask);
    for (u32 i = 0; i < set->m_count; i++) {
        Quaternion q;
        q = Quaternion_Base::m_identity;
        C43F9E0_ShapeDef* d = &set->m_defs[i];
        if (d && minSize < d->m_size)
            m_collisions->TriggerSlaves((Thing_Base*)id, (Thing_Base*)id, (ThingList*)m_user, (Script_Slave*)d, (Vector*)d->m_box, (Quaternion*)&q, &Vector_Base::m_zero, mask, 0);
    }
}

class WGX_TileQuadrant;
// FUNCTION: PMR 0x0044C8A0 sym=?Grow@?$Array@PAVWGX_TileQuadrant@@@@UAEDID@Z
// FUNCTION: PMR 0x0044C940 sym=??_G?$Array@PAVWGX_TileQuadrant@@@@UAEPAXI@Z
// FUNCTION: PMR 0x0044C9B0 sym=??1?$Array@PAVWGX_TileQuadrant@@@@UAE@XZ
template class Array<WGX_TileQuadrant*>;

// FUNCTION: PMR 0x0044E3C0
void C44D4D0::Update()
{
    UpdateFade();
    C44E3C0_Pose pose;
    m_owner->m_skeleton->GetPose(m_owner->m_bone, &pose);
    m_matrix = pose.m_matrix;
    m_angle = pose.m_angle * 0.017453292f;
}

struct C4432D0_Node
{
    u8 pad[0xC];
    u16 m_c;
    u8 pade[0x20 - 0xE];
    Vector m_pos;
    u32 m_linkCount;
    float* m_linkCosts;
    int* m_links;
    u8 pad3c[PMR_NAVPOINT_CHANCE - PMR_NAVPOINT_LINKS_END];
    u8 m_chance;
    u8 pad4d[PMR_NAVPOINT_FLAGS - PMR_NAVPOINT_CHANCE - 1];
    u32 m_flags;
    __w64 unsigned int m_5c;
    C4432D0_Node* m_next;
    float m_cost;
    float m_estimate;
    float m_total;
    u8 pad70[PMR_SIZEOF_NavPoint - PMR_NAVPOINT_COST - 0xC];
};
struct C4432D0_Set
{
    C4432D0_Node* m_nodes;
    u32 m_count;
};
extern "C" u32 RandomNumberGenerator_GetRandomInteger(u32 lo, u32 hi);
class C4432D0
{
public:
    u8 pad[PMR_NAVPROC_HOLDER];
    C4432D0_Set* m_set;
    u8 m_allEnabled;
    u8 pad2d[3];
    C4432D0_Node* m_open;
    C4432D0_Node* m_closed;
    __declspec(noinline) C4432D0_Node* PopBest();
    void RemoveClosed(C4432D0_Node* n);
    C4432D0_Node* GetNode(int i)
    {
        C4432D0_Node* n = 0;
        if (m_set && i >= 0 && i < (int)m_set->m_count)
            n = &m_set->m_nodes[i];
        return n;
    }
    void Expand(C4432D0_Node* goal, C4432D0_Node* n, u8 link);
    bool Search(C4432D0_Node* goal, C4432D0_Node* start);
    void ResetNodes();
};
// FUNCTION: PMR 0x00443120
C4432D0_Node* C4432D0::PopBest()
{
    C4432D0_Node* best = 0;
    C4432D0_Node* bestPrev = 0;
    if (m_open) {
        C4432D0_Node* prev = m_open;
        float bestTotal = prev->m_total;
        best = m_open;
        for (; prev->m_next; prev = prev->m_next) {
            if (prev->m_next->m_total < bestTotal) {
                bestPrev = prev;
                best = bestPrev->m_next;
                bestTotal = bestPrev->m_next->m_total;
            }
        }
        if (!bestPrev)
            m_open = m_open->m_next;
        else
            bestPrev->m_next = best->m_next;
        best->m_flags &= ~2;
    }
    return best;
}

// FUNCTION: PMR 0x004432D0
bool C4432D0::Search(C4432D0_Node* goal, C4432D0_Node* start)
{
    start->m_cost = 0.0f;
    start->m_estimate = goal->m_pos.Distance(start->m_pos);
    start->m_total = start->m_estimate + start->m_cost;
    start->m_next = m_open;
    m_open = start;
    start->m_flags |= 2;
    bool found = false;
    while (!found) {
        C4432D0_Node* n = PopBest();
        if (n == goal) {
            found = true;
        } else {
            if (!n)
                break;
            for (u8 i = 0; i < n->m_linkCount; i++)
                Expand(goal, n, i);
            n->m_next = m_closed;
            m_closed = n;
            n->m_flags |= 4;
        }
    }
    return found;
}

// FUNCTION: PMR 0x004431E0
void C4432D0::Expand(C4432D0_Node* goal, C4432D0_Node* n, u8 link)
{
    C4432D0_Node* m = GetNode(n->m_links[link]);
    if (m == goal || ((u8)m->m_flags & 1)) {
        float cost = n->m_linkCosts[link] + n->m_cost;
        if (!((u8)m->m_flags & 6)) {
            m->m_cost = cost;
            m->m_estimate = goal->m_pos.Distance(m->m_pos);
            m->m_5c = (__w64 unsigned int)n;
            m->m_total = m->m_estimate + cost;
            m->m_next = m_open;
            m_open = m;
            m->m_flags |= 2;
        } else if (m->m_cost > cost) {
            m->m_cost = cost;
            m->m_5c = (__w64 unsigned int)n;
            m->m_total = cost + m->m_estimate;
            if ((u8)m->m_flags & 4) {
                RemoveClosed(m);
                m->m_next = m_open;
                m_open = m;
                m->m_flags |= 2;
            }
        }
    } else if (!((u8)m->m_flags & 4)) {
        m->m_next = m_closed;
        m_closed = m;
        m->m_flags |= 4;
    }
}

extern "C" int __cdecl atoi(const char* s);
extern "C" int __cdecl _stricmp(const char* a, const char* b);
class C446C40
{
public:
    const char* Lookup(const char* section, const char* key, const char* def);
    __declspec(noinline) bool GetBool(const char* section, const char* key, bool def);
    int GetInt(const char* section, const char* key, int def)
    {
        const char* v = Lookup(section, key, 0);
        if (v)
            return atoi(v);
        return def;
    }
    u8 GetU8(const char* section, const char* key, u8 def)
    {
        const char* v = Lookup(section, key, 0);
        if (v)
            return (u8)atoi(v);
        return def;
    }
};
// FUNCTION: PMR 0x00446C40
bool C446C40::GetBool(const char* section, const char* key, bool def)
{
    const char* v = Lookup(section, key, 0);
    if (v) {
        if (_stricmp(v, "Yes") == 0 || _stricmp(v, "True") == 0 || _stricmp(v, "1") == 0)
            return true;
        if (_stricmp(v, "No") == 0 || _stricmp(v, "False") == 0 || _stricmp(v, "0") == 0)
            return false;
    }
    return def;
}

struct C443940_Hit { u32 m_0; __w64 int m_node; const void* m_8; };
#if !defined(_MSC_VER) || defined(__clang__)
static_assert(sizeof(C443940_Hit) == 3 * sizeof(void*), "C443940_Hit: DOMEntryData");
#endif
class C443940_Query { public: virtual void a0(); PMR_VDTOR_2ND virtual void a1(); virtual void a2(); virtual void a3(); virtual void a4(); virtual void a5(); virtual void a6(); virtual void a7(); virtual void a8(); virtual void a9(); virtual void a10(); virtual void a11(); virtual void a12(); virtual void a13(); virtual void a14();
    virtual u32 Find(Sphere* s, u32 mask, C443940_Hit* out, u32 max); };
struct C443940_Kinds { u32 m_count; u32* m_kinds; };
struct C443940_Node
{
    u8 pad[6];
    u16 m_kind;
    u8 pad8[4];
    u16 m_c;
    u8 pade[0x20 - 0xE];
    Vector m_pos;
    u32 m_outCount;
    void* pad34;
    int* m_out;
    u32 m_inCount;
    int* m_in;
    u8 pad44[4];
    u16 m_flags;
    u8 pad4a[0x58 - 0x4A];
    u32 m_58;
    u32 m_5c;
    void* m_60;
    u8 pad64[0x70 - 0x64];
    float m_dist;
    int m_key;
    u16 m_depth;
    u8 pad7a[PMR_VIEW_SIZE(0x80 - 0x7A, 0xA)];
};
struct C443940_Nodes { C443940_Node* m_nodes; int m_count; };
#if defined(_MSC_VER)
typedef u32 C443940_Info;
#else
typedef void* C443940_Info;
#endif
namespace CollisionLib { class CollisionManager { public: bool RayCollides(const Vector* from, const Vector* to, C443940_Info a, u32 b, u32 filter); }; }
class C443940_Filter { public: virtual void a0(); virtual void a1(); virtual void a2(); virtual u32 Get(); };
struct C443940_World { u8 pad[PMR_VIEW_SIZE(0x1C, 0x20)]; C443940_Filter m_filter; u8 pad20[PMR_COLLISIONS_MANAGER - PMR_VIEW_SIZE(0x20, 0x28)]; CollisionLib::CollisionManager m_sight; };   // Collisions_Process
class NavPoints_Process_6
{
public:
    u8 pad[PMR_NAVPROC_1C];
    C443940_World* m_world;
    C443940_Query* m_query;
    void* pad24;
    C443940_Nodes* m_nodes;
    u8 pad2c[PMR_NAVPROC_40 - PMR_NAVPROC_HOLDER - sizeof(void*)];
    u8 m_measure;
    u8 pad41[PMR_NAVPROC_VISITED - PMR_NAVPROC_40 - 1];
    CollisionLib::CollisionManager* Sight() { return &m_world->m_sight; }
    int m_visited[64];
    u16 m_maxDepth;
    u8 pad14a[2];
    u32 m_queryMask;
    __forceinline void Consider(Vector* pos, C443940_Node* n, bool los, const C443940_Kinds* kinds, float* best, int* result, float& d)
    {
        if (!n->m_c || (!n->m_outCount && !n->m_inCount))
            return;
        if (kinds && kinds->m_count > 0) {
            bool ok = false;
            for (u32 k = 0; k < kinds->m_count; k++) {
                if (ok)
                    break;
                ok = (u16)kinds->m_kinds[k] == n->m_kind;
            }
            if (!ok)
                return;
        }
        d = pos->DistanceSquared(n->m_pos);
        if (*best > d) {
            if (los) {
                Vector to;
                to = n->m_pos;
                if (!Sight()->RayCollides(pos, &to, 0, 4, PMR_COLLPART_SLOT3(m_world->m_filter, Get))) {
                    *best = d;
                    *result = n->m_key;
                }
            } else {
                *best = d;
                *result = n->m_key;
            }
        }
    }
    __forceinline C443940_Node* BestPrev(C443940_Node* n)
    {
        C443940_Node* best = 0;
        for (u32 k = 0; k < n->m_inCount; k++) {
            int idx = n->m_in[k];
            if (idx != -0x8000) {
                C443940_Node* o = GetNode(idx);
                if (!best || o->m_dist > best->m_dist)
                    best = o;
            }
        }
        return best;
    }
    u32 Count() { return m_nodes ? m_nodes->m_count : 0; }
    C443940_Node* GetNode(int i)
    {
        C443940_Node* n = 0;
        if (m_nodes && i >= 0 && i < m_nodes->m_count)
            n = &m_nodes->m_nodes[i];
        return n;
    }
    __declspec(noinline) int IsNavLinkNearer(const Vector* pos, C443940_Node* n, float* dist, u8 depth, bool e);
    __declspec(noinline) int FindIndexOfNearestNavLink(const Vector* pos, C443940_Node* n, float* dist, u8 depth, bool e);
    void Relax(C443940_Node* n, u16 depth);
    int FindIndexOfNearestNavPoint(Vector* pos, int node, bool los, float maxDist, const C443940_Kinds* kinds);
    bool DetermineTrackPosition(Vector* pos, int* node, float* dist, u8* onNode);
};
// FUNCTION: PMR 0x00443370
void NavPoints_Process_6::Relax(C443940_Node* n, u16 depth)
{
    if (n->m_flags & 8)
        return;
    if (n->m_flags & 0x80) {
        depth++;
        if (depth > m_maxDepth)
            m_maxDepth = depth;
    }
    if (n->m_depth == 0xFFFF)
        n->m_depth = depth;
    C443940_Node* best = 0;
    for (u32 i = 0; i < n->m_inCount; i++) {
        int idx = n->m_in[i];
        if (idx != -0x8000) {
            C443940_Node* p = GetNode(idx);
            if (!best || p->m_dist > best->m_dist)
                best = p;
        }
    }
    if (best) {
        float d = best->m_pos.Distance(n->m_pos) + best->m_dist;
        if (d > n->m_dist) {
            n->m_dist = d;
            for (u32 i = 0; i < n->m_outCount; i++) {
                int idx = n->m_out[i];
                if (idx != -0x8000)
                    Relax(GetNode(idx), depth);
            }
        }
    }
}
// FUNCTION: PMR 0x00443830 // PSP: NavPoints_Process::IsNavLinkNearer(Vector*, NavPoint*, float*, unsigned char, char)
int NavPoints_Process_6::IsNavLinkNearer(const Vector* pos, C443940_Node* n, float* dist, u8 depth, bool e)
{
    int r = -1;
    if (n->m_c) {
        int key = n->m_key;
        u32 i;
        for (i = 0; i < 0x40; i++) {
            if (m_visited[i] == key)
                return -1;
            if (m_visited[i] == -0x8000)
                break;
        }
        m_visited[i] = key;
        m_visited[i + 1] = -0x8000;
        float d = pos->DistanceSquared(n->m_pos);
        if (*dist > d) {
            if (e) {
                Vector to;
                to = n->m_pos;
                if (!Sight()->RayCollides(pos, &to, 0, 4, PMR_COLLPART_SLOT3(m_world->m_filter, Get))) {
                    *dist = d;
                    r = n->m_key;
                }
            } else {
                *dist = d;
                r = n->m_key;
            }
        }
        if (depth < 3) {
            int v = FindIndexOfNearestNavLink(pos, n, dist, depth + 1, e);
            if (v != -1)
                r = v;
        }
    }
    return r;
}

// FUNCTION: PMR 0x00443940 // PSP: NavPoints_Process::FindIndexOfNearestNavLink(Vector*, NavPoint*, float*, unsigned char, char)
int NavPoints_Process_6::FindIndexOfNearestNavLink(const Vector* a, C443940_Node* n, float* c, u8 d, bool e)
{
    int r = -1;
    for (u32 i = 0; i < n->m_outCount; i++) {
        int idx = n->m_out[i];
        if (idx != -0x8000) {
            int v = IsNavLinkNearer(a, GetNode(idx), c, d, e);
            if (v != -1)
                r = v;
        }
    }
    for (u32 i = 0; i < n->m_inCount; i++) {
        int idx = n->m_in[i];
        if (idx != -0x8000) {
            int v = IsNavLinkNearer(a, GetNode(idx), c, d, e);
            if (v != -1)
                r = v;
        }
    }
    return r;
}

// FUNCTION: PMR 0x00443A20 // PSP: NavPoints_Process::FindIndexOfNearestNavPoint(Vector*, int, char, float, Script_TileGroupNum_ARRAY*)
int NavPoints_Process_6::FindIndexOfNearestNavPoint(Vector* pos, int node, bool los, float maxDist, const C443940_Kinds* kinds)
{
    int result = -1;
    float best = 250000.0f;
    float d;
    if (node != -1) {
        C443940_Node* n = GetNode(node);
        best = pos->DistanceSquared(n->m_pos);
        if (los && m_world) {
            pos->y += 2.0f;
            n->m_pos.y += 2.0f;
            bool blocked = Sight()->RayCollides(pos, &n->m_pos, 0, 4, PMR_COLLPART_SLOT3(m_world->m_filter, Get));
            pos->y -= 2.0f;
            n->m_pos.y -= 2.0f;
            if (blocked)
                best = maxDist;
        }
    }
    if (!(best < 250000.0f && best < maxDist)) {
        best = maxDist;
        Vector q;
        q = *pos;
        C443940_Hit hits[0x40];
        q.w = 50.0f;
        u32 count = m_query->Find((Sphere*)&q, m_queryMask, hits, 0x40);
        C443940_Hit* h = hits;
        for (u32 i = count; i > 0; i--, h++)
            Consider(pos, GetNode(h->m_node), los, kinds, &best, &result, d);
        if (best == maxDist) {
            for (u32 i = 0; i < Count(); i++)
                Consider(pos, GetNode(i), los, kinds, &best, &result, d);
        }
    } else {
        m_visited[0] = node;
        m_visited[1] = -0x8000;
        result = FindIndexOfNearestNavLink(pos, GetNode(node), &best, 1, los);
        if (result == -1)
            result = node;
    }
    return result;
}

// FUNCTION: PMR 0x00443E40 // PSP: NavPoints_Process::DetermineTrackPosition(Vector*, int*, float*, char*)
bool NavPoints_Process_6::DetermineTrackPosition(Vector* pos, int* node, float* dist, u8* onNode)
{
    bool r = false;
    u32 i;
    if (m_measure) {
        int idx = FindIndexOfNearestNavPoint(pos, *node, true, 122500.0f, 0);
        if (idx >= 0) {
        C443940_Node* n = &m_nodes->m_nodes[idx];
        C443940_Node* hit = 0;
        *node = idx;
        Vector d;
        d.x = pos->x - n->m_pos.x;
        d.y = pos->y - n->m_pos.y;
        d.z = pos->z - n->m_pos.z;
        *onNode = 0;
        Vector e;
        for (i = 0; i < n->m_outCount && !hit; i++) {
            int k = n->m_out[i];
            if (k != -0x8000) {
                C443940_Node* m = GetNode(k);
                e.x = m->m_pos.x - n->m_pos.x;
                e.y = m->m_pos.y - n->m_pos.y;
                e.z = m->m_pos.z - n->m_pos.z;
                if (DotProduct(d, e) >= 0.0f)
                    hit = m;
            }
        }
        if (!hit) {
            *onNode = 1;
            hit = n;
            n = 0;
            for (i = 0; i < hit->m_inCount; i++) {
                int k = hit->m_in[i];
                if (k != -0x8000) {
                    C443940_Node* p = GetNode(k);
                    if (!n || p->m_dist > n->m_dist)
                        n = p;
                }
            }
            d.x = pos->x - n->m_pos.x;
            d.y = pos->y - n->m_pos.y;
            d.z = pos->z - n->m_pos.z;
            e.x = hit->m_pos.x - n->m_pos.x;
            e.y = hit->m_pos.y - n->m_pos.y;
            e.z = hit->m_pos.z - n->m_pos.z;
        }
        float len = e.Magnitude();
        if (len == 0.0f)
            len = 1e-7f;
        Vector c;
        c.Cross(e, d);
        float s = c.Magnitude() / len;
        float l = d.Magnitude();
        s = l * l - s * s;
        if (s < 0.0f)
            s = 0.0f;
        s = (float)sqrt(s);
        if (s > len)
            s = len;
        if (DotProduct(d, e) >= 0.0f) {
            *dist = s + n->m_dist;
            r = true;
        } else {
        float t = n->m_dist - s;
        *dist = t;
        if (t < 0.0f) {
            C443940_Node* best = 0;
            for (i = 0; i < n->m_inCount; i++) {
                int k = n->m_in[i];
                if (k != -0x8000) {
                    C443940_Node* p = GetNode(k);
                    if (!best || p->m_dist > best->m_dist)
                        best = p;
                }
            }
            float g = n->m_pos.Distance(best->m_pos);
            *dist = g;
            *dist = best->m_dist - s + g;
        }
        r = true;
        }
        }
    } else {
        int idx = FindIndexOfNearestNavPoint(pos, *node, true, 122500.0f, 0);
        if (idx >= 0) {
            *node = idx;
            *dist = 0.0f;
            *onNode = 1;
            r = true;
        }
    }
    return r;
}

struct C44FB00_State
{
    u8 pad[4];
    int m_mode;
    u8 pad8[2];
    u8 m_linkCount;
    u8 padb;
    C44FB00_State* m_links[32];
    u8 pad8c[PMR_VIEW_SIZE(4, 8)];
    u32 m_subCount;
    C44FB00_State** m_subs;
};
// FUNCTION: PMR 0x0044FB00 // PSP: static Triggers_Process::MissionObjectives_SetMoSavedState(TACScript_MissionObjective*, unsigned int)
void Triggers_Process::MissionObjectives_SetMoSavedState(C44FB00_State* s, int mode)
{
    s->m_mode = mode;
    switch (mode) {
    case 2:
        for (u32 i = 0; i < s->m_subCount; i++)
            MissionObjectives_SetMoSavedState(s->m_subs[i], 2);
        break;
    case 1:
        for (u32 i = 0; i < s->m_subCount; i++)
            MissionObjectives_SetMoSavedState(s->m_subs[i], 2);
        for (u32 i = 0; i < s->m_linkCount; i++)
            MissionObjectives_SetMoSavedState(s->m_links[i], 0);
        break;
    case 0:
        for (u32 i = 0; i < s->m_linkCount; i++)
            MissionObjectives_SetMoSavedState(s->m_links[i], 0);
        break;
    }
}

struct C449010_Range { u8 pad[8]; float m_min; float m_max; };
#if defined(_MSC_VER)
struct C449010_Track { u8 pad[0xC]; C449010_Range* m_range; u8 pad10[0x24 - 0x10]; float m_length; };
#else   // Script_Motion: the animation, the blend scale
struct C449010_Track { u8 pad[PMR_SCRIPTMOTION_ANIM]; C449010_Range* m_range; u8 pad10[PMR_SCRIPTMOTION_BLENDSCALE - PMR_SCRIPTMOTION_ANIM - sizeof(void*)]; float m_length; };
#endif
struct C4482F0_SegVert { Vector_Base pos; Quaternion rot; };
struct C4482F0_Seg { float m_fade; u8 m_flags; u8 pad5[3]; float m_offset; u8 padc[4]; C4482F0_SegVert m_verts[64]; };
class C4482F0
{
public:
    u8 pad[PMR_MOTIONS_BLENDS];
    C4482F0_Seg m_segs[16];
    __forceinline C4482F0_Seg* Alloc()
    {
        for (u32 i = 0; i < 16; i++) {
            C4482F0_Seg* s = &m_segs[i];
            if (!(s->m_flags & 1)) {
                memset(s, 0, sizeof(C4482F0_Seg));
                s->m_flags |= 1;
                s->m_offset = 0;
                return s;
            }
        }

        return 0;
    }
    C4482F0_Seg* Create(const Gfx::AnimationData* anim, float t, C449010_Range* r, float length, const Gfx::AnimModelMaster* src);
    void Refresh(C4482F0_Seg* seg, C449010_Range* r, float length, const Gfx::AnimModelMaster* src);
};
struct C449010_Scene { u8 pad[PMR_THINGMANAGER_MOTIONS]; C4482F0* m_builder; };
struct C449010_Anchor { u8 pad[0x30]; Vector m_pos; };
class Motion_11
{
public:
#if defined(_MSC_VER)
    u8 pad[0x10];
    MotionAnim* m_10;
    u8 pad14[4];
    C449010_Anchor** m_18;
    u8 pad1c[0x28 - 0x1C];
    C4482F0_Seg* m_seg;
    C449010_Scene* m_scene;
    float m_30;
#else
    u8 pad[PMR_MOTION_SCRIPT];
    MotionAnim* m_10;
    u8 pad14[4];
    float m_30;                 // animation time
    C449010_Anchor** m_18;
    u8 pad20[PMR_MOTION_BLEND - PMR_MOTION_SLAVES];
    C4482F0_Seg* m_seg;
    C449010_Scene* m_scene;
#endif
    void BlendAnimationInit(C449010_Track* t, float pos);
    C4482F0* Builder() { return m_scene->m_builder; }
};
// FUNCTION: PMR 0x00449010 // PSP: Motion::BlendAnimationInit(Script_Motion*, float)
void Motion_11::BlendAnimationInit(C449010_Track* t, float pos)
{
    if (Singleton<Gfx::GFX_Base>::pSingleton->FindMinCameraDistSquared((*m_18)->m_pos) < 250000.0f) {
        if (m_seg) {
            m_scene->m_builder->Refresh(m_seg, t->m_range, t->m_length * 0.15f, m_10->m_master);
            m_seg->m_offset = 0;
            m_seg->m_fade = 0.15f;
            return;
        }
        C449010_Range* r = t->m_range;
        float length = t->m_length * 0.15f;
        MotionAnim* ctx = m_10;
        Gfx::AnimationData* a = ctx->m_anim;
        if (pos + length > r->m_max)
            pos -= r->m_max - r->m_min;
        m_seg = Builder()->Create(a, m_30, r, length + pos, ctx->m_master);
        if (m_seg) {
            m_seg->m_offset = pos;
            m_seg->m_fade = 0.15f;
        }
    }
}

struct C44DBC0_Track { u8 pad[0x40]; u8 m_follow; u8 pad41[3]; Gfx::AnimationData* m_path; Gfx::AnimationData* m_camPath; };
struct C44DBC0_Xform { u8 pad[0x30]; Vector t; };
class C44DBC0_Obj { public: virtual void V0(); virtual void V1(); virtual C44DBC0_Xform* GetXform(); };
struct C44DBC0_Owner { u8 pad[PMR_PLAYER_THING]; C44DBC0_Obj* m_obj; };
#if !defined(_MSC_VER) || defined(__clang__)
static_assert(__builtin_offsetof(C44DBC0_Owner, m_obj) == PMR_PLAYER_THING, "C44DBC0_Owner: Player_Base");
#endif
class RailCamera
{
public:
    u8 pad[0x10];
    Matrix m_mat;
    float m_fov;
    float m_blend;
    u8 m_flags;
    u8 pad59[7];
    C44DBC0_Owner* m_owner;
#if defined(_MSC_VER) || __SIZEOF_POINTER__ == 4
    u8 pad64[0xC];
#endif
    C44DBC0_Track* m_track;
    float m_camVertex;
    u32 m_segment;
    __declspec(noinline) void Advance(const Vector* pos);
    void Snap(const Vector* pos);
    void Heartbeat();
    __declspec(noinline) void GetPlane(u32 idx, Plane* out);
    static RailCamera* GetInactiveObject();

    static RailCamera saPool[4];
};

struct C44D450_Rec { u8 pad[0x58]; u32 m_flags; u8 pad5c[0x24]; };
// FUNCTION: PMR 0x0044D450 // PSP: static RailCamera::GetInactiveObject()
RailCamera* RailCamera::GetInactiveObject()
{
    C44D450_Rec* pool = (C44D450_Rec*)saPool;
    for (u32 i = 0; i < 4; i++) {
        if ((pool[i].m_flags & 1) == 0) {
            pool[i].m_flags |= 1;
            return (RailCamera*)&pool[i];
        }
    }
    return 0;
}

// FUNCTION: PMR 0x0044DCC0
void RailCamera::GetPlane(u32 idx, Plane* out)
{
    Gfx::AnimNode v[3];
    if (idx == 0) {
        Singleton<Gfx::GFX_Base>::pSingleton->AnimExtractKeyFrame(m_track->m_path, m_track->m_path->m_times[0], &v[0], 1);
        Singleton<Gfx::GFX_Base>::pSingleton->AnimExtractKeyFrame(m_track->m_path, m_track->m_path->m_times[1], &v[1], 1);
        Vector d(v[1].pos.x - v[0].pos.x, v[1].pos.y - v[0].pos.y, v[1].pos.z - v[0].pos.z, 1.0f);
        d.Normalize();
        Vector p(v[0].pos.x, v[0].pos.y, v[0].pos.z, 1.0f);
        Plane plane;
        plane(d, p);
        *out = plane;
    } else if (idx == m_track->m_path->m_frameCount - 1) {
        Singleton<Gfx::GFX_Base>::pSingleton->AnimExtractKeyFrame(m_track->m_path, m_track->m_path->m_times[idx - 1], &v[0], 1);
        Singleton<Gfx::GFX_Base>::pSingleton->AnimExtractKeyFrame(m_track->m_path, m_track->m_path->m_times[idx], &v[1], 1);
        Vector d(v[1].pos.x - v[0].pos.x, v[1].pos.y - v[0].pos.y, v[1].pos.z - v[0].pos.z, 1.0f);
        d.Normalize();
        Vector p(v[1].pos.x, v[1].pos.y, v[1].pos.z, 1.0f);
        Plane plane;
        plane(d, p);
        *out = plane;
    } else {
        Singleton<Gfx::GFX_Base>::pSingleton->AnimExtractKeyFrame(m_track->m_path, m_track->m_path->m_times[idx - 1], &v[0], 1);
        Singleton<Gfx::GFX_Base>::pSingleton->AnimExtractKeyFrame(m_track->m_path, m_track->m_path->m_times[idx], &v[1], 1);
        Singleton<Gfx::GFX_Base>::pSingleton->AnimExtractKeyFrame(m_track->m_path, m_track->m_path->m_times[idx + 1], &v[2], 1);
        Vector in(v[1].pos.x - v[0].pos.x, v[1].pos.y - v[0].pos.y, v[1].pos.z - v[0].pos.z, 1.0f);
        Vector next(v[2].pos.x - v[1].pos.x, v[2].pos.y - v[1].pos.y, v[2].pos.z - v[1].pos.z, 1.0f);
        in.Normalize();
        next.Normalize();
        Vector n;
        n.x = in.x + next.x;
        n.y = in.y + next.y;
        n.z = in.z + next.z;
        n.Normalize();
        Vector p(v[1].pos.x, v[1].pos.y, v[1].pos.z, 1.0f);
        Plane plane;
        plane(n, p);
        *out = plane;
    }
}
// FUNCTION: PMR 0x0044DBC0
void RailCamera::Snap(const Vector* pos)
{
    float best = 99999.992f;
    Gfx::AnimNode v;
    v = *Motions_Process::s_singleNodeMaster.m_nodes;
    m_segment = m_track->m_path->m_frameCount;
    for (u32 i = 0; i < m_track->m_path->m_frameCount - 1; i++) {
        Gfx::AnimationData* path = m_track->m_path;
        Singleton<Gfx::GFX_Base>::pSingleton->AnimExtractKeyFrame(path, path->m_times[i], &v, 1);
        Vector p(v.pos.x, v.pos.y, v.pos.z, 1.0f);
        float d = p.DistanceSquared(*pos);
        if (d < best) {
            best = d;
            m_segment = i;
        }
    }
    Advance(pos);
}

class OrbitCamera
{
public:
    u8 pad[0x10];
    Matrix m_mat;
    float m_fov;
    float m_blend;
    u8 m_flags;
    u8 pad59[7];
    C44DBC0_Owner* m_owner;
    u8 pad64[PMR_VIEW_SIZE(0xC, 8)];
    Vector m_target;
    float m_angle;
    void Heartbeat();
};
// FUNCTION: PMR 0x0044DA00 // PSP: OrbitCamera::Heartbeat()
void OrbitCamera::Heartbeat()
{
    if (m_flags & 2) {
        m_blend += g_fDeltaTimeSec * Camera::s_blendSpeed;
        if (m_blend > 1.0f)
            m_blend = 1.0f;
    } else {
        m_blend -= g_fDeltaTimeSec * Camera::s_blendSpeed;
        if (m_blend < 0.0f)
            m_blend = 0.0f;
    }
    C44DBC0_Obj* o = m_owner->m_obj;
    Vector up(0.0f, 1.0f, 0.0f, 1.0f);
    if (o)
        m_target = o->GetXform()->t;
    m_angle += g_fDeltaTimeSec;
    m_mat.m[3][0] = (float)cos(m_angle) * 25.0f + m_target.x;
    m_mat.m[3][1] = m_target.y + 16.0f;
    m_mat.m[3][2] = (float)sin(m_angle) * 25.0f + m_target.z;
    Vector look;
    look.x = m_target.x;
    look.y = m_target.y + 6.0f;
    look.z = m_target.z;
    ((Vector*)m_mat.m[2])->Sub(look, *(Vector*)m_mat.m[3]);
    ((Vector*)m_mat.m[2])->Normalize();
    ((Vector*)m_mat.m[0])->Cross(up, *(Vector*)m_mat.m[2]);
    ((Vector*)m_mat.m[1])->Cross(*(Vector*)m_mat.m[2], *(Vector*)m_mat.m[0]);
    ((Vector*)m_mat.m[0])->Normalize();
    ((Vector*)m_mat.m[1])->Normalize();
    m_fov = 1.2217305f;
}

// FUNCTION: PMR 0x0044EAE0 // PSP: RailCamera::Heartbeat()
void RailCamera::Heartbeat()
{
    if (m_flags & 2) {
        m_blend += Camera::s_blendSpeed * g_fDeltaTimeSec;
        if (m_blend > 1.0f)
            m_blend = 1.0f;
    } else {
        m_blend -= Camera::s_blendSpeed * g_fDeltaTimeSec;
        if (m_blend < 0.0f)
            m_blend = 0.0f;
    }
    C44DBC0_Obj* o = m_owner->m_obj;
    Vector pos;
    pos = o->GetXform()->t;
    pos.y += 9.0f;
    Advance(&o->GetXform()->t);
    Gfx::AnimNode v;
    v = *Motions_Process::s_singleNodeMaster.m_nodes;
    Singleton<Gfx::GFX_Base>::pSingleton->AnimExtractKeyFrame(m_track->m_camPath, m_camVertex, &v, 1);
    m_fov = 1.3962634f;
    if (!m_track->m_follow) {
        m_mat.FromQuaternion_(v.rot, 1.0f);
        ((Vector*)m_mat.m[2])->Negate();
        ((Vector*)m_mat.m[0])->Negate();
        m_mat.m[3][0] = v.pos.x;
        m_mat.m[3][1] = v.pos.y;
        m_mat.m[3][2] = v.pos.z;
    } else {
        m_mat.m[3][0] = v.pos.x;
        m_mat.m[3][1] = v.pos.y;
        m_mat.m[3][2] = v.pos.z;
        ((Vector*)m_mat.m[2])->Sub(pos, *(Vector*)m_mat.m[3]);
        ((Vector*)m_mat.m[2])->Normalize();
        Vector up(0.0f, 1.0f, 0.0f, 1.0f);
        ((Vector*)m_mat.m[0])->Cross(up, *(Vector*)m_mat.m[2]);
        ((Vector*)m_mat.m[1])->Cross(*(Vector*)m_mat.m[2], *(Vector*)m_mat.m[0]);
        ((Vector*)m_mat.m[0])->Normalize();
        ((Vector*)m_mat.m[1])->Normalize();
    }
}

class C44E450_Cam
{
public:
    virtual void V0(); virtual void V1(); virtual void V2(); virtual void V3();
    virtual void Reset();
    virtual void V5();
    virtual void SetOwner(void* owner);
    Matrix m_mat;
    float m_fov;
    u8 pad54[4];
    u32 m_flags;
    u8 pad5c[PMR_VIEW_SIZE(0x14, 0xC)];
    C44DBC0_Track* m_track;
    u8 pad74[PMR_VIEW_SIZE(0xC, 0x10)];
    void Snap(const Vector* pos);
};
class BlendHelperCamera { public: static BlendHelperCamera saPool[4]; };
inline C44E450_Cam* C44E450_AllocFixed()
{
    for (u32 i = 0; i < 4; i++) {
        if ((((C44E450_Cam*)BlendHelperCamera::saPool)[i].m_flags & 1) == 0) {
            ((C44E450_Cam*)BlendHelperCamera::saPool)[i].m_flags |= 1;
            return &((C44E450_Cam*)BlendHelperCamera::saPool)[i];
        }
    }
    return 0;
}
inline C44E450_Cam* C44E450_AllocPath()
{
    for (u32 i = 0; i < 4; i++) {
        if ((((C44E450_Cam*)RailCamera::saPool)[i].m_flags & 1) == 0) {
            ((C44E450_Cam*)RailCamera::saPool)[i].m_flags |= 1;
            return &((C44E450_Cam*)RailCamera::saPool)[i];
        }
    }
    return 0;
}
class CameraStack_2 { public: u8 pad[sizeof(void*) == 8 ? 0xC0 : 0xA0];  Matrix m_mat; float m_fov; void PushAndReplace(C44E450_Cam* c, bool snap); };
class C44E450_Views { public: CameraStack_2* Find(void* owner); };
struct C44E450_Scene { u8 pad[PMR_VIEW_SIZE(0xC4, 0xF0)]; C44E450_Views* m_views; };
struct C44E450_World { u8 pad[PMR_THING_MANAGER]; C44E450_Scene* m_scene; };
struct C44E450_Owner { u8 pad[PMR_PLAYER_THING]; C44E450_World* m_world; };
#if !defined(_MSC_VER) || defined(__clang__)
static_assert(__builtin_offsetof(C44E450_World, m_scene) == PMR_THING_MANAGER && __builtin_offsetof(C44E450_Owner, m_world) == PMR_PLAYER_THING, "C44E450 views: Thing_Base / Player_Base");
#endif

// FUNCTION: PMR 0x0044E450
void RailCamera::Advance(const Vector* pos)
{
    bool done = false;
    u32 tries = 0;
    Plane a, b;
    GetPlane(m_segment, &a);
    GetPlane(m_segment + 1, &b);
    for (;;) {
        float da = pos->Distance(a);
        float db = pos->Distance(b);
        if (da >= 0.0f && db < 0.0f) {
            float* v = &m_track->m_path->m_times[m_segment];
            m_camVertex = (v[1] - v[0]) * (da / (da - db)) + v[0];
            done = true;
        } else if (da < 0.0f && db < 0.0f) {
            if (m_segment == 0) {
                m_camVertex = m_track->m_path->m_times[0];
                done = true;
            } else {
                m_segment--;
                b = a;
                GetPlane(m_segment, &a);
            }
        } else if (da >= 0.0f && db >= 0.0f) {
            Gfx::AnimationData* path = m_track->m_path;
            if (m_segment >= path->m_frameCount - 2) {
                m_camVertex = path->m_times[m_segment + 1];
                done = true;
            } else {
                m_segment++;
                a = b;
                GetPlane(m_segment + 1, &b);
            }
        } else
            done = true;
        if (++tries > 2)
            break;
        if (done)
            return;
    }
    C44E450_Views* views = ((C44E450_Owner*)m_owner)->m_world->m_scene->m_views;
    CameraStack_2* mix = views->Find(m_owner);
    Matrix m;
    m = mix->m_mat;
    C44E450_Cam* c = C44E450_AllocFixed();
    c->Reset();
    c->SetOwner(m_owner);
    c->m_mat = m;
    c->m_fov = mix->m_fov;
    mix->PushAndReplace(c, true);
    c = C44E450_AllocPath();
    c->Reset();
    c->m_track = m_track;
    c->Snap(pos);
    c->SetOwner(m_owner);
    mix->PushAndReplace(c, false);
}

class C44E760_Cam
{
public:
    virtual void V0(); virtual void V1(); virtual void V2();
    virtual void Update();
    virtual void V4();
    virtual void Release();
    Matrix m_mat;
    float m_fov;
    float m_time;
    u32 m_flags;
};
class __declspec(align(16)) CameraStack_3
{
public:
    C44E760_Cam* m_cams[8];
    Quaternion m_prev[8];
    Matrix m_mat;
    float m_fov;
    void Heartbeat();
};

// FUNCTION: PMR 0x0044E760 // PSP: CameraStack::Heartbeat()
void CameraStack_3::Heartbeat()
{
    float total = 0.0f;
    Quaternion q;
    q = Quaternion_Base::m_identity;
    q.w = 0.0f;
    Vector pos(0.0f, 0.0f, 0.0f, 0.0f);
    float fov = 0.0f;
    Matrix exact;
    exact = Matrix_Base::m_identity;
    bool found = false;
    u32 i;
    for (i = 0; i < 8; i++) {
        if (!m_cams[i])
            continue;
        float t = m_cams[i]->m_time;
        float w;
        if (t < 0.0f)
            w = 0.0f;
        else if (t > 1.0f)
            w = 1.0f;
        else
            w = 0.5f - (float)cos(t * 3.1415925f) * 0.5f;
        m_cams[i]->Update();
        Matrix mat;
        mat = m_cams[i]->m_mat;
        Quaternion qi;
        qi.Quaternion_Base::operator=(mat);
        if (w == 1.0f) {
            found = true;
            exact = mat;
        }
        if (w > 0.0f) {
            float d = qi * m_prev[i];
            if (d == 0.0f) {
                if (qi * q < 0.0f)
                    qi.Negate();
            } else if (0.0f > d)
                qi.Negate();
            if (qi * q < 0.0f)
                q.Negate();
            q.x += qi.x * w;
            q.y += qi.y * w;
            q.z += qi.z * w;
            q.w += qi.w * w;
            pos.ScaleAdd(*(const Vector*)mat.m[3], w);
            fov += w * m_cams[i]->m_fov;
            total += w;
        }
        m_prev[i] = qi;
    }
    if (found && total == 1.0f) {
        m_mat = exact;
        m_fov = fov;
    } else {
        if (total > 0.0f) {
            total = 1.0f / total;
            q *= total;
            ((Vector*)m_mat.m[3])->Scale(pos, total);
            m_mat.m[3][3] = 1.0f;
            m_fov = fov * total;
            m_mat.FromQuaternion_(q, 1.0f);
        } else {
            q.w = 1.0f;
            ((Vector*)m_mat.m[3])->Zero();
            m_mat.FromQuaternion_(q, 1.0f);
        }
    }
    for (i = 0; i < 8; i++) {
        C44E760_Cam* c = m_cams[i];
        if (c && c->m_time == 0.0f && (c->m_flags & 4)) {
            m_cams[i]->Release();
            m_cams[i] = 0;
            if (i < 7)
                for (u32 j = i; j < 7; j++)
                    m_cams[j] = m_cams[j + 1];
            i--;
        }
    }
}

// Applies the audio/game/input settings of the config file.
u8 gINI_VolumeMusic = 80;
u8 gINI_VolumeSoundFX = 100;
bool gINI_Disable_LODs;
namespace IO { class InputManager { public: void FFEnable(int a, int b); }; }
// FUNCTION: PMR 0x00444FA0 // PSP: GameSettings_Process::Create(const EngineProcesses*)
bool GameSettings_Process::Create(const EngineProcesses* processes)
{
    gINI_VolumeMusic = ((C446C40*&)Singleton<INIParser>::pSingleton)->GetU8("Audio", "VolumeMusic", gINI_VolumeMusic);
    gINI_VolumeSoundFX = ((C446C40*&)Singleton<INIParser>::pSingleton)->GetU8("Audio", "VolumeSoundFX", gINI_VolumeSoundFX);
    gINI_Disable_LODs = ((C446C40*&)Singleton<INIParser>::pSingleton)->GetInt("Game_Settings", "DisableLODs", gINI_Disable_LODs ? 1 : 0) == 1;
    if (!((C446C40*&)Singleton<INIParser>::pSingleton)->GetBool("Input", "Force Feedback Enabled", true))
        Singleton<IO::InputManager>::pSingleton->FFEnable(-1, 0);
    m_pEngineProcesses = processes;
    return true;
}

// FUNCTION: PMR 0x00444CF0 // PSP: GameSettings_Process::CreateButtonMaps()
void GameSettings_Process::CreateButtonMaps()
{
    int group = -1;
    for (u32 i = 0; mButtonMapEntries[i].m_physical != -1; i++) {
        if (mButtonMapEntries[i].m_game == 0x7FFFFFFF) {
            group++;
            m_buttonMaps[group].m_inputSet = mButtonMapEntries[i].m_physical;
        } else if (mButtonMapEntries[i].m_game != (int)0x80000000) {
            int id = mButtonMapEntries[i].m_physical;
            ButtonMap* g = &m_buttonMaps[group];
            g->m_entries[g->m_count].m_game = mButtonMapEntries[i].m_game;
            g->m_entries[g->m_count].m_physical = id;
            g->m_count++;
        }
    }
}

template<class T> class GVec
{
public:
    virtual void V0(); PMR_VDTOR_2ND
    virtual bool Grow(u32 extra, u32 shrink);
    u32 m_capacity;
    u32 m_count;
    u32 m_grow;
    T* m_data;
    int AddSlot() { if (m_count == m_capacity && !Grow(0, 0)) return -1; m_count++; return m_count - 1; }
    __forceinline bool Push(const T& v) { int i = AddSlot(); if (i != -1) m_data[i] = v; return i != -1 ? true : false; }
};

extern "C" float RandomAdd(float lo, float hi);
struct C44A180_Src { u16 m_0; u16 m_type; float m_4; float m_8; float m_c; float m_10; u8 pad14[0x24 - 0x14]; };
struct C44A180_SrcList { u32 m_count; C44A180_Src* m_items; };
struct C44A180_V3 { float x, y, z; void Zero() { x = 0.0f; y = 0.0f; z = 0.0f; } };
struct C44A180_Item

{
    u32 m_0;
    u8 m_4;
    u32 m_type;
    float m_c;
    float m_10;
    u32 m_14;
    C44A180_V3 m_18, m_24;

    u8 pad30[0x10];
    C44A180_Src* m_src;
    u8 pad44[0x0C];
};
struct C44A180_Owner { u8 pad[0x3C]; GVec<C44A180_Item*> m_items; };
// FUNCTION: PMR 0x0044A180
bool C44A180_Build(C44A180_Owner* owner, GVec<C44A180_Item>* items, const C44A180_SrcList* src)
{
    for (u32 i = 0; i < src->m_count; i++) {
        int n = items->AddSlot();
        if (n != -1) {
            C44A180_Item* it = &items->m_data[n];
            it->m_src = &src->m_items[i];
            it->m_4 = 0;
            it->m_c = RandomAdd(it->m_src->m_c, it->m_src->m_10);
            it->m_10 = RandomAdd(it->m_src->m_4, it->m_src->m_8);
            it->m_type = it->m_src->m_type;
            it->m_18.Zero();
            it->m_24.Zero();
            C44A180_Item* p = &items->m_data[n];
            if (!owner->m_items.Push(p))
                return false;
        }
    }
    return true;
}

// FUNCTION: PMR 0x00444E60 // PSP: GameSettings_Process::GameSettings_Process(Global_Profile_Data*, Profile_Data*, Profile_Data*)
GameSettings_Process::GameSettings_Process(Global_Profile_Data* global, Profile_Data* profile, Profile_Data* game) : Process_Base(0x17E8EF0B, "GameSettings")
{
    m_currentButtonMap = -1;
    m_pGlobalProfileData = global;
    m_pProfileData = profile;
    m_pGameData = game;
    m_2c68 = 2;
    m_2c6c = 2;
    m_2c70 = 1;
    m_2060 = 0;
}

// FUNCTION: PMR 0x00448420
void C4482F0::Refresh(C4482F0_Seg*, C449010_Range*, float, const Gfx::AnimModelMaster* src)
{
    Gfx::AnimNode v[64];
    for (u32 i = 0; i < src->m_boneCount; i++) {
        v[i].pos.x = src->m_nodes[i].pos.x;
        v[i].pos.y = src->m_nodes[i].pos.y;
        v[i].pos.z = src->m_nodes[i].pos.z;
        v[i].rot = src->m_nodes[i].rot;
        v[i].m_1f = src->m_nodes[i].m_1f;
        v[i].m_children = src->m_nodes[i].m_children;
        v[i].m_skip = src->m_nodes[i].m_skip;
        v[i].m_pop = src->m_nodes[i].m_pop;
    }
}

// FUNCTION: PMR 0x004482F0 // STANDIN: volatile cast read of seg for the null test
C4482F0_Seg* C4482F0::Create(const Gfx::AnimationData* anim, float t, C449010_Range*, float, const Gfx::AnimModelMaster* src)
{
    Gfx::AnimNode v[64];
    C4482F0_Seg* seg = Alloc();
    if (!*(C4482F0_Seg* volatile*)&seg)
        return 0;
    u32 i;
    for (i = 0; i < src->m_boneCount; i++) {
        v[i].pos.x = src->m_nodes[i].pos.x;
        v[i].pos.y = src->m_nodes[i].pos.y;
        v[i].pos.z = src->m_nodes[i].pos.z;
        v[i].rot = src->m_nodes[i].rot;
        v[i].m_1f = src->m_nodes[i].m_1f;
        v[i].m_children = src->m_nodes[i].m_children;
        v[i].m_skip = src->m_nodes[i].m_skip;
        v[i].m_pop = src->m_nodes[i].m_pop;
    }
    Singleton<Gfx::GFX_Base>::pSingleton->AnimExtractKeyFrame(anim, t, v, src->m_boneCount);
    for (u32 j = 0; j < src->m_boneCount; j++) {
        seg->m_verts[j].pos = v[j].pos;
        seg->m_verts[j].rot = v[j].rot;
    }
    return seg;
}

struct C43EA40_Box { u8 pad[0x10]; Vector m_corners[8]; };
class C43EA40 { public: void DrawBox(const C43EA40_Box* box); };
// FUNCTION: PMR 0x0043EA40
void C43EA40::DrawBox(const C43EA40_Box* box)
{
    Color c;
    c.a = 0xFF;
    c.r = 0xFF;
    c.g = 0;
    c.b = 0;
    Singleton<Gfx::GFX_Base>::pSingleton->Add3DLine(box->m_corners[0], box->m_corners[1], c);
    Singleton<Gfx::GFX_Base>::pSingleton->Add3DLine(box->m_corners[2], box->m_corners[3], c);
    Singleton<Gfx::GFX_Base>::pSingleton->Add3DLine(box->m_corners[4], box->m_corners[5], c);
    Singleton<Gfx::GFX_Base>::pSingleton->Add3DLine(box->m_corners[6], box->m_corners[7], c);
    c.r = 0;
    c.g = 0xFF;
    c.b = 0;
    Singleton<Gfx::GFX_Base>::pSingleton->Add3DLine(box->m_corners[0], box->m_corners[3], c);
    Singleton<Gfx::GFX_Base>::pSingleton->Add3DLine(box->m_corners[1], box->m_corners[2], c);
    Singleton<Gfx::GFX_Base>::pSingleton->Add3DLine(box->m_corners[4], box->m_corners[7], c);
    Singleton<Gfx::GFX_Base>::pSingleton->Add3DLine(box->m_corners[5], box->m_corners[6], c);

    c.r = 0;
    c.g = 0;
    c.b = 0xFF;
    Singleton<Gfx::GFX_Base>::pSingleton->Add3DLine(box->m_corners[0], box->m_corners[4], c);
    Singleton<Gfx::GFX_Base>::pSingleton->Add3DLine(box->m_corners[1], box->m_corners[5], c);
    Singleton<Gfx::GFX_Base>::pSingleton->Add3DLine(box->m_corners[2], box->m_corners[6], c);
    Singleton<Gfx::GFX_Base>::pSingleton->Add3DLine(box->m_corners[3], box->m_corners[7], c);
}

struct C43EBC0_Box { float minX, minY, minZ, pad0; float maxX, maxY, maxZ, pad1; };
class C43EBC0 { public: void DrawBox(const C43EBC0_Box* b, const Matrix* m, const Color* color); };
// FUNCTION: PMR 0x0043EBC0
void C43EBC0::DrawBox(const C43EBC0_Box* b, const Matrix* m, const Color* color)
{
    Color col;
    col.r = 0xFF;
    col.g = 0xFF;
    col.b = 0xFF;
    col.a = 0xFF;
    Vector c[8];
    c[0].x = b->minX; c[0].y = b->minY; c[0].z = b->minZ;
    c[1].x = b->minX; c[1].y = b->maxY; c[1].z = b->minZ;
    c[2].x = b->minX; c[2].y = b->maxY; c[2].z = b->maxZ;
    c[3].x = b->minX; c[3].y = b->minY; c[3].z = b->maxZ;
    c[4].x = b->maxX; c[4].y = b->minY; c[4].z = b->minZ;
    c[5].x = b->maxX; c[5].y = b->maxY; c[5].z = b->minZ;
    c[6].x = b->maxX; c[6].y = b->maxY; c[6].z = b->maxZ;
    c[7].x = b->maxX; c[7].y = b->minY; c[7].z = b->maxZ;
    if (color)
        col = *color;
    Vector t[8];
    for (u32 i = 0; i < 8; i++)
        t[i].Transform(c[i], *m);
    Singleton<Gfx::GFX_Base>::pSingleton->Add3DLine(t[0], t[1], col);
    Singleton<Gfx::GFX_Base>::pSingleton->Add3DLine(t[1], t[2], col);
    Singleton<Gfx::GFX_Base>::pSingleton->Add3DLine(t[2], t[3], col);
    Singleton<Gfx::GFX_Base>::pSingleton->Add3DLine(t[3], t[0], col);
    Singleton<Gfx::GFX_Base>::pSingleton->Add3DLine(t[4], t[5], col);
    Singleton<Gfx::GFX_Base>::pSingleton->Add3DLine(t[5], t[6], col);
    Singleton<Gfx::GFX_Base>::pSingleton->Add3DLine(t[6], t[7], col);
    Singleton<Gfx::GFX_Base>::pSingleton->Add3DLine(t[7], t[4], col);
    Singleton<Gfx::GFX_Base>::pSingleton->Add3DLine(t[4], t[0], col);
    Singleton<Gfx::GFX_Base>::pSingleton->Add3DLine(t[5], t[1], col);
    Singleton<Gfx::GFX_Base>::pSingleton->Add3DLine(t[6], t[2], col);
    Singleton<Gfx::GFX_Base>::pSingleton->Add3DLine(t[7], t[3], col);
}

// Detaches every node of one kind (walking from the tail), re-adds it to this list's pending set and
// appends it to its owner list, flagged as moved.
struct C448F50_Entry { u8 m_data[0x40]; };
struct __declspec(align(16)) C448F50_Out { u8 m_data[0x60]; };
class Motion_12
{
public:
    u8 pad[PMR_MOTION_BONES];
    C448F50_Entry** m_entries;
    ThingList m_list;
#if defined(_MSC_VER)
    u8 pad28[4];
    u32 m_2c;
#else
    u8 pad28[PMR_MOTION_SCENE - PMR_MOTION_BLEND];
    __w64 unsigned int m_2c;
#endif
    void ReleaseSlavesByType(u8 kind);
    void MoveSlaves(const Vector* pos, const C448F50_Entry* entry);
};

// FUNCTION: PMR 0x004480B0 // PSP: Motion::ReleaseSlavesByType(unsigned char)
void Motion_12::ReleaseSlavesByType(u8 kind)
{
    if (m_2c) {
        Thing_Base_2* n = (Thing_Base_2*)m_list.m_pLast;
        while (n) {
            Thing_Base_2* prev = n->m_prev;
            if (n->m_kind == kind) {
                n->Release();
                m_list.Remove((Thing_Base*)n);
                n->m_flags = (n->m_flags & ~1) | 2;
                (*(ThingList**)&n->pad4[PMR_THING_TYPEDATA - sizeof(void*)])->Append((Thing_Base*)n);   // m_pThingTypeData (its free list)

            }
            n = prev;
        }
    }
}

// FUNCTION: PMR 0x00448F50 // PSP: Motion::MoveSlaves(Vector*, Matrix*)
void Motion_12::MoveSlaves(const Vector* pos, const C448F50_Entry* entry)
{
    if (m_2c) {
        Vector p(0, 0, 0, 1.0f);
        C448F50_Out out;
        if (pos)
            p = *pos;
        for (Thing_Base_2* n = (Thing_Base_2*)m_list.m_pLast; n; n = n->m_prev) {
            if ((n->m_flags & 3) == 0) {
                int v = n->GetVariant();
                n->SetVariant(-1);
                ((Thing_Base*)n)->SlaveMove(entry ? entry : &(*m_entries)[v], &p, &out);
                n->SetVariant(v);
            }
        }
        m_list.RemoveReleasedThings();
    }
}

// Applies the level's render settings: screen window, sky, per-viewport fog, draw distance.
struct WorldFog { Color* m_color; float m_start; float m_end; };
struct WorldSettings { u8 pad[PMR_VIEW_SIZE(8, 0x10)]; float m_8; Vector3* m_c; u16 m_10; u8 pad12[2]; u16 m_14; u8 pad16[2]; u16 m_18; u8 pad1a[2]; float m_1c; float m_20; u8 pad24[PMR_VIEW_SIZE(0xC, 0x14)]; WorldFog* m_fog; };

// FUNCTION: PMR 0x0044C020 // PSP: World_Process::World_Refresh()
void World_Process::World_Refresh()
{
    WorldSettings** ref = (WorldSettings**)m_2c;
    if (ref) {
        WorldSettings* s = *ref;
        if (s) {
            SoundManager* sky = Sky();
            Singleton<Gfx::GFX_Base>::pSingleton->SetEnvironmentMaps(s->m_14, s->m_10, s->m_18, s->m_1c, s->m_20, true);
            if (sky)
                sky->PlaySong();
            Gfx::ViewIndex saved = Singleton<Gfx::GFX_Base>::pSingleton->GetCurrentViewport();
            for (u32 i = 0; i < 5; i++) {
                Singleton<Gfx::GFX_Base>::pSingleton->SetCurrentViewport((Gfx::ViewIndex)i);
                Singleton<Gfx::GFX_Base>::pSingleton->SetFarClipDistance(s->m_8);
                Singleton<Gfx::GFX_Base>::pSingleton->SetFog(Gfx::FOG_0, s->m_fog->m_start, s->m_fog->m_end, *s->m_fog->m_color);

            }
            Singleton<Gfx::GFX_Base>::pSingleton->SetCurrentViewport(saved);
            Singleton<Gfx::GFX_Base>::pSingleton->SetShadowLight(*s->m_c, 300.0f);
            return;
        }
        Singleton<Gfx::GFX_Base>::pSingleton->SetFarClipDistance(0.0f);
    }
}

struct WorldPickupObj { u8 pad[PMR_VIEW_SIZE(0x7B, 0xB3)]; u8 m_7b; };
struct WorldPickup
{
    u8 pad[8]; void* m_thing; u16 m_state; u8 pad0e[0x40 - 0xE]; WorldPickupObj* m_obj; u8 pad44[8];
    u8 m_enabled; u8 pad4d[3]; int m_min; int m_max; u32 m_timer; u8 pad5c[4];
};
extern "C" int RandomAdd_s32(int lo, int hi);
// FUNCTION: PMR 0x0044BC20 // PSP: World_Process::Heartbeat(ProcessManager*)
void World_Process::Heartbeat(ProcessManager*)
{
    bool open;
    if (Mode() && Mode()->m_gate)
        open = Mode()->m_gate->IsOpen();
    else
        open = true;
    if (m_active && m_4c && SpawnSys() && Net()) {
        if (m_d0 > g_iDeltaTimeMS)
            m_d0 -= g_iDeltaTimeMS;
        else
            m_d0 = 0;
        if (m_d0 == 0) {
            u32* t = (u32*)m_2c;
            WorldPickup* first;
            u32 n;
            if (t && t[1]) {
              n = ((World_Process_7*)this)->GetTilesOfType(10, (u8**)&first, 0x60, 0);
              {
                for (u32 i = 0; i < n; i++) {
                    WorldPickup* r = &first[i];
                    bool en = !r->m_obj->m_7b || open;
                    if (r->m_enabled && en && r->m_state == 3) {
                        u32 d = g_iDeltaTimeMS * 2 + 500;
                        if (r->m_timer > d) {
                            r->m_timer -= d;
                        } else {
                            r->m_timer = 0;
                            r->m_state = 1;
                        }
                    }
                    if (r->m_state == 1 && !r->m_thing && en) {
                        ((Tiles_Process*)Net())->CreateTile(r, true);
                        r->m_timer = RandomAdd_s32(r->m_min, r->m_max);
                    }
                }
              }
            }
            m_d0 = 500;
        }
    }
}

// FUNCTION: PMR 0x0044BE50 // PSP: World_Process::RenderQuadrant(WGX_TileQuadrant*)
void World_Process::RenderQuadrant(WorldGroup* g)
{
    if (m_active && m_2c && g && g->m_visible && g->m_items) {
        Vector eye;
        eye = Vector_Base::m_zero;
        WorldCam* cam = Views()->GetCameraByIndex(0);
        if (cam) {
            Matrix m;
            m = cam->m_rot;
            eye = *(Vector*)m.m[3];
        }
        for (u32 i = 0; i < g->m_count; i++) {
            WorldItem* it = g->m_items[i];
            if (it && it->m_64) {
                sbi::Shape::Header* h = g->m_items[i]->m_64;
                if (g->m_items[i]->m_frame != m_d8) {
                    it->m_frame = m_d8;
                    u32 k;
                    for (k = 0; k < m_cc; k++)
                        if (m_ids[k] == g->m_items[i]->m_id)
                            break;
                    if (m_cc > 0 && k != m_cc)
                        continue;
                    switch (g->m_items[i]->m_type) {
                    case 1:
                        g->m_items[i]->m_matrix.m[3][0] = eye.x;
                        g->m_items[i]->m_matrix.m[3][2] = eye.z;
                        break;
                    case 2: {
#if defined(__LP64__) || defined(_WIN64)
                        __builtin_memcpy((void*)g->m_items[i]->m_matrix.m[3], (const void*)&eye, sizeof(Vector));
#else
                        Vector* p = (Vector*)g->m_items[i]->m_matrix.m[3];
                        *p = eye;
#endif
                        break;
                    }
                    }
                    u32 mask = g->m_items[i]->m_mask;
#if defined(__LP64__) || defined(_WIN64)
                    {
                        Matrix m;
                        __builtin_memcpy((void*)m.m, (const void*)&g->m_items[i]->m_matrix, sizeof(Matrix));
                        Singleton<Gfx::GFX_Base>::pSingleton->DrawShape(*h, m, Set<Gfx::ViewIndex>(mask));
                    }
#else
                    Singleton<Gfx::GFX_Base>::pSingleton->DrawShape_MatrixNotCached(*h, g->m_items[i]->m_matrix, Set<Gfx::ViewIndex>(mask), false);
#endif

                }
            }
        }
        if (Net() && g->m_list) {
            for (u32 i = 0; i < g->m_list->m_count; i++)
                ((Tiles_Process*)Net())->RenderQuadrantManagedTile(g->m_list->m_items[i]);
        }
    }
}

typedef ArrayStatic<WGX_TileQuadrant*, 20, 0> WorldGroupList;
static inline int AddSlot(WorldGroupList& l) { if (l.m_count == l.m_capacity && !l.Grow(0, 0)) return -1; l.m_count++; return l.m_count - 1; }
static inline void Push(WorldGroupList& l, WGX_TileQuadrant* const& g) { int i = AddSlot(l); if (i != -1) l.m_data[i] = g; }
static inline void AddUnique(WorldGroupList& l, WorldGroup* g)
{
    WGX_TileQuadrant* q = (WGX_TileQuadrant*)g;
    for (u32 k = 0; k < l.m_count; k++) if (q == l.m_data[k]) return;
    Push(l, q);
}
namespace Gfx { struct CameraPosition { u32 m_index; u8 pad4[0xC]; Vector m_position; }; }
#if defined(_MSC_VER)
extern "C" bool BSPN0_CollideWithVector(void* shape, void* frustum, C44C560_Radius flags);
#else
bool BSPN0_CollideWithVector(void* test, C44A870_Pos arg, C44A870_Radius flags);
#endif
struct FileStreaming_Process { void Load(WorldGroup** groups, u32 n); void Queue(WorldGroup** groups, u32 n, int a, int b); };
struct WorldFogDef { u32* m_color; WcFogF m_4; WcFogF m_8; };
struct WorldRoot { u8 pad[PMR_VIEW_SIZE(0x30, 0x48)]; WorldFogDef* m_fog; u8 pad34[PMR_VIEW_SIZE(0x7D - 0x34, 0xB9 - 0x50)]; u8 m_fogOn; };   // WorldGameHeader (m_30[0], m_7d)
struct WorldZone { u32 m_0, m_4; u32 m_count; WorldGroup* m_groups; };
struct WorldLevel { WorldRoot* m_root; u8 pad4[PMR_VIEW_SIZE(0x10, 0x20)]; WorldZone* m_zones; };   // WorldData (m_header, m_tileLists)
// FUNCTION: PMR 0x0044C560 // PSP: World_Process::World_Render()
void World_Process::World_Render()
{
    if (m_active && m_2c && m_zone != -1) {
        WorldGroupList list;
        u32 n = ((WorldLevel*)m_2c)->m_zones[m_zone].m_count;
        WorldGroup* groups = ((WorldLevel*)m_2c)->m_zones[m_zone].m_groups;
        m_d8++;
        for (u32 i = 0; i < n; i++)
            groups[i].m_lit = 0;
        Gfx::CameraPosition views[5];
        u32 nv = Singleton<Gfx::GFX_Base>::pSingleton->GetAllCameraPositions(views);
        for (u32 v = 0; v < nv; v++) {
            WorldRoot* root;
            if (Cam() && m_2c && (root = ((WorldLevel*)m_2c)->m_root) != 0) {
                Cam()->Setup(&views[v].m_position);
                Cam()->SetFog(&views[v].m_position, *root->m_fog->m_color, root->m_fogOn, root->m_fog->m_4, root->m_fog->m_8);
            }
            for (u32 g = 0; g < n; g++) {
                WorldGroup* grp = &groups[g];
                if (!grp->m_shape || BSPN0_CollideWithVector(grp->m_shape, &views[v].m_position, 0)) {
                    AddUnique(list, grp);
                    Mark(grp, views[v].m_index);
                    for (u32 k = 0; k < grp->m_linkCount; k++) {
                        WorldGroup* l = &groups[grp->m_links[k]];
                        AddUnique(list, l);
                        Mark(l, views[v].m_index);
                    }
                }
            }
        }
        m_d8++;
        for (u32 i2 = 0; i2 < list.m_count; i2++) {
            ((WorldGroup*)list.m_data[i2])->m_lit = 1;
            RenderQuadrant((WorldGroup*)list.m_data[i2]);
        }
        Stream()->Load((WorldGroup**)list.m_data, list.m_count);
        Stream()->Queue((WorldGroup**)list.m_data, list.m_count, 1, 3);
    }
}

struct C4488F0_Skip { u16 m_id; u16 m_2; };
struct C4488F0_SkipList { u32 m_count; C4488F0_Skip* m_items; };
struct C4488F0_LightType { int m_kind; };
struct C4488F0_LightDef { u8 pad[4]; C4488F0_LightType** m_type; };
struct C4488F0_Light { u8 pad[4]; C4488F0_LightDef* m_def; };   // a sbi::Shape::Header
struct C4488F0_Pair { C4488F0_Light* m_light; u16 m_index; u8 pad6[2]; };
struct C4488F0_Set { u32* m_first; u32 m_count; sbi::Shape::Header** m_items; u32 m_numLights; C4488F0_Pair* m_lights; };
#if defined(_MSC_VER)
struct C4488F0_Model { u8 pad[8]; C4488F0_Set* m_lod; u8 padc[4]; C4488F0_Set m_base; };
#else
struct C4488F0_Model { u8 pad[PMR_SCRIPTMOTION_MODELS]; C4488F0_Set* m_lod; u8 pad18[8]; C4488F0_Set m_base; };
#endif
class Motion_14
{
public:
    u8 pad[PMR_MOTION_SCRIPT];
    C4488F0_Model* m_model;
    u8 pad14[PMR_MOTION_BONES - PMR_MOTION_FLAGS];
    Gfx::AnimFrame* m_table;
    void Draw(C4488F0_SkipList* skip);
};
// FUNCTION: PMR 0x004488F0 // PSP: Motion::Draw(Script_Skeleton_Node_ARRAY*)
void Motion_14::Draw(C4488F0_SkipList* skip)
{
    C4488F0_Model* m = m_model;
    u32* first = m->m_base.m_first;
    u32 i = 0;
    if (m_model->m_lod) {
        for (; i < m_model->m_lod->m_count; i++) {
            sbi::Shape::Header* it = m_model->m_lod->m_items[i];
            Singleton<Gfx::GFX_Base>::pSingleton->DrawAnimShapeAux(*it, m_table, *first, Matrix_Base::m_identity);
        }
        for (u32 j = 0; j < m_model->m_lod->m_numLights; j++) {
            C4488F0_Light* l = m_model->m_lod->m_lights[j].m_light;
            u32 idx = m_model->m_lod->m_lights[j].m_index;
            if (skip) {
                u32 k;
                for (k = 0; k < skip->m_count; k++)
                    if (skip->m_items[k].m_id == idx)
                        goto next;
            }
            {
                C4488F0_LightType* t = *l->m_def->m_type;
                if (t->m_kind != 3)
                    Singleton<Gfx::GFX_Base>::pSingleton->DrawShape_MatrixNotCached(*(const sbi::Shape::Header*)l, m_table->m_matrices[idx], Set<Gfx::ViewIndex>(0xFFFFFFFF), true);
            }
        next:;
        }
    } else {
        for (; i < m_model->m_base.m_count; i++) {
            sbi::Shape::Header* it = m_model->m_base.m_items[i];
            Singleton<Gfx::GFX_Base>::pSingleton->DrawAnimShapeAux(*it, m_table, *first, Matrix_Base::m_identity);
        }
        for (u32 j = 0; j < m_model->m_base.m_numLights; j++) {
            C4488F0_Light* l = m_model->m_base.m_lights[j].m_light;
            u32 idx = m_model->m_base.m_lights[j].m_index;
            if (skip) {
                u32 k;
                for (k = 0; k < skip->m_count; k++)
                    if (skip->m_items[k].m_id == idx)
                        goto next2;
            }
            {
                C4488F0_LightType* t = *l->m_def->m_type;
                if (t->m_kind != 3)
                    Singleton<Gfx::GFX_Base>::pSingleton->DrawShape_MatrixNotCached(*(const sbi::Shape::Header*)l, m_table->m_matrices[idx], Set<Gfx::ViewIndex>(0xFFFFFFFF), true);
            }
        next2:;
        }
    }
    ((Motion*)this)->DrawSlaves();
}

namespace Gfx { struct Sprite { Vector3 pos; float size; float angle; Color color; u8 pad18[4]; u16 texture; u8 pad1e; u8 flags; }; }
struct C448B80_Quad { float x, y, size, m_c; };   // CreateSpriteRotated's record (a Gfx::Flat sprite)
struct PMR_VIEW_ALIGN16 C448B80_Hit { u8 pad[PMR_SIZEOF_CollisionInfo]; };
struct C43E830_Mesh;
struct C43F290_Hit;
struct C43F290_RayHit;
struct C43F290_Shape;
#if defined(_MSC_VER)
typedef u32 C43E550_Radius;
#else
typedef float C43E550_Radius;
#endif
#if defined(_MSC_VER)
typedef void* C43F290_SphereRadius;
#define PMR_SPHERE_RADIUS(w) (w)
#else
typedef float C43F290_SphereRadius;
#define PMR_SPHERE_RADIUS(w) (*(const float*)&(w))
#endif
class Collisions_Process { public: bool RayHitsTerrainAndObjects(u32 mask, const Vector* from, const Vector* dir, float* frac, C448B80_Hit* hit, int b, int c); void DrawOConvexHull(const C43E830_Mesh* m, const Color* color); void RaySphereTest(const Vector* from, const Vector* to, const Vector* pos, C43F290_SphereRadius box, float* t, C43F290_Hit* hit); float SphereBoxTest(const Vector* from, const Vector* to, C43E550_Radius radius, void* mesh, float maxDist, C43F290_RayHit* out); float PhysicalProperties_CollideWithSphere(C43F290_Shape* s, const Matrix* m, const Vector* from, C43E550_Radius radius, const Vector* to, float maxDist, C43F290_Hit* hit); float PhysicalProperties_CollideWithRay(C43F290_Shape* s, const Matrix* m, const Vector* from, const Vector* to, float maxDist, C43F290_Hit* hit); static void RayBoxTest(const Vector* from, const Vector* to, void* mesh, float* t, C43F290_RayHit* out); };
struct C448B80_Range { float m_min, m_max; };
struct C448B80_Cone { Vector m_axis; float m_angle; };
struct C448B80_Def
{
    u8 m_0;
    u8 m_kind;
    u8 pad2;
    u8 m_mode;
    u8 pad4[4];
    C448B80_Range* m_range;
    u8 padc[4];
    u32* m_tex;
    u8 pad14[6];
    u8 m_enabled;
    u8 pad1b;
    C448B80_Cone* m_cone;
    u8 pad20[4];
    float* m_intensity;
    u8 pad28[4];
    float* m_size;
    u8 pad30[4];
    Color* m_color;
};
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(C448B80_Def, m_enabled) == 0x26 && __builtin_offsetof(C448B80_Def, m_cone) == 0x28 && __builtin_offsetof(C448B80_Def, m_color) == 0x58),
              "C448B80_Def = the translated Script_Attach natively");
#endif
struct C448B80_Item { u8 m_type; u8 pad1; u16 m_bone; C448B80_Def* m_def; u8 pad8[PMR_VIEW_SIZE(8, 0x10)]; Vector3 m_offset; u8 pad1c[0x24]; };
struct C448B80_List { u32 m_count; C448B80_Item* m_items; };
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (sizeof(C448B80_Item) == 0x50 && __builtin_offsetof(C448B80_Item, m_offset) == 0x20),
              "C448B80_Item: Script_Slave natively");
#endif
class Motion_15
{
public:
    u8 pad[PMR_MOTION_FLAGS + 2];
    u8 m_flags;
    u8 pad17[PMR_MOTION_BONES - PMR_MOTION_FLAGS - 3];
    Gfx::AnimFrame* m_bones;
    u8 pad1c[PMR_MOTION_SCENE - PMR_MOTION_SLAVES];
    ThingManager_Process* m_world;
    void DrawStatelessSlaves(C448B80_List* list);
};

// FUNCTION: PMR 0x00448B80 // PSP: Motion::DrawStatelessSlaves(Script_Slave_ARRAY*)
void Motion_15::DrawStatelessSlaves(C448B80_List* list)
{
    Vector cam;
    cam = Singleton<Gfx::GFX_Base>::pSingleton->GetCameraPosition();
    if (Timer_Interrupt300()) {
        float frac = 1.0f;
        Vector dir;
        dir.Sub(*(const Vector*)m_bones->m_matrices[0].m[3], cam);
        m_flags &= ~0x20;
        if (m_world->m_pCollisions) {
            C448B80_Hit hit;
            u32 mask = m_world->GetDOMMaskDefault(1);
            Collisions_Process* coll = m_world->m_pCollisions;
            if (coll->RayHitsTerrainAndObjects(mask, &cam, &dir, &frac, &hit, 0, 0)) {
                m_flags |= 0x20;
                return;
            }
        }
    }
    for (u32 i = 0; i < list->m_count; i++) {
        C448B80_Item* it = &list->m_items[i];
        if (it->m_type != 6)
            continue;
        C448B80_Def* def = it->m_def;
        if (!def->m_enabled)
            continue;
        m_flags |= 0x10;
        switch (def->m_kind) {
        case 0: {
            Gfx::Sprite* l = Singleton<Gfx::GFX_Base>::pSingleton->Add3DSprite(*(u16*)def->m_tex);
            l->pos.Transform(it->m_offset, m_bones->m_matrices[it->m_bone]);
            l->size = *def->m_size;
            l->angle = *def->m_intensity;
            Color c = *def->m_color;
            l->color = c;
            l->flags = def->m_mode;
            l->pad1e = 0;
            break;
        }
        case 1: {
            if (m_flags & 0x20)
                break;
            float minZ = def->m_range->m_min;
            float half = *def->m_size * 0.5f;
            Vector pos;
            pos.Transform((const Vector&)it->m_offset, m_bones->m_matrices[it->m_bone]);
            pos.w = 1.0f;
            Vector scr;
            Singleton<Gfx::GFX_Base>::pSingleton->WorldTo2DSpace(pos, &scr);
            float z = scr.w;
            if (z > 0.0f && z < def->m_range->m_max && scr.x > -half && half + 640.0f > scr.x && scr.y > -half && half + 480.0f > scr.y) {
                Vector d;
                d.Sub(pos, cam);
                d.Normalize();
                Vector axis;
                axis.TransformOrientation(def->m_cone->m_axis, m_bones->m_matrices[it->m_bone]);
                float dot = -DotProduct(axis, d);
                Color c = *def->m_color;
                float edge = (float)cos(def->m_cone->m_angle * 0.017453292f);
                if (!(dot < edge)) {
                    float a = (dot - edge) / (1.0f - edge);
                    if (z > minZ)
                        a *= 1.0f - (z - def->m_range->m_min) / (def->m_range->m_max - def->m_range->m_min);
                    u8 mode = def->m_mode;
                    if (mode == 5)
                        c.a = (u8)(def->m_color->a * a);
                    else {
                        c.r = (u8)(def->m_color->r * a);
                        c.g = (u8)(def->m_color->g * a);
                        c.b = (u8)(def->m_color->b * a);
                    }
                    C448B80_Quad* q = (C448B80_Quad*)Singleton<Gfx::GFX_Base>::pSingleton->CreateSpriteRotated(1, *def->m_tex, c, (Gfx::BlendMode)mode, 10, false);
                    q->x = scr.x;
                    q->y = scr.y;
                    q->size = *def->m_size;
                    q->m_c = *def->m_intensity;
                }
            }
            break;
        }
        }
    }
}

// FUNCTION: PMR 0x0044F8F0 // PSP: Triggers_Process::MissionObjectives_RestoreState()
bool Triggers_Process_2::MissionObjectives_RestoreState()
{
    for (u32 i = 0; i < m_nodes->m_count; i++) {
        C44F860_Node* n = m_nodes->m_items[i];
        n->m_state = 3;
        n->m_enter->m_done = 0;
        n->m_enter2->m_done = 0;
    }
    u32 iter = 0;
    u8 pending;
    do {
        pending = 0;
        for (u32 i = 0; i < m_nodes->m_count; i++) {
            C44F860_Node* n = m_nodes->m_items[i];
            bool blocked = false;
            for (u32 k = 0; k < n->m_count; k++) {
                if (blocked)
                    break;
                if (n->m_children[k]->m_state == 3)
                    blocked = true;
            }
            if (!blocked) {
                n->m_state = n->m_next;
                switch (n->m_state) {
                case 1:
                    n->m_8 = 1;
                    break;
                case 2:
                    if (!n->m_enter->m_done) {
                        for (u32 j = 0; j < n->m_enter->m_count; j++)
                            m_sink->Exec(&n->m_enter->m_actions[j], 0);
                        n->m_enter->m_done = 1;
                    }
                    if (!n->m_enter2->m_done) {
                        for (u32 j = 0; j < n->m_enter2->m_count; j++)
                            m_sink->Exec(&n->m_enter2->m_actions[j], 0);
                        n->m_enter2->m_done = 1;
                    }
                    break;
                }
            }
            if (n->m_state == 3)
                pending++;
        }
        iter++;
    } while (pending > 0 && iter < 1000);
    bool done = false;
    for (u32 i = 0; i < m_nodes->m_count; i++) {
        if (done)
            break;
        C44F860_Node* n = m_nodes->m_items[i];
        if (n->m_state == 1 && n->m_event > 0) {
            m_sink->Notify(&n->m_event, 0);
            done = true;
        }
    }
    for (u32 i = 0; i < m_nodes->m_count; i++) {
        if (done)
            break;
        C44F860_Node* n = m_nodes->m_items[i];
        done = MissionObjective_ActivateRespawnActions(n);
    }
    return true;
}

struct C43E830_Face { u8 pad[0x10]; u32 m_count; u32* m_idx; u8 pad18[8]; };
struct C43E830_Info { u8 pad[8]; u32 m_faceCount; u8 padc[0xC]; C43E830_Face* m_faces; };
struct C43E830_Mesh { Vector m_verts[32]; Plane m_normals[16]; C43E830_Info* m_info; };
// FUNCTION: PMR 0x0043E830 // PSP: Collisions_Process::DrawOConvexHull(OConvexHull*, Color*)
void Collisions_Process::DrawOConvexHull(const C43E830_Mesh* m, const Color* color)
{
    Vector eye;
    eye = Singleton<Gfx::GFX_Base>::pSingleton->GetCameraPosition();
    for (u32 i = 0; i < m->m_info->m_faceCount; i++) {
        if (eye.Distance(m->m_normals[i]) > 0.0f) {
            Vector cur;
            cur = m->m_verts[m->m_info->m_faces[i].m_idx[m->m_info->m_faces[i].m_count - 1]];
            Vector sum(0.0f, 0.0f, 0.0f, 0.0f);
            Vector prev;
            for (u32 k = 0; k < m->m_info->m_faces[i].m_count; k++) {
                prev = cur;
                cur = m->m_verts[m->m_info->m_faces[i].m_idx[k]];
                Singleton<Gfx::GFX_Base>::pSingleton->Add3DLine(prev, cur, *color);
                sum.x += cur.x;
                sum.y += cur.y;
                sum.z += cur.z;
            }
            sum.x /= (float)m->m_info->m_faces[i].m_count;
            sum.y /= (float)m->m_info->m_faces[i].m_count;
            sum.z /= (float)m->m_info->m_faces[i].m_count;
            prev.x = m->m_normals[i].x * 3.0f + sum.x;
            prev.y = m->m_normals[i].y * 3.0f + sum.y;
            prev.z = m->m_normals[i].z * 3.0f + sum.z;
            Singleton<Gfx::GFX_Base>::pSingleton->Add3DLine(prev, sum, *color);
        }
    }
}

class C43E7F0_Filter { public: virtual void a0(); virtual void a1(); virtual void a2(); virtual u32 GetBits(); };
#if defined(_MSC_VER)
typedef u32 C43E7F0_Vec;
typedef u32 C43E7F0_Info;
#else
typedef const void* C43E7F0_Vec;
typedef void* C43E7F0_Info;
#endif
namespace CollisionLib { class CollisionManager_2 { public: bool RayCollides(C43E7F0_Vec from, C43E7F0_Vec to, C43E7F0_Info a, u32 b, u32 filter); }; }
class Collisions_Process_3 { public: u8 pad[PMR_VIEW_SIZE(0x1C, 0x20)]; C43E7F0_Filter m_filter; u8 pad20[PMR_VIEW_SIZE(0x40 - 0x20, 0x50 - 0x28)]; CollisionLib::CollisionManager_2 m_query; u8 IsTargetInLineOfSight(C43E7F0_Vec from, C43E7F0_Vec to, bool useFilter, u32 filter); };
// FUNCTION: PMR 0x0043E7F0 // PSP: Collisions_Process::IsTargetInLineOfSight(Vector*, Vector*, char, unsigned int)
u8 Collisions_Process_3::IsTargetInLineOfSight(C43E7F0_Vec from, C43E7F0_Vec to, bool useFilter, u32 filter)
{
    if (useFilter)
        filter |= PMR_COLLPART_SLOT3(m_filter, GetBits);
    return !m_query.RayCollides(from, to, 0, 4, filter);
}

// FUNCTION: PMR 0x0044A140
void Motion::SetFromMatrix(const Matrix* m, const Vector* ofs, Gfx::AnimNode* pose)
{
    Quaternion q;
    q.Quaternion_Base::operator=(*m);
    Update((const Vector*)m->m[3], &q, pose, ofs);
}

bool MatrixCache_Free(__w64 unsigned int* data);
struct C449F90_Res { __w64 unsigned int m_owner; };
struct C449F90_Link { u8 pad[4]; u8 m_flags; };
class Motion_17
{
public:
#if defined(_MSC_VER)
    u8 pad[0x10];
    u32 m_10;
    u8 pad14;
    u8 m_15;
    u8 pad16[2];
#else
    u8 pad[PMR_MOTION_SCRIPT];
    __w64 unsigned int m_10;
    u8 pad14;
    u8 m_15;
    u8 pad16[PMR_MOTION_BONES - PMR_MOTION_FLAGS - 2];
#endif
    C449F90_Res* m_res;
    ThingList m_list;
    C449F90_Link* m_link;
    u8 pad2c[PMR_MOTION_BONECTL + PMR_ARRAY_COUNT - PMR_MOTION_BLEND - sizeof(void*)];
    u32 m_44;
    u8 pad48[PMR_MOTION_LOCALCTL - PMR_MOTION_BONECTL - 4];
    u32 m_84;
    u8 pad88[PMR_MOTION_DIFFMODS - PMR_MOTION_LOCALCTL - 4];
    u32 m_bc;
    void Release();
};
// FUNCTION: PMR 0x00449F90 // PSP: Motion::Release()
void Motion_17::Release()
{
    if (m_res) {
        m_list.EmancipateSlavesByType((Matrix*)m_res->m_owner, 0xEF, true);
        MatrixCache_Free((__w64 unsigned int*)m_res);
        m_res = 0;
    }
    if (m_link) {
        m_link->m_flags &= ~1;
        m_link = 0;
    }
    m_list.ReleaseAll();
    m_list.RemoveReleasedThings();
    m_44 = 0;
    m_84 = 0;
    m_bc = 0;
    m_10 = 0;
    m_15 = 0;
}

__w64 unsigned int* MatrixCache_Get(u32 size, __w64 int owner);
struct C4485E0_Range { float m_start, m_end; };
struct C4485E0_Def
{
    u8 pad[PMR_SCRIPTMOTION_MASTER];
    u32* m_boneCount;
    u8 pad14[PMR_SCRIPTMOTION_FLAGS - PMR_SCRIPTMOTION_MASTER - sizeof(void*)];
    u8 m_hasIdle;
    u8 m_hasMove;
    u8 m_loops;
    u8 m_hasExtra;
    C4485E0_Range* m_idle;
    C4485E0_Range* m_move;
    C4485E0_Range* m_extra;
};
struct C4486D0_Link { float m_rate; u8 m_flags; u8 pad5[3]; float m_start; };
class Motion_19
{
public:
    u8 pad[PMR_MOTION_SCRIPT];
    C4485E0_Def* m_def;
    u8 m_loop;
    u8 m_boneCap;
    u8 m_state : 4;
    u8 m_b4 : 1;
    u8 m_b5 : 1;
    u8 m_done : 1;
    u8 m_b7 : 1;
    u8 pad17;
#if defined(_MSC_VER)
    __w64 unsigned int* m_bones;
    u8 pad1c[0x28 - 0x1C];
    C4486D0_Link* m_link;
    u8 pad2c[4];
    union { u32 m_anim; float m_time; };
    float m_prevTime;
    float m_rawTime;
    u8 pad3c[0xF0 - 0x3C];
    u32 m_f0;
#else
    union { u32 m_anim; float m_time; };
    __w64 unsigned int* m_bones;
    u8 pad20[PMR_MOTION_BLEND - PMR_MOTION_SLAVES];
    C4486D0_Link* m_link;
    u8 pad40[PMR_MOTION_TIME2 - PMR_MOTION_SCENE];
    float m_prevTime;
    float m_rawTime;
    u8 pad50[PMR_MOTION_PLAYER - PMR_MOTION_TIME2 - 8];
    __w64 unsigned int m_f0;   // the player
#endif
    void Init();
    u8 Heartbeat_FPS(u8 mode, float speed, u8* wrapped);
};
// FUNCTION: PMR 0x004485E0 // PSP: Motion::Init()
void Motion_19::Init()
{
    m_state = 0;
    C4485E0_Def* def = m_def;
    m_f0 = 0;
    if (!def)
        return;
    if (!def->m_hasIdle) {
        m_state++;
        if (!def->m_hasMove) {
            m_state++;
            if (def->m_hasExtra)
                m_anim = *(u32*)def->m_extra;
        } else {
            m_anim = *(u32*)def->m_move;
        }
    } else {
        m_anim = *(u32*)def->m_idle;
    }
    for (;;) {
        switch (m_state) {
        case 0:
            if (def->m_hasIdle)
                goto done;
            m_state = 1;
        case 1:
            if (def->m_hasMove)
                goto done;
            m_state = 2;
        case 2:
            if (def->m_hasExtra)
                goto done;
            m_state = 0;
        }
    }
done:
    m_loop = 0;
    u32* count = def->m_boneCount;
    if (m_boneCap < *count) {
        if (m_boneCap)
            MatrixCache_Free(m_bones);
        m_bones = MatrixCache_Get(*count, (__w64 int)this);
        m_boneCap = (u8)*count;
    }
    ((Motion*)this)->ReleaseSlavesByType(0xFF);
}

// FUNCTION: PMR 0x004486D0 // PSP: Motion::Heartbeat_FPS(unsigned char, float, char*)
u8 Motion_19::Heartbeat_FPS(u8 mode, float speed, u8* wrapped)
{
    bool hit = false;
    float start = 0.0f;
    float end = 0.0f;
    float over = -1.0f;
    u8 hitFlag = 0;
    u8 result = 0;
    C4486D0_Link* l = m_link;
    if (l && speed > 0.0f && (m_time - l->m_start) / (speed * l->m_rate) > 1.0f) {
        l->m_flags &= ~1;
        m_link = 0;
    }
    m_done = 0;
    float now = m_time;
    float prev = now;
    C4485E0_Range* r;
    switch (m_state) {
    case 0: r = m_def->m_idle; start = r->m_start; end = r->m_end; break;
    case 1: r = m_def->m_move; start = r->m_start; end = r->m_end; break;
    case 2: r = m_def->m_extra; start = r->m_start; end = r->m_end; break;
    }
    now += g_fDeltaTimeSec * speed;
    float t = now;
    if (now > end) {
        over = now - end;
        if (m_state == 1 && (!m_def->m_loops || m_loop < m_def->m_loops))
            now = start;
        else
            now = end;
        hit = true;
        hitFlag = 1;
    }
    m_time = now;
    *(u32*)&m_prevTime = *(u32*)&prev;
    m_rawTime = t;
    u8 old = m_state;
    switch (m_state) {
    case 0:
        if (hit) {
            if (m_def->m_hasMove & (mode > 0))
                m_state = 1;
            else if (m_def->m_hasExtra & (mode > 1))
                m_state = 2;
            else {
                m_done = 1;
                result = 1;
            }
        }
        break;
    case 1:
        m_loop += hit;
        if (m_def->m_loops && m_loop >= m_def->m_loops) {
            m_loop = m_def->m_loops;
            if (m_def->m_hasExtra & (mode > 1))
                m_state = 2;
            else {
                m_time = m_def->m_move->m_end;
                m_done = 1;
                result = 1;
            }
        }
        break;
    case 2:
        if (hit) {
            m_done = 1;
            result = 1;
        }
        break;
    }
    if (m_state != old) {
        switch (m_state) {
        case 0: m_time = over + m_def->m_idle->m_start; break;
        case 1: m_time = over + m_def->m_move->m_start; break;
        case 2: m_time = over + m_def->m_extra->m_start; break;
        }
    }
    if (wrapped)
        *wrapped = hitFlag;
    return result;
}

struct __declspec(align(16)) C43F290_RayHit { u8 pad[PMR_VIEW_SIZE(0x30, 0x50)]; Vector m_pos; Vector m_normal; u8 pad50[0x40]; };
struct C43F290_Hit { u8 pad[PMR_VIEW_SIZE(0x30, 0x50)]; Vector m_pos; Plane m_normal; u8 pad50[0x10]; __w64 unsigned int m_material; };
struct C43F290_Ball { float m_radius; u8 pad4[0xC]; Vector m_center; };
struct C43F290_Balls { u32 m_count; C43F290_Ball* m_items; };
struct C43F290_Shape
{
    u8 pad[0xC];
    u8 m_type;
    u8 padd[3];
    void* m_mesh;
    void* m_capsule;
    void* m_box;
    u8 pad1c[PMR_VIEW_SIZE(0x2C - 0x1C, 0x18)];
    __w64 unsigned int m_material;
};
#if !defined(_MSC_VER) && __SIZEOF_POINTER__ == 8
static_assert(sizeof(C43F290_RayHit) == PMR_SIZEOF_CollisionInfo && __builtin_offsetof(C43F290_RayHit, m_pos) == 0x50
              && __builtin_offsetof(C43F290_Hit, m_pos) == 0x50 && __builtin_offsetof(C43F290_Hit, m_material) == 0x80
              && __builtin_offsetof(C43F290_Shape, m_material) == 0x40, "C43F290 views: CollisionInfo / Script_Physical_Properties natively");
#endif
float RayBSPTest(const Vector* from, const Vector* to, void* capsule, float maxDist, C43F290_RayHit* out);
bool Ray_Vs_Sphere(const Vector* from, const Vector* to, float* t, const Vector* sphere, C43F290_Hit* hit);
// FUNCTION: PMR 0x0043F290 // PSP: Collisions_Process::PhysicalProperties_CollideWithRay(Script_Physical_Properties*, Matrix*, Vector*, Vector*, float, CollisionLib::CollisionInfo*)
float Collisions_Process::PhysicalProperties_CollideWithRay(C43F290_Shape* s, const Matrix* m, const Vector* from, const Vector* to, float maxDist, C43F290_Hit* hit)
{
    float best = maxDist;
    C43F290_RayHit out;
    switch (s->m_type) {
    case 0: {
        void* mesh = s->m_mesh;
        Vector lfrom;
        lfrom.InvTransform(*from, *m);
        Vector lto;
        lto.InvTransformOrientation(*to, *m);
        float t = maxDist;
        Collisions_Process::RayBoxTest(&lfrom, &lto, mesh, &t, &out);
        best = t;
        if (hit && t < maxDist) {
            hit->m_pos.Transform(out.m_pos, *m);
            Vector n;
            n = out.m_normal;
            Vector wn;
            wn.TransformOrientation(n, *m);
            hit->m_normal(wn, 1.0f);
            hit->m_material = s->m_material;
        }
        break;
    }
    case 2:
        RaySphereTest(from, to, (const Vector*)m->m[3], PMR_SPHERE_RADIUS(s->m_box), &best, hit);
        if (hit)
            hit->m_material = s->m_material;
        break;
    case 7: {
        C43F290_Balls* l = (C43F290_Balls*)s->m_mesh;
        for (u32 i = 0; i < l->m_count; i++) {
            C43F290_Ball* b = &l->m_items[i];
            Vector c;
            c.Transform(b->m_center, *m);
            float r = b->m_radius;
            Vector sphere;
            sphere = c;
            sphere.w = r;
            bool r2 = Ray_Vs_Sphere(from, to, &best, &sphere, hit);
            if (hit && r2)
                hit->m_material = s->m_material;
        }
        return best;
    }
    case 8: {
        void* capsule = s->m_capsule;
        Vector lfrom;
        lfrom.InvTransform(*from, *m);
        Vector lto;
        lto.InvTransformOrientation(*to, *m);
        best = RayBSPTest(&lfrom, &lto, capsule, maxDist, &out);
        if (hit && best < maxDist) {
            Vector n;
            n = out.m_normal;
            hit->m_pos.Transform(out.m_pos, *m);
            Vector wn;
            wn.TransformOrientation(n, *m);
            hit->m_normal(wn, 1.0f);
            hit->m_material = s->m_material;
        }
        break;
    }
    }
    return best;
}

float SphereBSPTest(const Vector* from, u32 radius, const Vector* to, void* capsule, float maxDist, C43F290_RayHit* out);
// FUNCTION: PMR 0x0043E550 // PSP: Collisions_Process::PhysicalProperties_CollideWithSphere(Script_Physical_Properties*, Matrix*, Vector*, float, Vector*, float, CollisionLib::CollisionInfo*)
float Collisions_Process::PhysicalProperties_CollideWithSphere(C43F290_Shape* s, const Matrix* m, const Vector* from, C43E550_Radius radius, const Vector* to, float maxDist, C43F290_Hit* hit)
{
    float best = maxDist;
    C43F290_RayHit out;
    switch (s->m_type) {
    case 0: {
        void* mesh = s->m_mesh;
        Vector lfrom;
        lfrom.InvTransform(*from, *m);
        Vector lto;
        lto.InvTransformOrientation(*to, *m);
        best = SphereBoxTest(&lfrom, &lto, radius, mesh, maxDist, &out);
        if (hit && best < maxDist) {
            Vector n;
            n = out.m_normal;
            hit->m_pos.Transform(out.m_pos, *m);
            Vector wn;
            wn.TransformOrientation(n, *m);
            hit->m_normal(wn, 1.0f);
            hit->m_material = s->m_material;
            return best;
        }
        break;
    }
    case 2:
        RaySphereTest(from, to, (const Vector*)m->m[3], PMR_SPHERE_RADIUS(s->m_box), &best, hit);
        if (hit)
            hit->m_material = s->m_material;
        break;
    case 7: {
        C43F290_Balls* l = (C43F290_Balls*)s->m_mesh;
        for (u32 i = 0; i < l->m_count; i++) {
            C43F290_Ball* b = &l->m_items[i];
            Vector c;
            c.Transform(b->m_center, *m);
            float r = b->m_radius;
            Vector sphere;
            sphere = c;
            sphere.w = r;
            bool r2 = Ray_Vs_Sphere(from, to, &best, &sphere, hit);
            if (hit && r2)
                hit->m_material = s->m_material;
        }
        return best;
    }
    case 8: {
        void* capsule = s->m_capsule;
        Vector lfrom;
        lfrom.InvTransform(*from, *m);
        Vector lto;
        lto.InvTransformOrientation(*to, *m);
#if defined(_MSC_VER)
        best = SphereBSPTest(&lfrom, radius, &lto, capsule, maxDist, &out);
#else
        best = SphereBSPTest(&lfrom, __builtin_bit_cast(u32, radius), &lto, capsule, maxDist, &out);
#endif
        if (hit && best < maxDist) {
            Vector n;
            n = out.m_normal;
            hit->m_pos.Transform(out.m_pos, *m);
            Vector wn;
            wn.TransformOrientation(n, *m);
            hit->m_normal(wn, 1.0f);
            hit->m_material = s->m_material;
        }
        break;
    }
    }
    return best;
}

// Motion instance setup from a definition: segment records (direction and length between consecutive bones of
// the pose), flags and the initial pose (identity rotation).
struct C449910_Seg { Vector m_0; Vector m_delta; float m_len; u32 m_id; u8 pad28[8]; };
struct C449910_Src { u8 pad[PMR_SCRIPTMOTION_MASTER]; u32* m_boneCount; };
struct C449910_Info
{
    u8* m_owner;
    u32* m_ids;
    u8 m_closed;
    u8 m_mode;
    u8 pada[6];
    u32 m_10;
    u8 pad14[0xC];
    Vector m_20;
    u32 m_30;
    u8 pad34[0xC];
    u32 m_40, m_44;
};
class Motion_21
{
public:
    u8 pad[PMR_MOTION_SCRIPT];
    C449910_Src* m_def;
    u8 m_14;
    u8 m_boneCap;
    u8 pad16[PMR_MOTION_BONES - PMR_MOTION_FLAGS - 2];
    Matrix** m_bones;
    u8 pad1c[PMR_SIZEOF_Motion - PMR_MOTION_BONES - sizeof(void*)];
    C449910_Seg m_segs[8];
    Vector m_280;
    u32 m_290;
    u8 pad294[0xC];
    Vector m_2a0;
    u32 m_2b0;
    u8 pad2b4[0xC];
    u8* m_owner;
    u32 m_closed : 1;
    u32 m_mode : 2;
    u32 m_2c8, m_2cc;
    Matrix* GetBone(u32 i)
    {
        if (m_bones && i < m_boneCap)
            return &(*m_bones)[i];
        return 0;
    }
    void Update(const Vector* pos, const Quaternion* rot, Gfx::AnimNode* pose, const Vector* ofs);
    void Init(C449910_Src* def, C449910_Info* info);
};
// FUNCTION: PMR 0x00449910
void Motion_21::Init(C449910_Src* def, C449910_Info* info)
{
    m_def = def;
#if defined(_MSC_VER)
    ((Motion*)this)->Init();
#else
    ((Motion_19*)this)->Init();
#endif
    u32* count = def->m_boneCount;
    u32 i;
    for (i = 0; i < *count; i++) {
        m_segs[i].m_0 = Vector_Base::m_zero;
        m_segs[i].m_id = info->m_ids[i];
    }
    if (info->m_closed) {
        m_closed = 1;
        m_segs[*count].m_0 = Vector_Base::m_zero;
        m_segs[*count].m_id = 0;
    }
    m_owner = info->m_owner;
    m_mode = info->m_mode;
    m_290 = info->m_10;
    m_2a0 = info->m_20;
    m_2b0 = info->m_30;
    m_2c8 = info->m_40;
    m_2cc = info->m_44;
    Quaternion q(0.0f, 0.0f, 0.0f, 1.0f);
    Update((const Vector*)(m_owner + 0x30), &q, 0, 0);
    for (i = 1; i < *count; i++) {
        m_segs[i].m_delta.x = GetBone(i)->m[3][0] - GetBone(i - 1)->m[3][0];
        m_segs[i].m_delta.y = GetBone(i)->m[3][1] - GetBone(i - 1)->m[3][1];
        m_segs[i].m_delta.z = GetBone(i)->m[3][2] - GetBone(i - 1)->m[3][2];
        m_segs[i].m_len = m_segs[i].m_delta.Magnitude();
    }
    if (m_closed) {
        m_segs[*count].m_delta = m_segs[*count - 1].m_delta;
        m_segs[*count].m_len = m_segs[*count - 1].m_len;
        m_280 = *(const Vector*)GetBone(*count - 1)->m[3];
    }
}

struct C449CA0_Skin { sbi::Shape::Header* m_mesh; u16 m_bone; u16 pad6; };
struct C449CA0_Lod { __w64 unsigned int m_0; u32 m_meshCount; sbi::Shape::Header** m_meshes; u32 m_skinCount; C449CA0_Skin* m_skins; };
#if defined(__LP64__) || defined(_WIN64)
static_assert(__builtin_offsetof(C449CA0_Lod, m_meshCount) == 8 && __builtin_offsetof(C449CA0_Lod, m_meshes) == 0x10
              && __builtin_offsetof(C449CA0_Lod, m_skinCount) == 0x18 && __builtin_offsetof(C449CA0_Lod, m_skins) == 0x20
              && sizeof(C449CA0_Skin) == 0x10, "C449CA0_Lod: Script_MotionModelSet natively");
#endif
struct C449CA0_Def
{
    u8 pad[PMR_SCRIPTMOTION_MODELS];
    C449CA0_Lod* m_lod;
    u8 padc[PMR_SCRIPTMOTION_MASTER - PMR_SCRIPTMOTION_MODELS - sizeof(void*)];
    u32* m_info;
    u32 m_meshCount;
    sbi::Shape::Header** m_meshes;
    u32 m_skinCount;
    C449CA0_Skin* m_skins;
};
class Motion_23
{
public:
    u8 pad[PMR_MOTION_SCRIPT];
    C449CA0_Def* m_def;
    u8 pad14[PMR_MOTION_BONES - PMR_MOTION_FLAGS];
    Gfx::AnimFrame* m_bones;
    void Update(const Vector* pos, const Quaternion* rot, Gfx::AnimNode* pose, const Vector* ofs);
    void Draw2(const Matrix* m, Gfx::AnimFrame* pose);
};
// FUNCTION: PMR 0x00449CA0 // PSP: Motion::Draw2(Matrix*, Gfx::AnimFrame*)
void Motion_23::Draw2(const Matrix* m, Gfx::AnimFrame* pose)
{
    u32* info = m_def->m_info;
    Gfx::AnimFrame* bones = m_bones;
    u32 i;
    Matrix w;
    if (!bones) {
        Gfx::AnimNode verts[64];
        ((Motion*)this)->Upload(verts);
        Quaternion q;
        q.Quaternion_Base::operator=(*m);
        Update((const Vector*)m->m[3], &q, verts, 0);
        if (m_def->m_lod) {
            for (i = 0; i < m_def->m_lod->m_meshCount; i++)
                Singleton<Gfx::GFX_Base>::pSingleton->DrawAnimShapeAux(*m_def->m_lod->m_meshes[i], pose, *info, Matrix_Base::m_identity);
            for (i = 0; i < m_def->m_lod->m_skinCount; i++) {
                sbi::Shape::Header* mesh = m_def->m_lod->m_skins[i].m_mesh;
                Singleton<Gfx::GFX_Base>::pSingleton->DrawShape(*mesh, pose->m_matrices[m_def->m_lod->m_skins[i].m_bone], Set<Gfx::ViewIndex>(0xFFFFFFFF));
            }
        } else {
            for (i = 0; i < m_def->m_meshCount; i++)
                Singleton<Gfx::GFX_Base>::pSingleton->DrawAnimShapeAux(*m_def->m_meshes[i], pose, *info, Matrix_Base::m_identity);
            for (i = 0; i < m_def->m_skinCount; i++) {
                sbi::Shape::Header* mesh = m_def->m_skins[i].m_mesh;
                Singleton<Gfx::GFX_Base>::pSingleton->DrawShape(*mesh, pose->m_matrices[m_def->m_skins[i].m_bone], Set<Gfx::ViewIndex>(0xFFFFFFFF));
            }
        }
    } else {
        if (m_def->m_lod) {
            for (i = 0; i < m_def->m_lod->m_meshCount; i++)
                Singleton<Gfx::GFX_Base>::pSingleton->DrawAnimShapeAux(*m_def->m_lod->m_meshes[i], bones, *info, *m);
            for (i = 0; i < m_def->m_lod->m_skinCount; i++) {
                sbi::Shape::Header* mesh = m_def->m_lod->m_skins[i].m_mesh;
                w.Multiply(bones->m_matrices[m_def->m_lod->m_skins[i].m_bone], *m);
                Singleton<Gfx::GFX_Base>::pSingleton->DrawShape(*mesh, w, Set<Gfx::ViewIndex>(0xFFFFFFFF));
            }
        } else {
            for (i = 0; i < m_def->m_meshCount; i++)
                Singleton<Gfx::GFX_Base>::pSingleton->DrawAnimShapeAux(*m_def->m_meshes[i], bones, *info, *m);
            for (i = 0; i < m_def->m_skinCount; i++) {
                sbi::Shape::Header* mesh = m_def->m_skins[i].m_mesh;
                w.Multiply(bones->m_matrices[m_def->m_skins[i].m_bone], *m);
                Singleton<Gfx::GFX_Base>::pSingleton->DrawShape(*mesh, w, Set<Gfx::ViewIndex>(0xFFFFFFFF));
            }
        }
    }
    ((Motion*)this)->Refresh();
}

struct C44A2A0_Range { u8 pad[0x14]; float m_minPitch; float m_maxPitch; float m_minYaw; float m_maxYaw; };
#if defined(_MSC_VER)
typedef int C4B3A10_C;
#else
typedef float C4B3A10_C;
#endif
float BlendValue(float diff, float rate, float a, float b, C4B3A10_C c, float eps);
inline float C44A2A0_Clamp(float v, float lo, float hi) { return v >= hi ? hi : (v <= lo ? lo : v); }
class AimingNodeController
{
public:
    virtual bool Apply(Matrix& matrix);
    u8 pad4[0xC - 4];
    float m_rate;
    u8 pad10[8];
    float m_curPitch;
    float m_curYaw;
    u8 pad20[4];
    float m_pitch;
    float m_yaw;
    u8 pad2c[PMR_VIEW_SIZE(0x40 - 0x2C, 0x20)];
    C44A2A0_Range* m_range;
    void CalculateAngles(const Matrix& m);
};
// FUNCTION: PMR 0x0044A2A0 // PSP: AimingNodeController::Apply(Matrix&)
bool AimingNodeController::Apply(Matrix& matrix)
{
    Matrix* m = &matrix;
    CalculateAngles(*m);
    float pitch = C44A2A0_Clamp(m_pitch, m_range->m_minPitch, m_range->m_maxPitch);
    float yaw = C44A2A0_Clamp(m_yaw, m_range->m_minYaw, m_range->m_maxYaw);
    if (m_rate == 0.0f) {
        m_curPitch = pitch;
        m_curYaw = yaw;
    } else {
        if (*(u32*)&m_range->m_minPitch == 0xC3340000 && *(u32*)&m_range->m_maxPitch == 0x43340000) {
            if (m_curPitch > 0.0f && pitch < 0.0f && fabsf(m_curPitch - pitch) > 180.0f)
                pitch += 360.0f;
            else if (m_curPitch < 0.0f && pitch > 0.0f && fabsf(m_curPitch - pitch) > 180.0f)
                pitch = -180.0f - (180.0f - pitch);
        }
        m_curPitch += BlendValue(m_curPitch - pitch, m_rate, 10.0f, 4.0f, 0, 0.0001f);
        if (m_curPitch > 180.0f)
            m_curPitch = m_curPitch - 180.0f - 180.0f;
        else if (m_curPitch < -180.0f)
            m_curPitch = 180.0f + (m_curPitch + 180.0f);
        if (*(u32*)&m_range->m_minYaw == 0xC3340000 && *(u32*)&m_range->m_maxYaw == 0x43340000) {
            if (m_curYaw > 0.0f && yaw < 0.0f && fabsf(m_curYaw - yaw) > 180.0f)
                yaw += 360.0f;
            else if (m_curYaw < 0.0f && yaw > 0.0f && fabsf(m_curYaw - yaw) > 180.0f)
                yaw = -180.0f - (180.0f - yaw);
        }
        m_curYaw += BlendValue(m_curYaw - yaw, m_rate, 10.0f, 4.0f, 0, 0.0001f);
        if (m_curYaw > 180.0f)
            m_curYaw = m_curYaw - 180.0f - 180.0f;
        else if (m_curYaw < -180.0f)
            m_curYaw = 180.0f + (m_curYaw + 180.0f);
    }
    Quaternion qy;
    qy(*(const Vector*)m->m[1], m_curYaw * 0.017453292f);
    Quaternion qm;
    qm.Quaternion_Base::operator=(*m);
    qy *= qm;
    m->FromQuaternion_(qy, 1.0f);
    Quaternion qp;
    qp(*(const Vector*)m->m[0], m_curPitch * 0.017453292f);
    qp *= qy;
    m->FromQuaternion_(qp, 1.0f);
    return true;
}

#if !defined(_MSC_VER)
#include <stddef.h>
#include "pmr/PackRecords_Course.h"
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(Session, m_gate) == PMR_NETPROC_SESSION && offsetof(EngineProcesses, m_session) == 0xE8,
              "the network session view (pmr/NetworkProcessView.h; the table's 32-bit +0x74 at 2X)");
static_assert(offsetof(World_Process, m_2c) == offsetof(World_Process_4, m_list), "World_Process_4::m_list");
static_assert(offsetof(World_Process, m_2c) == offsetof(World_Process_5, m_inst), "World_Process_5::m_inst");
static_assert(offsetof(World_Process, m_30) == offsetof(World_Process_5, m_dirty), "World_Process_5::m_dirty");
static_assert(offsetof(World_Process, m_2c) == offsetof(World_Process_7, m_table), "World_Process_7::m_table");
static_assert(sizeof(C4432D0_Node) == sizeof(NavPoint) && offsetof(C4432D0_Node, m_c) == offsetof(NavPoint, m_4) + 8 && offsetof(C4432D0_Node, m_pos) == offsetof(NavPoint, m_pos)
              && offsetof(C4432D0_Node, m_linkCount) == offsetof(NavPoint, m_outCount) && offsetof(C4432D0_Node, m_linkCosts) == offsetof(NavPoint, m_outDist)
              && offsetof(C4432D0_Node, m_links) == offsetof(NavPoint, m_out) && offsetof(C4432D0_Node, m_chance) == offsetof(NavPoint, m_4a) + 2
              && offsetof(C4432D0_Node, m_flags) == offsetof(NavPoint, m_flags) && offsetof(C4432D0_Node, m_5c) == offsetof(NavPoint, m_5c)
              && offsetof(C4432D0_Node, m_next) == offsetof(NavPoint, m_next) && offsetof(C4432D0_Node, m_cost) == offsetof(NavPoint, m_64)
              && offsetof(C4432D0_Node, m_total) == offsetof(NavPoint, m_64) + 8 && offsetof(NavPoint, m_5c) + sizeof(void*) <= offsetof(NavPoint, m_next),
              "C4432D0_Node: NavPoint (pmr/PackRecords_Course.h)");
static_assert(offsetof(C4432D0, m_set) == PMR_NAVPROC_HOLDER && offsetof(C4432D0, m_allEnabled) == PMR_NAVPROC_HOLDER + sizeof(void*)
              && offsetof(C4432D0, m_open) == PMR_NAVPROC_OPEN && offsetof(C4432D0, m_closed) == PMR_NAVPROC_CLOSED, "C4432D0: NavPoints_Process");
static_assert(offsetof(C443190, m_head) == PMR_NAVPROC_CLOSED && offsetof(C443190_Node, m_flags) == offsetof(NavPoint, m_flags)
              && offsetof(C443190_Node, m_next) == offsetof(NavPoint, m_5c) && offsetof(C443190_Node, m_60) == offsetof(NavPoint, m_next)
              && offsetof(C442FD0_Node, m_next) == offsetof(NavPoint, m_5c), "C443190 / C442FD0: NavPoints_Process, NavPoint");
static_assert(offsetof(World_Process, m_2c) == offsetof(C44A980, m_ptr) && offsetof(WorldData, m_collisionGrid) == offsetof(C44A980_T, m_frame), "C44A980: World_Process::m_2c, WorldData::m_collisionGrid");
static_assert(sizeof(WorldPickup) == sizeof(WGX_TileCritter) && offsetof(WorldPickup, m_state) == offsetof(WGX_TileCritter, m_state) && offsetof(WorldPickup, m_obj) == offsetof(WGX_TileCritter, m_script)
              && offsetof(WorldPickup, m_enabled) == offsetof(WGX_TileCritter, m_44) + 8 && offsetof(WorldPickup, m_timer) == offsetof(WGX_TileCritter, m_44) + 0x14, "WorldPickup: WGX_TileCritter");
static_assert(offsetof(World_Process, m_active) == offsetof(World_Process_6, m_enabled), "World_Process_6::m_enabled");
static_assert(offsetof(World_Process, m_mgr) == offsetof(World_Process_6, m_24), "World_Process_6::m_24");
static_assert(offsetof(World_Process, m_scene) == offsetof(World_Process_6, m_owner), "World_Process_6::m_owner");
static_assert(offsetof(World_Process, m_2c) == offsetof(World_Process_6, m_2c), "World_Process_6::m_2c");
static_assert(offsetof(World_Process, m_active) == offsetof(World_Process_8, m_active), "World_Process_8::m_active");
static_assert(offsetof(WorldPickup, m_obj) == offsetof(WGX_TileCritter, m_script)
              && sizeof(WorldPickup) == sizeof(WGX_TileCritter), "WorldPickup / WorldPickupObj: WGX_TileCritter / Script_Critter");
static_assert(offsetof(WorldCam, m_rot) + sizeof(Matrix) == offsetof(CameraStack, m_e0), "WorldCam: CameraStack::m_matrix");
static_assert(offsetof(World_Process, m_30) == offsetof(C44A780, m_count), "C44A780::m_count (World_Process::m_30)");
static_assert(offsetof(World_Process, m_4c) == PMR_WORLD_RUNNING, "World_Process::m_4c (pmr/ViewSize.h; State_Game.cpp's views)");
static_assert(offsetof(World_Process, m_ids) == offsetof(World_Process_8, m_ids), "World_Process_8::m_ids");
static_assert(offsetof(World_Process, m_cc) == offsetof(World_Process_8, m_count), "World_Process_8::m_count");
static_assert(offsetof(World_Process, m_zone) == offsetof(World_Process_7, m_cond), "World_Process_7::m_cond");
static_assert(sizeof(void*) != 8 || (sizeof(World_Process) == 0x108 && offsetof(World_Process, m_34) == 0x50 && offsetof(World_Process, m_3c) == 0x60), "native World_Process (Game.cpp's member, r11_gs.cpp's view)");
static_assert(offsetof(WorldData, m_collisionGrid) == offsetof(C44A730_Inst, m_def), "WorldData::m_collisionGrid");
static_assert(offsetof(WorldData, m_numTileLists) == offsetof(C44AA50_List, m_count), "WorldData::m_numTileLists");
static_assert(offsetof(WorldData, m_tileLists) == offsetof(C44AA50_List, m_entries), "WorldData::m_tileLists");
static_assert(sizeof(WGX_TileList) == sizeof(C44AA50_Entry) && offsetof(WGX_TileList, m_data) == offsetof(C44AA50_Entry, m_c), "WGX_TileList");
static_assert(offsetof(CollisionLib::CollisionGrid, m_polyCount) == offsetof(C44A730_Def, m_numSlots), "CollisionGrid::m_polyCount");
static_assert(offsetof(CollisionLib::CollisionGrid, m_polys) == offsetof(C44A730_Def, m_slots), "CollisionGrid::m_polys");
static_assert(offsetof(CollisionLib::CollisionGrid, m_mode) == offsetof(C44A730_Def, m_locked), "CollisionGrid::m_mode");
static_assert(sizeof(CollisionLib::CDPoly) == sizeof(C44A730_Slot) && offsetof(CollisionLib::CDPoly, m_stamp) == offsetof(C44A730_Slot, m_count), "CDPoly");
static_assert(offsetof(EngineProcesses, m_net) == offsetof(C44C1F0_Owner, m_target), "EngineProcesses::m_net");
static_assert(offsetof(EngineProcesses, m_spawn) == offsetof(C44C1F0_Owner, m_ptr), "EngineProcesses::m_spawn");
static_assert(offsetof(World_Process, m_scene) == offsetof(World_Process_3, m_owner) && offsetof(World_Process, m_2c) == offsetof(World_Process_3, m_target)
              && offsetof(EngineProcesses, m_spawn) == offsetof(C44C250_Owner, m_inner) && offsetof(ThingManager_Process, m_pCollisions) == PMR_THINGMANAGER_COLLISIONS,
              "World_SetCollisionGrid's views (round 51 p19)");
#pragma clang diagnostic pop
#endif

#if !defined(_MSC_VER)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(Motion_2, m_owner) == PMR_MOTION_SCRIPT && offsetof(Motion_3, m_14) == PMR_MOTION_FLAGS
              && offsetof(Motion_5, m_current) == PMR_MOTION_SCRIPT && offsetof(Motion_6, m_target) == PMR_MOTION_SCRIPT
              && offsetof(Motion_4, m_flags) == PMR_MOTION_FLAGS + 2 && offsetof(Motion_4, m_18) == PMR_MOTION_BONES
              && offsetof(Motion_4, m_e0) == PMR_MOTION_SCALE && offsetof(Motion_7, m_time) == PMR_MOTION_TIME
              && offsetof(Motion_8, m_table) == PMR_MOTION_BONES && offsetof(Motion_8, m_head) == PMR_MOTION_SLAVES + 8
              && offsetof(Motion_8, m_2c) == PMR_MOTION_SCENE && offsetof(C447D30, m_head) == PMR_MOTION_SLAVES + 8
              && offsetof(C448B60, m_bc) == PMR_MOTION_DIFFMODS + PMR_ARRAY_COUNT && offsetof(C4481A0, m_scale) == PMR_MOTION_SCALE,
              "Motion views (pmr/MotionView.h)");
static_assert(offsetof(Motion_10, m_30) == PMR_MOTION_TIME && offsetof(Motion_10, m_user) == PMR_MOTION_SLAVES
              && offsetof(Motion_10, m_collisions) == PMR_MOTION_SCENE && offsetof(Motion_10, m_range) == PMR_MOTION_TIME2
              && offsetof(Motion_10, m_pPlayer) == PMR_MOTION_PLAYER && offsetof(Motion_11, m_30) == PMR_MOTION_TIME
              && offsetof(Motion_11, m_18) == PMR_MOTION_BONES && offsetof(Motion_11, m_seg) == PMR_MOTION_BLEND
              && offsetof(Motion_11, m_scene) == PMR_MOTION_SCENE && offsetof(Motion_12, m_list) == PMR_MOTION_SLAVES
              && offsetof(Motion_12, m_2c) == PMR_MOTION_SCENE && offsetof(Motion_14, m_table) == PMR_MOTION_BONES
              && offsetof(Motion_15, m_flags) == PMR_MOTION_FLAGS + 2 && offsetof(Motion_15, m_world) == PMR_MOTION_SCENE,
              "Motion views (pmr/MotionView.h)");
static_assert(offsetof(Motion_17, m_15) == PMR_MOTION_FLAGS + 1 && offsetof(Motion_17, m_res) == PMR_MOTION_BONES
              && offsetof(Motion_17, m_list) == PMR_MOTION_SLAVES && offsetof(Motion_17, m_link) == PMR_MOTION_BLEND
              && offsetof(Motion_17, m_44) == PMR_MOTION_BONECTL + PMR_ARRAY_COUNT && offsetof(Motion_17, m_84) == PMR_MOTION_LOCALCTL + PMR_ARRAY_COUNT
              && offsetof(Motion_17, m_bc) == PMR_MOTION_DIFFMODS + PMR_ARRAY_COUNT && offsetof(Motion_19, m_time) == PMR_MOTION_TIME
              && offsetof(Motion_19, m_bones) == PMR_MOTION_BONES && offsetof(Motion_19, m_link) == PMR_MOTION_BLEND
              && offsetof(Motion_19, m_prevTime) == PMR_MOTION_TIME2 && offsetof(Motion_19, m_f0) == PMR_MOTION_PLAYER
              && offsetof(Motion_21, m_bones) == PMR_MOTION_BONES && offsetof(Motion_21, m_segs) == PMR_SIZEOF_Motion
              && offsetof(Motion_23, m_bones) == PMR_MOTION_BONES,
              "Motion views (pmr/MotionView.h)");
static_assert(offsetof(C4485E0_Def, m_hasIdle) == PMR_SCRIPTMOTION_FLAGS && offsetof(C4485E0_Def, m_idle) == 0x68
              && offsetof(C44A6B0_T, m_28) == PMR_SCRIPTMOTION_SLAVES && offsetof(C4488F0_Model, m_base) == PMR_SCRIPTMOTION_MASTER
              && offsetof(C449CA0_Def, m_meshes) == 0x30 && offsetof(C449CA0_Def, m_skins) == 0x40,
              "Script_Motion views (pmr/PackRecords_Thing.h)");
#pragma clang diagnostic pop
#endif
#if !defined(_MSC_VER)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(NavPoints_Process, m_ptr) == PMR_NAVPROC_HOLDER && offsetof(NavPoints_Process_2, m_value) == PMR_NAVPROC_2D
              && offsetof(NavPoints_Process_3, m_list) == PMR_NAVPROC_HOLDER && offsetof(NavPoints_Process_5, m_list) == PMR_NAVPROC_HOLDER
              && offsetof(NavPoints_Process_6, m_world) == PMR_NAVPROC_1C && offsetof(NavPoints_Process_6, m_nodes) == PMR_NAVPROC_HOLDER
              && offsetof(NavPoints_Process_6, m_measure) == PMR_NAVPROC_40 && offsetof(NavPoints_Process_6, m_visited) == PMR_NAVPROC_VISITED
              && offsetof(C442E50, m_list) == PMR_NAVPROC_HOLDER && offsetof(C442E50, m_items) == PMR_NAVPROC_HANDLES
              && offsetof(NavPoints_Process_6, m_maxDepth) == PMR_NAVPROC_148 && offsetof(C442F00_T, m_value) == 8
              && sizeof(C443940_Node) == PMR_SIZEOF_NavPoint && offsetof(C443940_Node, m_out) == 0x40 && offsetof(C443940_Node, m_in) == 0x50
              && offsetof(C443940_Node, m_flags) == 0x5C && offsetof(C443940_Node, m_dist) == 0x8C && offsetof(C443940_Node, m_depth) == 0x94
              && offsetof(C443940_World, m_sight) == PMR_COLLISIONS_MANAGER, "NavPoints_Process views (pmr/ViewSize.h)");
#pragma clang diagnostic pop
#endif

#if !defined(_MSC_VER) && __SIZEOF_POINTER__ == 8
static_assert(__builtin_offsetof(RailCamera, m_track) == 0x68 && __builtin_offsetof(RailCamera, m_segment) == 0x74
    && __builtin_offsetof(OrbitCamera, m_target) == 0x70 && __builtin_offsetof(OrbitCamera, m_angle) == 0x80
    && __builtin_offsetof(C44E450_Cam, m_track) == 0x68 && sizeof(C44E450_Cam) == 0x80, "unit_00440000.cpp's camera views");
#endif
