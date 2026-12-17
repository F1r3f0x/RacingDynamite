#include "lisa3d.h"

__declspec(dllimport) void __stdcall ExitProcess(unsigned long code);

/* One fractional scanline exercises sorting, gradients and the phase
 * decisions without requiring texture or framebuffer initialization. */
int main(void)
{
    static const LisaRasterPerspectiveTriangleCommand packet = {
        20, 0x12340000,
        {{512, 272, 40}, {256, 272, 60}, {768, 352, 90}},
        {{3, 10}, {8, 25}, {11, 40}}
    };
    const volatile LisaRasterPerspectiveSortWork *sorted = &g_lisaPerspectiveSortWork;

    Lisa_DrawRasterPerspectiveTriangle(&packet);
    if (sorted->vertices[0].x8_8 != 512 || sorted->vertices[1].x8_8 != 256)
        ExitProcess(185);
    if (sorted->vertices[2].depth_word != 90 || sorted->integer_x[1] != 1 ||
        sorted->integer_y[2] != 1 || g_lisaPerspectiveCurrentVertex.v_word != 10)
        ExitProcess(11);
    if (g_lisaPerspectiveGradientWork.long_z_delta != 50 ||
        g_lisaPerspectiveGradientWork.upper_u_delta != 5 ||
        g_lisaPerspectiveGradientWork.upper_v_delta != 15 ||
        g_lisaPerspectiveEdgeSetup.lower_delta_y8_8 != 80 ||
        g_lisaPerspectiveEdgeSetup.upper_rows || g_lisaPerspectiveEdgeSetup.lower_rows)
        ExitProcess(12);
    return 0;
}
