#include "geputget.h"
#include <stdio.h>
#include <windows.h>

typedef struct InstanceRecord {
    unsigned char prefix[52];
    uint32_t descriptor[11];
} InstanceRecord;

typedef struct MeshParameters {
    uint32_t vertex_count;
    float *positions;
    uint32_t scratch;
    uint32_t face_count;
    void *face_storage[4];
    uint32_t attributes;
} MeshParameters;

typedef struct PrimitiveDescriptor {
    uint32_t prefix[13];
    uint32_t kind;
    void *parameters;
} PrimitiveDescriptor;

typedef char InstanceBytes[(sizeof(InstanceRecord) == 96) ? 1 : -1];
typedef char MeshBytes[(sizeof(MeshParameters) == 36) ? 1 : -1];
typedef char PrimitiveBytes[(sizeof(PrimitiveDescriptor) == 60) ? 1 : -1];

extern volatile uint32_t g_resourceDrawSentinel[2];
extern volatile int32_t g_resourceBakeControl[2];
void Gfx_DrawResourceScene(int32_t camera, uint8_t *pixels, const uint8_t *palette);

static uint8_t image[640 * 480], palette[256 * 3];
static uint32_t primitives[16], objects[4];
static float vertex[9] = {0.0f, 0.0f, 0.0f, 30.0f, 0.0f, 0.0f, 0.0f, 60.0f, 0.0f};
static uint32_t face[] = {3, 0, 1, 2}, material_id;
static float uv[] = {0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f};
static MeshParameters mesh = {3, vertex, 0, 1, {face, uv, NULL, &material_id}, 0};
static PrimitiveDescriptor source;
static InstanceRecord object;
static int configured;

static int configure(uint8_t *pixels, int stride, int width, int height, unsigned option)
{
    GfxSpriteDescriptor fallback, baked;
    const PrimitiveDescriptor *replacement;
    const MeshParameters *replacement_mesh;

    if (pixels != image || stride != 640 || width != 640 || height != 480 || option != 8 ||
        g_resourceBakeControl[0] != 0 || g_resourceBakeControl[1] != 0)
        ExitProcess(94);
    if (Gfx_CopySpriteDescriptor(&fallback, 1) != 0 || fallback.words[1] != 1 ||
        fallback.words[2] != 1 || !fallback.words[4])
        ExitProcess(94);
    if (*(const uint8_t *)(uintptr_t)fallback.words[4] != 45)
        ExitProcess(95);
    if (Gfx_CopySpriteDescriptor(&baked, 2) != 0 || baked.words[1] == 0 || baked.words[2] == 0 ||
        baked.words[1] >= 128 || baked.words[2] >= 128 || !baked.words[4])
        ExitProcess(96);
    if (object.descriptor[9] != 9 || !primitives[9])
        ExitProcess(97);
    replacement = (const PrimitiveDescriptor *)(uintptr_t)primitives[9];
    replacement_mesh = replacement->parameters;
    if (replacement->kind != 1 || replacement_mesh->face_count != 1 ||
        !replacement_mesh->face_storage[3] || *(const uint32_t *)replacement_mesh->face_storage[3] == 0)
        ExitProcess(98);
    ++configured;
    return 1;
}

static LONG finish(EXCEPTION_POINTERS *details)
{
    const EXCEPTION_RECORD *fault = details->ExceptionRecord;
    if (fault->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && fault->NumberParameters == 2 &&
        fault->ExceptionInformation[0] == 0 && fault->ExceptionInformation[1] == 1 && configured == 1)
        ExitProcess(0);
    fprintf(stderr, "Unexpected exception %08lx at %p after configuration %d\n",
            fault->ExceptionCode, fault->ExceptionAddress, configured);
    fflush(stderr);
    return EXCEPTION_EXECUTE_HANDLER;
}

int main(void)
{
    unsigned i;

    for (i = 0; i < 256; ++i)
        palette[3*i] = palette[3*i+1] = palette[3*i+2] = (uint8_t)(i >> 2);
    Gfx_InitPrimitiveState();
    g_resourceBakeControl[0] = g_resourceBakeControl[1] = 1;
    g_nativeSecondaryDefaultWords[9] = 1;
    g_nativeSecondaryControl.capacity = 2;
    g_nativeSecondaryControl.records = objects;
    object.descriptor[9] = 8;
    objects[1] = (uintptr_t)&object;
    source.kind = 1;
    source.parameters = &mesh;
    primitives[8] = (uintptr_t)&source;
    g_nativeLineControl.capacity = 16;
    g_nativeLineControl.opaque_prefix[0] = 9;
    g_nativeLineControl.records = primitives;
    g_spriteConfigure = configure;
    *(volatile uint32_t *)((uintptr_t)g_resourceDrawSentinel + 8u) = 1;

    __try {
        Gfx_DrawResourceScene(0, image, palette);
    } __except (finish(GetExceptionInformation())) {
        return 99;
    }
    return 100;
}
