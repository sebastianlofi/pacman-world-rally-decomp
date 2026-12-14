#include "pmr/types.h"
#include "pmr/SoundManager.h"

struct Vec4_49DFF0 { float x, y, z, w; };
struct IntParam_49DFF0 { int v; };        // integer parameter value, copied whole

struct Channel49DFF0
{
    Vec4_49DFF0 m_pos;
    Vec4_49DFF0 m_vel;
    float m_20;
    float m_24;
    int m_sample;
    int m_2C;
    int m_loops;
    float m_34;
    float m_38;
    u8 pad3C[0x50 - 0x3C];
    u8 m_50;
    u8 pad51[0x60 - 0x51];
};

extern "C" char SampleLoops_4AD4D1(int sample);

inline Channel49DFF0* SoundManager::Channels() { return m_params; }

// FUNCTION: PMR 0x0049DFF0 // PSP: SoundManager::SetSoundSource(int, AudioParam, void*)
void SoundManager::SetSoundSource(int voice, int param, const void* value)
{
    switch (param) {
    case 5:
        Channels()[voice].m_pos = *(const Vec4_49DFF0*)value;
        return;
    case 6:
        m_params[voice].m_vel = *(const Vec4_49DFF0*)value;
        return;
    case 0:
        m_params[voice].m_24 = *(const float*)value;
        return;
    case 1:
        m_params[voice].m_20 = *(const float*)value;
        return;
    case 8:
        m_params[voice].m_sample = *(const int*)value;
        if (int s = m_params[voice].m_sample)
            m_params[voice].m_loops = SampleLoops_4AD4D1(s);
        break;
    case 2:
        m_params[voice].m_34 = *(const float*)value;
        return;
    case 3:
        m_params[voice].m_38 = *(const float*)value;
        return;
    case 12:
        {
            IntParam_49DFF0 p = *(const IntParam_49DFF0*)value;
            m_params[voice].m_50 = (u8)p.v;
        }
        return;
    }
}
