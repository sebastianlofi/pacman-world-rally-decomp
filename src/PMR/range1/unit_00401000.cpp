#include "pmr/types.h"
#include "pmr/VSlots.h"
#include "pmr/Memory.h"
#include "pmr/TimeHandler.h"
#include "pmr/math_util.h"
#include <string.h>
#include <stdio.h>
#include <math.h>
#include "pmr/Singleton.h"
#include "pmr/Input_Process.h"
#include "pmr/SignalConnection.h"
#define PMR_ARRAYTEMPLATE_FILE "..\\..\\..\\..\\BSLibs\\Engine\\Utilities/ArrayTemplate.h"
#include "pmr/Array.h"
#include "pmr/ViewSize.h"

// FUNCTION: PMR 0x00409100 // PSP: Input_Process::~Input_Process()
Input_Process::~Input_Process()
{
}

#define PMR_V1(n) virtual void n();
#define PMR_V4(n) PMR_V1(n##0) PMR_V1(n##1) PMR_V1(n##2) PMR_V1(n##3)
#define PMR_V16(n) PMR_V4(n##0) PMR_V4(n##1) PMR_V4(n##2) PMR_V4(n##3)

struct S403910_Info;
class GameSettings_Process
{
public:
    u32 GetCodeVariable(int code, int a, int b, int c, int d);
    u32 SetCodeVariable(int code, int a, int b, int c, int d, int e);
    S403910_Info* GetGameData();
};

class C4061A0_Base { public: C4061A0_Base(int a, int b, int c, int d); };
class C4061A0 : public C4061A0_Base { public: C4061A0(int a, int b, int c, int d); };

#if defined(_MSC_VER)
// FUNCTION: PMR 0x004061A0
C4061A0::C4061A0(int a, int b, int c, int d) : C4061A0_Base(a, b, c, d)
{
}
#endif

struct S402880_Rec { void* m_0; __w64 int m_4; u8 m_8; u8 m_9; u8 pad[2]; int m_c; };
#if defined(_MSC_VER) && !defined(__clang__)
class C402730_M10 { public: C402730_M10(); ~C402730_M10(); u8 data[PMR_SIZEOF_AI_Race]; };
class C402730_M300 { public: C402730_M300(); ~C402730_M300(); u8 data[PMR_SIZEOF_AI_Battle]; };
#else
class alignas(16) C402730_M10 { public: C402730_M10(); ~C402730_M10(); u8 data[PMR_SIZEOF_AI_Race]; };
class alignas(16) C402730_M300 { public: C402730_M300(); ~C402730_M300(); u8 data[PMR_SIZEOF_AI_Battle]; };
#endif
class AI_Brain
{
public:
    S402880_Rec* m_rec;
    u8 pad4[0x10 - sizeof(void*)];
    C402730_M10 m_10;
    C402730_M300 m_300;
    AI_Brain();
    ~AI_Brain();
    void SetAIDifficultyScript(__w64 int a, int b, u8 c, u8 d);   // a: the Script_PMR_Racing_AI*
};
PMR_VIEW_SIZE_CHECK(AI_Brain, PMR_SIZEOF_AI_Brain)

// FUNCTION: PMR 0x00402880 // PSP: AI_Brain::SetAIDifficultyScript(Script_PMR_Racing_AI*, unsigned int, char, char)
void AI_Brain::SetAIDifficultyScript(__w64 int a, int b, u8 c, u8 d)
{
    S402880_Rec* rec = m_rec;
    if (rec) {
        rec->m_c = b;
        rec->m_8 = c;
        rec->m_4 = a;
        rec->m_9 = d;
    }
}

// FUNCTION: PMR 0x00402730 // PSP: AI_Brain::AI_Brain()
AI_Brain::AI_Brain()
{
    m_rec = 0;
}
// FUNCTION: PMR 0x00402780 // PSP: AI_Brain::~AI_Brain()
AI_Brain::~AI_Brain()
{
}

extern "C" int sprintf(char* buf, const char* fmt, ...);

class C40D910_Base { public: ~C40D910_Base(); };
class C40D910_Link40 { public: ~C40D910_Link40(); u8 data[8]; };
class C40D910_M108 : public C40D910_Base { public: u8 pad0[0x40]; C40D910_Link40 m_40; };
class C40D910_Link150 { public: ~C40D910_Link150(); u8 data[0xC]; };
// FUNCTION: PMR 0x0040D910 sym=??1C40D910@@
class C40D910
{
public:
    u8 pad0[0x108];
    C40D910_M108 m_108;
    C40D910_Link150 m_150;
};
#if defined(_MSC_VER)
void EmitDtor_0040D910(C40D910* p)
{
    p->~C40D910();
}
#endif

