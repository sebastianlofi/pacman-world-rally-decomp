#include "pmr/types.h"
#include "pmr/VSlots.h"
#include <string.h>
#include <stdio.h>
#include "pmr/Singleton.h"
#include "pmr/StateManager.h"
#include "pmr/GFX_Base.h"
#if !defined(_MSC_VER)
#include <stddef.h>
#include "pmr/PackRecords_Course.h"
#endif

struct CVec4 { float x, y, z, w; };
#if defined(_MSC_VER)
struct LdElem { u8 pad0[0x20]; CVec4 m_20; };
struct LdItem { u8 pad0[4]; u16 m_4; u8 pad6[0x38 - 6]; __w64 int m_38; u8 pad3c[0x44 - 0x3C]; u16 m_44; u8 pad46[0x4A - 0x46]; u8 m_4a; u8 m_4b; };
struct LdItemList { u8 pad0[8]; u32 m_8; LdItem** m_c; };
struct LdGroup { u8 pad0[0x4C]; LdItemList* m_4c; };
struct LdEntry { u8 pad0[0x38]; void* m_38; u32 m_3c; u32* m_40; u8 pad44[0x70 - 0x44]; };
struct LdRec { u8 pad0[0x24]; int m_24; };
#else
struct LdElem { u8 pad0[offsetof(WGX_TilePlayer, m_pos)]; CVec4 m_20; };
struct LdItem { u8 pad0[4]; u16 m_4; u8 pad6[offsetof(WGX_TileItem, m_def) - 6]; __w64 int m_38;
    u8 pad3c[offsetof(WGX_TileItem, m_40) + 4 - offsetof(WGX_TileItem, m_def) - 8]; u16 m_44;
    u8 pad46[offsetof(WGX_TileItem, m_4a) - offsetof(WGX_TileItem, m_40) - 6]; u8 m_4a; u8 m_4b; };
struct LdItemList { u8 pad0[8]; u32 m_8; LdItem** m_c; };                                 // WGX_QuadrantTiles
struct LdGroup { u8 pad0[offsetof(WGX_TileQuadrant, m_tiles)]; LdItemList* m_4c; };      // WGX_TileQuadrant
struct LdEntry { u8 pad0[offsetof(WGX_TileQuadrant, m_bounds)]; void* m_38; u32 m_3c; u32* m_40;   // WGX_TileQuadrant
    u8 pad44[sizeof(WGX_TileQuadrant) - offsetof(WGX_TileQuadrant, m_40) - sizeof(void*)]; };
struct LdRec { u8 pad0[offsetof(CollisionLib::CollisionGrid, m_24)]; int m_24; };       // CollisionLib::CollisionGrid
#endif
struct LdInfo
{
#if defined(_MSC_VER)
    u8 pad0[4];
    LdRec* m_4;
    u8 pad8[0x30 - 8];
#else
    void* m_0;
    LdRec* m_4;
    u8 pad10[0x48 - 0x10];
    u32 m_24[3];
#endif
    const char* m_30;
    int m_34;
    const char* m_38;
    int m_3c;
    u8 pad40[0x48 - 0x40];
    u8 m_48;
    u8 m_49;
    u8 m_4a;
};
class World_Process
{
public:
    u32 World_GetWorldData();
    u32 GetTotalTilesOfType(u32 key, u32 unused);
    void* GetTileOfType(u32 key, u32 index, u32 unused);
    u32 GetTilesOfType(u32 key, LdEntry** first, u32 stride, u32* x);
    void SetInfo(LdInfo* p);
    void World_SetCollisionGrid(LdRec* v);
    u8 pad0[sizeof(void*) == 8 ? 0x40 : 0x2C];
    LdInfo* m_2c;
    u8 pad30[sizeof(void*) == 8 ? 8 : 4];
    LdInfo** m_34;
    LdRec* m_38;
    void* m_3c;
};
class ProcessManager;
struct StreamReq;
class FileStreaming_Process
{
public:
    virtual ~FileStreaming_Process();
    virtual void ProcessAdded(ProcessManager* pm, void* p);
    virtual void Heartbeat(ProcessManager* pm);
    int LoadDataPack(const char* name, u32 key, u32 index, char flag, u32 mode);
    void* InitializeDataPack(u32 index, u32 key, bool queue);
    void InitializeAllQuads(LdEntry* e, u32 n, void* a, const char** b);
    u32 GetNumAvailableQuadPacks();
    void LoadQuadPacks(StreamReq** reqs, u32 n, u32 a, u32 b);
    int GetPackID(const char* name, u32 key, u32 type);
    bool ReleaseDataPack(u32 id, u32 key, bool b);
    void CloseDataPackFile();
    bool ReleaseAllDataPacks(u32 type, char b);
    void InitializePack(void* key);
    u32 GetDataPackIDs(__w64 int a, int b, u32* buf, int n, int c);
    __w64 int GetScript(void* r, u32 id);
    u8 pad4[(sizeof(void*) == 8 ? 0x1134 : 0x10C4) - sizeof(void*)];
    u8 m_busy;
};
struct SuCompE0 {}; struct SuCompE1 {}; struct SuCompE2 {}; struct SuCompE3 {};
struct SuCompE4 {}; struct SuCompE5 {}; struct SuCompE6 {};
#if !defined(_MSC_VER)
struct SuCompP08 { void* pad[2]; };
#endif
struct SuCompB08 { __w64 int m_0; void* pad[8 / 4]; };
struct SuCompB14 { FileStreaming_Process* m_0; void* pad[8 / 4]; };
class InterfaceManager_Process;
struct SuCompB20 { InterfaceManager_Process* m_0; void* pad[8 / 4]; };
class Process_Base;
struct SuCompB2C { Process_Base* m_0; };
class SuComp : public SuCompE0, public SuCompE1, public SuCompE2, public SuCompE3,
               public SuCompE4, public SuCompE5, public SuCompE6,
