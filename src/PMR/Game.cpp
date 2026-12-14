#define PMR_ARRAYTEMPLATE_FILE "..\\..\\..\\..\\BSLibs\\Engine\\Utilities/ArrayTemplate.h"
#include "pmr/types.h"
#include "pmr/Process_Base.h"
#include "pmr/SignalConnection.h"
#include "pmr/sbinet_slots.h"
#include "pmr/NetTypeLib.h"
#include "pmr/NetSource.h"
#include "pmr/NetInstance.h"
#include "pmr/NetworkProcessSlot.h"
#include "pmr/NetTypes_Game.h"
#include "pmr/NetStateManager.h"
#include "pmr/Thing_Base.h"
#include "pmr/GhostKartData.h"
#include "pmr/ThingSource_Base.h"
#include "pmr/StateManager.h"
#include "pmr/ViewSize.h"

class Player_Base;
#define PMR_STATE_OVERRIDES \
    bool Initialize(StateManager* sm, State_Base* prev); bool Heartbeat(StateManager* sm, char* done); bool Shutdown(StateManager* sm, State_Base* next);
struct State_ProgressionManager : State_Base { State_ProgressionManager(); PMR_STATE_OVERRIDES u8 m_28[0x130 - 0x28 + (sizeof(void*) == 8 ? 0xc8 : 0)]; };
struct State_Game : State_Base { State_Game(); ~State_Game(); PMR_STATE_OVERRIDES u8 m_28[0x220 - 0x28 + (sizeof(void*) == 8 ? 0x100 : 0)]; };
struct State_Movie : State_Base { State_Movie(); PMR_STATE_OVERRIDES u8 m_28[0x64 - 0x28 + (sizeof(void*) == 8 ? 0x10 : 0)]; };
struct State_Shutdown : State_Base { State_Shutdown(); PMR_STATE_OVERRIDES };
struct State_GameManager : State_Base { State_GameManager(); PMR_STATE_OVERRIDES u8 m_28[0xCC - 0x28 + (sizeof(void*) == 8 ? 0xA0 : 0)]; };
struct State_TitleScreen : State_Base { State_TitleScreen(); PMR_STATE_OVERRIDES virtual ~State_TitleScreen() {} u8 m_28[PMR_SIZEOF_State_TitleScreen - PMR_VIEW_SIZE(0x28, 0x30)]; };

class TextConsole_Listener
{
public:
    virtual char AcquireKeyboardFocus(Player_Base** player) { *player = 0; return true; }
    virtual void ReleaseKeyboardFocus() {}
    virtual char SendMessage(Player_Base* player, char* text);
};
class GameBase
{
public:
    GameBase() {}
    virtual StateManager* GetStateManager() = 0;
    bool Init();
};
#include "agents/d3v_things.h"
#include "agents/w8_net_sources.h"   // NetSource templates, ThingSource_Critter
#include "pmr/Singleton.h"
#include "pmr/GameSettings_Process_Game.h"
#include "pmr/TypeRegistrationObject.h"
#include "pmr/Array.h"
#include "pmr/TimeHandler.h"

#define PMR_MEMBER(name, ctor, size) \
    struct name { name(); ~name(); u8 m_data[size]; };

class Listener { public: virtual void OnMessage(); };

struct WorldCtxBase
{
    WorldCtxBase() throw();
    __w64 unsigned int m_0,    m_4, m_8, m_c, m_10, m_14, m_18, m_1c, m_20, m_24, m_28, m_2c, m_30, m_34, m_38, m_3c, m_40, m_44, m_48,
        m_4c, m_50, m_54, m_58, m_5c, m_60, m_64, m_68, m_6c, m_70, m_74, m_78, m_7c, m_80;
};
PMR_VIEW_SIZE_CHECK(WorldCtxBase, PMR_SIZEOF_WorldCtxBase)
struct WorldCtxPad { __w64 unsigned int m_0, m_4; };
struct WorldCtx : WorldCtxPad, WorldCtxBase {};
class ProcessManager { public: ProcessManager(); ~ProcessManager(); void Destroy(); void PopProcess(); void* m_0[3]; u32 m_c; u32 m_count; u8 m_14[sizeof(void*) == 8 ? 0x18 : 0x8];  };
struct GameProcesses : WorldCtx {};
class TimeHandler_Process; class Input_Process; class Players_Process_PMR; class Tiles_Process_Game; class Network_Process_Game; class TextConsole_Process;
template <class T> struct ProcessLibState
{
    T m_processes;
    u32 m_count;
};
template <class T> struct ProcessLib : ProcessManager
{
    ProcessLib() {}
    ~ProcessLib() {}
    void RestoreState(const ProcessLibState<T>* state);
    void PopAllProcesses();
    bool Init(class GameBase* w, void* a, int n);
    bool StartTime(TimeHandler_Process* p, int b);
    bool StartSound(struct SoundManager_Process* p, int b);
    bool StartPools(ThingManager_Process* p, int b);
    bool StartF6538(Tiles_Process_Game* p, int b);
    bool StartFiles(struct FileStreaming_Process* p, int b);
    bool StartWorld(struct World_Process* p, int b);
    bool StartRules(struct GameSettings_Process_Game* p, int b);
    bool StartSpheres(struct SphereTree_Process* p, int b);
    bool StartCollisions(struct Collisions_Process* p, int b);
    bool StartE27B0(struct Motions_Process* p, int b);
    bool StartF659C(struct VertexColorSequence_Process* p, int b);
    bool StartF6EA0(struct Volumes_Process* p, int b);
    bool StartE2750(struct Lights_Process* p, int b);
    bool StartConsole(TextConsole_Process* p, int b);
    bool StartF0FAC(struct M45F380* p, int b);
    bool StartInput(Input_Process* p, int b);
    bool StartPlayers(Players_Process_PMR* p, int b);
    bool StartNetwork(Network_Process_Game* p, int b);
    WorldCtx* Ctx() { return &m_ctx; }
    T m_ctx;
};
#define PMR_PROCESS_OVERRIDES \
    virtual void ProcessAdded(ProcessManager* mgr, Process_Base* p); virtual bool Shutdown(ProcessManager* mgr); \
    virtual bool Startup(ProcessManager* mgr); virtual void ProcessRemoved(ProcessManager* mgr, Process_Base* p);
#define PMR_PROCESS_HEARTBEAT virtual void Heartbeat(ProcessManager* mgr);
#define PMR_PROCESS_RENDER virtual void Render(ProcessManager* mgr);
#define PMR_PROCESS_QUADRANTS \
    virtual void RefreshingQuadrantPack(WGX_TileQuadrant* q); virtual void ReleasingQuadrantPack(WGX_TileQuadrant* q);
#define PMR_PROCESS_SERIALIZER virtual Process_Serializer* GetSerializeInterface(); virtual int GetRestorePriority();
struct M47D750 { M47D750(); ~M47D750(); void Register(const char* name, void* a, void* b, void* c); void Load(const char* name); union { u8 m_data[8 * (0x40 + 3 * sizeof(void*)) + sizeof(void*)]; void* m_align; };  };
struct ActionManager_Process : Process_Base { virtual ~ActionManager_Process(); PMR_PROCESS_OVERRIDES PMR_PROCESS_HEARTBEAT bool Create(unsigned int n); u8 m_1c[PMR_SIZEOF_ActionManager_Process - PMR_VIEW_SIZE(0x1C, 0x20)]; };
struct ActionManager_Process_Game : ActionManager_Process { ActionManager_Process_Game(); };
class WGX_TileBase; class TACScript_T_TileStatus; class TACScript_Trigger; class Thing_Base;
class Triggers_Process : public Process_Base, public Process_Serializer
{
public:
    Triggers_Process();
    ~Triggers_Process();
    bool Create();
    virtual void ProcessAdded(ProcessManager* mgr, Process_Base* p);
    virtual void Heartbeat(ProcessManager* mgr);
    virtual bool Shutdown(ProcessManager* mgr);
    virtual bool Startup(ProcessManager* mgr);
    virtual void ProcessRemoved(ProcessManager* mgr, Process_Base* p);
    virtual Process_Serializer* GetSerializeInterface() { return this; }
    virtual int GetRestorePriority();
    virtual WGX_TileBase* TestTileStatus_Internal_GetTileSelection(TACScript_T_TileStatus* t, WGX_TileBase* tile);
    virtual char TestTileStatus_Internal_Comparison(TACScript_T_TileStatus* t, WGX_TileBase* a, WGX_TileBase* b);
    virtual char TestTileStatus_Internal_TriggerType(TACScript_T_TileStatus* t, WGX_TileBase* a, WGX_TileBase* b);
    virtual char ThingPickedUp_Internal(Thing_Base* thing, Thing_Base* by, TACScript_Trigger* trigger, WGX_TileBase* a, WGX_TileBase* b);
    virtual char ThingDropped_Internal(Thing_Base* thing, Thing_Base* by, u32* count, TACScript_Trigger* trigger, WGX_TileBase* a, WGX_TileBase* b);
    virtual bool SaveProcess();
    virtual bool RestoreProcess();
    u8 m_20[PMR_SIZEOF_Triggers_Process - PMR_VIEW_SIZE(0x20, 0x28)];
};
class Triggers_Process_Game : public Triggers_Process
{
public:
    Triggers_Process_Game() {}
    virtual WGX_TileBase* TestTileStatus_Internal_GetTileSelection(TACScript_T_TileStatus* t, WGX_TileBase* tile);
    virtual char TestTileStatus_Internal_Comparison(TACScript_T_TileStatus* t, WGX_TileBase* a, WGX_TileBase* b);
    virtual char TestTileStatus_Internal_TriggerType(TACScript_T_TileStatus* t, WGX_TileBase* a, WGX_TileBase* b);
    virtual char ThingPickedUp_Internal(Thing_Base* thing, Thing_Base* by, TACScript_Trigger* trigger, WGX_TileBase* a, WGX_TileBase* b);
    virtual char ThingDropped_Internal(Thing_Base* thing, Thing_Base* by, u32* count, TACScript_Trigger* trigger, WGX_TileBase* a, WGX_TileBase* b);
};
struct BulletHoles_Process : Process_Base { BulletHoles_Process(); ~BulletHoles_Process(); void Destroy(); PMR_PROCESS_OVERRIDES PMR_PROCESS_HEARTBEAT PMR_PROCESS_RENDER bool Create(unsigned int a, int b); u8 m_1c[0x34 - 0x1C]; };
#if defined(_MSC_VER)
struct Collisions_Process : Process_Base { Collisions_Process(); ~Collisions_Process(); void Destroy(); PMR_PROCESS_OVERRIDES PMR_PROCESS_HEARTBEAT bool Init(unsigned int a, unsigned int b, unsigned int c); u8 m_1c[0x3D0 - 0x1C]; };
#else
struct alignas(16) Collisions_Process : Process_Base { Collisions_Process(); ~Collisions_Process(); void Destroy(); PMR_PROCESS_OVERRIDES PMR_PROCESS_HEARTBEAT bool Init(unsigned int a, unsigned int b, unsigned int c); u8 m_1c[PMR_SIZEOF_Collisions_Process - 0x20]; };
#endif
struct Coronas_Process : Process_Base { Coronas_Process(); ~Coronas_Process(); void Destroy(); PMR_PROCESS_OVERRIDES PMR_PROCESS_HEARTBEAT PMR_PROCESS_RENDER bool Create(unsigned int n); u8 m_1c[0x38 - 0x1C + (sizeof(void*) == 8 ? 0x10 : 0)]; };
struct SphereTree_Process : Process_Base { SphereTree_Process(); ~SphereTree_Process(); void Destroy(); PMR_PROCESS_OVERRIDES PMR_PROCESS_HEARTBEAT PMR_PROCESS_RENDER bool Create(unsigned int a, unsigned int b, unsigned int c); u8 m_1c[0x5C - 0x1C + (sizeof(void*) == 8 ? 0x18 : 0)]; };
struct FileStreaming_Process : Process_Base { FileStreaming_Process(); ~FileStreaming_Process(); void Destroy(); PMR_PROCESS_OVERRIDES PMR_PROCESS_HEARTBEAT bool Create(unsigned int n, const struct StreamingPackTypeData* packs, const char* path); u8 m_1c[0x10CC - 0x1C + (sizeof(void*) == 8 ? 0x70 : 0)]; };
struct Flashes_Process : Process_Base { Flashes_Process(); ~Flashes_Process(); void Destroy(); PMR_PROCESS_OVERRIDES PMR_PROCESS_HEARTBEAT PMR_PROCESS_RENDER bool Create(unsigned int n); u8 m_1c[0x30 - 0x1C]; };
struct ForceFeedback_Process : Process_Base { ForceFeedback_Process(); ~ForceFeedback_Process(); void Destroy(); PMR_PROCESS_OVERRIDES PMR_PROCESS_HEARTBEAT bool Create(unsigned int n); u8 m_1c[0x530 - 0x1C + (sizeof(void*) == 8 ? 0xC : 0)]; };

class InputBase;
class InputBase : public Process_Base
{
public:
    InputBase(u32 id, const char* name);
    ~InputBase() { ((InputBase*&)Singleton<Input_Process>::pSingleton) = 0; }
};
class Input_Process : public InputBase { public: Input_Process(); void Destroy(); PMR_PROCESS_OVERRIDES PMR_PROCESS_HEARTBEAT bool Create(); u8 m_1c[0x24 - 0x1C]; };

class InterfaceData; class InterfaceObject; class ThingInterfaceInfo; class Script_Ele_Radar_Blip; class TACScript_A_SetTarget_Arrow;
class Script_Interface_Triggers; class Script_Ele_Button_Info;
enum InterfaceManager_StateTypes { IMST_0 };
class
#if !defined(_MSC_VER)
PMR_ALIGN(16)
#endif
InterfaceManager_Process : public Process_Base
{
public:
    InterfaceManager_Process();
    void Destroy();
    ~InterfaceManager_Process();
    virtual void ProcessAdded(ProcessManager* mgr, Process_Base* p);
    virtual void Heartbeat(ProcessManager* mgr);
    virtual void Render(ProcessManager* mgr);
    virtual bool Shutdown(ProcessManager* mgr);
    virtual bool Startup(ProcessManager* mgr);
    virtual void ProcessRemoved(ProcessManager* mgr, Process_Base* p);
    virtual void SignalGameStateChange(InterfaceManager_StateTypes state);
    virtual InterfaceManager_StateTypes GetCurrentGameState();
    virtual void MoveObject_Internal_HandleControlInfo(InterfaceData* data, InterfaceObject* object, ThingInterfaceInfo* info, float f, float* out);
    virtual void DrawRadarObject_PauseScreen(InterfaceData* data, InterfaceObject* object, Script_Ele_Radar_Blip* blip, float x, float y);
    virtual int SetTargetArrow_Internal(TACScript_A_SetTarget_Arrow* arrow);
    virtual int ButtonAction_Internal(InterfaceData* data, InterfaceObject* object, Script_Interface_Triggers* triggers, Script_Ele_Button_Info* info, u16 button);
    u8 m_1c[sizeof(void*) == 8 ? 0x105FD0 - 0x20 : 0xD5140 - 0x1C];
};
class InterfaceManager_Process_Game : public InterfaceManager_Process
{
public:
    InterfaceManager_Process_Game() {}
    bool Create(class Game* w);
    virtual void SignalGameStateChange(InterfaceManager_StateTypes state);
    virtual InterfaceManager_StateTypes GetCurrentGameState();
    virtual void MoveObject_Internal_HandleControlInfo(InterfaceData* data, InterfaceObject* object, ThingInterfaceInfo* info, float f, float* out);
    virtual void DrawRadarObject_PauseScreen(InterfaceData* data, InterfaceObject* object, Script_Ele_Radar_Blip* blip, float x, float y);
    virtual int SetTargetArrow_Internal(TACScript_A_SetTarget_Arrow* arrow);
    virtual int ButtonAction_Internal(InterfaceData* data, InterfaceObject* object, Script_Interface_Triggers* triggers, Script_Ele_Button_Info* info, u16 button);
};
struct LensFlare_Process : Process_Base { LensFlare_Process(); ~LensFlare_Process(); void Destroy(); PMR_PROCESS_OVERRIDES PMR_PROCESS_RENDER bool Create(unsigned int n); u8 m_1c[0x30 - 0x1C + (sizeof(void*) == 8 ? 0x8 : 0)]; };
struct Lights_Process : Process_Base { Lights_Process(); ~Lights_Process(); void Destroy(); PMR_PROCESS_OVERRIDES PMR_PROCESS_HEARTBEAT PMR_PROCESS_RENDER bool Create(unsigned int n); u8 m_1c[0x2C - 0x1C + (sizeof(void*) == 8 ? 0x8 : 0)]; };
struct Lines_Process : Process_Base { Lines_Process(); ~Lines_Process(); void Destroy(); PMR_PROCESS_OVERRIDES PMR_PROCESS_HEARTBEAT PMR_PROCESS_RENDER bool Create(unsigned int n); u8 m_1c[0x34 - 0x1C]; };
struct Motions_Process : Process_Base { Motions_Process(); ~Motions_Process(); void Destroy(); PMR_PROCESS_OVERRIDES u8 m_1c[0x8130 - 0x1C + (sizeof(void*) == 8 ? 0x8 : 0)]; };
struct NavPoints_Process : Process_Base { NavPoints_Process(); ~NavPoints_Process(); void Destroy(); PMR_PROCESS_OVERRIDES PMR_PROCESS_HEARTBEAT PMR_PROCESS_RENDER bool Init(unsigned char a, unsigned int b); u8 m_1c[0x150 - 0x1C + (sizeof(void*) == 8 ? 0x20 : 0)]; };
struct Particles_Process : Process_Base { Particles_Process(); ~Particles_Process(); void Destroy(); PMR_PROCESS_OVERRIDES PMR_PROCESS_HEARTBEAT PMR_PROCESS_RENDER bool Create(unsigned int a, unsigned int b, unsigned int c); u8 m_1c[0x4C - 0x1C + (sizeof(void*) == 8 ? 0x20 : 0)]; };
class Players_Process : public Process_Base, public Process_Serializer
{
public:
    Players_Process();
    void Destroy();
    ~Players_Process();
#if defined(_MSC_VER)
    bool Create(unsigned int c, unsigned int n);
#else
    bool Create(struct WorldCtxBase* c, u16 n);
#endif
    bool RegisterPlayerType(struct PlayerPool* p);
    Player_Base* GetPlayerByNum(u32 num);
    virtual void ProcessAdded(ProcessManager* mgr, Process_Base* p);
    virtual void Render(ProcessManager* mgr);
    virtual bool Shutdown(ProcessManager* mgr);
    virtual bool Startup(ProcessManager* mgr);
    virtual void ProcessRemoved(ProcessManager* mgr, Process_Base* p);
    virtual Process_Serializer* GetSerializeInterface() { return this; }
    virtual int GetRestorePriority() { return 2; }
    virtual bool SaveProcess();
    virtual bool RestoreProcess();
    u8 m_20[sizeof(void*) == 8 ? 0x78 : 0x5C - 0x20];
    WorldCtx* m_ctx;
    u8 m_60[4];
};
class Players_Process_PMR : public Players_Process
{
public:
    Players_Process_PMR() {}
    virtual void Heartbeat(ProcessManager* mgr);
    virtual bool SaveProcess();
    virtual bool RestoreProcess();
};
#include "agents/w8_network_process.h"
#if defined(_MSC_VER)
class SoundManager { public: virtual ~SoundManager(); void Pause(char pause); u8 m_4[0x2B0 - 4]; };
#else
class alignas(16) SoundManager { public: virtual ~SoundManager(); void Pause(char pause); u8 m_4[0x2C8 - 8]; };
#endif
#line 251
struct SoundManager_Process : SoundManager, Process_Base { SoundManager_Process(); ~SoundManager_Process(); void Destroy(); PMR_PROCESS_OVERRIDES PMR_PROCESS_HEARTBEAT bool Create(int a, int b); u8 m_2cc[0x2D0 - 0x2CC]; };
struct SurfaceParticles_Process : Process_Base { SurfaceParticles_Process(); ~SurfaceParticles_Process(); void Destroy(); PMR_PROCESS_OVERRIDES PMR_PROCESS_HEARTBEAT PMR_PROCESS_RENDER bool Create(float a, float b); u8 m_1c[0x5F10 - 0x1C + (sizeof(void*) == 8 ? 0x1208 : 0)]; };
class TextConsole_Process : public Process_Base { public: TextConsole_Process(); PMR_PROCESS_OVERRIDES PMR_PROCESS_HEARTBEAT PMR_PROCESS_RENDER bool Create(class Game* w, int n); u8 m_1c[0x2EC - 0x1C + (sizeof(void*) == 8 ? 0x20 : 0)]; };
struct M45F380 { M45F380(); ~M45F380(); void Destroy();  bool Create(int a, int b); union { u8 m_data[sizeof(void*) == 8 ? 0x80 : 0x64]; void* m_align; };  };
struct TimeHandler_Clock { TimeHandler_Clock(); ~TimeHandler_Clock(); u8 m_data[sizeof(void*) == 8 ? 0x5F10 : 0x4F68 - 0x1C];  };
class TimeHandler_Process : public Process_Base { public: TimeHandler_Process(); void Destroy(); PMR_PROCESS_OVERRIDES PMR_PROCESS_HEARTBEAT bool Create(void* a, u32 b); TimeHandler_Clock m_clock; };
PMR_VIEW_SIZE_CHECK(TimeHandler_Process, PMR_SIZEOF_TimeHandler_Process)
class Tiles_Process : public Process_Base, public Process_Serializer
{
public:
    Tiles_Process();
    bool Create(WorldCtxBase* c);
    virtual void ProcessAdded(ProcessManager* mgr, Process_Base* p);
    virtual bool Shutdown(ProcessManager* mgr);
    virtual bool Startup(ProcessManager* mgr);
    virtual void ProcessRemoved(ProcessManager* mgr, Process_Base* p);
    virtual Process_Serializer* GetSerializeInterface() { return this; }
    virtual int GetRestorePriority() { return 14; }
    virtual void UnloadTile_Internal(WGX_TileBase* tile) {}
    virtual void LoadTile_Internal(WGX_TileBase* tile) {}
    virtual void TileHeartbeat_Internal(WGX_TileBase* tile, u32 dt) {}
    virtual void RenderQuadrantManagedTile_Internal(WGX_TileBase* tile) {}
    virtual Thing_Base* CreateTile_Internal(WGX_TileBase* tile, char force) { return 0; }
    virtual float* GetTilePosition_Internal(WGX_TileBase* tile) { return 0; }
    virtual bool SaveProcess();
    virtual bool RestoreProcess();
    u8 m_20[0x34 - 0x20 + (sizeof(void*) == 8 ? 0x14 : 0)];
};
class Tiles_Process_Game : public Tiles_Process
{
public:
    Tiles_Process_Game() {}
#if defined(_MSC_VER)
    virtual Thing_Base* CreateTile_Internal(WGX_TileBase* tile, char force);
    virtual float* GetTilePosition_Internal(WGX_TileBase* tile);
#else
    virtual Thing_Base* CreateTile_Internal(WGX_TileBase* tile, char force) { return CreateTile_Internal_(tile, force); }
    virtual float* GetTilePosition_Internal(WGX_TileBase* tile) { return GetTilePosition_Internal_(tile); }
    Thing_Base* CreateTile_Internal_(WGX_TileBase* tile, char force);
    float* GetTilePosition_Internal_(WGX_TileBase* tile);
#endif
};
struct Trails_Process : Process_Base { Trails_Process(); ~Trails_Process(); void Destroy(); PMR_PROCESS_OVERRIDES PMR_PROCESS_HEARTBEAT PMR_PROCESS_RENDER bool Create(unsigned int a, unsigned int b); u8 m_1c[0x30 - 0x1C]; };
struct VertexColorSequence_Process : Process_Base { VertexColorSequence_Process(); ~VertexColorSequence_Process(); void Destroy(); PMR_PROCESS_OVERRIDES PMR_PROCESS_HEARTBEAT PMR_PROCESS_RENDER PMR_PROCESS_QUADRANTS bool Create(unsigned int a, unsigned int b); u8 m_1c[0x44 - 0x1C + (sizeof(void*) == 8 ? 0x18 : 0)]; };
#if defined(_MSC_VER)
struct M45C830 { M45C830(); ~M45C830(); void Destroy();  bool Create(int n); union { u8 m_data[sizeof(void*) == 8 ? 0xA70 : 0x8C0]; void* m_align; };  };
#else
struct alignas(16) M45C830 { M45C830(); ~M45C830(); void Destroy();  bool Create(int n); union { u8 m_data[sizeof(void*) == 8 ? 0xA70 : 0x8C0]; void* m_align; };  };
#endif
struct Volumes_Process : Process_Base { Volumes_Process(); ~Volumes_Process(); void Destroy(); PMR_PROCESS_OVERRIDES PMR_PROCESS_HEARTBEAT PMR_PROCESS_RENDER bool Create(int n); u8 m_1c[0x50 - 0x1C + (sizeof(void*) == 8 ? 0x18 : 0)]; };
struct World_Process : Process_Base { World_Process(); ~World_Process(); void Destroy(); PMR_PROCESS_OVERRIDES PMR_PROCESS_HEARTBEAT PMR_PROCESS_RENDER PMR_PROCESS_SERIALIZER bool Init(struct EngineProcesses* c); u8 m_1c[0xDC - 0x1C + (sizeof(void*) == 8 ? 0x28 : 0)]; };

