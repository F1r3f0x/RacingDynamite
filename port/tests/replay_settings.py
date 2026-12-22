"""Compare packed menu settings with Windows Menu_InitConfiguration."""
import argparse
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_ESP

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
from windows_tracking import load_target

SETTINGS, CHECK, READ, PREVIEW = 0x4bf580, 0x4576b0, 0x457420, 0x410930
STACK, STOP = 0x90f000, 0x910000


def prepare_names(cpu):
    # Menu_DrawPageFrame, from the first name test to the page lookup.
    cpu.emu_start(0x409fd5, 0x40a003, count=16)
    assert cpu.reg_read(UC_X86_REG_EIP) == 0x40a003



def confirmation_choices(cpu, values, active=24):
    # Execute the three off-page stores in the real frame routine.
    pages = [0x901000 + i*32 for i in range(3)]
    cpu.mem_write(0x4be7c0, struct.pack('<3I', *pages))
    cpu.mem_write(0x4c5320, struct.pack('<I', pages[active] if active < 3 else 0x902000))
    for addr, value in zip(pages, values, strict=True):
        cpu.mem_write(addr + 20, struct.pack('<i', value))
    cpu.emu_start(0x40a080, 0x40a0c1, count=20)
    assert cpu.reg_read(UC_X86_REG_EIP) == 0x40a0c1
    return [struct.unpack('<i', cpu.mem_read(addr + 20, 4))[0] for addr in pages]


def draw_confirmations(cpu, settings, active=24):
    updated = bytearray(settings)
    choices = struct.unpack_from('<3i', updated, 0x55f)
    struct.pack_into('<3i', updated, 0x55f, *confirmation_choices(cpu, choices, active))
    return updated


def reference(pe, data=None, *, drawn=False):
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0x11000)
    cpu.mem_write(CHECK, b'\xb8' + struct.pack('<I', int(data is not None)) + b'\xc3')
    cpu.mem_write(PREVIEW, b'\xc3')
    cpu.mem_write(READ, b'\xc3')

    def read(machine, address, size, user):
        sp = machine.reg_read(UC_X86_REG_ESP)
        dest, count, offset = struct.unpack('<III', machine.mem_read(sp + 8, 12))
        machine.mem_write(dest, bytes(data[offset:offset + count]))

    cpu.hook_add(UC_HOOK_CODE, read, begin=READ, end=READ)
    cpu.mem_write(STACK, struct.pack('<I', STOP))
    cpu.reg_write(UC_X86_REG_ESP, STACK)
    cpu.emu_start(0x404a60, STOP, count=200000)
    if cpu.reg_read(UC_X86_REG_EIP) != STOP:
        raise ValueError('configuration did not return')
    if drawn:
        prepare_names(cpu)
        return draw_confirmations(cpu, cpu.mem_read(SETTINGS, 1431))
    return cpu.mem_read(SETTINGS, 1431)


def compare(expected, actual):
    if expected != actual:
        diffs = [(hex(i), a, b) for i, (a, b) in enumerate(zip(expected, actual, strict=True)) if a != b]
        raise ValueError(f'Windows vs portable settings {diffs[:12]}')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--binary', type=Path, default=ROOT / 'port/build-san/rd_headless')
    args = parser.parse_args()
    pe = pefile.PE(data=load_target(ROOT)[1])
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as temp:
        folder = Path(temp)
        source, output = folder / 'ign_win.btz', folder / 'export.btz'

        def run(*options, success=True):
            result = subprocess.run([args.binary, *options], capture_output=True)
            if result.returncode != (0 if success else 1):
                raise ValueError(result.stderr.decode())

        run('--ticks', '0', '--settings-out', source)
        defaults = reference(pe)
        compare(defaults, source.read_bytes())
        data = defaults.copy()
        data[0x1bf:0x1c2] = b'XYZ'
        data[0x56b:0x57f] = bytes(range(20))
        data[0x107] = 2
        data[0x587] = 2
        data[0xc] = 3
        data[0x507] = 4
        data[0x507 + 4] = 2
        source.write_bytes(data)
        run('--settings-in', source, '--settings-out', output)
        expected = reference(pe, data, drawn=True)
        compare(expected, output.read_bytes())
        run('--settings-out', source, success=False)
        compare(data, source.read_bytes())
        # Settings remembers Sound. Left decrements the highlighted SFX volume.
        edited = folder / 'edited.btz'
        taps = [28, 208, 208, 28, 28, 203]
        run('--settings-in', output, '--settings-out', edited,
            *(token for scan in taps for token in ('--tap', str(scan))))
        expected[0x507] = 2
        expected[0xff] = 9
        compare(expected, edited.read_bytes())
        for language in (1, 5):
            localized = bytearray(data)
            localized[0x593] = language
            source.write_bytes(localized)
            target = folder / f'language-{language}.btz'
            run('--settings-in', source, '--settings-out', target)
            compare(reference(pe, localized, drawn=True), target.read_bytes())
        for offset in (108, 123, 228):
            blank = data.copy()
            blank[offset:offset+15] = bytes(1) + b'UNCHANGED TAIL'
            source.write_bytes(blank)
            for ticks in (0, 1, 6):
                path = folder / f'blank-{offset}-{ticks}.btz'
                run('--ticks', str(ticks), '--settings-in', source, '--settings-out', path)
                compare(reference(pe, blank, drawn=bool(ticks)), path.read_bytes())
        for bad in (data[:-1], data + b'x', bytes(1431), data[:0x507] + b'\xff' + data[0x508:]):
            source.write_bytes(bad)
            run('--settings-in', source, success=False)
    print('Matched Windows defaults and loaded settings, checked edits and invalid files')


if __name__ == '__main__':
    main()
