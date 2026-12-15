"""Compare both DirectSound initialization paths through deterministic COM interfaces."""
from hashlib import sha256
import struct

import pefile
from unicorn import (Uc, UcError, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_MEM_READ,
                     UC_HOOK_MEM_WRITE, UC_HOOK_MEM_INVALID, UC_HOOK_INTR)
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX, UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESP
from port_records import read_rows
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, read_word, row, words
from windows_tracking import load_target

ENTRY, CREATE_DEVICE = 0x467920, 0x4787a2
DEVICE, PRIMARY, SECONDARY = 0x761000, 0x762000, 0x763000
CREATE_BUFFER, DEVICE_CAPS, COOP, BUFFER_CAPS, PLAY, FORMAT = (0x760000 + x for x in range(0, 96, 16))
STATE, GLOBALS, CURSOR, WINDOW = 0x4bad48, 0x63c614, 0x520418, 0x493738
CALLS = {'_DirectSoundCreate@12': CREATE_DEVICE}
DATA = {
    '_g_dsBitsPerSample': GLOBALS + 0x10, '_g_dsBlockAlign': CURSOR + 0x2c,
    '_g_dsBufferByteSize': CURSOR + 0x30, '_g_dsBytesPerSampleFlag': GLOBALS + 0x1c,
    '_g_dsChannelFlags': GLOBALS + 0x14, '_g_dsInitialized': STATE + 4, '_g_dsIsPlaying': STATE,
    '_g_dsLatencyTicks': GLOBALS + 0x24, '_g_dsLeadBytes': CURSOR, '_g_dsNextWriteOffset': CURSOR + 0x1c,
    '_g_dsObject': GLOBALS, '_g_dsOpaqueMode': GLOBALS + 0x20, '_g_dsPrimaryBuffer': GLOBALS + 0x4c,
    '_g_dsSampleRate': GLOBALS + 0xc, '_g_dsSamplesPerTick': GLOBALS + 0x18,
    '_g_dsSecondaryBuffer': GLOBALS + 0x2c, '_g_dsUsePrimaryOnly': CURSOR + 0x14,
    '_g_nativeSurfaceWindow': WINDOW,
}


