"""Compare complete voice mixes through the game's four-argument public entry."""
import argparse
import json
import struct
from pathlib import Path

from unicorn import UC_HOOK_CODE, UC_HOOK_INTR, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_EBX, UC_X86_REG_ECX,
                               UC_X86_REG_EDX, UC_X86_REG_ESI, UC_X86_REG_EDI, UC_X86_REG_ESP)

from matching_core import Coff
from port_leaf_contract import bind_body, run
from table_init.contract import BASE, CANDIDATE, STOP, OriginalImage, digest, execute, read_word, row, words

SCRATCH = 0x4bb06c
VOICE, BIND, SAMPLE, SOURCE, DEST, TABLE, END = 0x710000, 0x710100, 0x710200, 0x710300, 0x710400, 0x711000, 0x722000
ORIGINAL = (0x465dd0, 0x468ee8, 0x468fde, 0x469035)
SIZES = (28, 246, 87, 190)
HASHES = ('700dda6ee9cd53980897929bca57345ae5f9640e75fb479892c0743032df8164',
          '063375c1dabc4db1b17d090b5f79fdb3fd21cb0b8fbcb33fdd97f4646de710db',
          'fe1828c505f7c27076d9863b11b36149981c1b28362ba58644fb1711423e4986',
          'f798c9dbb7fb90848d6190d307b2ff35de9d67e5997e8b4a5e2e57b8ac76ece3')
SYMBOLS = ('_Audio_MixVoiceIntoBuffer', '_Audio_MixVoiceKernel', '_Audio_MixVoiceChunk', '_Audio_MixSampleRow')
LABELS = ('buffer', 'kernel', 'chunk', 'row')
SITES = (0x4671b9, 0x465de3, 0x468f8c, 0x46901e)
LIST_SHA = '87a2693cb4d54096f38794849085a9aee6568f8eab73e34e727a609a2e8f286b'


