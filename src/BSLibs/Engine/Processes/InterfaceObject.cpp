#include "pmr/types.h"
#include "pmr/VSlots.h"
#include "pmr/Vector.h"
#include "pmr/Matrix.h"
#include "pmr/Thing_Base.h"
#include <string.h>
#include <math.h>
#include <stdio.h>
#include "pmr/Color.h"
#include "pmr/GfxTypes.h"
#include "pmr/GFX_Base.h"
#include "pmr/Thing_SoundSequence.h"
#include "pmr/GameSettings_Process.h"
#include "pmr/Singleton.h"
#include "pmr/ThingList.h"
#include "pmr/InterfaceManager_Process.h"
#include "pmr/NetworkProcessView.h"

class InterfaceObject;
struct RadarTarget;
struct Particle470C20;

namespace Gfx {
struct Vertex
{
    float m_0;
    float m_4;
    u32 m_8;
    u32 m_C;
    float m_10;
    float m_14;
};
}
void SinCos(float degrees, float* s, float* c);

struct Def46F8F0 { u16 m_mat; u8 pad2[2]; u8 m_blend; u8 m_reverse; };
struct Vtx46F8F0 { float x, y, u, v; };

// Wrap an angle into [0, 90).
__forceinline int Wrap90(int a)
{
    if (a < 0)
        a += ((-a - 1) / 90u + 1) * 90;
    if (a >= 90)
        a -= (u32)a / 90u * 90;
    return a;
}

struct Rgba46D270 { u8 r, g, b, a; };
struct Line46D270 { Vec2_46D270 a, b; Rgba46D270 c0, c1; };
struct RadarVtx { float x, y, u, v; };
struct QuadVtx { float x, y, u, v; };
typedef RadarVtx QuadVertex;

void strlcpy(char* dst, const char* src, u32 size);

struct UiGridDef
{
    u8 m_byRow;
    u8 m_colsVar;
    u8 m_cols;
    u8 m_rowsVar;
    float m_alignX;
    u8 m_rows;
    u8 pad9[3];
    float m_alignY;
};
struct Grid46E4E0
{
    float m_x[0x21];
    float m_y[0x21];
    float m_w;
    float m_h;
    u8 m_mode;
    u8 m_perRow;
    u8 pad112[2];
    UiGridDef* m_def;
};
struct Border46E4E0 { u8 pad0[4]; u32* m_width; };
struct RadarExt;
struct RadarFan;
struct Def46F8F0;
struct Def470FA0;
struct BorderSet;
struct PartCurves;
struct Script_Ele_Text;
struct KindHdr { u32 m_0; __w64 unsigned int m_4; };
struct PartTargets;
struct PartStep;
struct PartFx;
struct Script_Elements
{
    const char* m_name;
    u32 m_4;
    void* m_condition;
    int m_type;
    u16 m_10;
    u8 m_12;
    u8 m_kind;
    union
    {
        RadarExt* m_ext;
        RadarFan* m_fan;
        __w64 unsigned int m_14;
    };
    union
    {
        Def46F8F0* m_pie;
        Def470FA0* m_helper;
        Border46E4E0* m_18;
        Script_Ele_Text* m_textDef;
        BorderSet* m_border;
        void* m_data;           // kind-specific
        KindHdr* m_hdr;
    };
    u8 m_1C;
    union { u8 m_anchor; u8 m_1d; };
    s16 m_parent;
    union { PartTargets* m_targets; u8* m_20; };
    union
    {
        struct { float m_alignX, m_alignY; };
        struct { float m_pivotX, m_pivotY; };
    };
    const u8* m_align;
    void* m_30;
    union
    {
        PartFx* m_fx;
        PartCurves* m_curves;   // animation curves
        struct Path46D6F0* m_path;  // trajectory (ghost) path
    };
    u8 m_38;
    u8 m_39[3];
    int m_3c;
    u8 m_40[0x44 - 0x40];
    u32 m_stepCount;
    PartStep* m_steps;
    int m_first1;
    int m_first0;
    int m_first2;
    int m_first4;
    int m_first3;
    int m_first5;
};

class Vec2_46D960
{
public:
    float x, y;
    void Scale(float s);
};
struct Rgba46D960 { u8 r, g, b, a; };
struct Vec2f46D370 { float x, y; };
namespace Gfx { struct Text
{
    u32 m_flags;
    u32 m_font;
    union { Rgba46D960 m_rgba; u32 m_color; };
    u32 m_C;
    u32 m_10;
    u32 m_14;
    float m_angle;
    u32 m_1C;
    int m_size;
    int m_24;
    float m_scaleX;
    float m_scaleY;
    int m_alignX;
    int m_alignY;
    float m_boxW;
    float m_boxH;
    float m_x;
    float m_y;
    float m_48;
    float m_4C;
    Text(bool screen);
#if defined(_MSC_VER)
    float Print(const char* s, __w64 int len);
#else
    float Print(const char* s, u32 len);
#endif
    float Print(const char* s) const;
#if defined(_MSC_VER)
    void GetPrintSize(struct Vec2f46D370* out, const char* s, int a);
#else
    Vector2 GetPrintSize(const char* s, u32* visible) const;
    void GetPrintSize(struct Vec2f46D370* out, const char* s, int) { Vector2 v = GetPrintSize(s, (u32*)0); __builtin_memcpy(out, &v, sizeof v); }
#endif
    void SetPos(float x, float y) { m_x = x; m_y = y; }
    void SetBox(float w, float h) { m_boxW = w; m_boxH = h; }
}; }

struct Lines3D30;
struct TextKind;
struct Script_Ele_Text;
#if defined(_MSC_VER)
typedef Script_Ele_Text Script_Ele_Text_Style;
#else
struct Script_Ele_Text_Style
{
    u8 m_0[0xC];
    TextKind* m_font;
    u8 m_10[0xC];
    TextKind* m_1c;
    TextKind* m_20;
    u8 m_24[0xC];
};
#endif
struct Script_Ele_Text_Link
{
    u32 m_0;
    Script_Ele_Text_Style* m_4;
};
struct Script_Ele_Text
{
    u8 m_0[2];
    u8 m_2;
    u8 m_3;
    u8 m_4;
    u8 m_5;
    u8 m_6[(sizeof(void*) == 8 ? 0x18 : 0xC) - 0x6];
    union
    {
        TextKind* m_font;               // the font (m_2 clear)
        Script_Ele_Text_Link* m_link;   // the style link (m_2 set)
        Lines3D30* m_c;                 // outline glyph lines (RenderText)
    };
    union { u8 m_boxed; bool m_wrap; };
    u8 m_alignX;
    u16 m_w;
    u16 m_h;
    u8 m_alignY;
    u8 m_scaled;
    float m_18;
    u8 m_1c[0x20 - 0x1C];
    TextKind* m_20;
};

class CVec4_46F5D0 : public CVec3_46F5D0
{
public:
    float w;
    CVec4_46F5D0& operator=(const CVec4_46F5D0& o);
};
struct __declspec(align(16)) CVec4A_46F5D0 : public CVec4_46F5D0 {};
struct __declspec(align(16)) CVec3A_46F5D0 : public CVec3_46F5D0 {};

class CMatrix44_46F5D0
{
public:
    CVec4_46F5D0 r[4];
    void SetRows(const CVec4_46F5D0& a, const CVec4_46F5D0& b, const CVec4_46F5D0& c, const CVec4_46F5D0& d);
    void SetEuler(float rx, float ry, float rz);
    void SetIdentity();
    void Transform(const CMatrix44_46F5D0& m);
    void SetTrans(const CVec4_46F5D0& v) { r[3].x = v.x * r[0].x + v.y * r[1].x + v.z * r[2].x; r[3].y = v.x * r[0].y + v.y * r[1].y + v.z * r[2].y; r[3].z = v.x * r[0].z + v.y * r[1].z + v.z * r[2].z; }
};
struct __declspec(align(16)) CMatrix44A_46F5D0 : public CMatrix44_46F5D0 {};

struct Color_46F5D0 { u32 m_v; Color_46F5D0(u32 v) : m_v(v) {} Color_46F5D0(const Color_46F5D0& o) : m_v(o.m_v) {} };

#if !defined(_MSC_VER)
#include "pmr/Set.h"
#endif
namespace Gfx { class GFX_Base_5
{
public:
    CVec4_46F5D0* GetCameraPosition();
    void GetCameraOrientation(CVec4_46F5D0* a, CVec4_46F5D0* b, CVec4_46F5D0* c);
#if defined(_MSC_VER)
    void DrawShape(u32 handle, const CMatrix44_46F5D0* m, Color_46F5D0 c);
#else
    void DrawShape(__w64 unsigned int handle, const CMatrix44_46F5D0* m, Set<Gfx::ViewIndex> views);
#endif
}; }

extern "C" void SinCosRad(float a, float* s, float* c);
struct RadarOpts
{
    u8 pad0[PMR_VIEW_SIZE(0x88, 0xC4)];
    u32 m_tex;
    float m_cy, m_cx;
    float m_w, m_h;
    float m_sx, m_sy;
};
struct PartCurve { u32 m_0; void* m_4; };
struct PartCurves { union { PartCurve m_pos; u8 m_0[8]; }; union { PartCurve m_rot; u8 m_8[8]; }; union { PartCurve m_size; u8 m_10[8]; };
                    union { PartCurve m_color; u8 m_18[8]; }; union { PartCurve m_uv; u8 m_20[8]; }; };
void ExtractColorKey(const void* curve, void* out, float dt);
void ExtractScaleKey(const void* curve, void* out, float dt);
void ExtractUVKey(const void* curve, void* out, float dt);
#if defined(_MSC_VER)
void ExtractColorKey(const void* curve, void* out, int flags);
void ExtractScaleKey(const void* curve, void* out, int flags);
void ExtractUVKey(const void* curve, void* out, int flags);
#else
inline void ExtractColorKey(const void* curve, void* out, int flags) { ExtractColorKey(curve, out, (float)flags); }
inline void ExtractScaleKey(const void* curve, void* out, int flags) { ExtractScaleKey(curve, out, (float)flags); }
inline void ExtractUVKey(const void* curve, void* out, int flags) { ExtractUVKey(curve, out, (float)flags); }
#endif

struct Kind0Data { u8 m_type; u8 m_1; u8 pad2[2]; __w64 unsigned int m_4; u8* m_8; };
struct Kind5Data { u16 m_0; u8 pad2[2]; u8 m_4; };
struct Kind13Data { u8 pad0; u8 m_1; u8 pad2[sizeof(void*) == 8 ? 0xE : 6]; u32 m_8; u16* m_c; };
struct SoundRefs { u8 pad0[sizeof(void*) == 8 ? 0x10 : 0xC]; size_t m_c; u8 pad10[sizeof(void*) == 8 ? 0x10 : 0xC]; size_t m_1c; size_t m_20; };
struct ScriptEvent;
struct SoundSel { u32 m_0; SoundRefs* m_4; };
// m_c is a sound id when m_2 is 0, else a selector.
struct Kind1Data { u8 pad0[2]; u8 m_2; u8 pad3; __w64 unsigned int m_4; u8 pad8[4]; SoundSel* m_c; };

struct Pos2_3D30 { float x, y; Pos2_3D30() {} Pos2_3D30(const Pos2_3D30& o) { *this = o; } };

struct Glyph3D30 { u8 pad0[0x1C]; Vector* m_1c; };
struct Line3D30
{
    u8 m_0;
    u8 m_1;
    u8 pad2[2];
    int m_4, m_8;
    Glyph3D30* m_c;
    float m_10, m_14, m_18;
    Glyph3D30* m_1c;
    Glyph3D30* m_20;
};
struct Lines3D30 { int m_0; Line3D30* m_4; };
struct Box3D30;
struct ThingManager;
struct Seq3D30;

struct Opts
{
    u8 pad0[PMR_VIEW_SIZE(0x7E, 0xBA)];
    u8 m_7e;
    u8 pad7f[0x94 - 0x7F];
    float m_94, m_98;
    u8 pad9c[0xA4 - 0x9C];
    float m_a4, m_a8;
};
struct LabelEntry { u8 m_kind; u8 m_id; u8 pad[2]; };
struct LabelDef
{
    u32 m_0;
    u8 m_4;
    u8 pad5[2];
    u8 m_rotate;
    u32* m_8;
    u8 padc[4];
    float m_size;
    u32 m_count;
    LabelEntry* m_entries;
};
struct LabelSpec { u8 pad0[2]; u8 m_on; u8 pad3[PMR_VIEW_SIZE(5, 0xD)]; LabelDef* m_def; };
struct OptsLink;
class World_Process
{
public:
    u8 pad0[PMR_WORLD_DATA];
    OptsLink* m_2c;
    RadarOpts* World_GetWorldData();
};
struct RadarXform { u8 pad0[0x20]; float m_20; u8 pad24[4]; float m_28; u8 pad2c[4]; float m_30; u8 pad34[4]; float m_38; };
class RadarCam { public: virtual void V0(); virtual void V1(); virtual RadarXform* GetXform(); };
struct RadarTarget { u8 pad0[PMR_PLAYER_THING]; union { RadarCam* m_cam; __w64 unsigned int m_44; }; };
struct RadarExt { float m_rx, m_ry; };
struct RadarFan { u8 m_n; u8 pad1[3]; float m_rx, m_ry; };

struct IconTex { u32 m_0; };
struct IconDesc
{
    u32 m_tex;
    u8 m_4;
    u8 pad5[2];
    u8 m_rotate;
    IconTex* m_near;
    u8 padc[4];
    float m_nearSize;
    IconTex* m_far;
    u8 pad18[8];
    float m_farSize;
};
struct IconInfo { u8 m_0; u8 m_on; u8 pad2[2]; IconDesc* m_icon; };
struct PMR_VIEW_ALIGN16 IconThing
{
    u8 pad0[PMR_THING_FLAGS];
    u32 m_flags;
    u8 pad34[PMR_THING_END - PMR_THING_FLAGS - 4];
    IconInfo* m_info;
    u8 pad134[PMR_VIEW_SIZE(0x1E0 - 0x134, 0x230 - 0x180)];
    float m_x;
    u8 pad1e4[4];
    float m_z;
    u8 pad1ec[0x215 - 0x1EC];
    u8 m_nearFrame;
    u8 m_farFrame;
    u8 pad217[0x21C - 0x217];
    u8 m_visible;
    u8 pad21d[PMR_VIEW_SIZE(0x240 - 0x21D, 0x290 - 0x26D)];
};
struct IconPool { u8 pad0[PMR_THINGTYPE_THINGS]; IconThing* m_items; u8 pad1c[2]; u16 m_count; };   // (ThingTypeData)

struct UV { float u, v; };
inline void SetUV(UV& d, float a, float b) { d.u = a; d.v = b; }
struct Border { u32 m_size; float m_edge; u32 m_mode; };
struct BorderSet { u8 m_kind; u8 pad1[3]; Border* m_border; u32 m_count; u32* m_ids; };
struct OutlineSeg { float x0, y0, x1, y1; u32 c0, c1; };

struct ViewSprite { u8 pad0[PMR_VIEW_SIZE(0x88, 0xC4)]; u16 m_frame; u8 pad8a[0xA4 - 0x8A]; float m_a4; float m_a8; };
struct __declspec(align(16)) Mat8
{
    Vector m_x, m_y, m_z, m_pos;
    void SetEuler(float a, float b, float c);
    void Identity();
    void SetProduct(const Mat8& a, const Mat8& b);
    void Transform(const Mat8& m);
};

extern "C" int RandomArraySelection(u32 n);
extern "C" float RandomAdd(float lo, float hi);
extern "C" void FloatToStr(char* buf, const char* fmt, float v);

typedef Color RfColor;

// View item of a 3D viewport part (type 4)
struct ViewItem
{
    u8 m_kind;
    u8 pad1[3];
    float m_4;
    RfColor m_color;
    u8 padc[4];
    Vector m_dir;
    Vector m_20;
    float m_30;
    u8 pad34[0xC];
};
struct ViewData { u8 pad0[4]; u32 m_count; PMR_PTR32(ViewItem*) m_items; u8 padc[4]; Vector m_10; };
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || __builtin_offsetof(ViewData, m_10) == 0x10, "ViewData: file layout natively");
#endif

class SoundManager
{
public:
    int PlayAudioSample(u32 id, int volume, int pitch, int group, u8 flag);
    void SetAudioSample(int h, int type, int v);
};

struct LabelText { const char* m_0; };
struct LabelFmt { u8 m_0; u8 m_1; };
struct LabelValue { u8 pad0[8]; u8 m_kind; u8 pad9[3]; LabelFmt* m_fmt; u8 pad10[0xC]; float m_1c; float m_20; };
struct LabelItem
{
    u8 pad0[8];
    LabelText* m_8;
    u32 m_c;
    LabelValue* m_10;
    int m_14;
    LabelValue* Value() { return m_10; }
};
class Triggers_Process
{
public:
    void FormatVariable(struct RaceEntry* entry, char* out);
    LabelItem* GetMissionDescription(u16 id);
    bool MissionTarget_IsTargetValid(int i);
    bool MissionTarget_IsTargetNew(int i);
    float MissionTarget_GetDistanceSquared(int i);
    int MissionTarget_GetHPS(int i, u8 k);
    float MissionTarget_GetAngle(int i);
};
class ThingManager_Process
{
public:
    u8 pad0[PMR_VIEW_SIZE(0xD4, 0x110)];
    void* m_pMotions;
    Triggers_Process* m_pTriggers;
    IconPool* GetThingTypeData(u32 hash);
};
inline Triggers_Process* Labels() { return Singleton<ThingManager_Process>::pSingleton->m_pTriggers; }

struct RaceEntry { u32 m_id; u8 pad4[PMR_VIEW_SIZE(0x1C, 0x2C)]; float m_20; u8 pad24[PMR_VIEW_SIZE(0x8C - 0x24, 0x110 - 0x34)];
                   const char* m_8c; u8 pad90[PMR_VIEW_SIZE(8, 0x10)]; const char* m_98; };
struct RaceList { u32 m_count; RaceEntry** m_items; u32 m_8; RaceEntry** m_c; };
struct RaceView { u8 pad0[PMR_VIEW_SIZE(0x18, 0x30)]; RaceList* m_18; };
struct RaceViewP { RaceView* p; };
struct ViewSource { u8 pad0[PMR_WORLD_DATA]; RaceView* m_2c; RaceView* View() const { return m_2c; } RaceViewP ViewP() const { RaceViewP r; r.p = m_2c; return r; } };
extern u32 g_iFPS;

class GameSession
{
public:
    virtual void V0(); PMR_VDTOR_2ND
    virtual void V4();
    virtual void* Model();
    virtual void VC();
    virtual void V10();
    virtual int Stat14();
    virtual int Stat18();
    int GetConnectionRating();
    u8 pad4[0xAC];
};
struct KartTable { u8 pad0[PMR_MATCHMAKER_SESSIONS]; GameSession m_stats[0x14]; u32 m_count; };
struct RaceHolder
{
    u8 pad0[PMR_NETPROC_MATCHMAKER];
    u8 m_44[PMR_MATCHMAKER_ACTIVE];
    __w64 unsigned int m_54;
    KartTable* Table() { return m_54 ? (KartTable*)m_44 : 0; }
};
struct OwnerBase { u8 pad0[PMR_VIEW_SIZE(0x74, 0xE8)]; };
struct OwnerRace { RaceHolder* m_0; };
struct PartOwner : OwnerBase, OwnerRace {};

struct XformThing { virtual void V0(); virtual void V4(); virtual struct ThingXform* GetXform(); };
struct ThingXform { u8 pad0[0x20]; float m_20; u8 pad24[4]; float m_28; };

struct ScriptEvent
{
    XformThing* m_0;
    u32 m_4;
    void* m_8;
    u8 padc[8];
    u32 m_14;
    u32 m_18;
    u32 m_1c;
    u8 pad20[4];
    u8 m_24;
    u8 m_25;
    u8 pad26[2];
    u32 m_28;
    u16 m_2c;
};
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(ScriptEvent, m_14) == 0x20 && __builtin_offsetof(ScriptEvent, m_2c) == 0x38),
              "ThingInterfaceInfo natively (m_healthPercent 0x20)");
#endif

#if defined(_MSC_VER)
struct RunFrame { u8 pad0[0xC]; u8 m_action[8]; };
#else
#pragma pack(push, 4)
struct RunActions { u32 m_count; void* m_ops; };
#pragma pack(pop)
struct RunFrame { u8 pad0[0xC]; RunActions m_action; };
struct RunActionsN { u32 m_count; void* m_ops; };
#endif
struct PartRun8
{
    u32 m_count;
    RunFrame* m_frames;
    PartCurve m_pos;
    PartCurve m_rot;
    union { PartCurve m_size; u32 m_18; };
    union { PartCurve m_color; u32 m_20; };
    PartCurve m_uv;
};
void ExtractColorKey(const void* curve, void* out, float dt);
void ExtractScaleKey(const void* curve, void* out, float dt);
void ExtractUVKey(const void* curve, void* out, float dt);
void EvalFrame_4A2220(const void* run, void* out, float dt);
void ExtractTextureKey(const void* f, u16* frame, float dt);

#if defined(_MSC_VER)
struct ClipRef { u32 m_clip; u32 m_4; };
struct ModelData { u32 m_count; ClipRef* m_clips; u8 m_mode; u8 m_var; u8 pada[2]; u8 m_action[8]; };
#else
struct ClipRef { __w64 unsigned int m_clip; __w64 unsigned int m_4; };
struct ModelData { u32 m_count; ClipRef* m_clips; u8 m_mode; u8 m_var; u8 pada[2]; RunActions m_action; u8 m_1c[0x28 - 0x20]; };
#endif
struct VarStep { u32 m_var; u8 m_fromVar; u8 pad5[3]; u32 m_8; };
struct VarList { void* m_interface; u32 m_4; u32 m_count; VarStep* m_items; };
#if !defined(_MSC_VER)
struct VarVis { void* m_interface; u8 m_4; u8 m_5; };
#endif

