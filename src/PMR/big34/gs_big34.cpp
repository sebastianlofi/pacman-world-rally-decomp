#include "pmr/types.h"
#include "pmr/CritterLayout.h"
#include "pmr/VSlots.h"
#include "pmr/Color.h"
#include "pmr/GFX_Base.h"
#include "pmr/Thing_SoundSequence.h"
#include "pmr/math_util.h"
#include <string.h>
#include <math.h>
#include "pmr/Singleton.h"
#include "pmr/GameSettings_Process.h"
#include "pmr/ThingManager_Process.h"

class Plane;

#if defined(_MSC_VER)
struct RECT { long left, top, right, bottom; };
#else
struct RECT { int left, top, right, bottom; };
#endif
struct DEVMODEA {
    char dmDeviceName[32];
    u16 dmSpecVersion;
    u16 dmDriverVersion;
    u16 dmSize;
    u16 dmDriverExtra;
    u32 dmFields;
    u8 pad2c[0x10];
    char dmFormName[32];
    u8 pad5c[0x0C];
    u32 dmBitsPerPel;
    u32 dmPelsWidth;
    u32 dmPelsHeight;
    u32 dmDisplayFlags;
    u32 dmDisplayFrequency;
    u8 pad7c[0x20];
};
struct PIXELFORMATDESCRIPTOR {
    u16 nSize; u16 nVersion; u32 dwFlags;
    u8 iPixelType, cColorBits, cRedBits, cRedShift, cGreenBits, cGreenShift, cBlueBits, cBlueShift;
    u8 cAlphaBits, cAlphaShift, cAccumBits, cAccumRedBits, cAccumGreenBits, cAccumBlueBits, cAccumAlphaBits;
    u8 cDepthBits, cStencilBits, cAuxBuffers, iLayerType, bReserved;
    u32 dwLayerMask, dwVisibleMask, dwDamageMask;
};
PMR_SIZE(DEVMODEA, 0x9C);
PMR_SIZE(PIXELFORMATDESCRIPTOR, 0x28);

extern "C" __declspec(dllimport) int __stdcall EnumDisplaySettingsA(const char* dev, u32 mode, DEVMODEA* dm);
extern "C" __declspec(dllimport) long __stdcall ChangeDisplaySettingsA(DEVMODEA* mode, u32 flags);
extern "C" __declspec(dllimport) int __stdcall MessageBoxA(void* wnd, const char* text, const char* caption, u32 type);
extern "C" __declspec(dllimport) int __stdcall SetRect(RECT* r, int l, int t, int ri, int b);
extern "C" __declspec(dllimport) int __stdcall AdjustWindowRect(RECT* r, u32 style, int menu);
extern "C" __declspec(dllimport) void* __stdcall CreateWindowExA(u32 exStyle, const char* cls, const char* name, u32 style,
                                                                int x, int y, int w, int h, void* parent, void* menu,
                                                                void* inst, void* param);
extern "C" __declspec(dllimport) void* __stdcall GetDC(void* wnd);
extern "C" __declspec(dllimport) int __stdcall ReleaseDC(void* wnd, void* dc);
extern "C" __declspec(dllimport) int __stdcall ChoosePixelFormat(void* dc, const PIXELFORMATDESCRIPTOR* pfd);
extern "C" __declspec(dllimport) int __stdcall SetPixelFormat(void* dc, int fmt, const PIXELFORMATDESCRIPTOR* pfd);
extern "C" __declspec(dllimport) void* __stdcall wglCreateContext(void* dc);
extern "C" __declspec(dllimport) int __stdcall wglMakeCurrent(void* dc, void* rc);
extern "C" __declspec(dllimport) void __stdcall glShadeModel(u32 mode);
extern "C" __declspec(dllimport) void __stdcall glClearColor(float r, float g, float b, float a);
extern "C" __declspec(dllimport) void __stdcall glClearDepth(double d);
extern "C" __declspec(dllimport) void __stdcall glEnable(u32 cap);
extern "C" __declspec(dllimport) void __stdcall glDepthFunc(u32 f);
extern "C" __declspec(dllimport) void __stdcall glMatrixMode(u32 m);
extern "C" __declspec(dllimport) void __stdcall glPixelStorei(u32 p, int v);
extern "C" __declspec(dllimport) void __stdcall glHint(u32 t, u32 m);
extern "C" __declspec(dllimport) void __stdcall glViewport(int x, int y, int w, int h);

struct QuadVtx { float x, y, u, v; };

extern "C" __declspec(dllimport) void* __stdcall GetDesktopWindow();
extern "C" __declspec(dllimport) int __stdcall GetDeviceCaps(void* dc, int index);
extern "C" __declspec(dllimport) int __stdcall DestroyWindow(void* wnd);
extern "C" __declspec(dllimport) void __stdcall Sleep(u32 ms);
struct MSG { char raw[0x1C]; };
extern "C" __declspec(dllimport) int __stdcall PeekMessageA(MSG* msg, void* wnd, u32 min, u32 max, u32 remove);
extern "C" __declspec(dllimport) int __stdcall wglDeleteContext(void* rc);
typedef int (__stdcall *WglProc)();
extern "C" __declspec(dllimport) WglProc __stdcall wglGetProcAddress(const char* name);
extern "C" __declspec(dllimport) const u8* __stdcall glGetString(u32 name);
extern "C" __declspec(dllimport) void __stdcall glGetFloatv(u32 pname, float* v);
extern "C" __declspec(dllimport) void __stdcall glGetIntegerv(u32 pname, int* v);

