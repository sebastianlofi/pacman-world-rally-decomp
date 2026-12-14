#include "pmr/types.h"
#include "pmr/RandomNumberGenerator.h"
#include <stdlib.h>

extern "C" long __cdecl time(long* t);

#if !defined(_MSC_VER)
static unsigned int s_holdrand = 1;
static void pmr_srand(unsigned int seed) { s_holdrand = seed; }
static int pmr_rand() { s_holdrand = s_holdrand * 214013u + 2531011u; return (int)((s_holdrand >> 16) & 0x7FFF); }
#define srand pmr_srand
#define rand pmr_rand
#endif

class Vector
{
public:
    float x, y, z;
};

#if defined(_MSC_VER)
class Vector_Base : public Vector
#else
class alignas(16) Vector_Base : public Vector
#endif
{
public:
    float w;
    Vector_Base& operator=(const Vector_Base& o);
};
#if !defined(_MSC_VER)
static_assert(sizeof(Vector_Base) == 0x10 && __builtin_offsetof(Vector_Base, w) == 0xC, "Vector_Base: the random vector table's 16-byte entries");
#endif

// GLOBAL: PMR 0x00818D60
RandomNumberGenerator g_randomNumberGenerator;

// FUNCTION: PMR 0x0049D2F0 // PSP: RandomNumberGenerator_GetRandomFloat
float RandomNumberGenerator_GetRandomFloat(float lo, float hi)
{
    if (++g_randomNumberGenerator.m_floatIndex >= 0x400)
        g_randomNumberGenerator.m_floatIndex = 0;
    return (hi - lo) * g_randomNumberGenerator.m_floats[g_randomNumberGenerator.m_floatIndex] + lo;
}

// FUNCTION: PMR 0x0049D320 // PSP: RandomAdd
float RandomAdd(float base, float range)
{
    if (++g_randomNumberGenerator.m_floatIndex >= 0x400)
        g_randomNumberGenerator.m_floatIndex = 0;
    return range * g_randomNumberGenerator.m_floats[g_randomNumberGenerator.m_floatIndex] + base;
}

// FUNCTION: PMR 0x0049D350 // PSP: RandomAdd_s32
int RandomAdd_s32(int base, int range)
{
    if (++g_randomNumberGenerator.m_floatIndex >= 0x400)
        g_randomNumberGenerator.m_floatIndex = 0;
    return (int)(range * g_randomNumberGenerator.m_floats[g_randomNumberGenerator.m_floatIndex]) + base;
}

// FUNCTION: PMR 0x0049D3A0 // PSP: RandomDirVar
float RandomDirVar(float centre, float spread)
{
    if (++g_randomNumberGenerator.m_floatIndex >= 0x400)
        g_randomNumberGenerator.m_floatIndex = 0;
    return (spread + spread) * g_randomNumberGenerator.m_floats[g_randomNumberGenerator.m_floatIndex] + (centre - spread);
}

// FUNCTION: PMR 0x0049D3E0 // PSP: RandomDirVar_s32
int RandomDirVar_s32(int centre, int spread)
{
    if (++g_randomNumberGenerator.m_floatIndex >= 0x400)
        g_randomNumberGenerator.m_floatIndex = 0;
    return (int)((spread + spread) * g_randomNumberGenerator.m_floats[g_randomNumberGenerator.m_floatIndex] + (centre - spread));
}

// FUNCTION: PMR 0x0049D440 // PSP: RandomArraySelection
int RandomArraySelection(u32 n)
{
    if (++g_randomNumberGenerator.m_floatIndex >= 0x400)
        g_randomNumberGenerator.m_floatIndex = 0;
    return (int)(n * g_randomNumberGenerator.m_floats[g_randomNumberGenerator.m_floatIndex]);
}

// Seed the random tables: 256 random rotation bases and 1024 floats in [0, 1).
struct Vec3f49D4A0 { float x, y, z; };
struct Row49D4A0 { Vec3f49D4A0 v; float w; };
struct Basis49D4A0 { Row49D4A0 r[3]; };
class CQuat49D4A0
{
public:
    float x, y, z, w;
    CQuat49D4A0& SetAxisAngle(const Vec3f49D4A0& axis, float angle);
};
class __declspec(align(16)) CQuatA49D4A0 : public CQuat49D4A0
{
public:
    CQuatA49D4A0(const Vec3f49D4A0& axis, float angle) { SetAxisAngle(axis, angle); }
};
#if defined(_MSC_VER)
class Matrix_Base
#else
class alignas(16) Matrix_Base
#endif
{
public:
    Row49D4A0 r[4];
    void FromQuaternion_(const CQuat49D4A0& q, float s);
};
class __declspec(align(16)) CMatrixA49D4A0 : public Matrix_Base
{
public:
    CMatrixA49D4A0(const CQuat49D4A0& q) { FromQuaternion_(q, 1.0f); }
};
struct __declspec(align(16)) Vec3A49D4A0 : Vec3f49D4A0 {};