struct TypeSound { u32 m_id; u8 pad4; u8 m_group; u8 m_flag; u8 pad7; float* m_8; u8 padc[4]; float m_volume;
                   float m_lo; float m_hi; };
#if defined(_MSC_VER)
struct TextKind { u8 pad0[0x10]; int m_10; TypeSound* m_14; u8 m_18[8]; };
#else
struct TextKind { u8 pad0[0x10]; int m_10; u32 m_14; u8 m_18[0x10]; };
#endif
#if defined(_MSC_VER)
struct SoundRef { u32 m_id; u32 m_4; };
#else
struct SoundRef { const char** m_id; u32 m_4; };
#endif
struct SoundSel8 { u32 m_count; SoundRef* m_items; u8 m_8; u8 pad9; u16 m_var; };
struct FmtP { u8* p; };
struct TextData { u8 m_kind; u8 m_var; u8 pad2[sizeof(void*) == 8 ? 0xE : 6]; void* m_8; FmtP Fmt() const { FmtP r; r.p = (u8*)m_8; return r; } u8 FmtKind() const { return *(u8*)m_8; } u32 VarIndex() const { return m_var; } };
struct FrameSel { u32 m_count; u16* m_frames; u8 pad8[2]; u8 m_a; u8 m_b; u8 padc[4]; u8 m_10; u8 pad11; u16 m_var; };
struct FrameData { u8 pad0[sizeof(void*) == 8 ? 0x10 : 8]; FrameSel* m_8; };   // Script_Ele_Sprite (m_anim: a ShaderAnim)
struct ArrowData { float m_0; float m_4; float m_8; float m_c; };

struct OptsLink { Opts* m_opts; u8 pad4[PMR_VIEW_SIZE(0x14, 0x28)]; RaceList* m_18; };
struct RaceRules { u8 pad0[PMR_VIEWMANAGER_PLAYERMODE]; int m_mode; };   // ViewManager_Process::m_playerMode
struct ThingManager { u8 pad0[PMR_VIEW_SIZE(0xC4, 0xF0)]; RaceRules* m_rules; u8 padc8[PMR_VIEW_SIZE(0xD8 - 0xC8, 0x20)]; Triggers_Process* m_d8; };

struct SpriteKind { u8 pad0[2]; u8 m_centred; u8 pad3; void* m_texture; void* m_anim; u8 m_pointU; u8 m_pointV; };

class __declspec(align(16)) CVec4A470FA0 : public CVec4 {};
// FUNCTION: PMR 0x0046BB00 sym=?GetSlot@InterfaceManager_Process@@QAEPAUInterfaceData@@H@Z
inline InterfaceData* InterfaceManager_Process::GetSlot(int i) { return &m_slots[i]; }
struct Vec2470FA0
{
    float x, y;
    Vec2470FA0() {}
    Vec2470FA0(const Vec2470FA0& o) { *(__int64*)this = *(const __int64*)&o; }
    Vec2470FA0& operator=(const Vec2470FA0& o) { *(__int64*)this = *(const __int64*)&o; return *this; }
};
struct Quad470FA0 { Vec2470FA0 m_p0; Vec2470FA0 m_p1; Col470FA0 m_z0, m_z1; Vec2470FA0 m_p2; Vec2470FA0 m_p3; Col470FA0 m_z2, m_z3; };
struct Def470FA0;
struct Count470FA0 { u8 m_0; u8 m_isVar1; u8 m_n; u8 m_isVar2; u8 pad4[4]; u8 m_m; };
struct Def470FA0
{
    float m_x[32];
    union { float m_y80[34]; struct { float padx; float m_y[33]; }; };
    u8 pad108[0x110 - 0x108];
    u8 m_mode;
    u8 m_div;
    u8 pad112[2];
    Count470FA0* m_count;
};

struct Line46D370 { Vec2f46D370 a, b; LineColor46D370 c0, c1; };
struct __declspec(align(16)) Vec46D370
{
    union
    {
        struct { float x, y; };
        Vec2f46D370 xy;
    };
    float z, w;
    Vec46D370(float x_, float y_, float z_, float w_);
};
struct Axes46D370 { u32 m_maxX, m_maxY, m_divX, m_divY; };
struct Vec2f46D6F0
{
    float x, y;
};
struct Line46D6F0 { Vec2f46D6F0 a, b; Color c0, c1; };
struct Split46D6F0
{
    Vec2f46D6F0 pos;
    u32 pad8[2];
    u8 m_style;
    u8 pad11[3];
    float m_time;
    u32 pad18[2];
    int Time() const { return (int)m_time; }
};
struct Path46D6F0 { u32 m_count; Split46D6F0* m_splits; };
struct Track46D6F0 { u8 pad0[PMR_VIEW_SIZE(8, 0x10)]; Path46D6F0 m_path; };
struct Ghost46D6F0 { u8 pad0[0x34]; Path46D6F0* m_path; };

struct Xform473B60 { u8 pad0[0x30]; float m_pos[4]; };
class PMR_VIEW_ALIGN16 Sprite473B60
{
public:
    virtual void V0(); virtual void V1();
    virtual Xform473B60* GetXform();
    u8 pad4[PMR_THING_FLAGS - sizeof(void*)];
    u32 m_flags;
    u8 pad34[PMR_THING_SLAVEMATRIX - PMR_THING_FLAGS - 4];
    Xform473B60 m_local;
    u8 padF0[PMR_THING_END - PMR_THING_SLAVEMATRIX - 0x40];
    LabelSpec* m_130;
    u8 pad134[PMR_VIEW_SIZE(0x217 - 0x134, 0x267 - 0x180)];
    u8 m_217;
    float m_218;
    u8 pad21C;
    u8 m_visible;
    u8 pad21E[PMR_VIEW_SIZE(0x240 - 0x21E, 0x290 - 0x26E)];
    void Move(int a);
    bool TestFlag(int bit) { return ((m_flags >> bit) & 1) != 0; }
};
struct SpriteList473B60 { u8 pad0[PMR_THINGTYPE_THINGS]; Sprite473B60* m_items; u8 pad1C[2]; u16 m_count; };   // (ThingTypeData of Thing_RadarBlip)
struct Things473B60 { SpriteList473B60* GetThingTypeData(u32 key); };
struct Pause473B60 { u8 IsGamePaused(); };
class Interface473B60
{
public:
    virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void V3(); virtual void V4();
    virtual void V5(); virtual void V6(); virtual void V7(); virtual void V8(); virtual void V9();
    virtual void V10(); virtual void V11(); virtual void V12(); virtual void V13();
    virtual void Place(InterfaceData* item, void* owner, u32 layer, float x, float y);
};
extern u32 g_iDeltaTimeMS;
extern "C" int RandomAdd_s32(int base, int range);
struct Curve470C20 { u32 m_0; void* m_4; };   // a key track: count, keys
#if defined(_MSC_VER)
void ExtractColorKey(Curve470C20* c, void* out, int t);
void ExtractScaleKey(Curve470C20* c, void* out, int t);
#else
inline void ExtractColorKey(Curve470C20* c, void* out, int t) { ExtractColorKey((const void*)c, out, (float)t); }
inline void ExtractScaleKey(Curve470C20* c, void* out, int t) { ExtractScaleKey((const void*)c, out, (float)t); }
#endif
#if defined(_MSC_VER)
typedef Curve470C20 Curve470C20P;
#else
#pragma pack(push, 4)
struct Curve470C20P { u32 m_0; void* m_4; };
#pragma pack(pop)
inline void ExtractColorKey(Curve470C20P* c, void* out, int t) { Curve470C20 n; n.m_0 = c->m_0; n.m_4 = c->m_4; ExtractColorKey(&n, out, t); }
#endif

struct Emit470C20
{
    u16 m_0;
    u8 pad2[6];
    int m_lifeMin;
    int m_lifeRange;
    u8 pad10[8];
    float m_speedMin;
    float m_speedRange;
    float m_spinMin;
    float m_spinRange;
    u8 pad28[4];
    Curve470C20P m_color;
    Curve470C20 m_size;
#if !defined(_MSC_VER)
    u32 m_3c;
#endif
};
struct EmitDef470C20 { u8 pad0[8]; int m_spread; u32 m_count; Emit470C20* m_emits; };
struct Particle470C20
{
    int m_life;
    u8 pad4[4];
    float m_x, m_y;
    float m_vx, m_vy;
    u8 m_color[0x24];
    u8 m_rgba[4];
    u8 pad40[4];
    u8 m_44;
    u8 pad45[0x50 - 0x45];
    float m_size[3];
    u8 pad5C[0x74 - 0x5C];
    u8 m_74;
    u8 pad75[0x80 - 0x75];
    float m_spin;
    u32 m_84;
    u32 m_88;
    Emit470C20* m_emit;
    u16 m_90;
    u8 m_flip;
};

struct PartAction { u8 pad0[sizeof(void*) == 8 ? 0x60 : 0x30]; __w64 unsigned int m_30; u8 m_34[4]; };
struct PartStep { u8 m_kind; u8 pad1[PMR_VIEW_SIZE(3, 0x7)]; PartAction* m_action; u32 m_8; };
struct PartTarget { u8 pad0[sizeof(void*) == 8 ? 0x10 : 8]; u32 m_8; u8 padc[sizeof(void*) == 8 ? 0x30 - 0x14 : 0x1C - 0xC]; };
struct PartTargets { u8 pad0[sizeof(void*) == 8 ? 0x38 : 0x20]; u32 m_count; PartTarget* m_items; };

class ThingManager_Process;
void Thing_SoundSequence_Stop(ThingManager_Process* m, __w64 unsigned int h);

struct PartColor { u8 r, g, b, a; };
struct AnimFrame { int m_0; u8 pad4[0x10]; int m_14; };
struct PartAnim
{
    u8 pad0[0xC];
    AnimFrame* m_loop;
    u32 m_idleCount;
    AnimFrame* m_idle;
    u32 m_moveCount;
    AnimFrame* m_move;
    u8 pad20[4];
    PartColor* m_24;
    Vector* m_28;
    u8 m_state;
    u8 pad2d[3];
    int m_frame;
};

struct SeqStep
{
    PartAnim* m_anim;
    u8 m_4;
    u8 m_5;
    u8 m_loop;
    u8 m_loopFrame;
    u32 m_8;
    u8 padc[4];
    u32 m_10;
    u8 pad14[4];
    u32 m_sound;
    u8 m_action[8];
    int m_time;
    u8 m_28;
    u8 pad29[3];
};
struct SeqGroup { u32 m_count; SeqStep* m_steps; };
struct SeqData { u32 m_count; PMR_PTR32(SeqGroup*) m_groups; u32 m_var; };
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || __builtin_offsetof(SeqData, m_var) == 8, "SeqData: file layout natively");
#endif
struct KindData { u32 m_0; __w64 unsigned int m_4; };

struct PartFx { u8 pad0[sizeof(void*) == 8 ? 0x20 : 0x10]; u32 m_10; Vector* m_14; u32 m_18; PartColor* m_1c; };   // Script_Ele_Tracks (scale / colour tracks)

extern "C" int RandomNumberGenerator_GetRandomInteger(int lo, int hi);
void ExtractTextureKey(AnimFrame* f, u16* frame, float dt);

struct ScriptMsg
{
    u32 m_0;
    u16 m_4;
    u16 m_6;
    u16 m_8;
    u16 m_a;
    char m_text[16];
    float m_value;
    int m_cmd;
    int m_args[8];
};
class InterfaceManager_Process;
typedef void (*ScriptCallback)(InterfaceManager_Process* mgr, ScriptMsg* msg, u32 arg);
inline void ScriptTrace(const char* fmt, ...) {}

inline Path46D6F0* InterfaceObject::GetPath()
{
    if (m_track->m_path.m_count)
        return &m_track->m_path;
    if (m_def->m_path->m_count)
        return m_def->m_path;
    return 0;
}
inline OwnerRace* InterfaceObject::Race() { return m_owner; }
PMR_SIZE(InterfaceObject, 0x3E0);
PMR_OFFSET(InterfaceObject, m_state, 0x200);
PMR_OFFSET(InterfaceObject, m_run8, 0x228);
PMR_OFFSET(InterfaceObject, m_294, 0x294);
PMR_OFFSET(InterfaceObject, m_uv, 0x360);
PMR_OFFSET(InterfaceObject, m_3c8, 0x3C8);
PMR_SIZE(InterfaceObject, 0x3E0);
PMR_OFFSET(InterfaceData, m_170, 0x170);
PMR_OFFSET(KartTable, m_count, 0xDE0);
#if !defined(_MSC_VER)
static_assert(sizeof(GameSession) == PMR_SIZEOF_GameSession && offsetof(KartTable, m_count) == PMR_MATCHMAKER_COUNT
              && offsetof(RaceHolder, m_54) == PMR_NETPROC_MATCHMAKER + PMR_MATCHMAKER_ACTIVE
              && sizeof(OwnerBase) == PMR_VIEW_SIZE(0x74, 0xE8), "InterfaceObject.cpp: the lobby and engine process views");
static_assert(offsetof(RadarTarget, m_cam) == PMR_PLAYER_THING, "RadarTarget: Player_Base::m_thing");
static_assert(sizeof(void*) != 8 || (offsetof(Track46D6F0, m_path) == 0x10 && sizeof(Split46D6F0) == 0x20),
              "Track46D6F0: Script_Ele_EventTracks::m_positionCount / m_position (Script_VectorKey) natively");
static_assert(sizeof(void*) != 8 || (offsetof(RaceEntry, m_20) == 0x30 && offsetof(RaceEntry, m_8c) == 0x110 && offsetof(RaceEntry, m_98) == 0x128),
              "RaceEntry: TACScript_Variable::m_value, TACScript_MissionObjective::m_name / m_98 natively");
#endif

// Square-wave flicker: the sign flips every four steps.
class InterfaceObject::Corner
{
public:
    u8 m_count;
    float m_v;
    void Next_();
    void Init(bool neg, bool odd);
    void GetInline(Gfx::Vertex* out)
    {
        out->m_4 = m_v;
        float t = m_v;
        t *= 0.5f;
        t += 0.5f;
        out->m_14 = t;
        Next_();
        out->m_0 = m_v;
        t = m_v;
        t *= 0.5f;
        t += 0.5f;
        out->m_10 = t;
        Next_();
    }
    __declspec(noinline) void Get(Gfx::Vertex* out);
};

class InterfaceObject::FontLine
{
public:
    u8 pad0[PMR_VIEW_SIZE(0x71, 0x79)];
    u8 m_font;
    u8 pad72[0x80 - 0x72];
    char m_buf[0x80];
    void SetTextLine(const char* text, int width, float scale, bool ellipsis);
};

static int WrapRange_s32(int v, int lo, int hi);

// FUNCTION: PMR 0x0046BB20 // PSP: InterfaceObject::FontLine::SetTextLine(const char*, int, float, bool)
void InterfaceObject::FontLine::SetTextLine(const char* text, int width, float scale, bool ellipsis)
{
    float dots;
    float w;
    float h;
    Singleton<Gfx::GFX_Base>::pSingleton->GetPrintRect(text, m_font, 0, &w, &h);
    if ((int)(w * scale) <= width)
    {
        strlcpy(m_buf, text, 0x80);
        return;
    }
    dots = 0.0f;
    if (ellipsis)
    {
        Singleton<Gfx::GFX_Base>::pSingleton->GetPrintRect("...", m_font, 0, &dots, &h);
        dots *= scale;
    }
    size_t len = strlen(text);
    if (len > 0x7F)
        len = 0x7F;
    u32 i = 0;
    if (len > 0)
    {
        float limit = (float)width;
        do
        {
            m_buf[i] = text[i];
            i++;
            m_buf[i] = 0;
            Singleton<Gfx::GFX_Base>::pSingleton->GetPrintRect(m_buf, m_font, 0, &w, &h);
            if (dots + w > limit)
                break;
        } while (i < len);
    }
    i--;
    if (ellipsis)
    {
        m_buf[i++] = '.';
        m_buf[i++] = '.';
        m_buf[i++] = '.';
    }
    m_buf[i] = 0;
}

// FUNCTION: PMR 0x0046BC90 // PSP: InterfaceObject::Reset()
void InterfaceObject::Reset()
{
    m_2C4 = true;
    m_2F4 = true;
    m_3B8 = true;
    m_324 = true;
    m_354 = true;
    m_3C5 = true;
    m_24 = true;
    m_54 = true;
}

// FUNCTION: PMR 0x0046BCC0 // PSP: InterfaceObject::CalculateManagerLinkPositions(InterfaceData*)
void InterfaceObject::CalculateManagerLinkPositions(InterfaceData* ctx)
{
    if (m_gridDone)
        return;
    Grid46E4E0* g = m_grid;
    u8 slot = 0;
    memset(g->m_x, 0, 0x80);
    memset(g->m_y, 0, 0x80);
    g->m_w = 0;
    g->m_h = 0;
    m_cell = 0;
    m_col = 0;
    m_children = 0;
    for (u8 k = 0; k < ctx->m_count; k++)
    {
        InterfaceObject* e = &ctx->m_parts[k];
        if (!e->m_hidden && e->m_parent == this)
            m_children++;
    }
    float hw = m_w * 0.5f;
    float hh = m_h * 0.5f;
    float x0 = hw - hw * m_def->m_alignX;
    float y0 = hh - hh * m_def->m_alignY;
    float p[2];
    switch (g->m_mode)
    {
    case 0:
    {
        float x, y;
        u8 n = (u8)ceil((float)m_children / g->m_perRow);
        if (n)
        {
            float ch = m_h / 1;
            float cw = m_w / n;
            float chh = ch * 0.5f;
            float chw = cw * 0.5f;
            for (u8 i = 0; i < n; i++)
            {
                x = (float)i * cw - x0 + chw;
                x += chw * m_def->m_alignX;
                for (u8 j = 0; j < 1; j++)
                {
                    y = (float)j * ch - y0 + chh;
                    y += chh * m_def->m_alignY;
                    g->m_x[slot] = x;
                    g->m_y[slot] = y;
                    slot++;
                }
            }
        }
        break;
    }
    case 1:
    {
        float y;
        u8 n = (u8)ceil((float)m_children / g->m_perRow);
        if (n)
        {
            float ch = m_h / n;
            float cw = m_w / 1;
            float chh = ch * 0.5f;
            float chw = cw * 0.5f;
            for (u8 i = 0; i < 1; i++)
            {
                p[0] = (float)i * cw - x0 + chw;
                p[0] += chw * m_def->m_alignX;
                for (u8 j = 0; j < n; j++)
                {
                    y = (float)j * ch - y0 + chh;
                    y += chh * m_def->m_alignY;
                    g->m_x[slot] = p[0];
                    g->m_y[slot] = y;
                    slot++;
                }
            }
        }
        break;
    }
    case 2:
    {
        UiGridDef* d = g->m_def;
        u8 cols = d->m_cols;
        u8 rows = d->m_rows;
        if (d->m_colsVar)
            cols = (u8)ctx->m_vars[cols];
        if (d->m_rowsVar)
            rows = (u8)ctx->m_vars[rows];
        if (cols < 1)
            cols = 1;
        if (rows < 1)
            rows = 1;
        float ch = m_h / rows;
        float cw = m_w / cols;
        g->m_w = cw;
        g->m_h = ch;
        float chh = ch * 0.5f;
        float chw = cw * 0.5f;
        if (d->m_byRow)
        {
            for (u8 j = 0; j < rows; j++)
            {
                p[1] = (float)j * ch - y0 + chh;
                p[1] += chh * d->m_alignY;
                for (u8 i = 0; i < cols; i++)
                {
                    float x = (float)i * cw - x0 + chw;
                    x += chw * d->m_alignX;
                    g->m_x[slot] = x;
                    g->m_y[slot] = p[1];
                    slot++;
                }
            }
        }
        else
        {
            for (u8 i = 0; i < cols; i++)
            {
                p[0] = (float)i * cw - x0 + chw;
                p[0] += chw * d->m_alignX;
                for (u8 j = 0; j < rows; j++)
                {
                    float y = (float)j * ch - y0 + chh;
                    y += chh * d->m_alignY;
                    g->m_x[slot] = p[0];
                    g->m_y[slot] = y;
                    slot++;
                }
            }
        }
        break;
    }
    }
    if (m_angle != 0.0f)
    {
        float s, c;
        SinCos(m_angle, &s, &c);
        for (u8 i = 0; i < m_children; i++)
        {
            if (i >= 0x20)
                break;
            float x = g->m_x[i];
            float y = g->m_y[i];
            g->m_x[i] = x * c - y * s + m_px;
            g->m_y[i] = x * s + y * c + m_py;
        }
    }
    else
    {
        for (u8 i = 0; i < m_children; i++)
        {
            if (i >= 0x20)
                break;
            g->m_x[i] = m_px + g->m_x[i];
            g->m_y[i] = m_py + g->m_y[i];
        }
    }
    m_gridDone = 1;
}

// FUNCTION: PMR 0x0046C230 // PSP: InterfaceObject::GetSlicePos_(const float, Gfx::Vertex*)
void InterfaceObject::GetSlicePos_(const float angle, Gfx::Vertex* p)
{
    float s, c;
    SinCos(angle, &s, &c);
    float ac = (float)fabs(c);
    float as = (float)fabs(s);
    float scale;
    if (ac > as)
        scale = 1.0f / ac;
    else
        scale = 1.0f / as;
    float y = s * scale;
    float x = c * scale;
    p->m_0 = x;
    p->m_4 = y;
    p->m_8 = 0;
    x *= 0.5f;
    x += 0.5f;
    p->m_10 = x;
    y *= 0.5f;
    y += 0.5f;
    p->m_14 = y;
}

