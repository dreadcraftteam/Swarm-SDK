//==== Blobulator. Copyright 2005-2006, Rosware LLC, All rights reserved. ====//
//
// Purpose: Its manager for our renderers
// 
// - 11/12/2026, removed all portal 2 shit-code
// - 11/14/2026, fixed function naming
//
//============================================================================//

#include "blobulator/Point3D.h"
#include "blobulator/Implicit/ImpParticle.h"
#include "blobulator/Implicit/ImpDefines.h"
#include "blobulator/Implicit/ImpRenderer.h"
#include "blobulator/Implicit/ImpTiler.h"

#include "tier0/threadtools.h"
#include "memdbgon.h"

ImpRendererFactory* ImpRendererFactory::s_pInstance = ImpRendererFactory::CreateInstance();

ImpRendererFactory::ImpRendererFactory() : m_Mutex(), m_nNumberOfAcquiredTilerRenderers(0), m_nNumberOfAcquiredTileRenderers(0)
{
}

ImpRendererFactory::~ImpRendererFactory()
{
}

ImpRendererFactory* ImpRendererFactory::CreateInstance()
{
	Assert(s_pInstance == NULL);
	s_pInstance = new ImpRendererFactory();

	return s_pInstance;
}

void ImpRendererFactory::ReleaseInstance()
{
	Assert(s_pInstance != NULL);
	
	delete s_pInstance;
	s_pInstance = NULL;
}

int ImpRendererFactory::GetNumberOfAcquiredTileRenderers() const
{
	return m_nNumberOfAcquiredTileRenderers;
}

void ImpRendererFactory::ClearRenderers()
{
	AUTO_LOCK(m_Mutex);

	while (m_TilerRenderers.size > 0)
	{
		BLOB_RENDERER_CLASS* pRenderer = m_TilerRenderers.pop();
		delete pRenderer;
	}

	while (m_TileRenderers.size > 0)
	{
		BLOB_RENDERER_CLASS* pRenderer = m_TileRenderers.pop();
		delete pRenderer;
	}
}

BLOB_RENDERER_CLASS* ImpRendererFactory::AcquireTilerRenderer()
{
	AUTO_LOCK(m_Mutex);

	++m_nNumberOfAcquiredTilerRenderers;

	BLOB_RENDERER_CLASS* pRenderer;
	if (m_TilerRenderers.size > 0)
	{
		pRenderer = m_TilerRenderers.pop();
	}
	else
	{
		pRenderer = new RENDERER_CLASS();
	}

	return pRenderer;
}

void ImpRendererFactory::ReleaseTilerRenderer(BLOB_RENDERER_CLASS* pRenderer)
{
	AUTO_LOCK(m_Mutex);

	Assert(m_nNumberOfAcquiredTilerRenderers >= 1);
	--m_nNumberOfAcquiredTilerRenderers;

	m_TilerRenderers.pushAutoSize(pRenderer);
}

BLOB_RENDERER_CLASS* ImpRendererFactory::AcquireTileRenderer()
{
	AUTO_LOCK(m_Mutex);

	++m_nNumberOfAcquiredTileRenderers;

	BLOB_RENDERER_CLASS* pRenderer;

	if (m_TileRenderers.size > 0)
	{
		pRenderer = m_TileRenderers.pop();
	}
	else
	{
		pRenderer = new RENDERER_CLASS();
	}

	return pRenderer;
}

void ImpRendererFactory::ReleaseTileRenderer(BLOB_RENDERER_CLASS* pRenderer)
{
	AUTO_LOCK(m_Mutex);

	Assert(m_nNumberOfAcquiredTileRenderers >= 1);
	--m_nNumberOfAcquiredTileRenderers;

	m_TileRenderers.pushAutoSize(pRenderer);
}