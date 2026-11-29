//==== Blobulator. Copyright 2005-2006, Rosware LLC, All rights reserved. ====//
//
// Purpose:
//
//============================================================================//

#ifndef PHYSPARTICLE_H
#define PHYSPARTICLE_H

#include "../Point3D.h"

class PhysParticleCacheNode;

class PhysParticle
{
public:
	ALIGN16 Point3D center;

	// NOTE: The radius is not used currently!!!!
	float radius;
	Point3D force, velocity;//, neighbors;
	int neighbor_count;
	int neighbor_list;
	PhysParticleCacheNode* neighbors;

	PhysParticle();

	int group;
	int prev_group;

	// I believe these three variables aren't used
	int frozen;
	int temp1;
	int temp2;
};

class PhysParticleCacheNode
{
public:
	PhysParticle* particle;
	float dist;
	Point3D r;
};

#endif // PHYSPARTICLE_H