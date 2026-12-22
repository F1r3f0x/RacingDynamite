#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void rd_menu_load_fields(uint8_t image[1431]);
void rd_menu_prepare_names(char first_name[15], char second_driver[15]);
// Both selections and mapped car IDs must be valid indices in [0,10].
void rd_menu_apply(uint8_t image[1431], const int32_t choices[25], const int32_t cars[11], int32_t lobby);
void rd_menu_defaults(uint8_t image[1431]);
uint8_t rd_menu_restore(uint8_t image[1431], uint8_t event);
uint8_t rd_menu_reset_ghosts(uint8_t tracks[7], uint8_t event);
const char *rd_ghost_filename(unsigned track);

#ifdef __cplusplus
}
#endif
