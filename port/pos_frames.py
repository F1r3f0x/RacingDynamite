"""Use the original cyclic POS arithmetic on validated, decoded Linux streams."""
from pathlib import Path
from textwrap import dedent, indent
import sys

FUNCTIONS = ('PosAnim_PrepareKeyframes', 'PosAnim_UpdatePlayback')


def generate(source):
    prepare, play = source.split('void PosAnim_UpdatePlayback(void)')
    message = next(line for line in prepare.splitlines() if line.startswith('char g_posAnimateMoveError'))
    prepare = prepare[prepare.index('        x = frame[0];'):prepare.index('\n    }\n}')]
    prepare = prepare.replace('track[0]', 'count').replace('frame += 6', '++frame')
    play = play[play.index('        cursor = track[1];'):play.index('\n    }\n}')]
    play = play.replace('track[0]', 'count').replace('track[1]', '(*current)')
    play = play.replace('(volatile uint32_t *)((uintptr_t)track + 8u + cursor * 24u)', 'frames + cursor')
    play = play.replace('        object = g_posAnimatedDescriptors + i;\n', '')
    play = play.replace('g_posAnimatedDescriptors[i].', '').replace('object->', '')
    play = play.replace('Lisa_UpdateObjectSpatialGrid(g_posAnimatedDescriptors + i)', 'move(context)')
    play = play.replace('Log_Printf(', 'log_error(')
    for i, axis in enumerate('xyz'):
        prepare = prepare.replace(f'frame[{i}]', f'frame->pos_{axis}')
        prepare = prepare.replace(f'frame[{i+6}]', f'(frame + 1)->pos_{axis}')
        play = play.replace(f'frame[{i}]', f'frame->pos_{axis}')
        play = play.replace(f'frame[{i+3}]', f'frame->rot_{axis}')
        for field in ('position', 'parameter'):
            play = play.replace(f'{field}_{axis}', f'{field}[{i}]')
    return f"""#include <rd/core/formats/pos_frames.h>
static const {message}

void rd_pos_prepare(RdPosKeyframe *frame, int32_t count)
{{
    uint32_t x, y, z;
    int32_t j;
    if (count <= 0) return;
{indent(dedent(prepare), '    ')}
}}

void rd_pos_step(const RdPosKeyframe *frames, int32_t count, int32_t *current,
                 int32_t position[3], int32_t parameter[3], void *context,
                 int (*move)(void *), void (*log_error)(const char *))
{{
    const RdPosKeyframe *frame;
    int32_t cursor, angle;
    uint32_t delta;
{indent(dedent(play), '    ')}
}}
"""


if __name__ == '__main__':
    Path(sys.argv[2]).write_text(generate(Path(sys.argv[1]).read_text()))
