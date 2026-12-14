#include "pmr/types.h"
#include "pmr/VSlots.h"

// FUNCTION: PMR 0x00402850 sym=?Call@C402850@@
class C402850_V { public: virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void Target(); };
class C402850 { public: C402850_V* m_ptr; void Call(); };
void C402850::Call() { if (m_ptr) m_ptr->Target(); }

// FUNCTION: PMR 0x00402860 sym=?Call@C402860@@
class C402860_V { public: virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void Target(); };
class C402860 { public: C402860_V* m_ptr; void Call(); };
void C402860::Call() { if (m_ptr) m_ptr->Target(); }

// FUNCTION: PMR 0x00402870 sym=?Call@C402870@@
class C402870_V { public: virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void V3(); virtual void Target(); };
class C402870 { public: C402870_V* m_ptr; void Call(); };
void C402870::Call() { if (m_ptr) m_ptr->Target(); }
