"""Share the display shortcuts from Input_ProcessRaceHotkeys."""
from pathlib import Path
import sys


def generate(source):
    text = source.read_text()
    start = text.index('  held = Input_ReadHeldNative(0x58);', text.index('void Input_ProcessRaceHotkeys(void)'))
    end = text.index('  held = Input_ReadHeldNative(1);', start)
    # Accumulate the original requests in order. Linux applies the resulting
    # layout once before drawing, including when multiple keys were held.
    return '''#include "race_display.h"
#define Input_ReadHeldNative(scan) keys[scan]
#define g_gameResolutionMode state->resolution
#define g_ScreenSizeSetting state->size
#define g_raceScreenSizeShadow state->shadow
#define g_lastHotkeyScancode state->last
#define saw_key state->saw
#define Screenshot_SaveTGA() (state->capture = 1)
#define Race_ConfigureScreenResolution() (++state->resolution_changes)
#define Race_InitGraphicsScene() (++state->viewport_changes)
#define Race_SelectHudLayout() (++state->selections)
#define Race_RebuildHudAssets() (++state->rebuilds)

void rd_display_keys(RdDisplayKeys *state, const uint8_t keys[256], double g_RaceTimer)
{
    const double g_inputHotkeyTimer = -1.0;
    double timer;
    int held;
''' + text[start:end] + '}\n'


if __name__ == '__main__':
    Path(sys.argv[2]).write_text(generate(Path(sys.argv[1])))
