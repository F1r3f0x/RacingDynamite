"""Compile the original race pause layout and translations against native drawing commands."""
from pathlib import Path
import sys

FUNCTIONS = ('Race_DrawPauseMenu', 'Race_DrawConfirmDialog')


def generate(source):
    lines = source.read_text().splitlines()
    yield '#include "pause_adapter.h"'
    for name in ('g_pauseMenuStrings', 'g_restartConfirmStrings', 'g_quitConfirmStrings'):
        start, = (i for i, line in enumerate(lines) if line.startswith(f'char {name}['))
        end = next(i for i in range(start, len(lines)) if lines[i].startswith('};'))
        yield 'static const ' + '\n'.join(lines[start:end + 1])
    for name in FUNCTIONS:
        start = lines.index(f'void {name}(void)') if f'void {name}(void)' in lines else lines.index(f'void {name}(void) {{')
        end = lines.index('}', start)
        body = '\n'.join(lines[start:end + 1])
        if body.count('{') != body.count('}'):
            raise ValueError(name)
        yield f'#line {start + 1} "decomp/src/race.c"'
        yield body


if __name__ == '__main__':
    Path(sys.argv[2]).write_text('\n'.join(generate(Path(sys.argv[1]))) + '\n')
