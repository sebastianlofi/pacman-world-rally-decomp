#include "pmr/types.h"
#include "pmr/ViewSize.h"
#if !defined(_MSC_VER)
#include "pmr/PackRecords_Script.h"
#endif

struct Key4A1D80 { float m_value; u8 m_ease; u8 m_loop; u8 pad[2]; float m_dur; };
struct Track4A1D80 { u32 m_count; Key4A1D80* m_keys; };
struct State4A1D80 { float m_value; float m_rate; float m_time; u16 m_index; u16 m_cur; u8 m_reset; };
// FUNCTION: PMR 0x004A1D80 // PSP: ExtractF32Key(Script_F32Key_ARRAY*, F32Frame*, float)
void ExtractF32Key(Track4A1D80* tr, State4A1D80* st, float dt)
{
    bool reset = false;
    if (st->m_reset) {
        st->m_time = 0;
        st->m_index = 0;
        st->m_reset = 0;
        reset = true;
    }
    if (st->m_index >= tr->m_count)
        return;
    st->m_time += dt;
    if (reset || st->m_time >= tr->m_keys[st->m_index].m_dur) {
        st->m_cur = 0;
        do {
            if (st->m_time < tr->m_keys[st->m_index].m_dur)
                goto calc;
            st->m_cur = st->m_index;
            st->m_time -= tr->m_keys[st->m_index].m_dur;
            st->m_index++;
        } while (st->m_index < tr->m_count);
        for (u16 i = 0; i < tr->m_count; i++) {
            if (tr->m_keys[i].m_loop) {
                st->m_index = i;
                break;
            }
        }
        if (st->m_index >= tr->m_count) {
            st->m_value = tr->m_keys[st->m_cur].m_value;
            return;
        }
    calc:
        st->m_rate = (float)(tr->m_keys[st->m_index].m_value - tr->m_keys[st->m_cur].m_value);
        if (tr->m_keys[st->m_index].m_ease == 0) {
            float inv = 0.0f;
            if (tr->m_keys[st->m_index].m_dur > 0.0f)
                inv = 1.0f / tr->m_keys[st->m_index].m_dur;
            st->m_rate *= inv;
        }
    }
    u8 ease = tr->m_keys[st->m_index].m_ease;
    if (ease == 0)
        st->m_value = st->m_rate * st->m_time + tr->m_keys[st->m_cur].m_value;
    else {
        float f = st->m_time / tr->m_keys[st->m_index].m_dur;
        if (tr->m_keys[st->m_index].m_ease == 1)
            f = 1.0f - (1.0f - f) * (1.0f - f);
        else if (ease == 2)
            f = f * f;
        else
            f = 0.0f;
        f *= st->m_rate;
        st->m_value = f + tr->m_keys[st->m_cur].m_value;
    }
}

struct Vec3f4A1F50 { float x, y, z; };
struct Node4A1F50 { Vec3f4A1F50 m_pos; u8 pad[8]; float m_time; u8 pad2[8]; };
struct Path4A1F50 { u32 m_0; Node4A1F50* m_nodes; };
struct Seg4A1F50 { u8 pad[0x20]; u16 m_from; u16 m_to; };
// FUNCTION: PMR 0x004A1F50 // PSP: ExtractScaleKeyDelta(Script_VectorKey_ARRAY*, ScaleFrame*, Vector&)
void ExtractScaleKeyDelta(Path4A1F50* path, Seg4A1F50* seg, Vec3f4A1F50* out)
{
    float dt = (path->m_nodes[seg->m_from].m_time - path->m_nodes[seg->m_to].m_time) * 0.001f;
    if (dt != 0.0f) {
        float inv = 1.0f / dt;
        out->x = (path->m_nodes[seg->m_from].m_pos.x - path->m_nodes[seg->m_to].m_pos.x) * inv;
        out->y = (path->m_nodes[seg->m_from].m_pos.y - path->m_nodes[seg->m_to].m_pos.y) * inv;
        out->z = (path->m_nodes[seg->m_from].m_pos.z - path->m_nodes[seg->m_to].m_pos.z) * inv;
    } else {
        out->x = path->m_nodes[seg->m_from].m_pos.x;
        out->y = path->m_nodes[seg->m_from].m_pos.y;
        out->z = path->m_nodes[seg->m_from].m_pos.z;
    }
}

