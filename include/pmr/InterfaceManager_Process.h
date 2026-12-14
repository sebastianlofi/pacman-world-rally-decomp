#ifndef PMR_INTERFACEMANAGER_PROCESS_H
#define PMR_INTERFACEMANAGER_PROCESS_H

#include "pmr/types.h"
#include "pmr/Process_Base.h"
#include "pmr/Singleton.h"
#include "pmr/Vector.h"
#include "pmr/Color.h"
#include "pmr/MotionView.h"

class InterfaceManager_Process;
class InterfaceObject;
struct InterfaceData;
class ProcessManager;
class Thing_Base;
class Player_Base;
class FileStreaming_Process;
class Triggers_Process;
class World_Process;
class GameSettings_Process;
class ThingManager_Process;
class SoundManager;
class Quaternion;
struct EngineProcesses;
struct ThingManager;
class ThingInterfaceInfo;
struct ScriptEvent;
struct Script_Interface;
struct Script_Elements;
struct Script_Interface_Triggers;
struct Script_Interface_ButtonCondition;
struct Script_Interface_ButtonCondition_ValueCompare;
struct Script_Ele_Button_Info;
struct Script_Ele_Radar_Blip;
struct TACScript_A_SetTarget_Arrow;
struct InterfaceCallbackData;
namespace Gfx { struct Vertex; }

typedef void (*InterfaceCallback)(InterfaceManager_Process* im, InterfaceCallbackData* data, void* user);
typedef void (*InterfaceInfoCallback)(InterfaceManager_Process* im, ThingInterfaceInfo* info);
typedef void (*InterfaceEndCallback)(InterfaceManager_Process* im, u32 slot, void* user);   // SetStateInterfaceEnd_Callback's

enum InterfaceManager_StateTypes { IMST_0, IMST_1, IMST_2, IMST_3, IMST_4, IMST_5 };

struct Label46E3A0
{
    const char** m_src;
    const char* m_text;
    u16 m_len;
    u16 m_shown;
    u32 m_speed;
    bool m_wrap;
    u8 pad71[0x80 - 0x71];
};
struct Vec2_46D270 { float x, y; };
class __declspec(align(16)) CVec4A46D270
{
public:
    Vec2_46D270 xy;
    float z, w;
    CVec4A46D270& operator=(const CVec4A46D270& o);
};
class CVec3_46F5D0
{
public:
    float x, y, z;
    void SetDiff(const CVec3_46F5D0& a, const CVec3_46F5D0& b);
    void SetCross(const CVec3_46F5D0& a, const CVec3_46F5D0& b);
};
struct Color3D30 { u32 v; };
class CVec4 { public: float x, y, z, w; CVec4& operator=(const CVec4& o); };
struct Col470FA0 { u32 v; Col470FA0& operator=(Col470FA0 o) { v = o.v; return *this; } };
struct LineColor46D370 { u32 v; LineColor46D370& operator=(LineColor46D370 o) { v = o.v; return *this; } };
struct PartUv { float m_u0, m_v0, m_u1, m_v1; u8 pad10[8]; float m_18, m_1c, m_20, m_24; };

#if defined(_MSC_VER)
class Motion
#else
class PMR_ALIGN(16) Motion
#endif
{
public:
    Motion();
    virtual ~Motion();
    void Init(__w64 unsigned int clip, bool restart);
    void Draw(__w64 int a);
    bool HeartbeatA(bool* done);
    void Release();
    void BuildMatricesWorld(Quaternion* rotation, Vector* pos, float scale);
#if defined(_MSC_VER)
    u8 pad4[0x10 - 4];
    u32 m_clip;
    u8 pad14[0x2C - 0x14];
    ThingManager* m_2c;
    u8 pad30[0xF0 - 0x30];
#else
    __w64 unsigned int m_clip;
    u8 pad14[PMR_MOTION_SCENE - PMR_MOTION_SCRIPT - sizeof(void*)];
    ThingManager* m_2c;
    u8 pad30[PMR_SIZEOF_Motion - PMR_MOTION_SCENE - sizeof(void*)];
#endif
};
#if !defined(_MSC_VER)
static_assert(sizeof(Motion) == PMR_SIZEOF_Motion && __builtin_offsetof(Motion, m_clip) == PMR_MOTION_SCRIPT
              && __builtin_offsetof(Motion, m_2c) == PMR_MOTION_SCENE, "Motion differs from pmr/MotionView.h");
#endif

