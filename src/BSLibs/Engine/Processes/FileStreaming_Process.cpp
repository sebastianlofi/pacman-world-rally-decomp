#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/Memory.h"
#include "pmr/Process_Base.h"
#include "pmr/TimeHandler.h"
#include "pmr/Array.h"
#include "pmr/DataPack.h"
#include "pmr/DataPack_Base.h"
#include <string.h>
#if defined(_MSC_VER) && !defined(__clang__)
extern template class Array<WGX_TileQuadrant*>;
#endif
#line 14 "C:\\Projects_PMR\\BSLibs\\Engine\\Processes\\FileStreaming_Process.cpp"

extern "C" int sprintf(char* buf, const char* fmt, ...);
void Dprintf(const char* fmt, ...);
int File_Open(u32 device, const char* path, u32 mode, int* error);
void File_Close(int file);
void File_Read(int file, int size, void* buf);
bool FileManager_Is_CD();
unsigned long StartThread(void(__cdecl* start)(void*), void* arg, unsigned priority);
void EndThread();
void AudioLib_DestroySong();

class WGX_TileBase;
#if defined(_MSC_VER)
class GameBase { public: u32 m_0; char m_map[0x40]; };
#else
class GameBase { public: void* m_0;  char m_map[0x40]; };
#endif
class ProcessManager
{
public:
    Process_Base* GetProcess(u32 id);
    void* m_entries;
    GameBase* m_game;
};
class Tiles_Process
{
public:
    void UnloadTile(WGX_TileBase* t);
    void LoadTile(WGX_TileBase* t);
    void TileHeartbeat(WGX_TileBase* t, u32 ms);
};
class Triggers_Process { public: void Freeze(char on); };
class ThingList { public: void RemoveReleasedThings(); };
struct ThingWatch { u8 pad[PMR_VIEW_SIZE(4, 8)]; __w64 unsigned int m_4; };
struct ThingView { u8 pad[PMR_VIEW_SIZE(0x2C, 0x40)]; ThingWatch* m_watch; };
class ThingManager_Process
{
public:
#if defined(_WIN64)
    void InvalidateRange(long long begin, long long end);
#else
    void InvalidateRange(long begin, long end);
#endif
    u8 pad[PMR_VIEW_SIZE(0xE8, 0x138)];
    ThingView* m_view;
    u8 padec[PMR_VIEW_SIZE(0x110 - 0xEC, 0x48)];
    ThingList m_moving;
};
#include "pmr/SoundManager.h"

struct QuadPackId { union { u32 m_packId; struct { u32 m_pack : 16; u32 m_gx : 16; }; }; };
#if defined(_MSC_VER)
struct QuadPackCache { u32 m_data; u32 m_size; };
#else
struct QuadPackCache { __w64 unsigned int m_data; __w64 unsigned int m_size; };
#endif
struct QuadTiles { u8 m_loaded; u8 pad1[7]; u32 m_count; WGX_TileBase** m_tiles; };
class WGX_TileQuadrant
{
public:
    u32 m_id;
#if defined(_MSC_VER)
    u8 pad4[0x24];
    u32 m_numGX;
    u32 m_data;
    u32 m_30;
    u8 pad34[4];
    u32 m_hasDeps;
#else
    u8 pad4[0x2C];
    u32 m_numGX;
    __w64 unsigned int m_data;
    __w64 unsigned int m_30;
    u8 pad34[8];
    __w64 unsigned int m_hasDeps;   // WGX_TileQuadrant::m_bounds
#endif
    u32 m_depCount;
    u32* m_deps;
    QuadPackHeader* m_def;
    QuadPackCache* m_cache;
    QuadTiles* m_tiles;
    u8 m_loaded;
    u8 m_active;
    u8 pad52[2];
    QuadPackId m_id54;
    u32 m_offset;
    u32 m_size;
#if defined(_MSC_VER)
    u8 pad60[0x10];
#else
    u8 pad60[0x18];
#endif
};

struct QuadPackRecord { u32 m_version; u32 m_key; u32 m_numGX; QuadPackId m_id; u32 m_size; u32 m_offset; };
// The world's tile settings (only what LoadQuadrants_Internal reads).
class WGX_TileSettings { public: const char* m_0; u8 pad4[0xC]; const char* m_name; u32 m_numGX; };
// GLOBAL: PMR 0x0080C3D8
static union { DataPackFileHeader g_packHdr; QuadPackRecord g_packRecs[150]; };

struct StreamingPackTypeData { u32 m_key; u32 m_count; u32 m_type; };
struct StreamRecord
{
    u8 m_used;
    u8 m_loaded;
    u8 m_initialized;
    u8 pad3;
    const char* m_name;
    u32 m_type;
    u32 m_refCount;
    u8 m_10;
    u8 pad11[3];
    DataPack m_pack;
};
struct StreamFile { StreamingPackTypeData m_desc; StreamRecord* m_records; };

class FileStreaming_Process;
class DataPack_PTR
{
public:
    DataPack_PTR(const void* p);
    void* GetPtr();
    static void Init(FileStreaming_Process* p);
    u8 m_type;
    u8 m_pack;
    u32 m_offset;
    static FileStreaming_Process* m_pFileStreamingProcess;
};
// GLOBAL: PMR 0x0080D1E8
FileStreaming_Process* DataPack_PTR::m_pFileStreamingProcess;

class FileStreaming_Process : public Process_Base, public DataPack_SharedResourceExtractor
{
public:
    FileStreaming_Process();
    virtual ~FileStreaming_Process();
    virtual void ProcessAdded(ProcessManager* mgr, Process_Base* p);
    virtual void Heartbeat(ProcessManager* mgr);
    virtual bool Shutdown(ProcessManager* mgr);
    virtual bool Startup(ProcessManager* mgr);
    virtual void ProcessRemoved(ProcessManager* mgr, Process_Base* p);
    virtual int LoadSharedResources(char* name, u32 type, char async);
    virtual DataPack* InitializeSharedResources(u32 index, char queue);

