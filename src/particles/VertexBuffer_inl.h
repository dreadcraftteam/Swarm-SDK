//==== Blobulator. Copyright 2005-2006, Rosware LLC, All rights reserved. ====//
//
// Purpose:
//
//============================================================================//

#ifndef VERTEXBUFFER_INL_H
#define VERTEXBUFFER_INL_H

// NOTE: Wherever this file is included, ImpDefines.h should be included before this file is included.

#if (DRAW_MODE==DRAW_STRIPS)
	#include "TriStripVertexBuffer_inl.h"
#elif (DRAW_MODE==DRAW_INDEX_STRIPS)
	#include "IndexTriStripVertexBuffer_inl.h"
#elif (DRAW_MODE==DRAW_INDEX_TRIS)
	#include "IndexTriVertexBuffer_inl.h"
#elif (DRAW_MODE==DRAW_SORTED_INDEX_TRIS)
	#include "SortedIndexTriVertexBuffer_inl.h"
#elif (DRAW_MODE==DRAW_MT_SORTED_INDEX_TRIS)
	#include "MTSortedIndexTriVertexBuffer_inl.h"
#elif (DRAW_MODE==DRAW_MT_INDEX_TRIS)
	#include "MTIndexTriVertexBuffer_inl.h"
#endif

#endif //VERTEXBUFFER_INL_H