class VoiceMixOracle(OriginalImage):
    def __init__(self, root, owner, index):
        super().__init__(root, ORIGINAL[index], SIZES[index], HASHES[index],
                         ORIGINAL[index - 1] if index else 0x467180, SITES[index],
                         SIZES[index - 1] if index else 189, HASHES[index - 1] if index else LIST_SHA)
        assert self.image[SCRATCH - BASE:SCRATCH - BASE + 32] == bytes(32)
        assert self.image[0x1203f8:0x120404] == bytes(12)
        for entry, size, sha in zip(ORIGINAL, SIZES, HASHES):
            assert digest(self.image[entry - BASE:entry - BASE + size]) == sha
        displacement, = struct.unpack_from('<i', self.image, 0x68f9c)
        assert self.image[0x68f9b] == 0xe8 and 0x468fa0 + displacement == ORIGINAL[2]
        self.index = index
        self.entries = [CANDIDATE + 1024 * i for i in range(4)]
        self.targets, self.bindings = self.references(index)
        self.bodies = {i: bind_body(owner.function(name), self.entries[i], *self.references(i))
                       for i, name in enumerate(SYMBOLS) if i != index}
        self.table = bytes((i * 19 + i // 7 + 33) & 255 for i in range(65536 + 512))

    def references(self, i):
        calls = {SYMBOLS[i + 1]: self.entries[i + 1]} if i < 3 else {}
        data = {'_g_mixerVoiceScratch': SCRATCH} if i else {}
        return calls, data

    def observe(self, code, mode, count=5, frequency=22050, rate=22050, phase=0,
                loops=0, volume=1, start=0, master=0x10000):
        output = {'source': SOURCE + 1, 'table': TABLE + 2, 'unaligned': DEST + 1,
                  'bad-dest': END - 4, 'tail': END - 1, 'scratch': SCRATCH + 20}.get(mode, DEST)
        source = END - 3 if mode == 'bad-source' else SOURCE
        table = END if mode == 'bad-table' else TABLE + 127 if mode == 'misaligned' else TABLE
        length = {'stop': 5, 'past': -1, 'wide': 0x7fffffff, 'empty': 0}.get(mode, 15)
        sample = END if mode == 'bad-sample' else SAMPLE
        voice = END if mode == 'bad-voice' else VOICE
        binding = END if mode == 'bad-binding' else BIND
        args = (voice, output, count, binding)
        e = self.mapped(args, b'\xcc' if code is not None else None)
        if code is not None:
            for i, address in enumerate(self.entries):
                body = code if i == self.index else self.bodies[i]
                assert len(body) < 1024
                e.mem_write(address, body)
        e.mem_map(VOICE, END - VOICE)
        e.mem_write(SCRATCH, b'\xcc' * 32)
        e.mem_write(VOICE, words(sample, start, phase, volume, frequency, loops, 11, 22, 0))
        e.mem_write(SAMPLE, words(source, length, 1, 3))
        e.mem_write(BIND, words(table, rate, master))
        e.mem_write(TABLE, self.table)
        e.mem_write(source, bytes(range(32))[:END - source])
        e.mem_write(DEST, b'\xff' * 48)
        trace, interrupts = [], []

        def access(uc, kind, address, size, value, op):
            if op == 'r':
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            trace.append((op, address, size, value & 0xffffffff))
            if mode == 'step' and op == 'w' and address == DEST:
                uc.mem_write(SCRATCH + 20, words(0, 0x80000000))
            if mode == 'reload' and op == 'w' and address == DEST:
                uc.mem_write(SCRATCH + 28, words(SOURCE + 1))

        def child(uc, pc, size, i):
            # Each private call uses the same logical values. Row publishes
            # its position and phase to the C cursor in place of ESI/EDX.
            if code is None:
                registers = {1: (UC_X86_REG_ESI, UC_X86_REG_EBX, UC_X86_REG_EAX, UC_X86_REG_EDI),
                             2: (UC_X86_REG_ESI, UC_X86_REG_EDI, UC_X86_REG_EAX),
                             3: (UC_X86_REG_ESI, UC_X86_REG_EDI, UC_X86_REG_ECX, UC_X86_REG_EBX, UC_X86_REG_EDX)}
                values = [uc.reg_read(reg) for reg in registers[i]]
            else:
                address = uc.reg_read(UC_X86_REG_ESP) + 4
                if i == 3:
                    address = read_word(uc, address)
                n = (0, 4, 3, 5)[i]
                values = struct.unpack('<' + 'I' * n, uc.mem_read(address, n * 4))
            trace.append(('call', i, *values))

        def interrupt(uc, number, data):
            interrupts.append(number)
            uc.emu_stop()

        for i in range(1, 4):
            pc = ORIGINAL[i] if code is None else self.entries[i]
            e.hook_add(UC_HOOK_CODE, child, i, begin=pc, end=pc)
        for begin, end in ((SCRATCH, SCRATCH + 31), (VOICE, END - 1)):
            e.hook_add(UC_HOOK_MEM_READ, access, 'r', begin=begin, end=end)
            e.hook_add(UC_HOOK_MEM_WRITE, access, 'w', begin=begin, end=end)
        entry = ORIGINAL[0] if code is None else CANDIDATE
        if mode in ('divide', 'past', 'wide'):
            e.hook_add(UC_HOOK_INTR, interrupt)
            e.emu_start(entry, STOP, count=50000)
            assert interrupts == [0], (mode, args, frequency, rate, trace[-6:])
            faults = interrupts
        else:
            faults = execute(e, entry, args)
        if code is None:
            assert bool(faults) == (mode.startswith('bad-') or mode in ('divide', 'past', 'wide', 'tail', 'scratch')), (mode, count, frequency, rate, phase, loops, faults, trace[-5:])
            if mode == 'normal' and frequency == rate and not phase and not loops and 0 <= count <= 15:
                assert read_word(e, VOICE + 4) == count, (mode, count, trace[-6:])
                assert read_word(e, VOICE + 8) == 0, (mode, count, trace[-6:])
            if mode == 'exact-wrap':
                assert read_word(e, VOICE + 4) == 1 and not read_word(e, VOICE + 20)
                assert read_word(e, SCRATCH + 4) == DEST + 8
            if mode == 'nibble':
                assert read_word(e, VOICE + 4) == 68
            if mode == 'resume' and count == -2147483647:
                assert read_word(e, VOICE + 4) == (start + 1) & 0xffffffff, (start, read_word(e, VOICE + 4), trace[-10:])
            if mode == 'stop':
                assert read_word(e, VOICE + 16) == 0
            if mode == 'carry':
                assert read_word(e, DEST) == (read_word(e, TABLE) - 1) & 0xffffffff
            if mode in ('normal', 'resume', 'gain', 'unsigned', 'nibble', 'shift'):
                fixed = ((frequency & 0xffffffff) << 32) // (rate & 0xffffffff)
                assert read_word(e, SCRATCH + 20) == fixed >> 32
                assert read_word(e, SCRATCH + 24) == fixed & 0xfffffff0
        return dict(final=dict(memory=digest(e.mem_read(VOICE, END - VOICE)),
                               scratch=bytes(e.mem_read(SCRATCH, 32)).hex(),
                               position=read_word(e, VOICE + 4), phase=read_word(e, VOICE + 8),
                               output=bytes(e.mem_read(DEST, 32)).hex(), faults=faults), accesses=trace)

    def compare(self, variants):
        cases = [(mode,) for mode in ('normal', 'stop', 'empty', 'source', 'table', 'step', 'reload', 'scratch',
                                       'misaligned', 'unaligned', 'bad-voice', 'bad-binding', 'bad-sample',
                                       'bad-source', 'bad-table', 'bad-dest')]
        cases += [('tail', 1), ('carry', 2), ('past', 5, 11025), ('wide', 4, 1), ('divide', 5, 1, 0),
                  ('divide', 5, 0), ('divide', 5, 16, 1), ('divide', 5, 1, -1)]
        cases += [('normal', n, frequency, 22050, phase, loops) for n in (-2**31, -2, -1, 0, 1, 2, 4, 7, 15, 21)
                  for frequency, phase in ((22050, 0), (11025, 0x80000000), (33333, 0x12345678),
                                           (44100, 0), (4410, 0xfffffff0)) for loops in (0, 2)]
        cases += [('volume', 5, 22050, 22050, 0, 0, volume) for volume in (-1, -32768, 511, 512, 65535, 65536)]
        cases += [('resume', count, 44100, 48000, 0xfffffff5, loops, 32521, start, 43667)
                  for count in (-2147483647, 1, 3, 8, 17)
                  for start, loops in ((-1, 0), (3, 2), (14, 0))]
        cases += [('gain', 4, 11025, 22050, 0, 0, volume, 0, master)
                  for volume in (0, -2, 0x9000, 0x10000, 0x7fffffff)
                  for master in (0, -1, 0x30303)]
        cases += [('nibble', 4, 17, 1), ('unsigned', 5, -2, -1), ('shift', 3, 33, 2),
                  ('negative-loop', 9, 22050, 22050, 0, -1), ('exact-wrap', 4, 1, 1, 0, 1)]
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {k: self.observe(body, *args) for k, body in variants.items()}) for args in cases]