    u32 GetNumAvailableQuadPacks();
    void InitializeAllQuads(WGX_TileQuadrant* quads, u32 count, DataPack* pack, WGX_TileSettings* settings);
    void HeartbeatManagedTiles();
    void LoadQuadPacks(WGX_TileQuadrant** quads, u32 count, char, u32);
    bool StallWhileLoadingThreadRunning();
    void LoadDataPack_Internal();
    void LoadQuadrants_Internal(char load);
    int GetPackID(char* name, u32 key, u32 type);
    bool ReleaseDataPack(u32 index, u32 key, char keep);
    DataPack* InitializeDataPack(u32 index, u32 key, char queue);
    DataPack* UnInitializeDataPack(u32 index, u32 key);
    DataPack* GetDataPack(u32 index, u32 key);
    u32 GetDataPackIDs(char* name, u32 key, u32* out, u32 max, int order);
    void CloseDataPackFile();
    void* GetScript(DataPack* p, u32 key);
    void RefreshTextures(DataPack* p);
    void InitializePack(DataPack* p);
    void GetDataPackPTR(const void* p, DataPack_PTR& out);
    void* GetDataFromDataPackPTR(const DataPack_PTR& ptr);
    void Destroy();
    void LoadingThread();
    bool ReleaseAllDataPacks(u32 key, char force);
    void Uninitialize();
    int LoadDataPack(char* name, u32 key, u32 type, char async, u32 mode);
    void Initialize();
    void SetActiveQuadrants(WGX_TileQuadrant** quads, u32 count);
    bool Create(u32 count, StreamingPackTypeData* types, const char* pack);
    void ReleaseQuadPacks();

    DataPack_Base m_dataPack;
    ProcessManager* m_pProcessManager;
    Tiles_Process* m_tiles;
    Triggers_Process* m_triggers;
    ThingManager_Process* m_thingManager;
    SoundManager_Process* m_sound;
    StreamFile* m_files;
    StreamRecord* m_loadRecord;
    StreamRecord* m_releasePacks[10];
    WGX_TileQuadrant* m_baseQuad;
    WGX_TileQuadrant** m_activeQuads;
    WGX_TileQuadrant** m_loadQuads;
    WGX_TileQuadrant** m_releaseQuads;
    WGX_TileQuadrant* m_quads;
    DataPack* m_quadDataPack;
    WGX_TileSettings* m_tileSettings;
    u32 m_numQuads;
    u32 m_numActiveQuads;
    u32 m_numLoadQuads;
    u32 m_numReleaseQuads;
    u32 m_numReleasePacks;
    int m_quadFile;
    u32 m_loadKey;
    u32 m_loadMode;
    int m_quadPackType;
    int m_sharedPackType;
    u32 m_numTypes;
    u8 m_threadRunning;
    u8 m_threadLoadQuadrants;
    u8 m_threadLoadDataPack;
    u8 m_initialized;
    int m_tileTimer;
};

// FUNCTION: PMR 0x00466B50 // PSP: FileStreaming_Process::ProcessAdded(ProcessManager*, Process_Base*)
void FileStreaming_Process::ProcessAdded(ProcessManager* mgr, Process_Base* p)
{
    if (p == this) {
        m_pProcessManager = mgr;
        m_tiles = (Tiles_Process*)mgr->GetProcess(0x128C19D9);
        m_thingManager = (ThingManager_Process*)mgr->GetProcess(0x128ABB0F);
        m_sound = static_cast<SoundManager_Process*>(mgr->GetProcess(0x128AB8F6));
        m_triggers = (Triggers_Process*)mgr->GetProcess(0x128C3ECC);
    } else {
        switch (p->m_id) {
        case 0x128C3ECC:
            m_triggers = (Triggers_Process*)p;
            break;
        case 0x128C19D9:
            m_tiles = (Tiles_Process*)p;
            break;
        case 0x128ABB0F:
            m_thingManager = (ThingManager_Process*)p;
            break;
        case 0x128AB8F6:
            m_sound = static_cast<SoundManager_Process*>(p);
            break;
        }
    }
    if (m_tiles)
        m_active = 1;
}

// FUNCTION: PMR 0x00466C20 // PSP: FileStreaming_Process::ProcessRemoved(ProcessManager*, Process_Base*)
void FileStreaming_Process::ProcessRemoved(ProcessManager* mgr, Process_Base* p)
{
    if (p == this) {
        m_active = 0;
        return;
    }
    switch (p->m_id) {
    case 0x128C3ECC:
        m_triggers = 0;
        break;
    case 0x128C19D9:
        m_tiles = 0;
        break;
    case 0x128ABB0F:
        m_thingManager = 0;
        break;
    case 0x128AB8F6:
        m_sound = 0;
        break;
    }
    if (!m_tiles)
        m_active = 0;
}

// FUNCTION: PMR 0x00466C80 // PSP: FileStreaming_Process::GetNumAvailableQuadPacks()
u32 FileStreaming_Process::GetNumAvailableQuadPacks()
{
    u32 r = 0xFFFFFFFF;
    if (m_quadPackType != -1)
        r = m_files[m_quadPackType].m_desc.m_count;
    return r;
}

