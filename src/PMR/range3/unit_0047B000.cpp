#include "pmr/types.h"
#include "pmr/Memory.h"
#include "pmr/TimeHandler.h"
#include "pmr/RandomNumberGenerator.h"
#include <math.h>
#include "pmr/Singleton.h"
#include "pmr/InputDevice.h"
#include "pmr/ViewSize.h"

#if defined(_MSC_VER)
class Vector
#else
class alignas(16) Vector
#endif
{
public:
    float x, y, z;
#if !defined(_MSC_VER)
    Vector() {}
#endif
    float PlaneDistance(const struct CPlane& p);
    void operator+=(const Vector& o);
    void SetAddScaled(const Vector& a, const Vector& b, float s);
    void ScaleAdd(const Vector& v, float s);
    void SetScaled(const Vector& v, float s);
    void operator*=(float s);
    void Flatten(const Vector& n);
    void SetSum(const Vector& a, const Vector& b);
    void SetDiff(const Vector& a, const Vector& b);
    void Mul(const Vector& a, const Vector& b);
    void SetMin(const Vector& a, const Vector& b);
    void SetMax(const Vector& a, const Vector& b);
    void SetCross(const Vector& a, const Vector& b);
    void SetRotated(const Vector& v, const class Matrix_Base_2& m);
    void SetRotatedT_47A190(const Vector& v, const class Matrix_Base_2& m);
    void Normalize();
};

class CVec4 : public Vector
{
public:
    float w;
    CVec4() {}
    CVec4(float x_, float y_, float z_, float w_);
    CVec4& operator=(const CVec4& o);
    void SetTransformed(const Vector& v, const class Matrix_Base_2& m);
    void BuildBasis(struct CBasis47B950* out, const CVec4& up);
};

struct CPlane
{
    Vector n;
    float d;
};

class C476840
{
public:
    u8 data[PMR_SIZEOF_InputManagerPC];
    C476840(__w64 unsigned int a);
};
extern void* g_mainHwnd;

// FUNCTION: PMR 0x0047C6A0
bool Create_47C6A0()
{
    new C476840((__w64 unsigned int)g_mainHwnd);
    return true;
}

class Matrix_Base_2
{
public:
    float m[4][4];
    void Set(const Matrix_Base_2& o);
    void Transpose3x3(const Matrix_Base_2& o);
    void Multiply3x3(const Matrix_Base_2& a, const Matrix_Base_2& b);
    bool Invert(const Matrix_Base_2& o);
};

int RoundToInt_479460(float f);

// FUNCTION: PMR 0x00476540 // PSP: IO::InputDevice::LookupAxisValue(unsigned short) const
u16 IO::InputDevice::LookupAxisValue(u16 v) const
{
    if (m_axisTable && m_axisCount)
        return m_axisTable[(u16)RoundToInt_479460(((m_axisCount - 1) * (1.0f / 65535.0f)) * v)];
    return v;
}

struct __declspec(align(16)) CVec4A : public CVec4
{
    CVec4A() {}
    CVec4A(float x_, float y_, float z_, float w_) : CVec4(x_, y_, z_, w_) {}
    CVec4A& operator=(const CVec4& o) { CVec4::operator=(o); return *this; }
};

struct Matrix16c { float m[16]; };
class CMatSet49EA60 { public: void Set(const Matrix16c& m); };

struct __declspec(align(16)) Entry49EA60
{
    CVec4 m_0;
    CVec4 m_10;
    u8 pad20[0x50 - 0x20];
    CMatSet49EA60 m_50;
    u8 pad51[0x90 - 0x51];
};

#define PMR_SOUND_LISTENER Entry49EA60
#include "pmr/SoundManager.h"

// FUNCTION: PMR 0x0049EA60 // PSP: SoundManager::SetSoundListener(unsigned int, AudioParam, const Vector*)
void SoundManager::SetSoundListener(int i, int type, const void* value)
{
    switch (type)
    {
    case 5:
        m_listeners[i].m_0 = *(const CVec4*)value;
        break;
    case 6:
        m_listeners[i].m_10 = *(const CVec4*)value;
        break;
    case 7:
        m_listeners[i].m_50.Set(*(const Matrix16c*)value);
        break;
    }
}

struct SystemTime47C710
{
    u16 wYear, wMonth, wDayOfWeek, wDay, wHour, wMinute, wSecond, wMilliseconds;
};
extern "C" __declspec(dllimport) void __stdcall GetSystemTime(SystemTime47C710* t);

// FUNCTION: PMR 0x0047C710 // PSP: GetSystemTime(unsigned int*, unsigned int*, unsigned int*, unsigned int*, unsigned int*, unsigned int*, unsigned int*)
void GetSystemTime(u32* year, u32* month, u32* day, u32* hour, u32* minute, u32* second,
                        u32* ms)
{
    SystemTime47C710 t;
    GetSystemTime(&t);
    if (year)
        *year = t.wYear;
    if (month)
        *month = t.wMonth;
    if (day)
        *day = t.wDay;
    if (hour)
        *hour = t.wHour;
    if (minute)
        *minute = t.wMinute;
    if (second)
        *second = t.wSecond;
    if (ms)
        *ms = t.wMilliseconds;
}