#if !defined(_MSC_VER)
                     public SuCompP08,
#endif
                     public SuCompB08,
               public SuCompB14, public SuCompB20, public SuCompB2C
{
};
class ProcessManager
{
public:
    void* pad0[0x1C / 4];
    SuComp m_1c;
    SuComp* GetComp() { return &m_1c; }
    void Heartbeat(bool b);
    void Render(bool b);
    void ReleaseProcess(Process_Base* p);
    void ReleaseInterfaceManager();
};
class Game
{
public:
    Process_Base* GetProcess(u32 hash);
    State_Base* GetState(u32 hash);
    u8 pad0[sizeof(void*) == 8 ? 0x10 : 8];
    char m_8[sizeof(void*) == 8 ? 0x1E0 - 0x10 : 0x1BC - 8];
    ProcessManager m_1bc;
};

class SuKartIf { public: virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual int Get0C(); virtual int Get10(); };
class SuKartB0 { public: virtual void B0(); };
class SuKart : public SuKartB0, public SuKartIf {};
class SuLink
{
public:
    u8 m_busy;
    u8 pad1[3];
    SuKart* m_4;
};
struct SuFile { const char* m_name; int m_id; };
#if defined(_MSC_VER)
struct SuSession { u8 pad0[0xC]; __w64 int m_c; const char* m_10; u8 pad14[0x24 - 0x14]; u32 m_24; SuFile* m_28; };
#else
struct SuSession { u8 pad0[offsetof(WorldGameRules, m_kartName)]; __w64 int m_c; const char* m_10;
    u8 pad14[offsetof(WorldGameRules, m_entryCount) - offsetof(WorldGameRules, m_itemName) - sizeof(void*)]; u32 m_24; SuFile* m_28; };
#endif
class GameSettings_Process { public: void SetMovieToPlay(char* name, float t, int a);  void SetCodeVariable(u32 code, u32 index, u32 value, u32 c, u32 d, u32 e); u32 GetCodeVariable(u32 code, u32 index, u32 c, u32 d, u32 e); void GetLoadedProgression(int* a, int* b); };
struct ProgStep { u8 m_type; u8 pad1[3]; void* m_4; };
struct ProgSteps { u32 m_count; ProgStep* m_steps; };
struct ProgStepList : ProgSteps { short m_next; };
struct ProgTable { u32 m_count; ProgStepList* m_lists; };
struct ProgPack { const char* m_name; u32 m_id; };
struct ProgEntry : ProgSteps { ProgPack* m_8; const char* m_c; ProgTable m_10; ProgTable m_18; };
struct ProgList { int m_count; ProgEntry* m_entries; };
struct ProgressionState
{
    ProgList* m_list;
    int m_mode;
    int m_8;
    u8 m_c;
    u8 padd[3];
    int m_entry;
    u32 m_step;
    char m_loaded;
    u8 pad19[3];
    int m_loadState;
    u8 pad20[4];
    const char* m_packName;
    u32 m_branch;
    u8 m_branchSel;
};
class GameSettings_Process_Game : public GameSettings_Process
{
public:
    u8 pad0[sizeof(void*) == 8 ? 0x2E38 : 0x2DF0];
    ProgressionState m_prog;
    u8 pad2e20[sizeof(void*) == 8 ? 0x3528 - 0x2E70 : 0x34B4 - 0x2E20];
    u8 m_34b4;
    u8 pad34b5[sizeof(void*) == 8 ? 0x3C5C - 0x3529 : 0x3BE4 - 0x34B5];
    u32 m_3be4;
    u8 pad3be8[sizeof(void*) == 8 ? 0x6630 - 0x3C60 : 0x65B8 - 0x3BE8];
    u32 m_humanKarts[0x11];
    u32 m_aiKarts[8];
    SuLink m_661c;
    u8 pad6624[sizeof(void*) == 8 ? 0xB208 - 0x66A8 : 0xB174 - 0x6624];
    int m_b174;
    SuSession* GetGameData();
    void SetName(const char* s);
};
class RaceStrings { public: virtual void V0(); virtual void V1(); virtual bool Has(const char* key); };
namespace sbi { class CmdLine { public: static CmdLine* s_pInstance; }; }
void ShaderHolder_Init();
struct PlaneNode; class Vector;
bool BSPN0_CollideWithVector(PlaneNode* node, Vector& point, float radius);
extern "C" int RandomNumberGenerator_GetRandomInteger(int lo, int hi);

