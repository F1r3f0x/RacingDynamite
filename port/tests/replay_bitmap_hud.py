"""Compare the bitmap writer and both Windows overlay callers, supplying CRT formatting."""
from itertools import product
import struct
import subprocess

from replay_lisa import (ASSETS, ROOT, UC_HOOK_CODE, UC_X86_REG_EAX, UC_X86_REG_ESP,
                         load_target, machine, pefile, run, words)

FRAME, FONT, TEXT = 0x563db0, 0x940000, 0x950000
RACERS, PLAYERS = 0x960000, 0x970000
FORMAT = 0x4695c0


def format_line(vm, pc, size, data):
    sp = vm.reg_read(UC_X86_REG_ESP)
    dst, fmt = struct.unpack('<II', vm.mem_read(sp+4, 8))
    template = bytes(vm.mem_read(fmt, 32)).split(b'\0')[0]
    if b'%' in template:
        spec = '<d' if template.endswith(b'f') else '<i'
        value, = struct.unpack(spec, vm.mem_read(sp+12, struct.calcsize(spec)))
        template = template % value
    assert len(template) < 32
    vm.mem_write(dst, template + b'\0')
    vm.reg_write(UC_X86_REG_EAX, len(template))


def cases(font):
    for color in (0, 20, 254, 255):
        for start in range(0, 256, 16):
            yield 0, 320, font, (3, 1, color), bytes(range(max(1, start), start+16))
        yield 0, 512, font, (5, 0, color), bytes(range(32, 127))
    synthetic = bytearray(font)
    for char, index, advance in ((-128, -1, 3), (-1, -2, 4)):
        struct.pack_into('<b', synthetic, 198+char, index)
        struct.pack_into('<b', synthetic, 6+index, advance)
        struct.pack_into('<I', synthetic, 454+4*index, 8)
    for value in (b'', b'A\0B', b'\x80\xffA', b'Aa\x99B'):
        yield 0, 128, bytes(synthetic), (-3, 0x40000001, 255), value
    for pitch in (320, 640, 800):
        for enabled in (0, 1, -1):
            yield 1, pitch, font, (enabled, -234.25, 1000.75, 45, -17.23, 0.81), b''
        for fps, recording, dialog in product((0, 1, -1), (0, 1, 2), (0, 1, 2)):
            yield 2, pitch, font, (fps, 36, recording, dialog, -127, -120, 1, 2, 0, 19.25, -1.75, -79.125), b''


def main():
    cpu = machine(pefile.PE(data=load_target(ROOT)[1]))
    cpu.mem_write(FORMAT, b'\xc3')
    cpu.hook_add(UC_HOOK_CODE, format_line, begin=FORMAT, end=FORMAT)
    for addr, value in ((0x525e58, FONT), (0x5daffc, RACERS), (0x552ffc, PLAYERS)):
        cpu.mem_write(addr, words(value))
    script = bytearray()
    expected = []
    font = (ASSETS.parent / 'FONTS/IGNITION.FNT').read_bytes()
    assert len(font) == 5400
    for kind, pitch, raw, args, text in cases(font):
        script.extend(f'{kind} {pitch}\n'.encode() + raw)
        cpu.mem_write(FONT, raw)
        cpu.mem_write(0x553000, words(pitch))
        cpu.mem_write(FRAME, b'\x55' * (pitch*96))
        if kind == 0:
            x, y, color = args
            script.extend(f'{x} {y} {color} {len(text)}\n'.encode() + text)
            cpu.mem_write(TEXT, text + b'\0')
            run(cpu, 0x4133d0, x, y, TEXT, FRAME, pitch, FONT, color)
        else:
            script.extend((' '.join(map(str, args)) + '\n').encode())
            if kind == 1:
                ints = (0x4949bc,)
                doubles = (0x5532c0, 0x5532b8, 0x553288, 0x6192f8, 0x619318)
            else:
                ints = (0x4949b4, 0x494984, 0x4949dc, 0x5532b0, 0x563bec, RACERS+0x364,
                        RACERS+0x4dac, PLAYERS+4, PLAYERS+0x50)
                doubles = (RACERS+0x128, RACERS+0x120, RACERS+0x118)
            for addr, value in zip(ints, args):
                cpu.mem_write(addr, words(value))
            for addr, value in zip(doubles, args[len(ints):], strict=True):
                cpu.mem_write(addr, struct.pack('<d', value))
            run(cpu, 0x43ec70 if kind == 1 else 0x43e9c0)
        expected.append((kind, args, cpu.mem_read(FRAME, pitch*96)))
    output = subprocess.check_output([ROOT/'port/build-san/rd_phase4_tests', '--bitmap'], input=bytes(script))
    offset = 0
    for i, (kind, args, pixels) in enumerate(expected):
        assert output[offset:offset+len(pixels)] == pixels, (i, kind, args)
        offset += len(pixels)
    assert offset == len(output)
    print(f'Matched {len(expected)} bitmap, coordinate and telemetry frames ({offset} bytes).')


if __name__ == '__main__':
    main()