struct C4577E0_PartInfo;
struct C454370_PartDef;
struct C454370_Range;
struct Seq3D30; struct PartAction; struct PartRun8; struct Track46D6F0; struct Axes46D370; struct Grid46E4E0;
struct SpriteKind; struct Script_Ele_Text; struct EmitDef470C20; struct PartAnim; struct PartOwner; struct OwnerRace;
struct Path46D6F0; struct TextKind; struct Pos2_3D30; struct LabelSpec; struct C457D10_Ctx;
class InterfaceObject
{
public:
    class FontLine;
    class Corner;
    InterfaceObject();
    ~InterfaceObject();
    __declspec(noinline) static void GetSlicePos_(const float angle, Gfx::Vertex* p);

    union { float m_0; u32 m_0u; struct { Vector m_color0; }; };
    u8 m_10[0x24 - 0x10];
    u8 m_24;
    u8 m_25[0x54 - 0x25];
    u8 m_54;
    u8 m_55[0x60 - 0x55];
    union
    {
        Label46E3A0 m_label;
#if defined(_MSC_VER)
        struct { u32 m_60; u32 m_64; u16 m_68; u16 m_6A; u32 m_6C; bool m_70; u8 m_71, m_72, m_73; };
#else
        struct { const char** m_60; const char* m_64; u16 m_68; u16 m_6A; u32 m_6C; bool m_70; u8 m_71, m_72, m_73; };
#endif
        struct { u8 m_60_[sizeof(void*) == 8 ? 0x12 : 0xA]; u16 m_len; };
        struct { u8 m_60b_[sizeof(void*) == 8 ? 0x10 : 0x8]; u16 m_textLen; u16 m_textPos; int m_textTime; };
        struct { u8 m_60c_[sizeof(void*) == 8 ? 0x19 : 0x11]; u8 m_textures[3]; };
    };
    union { char m_buf[0x80]; u8 m_80; };
    Motion m_100;
#if defined(_MSC_VER)
    u8 m_1f0[0x200 - 0x1F0];
#endif
    union { int m_type; int m_state; };
    union { int m_204; int m_mode; };
    union { u8 m_hidden; u8 m_on; u8 m_208; };
    union { u8 m_209; u8 m_blend; };
    u8 m_20a;
    u8 m_20b;
    union { u8 m_20C; u8 m_changed; u8 m_20c; };
    u8 m_20D;
    union { u16 m_frame; u16 m_20e; };
    u8 m_210;
    u8 m_211;
    u8 m_212[2];
    union { Thing_Base* m_214; __w64 unsigned int m_sound; };
    union { Seq3D30* m_218; __w64 unsigned int m_218u; };
    union { int m_attach; int m_21c; u32 m_21cu; };
    __w64 unsigned int m_220;
    union { Thing_Base* m_224; __w64 unsigned int m_thing; };
    union { PartAction* m_action; PartRun8* m_run8; Track46D6F0* m_track; __w64 unsigned int m_228; };
    union
    {
        Axes46D370* m_axes;
        Grid46E4E0* m_grid;
        SpriteKind* m_kind;
        Script_Ele_Text* m_text;
        void* m_data;
        EmitDef470C20* m_emitDef;
        const u8* m_22c;
        C454370_Range* m_rate;
    };
    union
    {
        Script_Elements* m_def;
        Script_Elements* m_elements;
        C4577E0_PartInfo* m_partInfo;
        C454370_PartDef* m_partDef;
    };
    InterfaceObject* m_parent;
    InterfaceObject* m_238;
    union { __w64 unsigned int m_handle; __w64 unsigned int m_23c; };
    union { Thing_Base* m_view; __w64 unsigned int m_240; };
    union { u32 m_slot; int m_244; int m_child; };
    union { u32 m_target; u32 m_248; };
    union { Thing_Base* m_24c; Thing_Base* m_linkedThing; };
    union { int m_250; u32 m_index; };
    union { u32 m_step; u32 m_254; };
    int m_stepTime;
    u8 m_25C[0x260 - 0x25C];
    u32 m_260;
    __w64 unsigned int m_264;
    u8 m_nextStep;
    u8 m_soundDone;
    u8 m_animState;
    u8 m_26B;
    union { PartAnim* m_anim; __w64 unsigned int m_26c; };
    int m_frameTime;
    u16 m_animFrame;
    u8 m_276[0x27C - 0x276];
    u8 m_27c;
    u8 m_27D[0x284 - 0x27D];
    u32 m_block;
    u8 m_288;
    union { u8 m_289; u8 m_laidOut; };
    union { u8 m_28A; u8 m_gridDone; };
    union { u8 m_col; u8 m_28b; };
    union { u8 m_cell; u8 m_28c; };
    union { u8 m_28d; u8 m_children; };
    u8 m_28E[0x290 - 0x28E];
    union { u32 m_tex; u32 m_font; u32 m_290; };
    union { __w64 unsigned int m_294; PartOwner* m_owner; };
    u8 m_298[0x2BC - 0x298];
    union { u32 m_colour; struct { Color m_color; }; u8 m_rgba[4]; struct { Col470FA0 m_depth; }; struct { LineColor46D370 m_lineColor; }; Color3D30 m_2bc; };
    u8 m_2C0[0x2C4 - 0x2C0];
    u8 m_2C4;
    u8 m_2C5[0x2D0 - 0x2C5];
    union
    {
        struct { float m_w, m_h; };
        struct { float m_2d0f, m_2d4f, m_2d8; };
        struct { float m_scaleX, m_scaleY; };
        struct { float m_width, m_height; };
        struct { CVec3_46F5D0 m_scale; };
        struct { Vector m_2d0; };
    };
    u8 m_2E0[0x2F4 - 0x2E0];
    u8 m_2F4;
    u8 m_2F5[0x300 - 0x2F5];
    union
    {
        struct { float m_x, m_y, m_308; };
        struct { float m_300x_, m_304y_, m_z; };
        struct { float m_px, m_py; };
        struct { Vector m_pos; };
        struct { CVec3_46F5D0 m_pos3; };
        struct { CVec4A46D270 m_marker; };
        struct { CVec4 m_posV4; };
        struct { Vector m_posVec; };
        struct { Vector m_300; };
    };
    u8 m_310[0x324 - 0x310];
    u8 m_324;
    u8 m_325[0x330 - 0x325];
    union
    {
        struct { float m_start, m_end; };
        struct { float m_rx, m_ry, m_rz; };
        struct { float m_angle; };
        struct { float m_330, m_334, m_338; };
        struct { float m_rot[3]; };
        struct { Vector m_rotV; };
        struct { Vector m_330v; };
    };
    u8 m_340[0x354 - 0x340];
    u8 m_354;
    u8 m_355[0x360 - 0x355];
    union
    {
        struct { float m_u0, m_v0, m_u1, m_v1; };
        PartUv m_uv;
    };
    u8 m_388[0x3B8 - 0x388];
    u8 m_3B8;
    u8 m_3B9[3];
    u8 m_3bc[4];
    u16 m_3c0;
    u8 m_3C2[2];
    u8 m_3c4;
    u8 m_3C5;
    u8 m_3C6[2];
    u16 m_3c8;
    u8 m_3CA[0x3D0 - 0x3CA];
    u8 m_3d0;
    u8 m_3D1[0x3E0 - 0x3D1];

