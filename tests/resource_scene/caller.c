#include "geputget.h"
#include <windows.h>
#include <stdlib.h>
#include <stdio.h>

typedef struct QueueLink {
    struct QueueLink *next;
    int32_t index;
} QueueLink;

extern QueueLink *volatile g_resourceDrawBuckets[1024];
extern volatile QueueLink g_resourceDrawSentinel;
extern volatile uint32_t g_resourceDrawPacketWords[];
extern uint32_t g_resourceDrawStream[];
extern volatile int32_t g_resourceBakeControl[2];
extern void *Gfx_AllocTrackedBytes(uint32_t size);
extern void Gfx_FlushResourceDrawQueue(void);
extern void Gfx_DrawResourceScene(int32_t camera, uint8_t *pixels, const uint8_t *palette);
extern void Gfx_ConvertRgb24To565(const uint8_t *source, int32_t width, int32_t height,
                                 int32_t src_pitch, uint8_t *destination, int32_t dst_pitch);

static unsigned configured, drawn;
static uint8_t surface[640 * 480];

static int configure(uint8_t *pixels, int stride, int width, int height, unsigned int option)
{
    if (pixels != surface || stride != 640 || width != 640 || height != 480 || option != 8)
        ExitProcess(79);
    ++configured;
    return 1;
}

static int draw(const unsigned int *list)
{
    static const unsigned expected[] = {3, 4, 5, 6, 8, 9, 10, 11, 1, 2, 3, 4, 0};
    unsigned i;

    if (!configured || list[0] != (uintptr_t)(list + 4) ||
        list[1] != (uintptr_t)g_resourceDrawStream || list[2] || list[3] || list[4])
        ExitProcess(80);
    for (i = 0; i < sizeof(expected) / sizeof(expected[0]); ++i)
        if (g_resourceDrawStream[i] != expected[i] + (i == 12 ? 0u : 100u))
            ExitProcess(78);
    ++drawn;
    return 1;
}

int ProbeAllocator(void)
{
    static uint32_t slots[4] = {1, 1, 0, 0};
    void *blank, *allocated;
    g_nativePrimitiveRecordControl.opaque_prefix[0] = 2;
    g_nativePrimitiveRecordControl.opaque_prefix[1] = 0;
    g_nativePrimitiveRecordControl.capacity = 4;
    g_nativePrimitiveRecordControl.records = slots;
    blank = Gfx_AllocTrackedBytes(0);
    allocated = Gfx_AllocTrackedBytes(64);
    if (blank || !allocated || slots[2] != (uintptr_t)allocated ||
        g_nativePrimitiveRecordControl.opaque_prefix[0] != 3 ||
        g_nativePrimitiveRecordControl.opaque_prefix[1] != 1)
        return 81;
    free(allocated);
    return 0;
}

int ProbeRgb(void)
{
    static const uint8_t source[] = {255, 0, 0, 0, 255, 255, 99,
                                     0, 0, 255, 255, 255, 255, 99};
    uint16_t output[] = {0xaaaa, 0xaaaa, 0xaaaa, 0xaaaa, 0xaaaa, 0xaaaa};
    Gfx_ConvertRgb24To565(source, 2, 2, 7, (uint8_t *)output, 6);
    if (output[0] != 0xf800 || output[1] != 0x07ff || output[2] != 0xaaaa ||
        output[3] != 0x001f || output[4] != 0xffff || output[5] != 0xaaaa)
        return 82;
    return 0;
}

static int scene_fault(EXCEPTION_POINTERS *details)
{
    const EXCEPTION_RECORD *fault = details->ExceptionRecord;
    if (fault->ExceptionCode == EXCEPTION_ACCESS_VIOLATION &&
        fault->NumberParameters == 2 && fault->ExceptionInformation[0] == 0 &&
        fault->ExceptionInformation[1] == 1 && configured == 1 && drawn == 0)
        return EXCEPTION_EXECUTE_HANDLER;
    return EXCEPTION_CONTINUE_SEARCH;
}

int ProbeScene(void)
{
    g_resourceBakeControl[0] = 0;
    g_nativeSecondaryControl.capacity = 1;
    g_nativeSecondaryDefaultWords[9] = 1;
    g_spriteConfigure = configure;
    g_spriteDrawList = draw;
    g_resourceDrawStream[0] = 999;
    /* Reset aliases the slot table to the resource scratch sentinel. */
    *(volatile uint32_t *)((uintptr_t)&g_resourceDrawSentinel + 8u) = 1;
    __try {
        Gfx_DrawResourceScene(0, surface, NULL);
    } __except (scene_fault(GetExceptionInformation())) {
        return 0;
    }
    return 83;
}

int ProbeQueue(void)
{
    static QueueLink end, high_tail = {&end, 8}, high = {&high_tail, 3}, low = {&end, 1};
    int i;

    for (i = 0; i < 1024; ++i)
        g_resourceDrawBuckets[i] = &end;
    for (i = 0; i <= 12; ++i)
        g_resourceDrawPacketWords[i] = 100 + i;
    g_resourceDrawBuckets[1023] = &high;
    g_resourceDrawBuckets[10] = &low;
    Gfx_FlushResourceDrawQueue();
    return drawn == 1 ? 0 : 78;
}

static int probe(void)
{
    int result = ProbeAllocator();
    if (result)
        return result;
    result = ProbeRgb();
    if (result)
        return result;
    result = ProbeScene();
    return result ? result : ProbeQueue();
}

static int failure(EXCEPTION_POINTERS *details)
{
    const EXCEPTION_RECORD *fault = details->ExceptionRecord;
    fprintf(stderr, "Graphics fault at %p, code %08lx, referenced %08lx, configured %u, drawn %u\n",
            fault->ExceptionAddress, fault->ExceptionCode,
            fault->NumberParameters > 1 ? fault->ExceptionInformation[1] : 0, configured, drawn);
    return EXCEPTION_EXECUTE_HANDLER;
}

int main(void)
{
    __try {
        return probe();
    } __except (failure(GetExceptionInformation())) {
        return 89;
    }
}