struct Vec2_4A2030 { float x, y; };
struct Key4A2030 { Vec2_4A2030 m_value; u8 m_ease; u8 m_loop; u8 pad[2]; float m_dur; };
struct Track4A2030 { u32 m_count; Key4A2030* m_keys; };
struct State4A2030 { Vec2_4A2030 m_value; Vec2_4A2030 m_rate; float m_time; u16 m_index; u16 m_cur; u8 m_reset; };
// FUNCTION: PMR 0x004A2030 // PSP: ExtractPointKey(Script_PointKey_ARRAY*, PointFrame*, float)
void ExtractPointKey(Track4A2030* tr, State4A2030* st, float dt)
{
    bool reset = false;
    if (st->m_reset) {
        st->m_time = 0;
        st->m_index = 0;
        st->m_cur = 0;
        st->m_reset = 0;
        reset = true;
    }
    if (st->m_index >= tr->m_count)
        return;
    st->m_time += dt;
    if (reset || st->m_time >= tr->m_keys[st->m_index].m_dur) {
        st->m_cur = 0;
        do {
            if (st->m_time < tr->m_keys[st->m_index].m_dur)
                goto calc;
            st->m_cur = st->m_index;
            st->m_time -= tr->m_keys[st->m_index].m_dur;
            st->m_index++;
        } while (st->m_index < tr->m_count);
        for (u16 i = 0; i < tr->m_count; i++) {
            if (tr->m_keys[i].m_loop) {
                st->m_index = i;
                break;
            }
        }
        if (st->m_index >= tr->m_count) {
            st->m_value.x = tr->m_keys[st->m_cur].m_value.x;
            st->m_value.y = tr->m_keys[st->m_cur].m_value.y;
            return;
        }
    calc:
        st->m_rate.x = tr->m_keys[st->m_index].m_value.x - tr->m_keys[st->m_cur].m_value.x;
        st->m_rate.y = tr->m_keys[st->m_index].m_value.y - tr->m_keys[st->m_cur].m_value.y;
        if (tr->m_keys[st->m_index].m_ease == 0) {
            float inv = 0.0f;
            if (tr->m_keys[st->m_index].m_dur > 0.0f)
                inv = 1.0f / tr->m_keys[st->m_index].m_dur;
            st->m_rate.x *= inv;
            st->m_rate.y *= inv;
        }
    }
    u8 ease = tr->m_keys[st->m_index].m_ease;
    if (ease == 0) {
        st->m_value.x = tr->m_keys[st->m_cur].m_value.x + (st->m_rate.x * st->m_time);
        st->m_value.y = st->m_rate.y * st->m_time + tr->m_keys[st->m_cur].m_value.y;
    } else {
        float f = st->m_time / tr->m_keys[st->m_index].m_dur;
        if (tr->m_keys[st->m_index].m_ease == 1)
            f = 1.0f - (1.0f - f) * (1.0f - f);
        else if (ease == 2)
            f = f * f;
        else
            f = 0.0f;
        st->m_value.x = f * st->m_rate.x + tr->m_keys[st->m_cur].m_value.x;
        st->m_value.y = f * st->m_rate.y + tr->m_keys[st->m_cur].m_value.y;
    }
}

struct Frame4A2220 { u32 m_0; u8 m_value; u8 m_loop; u8 pad[2]; float m_dur; u8 pad2[PMR_VIEW_SIZE(8, 0xC)]; };
#if !defined(_MSC_VER)
static_assert(sizeof(Frame4A2220) == sizeof(Script_Ele_ActionKey) && __builtin_offsetof(Frame4A2220, m_value) == __builtin_offsetof(Script_Ele_ActionKey, m_value)
              && __builtin_offsetof(Frame4A2220, m_loop) == __builtin_offsetof(Script_Ele_ActionKey, m_loop)
              && __builtin_offsetof(Frame4A2220, m_dur) == __builtin_offsetof(Script_Ele_ActionKey, m_duration), "Frame4A2220: Script_Ele_ActionKey");
