#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/Process_Base.h"

class ProcessManager;

class SoundManager_WorldSoundData
{
public:
    virtual float GetMusicVolume() = 0;
    virtual float GetMusicPitch() = 0;
    virtual float GetMusicBPM() = 0;
    virtual s16 GetReverbDelay() = 0;
    virtual float GetReverbVolume() = 0;
    virtual float GetReverbFeedback() = 0;
    virtual char GetMuteSound() = 0;
    virtual char GetReverbState() = 0;
};

struct WorldGameHeader
{
    u8 pad0[PMR_WORLDHEADER_MUTESOUND];
    char m_muteSound;
    s16 m_reverbDelay;
    u8 pad54[PMR_WORLDHEADER_REVERBFB - PMR_WORLDHEADER_MUTESOUND - 3];
    float m_reverbFeedback;
    float m_musicVolume;
    float m_musicPitch;
    float m_musicBPM;
    float m_reverbVolume;
    char m_reverbState;
};

struct TileState { u16 m_a, m_b; };
struct WGX_TileBase
{
    u8 pad0[4];
    u16 m_type;
    u8 pad6[2];
    __w64 unsigned int m_8;
    TileState m_state;
    TileState m_saved;
    u32 m_14, m_18;
    __w64 unsigned int m_1c;
    u8 pad20[PMR_VIEW_SIZE(0x34 - 0x20, 0x3C - 0x28)];
    u32 m_34;
    __w64 unsigned int m_38;
    u8 pad3c[PMR_VIEW_SIZE(0x4C - 0x3C, 0x58 - 0x48)];
    u8 m_4c;
};
struct WGX_TileQuadrant
{
    u8 pad0[PMR_VIEW_SIZE(0x38, 0x50)];
    __w64 unsigned int m_loaded;
    u8 pad3c[PMR_VIEW_SIZE(0x64 - 0x3C, 0x98 - 0x58)];
    u32* m_gxTiles;
    u32 m_numGxTiles;
    u8 pad6c[4];
};
struct TileList
{
    u32 m_type;
    u32 m_size;
    u32 m_count;
    u8* m_data;
};
struct SweepPoly { u8 pad[PMR_VIEW_SIZE(0x18, 0x1C)]; u16 m_count; u8 pad1a[PMR_VIEW_SIZE(6, 0xA)]; };
struct WorldSweepData { u8 pad[PMR_VIEW_SIZE(0x48, 0x54)]; u32 m_numPolys; SweepPoly* m_polys; u8 pad50[PMR_VIEW_SIZE(8, 0x10)]; u32 m_locked; };
struct WorldData
{
    WorldGameHeader* m_header;
    WorldSweepData* m_sweep;
    void* pad8[2];
    u32 m_numLists;
    TileList* m_lists;
};

class Tiles_Process { public: void LoadTile(WGX_TileBase* tile); };
class FileStreaming_Process { public: void SetActiveQuadrants(WGX_TileQuadrant** q, u32 n); };

// EngineProcesses: the process pointers live in separate bases (the PC code null-checks each base adjust).
struct EngineProcesses_Pad0 { void* pad[0xC / 4]; };
struct EngineProcesses_Streaming { FileStreaming_Process* m_fileStreaming; };
struct EngineProcesses_Pad10 { void* pad[(0x64 - 0x10) / 4]; };
struct EngineProcesses_Tiles { Tiles_Process* m_tiles; };
struct EngineProcesses : public EngineProcesses_Pad0, public EngineProcesses_Streaming, public EngineProcesses_Pad10,
                         public EngineProcesses_Tiles {};

class World_Process : public Process_Base, public SoundManager_WorldSoundData, public Process_Serializer
{
public:
#if !defined(_MSC_VER)
    virtual ~World_Process();
#endif
    virtual void Render(ProcessManager* mgr);
    virtual bool Shutdown(ProcessManager* mgr);
    virtual bool Startup(ProcessManager* mgr);
    virtual Process_Serializer* GetSerializeInterface();
    virtual bool SaveProcess();
    virtual bool RestoreProcess();
    virtual float GetMusicVolume();
    virtual float GetMusicPitch();
    virtual float GetMusicBPM();
    virtual s16 GetReverbDelay();
    virtual float GetReverbVolume();
    virtual float GetReverbFeedback();
    virtual char GetMuteSound();
    virtual char GetReverbState();

