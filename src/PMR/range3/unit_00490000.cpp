#include "pmr/types.h"
#include "pmr/VSlots.h"
#include "pmr/Thing_SoundSequence.h"
#include "pmr/Memory.h"
#include "pmr/NetTrace.h"
#include "pmr/RandomNumberGenerator.h"
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include "pmr/Singleton.h"
#include "pmr/NetworkProcessView.h"
#include "pmr/SoundManager.h"

struct Handle49CAF0;

class COwner49CAF0
{
public:
    virtual void V0(); PMR_VDTOR_2ND
    virtual void Release(Handle49CAF0* h);
};

struct Handle49CAF0
{
    __w64 unsigned int m_0;
    COwner49CAF0* m_4;
    __w64 unsigned int m_8;
    void Reset()
    {
        if (m_4)
            m_4->Release(this);
        m_4 = 0;
        m_8 = 0;
    }
};

class ThingSource_Base
{
public:
    virtual void Destroy();
#if defined(_MSC_VER)
    void Init(u32 procs, u32 hash);
#else
    void Init(__w64 unsigned int procs, u32 hash);
#endif
    u8 pad4[PMR_VIEW_SIZE(0xC - 4, 0x10)];
};
class ThingSource_Projectile : public ThingSource_Base
{
public:
#if defined(_MSC_VER)
    void Init(u32 procs);
    virtual void Destroy();
#else
    void Init(__w64 unsigned int procs);
    virtual void Destroy();
#endif
    void NetDestroy();
    u8 padc[PMR_VIEW_SIZE(0x14 - 0xC, 0x10)];
    __w64 unsigned int m_14;
    Handle49CAF0 m_18;
};
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(ThingSource_Projectile, m_14) == 0x28 && __builtin_offsetof(ThingSource_Projectile, m_18) == 0x30
              && sizeof(ThingSource_Projectile) == 0x48), "ThingSource_Projectile natively");
#endif

// FUNCTION: PMR 0x0049C700 // PSP: ThingSource_Projectile::Init(EngineProcesses*)
#ifdef _MSC_VER
void ThingSource_Projectile::Init(u32 procs)
#else
void ThingSource_Projectile::Init(__w64 unsigned int procs)
#endif
{
    ThingSource_Base::Init(procs, 0x129A6FB6);
}

class StreamingAudio { public: void Update(); };

// FUNCTION: PMR 0x0049DFE0 // PSP: SoundManager::StreamingAudioHeartbeat()
void SoundManager::StreamingAudioHeartbeat()
{
    m_lib->Update();
}

// FUNCTION: PMR 0x0049E180 // PSP: SoundManager::SetTotalListeners(unsigned int)
void SoundManager::SetTotalListeners(u32 n)
{
    if (n)
        m_29C = n - 1;
}

struct Entry49E240
{
    u8 pad0[0x28];
    u32 m_28;
    u8 pad2C[0x30 - 0x2C];
    u8 m_30;
    u8 pad31[0x4D - 0x31];
    u8 m_4D;
    u8 pad4E[0x60 - 0x4E];
};

inline SoundManager::~SoundManager() { DestroySoundManager(); }

// FUNCTION: PMR 0x0049E240 // PSP: SoundManager::IsSoundSourceLooping(int)
u8 SoundManager::IsSoundSourceLooping(int i)
{
    return m_entries[i].m_30;
}

// FUNCTION: PMR 0x0049E1A0 // PSP: SoundManager::PlaySoundSource(int)
void SoundManager::PlaySoundSource(int i)
{
    if (m_entries[i].m_28)
        m_entries[i].m_4D = 1;
}

extern "C" u8 Func_4AD55E(u32 a, u32 b);

// FUNCTION: PMR 0x0049E3D0 // PSP: SoundManager::LoadSong(void*, void*)
void SoundManager::LoadSong(__w64 unsigned int a, __w64 unsigned int b)
{
    m_2A6 = Func_4AD55E(a, b);
}