// FUNCTION: PMR 0x0046C2C0 // PSP: InterfaceObject::Corner::Init(bool, bool)
void InterfaceObject::Corner::Init(bool neg, bool odd)
{
    m_v = neg ? -1.0f : 1.0f;
    m_count = odd ? 3 : 1;
}

// FUNCTION: PMR 0x0046C300 // PSP: InterfaceObject::Corner::Next_()
void InterfaceObject::Corner::Next_()
{
    if (--m_count == 0)
    {
        m_count = 4;
        m_v = -m_v;
    }
}

// FUNCTION: PMR 0x0046C320 // PSP: InterfaceObject::Corner::Get(Gfx::Vertex*)
void InterfaceObject::Corner::Get(Gfx::Vertex* out)
{
    out->m_4 = m_v;
    float t = m_v;
    t *= 0.5f;
    t += 0.5f;
    out->m_14 = t;
    Next_();
    out->m_0 = m_v;
    t = m_v;
    t *= 0.5f;
    t += 0.5f;
    out->m_10 = t;
    Next_();
}

// FUNCTION: PMR 0x0046C380 // PSP: InterfaceObject::DrawWindow(InterfaceData*)
void InterfaceObject::DrawWindow(InterfaceData* data)
{
    if (m_type == 0xF && m_frame != 0xFFFF) {
        BorderSet* bs = m_def->m_border;
        if (bs->m_kind == 0) {
            Border* b = bs->m_border;
            UV hi;
            UV lo;
            SetUV(lo, b->m_edge, b->m_edge);
            SetUV(hi, 1.0f - b->m_edge, 1.0f - b->m_edge);
            float cs = (float)b->m_size;
            float hx = m_width * 0.5f + cs;
            float fx = hx * m_def->m_pivotX;
            fx += hx;
            fx = -fx;
            float hy = m_height * 0.5f + cs;
            float fy = hy * m_def->m_pivotY;
            fy += hy;
            fy = -fy;
            QuadVertex* q = 0;
            if (b->m_mode != 2)
                q = (QuadVertex*)Singleton<Gfx::GFX_Base>::pSingleton->CreateQuadFlat(9, m_frame, m_color, (Gfx::BlendMode)m_blend, m_308 < 0.0f ? 0 : m_tex, false);
            for (u32 i = 0; i < 9; i++) {
                QuadVertex* v = q;
                q += 4;
                switch (i) {
                case 0:
                    switch (b->m_mode) {
                    case 2:
                        q = (QuadVertex*)Singleton<Gfx::GFX_Base>::pSingleton->CreateQuadFlat(1, bs->m_count > 0 ? bs->m_ids[0] : m_frame, m_color, (Gfx::BlendMode)m_blend, m_308 < 0.0f ? 0 : m_tex, false);
                        v = q;
                        SetUV(lo, b->m_edge, b->m_edge);
                        SetUV(hi, (((1.0f - b->m_edge))), 1.0f - b->m_edge);
                        break;
                    case 0:
                        SetUV(lo, b->m_edge, b->m_edge);
                        SetUV(hi, 1.0f - b->m_edge, 1.0f - b->m_edge);
                        break;
                    case 1:
                        SetUV(lo, b->m_edge, 0.5f);
                        SetUV(hi, 0.5f, 1.0f - b->m_edge);
                        break;
                    }
                    v[0].x = fx;
                    v[0].y = fy;
                    v[1].x = (float)b->m_size + fx;
                    v[1].y = fy;
                    v[2].x = (float)b->m_size + fx;
                    v[2].y = (float)b->m_size + fy;
                    v[3].x = fx;
                    v[3].y = (float)b->m_size + fy;
                    break;
                case 1:
                    switch (b->m_mode) {
                    case 2:
                        q = (QuadVertex*)Singleton<Gfx::GFX_Base>::pSingleton->CreateQuadFlat(1, bs->m_count > 1 ? bs->m_ids[1] : m_frame, m_color, (Gfx::BlendMode)m_blend, m_308 < 0.0f ? 0 : m_tex, false);
                        v = q;
                        SetUV(lo, m_u0 + b->m_edge, b->m_edge);
                        SetUV(hi, m_u1 - b->m_edge, 1.0f - b->m_edge);
                        break;
                    case 1:
                        SetUV(lo, 0.5f, 0.5f);
                        SetUV(hi, 0.5f, 1.0f - b->m_edge);
                        break;
                    case 0:
                        SetUV(lo, 1.0f - b->m_edge, b->m_edge);
                        SetUV(hi, 1.0f - b->m_edge, 1.0f - b->m_edge);
                        break;
                    }
                    v[0].x = (float)b->m_size + fx;
                    v[0].y = fy;
                    v[1].x = ((v[0].x + m_width));
                    v[1].y = fy;
                    v[2].x = v[0].x + m_width;
                    v[2].y = (float)b->m_size + fy;
                    v[3].x = v[0].x;
                    v[3].y = (float)b->m_size + fy;
                    break;
                case 2:
                    switch (b->m_mode) {
                    case 2:
                        q = (QuadVertex*)Singleton<Gfx::GFX_Base>::pSingleton->CreateQuadFlat(1, bs->m_count > 2 ? bs->m_ids[2] : m_frame, m_color, (Gfx::BlendMode)m_blend, m_308 < 0.0f ? 0 : m_tex, false);
                        v = q;
                        SetUV(lo, b->m_edge, b->m_edge);
                        SetUV(hi, 1.0f - b->m_edge, 1.0f - b->m_edge);
                        break;
                    case 1:
                        SetUV(lo, 0.5f, 0.5f);
                        SetUV(hi, 1.0f - b->m_edge, 1.0f - b->m_edge);
                        break;
                    case 0:
                        SetUV(lo, 1.0f - b->m_edge, b->m_edge);
                        SetUV(hi, b->m_edge, 1.0f - b->m_edge);
                        break;
                    }
                    v[0].x = (float)b->m_size + m_width + fx;
                    v[0].y = fy;
                    v[1].x = (float)b->m_size + v[0].x;
                    v[1].y = fy;
                    v[2].x = (float)b->m_size + v[0].x;
                    v[2].y = (float)b->m_size + fy;
                    v[3].x = v[0].x;
                    v[3].y = (float)b->m_size + fy;
                    break;
                case 3:
                    switch (b->m_mode) {
                    case 2:
                        q = (QuadVertex*)Singleton<Gfx::GFX_Base>::pSingleton->CreateQuadFlat(1, bs->m_count > 3 ? bs->m_ids[3] : m_frame, m_color, (Gfx::BlendMode)m_blend, m_308 < 0.0f ? 0 : m_tex, false);
                        v = q;
                        SetUV(lo, b->m_edge, m_v0 + b->m_edge);
                        SetUV(hi, 1.0f - b->m_edge, m_v1 - b->m_edge);
                        break;
                    case 1:
                        SetUV(lo, b->m_edge, 0.5f);
                        SetUV(hi, 0.5f, 0.5f);
                        break;
                    case 0:
                        SetUV(lo, b->m_edge, b->m_edge);
                        SetUV(hi, 1.0f - b->m_edge, b->m_edge);
                        break;
                    }
                    v[0].x = fx;
                    v[0].y = (float)b->m_size + fy;
                    v[1].x = (float)b->m_size + fx;
                    v[1].y = v[0].y;
                    v[2].x = (float)b->m_size + fx;
                    v[2].y = m_height + v[0].y;
                    v[3].x = fx;
                    v[3].y = m_height + v[0].y;
                    break;
                case 4:
                    switch (b->m_mode) {
                    case 2:
                        q = (QuadVertex*)Singleton<Gfx::GFX_Base>::pSingleton->CreateQuadFlat(1, bs->m_count > 4 ? bs->m_ids[4] : m_frame, m_color, (Gfx::BlendMode)m_blend, m_308 < 0.0f ? 0 : m_tex, false);
                        v = q;
                        SetUV(lo, m_u0 + b->m_edge, m_v0 + b->m_edge);
                        SetUV(hi, m_u1 - b->m_edge, m_v1 - b->m_edge);
                        break;
                    case 1:
                        SetUV(lo, 0.5f, 0.5f);
                        SetUV(hi, 0.5f, 0.5f);
                        break;
                    case 0:
                        SetUV(lo, 1.0f - b->m_edge, b->m_edge);
                        SetUV(hi, 1.0f - b->m_edge, b->m_edge);
                        break;
                    }
                    v[0].x = (float)b->m_size + fx;
                    v[0].y = (float)b->m_size + fy;
                    v[1].x = v[0].x + m_width;
                    v[1].y = v[0].y;
                    v[2].x = v[0].x + m_width;
                    v[2].y = m_height + v[0].y;
                    v[3].x = v[0].x;
                    v[3].y = m_height + v[0].y;
                    break;
                case 5:
                    switch (b->m_mode) {
                    case 2:
                        q = (QuadVertex*)Singleton<Gfx::GFX_Base>::pSingleton->CreateQuadFlat(1, bs->m_count > 5 ? bs->m_ids[5] : m_frame, m_color, (Gfx::BlendMode)m_blend, m_308 < 0.0f ? 0 : m_tex, false);
                        v = q;
                        SetUV(lo, b->m_edge, m_v0 + b->m_edge);
                        SetUV(hi, 1.0f - b->m_edge, m_v1 - b->m_edge);
                        break;
                    case 1:
                        SetUV(lo, 0.5f, 0.5f);
                        SetUV(hi, 1.0f - b->m_edge, 0.5f);
                        break;
                    case 0:
                        SetUV(lo, 1.0f - b->m_edge, b->m_edge);
                        SetUV(hi, b->m_edge, b->m_edge);
                        break;
                    }
                    v[0].x = (float)b->m_size + m_width + fx;
                    v[0].y = (float)b->m_size + fy;
                    v[1].x = (float)b->m_size + v[0].x;
                    v[1].y = v[0].y;
                    v[2].x = (float)b->m_size + v[0].x;
                    v[2].y = m_height + v[0].y;
                    v[3].x = v[0].x;
                    v[3].y = m_height + v[0].y;
                    break;
                case 6:
                    switch (b->m_mode) {
                    case 2:
                        q = (QuadVertex*)Singleton<Gfx::GFX_Base>::pSingleton->CreateQuadFlat(1, bs->m_count > 6 ? bs->m_ids[6] : m_frame, m_color, (Gfx::BlendMode)m_blend, m_308 < 0.0f ? 0 : m_tex, false);
                        v = q;
                        SetUV(lo, b->m_edge, b->m_edge);
                        SetUV(hi, 1.0f - b->m_edge, 1.0f - b->m_edge);
                        break;
                    case 1:
                        SetUV(lo, b->m_edge, b->m_edge);
                        SetUV(hi, 0.5f, 0.5f);
                        break;
                    case 0:
                        SetUV(lo, b->m_edge, 1.0f - b->m_edge);
                        SetUV(hi, 1.0f - b->m_edge, b->m_edge);
                        break;
                    }
                    v[0].x = fx;
                    v[0].y = fy + ((float)b->m_size + m_height);
                    v[1].x = (float)b->m_size + fx;
                    v[1].y = v[0].y;
                    v[2].x = (float)b->m_size + fx;
                    v[2].y = ((((float)b->m_size + v[0].y)));
                    v[3].x = fx;
                    v[3].y = (float)b->m_size + v[0].y;
                    break;
                case 7:
                    switch (b->m_mode) {
                    case 2:
                        q = (QuadVertex*)Singleton<Gfx::GFX_Base>::pSingleton->CreateQuadFlat(1, bs->m_count > 7 ? bs->m_ids[7] : m_frame, m_color, (Gfx::BlendMode)m_blend, m_308 < 0.0f ? 0 : m_tex, false);
                        v = q;
                        SetUV(lo, (m_u0 + b->m_edge), b->m_edge);
                        SetUV(hi, m_u1 - b->m_edge, 1.0f - b->m_edge);
                        break;
                    case 1:
                        SetUV(lo, 0.5f, b->m_edge);
                        SetUV(hi, 0.5f, 0.5f);
                        break;
                    case 0:
                        SetUV(lo, 1.0f - b->m_edge, 1.0f - b->m_edge);
                        SetUV(hi, 1.0f - b->m_edge, b->m_edge);
                        break;
                    }
                    v[0].x = (float)b->m_size + fx;
                    v[0].y = fy + ((float)b->m_size + m_height);
                    v[1].x = v[0].x + m_width;
                    v[1].y = v[0].y;
                    v[2].x = v[0].x + m_width;
                    v[2].y = (float)b->m_size + v[0].y;
                    v[3].x = v[0].x;
                    v[3].y = (float)b->m_size + v[0].y;
                    break;
                case 8:
                    switch (b->m_mode) {
                    case 2:
                        q = (QuadVertex*)Singleton<Gfx::GFX_Base>::pSingleton->CreateQuadFlat(1, bs->m_count > 8 ? bs->m_ids[8] : m_frame, m_color, (Gfx::BlendMode)m_blend, m_308 < 0.0f ? 0 : m_tex, false);
                        v = q;
                        SetUV(lo, b->m_edge, b->m_edge);
                        SetUV(hi, 1.0f - b->m_edge, 1.0f - b->m_edge);
                        break;
                    case 1:
                        SetUV(lo, 0.5f, b->m_edge);
                        SetUV(hi, 1.0f - b->m_edge, 0.5f);
                        break;
                    case 0:
                        SetUV(lo, 1.0f - b->m_edge, 1.0f - b->m_edge);
                        SetUV(hi, b->m_edge, b->m_edge);
                        break;
                    }
                    v[0].x = (float)b->m_size + m_width + fx;
                    v[0].y = fy + ((float)b->m_size + m_height);
                    v[1].x = (float)b->m_size + v[0].x;
                    v[1].y = v[0].y;
                    v[2].x = (float)b->m_size + v[0].x;
                    v[2].y = ((float)b->m_size + v[0].y);
                    v[3].x = v[0].x;
                    v[3].y = (float)b->m_size + v[0].y;
                    break;
                }
                v[0].u = lo.u;
                v[0].v = 1.0f - hi.v;
                v[1].u = hi.u;
                v[1].v = 1.0f - hi.v;
                v[2].u = hi.u;
                v[2].v = 1.0f - lo.v;
                v[3].u = lo.u;
                v[3].v = ((1.0f - lo.v));
                if (m_angle != 0.0f) {
                    float s, c;
                    SinCos(m_angle, &s, &c);
                    for (int j = 0; j < 4; j++) {
                        float x = v[j].x;
                        float y = v[j].y;
                        v[j].x = x * c - y * s + m_x;
                        v[j].y = y * c + x * s + m_y;
                    }
                } else {
                    for (int j = 0; j < 4; j++) {
                        v[j].x += m_x;
                        v[j].y = (v[j].y + m_y);
                    }
                }
            }
        }
    }
}

// FUNCTION: PMR 0x0046D270 // PSP: InterfaceObject::RenderCenterPoints()
void InterfaceObject::RenderCenterPoints()
{
    Rgba46D270 c;
    c.r = 0xFF;
    c.g = 0xFF;
    c.b = 0xFF;
    c.a = 0xFF;
    CVec4A46D270 p[2];
    p[0] = m_marker;
    p[1] = p[0];
    Line46D270* l = (Line46D270*)Singleton<Gfx::GFX_Base>::pSingleton->CreateLine(2, Gfx::BLEND_5, m_font, false);
    l[0].c0 = c;
    l[0].c1 = c;
    l[1].c0 = c;
    l[1].c1 = c;
    p[0].xy.x -= 10.0f;
    p[1].xy.x += 10.0f;
    l[0].a = p[0].xy;
    l[0].b = p[1].xy;
    p[0].xy.x += 10.0f;
    p[1].xy.x -= 10.0f;
    p[0].xy.y -= 10.0f;
    p[1].xy.y += 10.0f;
    l[1].a = p[0].xy;
    l[1].b = p[1].xy;
}

// FUNCTION: PMR 0x0046D370 // PSP: InterfaceObject::DrawHelperBox()
void InterfaceObject::DrawHelperBox()
{
    char buf[12];
    Axes46D370* a = m_axes;
    Vec46D370 org(0.0f, 0.0f, 0.0f, 1.0f);
    Vec46D370 p0(0.0f, 0.0f, 0.0f, 1.0f);
    Vec46D370 p1(0.0f, 0.0f, 0.0f, 1.0f);
    float hx = (float)a->m_maxX * 0.5f;
    float hy = (float)a->m_maxY * 0.5f;
    org.x = (m_x - hx) - hx * m_def->m_alignX;
    org.y = (m_y - hy) - hy * m_def->m_alignY;
    if (a->m_divX == 0)
        a->m_divX = 1;
    u32 step = a->m_maxX / a->m_divX;
    Gfx::Text t(false);
    t.m_color = m_lineColor.v;
    t.m_14 = m_font;
    Vec2f46D370 ext;
    u32 v = 0;
    do
    {
        Line46D370* l = (Line46D370*)Singleton<Gfx::GFX_Base>::pSingleton->CreateLine(1, Gfx::BLEND_5, m_font, false);
        l->c0 = m_lineColor;
        l->c1 = m_lineColor;
        p0.x = (float)v + org.x;
        p0.y = org.y;
        p1.x = p0.x;
        p1.y = (float)a->m_maxY + org.y;
        l->a = p0.xy;
        l->b = p1.xy;
        sprintf(buf, "%d", (int)p0.x);
        t.GetPrintSize(&ext, buf, 0);
        t.SetPos(p0.x, (p0.y - ext.y) - 5.0f);
        t.Print(buf, strlen(buf));
        v += step;
    } while (v <= a->m_maxX);
    if (a->m_divY == 0)
        a->m_divY = 1;
    step = a->m_maxY / a->m_divY;
    v = 0;
    do
    {
        Line46D370* l = (Line46D370*)Singleton<Gfx::GFX_Base>::pSingleton->CreateLine(1, Gfx::BLEND_5, m_font, false);
        l->c0 = m_lineColor;
        l->c1 = m_lineColor;
        p0.x = org.x;
        p0.y = (float)v + org.y;
        p1.x = (float)a->m_maxX + org.x;
        p1.y = p0.y;
        l->a = p0.xy;
        l->b = p1.xy;
        sprintf(buf, "%d", (int)p0.y);
        t.GetPrintSize(&ext, buf, 0);
        t.SetPos((p0.x - ext.x) - 5.0f, p0.y);
        t.Print(buf, strlen(buf));
        v += step;
    } while (v <= a->m_maxY);
}

// FUNCTION: PMR 0x0046D6F0 // PSP: InterfaceObject::DrawTrajectory()
void InterfaceObject::DrawTrajectory()
{
    char buf[16];
    if (m_parent == 0) {
        Path46D6F0* p = GetPath();
        if (p && p->m_count > 1) {
            Gfx::Text t(false);
            t.m_rgba.r = 0xFF;
            t.m_rgba.g = 0xFF;
            t.m_rgba.b = 0xFF;
            t.m_rgba.a = 0xFF;
            t.m_14 = m_font;
            int total;
            u32 i = p->m_splits[0].Time();
            total = i;
            for (i = 0; i < p->m_count - 1; i++) {
                Line46D6F0* l = (Line46D6F0*)Singleton<Gfx::GFX_Base>::pSingleton->CreateLine(1, Gfx::BLEND_5, m_font, false);
                sprintf(buf, "%d", total);
                t.SetPos(p->m_splits[i].pos.x, p->m_splits[i].pos.y);
                t.Print(buf, strlen(buf));
                total += (int)p->m_splits[i + 1].m_time;
                l->a = p->m_splits[i].pos;
                l->b = p->m_splits[i + 1].pos;
                switch (p->m_splits[i + 1].m_style) {
                case 0: l->c0 = Color::white; l->c1 = Color::white; break;
                case 1: l->c0 = Color::white; l->c1 = Color::blue; break;
                case 2: l->c0 = Color::blue; l->c1 = Color::white; break;
                case 3: l->c0 = Color::green; l->c1 = Color::green; break;
                }
            }
            sprintf(buf, "%d", total);
            t.SetPos(p->m_splits[i].pos.x, p->m_splits[i].pos.y);
            t.Print(buf, strlen(buf));
        }
    }
}

// FUNCTION: PMR 0x0046D950 // PSP: InterfaceObject::DrawHelperVariables(InterfaceData*)
void InterfaceObject::DrawHelperVariables(InterfaceData* data)
{
    if (0)
        WrapRange_s32(0, 0, 0);
}

