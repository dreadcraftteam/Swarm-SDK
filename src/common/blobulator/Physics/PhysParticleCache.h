//==== Blobulator. Copyright 2005-2006, Rosware LLC, All rights reserved. ====//
//
// Purpose:
//
//============================================================================//

#ifndef PHYSPARTICLECACHE_H
#define PHYSPARTICLECACHE_H

#include "../SmartArray.h"
#include "../Point3D.h"
#include "../Implicit/ImpDefines.h"
#include "PhysParticle.h"

#define CUBE(a) ((a) * (a) * (a))
#define MAX_CHECKLIST_DIAMETER 19
#define MAX_CHECKLIST_SIZE CUBE(MAX_CHECKLIST_DIAMETER)

const int xSize = PARTICLE_CACHE_XSIZE;
const int ySize = PARTICLE_CACHE_YSIZE;
const int zSize = PARTICLE_CACHE_ZSIZE;

class PhysParticleListNode
{
  public:
	PhysParticle* particle;
	PhysParticleListNode* next;
	
	// TODO: shouldn't really be here
	int mask;
};

// TODO: Rather than using pointers here, I should
// use unsigned shorts that are indexes into the array....
// it will save lots and lots of memory and really increase
// performance (as it did in imprenderer)
struct ArrayItem
{
	PhysParticleListNode* particlesHere;
};

struct CheckListItem
{
	int offset;
	int mask;
};

struct PhysParticleAndDist
{
	PhysParticle* particle;
	float distSq;
};

class PhysParticleCache
{
  // Allocating the array within the class is slower
  // Probably a static allocation within the class is fine

  public:
	PhysParticleCache();
	PhysParticleCache(float interactionRadius, float cubeWidth = 0.0f);
	~PhysParticleCache();

	void setCacheParams(float interactionRadius, float cubeWidth = 0.0f);
	void setInteractionRadius(float interactionRadius) { setCacheParams(interactionRadius); }
	void setCubeWidth(float cubeWidth) { setCacheParams(-1.0f, cubeWidth); }
	void setOffset(Point3D const& offset);

	void beginFrame();
	void beginTile(int nParticles);
	void insertParticle(PhysParticle* b);
	void calcNeighbors(PhysParticle* b, PhysParticle*** neighbors, int* size);
	void endTile();
	void endFrame();

	Point3D getOuterDimensions() { return outerDimensions; };
	Point3D getInnerDimensions() { return innerDimensions; };
	float getMarginWidth() { return marginWidth; };

	inline PhysParticleAndDist* get(PhysParticle *b);
	
 private:

	void generateCheckList(float cutoff_r, float cube_width);
	void recalculateBB();
	void recalculateDimensions();

	ArrayItem(*array)[ySize][zSize];

	int marginNCubes;
	float marginWidth;

	Point3D offset;

	Point3D outerDimensions;
	Point3D outerBBMins;
	Point3D outerBBMaxs;

	Point3D innerDimensions;
	Point3D innerBBMins;
	Point3D innerBBMaxs;

	int insertCount;
	int getCount;
	int searchCount;
	int clearCount;

	int check_list_size;
	CheckListItem check_list[MAX_CHECKLIST_SIZE];

	// TODO: Is it necessary to store these
	float cubeWidth, oneOverCubeWidth;
	float interactionRadius;
	float interactionRadiusSq;

	// TODO: I can keep a next particle pointer inside particles to get rid of this array
	SmartArray<PhysParticleListNode> particles_sa;
	SmartArray<ArrayItem*> clear_list_sa;
	SmartArray<PhysParticle*> particles_closeby_sa2;
};

class PhysParticleCacheFactory
{
public:
	static PhysParticleCacheFactory* factory;

	PhysParticleCache* getCache();
	void returnCache(PhysParticleCache* cache);

private:
	PhysParticleCacheFactory();
	SmartArray<PhysParticleCache*> m_caches;
};

#endif // PHYSPARTICLECACHE_H