// FUNCTION: PMR 0x00466CA0 // PSP: FileStreaming_Process::InitializeAllQuads(WGX_TileQuadrant*, unsigned int, DataPack*, WGX_TileSettings*)
void FileStreaming_Process::InitializeAllQuads(WGX_TileQuadrant* quads, u32 count, DataPack* pack, WGX_TileSettings* settings)
{
    m_quadDataPack = pack;
    m_tileSettings = settings;
    m_numQuads = count;
    if (count > 0) {
        m_quads = quads;
        for (u32 i = 0; i < m_numQuads; i++) {
            WGX_TileQuadrant* q = &m_quads[i];
            if (!q->m_hasDeps) {
                m_baseQuad = q;
            } else {
                for (u32 j = 0; j < q->m_depCount; j++) {
                    for (u32 k = 0; k < m_numQuads; k++) {
                        if (k != i && m_quads[k].m_id == q->m_deps[j]) {
                            q->m_deps[j] = k;
                            break;
                        }
                    }
                }
            }
        }
    } else {
        m_quads = 0;
    }
}

// FUNCTION: PMR 0x00466D70 // PSP: FileStreaming_Process::HeartbeatManagedTiles()
void FileStreaming_Process::HeartbeatManagedTiles()
{
    if (m_thingManager && m_thingManager->m_view && m_thingManager->m_view->m_watch && m_thingManager->m_view->m_watch->m_4) {
        m_activeQuads[m_numActiveQuads] = m_baseQuad;
        m_tileTimer += g_iDeltaTimeMS;
        if (m_tileTimer > 500) {
            m_tileTimer -= 500;
            for (u32 i = 0; i < m_numActiveQuads + 1; i++) {
                if (i < m_numActiveQuads || (m_baseQuad && m_baseQuad->m_loaded)) {
                    if (m_activeQuads[i] && m_activeQuads[i]->m_active) {
                        for (u32 j = 0; j < m_activeQuads[i]->m_tiles->m_count; j++)
                            m_tiles->TileHeartbeat(m_activeQuads[i]->m_tiles->m_tiles[j], 500);
                    }
                }
            }
        }
    }
}

// FUNCTION: PMR 0x00466E80 // PSP: FileStreaming_Process::LoadQuadPacks(WGX_TileQuadrant**, unsigned int, char, unsigned int)
void FileStreaming_Process::LoadQuadPacks(WGX_TileQuadrant** quads, u32 count, char, u32)
{
    for (u32 i = 0; i < count; i++) {
        WGX_TileQuadrant* q = quads[i];
        if (q->m_loaded)
            continue;
        if (q->m_data) {
            m_dataPack.RefreshQuadPackPtrs(m_quadDataPack, q, this, m_pProcessManager);
            quads[i]->m_loaded = 1;
        } else if (!q->m_numGX) {
            q->m_loaded = 1;
        } else if (q->m_cache) {
            quads[i]->m_data = quads[i]->m_cache->m_data;
            quads[i]->m_30 = quads[i]->m_cache->m_size;
            quads[i]->m_loaded = 1;
        } else {
            m_loadQuads[m_numLoadQuads] = q;
            m_numLoadQuads++;
        }
    }
}

// FUNCTION: PMR 0x00466F40 // PSP: FileStreaming_Process::StallWhileLoadingThreadRunning()
bool FileStreaming_Process::StallWhileLoadingThreadRunning()
{
#if defined(_MSC_VER) && !defined(__clang__)
    while (m_threadRunning)
        ;
#else
    while (__atomic_load_n(&m_threadRunning, __ATOMIC_ACQUIRE))
        ;
#endif
    return true;
}

// FUNCTION: PMR 0x00466F50 // PSP: FileStreaming_Process::LoadDataPack_Internal()
void FileStreaming_Process::LoadDataPack_Internal()
{
    StreamRecord* r = m_loadRecord;
    if (r) {
        m_loadRecord = 0;
        r->m_loaded = 1;
        u32 async;
        m_dataPack.LoadFile(r->m_name, &r->m_pack, m_loadKey, r->m_type, &async, m_loadMode, this, m_sound);
    }
}