def run_mix(root, index):
    # Relocate the production siblings alongside the selected independent
    # body or its mutation. Every emulated run starts at the public wrapper.
    parser = argparse.ArgumentParser(add_help=False)
    parser.add_argument('--production-link', type=Path, required=True)
    args, _ = parser.parse_known_args()
    report = json.loads(args.production_link.read_bytes())
    obj = Path(report['image']).parent / 'audio_voice_mixer.obj'
    data = obj.read_bytes()
    assert digest(data) == report['artifact_hashes'][str(obj)]
    oracle = VoiceMixOracle(root, Coff(data), index)
    owner = 'decomp/src/audio_voice_mixer.c'
    mutations = (
        ('Audio_MixVoiceKernel(voice, out_buf, sample_count, binding);', 'sample_count', '0'),
        ('g_mixerVoiceScratch.requested_count = count;', 'count;', '0;'),
        ('row.count = g_mixerVoiceScratch.chunk_count;', 'g_mixerVoiceScratch.chunk_count', '0'),
        ('*out++ = prior + pair;', '+ pair', '- pair'),
    )
    run('audio-mix-' + LABELS[index] + '-v1', owner, owner if index else 'decomp/src/audio.c',
        SYMBOLS[index - 1] if index else '_Audio_ProcessVoiceList',
        root / 'tests/audio_mixer/caller.c', oracle, {'negative': mutations[index]},
        emulated_entry=oracle.entries[index], targets=oracle.targets, data_targets=oracle.bindings)