struct Thing_Motion { Thing_Motion(); virtual ~Thing_Motion(); u8 m_4[0x240 - 4 + (sizeof(void*) == 8 ? 0xEC : 0)]; };

// Link holders whose destructor sits in a secondary base.
#if defined(_MSC_VER)
struct LinkTarget14 { ~LinkTarget14(); u8 m_data[0x3C]; };
struct LinkTargetObj { ~LinkTargetObj(); u8 m_data[0x18]; };
struct Pad14 { u8 m_pad[0x14]; };
struct PadC { u8 m_pad[0xC]; };
#else
struct LinkTarget14 { ~LinkTarget14(); void* m_data[(0x98 - PMR_KARTMGR_NETSOURCE) / sizeof(void*)]; };
struct LinkTargetObj { ~LinkTargetObj(); void* m_data[0x30 / sizeof(void*)]; };
struct Pad14 { void* m_pad[PMR_KARTMGR_NETSOURCE / sizeof(void*)]; };
struct PadC { void* m_pad[0x18 / sizeof(void*)]; };
#endif
struct Link2DF6D0 : Pad14, LinkTarget14 { Link2DF6D0(); void Attach(WorldCtx* c); };
struct Link2DF7E8 : PadC, LinkTargetObj { Link2DF7E8(); void Bind(WorldCtxBase* c); };
#if !defined(_MSC_VER)
static_assert(sizeof(Link2DF6D0) == 0x98 && sizeof(Link2DF7E8) == 0x48, "native: Thing_PMR_Kart_Manager 0x98, ThingSource_Projectile_Game 0x48");
#endif
#if defined(_MSC_VER) && !defined(__clang__)
PMR_MEMBER(Rec43C, 0x004152E0, PMR_SIZEOF_Player_Human)
#else
struct alignas(sizeof(void*)) Rec43C { Rec43C(); ~Rec43C(); u8 m_data[PMR_SIZEOF_Player_Human]; };
#endif
struct __declspec(align(16)) Rec820 { Rec820(); ~Rec820(); u8 m_data[PMR_SIZEOF_Player_AI]; };
struct DemoModeSettings
{
    u8 m_attract;
    int m_idleLimit;
    int m_runLimit;
    int m_exitReason;
};
enum GameEventType { GAMEEVENT_PAUSE = 0 };
class Game : public TextConsole_Listener, public GameBase
{
public:
    Game();
    bool ShutDown();
    virtual ~Game();
    virtual bool Init(DemoModeSettings* demo);
    bool SetState(u32 hash);
    State_Base* GetState(u32 hash);
    Process_Base* GetProcess(u32 hash);
    bool Loop();
    int GameEvent(GameEventType type, void* data);
    bool RegisterThingType(u32 type, ThingSource_Base* source, Thing_Base* things, u16 count, u16 size, char* name,
                           bool allDOM, u32 flags);
    virtual char AcquireKeyboardFocus(Player_Base** player);
    virtual StateManager* GetStateManager();
    bool OpenDevice();

    u8 m_8[0x48 - 8];
    bool m_48;
    u8 pad49[0x19C - 0x49];
    u32 m_19c;
    u8 m_1a0[4];
    StateManager m_1a4;
    ProcessLib<GameProcesses> m_1bc;
    M47D750 m_264;
    ActionManager_Process_Game m_4c8;
    Triggers_Process_Game m_514;
    BulletHoles_Process m_bulletHoles;
    Collisions_Process m_collisions;
    Coronas_Process m_980;
    SphereTree_Process m_sphereTree;
    FileStreaming_Process m_fileStreaming;
    Flashes_Process m_1ae0;
    ForceFeedback_Process m_forceFeedback;
    GameSettings_Process_Game m_2040;
    Input_Process m_input;
    InterfaceManager_Process_Game m_scripts;
    LensFlare_Process m_e2720;
    Lights_Process m_e2750;
    Lines_Process m_e277c;
    Motions_Process m_e27b0;
    NavPoints_Process m_navPoints;
    Particles_Process m_particles;
    Players_Process_PMR m_players;
    SoundManager_Process m_sound;
    SurfaceParticles_Process m_surfaceParticles;
    TextConsole_Process m_console;
    M45F380 m_f0fac;
    ThingManager_Process m_f1010;
    TimeHandler_Process m_time;
    Tiles_Process_Game m_f6538;
    Trails_Process m_f656c;
    VertexColorSequence_Process m_f659c;
    M45C830 m_f65e0;
    Volumes_Process m_f6ea0;
    World_Process m_world;
    Network_Process_Game m_network;
    Thing_Attach m_f8b20[0x1F4];
    Thing_PMR_Critter m_1353e0[0x1F4];
    Thing_Debris m_231320[0x80];
    Thing_Destructible m_23d320[0x96];
    Thing_Destructible_PhysicalObject m_2511e0[0x18];
    Thing_Destructible_Movable m_254de0[0x80];
    Thing_Emitter m_26b5e0[0xA0];
    Thing_EventSequence_Game m_279be0[0xC0];
    Thing_Item m_28afe0[0xA0];
    Thing_Looker m_29a9e0[1];
    Thing_Motion m_29ab30[0x38];
    Thing_PMR_Kart m_2a2930[8];
    Thing_Projectile m_2ab0b0[0x32];
    Thing_RadarBlip m_2afed0[0x10];
    Thing_SoundSequence m_2b22d0[0x80];
    Thing_Tracer m_2bdad0[0x20];
    Thing_WildCard m_2d52d0[8];
    Thing_Lightning m_2dcad0[0x20];
    Link2DF6D0 m_2df6d0;
    ThingSource_Base m_2df720;
    ThingSource_Critter m_2df72c;
    ThingSource_Base m_2df76c, m_2df778, m_2df784, m_2df790, m_2df79c, m_2df7a8;
    ThingSource_Item m_2df7b4;
    ThingSource_Base m_2df7d0, m_2df7dc;
    Link2DF7E8 m_2df7e8;
    ThingSource_Base m_2df80c, m_2df818, m_2df824, m_2df830, m_2df83c;
    Rec43C m_2df848[4];
    Rec820 m_2e0940[0x10];
    State_ProgressionManager m_2e8b40;
    State_Game m_2e8c70;
    State_Movie m_2e8e90;
    State_Shutdown m_2e8ef4;
    State_GameManager m_2e8f1c;
    State_TitleScreen m_2e8fe8;
    NetStateManager m_2e90dc;
    DemoModeSettings* m_demo;
    u32 m_idleTime;
    u32 m_runTime;
};

// FUNCTION: PMR 0x004091A0 // PSP: Thing_Base::Thing_Base() (inline on PSP)
Thing_Base::Thing_Base()
{
}

// FUNCTION: PMR 0x00406810 sym=??1Thing_Base@@UAE@XZ
// FUNCTION: PMR 0x00409CB0 sym=??_GThing_Base@@UAEPAXI@Z
// FUNCTION: PMR 0x00409CA0 sym=??_EThing_Base@@W7AEPAXI@Z
// FUNCTION: PMR 0x00406390 sym=?GetMatrix@Thing_Base@@UAEPAVMatrix@@XZ
// FUNCTION: PMR 0x004063A0 sym=?GetThingShape@Thing_Base@@UAEFPAV1@@Z

// FUNCTION: PMR 0x004097F0 sym=??0Thing_Attach@@QAE@XZ
// FUNCTION: PMR 0x00409850 sym=??0Thing_Debris@@QAE@XZ
// FUNCTION: PMR 0x004098A0 sym=??0Thing_Destructible@@QAE@XZ
// FUNCTION: PMR 0x00409900 sym=??0Thing_Destructible_PhysicalObject@@QAE@XZ
// FUNCTION: PMR 0x00409950 sym=??0Thing_Destructible_Movable@@QAE@XZ
// FUNCTION: PMR 0x004099C0 sym=??0Thing_Emitter@@QAE@XZ
// FUNCTION: PMR 0x00409A20 sym=??0Thing_EventSequence_Game@@QAE@XZ
// FUNCTION: PMR 0x00409A40 sym=??0Thing_Item@@QAE@XZ
// FUNCTION: PMR 0x00409A90 sym=??0Thing_Looker@@QAE@XZ
// FUNCTION: PMR 0x00409AE0 sym=??0Thing_Projectile@@QAE@XZ
// FUNCTION: PMR 0x00409B40 sym=??0Thing_RadarBlip@@QAE@XZ
// FUNCTION: PMR 0x00409BB0 sym=??0Thing_SoundSequence@@QAE@XZ
// FUNCTION: PMR 0x00409C00 sym=??0Thing_Tracer@@QAE@XZ
// FUNCTION: PMR 0x00409C50 sym=??0Thing_Lightning@@QAE@XZ
// FUNCTION: PMR 0x0040D380 sym=??0Thing_WildCard@@QAE@XZ
// FUNCTION: PMR 0x0040CC50 sym=??0WildCardState@@QAE@XZ
// FUNCTION: PMR 0x0040CC60 sym=??1WildCardState@@QAE@XZ
// FUNCTION: PMR 0x0040D430 sym=??1Thing_WildCard@@UAE@XZ
// FUNCTION: PMR 0x0040D7E0 sym=??_GThing_WildCard@@UAEPAXI@Z
// FUNCTION: PMR 0x0040D420 sym=??_EThing_WildCard@@W7AEPAXI@Z
// FUNCTION: PMR 0x00409CE0 sym=??1ThingSource_Item@@UAE@XZ
// FUNCTION: PMR 0x00409E90 sym=??_GThingSource_Item@@UAEPAXI@Z
// FUNCTION: PMR 0x00409CD0 sym=??_EThingSource_Item@@WM@AEPAXI@Z

// FUNCTION: PMR 0x0040D4C0 sym=??0ThingSource_Critter@@QAE@XZ
// FUNCTION: PMR 0x0040D550 sym=??1ThingSource_Critter@@UAE@XZ
// FUNCTION: PMR 0x0040D800 sym=??_GThingSource_Critter@@UAEPAXI@Z
// FUNCTION: PMR 0x0040D520 sym=??_EThingSource_Critter@@WM@AEPAXI@Z
// FUNCTION: PMR 0x0040D530 sym=??_EThingSource_Critter@@WBA@AEPAXI@Z
// FUNCTION: PMR 0x0040D540 sym=??_EThingSource_Critter@@WCE@AEPAXI@Z
// FUNCTION: PMR 0x0040CCE0 sym=??1?$NetSource@V?$NetMessageSource@$00@@V?$NetObjectSource@UNetCritterData@@$0A@@@@@UAE@XZ
// FUNCTION: PMR 0x0040CCC0 sym=??_G?$NetSource@V?$NetMessageSource@$00@@V?$NetObjectSource@UNetCritterData@@$0A@@@@@UAEPAXI@Z
// FUNCTION: PMR 0x0040CC70 sym=??_E?$NetSource@V?$NetMessageSource@$00@@V?$NetObjectSource@UNetCritterData@@$0A@@@@@W3AEPAXI@Z
// FUNCTION: PMR 0x0040CC80 sym=??_E?$NetSource@V?$NetMessageSource@$00@@V?$NetObjectSource@UNetCritterData@@$0A@@@@@WBI@AEPAXI@Z
// FUNCTION: PMR 0x0040A290 sym=??1?$NetObjectSource@UNetCritterData@@$0A@@@UAE@XZ
// FUNCTION: PMR 0x0040A300 sym=??_G?$NetObjectSource@UNetCritterData@@$0A@@@UAEPAXI@Z

// FUNCTION: PMR 0x00406720 sym=??0Network_Process_Game@@QAE@XZ
// FUNCTION: PMR 0x004067F0 sym=??1Network_Process_Game@@UAE@XZ
// FUNCTION: PMR 0x00406890 sym=??_GNetwork_Process_Game@@UAEPAXI@Z
// FUNCTION: PMR 0x00408F10 sym=??_ENetwork_Process_Game@@WBM@AEPAXI@Z
// FUNCTION: PMR 0x00408F20 sym=??_ENetwork_Process_Game@@WCA@AEPAXI@Z
// FUNCTION: PMR 0x00409010 sym=??_GNetTypes_Game@@UAEPAXI@Z
// FUNCTION: PMR 0x00409030 sym=??_GNetMessages_Game@@UAEPAXI@Z
// FUNCTION: PMR 0x004062B0 sym=?OnEngineStart@NetMessages_Game@@UAEXPAVEngine@net@sbi@@@Z
// FUNCTION: PMR 0x004061D0 sym=??_GNetTypeLibBase@@UAEPAXI@Z
// FUNCTION: PMR 0x004061F0 sym=??_GNetMessageLibBase@@UAEPAXI@Z
// FUNCTION: PMR 0x004062A0 sym=??1NetTypeLibBase@@UAE@XZ
// FUNCTION: PMR 0x00406300 sym=??1NetMessageLibBase@@UAE@XZ
// FUNCTION: PMR 0x00406180 sym=??_GNetClassSlot@net@sbi@@UAEPAXI@Z
// FUNCTION: PMR 0x004068C0 sym=??1NetClassSlot@net@sbi@@UAE@XZ

// FUNCTION: PMR 0x0040CB50 sym=??0Thing_PMR_Kart_Base@@QAE@XZ
// FUNCTION: PMR 0x0040CC20 sym=??1Thing_PMR_Kart_Base@@UAE@XZ
// FUNCTION: PMR 0x0040CCA0 sym=??_GThing_PMR_Kart_Base@@UAEPAXI@Z
// FUNCTION: PMR 0x0040CC10 sym=??_EThing_PMR_Kart_Base@@W7AEPAXI@Z
// FUNCTION: PMR 0x0040D060 sym=??0Thing_PMR_Kart@@QAE@XZ
// FUNCTION: PMR 0x0040D300 sym=??1Thing_PMR_Kart@@UAE@XZ
// FUNCTION: PMR 0x0040D7C0 sym=??_GThing_PMR_Kart@@UAEPAXI@Z
// FUNCTION: PMR 0x0040D2E0 sym=??_EThing_PMR_Kart@@W7AEPAXI@Z
// FUNCTION: PMR 0x0040D2F0 sym=??_EThing_PMR_Kart@@WEIA@AEPAXI@Z
// FUNCTION: PMR 0x0040D570 sym=??0Thing_Critter@@QAE@XZ
// FUNCTION: PMR 0x0040D740 sym=??1Thing_Critter@@UAE@XZ
// FUNCTION: PMR 0x0040D870 sym=??_GThing_Critter@@UAEPAXI@Z
// FUNCTION: PMR 0x0040D720 sym=??_EThing_Critter@@W7AEPAXI@Z
// FUNCTION: PMR 0x0040D730 sym=??_EThing_Critter@@WBDA@AEPAXI@Z
// FUNCTION: PMR 0x0040CC90 sym=??1Critter_StateData@@QAE@XZ
// FUNCTION: PMR 0x0040D890 sym=??0Thing_PMR_Critter@@QAE@XZ
// FUNCTION: PMR 0x0040D8E0 sym=??1Thing_PMR_Critter@@UAE@XZ
// FUNCTION: PMR 0x0040D980 sym=??_GThing_PMR_Critter@@UAEPAXI@Z
// FUNCTION: PMR 0x0040D8C0 sym=??_EThing_PMR_Critter@@W7AEPAXI@Z
// FUNCTION: PMR 0x0040D8D0 sym=??_EThing_PMR_Critter@@WBDA@AEPAXI@Z

// FUNCTION: PMR 0x00406680 sym=??1?$ProcessLib@UGameProcesses@@@@QAE@XZ

// FUNCTION: PMR 0x0040D9B0 sym=??_GGame@@UAEPAXI@Z
// FUNCTION: PMR 0x00408080 // PSP: Game::~Game()
Game::~Game()
{
}

// FUNCTION: PMR 0x00408780 // PSP: Game::Game()
Game::Game()
{
    m_48 = false;
    m_19c = 0x11;
}

bool GeometryHandler_Create(unsigned int count);
void InitCapability();
void InitGlobals413C70();
void InitGlobals47C950();
namespace Gfx { class GFX_Base { public: static bool CreateGFX(); }; }
bool InitWindow();
void MatrixCache_Create(unsigned int n4, unsigned int n16, unsigned int n64, unsigned int n128);
void ShaderHolder_Create();
extern "C" void RandomNumberGenerator_Init();
class Device
{
public:
    virtual ~Device();
    virtual bool Open(void* window);
    u32 GetMode();
};
class Options { public: virtual void V0(); virtual void V1(); virtual bool IsSet(const char* name); };
namespace sbi { class CmdLine { public: static CmdLine* s_pInstance; }; }

// File-stream pool table entry: id, count and a type.
struct StreamingPackTypeData { u32 m_id; u32 m_count; u32 m_type; };
// Player pool registration.
struct PlayerPool { __w64 unsigned int m_0; void* m_4; u32 m_id; void* m_base; u16 m_size; u16 m_count; };
struct PoolHeader { PoolHeader(); u32 m_0, m_4, m_8; };
struct PoolDesc
{
    PoolHeader m_header;
    void* m_owner;
    u32 m_id;
    int m_flag;
    void* m_base;
    u16 m_size;
    u16 m_count;
    int m_kind;
};
static __forceinline bool AddPool(ThingManager_Process* pools, void* owner, u32 id, int flag, void* base, u16 size, u16 count, const char* name, int kind)
{
#if !defined(_MSC_VER)
    ThingTypeData td;
    td.m_pSource = (ThingSource_Base*)owner;
    td.m_type = id;
    td.m_domMask = flag;
    td.m_pThings = (u8*)base;
    td.m_thingSize = size;
    td.m_thingCount = count;
    td.m_flags = kind;
    return pools->RegisterThingType(&td);
#endif
    PoolDesc d;
    d.m_owner = owner;
    d.m_id = id;
    d.m_base = base;
    d.m_size = size;
    d.m_count = count;
    d.m_flag = flag;
    d.m_kind = kind;
    return pools->RegisterThingType((ThingTypeData*)&d);
}

__forceinline bool Game::OpenDevice()
{
    bool ok = ((Device*&)Singleton<Gfx::GFX_Base>::pSingleton)->Open(m_1a0);
    if (!ok) {
        delete ((Device*&)Singleton<Gfx::GFX_Base>::pSingleton);
    } else {
        Singleton<GameSettings_Process>::pSingleton->CreateButtonMaps();
        ok = InitWindow();
        if (ok) {
            m_2040.InitializeInput();
            ok = m_input.Create();
        }
        if (ok)
            ok = m_time.Create(m_1a0, ((Device*&)Singleton<Gfx::GFX_Base>::pSingleton)->GetMode());
        if (ok)
            MatrixCache_Create(0x40, 0x20, 0x20, 0);
    }
    return ok;
}

