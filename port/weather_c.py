"""Select weather routines and static geometry from the Win32 race.c owner."""
from pathlib import Path
import sys

FUNCTIONS = ('Race_FadePalette', 'Race_UpdatePointParticleType2', 'Race_UpdatePaletteParticleType6')


def generate(source):
    lines = source.read_text().splitlines()
    yield '#include "weather_adapter.h"'
    for prefix in ('const volatile double g_racePointParticleScale ',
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


if __name__ == '__main__':
    Path(sys.argv[2]).write_text('\n'.join(generate(Path(sys.argv[1]))) + '\n')