class GameSettings_Process;

class __declspec(align(16)) Vector_2
{
public:
    float x, y, z, w;
    Vector_2& operator=(const Vector_2& o);
    void Normalize();
    void Scale(float s);
    void TransformOrientation(const Vector_2& v, const void* xf);
    float LengthSq();
};
struct Xform8070 { u8 pad0[0x30]; Vector_2 m_pos; };

struct Target8070
{
    u32 m_count;
    u32* m_ids;
    u8 pad8[0x1C - 0x8];
    u8 m_1c, m_1d, m_1e;
    u8 pad1f;
    u8 m_20;
};
struct Obj8070
{
    virtual void V0(); virtual void V1(); virtual void V2();
    virtual Vector_2* GetPos();
    void* GetData();
};
struct Thing8070 { u8 pad0[PMR_VIEW_SIZE(0x44, 0x68)]; Obj8070* m_44; };   // a Player_Base (m_thing)
class Vector_3;
class Collisions_Process
{
public:
    u8 RayHitsTerrain_Aux3(const Vector_2* from, const Vector_2* dir, float* t, void* hit);
    u8 RayHitsObjects_Aux(u32 filter, const Vector_2* from, const Vector_2* dir, float* t, void* hit);
    u8 RayHitsTerrainAndObjects(u32 filter, const Vector_2* from, const Vector_2* dir, float* t, void* hit, int a, int b);
    bool IsTargetInLineOfSight(const Vector_3* from, const Vector_3* to, int a, int b);
};
class Volumes_Process { public: __w64 int IsPointWithinVolumesOfType(const Vector_2* pos, u32 id); };
struct Stats8070 { virtual void V0(); virtual u8 HasA(u32 id, int a, int b); virtual u8 HasB(u32 id, int a, int b);
    virtual void V3(); virtual float Get(u32 id); };
struct Owner8070 { virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void V3(); virtual void V4();
    virtual void V5(); virtual Stats8070* Stats(); };

struct Spec8070
{
    u8 m_result;
    u8 pad1[PMR_VIEW_SIZE(0x3, 0x7)];
    Target8070* m_target;
    Obj8070* m_obj;
    void* m_C;
    float m_10;
    float m_14;
    u8 pad18[PMR_VIEW_SIZE(0x1C, 0x20)];
    u16 m_34;
    u8 pad36[PMR_VIEW_SIZE(0xA, 0x16)];
    Spec8070& operator=(const Spec8070& o);
};
#if !defined(_MSC_VER)
inline Spec8070& Spec8070::operator=(const Spec8070& o) { __builtin_memcpy((void*)this, &o, sizeof(*this)); return *this; }
#endif
struct __declspec(align(16)) SpecA8070 : Spec8070 {};
struct Behaviour8070;
struct SpecOwner8070 : Spec8070
{
    u8 pad40[0x270 - 0x40];
    Behaviour8070* m_270;
};

struct CmpData8070 { u8 m_op; u8 pad1[3]; float m_value; };
struct TargetData8070 { u8 m_flags; u8 pad1[3]; Target8070* m_target; };
struct StatData8070 { u32 m_id; float m_value; };
struct QueryArgs8070 { u8 m_varA; u8 m_varB; u8 pad2[2]; int m_a; int m_b; };
struct QueryCode8070 { u32 m_code; QueryArgs8070* m_args; };
struct QueryData8070 { QueryCode8070* m_q; u8 m_op; u8 pad5[3]; float m_value; };
struct RayData8070 { Vector_2 m_dir; float m_len; u8 m_zone; u8 m_world; u8 m_invert; };
struct VarDef8070 { u8 m_type; u8 pad1[PMR_VIEW_SIZE(0x17, 0x1F)]; };
struct PMR_VIEW_ALIGN16 Hit8070 { float m_f[PMR_SIZEOF_CollisionInfo / 4]; };
struct Def8070 { u8 pad0[PMR_VIEW_SIZE(0x18, 0x28)]; VarDef8070* m_vars; };

struct Cond8070 { u8 m_op; u8 m_arg; u8 pad2[PMR_VIEW_SIZE(2, 0x6)]; void* m_data; };
struct Behaviour8070 { u32 m_count; Cond8070* m_conds; };