    void Reset();
    void DrawWindow(InterfaceData* data);
    void RenderCenterPoints();
    void DrawHelperBox();
    inline Path46D6F0* GetPath();
    void DrawTrajectory();
    void DrawHelperVariables(InterfaceData* data);
    void RenderText(const char* text, Script_Ele_Text* box, u8 font, Pos2_3D30 pos, bool shadow, u8 c, float scale);
    TextKind* GetCurrentFont(Script_Ele_Text* text);
    void SetState(InterfaceData* data, int mode, u32 limit);
    void MoveDialogSystem(InterfaceData* slot, float dt);
    void Move(InterfaceData* data, u32 a, u32 b);
    void Move(InterfaceData* slot, ScriptEvent* ev, float dt);
    inline OwnerRace* Race();
    void Fn46BB20(void* model, u32 a, float w, int b);
    void Fn46E2B0(__w64 unsigned int a);
    void SetText(__w64 unsigned int id);
    void DrawMapBlip(InterfaceData* sc, LabelSpec* spec, u32 p3, const float* pos, float x, float y, float angle, u8 cell);
    void DrawRadar(InterfaceData* item);
    void InternRender(InterfaceData* data);
    void Render(InterfaceData* data);
    void CopyText(const char* text);
    void SetText(const char** src);
    void ClearText();
    void PostMove(InterfaceData* ctx);
    void CalculateManagerLinkPositions(InterfaceData* ctx);
    void DrawStandardGeometry(InterfaceData* list);
    void DrawStandardImage();
    void DrawPieSlice(InterfaceData* data);   // data unused
    void DrawDebug(InterfaceData* data) {}
    void DrawRadarBlips(InterfaceData* src);
    void DrawMap(InterfaceData* src, char round);
    int AddParticle(InterfaceData* s);
    void DrawHelperManager(InterfaceData* ctx);
    void SetState(u32 index, u32 a, u32 b);
    void Initialize(EngineProcesses* processes, InterfaceData* data, Script_Elements* elements, u32& counter, u32 index);
    void SetState(InterfaceData* s, u32 phase, u32 arg);
    void Move(InterfaceData* s, C457D10_Ctx* c, float dt);
    int AddParticle(u32 arg);
};

