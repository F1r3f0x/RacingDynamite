#include <windows.h>

int Gfx_ComputeTriangleEdgeSlope(int x0, int y0, int x1, int y1);
int Gfx_ComputeWorkspaceATriangleSlope(int x0, int y0, int x1, int y1);

static int divide_trap(DWORD code)
{
    if (code == EXCEPTION_INT_DIVIDE_BY_ZERO || code == EXCEPTION_INT_OVERFLOW)
        return EXCEPTION_EXECUTE_HANDLER;
    return EXCEPTION_CONTINUE_SEARCH;
}

int main(void)
{
    volatile int result;

    if (Gfx_ComputeTriangleEdgeSlope(32, 10, 24, 6) != 512 ||
        Gfx_ComputeTriangleEdgeSlope(24, 10, 32, 6) != -512 ||
        Gfx_ComputeTriangleEdgeSlope(5, 6, 7, 6) != 0x7fff0000 ||
        Gfx_ComputeTriangleEdgeSlope(7, 6, 5, 6) != (int)0x80010000u)
        ExitProcess(117);

    if (Gfx_ComputeWorkspaceATriangleSlope(32, 10, 24, 6) != 512 ||
        Gfx_ComputeWorkspaceATriangleSlope(24, 10, 32, 6) != -512 ||
        Gfx_ComputeWorkspaceATriangleSlope(5, 6, 7, 6) != 0x7fff0000 ||
        Gfx_ComputeWorkspaceATriangleSlope(7, 6, 5, 6) != (int)0x80010000u)
        ExitProcess(118);

    result = 0;
    __try {
        result = Gfx_ComputeTriangleEdgeSlope(0x00800000, -1, 0, 0);
    } __except (divide_trap(GetExceptionCode())) {
        result = 1;
    }
    if (result != 1)
        ExitProcess(119);

    result = 0;
    __try {
        result = Gfx_ComputeWorkspaceATriangleSlope(0x00800000, -1, 0, 0);
    } __except (divide_trap(GetExceptionCode())) {
        result = 1;
    }
    if (result != 1)
        ExitProcess(120);
    return 0;
}
