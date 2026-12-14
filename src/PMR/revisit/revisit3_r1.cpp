#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/KartLayout.h"
#include "pmr/VSlots.h"
#include "pmr/Singleton.h"
#include "pmr/ParticlesView.h"

// GLOBAL: PMR 0x0050AA30
float g_frictionTable[9][10] = {
    { 1.0f, 0.99996f, 0.99992f, 0.99988f, 0.99984f, 0.9998f, 0.99976003f, 0.99972004f, 0.99968004f, 0.99964005f },
    { 1.0f, 0.9992f, 0.9984006f, 0.9976019f, 0.9968038f, 0.99600637f, 0.9952096f, 0.99441344f, 0.9936179f, 0.992823f },
    { 1.0f, 0.9988f, 0.99760145f, 0.9964043f, 0.9952086f, 0.9940144f, 0.9928216f, 0.9916302f, 0.99044025f, 0.9892517f },
    { 1.0f, 0.9984f, 0.99680257f, 0.99520767f, 0.9936153f, 0.99202555f, 0.99043834f, 0.98885363f, 0.9872714f, 0.98569185f },
    { 1.0f, 0.998f, 0.996004f, 0.994012f, 0.99202394f, 0.99003994f, 0.9880598f, 0.98608375f, 0.98411155f, 0.98214334f },
    { 1.0f, 0.9976f, 0.99520576f, 0.9928173f, 0.9904345f, 0.98805743f, 0.9856861f, 0.9833205f, 0.9809605f, 0.9786062f },
    { 1.0f, 0.9972f, 0.99440783f, 0.9916235f, 0.98884696f, 0.9860782f, 0.98331714f, 0.9805639f, 0.9778183f, 0.97508043f },
    { 1.0f, 0.9968f, 0.99361026f, 0.9904307f, 0.9872613f, 0.9841021f, 0.9809529f, 0.9778139f, 0.9746849f, 0.9715659f },
    { 1.0f, 0.9956f, 0.99121934f, 0.986858f, 0.9825158f, 0.97819275f, 0.9738887f, 0.9696036f, 0.96533734f, 0.96108985f },
};
class Thing_PMR_Kart
{
public:
    float GetDampFactor(u8 e, u32 n);
};

// FUNCTION: PMR 0x00420F80 // PSP: Thing_PMR_Kart::GetDampFactor(unsigned char, unsigned int)
float Thing_PMR_Kart::GetDampFactor(u8 e, u32 n)
{
    u32 k = n;
    float r = 1.0f;
    if (e <= 8) {
        if (k >= 10) {
            float f = g_frictionTable[e][9];
            while (k >= 10) {
                r *= f;
                k -= 10;
            }
        }
        return r * g_frictionTable[e][k];
    }
    u8 x = e;
    while (x > 8) {
        r *= GetDampFactor(8, k);
        x -= 8;
    }
    return GetDampFactor(x, k) * r;
}

struct Addr41FA80
{
    u32 m_0, m_4;
    Addr41FA80() : m_0(0), m_4(0) {}
};
class Socket41FA80;
class Msg41FA80
{
public:
    u8 m_tag;
    u8 pad1[3];
    int m_4;
    u32 m_8;
    int m_c;
    int m_10;
    u32 m_14;
    u8 m_18;
    u8 pad19[3];
    int m_1c;
    int m_20;
    void Send(Socket41FA80* s, Addr41FA80 to) PMR_NATIVE_SYMBOL("_ZN7C42B4204SendEP14C415520_Socket12S415520_Addr");
};
struct Link41FA80
{
    virtual void V0(); PMR_VDTOR_2ND
    virtual Socket41FA80* GetSocket();
};
struct Owner41FA80
{
    int m_id;
    u8 pad4[PMR_VIEW_SIZE(0xC, 0x14)];
    Link41FA80* m_link;
};
class C41FA80
{
public:
    u8 pad0[PMR_KPAD(0x0, 0xC)];
    Owner41FA80* m_owner;
    u8 pad10[PMR_KPAD(0x10, 0x30)];
    u32 m_flags;
    u8 pad34[PMR_KPAD(0x34, 0x134)];
    u32 m_134;
    u8 pad138[PMR_KPAD(0x138, 0x8DC)];
    int m_selected;

    bool TestFlag(int bit) { return (m_flags >> bit) & 1; }
    static int OwnerId(Owner41FA80*& o) { return o ? o->m_id : -1; }
    static Socket41FA80* OwnerSocket(Owner41FA80*& o)
    {
        if (o) {
            Link41FA80* l = o->m_link;
            if (l)
                return l->GetSocket();
        }
        return 0;
    }
    void Select(int id);
};