struct C457360_Src;
struct C4577E0_Src;
struct C454370_Owner;
struct C459EB0_Script;
struct C454370_Script;
struct C4577E0_Rule;
struct C455360_Ctx;
struct C455AF0_Sets;
struct RadarTarget;
struct C457D10_Stack { C459EB0_Script* e[3]; };
struct C457D10_Prs { u8 e[12]; };
class InterfaceManager_Process_2;
struct C459EB0_Event;
typedef void (*C459EB0_Callback)(InterfaceManager_Process_2* r, C459EB0_Event* e, void* arg);
struct __declspec(align(16)) InterfaceOffset
{
    float x, y, z, w;
    operator const Vector&() const { return *(const Vector*)this; }
};
#if defined(_MSC_VER)
typedef u32 PmrIfOffset;
#define PMR_IF_OFFSET_X(s) ((s)->m_60u)
#define PMR_IF_OFFSET_Y(s) ((s)->m_64u)
#else
typedef float PmrIfOffset;
#define PMR_IF_OFFSET_X(s) ((s)->m_60)
#define PMR_IF_OFFSET_Y(s) ((s)->m_64)
#endif
struct InterfaceData
{
    union { u32 m_numObjects; u32 m_count; u32 m_used; };
    union { u32 m_state; int m_ival4; u32 m_4; };
    union
    {
        Player_Base* m_player;
        RadarTarget* m_radarTarget;     // followed target (radar)
        __w64 unsigned int m_ownerId;   // sound owner
        C457360_Src* m_8;
        C4577E0_Src* m_src;
    };
    union { InterfaceObject* m_C; InterfaceObject* m_c; C454370_Owner* m_owner_c; };
    u32 m_10;
    u32 m_14;
    __w64 unsigned int m_18;
    float m_1c;
    C4577E0_Rule* m_20;
    union
    {
        C457D10_Stack m_stack;
        u8 m_24[0x60 - 0x24];
    };
    union
    {
        InterfaceOffset m_offset;
        struct { u32 m_60u; u32 m_64u; };
        struct { float m_60; float m_64; u32 m_68; };
    };
    union
    {
        Script_Interface* m_interface;
        C459EB0_Script* m_script;
        C454370_Script* m_script2;
        __w64 unsigned int m_id;
#if defined(_MSC_VER)
        struct { u8 pad[0x10]; int m_10; }* m_70;   // style (font layer)
#else
        struct { u8 pad[0x20]; int m_10; }* m_70;
#endif
    };
    union { C459EB0_Script* m_74; __w64 unsigned int m_74u; };
    union { u32 m_parent; u32 m_78; };
    float m_7c;
    C457D10_Prs m_prs;
    u8 m_8c;
    union { u8 m_index; u8 m_8d; };
    u8 m_8e;
    union { u8 m_8f; u8 m_linked; };
    union { u8 m_90; u8 m_depth; };
    u8 m_91;
    union { u8 m_92; u8 m_useOffset; };
    union { u8 m_93; char m_paused; };
    u8 m_94;
    u8 m_95;
    u8 m_96;
    u8 m_97;
    u8 m_98;
    u8 m_99;
    union { u8 m_9a; char m_hidden; };
    u8 pad9b;
    union
    {
        InterfaceCallback m_callback;
        C459EB0_Callback m_callback2;
        __w64 unsigned int m_9c;
    };
    union { void* m_callbackData; void* m_callbackArg; __w64 unsigned int m_a0; };
    union
    {
        InterfaceInfoCallback m_infoCallback;
        void (*m_fill)(InterfaceManager_Process* r, C457D10_Ctx* c);
        void (*m_fill2)(InterfaceManager_Process* r, C455360_Ctx* c);
    };
    union
    {
        struct { int m_vars[0x2A]; u32 m_varCount; };
        struct { u32 m_a8[0x2A]; u32 m_150; };
    };
    union { InterfaceObject* m_objects; InterfaceObject* m_parts; };
    union { InterfaceObject* m_158; C455AF0_Sets* m_sets; __w64 unsigned int m_158u; };
    union { InterfaceObject* m_panel; InterfaceObject* m_15c; };
    union { int m_time; u32 m_160; };
    union { struct { float m_x, m_z; }; struct { float m_164, m_168; }; };
    union { u32 m_16c; int m_16ci; };
    union { float m_170; u8 m_curve[0x10]; };
    u8 m_180;
    u8 m_181[0x190 - 0x181];
    u32 m_190;
    u8 m_194[0x1A0 - 0x194];
    u32 Var(u32 i) const { return m_a8[i]; }
    __forceinline bool GetCallback(void*& cb) const { if (!m_callback) return false; cb = (void*)m_callback; return true; }
    __forceinline bool GetVar(u32 i, u32& out) const { if (i >= m_150) return false; out = m_a8[i]; return true; }
    __forceinline bool HasVar(u32 i) const { return i < m_150; }
    struct SlotP { const InterfaceData* p; }; SlotP Self() const { SlotP r; r.p = this; return r; }
    void Init(u8 index) { m_index = index; m_used = 0; }
};