// FUNCTION: PMR 0x00407010 // PSP: Game::Init(DemoModeSettings*)
bool Game::Init(DemoModeSettings* demo)
{
    if (demo) {
        m_demo = demo;
        m_idleTime = 0;
        m_runTime = 0;
    } else {
        m_demo = 0;
    }
    bool ok = GeometryHandler_Create(0x800);
    if (ok)
        InitCapability();
    m_264.Register("ButtonMap", (void*)GameSettings_Process::ButtonMapPair, (void*)GameSettings_Process::ButtonMapSection_, 0);
    m_264.Load("Game.ini");
    m_264.Load("Win32.ini");
    InitGlobals413C70();
    InitGlobals47C950();
    if (!GameBase::Init())
        goto fail;
    if (!ok)
        goto done;
    Gfx::GFX_Base::CreateGFX();
    ok = OpenDevice();
    if (!ok)
        goto done;
    ok = m_1bc.Init(this, m_1a0, 0x20);
    if (!ok)
        goto done;
    {
    WorldCtx* ctx = &m_1bc.m_ctx;
    ShaderHolder_Create();
    m_1a4.m_10 = (Game*)this;
    ok = m_2040.Create(static_cast<GameProcesses*>(ctx));
    if (!ok)
        goto done;
    ok = m_bulletHoles.Create(0x200, 2000);
    if (!ok)
        goto done;
    ok = m_4c8.Create(0x80);
    if (!ok)
        goto done;
    ok = m_514.Create();
    if (!ok)
        goto done;
    ok = m_collisions.Init(0x20, 4, 4);
    if (!ok)
        goto done;
    ok = m_980.Create(0x40);
    if (!ok)
        goto done;
    ok = m_sphereTree.Create(0x400, 0x96, 0x258);
    if (!ok)
        goto done;
    ok = m_scripts.Create(this);
    if (!ok)
        goto done;
    {
        StreamingPackTypeData pools[11] = {
            { 0, 8, 0 }, { 1, 4, 0 }, { 2, 0x28, 0 }, { 3, 1, 0 }, { 4, 1, 0 }, { 5, 2, 0 },
            { 6, 2, 0 }, { 7, 0x15, 1 }, { 8, 3, 2 }, { 9, 0x14, 0 }, { 10, 5, 0 },
        };
        ok = m_fileStreaming.Create(11, pools, (const char*)m_8);
        if (!ok)
            goto done;
    }
    ok = m_1ae0.Create(0x10);
    if (!ok)
        goto done;
    ok = m_forceFeedback.Create(0x18);
    if (!ok)
        goto done;
    ok = m_scripts.Create(this);
    if (!ok)
        goto done;
    ok = m_e2720.Create(0x40);
    if (!ok)
        goto done;
    ok = m_e2750.Create(0x10);
    if (!ok)
        goto done;
    ok = m_e277c.Create(0x80);
    if (!ok)
        goto done;
    ok = m_navPoints.Init(1, 0x200);
    if (!ok)
        goto done;
    ok = m_particles.Create(0x200, 0x20, 4);
    if (!ok)
        goto done;
    {
        PlayerPool pool;
        Players_Process_PMR* players = &m_players;
        pool.m_4 = 0;
        pool.m_0 = 0;
        players->m_ctx = ctx;
#if defined(_MSC_VER)
        ok = players->Create((u32)static_cast<WorldCtxBase*>(ctx), 4);
#else
        ok = players->Create(static_cast<WorldCtxBase*>(ctx), 4);
#endif
        if (!ok)
            goto done;
        pool.m_count = 4;
        pool.m_id = 0x12991031;
        pool.m_base = m_2df848;
        pool.m_size = PMR_SIZEOF_Player_Human;
        ok = players->RegisterPlayerType(&pool);
        if (!ok)
            goto done;
        pool.m_count = 0x10;
        pool.m_id = 0x18465169;
        pool.m_base = m_2e0940;
        pool.m_size = PMR_SIZEOF_Player_AI;
        ok = players->RegisterPlayerType(&pool);
        if (!ok)
            goto done;
    }
    ok = m_sound.Create(100, 0x20);
    if (!ok)
        goto done;
    ok = m_surfaceParticles.Create(-1.0f, -1.0f);
    if (!ok)
        goto done;
    ok = m_console.Create(this, 4);
    if (!ok)
        goto done;
    ok = m_f0fac.Create(5, 0x400);
    if (!ok)
        goto done;
    ok = m_f1010.Create((EngineProcesses*)static_cast<WorldCtxBase*>(ctx), 0x20, 0x40);
    m_2df6d0.Attach(ctx);
    m_2df720.Init((EngineProcesses*)static_cast<WorldCtxBase*>(ctx), 0x129BAA2E);
    m_2df72c.Init((EngineProcesses*)static_cast<WorldCtxBase*>(ctx));   // ThingSource_Critter
    m_2df76c.Init((EngineProcesses*)static_cast<WorldCtxBase*>(ctx), 0x129A48F7);
    m_2df778.Init((EngineProcesses*)static_cast<WorldCtxBase*>(ctx), 0x129A4A7E);
    m_2df784.Init((EngineProcesses*)static_cast<WorldCtxBase*>(ctx), 0x129B5A1D);
    m_2df790.Init((EngineProcesses*)static_cast<WorldCtxBase*>(ctx), 0x129B5A1C);
    m_2df79c.Init((EngineProcesses*)static_cast<WorldCtxBase*>(ctx), 0x129A491C);
    m_2df7a8.Init((EngineProcesses*)static_cast<WorldCtxBase*>(ctx), 0x129960A0);
    m_2df7b4.Init((EngineProcesses*)static_cast<WorldCtxBase*>(ctx));   // ThingSource_Item; WorldCtxBase = EngineProcesses
    m_2df7d0.Init((EngineProcesses*)static_cast<WorldCtxBase*>(ctx), 0x1299AC6C);
    m_2df7dc.Init((EngineProcesses*)static_cast<WorldCtxBase*>(ctx), 0x1299609F);
    m_2df7e8.Bind(ctx);
    m_2df80c.Init((EngineProcesses*)static_cast<WorldCtxBase*>(ctx), 0x129A4AB6);
    m_2df818.Init((EngineProcesses*)static_cast<WorldCtxBase*>(ctx), 0x129960A8);
    m_2df824.Init((EngineProcesses*)static_cast<WorldCtxBase*>(ctx), 0x129BAA2D);
    m_2df830.Init((EngineProcesses*)static_cast<WorldCtxBase*>(ctx), 0x129A97D6);
    m_2df83c.Init((EngineProcesses*)static_cast<WorldCtxBase*>(ctx), 0x23E3064E);
    if (!ok)
        goto done;
    }
    ok = AddPool(&m_f1010, &m_2df7a8, 0x129960A0, 0, m_279be0, (u16)(sizeof(void*) == 8 ? sizeof(m_279be0[0]) : 0x170) , 0xC0, "EventSequence", 0);
    if (!ok)
        goto done;
    ok = AddPool(&m_f1010, &m_2df6d0, 0x18721B16, -1, m_2a2930, (u16)(sizeof(void*) == 8 ? sizeof(m_2a2930[0]) : 0x10F0) , 8, "Kart", 3);
    if (!ok)
        goto done;
    ok = AddPool(&m_f1010, &m_2df7e8, 0x129A6FB6, -1, m_2ab0b0, (u16)(sizeof(void*) == 8 ? sizeof(m_2ab0b0[0]) : 0x190) , 0x32, "Projectile", 2);
    if (!ok)
        goto done;
    ok = AddPool(&m_f1010, &m_2df818, 0x129960A8, 0, m_2b22d0, (u16)(sizeof(void*) == 8 ? sizeof(m_2b22d0[0]) : 0x170) , 0x80, "SoundSequence", 0);
    if (!ok)
        goto done;
    ok = AddPool(&m_f1010, &m_2df778, 0x129A4A7E, -1, m_23d320, (u16)(sizeof(void*) == 8 ? sizeof(m_23d320[0]) : 0x220) , 0x96, "Destructible", 3);
    if (!ok)
        goto done;
    ok = AddPool(&m_f1010, &m_2df7b4, 0x129B0D7B, -1, m_28afe0, (u16)(sizeof(void*) == 8 ? sizeof(m_28afe0[0]) : 0x190) , 0xA0, "Item", 3);
    if (!ok)
        goto done;
    ok = AddPool(&m_f1010, &m_2df76c, 0x129A48F7, -1, m_231320, (u16)(sizeof(void*) == 8 ? sizeof(m_231320[0]) : 0x180) , 0x80, "Debris", 3);
    if (!ok)
        goto done;
    ok = AddPool(&m_f1010, &m_2df79c, 0x129A491C, 0, m_26b5e0, (u16)(sizeof(void*) == 8 ? sizeof(m_26b5e0[0]) : 0x170) , 0xA0, "Emitter", 0);
    if (!ok)
        goto done;
    ok = AddPool(&m_f1010, &m_2df7dc, 0x1299609F, 0, m_29ab30, (u16)(sizeof(void*) == 8 ? sizeof(m_29ab30[0]) : 0x240) , 0x38, "Motion", 0);
    if (!ok)
        goto done;
    ok = AddPool(&m_f1010, &m_2df7d0, 0x1299AC6C, -1, m_29a9e0, (u16)(sizeof(void*) == 8 ? sizeof(m_29a9e0[0]) : 0x150) , 1, "Looker", 0);
    if (!ok)
        goto done;
    ok = AddPool(&m_f1010, &m_2df784, 0x129B5A1D, -1, m_2511e0, (u16)(sizeof(void*) == 8 ? sizeof(m_2511e0[0]) : 0x280) , 0x18, "PhysicalObject", 3);
    if (!ok)
        goto done;
    ok = AddPool(&m_f1010, &m_2df790, 0x129B5A1C, -1, m_254de0, (u16)(sizeof(void*) == 8 ? sizeof(m_254de0[0]) : 0x2D0) , 0x80, "Movable", 3);
    if (!ok)
        goto done;
    ok = AddPool(&m_f1010, &m_2df824, 0x129BAA2D, -1, m_2bdad0, (u16)(sizeof(void*) == 8 ? sizeof(m_2bdad0[0]) : 0xBC0) , 0x20, "Tracer", 0);
    if (!ok)
        goto done;
    ok = AddPool(&m_f1010, &m_2df720, 0x129BAA2E, 0, m_f8b20, (u16)(sizeof(void*) == 8 ? sizeof(m_f8b20[0]) : 0x1F0) , 0x1F4, "Attach", 0);
    if (!ok)
        goto done;
    ok = AddPool(&m_f1010, &m_2df72c, 0x129A71C4, -1, m_1353e0, (u16)(sizeof(void*) == 8 ? sizeof(m_1353e0[0]) : 0x810) , 0x1F4, "Critter", 3);
    if (!ok)
        goto done;
    ok = AddPool(&m_f1010, &m_2df80c, 0x129A4AB6, 0, m_2afed0, (u16)(sizeof(void*) == 8 ? sizeof(m_2afed0[0]) : 0x240) , 0x10, "RadarBlip", 0);
    if (!ok)
        goto done;
    ok = AddPool(&m_f1010, &m_2df830, 0x129A97D6, 0, m_2d52d0, (u16)(sizeof(void*) == 8 ? sizeof(m_2d52d0[0]) : 0xF00) , 8, "WildCard", 0);
    if (!ok)
        goto done;
    ok = AddPool(&m_f1010, &m_2df83c, 0x23E3064E, -1, m_2dcad0, (u16)(sizeof(void*) == 8 ? sizeof(m_2dcad0[0]) : 0x160) , 0x20, "Lightning", 0);
    if (!ok)
        goto done;
    ok = m_f6538.Create(m_1bc.Ctx());
    if (!ok)
        goto done;
    ok = m_f656c.Create(1000, 2000);
    if (!ok)
        goto done;
    ok = m_f659c.Create(0x40, 0x40);
    if (!ok)
        goto done;
    ok = m_f6ea0.Create(0);
    if (!ok)
        goto done;
    ok = m_world.Init((EngineProcesses*)static_cast<WorldCtxBase*>(m_1bc.Ctx()));
    if (!ok)
        goto done;
    m_network.Create();
    m_2e90dc.Create(&m_network, &m_2040, (TimeService*)m_1a0);
    ok = m_f65e0.Create(4);
    if (!ok)
        goto done;
    RandomNumberGenerator_Init();
    ok = m_1bc.StartTime(&m_time, 1)
        && m_1bc.StartSound(&m_sound, 1)
        && m_1bc.StartPools(&m_f1010, 1)
        && m_1bc.StartF6538(&m_f6538, 1)
        && m_1bc.StartFiles(&m_fileStreaming, 1)
        && m_1bc.StartWorld(&m_world, 0)
        && m_1bc.StartRules(&m_2040, 1)
        && m_1bc.StartSpheres(&m_sphereTree, 0)
        && m_1bc.StartCollisions(&m_collisions, 1)
        && m_1bc.StartE27B0(&m_e27b0, 1)
        && m_1bc.StartF659C(&m_f659c, 0)
        && m_1bc.StartF6EA0(&m_f6ea0, 0)
        && m_1bc.StartE2750(&m_e2750, 0)
        && m_1bc.StartConsole(&m_console, 1)
        && m_1bc.StartF0FAC(&m_f0fac, 1)
        && m_1bc.StartInput(&m_input, 1)
        && m_1bc.StartPlayers(&m_players, 0);
    if (!ok)
        goto done;
    if (m_2040.SetProgressiveScan(0x22, 0x23))
        m_2040.SetCodeVariable(0x6D, 0, 1, 0, 0, 0);
    if (m_network.IsValid()) {
        ok = m_1bc.StartNetwork(&m_network, 1);
        if (!ok)
            goto done;
        if (((Options*&)sbi::CmdLine::s_pInstance)->IsSet("-network"))
            m_2040.SetCodeVariable(0x2BC, 0, 0, 0, 0, 0);
    }
    if (m_1a4.SetNextState(&m_2e8f1c, &m_2e8b40) == &m_2e8f1c)
        goto done;
fail:
    ok = false;
done:
    m_48 = ok;
    if (m_demo && !m_demo->m_attract)
        m_2040.SetCodeVariable(0x198, 0, 1, 0, 0, 0);
    else
        m_2040.SetCodeVariable(0x198, 0, 0, 0, 0, 0);
    return m_48;
}

// FUNCTION: PMR 0x00408F30 sym=?Track@SignalConnection@sbi@@UAEXPAVSignalBase@2@PAX@Z
// FUNCTION: PMR 0x00408F60 sym=?IsValid@SignalConnection@sbi@@UBE_NXZ
// FUNCTION: PMR 0x00408F50 sym=?Release@SignalConnection@sbi@@UAEXXZ
// FUNCTION: PMR 0x004060D0 sym=?Reset@SignalConnection@sbi@@UAEXXZ
// FUNCTION: PMR 0x00408FE0 sym=??_GSignalConnection@sbi@@UAEPAXI@Z
// FUNCTION: PMR 0x00408F70 sym=??1SignalConnection@sbi@@UAE@XZ
// FUNCTION: PMR 0x00409770 sym=?Track@NetSignalConnection@@UAEXPAVSignal@net@sbi@@PAX@Z
// FUNCTION: PMR 0x00409710 sym=??1NetSignalConnection@@UAE@XZ
// FUNCTION: PMR 0x004097B0 sym=??_GNetSignalConnection@@UAEPAXI@Z

// FUNCTION: PMR 0x00406090 sym=??_GSignalConnectionBase@sbi@@UAEPAXI@Z
// FUNCTION: PMR 0x00406100 sym=??_GSignalConnection@net@sbi@@UAEPAXI@Z
// FUNCTION: PMR 0x00406160 sym=??_GNetObjectUpdateSlot@net@sbi@@UAEPAXI@Z
// FUNCTION: PMR 0x00406210 sym=??_GNetSourceBase@@UAEPAXI@Z
// FUNCTION: PMR 0x00406080 sym=??1SignalConnectionBase@sbi@@UAE@XZ
// FUNCTION: PMR 0x004060F0 sym=??1SignalConnection@net@sbi@@UAE@XZ
// FUNCTION: PMR 0x00406150 sym=??1NetObjectUpdateSlot@net@sbi@@UAE@XZ
// FUNCTION: PMR 0x004068B0 sym=??1NetSourceBase@@UAE@XZ

// FUNCTION: PMR 0x0040AB10 // PSP: NetStateManager::NetStateManager()
NetStateManager::NetStateManager()
{
}
#if !defined(_MSC_VER)
void NetStateManager::Create(Network_Process_Game* network, GameSettings_Process_Game* settings, TimeService* time)
{
    m_88 = 0;
    m_network = network;
    m_settings = settings;
    m_time = time;
    m_d0 = 0;
    m_d1 = 0;
    m_510 = 0;
    m_514 = 0;
    pad515 = 0;
    m_516 = 0;
    m_53c = 0;
    m_548 = 0;
    m_549 = 0;
    m_54c = 0;
    m_550 = 0;
    m_84 = 0;
    if (((Network_Process*)network)->m_engine) {
        m_stateID = 1;
        m_state = static_cast<NetReadyState*>(this);
    } else {
        m_stateID = 0;
        m_state = static_cast<NetDisabledState*>(this);
    }
}
struct NetKartData;
LinkTarget14::~LinkTarget14()
{
    typedef NetSource_Game<NetMessageSource_Game<2>, NetObjectSource_Game<NetKartData, 1> > KartNetSource;
    KartNetSource* s = reinterpret_cast<KartNetSource*>(this);
    s->NetObjectSource_Game<NetKartData, 1>::m_connection.Disconnect();
    s->NetMessageSource_Game<2>::m_connection.Disconnect();
}
static_assert(sizeof(NetSource_Game<NetMessageSource_Game<2>, NetObjectSource_Game<NetKartData, 1> >) + 0x10 == sizeof(LinkTarget14), "the kart manager's NetSource part (+0x20 .. +0x88)");
void NetStateManager::Destroy()
{
    if (m_d1)
        m_group.m_0 = 0;
    m_9c.Disconnect();
    m_90.Reset();
}
#endif
// FUNCTION: PMR 0x00409D50 sym=??1NetStateManager@@UAE@XZ
// FUNCTION: PMR 0x0040CAD0 sym=??_GNetStateManager@@UAEPAXI@Z
// FUNCTION: PMR 0x00409F20 sym=??0NetGroupedState@@QAE@XZ
// FUNCTION: PMR 0x00409FF0 sym=??0NetGameSessionState@@QAE@XZ
// FUNCTION: PMR 0x0040A0C0 sym=??0NetGameLoadingState@@QAE@XZ
// FUNCTION: PMR 0x0040A170 sym=??0NetGameState@@QAE@XZ
// FUNCTION: PMR 0x004093F0 sym=??0NetState@@QAE@XZ
// FUNCTION: PMR 0x00409400 sym=??0NetDisableFunc@@QAE@XZ
// FUNCTION: PMR 0x00409410 sym=??0NetLeaveGroupFunc@@QAE@XZ
// FUNCTION: PMR 0x00409420 sym=??0NetCreateSessionFunc@@QAE@XZ
// FUNCTION: PMR 0x00409430 sym=??0NetJoinSessionFunc@@QAE@XZ
// FUNCTION: PMR 0x00409440 sym=??0NetSessionFunc@@QAE@XZ
// FUNCTION: PMR 0x00409450 sym=??0NetSetSessionFunc@@QAE@XZ
// FUNCTION: PMR 0x00409460 sym=??0NetLeaveSessionFunc@@QAE@XZ
// FUNCTION: PMR 0x00409470 sym=??0NetGameLoadingFunc@@QAE@XZ
// FUNCTION: PMR 0x00409480 sym=??0NetLeaveGameFunc@@QAE@XZ
// FUNCTION: PMR 0x00406130 sym=??_GMessageSlot@net@sbi@@UAEPAXI@Z
// FUNCTION: PMR 0x00406280 sym=??_GNetworkProcessSlot@@UAEPAXI@Z
// FUNCTION: PMR 0x00406310 sym=??_GNetOperations@@UAEPAXI@Z
// FUNCTION: PMR 0x004094B0 sym=??_G?$CompletionHandler@VConnectionToken@net@sbi@@@net@sbi@@UAEPAXI@Z
// FUNCTION: PMR 0x004094D0 sym=??_G?$CompletionHandler@VSessionToken@net@sbi@@@net@sbi@@UAEPAXI@Z
// FUNCTION: PMR 0x00406120 sym=??1MessageSlot@net@sbi@@UAE@XZ
// FUNCTION: PMR 0x00406270 sym=??1NetworkProcessSlot@@UAE@XZ
// FUNCTION: PMR 0x00406330 sym=??1NetOperations@@UAE@XZ
// FUNCTION: PMR 0x00408E20 sym=??1?$CompletionHandler@VConnectionToken@net@sbi@@@net@sbi@@UAE@XZ
// FUNCTION: PMR 0x00408E30 sym=??1?$CompletionHandler@VSessionToken@net@sbi@@@net@sbi@@UAE@XZ
// FUNCTION: PMR 0x00409EE0 sym=??_ENetReadyState@@W3AEPAXI@Z
// FUNCTION: PMR 0x00409EF0 sym=??_ENetReadyState@@W7AEPAXI@Z
// FUNCTION: PMR 0x00409FB0 sym=??_ENetGroupedState@@W3AEPAXI@Z
// FUNCTION: PMR 0x00409FC0 sym=??_ENetGroupedState@@W7AEPAXI@Z
// FUNCTION: PMR 0x00409FD0 sym=??_ENetGroupedState@@WM@AEPAXI@Z
// FUNCTION: PMR 0x00409FE0 sym=??_ENetGroupedState@@WBA@AEPAXI@Z
// FUNCTION: PMR 0x0040A070 sym=??_ENetGameSessionState@@W3AEPAXI@Z
// FUNCTION: PMR 0x0040A080 sym=??_ENetGameSessionState@@W7AEPAXI@Z
// FUNCTION: PMR 0x0040A090 sym=??_ENetGameSessionState@@WM@AEPAXI@Z
// FUNCTION: PMR 0x0040A0A0 sym=??_ENetGameSessionState@@WBA@AEPAXI@Z
// FUNCTION: PMR 0x0040A0B0 sym=??_ENetGameSessionState@@WBE@AEPAXI@Z
// FUNCTION: PMR 0x00409240 sym=??1NetDisabledState@@UAE@XZ
// FUNCTION: PMR 0x00409270 sym=??1NetReadyState@@UAE@XZ
// FUNCTION: PMR 0x00409320 sym=??1NetGroupedState@@UAE@XZ
// FUNCTION: PMR 0x004092B0 sym=??1NetGameSessionState@@UAE@XZ
// FUNCTION: PMR 0x00409F00 sym=??_GNetReadyState@@UAEPAXI@Z
// FUNCTION: PMR 0x0040A150 sym=??_GNetGroupedState@@UAEPAXI@Z
// FUNCTION: PMR 0x0040A220 sym=??_GNetGameSessionState@@UAEPAXI@Z
// FUNCTION: PMR 0x00409490 sym=??_GNetState@@UAEPAXI@Z

