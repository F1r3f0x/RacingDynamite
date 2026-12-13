#ifndef IGNITION_GRAPHICS_TEXT_MESH_H
#define IGNITION_GRAPHICS_TEXT_MESH_H
#include "graphics_image_resource_views.h"

/* Native byte scanner deliberately ignores NUL until it finds CR/LF. */
const char *__cdecl Gfx_TextMeshNextLine(const char *text);
struct GfxSecondaryDescriptorTriple;
GfxImageResourceListsView __cdecl Gfx_TextMeshLoad(const char *text,
    const double *, const struct GfxSecondaryDescriptorTriple *);
typedef struct GfxTextMeshFormatData {
    char faces[12];
    char vertices[9];
    unsigned char alignment[3];
} GfxTextMeshFormatData;
extern GfxTextMeshFormatData g_gfxTextMeshFormats;
#define g_gfxTextMeshFaceFormat (g_gfxTextMeshFormats.faces)
#define g_gfxTextMeshVertexFormat (g_gfxTextMeshFormats.vertices)
extern const volatile float g_gfxTextMeshCoordinateScale;
#endif
