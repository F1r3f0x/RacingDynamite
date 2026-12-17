/* Native 3DS scalar input; original source filename unknown. */
#include "graphics_mesh_reader.h"

extern uint8_t * volatile g_gfxMeshReadCursor; /* VA0051FCD4 */
typedef char GfxMeshPointer32[(sizeof(void *) == 4) ? 1 : -1];
typedef char GfxMeshByte8[(sizeof(uint8_t) == 1) ? 1 : -1];
typedef char GfxMeshWord16[(sizeof(uint16_t) == 2) ? 1 : -1];
typedef char GfxMeshDword32[(sizeof(uint32_t) == 4) ? 1 : -1];
typedef char GfxMeshFloat32[(sizeof(float) == 4) ? 1 : -1];

/* @original Gfx_MeshReadU8 (IGN_WIN.EXE @ 0x00463210, original source unknown)
 * @fidelity EXACT
 */
uint8_t __cdecl Gfx_MeshReadU8(void)
{
    uint8_t value = *(const volatile uint8_t *)g_gfxMeshReadCursor;
    g_gfxMeshReadCursor += 1;
    return value;
}

/* @original Gfx_MeshReadU16 (IGN_WIN.EXE @ 0x00463220, original source unknown)
 * @fidelity EXACT
 */
uint16_t __cdecl Gfx_MeshReadU16(void)
{
    uint16_t value = *(const volatile uint16_t *)g_gfxMeshReadCursor;
    g_gfxMeshReadCursor += 2;
    return value;
}

/* @original Gfx_MeshReadU32 (IGN_WIN.EXE @ 0x00463230, original source unknown)
 * @fidelity EXACT
 */
uint32_t __cdecl Gfx_MeshReadU32(void)
{
    uint32_t value = *(const volatile uint32_t *)g_gfxMeshReadCursor;
    g_gfxMeshReadCursor += 4;
    return value;
}

/* @original Gfx_MeshReadF32 (IGN_WIN.EXE @ 0x00463240, original source unknown)
 * @fidelity EXACT
 */
float __cdecl Gfx_MeshReadF32(void)
{
    float value = *(const volatile float *)g_gfxMeshReadCursor;
    g_gfxMeshReadCursor += 4;
    return value;
}

#include "graphics_image_resource_views.h"
#include "graphics_chunk_parser_views.h"

typedef struct GfxMeshObjectLink {
    char *name;
    int32_t id;
    float basis[9];
    struct GfxMeshObjectLink *next;
} GfxMeshObjectLink;

typedef struct GfxMeshMaterialLink {
    char *name;
    int32_t id;
    uint32_t unused8;
    float angle;
    struct GfxMeshMaterialLink *next;
} GfxMeshMaterialLink;

typedef char GfxMeshObjectLayout[(sizeof(GfxMeshObjectLink) == 48 &&
    offsetof(GfxMeshObjectLink, basis) == 8 && offsetof(GfxMeshObjectLink, next) == 44) ? 1 : -1];
typedef char GfxMeshMaterialLayout[(sizeof(GfxMeshMaterialLink) == 20 &&
    offsetof(GfxMeshMaterialLink, angle) == 12 && offsetof(GfxMeshMaterialLink, next) == 16) ? 1 : -1];

