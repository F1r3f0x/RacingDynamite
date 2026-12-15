"""Inspect the real mixer initializer with deterministic heap responses."""
from hashlib import sha256

import pefile
from unicorn import (Uc, UcError, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_MEM_READ,
                     UC_HOOK_MEM_WRITE, UC_HOOK_MEM_INVALID, UC_HOOK_INTR)
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESP
from port_records import read_rows
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, read_word, row, words
from windows_tracking import load_target

ENTRY = 0x465df0
ALLOC, FREE, BUILD = 0x469400, 0x4693b0, 0x466030
CONFIG, MIXER = 0x63c670, 0x5203d0
VOLUME, SCRATCH = 0x760124, 0x780101
CALLS = {'_malloc': ALLOC, '_free': FREE, '_Audio_BuildMixerVolumeTable': BUILD}
DATA = {
    '_g_mixerRightClearFlag': MIXER, '_g_mixerSamplesPerTick': MIXER + 4,
    '_g_mixerChannels': MIXER + 8, '_g_mixerMonoOrLeftBuffer': MIXER + 12,
    '_g_mixerSurroundBuffer': MIXER + 16, '_g_mixerVolumeTableRaw': MIXER + 20,
    '_g_mixerStepDivisor': MIXER + 24, '_g_mixerSurroundClearFlag': MIXER + 28,
    '_g_mixerFormatFlags': MIXER + 32, '_g_mixerMaxVoices': MIXER + 36,
    '_g_mixerBinding': MIXER + 40, '_g_mixerOutputBufferBytes': MIXER + 52,
    '_g_mixerBitsPerSample': MIXER + 56, '_g_mixerScratchRaw': MIXER + 60,
    '_g_mixerLeftClearFlag': MIXER + 64, '_g_mixerRightBuffer': MIXER + 68,
    '_g_mixerConfigMaxVoices': CONFIG, '_g_mixerConfigChannels': CONFIG + 2,
    '_g_mixerConfigSampleRate': CONFIG + 4, '_g_mixerConfigBitsPerSample': CONFIG + 8,
    '_g_mixerConfigFlags': CONFIG + 12, '_g_mixerConfigSamplesPerTick': CONFIG + 16,
    '_g_mixerConfigOutputBufferBytes': CONFIG + 20,
}
CASES = [{}, {'voices': -1}, {'voices': 1}, {'voices': 2}, {'voices': 256}, {'voices': 257},
         {'fail': 1}, {'fail': 2}, {'live_raw': True, 'fail': 2}, {'live_tick': 7},
         {'tick': 0}, {'rate': 0x800000, 'tick': -1}, {'tick': -1}, {'channels': -1},
         {'rate': -32000, 'flags': 0x1000aa}, {'second_read': 0}, {'voice_live': True},
         {'copy_tick': -1, 'second_read': 8}, {'base': 0xfffffff0}]


