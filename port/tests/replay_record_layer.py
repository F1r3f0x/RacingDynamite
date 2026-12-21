"""Check retail record initialization, panel calls, centered columns and both clocks."""
import math
import struct
import subprocess
import sys
from unicorn import UC_HOOK_CODE
from replay_lisa import ROOT, UC_X86_REG_FPCW, UC_X86_REG_FPTAG, UC_X86_REG_EAX, UC_X86_REG_ESP, load_target, machine, pefile, run, words

SETTINGS, FONTS, SYSTEM = 0x4bf580, 0x63f2e0, 0x552fd0
RECORDS = SETTINGS + 0x1bf
SPRINTF, PANEL, TEXT = 0x4695c0, 0x401140, 0x456660


def record_pixels():
    from replay_pause_pixels import sprite_machine, styles
    cpu, write, live = sprite_machine(styles())
    cpu.reg_write(UC_X86_REG_FPCW, 0x37f)
    cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
    for pc in (0x4576b0, 0x410930):
        cpu.mem_write(pc, b'\x31\xc0\xc3')
    run(cpu, 0x404a60)
    layer = 0x9c0000
    write(0x4be8b8, layer)
    write(0x4be840, 0x9d0000)
    custom = struct.pack('<4s4s4s4s4s5d', b'W W', b'I', b'J2', b'ABZ', b'XYZ',
                         0.29, 59.99, 60., 123.75, 6000.)
    for index in range(15):
        track, mode = divmod(min(index, 13), 2)
        if index == 14:
            cpu.mem_write(RECORDS+13*60, custom)
        cpu.mem_write(layer, bytes(64000))
        write(SETTINGS+0x57f, track, mode)
        run(cpu, 0x40c1e0)
        run(cpu, 0x4010f0)
        assert not live
        yield track, mode, cpu.mem_read(layer, 64000), custom if index == 14 else None


def main():
    cpu = machine(pefile.PE(data=load_target(ROOT)[1]))
    for pc in (0x4576b0, 0x410930):
        cpu.mem_write(pc, b'\x31\xc0\xc3')
    run(cpu, 0x404a60)
    defaults = bytes(cpu.mem_read(RECORDS, 840))
    cpu.mem_write(SYSTEM, words(*range(8)))

    def string(addr):
        return bytes(cpu.mem_read(addr, 48)).split(b'\0')[0]

    def service(cpu, pc, size, user):
        args = struct.unpack('<5i', cpu.mem_read(cpu.reg_read(UC_X86_REG_ESP)+4, 20))
        if pc == SPRINTF:
            assert string(args[1]) == b'%.2d:%.2d:%.2d'
            value = string(args[1]) % args[2:]
            cpu.mem_write(args[0], value+b'\0')
            cpu.reg_write(UC_X86_REG_EAX, len(value))
        elif pc == PANEL:
            lines.append(b' '.join(str(v).encode() for v in args))
        elif pc == TEXT:
            ptr, font, x, y, _ = args
            assert font == 2 and cpu.mem_read(FONTS+1600*font+4, 4) == words(1)
            lines.append(b'%d %d %s' % (x, y, string(ptr)))

    for pc in (SPRINTF, PANEL, TEXT, 0x456cc0, 0x4010f0, 0x401190):
        cpu.mem_write(pc, b'\xc3')
        cpu.hook_add(UC_HOOK_CODE, service, begin=pc, end=pc)

    inputs, expected = [], []
    for index in range(14):
        track, mode = divmod(index, 2)
        addr = RECORDS + 60*index + 20
        initial = struct.unpack('<5d', cpu.mem_read(addr, 40))
        for times in (initial, (0., 59.99, 60., 6000., 6001.125),
                      (-1.25, 65.75, 3600., 1.01, 0.29),
                      *(tuple(math.nextafter(n*60., direction) for n in (1, 2, 3, 60, 99))
                        for direction in (0., math.inf)),
                      *(tuple((n+index*100)/100 for n in range(i, i+5)) for i in range(0, 100, 5))):
            lines = []
            inputs.append(' '.join(map(str, [track, mode, *times])))
            cpu.mem_write(SETTINGS+0x57f, words(track, mode))
            cpu.mem_write(addr, struct.pack('<5d', *times))
            run(cpu, 0x40c1e0)
            assert len(lines) == 30 and cpu.mem_read(FONTS+3204, 4) == words(0)
            for seconds in times:
                run(cpu, 0x4407c0, *struct.unpack('<II', struct.pack('<d', seconds)))
                lines.append(string(cpu.reg_read(UC_X86_REG_EAX)))
            expected.extend(lines)

    binary = sys.argv[1] if len(sys.argv) > 1 else ROOT / 'port/build-san/rd_camera_tests'
    actual = subprocess.check_output([binary, '--record-layer'], input=('\n'.join(inputs)+'\n').encode())
    assert actual[:840] == defaults
    for i, (a, b) in enumerate(zip(actual[840:].splitlines(), expected, strict=True)):
        assert a == b, (inputs[i//35], i%35, a, b)
    print(f'Matched all 840 default record bytes, {len(inputs)} record layouts and {len(inputs)*10} clock strings.')


if __name__ == '__main__':
    main()
