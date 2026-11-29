//==== Blobulator. Copyright 2005-2006, Rosware LLC, All rights reserved. ====//
//
// Purpose:
//
//============================================================================//

#ifndef VERTEXBUFFER_H
#define VERTEXBUFFER_H

// NOTE: Wherever this file is included, ImpDefines.h should be included before this file is included.

#if (DRAW_MODE==DRAW_STRIPS)
	#include "TriStripVertexBuffer.h"
#elif (DRAW_MODE==DRAW_INDEX_STRIPS)
	#include "IndexTriStripVertexBuffer.h"
#elif (DRAW_MODE==DRAW_INDEX_TRIS)
	#include "IndexTriVertexBuffer.h"
#elif (DRAW_MODE==DRAW_MT_INDEX_TRIS)
	#include "MTIndexTriVertexBuffer.h"
#endif

#if (DRAW_MODE==DRAW_STRIPS)
	#define VERTEX_BUFFER_CLASS TriStripVertexBuffer
#elif (DRAW_MODE==DRAW_INDEX_STRIPS)
	#define VERTEX_BUFFER_CLASS IndexTriStripVertexBuffer
#elif (DRAW_MODE==DRAW_INDEX_TRIS)
	#define VERTEX_BUFFER_CLASS IndexTriVertexBuffer
#elif (DRAW_MODE==DRAW_SORTED_INDEX_TRIS)
	#define VERTEX_BUFFER_CLASS SortedIndexTriVertexBuffer
#elif (DRAW_MODE==DRAW_MT_INDEX_TRIS)
	#define VERTEX_BUFFER_CLASS MTIndexTriVertexBuffer
#endif

#if (DRAW_MODE==DRAW_STRIPS || DRAW_MODE==DRAW_INDEX_STRIPS)
	#define DRAWING_TRIS 0
	#define DRAWING_STRIPS 1
#else
	#define DRAWING_TRIS 1
	#define DRAWING_STRIPS 0
#endif

#endif // VERTEXBUFFER_H