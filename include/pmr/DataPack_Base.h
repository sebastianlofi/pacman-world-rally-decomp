#ifndef PMR_DATAPACK_BASE_H
#define PMR_DATAPACK_BASE_H

#include "pmr/types.h"
#include "pmr/DataPack.h"

struct WGX_TileQuadrant;
class ProcessManager;
class SoundManager;
struct SoundBank3AC0;
struct Table4A3030;

class DataPack_Base
{
public:
    char* m_name;
    DataPackDir* m_entries;
    u32 m_count;
    DataPackFileHeader m_hdr;
    u8 pad[0x1000 - sizeof(DataPackFileHeader)];
    int m_handle;
    u32 m_cur;
    u8 m_1014;
    DataPack_Base();
    ~DataPack_Base();
    void Destroy();
    void CloseFile();
    void* GetScript(DataPack* p, u32 key);
    void ConstructPlatformFileName(const char* name, char* out, unsigned int size);
    bool Init(u32 count, const char* name);
    void ReloadSoundFromDataPack(int file, DataPack* p, int a2, int ctx, int a4, int a5);
    bool LoadFile(const char* name, DataPack* pack, u32 index, u32 id, u32* async, u32 flags, DataPack_SharedResourceExtractor* src, SoundManager* bank);
    void LoadDataPack(int file, DataPack* p, u32 flags, int ctx, DataPack_SharedResourceExtractor* src, SoundBank3AC0* bank);
    u32 GetDataPackIDs(char* name, u32 entry, u32* out, u32 max, int order);
    void RefreshQuadPackPtrs(DataPack* pack, WGX_TileQuadrant* o, DataPack_SharedResourceExtractor* src, ProcessManager* owner);
    void ReleaseQuadPack(WGX_TileQuadrant* o, ProcessManager* owner);
    void LoadQuadPack(int file, WGX_TileQuadrant* o, u32 numGX, DataPack_SharedResourceExtractor* src);
    void RefreshTextures(DataPack* p, DataPack_SharedResourceExtractor* src);
    void Initialize(DataPack* p, DataPack_SharedResourceExtractor* src);
    void UnInitialize(DataPack* p);
    void ReleaseDataPack(DataPack* p);
    void ReleaseDataPackSounds(DataPack* p);
};

#if defined(__LP64__) || defined(_WIN64)
void DataPack_ReleaseLoadedPack64(DataPack* p);
bool DataPack_OffsetOf64(const DataPack* p, const void* addr, u32* off);
void* DataPack_AddressAt64(const DataPack* p, u32 off);
#endif

#endif
