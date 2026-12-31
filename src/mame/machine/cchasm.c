/***************************************************************************

    Cinematronics Cosmic Chasm hardware

***************************************************************************/

#include "driver.h"
#include "video/vector.h"
#include "includes/cchasm.h"

WRITE16_HANDLER( cchasm_led_w )
{
#ifdef MAME_DEBUG
	/*logerror("LED write %x to %x\n", data, offset);*/
#endif
}