class Thing_Critter
{
public:
    virtual void V0(); virtual void V1();
    virtual Xform8070* GetXform();
    virtual void V3();
    virtual void V4();
    virtual void V5();
    virtual void V6();
    virtual void V7();
    virtual void V8();
#if !defined(_MSC_VER)
    virtual ~Thing_Critter();
#endif
    virtual void V9();
    virtual void V10();
    virtual void V11();
    virtual void V12();
    virtual void V13();
    virtual void V14();
    virtual void V15();
    virtual void V16();
    virtual void V17();
    virtual void V18();
    virtual void V19();
    virtual void V20();
    virtual void V21();
    virtual void V22();
    virtual void V23();
    virtual void V24();
    virtual void V25();
    virtual void V26();
    virtual void V27();
    virtual void V28();
    virtual void V29();
    virtual int V30();
    u8 pad4[PMR_CPAD(0x4, 0x18)];
    ThingManager_Process* m_world;
    u8 pad1C[PMR_CPAD(0x1C, 0x28)];
    Owner8070* m_28;
    u8 pad2C[PMR_CPAD(0x2C, 0x170)];
    Spec8070 m_target;
    u8 pad1B0[PMR_CPAD(0x1B0, 0x4A0)];
    float m_vars[10];
    Def8070* m_def;
    u8 pad4CC[0x4D0 - 0x4CC];
    u32 m_flags;
    u8 pad4D4[0x4D8 - 0x4D4];
    u32 m_4d8;
    u32 m_4dc;
    u32 m_4e0;
    u8 pad4E4[0x504 - 0x4E4];
    float m_504;
    u8 pad508[PMR_CPAD(0x508, 0x518)];
    Obj8070* m_518;
    u8 pad51C[0x520 - 0x51C];
    u8 m_state;
    u8 pad521[PMR_CPAD(0x521, 0x590)];
    s16 m_590;
    u8 m_592;
    u8 pad593;
    Obj8070* m_594;
    Collisions_Process* Coll() { return m_world->m_pCollisions; }
    GameSettings_Process* Rules() { return m_world->m_pGameSettings; }
    Volumes_Process* Zones() { return m_world->m_pVolumes; }
    u8 TestConditionStat(float a, float b, u8 op);
    u8 EvaluateTarget(void* a, Spec8070* spec, Spec8070* out, bool store);
    u8 Check495560(SpecOwner8070* t, Spec8070* found);
    u8 EvaluateState(Behaviour8070* b, SpecOwner8070* t);
};