// FUNCTION: PMR 0x0041FA80
void C41FA80::Select(int id)
{
    m_selected = id;
    m_134 |= 0x800;
    if (!TestFlag(27) && m_owner) {
        int owner = OwnerId(m_owner);
        Msg41FA80 msg;
        msg.m_tag = 4;
        msg.m_4 = owner;
        msg.m_20 = id;
        Addr41FA80 to;
        msg.Send(OwnerSocket(m_owner), to);
    }
}

struct Color463280 { u8 r, g, b, a; };
struct Def463280
{
    u8 pad[4];
    const u16* m_texture;
};
struct Item463280
{
    u32 m_pos[3];
    u8 pad0c[0x54 - 0xC];
    Color463280 m_color;
    u8 pad58[0x64 - 0x58];
    u32 m_64;
    u32 m_68;
    u8 pad6c[0x74 - 0x6C];
    u8 m_type;
    u8 m_flags;
    u8 pad76[0x80 - 0x76];
#if defined(_MSC_VER)
    Def463280* m_def;
#else
    u32 m_80;
#endif
    u8 pad84[0x90 - 0x84];
#if !defined(_MSC_VER)
    PMR_PARTICLE_DEF(Def463280)
#endif
};
struct Group463280
{
    Item463280* m_items;
    u32 m_count;
    u8 pad8[0xC];
};
struct ColorSlot463280
{
    Color463280 c;
    ColorSlot463280& operator=(const Color463280& x) { c = x; return *this; }
};
struct IntSlot463280
{
    int v;
    IntSlot463280& operator=(int x) { v = x; return *this; }
};
struct Sprite463280
{
    u32 m_pos[3];
    u32 m_c;
    u32 m_10;
    u32 m_14;
    ColorSlot463280 m_color;
    ColorSlot463280 m_tint;
    u32 m_20;
    IntSlot463280 m_type;
};
class Renderer463280 { public: Sprite463280* AddSprite(u16 texture); };
class Lines463280
{
public:
    u8 pad[PMR_PARTICLES_HEAT];
    Group463280* m_groups;
    void DrawItem(u32 g, u32 i);
};

// FUNCTION: PMR 0x00463280
void Lines463280::DrawItem(u32 g, u32 i)
{
    Item463280* it = &m_groups[g].m_items[i];
    int type = it->m_type;
    const u16* tex = it->m_def->m_texture;
    Color463280 color = it->m_color;
    Color463280 tint;
    tint.r = 0;
    tint.g = 0;
    tint.b = 0;
    tint.a = 0;
    if (type == 5) {
        tint.r = it->m_color.r;
        tint.g = it->m_color.g;
        tint.b = it->m_color.b;
    }
    Sprite463280* s = ((Renderer463280*&)Singleton<Gfx::GFX_Base>::pSingleton)->AddSprite(*tex);
    s->m_pos[0] = it->m_pos[0];
    s->m_pos[1] = it->m_pos[1];
    s->m_pos[2] = it->m_pos[2];
    s->m_c = it->m_64;
    s->m_10 = it->m_68;
    s->m_color = color;
    s->m_tint = tint;
    s->m_type = type;
}

struct ILink46AE40
{
    virtual void V0(); virtual void V1(); virtual void V2(); virtual void V3(); virtual void V4();
    virtual void V5(); virtual void V6(); virtual void V7(); virtual void V8(); virtual void V9();
    virtual void V10(); virtual void V11(); virtual void V12(); virtual void V13();
    virtual void SetOwner(void* owner);
};
class InterfaceManager_Process { public: void SetState(u32 handle, int fade); };
struct Ctx46AE40
{
    u8 pad[PMR_VIEW_SIZE(0x24, 0x30)];
    InterfaceManager_Process* m_voices;
};
class Player_Base
{
public:
#if defined(_MSC_VER)
    virtual void V0();
#else
    virtual ~Player_Base();
#endif
    u8 pad4[PMR_VIEW_SIZE(0x10 - 4, 0x18)];
    Ctx46AE40* m_ctx;
    u8 pad14[PMR_VIEW_SIZE(0x44 - 0x14, 0x40)];
    ILink46AE40* m_link;
    u32 m_flags;
    u8 pad4c[0x58 - 0x4C];
    u32 m_sound;

    void StopSound()
    {
        if (m_sound < 0xFFFFFFFF && m_ctx->m_voices) {
            m_ctx->m_voices->SetState(m_sound, 1);
            m_sound = 0xFFFFFFFF;
        }
    }
    void DetachThing();
};

#if !defined(_MSC_VER)
#include <stddef.h>
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(sizeof(Item463280) == PMR_SIZEOF_ParticleHeat && offsetof(Item463280, m_def) == 0x90 && sizeof(Group463280) == 0x18
              && offsetof(Lines463280, m_groups) == PMR_PARTICLES_HEAT, "the heat particle view (pmr/ParticlesView.h)");
#pragma clang diagnostic pop
#endif
