#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif
extern const char g_raceLocalizedTrackNames[6][7][15];
extern const char g_raceLocalizedLoadingLabels[6][30];
void Race_DrawLoadingProgress(int32_t progress, int32_t text_width, int32_t width,
                              const uint8_t *picture, const uint8_t *layer,
                              uint8_t *frame, const uint8_t *shade);
// Half-open source rectangle and top-left destination in indexed pixel buffers.
void Race_ShadeBlit(const uint8_t *source, int32_t left, int32_t top, int32_t right, int32_t bottom,
                    uint8_t *destination, int32_t x, int32_t y, const uint8_t *table,
                    int32_t source_stride, int32_t destination_stride);
#ifdef __cplusplus
}
#endif