// FUNCTION: PMR 0x00498070 // PSP: Thing_Critter::EvaluateState(Script_Cr_State*, Critter_StateData*)
u8 Thing_Critter::EvaluateState(Behaviour8070* b, SpecOwner8070* t)
{
    Cond8070* conds = b->m_conds;
    u32 n = b->m_count;
    SpecA8070 found;
    SpecA8070 s;
    found.m_result = 0;
    u8 r = 1;
    for (u32 i = 0; i < n; i++) {
        if (!r)
            break;
        void* data = conds[i].m_data;
        switch (conds[i].m_op) {
        case 0: {
            TargetData8070* d = (TargetData8070*)data;
            r = 0;
            if (d->m_flags & 8) {
                switch (m_590) {
                case 1:
                    if (m_592) {
                        m_594 = 0;
#if defined(_MSC_VER)
                        Thing8070* th = (Thing8070*)Rules()->GetCodeVariable(10, 0, 0, 0, 0);
#else
                        // code variable 10: the race leader's Player* (written by Players_Process_PMR::Heartbeat)
                        Thing8070* th = (Thing8070*)Rules()->GetCodeVariablePtr(10);
#endif
                        if (th && th->m_44)
                            m_594 = th->m_44;
                    }
                }
                if (m_594) {
                            s.m_result = 1;
                    s.m_10 = 0.0f;
                    s.m_14 = 0.0f;
                    s.m_C = (u8*)m_594->GetData() + 0x30;
                    s.m_target = d->m_target;
                    s.m_obj = m_594;
                    r = EvaluateTarget(d->m_target, &s, &found, true);
                    if (r)
                        break;
                }
            }
            if (m_518 && (d->m_flags & 1)) {
                    s.m_result = 1;
                s.m_10 = 0.0f;
                s.m_14 = 0.0f;
                s.m_C = (u8*)m_518->GetData() + 0x30;
                s.m_target = d->m_target;
                s.m_obj = m_518;
                r = EvaluateTarget(d->m_target, &s, &found, true);
                if (r)
                    break;
            }
            if (d->m_flags & 2) {
                r = 0;
                if (t->m_result) {
                    if (d->m_target->m_count == t->m_target->m_count && d->m_target->m_1d == t->m_target->m_1d && d->m_target->m_1c == t->m_target->m_1c
                        && d->m_target->m_20 == t->m_target->m_20 && d->m_target->m_1e == t->m_target->m_1e) {
                        for (u32 k = 0; k < d->m_target->m_count; k++) {
                            u32 j = 0;
                            if (j >= t->m_target->m_count)
                                goto skip;
                            u32 id = d->m_target->m_ids[k * PMR_VIEW_SIZE(2, 4)];
                            u32* p = t->m_target->m_ids;
                            do {
                                if (*p == id)
                                    goto found;
                                j++;
                                p += PMR_VIEW_SIZE(2, 4);
                            } while (j < t->m_target->m_count);
                            goto skip;
                        found:;
                        }
                        r = EvaluateTarget(d->m_target, t, &found, b == t->m_270 && d->m_target == t->m_target);
                        if (r)
                            break;
                    }
                }
            }
        skip:
            if (d->m_flags & 4)
                r = EvaluateTarget(d->m_target, 0, &found, false);
            break;
        }
        case 1: {
            CmpData8070* d = (CmpData8070*)data;
            r = TestConditionStat(m_vars[conds[i].m_arg], d->m_value, d->m_op);
            break;
        }
        case 13: {
            QueryData8070* d = (QueryData8070*)data;
            QueryArgs8070* q = d->m_q->m_args;
            r = 1;
            u32 a;
            if (!q->m_varA || q->m_a >= 10) {
                a = q->m_a;
            } else {
                a = (int)m_vars[q->m_a];
                if (a <= 0 && (m_def->m_vars[q->m_a].m_type == 3 || m_def->m_vars[q->m_a].m_type == 8))
                    r = 0;
            }
            u32 bb;
            if (!q->m_varB || q->m_b >= 10) {
                bb = q->m_b;
            } else {
                bb = (int)m_vars[q->m_b];
                if (bb <= 0 && (m_def->m_vars[q->m_b].m_type == 3 || m_def->m_vars[q->m_b].m_type == 8)) {
                    r = 0;
                    break;
                }
            }
            if (r == 1) {
                float f = (float)Rules()->GetCodeVariable(d->m_q->m_code, a, 0, bb, 0);
                r = TestConditionStat(f, d->m_value, d->m_op);
            }
            break;
        }
        case 2: {
            CmpData8070* d = (CmpData8070*)data;
            r = TestConditionStat((float)V30(), d->m_value, d->m_op);
            break;
        }
        case 3: {
            CmpData8070* d = (CmpData8070*)data;
            if (m_target.m_result && m_target.m_target && m_target.m_target->m_20 && m_target.m_14 < 50.0f
                && m_target.m_obj) {
                float v = d->m_value;
                r = TestConditionStat(m_target.m_obj->GetPos()->LengthSq(), v * v, d->m_op);
            } else {
                r = TestConditionStat(m_504, d->m_value, d->m_op);
            }
            break;
        }
        case 4: {
            CmpData8070* d = (CmpData8070*)data;
            if ((m_flags & 1) && TestConditionStat((float)m_4dc, d->m_value, d->m_op))
                r = 1;
            else
                r = 0;
            break;
        }
        case 5: {
            CmpData8070* d = (CmpData8070*)data;
            if (((u8)~m_flags & 1) && TestConditionStat((float)m_4d8, d->m_value, d->m_op))
                r = 1;
            else
                r = 0;
            continue;
        }
        case 6: {
            CmpData8070* d = (CmpData8070*)data;
            r = TestConditionStat((float)m_4e0, d->m_value, d->m_op);
            break;
        }
        case 7:
            r = (u8)(m_flags >> 3) & 1;
            break;
        case 8:
            r = (u8)(m_flags >> 4) & 1;
            break;
        case 10:
            if (m_state != *(u8*)data)
                r = 0;
            break;
        case 9: {
            RayData8070* d = (RayData8070*)data;
            float hitT = 1.0f;
            Vector_2 dir;
            u8 hitR;
            Hit8070 hit;
            dir.TransformOrientation(d->m_dir, GetXform());
            dir.Normalize();
            dir.Scale(d->m_len);
            if (d->m_world) {
                u32 f = m_world->GetDOMMaskDefault(1);
                if (d->m_zone)
                    hitR = Coll()->RayHitsTerrainAndObjects(f, &GetXform()->m_pos, &dir, &hitT, &hit, 0, 0);
                else
                    hitR = Coll()->RayHitsObjects_Aux(f, &GetXform()->m_pos, &dir, &hitT, &hit);
            } else {
                Vector_2 from;
                from = GetXform()->m_pos;
                from.y += 1.0f;
                if (dir.x != 0.0f || dir.y != 0.0f || dir.z != 0.0f)
                    hitR = Coll()->RayHitsTerrain_Aux3(&from, &dir, &hitT, &hit);
                else
                    hitR = 0;
            }
            if (hitR)
                r = d->m_invert == 0;
            else
                r = d->m_invert;
            break;
        }
        case 11:
            r = Zones()->IsPointWithinVolumesOfType(&GetXform()->m_pos, *(u32*)data) != 0;
            break;
        case 12:
            r = Check495560(t, &found);
            break;
        case 14: {
            StatData8070* d = (StatData8070*)data;
            r = 0;
            if (m_28) {
                u8 c = m_28->Stats()->HasB(d->m_id, 0, 0);
                r = 0;
                if (c && (!m_target.m_result || !m_target.m_target->m_20 || m_target.m_34 == 0))
                    r = 1;
            }
            break;
        }
        case 15: {
            StatData8070* d = (StatData8070*)data;
            r = 0;
            if (m_28) {
                u8 c = m_28->Stats()->HasA(d->m_id, 0, 0);
                r = 0;
                if (c && (!m_target.m_result || !m_target.m_target->m_20 || m_target.m_34 == 0))
                    r = 1;
            }
            break;
        }
        case 16: {
            StatData8070* d = (StatData8070*)data;
            r = 0;
            if (m_28) {
                float f = m_28->Stats()->Get(d->m_id);
                u8 c = TestConditionStat(f, d->m_value, (u8)d->m_id);
                r = 0;
                if (c && (!m_target.m_result || !m_target.m_target->m_20 || m_target.m_34 == 0))
                    r = 1;
            }
            break;
        }
        }
    }
    if (r)
        static_cast<Spec8070&>(*t) = found;
    return r;
}