extern int g_dummy;
class InterfaceManager_Process
{
public:
    int CreateInterface(void* script, void* player, void* cb, void* data);
    int GetTotalActiveInterfaces();
    void SetState(int id, int state);
};
extern "C" int __cdecl _stricmp(const char* a, const char* b);
#if defined(_MSC_VER) && !defined(__clang__)
class State_ProgressionManager
{
public:
    int LoadWorldProcess(StateManager* ctx, const char* name, char flag);
    bool Shutdown(StateManager* ctx, State_Base* next);
    bool Heartbeat(StateManager* ctx, char* done);
    u8 pad0[0x28];
#else
class State_ProgressionManager : public State_Base
{
public:
    int LoadWorldProcess(StateManager* ctx, const char* name, char flag);
    virtual bool Initialize(StateManager* sm, State_Base* prev);
    virtual bool Heartbeat(StateManager* ctx, char* done);
    virtual bool Shutdown(StateManager* ctx, State_Base* next);
#endif
    int m_28;
    int m_state;
    int m_prev;
    LdElem* m_34;
    u32 m_count;
    u32 m_3c;
    u32 m_index;
    u32 m_44;
    LdEntry* m_reqs[50];
    u8 m_110;
    u8 pad111[0x11C - 0x111];
    u32 m_11c;
    u32 m_120;
    int m_124;
    int m_128;
};

// FUNCTION: PMR 0x0041C9F0 // PSP: State_ProgressionManager::LoadWorldProcess(StateManager*, const char*, char)
int State_ProgressionManager::LoadWorldProcess(StateManager* ctx, const char* name, char flag)
{
    int a, b;
    Game* world = (Game*)ctx->m_10;
    if (world) {
        FileStreaming_Process* fs = ((SuCompB14*)world->m_1bc.GetComp())->m_0;
        World_Process* holder = (World_Process*)world->GetProcess(0x128C8D77);
        GameSettings_Process_Game* settings = (GameSettings_Process_Game*)world->GetProcess(0x17E8EF0B);
        switch (m_state) {
        case 0:
            if (m_prev != 0) {
                ShaderHolder_Init();
                m_3c = fs->LoadDataPack(name, 4, 0, flag, 1);
                m_prev = m_state;
            }
            if (!fs->m_busy) {
                LdInfo** p = (LdInfo**)fs->InitializeDataPack(m_3c, 4, 0);
                holder->m_34 = p;
                if (!p)
                    return 10;
                holder->SetInfo(*p);
                if (!*holder->m_34)
                    return 10;
                settings->SetName(name);
                m_state = 1;
            }
            return m_state;
        case 1:
            if (m_prev != 1) {
                LdInfo* info = holder->m_2c;
                if (info->m_4a) {
                    m_3c = fs->LoadDataPack(info->m_38 ? info->m_38 : world->m_8, 6, info->m_3c, flag, 1);
                    m_prev = m_state;
                } else {
                    m_state = 2;
                    return 2;
                }
            }
            if (!fs->m_busy) {
                void* r = fs->InitializeDataPack(m_3c, 6, 0);
                holder->m_3c = r;
                if (!r)
                    return 10;
                m_state = 2;
            }
            return m_state;
        case 2:
            if (m_prev != 2) {
                LdInfo* info = holder->m_2c;
                if (info->m_48)
                    m_3c = fs->LoadDataPack(info->m_30 ? info->m_30 : world->m_8, 5, info->m_34, flag, 1);
                m_prev = m_state;
            }
            if (!fs->m_busy) {
                LdRec* rec = holder->m_2c ? holder->m_2c->m_4 : 0;
                if (!rec) {
                    LdRec** p = (LdRec**)fs->InitializeDataPack(m_3c, 5, 0);
                    rec = p ? *p : 0;
                }
                holder->m_38 = rec;
                if (!rec)
                    return 10;
                if (rec->m_24 != 0x13)
                    return 10;
                LdEntry* entries;
                u32 n = holder->GetTilesOfType(2, &entries, 0x70, 0);
                fs->InitializeAllQuads(entries, n, holder->m_3c, &holder->m_2c->m_30);
                m_state = 4;
            }
            return m_state;
        case 3:
            if (m_prev != 3) {
                m_prev = 3;
                m_index = 0;
                m_count = 0;
                m_34 = (LdElem*)holder->GetTileOfType(0xB, 0, 0x50);
                LdEntry* entries;
                u32 n = holder->GetTilesOfType(2, &entries, 0x70, 0);
                fs->InitializeAllQuads(entries, n, holder->m_3c, &holder->m_2c->m_30);
                if (fs->GetNumAvailableQuadPacks() >= n) {
                    for (u32 i = 0; i < n; i++) {
                        m_reqs[m_count] = &entries[i];
                        m_count++;
                    }
                } else {
                    for (u32 i = 0; i < n; i++) {
                        if (!entries[i].m_38) {
                            m_reqs[m_count] = &entries[i];
                            m_count++;
                        } else if (m_34 && BSPN0_CollideWithVector((PlaneNode*)entries[i].m_38, (Vector&)m_34->m_20, 0.0f)) {
                            LdEntry* e = &entries[i];
                            m_reqs[m_count] = e;
                            m_count++;
                            for (u32 j = 0; j < e->m_3c; j++) {
                                m_reqs[m_count] = &entries[e->m_40[j]];
                                m_count++;
                            }
                            break;
                        }
                    }
                }
            }
            if (!fs->m_busy) {
                if (m_index < m_count) {
                    fs->LoadQuadPacks((StreamReq**)&m_reqs[m_index++], 1, 1, 1);
                    return m_state;
                }
                m_state = 4;
            }
            return m_state;
        case 4:
            m_index = 0;
            m_count = 0;
            m_prev = 4;
            m_3c = 0xFFFFFFFF;
            m_state = 5;
            return m_state;
        case 5:
            if (m_prev != 5) {
                m_44 = 0;
                m_prev = 5;
                m_index = 0;
                m_110 = 1;
                fs->InitializePack(holder->m_34);
                fs->InitializePack(holder->m_3c);
            }
            if (!fs->m_busy) {
                if (m_44 < holder->GetTotalTilesOfType(2, 0x70)) {
                    LdGroup* g = (LdGroup*)holder->GetTileOfType(2, m_44, 0x70);
                    LdItem* found = 0;
                    for (; m_index < g->m_4c->m_8; m_index++) {
                        if (found)
                            break;
                        LdItem* it = g->m_4c->m_c[m_index];
                        if (it->m_4 == 0xF)
                            found = it;
                    }
                    if (found) {
                        if (m_110) {
                            if (!found->m_38) {
                                const char* file = settings->GetGameData()->m_10;
                                u32 id = found->m_44;
                                if (id == 0xFFFF)
                                    id = RandomNumberGenerator_GetRandomInteger(found->m_4a, found->m_4b + 1);
                                found->m_44 = (u16)id;
                                fs->LoadDataPack(file, 2, id, flag, 1);
                                return m_state;
                            }
                        } else {
                            if (!found->m_38 && found->m_44 != 0xFFFF) {
                                const char* file = settings->GetGameData()->m_10;
                                u32 id = found->m_44;
                                u32 rec = fs->GetPackID(file, 2, id);
                                void* r = fs->InitializeDataPack(rec, 2, 1);
                                if (!r)
                                    return 10;
                                found->m_38 = fs->GetScript(r, id);
                                return m_state;
                            }
                        }
                    } else {
                        m_44++;
                        m_index = 0;
                        return m_state;
                    }
                } else {
                    if (m_110) {
                        m_44 = 0;
                        m_index = 0;
                        m_110 = 0;
                        return m_state;
                    }
                    m_state = 6;
                }
            }
            return m_state;
        case 6:
            if (m_prev != 6) {
                u32 idx = settings->m_3be4;
                SuSession* ss = settings->GetGameData();
                if (idx < ss->m_24) {
                    m_3c = fs->LoadDataPack(settings->GetGameData()->m_28[idx].m_name, 1, settings->GetGameData()->m_28[idx].m_id, flag, 1);
                    m_prev = m_state;
                } else {
                    m_state = 7;
                    return 7;
                }
            }
            if (!fs->m_busy) {
                fs->InitializeDataPack(m_3c, 1, 1);
                m_state = 7;
            }
            return m_state;
        case 7: {
            u32* humans = &settings->m_humanKarts[1];
            u32 total = settings->GetCodeVariable(0xCD, 0, 0, 0, 0);
            u32 cnt = settings->GetCodeVariable(0xDA, 0, 0, 0, 0);
            u32 avail = holder->GetTotalTilesOfType(0, 0x80);
            if (!avail) {
                m_state = 8;
                settings->SetCodeVariable(0xCD, 0, 0, 0, 0, 0);
                settings->SetCodeVariable(0xDA, 0, 0, 0, 0, 0);
            } else if (m_state != m_prev) {
                u32 ids[32] = {0};
                u32 n = fs->GetDataPackIDs(settings->GetGameData()->m_c, 0, ids, 0x20, 2);
                u32 lim = 8;
                if (cnt > 1)
                    lim = 6;
                if (total > lim) {
                    total = lim;
                    settings->SetCodeVariable(0xCD, 0, lim, 0, 0, 0);
                }
                if (cnt > lim) {
                    cnt = lim;
                    settings->SetCodeVariable(0xDA, 0, lim, 0, 0, 0);
                }
                if (settings->GetCodeVariable(0x7E9, 0, 0, 0, 0) == 5) {
                    total = 1;
                    cnt = 1;
                    settings->SetCodeVariable(0xCD, 0, 1, 0, 0, 0);
                    settings->SetCodeVariable(0xDA, 0, 1, 0, 0, 0);
                }
                if (total > avail) {
                    total = avail;
                    settings->SetCodeVariable(0xCD, 0, avail, 0, 0, 0);
                }
                bool offline = settings->GetCodeVariable(0x7F9, 0, 0, 0, 0) != 0;
                if (!settings->m_34b4 && !((RaceStrings*&)sbi::CmdLine::s_pInstance)->Has("netgame") && settings->GetCodeVariable(0x7E9, 0, 0, 0, 0) == 4 && !offline) {
                    bool found = false;
                    for (u32 i = 0; !found; i++) {
                        if (i >= cnt)
                            break;
                        if (humans[i] == 0 || humans[i] == 100)
                            found = true;
                        else
                            found = false;
                    }
                    if (!found)
                        goto assigned;
                }
                memset(humans, 0, 0x10 * 4);
                {
                    for (u32 i = 0; i < cnt; i++)
                        humans[i] = settings->GetCodeVariable(0x19D, i + 1, 0, 0, 0);
                }
                {
                    for (u32 k = 0; k < 0x10; k++) {
                        if (humans[k] == 1000) {
                            u32 pick = 1;
                            if (n > 1) {
                                int c = 0;
                                for (u32 j = 0; j < n; j++)
                                    if (ids[j] < 100)
                                        c++;
                                pick = RandomNumberGenerator_GetRandomInteger(1, c);
                            }
                            for (;;) {
                                bool used = false;
                                for (u32 m = 0; m < 0x10; m++) {
                                    if (used)
                                        break;
                                    if (humans[m] == pick)
                                        used = true;
                                }
                                if (!used && settings->GetCodeVariable(0x82E, pick, 0, 0, 0) != 1)
                                    break;
                                pick++;
                                if (pick >= 0x11)
                                    pick = 1;
                            }
                            humans[k] = pick;
                        }
                    }
                }
            assigned:
                {
                    char flags[32] = {0};
                    {
                        for (u32 k = 0; k < 0x10; k++) {
                            u32 h = humans[k];
                            for (u32 j = 0; j < n; j++)
                                if (ids[j] == h || ids[j] == h + 100)
                                    flags[j] = 1;
                        }
                    }
                    {
                        for (u32 j = 0; j < n; j++) {
                            u32 v = ids[j];
                            if (v > 100)
                                v -= 100;
                            if (settings->GetCodeVariable(0x82E, v, 0, 0, 0) == 1 && !settings->m_34b4 && !((RaceStrings*&)sbi::CmdLine::s_pInstance)->Has("netgame"))
                                flags[j] = 1;
                        }
                    }
                    u32 c = 0;
                    {
                        for (u32 j = 0; j < n; j++)
                            if (ids[j] >= 100)
                                c++;
                    }
                    u32 m = total - cnt;
                    if (m > c)
                        m = c;
                    {
                        for (u32 a = 0; a < m; a++) {
                            u32 sel = 0;
                            for (u32 j = 0; j < n; j++) {
                                if (ids[j] > 100) {
                                    sel = j;
                                    if (!flags[j]) {
                                        humans[0x10 + a] = ids[j];
                                        flags[j] = 1;
                                        goto next;
                                    }
                                }
                            }
                            humans[0x10 + a] = ids[sel];
                        next:;
                        }
                    }
                    if (settings->m_34b4 || ((RaceStrings*&)sbi::CmdLine::s_pInstance)->Has("netgame")) {
                        for (u32 j = 0; j < cnt; j++)
                            if (settings->GetCodeVariable(0x853, 0, 0, 0, 0) != j + 1 && humans[j] < 100)
                                humans[j] += 100;
                    }
                    if (cnt > 0) {
                        if (!settings->m_34b4) {
                            if (!((RaceStrings*&)sbi::CmdLine::s_pInstance)->Has("netgame"))
                                m_124 = -1;
                            else
                                m_124 = settings->GetCodeVariable(0x853, 0, 0, 0, 0);
                        } else {
                            m_124 = settings->GetCodeVariable(0x853, 0, 0, 0, 0);
                        }
                    } else {
                        m_124 = -1;
                    }
                    SuKartIf* peer = settings->m_661c.m_4;
                    settings->GetLoadedProgression(&a, &b);
                    if (settings->GetCodeVariable(0x7E9, 0, 0, 0, 0) == 5 && b == settings->m_b174 && peer && peer->Get0C() && peer->Get10())
                        m_128 = peer->Get0C();
                    else
                        m_128 = -1;
                    m_11c = 0;
                    m_120 = 0;
                    m_prev = m_state;
                }
            }
            if (!fs->m_busy && avail) {
                const char* file = (const char*)settings->GetGameData()->m_c;
                if (m_124 != -1) {
                    if (m_124 == -2) {
                        fs->InitializeDataPack(m_3c, 0, 1);
                        m_124 = -1;
                    } else {
                        m_3c = fs->LoadDataPack(file, 0, humans[m_124 - 1], flag, 1);
                        m_124 = -2;
                    }
                } else if (m_128 != -1) {
                    if (m_128 == -2) {
                        fs->InitializeDataPack(m_3c, 0, 1);
                        m_128 = -1;
                    } else {
                        m_3c = fs->LoadDataPack(file, 0, m_128, flag, 1);
                        m_128 = -2;
                    }
                } else if (m_11c < cnt) {
                    if (m_11c > 0)
                        fs->InitializeDataPack(m_3c, 0, 1);
                    m_3c = fs->LoadDataPack(file, 0, humans[m_11c], flag, 1);
                    m_11c++;
                } else if (m_120 < total - cnt) {
                    if (cnt > 0 || m_120 > 0)
                        fs->InitializeDataPack(m_3c, 0, 1);
                    m_3c = fs->LoadDataPack(file, 0, humans[0x10 + m_120], flag, 1);
                    m_120++;
                } else {
                    if (cnt > 0 || m_120 > 0)
                        fs->InitializeDataPack(m_3c, 0, 1);
                    m_state = 8;
                }
            }
            break;
        }
        case 8:
            holder->World_GetWorldData();
            holder->World_SetCollisionGrid(holder->m_38);
            m_state = 0;
            m_prev = 9;
            return 9;
        }
    }
    return m_prev;
}

// FUNCTION: PMR 0x0041DE70 // PSP: State_ProgressionManager::Shutdown(StateManager*, State_Base*)
bool State_ProgressionManager::Shutdown(StateManager* ctx, State_Base* next)
{
    Game* game = (Game*)ctx->m_10;
    if (game) {
        ProcessManager* pm = &game->m_1bc;
        ProgressionState* prog = &((GameSettings_Process_Game*)game->GetProcess(0x17E8EF0B))->m_prog;
        SuComp* comp = pm->GetComp();
        FileStreaming_Process* fs = ((SuCompB14*)comp)->m_0;
        if (prog->m_loaded) {
            u32 id = fs->GetPackID(prog->m_packName, 1, prog->m_loaded);
            fs->ReleaseDataPack(id, 1, 0);
            prog->m_loaded = 0;
        }
        Process_Base* p = ((SuCompB2C*)comp)->m_0;
        if (p) {
            pm->ReleaseProcess(p);
            ((SuCompB2C*)comp)->m_0 = 0;
        }
        pm->ReleaseInterfaceManager();
        if (prog->m_loadState != 9) {
            for (u32 i = 0; i < 11; i++) {
                if (i != 3)
                    fs->ReleaseAllDataPacks(1, 1);
            }
        }
    }
    return true;
}

// FUNCTION: PMR 0x0041D960 // PSP: State_ProgressionManager::Heartbeat(StateManager*, char*)
bool State_ProgressionManager::Heartbeat(StateManager* ctx, char* done)
{
    char msg[0x200];
    Game* game = (Game*)ctx->m_10;
    if (game) {
        const char* name = game->m_8;
        ProcessManager* pm = &game->m_1bc;
        ProgEntry* entry = 0;
        GameSettings_Process_Game* gs = (GameSettings_Process_Game*)game->GetProcess(0x17E8EF0B);
        FileStreaming_Process* fs = ((SuCompB14*)pm->GetComp())->m_0;
        InterfaceManager_Process* im = ((SuCompB20*)(SuComp*)(SuCompE3*)pm->GetComp())->m_0;
        *done = 1;
        if (gs->m_prog.m_list) {
            entry = &gs->m_prog.m_list->m_entries[gs->m_prog.m_entry];
            if (gs->m_prog.m_entry >= gs->m_prog.m_list->m_count || gs->m_prog.m_entry < 0) {
                ctx->SetNextState(game->GetState(0x1882BFAC), game->GetState(0x1299AD18));
                return true;
            }
            if (entry->m_c)
                name = entry->m_c;
        }
        switch (gs->m_prog.m_mode) {
        case 0:
        case 2: {
            ProgSteps* list;
            if (gs->m_prog.m_mode == 0) {
                list = entry;
            } else if (gs->m_prog.m_branchSel) {
                if (gs->m_prog.m_branch > entry->m_10.m_count) {
                    ctx->SetNextState(game->GetState(0x1882BFAC), game->GetState(0x1299AD18));
                    return true;
                }
                list = &entry->m_10.m_lists[gs->m_prog.m_branch];
            } else {
                if (gs->m_prog.m_branch > entry->m_18.m_count) {
                    ctx->SetNextState(game->GetState(0x1882BFAC), game->GetState(0x1299AD18));
                    return true;
                }
                list = &entry->m_18.m_lists[gs->m_prog.m_branch];
            }
            if (list) {
                if (gs->m_prog.m_step < list->m_count) {
                    ProgStep* step = &list->m_steps[gs->m_prog.m_step];
                    switch (step->m_type) {
                    case 0: {
                        const char* file = (const char*)step->m_4;
                        if (file) {
                            State_Base* movie = game->GetState(0x1DFD7B9F);
                            if (movie) {
                                gs->SetMovieToPlay((char*)file, 0.0f, 0);
                                ctx->SetNextState(movie, game->GetState(0x1299AD18));
                            }
                        }
                        break;
                    }
                    case 1:
                        if (!gs->m_prog.m_loaded) {
                            ProgPack* pack = (ProgPack*)step->m_4;
                            u32 id = fs->LoadDataPack(pack->m_name, 1, pack->m_id, 0, 1);
                            void* data = fs->InitializeDataPack(id, 1, 1);
                            if (!data)
                                sprintf(msg, "Could not loading the interface data pack: %s (%d)", pack->m_name, pack->m_id);
                            im->CreateInterface((void*)fs->GetScript(data, pack->m_id), 0, 0, 0);
                            gs->m_prog.m_loaded = 1;
                        } else if (!im->GetTotalActiveInterfaces()) {
                            ProgPack* pack = (ProgPack*)list->m_steps[gs->m_prog.m_step].m_4;
                            gs->m_prog.m_loaded = 0;
                            gs->m_prog.m_step++;
                            u32 id = fs->GetPackID(pack->m_name, 1, pack->m_id);
                            fs->ReleaseDataPack(id, 1, 0);
                            fs->Heartbeat(pm);
                        } else {
                            pm->Heartbeat(0);
                            Singleton<Gfx::GFX_Base>::pSingleton->BeginScene();
                            pm->Render(1);
                            Singleton<Gfx::GFX_Base>::pSingleton->DrawScene();
                            Singleton<Gfx::GFX_Base>::pSingleton->EndScene();
                        }
                        break;
                    }
                    return true;
                }
                if (gs->m_prog.m_mode != 0) {
                    ProgTable* t = gs->m_prog.m_branchSel ? &entry->m_10 : &entry->m_18;
                    gs->m_prog.m_entry += t->m_lists[gs->m_prog.m_branch].m_next;
                    gs->m_prog.m_mode = 0;
                    gs->m_prog.m_loadState = 0;
                    gs->m_prog.m_step = 0;
                    return true;
                }
            }
            if (!_stricmp(name, "blank")) {
                if (!im->GetTotalActiveInterfaces())
                    fs->CloseDataPackFile();
                ctx->SetNextState(game->GetState(0x1882BFAC), game->GetState(0x1299AD18));
                gs->m_prog.m_loadState = 9;
            } else {
                gs->m_prog.m_mode = 1;
            }
            break;
        }
        case 1:
            if (gs->m_prog.m_list && !gs->m_prog.m_loaded && entry->m_8->m_name) {
                u32 id = fs->LoadDataPack(entry->m_8->m_name, 1, entry->m_8->m_id, 0, 0);
                void* script = (void*)fs->GetScript(fs->InitializeDataPack(id, 1, 1), entry->m_8->m_id);
                if (script) {
                    m_28 = im->CreateInterface(script, 0, 0, 0);
                    gs->m_prog.m_loaded = 1;
                }
            }
            pm->Heartbeat(0);
            Singleton<Gfx::GFX_Base>::pSingleton->BeginScene();
            pm->Render(1);
            Singleton<Gfx::GFX_Base>::pSingleton->DrawScene();
            Singleton<Gfx::GFX_Base>::pSingleton->EndScene();
            if (gs->m_prog.m_loadState != 9) {
                gs->m_prog.m_loadState = LoadWorldProcess(ctx, name, gs->m_prog.m_loaded);
                switch (gs->m_prog.m_loadState) {
                case 9:
                    if (gs->m_prog.m_loaded)
                        im->SetState(m_28, 1);
                    break;
                case 10:
                    gs->m_prog.m_loadState = 9;
                    break;
                }
            } else if (!im->GetTotalActiveInterfaces()) {
                if (gs->m_prog.m_loaded) {
                    u32 id = fs->GetPackID(entry->m_8->m_name, 1, entry->m_8->m_id);
                    fs->ReleaseDataPack(id, 1, 0);
                    gs->m_prog.m_loaded = 0;
                }
                fs->CloseDataPackFile();
                ctx->SetNextState(game->GetState(0x1299AD16), (State_Base*)this);
            }
            break;
        }
    }
    return true;
}

#if !defined(_MSC_VER)
static_assert(offsetof(LdItem, m_38) == offsetof(WGX_TileItem, m_def) && offsetof(LdItem, m_44) == offsetof(WGX_TileItem, m_40) + 4
    && offsetof(LdItem, m_4a) == offsetof(WGX_TileItem, m_4a), "LdItem: WGX_TileItem");
static_assert(offsetof(LdItemList, m_8) == offsetof(WGX_QuadrantTiles, m_count) && offsetof(LdItemList, m_c) == offsetof(WGX_QuadrantTiles, m_tiles), "LdItemList: WGX_QuadrantTiles");
static_assert(sizeof(LdEntry) == sizeof(WGX_TileQuadrant) && offsetof(LdEntry, m_3c) == offsetof(WGX_TileQuadrant, m_boundsCount)
    && offsetof(LdEntry, m_40) == offsetof(WGX_TileQuadrant, m_40), "LdEntry: WGX_TileQuadrant");
static_assert(offsetof(LdInfo, m_4) == offsetof(WorldData, m_collisionGrid) && offsetof(LdInfo, m_24) == offsetof(WorldData, m_24)
    && offsetof(LdInfo, m_30) == offsetof(WorldData, m_30) && offsetof(LdInfo, m_34) == offsetof(WorldData, m_34)
    && offsetof(LdInfo, m_38) == offsetof(WorldData, m_38) && offsetof(LdInfo, m_3c) == offsetof(WorldData, m_3c)
    && offsetof(LdInfo, m_48) == offsetof(WorldData, m_48) && offsetof(LdInfo, m_4a) == offsetof(WorldData, m_4a), "LdInfo: WorldData");
static_assert(offsetof(SuSession, m_c) == offsetof(WorldGameRules, m_kartName) && offsetof(SuSession, m_24) == offsetof(WorldGameRules, m_entryCount)
    && offsetof(SuSession, m_28) == offsetof(WorldGameRules, m_entries), "SuSession: WorldGameRules");
static_assert(sizeof(void*) != 8 || (offsetof(GameSettings_Process_Game, m_prog) == 0x2E38 && offsetof(GameSettings_Process_Game, m_34b4) == 0x3528
    && offsetof(GameSettings_Process_Game, m_3be4) == 0x3C5C && offsetof(GameSettings_Process_Game, m_humanKarts) == 0x6630
    && offsetof(GameSettings_Process_Game, m_661c) == 0x6698 && offsetof(GameSettings_Process_Game, m_b174) == 0xB208), "GameSettings_Process_Game view");
static_assert(sizeof(void*) != 8 || (offsetof(World_Process, m_2c) == 0x40 && offsetof(World_Process, m_34) == 0x50 && offsetof(World_Process, m_3c) == 0x60), "World_Process view");
static_assert(sizeof(void*) != 8 || offsetof(FileStreaming_Process, m_busy) == 0x1134, "FileStreaming_Process view");
static_assert(sizeof(void*) != 8 || (offsetof(Game, m_8) == 0x10 && offsetof(Game, m_1bc) == 0x1E0), "Game view");
static_assert(sizeof(void*) != 8 || offsetof(ProcessManager, m_1c) == 0x38, "process table");
#endif

#if !defined(_MSC_VER)
#include "pmr/ViewSize.h"
static_assert(offsetof(WorldGameHeader, m_rules) == PMR_WORLDHEADER_RULES && offsetof(WorldGameHeader, m_pacing) == PMR_WORLDHEADER_PACING
              && offsetof(WorldGameHeader, m_30) + 7 * sizeof(void*) == PMR_WORLDHEADER_MUSIC && offsetof(WorldGameHeader, m_50) == PMR_WORLDHEADER_50
              && offsetof(WorldGameHeader, m_5c) + 8 == PMR_WORLDHEADER_SKY && offsetof(WorldGameHeader, m_muteSound) == PMR_WORLDHEADER_MUTESOUND
              && offsetof(WorldGameHeader, m_reverbFeedback) == PMR_WORLDHEADER_REVERBFB, "WorldGameHeader (pmr/ViewSize.h)");
static_assert(offsetof(WGX_TileVolume, m_state) == PMR_VOLUME_ACTIVE && offsetof(WGX_TileVolume, m_shape) == PMR_VOLUME_SHAPE
              && offsetof(WGX_TileVolume, m_center) == PMR_VOLUME_CENTER && offsetof(WGX_TileVolume, m_near) == PMR_VOLUME_NEAR
              && offsetof(WGX_TileVolume, m_box) == PMR_VOLUME_BOX && offsetof(WGX_TileVolume, m_params) == PMR_VOLUME_PARAMS
              && sizeof(WGX_TileVolume) == PMR_SIZEOF_WGX_TileVolume, "WGX_TileVolume (pmr/ViewSize.h)");
static_assert(offsetof(WGX_TilePoint2Point, m_matrix) == PMR_P2P_MATRIX && offsetof(WGX_TilePoint2Point, m_fx) == PMR_P2P_FX
              && offsetof(WGX_TilePoint2Point, m_radius) == PMR_P2P_RADIUS && offsetof(WGX_TilePoint2Point, m_count) == PMR_P2P_RADIUS + 4
              && offsetof(WGX_TilePoint2Point, m_flags) == PMR_P2P_RADIUS + 8 && offsetof(WGX_TilePoint2Point, m_targets) == PMR_P2P_TARGETS
              && offsetof(WGX_TilePoint2Point, m_damage) == PMR_P2P_TARGETS + sizeof(void*), "WGX_TilePoint2Point (pmr/ViewSize.h)");
static_assert(offsetof(World_Process, m_2c) == PMR_WORLD_DATA, "World_Process::m_2c (pmr/ViewSize.h)");
#endif
