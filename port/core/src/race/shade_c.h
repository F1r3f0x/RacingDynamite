#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif
// Half-open source rectangle and top-left destination in indexed pixel buffers.
void Race_ShadeBlit(const uint8_t *source, int32_t left, int32_t top, int32_t right, int32_t bottom,
                    uint8_t *destination, int32_t x, int32_t y, const uint8_t *table,
                    int32_t source_stride, int32_t destination_stride);
#ifdef __cplusplus
}
#endif
