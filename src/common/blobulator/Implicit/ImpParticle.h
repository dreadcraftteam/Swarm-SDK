//==== Blobulator. Copyright 2005-2006, Rosware LLC, All rights reserved. ====//
//
// Purpose: 
//
//============================================================================//

#ifndef IMPPARTICLE_H
#define IMPPARTICLE_H

#include "../Point3D.h"
#include "ImpDefines.h"

class ImpParticleCacheNode;

#if (RENDER_MODE == RENDER_SWEEP) || (RENDER_MODE == RENDER_MC) || (RENDER_MODE == RENDER_HASH) || (RENDER_MODE == RENDER_INF_HASH) || (RENDER_MODE == RENDER_VOLUMETRIC)
	#define USE_VMX_PARTICLE 0
#else
	#define USE_VMX_PARTICLE (BLR_USE_SSE2)
#endif

class ALIGN16 ImpParticle
{
 public:
	ALIGN16 Point3D center;	// X, Y, Z fieldRScaleSq

	// In case this has not been integrated in the vector above
#if USE_VMX_PARTICLE == 0
	float fieldRScaleSq;
#endif

	// Do we actually need this anymore? (in some cases yes, it would be better to remove this).
	float scale, pad1, pad2, pad3;
	// NOTE: I can fit three more floats in here without sacrificing SSE alignment

	ImpParticle();

	void setFieldScale(float _scale);
	float GetFieldRScaleSq() const;

	ImpParticle(const ImpParticle& other)
		:
#if USE_VMX_PARTICLE == 0
		fieldRScaleSq(other.fieldRScaleSq),
#endif
		scale(other.scale)
	{
		center.sse_vec = other.center.sse_vec;
	}

	ImpParticle& operator=(const ImpParticle& other)
	{
		// No need to self test here
		center.sse_vec = other.center.sse_vec;
#if USE_VMX_PARTICLE == 0
		fieldRScaleSq = other.fieldRScaleSq;
#endif
		scale = other.scale;
		
		return (*this);
	}

private:
	static const int W = 3;

} ALIGN16_POST;

class ImpParticleWithOneInterpolant : public ImpParticle
{
public:
	ALIGN16 Point3D interpolants1;
};

class ImpParticleWithTwoInterpolants : public ImpParticleWithOneInterpolant
{
public:
	ALIGN16 Point3D interpolants2;
};

class ImpParticleWithFourInterpolants : public ImpParticleWithTwoInterpolants
{
public:
	ALIGN16 Point3D interpolants3;
	ALIGN16 Point3D interpolants4;
};

#endif // IMPPARTICLE_H