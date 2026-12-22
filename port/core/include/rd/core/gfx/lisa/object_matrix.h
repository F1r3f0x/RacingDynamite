#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif
void rd_visibility_matrix(const double rotation[3], int32_t matrix[9]);
void rd_camera_matrix(const double rotation[3], double zoom, int32_t scale_x, int32_t scale_y,
                      int panorama, float cm[9]);
void rd_object_matrix(uint16_t angles[3], const float *sine, const float camera[9], int32_t output[9]);
#ifdef __cplusplus
}
#endif