class __declspec(align(16)) Vector_3
{
public:
    float x, y, z, w;
    Vector_3& operator=(const Vector_3& o);
    void Normalize();
    void SetDiff(const Vector_3* a, const Vector_3* b);
    void Cross(const Vector_3* a, const Vector_3* b);
    void Flatten(const Vector_3* v, const Vector_3* n);
    float Distance(const Plane& plane) const;
};
#if defined(_MSC_VER)
struct Matrix
#else
struct alignas(16) Matrix
#endif
{
    Vector_3 m_0;
    Vector_3 m_10;
    Vector_3 m_20;
    Vector_3 m_pos;
    void Set(const Matrix* m);
    void FromQuaternion_(const Vector_3* q, float s);
};
extern "C" float DotProduct(const Vector_3* a, const Vector_3* b);
extern "C" float RandomAdd(float lo, float hi);
extern "C" int RandomAdd_s32(int lo, int hi);
extern "C" float RandomDirVar(float centre, float spread);
extern "C" int RandomArraySelection(u32 n);

struct Query8D90
{
    void* m_obj;
    void* m_pos;
    float m_8;
    float m_C;
    bool m_10;
    u32 m_14;
    char m_18[8];
};
struct Obj8D90 { Matrix* GetMatrix(); };
#if defined(_MSC_VER)
struct Action8D90 { u32 m_count; };
#else
struct alignas(8) Action8D90 { u32 m_count; };
#endif
struct Anim8D90;
struct Step8D90
{
    u8 pad0[PMR_VIEW_SIZE(4, 0x8)];
    u32 m_4;
#if defined(_MSC_VER) && !defined(__clang__)
    u32* m_8;
#else
    Anim8D90** m_8;
#endif
    u8 m_c;
    u8 padD;
    u8 m_e;
    u8 padF;
    int* m_10;
    int m_14;
    float m_18, m_1c;
    u8 pad20[PMR_VIEW_SIZE(0x2A - 0x20, 0x16)];
    u8 m_2a;
    u8 pad2B[0x30 - 0x2B];
    float m_30;
    float* m_34;
    u8 pad38[0x3D - 0x38];
    u8 m_3d;
    u8 pad3E[0x40 - 0x3E];
    float m_40;
    Action8D90 m_44;
    u8 pad48[PMR_VIEW_SIZE(0x4C - 0x48, 8)];
    int* m_4c;
};
struct Steps8D90
{
    u8 pad0[PMR_VIEW_SIZE(0xC, 0x18)];
    int m_c, m_10;
    u8 pad14[PMR_VIEW_SIZE(0x18 - 0x14, 0x8)];
    u8 m_18;
    u8 pad19[3];
    u32 m_1c;
    Step8D90* m_20;
};
struct BoneRef8D90 { u8 pad0[2]; u16 m_2; u8 pad4[0x24 - 4]; };
struct Def8D90
{
    u8 pad0[2];
    u8 m_2;
    u8 pad3[PMR_VIEW_SIZE(0x98 - 3, 0xDD)];
    u8 m_98;
    u8 pad99[PMR_VIEW_SIZE(0xA8 - 0x99, 0x17)];
    BoneRef8D90* m_a8;
};
struct Anim8D90 { u8 pad0[PMR_VIEW_SIZE(0x24, 0x48)]; float m_24; };
struct Bones8D90 { Matrix* m_mats; };
struct Track8D90
{
    u8 m_0;
    u8 pad1[0x20 - 1];
    float m_20;
    float m_24;
    u8 pad28[PMR_VIEW_SIZE(0x28, 0x48)];
};
struct Vel8D90 { float x, y, z; };

