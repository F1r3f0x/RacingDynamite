#ifndef IGNITION_RESOURCES_H
#define IGNITION_RESOURCES_H

#include <stdint.h>

extern uint8_t *g_pSysGfxPic; /* VA 0x0054F998 */
extern uint8_t *g_pSysG2Pic; /* VA 0x00553088 */
extern uint8_t *g_pSysCol; /* VA 0x00563BFC */
extern volatile int g_SystemFonts[8]; /* VA 0x00552FD0 */
/* Reconstruction backing; original start VA verified, complete extent unknown. */
extern char g_gameErrorMessage[256]; /* VA 0x006035F0 */

void Game_InitFonts(void); /* VA 0x00418130 */

#endif