extern "C" __declspec(dllimport) int __stdcall QueryPerformanceCounter(__int64* count);

struct HINSTANCE__;
struct HWND__;
struct WndClassEx47CE70
{
    u32 cbSize;
    u32 style;
    long (__stdcall* lpfnWndProc)(HWND__*, u32, u32, long);
    int cbClsExtra;
    int cbWndExtra;
    HINSTANCE__* hInstance;
    void* hIcon;
    void* hCursor;
    void* hbrBackground;
    const char* lpszMenuName;
    const char* lpszClassName;
    void* hIconSm;
};
extern "C" __declspec(dllimport) void* __stdcall LoadIconA(HINSTANCE__* inst, const char* name);
extern "C" __declspec(dllimport) void* __stdcall LoadCursorA(HINSTANCE__* inst, const char* name);
extern "C" __declspec(dllimport) void* __stdcall GetStockObject(int obj);
extern "C" __declspec(dllimport) u16 __stdcall RegisterClassExA(const WndClassEx47CE70* wc);
long __stdcall WndProc_47CBC0(HWND__* wnd, u32 msg, u32 wParam, long lParam);
// GLOBAL: PMR 0x0080E09C
HINSTANCE__* g_hInstance;
extern char g_windowTitle[];

// FUNCTION: PMR 0x0047CE70
int RegisterWindowClass_47CE70()
{
    int ok = 1;
    WndClassEx47CE70 wc;
    wc.cbSize = sizeof(wc);
    wc.style = 0x20;    // CS_OWNDC
    wc.lpfnWndProc = WndProc_47CBC0;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = g_hInstance;
    wc.hIcon = LoadIconA(g_hInstance, (const char*)0x72);
    wc.hCursor = LoadCursorA(0, (const char*)0x7F00);   // IDC_ARROW
    wc.hbrBackground = GetStockObject(4);               // BLACK_BRUSH
    wc.lpszMenuName = 0;
    wc.lpszClassName = g_windowTitle;
    wc.hIconSm = LoadIconA(g_hInstance, (const char*)0x72);
    if (!RegisterClassExA(&wc))
        ok = 0;
    return ok;
}

// Oriented box from a local AABB and a transform: centre, the eight corners, half extents and the
// axes (pointers into the matrix rows).
struct Box474840 { CVec4 m_min; CVec4 m_max; };
struct Mat474840 { CVec4 m_rows[3]; CVec4 m_pos; };
struct OBB474840
{
    CVec4 m_center;
    CVec4 m_corners[8];
    float m_half[3];
    u8 pad9C[4];
    const CVec4* m_axis[3];
    u8 padAC[PMR_VIEW_SIZE(0xCC - 0xAC, 0x24)];
    u32 m_CC;
};

// FUNCTION: PMR 0x00474840 // PSP: BuildOOB_(const Collisions_Process*, const BoundingBox*, const Matrix*, CollisionLib::OBox*)
extern "C" void BuildOOB_(void* self, const Box474840* box, const Mat474840* m, OBB474840* out)
{
    out->m_half[0] = (box->m_max.z - box->m_min.z) * 0.5f;
    out->m_half[1] = (box->m_max.x - box->m_min.x) * 0.5f;
    out->m_half[2] = (box->m_max.y - box->m_min.y) * 0.5f;
    out->m_axis[0] = &m->m_rows[2];
    out->m_axis[1] = &m->m_rows[0];
    out->m_axis[2] = &m->m_rows[1];
    CVec4A c;
    c.SetSum(box->m_min, box->m_max);
    c *= 0.5f;
    out->m_center.SetScaled(m->m_rows[2], c.z);
    out->m_center.ScaleAdd(m->m_rows[0], c.x);
    out->m_center.ScaleAdd(m->m_rows[1], c.y);
    out->m_center += m->m_pos;
    CVec4A t1;
    t1.SetScaled(*out->m_axis[0], out->m_half[0]);
    CVec4A a;
    a.SetSum(out->m_center, t1);
    CVec4A b;
    b.SetDiff(out->m_center, t1);
    CVec4A t2;
    t2.SetScaled(*out->m_axis[2], out->m_half[2]);
    CVec4A c1, c2, c3, c4;
    c1.SetSum(a, t2);
    c2.SetDiff(a, t2);
    c3.SetSum(b, t2);
    c4.SetDiff(b, t2);
    CVec4A t3;
    t3.SetScaled(*out->m_axis[1], out->m_half[1]);
    out->m_corners[0].SetSum(c1, t3);
    out->m_corners[1].SetDiff(c1, t3);
    out->m_corners[2].SetDiff(c2, t3);
    out->m_corners[3].SetSum(c2, t3);
    out->m_corners[4].SetSum(c3, t3);
    out->m_corners[5].SetDiff(c3, t3);
    out->m_corners[6].SetDiff(c4, t3);
    out->m_corners[7].SetSum(c4, t3);
    out->m_CC = 0;
}

void* operator new(size_t size, const char* file, int line);
#if defined(_MSC_VER)
#endif
