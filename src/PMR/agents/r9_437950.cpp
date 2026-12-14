#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/VSlots.h"
#include "pmr/Singleton.h"
#include "pmr/GameSettings_Process.h"
#include "pmr/ViewManager_Process.h"

class C437950_Sound
{
public:
    virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void V3();
    virtual __w64 int Update();
    u8 pad4[PMR_VIEW_SIZE(0x48 - 4, 0x70 - 8)];
    u32 m_flags;
    int m_var;
    u8 pad50[PMR_VIEW_SIZE(0x5C - 0x50, 0x84 - 0x78)];
    int m_stream;
    u8 m_muted;
};
namespace IO { class InputManager { public: void FFEnable(int stream, bool p); }; }
struct S437950_Obj { u8 pad[PMR_VIEW_SIZE(0x28, 0x50)]; C437950_Sound* m_sound; u8 pad2c[4]; u32 m_flags; };
struct S437950_Node { u8 pad[8]; S437950_Obj* m_obj; u8 padc[2]; u16 m_flags; };
struct S437950_Def { u8 pad[PMR_VIEW_SIZE(0x10, 0x20)]; u32 m_hash; };   // ThingTypeData::m_type
class Thing_Emitter { public: u8 pad[PMR_THING_TYPEDATA]; S437950_Def* m_def; void SetIntensity(float v, int a); };
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(Thing_Emitter, m_def) == 0x20 && __builtin_offsetof(S437950_Def, m_hash) == 0x20), "Thing_Base / ThingTypeData natively");
#endif
struct S437950_Thing { u8 pad[PMR_VIEW_SIZE(0xE4, 0x108)]; Thing_Emitter* m_effect; };   // CameraStack (m_emitter)
#if !defined(_MSC_VER)
static_assert(__builtin_offsetof(S437950_Thing, m_effect) == __builtin_offsetof(CameraStack, m_emitter), "S437950_Thing: CameraStack::m_emitter");
#endif
struct S437950_World
{
    u8 pad[PMR_VIEW_SIZE(0xBC, 0xE0)];
    void* m_links;
    u8 padc0[PMR_VIEW_SIZE(4, 0x8)];
    ViewManager_Process* m_list;
    ViewManager_Process* List() { return m_list; }
    void* Links() { return m_links; }
};
struct S437950_Data { __w64 unsigned int m_0; u8 m_pause; u8 m_5; u8 m_freeze; };
struct S437950_Level { u32 m_percent; int m_4; };
struct S437950_Action { S437950_Data* m_data; u8 m_type; };
class ActionManager_Process
{
public:
    u8 pad0[PMR_ACTMGR_20];
    S437950_World* m_20;
    GameSettings_Process* m_24;
    char* Var(int id) { return (char*)m_24->GetControllerSettings(id); }
    S437950_Node* GetSelectedTACTile(__w64 unsigned int key, int* iter, void* f);
    void ChangeControl(S437950_Action* a, void* f);
};

// FUNCTION: PMR 0x00437950 // PSP: ActionManager_Process::ChangeControl(TACScript_A_ChangeControl*, WGX_TileBase*)
void ActionManager_Process::ChangeControl(S437950_Action* a, void* f)
{
    u32 i = 0;
    int iter = 0;
    switch (a->m_type)
    {
    case 2: case 3: case 4: case 5:
        if (m_20 && m_20->Links() && m_24)
        {
            for (S437950_Node* n = GetSelectedTACTile(a->m_data->m_0, &iter, f); n; n = GetSelectedTACTile(a->m_data->m_0, &iter, f))
            {
                if (a->m_data->m_freeze)
                    n->m_flags |= 4;
                else
                    n->m_flags &= ~4;
                S437950_Obj* o = n->m_obj;
                if (o)
                {
                    if (a->m_data->m_freeze)
                        o->m_flags |= 0x10;
                    else
                        o->m_flags &= ~0x10;
                    C437950_Sound* s = o->m_sound;
                    if (s)
                    {
                        if (a->m_data->m_pause)
                        {
                            if (!s->m_muted && s->Update())
                                Singleton<IO::InputManager>::pSingleton->FFEnable(s->m_stream, false);
                            s->m_flags |= 2;
                        }
                        else
                        {
                            if (!s->m_muted && s->Update())
                                Singleton<IO::InputManager>::pSingleton->FFEnable(s->m_stream, *Var(s->m_var) != 0);
                            s->m_flags &= ~2;
                            if (a->m_data->m_5)
                                s->Update();
                            else
                                s->Update();
                        }
                    }
                }
            }
        }
        break;
    case 1:
        if (m_20 && m_20->List())
        {
            u32 n = m_20->List()->GetTotalCameras();
            float v = (float)(u32)a->m_data->m_0 * 0.01f;
            for (; i < n; i++)
            {
                S437950_Thing* th = (S437950_Thing*)m_20->List()->GetCameraByIndex(i);
                if (th)
                {
                    Thing_Emitter* e = th->m_effect;
                    if (e && e->m_def->m_hash == 0x129A491C)
                        e->SetIntensity(v, ((S437950_Level*)a->m_data)->m_4);
                }
            }
        }
        break;
    }
}

#if !defined(_MSC_VER)
static_assert(__builtin_offsetof(C437950_Sound, m_var) == PMR_PLAYER_NUM && __builtin_offsetof(C437950_Sound, m_muted) == PMR_PLAYER_REMOTE &&
              __builtin_offsetof(S437950_Obj, m_flags) == 0x5C && __builtin_offsetof(S437950_Data, m_pause) == 8,
              "ChangeControl's views (Player_Base, Thing_Base, TACScript_A_ChangeControlData) natively");
#endif
