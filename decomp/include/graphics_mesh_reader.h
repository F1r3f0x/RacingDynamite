#ifndef IGNITION_GRAPHICS_MESH_READER_H
#define IGNITION_GRAPHICS_MESH_READER_H
#include <stdint.h>
#include "graphics_image_resource_views.h"

/* VA0051FCD4: single shared cursor, no inferred input-buffer extent. */
extern uint8_t * volatile g_gfxMeshReadCursor;
uint8_t __cdecl Gfx_MeshReadU8(void);
uint16_t __cdecl Gfx_MeshReadU16(void);
uint32_t __cdecl Gfx_MeshReadU32(void);
float __cdecl Gfx_MeshReadF32(void);
void __cdecl Gfx_MeshReadChunk(void);
struct GfxSecondaryDescriptorTriple;
GfxImageResourceListsView __cdecl Gfx_MeshRead3ds(uint8_t *input, const char *prefix,
    const double *, const struct GfxSecondaryDescriptorTriple *);
#endif
