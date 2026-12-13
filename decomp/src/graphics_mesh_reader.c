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
#define MESH_COPY_NAME(slot) do { \
    g_gfxMeshIndex = 0; \
    while (g_gfxMeshName[g_gfxMeshIndex]) ++g_gfxMeshIndex; \
    (slot)->name = calloc(g_gfxMeshIndex + 1, 1); \
    for (; g_gfxMeshIndex >= 0; --g_gfxMeshIndex) \
        (slot)->name[g_gfxMeshIndex] = g_gfxMeshName[g_gfxMeshIndex]; \
} while (0)

/* @original Gfx_MeshReadChunk (IGN_WIN.EXE @ 0x00462540, original source unknown) */
void __cdecl Gfx_MeshReadChunk(void)
{
    uintptr_t start = (uintptr_t)g_gfxMeshReadCursor;
    uint16_t tag = Gfx_MeshReadU16();
    uintptr_t end = start + Gfx_MeshReadU32();
    uint32_t *face, *uv;
    int32_t j;
    volatile double *origin;
    const float *row;
    switch (tag) {
    case 0x3d3d: case 0x4700: case 0x4d4d: case 0xa200: case 0xb000:
        MESH_PARSE_CHILDREN();
        break;
    case 0x4000:
        MESH_READ_NAME();
        MESH_PARSE_CHILDREN();
        break;
    case 0x4100:
        g_gfxMeshPrimitive.scalar_bits = 0;
        g_gfxMeshPrimitive.flags = 0;
        g_gfxMeshParameters = g_gfxMeshPrimitive.parameters;
        g_gfxMeshParameters->count12 = 0;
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
        if (g_gfxMeshParameters->count12 && g_gfxMeshParameters->count0) {
            g_gfxMeshCurrentId = Gfx_PrimitiveResourceOpNative((const GfxPrimitiveDescriptorView *)&g_gfxMeshPrimitive, 0);
            if (g_gfxMeshCurrentId) {
                Gfx_AppendResourceId((uint32_t **)&g_gfxMeshLists.opaque8[1], (int32_t *)&g_gfxMeshCounts.opaque8[1], g_gfxMeshCurrentId);
                *g_gfxMeshObjectAppend = calloc(sizeof(GfxMeshObjectLink), 1);
                MESH_COPY_NAME(*g_gfxMeshObjectAppend);
                (*g_gfxMeshObjectAppend)->id = g_gfxMeshCurrentId;
                (*g_gfxMeshObjectAppend)->basis[0] = g_gfxMeshBasis0;
                (*g_gfxMeshObjectAppend)->basis[1] = g_gfxMeshBasis1;
                (*g_gfxMeshObjectAppend)->basis[2] = g_gfxMeshBasis2;
                (*g_gfxMeshObjectAppend)->basis[3] = g_gfxMeshBasis3;
                (*g_gfxMeshObjectAppend)->basis[4] = g_gfxMeshBasis4;
                (*g_gfxMeshObjectAppend)->basis[5] = g_gfxMeshBasis5;
                (*g_gfxMeshObjectAppend)->basis[6] = g_gfxMeshBasis6;
                (*g_gfxMeshObjectAppend)->basis[7] = g_gfxMeshBasis7;
                (*g_gfxMeshObjectAppend)->basis[8] = g_gfxMeshBasis8;
                (*g_gfxMeshObjectAppend)->next = 0;
                g_gfxMeshObjectAppend = &(*g_gfxMeshObjectAppend)->next;
            }
        }
        break;
    case 0x4110:
        g_gfxMeshParameters->count0 = Gfx_MeshReadU16();
        for (g_gfxMeshIndex = 0; g_gfxMeshIndex < (int32_t)g_gfxMeshParameters->count0; ++g_gfxMeshIndex) {
            ((uint32_t *)g_gfxMeshParameters->storage28)[g_gfxMeshIndex] = 0;
            ((float *)g_gfxMeshParameters->storage4)[g_gfxMeshIndex * 3 + 0] = Gfx_MeshReadF32();
            ((float *)g_gfxMeshParameters->storage4)[g_gfxMeshIndex * 3 + 1] = Gfx_MeshReadF32();
            ((float *)g_gfxMeshParameters->storage4)[g_gfxMeshIndex * 3 + 2] = Gfx_MeshReadF32();
        }
        g_gfxMeshFaceMaterial = 0;
        break;
    case 0x4120:
        g_gfxMeshParameters->count12 = Gfx_MeshReadU16();
        for (g_gfxMeshIndex = 0; g_gfxMeshIndex < (int32_t)g_gfxMeshParameters->count12; ++g_gfxMeshIndex) {
            face = (uint32_t *)g_gfxMeshParameters->storage16 + g_gfxMeshIndex * 4;
            face[0] = 3;
            for (j = 1; j <= 3; ++j) face[j] = Gfx_MeshReadU16();
            g_gfxMeshFaceIndex = Gfx_MeshReadU16();
            uv = (uint32_t *)g_gfxMeshParameters->storage20 + g_gfxMeshIndex * 6;
            if (g_gfxMeshUv == 0) {
                uv[0] = uv[1] = uv[3] = 0x3f7fffef;
                uv[2] = uv[4] = uv[5] = 0;
            } else {
                for (j = 0; j < 3; ++j) {
                    uv[j*2] = g_gfxMeshUv[face[j+1]*2];
                    uv[j*2+1] = g_gfxMeshUv[face[j+1]*2+1];
                }
            }
        }
        MESH_PARSE_CHILDREN();
        break;
    case 0x4130:
        for (g_gfxMeshMaterialCurrent = g_gfxMeshMaterialHead; g_gfxMeshMaterialCurrent;
             g_gfxMeshMaterialCurrent = g_gfxMeshMaterialCurrent->next) {
            if (strcmp(g_gfxMeshMaterialCurrent->name, (const char *)g_gfxMeshReadCursor) == 0) {
                g_gfxMeshFaceMaterial = g_gfxMeshMaterialCurrent->id;
                g_gfxMeshMaterialAngle = g_gfxMeshMaterialCurrent->angle;
                break;
            }
        }
        while (*g_gfxMeshReadCursor) ++g_gfxMeshReadCursor;
        ++g_gfxMeshReadCursor;
        g_gfxMeshValue = Gfx_MeshReadU16();
        for (g_gfxMeshIndex = 0; g_gfxMeshIndex < g_gfxMeshValue; ++g_gfxMeshIndex) {
            g_gfxMeshFaceIndex = Gfx_MeshReadU16();
            ((int32_t *)g_gfxMeshParameters->storage28)[g_gfxMeshFaceIndex] = g_gfxMeshFaceMaterial;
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
        g_gfxMeshIndex = 0;
        while (g_gfxMeshReadCursor[g_gfxMeshIndex]) ++g_gfxMeshIndex;
        while (g_gfxMeshReadCursor[g_gfxMeshIndex] != '.' || g_gfxMeshIndex < 1) --g_gfxMeshIndex;
        if (g_gfxMeshIndex) {
            g_gfxMeshReadCursor[g_gfxMeshIndex + 1] = 'T';
            g_gfxMeshReadCursor[g_gfxMeshIndex + 2] = 'G';
            g_gfxMeshReadCursor[g_gfxMeshIndex + 3] = 'A';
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
            MESH_COPY_NAME(*g_gfxMeshMaterialAppend);
            (*g_gfxMeshMaterialAppend)->id = g_gfxMeshCurrentId;
            (*g_gfxMeshMaterialAppend)->angle = g_gfxMeshMaterialAngle;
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
            g_gfxMeshValue = Gfx_MeshReadU8();
            g_gfxMeshName[g_gfxMeshIndex++] = (char)g_gfxMeshValue;
        } while (g_gfxMeshValue);
        for (g_gfxMeshObjectCurrent = g_gfxMeshObjectHead; g_gfxMeshObjectCurrent;
             g_gfxMeshObjectCurrent = g_gfxMeshObjectCurrent->next) {
            if (!strcmp(g_gfxMeshObjectCurrent->name, (const char *)g_gfxMeshName)) {
                g_gfxMeshCurrentId = g_gfxMeshObjectCurrent->id;
                break;
            }
        }
        break;
    case 0xb013:
        if (g_gfxMeshCurrentId) {
            g_gfxMeshPivotX = Gfx_MeshReadF32();
            g_gfxMeshPivotY = Gfx_MeshReadF32();
            g_gfxMeshPivotZ = Gfx_MeshReadF32();
            Gfx_CopySecondaryResourceDescriptor((GfxSecondaryDescriptor *)&g_gfxMeshSecondary, 0);
            g_gfxMeshSecondary.opaque36 = g_gfxMeshCurrentId;
            origin = (volatile double *)&g_gfxMeshSecondary.opaque_prefix;
            row = g_gfxMeshObjectCurrent->basis;
            origin[0] = (double)(int32_t)(__int64)-(row[2]*g_gfxMeshPivotZ + row[0]*g_gfxMeshPivotX + row[1]*g_gfxMeshPivotY);
            for (j = 1; j < 3; j++) {
                row = g_gfxMeshObjectCurrent->basis + j*3;
                origin[j] = (double)(int32_t)(__int64)-(row[0]*g_gfxMeshPivotX + row[1]*g_gfxMeshPivotY + row[2]*g_gfxMeshPivotZ);
            }
            g_gfxMeshSecondary.opaque24.words[0] = 0;
            g_gfxMeshSecondary.opaque24.words[1] = 0;
            g_gfxMeshSecondary.opaque24.words[2] = 0;
            g_gfxMeshSecondaryId = Gfx_SecondaryResourceOpNative((const GfxSecondaryDescriptor *)&g_gfxMeshSecondary, 0);
            if (g_gfxMeshSecondaryId)
                Gfx_AppendResourceId((uint32_t **)&g_gfxMeshLists.opaque8[0], (int32_t *)&g_gfxMeshCounts.opaque8[0], g_gfxMeshSecondaryId);
        }
        break;
    }
    g_gfxMeshReadCursor = (uint8_t *)end;
}

#undef MESH_COPY_NAME
#undef MESH_READ_NAME
#undef MESH_PARSE_CHILDREN

/* @original Gfx_MeshRead3ds (IGN_WIN.EXE @ 0x00462440, original source unknown) */
__declspec(naked)
GfxImageResourceListsView __cdecl Gfx_MeshRead3ds(uint8_t *input, const char *prefix,
    const double *position, const struct GfxSecondaryDescriptorTriple *offset)
{
    /* The cdecl aggregate result precedes the four explicit arguments. These
     * offsets include the saved ESI and EDI. Return its address in EAX. */
    enum {
        RESULT_ARG = 12, INPUT_ARG = 16, PREFIX_ARG = 20,
        LIST_WORDS = sizeof(GfxImageResourceListsView) / sizeof(uint32_t),
        NEXT_OBJECT = offsetof(GfxMeshObjectLink, next),
        NEXT_MATERIAL = offsetof(GfxMeshMaterialLink, next)
    };
    __asm {
        push esi
        push edi
        xor esi, esi
        mov g_gfxMeshLists.opaque0, esi
        mov g_gfxMeshLists.named_ids, esi
        mov dword ptr g_gfxMeshLists.opaque8, esi
        mov dword ptr g_gfxMeshLists.opaque8[4], esi
        mov g_gfxMeshLists.image_ids, esi
        mov g_gfxMeshCounts.opaque0, esi
        mov eax, [esp + INPUT_ARG]
        mov g_gfxMeshCounts.named_count, esi
        mov ecx, [esp + PREFIX_ARG]
        mov dword ptr g_gfxMeshCounts.opaque8, esi
        mov dword ptr g_gfxMeshCounts.opaque8[4], esi
        mov g_gfxMeshCounts.image_count, esi
        mov g_gfxMeshReadCursor, eax
        mov g_gfxMeshPrefix, ecx
        push 7
        mov g_gfxMeshObjectHead, esi
        push offset g_gfxMeshPrimitive
        mov g_gfxMeshMaterialHead, esi
        mov g_gfxMeshObjectAppend, offset g_gfxMeshObjectHead
        mov g_gfxMeshMaterialAppend, offset g_gfxMeshMaterialHead
        call Gfx_CopyPrimitiveDescriptor
        add esp, 8
        call Gfx_MeshReadChunk
        push offset g_gfxMeshPrimitive
        call Gfx_FreePrimitiveOwnedFields
        add esp, 4
        mov edi, g_gfxMeshObjectHead
        cmp edi, esi
        je material_list
    object_list:
        mov eax, [edi]
        push eax
        call free
        add esp, 4
        mov esi, [edi + NEXT_OBJECT]
        push edi
        call free
        add esp, 4
        mov edi, esi
        test esi, esi
        jne object_list
    material_list:
        mov edi, g_gfxMeshMaterialHead
        test edi, edi
        je publish_lists
    next_material:
        mov eax, [edi]
        push eax
        call free
        add esp, 4
        mov esi, [edi + NEXT_MATERIAL]
        push edi
        call free
        add esp, 4
        mov edi, esi
        test esi, esi
        jne next_material
    publish_lists:
        mov esi, offset g_gfxMeshLists
        mov eax, [esp + RESULT_ARG]
        mov edi, eax
        mov ecx, LIST_WORDS
        rep movsd
        pop edi
        pop esi
        ret
    }
}
