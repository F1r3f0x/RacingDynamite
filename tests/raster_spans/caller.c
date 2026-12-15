#include "renderer.h"
#include <stdint.h>
#include <string.h>
#include <windows.h>

static volatile unsigned called;
static const uint32_t gradient_v = 0x67893412, gradient_u = 0x0123456f;
static const uint32_t packed = 0x7fffff12, integer = 0x3322;

void ProbeSetupB(uint8_t *texture, uint8_t *lookup)
{
    Gfx_SetTriangleSpanState(gradient_v, gradient_u, (uintptr_t)texture + 0x42u, (uintptr_t)lookup + 0x99u);
    called = 1;
}

void ProbeSetupA(uint8_t *texture)
{
    Gfx_SetWorkspaceATriangleSpanState(gradient_v, gradient_u, (uintptr_t)texture + 0x42u);
    called = 2;
}

void ProbeOrdinaryB(uint8_t *destination, int count, GfxTriangleSpanEdgeRecord *left)
{
    Gfx_DrawTriangleSpan(destination, count, packed, integer, left);
    called = 3;
}

void ProbeClippedB(uint8_t *destination, int count)
{
    Gfx_DrawClippedTriangleSpan(destination, count, packed, integer);
    called = 4;
}

void ProbeOrdinaryA(uint8_t *destination, int count, GfxTriangleSpanEdgeRecord *left)
{
    Gfx_DrawWorkspaceATriangleSpan(destination, count, packed, integer, left);
    called = 5;
}

void ProbeClippedA(uint8_t *destination, int count)
{
    Gfx_DrawWorkspaceAClippedTriangleSpan(destination, count, packed, integer);
    called = 6;
}

static void expected_span(uint8_t *output, int count, int ordinary, int shaded,
                          const uint8_t *texture, const uint8_t *lookup)
{
    uint32_t coordinate = packed;
    uint32_t u = integer & 255u;
    uint32_t back_u = 0u - gradient_u;
    uint32_t delta = (back_u << 16) | (((0u - gradient_v) >> 8) & 0xffffu);
    int i;

    for (i = count-1; i >= 0; --i) {
        uint32_t previous = coordinate;
        uint8_t sample;
        coordinate += delta;
        u = (u + ((back_u >> 16) & 255u) + (coordinate < previous)) & 255u;
        sample = texture[(coordinate & 0xff00u) | u];
        output[i] = shaded ? lookup[((unsigned int)sample << 8) | output[i]] : sample;
    }
    if (ordinary && count >= 0) {
        uint8_t sample = texture[0x3467];
        output[-1] = shaded ? lookup[((unsigned int)sample << 8) | output[-1]] : sample;
    }
}

int main(void)
{
    static const int sizes[] = {-3, -1, 0, 1, 2, 3, 4, 5, 12, 17, 26};
    uint8_t *texture = VirtualAlloc(NULL, 65536, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    uint8_t *lookup = VirtualAlloc(NULL, 65536, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    uint8_t actual[64], expected[64];
    GfxTriangleSpanEdgeRecord left;
    uint32_t back_u = 0u - gradient_u;
    uint32_t delta = (back_u << 16) | (((0u - gradient_v) >> 8) & 0xffffu);
    unsigned i, count_index, kind;

    if (!texture || !lookup)
        ExitProcess(127);
    for (i = 0; i < 65536; ++i) {
        texture[i] = (uint8_t)(i ^ (i >> 8) ^ (i >> 4));
        lookup[i] = (uint8_t)((i >> 8) * 3u + (i & 255u));
    }
    left.texture_v = 0x1234;
    left.texture_u = 0x4567;
    left.x = 0;
    g_triangleSpanByteStepStorage = 0x12345678;
    g_triangleSpanWorkspaceAByteStep = 0x87654321;
    ProbeSetupB(texture, lookup);
    if (g_triangleSpanByteStepStorage != (0x12345600u | ((back_u >> 16) & 255u)) ||
        g_triangleSpanPackedStep != delta || g_triangleSpanTextureWord != (uintptr_t)texture + 0x42u ||
        g_triangleSpanLookupWord != (uintptr_t)lookup + 0x99u)
        ExitProcess(121);
    ProbeSetupA(texture);
    if (g_triangleSpanWorkspaceAByteStep != (0x87654300u | ((back_u >> 16) & 255u)) ||
        g_triangleSpanWorkspaceAPackedStep != delta ||
        g_triangleSpanWorkspaceATextureWord != (uintptr_t)texture + 0x42u)
        ExitProcess(122);

    for (kind = 0; kind < 4; ++kind) {
        for (count_index = 0; count_index < sizeof(sizes) / sizeof(sizes[0]); ++count_index) {
            int count = sizes[count_index];
            for (i = 0; i < sizeof(actual); ++i)
                actual[i] = (uint8_t)(3u * i + 9u);
            memcpy(expected, actual, sizeof(actual));
            expected_span(expected+8, count, !(kind & 1u), kind < 2, texture, lookup);
            g_triangleSpanLeftSampleStorage = 0x90ab1200;
            g_triangleSpanWorkspaceALeftSample = 0x71de4700;
            switch (kind) {
            case 0:
                ProbeOrdinaryB(actual+8, count, &left);
                if (g_triangleSpanLeftSampleStorage != (0x90ab1200u | texture[0x3467]))
                    ExitProcess(123);
                break;
            case 1:
                ProbeClippedB(actual+8, count);
                break;
            case 2:
                ProbeOrdinaryA(actual+8, count, &left);
                if (g_triangleSpanWorkspaceALeftSample != (0x71de4700u | texture[0x3467]))
                    ExitProcess(125);
                break;
            case 3:
                ProbeClippedA(actual+8, count);
                break;
            }
            if (memcmp(actual, expected, sizeof(actual)) != 0)
                ExitProcess(123+kind);
        }
    }
    return 0;
}