// FUNCTION: PMR 0x00466FA0 // PSP: FileStreaming_Process::LoadQuadrants_Internal(char)
void FileStreaming_Process::LoadQuadrants_Internal(char load)
{
    char name[0x80];
    char msg[0x100];
    if (m_quadFile == -1) {
        const char* path = m_tileSettings->m_name;
        if (path)
            m_dataPack.ConstructPlatformFileName(path, name, 0x80);
        else
            m_dataPack.ConstructPlatformFileName(m_pProcessManager->m_game->m_map, name, 0x80);
        m_dataPack.CloseFile();
        m_quadFile = File_Open(0, name, 0, 0);
        if (m_quadFile != -1 && m_quads->m_offset == 0) {
            File_Read(m_quadFile, 0x10, &g_packHdr);
            if (g_packHdr.m_magic0 != 0x20100A0 || g_packHdr.m_magic1 != 0x40100AF)
                goto fail;
            if (g_packHdr.m_version != 0x10B) {
                Dprintf("\n*The world format is different %s. Packfile:%d,  Code:%d\n", m_tileSettings->m_0, g_packHdr.m_version, 0x10B);
                m_numLoadQuads = 0;
                return;
            }
            u32 n = g_packHdr.m_count;
            u32 size = g_packHdr.m_count * sizeof(QuadPackRecord);
            File_Read(m_quadFile, size, g_packRecs);
            for (u32 i = 0; i < m_numQuads; i++) {
                WGX_TileQuadrant* q = &m_quads[i];
                u32 j;
                u32 alt = 0;
                for (j = 0; j < n; j++) {
                    u32 gx = g_packRecs[j].m_id.m_gx;
                    if (g_packRecs[j].m_key == m_files[m_quadPackType].m_desc.m_key) {
                        if (g_packRecs[j].m_key == m_files[m_quadPackType].m_desc.m_key && g_packRecs[j].m_numGX == m_tileSettings->m_numGX && g_packRecs[j].m_id.m_packId == q->m_id54.m_packId && gx == q->m_numGX) {
                            if (g_packRecs[j].m_version != 0x10B)
                                Dprintf("\n*The world format is different %s. Packfile:%d,  Code:%d\n", m_tileSettings->m_name, g_packRecs[j].m_version, 0x10B);
                            else {
                                q->m_size = g_packRecs[j].m_size;
                                q->m_offset = g_packRecs[j].m_offset + size + 0x10;
                            }
                            break;
                        }
                        if (g_packRecs[j].m_key == m_files[m_quadPackType].m_desc.m_key && g_packRecs[j].m_numGX == m_tileSettings->m_numGX && g_packRecs[j].m_id.m_pack == q->m_id54.m_pack)
                            alt = gx;
                    }
                }
                if (j == n) {
                    if (!alt)
                        sprintf(msg, "The quadrant pack could not be found, Pack ID = %d Num GX = %d\nYou need to repack the world using the latest BrainCore\n", q->m_id54.m_pack, q->m_numGX);
                    else
                        sprintf(msg, "The quadrant pack could not be found, Pack ID = %d Num GX = %d\nThe quadrant pack contains a pack with the same ID however the Num GX = %d\nYou need to repack the world using the latest BrainCore\n", q->m_id54.m_pack, q->m_numGX, alt);
                    Dprintf(msg);
                }
            }
        }
        if (m_quadFile == -1) {
fail:
            m_numLoadQuads = 0;
            return;
        }
    }
    for (u32 i = 0; i < m_numLoadQuads; i++) {
        WGX_TileQuadrant* q = m_loadQuads[i];
        if (q->m_data == 0) {
            m_dataPack.LoadQuadPack(m_quadFile, q, m_tileSettings->m_numGX, this);
            if (load) {
                m_dataPack.RefreshQuadPackPtrs(m_quadDataPack, m_loadQuads[i], this, m_pProcessManager);
                m_loadQuads[i]->m_loaded = 1;
            }
        }
    }
    if (!FileManager_Is_CD()) {
        File_Close(m_quadFile);
        m_quadFile = -1;
    }
    m_numLoadQuads = 0;
}

// FUNCTION: PMR 0x00467310 // PSP: FileStreaming_Process::GetPackID(char*, unsigned int, unsigned int)
int FileStreaming_Process::GetPackID(char* name, u32 key, u32 type)
{
    u32 i;
    for (i = 0; i < m_numTypes; i++)
        if (m_files[i].m_desc.m_key == key)
            break;
    if (i >= m_numTypes)
        return -1;
    for (u32 j = 0; j < m_files[i].m_desc.m_count; j++) {
        StreamRecord* r = &m_files[i].m_records[j];
        if (r->m_used && r->m_type == type && (name == r->m_name || strcmp(name, r->m_name) == 0))
            return j;
    }
    return -1;
}

// FUNCTION: PMR 0x004673D0 // PSP: FileStreaming_Process::ReleaseDataPack(unsigned int, unsigned int, char)
bool FileStreaming_Process::ReleaseDataPack(u32 index, u32 key, char keep)
{
    u32 i;
    for (i = 0; i < m_numTypes; i++)
        if (m_files[i].m_desc.m_key == key)
            break;
    if (i < m_numTypes && index < m_files[i].m_desc.m_count) {
        if (m_files[i].m_records[index].m_used) {
            StreamRecord* r = &m_files[i].m_records[index];
            if (!r->m_loaded) {
                r->m_used = 0;
                return true;
            }
            if (!keep) {
                m_files[i].m_records[index].m_refCount--;
                if (m_files[i].m_records[index].m_refCount != 0)
                    return true;
                r = &m_files[i].m_records[index];

            }
            if (!r->m_initialized)
                r->m_pack.m_texCount = 0;
            if (m_thingManager)
                m_thingManager->InvalidateRange(m_files[i].m_records[index].m_pack.m_base,
                    m_files[i].m_records[index].m_pack.m_base + m_files[i].m_records[index].m_pack.m_dataSize);
            if (m_files[i].m_records[index].m_pack.m_bankLoaded)
                AudioLib_DestroySong();
            m_releasePacks[m_numReleasePacks] = &m_files[i].m_records[index];
            m_numReleasePacks++;
        }
        return true;
    }
    return false;
}

// FUNCTION: PMR 0x00467500 // PSP: FileStreaming_Process::InitializeDataPack(unsigned int, unsigned int, char)
DataPack* FileStreaming_Process::InitializeDataPack(u32 index, u32 key, char queue)
{
    u32 i;
    for (i = 0; i < m_numTypes; i++)
        if (m_files[i].m_desc.m_key == key)
            break;
    if (i < m_numTypes && index < m_files[i].m_desc.m_count) {
        if (m_files[i].m_records[index].m_used) {
            StreamRecord* r = &m_files[i].m_records[index];
            if (r->m_loaded) {
                if (!r->m_initialized && queue)
                    m_dataPack.Initialize(&r->m_pack, this);
                m_files[i].m_records[index].m_initialized = 1;
                return &m_files[i].m_records[index].m_pack;
            }
        }
    }
    return 0;
}