def observe(image, image_size, body, case):
    e = Uc(UC_ARCH_X86, UC_MODE_32)
    e.mem_map(BASE, image_size)
    e.mem_write(BASE, image)
    e.mem_map(STACK & ~4095, 4096)
    if body:
        e.mem_map(CANDIDATE, 4096)
        e.mem_write(CANDIDATE, body)
    e.reg_write(UC_X86_REG_ESP, STACK)
    e.reg_write(UC_X86_REG_EFLAGS, 0x202)
    e.mem_write(STACK, words(STOP))
    for reg, value in zip(PRESERVED, VALUES):
        e.reg_write(reg, value)
    e.mem_write(MIXER, b'\xcd' * 72)
    e.mem_write(CONFIG, words(((case.get('channels', 2) & 65535) << 16) | (case.get('voices', 8) & 65535),
                              case.get('rate', 22050), 16, case.get('flags', 0x12340001),
                              case.get('copy_tick', case.get('tick', 220)), 0xc34))
    trace, faults = [], []
    calls = 0
    pending = None
    max_reads = 0
    tick_reads = 0

    def service(uc, address, _length, _data):
        nonlocal calls
        parameter = read_word(uc, uc.reg_read(UC_X86_REG_ESP) + 4)
        result = 0xaa55aa55
        if address == ALLOC:
            calls += 1
            result = 0 if calls == case.get('fail') else case.get('base', VOLUME) if calls == 1 else SCRATCH
            if calls == 2 and 'live_tick' in case:
                uc.mem_write(MIXER + 4, words(case['live_tick']))
        if address == BUILD and case.get('live_raw'):
            uc.mem_write(MIXER + 20, words(0xaa55ccdd))
        trace.append(('call', address, parameter, result))
        uc.reg_write(UC_X86_REG_EAX, result)

    def apply_pending(uc, _address, _length, _data):
        nonlocal pending
        if pending is not None:
            address, bits = pending
            uc.mem_write(address, bits)
            pending = None

    def access(uc, _kind, address, length, value, op):
        nonlocal max_reads, tick_reads, pending
        if not (MIXER <= address < MIXER + 72 or CONFIG <= address < CONFIG + 24):
            return
        if op == 'read':
            value = int.from_bytes(uc.mem_read(address, length), 'little')
        trace.append((op, address, length, value))
        if op == 'read' and address == CONFIG + 16:
            tick_reads += 1
            if tick_reads == 1 and 'second_read' in case:
                pending = address, words(case['second_read'])
        if op == 'read' and address == CONFIG:
            max_reads += 1
            if max_reads == 2 and case.get('voice_live'):
                pending = address, b'\x00\x00'

    def invalid(_uc, kind, address, length, _value, _data):
        faults.append(('memory', kind, address, length))
        return False

    def interrupt(uc, vector, _data):
        faults.append(('cpu', vector))
        uc.emu_stop()

    for address in CALLS.values():
        e.mem_write(address, b'\xc3')
        e.hook_add(UC_HOOK_CODE, service, begin=address, end=address)
    if 'second_read' in case or case.get('voice_live'):
        e.hook_add(UC_HOOK_CODE, apply_pending)
    e.hook_add(UC_HOOK_MEM_READ, access, 'read')
    e.hook_add(UC_HOOK_MEM_WRITE, access, 'write')
    e.hook_add(UC_HOOK_INTR, interrupt)
    e.hook_add(UC_HOOK_MEM_INVALID, invalid)
    try:
        e.emu_start(CANDIDATE if body else ENTRY, STOP, count=20000)
    except UcError:
        if not faults:
            raise
    done = e.reg_read(UC_X86_REG_EIP) == STOP
    if done:
        assert e.reg_read(UC_X86_REG_ESP) == STACK + 4
        assert tuple(e.reg_read(reg) for reg in PRESERVED) == VALUES
    elif not faults:
        raise ValueError('Unexpected nonreturn')
    return dict(result=e.reg_read(UC_X86_REG_EAX) if done else None, faults=faults,
                state=e.mem_read(MIXER, 72).hex(), configs=e.mem_read(CONFIG, 24).hex()), trace



class Oracle:
    def __init__(self, root):
        self.target, original = load_target(root)
        pe = pefile.PE(data=original)
        self.image = pe.get_memory_mapped_image()
        self.size = pe.OPTIONAL_HEADER.SizeOfImage
        tracked = {r['rva']: r for r in read_rows(root / 'tracking/baseline.jsonl')}
        record = tracked[ENTRY - BASE]
        assert record['symbol'] == 'Audio_InitMixerBuffers'
        extent = record['ranges'][0]['byte_size']
        assert sha256(pe.get_data(ENTRY - BASE, extent)).hexdigest() == record['original_sha256']
        caller = tracked[0x577a0]
        code = pe.get_data(caller['rva'], caller['ranges'][0]['byte_size'])
        assert sha256(code).hexdigest() == caller['original_sha256']
        [site] = [offset for offset in range(len(code) - 4) if code[offset] == 0xe8 and
                  BASE + caller['rva'] + offset + 5 +
                  int.from_bytes(code[offset + 1:offset + 5], 'little', signed=True) == ENTRY]
        assert site < len(code)

    def compare(self, bodies):
        def capture(case, body):
            final, accesses = observe(self.image, self.size, body, case)
            return dict(final=final, accesses=accesses)

        return [row(str(case), capture(case, None), {name: capture(case, body) for name, body in bodies.items()})
                for case in CASES]
