//====== Copyright © 1996-2004, Valve Corporation, All rights reserved. =======
//
// Purpose: 
//
//=============================================================================
#include "mathlib/camera.h"
#include "tier0/dbg.h"
#include "mathlib/vector.h"
#include "mathlib/vmatrix.h"
#include "tier2/tier2.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


// matrix to align our Valve coordinate system camera space with a standard viewing coordinate system
// x-axis goes from left to right in view space (right in camera space)
// y-axis goes from bottom to top in view space (up in camera space)
// z-axis goes from far to near in view space (-forward in camera space)
// g_ViewAlignMatrix.Init( Vector(0,-1,0), Vector(0,0,1), Vector(-1,0,0), vec3_origin );
// The constructor takes sequential matrix rows, which are basis vectors in view space (so transposed from the init)
static matrix3x4_t g_ViewAlignMatrix( 0, 0, -1, 0,		-1, 0, 0, 0,		0, 1, 0, 0 );

//-----------------------------------------------------------------------------
// accessors for generated matrices
//-----------------------------------------------------------------------------
void ComputeViewMatrix( matrix3x4_t *pWorldToView, matrix3x4_t *pCameraToWorld, const Camera_t &camera )
{
	AngleMatrix( camera.m_angles, camera.m_origin, *pCameraToWorld );
	matrix3x4_t tmp;
	ConcatTransforms( *pCameraToWorld, g_ViewAlignMatrix, tmp );
	MatrixInvert( tmp, *pWorldToView );
}

void ComputeViewMatrix( matrix3x4_t *pWorldToView, const Camera_t &camera )
{
	matrix3x4_t cameraToWorld;
	ComputeViewMatrix( pWorldToView, &cameraToWorld, camera );
}

void ComputeViewMatrix( VMatrix *pWorldToView, const Camera_t &camera )
{
	matrix3x4_t transform, invTransform;
	AngleMatrix( camera.m_angles, camera.m_origin, transform );

	VMatrix matRotate( transform );
	VMatrix matRotateZ;
	MatrixBuildRotationAboutAxis( matRotateZ, Vector(0,0,1), -90 );
	MatrixMultiply( matRotate, matRotateZ, matRotate );

	VMatrix matRotateX;
	MatrixBuildRotationAboutAxis( matRotateX, Vector(1,0,0), 90 );
	MatrixMultiply( matRotate, matRotateX, matRotate );
	transform = matRotate.As3x4();

	MatrixInvert( transform, invTransform );
	pWorldToView->Init( invTransform );
}

void ComputeProjectionMatrix( VMatrix *pCameraToProjection, const Camera_t &camera, int width, int height )
{
	float flApsectRatio = (float)width / (float)height;
	ComputeProjectionMatrix( pCameraToProjection, camera.m_flZNear, camera.m_flZFar, camera.m_flFOVX, flApsectRatio );
}

void ComputeProjectionMatrix( VMatrix *pCameraToProjection, float flZNear, float flZFar, float flFOVX, float flAspectRatio )
{
	float halfWidth = tan( flFOVX * M_PI / 360.0 );
	float halfHeight = halfWidth / flAspectRatio;
	memset( pCameraToProjection, 0, sizeof( VMatrix ) );
	pCameraToProjection->m[0][0]  = 1.0f / halfWidth;
	pCameraToProjection->m[1][1]  = 1.0f / halfHeight;
	pCameraToProjection->m[2][2] = flZFar / ( flZNear - flZFar );
	pCameraToProjection->m[3][2] = -1.0f;
	pCameraToProjection->m[2][3] = flZNear * flZFar / ( flZNear - flZFar );
}


//-----------------------------------------------------------------------------
// Computes the screen space position given a screen size
//-----------------------------------------------------------------------------
void ComputeScreenSpacePosition( Vector2D *pScreenPosition, const Vector &vecWorldPosition, 
	const Camera_t &camera, int width, int height )
{
	VMatrix view, proj, viewproj;
	ComputeViewMatrix( &view, camera );
	ComputeProjectionMatrix( &proj, camera, width, height );
	MatrixMultiply( proj, view, viewproj );

	Vector vecScreenPos;
	Vector3DMultiplyPositionProjective( viewproj, vecWorldPosition, vecScreenPos );

	pScreenPosition->x = ( vecScreenPos.x + 1.0f ) * width / 2.0f;
	pScreenPosition->y = ( -vecScreenPos.y + 1.0f ) * height / 2.0f;
}


