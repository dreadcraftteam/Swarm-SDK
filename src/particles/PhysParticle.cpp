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
#include "blobulator/Physics/PhysParticle.h"

PhysParticle::PhysParticle() : center(), radius(1.0)
{
}