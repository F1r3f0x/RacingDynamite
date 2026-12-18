#include "menu.h"
#include <windows.h>

extern int32_t g_NumRacers;
extern uint8_t *g_pRacerStats;

int main(void)
{
    uint8_t *page = VirtualAlloc(NULL, 8192, MEM_RESERVE, PAGE_NOACCESS);
    if (!page || !VirtualAlloc(page, 4096, MEM_COMMIT, PAGE_READWRITE))
        return 41;
    g_NumRacers = 2;
    g_pRacerStats = page + 4096 - 2 * 124;
    *(int32_t *)(g_pRacerStats + 84) = -3;
    *(int32_t *)(g_pRacerStats + 124 + 84) = 107;
    __try {
        Menu_DrawDebugRacerBars();
    } __except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION &&
                ((EXCEPTION_POINTERS *)GetExceptionInformation())->ExceptionRecord->ExceptionInformation[1] ==
                (DWORD)(page + 4096 + 84) ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        return 86;
    }
    return g_NumRacers != 2;
}