    __declspec(noinline) void World_ClearSweep();
    void World_Refresh();
    void World_Render();
    void World_DrawShadow(u16 shape, struct Matrix* m, struct Vector* pos, float size);
    void World_FilterGXTiles(u32 id, int mode)
    {
        if (m_active) {
            u32 n = m_numFiltered;
            for (u32 i = 0; i < m_numFiltered; i++) {
                if (m_filtered[i] == id) {
                    if (mode == 0)
                        return;
                    if (mode == 1) {
                        m_filtered[i] = m_filtered[n - 1];
                        m_numFiltered--;
                        return;
                    }
                }
            }
            if (mode != 1 && n < 30) {
                m_filtered[n] = id;
                m_numFiltered++;
            }
        }
    }
    WorldGameHeader* World_GetWorldData() { return m_world ? m_world->m_header : 0; }
    bool Tiles_SaveState();
    bool Tiles_RestoreState();

    ProcessManager* m_mgr;
    EngineProcesses* m_processes;
    WorldData* m_world;
    u32 m_sweepDirty;
    u8 pad34[PMR_VIEW_SIZE(0x50 - 0x34, 0x78 - 0x4C)];
    u32 m_activeList;
    u32 m_filtered[30];
    u32 m_numFiltered;
    u32 m_d0;
};

void World_Process::World_ClearSweep()
{
    if (m_world) {
        if (m_world->m_sweep->m_locked == 0) {
            for (u32 i = 0; i < m_world->m_sweep->m_numPolys; i++)
                m_world->m_sweep->m_polys[i].m_count = 0;
        }
        m_sweepDirty = 1;
    }
}

// FUNCTION: PMR 0x0044A7E0 // PSP: World_Process::World_DrawShadow(unsigned short, Matrix*, Vector*, float)
void World_Process::World_DrawShadow(u16 shape, Matrix* m, Vector* pos, float size)
{
}

// FUNCTION: PMR 0x0044AB10 // PSP: World_Process::GetMusicVolume()
float World_Process::GetMusicVolume()
{
    float v = 0.0f;
    if (m_world) {
        WorldGameHeader* h = World_GetWorldData();
        if (h)
            v = h->m_musicVolume;
    }
    return v;
}

// FUNCTION: PMR 0x0044AB30 // PSP: World_Process::GetMusicPitch()
float World_Process::GetMusicPitch()
{
    float v = 0.0f;
    if (m_world) {
        WorldGameHeader* h = World_GetWorldData();
        if (h)
            v = h->m_musicPitch;
    }
    return v;
}

// FUNCTION: PMR 0x0044AB50 // PSP: World_Process::GetMusicBPM()
float World_Process::GetMusicBPM()
{
    float v = 0.0f;
    if (m_world) {
        WorldGameHeader* h = World_GetWorldData();
        if (h)
            v = h->m_musicBPM;
    }
    return v;
}

// FUNCTION: PMR 0x0044AB70 // PSP: World_Process::GetReverbDelay()
s16 World_Process::GetReverbDelay()
{
    s16 v = 0;
    if (m_world) {
        WorldGameHeader* h = World_GetWorldData();
        if (h)
            v = h->m_reverbDelay;
    }
    return v;
}

// FUNCTION: PMR 0x0044AB90 // PSP: World_Process::GetReverbVolume()
float World_Process::GetReverbVolume()
{
    float v = 0.0f;
    if (m_world) {
        WorldGameHeader* h = World_GetWorldData();
        if (h)
            v = h->m_reverbVolume;
    }
    return v;
}

// FUNCTION: PMR 0x0044ABB0 // PSP: World_Process::GetReverbFeedback()
float World_Process::GetReverbFeedback()
{
    float v = 0.0f;
    if (m_world) {
        WorldGameHeader* h = World_GetWorldData();
        if (h)
            v = h->m_reverbFeedback;
    }
    return v;
}

// FUNCTION: PMR 0x0044ABD0 // PSP: World_Process::GetMuteSound()
char World_Process::GetMuteSound()
{
    char v = 0;
    if (m_world) {
        WorldGameHeader* h = World_GetWorldData();
        if (h)
            v = h->m_muteSound;
    }
    return v;
}

// FUNCTION: PMR 0x0044ABF0 // PSP: World_Process::GetReverbState()
char World_Process::GetReverbState()
{
    char v = 0;
    if (m_world) {
        WorldGameHeader* h = World_GetWorldData();
        if (h)
            v = h->m_reverbState;
    }
    return v;
}

// FUNCTION: PMR 0x0044AC30 // PSP: World_Process::Tiles_SaveState()
bool World_Process::Tiles_SaveState()
{
    bool ok = false;
    if (m_world) {
        for (u32 i = 0; i < m_world->m_numLists; i++) {
            for (u32 j = 0; j < m_world->m_lists[i].m_count; j++) {
                WGX_TileBase* tile = (WGX_TileBase*)(m_world->m_lists[i].m_data + m_world->m_lists[i].m_size * j);
                if (tile)
                    tile->m_saved = tile->m_state;
            }
        }
        ok = true;
    }
    return ok;
}

