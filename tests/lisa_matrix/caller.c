#include "lisa3d.h"
#include <windows.h>

static LisaCamera camera;

int main(void)
{
    volatile int32_t matrix[9];
    int i;

    g_lisaCamera = &camera;
    Lisa_BuildVisibilityMatrix(matrix);
    for (i = 0; i < 9; ++i)
        if (matrix[i] != (i % 4 == 0 ? 16384 : 0))
            ExitProcess(46);
    camera.rotation[0].value = 900.0;
    Lisa_BuildVisibilityMatrix(matrix);
    if (matrix[7] != -16384 || matrix[5] != 16384 || matrix[4] || matrix[8])
        ExitProcess(47);
    return 0;
}
