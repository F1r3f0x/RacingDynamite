/*
 * geputget.c - Native graphics, sprite resources and font operations.
 * Reconstructed native functions target authentic IGN_WIN.EXE. Remaining
 * historical DOS bodies require independent Windows validation; their original
 * annotations retain MAINDOS.EXE provenance. Original Windows compiler/version
 * and full playable build remain unresolved.
 */

#include "geputget.h"
#include <math.h>
#include <ddraw.h>
#include <io.h>
#include <fcntl.h>
extern int g_MemoryAllocated;
#include <string.h>
#include <stdlib.h>


uint8_t *g_pHUDFonts;
int g_hudFontYellowSmall;
int g_hudFontPosSmall;
int g_hudFontSpeedSmall;
int g_hudFontYellow;
int g_hudFontPos;
int g_hudFontSpeed;
int g_hudFontYellowHuge;
int g_hudFontPosHuge;
int g_hudFontSpeedHuge;

uint8_t *g_pSPangfxPic;
uint8_t *g_pNPangfxPic;
uint8_t *g_pHPan1Pic;
uint8_t *g_pHPan2Pic;
uint8_t *g_pSSignsPic;
uint8_t *g_pNSignsPic;
uint8_t *g_pHSignsPic;
uint8_t *g_pPokalPic;

/* External subsystem helpers */
extern void *Gfx_SpriteOp(void *desc, int op);
extern void Gfx_DrawSprite(void *handle, Point2D *pos, int flags);
extern void *File_LoadToMemory(const char *filename);

/**
 * @original Font_LoadHUDFonts (MAINDOS.EXE @ 0x000240f4, geputget.c)
 * @fidelity EXACT
 */
void Font_LoadHUDFonts(void) {
    char path[64];
    int fd;
    int size;
    
    sprintf(path, "%sIGNITION.FNT", "FONTS\\");
    fd = open(path, O_RDONLY | O_BINARY);
    if (fd < 0) {
        printf("Error while trying to read %s\n", path);
        exit(1);
    }
    size = filelength(fd);
    g_pHUDFonts = (uint8_t *)Mem_Alloc(1, size);
    g_MemoryAllocated += size;
    if (g_pHUDFonts == NULL) {
        exit(1);
    }
    read(fd, g_pHUDFonts, size);
    close(fd);
    
    sprintf(path, "%syellow_s.lft", "FONTS\\");
    g_hudFontYellowSmall = Font_Load(path, 0);
    if (g_hudFontYellowSmall == -1) { exit(-1); }
    
    sprintf(path, "%spos_s.lft", "FONTS\\");
    g_hudFontPosSmall = Font_Load(path, 0);
    if (g_hudFontPosSmall == -1) { exit(-1); }
    
    sprintf(path, "%sspeed_s.lft", "FONTS\\");
    g_hudFontSpeedSmall = Font_Load(path, 0);
    if (g_hudFontSpeedSmall == -1) { exit(-1); }
    
    sprintf(path, "%syellow.lft", "FONTS\\");
    g_hudFontYellow = Font_Load(path, 0);
    if (g_hudFontYellow == -1) { exit(-1); }
    
    sprintf(path, "%spos.lft", "FONTS\\");
    g_hudFontPos = Font_Load(path, 0);
    if (g_hudFontPos == -1) { exit(-1); }
    
    sprintf(path, "%sspeed.lft", "FONTS\\");
    g_hudFontSpeed = Font_Load(path, 0);
    if (g_hudFontSpeed == -1) { exit(-1); }
    
    sprintf(path, "%syellow_h.lft", "FONTS\\");
    g_hudFontYellowHuge = Font_Load(path, 0);
    if (g_hudFontYellowHuge == -1) { exit(-1); }
    
    sprintf(path, "%spos_h.lft", "FONTS\\");
    g_hudFontPosHuge = Font_Load(path, 0);
    if (g_hudFontPosHuge == -1) { exit(-1); }
    
    sprintf(path, "%sspeed_h.lft", "FONTS\\");
    g_hudFontSpeedHuge = Font_Load(path, 0);
    if (g_hudFontSpeedHuge == -1) { exit(-1); }
}

/**
 * @original Track_LoadOverlayGfx (MAINDOS.EXE @ 0x000243e0, geputget.c)
 * @fidelity EXACT
 */