struct IView49C730
{
    virtual void V0(); PMR_VDTOR_2ND
    virtual IView49C730* GetTarget();
};
struct ITarget49C730
{
    virtual void V0(); PMR_VDTOR_2ND
    virtual void Attach(void* a, void* b);
};
struct Ctx49C730 { u8 pad0[2 * PMR_SIZEOF_NetTypePair + PMR_NETTYPEPAIR_C]; IView49C730* m_2C; };
struct Obj49C730 { u8 pad0[PMR_NETPROC_MESSAGEPAIRS]; Ctx49C730* m_E80; };
struct CBaseA49C730 { void* pad[0x74 / 4]; };
struct CBaseB49C730 { Obj49C730* m_0; };
struct COwner49C730 : public CBaseA49C730, public CBaseB49C730 {};

struct Pair49C730
{
    void* m_0;
    IView49C730* m_4;
    u32 m_8;
    u32 m_C;
};

class C49C730
{
public:
    void* m_0;
    COwner49C730* m_4;
    void* pad8[2];
    Pair49C730 m_10;
    void Bind();
};
#if !defined(_MSC_VER) && __SIZEOF_POINTER__ == 8
static_assert(__builtin_offsetof(COwner49C730, m_0) == 0xE8 && __builtin_offsetof(C49C730, m_10) == 0x20
              && __builtin_offsetof(Pair49C730, m_4) == 8 && __builtin_offsetof(Pair49C730, m_8) == 0x10
              && __builtin_offsetof(Ctx49C730, m_2C) == 0x40 && __builtin_offsetof(Obj49C730, m_E80) == 0xF98,
              "C49C730: ThingSource_Projectile's NetMessageSource and Network_Process natively");
#endif

// FUNCTION: PMR 0x0049C730
void C49C730::Bind()
{
    CBaseB49C730* b = m_4;
    Obj49C730* obj = b->m_0;
    Pair49C730* p = &m_10;
    IView49C730* view = obj->m_E80->m_2C;
    p->m_4 = view;
    ITarget49C730* t = (ITarget49C730*)view->GetTarget();
    t->Attach(&p->m_8, p);
}

// FUNCTION: PMR 0x0049F230 sym=??_GSoundManager@@UAEPAXI@Z

struct Entry49E210
{
    u8 pad0[0x2C];
    int m_2C;
    u8 pad30[0x4D - 0x30];
    bool m_4D;
    u8 pad4E[0x60 - 0x4E];
};

// FUNCTION: PMR 0x0049E210 // PSP: SoundManager::IsSoundSourceActive(int)
bool SoundManager::IsSoundSourceActive(int i)
{
    if (m_activeEntries[i].m_2C == -1 && !m_activeEntries[i].m_4D)
        return false;
    return true;
}

// FUNCTION: PMR 0x0049F200 // PSP: SoundManager::SFX_Heartbeat()
void SoundManager::SFX_Heartbeat()
{
    for (int i = 0; i < m_voiceCount; i++)
        SFX_ProcessSource(i);
}

// FUNCTION: PMR 0x0049CAF0 // PSP: ThingSource_Projectile::NetDestroy() (probable: identical body to Destroy)
void ThingSource_Projectile::NetDestroy()
{
    m_18.Reset();
    m_14 = 0;
}

#ifdef _MSC_VER
// FUNCTION: PMR 0x0049CB20 // PSP: ThingSource_Projectile::Destroy()
void ThingSource_Projectile::Destroy()
{
    m_18.Reset();
    m_14 = 0;
}
#endif

// FUNCTION: PMR 0x0049EAD0
SoundManager::SoundManager()
{
    m_294 = 0;
    m_298 = 0;
    m_29C = 0;
    m_2A4 = 0;
    m_2A6 = 0;
    m_44 = 0;
    m_48 = 0;
    m_10 = 0;
    m_290 = 0;
}

