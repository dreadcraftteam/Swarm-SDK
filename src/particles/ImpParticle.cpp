//==== Blobulator. Copyright 2005-2006, Rosware LLC, All rights reserved. ====//
//
// Purpose:
//
//============================================================================//

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>

#ifdef IS_WINDOWS_PC
	#include <windows.h>
	#include <gl/gl.h>
	#include <gl/glu.h>
#endif

#include "Rand.h"
#include "blobulator/Implicit/ImpParticle.h"

#include "memdbgon.h"

ImpParticle::ImpParticle() 
{
}

void ImpParticle::setFieldScale(float _scale)
{
	scale = _scale;

	if (_scale > 1.0f) 
		_scale = 1.0f;

	if (_scale <= 0.0f) 
		_scale = 0.001f;

	float fieldRScale = (1.0f / _scale);

#if USE_VMX_PARTICLE
	center[W] = fieldRScale * fieldRScale;
#else
	fieldRScaleSq = fieldRScale * fieldRScale;
#endif
}

float ImpParticle::GetFieldRScaleSq() const
{
#if USE_VMX_PARTICLE
	return center[W];
#else
	return fieldRScaleSq;
#endif
}