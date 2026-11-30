#include <basetypes.h>
#include <float.h>
#include "eigen.h"

static matrix3x4_t Transpose(const matrix3x4_t &a)
{
	return matrix3x4_t(a[0][0],a[1][0],a[2][0],0,
		a[0][1],a[1][1],a[2][1],0,
		a[0][2],a[1][2],a[2][2],0 );
}
static matrix3x4_t operator *(const matrix3x4_t &a,const matrix3x4_t &b)
{
	// only works with 3x3 part!!!
	matrix3x4_t m(0,0,0,0, 0,0,0,0, 0,0,0,0);
	VectorIRotate(a[0],b,m[0]);
	VectorIRotate(a[1],b,m[1]);
	VectorIRotate(a[2],b,m[2]);
	return m;	
}


Quaternion Diagonalizer( const matrix3x4_t &A, Vector &d )
{
	// A must be a symmetric matrix.
	// returns quaternion q such that its corresponding matrix Q
	// can be used to Diagonalize A
	// Note, this routine has been adapted to valve's matrix conventions
	// which is C-style row-major matrix using common mathtext  (openglish) column conventions for
	// representing transforms (rotation and position):   v' = Mv
	// Valve's quaternion conventions are the same that everybody uses novodex, d3d, ogl.
	// Diagonal matrix D = Transpose(Q) * A * Q;  and  A = QT*D*Q
	// The columns of Q are the eigenvectors D's diagonal is the eigenvalues
	// As per 'column' convention if Q = q.getmatrix(); then Q*v = q*v*conj(q)
	int maxsteps = 24;  // certainly wont need that many.
	int i;
	Quaternion q( 0, 0, 0, 1 );
	for ( i = 0; i < maxsteps; i++ )
	{
		matrix3x4_t Q  ; //   Q*v == q*v*conj(q)
		QuaternionMatrix( q, Q );
		matrix3x4_t D  = Transpose( Q ) * A * Q;  // A = Q*D*Q^T
		Vector offdiag( D[1][2], D[0][2], D[0][1] ); // elements not on the diagonal
		d = Vector( D[0][0], D[1][1], D[2][2] );
		Vector om( fabsf( offdiag.x ), fabsf( offdiag.y ), fabsf( offdiag.z ) ); // mag of each offdiag elem
		int k = ( om.x > om.y && om.x > om.z ) ? 0 : ( om.y > om.z ) ? 1 : 2; // index of largest element of offdiag
		int k1 = ( k + 1 ) % 3;
		int k2 = ( k + 2 ) % 3;
		if ( offdiag[k] == 0.0f ) break;  // diagonal already
		float thet = ( D[k2][k2] - D[k1][k1] ) / ( 2.0f * offdiag[k] );
		float sgn = ( thet > 0.0f ) ? 1.0f : -1.0f;
		thet    *= sgn; // make it positive
		float t = sgn / ( thet + ( ( thet < 1.E6f ) ? sqrtf( thet * thet + 1.0f ) : thet ) ) ; // sign(T)/(|T|+sqrt(T^2+1))
		float c = 1.0f / sqrtf( t * t + 1.0f ); //  c= 1/(t^2+1) , t=s/c
		if ( c == 1.0f ) break;  // no room for improvement - reached machine precision.
		Quaternion jr( 0, 0, 0, 0 ); // jacobi rotation for this iteration.
		jr[k] = sgn * sqrtf( ( 1.0f - c ) / 2.0f );  // using 1/2 angle identity sin(a/2) = sqrt((1-cos(a))/2)
		jr[k] *= -1.0f; // ??since our quat-to-matrix convention was for v*M instead of M*v
		jr.w  = sqrtf( 1.0f - jr[k] * jr[k] );
		if ( jr.w == 1.0f ) break; // reached limits of floating point precision
		QuaternionMult( q, jr, q ); //q =  q*jr;
		QuaternionNormalize( q );
	}
	return q;
}

