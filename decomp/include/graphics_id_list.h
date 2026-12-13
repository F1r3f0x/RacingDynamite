#ifndef IGNITION_GRAPHICS_ID_LIST_H
#define IGNITION_GRAPHICS_ID_LIST_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Cdecl: caller-owned pointer/count cells; signed count and raw ID bits. */
void Gfx_AppendResourceId(uint32_t **records, int32_t *count, uint32_t id);
#ifdef __cplusplus
}
#endif
#endif
