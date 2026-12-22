#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

// Original call addresses also identify the operations in teardown traces.
typedef enum {
    RD_Gfx_SetPaletteNative = 0x456c40,
    RD_Race_PresentScreenThunk = 0x43e6c0,
    RD_Audio_StopCD = 0x457fc0,
    RD_Menu_FreeSpatialGrid = 0x4127a0,
    RD_Race_ReleaseHudAssets = 0x420990,
    RD_Menu_FreeTrackSplineData = 0x415e90,
    RD_Lisa_FreeEngineMemory = 0x446c30,
    RD_Audio_ShutdownSoundSystem = 0x4578d0,
    RD_Race_SaveSettings = 0x4225d0,
    RD_Mem_Free = 0x45b000,
    RD_Font_Unload = 0x456470,
    RD_Menu_ClearItemGroupsAlt = 0x401950,
    RD_File_Write = 0x457590,
    RD_Mem_DestroyPool = 0x45b080
} RdTeardownOp;

int rd_teardown(void *context, int (*invoke)(void *, RdTeardownOp, int));

void rd_save_race_settings(int32_t game, int32_t racers, int32_t network,
                           int32_t *order, uint32_t *seed, float (*draw)(uint32_t *),
                           int32_t screen, int32_t resolution, int32_t *size, int32_t *mode);

#ifdef __cplusplus
}
#endif
