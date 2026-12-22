"""Compare full settings images, callback effects and confirmation routes."""
import json
import os
from pathlib import Path
import random
import struct
import subprocess
import tempfile

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_ESP

from replay_menu import ENTER, DOWN, UP, key_args, words
from replay_settings import draw_confirmations, ROOT, SETTINGS, STACK, STOP, load_target, reference, compare
from replay_race_start import apply_machine

BUILD = ROOT / 'port/build-san'
DEFAULTS, RESTORE, CLEAR, DELETE = 0x40c810, 0x404740, 0x404790, 0x457660
CONTROL = 0x900000


def oracle(pe):
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    base = pe.OPTIONAL_HEADER.ImageBase
    cpu.mem_map(base, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(base, pe.get_memory_mapped_image())
    cpu.mem_map(CONTROL, 0x11000)
    cpu.mem_write(0x4c50e0, words(CONTROL))
    cpu.mem_write(DELETE, b'\xc3')
    calls = []

    def deleted(machine, address, size, user):
        sp = machine.reg_read(UC_X86_REG_ESP)
        filename, = struct.unpack('<I', machine.mem_read(sp + 4, 4))
        calls.append(bytes(machine.mem_read(filename, 32)).split(b'\0')[0] + b'\n')

    cpu.hook_add(UC_HOOK_CODE, deleted, begin=DELETE, end=DELETE)

    def run(fn, data, event):
        calls.clear()
        cpu.mem_write(CONTROL, bytes(256))
        cpu.mem_write(SETTINGS, bytes(data))
        cpu.mem_write(STACK, words(STOP, 0, event))
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.emu_start(fn, STOP, count=10000)
        assert cpu.reg_read(UC_X86_REG_EIP) == STOP
        control = cpu.mem_read(CONTROL, 256)
        assert sum(control) == control[1]
        return cpu.mem_read(SETTINGS, 1431), control[1], b''.join(calls)

    return run


def seed(pe):
    data = reference(pe)
    data[108:112] = b'ABC\0'
    data[228:232] = b'XYZ\0'
    data[112:123] = bytes(range(11))
    data[0x1b9:0x1bf] = b'opaque'
    data[0x1bf:0x1c2] = b'XYZ'
    data[0x56b:0x57f] = bytes(range(20))
    data[0xff] = 4
    data[0x107] = data[0x587] = 2
    return data


def main():
    pe = pefile.PE(data=load_target(ROOT)[1])
    run = oracle(pe)
    rng = random.Random(0x404740)
    inputs, outputs = bytearray(), bytearray()
    for event in [*range(256), *([6] * 64)]:
        data = rng.randbytes(1431)
        inputs.extend(bytes([event]) + data)
        defaults, flag, files = run(DEFAULTS, data, event)
        assert not flag and not files
        restored, back, files = run(RESTORE, data, event)
        assert not files
        unchanged, clear, files = run(CLEAR, data, event)
        compare(data, unchanged)
        outputs.extend(defaults + restored + bytes([back, clear]) + files)
    compare(outputs, subprocess.check_output([BUILD / 'rd_input_tests', '--menu-reset'], input=inputs))

    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as tmp:
        folder = Path(tmp)
        source, trace = folder / 'seed.btz', folder / 'trace'
        source.write_bytes(seed(pe))

        def play(keys, name):
            target = folder / name
            subprocess.run([BUILD / 'rd_headless', '--settings-in', source, '--settings-out', target,
                            '--trace-out', trace, '--ticks', str(2 * len(keys) + 3), *key_args(keys)],
                           check=True, stdout=subprocess.DEVNULL)
            return target.read_bytes()

        for choice, fn in [(5, RESTORE), (6, CLEAR)]:
            for accept in (False, True):
                keys = [ENTER, DOWN, DOWN, ENTER] + [DOWN]*choice + [ENTER] + [UP]*accept
                name = f'{choice}-{accept}'
                before = play(keys, name + '-before')
                after = play(keys + [ENTER], name + '-after')
                menus = [json.loads(line)['menu'] for line in trace.read_text().splitlines()]
                assert menus[-1]['page'] == 22, menus[-1]
                assert any(m['callback'] == choice - 1 for m in menus) == accept
                expected = run(fn, before, 6)[0] if accept else before
                compare(draw_confirmations(apply_machine(pe), expected), after)
    print('320 Windows reset comparisons and four live confirmation routes passed')


if __name__ == '__main__':
    main()
