#include "pmr/types.h"
#include "pmr/InputSet.h"
#include "pmr/Singleton.h"
#include "pmr/InputDeviceDI.h"
#include "pmr/ViewSize.h"

namespace IO { class InputManager : public Singleton<InputManager>
{
public:
    InputManager(InputSet* sets, unsigned int count);
    virtual ~InputManager();
    virtual bool Create_() = 0;
    virtual void Heartbeat();
    u32 m_count;
    int m_size;
    InputSet* m_items;
    void (*m_10)(int set, u32 index);
    void (*m_14)(int set, u32 index);
}; }

namespace IO {
class InputManagerPC : public InputManager
{
public:
    InputSet m_pads[4];
    __w64 unsigned int m_95B8;
    __w64 unsigned int m_95BC;
    KeyboardDI m_keyboard;
    C4785E0 m_devices;
    const u32* m_9FB0;
    InputManagerPC(__w64 unsigned int a);
    virtual ~InputManagerPC();
    virtual bool Create_();
    virtual void Heartbeat();
};
}

PMR_VIEW_SIZE_CHECK(IO::InputManagerPC, PMR_SIZEOF_InputManagerPC)

// FUNCTION: PMR 0x00476840 // PSP: IO::InputManagerPSP::InputManagerPSP() (the PC counterpart)
// FUNCTION: PMR 0x004768F0 sym=??_GInputManagerPC@IO@@UAEPAXI@Z
IO::InputManagerPC::InputManagerPC(__w64 unsigned int a) : InputManager(m_pads, 4), m_keyboard(0)
{
    m_95B8 = a;
    m_95BC = 0;
    m_9FB0 = 0;
}