#endif
struct SeqState4A2220 { float m_time; u16 m_index; u16 m_cur; u8 m_value; u8 m_reset; };
struct Seq4A2220 { u32 m_count; Frame4A2220* m_frames; };
// FUNCTION: PMR 0x004A2220 // PSP: ExtractActiveKey(Script_ActiveKey_ARRAY*, ActiveFrame*, float)
void ExtractActiveKey(Seq4A2220* seq, SeqState4A2220* st, float dt)
{
    bool reset = false;
    if (st->m_reset) {
        st->m_reset = 0;
        st->m_time = 0;
        st->m_index = 0;
        reset = true;
    }
    if (st->m_index >= seq->m_count)
        return;
    st->m_time += dt;
    if (!reset && !(st->m_time >= seq->m_frames[st->m_index].m_dur))
        return;
    st->m_cur = 0;
    do {
        if (st->m_time < seq->m_frames[st->m_index].m_dur)
            goto done;
        st->m_cur = st->m_index;
        st->m_time -= seq->m_frames[st->m_index].m_dur;
        st->m_index++;
    } while (st->m_index < seq->m_count);
    for (u16 i = 0; i < seq->m_count; i++) {
        if (seq->m_frames[i].m_loop) {
            st->m_index = i;
            break;
        }
    }
    if (st->m_index >= seq->m_count) {
        st->m_value = seq->m_frames[st->m_cur].m_value;
        return;
    }
done:
    st->m_value = seq->m_frames[st->m_cur].m_value;
}

struct Key4A2320 { float x, y, z, w; u8 m_ease; u8 m_loop; u8 pad[2]; float m_dur; float r, g, b, a; };
struct Track4A2320 { u32 m_count; Key4A2320* m_keys; };
struct State4A2320 { Key4A2320 m_value; Key4A2320 m_rate; float m_time; u16 m_index; u16 m_cur; u8 m_reset; };
// FUNCTION: PMR 0x004A2320 // PSP: ExtractUVKey(Script_UVKey_ARRAY*, UVFrame*, float)
void ExtractUVKey(Track4A2320* tr, State4A2320* st, float dt)
{
    bool reset = false;
    if (st->m_reset) {
        st->m_time = 0;
        st->m_index = 0;
        st->m_reset = 0;
        reset = true;
    }
    if (st->m_index >= tr->m_count)
        return;
    st->m_time += dt;
    if (reset || st->m_time >= tr->m_keys[st->m_index].m_dur) {
        st->m_cur = 0;
        do {
            if (st->m_time < tr->m_keys[st->m_index].m_dur)
                goto calc;
            st->m_cur = st->m_index;
            st->m_time -= tr->m_keys[st->m_index].m_dur;
            st->m_index++;
        } while (st->m_index < tr->m_count);
        for (u16 i = 0; i < tr->m_count; i++) {
            if (tr->m_keys[i].m_loop) {
                st->m_index = i;
                break;
            }
        }
        if (st->m_index >= tr->m_count) {
            st->m_value = tr->m_keys[st->m_cur];
            return;
        }
    calc:
        st->m_rate.x = tr->m_keys[st->m_index].x - tr->m_keys[st->m_cur].x;
        st->m_rate.y = tr->m_keys[st->m_index].y - tr->m_keys[st->m_cur].y;
        st->m_rate.z = tr->m_keys[st->m_index].z - tr->m_keys[st->m_cur].z;
        st->m_rate.w = tr->m_keys[st->m_index].w - tr->m_keys[st->m_cur].w;
        if (tr->m_keys[st->m_index].m_ease == 0) {
            float inv = 0.0f;
            if (tr->m_keys[st->m_index].m_dur > 0.0f)
                inv = 1.0f / tr->m_keys[st->m_index].m_dur;
            st->m_rate.x *= inv;
            st->m_rate.y *= inv;
            st->m_rate.z *= inv;
            st->m_rate.w *= inv;
        }
    }
    u8 ease = tr->m_keys[st->m_index].m_ease;
    if (ease == 0) {
        st->m_value.x = st->m_rate.x * st->m_time + tr->m_keys[st->m_cur].x;
        st->m_value.y = st->m_rate.y * st->m_time + tr->m_keys[st->m_cur].y;
        st->m_value.z = st->m_rate.z * st->m_time + tr->m_keys[st->m_cur].z;
        st->m_value.w = st->m_rate.w * st->m_time + tr->m_keys[st->m_cur].w;
    } else {
        float f = st->m_time / tr->m_keys[st->m_index].m_dur;
        if (tr->m_keys[st->m_index].m_ease == 1)
            f = 1.0f - (1.0f - f) * (1.0f - f);
        else if (ease == 2)
            f = f * f;
        else
            f = 0.0f;
        st->m_value.x = f * st->m_rate.x + tr->m_keys[st->m_cur].x;
        st->m_value.y = f * st->m_rate.y + tr->m_keys[st->m_cur].y;
        st->m_value.r = f * st->m_rate.r + tr->m_keys[st->m_cur].r;
        st->m_value.g = f * st->m_rate.g + tr->m_keys[st->m_cur].g;
        st->m_value.b = f * st->m_rate.b + tr->m_keys[st->m_cur].b;
        st->m_value.a = f * st->m_rate.a + tr->m_keys[st->m_cur].a;
        st->m_value.z = f * st->m_rate.z + tr->m_keys[st->m_cur].z;
        st->m_value.w = f * st->m_rate.w + tr->m_keys[st->m_cur].w;
    }
}

