//==== Blobulator. Copyright 2005-2006, Rosware LLC, All rights reserved. ====//
//
// Purpose:
//
//============================================================================//

#include "blobulator/Implicit/ImpDefines.h"

#if (MT_ENABLED == 1)
#include "blobulator/Implicit/Syncro.h"

SPINLOCK_T taskListLock = 1;
#endif

#include "memdbgon.h"