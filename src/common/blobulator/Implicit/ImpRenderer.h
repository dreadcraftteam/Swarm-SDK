//==== Blobulator. Copyright 2005-2006, Rosware LLC, All rights reserved. ====//
//
// Purpose: Its manager for our renderers
// 
// - 11/12/2026, removed all portal 2 shit-code
// - 11/14/2026, fixed function naming
//
//============================================================================//

#ifndef IMPRENDERER_H
#define IMPRENDERER_H

// CThreadFastMutex can be a typedef on some platforms, don't forward declare it.
#include "tier0/threadtools.h"

// NOTE: Wherever this file is included, ImpDefines.h should be included before this file is included.

// Unfortunately the old Blobulator code is completely baked in several classes :(
// We do not have the time to clean all the code, and abstract everything.
// So to make some of the code compile for abstracted type we use SweepRenderer for RENDERER_CLASS,
// but the real instantiated class will be a different one.
// Once we are happier with the Blobulator code, get rid of the old classes.

#if ( RENDER_MODE == RENDER_SWEEP )
	#include "SweepRenderer.h"
	#define RENDERER_CLASS SweepRenderer
#elif ( RENDER_MODE == RENDER_MC )
	#include "MCRenderer.h"
	#define RENDERER_CLASS MCRenderer
#elif ( RENDER_MODE == RENDER_HASH )
	#include "HashRenderer.h"
	#define RENDERER_CLASS HashRenderer
#elif ( RENDER_MODE == RENDER_INF_HASH )
	#include "InfHashRenderer.h"
	#define RENDERER_CLASS InfHashRenderer
#elif ( RENDER_MODE == RENDER_VOLUMETRIC )
	#include "VolumetricSweepRenderer.h"
	#define RENDERER_CLASS VolumetricSweepRenderer
#else
	#error This RENDER_MODE is not supported
#endif

#define BLOB_RENDERER_CLASS RENDERER_CLASS

class ImpRendererFactory
{
public:
	// Returns the instance so we can keep old behavior.
	static ImpRendererFactory * CreateInstance();
	static void ReleaseInstance();

	FORCEINLINE static ImpRendererFactory * GetInstance()
	{
		return s_pInstance;
	}

	void ClearRenderers();

	// Lightweight renderer. No drawing, but can calculate constants and dispatch to vertex buffer.
	BLOB_RENDERER_CLASS* AcquireTilerRenderer();
	void ReleaseTilerRenderer(BLOB_RENDERER_CLASS* pRenderer);

	// Heavyweight renderer. Calculate and draw the blob.
	BLOB_RENDERER_CLASS* AcquireTileRenderer();
	void ReleaseTileRenderer(BLOB_RENDERER_CLASS* pRenderer);
	int GetNumberOfAcquiredTileRenderers() const;

private:
	ImpRendererFactory();
	~ImpRendererFactory();

	ImpRendererFactory(const ImpRendererFactory & other);
	ImpRendererFactory & operator=(const ImpRendererFactory & other);

	SmartArray<BLOB_RENDERER_CLASS*>m_TileRenderers;
	SmartArray<BLOB_RENDERER_CLASS*> m_TilerRenderers;
	CThreadFastMutex m_Mutex; // Contentions should be really rare. Use a fast mutex.
	int m_nNumberOfAcquiredTilerRenderers;
	int m_nNumberOfAcquiredTileRenderers;
	static ImpRendererFactory * s_pInstance;
};

#endif // IMPRENDERER_H