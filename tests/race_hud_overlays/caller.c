#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <io.h>
#include <fcntl.h>
#include <sys/stat.h>
#include "race_hud_load.h"
#include "race.h"
#include "mem.h"

int main(void)
{
    static const char *names[8] = {
        "s_pangfx.pic", "n_pangfx.pic", "h_pan1.pic", "h_pan2.pic",
        "s_signs.pic", "n_signs.pic", "h_signs.pic", "pokal.pic"
    };
    int i;

    for (i = 0; i < 8; ++i) {
        int fd = _open(names[i], _O_CREAT | _O_TRUNC | _O_WRONLY | _O_BINARY, _S_IREAD | _S_IWRITE);
        if (fd < 0) return 10;
        _write(fd, "ABCD", 4);
        _close(fd);
    }

    Mem_InitPools();
    Mem_InitHandles();
    g_variable55307C = Mem_CreatePool("HUD fixture");
    if (g_variable55307C != 1) return 11;
    RACE_LIVE_ALLOCATION_BYTES = 0;
    g_raceHudAssetSourceA = 0;
    g_raceHudAlternateSource = 0;

    Race_LoadHudOverlays();
    if (!g_raceHudAlternateSource) return 86;
    if (g_raceHudAlternateSource == g_raceHudAssetSourceA) return 86;
    if (RACE_LIVE_ALLOCATION_BYTES != 32) return 87;
    return 0;
}
