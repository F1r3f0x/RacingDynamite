#include "resources.h"
#include "geputget.h"
#include "file.h"
#include "platform.h"
#include "log.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

extern uint8_t *g_pSysCol; /* VA 0x00563BFC */
extern volatile int g_SystemFonts[8]; /* VA 0x00552FD0 */
extern char g_gameErrorMessage[256]; /* VA 0x006035F0 */

#include "startup_text.h"

typedef char Resources_FontTextSize[(sizeof(SystemFontText) == 380) ? 1 : -1];

GameStartupText g_gameStartupText = {
    "Ignition version %.2f initiated\n",
    "Cannot set graphics mode.\n",
    {
        "Could not get a font handle (%d).\n",
        "fonts\\small.lft",
        "fonts\\mini.lft",
        "baltazar\\data\\bluegrey.lft",
        "baltazar\\data\\red_grey.lft",
        "baltazar\\data\\bluelite.lft",
        "baltazar\\data\\bluedark.lft",
        "baltazar\\data\\red_lite.lft",
        "baltazar\\data\\red_dark.lft",
        "Error while loading SYS.COL\n",
        "SYS.COL",
        "Error while loading N_SYSG_2.PIC\n",
        "n_Sysg_2.pic",
        "Error while loading N_SYSGFX.PIC\n",
        "n_Sysgfx.pic"
    }
};

typedef char Resources_Pointer32[(sizeof(void *) == 4) ? 1 : -1];
typedef char Resources_FontStride[(sizeof(FontSlot) == 1600) ? 1 : -1];
typedef char Resources_ProportionalOffset[(offsetof(FontSlot, is_proportional) == 12) ? 1 : -1];
typedef char Resources_SpacingOffset[(offsetof(FontSlot, extra_spacing) == 16) ? 1 : -1];

/*
 * @original Game_InitFonts (IGN_WIN.EXE @ 0x00418130, original source unknown)
 * @fidelity EXACT
 */
void Game_InitFonts(void)
{
    void *loaded;
    char palette_name[52];
    int i;

    loaded = File_LoadToMemory(g_systemFontText.pictureFile);
    g_pSysGfxPic = loaded;
    if (loaded == NULL) {
        Log_Printf(g_systemFontText.pictureError);
        exit(1);
    }
    loaded = File_LoadToMemory(g_systemFontText.secondPictureFile);
    g_pSysG2Pic = loaded;
    if (loaded == NULL) {
        Log_Printf(g_systemFontText.secondPictureError);
        exit(1);
    }
    sprintf(palette_name, g_systemFontText.paletteFile);
    loaded = File_LoadToMemory(palette_name);
    g_pSysCol = loaded;
    if (loaded == NULL) {
        Log_Printf(g_systemFontText.paletteError);
        exit(1);
    }

    g_SystemFonts[0] = Font_Load(g_systemFontText.redDarkFont, 0);
    g_SystemFonts[1] = Font_Load(g_systemFontText.redLightFont, 0);
    g_SystemFonts[2] = Font_Load(g_systemFontText.blueDarkFont, 0);
    g_SystemFonts[3] = Font_Load(g_systemFontText.blueLightFont, 0);
    g_SystemFonts[4] = Font_Load(g_systemFontText.redGreyFont, 0);
    g_SystemFonts[5] = Font_Load(g_systemFontText.blueGreyFont, 0);
    g_SystemFonts[6] = Font_Load(g_systemFontText.miniFont, 0);
    g_SystemFonts[7] = Font_Load(g_systemFontText.smallFont, 0);

    for (i = 0; i < 8; i++) {
        uint32_t slot_offset;
        int font_id;
        font_id = g_SystemFonts[i];
        /* Preserve 32-bit wrapped addressing and stores before the -1 test. */
        slot_offset = (uint32_t)font_id * sizeof(FontSlot);
        *(volatile int32_t *)((uint8_t *)&g_fonts[0].is_proportional + slot_offset) = 1;
        *(volatile int32_t *)((uint8_t *)&g_fonts[0].extra_spacing + slot_offset) = 1;
        if (font_id == -1) {
            /* Authentic first format argument is existing diagnostic storage. */
            Log_Printf(g_gameErrorMessage, g_systemFontText.fontHandleError, i);
            g_gameGraphicsInitErrorFlag = 1;
            exit(-1);
        }
    }
}
