#include "platform.h"
#include "mem.h"
#include "race.h"
#include "log.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern char * volatile g_raceSettingsFilename494AD8;
extern int32_t g_cdTrackCount;
static unsigned char settings[0x1bb];

/* Missing track assets terminate the real stage-one caller after settings. */
static void inspect_settings(void)
{
    const unsigned char *p = g_pGamePlayers;
    if (!p || strcmp((const char *)p + 60, "Pilot") ||
        strcmp((const char *)p + 76 + 60, "Copilot") ||
        p[28] != 22 || p[29] != 11 || p[76 + 28] != 44 || p[76 + 29] != 33 ||
        g_raceFallbackOrder[0] != 7 || g_raceOrderingModeFlag553068 != 1)
        ExitProcess(46);
    ExitProcess(g_CurrentCdTrackNumber == 1 ? 0 : 47);
}

int main(void)
{
    FILE *file;
    settings[4] = 1;
    settings[8] = 2;
    settings[12] = 3;
    settings[16] = 1;
    strcpy((char *)settings + 0x6c, "Pilot");
    strcpy((char *)settings + 0x7b, "Copilot");
    memset(settings + 0xf7, 0xff, 4);
    settings[0x133] = 7;
    settings[0x153] = 2;
    settings[0x163] = 1;
    settings[0x17f] = 11;
    settings[0x180] = 22;
    settings[0x187] = 33;
    settings[0x188] = 44;
    g_cdTrackCount = 0;
    g_raceSettingsFilename494AD8 = "settings.bin";
    g_logEchoToStdout = 1;
    file = fopen(g_raceSettingsFilename494AD8, "wb");
    if (!file || fwrite(settings, 1, sizeof(settings), file) != sizeof(settings) ||
        fclose(file) || !Mem_InitPools() || !Log_Init() || atexit(inspect_settings))
        return 45;
    Race_LoadStage1();
    ExitProcess(48);
    return 48;
}
