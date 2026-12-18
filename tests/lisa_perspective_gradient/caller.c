#include "lisa3d.h"

__declspec(dllimport) void __stdcall ExitProcess(unsigned long code);

int main(void)
{
    /* The fractional flat top leaves both phases with zero scanlines. */
    static const LisaRasterPerspectiveTriangleCommand packet = {
        20, 0x12340000,
        {{512, 272, 32}, {256, 272, 64}, {768, 352, 128}},
        {{3, 10}, {8, 25}, {11, 40}}
    };

    g_lisaPerspectiveUpperEdgeScale.bits = 0xdeadbeef;
    Lisa_DrawRasterPerspectiveTriangle(&packet);
    if (g_lisaPerspectiveGradientWork.upper_is_left != 1 ||
        g_lisaPerspectiveUpperEdgeScale.bits != 0xdeadbeef ||
        g_lisaPerspectiveGradientWork.long_depth_length != 1024.0f ||
        g_lisaPerspectiveGradientWork.upper_depth_length.real != 512.0f ||
        g_lisaPerspectiveLowerGradients.depth_length.real != 1024.0f ||
        g_lisaPerspectiveEdgeSetup.upper_rows || g_lisaPerspectiveEdgeSetup.lower_rows)
        ExitProcess(11);
    if (g_lisaPerspectiveLowerGradients.depth_delta.real != -1.0f)
        ExitProcess(86);
    return 0;
}
