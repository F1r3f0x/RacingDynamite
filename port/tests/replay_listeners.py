"""Compare engine, ghost, road and one-shot levels with the Windows routines."""
import itertools
import struct
import subprocess

from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import (UC_X86_REG_ESP, UC_X86_REG_FPTAG, UC_X86_REG_EIP,
                              UC_X86_REG_EAX, UC_X86_REG_FPCW)
from replay_road import ROOT, STACK, STOP, pefile, load_target


def cases(image):
    for track, angle, split, phase in itertools.product(range(7), range(4), range(3), range(6)):
        camera = struct.unpack_from('<3f', image, 0x98538 + (track * 3 + angle) * 20)
        leader = (123.25, -567.5)
        second = (834.75, 2250.5)
        x, z = (camera[0], camera[2]) if phase >= 3 else leader
        for i, (dx, dz) in enumerate([(0, 0), (1.99, 0), (2, 0), (800, -300), (1875, 0),
                                       (second[0] - x, 900), (0, 0), (1100, 1000)]):
            n = phase * 8 + i
            mute = (1 << (track % 3)) if i == 6 else 0
            yield (track, angle, 119.9 if phase == 0 else 120, int(phase >= 2), int(phase >= 3),
                   int(phase == 4), int(split != 0), int(split == 2), *leader, *second,
                   x + dx, z + dz, (n * 13 % 130) + .75, (n * 7 % 300) + .5,
                   (track + n) % 39 - 9, mute & 1, mute >> 1 & 1, mute >> 2,
                   int(i == 7), int(x + 20), int(z - 13), (32768, 65536, 40960)[split])


def main():
    pe = pefile.PE(data=load_target(ROOT)[1])
    image = pe.get_memory_mapped_image()
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, image)
    cpu.mem_map(0x900000, 0x40000)
    base, voices, ghost = 0x920000, 0x930000, 0x932000
    car = base + 2 * 18508

    def put(address, fmt, *args):
        cpu.mem_write(address, struct.pack('<' + fmt, *args))

    def read(address):
        return struct.unpack('<i', cpu.mem_read(address, 4))[0]

    def resolve(vm, address, size, data):
        handle = read(vm.reg_read(UC_X86_REG_ESP) + 4)
        assert 1 <= handle <= 5
        vm.reg_write(UC_X86_REG_EAX, voices + (handle - 1) * 36)

    def call(entry, payload=b''):
        cpu.mem_write(STACK, struct.pack('<I', STOP) + payload)
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.reg_write(UC_X86_REG_FPCW, 0x27f)
        cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
        cpu.emu_start(entry, STOP, count=5000)
        assert cpu.reg_read(UC_X86_REG_EIP) == STOP

    cpu.hook_add(UC_HOOK_CODE, resolve, begin=0x457aa0, end=0x457aa0)
    for addr in (0x457aa0, 0x4579b0):
        cpu.mem_write(addr, b'\xc3')
    for addr, value in [(0x5285c0, 2), (0x4949a4, 0), (0x5daffc, base), (0x525e40, ghost),
                        (0x553068, 1), (0x527f6c, 2), (0x603ad8, 5)]:
        put(addr, 'i', value)
    put(car + 0x650, '2i', 1, 2)
    put(car + 0x978, '2i', 3, 4)
    cpu.mem_write(car + 0x658, bytes((j * 3 + k * 11) % 90 for k in range(4) for j in range(200)))
    rows = list(cases(image))
    output = subprocess.check_output([ROOT/'port/build-san/rd_audio_tests', '--listeners'], text=True,
                                     input=''.join(' '.join(map(str, row)) + '\n' for row in rows))
    for row, line in zip(rows, output.splitlines(), strict=True):
        (track, angle, timer, done, done2, follow, split, merged, lx, lz, sx, sz, x, z,
         rpm, speed, material, wreck, rolling, submerged, airborne, gx, gz, volume) = row
        for addr, value in [(0x552fc4, track), (0x563d20, angle), (0x55306c, split),
                            (0x552f58, merged), (base + 0x528, done), (base + 0x4d74, done2),
                            (base + 0x604, follow), (car + 0x158, material), (car + 0x270, airborne)]:
            put(addr, 'i', value)
        put(0x54f980, 'd', timer)
        put(base, '3d', lx, 0, lz)
        put(base + 18508, '3d', sx, 0, sz)
        put(car, '3d', x, 0, z)
        put(car + 0x354, '3i', wreck, rolling, submerged)
        put(car + 0x288, 'd', rpm)
        put(car + 0x118, 'd', speed)
        put(ghost, '4i', 0, gx, 0, gz)
        put(voices + 16, 'i', 12345)
        put(voices + 52, 'i', 23456)
        call(0x444fa0)
        call(0x4452c0)
        call(0x43e710, struct.pack('<7i2f', 0, 3, 1, 0, volume, 22000, 0, x, z))
        expected = [read(voices + 36 * slot + off) for slot in range(4) for off in (12, 16)]
        expected.extend((read(voices + 156), read(0x5532d0 + 16)))
        assert list(map(int, line.split())) == expected, (row, line, expected)
    print(f'Matched {len(rows)} Windows engine, road, ghost and spatial sound cases.')


if __name__ == '__main__':
    main()
