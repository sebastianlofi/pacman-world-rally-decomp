#include "pmr/types.h"
#include "pmr/Vector.h"
#include "pmr/GhostKartData.h"

static float Clamp_f32(float v, float lo, float hi);

// FUNCTION: PMR 0x00413CE0 sym=??BGhostKartRotation@@QBE?AVQuaternion@@XZ
GhostKartRotation::operator Quaternion() const
{
    float fx = x * (1.0f / 127.0f);
    float fy = y * (1.0f / 127.0f);
    float fz = z * (1.0f / 127.0f);
    float fw = w * (1.0f / 127.0f);
    return Quaternion(fx, fy, fz, fw);
}

// FUNCTION: PMR 0x00413D50 // STANDIN: emitted through a dead if (0) reference in GhostKartData::SetData
static float Clamp_f32(float v, float lo, float hi)
{
    if (v >= hi)
        return hi;
    if (v <= lo)
        return lo;
    return v;
}

// FUNCTION: PMR 0x00413D80 // PSP: GhostKartData::SetData(unsigned short, const Vector&, const Quaternion&, unsigned char)
bool GhostKartData::SetData(u16 id, const Vector& pos, const Quaternion& rot, u8 flag)
{
    bool ok = false;
    if (m_index < 0x258)
    {
        GhostKartKey* key = &m_keys[m_index];
        key->m_pos.Set(pos);
        key->m_rot.Set(rot);
        key->m_id = id;
        key->m_flag = flag;
        m_index++;
        m_numKeys++;
        ok = true;
    }
    if (0)
        Clamp_f32(0.0f, 0.0f, 0.0f);
    return ok;
}

// FUNCTION: PMR 0x00413DE0 // PSP: GhostKartData::GetData(unsigned short&, Vector&, Quaternion&, unsigned char&)
bool GhostKartData::GetData(u16& id, Vector& pos, Quaternion& rot, u8& flag)
{
    bool r = false;
    if (m_index < m_numKeys)
    {
        GhostKartKey* key = &m_keys[m_index];
        id = key->m_id;
        rot = key->m_rot;
        pos = key->m_pos;
        flag = key->m_flag;
        r = true;
        m_index += 1;
    }
    return r;
}

// Packs a vector into three signed 24-bit fixed-point values (scale 256).
static inline void Pack24(u8* b, int v)
{
    b[0] = (u8)v;
    b[1] = (u8)(v >> 8);
    b[2] = (u8)(v >> 16);
}
// FUNCTION: PMR 0x00413E60
NetVector24& NetVector24::Set(const Vector& v)
{
    Pack24(x.m_b, (int)(v.x * 256.0f));
    Pack24(y.m_b, (int)(v.y * 256.0f));
    Pack24(z.m_b, (int)(v.z * 256.0f));
    return *this;
}

// Unpacks the three signed 24-bit coordinates.
static inline int Unpack24(const u8* p)
{
    return ((((s8)p[2] << 8) | p[1]) << 8) | p[0];
}
// FUNCTION: PMR 0x00413F20 sym=??BNetVector24@@QBE?AVVector@@XZ // PSP: NetVector24::operator Vector() const
NetVector24::operator Vector() const
{
    int z = Unpack24(this->z.m_b);
    int y = Unpack24(this->y.m_b);
    int x = Unpack24(this->x.m_b);
    return Vector(x * 0.00390625f, y * 0.00390625f, z * 0.00390625f, 1.0f);
}

inline float Clamp1(float v)
{
    if (v >= 1.0f)
        return 1.0f;
    if (v <= -1.0f)
        return -1.0f;
    return v;
}
// FUNCTION: PMR 0x00413FB0
GhostKartRotation& GhostKartRotation::Set(const Quaternion& q)
{
    x = (s8)(Clamp1(q.x) * 127.0f);
    y = (s8)(Clamp1(q.y) * 127.0f);
    z = (s8)(Clamp1(q.z) * 127.0f);
    w = (s8)(Clamp1(q.w) * 127.0f);
    return *this;
}
