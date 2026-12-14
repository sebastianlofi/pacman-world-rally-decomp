#include "pmr/types.h"
#include "pmr/Matrix.h"
#include "pmr/Plane.h"
#include "pmr/math_util.h"

extern "C" bool FloatsEqual(float a, float b, float eps);

int Sound_PlaySample(u32 sample, int a, int b, int vol, int freq, int group, u8 flag);
void AudioLib_ReleaseVoice(u32 channel);
int AudioLib_SetVoiceState(u32 channel, int cmd);
bool AudioLib_SetVoiceVolume(u32 channel, int volume);
bool AudioLib_SetVoicePosition(u32 channel, int pan, int k);
bool Sound_SetParam(u32 channel, int value);

struct SndListener
{
    Vector m_pos;
    Vector m_10, m_20, m_30, m_40;
    Matrix m_xform;
};
struct SoundVoice
{
    Vector m_pos;
    u8 pad10[0x10];
    float m_pitch;
    float m_volume;
    u32 m_sample;
    int m_handle;
    u32 m_used;
    float m_minDist;
    float m_maxDist;
    float m_freq;
    float m_vol;
    int m_pan;
    int m_level;
    u8 m_4C, m_4D, m_4E, m_group, m_priority;
    u8 pad51[0x0F];
};
typedef SoundVoice SndVoice;
#define PMR_SOUND_LISTENER SndListener
#include "pmr/SoundManager.h"

// FUNCTION: PMR 0x0049EC00 // PSP: SoundManager::SFX_ProcessSource(unsigned int)
void SoundManager::SFX_ProcessSource(int index)
{
    Vector rel(0.0f, 0.0f, 0.0f, 0.0f);
    Vector d, dir, flat, n;
    SndVoice* vc = &m_voices[index];
    if (m_2A4 != 0 && vc->m_4C && vc->m_volume > 0.0f) {
        if (vc->m_handle != -1)
            AudioLib_SetVoiceState(vc->m_handle, 3);
        vc->m_vol = 0;
        return;
    }
    bool stop = true;
    if (vc->m_volume > 0.0f) {
        float dist = -1.0f;
        u32 level = 0;          // loop counter, then the priority-scaled level
        SndListener* l = m_listeners;
        do {
            float t = l->m_pos.Distance(vc->m_pos);
            if (dist < 0.0f || dist > t)
                dist = t;
            level++;
            l++;
        } while (level <= m_29C);
        if (dist < vc->m_maxDist) {
            float vol;
            if (dist < vc->m_minDist) {
                vol = vc->m_volume * 32767.0f;
                level = (int)((vc->m_minDist - dist) * ((float)vc->m_priority / vc->m_minDist) * 327.67f);
            } else {
                float range = vc->m_maxDist - vc->m_minDist;
                float x = range - (dist - vc->m_minDist);
                float inv = 1.0f / range;
                vol = (inv * x) * vc->m_volume * 32767.0f;
                level = (int)((float)vc->m_priority * inv * x * 327.67f);
            }
            float freq;
            if (m_29C != 0) {
                freq = vc->m_pitch * 65536.0f;
            } else if (vc->m_pitch != 0.0f) {
                d.Sub(m_listeners[0].m_pos, vc->m_pos);
                rel.TransformOrientation(d, m_listeners[0].m_xform);
                float speed = DotProduct(Vector_Base::m_zero, rel);
                float f;
                if (dist != 0.0f)
                    f = vc->m_pitch * 343.0f / (speed / dist * 0.1f + 343.0f);
                else
                    f = vc->m_pitch * 343.0f / (speed * 0.1f + 343.0f);
                if (f < 0.0f)
                    f = 1e-7f;
                freq = f * 65536.0f;
            } else {
                freq = 65536.0f;
            }
            if (vc->m_handle == -1) {
                if (vc->m_used == 0 && !vc->m_4D) {
                    stop = false;
                    goto done;
                }
                vc->m_4D = 0;
                int h = Sound_PlaySample(vc->m_sample, 1, 2, (int)vol, (int)freq, vc->m_group, vc->m_4E);
                vc->m_handle = h;
                if (h) {
                    Sound_SetParam(h, level);
                    vc->m_level = level;
                    vc->m_pan = 0;
                    vc->m_freq = freq;
                    vc->m_vol = vol;
                } else {
                    vc->m_handle = -1;
                    stop = false;
                    goto done;
                }
            }
            stop = false;
            if (vc->m_level != level) {
                Sound_SetParam(vc->m_handle, level);
                vc->m_level = level;
            }
            if (!FloatsEqual(vc->m_vol, vol, 0.0002f)) {
                if (!AudioLib_SetVoiceVolume(vc->m_handle, (int)vol)) {
                    stop = true;
                    goto done;
                }
                vc->m_vol = vol;
            }
            if (m_29C != 0) {
                if (!Sound_SetParam(vc->m_handle, (int)freq) || !AudioLib_SetVoicePosition(vc->m_handle, 0, -0x7FFF))
                    stop = true;
            } else {
                if (vc->m_pitch != 0.0f) {
                    if (!FloatsEqual(freq, vc->m_freq, 0.0001f)) {
                        if (!Sound_SetParam(vc->m_handle, (int)freq)) {
                            stop = true;
                            goto done;
                        }
                        vc->m_freq = freq;
                    }
                } else {
                    if (!Sound_SetParam(vc->m_handle, 0x10000)) {
                        stop = true;
                        goto done;
                    }
                    vc->m_freq = 1.0f;
                }
                dir.Sub(vc->m_pos, m_listeners[0].m_pos);
                flat = dir;
                dir.Flatten(flat, *(Vector*)m_listeners[0].m_xform.m[1]);
                dir.Normalize();
                float c = DotProduct(*(Vector*)m_listeners[0].m_xform.m[2], dir);
                if (c > 1.0f)
                    c = 1.0f;
                else if (c < -1.0f)
                    c = -1.0f;
                float ang = SafeAcos(c);
                n.Cross(*(Vector*)m_listeners[0].m_xform.m[2], dir);
                if (n.Distance((const Plane&)m_listeners[0].m_xform.m[1]) < 0.0f)
                    ang = -ang;
                float deg = ang * 57.295776f;
                if (deg > 90.0f)
                    deg = 180.0f - deg;
                else if (deg < -90.0f)
                    deg = -180.0f - deg;
                float t = deg * (1.0f / 90.0f);
                int pan = (short)(t * -26213.6f);
                if (vc->m_pan != pan) {
                    if (!AudioLib_SetVoicePosition(vc->m_handle, pan, -0x7FFF))
                        stop = true;
                    else
                        vc->m_pan = pan;
                }
            }
        }
    }
done:
    if (vc->m_handle != -1 && stop) {
        AudioLib_ReleaseVoice(vc->m_handle);
        vc->m_handle = -1;
    }
}
