






#include "pmr/types.h"
#include "pmr/Memory.h"
#include <string.h>

class DataPack;

// FUNCTION: PMR 0x004A48A0 // PSP: DataPack_ConstructPlatformFileName_(const char*, char*, unsigned int)
void DataPack_ConstructPlatformFileName_(const char* name, char* out, unsigned int size)
{
    if (strlen(name) + 4 < size) {
        strcpy(out, name);
        strcat(out, ".xpc");
    }
}


#line 38 "C:\\Projects_PMR\\BSLibs\\Engine\\Core\\Win32\\DataGamePackLoad_Base_.cpp"
// FUNCTION: PMR 0x004A4900 // PSP: DataPack_CreateSoundMemory_(void*, unsigned int, unsigned int, unsigned int, char*, unsigned int)
void* DataPack_CreateSoundMemory_(void* pack, unsigned int size, unsigned int a, unsigned int b, char* status, unsigned int c)
{
    return sbi::Memory::Allocate(size, __FILE__, __LINE__, 0x20);
}

// FUNCTION: PMR 0x004A4920 // PSP: DataPack_FinalizeSoundLoad_(DataPack*)
void DataPack_FinalizeSoundLoad_(DataPack* pack)
{
}

// FUNCTION: PMR 0x004A4930 // PSP: DataPack_AlignToCDSectorSize_(int, unsigned int)
void DataPack_AlignToCDSectorSize_(int file, unsigned int size)
{
}

// FUNCTION: PMR 0x004A4940 // PSP: DataPack_SoundCommitPointer_()
void DataPack_SoundCommitPointer_()
{
}