struct IArchive491670
{
    virtual void V0(); PMR_VDTOR_2ND virtual void V1();
    virtual void SerializeS32(__w64 unsigned int ctx, int* v);
    virtual void SerializeF32(__w64 unsigned int ctx, float* v);
    virtual void SerializeU32(__w64 unsigned int ctx, void* v);
    virtual void SerializeU16(__w64 unsigned int ctx, u16* v);
    virtual void SerializeS16(__w64 unsigned int ctx, s16* v);
    virtual void SerializeU8(__w64 unsigned int ctx, u8* v);
    virtual void SerializeS8(__w64 unsigned int ctx, s8* v);
    virtual void V9();
    virtual void WriteS32(int v, __w64 unsigned int ctx);
    virtual void WriteF32(float v, __w64 unsigned int ctx);
    virtual void WriteU32(u32 v, __w64 unsigned int ctx);
    virtual void WriteU16(u16 v, __w64 unsigned int ctx);
    virtual void WriteS16(s16 v, __w64 unsigned int ctx);
    virtual void WriteU8(u8 v, __w64 unsigned int ctx);
    virtual void WriteS8(s8 v, __w64 unsigned int ctx);
};

namespace sbi { namespace net { class MessageFormatter; class Message { public: static MessageFormatter* GetFormatter(); }; } }

struct Range4918F0
{
    u8 m_0;
    u8 m_1;
    union
    {
        float m_4;
        int m_slot;
    };
    void Serialize(__w64 unsigned int ctx, IArchive491670* ar)
    {
        ar->SerializeU8(ctx, &m_0);
        ar->SerializeU8(ctx, &m_1);
        ar->SerializeF32(ctx, &m_4);
    }
    void Write(__w64 unsigned int ctx, IArchive491670* ar)
    {
        ar->WriteU8(m_0, ctx);
        ar->WriteU8(m_1, ctx);
        ar->WriteF32(m_4, ctx);
    }
};

struct Channel49E1C0
{
    u8 pad0[0x2C];
    int m_2C;
    u32 m_30;
    u8 pad34[0x4C - 0x34];
    bool m_paused;
    u8 m_4D;
    u8 pad4E[0x60 - 0x4E];
};
extern "C" void Func_4AD4FB(int voice);

// FUNCTION: PMR 0x0049E1C0 // PSP: SoundManager::StopSoundSource(int)
void SoundManager::StopSoundSource(int i)
{
    if (m_stopEntries[i].m_2C != -1)
        Func_4AD4FB(m_stopEntries[i].m_2C);
    m_stopEntries[i].m_2C = -1;
    m_stopEntries[i].m_4D = 0;
    m_stopEntries[i].m_30 = 0;
}

extern "C" int Func_4AD4E1(int handle, int a, int b, u32 c, u32 d, int mode, u32 e);

// FUNCTION: PMR 0x0049E260 // PSP: SoundManager::PlayAudioSample(int, unsigned int, unsigned int, SoundSource_Group, unsigned char)
int SoundManager::PlayAudioSample(int handle, u32 c, u32 d, int mode, u32 e)
{
    int r = 0;
    if (handle)
    {
        if (mode >= 6)
            mode = 0;
        r = Func_4AD4E1(handle, 1, 2, c, d, mode, e);
    }
    return r;
}

extern "C" void Func_4AD57D(int a);
extern "C" void Func_4AD494(int a, int b, int volume);

// FUNCTION: PMR 0x0049E3F0 // PSP: SoundManager::PlaySong()
void SoundManager::PlaySong()
{
    if (m_2A6)
    {
        Func_4AD57D(2);
        Func_4AD494(1, 0, (int)(m_14 * 32767.0f));
    }
}

struct IObj49DDC0 { virtual ~IObj49DDC0(); };
extern "C" void Func_4AD427();

// FUNCTION: PMR 0x0049DDC0
void SoundManager::DestroySoundManager()
{
    Func_4AD427();
    if (m_44)
    {
        operator delete[]((void*)m_44);
        m_44 = 0;
    }
    if (m_48)
    {
        operator delete[]((void*)m_48);
        m_48 = 0;
    }
    m_294 = 0;
    m_298 = 0;
    if (m_290)
    {
        delete (IObj49DDC0*)m_290;
        m_290 = 0;
    }
}

extern "C" void Func_4AD52E(u32 h, int v);
extern "C" void Func_4AD54E(u32 h, u32 v);
extern "C" void Func_4AD53E(u32 h, int v, int min);