// FUNCTION: PMR 0x004675C0 // PSP: FileStreaming_Process::UnInitializeDataPack(unsigned int, unsigned int)
DataPack* FileStreaming_Process::UnInitializeDataPack(u32 index, u32 key)
{
    u32 i;
    for (i = 0; i < m_numTypes; i++)
        if (m_files[i].m_desc.m_key == key)
            break;
    if (i < m_numTypes && index < m_files[i].m_desc.m_count) {
        if (m_files[i].m_records[index].m_used && m_files[i].m_records[index].m_loaded) {
            if (m_files[i].m_records[index].m_initialized) {
                m_dataPack.UnInitialize(&m_files[i].m_records[index].m_pack);
                m_files[i].m_records[index].m_initialized = 0;
            }
            return &m_files[i].m_records[index].m_pack;
        }
    }
    return 0;
}

// FUNCTION: PMR 0x00467670 // PSP: FileStreaming_Process::GetDataPack(unsigned int, unsigned int)
DataPack* FileStreaming_Process::GetDataPack(u32 index, u32 key)
{
    u32 i;
    for (i = 0; i < m_numTypes; i++)
        if (m_files[i].m_desc.m_key == key)
            break;
    if (i < m_numTypes && index < m_files[i].m_desc.m_count) {
        if (m_files[i].m_records[index].m_used && m_files[i].m_records[index].m_loaded)
            return &m_files[i].m_records[index].m_pack;
    }
    return 0;
}

// FUNCTION: PMR 0x004676E0 // PSP: FileStreaming_Process::GetDataPackIDs(char*, unsigned int, unsigned int*, unsigned int, DataPack_Base::EDataPackSortType)
u32 FileStreaming_Process::GetDataPackIDs(char* name, u32 key, u32* out, u32 max, int order)
{
    return m_dataPack.GetDataPackIDs(name, key, out, max, order);
}

// FUNCTION: PMR 0x004676F0 // PSP: FileStreaming_Process::CloseDataPackFile()
void FileStreaming_Process::CloseDataPackFile()
{
    m_dataPack.CloseFile();
}

// FUNCTION: PMR 0x00467700 // PSP: FileStreaming_Process::GetScript(DataPack*, unsigned int)
void* FileStreaming_Process::GetScript(DataPack* p, u32 key)
{
    return m_dataPack.GetScript(p, key);
}

// FUNCTION: PMR 0x00467710 // PSP: FileStreaming_Process::RefreshTextures(DataPack*)
void FileStreaming_Process::RefreshTextures(DataPack* p)
{
    m_dataPack.RefreshTextures(p, this);
}

// FUNCTION: PMR 0x00467740 // PSP: FileStreaming_Process::InitializePack(DataPack*)
void FileStreaming_Process::InitializePack(DataPack* p)
{
    m_dataPack.Initialize(p, this);
}

// FUNCTION: PMR 0x00467770 // PSP: FileStreaming_Process::Shutdown(ProcessManager*)
bool FileStreaming_Process::Shutdown(ProcessManager* mgr)
{
    return true;
}

// FUNCTION: PMR 0x00467780 // PSP: FileStreaming_Process::Startup(ProcessManager*)
bool FileStreaming_Process::Startup(ProcessManager* mgr)
{
    return true;
}

// FUNCTION: PMR 0x00467790 // PSP: FileStreaming_Process::GetDataPackPTR(const void*, DataPack_PTR&)
void FileStreaming_Process::GetDataPackPTR(const void* p, DataPack_PTR& out)
{
    out.m_offset = (u32)-1;
    for (u32 i = 0; i < m_numTypes; i++) {
        u32 j;
        StreamFile* f;
        for (j = 0, f = &m_files[i]; j < m_files[i].m_desc.m_count; j++) {
            StreamRecord* r = &f->m_records[j];
#if defined(__LP64__) || defined(_WIN64)
            u32 off;
            if (f->m_records && r->m_loaded && DataPack_OffsetOf64(&r->m_pack, p, &off) && off != 0
                && off < r->m_pack.m_dataSize) {
                out.m_type = (u8)i;
                out.m_pack = (u8)j;
                out.m_offset = off;
                break;
            }
#else
            if (f->m_records && r->m_loaded && (__w64 unsigned int)p > r->m_pack.m_base
                && (__w64 unsigned int)p < r->m_pack.m_base + r->m_pack.m_dataSize) {
                out.m_type = (u8)i;
                out.m_pack = (u8)j;
                out.m_offset = (u32)((__w64 unsigned int)p - r->m_pack.m_base);
                break;
            }
#endif
        }
    }
}

// FUNCTION: PMR 0x00467850 // PSP: FileStreaming_Process::GetDataFromDataPackPTR(const DataPack_PTR&)
void* FileStreaming_Process::GetDataFromDataPackPTR(const DataPack_PTR& ptr)
{
    __w64 unsigned int r = 0;
    if (ptr.m_type < m_numTypes) {
        if (ptr.m_pack < m_files[ptr.m_type].m_desc.m_count) {
            StreamRecord* rec = &m_files[ptr.m_type].m_records[ptr.m_pack];
#if defined(__LP64__) || defined(_WIN64)
            if (rec->m_loaded && ptr.m_offset < rec->m_pack.m_dataSize)
                r = (__w64 unsigned int)DataPack_AddressAt64(&rec->m_pack, ptr.m_offset);
#else
            if (rec->m_loaded && ptr.m_offset < rec->m_pack.m_dataSize)
                r = rec->m_pack.m_base + ptr.m_offset;
#endif
        }
    }
    return (void*)r;
}

// FUNCTION: PMR 0x004678B0 // PSP: static DataPack_PTR::Init(FileStreaming_Process*)
void DataPack_PTR::Init(FileStreaming_Process* p)
{
    m_pFileStreamingProcess = p;
}

// FUNCTION: PMR 0x004678C0 // PSP: DataPack_PTR::DataPack_PTR(const void*)
DataPack_PTR::DataPack_PTR(const void* p)
{
    if (m_pFileStreamingProcess)
        m_pFileStreamingProcess->GetDataPackPTR(p, *this);
}

