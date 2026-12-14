#include "pmr/types.h"
#include "pmr/Singleton.h"
#include "pmr/InterfaceManager_Process.h"
#include "pmr/ViewSize.h"

// FUNCTION: PMR 0x00451c70 sym=?Set@C451C70@@
class C451C70 { public: u8 pad[PMR_TRIGGERS_NUMTARGETS]; u32 m_value; void Set(u32 v); };
void C451C70::Set(u32 v) { m_value = v; }

// FUNCTION: PMR 0x00451d20 sym=?C451D20_True@@
bool C451D20_True() { return true; }

// FUNCTION: PMR 0x00453870 sym=??_GC453870@@
class C453870 { public: C453870(); virtual ~C453870(); };
C453870::C453870() {}

// FUNCTION: PMR 0x00453890 sym=?C453890_Empty@@
void C453890_Empty() {}

// FUNCTION: PMR 0x004545a0 sym=?CacheInterfaceKill@InterfaceManager_Process@@ // PSP: InterfaceManager_Process::CacheInterfaceKill(Script_Interface*)
void InterfaceManager_Process::CacheInterfaceKill(Script_Interface* v) { m_c2088p = v; }

// FUNCTION: PMR 0x004545b0 sym=?SetStateInterfaceEnd_Callback@InterfaceManager_Process@@ // PSP: InterfaceManager_Process::SetStateInterfaceEnd_Callback(void (*)(InterfaceManager_Process*, unsigned int, void*), void*)
void InterfaceManager_Process::SetStateInterfaceEnd_Callback(InterfaceEndCallback cb, void* user) { m_endCallback = cb; m_endUser = user; }

// FUNCTION: PMR 0x0045b1f0 sym=?C45B1F0_Empty@@
void C45B1F0_Empty() {}
