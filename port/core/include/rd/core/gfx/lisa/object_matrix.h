#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif
void rd_camera_viewport(int32_t width, int32_t height, int32_t out[5]);
void rd_camera_orientation(double rotation[3], const double position[3],
                           const int32_t target_position[3], int32_t target_roll);
extern const int32_t rd_scan_rows[46];
const int32_t *rd_scan_offset(int32_t pitch, int32_t yaw);
int rd_camera_visible(const int32_t matrix[9], uint32_t x, uint32_t y, uint32_t z,
                      int32_t radius, int32_t bias, int32_t center_x, int32_t center_y,
                      uint32_t scale_x, uint32_t scale_y, int32_t left, int32_t right,
                      int32_t top, int32_t bottom);
void rd_visibility_matrix(const double rotation[3], int32_t matrix[9]);
void rd_camera_matrix(const double rotation[3], double zoom, int32_t scale_x, int32_t scale_y,
                      int panorama, float cm[9]);
void rd_object_matrix(uint16_t angles[3], const float *sine, const float camera[9],
                      int panorama, int32_t output[9]);
#ifdef __cplusplus
}
#endif