struct C454370_Set;
struct InterfaceQuery { int m_id; C454370_Set* m_set; };
struct InterfaceBlock { u32 m_offset; u32 m_size; u8 m_freed; };
struct InterfaceTimer
{
    union { __w64 unsigned int m_id; __w64 unsigned int m_active; };
    __w64 unsigned int m_4;
    union { __w64 unsigned int m_ops; __w64 unsigned int m_8; };
    u32 m_c;
    float m_pos[2];
    InterfaceTimer& operator=(const InterfaceTimer& o) { m_id = o.m_id; m_4 = o.m_4; m_ops = o.m_ops; m_pos[0] = o.m_pos[0]; m_pos[1] = o.m_pos[1]; return *this; }
};
struct InterfaceMark { u8 m_set; u8 pad[3]; int m_4; };
struct C454370_RefDef;
struct InterfaceRef
{
    u32 m_active;
    u8 pad4[4];
    float m_x, m_y;
    u8 pad10[0x2C];
    u32 m_3c;
    u8 pad40[0x10];
    float m_w, m_h;
    u8 pad58[0x2C];
    float m_angle;
    u32 m_owner;
    C454370_RefDef* m_def;
    u16 m_90;
    u8 m_92;
    u8 pad93[0xD];
};

struct InterfaceEngine_Pad0C { void* pad[0x0C / 4]; };
struct InterfaceEngine_FileStreaming { FileStreaming_Process* m_fileStreaming; };
struct InterfaceEngine_Pad10 { void* pad[(0x38 - 0x10) / 4]; };
struct InterfaceEngine_Triggers { Triggers_Process* m_triggers; };
struct InterfaceEngine_Pad3C { void* pad[(0x4C - 0x3C) / 4]; };
struct InterfaceEngine_World { World_Process* m_world; };
struct InterfaceEngine_Pad50 { void* pad[(0x54 - 0x50) / 4]; };
struct InterfaceEngine_Sound { SoundManager* m_sound; };
struct InterfaceEngine_Pad58 { void* pad[(0x6C - 0x58) / 4]; };
struct InterfaceEngine_GameSettings { GameSettings_Process* m_gameSettings; };
struct InterfaceEngine_Pad70 { void* pad[(0x78 - 0x70) / 4]; };
struct InterfaceEngine_Things { ThingManager_Process* m_things; };
struct InterfaceEngine : public InterfaceEngine_Pad0C, public InterfaceEngine_FileStreaming, public InterfaceEngine_Pad10,
                         public InterfaceEngine_Triggers, public InterfaceEngine_Pad3C, public InterfaceEngine_World,
                         public InterfaceEngine_Pad50, public InterfaceEngine_Sound, public InterfaceEngine_Pad58,
                         public InterfaceEngine_GameSettings, public InterfaceEngine_Pad70, public InterfaceEngine_Things {};

struct C454370_Ctx; class C459EB0_Cam;
struct C454370_Msg; struct C454370_Test; struct C454370_Expr; struct C454370_Rule; struct C454370_Action;
struct C454370_Rules; struct C454370_BlockUser; struct C454370_Time; struct C454D10_Vec2; struct C454A00_Item;
struct C453F40_Desc; struct C4564F0_Item; struct C4564F0_List; struct C456B30_Ops; struct C457360_Ops;
struct C457D10_RuleList; struct C458F60_Action; struct C456E90_Time; struct C4577E0_Rule;
struct DrVec2; struct C458F60_Net;

