//==== Blobulator. Copyright 2005-2006, Rosware LLC, All rights reserved. ====//
//
// Purpose:
//
//============================================================================//

#ifndef MTINDEXTRIVERTEXBUFFER_H
#define MTINDEXTRIVERTEXBUFFER_H

#include "../Implicit/ImpDefines.h"
#include "VertexInfo.h"

#if (MT_ENABLED == 1)
#include "../Point3D.h"
#include "../SmartArray.h"
#include "LocalBuffer.h"
#include "materialsystem/imesh.h"

class ImpTile;

class MTIndexTriVertexBuffer
{
public:
	MTIndexTriVertexBuffer(void);
	~MTIndexTriVertexBuffer(void);

	__forceinline void init();

	__forceinline void beginFrame(void* pRenderContext);
	__forceinline void endFrame();

	__forceinline void beginBuffer();
	__forceinline void endBuffer();

	__forceinline void beginTile(ImpTile* tile);
	__forceinline void endTile();

	__forceinline void beginCube(cube_index_t slice);
	__forceinline void endCube();

	__forceinline void beginTriStrip();
	__forceinline void endTriStrip();

	__forceinline void static clearId(vbId_t* vertexId);
	__forceinline bool isIdValid(const vbId_t* vertexId);
	__forceinline void drawVertex(const vbId_t* vertexId);

	__forceinline void beginVertex(vbId_t* out_vertex_id);
	__forceinline void setVertexPosition(Point3D& pos);
	__forceinline void setVertexNormal(Point3D& norm);
	__forceinline void setVertexTangent(Point3D& tang);
	__forceinline void setVertexColor(Point3D& color);
	__forceinline void setVertexUV(float u, float v);
	__forceinline void endVertex(vbId_t* vertexId);

private:
	ImpTile* m_tile;

	vbVertex_t* m_curVertex;
	vbBuffer_t* m_curBuffer;

	unsigned short m_curTime;
	unsigned short m_nVerticesOutput;

#if (COUNT_N_INDECIES)
	int m_nIndeciesOutput;
#endif

	unsigned short m_stat_no_flushes;
};

#endif

#endif // MTINDEXTRIVERTEXBUFFER_H