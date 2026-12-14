#include "pmr/types.h"
#include "pmr/KartLayout.h"
#include "pmr/VSlots.h"
#include "pmr/Plane.h"
#include "pmr/Matrix.h"

class KwListener { public: virtual void V00(); virtual void V01(); virtual void V02(); virtual void V03();
    virtual void V04(); virtual void V05(); virtual void V06(); virtual void V07(); virtual void V08(); PMR_THING_DTOR_SLOTS virtual void V09();
    virtual void V0A(); virtual void V0B(); virtual void V0C(); virtual void V0D(); virtual void V0E(); virtual void V0F();
    virtual void V10(); virtual void V11(); virtual void V12(); virtual void V13(); virtual void V14(); virtual void V15();
    virtual void V16(); virtual void V17(); virtual void V18(); virtual void V19(); virtual void V1A(); virtual void V1B();
    virtual void V1C(); virtual void V1D(); virtual void V1E(); virtual void V1F(); virtual void V20(); virtual void V21();
    virtual void V22(); virtual void V23(); virtual void V24(); virtual void V25(); virtual void V26(); virtual void V27(); virtual void V28(); virtual void V29();
    virtual void OnContact(Vector* pos, Quaternion_Base* rot); };
struct KwContact
{
    KwContact& operator=(const KwContact& o);
    u8 pad0[PMR_VIEW_SIZE(0x14, 0x20)];
    int m_14;
    KwListener* m_18;
    u8 pad1c[PMR_VIEW_SIZE(0x30 - 0x1C, 0x50 - 0x30)];
    Vector m_30;
    Vector m_40;
    u8 pad50[0x20];
    Quaternion_Base m_70;
    float m_80;
    u8 pad84[0x90 - 0x84];
};
struct KwWheel
{
    Vector m_0;
    KwContact m_10;
    u8 pada0[0x10];
    bool m_b0;
    bool m_b1;
    u8 padb2[0xC0 - 0xB2];
};
struct KwSusp { float m_0f; u8 pad4[8]; float m_c; u8 pad10[3]; u8 m_13; u8 pad14[PMR_KPAD(0x600, 0x64C)]; };
struct KwProbe { u16 m_0; u8 m_2; u8 pad3; float m_4; float m_8; float m_c; float m_10; };
struct KwProbeList { u8 pad0[PMR_VIEW_SIZE(0x38, 0x58)]; u32 m_count; KwProbe* m_items; };
struct KwProbeRef { KwProbeList* m_0; KwProbeList* Get() { return m_0; } };
struct KwWheelDef { Vector m_pos[4]; float m_40; u8 pad44[8]; float m_4c; };
struct KwShape { u8 pad0[4]; KwWheelDef* m_8x; };
struct KwShapeRef { u8 pad0[PMR_VIEW_SIZE(8, 0x10)]; KwWheelDef* m_8; };
struct KwModel2 { u8 pad0[PMR_VIEW_SIZE(4, 0x8)]; KwShapeRef* m_4; };
struct KwModel { u8 pad0[PMR_KSCRIPT(0xB8)]; KwModel2* m_b8; KwProbeRef m_bc; };
struct KwBones { Matrix* m_0; };
class KwMaskSrc { public: virtual void V0(); virtual void V1(); virtual void V2(); virtual int Mask(); };
namespace CollisionLib { class CollisionActor_Base; class CollisionManager
{
public:
    bool AddActorToExclusionList(void* key, u8 a, u8 b);
    void RemoveActorFromExclusionList(CollisionActor_Base* actor);
    bool RayCollides(const Vector* from, const Vector* dir, float len, KwContact* out, int n, int mask);
}; }
struct KwWorldObj { u8 pad0[PMR_VIEW_SIZE(0x1C, 0x20)]; KwMaskSrc m_1c; u8 pad20[PMR_VIEW_SIZE(0x40 - 0x20, 0x50 - 0x28)]; CollisionLib::CollisionManager m_40; };
struct KwWorld { u8 pad0[PMR_VIEW_SIZE(0xC0, 0xE8)]; KwWorldObj* m_c0; };

class Thing_PMR_Kart
{
public:
    virtual void V0(); virtual void V1();
    virtual Matrix* Xform();
    void SimpleCosmeticWheelUpdate();
    KwWheelDef* Def() { return m_138->m_b8->m_4->m_8; }
    const Vector* WheelPos(u32 i) { return &m_138->m_b8->m_4->m_8->m_pos[i]; }   // attach point i of the wheel def
    KwWorldObj* Obj() { return m_18->m_c0; }
    Matrix* Bone(u32 i) { return (m_268 && i < m_265) ? &m_268->m_0[i] : 0; }

    PMR_KVGAP16 u8 pad10[PMR_KPAD(0x10, 0x18)];
    KwWorld* m_18;
    u8 pad1c[PMR_KPAD(0x1C, 0x70)];
    float m_70, m_74, m_78;
    u8 pad7c[PMR_KPAD(0x7C, 0x138)];
    KwModel* m_138;
    u8 pad13c[PMR_KPAD(0x13C, 0x265)];
    u8 m_265;
    u8 pad266[PMR_KPAD(0x266, 0x268)];
    KwBones* m_268;
    u8 pad26c[PMR_KPAD(0x26C, 0x5EC)];
    KwSusp m_susp[8];
    u8 pad8ec[PMR_KSPAN(0x5EC, 0xA90) - 8 * sizeof(KwSusp)];
    KwWheel m_wheels[4];
};