// FUNCTION: PMR 0x0049D4A0 // PSP: RandomNumberGenerator_Init
void RandomNumberGenerator_Init()
{
#if defined(_MSC_VER)
    srand(time(0));
#else
    srand((unsigned int)time(0));
#endif
    for (u32 i = 0; i < 256; i++)
    {
        Vec3A49D4A0 axis;
        axis.x = (float)((rand() & 0xFF) - 127);
        axis.y = (float)((rand() & 0xFF) - 127);
        axis.z = (float)((rand() & 0xFF) - 127);
        CQuatA49D4A0 q(axis, rand() * 9.5873795e-05f);
        CMatrixA49D4A0 m(q);
        g_randomNumberGenerator.m_matrices[i].m_rows[0].x = m.r[0].v.x;
        g_randomNumberGenerator.m_matrices[i].m_rows[0].y = m.r[0].v.y;
        g_randomNumberGenerator.m_matrices[i].m_rows[0].z = m.r[0].v.z;
        g_randomNumberGenerator.m_matrices[i].m_rows[1].x = m.r[1].v.x;
        g_randomNumberGenerator.m_matrices[i].m_rows[1].y = m.r[1].v.y;
        g_randomNumberGenerator.m_matrices[i].m_rows[1].z = m.r[1].v.z;
        g_randomNumberGenerator.m_matrices[i].m_rows[2].x = m.r[2].v.x;
        g_randomNumberGenerator.m_matrices[i].m_rows[2].y = m.r[2].v.y;
        g_randomNumberGenerator.m_matrices[i].m_rows[2].z = m.r[2].v.z;
    }
    g_randomNumberGenerator.m_matrixIndex = 0;
    g_randomNumberGenerator.m_3004 = 0;
    g_randomNumberGenerator.m_floatIndex = 0;
    for (u32 j = 0; j < 0x400; j++)
        g_randomNumberGenerator.m_floats[j] = rand() * (1.0f / 32768.0f);
}

struct Row49D600 { float x, y, z, w; };
struct Mtx49D600 { Row49D600 m_rows[4]; };

// FUNCTION: PMR 0x0049D600 // PSP: RandomNumberGenerator_GetRandomSubMatrix
void RandomNumberGenerator_GetRandomSubMatrix(Mtx49D600* out)
{
    const RandomNumberGenerator::Row* rows = g_randomNumberGenerator.m_matrices[0].m_rows;
    int i = g_randomNumberGenerator.m_matrixIndex * 3;
    out->m_rows[0].x = rows[i].x;
    {
        const float* s = &rows[i].x;
        out->m_rows[0].y = s[1];
        out->m_rows[0].z = s[2];
    }
    i++;
    out->m_rows[1].x = rows[i].x;
    {
        const float* s = &rows[i].x;
        out->m_rows[1].y = s[1];
        out->m_rows[1].z = s[2];
    }
    i++;
    out->m_rows[2].x = rows[i].x;
    {
        const float* s = &rows[i].x;
        out->m_rows[2].y = s[1];
        out->m_rows[2].z = s[2];
    }
    g_randomNumberGenerator.m_matrixIndex++;
    if (g_randomNumberGenerator.m_matrixIndex >= 0x100)
        g_randomNumberGenerator.m_matrixIndex = 0;
}

// FUNCTION: PMR 0x0049D690 // PSP: RandomNumberGenerator_GetRandomVector
void RandomNumberGenerator_GetRandomVector(Vector_Base* out)
{
    if (++g_randomNumberGenerator.m_floatIndex >= 0x400)
        g_randomNumberGenerator.m_floatIndex = 0;
    *out = *((Vector_Base*)g_randomNumberGenerator.m_matrices
             - (int)(g_randomNumberGenerator.m_floats[g_randomNumberGenerator.m_floatIndex] * -768.0f));
}

// FUNCTION: PMR 0x0049D700 // PSP: RandomNumberGenerator_GetRandomInteger
int RandomNumberGenerator_GetRandomInteger(int lo, int hi)
{
    if (++g_randomNumberGenerator.m_floatIndex >= 0x400)
        g_randomNumberGenerator.m_floatIndex = 0;
    return (int)((hi - lo) * g_randomNumberGenerator.m_floats[g_randomNumberGenerator.m_floatIndex]) + lo;
}

struct __declspec(align(16)) Vec3A49D760 { float x, y, z; };
class CQuat49D760 { public: void SetAxisAngle(const Vec3A49D760& axis, float angle); };

// FUNCTION: PMR 0x0049D760 // PSP: RandomNumberGenerator_GetRandomQuaternion
void RandomNumberGenerator_GetRandomQuaternion(CQuat49D760* out)
{
    if (++g_randomNumberGenerator.m_floatIndex >= 0x400)
        g_randomNumberGenerator.m_floatIndex = 0;
    float angle = g_randomNumberGenerator.m_floats[g_randomNumberGenerator.m_floatIndex] * 6.283185f;
    Vec3A49D760 axis;
    RandomNumberGenerator_GetRandomVector((Vector_Base*)&axis);
    out->SetAxisAngle(axis, angle);
}
