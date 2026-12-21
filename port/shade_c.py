"""Keep the Windows shade traversal with native-width source and destination addresses."""
from pathlib import Path
import sys

FUNCTIONS = ('Race_ShadeBlit',)


def generate(source):
    lines = source.read_text().splitlines()
    first = lines.index('void Race_ShadeBlit(')
    last = lines.index('}', first)
    body = '\n'.join(lines[first:last + 1])
    for old, new in (
        ('uint32_t source_row, destination_row, rows;', 'uintptr_t source_row, destination_row; uint32_t rows;'),
        # Sign extend each wrapped offset before adding it to a native base.
        ('(uint32_t)(uintptr_t)pSrc + (uint32_t)srcTop * srcStride + srcLeft',
         '(uintptr_t)pSrc + (int32_t)((uint32_t)srcTop * srcStride + srcLeft)'),
        ('(uint32_t)(uintptr_t)pDest + (uint32_t)destY * destStride + destX',
         '(uintptr_t)pDest + (int32_t)((uint32_t)destY * destStride + destX)'),
    ):
        if body.count(old) != 1:
            raise ValueError(old)
        body = body.replace(old, new)
    return f'#include "shade_c.h"\n#line {first + 1} "decomp/src/race.c"\n{body}\n'


if __name__ == '__main__':
    Path(sys.argv[2]).write_text(generate(Path(sys.argv[1])))
