#ifndef PMR_VIEWSIZE_H
#define PMR_VIEWSIZE_H

#if defined(_MSC_VER) && !defined(__clang__)
#define PMR_VIEW_SIZE(size32, size64) (size32)
#define PMR_VIEW_SIZE_CHECK(cls, size)
#else
#define PMR_VIEW_SIZE(size32, size64) (sizeof(void*) == 8 ? (size64) : (size32))
#define PMR_VIEW_SIZE_CHECK(cls, size) static_assert(sizeof(cls) == (size), #cls ": size differs from pmr/ViewSize.h");
#endif
#if defined(_MSC_VER) && !defined(__clang__)
#define PMR_VIEW_ALIGN16
#else
#define PMR_VIEW_ALIGN16 __attribute__((aligned(16)))
#endif
#if defined(_MSC_VER) && !defined(__clang__)
#define PMR_VIEW_PACKED4
#else
#define PMR_VIEW_PACKED4 __attribute__((packed, aligned(4)))
#endif

#define PMR_SIZEOF_RenderStateManager_PC PMR_VIEW_SIZE(0x30, 0x38)
#define PMR_SIZEOF_TextureManager_GL     PMR_VIEW_SIZE(0x1628, 0x2120)
#define PMR_SIZEOF_SceneManager          PMR_VIEW_SIZE(0x1BFDF0, 0x1C7E10)
#define PMR_SIZEOF_DrawCmdManager        PMR_VIEW_SIZE(0x4C60, 0x4C68)
#define PMR_SIZEOF_FontManager           PMR_VIEW_SIZE(0x84, 0x108)
#define PMR_SIZEOF_ColorPicker           PMR_VIEW_SIZE(0x30, 0x40)
#define PMR_SIZEOF_TimeHandler_Process PMR_VIEW_SIZE(0x4F68, 0x5F30)
#define PMR_SIZEOF_Interface             PMR_VIEW_SIZE(0x10220, 0x10430)
#define PMR_SIZEOF_TIFF                  PMR_VIEW_SIZE(0x1C, 0x30)
#define PMR_SIZEOF_ShaderManager         PMR_VIEW_SIZE(0x28FB8, 0x51EF8)
#define PMR_SIZEOF_ShaderManager_GL      PMR_VIEW_SIZE(0x28FD0, 0x51F10)
#define PMR_SIZEOF_ShaderManager_GL_EXT  PMR_VIEW_SIZE(0x28FE0, 0x51F20)
#define PMR_SIZEOF_ShaderManager_GL_NV   PMR_VIEW_SIZE(0x28FD0, 0x51F10)
#define PMR_SIZEOF_State_TitleScreen     PMR_VIEW_SIZE(0xF4, 0x1A0)

#define PMR_SIZEOF_InputManagerPC        PMR_VIEW_SIZE(0x9FB4, 0xA2C0)

#define PMR_SIZEOF_WorldCtxBase          PMR_VIEW_SIZE(0x84, 0x108)