extern "C" int RandomArraySelection(u32 n);
struct Entry4A25C0 { u16 m_value; u16 pad; };
struct Seq4A25C0 { u32 m_count; Entry4A25C0* m_entries; u8 m_random; u8 m_mode; u8 pada[2]; u16 m_start; u8 pade[6]; u32 m_period; };
struct State4A25C0 { u16 m_value; u16 m_index; float m_time; u8 m_reset; };
// FUNCTION: PMR 0x004A25C0 // PSP: ExtractTextureKey(Script_Image_Seq*, TextureFrame*, float)
void ExtractTextureKey(Seq4A25C0* seq, State4A25C0* st, float dt)
{
    if (st->m_reset) {
        if (!seq->m_count) {
            st->m_value = 0;
            return;
        }
        if (!seq->m_random)
            st->m_index = seq->m_start;
        else
            st->m_index = RandomArraySelection(seq->m_count);
        st->m_value = seq->m_entries[st->m_index].m_value;
        st->m_time = 0;
        st->m_reset = 0;
    }
    st->m_time += dt;
    if (st->m_time >= (float)seq->m_period) {
        switch (seq->m_mode) {
        case 0:
            st->m_index++;
            if (st->m_index == seq->m_count)
                st->m_index = 0;
            break;
        case 1: {
            u16 old = st->m_index;
            do
                st->m_index = RandomArraySelection(seq->m_count);
            while (old == st->m_index);
            break;
        }
        case 2:
            if (st->m_index != seq->m_count - 1)
                st->m_index++;
            break;
        }
        st->m_value = seq->m_entries[st->m_index].m_value;
        st->m_time -= (float)seq->m_period;
    }
}