// FUNCTION: PMR 0x0040ACC0 sym=?IsHost@NetStateManager@@UBE_NXZ
// FUNCTION: PMR 0x0040ACD0 sym=?OpGetPlayerIndex@NetStateManager@@UBEHXZ
// FUNCTION: PMR 0x0040ACF0 sym=?OpGetSessionPlayers@NetStateManager@@UBEHXZ

// FUNCTION: PMR 0x0040AD00 sym=??_ENetStateManager@@W3AEPAXI@Z
// FUNCTION: PMR 0x0040AD10 sym=?OpStartPlatform@NetStateManager@@W3AEXXZ
// FUNCTION: PMR 0x0040AD20 sym=?OpStopPlatform@NetStateManager@@W3AEXXZ
// FUNCTION: PMR 0x0040AD30 sym=?OpRefreshGroups@NetStateManager@@W3AEXXZ
// FUNCTION: PMR 0x0040AD40 sym=?OpHostGroup@NetStateManager@@W3AEXPBDH@Z
// FUNCTION: PMR 0x0040AD50 sym=?OpJoinGroup@NetStateManager@@W3AEXUEndPoint@net@sbi@@@Z
// FUNCTION: PMR 0x0040AD60 sym=?OpLeaveGroup@NetStateManager@@W3AEXXZ
// FUNCTION: PMR 0x0040AD70 sym=?OpCreateSession@NetStateManager@@W3AEXXZ
// FUNCTION: PMR 0x0040AD80 sym=?OpJoinSession@NetStateManager@@W3AEXXZ
// FUNCTION: PMR 0x0040AD90 sym=?OpLeaveSession@NetStateManager@@W3AEXXZ
// FUNCTION: PMR 0x0040ADA0 sym=?OpSelectCharacter@NetStateManager@@W3AEX_N@Z
// FUNCTION: PMR 0x0040ADB0 sym=?OpGetPlayerIndex@NetStateManager@@W3BEHXZ
// FUNCTION: PMR 0x0040ADC0 sym=?OpGetSessionPlayers@NetStateManager@@W3BEHXZ
// FUNCTION: PMR 0x0040ADD0 sym=?OpSetSessionLocked@NetStateManager@@W3AEX_N@Z
// FUNCTION: PMR 0x0040ADE0 sym=?OpStartGameLoading@NetStateManager@@W3AEXXZ
// FUNCTION: PMR 0x0040ADF0 sym=?OpSetLoadingComplete@NetStateManager@@W3AEXXZ
// FUNCTION: PMR 0x0040AE00 sym=?OpStartGame@NetStateManager@@W3AEXXZ
// FUNCTION: PMR 0x0040AE10 sym=?OpSetGameComplete@NetStateManager@@W3AEXXZ
// FUNCTION: PMR 0x0040AE20 sym=??_ENetStateManager@@W7AEPAXI@Z
// FUNCTION: PMR 0x0040AE30 sym=?OpStartPlatform@NetStateManager@@W7AEXXZ
// FUNCTION: PMR 0x0040AE40 sym=?OpStopPlatform@NetStateManager@@W7AEXXZ
// FUNCTION: PMR 0x0040AE50 sym=?OpRefreshGroups@NetStateManager@@W7AEXXZ
// FUNCTION: PMR 0x0040AE60 sym=?OpHostGroup@NetStateManager@@W7AEXPBDH@Z
// FUNCTION: PMR 0x0040AE70 sym=?OpJoinGroup@NetStateManager@@W7AEXUEndPoint@net@sbi@@@Z
// FUNCTION: PMR 0x0040AE80 sym=?OpLeaveGroup@NetStateManager@@W7AEXXZ
// FUNCTION: PMR 0x0040AE90 sym=?OpCreateSession@NetStateManager@@W7AEXXZ
// FUNCTION: PMR 0x0040AEA0 sym=?OpJoinSession@NetStateManager@@W7AEXXZ
// FUNCTION: PMR 0x0040AEB0 sym=?OpLeaveSession@NetStateManager@@W7AEXXZ
// FUNCTION: PMR 0x0040AEC0 sym=?OpSelectCharacter@NetStateManager@@W7AEX_N@Z
// FUNCTION: PMR 0x0040AED0 sym=?OpGetPlayerIndex@NetStateManager@@W7BEHXZ
// FUNCTION: PMR 0x0040AEE0 sym=?OpGetSessionPlayers@NetStateManager@@W7BEHXZ
// FUNCTION: PMR 0x0040AEF0 sym=?OpSetSessionLocked@NetStateManager@@W7AEX_N@Z
// FUNCTION: PMR 0x0040AF00 sym=?OpStartGameLoading@NetStateManager@@W7AEXXZ
// FUNCTION: PMR 0x0040AF10 sym=?OpSetLoadingComplete@NetStateManager@@W7AEXXZ
// FUNCTION: PMR 0x0040AF20 sym=?OpStartGame@NetStateManager@@W7AEXXZ
// FUNCTION: PMR 0x0040AF30 sym=?OpSetGameComplete@NetStateManager@@W7AEXXZ
// FUNCTION: PMR 0x0040AF40 sym=??_ENetStateManager@@WM@AEPAXI@Z
// FUNCTION: PMR 0x0040AF50 sym=?OpStartPlatform@NetStateManager@@WM@AEXXZ
// FUNCTION: PMR 0x0040AF60 sym=?OpStopPlatform@NetStateManager@@WM@AEXXZ
// FUNCTION: PMR 0x0040AF70 sym=?OpRefreshGroups@NetStateManager@@WM@AEXXZ
// FUNCTION: PMR 0x0040AF80 sym=?OpHostGroup@NetStateManager@@WM@AEXPBDH@Z
// FUNCTION: PMR 0x0040AF90 sym=?OpJoinGroup@NetStateManager@@WM@AEXUEndPoint@net@sbi@@@Z
// FUNCTION: PMR 0x0040AFA0 sym=?OpLeaveGroup@NetStateManager@@WM@AEXXZ
// FUNCTION: PMR 0x0040AFB0 sym=?OpCreateSession@NetStateManager@@WM@AEXXZ
// FUNCTION: PMR 0x0040AFC0 sym=?OpJoinSession@NetStateManager@@WM@AEXXZ
// FUNCTION: PMR 0x0040AFD0 sym=?OpLeaveSession@NetStateManager@@WM@AEXXZ
// FUNCTION: PMR 0x0040AFE0 sym=?OpSelectCharacter@NetStateManager@@WM@AEX_N@Z
// FUNCTION: PMR 0x0040AFF0 sym=?OpGetPlayerIndex@NetStateManager@@WM@BEHXZ
// FUNCTION: PMR 0x0040B000 sym=?OpGetSessionPlayers@NetStateManager@@WM@BEHXZ
// FUNCTION: PMR 0x0040B010 sym=?OpSetSessionLocked@NetStateManager@@WM@AEX_N@Z
// FUNCTION: PMR 0x0040B020 sym=?OpStartGameLoading@NetStateManager@@WM@AEXXZ
// FUNCTION: PMR 0x0040B030 sym=?OpSetLoadingComplete@NetStateManager@@WM@AEXXZ
// FUNCTION: PMR 0x0040B040 sym=?OpStartGame@NetStateManager@@WM@AEXXZ
// FUNCTION: PMR 0x0040B050 sym=?OpSetGameComplete@NetStateManager@@WM@AEXXZ
// FUNCTION: PMR 0x0040B060 sym=??_ENetStateManager@@WBA@AEPAXI@Z
// FUNCTION: PMR 0x0040B070 sym=?OpStartPlatform@NetStateManager@@WBA@AEXXZ
// FUNCTION: PMR 0x0040B080 sym=?OpStopPlatform@NetStateManager@@WBA@AEXXZ
// FUNCTION: PMR 0x0040B090 sym=?OpRefreshGroups@NetStateManager@@WBA@AEXXZ
// FUNCTION: PMR 0x0040B0A0 sym=?OpHostGroup@NetStateManager@@WBA@AEXPBDH@Z
// FUNCTION: PMR 0x0040B0B0 sym=?OpJoinGroup@NetStateManager@@WBA@AEXUEndPoint@net@sbi@@@Z
// FUNCTION: PMR 0x0040B0C0 sym=?OpLeaveGroup@NetStateManager@@WBA@AEXXZ
// FUNCTION: PMR 0x0040B0D0 sym=?OpCreateSession@NetStateManager@@WBA@AEXXZ
// FUNCTION: PMR 0x0040B0E0 sym=?OpJoinSession@NetStateManager@@WBA@AEXXZ
// FUNCTION: PMR 0x0040B0F0 sym=?OpLeaveSession@NetStateManager@@WBA@AEXXZ
// FUNCTION: PMR 0x0040B100 sym=?OpSelectCharacter@NetStateManager@@WBA@AEX_N@Z
// FUNCTION: PMR 0x0040B110 sym=?OpGetPlayerIndex@NetStateManager@@WBA@BEHXZ
// FUNCTION: PMR 0x0040B120 sym=?OpGetSessionPlayers@NetStateManager@@WBA@BEHXZ
// FUNCTION: PMR 0x0040B130 sym=?OpSetSessionLocked@NetStateManager@@WBA@AEX_N@Z
// FUNCTION: PMR 0x0040B140 sym=?OpStartGameLoading@NetStateManager@@WBA@AEXXZ
// FUNCTION: PMR 0x0040B150 sym=?OpSetLoadingComplete@NetStateManager@@WBA@AEXXZ
// FUNCTION: PMR 0x0040B160 sym=?OpStartGame@NetStateManager@@WBA@AEXXZ
// FUNCTION: PMR 0x0040B170 sym=?OpSetGameComplete@NetStateManager@@WBA@AEXXZ
// FUNCTION: PMR 0x0040B180 sym=?IsHost@NetStateManager@@WM@BE_NXZ
// FUNCTION: PMR 0x0040B190 sym=??_ENetStateManager@@WBE@AEPAXI@Z
// FUNCTION: PMR 0x0040B1A0 sym=?OpStartPlatform@NetStateManager@@WBE@AEXXZ
// FUNCTION: PMR 0x0040B1B0 sym=?OpStopPlatform@NetStateManager@@WBE@AEXXZ
// FUNCTION: PMR 0x0040B1C0 sym=?OpRefreshGroups@NetStateManager@@WBE@AEXXZ
// FUNCTION: PMR 0x0040B1D0 sym=?OpHostGroup@NetStateManager@@WBE@AEXPBDH@Z
// FUNCTION: PMR 0x0040B1E0 sym=?OpJoinGroup@NetStateManager@@WBE@AEXUEndPoint@net@sbi@@@Z
// FUNCTION: PMR 0x0040B1F0 sym=?OpLeaveGroup@NetStateManager@@WBE@AEXXZ
// FUNCTION: PMR 0x0040B200 sym=?OpCreateSession@NetStateManager@@WBE@AEXXZ
// FUNCTION: PMR 0x0040B210 sym=?OpJoinSession@NetStateManager@@WBE@AEXXZ
// FUNCTION: PMR 0x0040B220 sym=?OpLeaveSession@NetStateManager@@WBE@AEXXZ
// FUNCTION: PMR 0x0040B230 sym=?OpSelectCharacter@NetStateManager@@WBE@AEX_N@Z
// FUNCTION: PMR 0x0040B240 sym=?OpGetPlayerIndex@NetStateManager@@WBE@BEHXZ
// FUNCTION: PMR 0x0040B250 sym=?OpGetSessionPlayers@NetStateManager@@WBE@BEHXZ
// FUNCTION: PMR 0x0040B260 sym=?OpSetSessionLocked@NetStateManager@@WBE@AEX_N@Z
// FUNCTION: PMR 0x0040B270 sym=?OpStartGameLoading@NetStateManager@@WBE@AEXXZ
// FUNCTION: PMR 0x0040B280 sym=?OpSetLoadingComplete@NetStateManager@@WBE@AEXXZ
// FUNCTION: PMR 0x0040B290 sym=?OpStartGame@NetStateManager@@WBE@AEXXZ
// FUNCTION: PMR 0x0040B2A0 sym=?OpSetGameComplete@NetStateManager@@WBE@AEXXZ
// FUNCTION: PMR 0x0040B2B0 sym=??_ENetStateManager@@WBI@AEPAXI@Z
// FUNCTION: PMR 0x0040B2C0 sym=?OpStartPlatform@NetStateManager@@WBI@AEXXZ
// FUNCTION: PMR 0x0040B2D0 sym=?OpStopPlatform@NetStateManager@@WBI@AEXXZ
// FUNCTION: PMR 0x0040B2E0 sym=?OpRefreshGroups@NetStateManager@@WBI@AEXXZ
// FUNCTION: PMR 0x0040B2F0 sym=?OpHostGroup@NetStateManager@@WBI@AEXPBDH@Z
// FUNCTION: PMR 0x0040B300 sym=?OpJoinGroup@NetStateManager@@WBI@AEXUEndPoint@net@sbi@@@Z
// FUNCTION: PMR 0x0040B310 sym=?OpLeaveGroup@NetStateManager@@WBI@AEXXZ
// FUNCTION: PMR 0x0040B320 sym=?OpCreateSession@NetStateManager@@WBI@AEXXZ
// FUNCTION: PMR 0x0040B330 sym=?OpJoinSession@NetStateManager@@WBI@AEXXZ
// FUNCTION: PMR 0x0040B340 sym=?OpLeaveSession@NetStateManager@@WBI@AEXXZ
// FUNCTION: PMR 0x0040B350 sym=?OpSelectCharacter@NetStateManager@@WBI@AEX_N@Z
// FUNCTION: PMR 0x0040B360 sym=?OpGetPlayerIndex@NetStateManager@@WBI@BEHXZ
// FUNCTION: PMR 0x0040B370 sym=?OpGetSessionPlayers@NetStateManager@@WBI@BEHXZ
// FUNCTION: PMR 0x0040B380 sym=?OpSetSessionLocked@NetStateManager@@WBI@AEX_N@Z
// FUNCTION: PMR 0x0040B390 sym=?OpStartGameLoading@NetStateManager@@WBI@AEXXZ
// FUNCTION: PMR 0x0040B3A0 sym=?OpSetLoadingComplete@NetStateManager@@WBI@AEXXZ
// FUNCTION: PMR 0x0040B3B0 sym=?OpStartGame@NetStateManager@@WBI@AEXXZ
// FUNCTION: PMR 0x0040B3C0 sym=?OpSetGameComplete@NetStateManager@@WBI@AEXXZ
// FUNCTION: PMR 0x0040B3D0 sym=??_ENetStateManager@@WBM@AEPAXI@Z
// FUNCTION: PMR 0x0040B3E0 sym=?OpStartPlatform@NetStateManager@@WBM@AEXXZ
// FUNCTION: PMR 0x0040B3F0 sym=?OpStopPlatform@NetStateManager@@WBM@AEXXZ
// FUNCTION: PMR 0x0040B400 sym=?OpRefreshGroups@NetStateManager@@WBM@AEXXZ
// FUNCTION: PMR 0x0040B410 sym=?OpHostGroup@NetStateManager@@WBM@AEXPBDH@Z
// FUNCTION: PMR 0x0040B420 sym=?OpJoinGroup@NetStateManager@@WBM@AEXUEndPoint@net@sbi@@@Z
// FUNCTION: PMR 0x0040B430 sym=?OpLeaveGroup@NetStateManager@@WBM@AEXXZ
// FUNCTION: PMR 0x0040B440 sym=?OpCreateSession@NetStateManager@@WBM@AEXXZ
// FUNCTION: PMR 0x0040B450 sym=?OpJoinSession@NetStateManager@@WBM@AEXXZ
// FUNCTION: PMR 0x0040B460 sym=?OpLeaveSession@NetStateManager@@WBM@AEXXZ
// FUNCTION: PMR 0x0040B470 sym=?OpSelectCharacter@NetStateManager@@WBM@AEX_N@Z
// FUNCTION: PMR 0x0040B480 sym=?OpGetPlayerIndex@NetStateManager@@WBM@BEHXZ
// FUNCTION: PMR 0x0040B490 sym=?OpGetSessionPlayers@NetStateManager@@WBM@BEHXZ
// FUNCTION: PMR 0x0040B4A0 sym=?OpSetSessionLocked@NetStateManager@@WBM@AEX_N@Z
// FUNCTION: PMR 0x0040B4B0 sym=?OpStartGameLoading@NetStateManager@@WBM@AEXXZ
// FUNCTION: PMR 0x0040B4C0 sym=?OpSetLoadingComplete@NetStateManager@@WBM@AEXXZ
// FUNCTION: PMR 0x0040B4D0 sym=?OpStartGame@NetStateManager@@WBM@AEXXZ
// FUNCTION: PMR 0x0040B4E0 sym=?OpSetGameComplete@NetStateManager@@WBM@AEXXZ
// FUNCTION: PMR 0x0040B4F0 sym=??_ENetStateManager@@WCA@AEPAXI@Z
// FUNCTION: PMR 0x0040B500 sym=?OpStartPlatform@NetStateManager@@WCA@AEXXZ
// FUNCTION: PMR 0x0040B510 sym=?OpStopPlatform@NetStateManager@@WCA@AEXXZ
// FUNCTION: PMR 0x0040B520 sym=?OpRefreshGroups@NetStateManager@@WCA@AEXXZ
// FUNCTION: PMR 0x0040B530 sym=?OpHostGroup@NetStateManager@@WCA@AEXPBDH@Z
// FUNCTION: PMR 0x0040B540 sym=?OpJoinGroup@NetStateManager@@WCA@AEXUEndPoint@net@sbi@@@Z
// FUNCTION: PMR 0x0040B550 sym=?OpLeaveGroup@NetStateManager@@WCA@AEXXZ
// FUNCTION: PMR 0x0040B560 sym=?OpCreateSession@NetStateManager@@WCA@AEXXZ
// FUNCTION: PMR 0x0040B570 sym=?OpJoinSession@NetStateManager@@WCA@AEXXZ
// FUNCTION: PMR 0x0040B580 sym=?OpLeaveSession@NetStateManager@@WCA@AEXXZ
// FUNCTION: PMR 0x0040B590 sym=?OpSelectCharacter@NetStateManager@@WCA@AEX_N@Z
// FUNCTION: PMR 0x0040B5A0 sym=?OpGetPlayerIndex@NetStateManager@@WCA@BEHXZ
// FUNCTION: PMR 0x0040B5B0 sym=?OpGetSessionPlayers@NetStateManager@@WCA@BEHXZ
// FUNCTION: PMR 0x0040B5C0 sym=?OpSetSessionLocked@NetStateManager@@WCA@AEX_N@Z
// FUNCTION: PMR 0x0040B5D0 sym=?OpStartGameLoading@NetStateManager@@WCA@AEXXZ
// FUNCTION: PMR 0x0040B5E0 sym=?OpSetLoadingComplete@NetStateManager@@WCA@AEXXZ
// FUNCTION: PMR 0x0040B5F0 sym=?OpStartGame@NetStateManager@@WCA@AEXXZ
// FUNCTION: PMR 0x0040B600 sym=?OpSetGameComplete@NetStateManager@@WCA@AEXXZ
// FUNCTION: PMR 0x0040B610 sym=??_ENetStateManager@@WCE@AEPAXI@Z
// FUNCTION: PMR 0x0040B620 sym=?OpStartPlatform@NetStateManager@@WCE@AEXXZ
// FUNCTION: PMR 0x0040B630 sym=?OpStopPlatform@NetStateManager@@WCE@AEXXZ
// FUNCTION: PMR 0x0040B640 sym=?OpRefreshGroups@NetStateManager@@WCE@AEXXZ
// FUNCTION: PMR 0x0040B650 sym=?OpHostGroup@NetStateManager@@WCE@AEXPBDH@Z
// FUNCTION: PMR 0x0040B660 sym=?OpJoinGroup@NetStateManager@@WCE@AEXUEndPoint@net@sbi@@@Z
// FUNCTION: PMR 0x0040B670 sym=?OpLeaveGroup@NetStateManager@@WCE@AEXXZ
// FUNCTION: PMR 0x0040B680 sym=?OpCreateSession@NetStateManager@@WCE@AEXXZ
// FUNCTION: PMR 0x0040B690 sym=?OpJoinSession@NetStateManager@@WCE@AEXXZ
// FUNCTION: PMR 0x0040B6A0 sym=?OpLeaveSession@NetStateManager@@WCE@AEXXZ
// FUNCTION: PMR 0x0040B6B0 sym=?OpSelectCharacter@NetStateManager@@WCE@AEX_N@Z
// FUNCTION: PMR 0x0040B6C0 sym=?OpGetPlayerIndex@NetStateManager@@WCE@BEHXZ
// FUNCTION: PMR 0x0040B6D0 sym=?OpGetSessionPlayers@NetStateManager@@WCE@BEHXZ
// FUNCTION: PMR 0x0040B6E0 sym=?OpSetSessionLocked@NetStateManager@@WCE@AEX_N@Z
// FUNCTION: PMR 0x0040B6F0 sym=?OpStartGameLoading@NetStateManager@@WCE@AEXXZ
// FUNCTION: PMR 0x0040B700 sym=?OpSetLoadingComplete@NetStateManager@@WCE@AEXXZ
// FUNCTION: PMR 0x0040B710 sym=?OpStartGame@NetStateManager@@WCE@AEXXZ
// FUNCTION: PMR 0x0040B720 sym=?OpSetGameComplete@NetStateManager@@WCE@AEXXZ
// FUNCTION: PMR 0x0040B730 sym=?IsHost@NetStateManager@@WCA@BE_NXZ
// FUNCTION: PMR 0x0040B740 sym=??_ENetStateManager@@WCI@AEPAXI@Z
// FUNCTION: PMR 0x0040B750 sym=?OpStartPlatform@NetStateManager@@WCI@AEXXZ
// FUNCTION: PMR 0x0040B760 sym=?OpStopPlatform@NetStateManager@@WCI@AEXXZ
// FUNCTION: PMR 0x0040B770 sym=?OpRefreshGroups@NetStateManager@@WCI@AEXXZ
// FUNCTION: PMR 0x0040B780 sym=?OpHostGroup@NetStateManager@@WCI@AEXPBDH@Z
// FUNCTION: PMR 0x0040B790 sym=?OpJoinGroup@NetStateManager@@WCI@AEXUEndPoint@net@sbi@@@Z
// FUNCTION: PMR 0x0040B7A0 sym=?OpLeaveGroup@NetStateManager@@WCI@AEXXZ
// FUNCTION: PMR 0x0040B7B0 sym=?OpCreateSession@NetStateManager@@WCI@AEXXZ
// FUNCTION: PMR 0x0040B7C0 sym=?OpJoinSession@NetStateManager@@WCI@AEXXZ
// FUNCTION: PMR 0x0040B7D0 sym=?OpLeaveSession@NetStateManager@@WCI@AEXXZ
// FUNCTION: PMR 0x0040B7E0 sym=?OpSelectCharacter@NetStateManager@@WCI@AEX_N@Z
// FUNCTION: PMR 0x0040B7F0 sym=?OpGetPlayerIndex@NetStateManager@@WCI@BEHXZ
// FUNCTION: PMR 0x0040B800 sym=?OpGetSessionPlayers@NetStateManager@@WCI@BEHXZ
// FUNCTION: PMR 0x0040B810 sym=?OpSetSessionLocked@NetStateManager@@WCI@AEX_N@Z
// FUNCTION: PMR 0x0040B820 sym=?OpStartGameLoading@NetStateManager@@WCI@AEXXZ
// FUNCTION: PMR 0x0040B830 sym=?OpSetLoadingComplete@NetStateManager@@WCI@AEXXZ
// FUNCTION: PMR 0x0040B840 sym=?OpStartGame@NetStateManager@@WCI@AEXXZ
// FUNCTION: PMR 0x0040B850 sym=?OpSetGameComplete@NetStateManager@@WCI@AEXXZ
// FUNCTION: PMR 0x0040B860 sym=??_ENetStateManager@@WCM@AEPAXI@Z
// FUNCTION: PMR 0x0040B870 sym=?OpStartPlatform@NetStateManager@@WCM@AEXXZ
// FUNCTION: PMR 0x0040B880 sym=?OpStopPlatform@NetStateManager@@WCM@AEXXZ
// FUNCTION: PMR 0x0040B890 sym=?OpRefreshGroups@NetStateManager@@WCM@AEXXZ
// FUNCTION: PMR 0x0040B8A0 sym=?OpHostGroup@NetStateManager@@WCM@AEXPBDH@Z
// FUNCTION: PMR 0x0040B8B0 sym=?OpJoinGroup@NetStateManager@@WCM@AEXUEndPoint@net@sbi@@@Z
// FUNCTION: PMR 0x0040B8C0 sym=?OpLeaveGroup@NetStateManager@@WCM@AEXXZ
// FUNCTION: PMR 0x0040B8D0 sym=?OpCreateSession@NetStateManager@@WCM@AEXXZ
// FUNCTION: PMR 0x0040B8E0 sym=?OpJoinSession@NetStateManager@@WCM@AEXXZ
// FUNCTION: PMR 0x0040B8F0 sym=?OpLeaveSession@NetStateManager@@WCM@AEXXZ
// FUNCTION: PMR 0x0040B900 sym=?OpSelectCharacter@NetStateManager@@WCM@AEX_N@Z
// FUNCTION: PMR 0x0040B910 sym=?OpGetPlayerIndex@NetStateManager@@WCM@BEHXZ
// FUNCTION: PMR 0x0040B920 sym=?OpGetSessionPlayers@NetStateManager@@WCM@BEHXZ
// FUNCTION: PMR 0x0040B930 sym=?OpSetSessionLocked@NetStateManager@@WCM@AEX_N@Z
// FUNCTION: PMR 0x0040B940 sym=?OpStartGameLoading@NetStateManager@@WCM@AEXXZ
// FUNCTION: PMR 0x0040B950 sym=?OpSetLoadingComplete@NetStateManager@@WCM@AEXXZ
// FUNCTION: PMR 0x0040B960 sym=?OpStartGame@NetStateManager@@WCM@AEXXZ
// FUNCTION: PMR 0x0040B970 sym=?OpSetGameComplete@NetStateManager@@WCM@AEXXZ
// FUNCTION: PMR 0x0040B980 sym=??_ENetStateManager@@WDA@AEPAXI@Z
// FUNCTION: PMR 0x0040B990 sym=?OpStartPlatform@NetStateManager@@WDA@AEXXZ
// FUNCTION: PMR 0x0040B9A0 sym=?OpStopPlatform@NetStateManager@@WDA@AEXXZ
// FUNCTION: PMR 0x0040B9B0 sym=?OpRefreshGroups@NetStateManager@@WDA@AEXXZ
// FUNCTION: PMR 0x0040B9C0 sym=?OpHostGroup@NetStateManager@@WDA@AEXPBDH@Z
// FUNCTION: PMR 0x0040B9D0 sym=?OpJoinGroup@NetStateManager@@WDA@AEXUEndPoint@net@sbi@@@Z
// FUNCTION: PMR 0x0040B9E0 sym=?OpLeaveGroup@NetStateManager@@WDA@AEXXZ
// FUNCTION: PMR 0x0040B9F0 sym=?OpCreateSession@NetStateManager@@WDA@AEXXZ
// FUNCTION: PMR 0x0040BA00 sym=?OpJoinSession@NetStateManager@@WDA@AEXXZ
// FUNCTION: PMR 0x0040BA10 sym=?OpLeaveSession@NetStateManager@@WDA@AEXXZ
// FUNCTION: PMR 0x0040BA20 sym=?OpSelectCharacter@NetStateManager@@WDA@AEX_N@Z
// FUNCTION: PMR 0x0040BA30 sym=?OpGetPlayerIndex@NetStateManager@@WDA@BEHXZ
// FUNCTION: PMR 0x0040BA40 sym=?OpGetSessionPlayers@NetStateManager@@WDA@BEHXZ
// FUNCTION: PMR 0x0040BA50 sym=?OpSetSessionLocked@NetStateManager@@WDA@AEX_N@Z
// FUNCTION: PMR 0x0040BA60 sym=?OpStartGameLoading@NetStateManager@@WDA@AEXXZ
// FUNCTION: PMR 0x0040BA70 sym=?OpSetLoadingComplete@NetStateManager@@WDA@AEXXZ
// FUNCTION: PMR 0x0040BA80 sym=?OpStartGame@NetStateManager@@WDA@AEXXZ
// FUNCTION: PMR 0x0040BA90 sym=?OpSetGameComplete@NetStateManager@@WDA@AEXXZ
// FUNCTION: PMR 0x0040BAA0 sym=??_ENetStateManager@@WDE@AEPAXI@Z
// FUNCTION: PMR 0x0040BAB0 sym=?OpStartPlatform@NetStateManager@@WDE@AEXXZ
// FUNCTION: PMR 0x0040BAC0 sym=?OpStopPlatform@NetStateManager@@WDE@AEXXZ
// FUNCTION: PMR 0x0040BAD0 sym=?OpRefreshGroups@NetStateManager@@WDE@AEXXZ
// FUNCTION: PMR 0x0040BAE0 sym=?OpHostGroup@NetStateManager@@WDE@AEXPBDH@Z
// FUNCTION: PMR 0x0040BAF0 sym=?OpJoinGroup@NetStateManager@@WDE@AEXUEndPoint@net@sbi@@@Z
// FUNCTION: PMR 0x0040BB00 sym=?OpLeaveGroup@NetStateManager@@WDE@AEXXZ
// FUNCTION: PMR 0x0040BB10 sym=?OpCreateSession@NetStateManager@@WDE@AEXXZ
// FUNCTION: PMR 0x0040BB20 sym=?OpJoinSession@NetStateManager@@WDE@AEXXZ
// FUNCTION: PMR 0x0040BB30 sym=?OpLeaveSession@NetStateManager@@WDE@AEXXZ
// FUNCTION: PMR 0x0040BB40 sym=?OpSelectCharacter@NetStateManager@@WDE@AEX_N@Z
// FUNCTION: PMR 0x0040BB50 sym=?OpGetPlayerIndex@NetStateManager@@WDE@BEHXZ
// FUNCTION: PMR 0x0040BB60 sym=?OpGetSessionPlayers@NetStateManager@@WDE@BEHXZ
// FUNCTION: PMR 0x0040BB70 sym=?OpSetSessionLocked@NetStateManager@@WDE@AEX_N@Z
// FUNCTION: PMR 0x0040BB80 sym=?OpStartGameLoading@NetStateManager@@WDE@AEXXZ
// FUNCTION: PMR 0x0040BB90 sym=?OpSetLoadingComplete@NetStateManager@@WDE@AEXXZ
// FUNCTION: PMR 0x0040BBA0 sym=?OpStartGame@NetStateManager@@WDE@AEXXZ
// FUNCTION: PMR 0x0040BBB0 sym=?OpSetGameComplete@NetStateManager@@WDE@AEXXZ
// FUNCTION: PMR 0x0040BBC0 sym=??_ENetStateManager@@WDI@AEPAXI@Z
// FUNCTION: PMR 0x0040BBD0 sym=?OpStartPlatform@NetStateManager@@WDI@AEXXZ
// FUNCTION: PMR 0x0040BBE0 sym=?OpStopPlatform@NetStateManager@@WDI@AEXXZ
// FUNCTION: PMR 0x0040BBF0 sym=?OpRefreshGroups@NetStateManager@@WDI@AEXXZ
// FUNCTION: PMR 0x0040BC00 sym=?OpHostGroup@NetStateManager@@WDI@AEXPBDH@Z
// FUNCTION: PMR 0x0040BC10 sym=?OpJoinGroup@NetStateManager@@WDI@AEXUEndPoint@net@sbi@@@Z
// FUNCTION: PMR 0x0040BC20 sym=?OpLeaveGroup@NetStateManager@@WDI@AEXXZ
// FUNCTION: PMR 0x0040BC30 sym=?OpCreateSession@NetStateManager@@WDI@AEXXZ
// FUNCTION: PMR 0x0040BC40 sym=?OpJoinSession@NetStateManager@@WDI@AEXXZ
// FUNCTION: PMR 0x0040BC50 sym=?OpLeaveSession@NetStateManager@@WDI@AEXXZ
// FUNCTION: PMR 0x0040BC60 sym=?OpSelectCharacter@NetStateManager@@WDI@AEX_N@Z
// FUNCTION: PMR 0x0040BC70 sym=?OpGetPlayerIndex@NetStateManager@@WDI@BEHXZ
// FUNCTION: PMR 0x0040BC80 sym=?OpGetSessionPlayers@NetStateManager@@WDI@BEHXZ
// FUNCTION: PMR 0x0040BC90 sym=?OpSetSessionLocked@NetStateManager@@WDI@AEX_N@Z
// FUNCTION: PMR 0x0040BCA0 sym=?OpStartGameLoading@NetStateManager@@WDI@AEXXZ
// FUNCTION: PMR 0x0040BCB0 sym=?OpSetLoadingComplete@NetStateManager@@WDI@AEXXZ
// FUNCTION: PMR 0x0040BCC0 sym=?OpStartGame@NetStateManager@@WDI@AEXXZ
// FUNCTION: PMR 0x0040BCD0 sym=?OpSetGameComplete@NetStateManager@@WDI@AEXXZ
// FUNCTION: PMR 0x0040BCE0 sym=??_ENetStateManager@@WDM@AEPAXI@Z
// FUNCTION: PMR 0x0040BCF0 sym=?OpStartPlatform@NetStateManager@@WDM@AEXXZ
// FUNCTION: PMR 0x0040BD00 sym=?OpStopPlatform@NetStateManager@@WDM@AEXXZ
// FUNCTION: PMR 0x0040BD10 sym=?OpRefreshGroups@NetStateManager@@WDM@AEXXZ
// FUNCTION: PMR 0x0040BD20 sym=?OpHostGroup@NetStateManager@@WDM@AEXPBDH@Z
// FUNCTION: PMR 0x0040BD30 sym=?OpJoinGroup@NetStateManager@@WDM@AEXUEndPoint@net@sbi@@@Z
// FUNCTION: PMR 0x0040BD40 sym=?OpLeaveGroup@NetStateManager@@WDM@AEXXZ
// FUNCTION: PMR 0x0040BD50 sym=?OpCreateSession@NetStateManager@@WDM@AEXXZ
// FUNCTION: PMR 0x0040BD60 sym=?OpJoinSession@NetStateManager@@WDM@AEXXZ
// FUNCTION: PMR 0x0040BD70 sym=?OpLeaveSession@NetStateManager@@WDM@AEXXZ
// FUNCTION: PMR 0x0040BD80 sym=?OpSelectCharacter@NetStateManager@@WDM@AEX_N@Z
// FUNCTION: PMR 0x0040BD90 sym=?OpGetPlayerIndex@NetStateManager@@WDM@BEHXZ
// FUNCTION: PMR 0x0040BDA0 sym=?OpGetSessionPlayers@NetStateManager@@WDM@BEHXZ
// FUNCTION: PMR 0x0040BDB0 sym=?OpSetSessionLocked@NetStateManager@@WDM@AEX_N@Z
// FUNCTION: PMR 0x0040BDC0 sym=?OpStartGameLoading@NetStateManager@@WDM@AEXXZ
// FUNCTION: PMR 0x0040BDD0 sym=?OpSetLoadingComplete@NetStateManager@@WDM@AEXXZ
// FUNCTION: PMR 0x0040BDE0 sym=?OpStartGame@NetStateManager@@WDM@AEXXZ
// FUNCTION: PMR 0x0040BDF0 sym=?OpSetGameComplete@NetStateManager@@WDM@AEXXZ
// FUNCTION: PMR 0x0040BE00 sym=?IsHost@NetStateManager@@WDI@BE_NXZ
// FUNCTION: PMR 0x0040BE10 sym=??_ENetStateManager@@WEA@AEPAXI@Z
// FUNCTION: PMR 0x0040BE20 sym=?OpStartPlatform@NetStateManager@@WEA@AEXXZ
// FUNCTION: PMR 0x0040BE30 sym=?OpStopPlatform@NetStateManager@@WEA@AEXXZ
// FUNCTION: PMR 0x0040BE40 sym=?OpRefreshGroups@NetStateManager@@WEA@AEXXZ
// FUNCTION: PMR 0x0040BE50 sym=?OpHostGroup@NetStateManager@@WEA@AEXPBDH@Z
// FUNCTION: PMR 0x0040BE60 sym=?OpJoinGroup@NetStateManager@@WEA@AEXUEndPoint@net@sbi@@@Z
// FUNCTION: PMR 0x0040BE70 sym=?OpLeaveGroup@NetStateManager@@WEA@AEXXZ
// FUNCTION: PMR 0x0040BE80 sym=?OpCreateSession@NetStateManager@@WEA@AEXXZ
// FUNCTION: PMR 0x0040BE90 sym=?OpJoinSession@NetStateManager@@WEA@AEXXZ
// FUNCTION: PMR 0x0040BEA0 sym=?OpLeaveSession@NetStateManager@@WEA@AEXXZ
// FUNCTION: PMR 0x0040BEB0 sym=?OpSelectCharacter@NetStateManager@@WEA@AEX_N@Z
// FUNCTION: PMR 0x0040BEC0 sym=?OpGetPlayerIndex@NetStateManager@@WEA@BEHXZ
// FUNCTION: PMR 0x0040BED0 sym=?OpGetSessionPlayers@NetStateManager@@WEA@BEHXZ
// FUNCTION: PMR 0x0040BEE0 sym=?OpSetSessionLocked@NetStateManager@@WEA@AEX_N@Z
// FUNCTION: PMR 0x0040BEF0 sym=?OpStartGameLoading@NetStateManager@@WEA@AEXXZ
// FUNCTION: PMR 0x0040BF00 sym=?OpSetLoadingComplete@NetStateManager@@WEA@AEXXZ
// FUNCTION: PMR 0x0040BF10 sym=?OpStartGame@NetStateManager@@WEA@AEXXZ
// FUNCTION: PMR 0x0040BF20 sym=?OpSetGameComplete@NetStateManager@@WEA@AEXXZ
// FUNCTION: PMR 0x0040BF30 sym=??_ENetStateManager@@WEE@AEPAXI@Z
// FUNCTION: PMR 0x0040BF40 sym=?OpStartPlatform@NetStateManager@@WEE@AEXXZ
// FUNCTION: PMR 0x0040BF50 sym=?OpStopPlatform@NetStateManager@@WEE@AEXXZ
// FUNCTION: PMR 0x0040BF60 sym=?OpRefreshGroups@NetStateManager@@WEE@AEXXZ
// FUNCTION: PMR 0x0040BF70 sym=?OpHostGroup@NetStateManager@@WEE@AEXPBDH@Z
// FUNCTION: PMR 0x0040BF80 sym=?OpJoinGroup@NetStateManager@@WEE@AEXUEndPoint@net@sbi@@@Z
// FUNCTION: PMR 0x0040BF90 sym=?OpLeaveGroup@NetStateManager@@WEE@AEXXZ
// FUNCTION: PMR 0x0040BFA0 sym=?OpCreateSession@NetStateManager@@WEE@AEXXZ
// FUNCTION: PMR 0x0040BFB0 sym=?OpJoinSession@NetStateManager@@WEE@AEXXZ
// FUNCTION: PMR 0x0040BFC0 sym=?OpLeaveSession@NetStateManager@@WEE@AEXXZ
// FUNCTION: PMR 0x0040BFD0 sym=?OpSelectCharacter@NetStateManager@@WEE@AEX_N@Z
// FUNCTION: PMR 0x0040BFE0 sym=?OpGetPlayerIndex@NetStateManager@@WEE@BEHXZ
// FUNCTION: PMR 0x0040BFF0 sym=?OpGetSessionPlayers@NetStateManager@@WEE@BEHXZ
// FUNCTION: PMR 0x0040C000 sym=?OpSetSessionLocked@NetStateManager@@WEE@AEX_N@Z
// FUNCTION: PMR 0x0040C010 sym=?OpStartGameLoading@NetStateManager@@WEE@AEXXZ
// FUNCTION: PMR 0x0040C020 sym=?OpSetLoadingComplete@NetStateManager@@WEE@AEXXZ
// FUNCTION: PMR 0x0040C030 sym=?OpStartGame@NetStateManager@@WEE@AEXXZ
// FUNCTION: PMR 0x0040C040 sym=?OpSetGameComplete@NetStateManager@@WEE@AEXXZ
// FUNCTION: PMR 0x0040C050 sym=??_ENetStateManager@@WEI@AEPAXI@Z
// FUNCTION: PMR 0x0040C060 sym=?OpStartPlatform@NetStateManager@@WEI@AEXXZ
// FUNCTION: PMR 0x0040C070 sym=?OpStopPlatform@NetStateManager@@WEI@AEXXZ
// FUNCTION: PMR 0x0040C080 sym=?OpRefreshGroups@NetStateManager@@WEI@AEXXZ
// FUNCTION: PMR 0x0040C090 sym=?OpHostGroup@NetStateManager@@WEI@AEXPBDH@Z
// FUNCTION: PMR 0x0040C0A0 sym=?OpJoinGroup@NetStateManager@@WEI@AEXUEndPoint@net@sbi@@@Z
// FUNCTION: PMR 0x0040C0B0 sym=?OpLeaveGroup@NetStateManager@@WEI@AEXXZ
// FUNCTION: PMR 0x0040C0C0 sym=?OpCreateSession@NetStateManager@@WEI@AEXXZ
// FUNCTION: PMR 0x0040C0D0 sym=?OpJoinSession@NetStateManager@@WEI@AEXXZ
// FUNCTION: PMR 0x0040C0E0 sym=?OpLeaveSession@NetStateManager@@WEI@AEXXZ
// FUNCTION: PMR 0x0040C0F0 sym=?OpSelectCharacter@NetStateManager@@WEI@AEX_N@Z
// FUNCTION: PMR 0x0040C100 sym=?OpGetPlayerIndex@NetStateManager@@WEI@BEHXZ
// FUNCTION: PMR 0x0040C110 sym=?OpGetSessionPlayers@NetStateManager@@WEI@BEHXZ
// FUNCTION: PMR 0x0040C120 sym=?OpSetSessionLocked@NetStateManager@@WEI@AEX_N@Z
// FUNCTION: PMR 0x0040C130 sym=?OpStartGameLoading@NetStateManager@@WEI@AEXXZ
// FUNCTION: PMR 0x0040C140 sym=?OpSetLoadingComplete@NetStateManager@@WEI@AEXXZ
// FUNCTION: PMR 0x0040C150 sym=?OpStartGame@NetStateManager@@WEI@AEXXZ
// FUNCTION: PMR 0x0040C160 sym=?OpSetGameComplete@NetStateManager@@WEI@AEXXZ
// FUNCTION: PMR 0x0040C170 sym=??_ENetStateManager@@WEM@AEPAXI@Z
// FUNCTION: PMR 0x0040C180 sym=?OpStartPlatform@NetStateManager@@WEM@AEXXZ
// FUNCTION: PMR 0x0040C190 sym=?OpStopPlatform@NetStateManager@@WEM@AEXXZ
// FUNCTION: PMR 0x0040C1A0 sym=?OpRefreshGroups@NetStateManager@@WEM@AEXXZ
// FUNCTION: PMR 0x0040C1B0 sym=?OpHostGroup@NetStateManager@@WEM@AEXPBDH@Z
// FUNCTION: PMR 0x0040C1C0 sym=?OpJoinGroup@NetStateManager@@WEM@AEXUEndPoint@net@sbi@@@Z
// FUNCTION: PMR 0x0040C1D0 sym=?OpLeaveGroup@NetStateManager@@WEM@AEXXZ
// FUNCTION: PMR 0x0040C1E0 sym=?OpCreateSession@NetStateManager@@WEM@AEXXZ
// FUNCTION: PMR 0x0040C1F0 sym=?OpJoinSession@NetStateManager@@WEM@AEXXZ
// FUNCTION: PMR 0x0040C200 sym=?OpLeaveSession@NetStateManager@@WEM@AEXXZ
// FUNCTION: PMR 0x0040C210 sym=?OpSelectCharacter@NetStateManager@@WEM@AEX_N@Z
// FUNCTION: PMR 0x0040C220 sym=?OpGetPlayerIndex@NetStateManager@@WEM@BEHXZ
// FUNCTION: PMR 0x0040C230 sym=?OpGetSessionPlayers@NetStateManager@@WEM@BEHXZ
// FUNCTION: PMR 0x0040C240 sym=?OpSetSessionLocked@NetStateManager@@WEM@AEX_N@Z
// FUNCTION: PMR 0x0040C250 sym=?OpStartGameLoading@NetStateManager@@WEM@AEXXZ
// FUNCTION: PMR 0x0040C260 sym=?OpSetLoadingComplete@NetStateManager@@WEM@AEXXZ
// FUNCTION: PMR 0x0040C270 sym=?OpStartGame@NetStateManager@@WEM@AEXXZ
// FUNCTION: PMR 0x0040C280 sym=?OpSetGameComplete@NetStateManager@@WEM@AEXXZ
// FUNCTION: PMR 0x0040C290 sym=??_ENetStateManager@@WFA@AEPAXI@Z
// FUNCTION: PMR 0x0040C2A0 sym=?OpStartPlatform@NetStateManager@@WFA@AEXXZ
// FUNCTION: PMR 0x0040C2B0 sym=?OpStopPlatform@NetStateManager@@WFA@AEXXZ
// FUNCTION: PMR 0x0040C2C0 sym=?OpRefreshGroups@NetStateManager@@WFA@AEXXZ
// FUNCTION: PMR 0x0040C2D0 sym=?OpHostGroup@NetStateManager@@WFA@AEXPBDH@Z
// FUNCTION: PMR 0x0040C2E0 sym=?OpJoinGroup@NetStateManager@@WFA@AEXUEndPoint@net@sbi@@@Z
// FUNCTION: PMR 0x0040C2F0 sym=?OpLeaveGroup@NetStateManager@@WFA@AEXXZ
// FUNCTION: PMR 0x0040C300 sym=?OpCreateSession@NetStateManager@@WFA@AEXXZ
// FUNCTION: PMR 0x0040C310 sym=?OpJoinSession@NetStateManager@@WFA@AEXXZ
// FUNCTION: PMR 0x0040C320 sym=?OpLeaveSession@NetStateManager@@WFA@AEXXZ
// FUNCTION: PMR 0x0040C330 sym=?OpSelectCharacter@NetStateManager@@WFA@AEX_N@Z
// FUNCTION: PMR 0x0040C340 sym=?OpGetPlayerIndex@NetStateManager@@WFA@BEHXZ
// FUNCTION: PMR 0x0040C350 sym=?OpGetSessionPlayers@NetStateManager@@WFA@BEHXZ
// FUNCTION: PMR 0x0040C360 sym=?OpSetSessionLocked@NetStateManager@@WFA@AEX_N@Z
// FUNCTION: PMR 0x0040C370 sym=?OpStartGameLoading@NetStateManager@@WFA@AEXXZ
// FUNCTION: PMR 0x0040C380 sym=?OpSetLoadingComplete@NetStateManager@@WFA@AEXXZ
// FUNCTION: PMR 0x0040C390 sym=?OpStartGame@NetStateManager@@WFA@AEXXZ
// FUNCTION: PMR 0x0040C3A0 sym=?OpSetGameComplete@NetStateManager@@WFA@AEXXZ
// FUNCTION: PMR 0x0040C3B0 sym=?IsHost@NetStateManager@@WEM@BE_NXZ
// FUNCTION: PMR 0x0040C3C0 sym=??_ENetStateManager@@WFE@AEPAXI@Z
// FUNCTION: PMR 0x0040C3D0 sym=?OpStartPlatform@NetStateManager@@WFE@AEXXZ
// FUNCTION: PMR 0x0040C3E0 sym=?OpStopPlatform@NetStateManager@@WFE@AEXXZ
// FUNCTION: PMR 0x0040C3F0 sym=?OpRefreshGroups@NetStateManager@@WFE@AEXXZ
// FUNCTION: PMR 0x0040C400 sym=?OpHostGroup@NetStateManager@@WFE@AEXPBDH@Z
// FUNCTION: PMR 0x0040C410 sym=?OpJoinGroup@NetStateManager@@WFE@AEXUEndPoint@net@sbi@@@Z
// FUNCTION: PMR 0x0040C420 sym=?OpLeaveGroup@NetStateManager@@WFE@AEXXZ
// FUNCTION: PMR 0x0040C430 sym=?OpCreateSession@NetStateManager@@WFE@AEXXZ
// FUNCTION: PMR 0x0040C440 sym=?OpJoinSession@NetStateManager@@WFE@AEXXZ
// FUNCTION: PMR 0x0040C450 sym=?OpLeaveSession@NetStateManager@@WFE@AEXXZ
// FUNCTION: PMR 0x0040C460 sym=?OpSelectCharacter@NetStateManager@@WFE@AEX_N@Z
// FUNCTION: PMR 0x0040C470 sym=?OpGetPlayerIndex@NetStateManager@@WFE@BEHXZ
// FUNCTION: PMR 0x0040C480 sym=?OpGetSessionPlayers@NetStateManager@@WFE@BEHXZ
// FUNCTION: PMR 0x0040C490 sym=?OpSetSessionLocked@NetStateManager@@WFE@AEX_N@Z
// FUNCTION: PMR 0x0040C4A0 sym=?OpStartGameLoading@NetStateManager@@WFE@AEXXZ
// FUNCTION: PMR 0x0040C4B0 sym=?OpSetLoadingComplete@NetStateManager@@WFE@AEXXZ
// FUNCTION: PMR 0x0040C4C0 sym=?OpStartGame@NetStateManager@@WFE@AEXXZ
// FUNCTION: PMR 0x0040C4D0 sym=?OpSetGameComplete@NetStateManager@@WFE@AEXXZ
// FUNCTION: PMR 0x0040C4E0 sym=??_ENetStateManager@@WFI@AEPAXI@Z
// FUNCTION: PMR 0x0040C4F0 sym=?OpStartPlatform@NetStateManager@@WFI@AEXXZ
// FUNCTION: PMR 0x0040C500 sym=?OpStopPlatform@NetStateManager@@WFI@AEXXZ
// FUNCTION: PMR 0x0040C510 sym=?OpRefreshGroups@NetStateManager@@WFI@AEXXZ
// FUNCTION: PMR 0x0040C520 sym=?OpHostGroup@NetStateManager@@WFI@AEXPBDH@Z
// FUNCTION: PMR 0x0040C530 sym=?OpJoinGroup@NetStateManager@@WFI@AEXUEndPoint@net@sbi@@@Z
// FUNCTION: PMR 0x0040C540 sym=?OpLeaveGroup@NetStateManager@@WFI@AEXXZ
// FUNCTION: PMR 0x0040C550 sym=?OpCreateSession@NetStateManager@@WFI@AEXXZ
// FUNCTION: PMR 0x0040C560 sym=?OpJoinSession@NetStateManager@@WFI@AEXXZ
// FUNCTION: PMR 0x0040C570 sym=?OpLeaveSession@NetStateManager@@WFI@AEXXZ
// FUNCTION: PMR 0x0040C580 sym=?OpSelectCharacter@NetStateManager@@WFI@AEX_N@Z
// FUNCTION: PMR 0x0040C590 sym=?OpGetPlayerIndex@NetStateManager@@WFI@BEHXZ
// FUNCTION: PMR 0x0040C5A0 sym=?OpGetSessionPlayers@NetStateManager@@WFI@BEHXZ
// FUNCTION: PMR 0x0040C5B0 sym=?OpSetSessionLocked@NetStateManager@@WFI@AEX_N@Z
// FUNCTION: PMR 0x0040C5C0 sym=?OpStartGameLoading@NetStateManager@@WFI@AEXXZ
// FUNCTION: PMR 0x0040C5D0 sym=?OpSetLoadingComplete@NetStateManager@@WFI@AEXXZ
// FUNCTION: PMR 0x0040C5E0 sym=?OpStartGame@NetStateManager@@WFI@AEXXZ
// FUNCTION: PMR 0x0040C5F0 sym=?OpSetGameComplete@NetStateManager@@WFI@AEXXZ
// FUNCTION: PMR 0x0040C600 sym=??_ENetStateManager@@WFM@AEPAXI@Z
// FUNCTION: PMR 0x0040C610 sym=?OpStartPlatform@NetStateManager@@WFM@AEXXZ
// FUNCTION: PMR 0x0040C620 sym=?OpStopPlatform@NetStateManager@@WFM@AEXXZ
// FUNCTION: PMR 0x0040C630 sym=?OpRefreshGroups@NetStateManager@@WFM@AEXXZ
// FUNCTION: PMR 0x0040C640 sym=?OpHostGroup@NetStateManager@@WFM@AEXPBDH@Z
// FUNCTION: PMR 0x0040C650 sym=?OpJoinGroup@NetStateManager@@WFM@AEXUEndPoint@net@sbi@@@Z
// FUNCTION: PMR 0x0040C660 sym=?OpLeaveGroup@NetStateManager@@WFM@AEXXZ
// FUNCTION: PMR 0x0040C670 sym=?OpCreateSession@NetStateManager@@WFM@AEXXZ
// FUNCTION: PMR 0x0040C680 sym=?OpJoinSession@NetStateManager@@WFM@AEXXZ
// FUNCTION: PMR 0x0040C690 sym=?OpLeaveSession@NetStateManager@@WFM@AEXXZ
// FUNCTION: PMR 0x0040C6A0 sym=?OpSelectCharacter@NetStateManager@@WFM@AEX_N@Z
// FUNCTION: PMR 0x0040C6B0 sym=?OpGetPlayerIndex@NetStateManager@@WFM@BEHXZ
// FUNCTION: PMR 0x0040C6C0 sym=?OpGetSessionPlayers@NetStateManager@@WFM@BEHXZ
// FUNCTION: PMR 0x0040C6D0 sym=?OpSetSessionLocked@NetStateManager@@WFM@AEX_N@Z
// FUNCTION: PMR 0x0040C6E0 sym=?OpStartGameLoading@NetStateManager@@WFM@AEXXZ
// FUNCTION: PMR 0x0040C6F0 sym=?OpSetLoadingComplete@NetStateManager@@WFM@AEXXZ
// FUNCTION: PMR 0x0040C700 sym=?OpStartGame@NetStateManager@@WFM@AEXXZ
// FUNCTION: PMR 0x0040C710 sym=?OpSetGameComplete@NetStateManager@@WFM@AEXXZ
// FUNCTION: PMR 0x0040C720 sym=??_ENetStateManager@@WGA@AEPAXI@Z
// FUNCTION: PMR 0x0040C730 sym=?OpStartPlatform@NetStateManager@@WGA@AEXXZ
// FUNCTION: PMR 0x0040C740 sym=?OpStopPlatform@NetStateManager@@WGA@AEXXZ
// FUNCTION: PMR 0x0040C750 sym=?OpRefreshGroups@NetStateManager@@WGA@AEXXZ
// FUNCTION: PMR 0x0040C760 sym=?OpHostGroup@NetStateManager@@WGA@AEXPBDH@Z
// FUNCTION: PMR 0x0040C770 sym=?OpJoinGroup@NetStateManager@@WGA@AEXUEndPoint@net@sbi@@@Z
// FUNCTION: PMR 0x0040C780 sym=?OpLeaveGroup@NetStateManager@@WGA@AEXXZ
// FUNCTION: PMR 0x0040C790 sym=?OpCreateSession@NetStateManager@@WGA@AEXXZ
// FUNCTION: PMR 0x0040C7A0 sym=?OpJoinSession@NetStateManager@@WGA@AEXXZ
// FUNCTION: PMR 0x0040C7B0 sym=?OpLeaveSession@NetStateManager@@WGA@AEXXZ
// FUNCTION: PMR 0x0040C7C0 sym=?OpSelectCharacter@NetStateManager@@WGA@AEX_N@Z
// FUNCTION: PMR 0x0040C7D0 sym=?OpGetPlayerIndex@NetStateManager@@WGA@BEHXZ
// FUNCTION: PMR 0x0040C7E0 sym=?OpGetSessionPlayers@NetStateManager@@WGA@BEHXZ
// FUNCTION: PMR 0x0040C7F0 sym=?OpSetSessionLocked@NetStateManager@@WGA@AEX_N@Z
// FUNCTION: PMR 0x0040C800 sym=?OpStartGameLoading@NetStateManager@@WGA@AEXXZ
// FUNCTION: PMR 0x0040C810 sym=?OpSetLoadingComplete@NetStateManager@@WGA@AEXXZ
// FUNCTION: PMR 0x0040C820 sym=?OpStartGame@NetStateManager@@WGA@AEXXZ
// FUNCTION: PMR 0x0040C830 sym=?OpSetGameComplete@NetStateManager@@WGA@AEXXZ
// FUNCTION: PMR 0x0040C840 sym=??_ENetStateManager@@WGE@AEPAXI@Z
// FUNCTION: PMR 0x0040C850 sym=?OpStartPlatform@NetStateManager@@WGE@AEXXZ
// FUNCTION: PMR 0x0040C860 sym=?OpStopPlatform@NetStateManager@@WGE@AEXXZ
// FUNCTION: PMR 0x0040C870 sym=?OpRefreshGroups@NetStateManager@@WGE@AEXXZ
// FUNCTION: PMR 0x0040C880 sym=?OpHostGroup@NetStateManager@@WGE@AEXPBDH@Z
// FUNCTION: PMR 0x0040C890 sym=?OpJoinGroup@NetStateManager@@WGE@AEXUEndPoint@net@sbi@@@Z
// FUNCTION: PMR 0x0040C8A0 sym=?OpLeaveGroup@NetStateManager@@WGE@AEXXZ
// FUNCTION: PMR 0x0040C8B0 sym=?OpCreateSession@NetStateManager@@WGE@AEXXZ
// FUNCTION: PMR 0x0040C8C0 sym=?OpJoinSession@NetStateManager@@WGE@AEXXZ
// FUNCTION: PMR 0x0040C8D0 sym=?OpLeaveSession@NetStateManager@@WGE@AEXXZ
// FUNCTION: PMR 0x0040C8E0 sym=?OpSelectCharacter@NetStateManager@@WGE@AEX_N@Z
// FUNCTION: PMR 0x0040C8F0 sym=?OpGetPlayerIndex@NetStateManager@@WGE@BEHXZ
// FUNCTION: PMR 0x0040C900 sym=?OpGetSessionPlayers@NetStateManager@@WGE@BEHXZ
// FUNCTION: PMR 0x0040C910 sym=?OpSetSessionLocked@NetStateManager@@WGE@AEX_N@Z
// FUNCTION: PMR 0x0040C920 sym=?OpStartGameLoading@NetStateManager@@WGE@AEXXZ
// FUNCTION: PMR 0x0040C930 sym=?OpSetLoadingComplete@NetStateManager@@WGE@AEXXZ
// FUNCTION: PMR 0x0040C940 sym=?OpStartGame@NetStateManager@@WGE@AEXXZ
// FUNCTION: PMR 0x0040C950 sym=?OpSetGameComplete@NetStateManager@@WGE@AEXXZ
// FUNCTION: PMR 0x0040C960 sym=??_ENetStateManager@@WGI@AEPAXI@Z
// FUNCTION: PMR 0x0040C970 sym=?OpStartPlatform@NetStateManager@@WGI@AEXXZ
// FUNCTION: PMR 0x0040C980 sym=?OpStopPlatform@NetStateManager@@WGI@AEXXZ
// FUNCTION: PMR 0x0040C990 sym=?OpRefreshGroups@NetStateManager@@WGI@AEXXZ
// FUNCTION: PMR 0x0040C9A0 sym=?OpHostGroup@NetStateManager@@WGI@AEXPBDH@Z
// FUNCTION: PMR 0x0040C9B0 sym=?OpJoinGroup@NetStateManager@@WGI@AEXUEndPoint@net@sbi@@@Z
// FUNCTION: PMR 0x0040C9C0 sym=?OpLeaveGroup@NetStateManager@@WGI@AEXXZ
// FUNCTION: PMR 0x0040C9D0 sym=?OpCreateSession@NetStateManager@@WGI@AEXXZ
// FUNCTION: PMR 0x0040C9E0 sym=?OpJoinSession@NetStateManager@@WGI@AEXXZ
// FUNCTION: PMR 0x0040C9F0 sym=?OpLeaveSession@NetStateManager@@WGI@AEXXZ
// FUNCTION: PMR 0x0040CA00 sym=?OpSelectCharacter@NetStateManager@@WGI@AEX_N@Z
// FUNCTION: PMR 0x0040CA10 sym=?OpGetPlayerIndex@NetStateManager@@WGI@BEHXZ
// FUNCTION: PMR 0x0040CA20 sym=?OpGetSessionPlayers@NetStateManager@@WGI@BEHXZ
// FUNCTION: PMR 0x0040CA30 sym=?OpSetSessionLocked@NetStateManager@@WGI@AEX_N@Z
// FUNCTION: PMR 0x0040CA40 sym=?OpStartGameLoading@NetStateManager@@WGI@AEXXZ
// FUNCTION: PMR 0x0040CA50 sym=?OpSetLoadingComplete@NetStateManager@@WGI@AEXXZ
// FUNCTION: PMR 0x0040CA60 sym=?OpStartGame@NetStateManager@@WGI@AEXXZ
// FUNCTION: PMR 0x0040CA70 sym=?OpSetGameComplete@NetStateManager@@WGI@AEXXZ
// FUNCTION: PMR 0x0040CA80 sym=?IsHost@NetStateManager@@WGE@BE_NXZ
// FUNCTION: PMR 0x0040CA90 sym=??_ENetStateManager@@WGM@AEPAXI@Z
// FUNCTION: PMR 0x0040CAA0 sym=??_ENetStateManager@@WHA@AEPAXI@Z
// FUNCTION: PMR 0x0040CAB0 sym=??_ENetStateManager@@WHE@AEPAXI@Z
// FUNCTION: PMR 0x0040CAC0 sym=??_ENetStateManager@@WHI@AEPAXI@Z