def observe(image, image_size, code, case):
    u = Uc(UC_ARCH_X86, UC_MODE_32)
    u.mem_map(BASE, image_size)
    u.mem_write(BASE, image)
    u.mem_map(0x760000, 0x4000)
    u.mem_map(STACK & ~4095, 4096)
    u.mem_write(STACK & ~4095, b'\xad' * 4096)
    u.mem_write(STACK, words(STOP))
    u.reg_write(UC_X86_REG_ESP, STACK)
    u.reg_write(UC_X86_REG_EFLAGS, 0x202)
    for reg, value in zip(PRESERVED, VALUES):
        u.reg_write(reg, value)
    if code:
        u.mem_map(CANDIDATE, 4096)
        u.mem_write(CANDIDATE, code)
    u.mem_write(DEVICE, words(DEVICE + 4, 0, 0, 0, CREATE_BUFFER, DEVICE_CAPS, 0, COOP))
    for address in (PRIMARY, SECONDARY):
        u.mem_write(address, words(address + 4, 0, 0, 0, BUFFER_CAPS, *([0] * 8), PLAY, 0, FORMAT))
    regions = ((STATE, 8), (GLOBALS, 0x50), (CURSOR, 0x34), (WINDOW, 4))
    for address, length in regions:
        u.mem_write(address, b'\x4c' * length)
    u.mem_write(WINDOW, words(12345))
    u.mem_write(STATE + 4, words(case.get('initialized', 0)))
    u.mem_write(GLOBALS + 0x24, words(case.get('latency', 4)))
    trace, faults = [], []
    formats = 0
    pending = False

    def service(uc, address, _length, _data):
        nonlocal formats
        stack = uc.reg_read(UC_X86_REG_ESP)
        [a, b, c, d] = [read_word(uc, stack + 4 * i) for i in range(1, 5)]
        result = 0
        if address == CREATE_DEVICE:
            result = int(case.get('fail') == 'device')
            trace.append(('create-device', a, b, c, result))
            if not result or case.get('publish_on_failure'):
                uc.mem_write(b, words(DEVICE))
        elif address == COOP:
            result = 2 if (c == 4 and case.get('secondary') or case.get('fail') == 'coop') else 0
            trace.append(('coop', a, b, c, result))
        elif address == CREATE_BUFFER:
            size, flags, length, reserved, p = struct.unpack('<5I', uc.mem_read(b, 20))
            fmt = bytes(uc.mem_read(p, 16)).hex() if p else None
            label, device_buffer = ('primary', PRIMARY) if flags & 1 else ('secondary', SECONDARY)
            result = int(case.get('fail') == label)
            trace.append(('create-buffer', label, a, size, flags, length, reserved, fmt, c, d, result))
            if not result or case.get('publish_on_failure'):
                uc.mem_write(c, words(device_buffer))
        elif address == FORMAT:
            formats += 1
            fmt = struct.unpack('<HHIIHH', uc.mem_read(b, 16))
            result = 0 if formats == case.get('accept', 1) else 3
            trace.append(('format', a, fmt, result))
            if case.get('replace_format') and not result:
                uc.mem_write(b + 4, words(32000))
                uc.mem_write(b + 12, b'\x06\x00\x18\x00')
            if case.get('replace_align') and not result:
                uc.mem_write(CURSOR + 0x2c, words(case['replace_align']))
        elif address == DEVICE_CAPS:
            flags = 0x20 if case.get('hardware') else 0
            result = int(case.get('fail') == 'device_caps')
            trace.append(('device-caps', a, bytes(uc.mem_read(b, 96)).hex(), result))
            if not result:
                uc.mem_write(b + 4, words(flags))
        elif address == BUFFER_CAPS:
            result = int(case.get('fail') == 'buffer_caps')
            trace.append(('buffer-caps', a, read_word(uc, b), result))
            if not result:
                uc.mem_write(b + 8, words(case.get('bytes', 10000)))
        elif address == PLAY:
            trace.append(('play', a, b, c, d))
            if case.get('play_fails'):
                result = 4
            if a == PRIMARY and case.get('replace_secondary'):
                uc.mem_write(GLOBALS + 0x2c, words(PRIMARY))
        else:
            raise ValueError(f'Wrong emulated COM method: {address:#x}')
        uc.reg_write(UC_X86_REG_EAX, result)
        uc.reg_write(UC_X86_REG_ECX, 0xaa55ccdd)
        uc.reg_write(UC_X86_REG_EDX, 0x12345678)

    def apply_pending(uc, _address, _length, _data):
        nonlocal pending
        if pending:
            uc.mem_write(CURSOR + 0x2c, words(case['align_after_lead']))
            pending = False

    def access(uc, _kind, address, length, value, op):
        nonlocal pending
        if op == 'write' and address == CURSOR and case.get('align_after_lead'):
            pending = True
        if any(base <= address < base + extent for base, extent in regions):
            if op == 'read':
                value = int.from_bytes(uc.mem_read(address, length), 'little')
            trace.append((op, address, length, value))

    def invalid(_uc, kind, address, length, _value, _data):
        faults.append(('memory', kind, address, length))
        return False

    def interrupt(uc, vector, _data):
        faults.append(('cpu', vector))
        uc.emu_stop()

    for address, args in ((CREATE_DEVICE, 3), (CREATE_BUFFER, 4), (DEVICE_CAPS, 2), (COOP, 3),
                          (BUFFER_CAPS, 2), (PLAY, 4), (FORMAT, 2)):
        u.mem_write(address, b'\xc2' + struct.pack('<H', args * 4))
        u.hook_add(UC_HOOK_CODE, service, begin=address, end=address)
    if case.get('align_after_lead'):
        u.hook_add(UC_HOOK_CODE, apply_pending)
    u.hook_add(UC_HOOK_MEM_READ, access, 'read')
    u.hook_add(UC_HOOK_MEM_WRITE, access, 'write')
    u.hook_add(UC_HOOK_MEM_INVALID, invalid)
    u.hook_add(UC_HOOK_INTR, interrupt)
    try:
        u.emu_start(CANDIDATE if code else ENTRY, STOP, count=80000)
    except UcError:
        if not faults:
            raise
    done = u.reg_read(UC_X86_REG_EIP) == STOP
    if done:
        assert u.reg_read(UC_X86_REG_ESP) == STACK + 4
        assert tuple(u.reg_read(reg) for reg in PRESERVED) == VALUES
    elif not faults:
        raise ValueError('No return or fault')
    return dict(result=u.reg_read(UC_X86_REG_EAX) if done else None, faults=faults,
                state=[bytes(u.mem_read(address, length)).hex() for address, length in regions]), trace


CASES = [
    {}, {'initialized': 1}, {'fail': 'device'}, {'fail': 'device', 'publish_on_failure': True},
    {'fail': 'coop'}, {'fail': 'primary'}, {'fail': 'buffer_caps'}, {'accept': 7},
    {'accept': 2}, {'accept': 6}, {'bytes': 10}, {'latency': 0x80000070}, {'play_fails': True},
    {'secondary': True}, {'secondary': True, 'fail': 'primary'}, {'secondary': True, 'fail': 'secondary'},
    {'secondary': True, 'fail': 'buffer_caps'}, {'secondary': True, 'fail': 'device_caps'},
    {'secondary': True, 'hardware': True}, {'secondary': True, 'accept': 4}, {'secondary': True, 'accept': 7},
    {'secondary': True, 'replace_secondary': True, 'play_fails': True}, {'secondary': True, 'bytes': 10},
    {'secondary': True, 'replace_align': 3}, {'replace_align': 3},
    {'secondary': True, 'replace_format': True}, {'replace_format': True},
    {'align_after_lead': 5, 'bytes': 1000}, {'secondary': True, 'align_after_lead': 5, 'bytes': 1000},
]



class Oracle:
    def __init__(self, root):
        self.target, original = load_target(root)
        pe = pefile.PE(data=original)
        self.image = pe.get_memory_mapped_image()
        self.size = pe.OPTIONAL_HEADER.SizeOfImage
        tracked = {r['rva']: r for r in read_rows(root / 'tracking/baseline.jsonl')}
        record = tracked[ENTRY - BASE]
        assert record['symbol'] == 'Audio_InitDirectSound'
        extent = record['ranges'][0]['byte_size']
        assert sha256(pe.get_data(ENTRY - BASE, extent)).hexdigest() == '42ce2a233fdf4841ab27ec7fc3f8227bad8e826a93b0273d2d448a1184835b74'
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