// FUNCTION: PMR 0x0046D960 // PSP: InterfaceObject::RenderText(char*, Script_Ele_Text*, unsigned char, Vector2, char, unsigned char, float)
void InterfaceObject::RenderText(const char* text, Script_Ele_Text* box, u8 font, Pos2_3D30 pos, bool shadow, u8 c, float scale)
{
    Gfx::Text t(false);
    if (shadow)
    {
        t.m_rgba.r = 0;
        t.m_rgba.g = 0;
        t.m_rgba.b = 0;
        t.m_rgba.a = 0x80;
    }
    else
        t.m_color = m_colour;
    t.m_font = font;
    t.m_C = c;
    t.m_14 = m_font;
    t.m_48 = m_330;
    t.m_4C = m_334;
    t.m_size = (int)m_0;
    t.m_24 = (int)box->m_18;
    if (box->m_boxed)
    {
        t.m_boxW = box->m_w;
        t.m_boxH = box->m_h;
        switch (box->m_alignX)
        {
        case 0: t.m_alignX = 0; break;
        case 1: t.m_alignX = 1; break;
        case 2: t.m_alignX = 2; break;
        }
        switch (box->m_alignY)
        {
        case 0: t.m_alignY = 0; break;
        case 1: t.m_alignY = 1; break;
        case 2: t.m_alignY = 2; break;
        }
    }
    Vec2_46D960 size;
    Singleton<Gfx::GFX_Base>::pSingleton->GetPrintRect(text, font, (float)t.m_size, &size.x, &size.y);
    t.m_angle = m_338 * 0.017453292f;
    if (box->m_boxed && m_70)
    {
        size.x = box->m_w;
        size.y = box->m_h;
        size.Scale(0.5f);
        t.SetPos((m_x - size.x) - size.x * m_def->m_alignX + pos.x, (m_y - size.y) - size.y * m_def->m_alignY + pos.y);
        if (box->m_scaled)
        {
            t.m_scaleX = scale * m_scaleX;
            t.m_scaleY = scale * m_scaleY;
        }
        t.Print(text, m_len);
        return;
    }
    if (box->m_scaled)
    {
        float sx = scale * m_scaleX;
        size.x = (0.5f * sx) * size.x;
        float sy = scale * m_scaleY;
        size.y = (0.5f * sy) * size.y;
        t.SetPos((m_x - size.x) - size.x * m_def->m_alignX + pos.x, (m_y - size.y) - size.y * m_def->m_alignY + pos.y);
        t.m_scaleX = sx;
        t.m_scaleY = sy;
        t.Print(text);
    }
    else
    {
        size.Scale(0.5f);
        t.SetPos((m_x - size.x) - size.x * m_def->m_alignX + pos.x, (m_y - size.y) - size.y * m_def->m_alignY + pos.y);
        t.Print(text);
    }
}

// FUNCTION: PMR 0x0046DC90 // PSP: InterfaceObject::GetCurrentFont(Script_Ele_Text*)
TextKind* InterfaceObject::GetCurrentFont(Script_Ele_Text* node)
{
    TextKind* r = 0;
    if (node->m_2)
    {
        if (!node->m_link->m_0)
        {
#if defined(_MSC_VER)
            node = node->m_link->m_4;
            if (m_204 == 2)
                r = node->m_20;
            else
                r = node->m_font;
#else
            Script_Ele_Text_Style* style = node->m_link->m_4;
            if (m_204 == 2)
                r = style->m_20;
            else
                r = style->m_font;
#endif
        }
    }
    else
        r = node->m_font;
    return r;
}

// FUNCTION: PMR 0x0046DCC0 // STANDIN: emitted through a dead if (0) reference in InterfaceObject::DrawHelperVariables; name unknown
static int WrapRange_s32(int v, int lo, int hi)
{
    int range = hi - lo;
    while (v < lo)
        v += range;
    while (v >= hi)
        v -= range;
    return v;
}

// FUNCTION: PMR 0x0046DCE0 // PSP: InterfaceObject::SetState(InterfaceData*, InterfaceObjectState, unsigned int)
void InterfaceObject::SetState(InterfaceData* s, int mode, u32 limit)
{
    m_mode = mode;
    m_on = 0;
    m_def->m_first0 = -1;
    m_def->m_first1 = -1;
    m_def->m_first2 = -1;
    m_def->m_first3 = -1;
    m_def->m_first4 = -1;
    m_def->m_first5 = -1;
    u32 n0 = 0, n1 = 0, n2 = 0, n3 = 0, n4 = 0, n5 = 0;
    for (u32 i = 0; i < m_def->m_stepCount; i++) {
        Script_Elements* d = m_def;
        switch (d->m_steps[i].m_kind) {
        case 0:
            if (n0 <= limit)
                d->m_first0 = i;
            n0++;
            break;
        case 1:
            if (n1 <= limit)
                d->m_first1 = i;
            n1++;
            break;
        case 2:
            if (n2 <= limit)
                d->m_first2 = i;
            n2++;
            break;
        case 3:
            if (n3 <= limit)
                d->m_first3 = i;
            n3++;
            break;
        case 4:
            if (n4 <= limit)
                d->m_first4 = i;
            n4++;
            break;
        case 5:
            if (n5 <= limit)
                d->m_first5 = i;
            n5++;
            break;
        }
    }
    if (m_thing) {
        Thing_SoundSequence_Stop(Singleton<ThingManager_Process>::pSingleton, m_thing);
        m_thing = 0;
    }
    if (m_view)
        m_view->Release();
    m_view = 0;
    switch (mode) {
    case 100:
        m_changed = 0;
        m_target = 0;
        m_action = 0;
        m_211 = 0;
        m_on = 1;
        m_20b = 1;
        return;
    case 4: {
        Script_Elements* d = m_def;
        if (d->m_first4 == -1) {
            m_changed = 0;
            m_action = 0;
            m_on = 1;
            return;
        }
        m_action = d->m_steps[d->m_first4].m_action;
        m_target = 0;
        m_20b = 1;
        m_211 = 1;
        m_220 = d->m_steps[d->m_first4].m_action->m_30;
        Singleton<InterfaceManager_Process>::pSingleton->ExecuteActions(s, m_action->m_34);
        break;
    }
    case 5: {
        Script_Elements* d = m_def;
        if (d->m_first5 == -1) {
            m_changed = 0;
            m_action = 0;
            m_on = 1;
            return;
        }
        m_action = d->m_steps[d->m_first5].m_action;
        m_target = 0;
        m_20b = 1;
        m_211 = 1;
        m_220 = d->m_steps[d->m_first5].m_action->m_30;
        Singleton<InterfaceManager_Process>::pSingleton->ExecuteActions(s, m_action->m_34);
        break;
    }
    case 0: {
        Script_Elements* d = m_def;
        if (d->m_first0 == -1) {
            m_changed = 0;
            m_action = 0;
            m_on = 1;
            return;
        }
        m_action = d->m_steps[d->m_first0].m_action;
        m_target = 0;
        m_20b = 1;
        m_211 = 2;
        m_220 = d->m_steps[d->m_first0].m_action->m_30;
        Singleton<InterfaceManager_Process>::pSingleton->ExecuteActions(s, m_action->m_34);
        break;
    }
    case 1: {
        Script_Elements* d = m_def;
        if (d->m_first1 == -1) {
            SetState(s, 0, 0);
            m_mode = 1;
            return;
        }
        m_action = d->m_steps[d->m_first1].m_action;
        m_target = 0;
        m_20b = 1;
        m_211 = 2;
        m_20a = (u8)d->m_first1;
        m_220 = d->m_steps[d->m_first1].m_action->m_30;
        Singleton<InterfaceManager_Process>::pSingleton->ExecuteActions(s, m_action->m_34);
        break;
    }
    case 2: {
        Script_Elements* d = m_def;
        if (d->m_first2 == -1) {
            SetState(s, 1, 0);
            d = m_def;
            if (d->m_targets) {
                m_20b = 0;
                for (u32 i = 0; i < m_def->m_targets->m_count; i++) {
                    m_target = d->m_targets->m_items[i].m_8;
                    if (m_target > 0)
                        break;
                }
            } else {
                m_target = 0;
                m_20b = 1;
            }
            m_changed = 0;
            m_211 = 2;
            return;
        }
        m_action = d->m_steps[d->m_first2].m_action;
        if (d->m_targets) {
            m_20b = 0;
            for (u32 i = 0; i < m_def->m_targets->m_count; i++) {
                m_target = d->m_targets->m_items[i].m_8;
                if (m_target > 0)
                    break;
            }
        } else {
            m_target = 0;
            m_20b = 1;
        }
        m_220 = d->m_steps[d->m_first2].m_action->m_30;
        Singleton<InterfaceManager_Process>::pSingleton->ExecuteActions(s, m_action->m_34);
        break;
    }
    case 3: {
        int first = m_def->m_first3;
        if (first == -1) {
            SetState(s, 2, 0);
            m_changed = 0;
            return;
        }
        m_action = m_def->m_steps[first].m_action;
        s->m_state = 3;
        s->m_14 = m_def->m_steps[m_def->m_first3].m_8;
        Script_Elements* d = m_def;
        m_211 = 2;
        if (d->m_targets) {
            m_20b = 0;
            m_target = d->m_targets->m_items[0].m_8;
        } else {
            m_target = 0;
            m_20b = 1;
        }
        if (s->m_14 == 0)
            m_on = 1;
        m_220 = d->m_steps[d->m_first3].m_action->m_30;
        Singleton<InterfaceManager_Process>::pSingleton->ExecuteActions(s, m_action->m_34);
        break;
    }
    default:
        break;
    }
    m_2C4 = 1;
    m_2F4 = 1;
    m_3B8 = 1;
    m_324 = 1;
    m_354 = 1;
    m_3C5 = 1;
    m_24 = 1;
    m_54 = 1;
    m_changed = 1;
    Singleton<InterfaceManager_Process>::pSingleton->CheckConditions(s, this);
#if defined(_MSC_VER)
    Move(s, 0u, 0u);
#else
    Move(s, (ScriptEvent*)0, 0.0f);
#endif
}

// FUNCTION: PMR 0x0046E2B0
void InterfaceObject::CopyText(const char* text)
{
    Script_Ele_Text* skin = m_text;
    TextKind* font = 0;
    if (!skin->m_2)
        font = skin->m_font;
    else {
        Script_Ele_Text_Link* ref = skin->m_link;
        if (ref->m_0 == 0) {
            Script_Ele_Text_Style* style = ref->m_4;
            if (m_mode == 2)
                font = style->m_20;
            else
                font = style->m_font;
        }
    }
    m_20C = true;
    m_324 = true;
    m_2C4 = true;
    m_24 = true;
    m_54 = true;
    m_label.m_shown = 0;
    m_label.m_speed = font->m_10;
    m_label.m_len = 0;
    m_buf[0] = 0;
    m_label.m_src = 0;
    m_label.m_text = 0;
    m_label.m_wrap = false;
    if (text) {
        if (strlen(text) > 0x80)
            strncpy(m_buf, text, 0x80);
        else
            strcpy(m_buf, text);
        u16 len = strlen(text);
        m_label.m_len = len;
        if (m_label.m_speed == 0)
            m_label.m_shown = len;
        if (skin->m_wrap)
            m_label.m_wrap = true;
    }
}

// FUNCTION: PMR 0x0046E3A0 // PSP: InterfaceObject::SetText(Script_Local_String*)
void InterfaceObject::SetText(const char** src)
{
    if (src) {
        Script_Ele_Text* skin = m_text;
        TextKind* font = 0;
        if (!skin->m_2)
            font = skin->m_font;
        else {
            Script_Ele_Text_Link* ref = skin->m_link;
            if (ref->m_0 == 0) {
                Script_Ele_Text_Style* style = ref->m_4;
                if (m_mode == 2)
                    font = style->m_20;
                else
                    font = style->m_font;
            }
        }
        m_20C = true;
        m_2C4 = true;
        m_2F4 = true;
        m_324 = true;
        m_24 = true;
        m_54 = true;
        m_label.m_shown = 0;
        m_label.m_speed = font->m_10;
        m_label.m_len = 0;
        m_buf[0] = 0;
        m_label.m_src = src;
        m_label.m_text = 0;
        m_label.m_wrap = false;
        const char* text = *src;
        if (text) {
            m_label.m_text = text;
            u16 len = strlen(text);
            m_label.m_len = len;
            if (m_label.m_speed == 0)
                m_label.m_shown = len;
            if (skin->m_wrap)
                m_label.m_wrap = true;
        }
    }
}

// FUNCTION: PMR 0x0046E460 // PSP: InterfaceObject::ClearText()
void InterfaceObject::ClearText()
{
    Script_Ele_Text* node = m_text;
    TextKind* def = 0;
    if (!node->m_2)
        def = node->m_font;
    else if (!node->m_link->m_0)
    {
        Script_Ele_Text_Style* n = node->m_link->m_4;
        if (m_204 == 2)
            def = n->m_20;
        else
            def = n->m_font;
    }
    m_6A = 0;
    m_20C = 1;
    m_2C4 = 1;
    m_2F4 = 1;
    m_324 = 1;
    m_24 = 1;
    m_54 = 1;
    m_6C = def->m_10;
    m_68 = 0;
    m_80 = 0;
    m_60 = 0;
    m_64 = 0;
    m_70 = false;
    if (node->m_wrap)
        m_70 = true;
}

// FUNCTION: PMR 0x0046E4E0 // PSP: InterfaceObject::PostMove(InterfaceData*)
void InterfaceObject::PostMove(InterfaceData* ctx)
{
    if (m_laidOut)
        return;
    if (m_hidden)
        return;
    if (ctx->m_C && m_attach == 3)
    {
        if (!ctx->m_C->m_laidOut)
            ctx->m_C->PostMove(ctx);
        m_pos = ctx->m_C->m_pos;
    }
    else
    {
        InterfaceObject* parent = m_parent;
        if (parent && !parent->m_hidden)
        {
            if (!parent->m_laidOut)
                parent->PostMove(ctx);
            if (m_parent->m_type == 0x10)
            {
                m_parent->CalculateManagerLinkPositions(ctx);
                if (m_parent->m_cell < 0x20)
                {
                    InterfaceObject* p = m_parent;
                    Grid46E4E0* g = p->m_grid;
                    Script_Elements* d = m_def;
                    const u8* a = d->m_align;
                    m_pos.x = g->m_x[p->m_cell];
                    m_pos.y = g->m_y[p->m_cell];
                    if (a && *a)
                    {
                        m_w = g->m_w;
                        m_h = g->m_h;
                        if (d->m_kind == 0xD)
                        {
                            u32* bw = d->m_18->m_width;
                            m_w -= (float)(*bw * 2);
                            m_h -= (float)(*bw * 2);
                        }
                    }
                    p->m_col++;
                    if (m_parent->m_col == g->m_perRow)
                    {
                        m_parent->m_cell++;
                        m_parent->m_col = 0;
                    }
                }
            }
            else
            {
                m_pos = m_parent->m_pos;
                m_rotV = m_parent->m_rotV;
            }
        }
        else if (m_def->m_anchor == 4)
        {
            Vector r;
            Singleton<Gfx::GFX_Base>::pSingleton->GetInterfaceRect(&r);
            switch (m_def->m_align[0])
            {
            case 1:
                m_pos.x += r.x;
                break;
            case 2:
                m_pos.x += r.z;
                break;
            }
            switch (m_def->m_align[1])
            {
            case 1:
                m_pos.y += r.y;
                break;
            case 2:
                m_pos.y += r.w;
                break;
            }
        }
    }
    m_laidOut = 1;
}

// FUNCTION: PMR 0x0046E750 // PSP: InterfaceObject::MoveDialogSystem(InterfaceData*, float)
void InterfaceObject::MoveDialogSystem(InterfaceData* slot, float dt)
{
    if (m_mode == 4)
        return;
    if (m_mode == 5)
        return;
    if (m_state == 7 && !m_on) {
        SeqData* seq = (SeqData*)m_data;
        u32 g = slot->m_vars[seq->m_var];
        if (g >= seq->m_count)
            g = seq->m_count - 1;
        if (seq->m_count == 0)
            return;
        SeqGroup* grp = &seq->m_groups[g];
        if (m_3C5 && grp->m_count > 0) {
            m_step = 0;
            m_nextStep = 1;
            for (u32 i = 0; i < slot->m_count; i++) {
                InterfaceObject* p = &slot->m_parts[i];
                if (p->m_def->m_type == 0x21 && p->m_state == 5)
                    p->ClearText();
            }
        }
        if (m_nextStep) {
            m_nextStep = 0;
            m_stepTime = grp->m_steps[m_step].m_time;
            m_anim = grp->m_steps[m_step].m_anim;
            for (u32 i = 0; i < slot->m_count; i++) {
                InterfaceObject* p = &slot->m_parts[i];
                if (p->m_run8) {
                    Script_Elements* d = p->m_def;
                    switch (d->m_type) {
                    case 0x23:
                        if (p->m_state == 5 && grp->m_steps[m_step].m_4 && d->m_10 == grp->m_steps[m_step].m_5) {
                            d->m_hdr->m_4 = *(__w64 unsigned int*)m_anim;
                            p->SetText((const char**)((KindData*)m_data)->m_4);
                        }
                        break;
                    case 0x22:
                        if (p->m_state == 0 && grp->m_steps[m_step].m_4 && d->m_10 == grp->m_steps[m_step].m_5)
                            p->m_anim = m_anim;
                        break;
                    case 0x21:
                        if (p->m_state == 5) {
                            SeqStep* st = &grp->m_steps[m_step];
                            if (st->m_8 && d->m_10 == st->m_5) {
                                p->m_run8->m_20 = 0;
                                p->m_def->m_fx->m_18 = 1;
                                PartColor v = *m_anim->m_24;
                                *p->m_def->m_fx->m_1c = v;
                                if (m_anim->m_28) {
                                    p->m_run8->m_18 = 0;
                                    p->m_def->m_fx->m_10 = 1;
                                    *p->m_def->m_fx->m_14 = *m_anim->m_28;
                                }
                                ((KindData*)p->m_data)->m_4 = grp->m_steps[m_step].m_8;
                                p->SetText((const char**)((KindData*)p->m_data)->m_4);
                            } else {
                                p->ClearText();
                            }
                        }
                        break;
                    }
                }
            }
            m_soundDone = 0;
            if (m_anim) {
                if (grp->m_steps[m_step].m_loop) {
                    m_anim->m_state = 5;
                    m_anim->m_frame = grp->m_steps[m_step].m_loopFrame;
                } else {
                    m_anim->m_state = 1;
                }
            }
            Singleton<InterfaceManager_Process>::pSingleton->ExecuteActions(slot, grp->m_steps[m_step].m_action);
        } else {
            m_stepTime -= (int)dt;
            if (!m_soundDone && m_anim && m_anim->m_state == 2) {
                m_soundDone = 1;
                SeqStep* st = &grp->m_steps[m_step];
                if (st->m_sound)
                    Thing_SoundSequence_Play(Singleton<ThingManager_Process>::pSingleton, (Script_Sound_Sequence*)st->m_sound, 0, 0, slot->m_player);
                else if (st->m_10)
                    Singleton<InterfaceManager_Process>::pSingleton->PlayNextDigitalSoundPack((C4564F0_Item*)this, (const C4564F0_List*)grp, slot->m_ownerId);
            }
            if (m_anim && m_stepTime <= 0) {
                u8 s = m_anim->m_state;
                if (s == 5 || s == 1 || s == 4) {
                    PartAnim* a = grp->m_steps[m_step].m_anim;
                    if (a)
                        a->m_state = 0;
                    if (grp->m_steps[m_step].m_28) {
                        for (u32 i = 0; i < slot->m_count; i++) {
                            InterfaceObject* p = &slot->m_parts[i];
                            switch (p->m_state) {
                            case 5: {
                                int t = p->m_def->m_type;
                                if (t == 0x21 || t == 0x23)
                                    p->ClearText();
                                break;
                            }
                            case 0:
                                if (p->m_def->m_type == 0x22) {
                                    p->m_anim = 0;
                                    p->m_20e = (u16)((KindData*)p->m_data)->m_4;
                                }
                                break;
                            }
                        }
                    }
                    m_step++;
                    if (m_step < grp->m_count) {
                        m_nextStep = 1;
                    } else {
                        for (u32 i = 0; i < slot->m_count; i++) {
                            int t = slot->m_parts[i].m_def->m_type;
                            if ((t == 0x21 || t == 0x23) && slot->m_parts[i].m_state == 5)
                                slot->m_parts[i].ClearText();
                        }
                        Singleton<InterfaceManager_Process>::pSingleton->SetLoadState(slot, 1);
                    }
                } else {
                    m_anim->m_state = 3;
                }
            }
        }
    }
    if (m_state != 0)
        return;
    PartAnim* a = m_anim;
    if (!a)
        return;
    if (m_on)
        return;
    m_frameTime -= (int)dt;
    if (m_3C5 || a->m_state != m_animState || m_frameTime <= 0) {
        if (a->m_state == 1)
            a->m_state = 2;
        else if (m_animState == 5)
            a->m_state = 2;
        else if (m_animState == 3 || a->m_state == 3)
            a->m_state = 4;
        m_animState = a->m_state;
        if (m_animState != 3 && m_animState != 4) {
            if (m_animState == 5) {
                m_frameTime = a->m_loop[a->m_frame].m_14 * a->m_loop[a->m_frame].m_0;
            } else if (m_animState == 2) {
                a->m_frame = RandomNumberGenerator_GetRandomInteger(0, a->m_moveCount);
                m_frameTime = a->m_move[a->m_frame].m_14 * a->m_move[a->m_frame].m_0;
            } else if (m_animState == 0) {
                a->m_frame = RandomNumberGenerator_GetRandomInteger(0, a->m_idleCount);
                m_frameTime = a->m_idle[a->m_frame].m_14 * a->m_idle[a->m_frame].m_0;
            }
            m_27c = 1;
        }
    }
    u8 s = a->m_state;
    if (s == 5)
        ExtractTextureKey(&a->m_loop[a->m_frame], &m_animFrame, dt);
    else if (s == 2 || s == 3 || s == 4)
        ExtractTextureKey(&a->m_move[a->m_frame], &m_animFrame, dt);
    else
        ExtractTextureKey(&a->m_idle[a->m_frame], &m_animFrame, dt);
    m_20e = m_animFrame;
}

