#include "pmr/types.h"
#include "pmr/Singleton.h"
#include "pmr/ThingList.h"
#include "pmr/Memory.h"

// FUNCTION: PMR 0x00442cf0 sym=?C442CF0_Store@@
void C442CF0_Store() { ((u32&)Singleton<ThingManager_Process>::pSingleton) = 0x0; }

// FUNCTION: PMR 0x00442d10 sym=??_GC442D10@@
class C442D10 { public: C442D10(); virtual ~C442D10(); };
C442D10::C442D10() {}

// FUNCTION: PMR 0x00442d70 sym=?Release@C442D70@@
class C442D70 { public: u8 pad[0x38]; void* m_ptr; void Release(); };
void C442D70::Release() { if (m_ptr) { sbi::Memory::Deallocate(m_ptr); m_ptr = 0; } }

// FUNCTION: PMR 0x00444400 sym=??_GC444400@@
class C444400 { public: C444400(); virtual ~C444400(); };
C444400::C444400() {}

// FUNCTION: PMR 0x00447fb0 sym=?GetSlaveByType@Motion@@ // PSP: Motion::GetSlaveByType(unsigned int)
#include "pmr/MotionView.h"
class Motion { public: u8 pad[PMR_MOTION_SLAVES]; ThingList m_slaves; Thing_Base* GetSlaveByType(u32 type); };
Thing_Base* Motion::GetSlaveByType(u32 type) { return m_slaves.GetByType(type); }

// FUNCTION: PMR 0x0044a720 sym=?C44A720_Empty@@
void C44A720_Empty() {}

// FUNCTION: PMR 0x0044a970 sym=?World_GetWorldData@World_Process@@ // PSP: World_Process::World_GetWorldData()
struct C44A970_T { __w64 unsigned int m_0; __w64 unsigned int m_4; __w64 unsigned int m_8; __w64 unsigned int m_c; };
class World_Process { public: World_Process(); virtual ~World_Process(); u8 pad[sizeof(void*) == 8 ? 0x38 : 0x28]; C44A970_T* m_ptr; __w64 unsigned int World_GetWorldData(); __w64 unsigned int GetNavHolder(); __w64 unsigned int World_GetCollisionGrid(); };
__w64 unsigned int World_Process::World_GetWorldData() { __w64 unsigned int r = 0; if (m_ptr) r = m_ptr->m_0; return r; }

// FUNCTION: PMR 0x0044a9c0 sym=?GetNavHolder@World_Process@@ // PSP: World_Process::GetNavHolder()
__w64 unsigned int World_Process::GetNavHolder() { __w64 unsigned int r = 0; if (m_ptr) r = m_ptr->m_c; return r; }

// FUNCTION: PMR 0x0044a9d0 sym=?Get@C44A9D0@@
struct C44A9D0_T { void* pad[0x8 / 4]; __w64 unsigned int m_value; };   // WorldData (m_volumeGrid)
class C44A9D0 { public: u8 pad[sizeof(void*) == 8 ? 0x40 : 0x2c]; C44A9D0_T* m_ptr; __w64 unsigned int Get(); };   // World_Process (m_2c)
__w64 unsigned int C44A9D0::Get() { __w64 unsigned int r = 0; if (m_ptr) r = m_ptr->m_value; return r; }

// FUNCTION: PMR 0x0044ac10 sym=?World_GetCollisionGrid@World_Process@@ // PSP: World_Process::World_GetCollisionGrid()
__w64 unsigned int World_Process::World_GetCollisionGrid() { __w64 unsigned int r = 0; if (m_ptr) r = m_ptr->m_4; return r; }

// FUNCTION: PMR 0x0044ac20 sym=?Set@C44AC20@@
class C44AC20 { public: u8 pad[sizeof(void*) == 8 ? 0x40 : 0x2c]; __w64 unsigned int m_value; void Set(__w64 unsigned int v); };   // World_Process::SetInfo (m_2c)
void C44AC20::Set(__w64 unsigned int v) { m_value = v; }
