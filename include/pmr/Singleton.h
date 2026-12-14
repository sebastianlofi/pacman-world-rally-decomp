#ifndef PMR_SINGLETON_H
#define PMR_SINGLETON_H

namespace Gfx { class GFX_Base; }
namespace IO { class InputManager; }
namespace sbi { class DistributedInterval; }
class Input_Process;
class GameSettings_Process;
class INIParser;
class StreamingAudio;
class FMVideo;
class ThingManager_Process;
class World_Process;
class Players_Process;
class InterfaceManager_Process;
class SoundManager_Process;
class ForceFeedback_Process;
class DynamicObjectManager_Process;

template <class T> class Singleton
{
public:
    Singleton()
    {
#if defined(_MSC_VER)
        int offset = (int)(T*)1 - (int)(Singleton<T>*)(T*)1;
        pSingleton = (T*)((int)this + offset);
#else
        pSingleton = static_cast<T*>(this);
#endif
    }
    ~Singleton() { pSingleton = 0; }

    static T* GetSingletonPtr() { return pSingleton; }
    static T* pSingleton;
};
template <class T> T* Singleton<T>::pSingleton = 0;

#endif
