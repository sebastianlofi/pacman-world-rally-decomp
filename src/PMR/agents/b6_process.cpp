#include "pmr/types.h"
#include "pmr/Process_Base.h"
#include "pmr/TimeHandler.h"
#include "pmr/Singleton.h"

class ProcessManager;
class Process_Serializer;
struct WGX_TileQuadrant;

// FUNCTION: PMR 0x004765F0 // PSP: Process_Base::GetSerializeInterface()
Process_Serializer* Process_Base::GetSerializeInterface()
{
    return 0;
}
