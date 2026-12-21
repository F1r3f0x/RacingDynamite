#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void rd_menu_defaults(uint8_t image[1431]);
uint8_t rd_menu_restore(uint8_t image[1431], uint8_t event);
uint8_t rd_menu_reset_ghosts(uint8_t tracks[7], uint8_t event);
const char *rd_ghost_filename(unsigned track);

#ifdef __cplusplus
}
#endif
