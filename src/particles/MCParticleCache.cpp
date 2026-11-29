//==== Blobulator. Copyright 2005-2006, Rosware LLC, All rights reserved. ====//
//
// Purpose: A simple particle cache that searches for our particles in 
//	a 3D grid.
// 
// - 11/13/2026, increased limits
//
//============================================================================//

#include "blobulator/Util/Constants.h"
#include "blobulator/Implicit/MCParticleCache.h"

#if (DRAW_MODE==DRAW_STRIPS) || (DRAW_MODE==DRAW_INDEX_STRIPS)
	#include "tier0/vprof.h"
#else
	#include <stdio.h>
#endif

#include "memdbgon.h"

#if (CACHE_MODE == MC_PARTICLE_CACHE)
// Not thread safe
#if (DYNAMIC_ALLOC==1)
	MCArrayItem_t (*MCParticleCache::mcpc_array)[mcpc_ySize][mcpc_zSize];
#else
	MCArrayItem_t MCParticleCache::mcpc_array[mcpc_xSize][mcpc_ySize][mcpc_zSize];
#endif

MCParticleCache::MCParticleCache(float _renderCubeWidth, float _renderInteractionRadius) : insertCount(0), getCount(0), searchCount(0), clearCount(0), check_list_size(0), cubeWidth(_renderCubeWidth), oneOverCubeWidth(1.0f/_renderCubeWidth), n_tiles(0), memory_total(0)
{
#if (DYNAMIC_ALLOC==1)
	mcpc_array = (MCArrayItem_t (*)[mcpc_ySize][mcpc_zSize])malloc(sizeof(MCArrayItem_t) * mcpc_xSize*mcpc_ySize*mcpc_zSize);
#endif

	cacheDimensions.set(mcpc_xSize*_renderCubeWidth, mcpc_ySize*_renderCubeWidth, mcpc_zSize*_renderCubeWidth);
	setOffset(Point3D(0.0f, 0.0f, 0.0f));

	for(int i = 0; i < mcpc_xSize; i++)
		for(int j = 0; j < mcpc_ySize; j++)
			for(int k = 0; k < mcpc_zSize; k++)
			{
				mcpc_array[i][j][k].particlesHere = NULL;
				mcpc_array[i][j][k].particlesCloseby = NULL;
			}

	particles_size = 0;
	clear_list_size = 0;
	particles_closeby_size = 0;
	clear_closeby_size = 0;

	generate_check_list(_renderInteractionRadius, cubeWidth);

	// IMP_PRINT("MCParticleCache ctor: renderCubeWidth=%f renderInteractionRadius=%f\n", _renderCubeWidth, _renderInteractionRadius);
}	

void MCParticleCache::generate_check_list(float cutoff_r, float cube_width)
{
	check_list_size = 0;

	int xStep = mcpc_zSize * mcpc_ySize;
	int yStep = mcpc_zSize;
	int zStep = 1;

	float radius = cutoff_r / cube_width;
	int i_radius = round_up(radius);

	float radiusSq = radius * radius;

#if (USE_BIT_MASK == 1)
	float radius2 = radius * 3;
	float radius2Sq = radius2 * radius2;
	int mark_count = 0;
#endif

	for (int i = -i_radius; i <= i_radius; i++)
		for (int j = -i_radius; j <= i_radius; j++)
			for (int k = -i_radius; k <= i_radius; k++)
			{
				int mindx = (i > 0 ? i - 1 : (i < 0 ? i + 1 : 0));
				int mindy = (j > 0 ? j - 1 : (j < 0 ? j + 1 : 0));
				int mindz = (k > 0 ? k - 1 : (k < 0 ? k + 1 : 0));
				int minDistSq = (mindx * mindx + mindy * mindy + mindz * mindz);

				if (float(minDistSq) <= radiusSq)
				{
					// dreadcraft; maybe its safe
					if (check_list_size >= MAX_CHECKLIST_SIZE)
					{
						Warning("MCParticleCache: check_list overflow! radius=%f cube_width=%f cutoff_r=%f i_radius=%d (MAX=%d)\n", radius, cube_width, cutoff_r, i_radius, MAX_CHECKLIST_SIZE);
						return;
					}

					CheckListItem* item = &(check_list[check_list_size++]);
					item->offset = xStep * i + yStep * j + zStep * k;

#if (USE_BIT_MASK == 1)
					item->mask = 0;
					...
#endif
				}
			}
	
	// IMP_PRINT("i_radius = %d, check_list_size = %d\n", i_radius, check_list_size);
}

void MCParticleCache::setCubeWidthAndRadius(float _renderCubeWidth, float _renderInteractionRadius)
{
	if (_renderCubeWidth <= 0.0f)
		return;

	cubeWidth = _renderCubeWidth;
	oneOverCubeWidth = 1.0f / _renderCubeWidth;

	cacheDimensions.set(mcpc_xSize * _renderCubeWidth, mcpc_ySize * _renderCubeWidth, mcpc_zSize * _renderCubeWidth);

	// recount mins and maxs from offset
	setOffset(offset);
	generate_check_list(_renderInteractionRadius, _renderCubeWidth);
}

// TODO: I should divide space into 4 blocks instead of three... then I 
// can use bit shifting instead of division here to make this stuff much faster.
void MCParticleCache::addParticle(ImpParticle* b)
{
	float fx = (b->center.p[0] - BBMins[0]) * oneOverCubeWidth;
	float fy = (b->center.p[1] - BBMins[1]) * oneOverCubeWidth;
	float fz = (b->center.p[2] - BBMins[2]) * oneOverCubeWidth;

	int x = trunc(fx);
	int y = trunc(fy);
	int z = trunc(fz);

	// dreadcraft; maybe its safe
	if (x < 0 || x >= mcpc_xSize || y < 0 || y >= mcpc_ySize || z < 0 || z >= mcpc_zSize)
	{
		return;
	}

	if (particles_size >= MAX_PARTICLES)
	{
		Warning("MCParticleCache: particles[] overflow (MAX_PARTICLES=%d)\n", MAX_PARTICLES);
		return;
	}

	if (clear_list_size >= MAX_PARTICLES)
	{
		Warning("MCParticleCache: clear_list[] overflow (MAX_PARTICLES=%d)\n", MAX_PARTICLES);
		return;
	}

#if (USE_BIT_MASK == 1)
	int pos = trunc((fx - float(x)) * 3.0f);
	...
#endif

		MCArrayItem_t* arrayItem = &MCPC_ARRAY(x, y, z);

	if (arrayItem->particlesHere == NULL)
	{
		clear_list[clear_list_size++] = arrayItem;
	}

	MCCParticleListNode_t* newNode = &particles[particles_size++];
	newNode->particle = b;
#if (USE_BIT_MASK)
	newNode->mask = mask;
#endif
	newNode->next = arrayItem->particlesHere;
	arrayItem->particlesHere = newNode;

	insertCount++;
}
#endif // MC_PARTICLE_CACHE