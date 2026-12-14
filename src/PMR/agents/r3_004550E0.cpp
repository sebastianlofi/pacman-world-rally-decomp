#include "pmr/types.h"
#include "pmr/VSlots.h"
#include "pmr/Singleton.h"

#define VSLOTS4(a) virtual void a##0(); virtual void a##1(); virtual void a##2(); virtual void a##3();
#define VSLOTS16(a) VSLOTS4(a##0) VSLOTS4(a##1) VSLOTS4(a##2) VSLOTS4(a##3)
class JpInput { public: virtual void a00(); PMR_VDTOR_2ND virtual void a01(); virtual void a02(); virtual void a03(); VSLOTS4(a1)
    virtual void a20(); virtual void a21(); virtual void a22(); PMR_GS_SERIALIZER_SLOTS virtual void a23(); VSLOTS4(a3)
    virtual void b0(); virtual void b1(); virtual void b2();
    virtual u32 GetDevice(u32 i); };
namespace IO { class InputManager { public: u16 GetButtonValue(u32 action, u32 device); }; }
#include "pmr/InterfaceManager_Process.h"

// FUNCTION: PMR 0x004550E0 // PSP: InterfaceManager_Process::GetButtonPress(IO::InputSetID, InterfaceDirectionalButton) const
u8 InterfaceManager_Process::GetButtonPress(u32 owner, int key)
{
    bool pressed = false;
    u32 dev = ((JpInput*&)Singleton<GameSettings_Process>::pSingleton)->GetDevice(key);
    if (owner != 0xFFFFFFFE) {
        if (owner == 0xFFFFFFFF) {
            for (u32 i = 0; i < 4; i++) {
                u16 v = Singleton<IO::InputManager>::pSingleton->GetButtonValue(i, dev);
                if (m_prev[i][key] < 0xC000 && v >= 0xC000) {
                    pressed = true;
                    break;
                }
            }
        } else {
            u16 v = Singleton<IO::InputManager>::pSingleton->GetButtonValue(owner, dev);
            if (m_prev[owner][key] < 0xC000 && v >= 0xC000)
                pressed = true;
        }
    }
    return pressed;
}
