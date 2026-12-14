#include "pmr/types.h"
#include "pmr/TypeRegistrationObject.h"
#include "PMR/agents/d3v_things.h"

// DYNINIT: PMR 0x004F66B0
TypeRegistrationObject Thing_PMR_Kart_Base::m_TypeID(1, "Thing_PMR_Kart_Base");

PMR_KOFFSET(Thing_PMR_Kart_Base, m_script, 0x138); PMR_KOFFSET(Thing_PMR_Kart_Base, m_motion, 0x250); PMR_KOFFSET(Thing_PMR_Kart_Base, m_motionState, 0x350);
PMR_KOFFSET(Thing_PMR_Kart, m_record560, 0x560); PMR_KOFFSET(Thing_PMR_Kart, m_invincibleTimer, 0xA00); PMR_KOFFSET(Thing_PMR_Kart, m_xform1090, 0x1090);
