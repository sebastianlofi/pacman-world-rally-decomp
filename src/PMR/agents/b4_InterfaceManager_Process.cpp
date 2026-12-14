#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/Process_Base.h"
#include "pmr/GameSettings_Process.h"
#include "pmr/Singleton.h"

class ProcessManager;

class FileStreaming_Process { public: u8 pad[PMR_FILESTREAMING_THREADRUNNING]; char m_10c4; };
struct EngineProcesses;
class Thing_Base;
struct Script_Elements { u8 pad0[PMR_VIEW_SIZE(4, 0x8)]; u32 m_controlID; };
struct Script_Interface_ButtonCondition_ValueCompare;
struct Script_Interface_ButtonCondition
{
    u8 m_type;
    u8 pad1[3];
    Script_Interface_ButtonCondition_ValueCompare* m_compare;
};
struct Script_Interface_Triggers;
struct Script_Ele_Button_Info;
struct ThingInterfaceInfo;
struct InterfaceData;
struct InterfaceCallbackData
{
    u8 pad0[4];
    u16 m_type;
    u8 pad6[0x20 - 6];
    u32 m_result;
    __w64 unsigned int m_value;
};
#include "pmr/InterfaceManager_Process.h"

// FUNCTION: PMR 0x004538A0 // PSP: InterfaceManager_Process::ProcessRemoved(ProcessManager*, Process_Base*)
void InterfaceManager_Process::ProcessRemoved(ProcessManager* mgr, Process_Base* p)
{
    if (p == this && m_active)
        m_active = 0;
}

// FUNCTION: PMR 0x004538C0 // PSP: InterfaceManager_Process::SetCallBackRoutine(unsigned int, void (*)(InterfaceManager_Process*, InterfaceCallbackData*, void*), void*)
void InterfaceManager_Process::SetCallBackRoutine(u32 handle, InterfaceCallback cb, void* user)
{
    m_slots[handle].m_callback = cb;
    m_slots[handle].m_callbackData = user;
}

// FUNCTION: PMR 0x004538F0 // PSP: InterfaceManager_Process::SetInfoCallBackRoutine(unsigned int, void (*)(InterfaceManager_Process*, ThingInterfaceInfo*))
void InterfaceManager_Process::SetInfoCallBackRoutine(u32 handle, InterfaceInfoCallback cb)
{
    m_slots[handle].m_infoCallback = cb;
}

// FUNCTION: PMR 0x00453B00 // PSP: InterfaceManager_Process::SetLanguage(unsigned int)
void InterfaceManager_Process::SetLanguage(u32 language)
{
    m_language = language;
}

// FUNCTION: PMR 0x00453B10 // PSP: InterfaceManager_Process::HideInterface(unsigned int, char)
void InterfaceManager_Process::HideInterface(u32 handle, char hide)
{
    m_slots[handle].m_hidden = hide;
}

// FUNCTION: PMR 0x00453FD0 // PSP: InterfaceManager_Process::AddObject(InterfaceData*, Script_Elements*)
void InterfaceManager_Process::AddObject(InterfaceData* data, Script_Elements* elements)
{
    u32 index = data->m_numObjects++;
    data->m_objects[index].Initialize(m_processes, data, elements, m_objectCounter, index);
}

// FUNCTION: PMR 0x004541B0 // PSP: InterfaceManager_Process::LinkThingToObject(unsigned int, unsigned int, Thing_Base*)
void InterfaceManager_Process::LinkThingToObject(u32 handle, u32 controlID, Thing_Base* thing)
{
    InterfaceData* data = &m_slots[handle];
    if (data) {
        for (u32 i = 0; i < data->m_numObjects; i++) {
            if (data->m_objects[i].m_elements->m_controlID == controlID)
                data->m_objects[i].m_linkedThing = thing;
        }
    }
}

// FUNCTION: PMR 0x00454680 // PSP: InterfaceManager_Process::Startup(ProcessManager*)
bool InterfaceManager_Process::Startup(ProcessManager* mgr)
{
    return true;
}

// FUNCTION: PMR 0x00454C70 // PSP: InterfaceManager_Process::Interface_DTK_Init()
void InterfaceManager_Process::Interface_DTK_Init()
{
}

// FUNCTION: PMR 0x00454C80 // PSP: InterfaceManager_Process::Interface_DTK_Render()
void InterfaceManager_Process::Interface_DTK_Render()
{
}

// FUNCTION: PMR 0x00454C90 // PSP: InterfaceManager_Process::SetInterfaceHelpers(unsigned int, char)
void InterfaceManager_Process::SetInterfaceHelpers(u32 which, char on)
{
    switch (which) {
    case 0: m_helpers[0] = on; break;
    case 1: m_helpers[1] = on; break;
    case 2: m_helpers[2] = on; break;
    case 3: m_helpers[3] = on; break;
    case 4: m_helpers[4] = on; break;
    case 5: m_helpers[5] = on; break;
    }
}