// FUNCTION: PMR 0x0046EE80 // PSP: InterfaceObject::DrawStandardImage()
void InterfaceObject::DrawStandardImage()
{
    if (m_frame == 0xFFFF)
        return;
    if (m_blend == 5 && m_rgba[3] == 0)
        return;
    if ((m_blend == 2 || m_blend == 3) && m_rgba[2] + m_rgba[1] + m_rgba[0] == 0)
        return;
    float offX = 0.0f;
    float offY = 0.0f;
    u32 frame;
    if (m_def->m_type == 0x25 && Singleton<World_Process>::pSingleton->World_GetWorldData()) {
        frame = ((ViewSprite*)Singleton<World_Process>::pSingleton->World_GetWorldData())->m_frame;
        if (Singleton<World_Process>::pSingleton->World_GetWorldData()) {
            switch (((ThingManager*&)Singleton<ThingManager_Process>::pSingleton)->m_rules->m_mode) {
            case 2:
            case 3:
                offY = ((ViewSprite*)Singleton<World_Process>::pSingleton->World_GetWorldData())->m_a8;
                break;
            case 4:
            case 5:
                offX = ((ViewSprite*)Singleton<World_Process>::pSingleton->World_GetWorldData())->m_a4;
                offY = ((ViewSprite*)Singleton<World_Process>::pSingleton->World_GetWorldData())->m_a8;
                break;
            }
        }
    } else {
        frame = m_frame;
    }
    u32 tex = m_308 < 0.0f ? 0 : m_tex;
    QuadVertex* v = (QuadVertex*)Singleton<Gfx::GFX_Base>::pSingleton->CreateQuadFlat(1, frame, m_color, (Gfx::BlendMode)m_blend, tex, false);
    Singleton<Gfx::GFX_Base>::pSingleton->SetQuadRepeat(m_kind->m_pointU == 0, m_kind->m_pointV == 0);
    v[0].u = m_u0;
    v[0].v = 1.0f - m_v1;
    v[1].u = m_u1;
    v[1].v = 1.0f - m_v1;
    v[2].u = m_u1;
    v[2].v = 1.0f - m_v0;
    v[3].u = m_u0;
    v[3].v = 1.0f - m_v0;
    if (!m_kind->m_centred) {
        float pX = m_def->m_pivotX * m_width * 0.5f;
        float x0 = -(pX + m_width * 0.5f);
        float pY = m_def->m_pivotY * m_height * 0.5f;
        float y0 = -(pY + m_height * 0.5f);
        v[0].x = x0;
        v[0].y = y0;
        v[1].x = x0 + m_width;
        v[1].y = y0;
        v[2].x = x0 + m_width;
        v[2].y = y0 + m_height;
        v[3].x = x0;
        v[3].y = ((y0 + m_height));
        if (m_angle != 0.0f) {
            float s, c;
            SinCos(m_angle, &s, &c);
            for (int i = 0; i < 4; i++) {
                float x = v[i].x;
                float y = v[i].y;
                v[i].x = x * c - y * s + m_x;
                v[i].y = ((y * c) + (x * s) + m_y);
            }
        } else {
            for (int i = 0; i < 4; i++) {
                v[i].x = v[i].x + m_x;
                v[i].y = v[i].y + m_y;
            }
        }
    } else {
        v[0].x = -0.35355338f;
        v[0].y = -0.35355338f;
        v[1].x = 0.35355338f;
        v[1].y = -0.35355338f;
        v[2].x = 0.35355338f;
        v[2].y = 0.35355338f;
        v[3].x = -0.35355338f;
        v[3].y = 0.35355338f;
        if (m_angle != 0.0f) {
            float s, c;
            SinCos(m_angle, &s, &c);
            for (int i = 0; i < 4; i++) {
                float x = v[i].x;
                float y = v[i].y;
                v[i].x = x * c - y * s;
                v[i].y = y * c + x * s;
            }
        }
        for (int i = 1; i <= 4; i++) {
            v[i - 1].x *= m_width;
            v[i - 1].y *= m_height;
            v[i - 1].x = m_x - m_def->m_pivotX * m_width * 0.5f + v[i - 1].x;
            v[i - 1].y = m_y - m_def->m_pivotY * m_height * 0.5f + v[i - 1].y;
        }
    }
    for (int i = 0; i < 4; i++) {
        v[i].x = offX + v[i].x;
        v[i].y = offY + v[i].y;
    }
    if (Singleton<InterfaceManager_Process>::pSingleton->m_debug) {
        OutlineSeg* l = (OutlineSeg*)Singleton<Gfx::GFX_Base>::pSingleton->CreateLine(4, Gfx::BLEND_5, m_tex, false);
        for (int i = 0; i < 4; i++) {
            l[i].c0 = m_colour;
            l[i].c1 = m_colour;
        }
        for (int i = 0; i < 4; i++) {
            l[i].x0 = v[i].x;
            l[i].y0 = v[i].y;
            l[i].x1 = v[(i + 1) & 3].x;
            l[i].y1 = v[(i + 1) & 3].y;
        }
    }
}

// FUNCTION: PMR 0x0046F5D0 // PSP: InterfaceObject::DrawStandardGeometry(InterfaceData*)
void InterfaceObject::DrawStandardGeometry(InterfaceData* list)
{
    if (!m_handle)
        return;
    InterfaceObject* part = 0;
    for (u32 i = 0; i < list->m_count; i++)
    {
        if (list->m_parts[i].m_attach == 4)
        {
            part = &list->m_parts[i];
            break;
        }
    }
    __declspec(align(16)) CVec4_46F5D0 cam;
    cam = *((Gfx::GFX_Base_5*&)Singleton<Gfx::GFX_Base>::pSingleton)->GetCameraPosition();
    __declspec(align(16)) CVec4_46F5D0 fwd;
    __declspec(align(16)) CVec4_46F5D0 up;
    __declspec(align(16)) CVec4_46F5D0 side;
    ((Gfx::GFX_Base_5*&)Singleton<Gfx::GFX_Base>::pSingleton)->GetCameraOrientation(&up, &fwd, &side);
    if (side.x == 0.0f && side.y == 0.0f && side.z == 0.0f)
        side.SetCross(fwd, up);
    __declspec(align(16)) CMatrix44_46F5D0 view;
    view.SetRows(side, fwd, up, ((CVec4_46F5D0&)Vector_Base::m_zero));
    view.r[2].w = 0.0f;
    view.r[1].w = 0.0f;
    view.r[0].w = 0.0f;
    __declspec(align(16)) CMatrix44_46F5D0 rot;
    if (part)
    {
        __declspec(align(16)) CVec4_46F5D0 d;
        d.SetDiff(cam, part->m_pos3);
        view.SetTrans(d);
        rot.SetEuler((part->m_rot[1] + m_rot[1]) * 0.017453292f, (part->m_rot[0] + m_rot[0]) * 0.017453292f, (part->m_rot[2] + m_rot[2]) * 0.017453292f);
    }
    else
    {
        float cx = cam.x, cy = cam.y, cz = cam.z;
        view.SetTrans(cam);
        rot.SetEuler(m_rot[1] * 0.017453292f, m_rot[0] * 0.017453292f, m_rot[2] * 0.017453292f);
    }
    rot.r[3].x = m_pos3.x;
    rot.r[3].y = m_pos3.y;
    rot.r[3].z = m_pos3.z;
    __declspec(align(16)) CMatrix44_46F5D0 world;
    world.SetIdentity();
    world.r[0].x = m_scale.x;
    world.r[1].y = m_scale.y;
    world.r[2].z = m_scale.z;
    world.Transform(rot);
    world.Transform(view);
#if defined(_MSC_VER)
    ((Gfx::GFX_Base_5*&)Singleton<Gfx::GFX_Base>::pSingleton)->DrawShape(m_handle, &world, Color_46F5D0(0xFFFFFFFF));
#else
    ((Gfx::GFX_Base_5*&)Singleton<Gfx::GFX_Base>::pSingleton)->DrawShape(m_handle, &world, Set<Gfx::ViewIndex>(0xFFFFFFFF));
#endif
}

// FUNCTION: PMR 0x0046F8F0 // PSP: InterfaceObject::DrawPieSlice(InterfaceData*)
void InterfaceObject::DrawPieSlice(InterfaceData* data)
{
    if (m_type != 0xD)
        return;
    Def46F8F0* def = m_def->m_pie;
    int start = (int)(m_start - 90.0f);
    int end = (int)(m_end - 90.0f);
    if (def->m_reverse)
    {
        int t = start;
        start = end;
        end = t;
    }
    if (start > end)
        end += 360;
    Gfx::Vertex pts[6];
    int n;
    if (start == end)
    {
        n = 5;
        Corner w;
        w.m_count = 3;
        w.m_v = -1.0f;
        for (int i = 0; i < n; i++)
            w.GetInline(&pts[i]);
    }
    else
    {
        int d = end - start;
        n = 1;
        if (d > 90)
            n = 2;
        if (d > 180)
            n++;
        if (d > 270)
            n++;
        int span = Wrap90(d);
        if (span == 0)
            span = 90;
        int off = Wrap90(start + 45);
        if (off + span > 90)
            n++;
        GetSlicePos_((float)start, &pts[0]);
        GetSlicePos_((float)end, &pts[n]);
        Corner w;
        if (n > 1)
        {
            int q = start % 360;
            if (q < 0)
                q += 360;
            if ((q < 135 || q >= 225) && q < 315 && q >= 45)
                w.Init(pts[0].m_4 < 0.0f, false);
            else
                w.Init(pts[0].m_0 < 0.0f, true);
        }
        for (int i = 1; i < n; i++)
            w.Get(&pts[i]);
        n++;
    }
    float hw = m_w * 0.5f;
    float hh = m_h * 0.5f;
    float x = hw * m_def->m_alignX + m_x;
    float y = m_y - hh * m_def->m_alignY;
    float ru = m_u0 - m_u1;
    float rv = m_v0 - m_v1;
    Vtx46F8F0* v = (Vtx46F8F0*)Singleton<Gfx::GFX_Base>::pSingleton->CreateTriFan(n + 1, def->m_mat, m_color, (Gfx::BlendMode)def->m_blend, m_tex, false);
    v->x = x;
    v->y = y;
    v->u = (ru * 0.5f + m_u1);
    v->v = rv * 0.5f + m_v1;
    Gfx::Vertex* p = &pts[n - 1];
    v++;
    for (int i = n; i != 0; i--)
    {
        v->x = hw * p->m_0 + x;
        v->y = hh * p->m_4 + y;
        v->u = ru * p->m_10 + m_u1;
        v->v = 1.0f - (rv * p->m_14 + m_v1);
        v++;
        p--;
    }
}

// FUNCTION: PMR 0x0046FCF0 // PSP: InterfaceObject::DrawRadarBlips(InterfaceData*)
void InterfaceObject::DrawRadarBlips(InterfaceData* src)
{
    RadarOpts* o = Singleton<World_Process>::pSingleton->World_GetWorldData();
    if (!o || !src->m_radarTarget)
        return;
    RadarCam* cam = src->m_radarTarget->m_cam;
    if (!cam)
        return;
    RadarXform* xa = cam->GetXform();
    RadarXform* xb = cam->GetXform();
    float ang = (float)atan2(xb->m_28, xa->m_20);
    float s, c;
    SinCosRad(ang, &s, &c);
    s *= -1.0f;
    c *= -1.0f;
    IconPool* pool = Singleton<ThingManager_Process>::pSingleton->GetThingTypeData(0x129A4AB6);
    if (!pool)
        return;
    IconThing* items = pool->m_items;
    for (u32 i = 0; i < pool->m_count; i++)
    {
        IconThing* e = &items[i];
        if ((u8)(e->m_flags >> 1) & 1 || !e->m_info->m_on)
            continue;
        IconDesc* icon = e->m_info->m_icon;
        if (!icon || !e->m_visible)
            continue;
        RadarExt* ext = m_def->m_ext;
        float dx = (e->m_x - cam->GetXform()->m_30) * (o->m_sx / o->m_w) * 2.0f;
        float dz = (e->m_z - cam->GetXform()->m_38) * (o->m_sy / o->m_h) * 2.0f;
        float hw = m_w * 0.5f;
        float ex = hw * ext->m_rx;
        float ey = hw * ext->m_ry;
        float dz2 = dz * dz;
        float r2 = hw * hw;
        float dx2 = dx * dx;
        float d = dx2 / r2 + dz2 / (r2 * 1.0f);
        u32 tex = d >= 1.0f ? icon->m_far->m_0 : icon->m_near->m_0;
        RadarVtx* q = (RadarVtx*)Singleton<Gfx::GFX_Base>::pSingleton->CreateQuadFlat(1, icon->m_tex, Color(tex), (Gfx::BlendMode)icon->m_4, m_290, false);
        float px, py, size;
        u8 frame;
        if (d >= 1.0f)
        {
            float inv = 1.0f / (float)sqrt(dx2 + dz2);
            float hx = m_w * 0.5f;
            px = (((ex * inv) * (hw / ex)) * (dx * s - dz * c)) * ext->m_rx + (m_x - hx * m_def->m_alignX);
            float hy = m_h * 0.5f;
            py = (((inv * ey) * (hw / ey)) * (dz * s + dx * c)) * ext->m_ry + (m_y - hy * m_def->m_alignY);
            frame = e->m_farFrame;
            size = icon->m_farSize * 0.5f;
            if (icon->m_rotate)
            {
                float ax = (e->m_x - cam->GetXform()->m_30) * ext->m_rx;
                float az = (e->m_z - cam->GetXform()->m_38) * ext->m_ry;
                float s2, c2;
                SinCosRad((float)atan2(az, ax) - ang, &s2, &c2);
                q[0].x = (s2 - c2) * size + px;
                q[0].y = (-(s2 * size) - c2 * size) + py;
                q[1].x = (s2 + c2) * size + px;
                q[1].y = (s2 * size - c2 * size) + py;
                q[2].x = (c2 * size - s2 * size) + px;
                q[2].y = (s2 + c2) * size + py;
                q[3].x = (-(c2 * size) - s2 * size) + px;
                q[3].y = (c2 - s2) * size + py;
            }
            else
            {
                q[0].x = px - size;
                q[0].y = py - size;
                q[1].x = size + px;
                q[1].y = py - size;
                q[2].x = size + px;
                q[2].y = size + py;
                q[3].x = px - size;
                q[3].y = size + py;
            }
        }
        else
        {
            float hx = m_w * 0.5f;
            px = (m_x - hx * m_def->m_alignX) + (dx * s - dz * c) * ext->m_rx;
            float hy = m_h * 0.5f;
            py = (m_y - hy * m_def->m_alignY) + (dz * s + dx * c) * ext->m_ry;
            frame = e->m_nearFrame;
            size = icon->m_nearSize * 0.5f;
            q[0].x = px - size;
            q[0].y = py - size;
            q[1].x = size + px;
            q[1].y = py - size;
            q[2].x = size + px;
            q[2].y = size + py;
            q[3].x = px - size;
            q[3].y = size + py;
        }
        float u = (float)(frame % 4);
        u *= 0.25f;
        float v = (u8)(frame >> 2) * 0.25f;
        q[0].u = u;
        q[0].v = v;
        q[1].u = u + 0.25f;
        q[1].v = v;
        q[2].u = u + 0.25f;
        q[2].v = v + 0.25f;
        q[3].u = u;
        q[3].v = v + 0.25f;
    }
}

// FUNCTION: PMR 0x00470220 // PSP: InterfaceObject::DrawMap(InterfaceData*, unsigned char)
void InterfaceObject::DrawMap(InterfaceData* src, char round)
{
    RadarOpts* o = Singleton<World_Process>::pSingleton->World_GetWorldData();
    RadarCam* cam;
    float s, c;
    float x0, z0, w, h, cy, cx, sx, sy, ang;
    u16 tex;
    if (src->m_radarTarget && (cam = src->m_radarTarget->m_cam) != 0 && o && o->m_tex)
    {
        x0 = -cam->GetXform()->m_30;
        z0 = -cam->GetXform()->m_38;
        w = o->m_w;
        h = o->m_h;
        sx = o->m_sx / w;
        cy = o->m_cy;
        cx = o->m_cx;
        sy = o->m_sy / h;
        tex = (u16)o->m_tex;
        RadarXform* xa = cam->GetXform();
        RadarXform* xb = cam->GetXform();
        ang = (float)atan2(xb->m_28, xa->m_20) + 2.3561945f;
        SinCosRad(ang, &s, &c);
    }
    else
    {
        tex = m_frame;
        ang = m_angle * 0.017453292f;
        x0 = 0.0f;
        z0 = 0.0f;
        w = 1000.0f;
        h = 1000.0f;
        cy = 0.5f;
        cx = 0.5f;
        sx = 0.45f;
        sy = 0.45f;
        SinCosRad(ang, &s, &c);
    }
    float px = (-1.0f / w) * x0 + cy;
    float py = z0 / h + cx;
    float uv[8];
    uv[0] = px - c * sx;
    uv[1] = 1.0f - (s * sy + py);
    float ssx = s * sx;
    uv[2] = ssx + px;
    float csy = c * sy;
    uv[3] = 1.0f - (csy + py);
    uv[4] = c * sx + px;
    uv[5] = 1.0f - (py - s * sy);
    uv[6] = px - ssx;
    uv[7] = 1.0f - (py - csy);
    if (!round)
    {
        RadarVtx* q = (RadarVtx*)Singleton<Gfx::GFX_Base>::pSingleton->CreateQuadFlat(1, tex, m_color, (Gfx::BlendMode)m_209, m_290, false);
        float hw = m_w * 0.5f;
        float hh = m_h * 0.5f;
        float mx = m_x - hw * m_def->m_alignX;
        float my = m_y - hh * m_def->m_alignY;
        float xa = mx - hw;
        q[0].x = xa;
        float ya = my - hh;
        q[0].y = ya;
        float xb = mx + hw;
        q[1].x = xb;
        q[1].y = ya;
        q[2].x = xb;
        float yb = my + hh;
        q[2].y = yb;
        q[3].x = xa;
        q[3].y = yb;
        for (int k = 0; k < 4; k++)
        {
            q[k].u = uv[k * 2];
            q[k].v = uv[k * 2 + 1];
        }
    }
    else
    {
        float hw = m_w * 0.5f;
        RadarFan* fan = m_def->m_fan;
        u8 n8 = fan->m_n;
        u8 n = n8 >> 1;
        float r = sx * 0.5f;
        float deg = ang * 57.295776f;
        deg += 135.0f;
        float a = 0.0f;
        RadarVtx* q = (RadarVtx*)Singleton<Gfx::GFX_Base>::pSingleton->CreateQuadFlat(n, tex, m_color, (Gfx::BlendMode)m_209, m_290, false);
        for (u32 i = 0; i < n; i++)
        {
            float hx = m_w * 0.5f;
            q[0].x = m_x - hx * m_def->m_alignX;
            float hy = m_h * 0.5f;
            q[0].y = m_y - hy * m_def->m_alignY;
            q[0].u = (uv[4] + uv[0]) * 0.5f;
            q[0].v = (uv[5] + uv[1]) * 0.5f;
            for (u32 j = 1; j < 4; j++)
            {
                float s2, c2;
                SinCos(a, &s2, &c2);
                q[j].x = (c2 * hw) * fan->m_rx + q[0].x;
                q[j].y = (s2 * hw) * fan->m_ry + q[0].y;
                SinCos(deg, &s2, &c2);
                q[j].u = q[0].u - c2 * r;
                q[j].v = q[0].v - s2 * r;
                if (j == 1 || j == 2)
                {
                    float step = 360.0f / n8;
                    a += step;
                    deg += step;
                }
            }
            q += 4;
        }
    }
}

// FUNCTION: PMR 0x004706C0 // PSP: InterfaceObject::DrawMapBlip(InterfaceData*, Script_Radar_Blip*, Script_Ele_Radar_Blip*, Vector*, float, float, float, unsigned char)
void InterfaceObject::DrawMapBlip(InterfaceData* sc, LabelSpec* spec, u32 p3, const float* pos, float x, float y, float angle, u8 cell)
{
    char buf[256];
    Opts* o = (Opts*)Singleton<World_Process>::pSingleton->World_GetWorldData();
    if (!spec->m_on)
        return;
    LabelDef* l = spec->m_def;
    if (!l)
        return;
    QuadVtx* q = (QuadVtx*)Singleton<Gfx::GFX_Base>::pSingleton->CreateQuadFlat(1, l->m_0, *(const Color*)spec->m_def->m_8, (Gfx::BlendMode)spec->m_def->m_4, m_290, 0);
    float a, b;
    if (o->m_7e)
    {
        b = 320.0f - ((pos[0] - sc->m_x) * sc->m_panel->m_w) / o->m_94;
        a = ((pos[2] - sc->m_z) * sc->m_panel->m_h) / o->m_98;
    }
    else
    {
        a = ((pos[0] - sc->m_x) * sc->m_panel->m_w) / o->m_94;
        b = ((pos[2] - sc->m_z) * sc->m_panel->m_h) / o->m_98;
    }
    float h = spec->m_def->m_size * m_w * 0.5f;
    float s, c;
    if (spec->m_def->m_rotate)
    {
        if (o->m_7e)
        {
            angle -= 1.5707964f;
            if (angle < 0.0f)
                angle += 6.2831850f;
        }
        SinCosRad(angle, &s, &c);
    }
    else
    {
        c = 1.0f;
        s = 0.0f;
    }
    float ox = 0.0f;
    float oy = 0.0f;
    if (Singleton<World_Process>::pSingleton->World_GetWorldData())
    {
        switch (((ThingManager*&)Singleton<ThingManager_Process>::pSingleton)->m_rules->m_mode)
        {
        case 4:
        case 5:
            ox = ((Opts*)Singleton<World_Process>::pSingleton->World_GetWorldData())->m_a4;
        case 2:
        case 3:
            oy = ((Opts*)Singleton<World_Process>::pSingleton->World_GetWorldData())->m_a8;
            break;
        }
    }
    q[0].x = (s - c) * h + ox + a + x;
    q[0].y = (-(s * h) - c * h) + oy + b + y;
    q[1].x = (s + c) * h + ox + a + x;
    q[1].y = s * h - c * h + oy + b + y;
    q[2].x = c * h - s * h + ox + a + x;
    q[2].y = (s + c) * h + oy + b + y;
    q[3].x = (-(c * h) - s * h) + ox + a + x;
    q[3].y = (c - s) * h + oy + b + y;
    float u = (float)(cell % 4);
    u *= 0.25f;
    float v = (float)(cell >> 2);
    v *= 0.25f;
    q[0].u = u;
    q[0].v = v;
    q[1].u = u + 0.25f;
    q[1].v = v;
    q[2].u = u + 0.25f;
    q[2].v = v + 0.25f;
    q[3].u = u;
    q[3].v = v + 0.25f;
    buf[0] = 0;
    for (u16 i = 0; i < spec->m_def->m_count; i++)
    {
        LabelEntry* e = &spec->m_def->m_entries[i];
        if (e->m_kind <= 1 && Singleton<World_Process>::pSingleton->m_2c)
        {
            RaceList* list = Singleton<World_Process>::pSingleton->m_2c->m_18;
            if (list && ((ThingManager*&)Singleton<ThingManager_Process>::pSingleton)->m_d8)
            {
                u32 n = list->m_count;
                u16 k = 0;
                if (k < n)
                {
                    RaceEntry** items = list->m_items;
                    do
                    {
                        RaceEntry* it = items[k];
                        if (e->m_id == it->m_id)
                        {
                        char name[128];
                        ((ThingManager*&)Singleton<ThingManager_Process>::pSingleton)->m_d8->FormatVariable(it, name);
                        sprintf(buf, "%s%s|", buf, name);
                        break;
                        }
                        k++;
                    } while (k < n);
                }
            }
        }
    }
    if (buf[0])
    {
        Script_Ele_Text* f = m_text;
        Gfx::Text t(false);
        t.m_color = m_colour;
        t.m_font = m_71;
        t.m_C = f->m_3;
        t.m_14 = m_290;
        t.m_x = q[1].x + 4.0f;
        t.m_y = q[1].y;
        int k = (int)f->m_18;
        t.m_size = (int)m_0;
        t.m_24 = k;
        switch (f->m_alignX)
        {
        case 0: t.m_alignX = 0; break;
        case 1: t.m_alignX = 1; break;
        case 2: t.m_alignX = 2; break;
        }
        switch (f->m_alignY)
        {
        case 0: t.m_alignY = 0; break;
        case 1: t.m_alignY = 1; break;
        case 2: t.m_alignY = 2; break;
        }
        t.SetBox((float)f->m_w, (float)f->m_h);
#if defined(_MSC_VER) && !defined(__clang__)
        t.Print(buf, strlen(buf));
#else
        t.Print(buf, (int)strlen(buf));
#endif
    }
}