// FUNCTION: PMR 0x004678E0 // PSP: DataPack_PTR::GetPtr()
void* DataPack_PTR::GetPtr()
{
    if (m_pFileStreamingProcess)
        return m_pFileStreamingProcess->GetDataFromDataPackPTR(*this);
    return 0;
}

// FUNCTION: PMR 0x00467900 // PSP: FileStreaming_Process::FileStreaming_Process()
FileStreaming_Process::FileStreaming_Process() : Process_Base(0x128C19DB, "Filestreaming")
{
    m_files = 0;
    m_activeQuads = 0;
    m_loadQuads = 0;
    m_releaseQuads = 0;
    m_initialized = 0;
}

// FUNCTION: PMR 0x00467980 // PSP: FileStreaming_Process::Destroy()
void FileStreaming_Process::Destroy()
{
    DataPack_PTR::Init(0);
    if (m_files) {
        for (u32 i = 0; i < m_numTypes; i++) {
            if (m_files[i].m_records) {
                operator delete[](m_files[i].m_records);
                m_files[i].m_records = 0;
            }
        }
        operator delete[](m_files);
        m_files = 0;
    }
    if (m_activeQuads) {
        operator delete[](m_activeQuads);
        m_activeQuads = 0;
    }
    if (m_loadQuads) {
        operator delete[](m_loadQuads);
        m_loadQuads = 0;
    }
    if (m_releaseQuads) {
        operator delete[](m_releaseQuads);
        m_releaseQuads = 0;
    }
}

// FUNCTION: PMR 0x00467A40 // PSP: FileStreaming_Process::Heartbeat(ProcessManager*)
void FileStreaming_Process::Heartbeat(ProcessManager* mgr)
{
    if (m_active) {
        u32 i;
        for (i = 0; i < m_numReleasePacks; i++) {
            m_dataPack.ReleaseDataPack(&m_releasePacks[i]->m_pack);
            m_releasePacks[i]->m_used = 0;
            m_releasePacks[i]->m_loaded = 0;
        }
        m_numReleasePacks = 0;
        for (i = 0; i < m_numReleaseQuads; i++)
            m_dataPack.ReleaseQuadPack(m_releaseQuads[i], m_pProcessManager);
        m_numReleaseQuads = 0;
        HeartbeatManagedTiles();
    }
}

// FUNCTION: PMR 0x00467AE0 // PSP: FileStreaming_Process::LoadingThread()
void FileStreaming_Process::LoadingThread()
{
    m_threadRunning = 1;
    if (m_threadLoadQuadrants)
        LoadQuadrants_Internal(0);
    if (m_threadLoadDataPack)
        LoadDataPack_Internal();
    m_threadLoadQuadrants = 0;
    m_threadLoadDataPack = 0;
#if defined(_MSC_VER) && !defined(__clang__)
    m_threadRunning = 0;
#else
    __atomic_store_n(&m_threadRunning, (u8)0, __ATOMIC_RELEASE);   // after the pack's data (StallWhileLoadingThreadRunning)
#endif
    EndThread();
}

// FUNCTION: PMR 0x00467B30 // PSP: FileStreaming_Process::InitializeSharedResources(unsigned int, char)
DataPack* FileStreaming_Process::InitializeSharedResources(u32 index, char queue)
{
    DataPack* r = 0;
    if (m_sharedPackType != -1)
        r = InitializeDataPack(index, m_files[m_sharedPackType].m_desc.m_key, queue);
    return r;
}

// FUNCTION: PMR 0x00467B60 // PSP: FileStreaming_Process::ReleaseAllDataPacks(unsigned int, char)
bool FileStreaming_Process::ReleaseAllDataPacks(u32 key, char force)
{
    if (m_active) {
        u32 i;
        for (i = 0; i < m_numTypes; i++)
            if (m_files[i].m_desc.m_key == key)
                break;
        if (i >= m_numTypes)
            return false;
        if (m_files[i].m_records) {
            for (u32 j = 0; j < m_files[i].m_desc.m_count; j++) {
                if (m_files[i].m_records[j].m_loaded) {
                    m_files[i].m_records[j].m_refCount = 1;
                    ReleaseDataPack(j, key, 0);
                }
            }
        }
        if (force) {
            Heartbeat(m_pProcessManager);
            Heartbeat(m_pProcessManager);
        }
    }
    return true;
}

// FUNCTION: PMR 0x00467C30 // PSP: FileStreaming_Process_LoadingThread(void*)
static void FileStreaming_Process_LoadingThread(void* p)
{
    ((FileStreaming_Process*)p)->LoadingThread();
}

// FUNCTION: PMR 0x00467C80 // PSP: FileStreaming_Process::~FileStreaming_Process()
FileStreaming_Process::~FileStreaming_Process()
{
    Destroy();
}

// FUNCTION: PMR 0x00467CE0 // PSP: FileStreaming_Process::Uninitialize()
void FileStreaming_Process::Uninitialize()
{
    for (u32 i = 0; i < m_numTypes; i++)
        ReleaseAllDataPacks(i, 1);
    m_initialized = 0;
}