class InterfaceManager_Process : public Process_Base, public Singleton<InterfaceManager_Process>
{
public:
    InterfaceManager_Process();
    void Destroy();
    virtual ~InterfaceManager_Process();
    virtual void ProcessAdded(ProcessManager* mgr, Process_Base* p);
    virtual void Heartbeat(ProcessManager* mgr);
    virtual void Render(ProcessManager* mgr);
    virtual bool Shutdown(ProcessManager* mgr);
    virtual bool Startup(ProcessManager* mgr);
    virtual void ProcessRemoved(ProcessManager* mgr, Process_Base* p);
    virtual void SignalGameStateChange(InterfaceManager_StateTypes state) {}
    virtual InterfaceManager_StateTypes GetCurrentGameState();
    virtual void MoveObject_Internal_HandleControlInfo(InterfaceData* data, InterfaceObject* object, ThingInterfaceInfo* info, float f, float* out);
    virtual void DrawRadarObject_PauseScreen(InterfaceData* data, InterfaceObject* object, Script_Ele_Radar_Blip* blip, float x, float y) {}
    virtual int SetTargetArrow_Internal(TACScript_A_SetTarget_Arrow* arrow) { return 0; }
    virtual int ButtonAction_Internal(InterfaceData* data, InterfaceObject* object, Script_Interface_Triggers* triggers, Script_Ele_Button_Info* info, u16 button);

    void SetCallBackRoutine(u32 handle, InterfaceCallback cb, void* user);
    void SetInfoCallBackRoutine(u32 handle, InterfaceInfoCallback cb);
    void SetLanguage(u32 language);
    void HideInterface(u32 handle, char hide);
    void AddObject(InterfaceData* data, Script_Elements* elements);
    void LinkThingToObject(u32 handle, u32 controlID, Thing_Base* thing);
    void Interface_DTK_Init();
    void Interface_DTK_Render();
    void SetInterfaceHelpers(u32 which, char on);
    char ButtonCondition(InterfaceData* data, Script_Interface_ButtonCondition* cond);
    char ValueCheck(Script_Interface_ButtonCondition_ValueCompare* cmp, InterfaceData* data);
    void ReleaseInterface(u32 handle);
    void ReleaseAllInterfaces();
    void ReleaseAllUnpausedInterfaces();
    void Backup(u32 handle, u8 key);
    void Backup_Key(InterfaceData* data, Script_Interface_Triggers* triggers, u8 key);
    void ResetInterfaceCallbackData();
    void GetInterfaceCallbackData(u8* b, __w64 unsigned int* a);
    void SetStateAllInterfaces(u32 arg);
    void SetPlayerMessage(u32 v, int which);
    void SetInterfaceVariable(u32 i, u32 var, int value);
    void ReleaseInterface(Script_Interface* script);
    int GetTotalActiveInterfaces();
    int GetTargetNavPoint();
    void CacheInterfaceKill(Script_Interface* script);
    void SetStateInterfaceEnd_Callback(InterfaceEndCallback cb, void* user);
    int Create(__w64 unsigned int a, u32 b, u32 c, u32 d);
#if defined(_MSC_VER)
    bool Create(EngineProcesses* processes, u32 a, u32 b, u32 c);
#else
    bool Create(EngineProcesses* processes, u32 a, u32 b, u32 c) { return Create((__w64 unsigned int)processes, a, b, c) != 0; }
#endif
    __declspec(noinline) void ClampVar(C454370_Ctx* c, u32 i);
    void SetVar(InterfaceData* s, u32 var, int value);
    void SetInterfaceVariable(InterfaceData* s, u32 var, int value);
    void InterfaceUpdateData(u32 slot, const C456B30_Ops* ops);
    void ExecuteActions(InterfaceData* s, const C457360_Ops* ops);
    void UpdateVariables(InterfaceData* s, u8 all, C455360_Ctx* ctx, u8 tick);
    void ClampVariable(InterfaceData* s, u32 var);
    void Trigger(InterfaceData* s, u32 start, u32 stop);
    void FireEvent(int slot, u32 value, int id);
    void AddInterfaceToRender(u32 slot, u32 priority);
    __declspec(noinline) u8 TestCond(const C454370_Test* t, InterfaceData* s);
    int Evaluate(InterfaceData* s, C454370_Expr* e);
    void RemoveOrder(u32 slot);
    void DrawEmitter(const C454A00_Item* it);
    void PreprocessInterface(InterfaceData* s);
    u32 AddFont(const C453F40_Desc* d);
    InterfaceObject* GetInterfaceObjects(u32 n);
    void PlayNextDigitalSoundPack(C4564F0_Item* it, const C4564F0_List* list, __w64 unsigned int arg);
    int ProcessInput(InterfaceData* s, InterfaceObject* p, const C454370_Rules* list, bool force);
    void DrawRect(const C454D10_Vec2* p, float w, float h, u32 color);
    void ButtonAction(InterfaceData* s, u32 a, C454370_Rule* r, C454370_Action* act, u16 b);
    __declspec(noinline) int RunRule(InterfaceData* s, __w64 unsigned int a, C454370_Rule* r, u16 b);
    void OnVarChanged(InterfaceData* s, u32 var, int before, int after);
    void RenderReticules();
    void RenderInterface(InterfaceData* s);
    void RenderSafeFrames();
    __declspec(noinline) int CountTimers();
    void AddTimer(__w64 unsigned int id, const C456B30_Ops* ops, C454370_Time t, __w64 unsigned int e);
    void InterfacePlay(__w64 unsigned int id, bool queued, const C456B30_Ops* ops, C454370_Time t, __w64 unsigned int e);
    inline void StartTimerP(__w64 unsigned int id, bool queued, const C456B30_Ops* ops, const C454370_Time* t, __w64 unsigned int e);
    int CreateInterface(__w64 unsigned int id, __w64 unsigned int e, void* a, void* b);
    InterfaceObject* FindPart(u32 slot, int nth, int kind);
    void SetTarget(C454370_Msg* m);
    void Remove(int i);
    void Unmark(InterfaceObject* item);
    int FindSlot(__w64 unsigned int id);
    __declspec(noinline) bool HasSlot(__w64 unsigned int id);
    void Apply(InterfaceData* slot, u32 a, u32 b);
    void SetOwner(int i, u32 owner);
    void ResetMarks();
    void SetLoadState(InterfaceData* s, u32 mode);
    void SetObjectReactive(InterfaceData* s, u32 a, u32 b);
    void MoveInterface(InterfaceData* s, float dt);
    void MoveAllParticles();
    void UpdateButtonValues();
    void ReleaseInterfaceObjects(InterfaceObject* p);
    void InterfaceUpdateData(u32 slot, __w64 unsigned int ops);
    void UpdateVariables(InterfaceData* s, u32 a, __w64 unsigned int b, u32 c);
    void ExecuteActions(InterfaceData* s, const void* ops);
    void PauseInterface(u32 a, u32 index);
    int ProcessInput(InterfaceData* s, InterfaceObject* p, const C457D10_RuleList* list, bool force);
    int PlayEvent(InterfaceData* s, InterfaceObject* p, C4577E0_Rule* r, u16 b);
    void SetInput(int i, u32 owner);
    u8 GetButtonPress(u32 owner, int key);
    void SetState(u32 handle, int a);
    int ButtonAction(InterfaceData* s, InterfaceObject* p, __w64 unsigned int r, C458F60_Action* act, u16 arg);
    void CheckConditions(InterfaceData* s, InterfaceObject* p);
    void Backup_Key(InterfaceData* s, __w64 unsigned int r, u8 flags);
    u32 CreateInterface(C459EB0_Script* sc, C4577E0_Src* src, C459EB0_Callback cb, void* arg);
    inline void AddPart(InterfaceData* s, struct C4577E0_PartDef* def);
    inline void StartTimed(__w64 unsigned int id, u32 queued, __w64 unsigned int ops, C456E90_Time t, __w64 unsigned int e);
    inline void Follow(u32 n, float a, float b);
    inline InterfaceData* GetSlot(int i);
    void SetObjectReference(InterfaceData* s, u32 id, int on);
    void MoveEmitter(InterfaceObject* p, InterfaceData* s);
    u8 AddFont(size_t font);
    void SetOffset(u32 slot, PmrIfOffset x, PmrIfOffset y);
    void GetFreeEmitter(InterfaceObject* p);
    struct Particle470C20* GetFreeEmitterParticle();
    void RenderBox(CVec4* pos, float w, float h, Col470FA0 c);
    void RenderBox(const Vector* p, float w, float h, Color3D30 c);
    void DrawEmitter(InterfaceObject* p);
    void ExecuteActions(InterfaceData* s, void* actionData);

