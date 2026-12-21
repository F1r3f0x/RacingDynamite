#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif
void rd_script_size_a(int32_t *peak, uint32_t length);
void rd_script_size_b(int32_t *peak, uint32_t length);
// Each packed 16-byte record expands to seven or eight words respectively.
// Linux keeps atlas and blend table indices instead of Windows pointers.
void rd_script_triangles(const uint8_t *src, uint32_t count, uint32_t *out);
void rd_script_quads(const uint8_t *src, uint32_t count, uint32_t *out);
void rd_script_points(const uint8_t *coordinates, uint32_t remaining, uint32_t *out);
uint32_t rd_script_stride(uint8_t opcode);
uint32_t rd_script_next(int32_t first, int32_t length, int32_t sequences, int32_t *index,
                        int32_t *offset);
#ifdef __cplusplus
}
#endif