// FUNCTION: PMR 0x00409060 sym=??1AdhocConnector@@UAE@XZ
// FUNCTION: PMR 0x004097D0 sym=??_GAdhocConnector@@UAEPAXI@Z
// FUNCTION: PMR 0x00409050 sym=??_EAdhocConnector@@W3AEPAXI@Z
// FUNCTION: PMR 0x00409090 sym=??_G?$CompletionHandler@VAdhocScanToken@net@sbi@@@net@sbi@@UAEPAXI@Z
// FUNCTION: PMR 0x004090B0 sym=??_G?$CompletionHandler@VAdhocConnectionToken@net@sbi@@@net@sbi@@UAEPAXI@Z

// FUNCTION: PMR 0x00409EB0
NetEnableFunc* NetDisabledState::GetEnableFunc()
{
    return this;
}

// FUNCTION: PMR 0x00409EC0
NetDisableFunc* NetReadyState::GetDisableFunc()
{
    return this;
}

// FUNCTION: PMR 0x00409ED0
NetGroupFunc* NetReadyState::GetGroupFunc()
{
    return this;
}

// FUNCTION: PMR 0x00409F80
NetDisableFunc* NetGroupedState::GetDisableFunc()
{
    return this;
}

// FUNCTION: PMR 0x00409F90
NetCreateSessionFunc* NetGroupedState::GetCreateSessionFunc()
{
    return IsHost() ? this : 0;
}