struct SndParams4A26B0 { float m_0; float m_4; u8 m_8; u8 m_9; };
struct SndEntry4A26B0 { u32 m_id; u8 m_kind; u8 m_group; u8 m_flag; u8 pad; SndParams4A26B0* m_params; u8 padC[4]; float m_volume; float m_lo; float m_hi; };
struct SndKey4A26B0 { u32 m_bank; SndEntry4A26B0** m_entries; u8 m_keep; u8 m_loop; u8 pad[2]; float m_dur; };
struct SndTrack4A26B0 { u32 m_count; SndKey4A26B0* m_keys; };
struct SndState4A26B0 { u32 m_0; u16 m_index; u16 m_cur; float m_time; u8 m_reset; };
class SoundManager
{
public:
    void SetSoundSource(int voice, int param, const void* v);
    void PlaySoundSource(int voice);
    bool IsSoundSourceLooping(int voice);
    int PlayAudioSample(u32 id, int volume, int pitch, int group, u8 flag);
    void SetAudioSample(int h, int type, int v);
    int CreateSoundSource(int group, u8 flag);
};
extern "C" float RandomAdd(float lo, float hi);
extern "C" int RandomAdd_s32(int lo, int hi);
// FUNCTION: PMR 0x004A26B0 // PSP: ExtractSoundKey(SoundManager*, Script_SoundKey_ARRAY*, SoundFrame*, Vector*, float, int*)
int ExtractSoundKey(SoundManager* mgr, SndTrack4A26B0* tr, SndState4A26B0* st, const void* pos, float dt, int* out)
{
    bool reset = false;
    int n = 0;
    st->m_0 = 0;
    if (st->m_reset) {
        st->m_time = 0;
        st->m_index = 0;
        st->m_reset = 0;
        reset = true;
    }
    if (st->m_index >= tr->m_count)
        return -2;
    st->m_time += dt;
    if (reset || st->m_time >= tr->m_keys[st->m_index].m_dur) {
        st->m_cur = 0;
        do {
            if (st->m_time < tr->m_keys[st->m_index].m_dur)
                goto done;
            st->m_cur = st->m_index;
            if (tr->m_keys[st->m_index].m_bank) {
                int r = RandomAdd_s32(0, tr->m_keys[st->m_index].m_bank);
                SndEntry4A26B0* e = tr->m_keys[st->m_index].m_entries[r];
                if (e && mgr) {
                    if (e->m_kind == 1) {
                        float p = RandomAdd(e->m_lo, e->m_hi);
                        int h = mgr->PlayAudioSample(e->m_id, (int)(e->m_volume * 32767.0f), (int)(65536.0f * p), e->m_group, e->m_flag);
                        if (h && e->m_params->m_0 != 0.0f)
                            mgr->SetAudioSample(h, 4, (int)(e->m_params->m_0 * 32767.0f));
                    } else {
                        int v = mgr->CreateSoundSource(e->m_group, e->m_flag);
                        if (v >= 0) {
                            u32 id = e->m_id;
                            float pitch = RandomAdd(e->m_lo, e->m_hi);
                            mgr->SetSoundSource(v, 8, &id);
                            mgr->SetSoundSource(v, 5, pos);
                            mgr->SetSoundSource(v, 0, &e->m_volume);
                            mgr->SetSoundSource(v, 1, &pitch);
                            if (e->m_kind == 0) {
                                u32 b = e->m_params->m_9;
                                mgr->SetSoundSource(v, 12, &b);
                                mgr->SetSoundSource(v, 2, &e->m_params->m_0);
                                mgr->SetSoundSource(v, 3, &e->m_params->m_4);
                            }
                            mgr->PlaySoundSource(v);
                            if (tr->m_keys[st->m_index].m_keep || mgr->IsSoundSourceLooping(v)) {
                                out[n] = v;
                                n++;
                            }
                        }
                    }
                }
            }
            st->m_time -= tr->m_keys[st->m_index].m_dur;
            st->m_index++;
        } while (st->m_index < tr->m_count);
        for (u16 i = 0; i < tr->m_count; i++) {
            if (tr->m_keys[i].m_loop) {
                st->m_index = i;
                break;
            }
        }
        if (st->m_index >= tr->m_count) {
            if (n > 0)
                return n;
            return -2;
        }
    }
done:
    if (n > 0)
        return n;
    return -1;
}

