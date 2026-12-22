"""Select weather routines and static geometry from the Win32 race.c owner."""
from pathlib import Path
import sys

FUNCTIONS = ('Race_FadePalette', 'Race_UpdatePointParticleType2', 'Race_UpdatePaletteParticleType6')


def generate(source):
    lines = source.read_text().splitlines()
    yield '#include "weather_adapter.h"'
    for prefix in ('const volatile double g_racePointParticleScale ',
                   'const volatile double g_raceResolutionRainFactors',
                   'const volatile double g_raceLightning', 'const double g_raceLightningFade['):
        values = [s for s in lines if s.startswith(prefix)]
        if not values:
            raise ValueError(prefix)
        yield from values
    mesh, = (i for i, line in enumerate(lines) if line.startswith('RaceLightningMesh g_raceLightningMesh ='))
    yield from lines[mesh:lines.index('};', mesh) + 1]
    for name in FUNCTIONS:
        first, = (i for i, line in enumerate(lines)
                  if line.startswith(('void ', 'uint8_t *')) and name + '(' in line)
        last = lines.index('}', first)
        body = '\n'.join(lines[first:last + 1])
        if body.count('{') != body.count('}') or '\n{\n' not in body:
            raise ValueError(name)
        yield f'#line {first + 1} "decomp/src/race.c"'
        yield body

    # Preserve the mode-switch conditions and floating-point operation order.
    start = lines.index('        Race_RestorePalette();', lines.index('int32_t Race_ConfigureScreenResolution(void)'))
    stop = lines.index('    }', start)
    yield """
void rd_resolution_palette(uint8_t *out, const uint8_t *colors, int active,
                           int split, int type, int32_t faces)
{
    int32_t mesh[2] = {0, faces};
    int g_WeatherActive[1] = {active};
    int g_IsSplitScreen = split, g_WeatherType = type, views = 1 + split;
    memcpy(track_colors + 8, colors, 768);
#define g_WeatherViewportCount views
#define g_pRainMesh_P2 mesh
#define Race_RestorePalette() memcpy(out, colors, 768)
#define Gfx_SetPaletteNative(rgb) memcpy(out, (rgb), 768)
"""
    yield f'#line {start + 1} "decomp/src/race.c"'
    yield from lines[start:stop]
    yield """
#undef Gfx_SetPaletteNative
#undef Race_RestorePalette
#undef g_pRainMesh_P2
#undef g_WeatherViewportCount
}
"""


if __name__ == '__main__':
    Path(sys.argv[2]).write_text('\n'.join(generate(Path(sys.argv[1]))) + '\n')
