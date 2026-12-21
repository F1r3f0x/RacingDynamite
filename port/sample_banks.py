"""Compile the audio.c bank hierarchy with native pointers and owned PCM."""
from pathlib import Path
import sys

FUNCTIONS = (
    'Audio_InitSampleBanks', 'Audio_FreeAllSampleBanks', 'Audio_FreeSampleBank',
    'Audio_FreeSampleBankGroup', 'Audio_FreeSampleEntry', 'Audio_GetSample',
    'Audio_StoreSample', 'Audio_InitOrResetSampleBank', 'Audio_InitOrResetSampleGroup',
    'Audio_FreeSampleGroup', 'Audio_FreeSample',
)


def generate(source):
    text = source.read_text()
    bodies = []
    for name in FUNCTIONS:
        start = text.index('\n', text.index('@original ' + name + ' ')) + 1
        start = text.index('*/', start) + 2
        body = text[start:text.index('\n}', start) + 2]
        assert name + '(' in body
        body = body.replace('malloc(0x200U)', 'malloc(128 * sizeof(*bank))')
        body = body.replace('malloc(0x40U)', 'malloc(16 * sizeof(*group))')
        if name == 'Audio_InitOrResetSampleGroup':
            # Only 16 entries belong to a sample group. The original reset
            # path used the parent bank count for this loop.
            body = body.replace('i < 128', 'i < 16')
            body = body.replace('        Audio_InitOrResetSampleBank(bank_index);',
                                '        if (!Audio_InitOrResetSampleBank(bank_index)) return 0;')
        if name == 'Audio_FreeSample':
            body = body.replace('free(sample);', 'delete sample;')
        bodies.append(body)
    return '\n'.join(bodies) + '\n'


if __name__ == '__main__':
    Path(sys.argv[2]).write_text(generate(Path(sys.argv[1])))