struct C40CDB0_E0 {}; struct C40CDB0_E1 {}; struct C40CDB0_E2 {}; struct C40CDB0_E3 {};
struct C40CDB0_E4 {}; struct C40CDB0_E5 {}; struct C40CDB0_E6 {};
#if !defined(_MSC_VER)
struct C40CDB0_P08 { void* pad[2]; };
#endif
struct C40CDB0_B08 { __w64 int m_0; void* pad[0x14 / 4]; };
struct C40CDB0_B20 { __w64 int m_0; };
struct C40CDB0_B24 { __w64 int m_0; void* pad[0x18 / 4]; };
struct C40CDB0_B40 { __w64 int m_0; void* pad[0x28 / 4]; };
struct C40CDB0_B6C { __w64 int m_0; void* pad[4 / 4]; };
struct C40CDB0_B74 { __w64 int m_0; void* pad[4 / 4]; };
struct C40CDB0_B7C { __w64 int m_0; };
class C40CDB0_Comp : public C40CDB0_E0, public C40CDB0_E1, public C40CDB0_E2, public C40CDB0_E3,
                     public C40CDB0_E4, public C40CDB0_E5, public C40CDB0_E6,
#if !defined(_MSC_VER)
                     public C40CDB0_P08,
#endif
                     public C40CDB0_B08, public C40CDB0_B20, public C40CDB0_B24,
                     public C40CDB0_B40, public C40CDB0_B6C, public C40CDB0_B74, public C40CDB0_B7C
{
};
// Slot base B of the component, reached through the empty base E.
template <class E, class B> inline B* Slot(C40CDB0_Comp* s)
{
    E* e = s;
    return static_cast<C40CDB0_Comp*>(e);
}
class C40CDB0_Base { public: bool F49D830(__w64 int a, int b); };
class C40CDB0 : public C40CDB0_Base
{
public:
    void* pad0[0x1C / 4];
    C40CDB0_Comp m_1c;
    template <class E, class B> bool Start(__w64 int a, int b)
    {
        bool r = false;
        C40CDB0_Comp* s = &m_1c;
        if (Slot<E, B>(s)->m_0 == 0)
        {
            Slot<E, B>(s)->m_0 = a;
            r = F49D830(a, b);
            if (!r)
                Slot<E, B>(s)->m_0 = 0;
        }
        return r;
    }
};
// FUNCTION: PMR 0x0041BF80 sym=??$Start@UC40CDB0_E3@@UC40CDB0_B20@@@C40CDB0@@QAE_NHH@Z
template bool C40CDB0::Start<C40CDB0_E3, C40CDB0_B20>(__w64 int a, int b);
// FUNCTION: PMR 0x0041C000 sym=??$Start@UC40CDB0_E1@@UC40CDB0_B40@@@C40CDB0@@QAE_NHH@Z
template bool C40CDB0::Start<C40CDB0_E1, C40CDB0_B40>(__w64 int a, int b);

struct S40DDD0_Set { u8 pad[0x2C]; u32 m_count; u16* m_ids; };
struct S40DDD0_Ctx { int m_0; int m_4; };
class FileStreaming_Process
{
public:
    int LoadDataPack(int* key, int a, int b, int c, int d);
    S40DDD0_Set* InitializeDataPack(int q, int a, int b);
    void RefreshTextures(S40DDD0_Set* s);
};
class ProcessManager { public: int m_0; S40DDD0_Ctx* m_4; FileStreaming_Process* GetProcess(u32 hash); };
namespace Gfx { class GFX_Base
{
public:
    void UnloadTexture(u16 id);
    int AddFont(u16 id, float a, float b, int c, int d, int e);
    void SetCharacterSpacing(int map, u8 key, int a, int b);
}; }
extern "C" int __cdecl _stricmp(const char* a, const char* b);

struct S4027D0_Game { u8 pad0[PMR_THINGMANAGER_GAMESETTINGS]; GameSettings_Process* m_100; };   // ThingManager_Process
struct S4027D0_World { u8 pad0[PMR_PLAYERS_THINGMANAGER]; S4027D0_Game* m_20; };                 // Players_Process
struct S4027D0_Owner { u8 pad0[PMR_PLAYER_PROCESSES]; S4027D0_World* m_10; };                    // Player_AI
class C4027D0_Check { public: virtual void V0(); PMR_VDTOR_2ND virtual bool Check(S4027D0_Owner* o); };
class C4027D0_A : public C4027D0_Check { public: u8 pad[PMR_SIZEOF_AI_Race - sizeof(void*)]; };   // AI_Race
class C4027D0_B : public C4027D0_Check { public: u8 pad[0x10]; };
class C4027D0
{
public:
    C4027D0_Check* m_cur;
    u8 pad4[0x10 - sizeof(void*)];
    C4027D0_A m_a;
    C4027D0_B m_b;
    bool Check(S4027D0_Owner* o);
};
#if !defined(_MSC_VER)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(__builtin_offsetof(C4027D0, m_a) == __builtin_offsetof(AI_Brain, m_10) && __builtin_offsetof(C4027D0, m_b) == __builtin_offsetof(AI_Brain, m_300),
              "C4027D0 (AI_Brain)");
#pragma clang diagnostic pop
#endif

// FUNCTION: PMR 0x004027D0
bool C4027D0::Check(S4027D0_Owner* o)
{
    bool r = false;
    if (o) {
        switch (o->m_10->m_20->m_100->GetCodeVariable(0x7E9, 0, 0, 0, 0)) {
        case 0: case 4: case 5: case 9: case 10: case 11:
            m_cur = &m_a;
            break;
        case 1: case 2: case 3: case 6: case 7: case 8:
            m_cur = &m_b;
            break;
        }
        if (m_cur)
            r = m_cur->Check(o);
    }
    return r;
}
