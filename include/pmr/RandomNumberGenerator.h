#ifndef PMR_RANDOMNUMBERGENERATOR_H
#define PMR_RANDOMNUMBERGENERATOR_H

#include "pmr/types.h"

struct __declspec(align(16)) RandomNumberGenerator
{
    struct Row { float x, y, z, w; };
    struct Basis { Row m_rows[3]; };

    Basis m_matrices[256];
    u32 m_matrixIndex;
    u32 m_3004;
    u32 m_floatIndex;
    float m_floats[0x400];
};

extern "C" RandomNumberGenerator g_randomNumberGenerator;

extern "C"
{
    float RandomNumberGenerator_GetRandomFloat(float lo, float hi);
    float RandomAdd(float base, float range);
    int RandomAdd_s32(int base, int range);
    float RandomDirVar(float centre, float spread);
    int RandomDirVar_s32(int centre, int spread);
    int RandomArraySelection(u32 n);
    void RandomNumberGenerator_Init();
    int RandomNumberGenerator_GetRandomInteger(int lo, int hi);
}

#endif
