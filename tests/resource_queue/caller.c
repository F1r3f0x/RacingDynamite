#include "geputget.h"
#include <stdio.h>
#include <string.h>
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
extern uint32_t g_resourceDrawNodeBase[];
extern uint32_t g_resourceDrawVertexBase[];
extern uint32_t *volatile g_resourceDrawVertexCursor;
extern volatile uint32_t g_resourceDrawPacketWords[];
extern volatile uint32_t g_resourceDrawCount, g_resourceDrawState;
extern volatile GfxSpriteDescriptor g_nativeSpriteDefault;
extern uint32_t *volatile g_resourceDrawNodeCursor;
extern volatile int32_t g_resourceBakeControl[2];

void Gfx_DrawResourceScene(int32_t camera, uint8_t *pixels, const uint8_t *palette);

static uint8_t image[640 * 480];
static uint32_t primitives[16];
static float vertex[9] = {0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f};
static uint32_t face[] = {3, 0, 2, 1};
static float uv[] = {0.5f, 1.25f, -2.125f, 0.125f, 0.0f, -3.125f};
static uint32_t material_id, material_packet[] = {12, 1, 0, 0};
static MeshParameters mesh = {3, vertex, 0, 1, {face, uv, NULL, &material_id}, 0};
static PrimitiveDescriptor primitive;
static InstanceRecord object;
static int configured;

static int configure(uint8_t *pixels, int stride, int width, int height, unsigned option)
{
    if (pixels != image || stride != 640 || width != 640 || height != 480 || option != 8)
        ExitProcess(90);
    ++configured;
    return 1;
}

static LONG finish(EXCEPTION_POINTERS *details)
{
    const EXCEPTION_RECORD *fault = details->ExceptionRecord;
    if (fault->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && fault->NumberParameters == 2 &&
        fault->ExceptionInformation[0] == 0 && fault->ExceptionInformation[1] == 1 && configured == 1) {
        static const uint32_t expected[] = {0x90800000, 0, 29696, 45568,
                                             (uint32_t)-13312, 31744, 21504, (uint32_t)-8192};
        if (g_resourceDrawNodeCursor == g_resourceDrawNodeBase + 9 &&
            g_resourceDrawNodeBase[0] == 122879 && g_resourceDrawNodeBase[3] == 143359 &&
            g_resourceDrawVertexCursor == g_resourceDrawVertexBase + 8 &&
            g_resourceDrawCount == 4 && g_resourceDrawState == 1 &&
            g_resourceDrawPacketWords[0] == (uintptr_t)g_resourceDrawNodeBase &&
            g_resourceDrawPacketWords[1] == (uintptr_t)(g_resourceDrawNodeBase + 6) &&
            g_resourceDrawPacketWords[2] == (uintptr_t)(g_resourceDrawNodeBase + 3) &&
            g_resourceDrawPacketWords[3] == (uintptr_t)g_resourceDrawVertexBase &&
            memcmp(g_resourceDrawVertexBase, expected, sizeof(expected)) == 0)
            ExitProcess(0);
        fprintf(stderr, "Queue count %lu, links %lu, nodes %ld, vertex words %ld, UV %lu %lu\n",
                g_resourceDrawCount, g_resourceDrawState, (long)(g_resourceDrawNodeCursor - g_resourceDrawNodeBase),
                (long)(g_resourceDrawVertexCursor - g_resourceDrawVertexBase),
                g_resourceDrawVertexBase[2], g_resourceDrawVertexBase[3]);
        fflush(stderr);
        ExitProcess(91);
    }
    fprintf(stderr, "Unexpected Windows exception %08lx at %p\n",
            fault->ExceptionCode, fault->ExceptionAddress);
    ExitProcess(92);
    return EXCEPTION_EXECUTE_HANDLER;
}

int main(void)
{
    static const double position[3] = {2.0, 1.0, 4.0};

    g_resourceBakeControl[0] = 0;
    g_nativeSecondaryControl.capacity = 1;
    g_nativeSecondaryDefaultWords[9] = 1;
    g_spriteConfigure = configure;
    g_nativeSpriteDefault.words[1] = 64;
    g_nativeSpriteDefault.words[2] = 48;
    g_nativeSpriteDefault.words[4] = 0x90807654;
    *(uint32_t *volatile *)((uintptr_t)g_nativeNamedPrimitiveDefault + 33u) = material_packet;
    g_nativeSineTable[1024] = 0x7fffffff;
    primitive.kind = 1;
    primitive.parameters = &mesh;
    primitives[8] = (uintptr_t)&primitive;
    g_nativeLineControl.capacity = 16;
    g_nativeLineControl.records = primitives;
    memcpy(object.descriptor, position, sizeof(position));
    object.descriptor[9] = 8;

    /* Reset redirects secondary records to the sentinel. Put one drawable
     * entry before a pointer that stops traversal via the original fault. */
    *(volatile uint32_t *)((uintptr_t)g_resourceDrawSentinel + 8u) = (uintptr_t)&object;
    *(volatile uint32_t *)((uintptr_t)g_resourceDrawSentinel + 12u) = 1;
    __try {
        Gfx_DrawResourceScene(0, image, NULL);
    } __except (finish(GetExceptionInformation())) {
        return 92;
    }
    return 93;
}