struct Color4A29D0 { u8 r, g, b, a; };
struct Key4A29D0 { Color4A29D0 m_color; u8 m_ease; u8 m_loop; u8 pad[2]; float m_dur; };
struct Track4A29D0 { u32 m_count; Key4A29D0* m_keys; };
struct Vec4_4A29D0 { float x, y, z, w; };
struct State4A29D0 { Vec4_4A29D0 m_rate; Vec4_4A29D0 m_value; float m_time; Color4A29D0 m_out; u16 m_index; u16 m_cur; u8 m_reset; };
// FUNCTION: PMR 0x004A29D0 // PSP: ExtractColorKey(Script_ColorKey_ARRAY*, ColorFrame*, float)
void ExtractColorKey(Track4A29D0* tr, State4A29D0* st, float dt)
{
    bool reset = false;
    if (st->m_reset) {
        st->m_time = 0;
        st->m_index = 0;
        st->m_reset = 0;
        reset = true;
    }
    if (st->m_index >= tr->m_count)
        return;
    st->m_time += dt;
    if (reset || st->m_time >= tr->m_keys[st->m_index].m_dur) {
        st->m_cur = 0;
        do {
            if (st->m_time < tr->m_keys[st->m_index].m_dur)
                goto calc;
            st->m_cur = st->m_index;
            st->m_time -= tr->m_keys[st->m_index].m_dur;
            st->m_index++;
        } while (st->m_index < tr->m_count);
        for (u16 i = 0; i < tr->m_count; i++) {
            if (tr->m_keys[i].m_loop) {
                st->m_index = i;
                break;
            }
        }
        if (st->m_index >= tr->m_count) {
            Color4A29D0 c = tr->m_keys[st->m_cur].m_color;
            st->m_out = c;
            return;
        }
    calc:
        st->m_rate.x = (float)(tr->m_keys[st->m_index].m_color.r - tr->m_keys[st->m_cur].m_color.r);
        st->m_rate.y = (float)(tr->m_keys[st->m_index].m_color.g - tr->m_keys[st->m_cur].m_color.g);
        st->m_rate.z = (float)(tr->m_keys[st->m_index].m_color.b - tr->m_keys[st->m_cur].m_color.b);
        st->m_rate.w = (float)(tr->m_keys[st->m_index].m_color.a - tr->m_keys[st->m_cur].m_color.a);
        if (tr->m_keys[st->m_index].m_ease == 0) {
            float inv = 0.0f;
            if (tr->m_keys[st->m_index].m_dur > 0.0f)
                inv = 1.0f / tr->m_keys[st->m_index].m_dur;
            st->m_rate.x *= inv;
            st->m_rate.y *= inv;
            st->m_rate.z *= inv;
            st->m_rate.w *= inv;
        }
    }
    u8 ease = tr->m_keys[st->m_index].m_ease;
    if (ease == 0) {
        st->m_value.x = (st->m_rate.x * st->m_time) + tr->m_keys[st->m_cur].m_color.r;
        st->m_value.y = (st->m_rate.y * st->m_time) + tr->m_keys[st->m_cur].m_color.g;
        st->m_value.z = (st->m_rate.z * st->m_time) + tr->m_keys[st->m_cur].m_color.b;
        st->m_value.w = (st->m_rate.w * st->m_time) + tr->m_keys[st->m_cur].m_color.a;
    } else {
        float f = 0.0f;
        if (tr->m_keys[st->m_index].m_dur != 0.0f)
            f = st->m_time / tr->m_keys[st->m_index].m_dur;
        if (ease == 1)
            f = 1.0f - (1.0f - f) * (1.0f - f);
        else if (ease == 2)
            f = f * f;
        else
            f = 0.0f;
        st->m_value.x = (f * st->m_rate.x) + tr->m_keys[st->m_cur].m_color.r;
        st->m_value.y = (f * st->m_rate.y) + tr->m_keys[st->m_cur].m_color.g;
        st->m_value.z = (f * st->m_rate.z) + tr->m_keys[st->m_cur].m_color.b;
        st->m_value.w = (f * st->m_rate.w) + tr->m_keys[st->m_cur].m_color.a;
    }
    st->m_out.r = (u8)st->m_value.x;
    st->m_out.g = (u8)st->m_value.y;
    st->m_out.b = (u8)st->m_value.z;
    st->m_out.a = (u8)st->m_value.w;
}