    FileStreaming_Process* FileStreaming() { InterfaceEngine_FileStreaming* p = m_scene; return p->m_fileStreaming; }
    Triggers_Process* Triggers() { InterfaceEngine_Triggers* p = m_scene; return p->m_triggers; }
    World_Process* World() { InterfaceEngine_World* p = m_scene; return p->m_world; }
    SoundManager* Sound() { InterfaceEngine_Sound* p = m_scene; return p->m_sound; }
    GameSettings_Process* GameSettings() { InterfaceEngine_GameSettings* p = m_scene; return p->m_gameSettings; }
    ThingManager_Process* FxCtx() { InterfaceEngine_Things* p = m_scene; return p->m_things; }

    union { EngineProcesses* m_processes; InterfaceEngine* m_scene; };
    union { ProcessManager* m_processManager; __w64 unsigned int m_20; C458F60_Net* m_net; };
    u8 pad24[0x3C - 0x24];
    u32 m_queryHead;
    u32 m_queryTail;
    u32 m_queryNext;
    InterfaceQuery m_queries[15];
    InterfaceObject m_parts[800];
    u32 m_c1cc0;
    u32 m_c1cc4;
    InterfaceBlock m_blocks[80];
    union { Script_Interface* m_c2088p; C459EB0_Script* m_c2088s; __w64 unsigned int m_c2088; };
    union { void (*m_onRelease)(InterfaceManager_Process_2* r, u32 slot, __w64 unsigned int arg); InterfaceEndCallback m_endCallback; __w64 unsigned int m_c208c; };
    union { __w64 unsigned int m_onReleaseArg; void* m_endUser; u32 m_c2090; };
    union { __w64 unsigned int m_queuedValue; __w64 unsigned int m_c2094; };
    union { char m_queued; u8 m_c2098; };
    u8 padc2099[0xC20A0 - 0xC2099];
    InterfaceData m_slots[0x46];
    u32 m_order[0x46];
    u32 m_orderCount;
    union { const char* m_name; __w64 unsigned int m_c937c; };
    u32 m_c9380;
    u8 m_c9384;
    u8 m_c9385;
    u8 padc9386[2];
    u32 m_params[3];
    u8 padc9394[4];
    InterfaceTimer m_timers[10];
    union { char m_helpers[6]; struct { u8 m_c9488, m_c9489, m_c948a, m_c948b, m_c948c, m_c948d; }; struct { u8 m_debug; }; struct { u8 padc9488[4]; u8 m_frozen; }; };
    u8 padc948e[2];
    union { u32 m_language; u32 m_c9490; };
    union { u8* m_target; void* m_targetp; };
    u32 m_c9498;
    u32 m_c949c;
    union { C459EB0_Cam* m_cam; __w64 unsigned int m_c94a0; };
    int m_c94a4;
    union { int m_countdown; u32 m_c94a8; };
    u32 m_c94ac, m_c94b0, m_c94b4, m_c94b8;
    union { u32 m_objectCounter; u32 m_c94bc; u8 m_ctx[4]; };
    InterfaceMark m_marks[0x18];
    InterfaceRef m_refs[300];
    u32 m_d5100;
    u16 m_prev[4][4];
    u8 m_d5124[0xD5130 - 0xD5124];
};