// FUNCTION: PMR 0x00467D10 // PSP: FileStreaming_Process::LoadDataPack(char*, unsigned int, unsigned int, char, unsigned int)
int FileStreaming_Process::LoadDataPack(char* name, u32 key, u32 type, char async, u32 mode)
{
    int slot = -1;
    if (m_threadRunning && async)
        return -1;
    u32 i;
    for (i = 0; i < m_numTypes; i++)
        if (m_files[i].m_desc.m_key == key)
            break;
    if (i >= m_numTypes)
        return -1;
    if (mode != 8) {
        for (u32 j = 0; j < m_files[i].m_desc.m_count; j++) {
            if (m_files[i].m_records[j].m_used && m_files[i].m_records[j].m_type == type) {
                if (strcmp(name, m_files[i].m_records[j].m_name) == 0 && m_files[i].m_records[j].m_refCount) {
                    if (m_files[i].m_records[j].m_pack.m_sounds) {
                        m_files[i].m_records[j].m_refCount++;
                        return j;
                    }
                    m_files[i].m_records[j].m_used = 0;
                    m_files[i].m_records[j].m_refCount = 0;
                    m_files[i].m_records[j].m_loaded = 0;
                    m_files[i].m_records[j].m_initialized = 0;
                }
            }
            if (slot == -1 && !m_files[i].m_records[j].m_used)
                slot = j;
        }
        if (slot == -1)
            return -1;
        m_files[i].m_records[slot].m_used = 1;
        m_files[i].m_records[slot].m_loaded = 0;
        m_files[i].m_records[slot].m_initialized = 0;
        m_files[i].m_records[slot].m_name = name;
        m_files[i].m_records[slot].m_type = type;
        m_files[i].m_records[slot].m_refCount = 1;
        m_files[i].m_records[slot].m_10 = 0;
    } else
        slot = 0;
    m_loadKey = m_files[i].m_desc.m_key;
    m_loadMode = mode;
    StreamRecord* rec = &m_files[i].m_records[slot];
    m_loadRecord = rec;
    StallWhileLoadingThreadRunning();
    if (async) {
        m_threadLoadDataPack = 1;
        m_threadRunning = 1;
        StartThread(FileStreaming_Process_LoadingThread, this, 0x63);
    } else if (rec) {
        m_loadRecord = 0;
        rec->m_loaded = 1;
        m_dataPack.LoadFile(rec->m_name, &rec->m_pack, m_loadKey, rec->m_type, (u32*)&async, m_loadMode, this, m_sound);
    }
    return slot;
}

// FUNCTION: PMR 0x00468020 // PSP: FileStreaming_Process::LoadSharedResources(char*, unsigned int, char)
int FileStreaming_Process::LoadSharedResources(char* name, u32 type, char async)
{
    int r = -1;
    if (m_sharedPackType != -1)
        r = LoadDataPack(name, m_files[m_sharedPackType].m_desc.m_key, type, async, m_loadMode);
    return r;
}

// FUNCTION: PMR 0x00468060 // PSP: FileStreaming_Process::Initialize()
void FileStreaming_Process::Initialize()
{
    if (m_initialized)
        Uninitialize();
    m_numActiveQuads = 0;
    m_numLoadQuads = 0;
    m_tileTimer = 0;
    for (u32 i = 0; i < m_numTypes; i++) {
        if (m_files[i].m_desc.m_key != m_quadPackType) {
            if (m_files[i].m_records && m_files[i].m_desc.m_count)
                memset(m_files[i].m_records, 0, m_files[i].m_desc.m_count * sizeof(StreamRecord));
        } else
            m_files[i].m_records = 0;
    }
    m_loadRecord = 0;
    m_initialized = 1;
}

// FUNCTION: PMR 0x00468100 // PSP: FileStreaming_Process::SetActiveQuadrants(WGX_TileQuadrant**, unsigned int)
void FileStreaming_Process::SetActiveQuadrants(WGX_TileQuadrant** quads, u32 count)
{
    ArrayStatic<WGX_TileQuadrant*, 50, 0> list;
    if (m_triggers)
        m_triggers->Freeze(true);
    u32 i;
    for (i = 0; i < count; i++)
        list.Add(quads[i]);
    for (u32 j = 0; j < m_numActiveQuads; j++) {
        WGX_TileQuadrant* q = m_activeQuads[j];
        u32 k;
        if (list.FindItem(q, k))
            continue;
        if (q->m_hasDeps) {
            if (q->m_tiles->m_loaded) {
                q->m_tiles->m_loaded = 0;
                for (u32 t = 0; t < q->m_tiles->m_count; t++)
                    m_tiles->UnloadTile(q->m_tiles->m_tiles[t]);
            }
            if (m_files[m_quadPackType].m_desc.m_count > 0)
                list.Add(q);
            else if (q->m_loaded)
                m_releaseQuads[m_numReleaseQuads++] = q;
        }
    }
    memcpy(m_activeQuads, list.m_data, list.m_count * sizeof(WGX_TileQuadrant*));
    m_numActiveQuads = list.m_count;
    if (m_thingManager)
        m_thingManager->m_moving.RemoveReleasedThings();
    if (m_triggers)
        m_triggers->Freeze(false);
    for (i = 0; i < count; i++) {
        if (!quads[i]->m_tiles->m_loaded) {
            quads[i]->m_tiles->m_loaded = 1;
            for (u32 t = 0; t < quads[i]->m_tiles->m_count; t++)
                m_tiles->LoadTile(quads[i]->m_tiles->m_tiles[t]);
        }
    }
}

