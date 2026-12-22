"""Compile the menu CDP reader with bounded buffers and native pointers."""
from pathlib import Path
import re
import sys

FUNCTIONS = ('Menu_CdpOpenFile', 'Cdp_DecompressRLE', 'Menu_CdpDecodeFrame')


def generate(menu, metadata):
    def function(name):
        start = menu.index('int32_t ' + name + '(', menu.index('@original ' + name + ' '))
        return menu[start:menu.index('\n}', start) + 2]

    # Preserve the original dispatch data as offsets, without x86 code pointers.
    table = metadata[metadata.index('#define CDP_LITERAL2'):metadata.index('\n};') + 3]
    table = table.replace('const volatile uint8_t * volatile', 'static const uint8_t')
    opening, rle, frame = map(function, FUNCTIONS)
    opening = opening.replace('stream->is_open = 0;', '''stream->is_open = 0;
    if (!file || stream->end - file < 784) return 0;''')
    opening = re.sub(r'\*\(const volatile (u?int16_t) \*\)\(file \+ (\d+)\)',
                     r'(\1)read_word(file + \2)', opening)
    opening = opening.replace('(uint8_t *)file', '(const uint8_t *)file')
    rle = rle.replace('int32_t Cdp_DecompressRLE', 'static int32_t Cdp_DecompressRLE')
    rle = rle.replace('volatile uint8_t *destination;', 'size_t destination = 0;')
    rle = rle.replace('    g_menuCdpDecodeStream = stream;', '')
    rle = rle.replace('    destination = stream->pixel_buffer;', '')
    rle = rle.replace('        opcode = *source++;', '''        if (source == stream->end) goto truncated;
        opcode = *source++;''')
    rle = rle.replace('(uintptr_t)g_menuCdpDispatchTable[opcode] - (uintptr_t)Cdp_DecompressRLE;',
                      '''g_menuCdpDispatchTable[opcode];
        size_t needed = command == RepeatWord ? 3 :
            command == RepeatByte || command == SkipWord ? 2 :
            command == Escape || command == SkipByte ? 1 : 0;
        if ((size_t)(stream->end - source) < needed) goto truncated;''')
    rle = rle.replace('*(const volatile uint16_t *)source', 'read_word(source)')
    # Keep clipping even for an empty output span. Always consume escaped input.
    rle = re.sub(r'\*destination\+\+ = (.*?);', r'emit(stream, &destination, \1);', rle)
    rle = re.sub(r'destination \+= (.*?);', r'skip(stream, &destination, \1);', rle)
    rle = rle[:rle.index('    /* Pixel writes')] + rle[rle.index('    stream->cur_frame_ptr ='):]
    rle = rle.replace('(uint8_t *)source', '(const uint8_t *)source')
    rle = rle[:-1] + '''
truncated:
    stream->cur_frame_ptr = (const uint8_t *)source;
    stream->is_open = 0;
    return -1;
}'''
    return '''#include <rd/core/formats/cdp.h>
#define CDP_TARGET(n) (n)
''' + table + '''

static uint16_t read_word(const volatile uint8_t *p) {
    return (uint16_t)(p[0] | (p[1] << 8));
}

static void emit(volatile MenuCdpStream *s, size_t *pos, uint8_t value) {
    if (*pos < s->capacity) s->pixel_buffer[(*pos)++] = value;
}

static void skip(volatile MenuCdpStream *s, size_t *pos, size_t count) {
    *pos = count > s->capacity - *pos ? s->capacity : *pos + count;
}

''' + '\n\n'.join((opening, rle, frame)) + '\n'


if __name__ == '__main__':
    menu, metadata, output = map(Path, sys.argv[1:])
    output.write_text(generate(menu.read_text(), metadata.read_text()))