// FUNCTION: PMR 0x0040A120
NetLeaveGroupFunc* NetGroupedState::GetLeaveGroupFunc()
{
    return this;
}

// FUNCTION: PMR 0x0040A140
NetJoinSessionFunc* NetGroupedState::GetJoinSessionFunc()
{
    return this;
}

// FUNCTION: PMR 0x0040A130
NetGameLoadingFunc* NetGameLoadingState::GetGameLoadingFunc()
{
    return this;
}

// FUNCTION: PMR 0x0040A060
NetDisableFunc* NetGameSessionState::GetDisableFunc()
{
    return this;
}

// FUNCTION: PMR 0x0040A1E0
NetLeaveGroupFunc* NetGameSessionState::GetLeaveGroupFunc()
{
    return this;
}

// FUNCTION: PMR 0x0040A1F0
NetSessionFunc* NetGameSessionState::GetSessionFunc()
{
    return this;
}

// FUNCTION: PMR 0x0040A200
NetSetSessionFunc* NetGameSessionState::GetSetSessionFunc()
{
    return this;
}

// FUNCTION: PMR 0x0040A210
NetLeaveSessionFunc* NetGameSessionState::GetLeaveSessionFunc()
{
    return this;
}

struct Script_PMR_Kart { u8 pad0[PMR_KSCRIPT(0xB8)]; u8* m_massClassification; };

