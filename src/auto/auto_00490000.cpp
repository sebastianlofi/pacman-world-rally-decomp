#include "pmr/types.h"
#include "pmr/SoundManager.h"

// FUNCTION: PMR 0x0049E740 // PSP: SoundManager::~SoundManager()
SoundManager::~SoundManager() { DestroySoundManager(); }
