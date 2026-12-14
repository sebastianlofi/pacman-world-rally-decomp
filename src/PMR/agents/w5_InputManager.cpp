#include "pmr/types.h"
#include "pmr/InputSet.h"
#include "pmr/InputDeviceDI.h"

struct _GUID;
struct IUnknown;
extern "C" __declspec(dllimport) void* __stdcall GetModuleHandleA(const char* name);
extern "C" long __stdcall DirectInput8Create(void* inst, u32 version, const _GUID& iid, void** out, IUnknown* outer);
extern "C" const _GUID IID_IDirectInput8A;

namespace IO {
typedef int InputSetID;
class InputSet476660 : public InputSet
{
public:
    int Attach(InputDevice* device) { return AddDevice(*device); }
};
}
bool EnumControllers_4775B0(u32 hwnd, IDInput* di);   // keyboards
bool EnumDevices_4787B0(u32 hwnd, IDInput* di);       // mice

namespace IO {
class InputManagerPC
{
public:
    virtual ~InputManagerPC();
    virtual bool Create_();
    u32 m_4;
    u32 m_numSets;
    InputSet* m_C;
    void (*m_attached)(InputSetID set, u32 r);
    void (*m_14)(InputSetID set, u32 r);
    InputSet476660 m_sets[4];
    __w64 unsigned int m_hwnd;
    IDInput* m_dinput;
    KeyboardDI m_keyboard;
    C4785E0 m_pads;
    const u32* m_padTypes;
};
}

// FUNCTION: PMR 0x00476660 // PSP: IO::InputManagerPSP::Create_() (the PC's DirectInput version)
bool IO::InputManagerPC::Create_()
{
    bool ok = true;
    if (DirectInput8Create(GetModuleHandleA(0), 0x800, IID_IDirectInput8A, (void**)&m_dinput, 0) < 0)
        return false;
    if (!EnumControllers_4775B0(m_hwnd, m_dinput))
        ok = false;
    int r = m_sets[0].Attach(&m_keyboard);
    if (m_attached)
        m_attached(0, r);
    r = m_sets[1].Attach(&m_keyboard);
    if (m_attached)
        m_attached(1, r);
    if (!EnumDevices_4787B0(m_hwnd, m_dinput))
        ok = false;
    C4785E0* pads = &m_pads;
    pads->EnumDevices(m_hwnd, m_dinput);
    for (u32 i = 0; i < m_numSets; i++)
    {
        int idx = pads->FindDevice(i, m_padTypes);
        if (idx != -1)
        {
            r = m_sets[i].Attach(pads->m_devices[idx].m_17C ? &pads->m_devices[idx] : 0);
            if (m_attached)
                m_attached(i, r);
        }
    }
    return ok;
}