void Track_LoadOverlayGfx(void) {
    int fd;
    int size;

    fd = open("s_pangfx.pic", O_RDONLY | O_BINARY);
    if (fd < 0) { printf("Error\n"); exit(1); }
    size = filelength(fd);
    g_pSPangfxPic = (uint8_t *)Mem_Alloc(1, size);
    g_MemoryAllocated += size;
    if (g_pSPangfxPic == NULL) exit(1);
    read(fd, g_pSPangfxPic, size);
    close(fd);
    
    fd = open("n_pangfx.pic", O_RDONLY | O_BINARY);
    if (fd < 0) { printf("Error\n"); exit(1); }
    size = filelength(fd);
    g_pNPangfxPic = (uint8_t *)Mem_Alloc(1, size);
    g_MemoryAllocated += size;
    if (g_pNPangfxPic == NULL) exit(1);
    read(fd, g_pNPangfxPic, size);
    close(fd);
    
    fd = open("h_pan1.pic", O_RDONLY | O_BINARY);
    if (fd < 0) { printf("Error\n"); exit(1); }
    size = filelength(fd);
    g_pHPan1Pic = (uint8_t *)Mem_Alloc(1, size);
    g_MemoryAllocated += size;
    if (g_pHPan1Pic == NULL) exit(1);
    read(fd, g_pHPan1Pic, size);
    close(fd);
    
    fd = open("h_pan2.pic", O_RDONLY | O_BINARY);
    if (fd < 0) { printf("Error\n"); exit(1); }
    size = filelength(fd);
    g_pHPan2Pic = (uint8_t *)Mem_Alloc(1, size);
    g_MemoryAllocated += size;
    if (g_pHPan2Pic == NULL) exit(1);
    read(fd, g_pHPan2Pic, size);
    close(fd);
    
    fd = open("s_signs.pic", O_RDONLY | O_BINARY);
    if (fd < 0) { printf("Error\n"); exit(1); }
    size = filelength(fd);
    g_pSSignsPic = (uint8_t *)Mem_Alloc(1, size);
    g_MemoryAllocated += size;
    if (g_pSSignsPic == NULL) exit(1);
    read(fd, g_pSSignsPic, size);
    close(fd);
    
    fd = open("n_signs.pic", O_RDONLY | O_BINARY);
    if (fd < 0) { printf("Error\n"); exit(1); }
    size = filelength(fd);
    g_pNSignsPic = (uint8_t *)Mem_Alloc(1, size);
    g_MemoryAllocated += size;
    if (g_pNSignsPic == NULL) exit(1);
    read(fd, g_pNSignsPic, size);
    close(fd);
    
    fd = open("h_signs.pic", O_RDONLY | O_BINARY);
    if (fd < 0) { printf("Error\n"); exit(1); }
    size = filelength(fd);
    g_pHSignsPic = (uint8_t *)Mem_Alloc(1, size);
    g_MemoryAllocated += size;
    if (g_pHSignsPic == NULL) exit(1);
    read(fd, g_pHSignsPic, size);
    close(fd);
    
    fd = open("pokal.pic", O_RDONLY | O_BINARY);
    if (fd < 0) { printf("Error\n"); exit(1); }
    size = filelength(fd);
    g_pPokalPic = (uint8_t *)Mem_Alloc(1, size);
    g_MemoryAllocated += size;
    if (g_pPokalPic == NULL) exit(1);
    read(fd, g_pPokalPic, size);
    close(fd);
}

/* ========================================================================= */
/* Authentic DOS Keyboard Driver Subsystem (MAINDOS.EXE @ 0x559e4 - 0x55dfc) */
/* ========================================================================= */

extern int g_TickInt; /* ds:0xab5dc */

// @original Input_InitKeyTables (MAINDOS.EXE @ 0x55d04, geputget.c)
// @fidelity EXACT
int Input_InitKeyTables(void) {
    int i;
    if (!g_KeyIsrInstalled) {
        for (i = 1; i <= 256; i++) {
            g_KeyRawState[i - 1] = 0;
            g_KeyReleasedFlag[i - 1] = 1;
            g_KeyToggleMask[i - 1] = 0;
        }
        for (i = 1; i <= 512; i++) {
            g_KeyToggleState[i - 1] = 0;
        }
        for (i = 1; i <= 16; i++) {
            g_KeyScancodeRingBuf[i - 1] = 0;
        }
        g_KeyIsrScancodeHead = 0;
        g_KeyIsrInstalled = 1;
    }
    return 1;
}

// @original Input_InitKeyboard (MAINDOS.EXE @ 0x559e4, geputget.c)
// @fidelity EXACT
int Input_InitKeyboard(int initial_delay, int repeat_interval) {
    int i;
    if (g_KeyDriverInstalled == 1) {
        return 0;
    }
    Input_InitKeyTables();
    g_KeyDriverInstalled = 1;
    g_KeyAsciiRingWritePtr = g_KeyAsciiRingBuf;
    memset(g_KeyAsciiRingBuf, 0xFF, sizeof(g_KeyAsciiRingBuf));

    for (i = 0; i < 256; i++) {
        g_KeyJustPressed[i] = 0;
        g_KeyboardState[i] = 0;
        g_KeyPreviousDown[i] = 0;
        g_KeyRepeatTriggered[i] = 0;
        g_KeyRepeatActiveTimer[i] = 0;
    }

    g_KeyRepeatInitialDelay = initial_delay;
    g_KeyRepeatInterval = repeat_interval;
    g_KeyLastPollTick = g_TickInt;
    return 1;
}

// @original Input_ShutdownKeyboard (MAINDOS.EXE @ 0x55a94, geputget.c)
// @fidelity EXACT
int Input_ShutdownKeyboard(void) {
    if (g_KeyDriverInstalled != 0) {
        g_KeyIsrInstalled = 0;
        g_KeyDriverInstalled = 0;
    }
    return 1;
}

// @original Input_SetKeyCallback (MAINDOS.EXE @ 0x55c84, geputget.c)
// @fidelity EXACT
void Input_SetKeyCallback(void (*cb)(int, int)) {
    g_KeyCallback = cb;
    if (g_KeyCallback != NULL) {
        g_KeyCallback(0, 0);
    }
}

// @original Input_GetQueuedKey (MAINDOS.EXE @ 0x55cd0, geputget.c)
// @fidelity EXACT
char *Input_GetQueuedKey(char *query_str) {
    char *match;
    char *p = query_str;
    while (*p != '\0') {
        if (*p >= 'a' && *p <= 'z') {
            *p -= 0x20;
        }
        p++;
    }
    match = strstr(g_KeyAsciiRingBuf, query_str);
    if (match != NULL) {
        memset(g_KeyAsciiRingBuf, 0xFF, sizeof(g_KeyAsciiRingBuf));
    }
    return match;
}