// FUNCTION: PMR 0x00470C20 // PSP: InterfaceObject::AddParticle(InterfaceData*)
int InterfaceObject::AddParticle(InterfaceData* s)
{
    int ok = 0;
    if ((m_parent && m_parent->m_hidden) || (m_attach == 3 && s->m_C && s->m_C->m_hidden))
        return 0;
    Particle470C20* p = Singleton<InterfaceManager_Process>::pSingleton->GetFreeEmitterParticle();
    if (p)
    {
        EmitDef470C20* d = m_emitDef;
        int i = 0;
        if (d->m_count > 1)
            i = RandomAdd_s32(0, d->m_count);
        Emit470C20* e = &d->m_emits[i];
        p->m_88 = m_250;
        p->m_emit = e;
        p->m_life = RandomAdd_s32(e->m_lifeMin, e->m_lifeRange);
        p->m_90 = e->m_0;
        float sn, cs;
        float r = RandomAdd(0.0f, (float)d->m_spread);
        SinCos(m_angle - 90.0f - d->m_spread * 0.5f + r, &sn, &cs);
        float speed = RandomAdd(e->m_speedMin, e->m_speedRange) * 0.001f;
        float dist = RandomAdd(1.0f, m_w);
        if (dist < 1.0f)
            dist = 1.0f;
        if (m_attach == 3)
        {
            InterfaceObject* o = s->m_C;
            if (!o || o->m_hidden)
                goto tail;
            float ext[2];
            ext[0] = 0.0f;
            ext[1] = 0.0f;
            if (o->m_type == 5 && o->m_def->m_18)
            {
                if (s->m_C->m_label.m_text)
                    Singleton<Gfx::GFX_Base>::pSingleton->GetPrintRect(o->m_label.m_text, o->m_71, o->m_0, &ext[0], &ext[1]);
                else
                    Singleton<Gfx::GFX_Base>::pSingleton->GetPrintRect(o->m_buf, o->m_71, o->m_0, &ext[0], &ext[1]);
                ext[0] *= s->m_C->m_w;
            }
            dist = RandomAdd(1.0f, ext[0]);
            if (dist < 1.0f)
                dist = 1.0f;
            p->m_x = ((s->m_C->m_x + m_x) - ((ext[0] * s->m_C->m_def->m_alignX * 0.5f) + (ext[0] * 0.5f))) + (dist * cs);
            p->m_y = (m_y + s->m_C->m_y) + (dist * sn);
        }
        else if (m_parent)
        {
            p->m_x = (m_x + m_parent->m_x) + (dist * cs);
            p->m_y = (m_y + m_parent->m_y) + (dist * sn);
        }
        else
        {
            p->m_x = cs * dist + m_x;
            p->m_y = dist * sn + m_y;
        }
tail:
        p->m_flip = m_308 < 0.0f;
        p->m_44 = 1;
        p->m_74 = 1;
        p->m_vx = speed * cs;
        p->m_vy = speed * sn;
        p->m_spin = RandomAdd(e->m_spinMin, e->m_spinRange) * 0.001f;
        p->m_84 = 0;
        ok = 1;
        if (e->m_color.m_0)
            ExtractColorKey(&e->m_color, p->m_color, 0);
        else
        {
            p->m_rgba[0] = 0xFF;
            p->m_rgba[1] = 0xFF;
            p->m_rgba[2] = 0xFF;
            p->m_rgba[3] = 0xFF;
        }
        if (e->m_size.m_0)
            ExtractScaleKey(&e->m_size, p->m_size, 0);
        else
        {
            p->m_size[0] = 256.0f;
            p->m_size[1] = 256.0f;
            p->m_size[2] = 256.0f;
        }
    }
    return ok;
}

// FUNCTION: PMR 0x00470FA0 // PSP: InterfaceObject::DrawHelperManager(InterfaceData*)
void InterfaceObject::DrawHelperManager(InterfaceData* ctx)
{
    if (!Singleton<InterfaceManager_Process>::pSingleton->m_c9489)
        return;
    Def470FA0* def = m_def->m_helper;
    CVec4A470FA0 pos;
    (CVec4&)pos = m_posV4;
    float hw = m_w * 0.5f;
    pos.x -= hw - hw * m_def->m_alignX;
    float hh = m_h * 0.5f;
    pos.y -= hh - hh * m_def->m_alignY;
    Singleton<InterfaceManager_Process>::pSingleton->RenderBox(&pos, m_w, m_h, m_depth);
    int count = 0x20;
    switch (def->m_mode)
    {
    case 0:
    case 1:
        count = (int)ceil((float)m_28d / def->m_div);
        break;
    case 2:
    {
        Count470FA0* c = def->m_count;
        int n = c->m_n;
        int m = c->m_m;
        if (c->m_isVar1)
            n = ctx->m_vars[n];
        if (c->m_isVar2)
            m = ctx->m_vars[m];
        if (n < 1)
            n = 1;
        if (m < 1)
            m = 1;
        count = m * n;
        break;
    }
    }
    for (u32 i = 0; i < count;)
    {
        Quad470FA0* q = (Quad470FA0*)Singleton<Gfx::GFX_Base>::pSingleton->CreateLine(2, Gfx::BLEND_5, m_tex, false);
        q->m_z0 = m_depth;
        q->m_z1 = m_depth;
        q->m_z2 = m_depth;
        q->m_z3 = m_depth;
        Vec2470FA0 lo;
        lo.x = def->m_x[i];
        i++;
        lo.y = def->m_y80[i];
        Vec2470FA0 hi = lo;
        lo.x -= 5.0f;
        lo.y -= 5.0f;
        q->m_p0 = lo;
        hi.x += 5.0f;
        hi.y += 5.0f;
        q->m_p1 = hi;
        lo.x += 10.0f;
        q->m_p2 = lo;
        hi.x -= 10.0f;
        q->m_p3 = hi;
    }
}

// FUNCTION: PMR 0x00471200 // PSP: InterfaceObject::Initialize(EngineProcesses*, InterfaceData*, Script_Elements*, unsigned int&, unsigned int)
void InterfaceObject::Initialize(EngineProcesses* a, InterfaceData* slot, Script_Elements* def, u32& team, u32 unused)
{
    m_294 = (__w64 unsigned int)a;
    m_def = def;
    m_220 = 0;
    m_224 = 0;
    m_240 = 0;
    m_21c = def->m_type;
    m_20b = 1;
    m_changed = 1;
    m_248 = 0;
    m_24c = 0;
    m_26c = 0;
    m_238 = 0;
    m_250 = -1;
    m_20a = 0;
    m_260 = 0;
    m_28A = 0;
    m_col = 0;
    m_cell = 0;
    m_28d = 0;
    m_254 = 0;
    m_288 = 0;
    m_289 = 0;
    m_2C4 = 1;
    m_2F4 = 1;
    m_3B8 = 1;
    m_324 = 1;
    m_354 = 1;
    m_3C5 = 1;
    m_24 = 1;
    m_54 = 1;
    ExtractColorKey(def->m_curves->m_18, m_298, 0);
    ExtractScaleKey(m_def->m_curves->m_10, &m_2d0, 0);
    ExtractScaleKey(m_def->m_curves->m_0, &m_300, 0);
    ExtractScaleKey(m_def->m_curves->m_8, &m_330v, 0);
    ExtractUVKey(m_def->m_curves->m_20, &m_u0, 0);
    if (m_21c == 1)
        m_21c = 0;
    m_parent = 0;
    if (def->m_parent >= 0)
        m_parent = &slot->m_parts[def->m_parent];
    m_290 = 11 - slot->m_70->m_10;
    switch (def->m_kind) {
    case 0: {
        Kind0Data* d = (Kind0Data*)def->m_data;
        m_209 = d->m_1;
        m_data = d;
        switch (d->m_type) {
        case 0:
            m_20e = (u16)d->m_4;
            m_state = 0;
            return;
        case 1:
            m_23c = d->m_4;
            m_state = 2;
            slot->m_8e = 1;
            return;
        case 3:
            m_state = 1;
            m_3d0 = 1;
            return;
        case 4:
            m_state = 0x11;
            m_20e = *d->m_8;
            return;
        case 5:
            m_20e = 0;
            m_state = 0x12;
            return;
        }
        break;
    }
    case 1: {
        Kind1Data* d = (Kind1Data*)m_def->m_data;
        m_data = d;
        m_state = 5;
        if (!d->m_2) {
            m_71 = Singleton<InterfaceManager_Process>::pSingleton->AddFont((size_t)d->m_c);
            m_72 = 0;
            m_73 = 0;
        } else if (d->m_c->m_0 == 0) {
            SoundRefs* r = d->m_c->m_4;
            m_71 = Singleton<InterfaceManager_Process>::pSingleton->AddFont(r->m_c);
            m_72 = Singleton<InterfaceManager_Process>::pSingleton->AddFont(r->m_1c);
            m_73 = Singleton<InterfaceManager_Process>::pSingleton->AddFont(r->m_20);
        }
        SetText((const char**)d->m_4);
        if (m_21c == 0x40) {
            m_64 = 0;
            strcpy((char*)&m_80, "Jul 21 2006");
            return;
        }
        break;
    }
    case 5: {
        Kind5Data* d = (Kind5Data*)def->m_data;
        m_20e = d->m_0;
        m_209 = d->m_4;
        m_state = 0xD;
        return;
    }
    case 13: {
        Kind13Data* d = (Kind13Data*)def->m_data;
        if (d->m_8)
            m_20e = *d->m_c;
        m_209 = d->m_1;
        m_state = 0xF;
        return;
    }
    case 14:
        m_data = def->m_data;
        m_state = 0x10;
        return;
    case 3:
        m_state = 0xE;
        m_100.Release();
        m_100.m_2c = ((ThingManager*&)Singleton<ThingManager_Process>::pSingleton);
        m_214 = 0;
        m_218 = 0;
        m_210 = 1;
        return;
    case 4:
        m_state = 0xC;
        return;
    case 6:
    case 7: {
        u32 savedTeam = team;
        __w64 unsigned int* d = (__w64 unsigned int*)def->m_data;
        m_state = 6;
        if (m_def->m_type == 3)
            team = m_def->m_12;
        if (m_21c == 0x20) {
            m_slot = Singleton<InterfaceManager_Process>::pSingleton->CreateInterface((C459EB0_Script*)d[0], slot->m_src, 0, 0);
            Singleton<InterfaceManager_Process>::pSingleton->SetOffset(m_slot, PMR_IF_OFFSET_X(slot), PMR_IF_OFFSET_Y(slot));
        } else {
            m_slot = Singleton<InterfaceManager_Process>::pSingleton->CreateInterface((C459EB0_Script*)d[0], slot->m_src, slot->m_callback2, slot->m_callbackArg);
            Singleton<InterfaceManager_Process>::pSingleton->SetOffset(m_slot, PMR_IF_OFFSET_X(slot), PMR_IF_OFFSET_Y(slot));
        }
        if (m_def->m_type == 3)
            team = savedTeam;
        Singleton<InterfaceManager_Process>::pSingleton->m_slots[m_slot].m_8f = 1;
        if (def->m_kind == 7)
            Singleton<InterfaceManager_Process>::pSingleton->GetSlot(m_slot)->m_97 = 1;
        Singleton<InterfaceManager_Process>::pSingleton->m_slots[m_slot].m_78 = slot->m_8d;
        for (u32 i = 0; i < Singleton<InterfaceManager_Process>::pSingleton->m_slots[m_slot].m_count; i++)
            Singleton<InterfaceManager_Process>::pSingleton->m_slots[m_slot].m_parts[i].m_238 = (InterfaceObject*)this;
        if (m_def->m_type == 3) {
            switch (m_def->m_12) {
        case 1:
            Singleton<InterfaceManager_Process>::pSingleton->SetInput(m_slot, 0);
            return;
        case 2:
            Singleton<InterfaceManager_Process>::pSingleton->SetInput(m_slot, 1);
            return;
        case 3:
            Singleton<InterfaceManager_Process>::pSingleton->SetInput(m_slot, 2);
            return;
        case 4:
            Singleton<InterfaceManager_Process>::pSingleton->SetInput(m_slot, 3);
            return;
        }
        } else {
            Singleton<InterfaceManager_Process>::pSingleton->SetInput(m_slot, slot->m_16c);
            return;
        }
        break;
    }
    case 2:
        slot->m_158 = this;
        m_state = 7;
        m_data = m_def->m_data;
        return;
    case 10:
        m_state = 10;
        m_data = m_def->m_data;
        return;
    case 12:
        m_state = 8;
        m_data = m_def->m_data;
        return;
    case 15:
        m_data = *(void**)def->m_data;
        m_state = 4;
        Singleton<InterfaceManager_Process>::pSingleton->GetFreeEmitter(this);
        break;
    }
}

// FUNCTION: PMR 0x004718F0 // PSP: InterfaceObject::SetState(unsigned int, InterfaceObjectState, unsigned int)
void InterfaceObject::SetState(u32 index, u32 a, u32 b)
{
    if (index < 0x46)
    {
        InterfaceData* item = &Singleton<InterfaceManager_Process>::pSingleton->m_slots[index];
        if (item->m_count)
            SetState(item, a, b);
    }
}