// FUNCTION: PMR 0x00468360 // PSP: FileStreaming_Process::Create(unsigned int, StreamingPackTypeData*, const char*)
bool FileStreaming_Process::Create(u32 count, StreamingPackTypeData* types, const char* pack)
{
    bool ok = false;
    Destroy();
    m_quadPackType = -1;
    m_sharedPackType = -1;
    m_quads = 0;
    m_numQuads = 0;
    m_quadDataPack = 0;
    m_tileSettings = 0;
    m_threadRunning = 0;
    m_threadLoadQuadrants = 0;
    m_threadLoadDataPack = 0;
    m_loadKey = m_numTypes;
    m_baseQuad = 0;
    m_numReleaseQuads = 0;
    m_numReleasePacks = 0;
    m_quadFile = -1;
    DataPack_PTR::Init(this);
    m_files = (StreamFile*)operator new(count * sizeof(StreamFile), __FILE__, 0x5E);
    if (m_files && m_dataPack.Init(count, pack)) {
        for (m_numTypes = 0; m_numTypes != count; m_numTypes++) {
            m_files[m_numTypes].m_desc = types[m_numTypes];
            if (m_files[m_numTypes].m_desc.m_type == 1) {
                m_quadPackType = m_numTypes;
                m_files[m_numTypes].m_records = 0;
                m_activeQuads = (WGX_TileQuadrant**)sbi::Memory::Allocate(m_files[m_numTypes].m_desc.m_count * sizeof(WGX_TileQuadrant*), __FILE__, 0x6A, 0x20);
                m_loadQuads = (WGX_TileQuadrant**)sbi::Memory::Allocate(m_files[m_numTypes].m_desc.m_count * sizeof(WGX_TileQuadrant*), __FILE__, 0x6B, 0x20);
                m_releaseQuads = (WGX_TileQuadrant**)sbi::Memory::Allocate(m_files[m_numTypes].m_desc.m_count * sizeof(WGX_TileQuadrant*), __FILE__, 0x6C, 0x20);
            } else {
                if (m_files[m_numTypes].m_desc.m_type == 2)
                    m_sharedPackType = m_numTypes;
                m_files[m_numTypes].m_records = (StreamRecord*)sbi::Memory::Allocate(m_files[m_numTypes].m_desc.m_count * sizeof(StreamRecord), __FILE__, 0x75, 0x20);
            }
        }
        Initialize();
        ok = true;
    }
    return ok;
}

// FUNCTION: PMR 0x00468570 // PSP: FileStreaming_Process::ReleaseQuadPacks()
void FileStreaming_Process::ReleaseQuadPacks()
{
    StallWhileLoadingThreadRunning();
    for (u32 i = 0; i < m_numActiveQuads; i++) {
        WGX_TileQuadrant* q = m_activeQuads[i];
        if (q && q->m_loaded)
            m_dataPack.ReleaseQuadPack(q, m_pProcessManager);
    }
    if (m_baseQuad && m_baseQuad->m_loaded) {
        m_dataPack.ReleaseQuadPack(m_baseQuad, m_pProcessManager);
        m_baseQuad = 0;
    }
    m_baseQuad = 0;
    m_numActiveQuads = 0;
    m_numLoadQuads = 0;
    Heartbeat(m_pProcessManager);
    Heartbeat(m_pProcessManager);
    SetActiveQuadrants(0, 0);
    m_tileTimer = 0;
    if (m_quadFile != -1) {
        File_Close(m_quadFile);
        m_quadFile = -1;
    }
}

// FUNCTION: PMR 0x00468650 sym=??0?$ArrayStatic@PAVWGX_TileQuadrant@@$0DC@$0A@@@QAE@XZ
// FUNCTION: PMR 0x004686C0 sym=??_G?$ArrayStatic@PAVWGX_TileQuadrant@@$0DC@$0A@@@UAEPAXI@Z
// FUNCTION: PMR 0x004686E0 sym=??_GFileStreaming_Process@@UAEPAXI@Z

#if !defined(_MSC_VER)
#include <stddef.h>
static_assert(offsetof(WGX_TileQuadrant, m_numGX) == 0x30 && offsetof(WGX_TileQuadrant, m_data) == 0x38
              && offsetof(WGX_TileQuadrant, m_hasDeps) == 0x50 && offsetof(WGX_TileQuadrant, m_deps) == 0x60
              && offsetof(WGX_TileQuadrant, m_def) == 0x68 && offsetof(WGX_TileQuadrant, m_cache) == 0x70
              && offsetof(WGX_TileQuadrant, m_tiles) == 0x78 && offsetof(WGX_TileQuadrant, m_loaded) == 0x80
              && offsetof(WGX_TileQuadrant, m_offset) == 0x88 && sizeof(WGX_TileQuadrant) == 0xA8
              && offsetof(QuadTiles, m_tiles) == 0x10, "WGX_TileQuadrant (pmr/PackRecords_Course.h)");
static_assert(sizeof(void*) != 8 || (offsetof(ThingView, m_watch) == 0x40 && offsetof(ThingWatch, m_4) == 8),
              "World_Process::m_pWorldData / WorldData::m_sweep (agents/b4_World_Process.cpp)");
#endif

#include "pmr/ViewSize.h"
PMR_VIEW_SIZE_CHECK(FileStreaming_Process, PMR_SIZEOF_FileStreaming_Process)
#if !defined(_MSC_VER)
static_assert(__builtin_offsetof(DataPack, m_texCount) == PMR_DATAPACK_TEXCOUNT
              && __builtin_offsetof(DataPack, m_tex) == PMR_DATAPACK_TEXCOUNT + 4 && __builtin_offsetof(DataPack, m_sndSize) == PMR_DATAPACK_SNDSIZE, "DataPack::m_texCount / m_sndSize (pmr/ViewSize.h)");
static_assert(__builtin_offsetof(FileStreaming_Process, m_threadRunning) == PMR_FILESTREAMING_THREADRUNNING, "m_threadRunning (pmr/ViewSize.h)");
static_assert(__builtin_offsetof(FileStreaming_Process, m_dataPack) + __builtin_offsetof(DataPack_Base, m_1014)
              == (sizeof(void*) == 8 ? 0x1044 : 0x1034), "m_dataPack.m_1014 (State_Game.cpp's view)");
#endif
