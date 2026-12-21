"""Replay original rain strikes and all 50 ticks of the bolt, points and smoke."""
import struct
import subprocess

from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ESP, UC_X86_REG_FPTAG, UC_X86_REG_EIP, UC_X86_REG_FPCW
from replay_road import ROOT, STACK, STOP, pefile, load_target

BINARY = ROOT / 'port/build-san/rd_scene_tests'
POOL, DESCS, RACERS, ROAD, PLC, COL = 0x920000, 0x930000, 0x940000, 0x950000, 0x960000, 0x970000
SEED, GEOMETRY, PENDING = 0x4bb08c, 0x528800, 0x5285d0


def replay(pe, rows, positions, seed, split, detail):
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0x100000)

    def write(addr, *values):
        cpu.mem_write(addr, struct.pack('<' + 'I' * len(values), *(v & 0xffffffff for v in values)))

    def read(addr):
        return struct.unpack('<I', cpu.mem_read(addr, 4))[0]

    def call(addr, *args):
        write(STACK, STOP, *args)
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
        cpu.reg_write(UC_X86_REG_FPCW, 0x27f)
        cpu.emu_start(addr, STOP, count=100000)
        assert cpu.reg_read(UC_X86_REG_EIP) == STOP

    colors = (ROOT / 'build/port-assets/data/LEVELS/CANADA/CANADA.COL').read_bytes()
    cpu.mem_write(COL, colors)
    palette = colors[8:776]
    occupied = []

    def service(uc, addr, size, user):
        nonlocal palette
        arg = read(uc.reg_read(UC_X86_REG_ESP) + 4)
        if addr == 0x434380:
            dest = POOL + len(occupied) * 100
            cpu.mem_write(dest, bytes(cpu.mem_read(arg, 100)))
            occupied.append(read(dest))
        elif addr == 0x456c40:
            palette = cpu.mem_read(arg, 768)
        elif addr in (0x446eb0, 0x447150):
            write(arg + 28, int(addr == 0x446eb0))

    # Only capture the renderer, voice and publication boundaries. Execute
    # the original generator, arithmetic, random calls and palette fades.
    for addr in (0x457aa0, 0x446f30, 0x447070, 0x446eb0, 0x447150, 0x434380, 0x456c40, 0x43e710):
        cpu.mem_write(addr, b'\x31\xc0\xc3')
        cpu.hook_add(UC_HOOK_CODE, service, begin=addr, end=addr)
    for a, v in ((SEED, seed), (0x55306c, split), (0x5287f8, 64), (0x553774, 1),
                 (0x54f98c, split + 1), (0x4949a4, 0), (0x54f9cc, PLC), (0x5daffc, RACERS),
                 (0x563c34, 0x980000), (0x563c30, 0x990000), (0x54f900, COL), (0x552f60, ROAD),
                 (0x552f5c, 65535), (0x552d80, 65535), (0x553084, detail), (0x553030, 0x9a0000),
                 (0x563cf4, 0), (0x54f994, DESCS), (PENDING, 0)):
        write(a, v)
    cpu.mem_write(0x54f980, struct.pack('<d', -1))
    cpu.mem_write(0x5285d8, bytes(8))
    write(0x552f30, 1, 1)
    for i in range(2):
        write(RACERS + i * 18508 + 0x364, 60)
    for i, pos in enumerate(positions):
        write(ROAD + 24 * (60 + i), i)
        write(PLC + i * 20 + 12, *pos)
    call(0x434840)
    assert occupied in ([], [6])
    pos = struct.unpack('<3i', cpu.mem_read(POOL + 4, 12))
    expected = [read(SEED), int(occupied == [6] and read(POOL+16) == 0),
                int(occupied == [6] and read(POOL+16) == 1), read(POOL + 24), *pos]
    got = list(map(int, next(rows).split()))
    assert got == expected, (seed, split, detail, got, expected)
    if not occupied:
        return 0
    for tick in range(50):
        frame = []
        for slot in range(13):
            packet = POOL + slot * 100
            kind = read(packet)
            if not kind:
                continue
            call({6: 0x430300, 2: 0x42e860, 1: 0x42e2e0}[kind], packet, slot)
            desc = DESCS + slot * 32
            frame.append(read(desc + 28))
            frame.extend(struct.unpack('<6i', cpu.mem_read(desc + 4, 24)))
            if kind == 6 and not tick:
                frame.extend(cpu.mem_read(0x493cf0, 652))
            if kind != 6:
                frame.extend(cpu.mem_read(GEOMETRY + slot * 800, 32 if kind == 2 else 56))
        assert occupied == [6] + [2] * 8 + [1] * 4
        expected = [read(SEED), read(PENDING), *frame]
        if tick < 6:
            expected.extend(palette)
        got = list(map(int, next(rows).split()))
        assert got == expected, (seed, split, tick, len(got), len(expected),
                                [(i, a, b) for i, (a, b) in enumerate(zip(got, expected)) if a != b][:5])
    return 1


def main():
    pe = pefile.PE(data=load_target(ROOT)[1])
    cases = [(seed, split, detail) for seed in (1, 2, 3, 5, 12345, 5020, 10035)
             for split in range(2) for detail in range(2)]
    data = '\n'.join(' '.join(map(str, case)) for case in cases)
    rows = iter(subprocess.check_output([BINARY, '0', '--lightning'], input=data, text=True).splitlines())
    positions = [list(map(int, next(rows).split())) for _ in range(4)]
    total = sum(replay(pe, rows, positions, *case) for case in cases)
    assert total and next(rows, None) is None
    print(len(cases), 'weather decisions and', total * 50, 'lightning and smoke ticks matched')


if __name__ == '__main__':
    main()
