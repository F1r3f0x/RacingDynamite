"""Compare live smoke, crash flares, points, dirt and orbiting sprites through removal."""
from itertools import product
import struct
import subprocess

from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ESP, UC_X86_REG_FPTAG, UC_X86_REG_EIP, UC_X86_REG_FPCW
from replay_road import ROOT, STACK, STOP, pefile, load_target
from replay_lightning import BINARY, POOL, DESCS, GEOMETRY, RACERS

# Windows entry, age word, mesh byte count.
SHAPES = {1: (0x42e2e0, 21, 56), 2: (0x42e860, 12, 32),
          4: (0x42e5a0, 15, 56), 8: (0x42ea60, 18, 104), 11: (0x432bb0, 8, 56)}


def cases():
    for (width, height), slot, kind in product(((320, 200), (640, 480), (800, 600)), (0, 199), SHAPES):
        if kind == 11:
            for car in (0, 1):
                yield kind, slot, 60, width, height, 0, 0, 0, car
            continue
        for drag, vx in ((983, 7663), (1024, 2099200), (1024, -2099200)):
            # The large velocities distinguish the low-word smoke multiply
            # from the floating-point product used by the other three types.
            lifetime = 3 if abs(vx) > 10000 else 26
            step = 614 if kind == 4 else 350 if kind == 1 else 0
            for variant in ((0, 9) if kind == 1 else (0, 1) if kind == 2 else (1,)):
                yield kind, slot, lifetime, width, height, drag, vx, step, variant


def main():
    pe = pefile.PE(data=load_target(ROOT)[1])
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0x100000)

    def write(address, *values):
        cpu.mem_write(address, struct.pack('<' + 'I'*len(values), *(v & 0xffffffff for v in values)))

    def read(address, count):
        return struct.unpack('<' + 'i'*count, cpu.mem_read(address, count*4))

    def service(machine, pc, size, data):
        arg, = read(machine.reg_read(UC_X86_REG_ESP) + 4, 1)
        assert arg == desc
        calls.append(pc)
        if pc in (move, hide):
            write(arg + 28, int(pc == move))

    bind, move, update, hide = 0x447070, 0x446eb0, 0x446f30, 0x447150
    for addr in (bind, move, update, hide):
        cpu.mem_write(addr, b'\x31\xc0\xc3')
        cpu.hook_add(UC_HOOK_CODE, service, begin=addr, end=addr)
    write(0x54f994, DESCS)
    write(0x5daffc, RACERS)
    data = ''.join(' '.join(map(str, case)) + '\n' for case in cases())
    rows = iter(subprocess.check_output([BINARY, '0', '--shapes'], input=data, text=True).splitlines())
    total = 0
    for case in cases():
        kind, slot, lifetime, width, height, drag, vx, step, variant = case
        entry, age_word, length = SHAPES[kind]
        desc = DESCS + 32*slot
        assert read(desc + 28, 1) == (0,)
        fields = [kind, 25000*1024+999, -2019, 25500*1024+5, vx, 512, -vx, drag, -90] + [0]*16
        if kind == 11:
            fields[1:8] = [variant, -1, 359*1024 + 1, -361*1024, -10240, 11263, 10240]
        elif kind in (1, 4):
            frames = 0x497ff8 + variant*16 if kind == 1 else 0x4981a8
            fields[9:15] = [4 if kind == 1 else 6, 0, step, 125952, -97, frames]
            if kind == 1:
                fields[15:21] = [11, -12, 13, 10, 20, 30]
        else:
            fields[9:12] = [125952, -97, variant]
            if kind == 8:
                fields[15:18] = [9, -11, 13]
        fields[age_word:age_word + 2] = [0, lifetime]
        write(POOL, *fields)
        for age in range(lifetime):
            calls = []
            if kind == 11:
                cpu.mem_write(RACERS + variant*18508, struct.pack('<3d', 25000.25+age, -20.75+age, 25500.5-age))
            x, y, *actual = map(int, next(rows).split())
            write(0x552d80, x)
            write(0x552f5c, y)
            write(STACK, STOP, POOL, slot)
            cpu.reg_write(UC_X86_REG_ESP, STACK)
            cpu.reg_write(UC_X86_REG_FPCW, 0x27f)
            cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
            cpu.emu_start(entry, STOP, count=2000)
            assert cpu.reg_read(UC_X86_REG_EIP) == STOP
            state = read(POOL, 25)
            assert calls == ([update] if age else [bind, move]) + ([] if state[0] else [hide]), (case, age, calls)
            size = 125952 if kind == 11 else state[12 if kind in (1, 4) else 9]
            motion = state[2:5] if kind == 11 else state[1:7]
            expected = [*read(desc + 28, 1), state[age_word], lifetime if state[0] else 0,
                        size, *read(desc + 4, 6), *motion,
                        *cpu.mem_read(GEOMETRY + slot*800, length)]
            assert actual == expected, (case, age, [(i, a, b) for i, (a, b) in
                                                     enumerate(zip(actual, expected, strict=True)) if a != b][:6])
            total += 1
    assert next(rows, None) is None
    print(f'Matched {total} Windows particle updates with full meshes, poses, motion and expiry.')


if __name__ == '__main__':
    main()
