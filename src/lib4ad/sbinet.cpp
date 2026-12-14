#include "pmr/types.h"

template <class T> struct Deleter {
    void* m_owner;
    void Destroy(T* p);
};

template <class T> void Deleter<T>::Destroy(T* p)
{
    try {
        p->~T();
    } catch (...) {
        throw;
    }
}

struct NetRegistryEntry {
    virtual ~NetRegistryEntry();
};
// FUNCTION: PMR 0x004B1D20 sym=?Destroy@?$Deleter@UNetRegistryEntry@@@@QAEXPAUNetRegistryEntry@@@Z
// FUNCLET: PMR 0x004B1D62 parent=?Destroy@?$Deleter@UNetRegistryEntry@@
template struct Deleter<NetRegistryEntry>;
