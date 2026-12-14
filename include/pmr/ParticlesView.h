#ifndef PMR_PARTICLESVIEW_H
#define PMR_PARTICLESVIEW_H

#include "pmr/ViewSize.h"

// Particles_Process members
#define PMR_PARTICLES_GX            PMR_VIEW_SIZE(0x1C, 0x20)   // m_1c: the GX (mesh) particle group
#define PMR_PARTICLES_SPRITE        PMR_VIEW_SIZE(0x20, 0x28)   // m_20: the two sprite particle groups
#define PMR_PARTICLES_HEAT          PMR_VIEW_SIZE(0x24, 0x30)   // m_24: the heat particle group
#define PMR_PARTICLES_THINGS        PMR_VIEW_SIZE(0x28, 0x38)   // m_28: ThingManager_Process
#define PMR_PARTICLES_VIEWS         PMR_VIEW_SIZE(0x2C, 0x40)   // m_2c: ViewManager_Process
#define PMR_PARTICLES_LINES         PMR_VIEW_SIZE(0x30, 0x48)   // m_30: Lines_Process
#define PMR_PARTICLES_COLLISIONS    PMR_VIEW_SIZE(0x34, 0x50)   // m_34: Collisions_Process
#define PMR_PARTICLES_ACTIVE_GX     PMR_VIEW_SIZE(0x3C, 0x5C)   // m_3c
#define PMR_PARTICLES_ACTIVE_SPRITE PMR_VIEW_SIZE(0x40, 0x60)   // m_40
#define PMR_PARTICLES_ACTIVE_HEAT   PMR_VIEW_SIZE(0x44, 0x64)   // m_44
#define PMR_PARTICLES_48            PMR_VIEW_SIZE(0x48, 0x68)   // m_48 / m_49 / m_4a

#define PMR_VIEWMANAGER_PLAYERMODE  PMR_VIEW_SIZE(0x504, 0x634)

// The elements
#define PMR_SIZEOF_ParticleGX       PMR_VIEW_SIZE(0x1B0, 0x1C0)
#define PMR_SIZEOF_ParticleSprite   PMR_VIEW_SIZE(0xD0, 0xE0)
#define PMR_SIZEOF_ParticleHeat     PMR_VIEW_SIZE(0x90, 0xA0)
#if !defined(_MSC_VER)
#define PMR_PARTICLE_DEF(T) T* m_def; u8 m_defPad[8];
#endif

#define PMR_SCRIPTPARTICLE_LIFE     PMR_VIEW_SIZE(0x08, 0x10)   // m_lifeMin, m_lifeMax
#define PMR_SCRIPTPARTICLE_COLORS   PMR_VIEW_SIZE(0x14, 0x1C)
#define PMR_SCRIPTPARTICLE_SPAWNS   PMR_VIEW_SIZE(0x1C, 0x28)   // {m_spawnCount, m_spawns}

#if !defined(_MSC_VER)
#pragma pack(push, 4)
struct PmrKeyTrack4 { u32 m_count; void* m_keys; };
#pragma pack(pop)
struct PmrKeyTrack { u32 m_count; void* m_keys; PmrKeyTrack(const PmrKeyTrack4& t) : m_count(t.m_count), m_keys(t.m_keys) {} };
#endif

#endif
