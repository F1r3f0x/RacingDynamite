#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif
// Both writable surfaces hold 320x200 indices. Return the progress label width.
int32_t rd_loading_layer(uint8_t *frame, uint8_t *layer, const uint8_t *shade, const uint8_t *tiles,
                         int32_t language, int32_t track, void *context,
                         int32_t (*measure)(void *, const char *, int32_t),
                         int32_t (*draw)(void *, const char *, int32_t, int32_t, int32_t));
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