#define PMR_SIZEOF_AI_Race               PMR_VIEW_SIZE(0x2F0, 0x300)
#define PMR_SIZEOF_AI_Battle             PMR_VIEW_SIZE(0x140, 0x210)
#define PMR_SIZEOF_AI_Brain              PMR_VIEW_SIZE(0x440, 0x520)
#define PMR_SIZEOF_Player_Human          PMR_VIEW_SIZE(0x43C, 0x488)
#define PMR_SIZEOF_Player_AI             PMR_VIEW_SIZE(0x820, 0x950)
#define PMR_PLAYER_GROUP                 PMR_VIEW_SIZE(0x08, 0x10)        // m_group (the type's free list)
#define PMR_PLAYER_TILE                  PMR_VIEW_SIZE(0x0C, 0x18)        // m_tile
#define PMR_PLAYER_PROCESSES             PMR_VIEW_SIZE(0x10, 0x20)        // m_processes
#define PMR_PLAYER_OWNER                 PMR_VIEW_SIZE(0x14, 0x28)        // m_14 (the ProcessManager Init gets)
#define PMR_PLAYER_ENGINE                PMR_VIEW_SIZE(0x18, 0x30)        // m_engine (the WorldCtxBase)
#define PMR_PLAYER_NEXT                  PMR_VIEW_SIZE(0x1C, 0x38)
#define PMR_PLAYER_NAME                  PMR_VIEW_SIZE(0x24, 0x48)
#define PMR_PLAYER_THING                 PMR_VIEW_SIZE(0x44, 0x68)
#define PMR_PLAYER_NUM                   PMR_VIEW_SIZE(0x4C, 0x74)        // m_playerNum
#define PMR_PLAYER_68                    PMR_VIEW_SIZE(0x68, 0x90)        // m_68 (ActionManager_Process::DisplayMessage's four values)
#define PMR_PLAYER_CAMMODE               PMR_VIEW_SIZE(0x50, 0x78)
#define PMR_PLAYERAI_BRAIN               PMR_VIEW_SIZE(0xC0, 0x100)       // Player_AI::m_brain
#define PMR_PLAYER_REMOTE                PMR_VIEW_SIZE(0x60, 0x88)        // m_remote
#define PMR_TRACK_NAVPOINT               PMR_VIEW_SIZE(0x8C, 0xC8)
#define PMR_TRACK(off32)                 (PMR_TRACK_NAVPOINT + ((off32) - 0x8C))
#define PMR_VIEWMANAGER_PLAYERMODE  PMR_VIEW_SIZE(0x504, 0x634)
#define PMR_PLAYERS_THINGMANAGER         PMR_VIEW_SIZE(0x20, 0x28)
#define PMR_PLAYERS_LIST                 PMR_VIEW_SIZE(0x28, 0x38)
#define PMR_THINGMANAGER_GAMESETTINGS    PMR_VIEW_SIZE(0x100, 0x168)      // ThingManager_Process::m_pGameSettings
#define PMR_PLAYERMGR_FACTORY            PMR_VIEW_SIZE(0x24, 0x48)        // NetObjectBinder's m_class
#define PMR_PLAYERMGR_PROCESSES          PMR_VIEW_SIZE(0x34, 0x68)
#define PMR_GS_NAME                      PMR_VIEW_SIZE(0x2060, 0x2068)
#define PMR_GS_PROFILEDATA               PMR_VIEW_SIZE(0x20E8, 0x20F8)    // m_pProfileData
#define PMR_GS_GAMESTATE                 PMR_VIEW_SIZE(0x2E44, 0x2EB8)    // m_gameState
#define PMR_GS_STATE(off32)              (PMR_GS_GAMESTATE + ((off32) - 0x2E44))   // a member of the block
#define PMR_GS_3BE4                      PMR_VIEW_SIZE(0x3BE4, 0x3C5C)    // m_3be4 (the game mode)
#define PMR_GS_65B8                      PMR_VIEW_SIZE(0x65B8, 0x6630)    // the last word of m_ghostSaveNames, then m_65bc
#define PMR_GS_GHOSTSTATE                PMR_VIEW_SIZE(0x661C, 0x6698)    // m_ghostState (GhostState)
#define PMR_GS_GHOST                     PMR_VIEW_SIZE(0x8BCC, 0x8C58)    // m_ghostState.m_ghost (GhostKartData)
#define PMR_GS_GHOSTSLOT                 PMR_VIEW_SIZE(0xB174, 0xB208)    // m_ghostState.m_slot
#define PMR_THINGMANAGER_PAUSED          PMR_VIEW_SIZE(0x5B6, 0x706)
#define PMR_COLLISIONINFO_NORMAL         PMR_VIEW_SIZE(0x40, 0x60)        // CollisionLib::CollisionInfo::m_pos, the hit normal
#define PMR_COLLISIONINFO_TIME           PMR_VIEW_SIZE(0x80, 0xA0)
#define PMR_SIZEOF_CollisionInfo         PMR_VIEW_SIZE(0x90, 0xB0)
#define PMR_THINGTYPE_THINGS             PMR_VIEW_SIZE(0x18, 0x28)        // ThingTypeData::m_pThings
#define PMR_SIZEOF_Thing_RadarBlip       PMR_VIEW_SIZE(0x240, 0x290)
#define PMR_SIZEOF_Thing_SoundSequence   PMR_VIEW_SIZE(0x170, 0x1D0)
#define PMR_WILDCARD_ALTBUTTONS          PMR_VIEW_SIZE(0xEF5, 0x16C9)     // Thing_WildCard::m_altButtons (TriggerSlaves sets it)
#define PMR_WORLD_DOMMASK                PMR_VIEW_SIZE(0xD4, 0xFC)
#define PMR_SIZEOF_CollisionQuery        PMR_VIEW_SIZE(0x90, 0xA0)
#define PMR_SIZEOF_CollisionManager      PMR_VIEW_SIZE(0x390, 0x4C0)
#define PMR_COLLMGR_OWNER                PMR_VIEW_SIZE(0x10, 0x08)        // ::m_owner (CollisionProcess_Base*)
#define PMR_COLLMGR_GRID14               PMR_VIEW_SIZE(0x14, 0x10)        // ::m_14 (CollisionGrid*)
#define PMR_COLLMGR_GRID                 PMR_VIEW_SIZE(0x1C, 0x20)        // ::m_grid (CollisionGridContainer)
#define PMR_COLLISIONS_MANAGER           PMR_VIEW_SIZE(0x40, 0x50)        // Collisions_Process::m_collisionManager
#define PMR_SIZEOF_Collisions_Process    PMR_VIEW_SIZE(0x3D0, 0x510)
#define PMR_THINGMANAGER_COLLISIONS      PMR_VIEW_SIZE(0xC0, 0xE8)
#define PMR_THINGMANAGER_DRAWTHING       PMR_VIEW_SIZE(0x11C, 0x1A0)
#define PMR_DATAPACK_TEXCOUNT            PMR_VIEW_SIZE(0x2C, 0x4C)
#define PMR_DATAPACK_SNDSIZE             PMR_VIEW_SIZE(0x90, 0xF0)
#if defined(_MSC_VER)
#define PMR_COLLPART_SLOT3(part, fn) ((part).fn())
#else
#define PMR_COLLPART_SLOT3(part, fn) ((decltype((part).fn()))pmr_collpart_slot3(&(part)))
static inline unsigned int pmr_collpart_slot3(void* part) { typedef unsigned int (*Fn)(void*); return (*(Fn**)part)[3](part); }
#endif
#define PMR_SIZEOF_FileStreaming_Process PMR_VIEW_SIZE(0x10CC, 0x1140)
#define PMR_FILESTREAMING_THREADRUNNING  PMR_VIEW_SIZE(0x10C4, 0x1134)
#define PMR_IFCB_VALUE                   PMR_VIEW_SIZE(0x24, 0x28)
#define PMR_SIZEOF_ForceFeedback_Process PMR_VIEW_SIZE(0x530, 0x540)
#define PMR_SIZEOF_Tiles_Process         PMR_VIEW_SIZE(0x34, 0x50)
#define PMR_ACTMGR_1C                    PMR_VIEW_SIZE(0x1C, 0x20)        // m_1c (ProcessManager*)
#define PMR_ACTMGR_20                    PMR_VIEW_SIZE(0x20, 0x28)        // m_20 (the game)
#define PMR_ACTMGR_24                    PMR_VIEW_SIZE(0x24, 0x30)
#define PMR_ACTMGR_28                    PMR_VIEW_SIZE(0x28, 0x38)
#define PMR_ACTMGR_2C                    PMR_VIEW_SIZE(0x2C, 0x40)        // m_2c (u16)
#define PMR_SIZEOF_ActionEntry           PMR_VIEW_SIZE(0x14, 0x20)
#define PMR_ACTMGR_COUNT                 PMR_VIEW_SIZE(0x38, 0x4C)        // u32 action count
#define PMR_ACTMGR_ENTRIES               PMR_VIEW_SIZE(0x3C, 0x50)        // ActionEntry*
#define PMR_ACTMGR_PAUSED                PMR_VIEW_SIZE(0x40, 0x58)        // char
#define PMR_ACTMGR_CALLBACK              PMR_VIEW_SIZE(0x44, 0x60)        // the interface pack callback (State_Game_PlayInterfacePack)
#define PMR_ACTMGR_CBDATA                PMR_VIEW_SIZE(0x48, 0x68)        // its user data
#define PMR_SIZEOF_ActionManager_Process PMR_VIEW_SIZE(0x4C, 0x70)
#define PMR_TRIGGERS_ACTIVE              PMR_VIEW_SIZE(0x18, 0x1C)        // Process_Base::m_active
#define PMR_TRIGGERS_MGR                 PMR_VIEW_SIZE(0x20, 0x28)
#define PMR_TRIGGERS_THINGMGR            PMR_VIEW_SIZE(0x24, 0x30)
#define PMR_TRIGGERS_WORLD               PMR_VIEW_SIZE(0x28, 0x38)
#define PMR_TRIGGERS_ACTMGR              PMR_VIEW_SIZE(0x2C, 0x40)
#define PMR_TRIGGERS_PLAYERS             PMR_VIEW_SIZE(0x30, 0x48)
#define PMR_TRIGGERS_PAUSED              PMR_VIEW_SIZE(0x34, 0x50)
#define PMR_TRIGGERS_OBJECTIVES          PMR_VIEW_SIZE(0x38, 0x58)        // m_missionObjectives
#define PMR_TRIGGERS_TARGETS             PMR_VIEW_SIZE(0x3C, 0x60)        // MissionTarget[5] ({flag, Thing_Base*})
#define PMR_TRIGGERS_NUMTARGETS          PMR_VIEW_SIZE(0x64, 0xB0)
#define PMR_SIZEOF_Triggers_Process      PMR_VIEW_SIZE(0x68, 0xB8)
#define PMR_SIZEOF_WGX_TileBase          PMR_VIEW_SIZE(0x20, 0x28)
#define PMR_TILE(off32)                  (PMR_SIZEOF_WGX_TileBase + ((off32) - 0x20))
#define PMR_BWCAR(off32)                 (PMR_TILE(off32) + ((off32) > 0x40 ? PMR_VIEW_SIZE(0, 4) : 0))
#define PMR_GAMEPROC(off32)              PMR_VIEW_SIZE((off32), 2 * (off32))
#define PMR_TILES_THINGMANAGER           PMR_VIEW_SIZE(0x28, 0x38)
#define PMR_KARTSPAWN_SCRIPT             0x10
#define PMR_KARTSPAWN_PLAYER             0x58
#define PMR_KARTSPAWN_PASSIVE            PMR_VIEW_SIZE(0x5C, 0x60)
#define PMR_KSCRIPT(off32)               PMR_VIEW_SIZE((off32), (off32) < 0xB0 ? (off32) : 0xB0 + 2 * ((off32) - 0xB0))
#define PMR_KARTMGR_C                    PMR_VIEW_SIZE(0x0C, 0x14)        // ThingSource_PMR_Kart::m_c
#define PMR_KARTMGR_NETSOURCE            PMR_VIEW_SIZE(0x14, 0x20)        // the NetSourceBase base
#define PMR_KARTMGR_NETCLASS             PMR_VIEW_SIZE(0x38, 0x68)
#define PMR_KARTMGR_PROCESSES            PMR_VIEW_SIZE(0x48, 0x88)
#define PMR_KARTMGR_SCRIPT               PMR_VIEW_SIZE(0x4C, 0x90)
#define PMR_NETSRCGAME_MESSAGE           PMR_VIEW_SIZE(0x08, 0x10)
#define PMR_NETSRCGAME_MSGCONN           PMR_VIEW_SIZE(0x0C, 0x18)
#define PMR_NETSRCGAME_CLASS             PMR_VIEW_SIZE(0x24, 0x48)
#define PMR_NETSRCGAME_OBJCONN           PMR_VIEW_SIZE(0x28, 0x50)
#define PMR_SIZEOF_NetSourceGame         PMR_VIEW_SIZE(0x34, 0x68)
#define PMR_NSM_DISABLEDSTATE            PMR_VIEW_SIZE(0x04, 0x08)        // NetDisabledState's NetState subobject
#define PMR_NSM_STATEID                  PMR_VIEW_SIZE(0xB0, 0x150)       // m_stateID
#define PMR_NSM_STATE                    PMR_VIEW_SIZE(0xB4, 0x158)       // m_state (the state's NetState subobject)
#define PMR_NAVPROC_ACTIVE               PMR_VIEW_SIZE(0x18, 0x1C)        // Process_Base::m_active
#define PMR_NAVPROC_1C                   PMR_VIEW_SIZE(0x1C, 0x20)        // m_1c (the world's owner)
#define PMR_NAVPROC_HOLDER               PMR_VIEW_SIZE(0x28, 0x38)        // m_navHolder (NavHolder*)
#define PMR_NAVPROC_2D                   PMR_VIEW_SIZE(0x2D, 0x41)        // m_2d (race track support)
#define PMR_NAVPROC_HANDLES              PMR_VIEW_SIZE(0x38, 0x58)        // m_38 (the points' DOM handles, u32*)
#define PMR_NAVPROC_40                   PMR_VIEW_SIZE(0x40, 0x64)        // m_40
#define PMR_NAVPROC_VISITED              PMR_VIEW_SIZE(0x48, 0x6C)        // the visited list (int[64])
#define PMR_NAVPROC_148                  PMR_VIEW_SIZE(0x148, 0x16C)      // m_148 (deepest level)
#define PMR_NAVPROC_BITMASK              PMR_VIEW_SIZE(0x14C, 0x170)
#define PMR_SIZEOF_NavPoints_Process     PMR_VIEW_SIZE(0x150, 0x178)
#define PMR_SIZEOF_SbinetEngine          PMR_VIEW_SIZE(0x438, 0x5A8)
#define PMR_SBINET_ENGINE_PENDING        PMR_VIEW_SIZE(0x414, 0x568)
#define PMR_SIZEOF_NavPoint              PMR_VIEW_SIZE(0x80, 0xA0)
#define PMR_NAVPROC_OPEN                 PMR_VIEW_SIZE(0x30, 0x48)        // m_openList (the A* search's open list)
#define PMR_NAVPROC_CLOSED               PMR_VIEW_SIZE(0x34, 0x50)        // m_closedList
#define PMR_NAVPOINT_LINKS_END           PMR_VIEW_SIZE(0x3C, 0x48)        // the end of m_out (the links' node indexes)
#define PMR_NAVPOINT_CHANCE              PMR_VIEW_SIZE(0x4C, 0x60)        // m_4a[2] (percent: enabled for a search)
#define PMR_NAVPOINT_FLAGS               PMR_VIEW_SIZE(0x58, 0x6C)        // m_flags (1 enabled, 2 open, 4 closed)
#define PMR_NAVPOINT_PARENT              PMR_VIEW_SIZE(0x5C, 0x70)
#define PMR_NAVPOINT_NEXT                PMR_VIEW_SIZE(0x60, 0x78)        // m_next (open / closed list link)
#define PMR_NAVPOINT_COST                PMR_VIEW_SIZE(0x64, 0x80)        // m_64[0..2]: cost, estimate, total
#define PMR_WORLDHEADER_RULES            PMR_VIEW_SIZE(0xC0, 0x110)       // m_rules (WorldGameRules*)
#define PMR_WORLDHEADER_PACING           PMR_VIEW_SIZE(0xC4, 0x118)       // m_pacing (WorldPacingProfiles*)
#define PMR_WORLDHEADER_MUSIC            PMR_VIEW_SIZE(0x4C, 0x80)
#define PMR_WORLDHEADER_50               PMR_VIEW_SIZE(0x50, 0x88)        // m_50
#define PMR_WORLDHEADER_SKY              PMR_VIEW_SIZE(0x64, 0xA0)        // m_5c[2] (the sky texture, u16)
#define PMR_WORLDHEADER_MUTESOUND        PMR_VIEW_SIZE(0x51, 0x89)        // m_muteSound (then m_reverbDelay)
#define PMR_WORLDHEADER_REVERBFB         PMR_VIEW_SIZE(0x68, 0xA4)
#define PMR_VOLUME_ACTIVE                PMR_VIEW_SIZE(0x0C, 0x10)        // m_state (u16: 1 = enabled)
#define PMR_VOLUME_SHAPE                 PMR_VIEW_SIZE(0x20, 0x28)        // m_shape (then m_kind)
#define PMR_VOLUME_CENTER                PMR_VIEW_SIZE(0x30, 0x38)        // m_center
#define PMR_VOLUME_NEAR                  PMR_VIEW_SIZE(0x40, 0x48)        // m_near (then m_range)
#define PMR_VOLUME_BOX                   PMR_VIEW_SIZE(0x48, 0x50)        // m_box (BSPN0*)
#define PMR_VOLUME_PARAMS                PMR_VIEW_SIZE(0x4C, 0x58)        // m_params (the kind's record)
#define PMR_SIZEOF_WGX_TileVolume        PMR_VIEW_SIZE(0x50, 0x60)
#define PMR_P2P_MATRIX                   PMR_VIEW_SIZE(0x20, 0x28)
#define PMR_P2P_FX                       PMR_VIEW_SIZE(0x60, 0x68)        // m_fx (Script_EventSequence*)
#define PMR_P2P_RADIUS                   PMR_VIEW_SIZE(0x74, 0x88)        // m_radius (then m_count, m_flags)
#define PMR_P2P_TARGETS                  PMR_VIEW_SIZE(0x80, 0x98)        // m_targets (then m_damage)
#define PMR_WORLD_DATA                   PMR_VIEW_SIZE(0x2C, 0x40)
#define PMR_WORLD_RUNNING                PMR_VIEW_SIZE(0x4C, 0x74)

#if defined(_MSC_VER)
#define PMR_NATIVE_SYMBOL(sym)
#else
#define PMR_NATIVE_SYMBOL_STR2(x) #x
#define PMR_NATIVE_SYMBOL_STR(x) PMR_NATIVE_SYMBOL_STR2(x)
#define PMR_NATIVE_SYMBOL(sym) __asm__(PMR_NATIVE_SYMBOL_STR(__USER_LABEL_PREFIX__) sym)
#endif

#if defined(_MSC_VER)
#define PMR_PTR32(T) T
#else
template <class T> struct PmrPtr32 { unsigned int v; operator T() const { return (T)(unsigned long long)v; } T operator->() const { return (T)(unsigned long long)v; } };
#define PMR_PTR32(T) PmrPtr32<T>
#endif

#endif