class Thing_Critter_2
{
public:
    virtual void V0(); virtual void V1();
    virtual Matrix* GetXform();
    virtual Vel8D90* GetVel();
    virtual void V4();
    virtual void V5();
    virtual void V6();
    virtual void V7();
    virtual void V8();
#if !defined(_MSC_VER)
    virtual ~Thing_Critter_2();
#endif
    virtual void V9();
    virtual void VA();
    virtual void VB();
    virtual void VC();
    virtual void VD();
    virtual void VE();
    virtual void VF();
    virtual void V10();
    virtual void V11();
    virtual void V12();
    virtual void V13();
    virtual void V14();
    virtual void V15();
    virtual void V16();
    virtual void V17();
    virtual void V18();
    virtual void V19();
    virtual void V1A();
    virtual void V1B();
    virtual void V1C();
    virtual void V1D();
    virtual int Health();
    virtual void V1F();
    virtual void V20();
    virtual void V21();
    virtual void V22();
    virtual void V23();
    virtual void V24();
    virtual void V25();
    virtual void V26();
    virtual void V27();
    virtual void V28();
    virtual void V29();
    virtual void V2A();
    virtual void V2B();
    virtual void V2C();
    virtual void V2D();
    virtual void V2E();
    virtual void V2F();
    virtual void V30();
    virtual void V31();
    virtual void V32();
    virtual void V33();
    virtual void V34();
    virtual void V35();
    virtual void V36();
    virtual void V37();
    virtual void V38();
    virtual void V39();
    virtual void V3A();
    virtual void V3B();
    virtual void V3C();
    virtual void V3D();
    virtual void V3E();
    virtual void V3F();
    virtual void V40();
    virtual void V41();
    virtual void V42();
    virtual void V43();
    virtual void V44();
    virtual void V45();
    virtual void V46();
    virtual void V47();
    virtual void V48();
    virtual void V49();
    virtual void V4A();
    virtual void V4B();
    virtual void V4C();
    virtual void V4D();
    virtual void V4E();
    virtual void V4F();
    virtual void V50();
#if !defined(_MSC_VER)
    virtual bool IsOfType(u32 id); virtual u32 GetTypeID();
#endif
    virtual void V51();
    virtual void V52();
    virtual void V53();
    virtual void V54();
    virtual void V55();
    virtual int MoveMode();
    PMR_CVGAP16 u8 pad10[PMR_CPAD(0x10, 0x18)];
    ThingManager_Process* m_18;
    u8 pad1c[PMR_CPAD(0x1C, 0x34)];
    u32 m_34;
    u8 pad38[PMR_CPAD(0x38, 0x140)];
    Vector_3 m_140;
    Vector_3 m_150;
    Vector_3 m_160;
    u8 m_170;
    u8 pad171[PMR_CPAD(0x171, 0x174)];
    __w64 unsigned int m_174;
    Obj8D90* m_178;
    Vector_3* m_17c;
    float m_180;
    float m_184;
    u8 pad188[PMR_CPAD(0x188, 0x1C0)];
    Anim8D90* m_1c0;
    u8 pad1c4;
    u8 m_1c5;
    u8 pad1c6[PMR_CPAD(0x1C6, 0x1C8)];
    Bones8D90* m_1c8;
    u8 pad1cc[PMR_CPAD(0x1CC, 0x2C4)];
    Track8D90 m_tracks[1];
    u8 pad314[PMR_CPAD(0x314, 0x360)];
    u8 m_360[PMR_CPAD(0x360, 0x3D0)];
    s16 m_3d0;
    s16 m_3d2;
    float m_3d4;
    u8 pad3d8[0x3E0 - 0x3D8];
    Steps8D90* m_3e0;
    Step8D90* m_step;
    u32 m_3e8;
    u32 m_3ec;
    int m_3f0;
    int m_3f4;
    u8 pad3f8[0x400 - 0x3F8];
    int m_400;
    u8 m_404;
    u8 pad405;
    u8 m_406;
    u8 pad407;
    u32 m_408;
    int m_40c;
    u8 pad410[PMR_CPAD(0x410, 0x4A0)];
    float m_vars[10];
    Def8D90* m_4c8;
    u8 pad4cc[4];
    u32 m_4d0;
    u8 pad4d4[0x4F8 - 0x4D4];
    float m_4f8;
    u8 pad4fc[4];
    float m_500;
    float m_504;
    float m_508;
    float m_50c;
    float m_510;
    float m_514;
    u8 pad518[PMR_CPAD(0x518, 0x520)];
    u8 m_state;
    u8 pad521[0x544 - 0x521];
    float m_544;
    float m_548;
    u8 pad54c[0x558 - 0x54C];
    float m_558;
    bool Flag(int bit) { return ((u8)(m_4d0 >> bit) & 1) != 0; }
    void FindValidState();
#if defined(_MSC_VER) && !defined(__clang__)
    void MotionStateInit(u32 a);
#else
    void MotionStateInit(Anim8D90* a);
#endif
    void RunAction(Action8D90* a);
    void Think();
    __forceinline void MakeQuery(Query8D90& q)
    {
        memset(&q, 0, sizeof(q));
        q.m_14 = 0;
        q.m_10 = (m_4d0 >> 3) & 1;
        u8 st = m_state;
        if (st == 3 || (st > 4 && st <= 6))
            q.m_8 = m_544;
        else
            q.m_8 = 0.0f;
        q.m_C = m_544;
        q.m_pos = &m_140;
        q.m_obj = this;
    }
};
#if defined(_MSC_VER)
PMR_OFFSET(Thing_Critter_2, m_18, 0x18);
#endif
PMR_OFFSET(Thing_Critter_2, m_140, 0x140);
PMR_OFFSET(Thing_Critter_2, m_1c8, 0x1C8);
PMR_OFFSET(Thing_Critter_2, m_tracks, 0x2C4);
PMR_OFFSET(Thing_Critter_2, m_3d0, 0x3D0);
PMR_OFFSET(Thing_Critter_2, m_404, 0x404);
PMR_OFFSET(Thing_Critter_2, m_4c8, 0x4C8);
PMR_OFFSET(Thing_Critter_2, m_514, 0x514);
PMR_OFFSET(Thing_Critter_2, m_558, 0x558);

