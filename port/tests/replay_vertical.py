"""Compare vertical motion and ordinary landings with IGN_WIN.EXE."""
import itertools
import struct
import subprocess

from unicorn import UC_HOOK_CODE, Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_ESP, UC_X86_REG_FPTAG, UC_X86_REG_EIP, UC_X86_REG_FPCW
from replay_road import ROOT, STACK, STOP, pefile, load_target


def damage(cpu, racer):
    sounds = []

    def read(fmt, addr):
        return struct.unpack(fmt, cpu.mem_read(addr, struct.calcsize(fmt)))[0]

    def capture(uc, addr, size, data):
        sp = uc.reg_read(UC_X86_REG_ESP)
        args = struct.unpack('<7i', uc.mem_read(sp+4, 28))
        assert args[:3] == (0, 2, 3)
        sounds.append(args[4])

    cpu.hook_add(UC_HOOK_CODE, capture, begin=0x43e710, end=0x43e710)
    cpu.ctl_flush_tb()
    # Run the actual publisher with either two, one or zero slots free.
    pool = 0x5db040
    cpu.mem_write(0x6192f0, struct.pack('<i', 3))
    base = racer
    inputs, expected = [], []
    materials = [0, 19, 20, 29, 30, 39, 40, 99, 100, 101, 102, 109, 110, 129, 130, 131, 150, 151]
    for material, raised, slope, speed, air, velocity, free in itertools.product(
            materials, range(2), [-36, -35, 0], [49, 50], range(2), [-3, 4, 10, 90], range(3)):
        n = len(inputs) // 3
        index = n % 3
        finished, follow = (n // 9) % 2, (n // 18) % 2
        racer = base + 18508 * index
        cpu.mem_write(pool, bytes(100)*free + struct.pack('<i96x', 3)*(200-free))
        cpu.mem_write(base+0x528, struct.pack('<i', finished))
        cpu.mem_write(base+0x604, struct.pack('<i', follow))
        for i in range(3):
            cpu.mem_write(base+18508*i+8, struct.pack('<d', i+7))
        cpu.mem_write(racer+0x48, struct.pack('<2d', 12.75, -22.5))
        cpu.mem_write(racer+0x4844, struct.pack('<i', 3))
        sounds.clear()
        inputs.append(f'{index} {free} {finished} {follow} -180 {velocity} {-185+slope} '
                      f'-185 {speed} {air} {material} {raised}')
        cpu.mem_write(racer+8, struct.pack('<d', -180))
        cpu.mem_write(racer+0x20, struct.pack('<d', velocity))
        cpu.mem_write(racer+0x118, struct.pack('<3d', speed, -185, -185+slope))
        cpu.mem_write(racer+0x170, struct.pack('<i', material))
        cpu.mem_write(racer+0x270, struct.pack('<3i', air, raised, 0))
        cpu.mem_write(racer+0x354, bytes(8))
        cpu.mem_write(STACK, struct.pack('<II', STOP, index))
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.reg_write(UC_X86_REG_FPCW, 0x37f)
        cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
        cpu.emu_start(0x423aa0, STOP, count=30000)
        assert cpu.reg_read(UC_X86_REG_EIP) == STOP

        packets = []
        for i in range(free):
            if read('<i', pool+100*i):
                packets.extend(struct.unpack('<7i', cpu.mem_read(pool+100*i, 28)))
        assert cpu.mem_read(pool+100*free, 100*(200-free)) == struct.pack('<i96x', 3)*(200-free)
        expected.append([*struct.unpack('<2i', cpu.mem_read(racer+0x354, 8)), *(sounds or [0]),
                         read('<i', racer+0x4844), read('<d', racer+0x118),
                         *(read('<d', base+18508*i+8) for i in range(3)), *packets])
    lines = subprocess.check_output([ROOT/'port/build-san/rd_dynamics_tests', '--damage'],
                                    text=True, input='\n'.join(inputs)).splitlines()
    for case, ref, line in zip(inputs, expected, lines, strict=True):
        assert list(map(float, line.split())) == ref, (case, ref, line)
    print(f'Matched {len(lines)} Windows landing damage, sound and wreck packet cases.')


def main():
    pe = pefile.PE(data=load_target(ROOT)[1])
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0x40000)
    racer = 0x920000
    cpu.mem_write(0x5daffc, struct.pack('<I', racer))
    # Suppress impact audio. Material zero and moderate slopes avoid damage.
    cpu.mem_write(0x43e710, b'\xc3')
    inputs, refs = [], []

    def step():
        cpu.mem_write(STACK, struct.pack('<II', STOP, 0))
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.reg_write(UC_X86_REG_FPCW, 0x37f)
        cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
        cpu.emu_start(0x423aa0, STOP, count=5000)
        assert cpu.reg_read(UC_X86_REG_EIP) == STOP
        refs.append([struct.unpack(fmt, cpu.mem_read(racer+off, struct.calcsize(fmt)))[0]
                     for fmt, off in [('<d', 8), ('<d', 0x20), ('<i', 0x270), ('<i', 0x278)]])

    for offset, velocity, slope, speed, air in itertools.product(
            [-2, 0, 5, 40], [-3, -.2, 0, 7.8, 7.81, 90], [-6, -4, 0, 2, 4, 7],
            [0, 49, 50, 140], [0, 1]):
        ground = -185.
        y = ground + 5 + offset
        inputs.append(f'1 {y} {velocity} {ground+slope} {ground} {speed} {air} 0')
        cpu.mem_write(racer + 8, struct.pack('<d', y))
        cpu.mem_write(racer + 0x20, struct.pack('<d', velocity))
        cpu.mem_write(racer + 0x118, struct.pack('<3d', speed, ground, ground+slope))
        cpu.mem_write(racer + 0x270, struct.pack('<3i', air, 0, 0))
        step()
    # The original compares the extended ride height with a stored Y.
    # These floors round to the same binary64 ride height, but only the
    # positive ground offset puts the car below it at live precision.
    for ground in (-2.0**-55, 0., 2.0**-55):
        inputs.append(f'1 5 -.2 {ground} {ground} 50 1 0')
        cpu.mem_write(racer + 8, struct.pack('<d', 5.))
        cpu.mem_write(racer + 0x20, struct.pack('<d', -.2))
        cpu.mem_write(racer + 0x118, struct.pack('<3d', 50., ground, ground))
        cpu.mem_write(racer + 0x270, struct.pack('<3i', 1, 0, 0))
        step()
    for height, velocity in itertools.product([40, 240, 700], [-4, 0, 24, 90]):
        inputs.append(f'180 {height} {velocity} 0 0 80 1 0')
        cpu.mem_write(racer + 8, struct.pack('<d', height))
        cpu.mem_write(racer + 0x20, struct.pack('<d', velocity))
        cpu.mem_write(racer + 0x118, struct.pack('<3d', 80, 0, 0))
        cpu.mem_write(racer + 0x270, struct.pack('<3i', 1, 0, 0))
        for _ in range(180):
            step()
    lines = subprocess.check_output([ROOT / 'port/build-san/rd_dynamics_tests', '--vertical'],
                                    input='\n'.join(inputs), text=True).splitlines()
    for case, (ref, line) in enumerate(zip(refs, lines, strict=True)):
        expected = [float(value).hex() for value in ref]
        actual = [float(value).hex() for value in line.split()]
        assert actual == expected, (case, ref, line)
    print(f'Matched {len(lines)} Windows vertical motion and landing cases')
    damage(cpu, racer)


if __name__ == '__main__':
    main()
