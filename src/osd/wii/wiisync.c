//============================================================
//
//  Copyright (c) 1996-2009, Nicola Salmoria and the MAME Team.
//  Visit http://mamedev.org for licensing and usage restrictions.
//
//  MAME Wii by Toad King
//
//============================================================
#include "osdcore.h"
#include "wiimame.h"
#include <ogcsys.h>

struct _osd_lock {
	mutex_t lock;
};

//============================================================
//  osd_lock_alloc
//============================================================
osd_lock *osd_lock_alloc(void)
{
	osd_lock *lock;
#ifdef WIISYNC_DEBUG
	wii_debug("%s: Start\n",__FUNCTION__);
#endif	
	if( (lock = (osd_lock *)calloc(1,sizeof(*lock))) != NULL) {
		if(LWP_MutexInit(&(lock->lock), 1) < 0) {
			wii_debug("%s: Failed\n",__FUNCTION__);
			free(lock);
			return NULL;
		}
	}
	return lock;
}

//============================================================
//  osd_lock_acquire
//============================================================
void osd_lock_acquire(osd_lock *lock)
{
#ifdef WIISYNC_DEBUG
	wii_debug("%s: Start %p\n",__FUNCTION__,lock);
#endif
	if(lock != NULL) {
		if(LWP_MutexLock(lock->lock) < 0) {
			wii_debug("%s: Failed\n",__FUNCTION__);	
		}
	}
}

//============================================================
//  osd_lock_try
//============================================================
int osd_lock_try(osd_lock *lock)
{
#ifdef WIISYNC_DEBUG
	wii_debug("%s: Start %p\n",__FUNCTION__,lock);
#endif
	if(lock != NULL) {
		return (LWP_MutexTryLock(lock->lock) == 0) ? TRUE : FALSE;
	}
}

//============================================================
//  osd_lock_release
//============================================================
void osd_lock_release(osd_lock *lock)
{
#ifdef WIISYNC_DEBUG
	wii_debug("%s: Start %p\n",__FUNCTION__,lock);
#endif
	if(lock != NULL) {
		if(LWP_MutexUnlock(lock->lock) < 0) {
			wii_debug("%s: Failed\n",__FUNCTION__);	
		}
	}
}

//============================================================
//  osd_lock_free
//============================================================
void osd_lock_free(osd_lock *lock)
{
#ifdef WIISYNC_DEBUG
	wii_debug("%s: Start %p\n",__FUNCTION__,lock);
#endif	
	if(lock != NULL) {
		if(LWP_MutexDestroy(lock->lock) < 0) {
			wii_debug("%s: Failed\n",__FUNCTION__);	
		}
		free(lock);
	}
}