extern volatile int32_t g_gfxMeshIndex;
extern volatile int32_t g_gfxMeshValue;
extern volatile int32_t g_gfxMeshFaceMaterial;
extern volatile int32_t g_gfxMeshFaceIndex;
extern volatile int32_t g_gfxMeshCurrentId;
extern volatile int32_t g_gfxMeshSecondaryId;
extern volatile float g_gfxMeshMaterialAngle;
extern volatile float g_gfxMeshPivotX;
extern volatile float g_gfxMeshPivotY;
extern volatile float g_gfxMeshPivotZ;
extern volatile float g_gfxMeshBasis0;
extern volatile float g_gfxMeshBasis1;
extern volatile float g_gfxMeshBasis2;
extern volatile float g_gfxMeshBasis3;
extern volatile float g_gfxMeshBasis4;
extern volatile float g_gfxMeshBasis5;
extern volatile float g_gfxMeshBasis6;
extern volatile float g_gfxMeshBasis7;
extern volatile float g_gfxMeshBasis8;
extern volatile GfxSecondaryDescriptor g_gfxMeshSecondary;
extern volatile GfxImageResourceListsView g_gfxMeshLists;
extern volatile GfxImageResourceCountsView g_gfxMeshCounts;
extern volatile char g_gfxMeshName[];
extern const uint32_t *volatile g_gfxMeshUv;
extern const char *volatile g_gfxMeshPrefix;
extern volatile GfxPrimitiveDescriptorView g_gfxMeshPrimitive;
extern volatile GfxPrimitiveKind1Parameters *volatile g_gfxMeshParameters;
extern GfxMeshObjectLink *volatile g_gfxMeshObjectHead;
extern GfxMeshObjectLink *volatile *volatile g_gfxMeshObjectAppend;
extern GfxMeshObjectLink *volatile g_gfxMeshObjectCurrent;
extern GfxMeshMaterialLink *volatile g_gfxMeshMaterialHead;
extern GfxMeshMaterialLink *volatile *volatile g_gfxMeshMaterialAppend;
extern GfxMeshMaterialLink *volatile g_gfxMeshMaterialCurrent;

const volatile double g_gfxMeshAngleScale = 0.017453292500000002;
#include <stdlib.h>
#include <string.h>

void Gfx_CopyPrimitiveDescriptor(GfxPrimitiveDescriptorView *descriptor, int32_t id);
void Gfx_FreePrimitiveOwnedFields(GfxPrimitiveDescriptorView *descriptor);
void Gfx_CopySecondaryResourceDescriptor(GfxSecondaryDescriptor *descriptor, int32_t id);
int32_t Gfx_SecondaryResourceOpNative(const GfxSecondaryDescriptor *descriptor, int32_t id);
int32_t Gfx_PrimitiveResourceOpNative(const GfxPrimitiveDescriptorView *descriptor, int32_t id);
void Gfx_AppendResourceId(uint32_t **records, int32_t *count, uint32_t id);
int32_t Gfx_LoadTgaImageResource(const char *filename, const char *prefix, void *lists, void *counts);

#define MESH_PARSE_CHILDREN() while ((uintptr_t)g_gfxMeshReadCursor < end) Gfx_MeshReadChunk()
#define MESH_READ_NAME() do { \
    int8_t signed_byte; \
    int32_t name_index; \
    g_gfxMeshIndex = 0; \
    do { \
        signed_byte = (int8_t)Gfx_MeshReadU8(); \
        name_index = g_gfxMeshIndex; \
        ++g_gfxMeshIndex; \
        g_gfxMeshName[name_index] = (char)signed_byte; \
        g_gfxMeshValue = signed_byte; \
    } while (signed_byte != 0); \
} while (0)
#define MESH_COPY_NAME(tail, node_type) do { \
    int32_t from, to; \
    char value; \
    node_type *volatile *slot; \
    node_type *record; \
    g_gfxMeshIndex = 0; \
    if (g_gfxMeshName[0]) { \
        do { ++g_gfxMeshIndex; } while (g_gfxMeshName[g_gfxMeshIndex]); \
    } \
    (*(tail))->name = calloc((uint32_t)g_gfxMeshIndex + 1, 1); \
    if (g_gfxMeshIndex >= 0) { \
        do { \
            from = g_gfxMeshIndex; \
            slot = (tail); \
            value = g_gfxMeshName[from]; \
            record = *slot; \
            to = g_gfxMeshIndex; \
            ((volatile char *)record->name)[to] = value; \
        } while (--g_gfxMeshIndex >= 0); \
    } \
} while (0)

