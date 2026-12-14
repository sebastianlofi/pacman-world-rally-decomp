#ifndef PMR_SBINET_SLOTS_H
#define PMR_SBINET_SLOTS_H
#include "pmr/types.h"

namespace sbi { namespace net {
class Message;
class MessageReader;
class NetObject;
class NetClass;

#ifndef PMR_SBI_MESSAGESLOT
#define PMR_SBI_MESSAGESLOT
class MessageSlot
{
public:
    virtual ~MessageSlot() {}
    virtual void OnMessage(int type, int from, MessageReader* reader) = 0;
};
#endif

#ifndef PMR_SBI_NETOBJECTUPDATESLOT
#define PMR_SBI_NETOBJECTUPDATESLOT
class NetObjectUpdateSlot
{
public:
    virtual ~NetObjectUpdateSlot() {}
    virtual void OnUpdate(int a, int b) = 0;
};
#endif

class NetClassSlot
{
public:
    virtual ~NetClassSlot() {}
    virtual void OnCreate(NetObject* object) = 0;
    virtual void OnDestroy(NetObject* object) = 0;
};
} }

#endif