// FUNCTION: PMR 0x00471930 // PSP: InterfaceObject::Move(InterfaceData*, ThingInterfaceInfo*, float) // STANDIN: empty do{}while(0) marker, empty ScriptTrace, alias local
void InterfaceObject::Move(InterfaceData* slot, ScriptEvent* ev, float dt)
{
    if (m_288 == 1)
        return;
    m_288 = 1;
    if (m_3c4) {
        switch (m_state) {
        case 0xE:
            if (Singleton<ThingManager_Process>::pSingleton->m_pMotions) {
                if (m_on) {
                    m_100.Release();
                    m_210 = 1;
                    if (m_214) {
                        Thing_SoundSequence_Stop(Singleton<ThingManager_Process>::pSingleton, (Thing_Base*)m_214);
                        m_214 = 0;
                    }
                    m_218u = 0;
                } else {
                    ModelData* md = (ModelData*)m_def->m_18;
                    if (m_210 == 1 || md->m_mode == 1) {
                        if (m_210 == 1)
#if defined(_MSC_VER)
                            Singleton<InterfaceManager_Process>::pSingleton->ExecuteActions(slot, md->m_action);
#else
                        {
                            RunActionsN actions = { md->m_action.m_count, md->m_action.m_ops };
                            Singleton<InterfaceManager_Process>::pSingleton->ExecuteActions(slot, (void*)&actions);
                        }
#endif
                        if (md->m_count > 0) {
                            u32 c;
                            Motion* model = &m_100;
                            switch (md->m_mode) {
                            case 0:
                                c = RandomArraySelection(md->m_count);
                                if (c >= md->m_count)
                                    c = md->m_count;
                                break;
                            case 1:
                                c = slot->m_a8[md->m_var];
                                break;
                            default:
                                c = 0;
                                break;
                            }
                            if (model->m_clip && model->m_clip != md->m_clips[c].m_clip) {
                                model->Release();
                                m_218u = 0;
                            }
                            m_218u = md->m_clips[c].m_4;
                            if (model->m_clip != md->m_clips[c].m_clip)
                                model->Init(md->m_clips[c].m_clip, false);
                            m_210 = 0;
                        }
                    }
                    if (m_100.m_clip) {
                        InterfaceObject* cam = 0;
                        bool done = false;
                        for (u32 i = 0; i < slot->m_count; i++) {
                            if (slot->m_parts[i].m_21cu == 4) {
                                cam = &slot->m_parts[i];
                                break;
                            }
                        }
                        Vector eye;
                        eye = (const Vector&)Singleton<Gfx::GFX_Base>::pSingleton->GetCameraPosition();
                        Vector right, up, fwd;
                        Singleton<Gfx::GFX_Base>::pSingleton->GetCameraOrientation((Vector*)&up, (Vector*)&fwd, (Vector*)&right);
                        if (right.x == 0.0f && right.y == 0.0f && right.z == 0.0f)
                            right.Cross(fwd, up);
                        Mat8 view;
                        view.m_x = right;
                        view.m_y = fwd;
                        view.m_z = up;
                        view.m_z.w = 0.0f;
                        view.m_y.w = 0.0f;
                        view.m_x.w = 0.0f;
                        view.m_pos.w = 1.0f;
                        Mat8 rot;
                        if (cam) {
                            view.m_pos.x = (eye.y - cam->m_y) * view.m_y.x + (((eye.x - cam->m_x) * view.m_x.x) + (eye.z - cam->m_z) * view.m_z.x);
                            view.m_pos.y = ((eye.y - cam->m_y) * view.m_y.y + (eye.x - cam->m_x) * view.m_x.y + (eye.z - cam->m_z) * view.m_z.y);
                            view.m_pos.z = ((eye.y - cam->m_y) * view.m_y.z + ((eye.z - cam->m_z) * view.m_z.z + (eye.x - cam->m_x) * view.m_x.z));
                            rot.SetEuler((cam->m_ry + m_ry) * 0.017453292f, (cam->m_rx + m_rx) * 0.017453292f,
                                         (cam->m_rz + m_rz) * 0.017453292f);
                        } else {
                            view.m_pos.x = ((eye.y * view.m_y.x) + (eye.z * view.m_z.x)) + eye.x * view.m_x.x;
                            view.m_pos.y = eye.x * view.m_x.y + (eye.y * view.m_y.y + eye.z * view.m_z.y);
                            view.m_pos.z = (eye.x * view.m_x.z + eye.y * view.m_y.z + eye.z * view.m_z.z);
                            rot.SetEuler(m_ry * 0.017453292f, m_rx * 0.017453292f, m_rz * 0.017453292f);
                        }
                        rot.m_pos.x = m_x;
                        rot.m_pos.y = m_y;
                        rot.m_pos.z = m_z;
                        Mat8 scale;
                        scale.Identity();
                        scale.m_x.x = m_width;
                        scale.m_y.y = m_height;
                        scale.m_z.z = m_2d8;
                        Mat8 world;
                        world.SetProduct(scale, rot);
                        world.Transform(view);
                        Quaternion q;
                        q.Quaternion_Base::operator=((const Matrix&)world);
                        m_100.BuildMatricesWorld(&q, &world.m_pos, 1.0f);
                        if (m_100.HeartbeatA(&done) == 1 || done == 1)
                            m_210 = 1;
                    }
                }
            }
            break;
        case 5:
            if (m_changed) {
                TextKind* tk = GetCurrentFont(m_text);
                m_textTime -= (int)dt;
                ExtractScaleKey(tk->m_18, this, dt * slot->m_170);
                while (m_textPos < m_textLen) {
                    if (m_textTime >= 0)
                        break;
#if defined(_MSC_VER)
                    TypeSound* s = tk->m_14;
#else
                    TypeSound* s = (TypeSound*)(size_t)tk->m_14;
#endif
                    if (s) {
                        float r = RandomAdd(s->m_lo, s->m_hi);
                        int h = ((SoundManager*&)Singleton<SoundManager_Process>::pSingleton)->PlayAudioSample(s->m_id, (int)(s->m_volume * 32767.0f), (int)(65536.0f * r),
                                               s->m_group, s->m_flag);
                        if (h && *s->m_8 != 0.0f)
                            ((SoundManager*&)Singleton<SoundManager_Process>::pSingleton)->SetAudioSample(h, 4, (int)(*s->m_8 * 32767.0f));
                    }
                    m_textTime += tk->m_10;
                    m_textPos++;
                }
            }
            break;
        }
    }
    if (slot->m_158)
        MoveDialogSystem(slot, dt);

    KartTable* table = 0;
    if (Race()->m_0)
        table = Race()->m_0->Table();

    if (m_21cu != 0 && m_21cu != 3) {
        float value = 99999.99f;
        int numeric = 1;
        RaceEntry* entry = 0;
        if (ev) {
            switch (m_21cu) {
            case 2: {
                InterfaceData* s = slot;
                ScriptCallback cb;
                if (!s->GetCallback((void*&)cb))
                    goto skip;
                ScriptMsg msg = { 0, 1, 0, 0, 0, "", 0.0f, 0, { 0 } };
                u8* flag = (u8*)m_def->m_14;
                msg.m_0 = s->m_8d;
                msg.m_6 = m_def->m_10;
                if (s->m_c && s->m_c->m_def)
                    msg.m_a = *s->m_c->m_def->m_20;
                cb(Singleton<InterfaceManager_Process>::pSingleton, &msg, s->m_a0);
                if (*flag)
                    value = msg.m_value;
                if (msg.m_cmd == 0 && m_mode != 0)
                    SetState(s, 0, 0);
                if (msg.m_cmd == 1 && m_mode == 0 && m_def->m_first1 != -1)
                    SetState(s, 1, 0);
                if (msg.m_cmd == 2)
                    SetState(s, 1, 0);
                if (msg.m_cmd == 10)
                    SetState(s, 100, 0);
                if (m_state == 5) {
                    if (((TextData*)m_data)->m_kind == 1) {
                        if (msg.m_6 < 0xFFFF) {
                            SoundSel8* sel = (SoundSel8*)((TextData*)m_data)->m_8;
                            if (msg.m_6 >= sel->m_count)
                                msg.m_6 = (u16)sel->m_count - 1;
                            if (m_60 != sel->m_items[msg.m_6].m_id)
                                SetText(sel->m_items[msg.m_6].m_id);
                        }
                    } else if (msg.m_text[0]) {
                        m_64 = 0;
                        strcpy(m_buf, msg.m_text);
                        m_textLen = (u16)strlen(msg.m_text);
                    } else if (m_64 == 0) {
                        SetText(m_60);
                    }
                    numeric = 0;
                } else if (m_state == 6 && m_mode == 1) {
                    Singleton<InterfaceManager_Process>::pSingleton->SetObjectReference(Singleton<InterfaceManager_Process>::pSingleton->GetSlot(m_slot), msg.m_6, msg.m_cmd != 0);
                }
                break;
            }
            case 4: {
                ViewData* vd = (ViewData*)m_def->m_14;
                Singleton<Gfx::GFX_Base>::pSingleton->SetProjectionAngle((float)m_def->m_10);
                Singleton<Gfx::GFX_Base>::pSingleton->SetShadowLight((const Vector3&)vd->m_10, 300.0f);
                Singleton<Gfx::GFX_Base>::pSingleton->NewLightState();
                if (vd->m_count != 0) {
                    for (u32 i = 0; i < vd->m_count; i++) {
                        ViewItem* items = vd->m_items;
                        Vector dir;
                        SinCos(items[i].m_dir.x, &dir.x, &dir.z);
                        SinCos(items[i].m_dir.y, &dir.y, &dir.w);
                        float f = sqrtf(1.0f - dir.y * dir.y);
                        dir.x *= f;
                        dir.z *= f;
                        items[i].m_dir = dir;
                        switch (items[i].m_kind) {
                        case 0:
                            Singleton<Gfx::GFX_Base>::pSingleton->AddDirectionalLight(items[i].m_color, (const Vector&)items[i].m_dir);
                            break;
                        case 1:
                            Singleton<Gfx::GFX_Base>::pSingleton->AddPointLight(items[i].m_color, (const Vector&)items[i].m_20, items[i].m_30);
                            break;
                        case 2:
                            Singleton<Gfx::GFX_Base>::pSingleton->AddSpotLight(items[i].m_color, (const Vector&)items[i].m_20, items[i].m_30, (const Vector&)items[i].m_dir,
                                           items[i].m_4);
                            break;
                        case 3:
                            Singleton<Gfx::GFX_Base>::pSingleton->AddAmbientLight(items[i].m_color);
                            break;
                        }
                    }
                } else {
                    Vector dir(1.0f, 0.5f, -0.5f, 0.0f);
                    dir.Normalize();
                    Singleton<Gfx::GFX_Base>::pSingleton->AddAmbientLight(RfColor(0x78, 0x78, 0x78, 0xFF));
                    Singleton<Gfx::GFX_Base>::pSingleton->AddDirectionalLight(RfColor(0xE4, 0xE4, 0xE4, 0xFF), (const Vector&)dir);
                }
                break;
            }
            case 8: {
                XformThing* t = ev->m_0;
                if (!t)
                    goto skip;
                ThingXform* a = t->GetXform();
                float y = t->GetXform()->m_28;
                value = (atan2f(y, a->m_20) + 3.1415925f) * 15.915495f;
                break;
            }
            case 10:
                value = (float)ev->m_14;
                break;
            case 11:
                value = (float)g_iFPS;
                break;
            case 12:
                value = (float)ev->m_18;
                break;
            case 13:
                value = (float)ev->m_1c;
                break;
            case 0x58: {
                u8* k = (u8*)m_def->m_14;
                if (Labels()->MissionTarget_IsTargetValid(slot->m_96)) {
                    m_on = 0;
                    value = (float)Labels()->MissionTarget_GetHPS(slot->m_96, *k);
                    if (value == 0.0f)
                        m_on = 1;
                } else {
                    m_on = 1;
                }
            }
            case 0x16:
                if (ev->m_24) {
                    m_2C4 = 1;
                    m_2F4 = 1;
                    m_3B8 = 1;
                    m_324 = 1;
                    m_354 = 1;
                    m_3C5 = 1;
                    m_24 = 1;
                    m_54 = 1;
                    m_changed = 1;
                    value = 0.0f;
                }
                break;
            case 0x3E:
                if (ev->m_25 == 1)
                    m_on = 0;
                else if (ev->m_25 == 0)
                    m_on = 1;
                goto skip;
            case 0x50:
                if (ev->m_2c == 0)
                    goto skip;
                if (ev->m_24) {
                    m_2C4 = 1;
                    m_2F4 = 1;
                    m_3C5 = 1;
                    m_324 = 1;
                    m_3B8 = 1;
                    value = 0.0f;
                }
                m_frame = ev->m_2c;
                break;
            case 0x51:
                if (!ev->m_28)
                    goto skip;
                SetText(ev->m_28);
                break;
            case 0x32:
            case 0x33: {
                u32 id = m_def->m_10;
                RaceView* rv = ((ViewSource*&)Singleton<World_Process>::pSingleton)->m_2c;
                if (!rv)
                    goto skip;
                RaceList* list = rv->m_18;
                if (!list)
                    goto skip;
                u32 i;
                for (i = 0; i < list->m_count; i++) {
                    RaceEntry* e = list->m_items[i];
                    if (e->m_id == id) {
                        entry = e;
                        m_324 = 1;
                        m_3d0 = 1;
                        m_2F4 = 1;
                        m_2C4 = 1;
                        value = entry->m_20;
                        goto found;
                    }
                }
                goto skip;
            found:
                break;
            }
            case 0x5F:
                if (m_def->m_10 < 0x2A)
                    value = (float)(int)slot->m_a8[m_def->m_10];
                else
                    value = 0.0f;
                break;
            case 0x65:
                if (slot->m_C->m_21cu != 100) {
                    m_on = 1;
                    goto skip;
                }
                if (!m_run8)
                    goto skip;
                m_on = 0;
                Singleton<GameSettings_Process>::pSingleton->GetActiveMemoryCardLevelDetails();
                Fn46E2B0(0);
                break;
            case 0x66:
                value = (float)Singleton<GameSettings_Process>::pSingleton->GetCodeVariable(0xD0, 0, 0, 0, 0);
                break;
            case 0x67:
                value = (float)Singleton<GameSettings_Process>::pSingleton->GetCodeVariable(0xCF, 0, 0, 0, 0);
                break;
            case 0x69:
                value = (float)Singleton<GameSettings_Process>::pSingleton->GetCodeVariable(0xD9, 0, 0, 0, 0);
                break;
            case 0x6C: {
                u32 var = m_def->m_10;
                u32 idx;
                if (!slot->GetVar(var, idx))
                    goto skip;
                m_64 = 0;
                if (table && idx < table->m_count)
                    value = (float)table->m_stats[idx].Stat14();
                else
                    value = (float)idx;
                break;
            }
            case 0x6D: {
                u32 var = m_def->m_10;
                u32 idx;
                if (!slot->GetVar(var, idx))
                    goto skip;
                m_64 = 0;
                if (table && idx < table->m_count)
                    value = (float)table->m_stats[idx].Stat18();
                else
                    value = (float)idx;
                break;
            }
            case 0x6E: {
                u32 var = m_def->m_10;
                u32 idx;
                if (!slot->GetVar(var, idx))
                    goto skip;
                value = 0.0f;
                if (table && idx < table->m_count)
                    value = (float)table->m_stats[idx].GetConnectionRating();
                break;
            }
            case 0x34:
            case 0x64:
            case 0x68:
                goto skip;
            default:
                Singleton<InterfaceManager_Process>::pSingleton->MoveObject_Internal_HandleControlInfo(slot, this, (ThingInterfaceInfo*)ev, dt, &value);
                break;
            }
            if (value != 99999.99f) {
                m_354 = 1;
                m_324 = 1;
                m_3B8 = 1;
                m_2F4 = 1;
                m_2C4 = 1;
                dt = value;
                if (numeric && m_state == 5) {
                    if (entry) {
                        if (Singleton<ThingManager_Process>::pSingleton->m_pTriggers) {
                            Labels()->FormatVariable(entry, m_buf);
                            m_64 = 0;
                            m_textLen = (u16)strlen(m_buf);
                        }
                    } else {
                        m_64 = 0;
                        sprintf(m_buf, "%d", (int)value);
                        m_textLen = (u16)strlen(m_buf);
                    }
                }
            }
        }
    skip:;
    }

    if (m_on)
        return;
    if (m_parent && m_parent->m_on)
        return;
    if (slot->m_ival4 == 2 && m_def->m_38 && m_def->m_3c < (int)slot->m_150) {
        u8 v = (u8)slot->m_a8[m_def->m_3c];
        if (m_20a != v)
            SetState(slot, 1, v);
    }

    if (m_state == 1) {
        u16 old = m_frame;
        FrameSel* fs = ((FrameData*)m_data)->m_8;
        u32 i = slot->m_a8[fs->m_var];
        if (i >= fs->m_count)
            i = fs->m_count - 1;
        if (fs->m_10) {
            m_frame = fs->m_frames[i * 2];
        } else {
            ExtractTextureKey(fs, &m_3c8, dt * slot->m_170);
            m_frame = m_3c8;
        }
        if (i != m_250 || old != m_frame) {
            m_250 = i;
            if (fs->m_b) {
                m_2C4 = 1;
                m_2F4 = 1;
                m_3B8 = 1;
                m_324 = 1;
                m_354 = 1;
                m_24 = 1;
                m_54 = 1;
                m_changed = 1;
            }
            if (fs->m_a)
                m_3C5 = 1;
        }
    } else if (m_state == 5) {
        TextData* td = (TextData*)m_data;
        switch (td->m_kind) {
        case 1: {
            SoundSel8* sel = (SoundSel8*)td->m_8;
            if (sel->m_8) {
                u32 i = slot->m_a8[sel->m_var];
                if (i >= sel->m_count)
                    i = sel->m_count - 1;
                if (i != m_250) {
                    m_250 = i;
                    SetText(sel->m_items[i].m_id);
                }
            }
            break;
        }
        case 3:
            if (td->m_var < slot->m_150) {
                FmtP fmt = td->Fmt();
                m_64 = 0;
                switch (*fmt.p) {
                case 0:
                    sprintf(m_buf, "%d", slot->m_a8[td->m_var]);
                    break;
                case 1: {
                    u32 t = slot->m_a8[td->m_var];
                    u32 m = t / 60000;
                    t -= m * 60000;
                    u32 s = t / 1000;
                    t -= s * 1000;
                    sprintf(m_buf, "%.2d:%.2d:%.2d", m, s, t / 10);
                    break;
                }
                case 2: {
                    u32 t = slot->m_a8[td->m_var];
                    u32 m = t / 60000;
                    t -= m * 60000;
                    u32 s = t / 1000;
                    t -= s * 1000;
                    sprintf(m_buf, "%.2d:%.2d:%.3d", m, s, t);
                    break;
                }
                case 3: {
                    u32 t = slot->m_a8[td->m_var];
                    u32 m = t / 60000;
                    t -= m * 60000;
                    u32 s = t / 1000;
                    t -= s * 1000;
                    sprintf(m_buf, "%d:%.2d:%.2d", m, s, t / 10);
                    break;
                }
                case 4: {
                    u32 t = slot->m_a8[td->m_var];
                    u32 m = t / 60000;
                    t -= m * 60000;
                    u32 s = t / 1000;
                    t -= s * 1000;
                    sprintf(m_buf, "%d:%d:%d", m, s, t);
                    break;
                }
                case 5:
                    sprintf(m_buf, "%d", slot->m_a8[td->m_var] / 1000);
                    break;
                }
                m_textLen = (u16)strlen(m_buf);
            }
            break;
        }

        switch (m_21cu) {
        case 0x6A: {
            u32 var = m_def->m_10;
            if (var >= slot->m_150)
                goto shown;
            u32* k = (u32*)m_def->m_14;
            u32 idx = slot->m_a8[var];
            m_64 = 0;
            if (table && idx < table->m_count) {
                Fn46BB20(table->m_stats[idx].Model(), *k, m_width, 1);
                goto shown;
            }
            break;
        }
        case 0x6B: {
            u32 var = m_def->m_10;
            if (var >= slot->m_150)
                goto shown;
            u32* k = (u32*)m_def->m_14;
            u32 idx = slot->m_a8[var];
            m_64 = 0;
            void* model = Singleton<GameSettings_Process>::pSingleton->GetPlayerName(idx);
            if (model) {
                Fn46BB20(model, *k, m_width, 1);
                goto shown;
            }
            break;
        }
        case 0x34: {
            u32 var = m_def->m_10;
            if (var >= slot->m_150)
                goto shown;
            u32 idx = slot->m_a8[var];
            RaceView* rv = ((ViewSource*&)Singleton<World_Process>::pSingleton)->m_2c;
            if (!rv)
                goto shown;
            RaceList* list = rv->m_18;
            if (!list)
                goto shown;
            if (idx >= list->m_8)
                goto shown;
            RaceEntry* e = list->m_c[idx];
            m_64 = 0;
            if (strcmp(e->m_98, "") == 0) {
                if (strcmp(e->m_8c, "") == 0) {
                    m_buf[0] = 0;
                    goto shown;
                }
                sprintf(m_buf, "%s", e->m_8c);
            } else {
                sprintf(m_buf, "%s", e->m_98);
            }
            goto shown;
        }
        case 0x3C: {
            LabelItem* it;
            if (!Labels() || !(it = Labels()->GetMissionDescription(m_def->m_10)))
                goto hide;
            if (m_state == 5) {
                if (it->m_8 && it->m_8->m_0) {
                    m_64 = 0;
                    sprintf(m_buf, "%s", it->m_8->m_0);
                }
            } else if ((m_state == 0 || m_state == 1) && it->m_c) {
                m_frame = (u16)it->m_c;
            }
            goto shown;
        }
        case 0x3D: {
            LabelItem* it;
            if (!Labels() || !(it = Labels()->GetMissionDescription(m_def->m_10)) || !it->m_14)
                goto hide;
            m_64 = 0;
            switch (it->m_14) {
            case 1:
            case 3:
                break;
            default:
                goto shown;
            }
            {
                LabelValue* lv = it->m_10;
                if (lv) {
                switch (lv->m_kind) {
                case 0:
                case 3:
                    sprintf(m_buf, "%d/%d", (int)it->Value()->m_20, (int)it->Value()->m_1c);
                    break;
                case 1:
                    FloatToStr(m_buf, "%.3f", lv->m_20);
                    strcat(m_buf, "%");
                    break;
                case 2: {
                    u32 t = (int)(it->Value()->m_20 * 0.1f);
                    u32 h = t / 360000;
                    u32 m = t / 6000 - h * 60;
                    u32 s = t / 100 - (m + h * 60) * 60;
                    u32 cs = t - (s + (m + h * 60) * 60) * 100;
                    switch (it->Value()->m_fmt->m_1) {
                    case 0:
                        sprintf(m_buf, "%.2d:%.2d", m, s);
                        break;
                    case 1:
                        sprintf(m_buf, "%.2d:%.2d:%.2d", m, s, cs);
                        break;
                    case 2:
                        sprintf(m_buf, "%.2d:%.2d", h, m);
                        break;
                    case 3:
                        sprintf(m_buf, "%.2d:%.2d:%.2d", h, m, s);
                        break;
                    case 4:
                        sprintf(m_buf, "%.2d:%.2d:%.2d:%.2d", h, m, s, cs);
                        break;
                    }
                    break;
                }
                }

                    goto shown;
                }
            }
            break;
        hide:
            m_on = 1;
            goto shown;
        }
        default:
            goto shown;
        }
        m_buf[0] = 0;
    shown:;
    } else if (m_state == 0x10) {
        m_28A = 0;
    }

    if (m_run8->m_color.m_0) {
        ExtractColorKey(&m_run8->m_color, m_298, dt * slot->m_170);
    } else if (m_def->m_curves->m_color.m_0) {
        ExtractColorKey(&m_def->m_curves->m_color, m_298, dt * slot->m_170);
    } else {
        m_rgba[0] = 0xFF;
        m_rgba[1] = 0xFF;
        m_rgba[2] = 0xFF;
        m_rgba[3] = 0xFF;
    }
    if (m_run8->m_pos.m_0) {
        ExtractScaleKey(&m_run8->m_pos, &m_x, dt * slot->m_170);
    } else if (m_def->m_curves->m_pos.m_0) {
        ExtractScaleKey(&m_def->m_curves->m_pos, &m_x, dt * slot->m_170);
    } else {
        if (!m_parent && m_state != 6 && m_def->m_1d != 4) {
            m_x = 320.0f;
            m_y = 240.0f;
        } else {
            m_x = 0.0f;
            m_y = 0.0f;
        }
        m_z = 0.0f;
    }
    if (m_run8->m_rot.m_0) {
        ExtractScaleKey(&m_run8->m_rot, &m_rx, dt * slot->m_170);
    } else if (m_def->m_curves->m_rot.m_0) {
        ExtractScaleKey(&m_def->m_curves->m_rot, &m_rx, dt * slot->m_170);
    } else {
        m_rx = 0.0f;
        m_ry = 0.0f;
        m_rz = 0.0f;
    }
    if (m_run8->m_uv.m_0) {
        ExtractUVKey(&m_run8->m_uv, &m_uv, dt * slot->m_170);
    } else if (m_def->m_curves->m_uv.m_0) {
        ExtractUVKey(&m_def->m_curves->m_uv, &m_uv, dt * slot->m_170);
    } else {
        m_uv.m_u0 = 0.0f;
        m_uv.m_18 = 1.0f;
        m_uv.m_20 = 0.0f;
        m_uv.m_u1 = 1.0f;
        m_uv.m_v0 = 0.0f;
        m_uv.m_1c = 0.0f;
        m_uv.m_24 = 1.0f;
        m_uv.m_v1 = 1.0f;
    }
    if (m_run8->m_size.m_0) {
        ExtractScaleKey(&m_run8->m_size, &m_width, dt * slot->m_170);
    } else if (m_def->m_curves->m_size.m_0) {
        ExtractScaleKey(&m_def->m_curves->m_size, &m_width, dt * slot->m_170);
    } else {
        switch (m_state) {
        case 0:
        case 1: {
            u16 w, h;
            Singleton<Gfx::GFX_Base>::pSingleton->GetTextureSize(m_frame, &w, &h);
            m_width = (m_uv.m_u1 - m_uv.m_u0) * w;
            m_height = (m_uv.m_v1 - m_uv.m_v0) * h;
            break;
        }
        case 6:
            m_width = 0.0f;
            m_height = 0.0f;
            m_2d8 = 0.0f;
            break;
        case 0x11:
        case 0x12:
            m_width = 640.0f;
            m_height = 480.0f;
            m_2d8 = 0.0f;
            break;
        default:
            m_width = 1.0f;
            m_height = 1.0f;
            m_2d8 = 1.0f;
            break;
        }
    }

    u16 oldFrame;
    u8 oldOn;
    if (m_3C5) {
        oldFrame = 0xFFFF;
        oldOn = 0;
    } else {
        oldOn = m_3c4;
        oldFrame = m_3c0;
    }
    EvalFrame_4A2220(m_run8, m_3bc, dt * slot->m_170);
    if (oldFrame != m_3c0 && m_3c0 < m_run8->m_count) {
#if defined(_MSC_VER)
        Singleton<InterfaceManager_Process>::pSingleton->ExecuteActions(slot, m_run8->m_frames[m_3c0].m_action);
#else
        RunActionsN actions = { m_run8->m_frames[m_3c0].m_action.m_count, m_run8->m_frames[m_3c0].m_action.m_ops };
        Singleton<InterfaceManager_Process>::pSingleton->ExecuteActions(slot, (void*)&actions);
#endif
        if (!oldOn && m_3c4 == 1 && m_220) {
            if (m_224) {
                Thing_SoundSequence_Stop(Singleton<ThingManager_Process>::pSingleton, (Thing_Base*)m_224);
                m_224 = 0;
            }
            m_224 = (Thing_Base*)Thing_SoundSequence_Play(Singleton<ThingManager_Process>::pSingleton, (Script_Sound_Sequence*)m_220, 0, 0, (Player_Base*)slot->m_player);
        }
    }

    switch (m_21cu) {
    case 0x57: {
        ArrowData* ad = (ArrowData*)m_def->m_14;
        if (Labels()->MissionTarget_IsTargetValid(slot->m_96)) {
            m_on = 0;
            float ang = Labels()->MissionTarget_GetAngle(slot->m_96);
            float dist = Labels()->MissionTarget_GetDistanceSquared(slot->m_96);
            float f = dist / ad->m_4;
            if (f > 1.0f)
                f = 1.0f;
            else if (f < 0.0f)
                f = 0.0f;
            float a = (dist - ad->m_8) / (ad->m_c - ad->m_8);
            if (a > 1.0f)
                a = 1.0f;
            else if (a < 0.0f)
                a = 0.0f;
            m_rgba[3] = (u8)((float)m_rgba[3] * a);
            switch (m_state) {
            case 0xD: {
                float h = (90.0f - ad->m_0) * (1.0f - f) + ad->m_0;
                m_rx = ang - h;
                m_ry = h + ang;
                break;
            }
            case 5:
                m_64 = 0;
                sprintf(m_buf, "Ang:%0.3f ||Dist:%0.2f", ang, sqrtf(dist));
                break;
            case 0:
            case 1:
                m_rz = m_ry = m_rx = ang;
                break;
            }
            if (Labels()->MissionTarget_IsTargetNew(slot->m_96))
                Reset();
        } else {
            m_on = 1;
        }
        break;
    }
    case 0x3C:
    case 0x3D: {
        LabelItem* it;
        if (Labels() && (it = Labels()->GetMissionDescription(m_def->m_10)) != 0) {
            switch (it->m_14) {
            case 0:
                m_rgba[3] = 0x80;
                break;
            case 1:
                m_rgba[3] = 0xFF;
                break;
            case 3:
                m_rgba[3] = 0;
                break;
            }
        }
        break;
    }
    }

    if (m_state == 6) {
        VarList* vl = (VarList*)m_def->m_18;
        if (vl) {
            u32 n = vl->m_count;
            ScriptTrace("vars %d", &n);
            if (n > 0) {
                InterfaceData* target = Singleton<InterfaceManager_Process>::pSingleton->GetSlot(m_slot);
                if (target != slot) {
                    u32 i = 0;
                    if (i < n) {
                        for (;;) {
                            if (vl->m_items[i].m_fromVar) {
                                if (vl->m_items[i].m_8 < 0x2A)
                                    Singleton<InterfaceManager_Process>::pSingleton->SetVar(target, vl->m_items[i].m_var, slot->m_vars[vl->m_items[i].m_8]);
                            } else {
                                Singleton<InterfaceManager_Process>::pSingleton->SetVar(target, vl->m_items[i].m_var, (int)vl->m_items[i].m_8);
                            }
                            if (++i >= vl->m_count)
                                goto copied;
                        }
                    copied:
                        do { } while (0);
                    }
                }
            }
        }
    }
    if (m_state == 4 && m_3c4 == 1 && m_width != 0.0f)
        Singleton<InterfaceManager_Process>::pSingleton->MoveEmitter(this, slot);
}

