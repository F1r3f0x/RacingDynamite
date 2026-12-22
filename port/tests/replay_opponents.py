"""Run AI assignment followed by spline tuning on consecutive Windows rosters."""
import itertools
import struct
import subprocess

from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_FPCW, UC_X86_REG_FPTAG
from replay_road import ROOT, STACK, STOP, load_target, pefile

PLAYERS, RACERS, STATS = 0x920000, 0x930000, 0x960000


def cases():
    ai = (10, 1)
    for tier in range(4):
        yield tier, [ai]*8
        yield tier, [(i, i % 2 * 2) for i in range(8)]
        yield tier, [(2, 3), ai, (4, -1), ai]
        for model in range(11):
            yield tier, [(model, 0)]
            yield tier, [(model, 0)] + [ai]*5
            yield tier, [(model, 2)] + [ai]*7
        for first, second in itertools.product(range(11), repeat=2):
            yield tier, [(first, 0), (second, 0)] + [ai]*4
            yield tier, [(first, 2), ai, (second, 2), ai, ai, ai]


def main():
    pe = pefile.PE(data=load_target(ROOT)[1])
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0x70000)

    def put(addr, value):
        cpu.mem_write(addr, struct.pack('<I', value))

    def format_name(machine, *_):
        sp = machine.reg_read(UC_X86_REG_ESP)
        dest, fmt, src = struct.unpack('<III', machine.mem_read(sp+4, 12))
        assert machine.mem_read(fmt, 3) == b'%s\0'
        name = bytes(machine.mem_read(src, 4))
        assert not name[3]
        machine.mem_write(dest, name)
        machine.reg_write(UC_X86_REG_EAX, 3)

    cpu.mem_write(0x4695c0, b'\xc3')
    cpu.hook_add(UC_HOOK_CODE, format_name, begin=0x4695c0, end=0x4695c0)
    cpu.mem_write(0x4692c0, b'\xb8' + struct.pack('<I', STATS) + b'\xc3')
    put(0x552ffc, PLAYERS)
    put(0x5daffc, RACERS)
    put(STACK, STOP)
    inputs = list(cases())
    script = [' '.join(map(str, [len(players), tier, *itertools.chain(*players)])) for tier, players in inputs]
    output = subprocess.check_output([ROOT/'port/build-san/rd_vehicle_tests', '--rosters'],
                                     input='\n'.join(script), text=True)
    lines = iter(output.splitlines())
    # Reset player records and stats, retaining the process-wide model table.
    for tier, players in inputs:
        put(0x6192f0, len(players))
        put(0x563ce8, tier)
        put(0x6393ac, tier)
        cpu.mem_write(STATS, bytes(124*len(players)))
        for i, (model, kind) in enumerate(players):
            cpu.mem_write(PLAYERS+76*i, struct.pack('<ii52x16s', model, kind, b'X'*16))
            put(RACERS+0x484c*i+0x524, 0xaaaaaaaa)
        # Stop Race_LoadTrackSplines at srand, after all per-racer tuning copies.
        for entry, end in ((0x4196a0, STOP), (0x414e40, 0x4694d0)):
            cpu.reg_write(UC_X86_REG_ESP, STACK)
            cpu.reg_write(UC_X86_REG_FPCW, 0x027f)
            cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
            cpu.emu_start(entry, end, count=50000)
            assert cpu.reg_read(UC_X86_REG_EIP) == end
        for i in range(len(players)):
            model, = struct.unpack('<i', cpu.mem_read(PLAYERS+76*i, 4))
            adjustment, = struct.unpack('<i', cpu.mem_read(RACERS+0x484c*i+0x524, 4))
            name = cpu.mem_read(PLAYERS+76*i+60, 16)
            tuning = struct.unpack('<6Q8x2Q', cpu.mem_read(STATS+124*i, 72))
            ref = [model, adjustment, *name, *tuning]
            got = list(map(int, next(lines).split()))
            assert ref == got, (tier, players, i, ref, got)
        table = [struct.unpack('<Q', cpu.mem_read(0x493960+72*k+40, 8))[0] for k in range(11)]
        assert table == list(map(int, next(lines).split())), (tier, players)
    assert next(lines, None) is None
    print(f'Matched {len(inputs)} Windows rosters and model tables, {sum(len(p) for _, p in inputs)} drivers.')


if __name__ == '__main__':
    main()