#if !defined(_MSC_VER)
#include <stddef.h>
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(sizeof(void*) != 8 || sizeof(InterfaceData) == 0x1F0, "native InterfaceData size");
static_assert(sizeof(void*) != 8 || sizeof(InterfaceObject) == 0x4D0, "native InterfaceObject size");
static_assert(sizeof(void*) != 8 || (offsetof(InterfaceObject, m_handle) == 0x308 && sizeof(((InterfaceObject*)0)->m_handle) == 8), "native m_handle (the type-1 sprite's model)");
static_assert(sizeof(void*) != 8 || offsetof(InterfaceManager_Process, m_slots) == 0xF0F40, "native m_slots");
static_assert(sizeof(void*) != 8 || sizeof(InterfaceManager_Process) == 0x105FD0, "native InterfaceManager_Process size");
static_assert(sizeof(void*) != 8 || (offsetof(InterfaceManager_Process, m_c2094) == 0xF0F30 && offsetof(InterfaceManager_Process, m_c2098) == 0xF0F38), "native m_c2094 / m_c2098");
static_assert(sizeof(void*) != 8 || (offsetof(InterfaceManager_Process, m_refs) == 0xF9AB8 && offsetof(InterfaceManager_Process, m_d5100) == 0x105F98), "native m_refs / m_d5100");
static_assert(sizeof(void*) != 8 || offsetof(InterfaceManager_Process, m_prev) == 0x105F9C, "native m_prev");
static_assert(sizeof(void*) != 8 || (sizeof(InterfaceRef) == 0xA8 && offsetof(InterfaceRef, m_def) == 0x90), "native InterfaceRef");
#pragma clang diagnostic pop
#endif
PMR_SIZE(InterfaceObject, 0x3E0);
PMR_SIZE(InterfaceData, 0x1A0);
PMR_OFFSET(InterfaceData, m_vars, 0xA8);
PMR_OFFSET(InterfaceData, m_parts, 0x154);
PMR_OFFSET(InterfaceData, m_170, 0x170);
PMR_OFFSET(InterfaceManager_Process, m_parts, 0xC0);
PMR_OFFSET(InterfaceManager_Process, m_slots, 0xC20A0);
PMR_OFFSET(InterfaceManager_Process, m_timers, 0xC9398);
PMR_OFFSET(InterfaceManager_Process, m_refs, 0xC9580);
PMR_SIZE(InterfaceManager_Process, 0xD5130);

#endif
