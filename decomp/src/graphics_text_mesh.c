/* Native text-mesh resource loading; original source filename unknown. */
#include "graphics_text_mesh.h"
#include "graphics_chunk_parser_views.h"
#include <stdio.h>
#include <stddef.h>

/* Reuse the actual shared writable "%d" cell, already owned by player HUD. */
extern char g_hudPositionFormat[3];
GfxTextMeshFormatData g_gfxTextMeshFormats = {"%d %d %d %d", "%f %f %f", {0,0,0}}; /* VA004BAD10 */
const volatile float g_gfxTextMeshCoordinateScale = 1000.0f; /* VA0047AF6C */

void Gfx_InitResourceLists(void *lists, void *counts);
void Gfx_CopyPrimitiveDescriptor(GfxPrimitiveDescriptorView *descriptor, int32_t id);
void Gfx_FreePrimitiveOwnedFields(GfxPrimitiveDescriptorView *descriptor);
int32_t Gfx_PrimitiveResourceOpNative(const GfxPrimitiveDescriptorView *descriptor, int32_t id);
void Gfx_AppendResourceId(uint32_t **records, int32_t *count, uint32_t id);

typedef struct GfxTextMeshFrame {
    int32_t vertex_count;
    float coordinates[3];
    int32_t indices[3];
    GfxImageResourceListsView lists;
    int32_t ignored_face_count;
    GfxImageResourceCountsView counts;
    GfxPrimitiveDescriptorView primitive;
} GfxTextMeshFrame;
typedef struct GfxTextMeshVertex { float x,y,z; } GfxTextMeshVertex;
typedef struct GfxTextMeshTriangle { int32_t count,indices[3]; } GfxTextMeshTriangle;

/* @original Gfx_TextMeshNextLine (IGN_WIN.EXE @ 0x004620D0, original source unknown) */
const char *__cdecl Gfx_TextMeshNextLine(const char *text)
{
    uint32_t offset = 0xffffffffu;
    unsigned char character;
    do {
        character = *(const unsigned char *)((uint32_t)text + offset + 1u);
        ++offset;
    } while (character != 10 && character != 13);
    if (character == 0) return NULL;
    do {
        character = *(const unsigned char *)((uint32_t)text + offset + 1u);
        ++offset;
        if (character == 0) return NULL;
    } while (character == 10 || character == 13);
    return (const char *)((uint32_t)text + offset);
}

/* @original Gfx_TextMeshLoad (IGN_WIN.EXE @ 0x00461EA0)
 * The scan results are intentionally unchecked. A partial line can reuse
 * coordinates or indices from the preceding line. No transform is applied
 * until the format dispatcher processes the returned resource lists. */
GfxImageResourceListsView __cdecl Gfx_TextMeshLoad(const char *text,
    const double *position, const struct GfxSecondaryDescriptorTriple *offset)
{
    GfxTextMeshFrame frame;
    volatile GfxPrimitiveKind1Parameters *parameters;
    const char *line;
    uint32_t vertex, face;
    int32_t id, template_id;

    (void)position;
    (void)offset;
    Gfx_InitResourceLists(&frame.lists, &frame.counts);
    line = Gfx_TextMeshNextLine(text);
    sscanf(line, g_hudPositionFormat, &frame.vertex_count);
    line = Gfx_TextMeshNextLine(line);
    if (frame.vertex_count < 100)
        template_id = 5;
    else if (frame.vertex_count < 10000)
        template_id = 6;
    else if (frame.vertex_count < 100000)
        template_id = 7;
    else
        return frame.lists;

    Gfx_CopyPrimitiveDescriptor(&frame.primitive, template_id);
    parameters = frame.primitive.parameters;
    for (vertex = 0; (int32_t)vertex < frame.vertex_count; ++vertex) {
        if (!line) {
            Gfx_FreePrimitiveOwnedFields(&frame.primitive);
            return frame.lists;
        }
        sscanf(line, g_gfxTextMeshFormats.vertices,
               &frame.coordinates[0], &frame.coordinates[1], &frame.coordinates[2]);
        line = Gfx_TextMeshNextLine(line);
        ((volatile GfxTextMeshVertex *)parameters->storage4)[vertex].x =
            frame.coordinates[0] * g_gfxTextMeshCoordinateScale;
        ((volatile GfxTextMeshVertex *)parameters->storage4)[vertex].y =
            frame.coordinates[1] * g_gfxTextMeshCoordinateScale;
        ((volatile GfxTextMeshVertex *)parameters->storage4)[vertex].z =
            frame.coordinates[2] * g_gfxTextMeshCoordinateScale;
    }
    parameters->count0 = (uint32_t)frame.vertex_count;

    for (face = 0; line; ++face) {
        sscanf(line, g_gfxTextMeshFormats.faces, &frame.ignored_face_count,
               &frame.indices[0], &frame.indices[1], &frame.indices[2]);
        line = Gfx_TextMeshNextLine(line);
        ((volatile GfxTextMeshTriangle *)parameters->storage16)[face].count = 3;
        ((volatile GfxTextMeshTriangle *)parameters->storage16)[face].indices[0] = frame.indices[0];
        ((volatile GfxTextMeshTriangle *)parameters->storage16)[face].indices[1] = frame.indices[1];
        ((volatile GfxTextMeshTriangle *)parameters->storage16)[face].indices[2] = frame.indices[2];
    }

    /* Retail publishes one more face than it wrote, even for zero lines. */
    parameters->count12 = face + 1;
    id = Gfx_PrimitiveResourceOpNative(&frame.primitive, 0);
    if (id)
        Gfx_AppendResourceId((uint32_t **)&frame.lists.opaque8[1], &frame.counts.opaque8[1], id);
    Gfx_AppendResourceId((uint32_t **)&frame.lists.opaque8[1], &frame.counts.opaque8[1], 0);
    Gfx_FreePrimitiveOwnedFields(&frame.primitive);
    return frame.lists;
}

typedef char GfxTextMeshFrame132[(sizeof(GfxTextMeshFrame)==132 && offsetof(GfxTextMeshFrame,vertex_count)==0 && offsetof(GfxTextMeshFrame,coordinates)==4 && offsetof(GfxTextMeshFrame,indices)==16 && offsetof(GfxTextMeshFrame,lists)==28 && offsetof(GfxTextMeshFrame,ignored_face_count)==48 && offsetof(GfxTextMeshFrame,counts)==52 && offsetof(GfxTextMeshFrame,primitive)==72)?1:-1];
typedef char GfxTextMeshLayouts[(sizeof(GfxTextMeshVertex)==12 && sizeof(GfxTextMeshTriangle)==16 && sizeof(GfxImageResourceListsView)==20 && sizeof(GfxImageResourceCountsView)==20 && sizeof(GfxPrimitiveDescriptorView)==60 && offsetof(GfxPrimitiveDescriptorView,parameters)==56 && sizeof(GfxPrimitiveKind1Parameters)==36 && offsetof(GfxPrimitiveKind1Parameters,storage4)==4 && offsetof(GfxPrimitiveKind1Parameters,count12)==12 && offsetof(GfxPrimitiveKind1Parameters,storage16)==16 && sizeof(void*)==4 && sizeof(float)==4 && sizeof(int32_t)==4)?1:-1];

typedef char GfxTextMeshFormats24[(sizeof(GfxTextMeshFormatData)==24 && offsetof(GfxTextMeshFormatData,faces)==0 && offsetof(GfxTextMeshFormatData,vertices)==12 && offsetof(GfxTextMeshFormatData,alignment)==21 && sizeof(g_gfxTextMeshCoordinateScale)==4)?1:-1];