// FUNCTION: PMR 0x004064B0
Matrix* Thing_Base::GetBoneMatrix(u32 bone)
{
    return GetMatrix();
}

// FUNCTION: PMR 0x00406350
Thing_Base* Thing_Base::FindSlaveByType(u32 type)
{
    return m_slaves.GetByType(type);
}

// FUNCTION: PMR 0x00406360
int Thing_Base::GetThingListID(const ThingList* list)
{
    return list == &m_slaves ? 0 : -1;
}

// FUNCTION: PMR 0x00406370
ThingList* Thing_Base::GetThingList(short id)
{
    return id == 0 ? &m_slaves : 0;
}

// FUNCTION: PMR 0x004063D0
int Thing_Base::GetNode()
{
    return m_node;
}

// FUNCTION: PMR 0x004063E0
void Thing_Base::SetNode(int node)
{
    m_node = node;
}

// FUNCTION: PMR 0x004063F0
int Thing_Base::GetHitPoints()
{
    return m_hitPoints;
}

// FUNCTION: PMR 0x00406400
void Thing_Base::SetHitPoints(int hp, Thing_Base* from)
{
    m_hitPoints = hp;
}

// FUNCTION: PMR 0x00406410
int Thing_Base::GetMaxHitPoints()
{
    return m_maxHitPoints;
}

// FUNCTION: PMR 0x00406420
void Thing_Base::SetMaxHitPoints(int hp)
{
    m_maxHitPoints = hp;
}

// FUNCTION: PMR 0x00406430
int Thing_Base::GetDamagePoints()
{
    return m_damagePoints;
}

// FUNCTION: PMR 0x00406440
void Thing_Base::SetDamagePoints(int dp)
{
    m_damagePoints = dp;
}

// FUNCTION: PMR 0x00406450
Vector* Thing_Base::GetVelocity()
{
    return &m_velocity;
}

// FUNCTION: PMR 0x00406460
float Thing_Base::GetRadius()
{
    return m_radius;
}

// FUNCTION: PMR 0x00406470
void Thing_Base::SetRadius(float r)
{
    m_radius = r;
}

// FUNCTION: PMR 0x00406480
void* Thing_Base::GetCollisionProperties(Matrix* m)
{
    if (m && IsSlave())
        *m = m_slaveMatrix;
    return 0;
}

// FUNCTION: PMR 0x004064C0
void Thing_Base::GetCollisionNodeProperties(CollisionLib::CollisionNode* node, u32 index, const Matrix** m)
{
}

// FUNCTION: PMR 0x004064D0
void Thing_Base::EmancipateSlave()
{
    m_isSlave = 0;
}

// FUNCTION: PMR 0x004064E0
char Thing_Base::GetPerchPositionByIndex(Thing_Base* thing, PerchData* data, short a, short b)
{
    return false;
}

// FUNCTION: PMR 0x004064F0
void* Thing_Base::GetStartingPlayerCamera()
{
    return SimpleCamera::GetInactiveObject();
}

// FUNCTION: PMR 0x00406230
void Thing_Base::GetAttachmentVelocity(const Vector& pos, Vector& out)
{
}

// FUNCTION: PMR 0x00406340
char Thing_Base::CanEmbark(Thing_Base* thing)
{
    return false;
}

// FUNCTION: PMR 0x00409840
int Thing_Base::GetThingLightRefreshRate()
{
    return -1;
}

// FUNCTION: PMR 0x00409990
void Thing_Base::GetInverseLocalInertiaTensor(Vector* out)
{
    out->x = 0.0f;
    out->y = 0.0f;
    out->z = 0.0f;
}

// FUNCTION: PMR 0x0040CC00
char Thing_Base::GetPerchPosition(Thing_Base* thing, PerchData* data, short a)
{
    return false;
}

// FUNCTION: PMR 0x0040D710
u32 Thing_Base::GetSlaveArrays_Internal(Thing_Base** out, u32 max)
{
    return 0;
}

// FUNCTION: PMR 0x00409210
u32 Thing_EventSequence::GetTypeID() { return m_TypeID.m_id + 1; }
// FUNCTION: PMR 0x00409220
bool Thing_EventSequence::IsOfType(u32 id) { return m_TypeID.m_id + 1 == id; }
// FUNCTION: PMR 0x00409810
u32 Thing_Attach::GetTypeID() { return m_TypeID.m_id + 1; }
// FUNCTION: PMR 0x00409820
bool Thing_Attach::IsOfType(u32 id) { return m_TypeID.m_id + 1 == id; }
// FUNCTION: PMR 0x00409870
u32 Thing_Debris::GetTypeID() { return m_TypeID.m_id + 1; }
// FUNCTION: PMR 0x00409880
bool Thing_Debris::IsOfType(u32 id) { return m_TypeID.m_id + 1 == id; }
// FUNCTION: PMR 0x004098C0
u32 Thing_Destructible::GetTypeID() { return m_TypeID.m_id + 1; }
// FUNCTION: PMR 0x004098D0
bool Thing_Destructible::IsOfType(u32 id) { return m_TypeID.m_id + 1 == id; }
// FUNCTION: PMR 0x004099E0
u32 Thing_Emitter::GetTypeID() { return m_TypeID.m_id + 1; }
// FUNCTION: PMR 0x004099F0
bool Thing_Emitter::IsOfType(u32 id) { return m_TypeID.m_id + 1 == id; }
// FUNCTION: PMR 0x00409A60
u32 Thing_Item::GetTypeID() { return m_TypeID.m_id + 1; }
// FUNCTION: PMR 0x00409A70
bool Thing_Item::IsOfType(u32 id) { return m_TypeID.m_id + 1 == id; }
// FUNCTION: PMR 0x00409AB0
u32 Thing_Looker::GetTypeID() { return m_TypeID.m_id + 1; }
// FUNCTION: PMR 0x00409AC0
bool Thing_Looker::IsOfType(u32 id) { return m_TypeID.m_id + 1 == id; }
// FUNCTION: PMR 0x00409B00
u32 Thing_Projectile::GetTypeID() { return m_TypeID.m_id + 1; }
// FUNCTION: PMR 0x00409B10
bool Thing_Projectile::IsOfType(u32 id) { return m_TypeID.m_id + 1 == id; }
// FUNCTION: PMR 0x00409B80
u32 Thing_RadarBlip::GetTypeID() { return m_TypeID.m_id + 1; }
// FUNCTION: PMR 0x00409B90
bool Thing_RadarBlip::IsOfType(u32 id) { return m_TypeID.m_id + 1 == id; }
// FUNCTION: PMR 0x00409BD0
u32 Thing_SoundSequence::GetTypeID() { return m_TypeID.m_id + 1; }
// FUNCTION: PMR 0x00409BE0
bool Thing_SoundSequence::IsOfType(u32 id) { return m_TypeID.m_id + 1 == id; }
// FUNCTION: PMR 0x00409C20
u32 Thing_Tracer::GetTypeID() { return m_TypeID.m_id + 1; }
// FUNCTION: PMR 0x00409C30
bool Thing_Tracer::IsOfType(u32 id) { return m_TypeID.m_id + 1 == id; }
// FUNCTION: PMR 0x00409C70
u32 Thing_Lightning::GetTypeID() { return m_TypeID.m_id + 1; }
// FUNCTION: PMR 0x00409C80
bool Thing_Lightning::IsOfType(u32 id) { return m_TypeID.m_id + 1 == id; }
// FUNCTION: PMR 0x0040CBB0
u32 Thing_PMR_Kart_Base::GetTypeID() { return m_TypeID.m_id + 1; }
// FUNCTION: PMR 0x0040CBC0
bool Thing_PMR_Kart_Base::IsOfType(u32 id) { return m_TypeID.m_id + 1 == id; }
// FUNCTION: PMR 0x0040D3F0
u32 Thing_WildCard::GetTypeID() { return m_TypeID.m_id + 1; }
// FUNCTION: PMR 0x0040D400
bool Thing_WildCard::IsOfType(u32 id) { return m_TypeID.m_id + 1 == id; }
// FUNCTION: PMR 0x0040D6D0
u32 Thing_Critter::GetTypeID() { return m_TypeID.m_id + 1; }
// FUNCTION: PMR 0x0040D6E0
bool Thing_Critter::IsOfType(u32 id) { return m_TypeID.m_id + 1 == id; }

// FUNCTION: PMR 0x004098F0
u32 Thing_Destructible::GetWorldTileType()
{
    return 0xD;
}

// FUNCTION: PMR 0x00409920
float Thing_Destructible_PhysicalObject::CollideWithSphere(Vector* a, float ra, Vector* b, float rb,
                                                          CollisionLib::CollisionInfo* info)
{
    return Thing_Base::CollideWithSphere(a, ra, b, rb, info);
}

// FUNCTION: PMR 0x00409930
void Thing_Destructible_PhysicalObject::ChangeTeam(u8 team)
{
    Thing_Base::ChangeTeam(team);
}

// FUNCTION: PMR 0x00409940
u32 Thing_Destructible_PhysicalObject::GetWorldTileType()
{
    return 1000;
}

// FUNCTION: PMR 0x00409970
void Thing_Destructible_Movable::Move_Internal(char a)
{
    Thing_Destructible::Move_Internal(a);
}

// FUNCTION: PMR 0x00409980
void Thing_Destructible_Movable::DynamicCollideImpact(CollisionLib::CollisionInfo* info, float f, int n)
{
    Thing_Destructible::DynamicCollideImpact(info, f, n);
}

// FUNCTION: PMR 0x004099B0
float Thing_Destructible_Movable::CollideWithSphere(Vector* a, float ra, Vector* b, float rb,
                                                   CollisionLib::CollisionInfo* info)
{
    return Thing_Destructible::CollideWithSphere(a, ra, b, rb, info);
}

// FUNCTION: PMR 0x00409A10
u32 Thing_Emitter::GetWorldTileType()
{
    return 0xE;
}

// FUNCTION: PMR 0x00409B30
void Thing_Projectile::SetTarget(Thing_Base* target, TACScript_A_SetTargetElement_Array_ARRAY* list)
{
    m_target = target;
}

// FUNCTION: PMR 0x0040CBE0
char Thing_PMR_Kart_Base::GetMassClassification()
{
    return *m_script->m_massClassification;
}

// FUNCTION: PMR 0x0040CBF0
s16 Thing_PMR_Kart_Base::GetCurrentMotionState()
{
    return m_motionState;
}

// FUNCTION: PMR 0x0040D2B0
char Thing_PMR_Kart::GetIsInTurbo()
{
    return m_turboTimer > 0;
}

// FUNCTION: PMR 0x0040D2C0
char Thing_PMR_Kart::GetIsInvincible()
{
    return m_invincibleTimer > 0;
}

// FUNCTION: PMR 0x0040D2D0
u32 Thing_PMR_Kart::GetWorldTileType()
{
    return 0x18721B16;
}

// FUNCTION: PMR 0x00406240
void Process_Base::RefreshingQuadrantPack(WGX_TileQuadrant* q)
{
}

// FUNCTION: PMR 0x00406640
int State_Base::GetRestorePriority()
{
    return 15;
}

// FUNCTION: PMR 0x00406670
char TextConsole_Listener::SendMessage(Player_Base* player, char* text)
{
    return true;
}

// FUNCTION: PMR 0x00406690
int Triggers_Process::GetRestorePriority()
{
    return 5;
}

template class ArrayStatic<WGX_TileQuadrant*, 20, 0>;
// FUNCTION: PMR 0x0040A390 sym=?Grow@?$ArrayStatic@PAVWGX_TileQuadrant@@$0BE@$0A@@@UAEDID@Z
// FUNCTION: PMR 0x0040A480 sym=?CleanUp@?$ArrayStatic@PAVWGX_TileQuadrant@@$0BE@$0A@@@UAEXD@Z

// FUNCTION: PMR 0x004065D0
Thing_Base* ThingSource_Base::Create(Thing_Base* parent, void* data)
{
    return InitThing(AllocateThing(), parent, data);
}

// FUNCTION: PMR 0x004065F0
Thing_Base* ThingSource_Base::Create(Thing_Base* parent, Thing_Base* master, ThingList* list, void* data, u16 a, u8 b)
{
    return InitSlave(AllocateThing(), parent, master, list, data, a, b);
}

// FUNCTION: PMR 0x004063C0 sym=?GetIsInAir@Thing_Base@@UAEDXZ
// FUNCTION: PMR 0x0040D700 sym=?Draw_Internal@Thing_Base@@UAEDXZ
// FUNCTION: PMR 0x004066A0 sym=??1Triggers_Process_Game@@UAE@XZ
// FUNCTION: PMR 0x004066B0 sym=??1InterfaceManager_Process_Game@@UAE@XZ
// FUNCTION: PMR 0x004066C0 sym=??1Players_Process_PMR@@UAE@XZ
// FUNCTION: PMR 0x00406830 sym=??_GTriggers_Process_Game@@UAEPAXI@Z
// FUNCTION: PMR 0x00406850 sym=??_GInterfaceManager_Process_Game@@UAEPAXI@Z
// FUNCTION: PMR 0x00406870 sym=??_GPlayers_Process_PMR@@UAEPAXI@Z
// FUNCTION: PMR 0x00409180 sym=??_GTiles_Process_Game@@UAEPAXI@Z
// FUNCTION: PMR 0x00406060 sym=??_GProcess_Base@@UAEPAXI@Z
// FUNCTION: PMR 0x00406250 sym=??_GNetInstantiable@@UAEPAXI@Z
// FUNCTION: PMR 0x00406650 sym=??_GState_TitleScreen@@UAEPAXI@Z
// FUNCTION: PMR 0x00409120 sym=??1Process_Base@@UAE@XZ
// FUNCTION: PMR 0x00406630 sym=??1State_TitleScreen@@UAE@XZ

// FUNCTION: PMR 0x0040D9A0
StateManager* Game::GetStateManager()
{
    return &m_1a4;
}

// FUNCTION: PMR 0x00409000
bool Network_Process::IsValid() const
{
    return m_2c != 0;
}

// FUNCTION: PMR 0x004068D0 // PSP: Game::GameEvent(GameEventType, void*)
int Game::GameEvent(GameEventType type, void* data)
{
    if (m_48 && type == GAMEEVENT_PAUSE)
        m_sound.Pause(*(char*)data);
    return 0;
}

// FUNCTION: PMR 0x00406900 // PSP: Game::SetState(unsigned int)
bool Game::SetState(u32 hash)
{
    bool r = false;
    State_Base* s;
    switch (hash) {
    case 0x17E9FEF3: s = &m_2e8ef4; break;
    case 0x1299AD18: s = &m_2e8b40; break;
    case 0x1299AD16: s = &m_2e8c70; break;
    case 0x1882BF45: s = &m_2e8f1c; break;
    case 0x1DFD7B9F: s = &m_2e8e90; break;
    case 0x1882BFAC: s = &m_2e8fe8; break;
    default: s = 0; break;
    }
    if (s && m_1a4.SetNextState(s, &m_2e8b40) == s)
        r = true;
    return r;
}

// FUNCTION: PMR 0x00406990 // PSP: Game::GetState(unsigned int)
State_Base* Game::GetState(u32 hash)
{
    State_Base* r = 0;
    switch (hash)
    {
    case 0x17E9FEF3: return &m_2e8ef4;
    case 0x1299AD18: return &m_2e8b40;
    case 0x1299AD16: return &m_2e8c70;
    case 0x1882BF45: return &m_2e8f1c;
    case 0x1DFD7B9F: return &m_2e8e90;
    case 0x1882BFAC: r = &m_2e8fe8; break;
    }
    return r;
}

// FUNCTION: PMR 0x00406A00 // PSP: Game::GetProcess(unsigned int)
Process_Base* Game::GetProcess(u32 hash)
{
    Process_Base* r = 0;
    switch (hash)
    {
    case 0x128AB8F1: r = &m_bulletHoles; break;
    case 0x128AB8F2: r = &m_980; break;
    case 0x128AB8F7: r = &m_1ae0; break;
    case 0x128AB8F3: r = &m_forceFeedback; break;
    case 0x128AB8F4: r = &m_e2720; break;
    case 0x128AB8F9: r = &m_e2750; break;
    case 0x128AB8F6: r = &m_sound; break;
    case 0x128AB90A: r = &m_particles; break;
    case 0x128ABB0E: r = &m_players; break;
    case 0x128AB965: r = (Process_Base*)&m_f65e0; break;
    case 0x128ABB0F: r = &m_f1010; break;
    case 0x128B2EBC: r = &m_sphereTree; break;
    case 0x128B2D7F: r = &m_e277c; break;
    case 0x128B54A1: r = &m_surfaceParticles; break;
    case 0x128B7D7A: r = &m_f659c; break;
    case 0x128B5550: r = &m_f656c; break;
    case 0x128B7E56: r = &m_f6ea0; break;
    case 0x128BA4B0: r = (Process_Base*)&m_f0fac; break;
    case 0x128BA3DA: r = &m_navPoints; break;
    case 0x128C19D9: r = &m_f6538; break;
    case 0x128C3ECC: r = &m_514; break;
    case 0x128C19DB: r = &m_fileStreaming; break;
    case 0x128C65F0: r = &m_e27b0; break;
    case 0x129936DD: r = &m_collisions; break;
    case 0x128C8D77: r = &m_world; break;
    case 0x1299AD82: r = &m_time; break;
    case 0x17E8C612: r = &m_scripts; break;
    case 0x1299ADAB: r = &m_input; break;
    case 0x17E8EF0B: r = &m_2040; break;
    case 0x1E47A25E: r = &m_network; break;
    case 0x17E9FFC2: r = &m_4c8; break;
    }
    return r;
}

// FUNCTION: PMR 0x00406C60
char Game::AcquireKeyboardFocus(Player_Base** player)
{
    *player = m_players.GetPlayerByNum(m_2040.GetCodeVariable(0x3E9, 0, 0, 0, 0));
    return true;
}

extern "C" int File_Open(u32 a, const u8* path, u32 mode, int* b);
extern "C" int sprintf(char* buf, const char* fmt, ...);
#if defined(_MSC_VER)
extern "C" void GetSystemTime(u32* year, u32* month, u32* day, u32* hour, u32* minute, u32* second, u32* ms);
#else
void GetSystemTime(u32* year, u32* month, u32* day, u32* hour, u32* minute, u32* second, u32* ms);
#endif
#if defined(_MSC_VER)
typedef void* FileClose_475B70_Arg;
#else
typedef int FileClose_475B70_Arg;
#endif
extern "C" void FileClose_475B70(FileClose_475B70_Arg f);
class TIFF
{
public:
    TIFF();
    ~TIFF();
#if defined(_MSC_VER)
    void CreateImage(void* f, const void* pixels, int w, int h, int bpp, int pitch, float res);
#else
    void CreateImage(int f, const void* pixels, int w, int h, int bpp, float aspect, float res);
#endif
#if defined(_MSC_VER)
    u8 data[0x1C];
#else
    void* data[PMR_SIZEOF_TIFF / sizeof(void*)];
#endif
};
// FUNCTION: PMR 0x00406CA0 // PSP: SaveFrameBuffer(const void*, unsigned int, unsigned int, Gfx::PixelType, float)
void SaveFrameBuffer(const void* pixels, int w, int h, int bpp, int pitch)
{
    u32 year, month, day, hour, minute, second;
    GetSystemTime(&year, &month, &day, &hour, &minute, &second, 0);
    char name[0x40];
    sprintf(name, "PMR-Win32-%7X.TIF", (((((year - 2000) * 12 + month - 1) * 31 + day - 1) * 24 + hour) * 60 + minute) * 60 + second);
#if defined(_MSC_VER) && !defined(__clang__)
    void* f = (void*)File_Open(2, (const u8*)name, 5, 0);
#else
    void* f = (void*)(sptr)File_Open(2, (const u8*)name, 5, 0);
#endif
    if (f)
    {
        TIFF tiff;
#if defined(_MSC_VER)
        tiff.CreateImage(f, pixels, w, h, bpp, pitch, 5.0f);
        FileClose_475B70(f);
#else
        float aspect;
        __builtin_memcpy(&aspect, &pitch, 4);
        tiff.CreateImage((int)(sptr)f, pixels, w, h, bpp, aspect, 5.0f);
        FileClose_475B70((int)(sptr)f);
#endif
    }
}

void TimeHandler_Throttle(int ms);
namespace IO { class InputManager { public: bool AnyButtonDown(int set) const; int GetButtonState(int set, int button) const; }; }
// FUNCTION: PMR 0x00406DE0 // PSP: Game::Loop()
bool Game::Loop()
{
    TimeHandler_Throttle(m_19c);
    m_2e90dc.Heartbeat();
    bool r = m_1a4.Heartbeat(&m_1bc);
    if (m_demo) {
        if (m_demo->m_attract && (m_1a4.m_current == &m_2e8fe8 || m_1a4.m_current == &m_2e8c70) && !Singleton<IO::InputManager>::pSingleton->AnyButtonDown(-1))
            m_idleTime += g_iDeltaTimeMS ;
        else
            m_idleTime = 0;
        m_runTime += g_iDeltaTimeMS ;
        if (!r) {
            m_demo->m_exitReason = m_demo->m_attract ? 5 : 0;
        } else {
            DemoModeSettings* d = m_demo;
            if (m_idleTime > (u32)(d->m_idleLimit * 1000)) {
                d->m_exitReason = 2;
                r = false;
            } else if (m_runTime > (u32)(d->m_runLimit * 1000)) {
                d->m_exitReason = d->m_attract ? 4 : 1;
                r = false;
            } else if (!d->m_attract && !m_2040.GetCodeVariable(0x198, 0, 0, 0, 0)) {
                if (!m_2040.GetCodeVariable(0x198, 1, 0, 0, 0))
                    m_demo->m_exitReason = 0;
                else
                    m_demo->m_exitReason = 1;
                r = false;
            } else if (Singleton<IO::InputManager>::pSingleton->GetButtonState(-1, 0x21) == 2 && Singleton<IO::InputManager>::pSingleton->GetButtonState(-1, 0x20) == 2) {
                m_demo->m_exitReason = m_demo->m_attract ? 5 : 0;
                r = false;
            }
        }
    }
    return r;
}

