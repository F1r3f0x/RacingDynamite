"""Match text widths, return codes and every glyph dispatch against the Windows scans."""
import struct
import subprocess
import sys

from unicorn import UC_HOOK_CODE
from replay_fonts import TABLE, ERROR
from replay_lisa import ROOT, UC_X86_REG_EAX, UC_X86_REG_ESP, load_target, machine, pefile, run, words

TEXT, DRAW, WIDTH, DISPATCH = 0xb00000, 0x456660, 0x4564d0, 0x456d20


def cases():
    fonts = sorted((ROOT / 'build/port-assets/data').rglob('*.LFT'))
    assert len(fonts) == 19
    for path in fonts:
        data = path.read_bytes()
        slots = bytearray(3200)
        slots[24:30] = data[6:12]
        slots[1152:1600] = data[1676:2124]
        for i, offset in enumerate(struct.unpack_from('<224i', data, 12)):
            if offset != -1:
                slots[30+i] = 1
                struct.pack_into('<I', slots, 256+i*4, 100+i)
        for align in range(4):
            for proportional in range(2):
                for spacing in (-1, 0, 2):
                    slots[:20] = words(1, align, 0, proportional, spacing)
                    for text in (b'', b'LAP TIME 1:23.45', b'P1\0P2', bytes(range(32, 128))):
                        yield path.name, bytes(slots), 0, 160, -7, text
    # Force every signed byte to hit a glyph separately. Their fields can
    # overlap, so initialize the presence byte after the other two fields.
    for byte in range(1, 256):
        ch = byte if byte < 128 else byte - 256
        slots = bytearray(3200)
        slots[1600:1620] = words(1, 2, 0, 1, 1)
        struct.pack_into('<h', slots, 1600+1088+ch*2, 13)
        struct.pack_into('<I', slots, 1600+128+ch*4, 256+ch)
        slots[1600+ch-2] = 1
        yield 'byte', bytes(slots), 1, -64, 11, bytes([byte])
    for height in (20, 40, -20, 17, 32767):
        for mode in ('normal', 'inactive', 'fast', 'signed', 'live'):
            slots = bytearray(3200)
            slots[1600:1620] = words(mode != 'inactive', 1, mode == 'fast', 1, 2)
            struct.pack_into('<h', slots, 1626, height)
            for ch in ((65, -128, -1, 3) if mode == 'signed' else (65,)):
                slots[1600+ch-2] = 1
                struct.pack_into('<h', slots, 1600+1088+ch*2, 9)
                struct.pack_into('<I', slots, 1600+128+ch*4, 256+ch)
            yield mode, bytes(slots), 1, 0x7fffffff, 0x80000001, b'A \x80\xff\x03A'


def main():
    cpu = machine(pefile.PE(data=load_target(ROOT)[1]))
    events = bytearray()

    def draw(cpu, pc, size, user):
        handle, pos, transform = struct.unpack('<3I', cpu.mem_read(cpu.reg_read(UC_X86_REG_ESP)+4, 12))
        assert transform == 0
        if name == 'live' and not events:
            cpu.mem_write(TABLE+1600+1088+65*2, struct.pack('<h', 12))
            cpu.mem_write(TABLE+1600+16, words(5))
            cpu.mem_write(TEXT+1, b'AA\0')
        events.extend(words(handle) + cpu.mem_read(pos, 8))

    cpu.mem_write(DISPATCH, b'\xc3')
    cpu.hook_add(UC_HOOK_CODE, draw, begin=DISPATCH, end=DISPATCH)
    inputs, checks = bytearray(), []
    for name, slots, slot, x, y, text in cases():
        inputs.extend(words(slot, x, y, len(text), name == 'live') + slots + text)
        cpu.mem_write(TABLE, slots)
        cpu.mem_write(TEXT, text+b'\0')
        cpu.mem_write(ERROR, words(123))
        run(cpu, WIDTH, TEXT, slot)
        width = cpu.reg_read(UC_X86_REG_EAX)
        events.clear()
        run(cpu, DRAW, TEXT, slot, x, y)
        state = words(width) + cpu.mem_read(ERROR, 4) + words(cpu.reg_read(UC_X86_REG_EAX), len(events)//12)
        checks.append((name, text, state + events))
    binary = sys.argv[1] if len(sys.argv) > 1 else ROOT / 'port/build-san/rd_phase5_tests'
    output = subprocess.check_output([binary, '--text'], input=bytes(inputs))
    offset = 0
    for i, (name, text, expected) in enumerate(checks):
        actual = output[offset:offset+len(expected)]
        assert actual == expected, (i, name, text[:16], actual[:40].hex(), expected[:40].hex())
        offset += len(expected)
    assert offset == len(output)
    print(f'Matched {len(checks)} Windows text scans and {(offset-16*len(checks))//12} glyph draws.')


if __name__ == '__main__':
    main()
