#include <string.h>
#include <windows.h>
#include "color.h"

static uint8_t palette[256 * 3];
static uint8_t from[768], to[768], stepped[768];
static uint8_t output[65536 + 2];

static const uint8_t first[] = {0,0,0, 5,5,5, 255,255,255};
static const uint8_t second[] = {1,1,1, 32,32,32, 251,251,251, 255,255,255};

void ProbeBlend(void)
{
    int i, j;
    Color_BuildBlendTable(palette, output + 1, 64);
    for (i = 0; i < 256; ++i) {
        for (j = 0; j < 256; ++j) {
            if (output[1 + i * 256 + j] != (j * 64 + i * 192) / 256)
                ExitProcess(61);
        }
    }
    if (output[0] != 0xa5 || output[65537] != 0x5a)
        ExitProcess(51);
}

void ProbeExact(void)
{
    int i, j;
    memset(output + 1, 0xa5, 15);
    Color_BuildShadingTableExact(first, 3, second, 0x120004, output + 2, palette, 0x1234abcd);
    for (i = 0; i < 3; ++i) {
        for (j = 0; j < 4; ++j) {
            if (output[2 + i * 4 + j] != (first[3 * i] + second[3 * j]) / 2)
                ExitProcess(62);
        }
    }
    if (output[1] != 0xa5 || output[14] != 0xa5)
        ExitProcess(52);
}

void ProbeBanded(void)
{
    int i, j;
    memset(output + 1, 0xa5, 15);
    Color_BuildShadingTableBanded(first, 3, second, 4, output + 2, palette, 0x1234abcd);
    for (i = 0; i < 3; ++i) {
        for (j = 0; j < 4; ++j) {
            int32_t shade[3];
            Color_AverageRGBPair(first + 3 * i, second + 3 * j, shade);
            if (output[2 + i * 4 + j] != Color_FindNearestColorBanded(shade, palette, 0x1234abcd))
                ExitProcess(63);
        }
    }
    if (output[1] != 0xa5 || output[14] != 0xa5)
        ExitProcess(53);
}

void ProbeScanlines(void)
{
    volatile int divided_by_zero = 0;
    if (Color_ComputeScanlineSteps(156, -80, 1) != 35 ||
        Color_ComputeScanlineSteps(0, 1, 1280) != 32)
        ExitProcess(64);
    __try {
        Color_ComputeScanlineSteps(1, 2, 0);
    } __except (GetExceptionCode() == EXCEPTION_INT_DIVIDE_BY_ZERO ?
                  EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        divided_by_zero = 1;
    }
    if (!divided_by_zero)
        ExitProcess(54);
}

void ProbeStep(void)
{
    int i;
    Color_StepPalette(from, to, stepped, 7);
    for (i = 0; i < 768; ++i) {
        int a = from[i], b = to[i];
        int expected = a - b > 7 ? a - 7 : b - a > 7 ? a + 7 : b;
        if (stepped[i] != expected)
            ExitProcess(65);
    }
}

int main(void)
{
    int i;
    for (i = 0; i < 768; ++i) {
        palette[i] = (uint8_t)(i / 3);
        from[i] = (uint8_t)(i * 29);
        to[i] = (uint8_t)(i * 7 + 29);
    }
    output[0] = 0xa5;
    output[65537] = 0x5a;
    ProbeBlend();
    ProbeExact();
    ProbeBanded();
    ProbeScanlines();
    ProbeStep();
    return 0;
}
