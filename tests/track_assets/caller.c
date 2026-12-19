#include "platform.h"
#include "mem.h"
#include "race.h"
#include "log.h"
#include <direct.h>
#include <stdio.h>
#include <stdlib.h>

extern char * volatile g_raceSettingsFilename494AD8;
static unsigned char settings[0x1bb] = {0};

static int save(const char *path, const void *bytes, unsigned size)
{
    FILE *file = fopen(path, "wb");
    if (!file) return 0;
    return fwrite(bytes, 1, size, file) == size && fclose(file) == 0;
}

/* The missing PIC ends stage one after two real binary reads. */
static void inspect_assets(void)
{
    if (!g_pTrackCOL || !g_pShadeTable5DFE64 ||
        g_pTrackCOL[0] != 19 || g_pTrackCOL[2] != 23 ||
        g_pShadeTable5DFE64[0] != 41 || g_pShadeTable5DFE64[1] != 42)
        ExitProcess(46);
    if (g_variable494980 != 0x344 + 5 + 0x10000 ||
        ((uintptr_t)g_pShadeTable5DFE64 & 0xffff))
        ExitProcess(47);
    ExitProcess(0);
}

int main(void)
{
    static unsigned char col[] = {19, 21, 23}, pan[] = {41, 42};
    settings[8] = 1;
    g_raceSettingsFilename494AD8 = "track.bin";
    g_variable494980 = 0;
    g_logEchoToStdout = 1;
    if (!Mem_InitPools() || !Log_Init() || _mkdir("LEVELS") || _mkdir("LEVELS/Canada") ||
        !save("track.bin", settings, sizeof(settings)) ||
        !save("LEVELS/Canada/CANADA.COL", col, sizeof(col)) ||
        !save("LEVELS/Canada/CANADA.PAN", pan, sizeof(pan)) || atexit(inspect_assets))
        return 45;
    Race_LoadStage1();
    ExitProcess(48);
    return 48;
}
