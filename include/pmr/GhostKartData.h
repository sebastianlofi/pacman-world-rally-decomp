#ifndef PMR_GHOSTKARTDATA_H
#define PMR_GHOSTKARTDATA_H

#include "pmr/types.h"

class Vector;
class Quaternion;

struct NetFixed24 { u8 m_b[3]; };
struct NetVector24
{
    NetVector24& Set(const Vector& v);
    operator Vector() const;
    bool operator!=(const NetVector24& o) const;
    NetFixed24 x, y, z;
};
struct GhostKartRotation
{
    GhostKartRotation& Set(const Quaternion& q);
    operator Quaternion() const;
    bool operator==(const GhostKartRotation& o) const { return x == o.x && y == o.y && z == o.z && w == o.w; }
    bool operator!=(const GhostKartRotation& o) const;
    s8 x, y, z, w;
};
#pragma pack(push, 1)
struct GhostKartKey
{
    NetVector24 m_pos;
    GhostKartRotation m_rot;
    u16 m_id;
    u8 m_flag;
};
#pragma pack(pop)

class GhostKartSource
{
public:
    virtual ~GhostKartSource() {}
    virtual void Reset() = 0;
    virtual bool GetData(u16& id, Vector& pos, Quaternion& rot, u8& flag) = 0;
    virtual u32 GetKartScript() const = 0;
    virtual u32 GetRaceTime() const = 0;
    virtual bool IsComplete() const = 0;
};
class GhostKartSink
{
public:
    virtual ~GhostKartSink() {}
    virtual bool IsSinkReady() const = 0;
    virtual void Reset() = 0;
    virtual bool SetData(u16 id, const Vector& pos, const Quaternion& rot, u8 flag) = 0;
    virtual void SetKartScript(u32 script) = 0;
    virtual void Complete(u32 raceTime) = 0;
    virtual u32 GetRaceTime() const = 0;
    virtual bool IsComplete() const = 0;
};
template <class T> class GhostKartSinkBase : public GhostKartSink
{
public:
    virtual bool IsSinkReady() const = 0;
    virtual void Reset() { static_cast<T*>(this)->ResetData(); }
    virtual bool SetData(u16 id, const Vector& pos, const Quaternion& rot, u8 flag) = 0;
    virtual void SetKartScript(u32 script) = 0;
    virtual void Complete(u32 raceTime) = 0;
    virtual u32 GetRaceTime() const = 0;
    virtual bool IsComplete() const { return static_cast<const T*>(this)->m_complete; }
};

template <class T> class GhostKartSourceBase : public GhostKartSource
{
public:
    virtual void Reset() { static_cast<T*>(this)->m_index = 0; }
    virtual bool GetData(u16& id, Vector& pos, Quaternion& rot, u8& flag) = 0;
    virtual u32 GetKartScript() const = 0;
    virtual u32 GetRaceTime() const = 0;
    virtual bool IsComplete() const
    {
        const T* data = static_cast<const T*>(this);
        return data->m_index >= data->m_numKeys;
    }
};

class GhostKartData : public GhostKartSinkBase<GhostKartData>, public GhostKartSourceBase<GhostKartData>
{
public:
    GhostKartData() {}
    virtual bool IsSinkReady() const { return true; }
    virtual bool SetData(u16 id, const Vector& pos, const Quaternion& rot, u8 flag);
    virtual void SetKartScript(u32 script) { m_kartScript = script; }
    virtual void Complete(u32 raceTime) { m_raceTime = raceTime; m_complete = true; }
    virtual u32 GetRaceTime() const { return m_raceTime; }
    virtual bool GetData(u16& id, Vector& pos, Quaternion& rot, u8& flag);
    virtual u32 GetKartScript() const { return m_kartScript; }
    void ResetData() { m_complete = false; m_index = 0; m_numKeys = 0; }

    u8 pad8[0x14 - 8];
    u32 m_kartScript;
    u32 m_raceTime;
    u32 m_numKeys;
    GhostKartKey m_keys[0x258];
    u32 m_index;
    bool m_complete;
};
PMR_SIZE(GhostKartData, 0x25A8);

#endif