// FUNCTION: PMR 0x0044AC90 // PSP: World_Process::SaveProcess()
bool World_Process::SaveProcess()
{
    return Tiles_SaveState();
}

// FUNCTION: PMR 0x0044ACA0 // PSP: World_Process::Shutdown(ProcessManager*)
bool World_Process::Shutdown(ProcessManager* mgr)
{
    m_activeList = (u32)-1;
    return true;
}

// FUNCTION: PMR 0x0044C2A0 // PSP: World_Process::Tiles_RestoreState()
bool World_Process::Tiles_RestoreState()
{
    bool ok = false;
    if (m_world) {
        for (u32 i = 0; i < m_world->m_numLists; i++) {
            for (u32 j = 0; j < m_world->m_lists[i].m_count; j++) {
                WGX_TileBase* tile = (WGX_TileBase*)(m_world->m_lists[i].m_data + m_world->m_lists[i].m_size * j);
                if (tile) {
                    tile->m_state = tile->m_saved;
                    tile->m_14 = 0;
                    tile->m_18 = 0;
                    tile->m_1c = 0;
                    tile->m_8 = 0;
                    EngineProcesses_Tiles* t = m_processes;
                    t->m_tiles->LoadTile(tile);
                    if (tile->m_type == 0xF) {
                        tile->m_4c = 0;
                        tile->m_34 = 0;
                    }
                }
            }
        }
        ok = true;
    }
    return ok;
}

// FUNCTION: PMR 0x0044C350 // PSP: World_Process::RestoreProcess()
bool World_Process::RestoreProcess()
{
    return Tiles_RestoreState();
}

// FUNCTION: PMR 0x0044C360 // PSP: World_Process::Startup(ProcessManager*)
bool World_Process::Startup(ProcessManager* mgr)
{
    m_activeList = (u32)-1;
    World_ClearSweep();
    m_numFiltered = 0;
    m_d0 = 0;
    World_Refresh();
    WorldData* world = m_world;
    if (world) {
        // find the quadrant list
        for (m_activeList = 0; m_activeList < m_world->m_numLists; m_activeList++) {
            if (world->m_lists[m_activeList].m_size > 0 && world->m_lists[m_activeList].m_type == 2)
                break;
        }
        WGX_TileQuadrant* quads = (WGX_TileQuadrant*)world->m_lists[m_activeList].m_data;
        TileList* list = &world->m_lists[m_activeList];
        for (u32 i = 0; i < list->m_count; i++) {
            for (u32 j = 0; j < quads[i].m_numGxTiles; j++)
                World_FilterGXTiles(quads[i].m_gxTiles[j], 0);
            list = &m_world->m_lists[m_activeList];
        }
        // stream in the first quadrant that is not loaded yet
        for (u32 k = 0; k < m_world->m_lists[m_activeList].m_count; k++) {
            WGX_TileQuadrant* q = &((WGX_TileQuadrant*)m_world->m_lists[m_activeList].m_data)[k];
            if (!q->m_loaded) {
                EngineProcesses_Streaming* s = m_processes;
                s->m_fileStreaming->SetActiveQuadrants(&q, 1);
                break;
            }
        }
    }
    return true;
}

// FUNCTION: PMR 0x0044C890 // PSP: World_Process::Render(ProcessManager*)
void World_Process::Render(ProcessManager* mgr)
{
    if (m_active)
        World_Render();
}

// FUNCTION: PMR 0x0044C930 // PSP: World_Process::GetSerializeInterface()
Process_Serializer* World_Process::GetSerializeInterface()
{
    return this;
}

#if !defined(_MSC_VER)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(WorldGameHeader, m_reverbState) == 0xB8 && __builtin_offsetof(WGX_TileBase, m_state) == 0x10
              && __builtin_offsetof(WGX_TileBase, m_1c) == 0x20 && __builtin_offsetof(WGX_TileBase, m_34) == 0x3C && __builtin_offsetof(WGX_TileBase, m_4c) == 0x58
              && __builtin_offsetof(WGX_TileQuadrant, m_gxTiles) == 0x98 && sizeof(WGX_TileQuadrant) == 0xA8 && sizeof(TileList) == 0x18
              && __builtin_offsetof(WorldData, m_lists) == 0x28 && __builtin_offsetof(WorldSweepData, m_locked) == 0x70 && sizeof(SweepPoly) == 0x28
              && __builtin_offsetof(World_Process, m_world) == 0x40 && __builtin_offsetof(World_Process, m_activeList) == 0x78
              && __builtin_offsetof(World_Process, m_numFiltered) == 0xF4 && __builtin_offsetof(World_Process, m_d0) == 0xF8 && __builtin_offsetof(World_Process, m_d0) + 4 == PMR_WORLD_DOMMASK), "b4_World_Process.cpp's native views");
#pragma clang diagnostic pop
#endif