// FUNCTION: PMR 0x0049E2B0 // PSP: SoundManager::SetAudioSample(int, AudioParam, unsigned int)
void SoundManager::SetAudioSample(u32 h, int type, u32 v)
{
    switch (type)
    {
    case 0:
        Func_4AD52E(h, (s16)v);
        break;
    case 1:
        Func_4AD54E(h, v);
        break;
    case 4:
        Func_4AD53E(h, (s16)v, -32767);
        break;
    }
}

struct Pair4916B0 { u32 a, b; };
struct Vec3f4916B0
{
    float x, y, z;
    Vec3f4916B0& operator=(const Vec3f4916B0& o) { x = o.x; y = o.y; z = o.z; return *this; }
};
struct ColorF413FB0 { float r, g, b, a; };

struct Color413FB0
{
    u32 m_rgba;
    void Set(const ColorF413FB0& c);
};

class C49CB50
{
public:
    Pair4916B0 m_0;
    Vec3f4916B0 m_8;
    Vec3f4916B0 m_14;
    u32 m_20;
    Color413FB0 m_24;
    Pair4916B0 m_28;
    u32 m_30;
    void Set(const Pair4916B0& a, const Vec3f4916B0& b, const Vec3f4916B0& c, u32 d,
             const ColorF413FB0& e, const Pair4916B0& f, u32 g);
};

// FUNCTION: PMR 0x0049CB50
void C49CB50::Set(const Pair4916B0& a, const Vec3f4916B0& b, const Vec3f4916B0& c, u32 d,
                  const ColorF413FB0& e, const Pair4916B0& f, u32 g)
{
    m_0 = a;
    m_8 = b;
    m_14 = c;
    m_20 = d;
    m_24.Set(e);
    m_28 = f;
    m_30 = g;
}

struct Body49CBC0
{
    u32 m_0;
    float m_4;
    int m_8[7];
    s8 m_24[4];
    Range4918F0 m_28;
    u32 m_30;
    void Write(__w64 unsigned int ctx, IArchive491670* ar);
    void Serialize(__w64 unsigned int ctx, IArchive491670* ar);
};

// FUNCTION: PMR 0x0049CBC0
void Body49CBC0::Write(__w64 unsigned int ctx, IArchive491670* ar)
{
    ar->WriteU32(m_0, ctx);
    ar->WriteF32(m_4, ctx);
    ar->WriteS32(m_8[0], ctx);
    ar->WriteS32(m_8[1], ctx);
    ar->WriteS32(m_8[2], ctx);
    ar->WriteS32(m_8[3], ctx);
    ar->WriteS32(m_8[4], ctx);
    ar->WriteS32(m_8[5], ctx);
    ar->WriteS32(m_8[6], ctx);
    ar->WriteS8(m_24[0], ctx);
    ar->WriteS8(m_24[1], ctx);
    ar->WriteS8(m_24[2], ctx);
    ar->WriteS8(m_24[3], ctx);
    m_28.Write(ctx, ar);
    ar->WriteU32(m_30, ctx);
}

// FUNCTION: PMR 0x0049CCA0
void Body49CBC0::Serialize(__w64 unsigned int ctx, IArchive491670* ar)
{
    ar->SerializeU32(ctx, &m_0);
    ar->SerializeF32(ctx, &m_4);
    ar->SerializeS32(ctx, &m_8[0]);
    ar->SerializeS32(ctx, &m_8[1]);
    ar->SerializeS32(ctx, &m_8[2]);
    ar->SerializeS32(ctx, &m_8[3]);
    ar->SerializeS32(ctx, &m_8[4]);
    ar->SerializeS32(ctx, &m_8[5]);
    ar->SerializeS32(ctx, &m_8[6]);
    ar->SerializeS8(ctx, &m_24[0]);
    ar->SerializeS8(ctx, &m_24[1]);
    ar->SerializeS8(ctx, &m_24[2]);
    ar->SerializeS8(ctx, &m_24[3]);
    m_28.Serialize(ctx, ar);
    ar->SerializeU32(ctx, &m_30);
}