#if defined(_MSC_VER)
struct Vector_Base { Vector_Base& operator=(const Vector_Base& o); float x, y, z, w; };
#else
struct alignas(16) Vector_Base { Vector_Base& operator=(const Vector_Base& o); float x, y, z, w; };
#endif
struct Key4A2CE0 { Vector_Base m_value; u8 m_ease; u8 m_loop; u8 pad[2]; float m_dur; u8 pad18[8]; };
struct Track4A2CE0 { u32 m_count; Key4A2CE0* m_keys; };
struct Vec3_4A2CE0 { float x, y, z; };
struct State4A2CE0 { Vector_Base m_value; Vec3_4A2CE0 m_rate; float m_time; u16 m_index; u16 m_cur; u8 m_reset; u8 m_looped; };
#if !defined(_MSC_VER)
#define ExtractScaleKey ExtractScaleKey_Aligned
#endif
// FUNCTION: PMR 0x004A2CE0 // PSP: ExtractScaleKey(Script_VectorKey_ARRAY*, ScaleFrame*, float)
void ExtractScaleKey(Track4A2CE0* tr, State4A2CE0* st, float dt)
{
    bool reset = false;
    if (st->m_reset) {
        st->m_time = 0;
        st->m_index = 0;
        st->m_reset = 0;
        reset = true;
    }
    st->m_looped = 0;
    if (st->m_index >= tr->m_count)
        return;
    st->m_time += dt;
    if (reset || st->m_time >= tr->m_keys[st->m_index].m_dur) {
        st->m_cur = 0;
        do {
            if (st->m_time < tr->m_keys[st->m_index].m_dur)
                goto calc;
            st->m_cur = st->m_index;
            st->m_time -= tr->m_keys[st->m_index].m_dur;
            st->m_index++;
        } while (st->m_index < tr->m_count);
        for (u16 i = 0; i < tr->m_count; i++) {
            if (tr->m_keys[i].m_loop) {
                st->m_index = i;
                st->m_looped = 1;
                break;
            }
        }
        if (st->m_index >= tr->m_count) {
            st->m_value = tr->m_keys[st->m_cur].m_value;
            return;
        }
    calc:
        st->m_rate.x = tr->m_keys[st->m_index].m_value.x - tr->m_keys[st->m_cur].m_value.x;
        st->m_rate.y = tr->m_keys[st->m_index].m_value.y - tr->m_keys[st->m_cur].m_value.y;
        st->m_rate.z = tr->m_keys[st->m_index].m_value.z - tr->m_keys[st->m_cur].m_value.z;
        if (tr->m_keys[st->m_index].m_ease == 0) {
            float inv = 0.0f;
            if (tr->m_keys[st->m_index].m_dur > 0.0f)
                inv = 1.0f / tr->m_keys[st->m_index].m_dur;
            st->m_rate.x *= inv;
            st->m_rate.y *= inv;
            st->m_rate.z *= inv;
        }
    }
    u8 ease = tr->m_keys[st->m_index].m_ease;
    if (ease == 0) {
        st->m_value.x = (st->m_rate.x * st->m_time) + tr->m_keys[st->m_cur].m_value.x;
        st->m_value.y = st->m_rate.y * st->m_time + tr->m_keys[st->m_cur].m_value.y;
        st->m_value.z = st->m_rate.z * st->m_time + tr->m_keys[st->m_cur].m_value.z;
    } else {
        float f = 0.0f;
        if (tr->m_keys[st->m_index].m_dur != 0.0f)
            f = st->m_time / tr->m_keys[st->m_index].m_dur;
        if (ease == 1)
            f = 1.0f - (1.0f - f) * (1.0f - f);
        else if (ease == 2)
            f = f * f;
        else
            f = 0.0f;
        st->m_value.x = f * st->m_rate.x + tr->m_keys[st->m_cur].m_value.x;
        st->m_value.y = f * st->m_rate.y + tr->m_keys[st->m_cur].m_value.y;
        st->m_value.z = f * st->m_rate.z + tr->m_keys[st->m_cur].m_value.z;
    }
}
#if !defined(_MSC_VER)
#undef ExtractScaleKey
void ExtractScaleKey(Track4A2CE0* tr, State4A2CE0* p, float dt)
{
    const unsigned n = __builtin_offsetof(State4A2CE0, m_looped) + 1;
    State4A2CE0 st;
    __builtin_memcpy((void*)&st, (const void*)p, n);
    ExtractScaleKey_Aligned(tr, &st, dt);
    __builtin_memcpy((void*)p, (const void*)&st, n);
}
#endif
