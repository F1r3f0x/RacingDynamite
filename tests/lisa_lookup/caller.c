/* Complete linked wrappers and threaded dispatcher, including list continuation.
 * Each reference plane comes from the unmodified original command list. */
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "menu.h"
#include "lisa3d.h"

typedef struct Reference {
    int32_t clip[4];
    uint32_t count;
    uint32_t commands[5][9];
    uint32_t status;
    uint32_t work[18];
    uint8_t frame[4096];
} Reference;
#include "reference.h"

static uint8_t frame[4096];

int main(void)
{
    uint8_t *lookup;
    uint32_t i, j, caller, n, op, actual, work[18], commands[5][9];
    const void *list[6], *active;
    int pixel_error, work_error;
    MenuRasterContext context;
    const Reference *test;

    if (Lisa_InitRasterizerBridge(64, 64, 8) != 1 || g_lisaRasterizerWidth != 64)
        return 190;
    for (i = 0; i < 600; ++i)
        if (g_lisaRowOffsets[i] != (int32_t)(i * 64))
            return 191;
    lookup = VirtualAlloc(NULL, 65536, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    if (!lookup || ((uintptr_t)lookup & 65535u))
        return 192;
    for (i = 0; i < 65536; ++i)
        lookup[i] = (uint8_t)(17 * (i >> 8) + 37 * i + 13);

    for (caller = 0; caller < 2; ++caller) {
        for (n = 0; n < sizeof(cases) / sizeof(cases[0]); ++n) {
            test = &cases[n];
            memcpy(commands, test->commands, sizeof(commands));
            memcpy(work, test->work, sizeof(work));
            active = NULL;
            for (i = 0; i < test->count; ++i) {
                list[i] = commands[i];
                op = commands[i][0];
                if (op == 2 || op == 19) {
                    j = op == 2 ? 4 : 8;
                    commands[i][j] = (uintptr_t)lookup | (commands[i][j] & 65535u);
                }
                if (op == 14)
                    active = list[i];
            }
            list[i] = NULL;
            /* Only the high half of the triangle lookup word is a relocated address. */
            if (work[10] != 0x66666666)
                work[10] = (uintptr_t)lookup | (work[10] & 65535u);
            for (i = 0; i < sizeof(frame); ++i)
                frame[i] = (uint8_t)(13 * i + 3 * (i >> 6) + 57);
            memset((void *)&g_lisaRasterClearWork, 0x66, 16);
            memset((void *)&g_lisaRasterLookupTriangleWork, 0x66, 56);
            memset(&context, 0, sizeof(context));
            context.command_list = (int32_t)(uintptr_t)list;
            context.framebuffer = frame;
            context.lookup = lookup;
            context.left = test->clip[0];
            context.top = test->clip[1];
            context.right = test->clip[2];
            context.bottom = test->clip[3];
            actual = caller ? Race_ExecuteRasterCommands(&context) : Menu_ExecuteRasterCommands(&context);
            if (actual != test->status || g_lisaRasterActiveContext != &context ||
                g_lisaRasterInitialList != list || g_lisaRasterActiveCommand != active)
                return 193;
            pixel_error = memcmp(frame, test->frame, sizeof(frame)) != 0;
            work_error = memcmp(work, (const void *)&g_lisaRasterClearWork, 16) ||
                memcmp(work + 4, (const void *)&g_lisaRasterLookupTriangleWork, 56);
            if (pixel_error || work_error) {
                printf("raster mismatch %u %u %d %d\n", caller, n, pixel_error, work_error);
                return 181;
            }
        }
    }
    if (!VirtualFree(lookup, 0, MEM_RELEASE))
        return 194;
    printf("menu %u race %u\n", n, n);
    return 0;
}