// FUNCTION: PMR 0x00455170 // PSP: DefaultInterfaceCallback(InterfaceManager_Process*, InterfaceCallbackData*, void*)
void DefaultInterfaceCallback(InterfaceManager_Process* im, InterfaceCallbackData* data, void* user)
{
    switch (data->m_type) {
    case 6:
        data->m_result = 4;
        break;
    case 15:
        if (im->FileStreaming() && im->FileStreaming()->m_10c4)
            data->m_result = 11;
        break;
    case 17:
        im->m_queuedValue = data->m_value;
        im->m_queued = 1;
        data->m_result = 4;
        break;
    case 9:
        im->SignalGameStateChange(IMST_0);
        break;
    case 5:
        if (im->GameSettings() && im->GameSettings()->GetCodeVariable(0x198, 0, 0, 0, 0))
            im->SignalGameStateChange(IMST_1);
        break;
    }
}

#if !defined(_MSC_VER)
static_assert(__builtin_offsetof(InterfaceCallbackData, m_result) == 0x20 && __builtin_offsetof(InterfaceCallbackData, m_value) == PMR_IFCB_VALUE, "InterfaceCallbackData::m_value");
#endif

// FUNCTION: PMR 0x00456CC0 // PSP: InterfaceManager_Process::ButtonCondition(InterfaceData*, Script_Interface_ButtonCondition*)
char InterfaceManager_Process::ButtonCondition(InterfaceData* data, Script_Interface_ButtonCondition* cond)
{
    char r = 0;
    switch (cond->m_type) {
    case 0:
        r = 1;
        break;
    case 1:
        return 0;
    case 2: {
        Script_Interface_ButtonCondition_ValueCompare* cmp = cond->m_compare;
        return ValueCheck(cmp, data);
    }
    }
    return r;
}

// FUNCTION: PMR 0x004572F0 // PSP: InterfaceManager_Process::ReleaseAllUnpausedInterfaces()
void InterfaceManager_Process::ReleaseAllUnpausedInterfaces()
{
    for (u32 i = 0; i < 70; i++) {
        if (m_slots[i].m_numObjects && !m_slots[i].m_paused)
            ReleaseInterface(i);
    }
}

// FUNCTION: PMR 0x004577A0 // PSP: InterfaceManager_Process::Backup(unsigned int, unsigned char)
void InterfaceManager_Process::Backup(u32 handle, u8 key)
{
    Backup_Key(&m_slots[handle], (Script_Interface_Triggers*)0, key);
}

// FUNCTION: PMR 0x004577D0 // PSP: InterfaceManager_Process::Shutdown(ProcessManager*)
bool InterfaceManager_Process::Shutdown(ProcessManager* mgr)
{
    if (m_active)
        ReleaseAllInterfaces();
    return true;
}

// FUNCTION: PMR 0x0045A1B0 // PSP: (implicit) InterfaceObject::InterfaceObject()
InterfaceObject::InterfaceObject()
{
}

// FUNCTION: PMR 0x0045A1A0 sym=??1?$Singleton@VInterfaceManager_Process@@@@QAE@XZ
// FUNCTION: PMR 0x0045A200 sym=??_GInterfaceManager_Process@@UAEPAXI@Z
// FUNCTION: PMR 0x00456D40 // PSP: InterfaceManager_Process::InterfaceManager_Process()
InterfaceManager_Process::InterfaceManager_Process() : Process_Base(0x17E8C612, "Interface")
{
}

// FUNCTION: PMR 0x004569F0 // PSP: InterfaceManager_Process::~InterfaceManager_Process()
InterfaceManager_Process::~InterfaceManager_Process()
{
}

// FUNCTION: PMR 0x0045A1D0 // PSP: (implicit) InterfaceObject::~InterfaceObject()
InterfaceObject::~InterfaceObject()
{
}

// FUNCTION: PMR 0x0045A1E0 // PSP: InterfaceManager_Process::GetCurrentGameState()
InterfaceManager_StateTypes InterfaceManager_Process::GetCurrentGameState()
{
    return IMST_4;
}

// FUNCTION: PMR 0x0045A1F0 // PSP: InterfaceManager_Process::ButtonAction_Internal(InterfaceData*, InterfaceObject*, Script_Interface_Triggers*, Script_Ele_Button_Info*, unsigned short)
int InterfaceManager_Process::ButtonAction_Internal(InterfaceData* data, InterfaceObject* object, Script_Interface_Triggers* triggers, Script_Ele_Button_Info* info, u16 button)
{
    return 1;
}
