//============================================================
//
//  Copyright (c) 1996-2009, Nicola Salmoria and the MAME Team.
//  Visit http://mamedev.org for licensing and usage restrictions.
//
//  MAME Wii by Toad King
//
//============================================================
#include "osdepend.h"

/* NOTA
 * Questo pezzo di codice serve a evitare errori di compilazione
 * quando si abilita SYMBOLS nel makefile principale di MAME
 * per poter fare debug.
 * Ma non basta: bisogna fare una patch su un include di libogc:
 * libogc/include/tuxedo/types.h
 * sostituendo il codice:
 * #define MK_INLINE     __attribute__((always_inline)) static inline
 * con
 * #ifndef MK_INLINE
 * #define MK_INLINE     __attribute__((always_inline)) static inline
 * endif
*/
#ifdef MK_INLINE
#undef MK_INLINE
#endif
#define MK_INLINE static inline
/* fine */

#include <ogc/lwp_watchdog.h>
#include <unistd.h>

//============================================================
//  osd_ticks
//============================================================
osd_ticks_t osd_ticks(void)
{
#ifdef WIITIME_DEBUG
	wii_debug("%s: Start\n",__FUNCTION__);
#endif	
	return gettime();
}

//============================================================
//  osd_ticks_per_second
//============================================================
osd_ticks_t osd_ticks_per_second(void)
{
#ifdef WIITIME_DEBUG
	wii_debug("%s: Start\n",__FUNCTION__);
#endif
	return secs_to_ticks(1);
}

//============================================================
//  osd_sleep
//============================================================
void osd_sleep(osd_ticks_t duration)
{
	UINT32 msec;
#ifdef WIITIME_DEBUG
	wii_debug("%s: Start\n",__FUNCTION__);
#endif

	// convert to milliseconds, rounding down
	msec = ticks_to_millisecs(duration);

	// only sleep if at least 2 full milliseconds
	if (msec >= 2) 
	{
		// take a couple of msecs off the top for good measure
		msec -= 2;
		usleep(msec*1000);
	}
}
