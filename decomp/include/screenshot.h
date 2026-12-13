#ifndef IGNITION_SCREENSHOT_H
#define IGNITION_SCREENSHOT_H

#include <stdint.h>

/* Sequential screenshot index initialized to zero in the authentic PE data. */
extern volatile uint32_t g_screenshotSequence4949C8; /* VA 0x004949C8 */

/* No arguments, caller stack unchanged after ordinary RET; return value unused. */
void Screenshot_SaveTGA(void);

#endif