// FUNCTION: PMR 0x00498D90 // PSP: Thing_Critter::Think()
void Thing_Critter_2::Think()
{
    Vector_3 pos;
    float e;
    float d;
    bool held = false;
    if (m_4c8->m_2 || Flag(12))
        m_4d0 |= 0x200;
    if (m_step) {
        switch (m_step->m_3d) {
        case 1:
            if (m_514 != 0.0f || (Flag(7) && Flag(6)))
                held = true;
            else
                held = false;
            break;
        case 2:
            held = m_3ec > 0;
            m_4d0 |= 0x200;
            break;
        case 3:
            if (!Flag(12) && m_400 > 0)
                held = true;
            else
                held = false;
            break;
        case 0:
            m_4d0 |= 0x200;
            held = true;
            break;
        }
    }
    u32 f = m_4d0;
    if ((u8)(f >> 9) & 1) {
        if (!((u8)(f >> 8) & 1)) {
            if (held)
                goto done;
            if (!m_3e0->m_18 || m_3e8 >= m_3e0->m_1c)
                goto events;
            goto next;
        }
events:
        m_4d0 = f & ~0x80;
        FindValidState();
        if (!held) {
next:
            if (m_3e8 < m_3e0->m_1c) {
                m_step = &m_3e0->m_20[m_3e8];
                m_406 = (u8)m_3e8;
                m_3e8++;
                switch (m_step->m_3d) {
                case 3:
                    m_400 = RandomAdd_s32(m_step->m_4c[0], m_step->m_4c[1]);
                    break;
                case 2:
                    m_3ec = RandomAdd_s32(m_step->m_4c[0], m_step->m_4c[1]);
                    break;
                }
                if (m_1c0) {
                    m_558 = m_1c0->m_24;
                    if (m_step)
                        m_558 = RandomAdd(m_step->m_18, m_step->m_1c) * m_558;
                }
                if (MoveMode() == 4 && m_step->m_34)
                    m_514 = RandomDirVar(m_step->m_34[0], m_step->m_34[1]);
                u32 n = m_step->m_4;
                if (n) {
                    switch (m_step->m_c) {
                    case 0:
                        if (m_3e0->m_1c > 1 || m_40c <= m_548) {
                            m_408 = (u8)RandomArraySelection(n);
                            if (m_408 >= m_step->m_4)
                                m_408 = m_step->m_4 - 1;
                            m_40c = RandomAdd_s32(m_step->m_10[0], m_step->m_10[1]);
                        }
                        break;
                    case 3:
                        if (m_3e0->m_1c > 1) {
                            m_408 = (u8)RandomArraySelection(n);
                            if (m_408 >= m_step->m_4)
                                m_408 = m_step->m_4 - 1;
                        }
                        break;
                    case 1:
                        m_408 = m_34;
                        break;
                    case 2:
                        m_408 = (int)m_vars[m_step->m_14];
                        break;
                    }
#if defined(_MSC_VER) && !defined(__clang__)
                    u32 a = m_step->m_8[m_408];
                    if (a && a != (u32)m_1c0)
#else
                    Anim8D90* a = m_step->m_8[m_408];
                    if (a && a != m_1c0)
#endif
                        MotionStateInit(a);
                }
                if (m_step->m_e & 1) {
                    m_504 = 0.0f;
                    GetVel()->z = 0.0f;
                    GetVel()->y = 0.0f;
                    GetVel()->x = 0.0f;
                }
                if (m_step->m_e & 2)
                    m_50c = 0.0f;
                Action8D90* act = &m_step->m_44;
                if (act->m_count > 0)
                    RunAction(act);
            }
        }
done:
        m_4d0 &= ~0x300;
    }
    if (Health() <= 0)
        goto end;
    if (!m_step)
        goto bones;
    if (m_170) {
        Query8D90 q;
        Matrix xf;
        if (m_4c8->m_98 && MoveMode() == 1) {
            if (m_3f4 == 0) {
                pos = GetXform()->m_pos;
                pos.x += GetXform()->m_10.x * m_544;
                pos.y += GetXform()->m_10.y * m_544;
                pos.z += GetXform()->m_10.z * m_544;
                if (m_184 < 25000.0f && m_18->m_pCollisions && m_18->m_pCollisions->IsTargetInLineOfSight(&pos, m_17c, 1, 0)) {
                    m_3d0 = 0;
                    m_3d2 = -1;
                } else {
                    MakeQuery(q);
                    m_18->UpdateNavPath((ThingTargetData*)&q, (Vector*)m_17c, (ThingNavPath*)m_360, 1, 1);
                }
                m_3f4 = RandomAdd_s32(500, 750);
            } else if (m_3d0 <= m_3d2) {
                MakeQuery(q);
                m_18->UpdateNavPath((ThingTargetData*)&q, (Vector*)m_17c, (ThingNavPath*)m_360, 0, 0);
                if (m_3d0 > m_3d2)
                    m_3f4 = 0;
            }
        }
        m_508 = m_step->m_30 * m_4f8;
        if (m_3d0 <= m_3d2) {
            if (m_3d4 < 0.0f) {
                m_510 = -(m_step->m_40 * m_500);
                m_514 = -m_3d4;
            } else if (m_3d4 > 0.0f) {
                m_510 = m_step->m_40 * m_500;
                m_514 = m_3d4;
            } else
                goto zero;
            goto bones;
        }
        switch (MoveMode()) {
        case 0:
            goto zero;
        case 1:
            if (m_180 < 0.0f) {
                m_510 = -(m_step->m_40 * m_500);
                m_514 = -m_180;
            } else if (m_180 > 0.0f) {
                m_510 = m_step->m_40 * m_500;
                m_514 = m_180;
            } else
                goto zero;
            break;
        case 2:
            if (m_180 > 0.0f) {
                if (!(m_180 < 180.0f))
                    goto zero;
                m_510 = -(m_step->m_40 * m_500);
                m_514 = 180.0f - m_180;
            } else {
                if (!(m_180 > -180.0f))
                    goto zero;
                m_510 = m_step->m_40 * m_500;
                m_514 = -180.0f - m_180;
            }
            break;
        case 3: {
            if (m_178) {
                xf.Set(m_178->GetMatrix());
            } else {
                if (!m_174 || m_17c != &m_140)
                    break;
                xf.FromQuaternion_(&m_150, 1.0f);
            }
            MakeQuery(q);
            pos.x = xf.m_20.x + GetXform()->m_pos.x;
            pos.y = xf.m_20.y + GetXform()->m_pos.y;
            pos.z = xf.m_20.z + GetXform()->m_pos.z;
            m_18->VerifyTargetRangeAndAngle((ThingTargetData*)&q, (Vector*)&pos, 0, 0, &e, &d);
            if (d < 0.0f) {
                m_510 = -(m_step->m_40 * m_500);
                m_514 = -d;
            } else if (d > 0.0f) {
                m_510 = m_step->m_40 * m_500;
                m_514 = d;
            } else {
                m_510 = 0.0f;
                m_514 = 0.0f;
            }
            if (m_state == 3 || m_state == 5 || m_state == 6) {
                m_4d0 |= 0xC0;
                m_160 = xf.m_10;
                m_514 = 0.0f;
                m_510 = 0.0f;
            }
            break;
        }
        case 4:
            if (m_514 < 0.0f)
                m_510 = -(m_step->m_40 * m_500);
            else if (m_514 > 0.0f)
                m_510 = m_step->m_40 * m_500;
            else
                goto zero510;
            break;
        case 5:
            if (m_178) {
                MakeQuery(q);
                xf.Set(m_178->GetMatrix());
                pos.x = GetXform()->m_pos.x - xf.m_20.x;
                pos.y = GetXform()->m_pos.y - xf.m_20.y;
                pos.z = GetXform()->m_pos.z - xf.m_20.z;
                m_18->VerifyTargetRangeAndAngle((ThingTargetData*)&q, (Vector*)&pos, 0, 0, &e, &d);
                if (d < 0.0f) {
                    m_510 = -(m_step->m_40 * m_500);
                    m_514 = -d;
                } else if (d > 0.0f) {
                    m_510 = m_step->m_40 * m_500;
                    m_514 = d;
                } else {
                    m_510 = 0.0f;
                    m_514 = 0.0f;
                }
                if (m_state == 3 || m_state == 5 || m_state == 6) {
                    m_4d0 |= 0xC0;
                    m_160 = xf.m_10;
                    goto zero;
                }
            }
            break;
        }
    } else {
        int mm = MoveMode();
        if (mm != 0 && mm != 4) {
            m_508 = m_step->m_30 * m_4f8;
            goto zero;
        }
        m_508 = m_step->m_30 * m_4f8;
        if (!m_step->m_2a)
            m_514 = 0.0f;
        if (m_514 < 0.0f)
            m_510 = -(m_step->m_40 * m_500);
        else if (m_514 > 0.0f)
            m_510 = m_step->m_40 * m_500;
        else
            goto zero510;
        goto bones;
    }
    goto bones;
zero:
    m_514 = 0.0f;
zero510:
    m_510 = 0.0f;
bones:
    if (m_1c0 && m_404 > 0 && m_170) {
        for (int i = 0; i < m_404; i++) {
            Track8D90* t = &m_tracks[i];
            float* ang = &t->m_20;
            int k = i;
            if (t->m_0 && m_18->m_pMotions) {
                float sv = *ang;
                u32 b = m_4c8->m_a8[k].m_2;
                Matrix* bm = 0;
                if (m_1c8 && b < m_1c5)
                    bm = &m_1c8->m_mats[b];
                Vector_3 d;
                d.SetDiff(m_17c, &bm->m_pos);
                Vector_3 dir;
                dir.Flatten(&d, &bm->m_10);
                dir.Normalize();
                float c = DotProduct(&bm->m_20, &dir);
                if (c > 1.0f)
                    c = 1.0f;
                else if (c < -1.0f)
                    c = -1.0f;
                float a = SafeAcos(c) * 57.295776f;
                Vector_3 cr;
                cr.Cross(&bm->m_20, &dir);
                if (cr.Distance((const Plane&)bm->m_10) < 0.0f)
                    a = -a;
                while (a > 180.0f)
                    a -= 360.0f;
                while (a < -180.0f)
                    a += 360.0f;
                ang[1] = a;
                if (a < 45.0f && a > -45.0f) {
                    dir.Flatten(&d, &bm->m_0);
                    dir.Normalize();
                    c = DotProduct(&bm->m_20, &dir);
                    if (c > 1.0f)
                        c = 1.0f;
                    else if (c < -1.0f)
                        c = -1.0f;
                    a = SafeAcos(c) * 57.295776f;
                    cr.Cross(&bm->m_20, &dir);
                    if (cr.Distance((const Plane&)bm->m_0) < 0.0f)
                        a = -a;
                } else {
                    a = -sv;
                }
                *ang = a;
            }
        }
    }
end:
    m_3f0 = RandomAdd_s32(m_3e0->m_c, m_3e0->m_10);
}

PMR_COFFSET(Thing_Critter, m_target, 0x170); PMR_COFFSET(Thing_Critter, m_4e0, 0x4E0); PMR_COFFSET(Thing_Critter, m_594, 0x594);
PMR_COFFSET(Thing_Critter_2, m_140, 0x140); PMR_COFFSET(Thing_Critter_2, m_3f0, 0x3F0); PMR_COFFSET(Thing_Critter_2, m_558, 0x558);
#if !defined(_MSC_VER)
static_assert(sizeof(Spec8070) == 0x60, "Spec8070 is a ThingTarget (agents/d3v_things.h)");
#endif
