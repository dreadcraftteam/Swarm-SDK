//==== Blobulator. Copyright 2005-2006, Rosware LLC, All rights reserved. ====//
//
// Purpose:
//
//============================================================================//

#ifndef PARTICLECACHE_H
#define PARTICLECACHE_H

// NOTE: Wherever this file is included, ImpDefines.h should be included before this file is included.

#if (CACHE_MODE==PROJECTING_PARTICLE_CACHE)
	#define PARTICLE_CACHE_CLASS ProjectingParticleCache
	#include "ProjectingParticleCache.h"
#elif (CACHE_MODE==SIDE_PROJECTING_PARTICLE_CACHE)
	#define PARTICLE_CACHE_CLASS SideProjectingParticleCache
	#include "SideProjectingParticleCache.h"
#elif (CACHE_MODE==MC_PARTICLE_CACHE)
	#define PARTICLE_CACHE_CLASS MCParticleCache
	#include "MCParticleCache.h"
#elif (CACHE_MODE==HASH_PARTICLE_CACHE)
	#define PARTICLE_CACHE_CLASS HashParticleCache
	#include "HashParticleCache.h"
#elif (CACHE_MODE==INF_HASH_PARTICLE_CACHE)
	#define PARTICLE_CACHE_CLASS InfHashParticleCache
	#include "InfHashParticleCache.h"
#elif (CACHE_MODE==VOLUMETRIC_PARTICLE_CACHE)
	#define PARTICLE_CACHE_CLASS VolumetricParticleCache
	#include "VolumetricParticleCache.h"
#endif

#endif // PARTICLECACHE_H