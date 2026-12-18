#include "menu.h"
#include "track_spline_load.h"
#include <windows.h>

extern void **g_pTrackSplinePointers;

int main(void)
{
    static TrackSplineNode node;
    static double car[3] = { 10.5, 0, -246.25 };
    void *empty[1] = { NULL };
    void *row[3] = { &node, &node, NULL };
    uint8_t *page = VirtualAlloc(NULL, 8192, MEM_RESERVE, PAGE_NOACCESS);
    if (!page || !VirtualAlloc(page, 4096, MEM_COMMIT, PAGE_READWRITE))
        return 41;
    node.inset_z = -222;
    node.end_inset_x = 481;
    g_pGameRacerStates = (uint8_t *)car;
    g_TrackSplineCount = 2;
    g_pTrackSplinePointers = (void **)(page + 4096) - 2;
    g_pTrackSplinePointers[0] = empty;
    g_pTrackSplinePointers[1] = row;
    __try {
        Menu_DrawDebugTrackRadar(0);
    } __except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION &&
                ((EXCEPTION_POINTERS *)GetExceptionInformation())->ExceptionRecord->ExceptionInformation[1] ==
                (DWORD)(page + 4096) ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        return 86;
    }
    return g_TrackSplineCount != 2;
}