/* VC4.2: load the raw float word before resolving the live list tail.
 * A floating-point conversion here would quiet a signaling NaN. */
#define MESH_PUBLISH_WORD(field, input) do { \
    volatile uint32_t bits = *(const volatile uint32_t *)&(input); \
    *(volatile uint32_t *)&(field) = bits; \
} while (0)

/* @original Gfx_MeshReadChunk (IGN_WIN.EXE @ 0x00462540, original source unknown) */
void __cdecl Gfx_MeshReadChunk(void)
{
    uintptr_t start = (uintptr_t)g_gfxMeshReadCursor;
    uint16_t tag = Gfx_MeshReadU16();
    uintptr_t end = start + Gfx_MeshReadU32();
    /* Scratch snapshots keep live graph reads on their original side of
     * aliasing stores, failed accesses and child calls. */
    volatile GfxPrimitiveKind1Parameters *volatile parameters, *volatile destination;
    volatile GfxMeshObjectLink *volatile object;
    volatile GfxMeshMaterialLink *volatile material;
    volatile uint32_t *volatile face, *volatile uv;
    const volatile uint32_t *volatile source;
    volatile uint8_t *volatile path;
    volatile int32_t index, output, value, limit;
    volatile uint32_t coordinate;
    volatile double *origin;
    const volatile float *volatile row;
    double dot;
    switch (tag) {
    case 0x3d3d: case 0x4700: case 0x4d4d: case 0xa200: case 0xb000:
        MESH_PARSE_CHILDREN();
        break;
    case 0x4000:
        MESH_READ_NAME();
        MESH_PARSE_CHILDREN();
        break;
    case 0x4100:
        parameters = g_gfxMeshPrimitive.parameters;
        g_gfxMeshPrimitive.scalar_bits = 0;
        g_gfxMeshPrimitive.flags = 0;
        g_gfxMeshParameters = parameters;
        parameters->count12 = 0;
        g_gfxMeshParameters->count0 = 0;
        g_gfxMeshBasis0 = 1.0f;
        g_gfxMeshBasis1 = 0;
        g_gfxMeshBasis2 = 0;
        g_gfxMeshBasis3 = 0;
        g_gfxMeshBasis4 = 1.0f;
        g_gfxMeshBasis5 = 0;
        g_gfxMeshBasis6 = 0;
        g_gfxMeshBasis7 = 0;
        g_gfxMeshBasis8 = 1.0f;
        g_gfxMeshUv = 0;
        MESH_PARSE_CHILDREN();
        parameters = g_gfxMeshParameters;
        if (parameters->count12 && parameters->count0) {
            value = Gfx_PrimitiveResourceOpNative((const GfxPrimitiveDescriptorView *)&g_gfxMeshPrimitive, 0);
            g_gfxMeshCurrentId = value;
            if (value) {
                Gfx_AppendResourceId((uint32_t **)&g_gfxMeshLists.opaque8[1], (int32_t *)&g_gfxMeshCounts.opaque8[1], value);
                *g_gfxMeshObjectAppend = calloc(sizeof(GfxMeshObjectLink), 1);
                MESH_COPY_NAME(g_gfxMeshObjectAppend, GfxMeshObjectLink);
                (*g_gfxMeshObjectAppend)->id = g_gfxMeshCurrentId;
                MESH_PUBLISH_WORD((*g_gfxMeshObjectAppend)->basis[0], g_gfxMeshBasis0);
                MESH_PUBLISH_WORD((*g_gfxMeshObjectAppend)->basis[1], g_gfxMeshBasis1);
                MESH_PUBLISH_WORD((*g_gfxMeshObjectAppend)->basis[2], g_gfxMeshBasis2);
                MESH_PUBLISH_WORD((*g_gfxMeshObjectAppend)->basis[3], g_gfxMeshBasis3);
                MESH_PUBLISH_WORD((*g_gfxMeshObjectAppend)->basis[4], g_gfxMeshBasis4);
                MESH_PUBLISH_WORD((*g_gfxMeshObjectAppend)->basis[5], g_gfxMeshBasis5);
                MESH_PUBLISH_WORD((*g_gfxMeshObjectAppend)->basis[6], g_gfxMeshBasis6);
                MESH_PUBLISH_WORD((*g_gfxMeshObjectAppend)->basis[7], g_gfxMeshBasis7);
                MESH_PUBLISH_WORD((*g_gfxMeshObjectAppend)->basis[8], g_gfxMeshBasis8);
                (*g_gfxMeshObjectAppend)->next = 0;
                g_gfxMeshObjectAppend = &(*g_gfxMeshObjectAppend)->next;
            }
        }
        break;
    case 0x4110:
        g_gfxMeshParameters->count0 = Gfx_MeshReadU16();
        parameters = g_gfxMeshParameters;
        g_gfxMeshIndex = 0;
        if ((int32_t)parameters->count0 > 0) {
            do {
                parameters = g_gfxMeshParameters;
                index = g_gfxMeshIndex;
                ((volatile uint32_t *)parameters->storage28)[index] = 0;
                for (coordinate = 0; coordinate < 3; ++coordinate) {
                    float xyz = Gfx_MeshReadF32();
                    parameters = g_gfxMeshParameters;
                    index = g_gfxMeshIndex;
                    ((volatile float *)parameters->storage4)[3u*index+coordinate] = xyz;
                }
                parameters = g_gfxMeshParameters;
                ++g_gfxMeshIndex;
                index = g_gfxMeshIndex;
            } while ((int32_t)parameters->count0 > index);
        }
        g_gfxMeshFaceMaterial = 0;
        break;
    case 0x4120:
        g_gfxMeshParameters->count12 = Gfx_MeshReadU16();
        parameters = g_gfxMeshParameters;
        g_gfxMeshIndex = 0;
        if ((int32_t)parameters->count12 > 0) {
            do {
                parameters = g_gfxMeshParameters;
                index = g_gfxMeshIndex;
                face = parameters->storage16;
                face[4u*index] = 3;
                for (coordinate = 1; coordinate <= 3; ++coordinate) {
                    value = Gfx_MeshReadU16();
                    face = g_gfxMeshParameters->storage16;
                    index = g_gfxMeshIndex;
                    face[4u*index+coordinate] = value;
                }
                value = Gfx_MeshReadU16();
                parameters = g_gfxMeshParameters;
                g_gfxMeshFaceIndex = value;
                if (!g_gfxMeshUv) {
                    uv = parameters->storage20;
                    index = g_gfxMeshIndex;
                    uv[6u*index] = 0x3f7fffef;
                    for (coordinate = 1; coordinate < 6; ++coordinate) {
                        parameters = g_gfxMeshParameters;
                        index = g_gfxMeshIndex;
                        uv = parameters->storage20;
                        uv[6u*index+coordinate] = (coordinate == 1 || coordinate == 3) ? 0x3f7fffef : 0;
                    }
                } else {
                    /* Each component observes its own face index and UV base.
                     * The storages may alias, including the next component. */
                    face = parameters->storage16;
                    index = g_gfxMeshIndex;
                    uv = parameters->storage20;
                    output = g_gfxMeshIndex;
                    coordinate = face[4u*index+1];
                    source = g_gfxMeshUv;
                    uv[6u*output] = source[2*coordinate];
                    parameters = g_gfxMeshParameters;
                    index = g_gfxMeshIndex;
                    source = g_gfxMeshUv;
                    face = parameters->storage16;
                    coordinate = face[4u*index+1];
                    destination = g_gfxMeshParameters;
                    output = g_gfxMeshIndex;
                    uv = destination->storage20;
                    uv[6u*output+1] = source[2*coordinate+1];

                    parameters = g_gfxMeshParameters;
                    destination = g_gfxMeshParameters;
                    index = g_gfxMeshIndex;
                    face = parameters->storage16;
                    output = g_gfxMeshIndex;
                    uv = destination->storage20;
                    coordinate = face[4u*index+2];
                    source = g_gfxMeshUv;
                    uv[6u*output+2] = source[2*coordinate];
                    parameters = g_gfxMeshParameters;
                    index = g_gfxMeshIndex;
                    face = parameters->storage16;
                    source = g_gfxMeshUv;
                    coordinate = face[4u*index+2];
                    destination = g_gfxMeshParameters;
                    output = g_gfxMeshIndex;
                    uv = destination->storage20;
                    uv[6u*output+3] = source[2*coordinate+1];

                    index = g_gfxMeshIndex;
                    parameters = g_gfxMeshParameters;
                    source = g_gfxMeshUv;
                    face = parameters->storage16;
                    coordinate = face[4u*index+3];
                    uv = parameters->storage20;
                    output = g_gfxMeshIndex;
                    uv[6u*output+4] = source[2*coordinate];
                    parameters = g_gfxMeshParameters;
                    index = g_gfxMeshIndex;
                    face = parameters->storage16;
                    coordinate = face[4u*index+3];
                    source = g_gfxMeshUv;
                    destination = g_gfxMeshParameters;
                    output = g_gfxMeshIndex;
                    value = source[2*coordinate+1];
                    uv = destination->storage20;
                    uv[6u*output+5] = value;
                }
                parameters = g_gfxMeshParameters;
                ++g_gfxMeshIndex;
                index = g_gfxMeshIndex;
            } while ((int32_t)parameters->count12 > index);
        }
        MESH_PARSE_CHILDREN();
        break;
    case 0x4130:
        material = g_gfxMeshMaterialHead;
        g_gfxMeshMaterialCurrent = (GfxMeshMaterialLink *)material;
        while (material) {
            material = g_gfxMeshMaterialCurrent;
            path = g_gfxMeshReadCursor;
            value = strcmp(material->name, (const char *)path);
            material = g_gfxMeshMaterialCurrent;
            if (!value) {
                g_gfxMeshFaceMaterial = material->id;
                g_gfxMeshMaterialAngle = material->angle;
                break;
            }
            material = material->next;
            g_gfxMeshMaterialCurrent = (GfxMeshMaterialLink *)material;
        }
        while (*g_gfxMeshReadCursor) ++g_gfxMeshReadCursor;
        ++g_gfxMeshReadCursor;
        limit = Gfx_MeshReadU16();
        g_gfxMeshValue = limit;
        g_gfxMeshIndex = 0;
        if (limit > 0) {
            do {
                index = Gfx_MeshReadU16();
                value = g_gfxMeshFaceMaterial;
                parameters = g_gfxMeshParameters;
                g_gfxMeshFaceIndex = index;
                face = parameters->storage28;
                face[g_gfxMeshFaceIndex] = value;
                limit = g_gfxMeshValue;
                ++g_gfxMeshIndex;
            } while (g_gfxMeshIndex < limit);
        }
        break;
    case 0x4140:
        Gfx_MeshReadU16();
        g_gfxMeshUv = (const uint32_t *)g_gfxMeshReadCursor;
        break;
    case 0x4160:
        g_gfxMeshBasis0 = Gfx_MeshReadF32();
        g_gfxMeshBasis1 = Gfx_MeshReadF32();
        g_gfxMeshBasis2 = Gfx_MeshReadF32();
        g_gfxMeshBasis3 = Gfx_MeshReadF32();
        g_gfxMeshBasis4 = Gfx_MeshReadF32();
        g_gfxMeshBasis5 = Gfx_MeshReadF32();
        g_gfxMeshBasis6 = Gfx_MeshReadF32();
        g_gfxMeshBasis7 = Gfx_MeshReadF32();
        g_gfxMeshBasis8 = Gfx_MeshReadF32();
        break;
    case 0xa000:
        MESH_READ_NAME();
        break;
    case 0xa100:
        g_gfxMeshIndex = Gfx_MeshReadU16();
        break;
    case 0xa300:
        path = g_gfxMeshReadCursor;
        g_gfxMeshIndex = 0;
        if (*path) {
            do {
                path = g_gfxMeshReadCursor;
                ++g_gfxMeshIndex;
            } while (path[g_gfxMeshIndex]);
        }
        /* The original walks backwards past malformed names without a dot. */
        for (;;) {
            index = g_gfxMeshIndex;
            path = g_gfxMeshReadCursor;
            if (path[index] == '.' && index > 0)
                break;
            --g_gfxMeshIndex;
        }
        if (g_gfxMeshIndex) {
            index = g_gfxMeshIndex;
            path = g_gfxMeshReadCursor;
            path[index + 1] = 'T';
            path[g_gfxMeshIndex + 2] = 'G';
            path[g_gfxMeshIndex + 3] = 'A';
            g_gfxMeshCurrentId = Gfx_LoadTgaImageResource((const char *)g_gfxMeshReadCursor, g_gfxMeshPrefix,
                (void *)&g_gfxMeshLists, (void *)&g_gfxMeshCounts);
        }
        break;
    case 0xa35c:
        g_gfxMeshMaterialAngle = (float)(Gfx_MeshReadF32() * g_gfxMeshAngleScale);
        break;
    case 0xafff:
        g_gfxMeshMaterialAngle = 0;
        g_gfxMeshCurrentId = 0;
        MESH_PARSE_CHILDREN();
        if (g_gfxMeshCurrentId) {
            *g_gfxMeshMaterialAppend = calloc(sizeof(GfxMeshMaterialLink), 1);
            MESH_COPY_NAME(g_gfxMeshMaterialAppend, GfxMeshMaterialLink);
            (*g_gfxMeshMaterialAppend)->id = g_gfxMeshCurrentId;
            MESH_PUBLISH_WORD((*g_gfxMeshMaterialAppend)->angle, g_gfxMeshMaterialAngle);
            (*g_gfxMeshMaterialAppend)->next = 0;
            g_gfxMeshMaterialAppend = &(*g_gfxMeshMaterialAppend)->next;
        }
        break;
    case 0xb002:
        g_gfxMeshCurrentId = 0;
        MESH_PARSE_CHILDREN();
        break;
    case 0xb010:
        g_gfxMeshIndex = 0;
        do {
            value = Gfx_MeshReadU8();
            index = g_gfxMeshIndex;
            ++g_gfxMeshIndex;
            g_gfxMeshValue = value;
            g_gfxMeshName[index] = (char)value;
        } while (value);
        object = g_gfxMeshObjectHead;
        g_gfxMeshObjectCurrent = (GfxMeshObjectLink *)object;
        while (object) {
            object = g_gfxMeshObjectCurrent;
            value = strcmp(object->name, (const char *)g_gfxMeshName);
            object = g_gfxMeshObjectCurrent;
            if (!value) {
                g_gfxMeshCurrentId = object->id;
                break;
            }
            object = object->next;
            g_gfxMeshObjectCurrent = (GfxMeshObjectLink *)object;
        }
        break;
    case 0xb013:
        if (g_gfxMeshCurrentId) {
            g_gfxMeshPivotX = Gfx_MeshReadF32();
            g_gfxMeshPivotY = Gfx_MeshReadF32();
            g_gfxMeshPivotZ = Gfx_MeshReadF32();
            Gfx_CopySecondaryResourceDescriptor((GfxSecondaryDescriptor *)&g_gfxMeshSecondary, 0);
            value = g_gfxMeshCurrentId;
            object = g_gfxMeshObjectCurrent;
            g_gfxMeshSecondary.opaque36 = value;
            origin = (volatile double *)&g_gfxMeshSecondary.opaque_prefix;
            /* Only the first row accumulates Z, X, Y. Convert through the
             * CRT's 64-bit truncation and keep the signed low word. */
            row = object->basis;
            dot = row[2]*g_gfxMeshPivotZ;
            dot += row[0]*g_gfxMeshPivotX;
            dot += row[1]*g_gfxMeshPivotY;
            value = (int32_t)(__int64)-dot;
            row = g_gfxMeshObjectCurrent->basis + 3;
            origin[0] = (double)value;
            dot = row[0]*g_gfxMeshPivotX;
            dot += row[1]*g_gfxMeshPivotY;
            dot += row[2]*g_gfxMeshPivotZ;
            value = (int32_t)(__int64)-dot;
            row = g_gfxMeshObjectCurrent->basis + 6;
            origin[1] = (double)value;
            dot = row[0]*g_gfxMeshPivotX;
            dot += row[1]*g_gfxMeshPivotY;
            dot += row[2]*g_gfxMeshPivotZ;
            value = (int32_t)(__int64)-dot;
            g_gfxMeshSecondary.opaque24.words[0] = 0;
            g_gfxMeshSecondary.opaque24.words[1] = 0;
            g_gfxMeshSecondary.opaque24.words[2] = 0;
            origin[2] = (double)value;
            value = Gfx_SecondaryResourceOpNative((const GfxSecondaryDescriptor *)&g_gfxMeshSecondary, 0);
            g_gfxMeshSecondaryId = value;
            if (value)
                Gfx_AppendResourceId((uint32_t **)&g_gfxMeshLists.opaque8[0], (int32_t *)&g_gfxMeshCounts.opaque8[0], value);
        }
        break;
    }
    g_gfxMeshReadCursor = (uint8_t *)end;
}