// FUNCTION: PMR 0x00473B60 // PSP: InterfaceObject::DrawRadar(InterfaceData*)
void InterfaceObject::DrawRadar(InterfaceData* item)
{
    InterfaceObject* p = item->m_panel;
#if defined(_MSC_VER)
    u32 layer = m_def->m_14;
#else
    u32 layer = (u32)m_def->m_14;
#endif
    float x = p->m_x;
    float y = p->m_y;
    if (p->m_def->m_alignX == 0.0f)
        x -= p->m_w * 0.5f;
    else if (p->m_def->m_alignX == 1.0f)
        x -= p->m_w;
    if (p->m_def->m_alignY == 0.0f)
        y -= p->m_h * 0.5f;
    else if (p->m_def->m_alignY == 1.0f)
        y -= p->m_h;
    ((Interface473B60*&)Singleton<InterfaceManager_Process>::pSingleton)->Place(item, this, layer, x, y);
    item->m_time += (int)g_iDeltaTimeMS;
    SpriteList473B60* list = ((Things473B60*&)Singleton<ThingManager_Process>::pSingleton)->GetThingTypeData(0x129A4AB6);
    if (list) {
        Sprite473B60* items = list->m_items;
        for (u32 i = 0; i < list->m_count; i++) {
            Sprite473B60* s = &items[i];
            if (!s->TestFlag(1) && s->m_visible) {
                if (((Pause473B60*&)Singleton<GameSettings_Process>::pSingleton)->IsGamePaused())
                    s->Move(0);
                u8 a = s->m_217;
                float b = s->m_218;
                Xform473B60* xf = s->TestFlag(2) ? &s->m_local : s->GetXform();
                DrawMapBlip(item, s->m_130, layer, xf->m_pos, x, y, b, a);
            }
        }
    }
}

// FUNCTION: PMR 0x00473D30 // PSP: InterfaceObject::InternRender(InterfaceData*)
void InterfaceObject::InternRender(InterfaceData* ctx)
{
    InterfaceObject* found = 0;
    Vector cam;
    if (m_hidden) {
        if (m_type != 6)
            return;
#if defined(_MSC_VER)
        Script_Ele_Text* f = m_def->m_textDef;
#else
        VarVis* f = (VarVis*)m_def->m_data;
#endif
        if (f->m_4 != 1) {
            if (f->m_4 != 2)
                return;
            u32 k = f->m_5;
            if (ctx->m_150 <= k)
                return;
            if (ctx->m_a8[k] != 1)
                return;
        }
        InterfaceData* s = &Singleton<InterfaceManager_Process>::pSingleton->m_slots[m_244];
        s->m_8f = 0;
        Singleton<InterfaceManager_Process>::pSingleton->RenderInterface(s);
        s->m_8f = 1;
        return;
    }
    if (ctx->m_95)
        return;
    if (m_parent && m_parent->m_hidden)
        return;
    if (!m_3c4) {
        int mode = m_type;
        if (mode == 3)
            m_240 = 0;
        m_324 = 1;
        m_354 = 1;
        m_2F4 = 1;
        m_2C4 = 1;
        m_3B8 = 1;
        if (mode == 1)
            m_3d0 = 1;
        if (m_type == 6)
            Singleton<InterfaceManager_Process>::pSingleton->SetLoadState(&Singleton<InterfaceManager_Process>::pSingleton->m_slots[m_244], 0);
    } else {
        Vector s300(0.0f, 0.0f, 0.0f, 0.0f);
        Vector s330(0.0f, 0.0f, 0.0f, 0.0f);
        Vector s2d0(0.0f, 0.0f, 0.0f, 0.0f);
        bool r300 = false;
        bool r330 = false;
        bool r2d0 = false;
        if (m_238) {
            s300 = m_300;
            r300 = true;
            m_300.x = m_238->m_300.x + m_300.x;
            m_300.y = m_238->m_300.y + m_300.y;
            m_300.z = m_238->m_300.z + m_300.z;
            s330 = m_330v;
            r330 = true;
            m_330v.x = m_238->m_330v.x + m_330v.x;
            m_330v.y = m_238->m_330v.y + m_330v.y;
            m_330v.z = m_238->m_330v.z + m_330v.z;
            s2d0 = m_2d0;
            r2d0 = true;
            m_2d0.x = m_238->m_2d0.x + m_2d0.x;
            m_2d0.y = m_238->m_2d0.y + m_2d0.y;
            m_2d0.z = m_238->m_2d0.z + m_2d0.z;
        }
        if (m_3C5)
            return;
        Thing_Base* o = m_24c;
        if (o) {
            for (u32 i = 0; i < ctx->m_count; i++) {
                if (ctx->m_parts[i].m_21c == 4) {
                    found = &ctx->m_parts[i];
                    break;
                }
            }
            cam = (const Vector&)Singleton<Gfx::GFX_Base>::pSingleton->GetCameraPosition();
            Matrix m;
            if (found) {
                cam.x -= found->m_300.x;
                cam.y -= found->m_300.y;
                cam.z -= found->m_300.z;
                m((found->m_330v.y + m_330v.y) * 0.017453292f, (found->m_330v.x + m_330v.x) * 0.017453292f,
                           (found->m_330v.z + m_330v.z) * 0.017453292f);
            } else
                m(m_330v.y * 0.017453292f, m_330v.x * 0.017453292f, m_330v.z * 0.017453292f);
            InterfaceObject* p = m_238;
            if (p) {
                m.m[3][0] = s300.x + p->m_def->m_alignX + cam.x;
                m.m[3][1] = s300.y + p->m_def->m_alignY + cam.y;
                m.m[3][2] = s300.z + cam.z;
            } else {
                m.m[3][0] = cam.x + m_300.x;
                m.m[3][1] = cam.y + m_300.y;
                m.m[3][2] = cam.z + m_300.z;
            }
            Matrix sc;
            sc.Identity();
            sc.m[0][0] = m_2d0.x;
            sc.m[1][1] = m_2d0.y;
            sc.m[2][2] = m_2d0.z;
            o->GetMatrix()->Multiply(sc, m);
            Matrix* x = o->GetMatrix();
            o->m_rotation.Quaternion_Base::operator=(*x);
            ((u8*)&o->m_thingFlags)[1] |= 0x40;
            o->Draw();
        }
        int t = m_attach;
        if (t == 7) {
            if (ctx->m_radarTarget && ctx->m_radarTarget->m_44)
                DrawRadarBlips(ctx);
        } else if (t == 0x1E)
            DrawMap(ctx, 0);
        else if (t == 0x20)
            DrawMap(ctx, 1);
        else if (t != 4) {
            if (t == 0x26 && ctx->m_panel && Singleton<World_Process>::pSingleton->m_2c)
                DrawRadar(ctx);
            else {
                switch (m_type) {
                case 0xE:
                    if (m_100.m_clip) {
                        m_100.Draw(0);
                        if (m_218) {
                            if (m_211) {
                                if (m_214)
                                    Thing_SoundSequence_Stop(Singleton<ThingManager_Process>::pSingleton, (Thing_Base*)m_214);
                                m_214 = (Thing_Base*)Thing_SoundSequence_Play(Singleton<ThingManager_Process>::pSingleton, (Script_Sound_Sequence*)m_218, 0, 0, ctx->m_player);
                                if (m_211 == 1)
                                    m_211 = 0;
                            }
                            m_218 = 0;
                        }
                    }
                    break;
                case 6:
                    if (m_244 != ctx->m_8d) {
                        InterfaceManager_Process* h = Singleton<InterfaceManager_Process>::pSingleton;
                        h->RenderInterface(h->GetSlot(m_244));
                    }
                    break;
                case 8:
                    DrawDebug(ctx);
                    break;
                case 0:
                case 1:
                case 0x11:
                case 0x12:
                    DrawStandardImage();
                    break;
                case 2:
                    DrawStandardGeometry(ctx);
                    break;
                case 5: {
                    char buf[0x200];
                    u32 n = m_6A;
                    if (!m_70 && n < m_68) {
                        if (m_label.m_text)
                            strncpy(buf, m_label.m_text, n);
                        else
                            strncpy(buf, m_buf, n);
                        buf[n] = 0;
                    } else {
                        if (m_label.m_text)
                            strcpy(buf, m_label.m_text);
                        else
                            strcpy(buf, m_buf);
                        n = 1;
                    }
                    if (n > 0) {
                        Script_Ele_Text* f = m_def->m_textDef;
                        Pos2_3D30 pos;
                        pos.x = 0.0f;
                        pos.y = 0.0f;
                        if (!f->m_2)
                            RenderText(buf, f, m_71, pos, false, f->m_3, 1.0f);
                        else if (!f->m_c->m_0) {
                            Line3D30* l = f->m_c->m_4;
                            if (m_204 == 2 || l->m_1) {
                                switch (f->m_alignX) {
                                case 0:
                                    pos.x = -l->m_10;
                                    break;
                                case 2:
                                    pos.x = l->m_10;
                                    break;
                                }
                                switch (f->m_alignY) {
                                case 0:
                                    pos.y = l->m_14;
                                    break;
                                case 2:
                                    pos.y = -l->m_14;
                                    break;
                                }
                                Glyph3D30* g = l->m_1c;
                                m_color0 = *g->m_1c;
                                RenderText(buf, f, m_72, pos, false, 2, l->m_18);
                                pos.x = 0.0f;
                                pos.y = 0.0f;
                                Vector* c = l->m_20->m_1c;
                                m_color0 = *c;
                                RenderText(buf, f, m_73, pos, false, 5, 1.0f);
                            } else {
                                m_color0 = *l->m_c->m_1c;
                                if (l->m_0) {
                                    pos.x = (float)l->m_4;
                                    pos.y = (float)l->m_8;
                                    RenderText(buf, f, m_71, pos, true, 5, 1.0f);
                                    pos.x = 0.0f;
                                    pos.y = 0.0f;
                                }
                                RenderText(buf, f, m_71, pos, false, 5, 1.0f);
                            }
                        }
                    }
                    break;
                }
                case 4:
                    Singleton<InterfaceManager_Process>::pSingleton->DrawEmitter(this);
                    break;
                case 10:
                    if (Singleton<InterfaceManager_Process>::pSingleton->m_c9489)
                        DrawHelperBox();
                    break;
                case 0xD:
                    DrawPieSlice(ctx);
                    break;
                case 0xF:
                    DrawWindow(ctx);
                    break;
                case 0x10:
                    DrawHelperManager(ctx);
                    break;
                }
            }
        }
        if (r300)
            m_300 = s300;
        if (r330)
            m_330v = s330;
        if (r2d0)
            m_2d0 = s2d0;
    }
    if (Singleton<InterfaceManager_Process>::pSingleton->m_debug) {
        if (m_type == 5 && m_text->m_boxed) {
            Vector r(0.0f, 0.0f, 0.0f, 1.0f);
            float w = m_text->m_w;
            float h = m_text->m_h;
            float hw = w * 0.5f;
            float hh = h * 0.5f;
            r.x = m_300.x - hw - hw * m_def->m_alignX;
            r.y = m_300.y - hh - hh * m_def->m_alignY;
            Singleton<InterfaceManager_Process>::pSingleton->RenderBox(&r, w, h, m_2bc);
        }
        RenderCenterPoints();
    }
    if (Singleton<InterfaceManager_Process>::pSingleton->m_c948a)
        DrawTrajectory();
}

// FUNCTION: PMR 0x00474780 // PSP: InterfaceObject::Render(InterfaceData*)
void InterfaceObject::Render(InterfaceData* ctx)
{
    Vector saved(0.0f, 0.0f, 0.0f, 0.0f);
    if (ctx->m_useOffset)
    {
        saved = m_posVec;
        m_posVec += ctx->m_offset;
    }
    InternRender(ctx);
    if (ctx->m_useOffset)
        m_posVec = saved;
    m_288 = 0;
    m_289 = 0;
}

#if !defined(_MSC_VER)
static_assert(offsetof(Script_Ele_Text, m_font) == 0x18 && offsetof(Script_Ele_Text, m_wrap) == 0x20 && offsetof(Script_Ele_Text, m_18) == 0x28, "Script_Ele_Text");
static_assert(offsetof(Script_Ele_Text_Style, m_font) == 0x10 && offsetof(Script_Ele_Text_Style, m_1c) == 0x28 && offsetof(Script_Ele_Text_Style, m_20) == 0x30
              && sizeof(Script_Ele_Text_Style) == 0x48, "Script_Ele_FontStyle");
static_assert(offsetof(Script_Ele_Text_Link, m_4) == 8, "Script_Ele_FontSet");
static_assert(offsetof(SoundRefs, m_c) == 0x10 && offsetof(SoundRefs, m_1c) == 0x28 && offsetof(SoundRefs, m_20) == 0x30, "Script_Ele_FontStyle (fonts)");
static_assert(offsetof(Kind1Data, m_4) == 8 && offsetof(Kind1Data, m_c) == 0x18, "Script_Ele_Text (Initialize)");
static_assert(offsetof(Kind0Data, m_4) == 8 && offsetof(Kind0Data, m_8) == 0x10, "Script_Ele_Sprite (Initialize: m_texture, m_anim)");
static_assert(offsetof(Kind13Data, m_8) == 0x10 && offsetof(Kind13Data, m_c) == 0x18, "Script_Ele_Pair (Initialize)");
static_assert(offsetof(PartAction, m_30) == 0x60 && offsetof(PartAction, m_34) == 0x68, "Script_Ele_EventTracks (m_30, m_34)");
static_assert(sizeof(PartStep) == 0x18 && offsetof(PartStep, m_action) == 8, "Script_Ele_Event");
static_assert(sizeof(PartTarget) == 0x30 && offsetof(PartTarget, m_8) == 0x10 && offsetof(PartTargets, m_count) == 0x38 && offsetof(PartTargets, m_items) == 0x40,
              "Script_Interface_Triggers / Script_Ele_Button_Info");
static_assert(offsetof(Emit470C20, m_color) == 0x2C && offsetof(Emit470C20, m_color.m_4) == 0x30 && offsetof(Emit470C20, m_size) == 0x38
              && offsetof(Emit470C20, m_size.m_4) == 0x40 && sizeof(Emit470C20) == 0x50, "Script_Ele_Particle");
static_assert(offsetof(EmitDef470C20, m_count) == 0xC && offsetof(EmitDef470C20, m_emits) == 0x10, "Script_Ele_EmitterDef");
static_assert(offsetof(PartFx, m_10) == 0x20 && offsetof(PartFx, m_14) == 0x28 && offsetof(PartFx, m_18) == 0x30 && offsetof(PartFx, m_1c) == 0x38, "Script_Ele_Tracks");
static_assert(offsetof(TextKind, m_10) == 0x10 && offsetof(TextKind, m_18) == 0x18, "Script_Font");
static_assert(sizeof(RunFrame) == 0x18 && offsetof(RunFrame, m_action.m_ops) == 0x10, "Script_Ele_ActionKey (m_opCount, m_ops: the key's Script_Ele_Op actions)");
static_assert(sizeof(ClipRef) == 0x10 && offsetof(ModelData, m_mode) == 0x10 && offsetof(ModelData, m_action) == 0x14
              && offsetof(ModelData, m_action.m_ops) == 0x18 && sizeof(ModelData) == 0x28, "Script_Ele_Model / Script_Ele_ModelClip");
static_assert(offsetof(FrameData, m_8) == offsetof(Kind0Data, m_8) && offsetof(FrameSel, m_var) == 0x1A && offsetof(FrameSel, m_10) == 0x18,
              "Script_Ele_Sprite::m_anim / ShaderAnim (pmr/PackRecords.h: m_10 +0x18, the u16 at +0x1A)");
static_assert(offsetof(VarList, m_4) == 8 && offsetof(VarList, m_count) == 0xC && offsetof(VarList, m_items) == 0x10 && sizeof(VarStep) == 0xC, "Script_Ele_Interface (m_count, m_items: a blob of 0xC-byte steps)");
static_assert(offsetof(VarVis, m_4) == offsetof(VarList, m_4) && offsetof(VarVis, m_5) == offsetof(VarList, m_4) + 1,
              "VarVis (InternRender's hidden kind-6 test): the visibility bytes are VarList::m_4's low two bytes");
static_assert(offsetof(TextData, m_8) == 0x10 && offsetof(SoundSel8, m_items) == 8 && offsetof(SoundSel8, m_8) == 0x10 && sizeof(SoundRef) == 0x10,
              "Script_Ele_Text::m_list (Script_Ele_TextList / Script_Ele_TextEntry)");
static_assert(offsetof(InterfaceObject, m_60) == offsetof(InterfaceObject, m_label.m_src) && offsetof(InterfaceObject, m_64) == offsetof(InterfaceObject, m_label.m_text)
              && offsetof(InterfaceObject, m_len) == offsetof(InterfaceObject, m_label.m_shown) && offsetof(InterfaceObject, m_textLen) == offsetof(InterfaceObject, m_label.m_len)
              && offsetof(InterfaceObject, m_textTime) == offsetof(InterfaceObject, m_label.m_speed) && offsetof(InterfaceObject, m_70) == offsetof(InterfaceObject, m_label.m_wrap)
              && offsetof(InterfaceObject, m_71) == offsetof(InterfaceObject, m_label.m_wrap) + 1 && offsetof(InterfaceObject, m_textures) == offsetof(InterfaceObject, m_71),
              "InterfaceObject's text label views");
static_assert(offsetof(InterfaceObject::FontLine, m_font) == offsetof(InterfaceObject, m_71)
              && offsetof(InterfaceObject::FontLine, m_buf) == offsetof(InterfaceObject, m_buf), "InterfaceObject::FontLine");
#endif

#if !defined(_MSC_VER)
static_assert(sizeof(IconThing) == PMR_SIZEOF_Thing_RadarBlip && __builtin_offsetof(IconThing, m_info) == 0x178 && __builtin_offsetof(IconThing, m_x) == 0x230
              && __builtin_offsetof(IconThing, m_nearFrame) == 0x265 && __builtin_offsetof(IconThing, m_visible) == 0x26C && __builtin_offsetof(IconPool, m_count) == 0x32
              && sizeof(Sprite473B60) == PMR_SIZEOF_Thing_RadarBlip && __builtin_offsetof(Sprite473B60, m_local) == 0x120 && __builtin_offsetof(Sprite473B60, m_130) == 0x178
              && __builtin_offsetof(Sprite473B60, m_217) == 0x267 && __builtin_offsetof(Sprite473B60, m_visible) == 0x26D && __builtin_offsetof(SpriteList473B60, m_count) == 0x32,
              "InterfaceObject.cpp: Thing_RadarBlip views");
#endif
