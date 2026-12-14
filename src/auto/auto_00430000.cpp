#include "pmr/types.h"
#include "pmr/ViewSize.h"

// FUNCTION: PMR 0x004325b0 sym=?Empty@C4325B0@@
class C4325B0 { public: void Empty(const void*); };
void C4325B0::Empty(const void*) {}

// FUNCTION: PMR 0x004325c0 sym=?Empty@C4325C0@@
class C4325C0 { public: void Empty(const void*); };
void C4325C0::Empty(const void*) {}

// FUNCTION: PMR 0x004325d0 sym=?Empty@C4325D0@@
class C4325D0 { public: void Empty(const void*); };
void C4325D0::Empty(const void*) {}

// FUNCTION: PMR 0x004325e0 sym=?Empty@C4325E0@@
class C4325E0 { public: void Empty(const void*); };
void C4325E0::Empty(const void*) {}

// FUNCTION: PMR 0x004325f0 sym=?Empty@C4325F0@@
class C4325F0 { public: void Empty(const void*); };
void C4325F0::Empty(const void*) {}

// FUNCTION: PMR 0x00432600 sym=?Empty@C432600@@
class C432600 { public: void Empty(float); };
void C432600::Empty(float) {}

// FUNCTION: PMR 0x00432610 sym=?Empty@C432610@@
class C432610 { public: void Empty(float); };
void C432610::Empty(float) {}

// FUNCTION: PMR 0x00432620 sym=?Empty@C432620@@
class C432620 { public: void Empty(int); };
void C432620::Empty(int) {}

// FUNCTION: PMR 0x00432630 sym=?Empty@C432630@@
class C432630 { public: void Empty(int); };
void C432630::Empty(int) {}

// FUNCTION: PMR 0x00432640 sym=?Empty@C432640@@
class C432640 { public: void Empty(int); };
void C432640::Empty(int) {}

// FUNCTION: PMR 0x00432650 sym=?Empty@C432650@@
class C432650 { public: void Empty(const void*); };
void C432650::Empty(const void*) {}

// FUNCTION: PMR 0x00432660 sym=?Empty@C432660@@
class C432660 { public: void Empty(const void*); };
void C432660::Empty(const void*) {}

// FUNCTION: PMR 0x00432670 sym=?Empty@C432670@@
class C432670 { public: void Empty(const void*); };
void C432670::Empty(const void*) {}

// FUNCTION: PMR 0x004329f0 sym=??_GC4329F0@@
class C4329F0 { public: C4329F0(); virtual ~C4329F0(); };
C4329F0::C4329F0() {}

// FUNCTION: PMR 0x00435ed0 sym=?C435ED0_Empty@@
void C435ED0_Empty() {}

// FUNCTION: PMR 0x004362d0 sym=?Release@C4362D0@@
class C4362D0 { public: u8 pad[PMR_ACTMGR_ENTRIES]; void* m_ptr; void Release(); };
void C4362D0::Release() { if (m_ptr) { delete m_ptr; m_ptr = 0; } }

// FUNCTION: PMR 0x00436a70 sym=?Set@C436A70@@
class C436A70 { public: u8 pad[PMR_ACTMGR_CALLBACK]; __w64 unsigned int m_a; __w64 unsigned int m_b; void Set(__w64 unsigned int a, __w64 unsigned int b); };
void C436A70::Set(__w64 unsigned int a, __w64 unsigned int b) { m_a = a; m_b = b; }

// FUNCTION: PMR 0x0043f530 sym=??_GC43F530@@
class C43F530 { public: C43F530(); virtual ~C43F530(); };
C43F530::C43F530() {}