// FUNCTION: PMR 0x00406FA0 // PSP: Game::RegisterThingType(unsigned int, ThingSource_Base*, Thing_Base*, unsigned short, unsigned short, char*, bool, unsigned int)
bool Game::RegisterThingType(u32 type, ThingSource_Base* source, Thing_Base* things, u16 count, u16 size, char* name,
                             bool allDOM, u32 flags)
{
    ThingTypeData data;
    data.m_pSource = source;
    data.m_type = type;
    data.m_pThings = (u8*)things;
    data.m_thingSize = size;
    data.m_thingCount = count;
    data.m_domMask = allDOM ? -1 : 0;
    data.m_flags = flags;
    return m_f1010.RegisterThingType(&data);
}

// FUNCTION: PMR 0x0040CFB0 sym=??1GameSettings_Process_Game@@UAE@XZ
// FUNCTION: PMR 0x00409130 sym=??1GhostState@@QAE@XZ
// FUNCTION: PMR 0x0040CAF0 sym=??1GameSettingsNetSource@@UAE@XZ
// FUNCTION: PMR 0x0040A240 sym=??1GameSettingsNetMessageSource@@UAE@XZ
// FUNCTION: PMR 0x004090D0 sym=??1GhostKartData@@UAE@XZ
// FUNCTION: PMR 0x00406500 sym=??_GGhostKartSource@@UAEPAXI@Z
// FUNCTION: PMR 0x00406520 sym=??_GGhostKartSink@@UAEPAXI@Z
// FUNCTION: PMR 0x00406540 sym=??1GhostKartSource@@UAE@XZ

// FUNCTION: PMR 0x00408ED0 sym=?RestoreState@?$ProcessLib@UGameProcesses@@@@QAEXPBU?$ProcessLibState@UGameProcesses@@@@@Z
template <class T> void ProcessLib<T>::RestoreState(const ProcessLibState<T>* state)
{
    m_ctx = state->m_processes;
    while (m_count > state->m_count)
        PopProcess();
}
template void ProcessLib<GameProcesses>::RestoreState(const ProcessLibState<GameProcesses>* state);

// FUNCTION: PMR 0x0040CD70 sym=?PopAllProcesses@?$ProcessLib@UGameProcesses@@@@QAEXXZ
template <class T> void ProcessLib<T>::PopAllProcesses()
{
    ProcessLibState<T> empty;           // a fresh table (only its processes part is read)
    m_ctx = empty.m_processes;
    while (m_count > 0)
        PopProcess();
}

// The engine's global services (their Create calls are in Init).
void ShaderHolder_Destroy();
void MatrixCache_Destroy();
void FileManager_Destroy();
void GeometryHandler_Destroy();

// FUNCTION: PMR 0x00408600 // PSP: Game::ShutDown()
bool Game::ShutDown()
{
    m_48 = false;
    m_1a4.Destroy();
    m_1bc.PopAllProcesses();
    m_f65e0.Destroy();
    m_world.Destroy();
    m_f6ea0.Destroy();
    m_f659c.Destroy();
    m_f656c.Destroy();
    m_f1010.Destroy();
    m_f0fac.Destroy();
    m_surfaceParticles.Destroy();
    m_sound.Destroy();
    m_players.Destroy();
    m_particles.Destroy();
    m_navPoints.Destroy();
    m_e277c.Destroy();
    m_e2750.Destroy();
    m_e2720.Destroy();
    m_forceFeedback.Destroy();
    m_2040.Destroy();
    m_sphereTree.Destroy();
    m_scripts.Destroy();
    m_collisions.Destroy();
    m_bulletHoles.Destroy();
    m_fileStreaming.Destroy();
    m_input.Destroy();
    m_2e90dc.Destroy();
    m_network.Destroy();
    m_time.Destroy();
    m_1bc.PopAllProcesses();
    m_1bc.Destroy();
    ShaderHolder_Destroy();
    MatrixCache_Destroy();
    FileManager_Destroy();
    delete ((Device*&)Singleton<Gfx::GFX_Base>::pSingleton);
    GeometryHandler_Destroy();
    return true;
}

// FUNCTION: PMR 0x00409380
WorldCtxBase::WorldCtxBase() throw()
{
    m_0 = 0;
    m_4 = 0;
    m_8 = 0;
    m_c = 0;
    m_10 = 0;
    m_14 = 0;
    m_18 = 0;
    m_1c = 0;
    m_20 = 0;
    m_24 = 0;
    m_28 = 0;
    m_2c = 0;
    m_30 = 0;
    m_34 = 0;
    m_38 = 0;
    m_3c = 0;
    m_40 = 0;
    m_44 = 0;
    m_48 = 0;
    m_4c = 0;
    m_50 = 0;
    m_54 = 0;
    m_58 = 0;
    m_5c = 0;
    m_60 = 0;
    m_64 = 0;
    m_68 = 0;
    m_6c = 0;
    m_70 = 0;
    m_74 = 0;
    m_78 = 0;
    m_7c = 0;
    m_80 = 0;
}

class BoneController;
class LocalBoneController;
class DifferenceAnimModifier;
// FUNCTION: PMR 0x004094F0 sym=??1?$Array@PAVBoneController@@@@UAE@XZ
// FUNCTION: PMR 0x00409600 sym=??_G?$Array@PAVBoneController@@@@UAEPAXI@Z
// FUNCTION: PMR 0x00408E40 sym=?Grow@?$Array@PAVBoneController@@@@UAEDID@Z
template class Array<BoneController*>;
// FUNCTION: PMR 0x00409530 sym=??1?$Array@PAVLocalBoneController@@@@UAE@XZ
// FUNCTION: PMR 0x00409650 sym=??_G?$Array@PAVLocalBoneController@@@@UAEPAXI@Z
template class Array<LocalBoneController*>;
// FUNCTION: PMR 0x00409570 sym=??1?$Array@PAVDifferenceAnimModifier@@@@UAE@XZ
// FUNCTION: PMR 0x004096A0 sym=??_G?$Array@PAVDifferenceAnimModifier@@@@UAEPAXI@Z
template class Array<DifferenceAnimModifier*>;

// FUNCTION: PMR 0x0040D4A0 sym=??1Link2DF6D0@@QAE@XZ
// FUNCTION: PMR 0x0040D8F0 sym=??1Link2DF7E8@@QAE@XZ

// FUNCTION: PMR 0x004065C0
char BoneController::EffectsBone(u32 bone)
{
    return m_bone == bone;
}

// FUNCTION: PMR 0x004066D0 sym=??1TimeHandler_Process@@UAE@XZ

struct C40A620_Pad14 { void* pad[0x14 / 4]; };
struct C40A620_B14 { __w64 int m_0; };
class C40A620_Sub : public C40A620_Pad14, public C40A620_B14 {};
class C40A620_Base { public: bool F49D830(__w64 int a, int b); };
class C40A620 : public C40A620_Base
{
public:
    void* pad0[0x1C / 4];
    C40A620_Sub m_1c;
    bool Start(__w64 int a, int b);
};
// FUNCTION: PMR 0x0040A620
bool C40A620::Start(__w64 int a, int b)
{
    bool r = false;
    C40A620_Sub* s = &m_1c;
    if (static_cast<C40A620_B14*>(s)->m_0 == 0)
    {
        static_cast<C40A620_B14*>(s)->m_0 = a;
        r = F49D830(a, b);
        if (!r)
            static_cast<C40A620_B14*>(s)->m_0 = 0;
    }
    return r;
}

struct C40A670_Pad10 { void* pad[0x10 / 4]; };
struct C40A670_B10 { __w64 int m_0; };
struct C40A670_B14 { __w64 int m_0; void* pad[4 / 4]; };
struct C40A670_B1C { __w64 int m_0; void* pad[8 / 4]; };
struct C40A670_B28 { __w64 int m_0; void* pad[4 / 4]; };
struct C40A670_B30 { __w64 int m_0; void* pad[8 / 4]; };
struct C40A670_B3C { __w64 int m_0; void* pad[8 / 4]; };
struct C40A670_B48 { __w64 int m_0; void* pad[8 / 4]; };
struct C40A670_B54 { __w64 int m_0; };
struct C40A670_B58 { __w64 int m_0; };
struct C40A670_B5C { __w64 int m_0; void* pad[4 / 4]; };
struct C40A670_B64 { __w64 int m_0; void* pad[0x18 / 4]; };
struct C40A670_B80 { __w64 int m_0; };
struct C40A670_B84 { __w64 int m_0; };
struct C40A670_B88 { __w64 int m_0; };
class C40A670_Slots : public C40A670_Pad10, public C40A670_B10, public C40A670_B14, public C40A670_B1C,
                      public C40A670_B28, public C40A670_B30, public C40A670_B3C, public C40A670_B48,
                      public C40A670_B54, public C40A670_B58, public C40A670_B5C, public C40A670_B64, public C40A670_B80,
                      public C40A670_B84, public C40A670_B88
{
};
class C40A670 : public C40A620_Base
{
public:
    void* pad0[0x1C / 4];
    C40A670_Slots m_1c;
    template <class B> bool Start(__w64 int a, int b)
    {
        bool r = false;
        C40A670_Slots* s = &m_1c;
        if (static_cast<B*>(s)->m_0 == 0)
        {
            static_cast<B*>(s)->m_0 = a;
            r = F49D830(a, b);
            if (!r)
                static_cast<B*>(s)->m_0 = 0;
        }
        return r;
    }
    bool StartObj(struct S40A560_Obj* obj, int b);
};
// FUNCTION: PMR 0x0040A500 sym=??$Start@UC40A670_B84@@@C40A670@@QAE_NHH@Z
template bool C40A670::Start<C40A670_B84>(__w64 int a, int b);
// FUNCTION: PMR 0x0040A5C0 sym=??$Start@UC40A670_B80@@@C40A670@@QAE_NHH@Z
template bool C40A670::Start<C40A670_B80>(__w64 int a, int b);
// FUNCTION: PMR 0x0040A670 sym=??$Start@UC40A670_B54@@@C40A670@@QAE_NHH@Z
template bool C40A670::Start<C40A670_B54>(__w64 int a, int b);
// FUNCTION: PMR 0x0040A6C0 sym=??$Start@UC40A670_B10@@@C40A670@@QAE_NHH@Z
template bool C40A670::Start<C40A670_B10>(__w64 int a, int b);
// FUNCTION: PMR 0x0040A710 sym=??$Start@UC40A670_B28@@@C40A670@@QAE_NHH@Z
template bool C40A670::Start<C40A670_B28>(__w64 int a, int b);
// FUNCTION: PMR 0x0040A760 sym=??$Start@UC40A670_B3C@@@C40A670@@QAE_NHH@Z
template bool C40A670::Start<C40A670_B3C>(__w64 int a, int b);
// FUNCTION: PMR 0x0040A7B0 sym=??$Start@UC40A670_B88@@@C40A670@@QAE_NHH@Z
template bool C40A670::Start<C40A670_B88>(__w64 int a, int b);
// FUNCTION: PMR 0x0040A810 sym=??$Start@UC40A670_B58@@@C40A670@@QAE_NHH@Z
template bool C40A670::Start<C40A670_B58>(__w64 int a, int b);
// FUNCTION: PMR 0x0040A860 sym=??$Start@UC40A670_B48@@@C40A670@@QAE_NHH@Z
template bool C40A670::Start<C40A670_B48>(__w64 int a, int b);
// FUNCTION: PMR 0x0040A8B0 sym=??$Start@UC40A670_B64@@@C40A670@@QAE_NHH@Z
template bool C40A670::Start<C40A670_B64>(__w64 int a, int b);
// FUNCTION: PMR 0x0040A900 sym=??$Start@UC40A670_B30@@@C40A670@@QAE_NHH@Z
template bool C40A670::Start<C40A670_B30>(__w64 int a, int b);
// FUNCTION: PMR 0x0040A950 sym=??$Start@UC40A670_B1C@@@C40A670@@QAE_NHH@Z
template bool C40A670::Start<C40A670_B1C>(__w64 int a, int b);

struct S40A560_Pad { u8 pad[0x2B0]; };
struct S40A560_B2B0 { __w64 int m_0; };
struct S40A560_Obj : S40A560_Pad, S40A560_B2B0 {};

// FUNCTION: PMR 0x0040A560
bool C40A670::StartObj(S40A560_Obj* obj, int b)
{
    bool r = false;
    C40A670_Slots* s = &m_1c;
    if (static_cast<C40A670_B5C*>(s)->m_0 == 0)
    {
        static_cast<C40A670_B5C*>(s)->m_0 = (__w64 int)obj;
#if defined(_MSC_VER)
        r = F49D830((__w64 int)static_cast<S40A560_B2B0*>(obj), b);
#else
        r = F49D830((__w64 int)static_cast<Process_Base*>((SoundManager_Process*)(void*)obj), b);
#endif
        if (!r)
            static_cast<C40A670_B5C*>(s)->m_0 = 0;
    }
    return r;
}

struct C40CDB0_E0 {}; struct C40CDB0_E1 {}; struct C40CDB0_E2 {}; struct C40CDB0_E3 {};
struct C40CDB0_E4 {}; struct C40CDB0_E5 {}; struct C40CDB0_E6 {};
#if !defined(_MSC_VER)
struct C40CDB0_P08 { void* pad[2]; };
#endif
struct C40CDB0_B08 { __w64 int m_0; void* pad[0x14 / 4]; };
struct C40CDB0_B20 { __w64 int m_0; };
struct C40CDB0_B24 { __w64 int m_0; void* pad[0x18 / 4]; };
struct C40CDB0_B40 { __w64 int m_0; void* pad[0x28 / 4]; };
struct C40CDB0_B6C { __w64 int m_0; void* pad[4 / 4]; };
struct C40CDB0_B74 { __w64 int m_0; void* pad[4 / 4]; };
struct C40CDB0_B7C { __w64 int m_0; };
class C40CDB0_Comp : public C40CDB0_E0, public C40CDB0_E1, public C40CDB0_E2, public C40CDB0_E3,
                     public C40CDB0_E4, public C40CDB0_E5, public C40CDB0_E6,
#if !defined(_MSC_VER)
                     public C40CDB0_P08,
#endif
                     public C40CDB0_B08, public C40CDB0_B20, public C40CDB0_B24,
                     public C40CDB0_B40, public C40CDB0_B6C, public C40CDB0_B74, public C40CDB0_B7C
{
};
// Slot base B of the component, reached through the empty base E.
template <class E, class B> inline B* Slot(C40CDB0_Comp* s)
{
    E* e = s;
    return static_cast<C40CDB0_Comp*>(e);
}
class C40CDB0_Base { public: bool F49D830(__w64 int a, int b); };
class C40CDB0 : public C40CDB0_Base
{
public:
    void* pad0[0x1C / 4];
    C40CDB0_Comp m_1c;
    template <class E, class B> bool Start(__w64 int a, int b)
    {
        bool r = false;
        C40CDB0_Comp* s = &m_1c;
        if (Slot<E, B>(s)->m_0 == 0)
        {
            Slot<E, B>(s)->m_0 = a;
            r = F49D830(a, b);
            if (!r)
                Slot<E, B>(s)->m_0 = 0;
        }
        return r;
    }
};
// FUNCTION: PMR 0x0040CDB0 sym=??$Start@UC40CDB0_E5@@UC40CDB0_B6C@@@C40CDB0@@QAE_NHH@Z
template bool C40CDB0::Start<C40CDB0_E5, C40CDB0_B6C>(__w64 int a, int b);
// FUNCTION: PMR 0x0040CE30 sym=??$Start@UC40CDB0_E2@@UC40CDB0_B74@@@C40CDB0@@QAE_NHH@Z
template bool C40CDB0::Start<C40CDB0_E2, C40CDB0_B74>(__w64 int a, int b);
// FUNCTION: PMR 0x0040CEB0 sym=??$Start@UC40CDB0_E4@@UC40CDB0_B24@@@C40CDB0@@QAE_NHH@Z
template bool C40CDB0::Start<C40CDB0_E4, C40CDB0_B24>(__w64 int a, int b);
// FUNCTION: PMR 0x0040CF30 sym=??$Start@UC40CDB0_E6@@UC40CDB0_B7C@@@C40CDB0@@QAE_NHH@Z
template bool C40CDB0::Start<C40CDB0_E6, C40CDB0_B7C>(__w64 int a, int b);

// FUNCTION: PMR 0x00406550
void ThingTransform::Reset()
{
    m_0 = 0;
    m_4 = 1;
    m_rotation = Quaternion(0.0f, 0.0f, 0.0f, 1.0f);
    {
        Vector zero(0.0f, 0.0f, 0.0f, 0.0f);
        m_position = zero;
    }
}

// FUNCTION: PMR 0x0040A320 sym=??0?$ArrayStatic@PAVBoneController@@$09$0A@@@QAE@XZ
// FUNCTION: PMR 0x0040A4A0 sym=??_G?$ArrayStatic@PAVBoneController@@$09$0A@@@UAEPAXI@Z
template class ArrayStatic<BoneController*, 10, 0>;
// FUNCTION: PMR 0x0040A3A0 sym=??0?$ArrayStatic@PAVLocalBoneController@@$07$0A@@@QAE@XZ
// FUNCTION: PMR 0x0040A4C0 sym=??_G?$ArrayStatic@PAVLocalBoneController@@$07$0A@@@UAEPAXI@Z
template class ArrayStatic<LocalBoneController*, 8, 0>;
// FUNCTION: PMR 0x0040A410 sym=??0?$ArrayStatic@PAVDifferenceAnimModifier@@$03$0A@@@QAE@XZ
// FUNCTION: PMR 0x0040A4E0 sym=??_G?$ArrayStatic@PAVDifferenceAnimModifier@@$03$0A@@@UAEPAXI@Z
template class ArrayStatic<DifferenceAnimModifier*, 4, 0>;

#if !defined(_MSC_VER)
#include <stddef.h>
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(sizeof(void*) != 8 || offsetof(Game, m_1bc) == 0x1E0, "native Game::m_1bc moved: update the views");
static_assert(sizeof(void*) != 8 || (offsetof(Game, m_2df6d0) == 0x370EE0 + PMR_GAME_KART_GROWTH + PMR_GAME_CRITTER_GROWTH && offsetof(Game, m_2df72c) == 0x370F90 + PMR_GAME_KART_GROWTH + PMR_GAME_CRITTER_GROWTH && offsetof(Game, m_2df7b4) == 0x3710A0 + PMR_GAME_KART_GROWTH + PMR_GAME_CRITTER_GROWTH
              && offsetof(Game, m_2df7e8) == 0x371108 + PMR_GAME_KART_GROWTH + PMR_GAME_CRITTER_GROWTH && offsetof(Game, m_2e90dc) == 0x37C1D0 + PMR_GAME_KART_GROWTH + PMR_GAME_CRITTER_GROWTH && offsetof(NetStateManager, m_state) == 0x158
              && offsetof(NetStateManager, m_stateID) == PMR_NSM_STATEID && offsetof(NetStateManager, m_state) == PMR_NSM_STATE),
              "native Game members moved: update State_Game.cpp's kGame_* offsets");
static_assert(sizeof(void*) != 8 || (offsetof(Network_Process_Game, m_types) + offsetof(NetTypeLibBase, m_pairs) == PMR_NETPROC_GAME_TYPEPAIRS
              && offsetof(Network_Process_Game, m_messages) + offsetof(NetMessageLibBase, m_pairs) == PMR_NETPROC_GAME_MESSAGEPAIRS
              && sizeof(NetTypePair) == PMR_SIZEOF_NetTypePair && offsetof(NetTypePair, m_c) == PMR_NETTYPEPAIR_C),
              "Network_Process_Game moved: update pmr/NetworkProcessView.h");
static_assert(sizeof(void*) != 8 || sizeof(InterfaceManager_Process_Game) == 0x105FD0, "native InterfaceManager_Process_Game size (pmr/InterfaceManager_Process.h)");
static_assert(sizeof(void*) != 8 || offsetof(ProcessLib<GameProcesses>, m_ctx) == 0x38, "native process table moved");
static_assert(sizeof(FileStreaming_Process) == PMR_SIZEOF_FileStreaming_Process && sizeof(ForceFeedback_Process) == PMR_SIZEOF_ForceFeedback_Process
              && sizeof(Tiles_Process_Game) == PMR_SIZEOF_Tiles_Process && sizeof(Collisions_Process) == PMR_SIZEOF_Collisions_Process
              && sizeof(ActionManager_Process_Game) == PMR_SIZEOF_ActionManager_Process, "Game's process views (pmr/ViewSize.h)");
static_assert(sizeof(void*) != 8 || sizeof(ProcessLibState<GameProcesses>) == 0x120, "native saved process table size");
static_assert(sizeof(void*) != 8 || sizeof(State_GameManager) == 0x170, "native State_GameManager size (State_GameManager.cpp)");
static_assert(sizeof(void*) != 8 || (offsetof(PlayerPool, m_id) == 0x10 && offsetof(PlayerPool, m_size) == 0x20 && sizeof(PlayerPool) == 0x28), "native PlayerPool (pmr/Players_Process.h PlayerTypeData)");
static_assert(sizeof(void*) != 8 || (offsetof(Players_Process_PMR, m_ctx) == 0xA0 && sizeof(Players_Process_PMR) == 0xB0), "native Players_Process_PMR layout (Players_Process_PMR.cpp)");
static_assert(sizeof(void*) != 8 || (sizeof(SoundManager) == 0x2D0 && sizeof(SoundManager_Process) == 0x2F0 && alignof(SoundManager_Process) == 16), "native SoundManager (pmr/SoundManager.h)");
#pragma clang diagnostic pop
#endif