// FUNCTION: PMR 0x00430290 // PSP: Thing_PMR_Kart::SimpleCosmeticWheelUpdate() // STANDIN: one w-> site among m_wheels[i], found by per-site search
void Thing_PMR_Kart::SimpleCosmeticWheelUpdate()
{
    Plane ground;
    int mask = PMR_COLLPART_SLOT3(m_18->m_c0->m_1c, Mask);
    m_18->m_c0->m_40.AddActorToExclusionList(this, 1, 1);
    for (u32 i = 0; i < 4; i++) {
        KwWheel* w = &m_wheels[i];
        Vector dir(-m_70, -m_74, -m_78, 1.0f);
        m_wheels[i].m_0.Transform(*WheelPos(i), *Xform());
        Vector from;
        from = m_wheels[i].m_0;
        from.ScaleSub(dir, Def()->m_40);
        float len = Def()->m_40 + Def()->m_40 + Def()->m_4c;
        if (i && m_wheels[0].m_b0) {
            m_wheels[i].m_10 = m_wheels[0].m_10;
            Vector to;
            to = from;
            to.ScaleAdd(dir, len * 20.0f);
            float d0 = from.Distance(ground);
            float d1 = to.Distance(ground);
            if (d0 > 0.0f && d1 < 0.0f) {
                m_wheels[i].m_b0 = true;
                m_wheels[i].m_10.m_80 = d0 / (d0 - d1) * len * 20.0f;
                m_wheels[i].m_10.m_30 = from;
                m_wheels[i].m_10.m_30.ScaleAdd(dir, m_wheels[i].m_10.m_80);
                m_wheels[i].m_b1 = (m_wheels[i].m_10.m_80 < len) ? true : false;
            } else {
                m_wheels[i].m_b0 = false;
                m_wheels[i].m_b1 = false;
            }
        } else {
            bool hit = Obj()->m_40.RayCollides(&from, &dir, len * 20.0f, &m_wheels[i].m_10, 4, mask);
            w->m_b0 = hit;
            w->m_b1 = (hit && m_wheels[i].m_10.m_80 < len) ? true : false;
            if (hit) {
                Vector n;
                n = m_wheels[i].m_10.m_40;
                ground(n, m_wheels[i].m_10.m_30);
                m_wheels[i].m_10.m_70.Identity();
                if (!m_wheels[i].m_10.m_14 && m_wheels[i].m_10.m_18)
                    m_wheels[i].m_10.m_18->OnContact(&m_wheels[i].m_10.m_30, &m_wheels[i].m_10.m_70);
            }
        }
    }
    m_18->m_c0->m_40.RemoveActorFromExclusionList((CollisionLib::CollisionActor_Base*)this);
    for (u32 j = 0; j < m_138->m_bc.Get()->m_count; j++) {
        KwProbe* e = &m_138->m_bc.Get()->m_items[j];
        Vector org(0.0f, 0.0f, 0.0f, 0.0f);
        Vector up, fwd, side;
        if (e->m_2) {
            Matrix* b = Bone(e->m_0 - e->m_2);
            up = (Vector&)b->m[1];
            fwd = (Vector&)b->m[2];
            side = (Vector&)b->m[0];
        } else {
            up = (Vector&)Xform()->m[1];
            fwd = (Vector&)Xform()->m[2];
            side = (Vector&)Xform()->m[0];
        }
        Vector dn;
        dn = up;
        dn.Negate();
        u32 k = j;
        if (j >= 4)
            k = (j & 1) | 2;
        float len = e->m_4 + e->m_4 + e->m_8;
        if (m_wheels[k].m_b0) {
            Matrix* b = Bone(e->m_0);
            Vector p;
            p.x = b->m[3][0] - dn.x * e->m_4;
            p.y = b->m[3][1] - dn.y * e->m_4;
            p.z = b->m[3][2] - dn.z * e->m_4;
            Vector q;
            q = p;
            q.ScaleAdd(dn, len);
            Vector n;
            n = m_wheels[k].m_10.m_40;
            Plane pl;
            pl(n, m_wheels[k].m_10.m_30);
            float d0 = p.Distance(pl);
            float d1 = q.Distance(pl);
            if (d0 > 0.0f && d1 < 0.0f)
                len = d0 / (d0 - d1) * len;
        }
        KwSusp* s = &m_susp[j];
        s->m_13 = 0;
        float v = e->m_4 + e->m_4 - len;
        s->m_0f = s->m_c = v;
        if (v > e->m_c)
            s->m_0f = e->m_c;
    }
}

PMR_KOFFSET(Thing_PMR_Kart, m_138, 0x138); PMR_KOFFSET(Thing_PMR_Kart, m_268, 0x268); PMR_KOFFSET(Thing_PMR_Kart, m_wheels, 0xA90);

#if !defined(_MSC_VER)
KwContact& KwContact::operator=(const KwContact& o) { __builtin_memcpy((void*)this, &o, sizeof(KwContact)); return *this; }
static_assert(sizeof(KwContact) == PMR_VIEW_SIZE(0x90, 0xB0), "KwContact (CollisionLib::CollisionInfo, pmr/KartLayout.h)"); static_assert(offsetof(KwContact, m_18) == PMR_VIEW_SIZE(0x18, 0x28) && offsetof(KwContact, m_30) == PMR_VIEW_SIZE(0x30, 0x50) && offsetof(KwContact, m_70) == PMR_VIEW_SIZE(0x70, 0x90) && offsetof(KwContact, m_80) == PMR_VIEW_SIZE(0x80, 0xA0), "KwContact: CollisionInfo m_b.m_4 / m_rot / +0x70 / m_time");
#endif