#undef MESH_PUBLISH_WORD
#undef MESH_COPY_NAME
#undef MESH_READ_NAME
#undef MESH_PARSE_CHILDREN

/* @original Gfx_MeshRead3ds (IGN_WIN.EXE @ 0x00462440, original source unknown) */
GfxImageResourceListsView __cdecl Gfx_MeshRead3ds(uint8_t *input, const char *prefix,
    const double *position, const struct GfxSecondaryDescriptorTriple *offset)
{
    GfxMeshObjectLink *object;
    GfxMeshMaterialLink *material;

    (void)position;
    (void)offset;
    g_gfxMeshLists.opaque0 = 0;
    g_gfxMeshLists.named_ids = 0;
    g_gfxMeshLists.opaque8[0] = 0;
    g_gfxMeshLists.opaque8[1] = 0;
    g_gfxMeshLists.image_ids = 0;
    g_gfxMeshCounts.opaque0 = 0;
    g_gfxMeshCounts.named_count = 0;
    g_gfxMeshCounts.opaque8[0] = 0;
    g_gfxMeshCounts.opaque8[1] = 0;
    g_gfxMeshCounts.image_count = 0;
    g_gfxMeshReadCursor = input;
    g_gfxMeshPrefix = prefix;
    g_gfxMeshObjectHead = 0;
    g_gfxMeshMaterialHead = 0;
    g_gfxMeshObjectAppend = &g_gfxMeshObjectHead;
    g_gfxMeshMaterialAppend = &g_gfxMeshMaterialHead;

    Gfx_CopyPrimitiveDescriptor((GfxPrimitiveDescriptorView *)&g_gfxMeshPrimitive, 7);
    Gfx_MeshReadChunk();
    Gfx_FreePrimitiveOwnedFields((GfxPrimitiveDescriptorView *)&g_gfxMeshPrimitive);

    /* These links are temporary lookup tables. The game leaves the global
     * heads in place until the next load resets them. */
    object = g_gfxMeshObjectHead;
    while (object) {
        GfxMeshObjectLink *next;
        free(object->name);
        next = object->next;
        free(object);
        object = next;
    }
    material = g_gfxMeshMaterialHead;
    while (material) {
        GfxMeshMaterialLink *next;
        free(material->name);
        next = material->next;
        free(material);
        material = next;
    }
    return g_gfxMeshLists;
}
