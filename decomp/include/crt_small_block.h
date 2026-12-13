#ifndef IGNITION_CRT_SMALL_BLOCK_H
#define IGNITION_CRT_SMALL_BLOCK_H

#include "crt_heap.h"
#include <windows.h>
#include <stddef.h>

/* Private region metadata: original offsets are part of the CRT heap ABI. */
typedef struct CrtSbhRegion CrtSbhRegion;
struct CrtSbhRegion {
    CrtSbhRegion *next;
    CrtSbhRegion *previous;
    int32_t volatile current_page;
    int32_t volatile first_uncommitted;
    uint8_t volatile free_units[1024];
    uint8_t volatile largest_free[1024];
    uint8_t * volatile base;
};
typedef char Crt_SbhNextOffset[(offsetof(CrtSbhRegion, next) == 0) ? 1 : -1];
typedef char Crt_SbhPreviousOffset[(offsetof(CrtSbhRegion, previous) == 4) ? 1 : -1];
typedef char Crt_SbhCurrentOffset[(offsetof(CrtSbhRegion, current_page) == 8) ? 1 : -1];
typedef char Crt_SbhUncommittedOffset[(offsetof(CrtSbhRegion, first_uncommitted) == 12) ? 1 : -1];
typedef char Crt_SbhFreeOffset[(offsetof(CrtSbhRegion, free_units) == 0x10) ? 1 : -1];
typedef char Crt_SbhLargestOffset[(offsetof(CrtSbhRegion, largest_free) == 0x410) ? 1 : -1];
typedef char Crt_SbhBaseOffset[(offsetof(CrtSbhRegion, base) == 0x810) ? 1 : -1];
typedef char Crt_SbhRegionSize[(sizeof(CrtSbhRegion) == 0x814) ? 1 : -1];

extern CrtSbhRegion g_crtSbhHead;
extern CrtSbhRegion * volatile g_crtSbhCurrentRegion;
extern int32_t volatile g_crtSbhEmptyPages;
extern uint32_t volatile g_crtSmallBlockThreshold;
extern HANDLE volatile g_crtHeapHandle;

int32_t Crt_HeapInit(void);
void Crt_HeapShutdown(void);
uint32_t Crt_GetSmallBlockThreshold(void);
int32_t Crt_SetSmallBlockThreshold(uint32_t size);
void *__cdecl __sbh_find_block(void *block, void **region, void **page);
void __cdecl __sbh_free_block(void *region, void *page, void *block_map);
extern void *__cdecl __sbh_new_region(void);
void __cdecl __sbh_release_region(void *raw_region);
void __cdecl __sbh_decommit_pages(int32_t count);


#endif
