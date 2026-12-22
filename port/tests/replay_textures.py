"""Compare all changed track mesh words with Windows across scenery ticks and a mid-period group rebuild."""
import struct
import subprocess
import sys

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_FPTAG
from replay_road import ROOT, STACK, STOP, load_target, reference
from replay_scene import scene

sys.path.insert(0, str(ROOT / 'tests'))
from menu_groups.contract import INIT
from menu_triangles.contract import CATALOG, MALLOC, FREE, INDEX, GROUPS
from table_init.contract import words, read_word

MESH, SLOTS, OBJECTS = 0x990000, 0x930000, 0x940000


def compare(pe, index, name):
    base = ROOT / 'build/port-assets/data/LEVELS' / name / name
    plc = base.with_suffix('.PLC').read_bytes()
    count, = struct.unpack_from('<I', plc)
    data, links = reference(pe, plc, base.with_suffix('.MSH').read_bytes())
    mesh = bytes(data[8 + 32 * count:])
    for detail in (0, 1):
        catalog = []
        list(scene(pe, index, detail, count, data, links, base.with_suffix('.POS').read_bytes(), catalog))
        cpu = Uc(UC_ARCH_X86, UC_MODE_32)
        cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage)
        cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image())
        cpu.mem_map(0x900000, 0x500000)
        cpu.mem_write(MESH, mesh)
        cpu.mem_write(0x920000, words(count) + bytes(data[8 + 12 * count:8 + 32 * count]))
        for addr, value in ((0x54f9cc, 0x920000), (0x525e60, MESH), (CATALOG, SLOTS),
                            (0x552fc4, index), (0x552f24, 0x950000)):
            cpu.mem_write(addr, words(value))
        for i, ptr in enumerate(catalog):
            assert MESH <= ptr < MESH + len(mesh), hex(ptr)
            cpu.mem_write(SLOTS + i * 4, words(OBJECTS + i * 12))
            cpu.mem_write(OBJECTS + i * 12, words(0, ptr, 0))
        cpu.mem_write(SLOTS + len(catalog) * 4, words(-1))

        heap = 0xb00000

        def allocate(machine, address, size, user):
            nonlocal heap
            length = read_word(machine, machine.reg_read(UC_X86_REG_ESP) + 4)
            machine.reg_write(UC_X86_REG_EAX, heap)
            heap += (length + 15) & ~15
            assert heap < 0xe00000

        for address in (MALLOC, FREE):
            cpu.mem_write(address, b'\xc3')
        cpu.hook_add(UC_HOOK_CODE, allocate, begin=MALLOC, end=MALLOC)

        def run(entry):
            cpu.mem_write(STACK, words(STOP))
            cpu.reg_write(UC_X86_REG_ESP, STACK)
            cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
            cpu.emu_start(entry, STOP, count=100000000)
            assert cpu.reg_read(UC_X86_REG_EIP) == STOP

        run(INIT)
        binary = ROOT / 'port/build-san/rd_scene_tests'
        output = subprocess.check_output([binary, str(index), '--textures' if detail else '--textures-low'],
                                         cwd=ROOT)
        actual = bytearray(mesh)
        lines = iter(output.splitlines())
        assert int(next(lines)) == read_word(cpu, INDEX)
        groups = []
        for j in range(read_word(cpu, INDEX)):
            group = read_word(cpu, read_word(cpu, GROUPS) + j*4)
            groups.append(group)
            n, current, previous, xy, layers, items = struct.unpack('<6I', cpu.mem_read(group, 24))
            expected = [n, current, previous]
            expected.extend(struct.unpack(f'<{2*n}I', cpu.mem_read(xy, 8*n)))
            expected.extend(struct.unpack(f'<{n}I', cpu.mem_read(layers, 4*n)))
            for k in range(n):
                cursor = read_word(cpu, items + 4*k)
                while (ptr := read_word(cpu, cursor)):
                    expected.append(ptr - MESH)
                    cursor += 4
                expected.append(0)
            got = list(map(int, next(lines).split()))
            assert got == expected, (name, detail, j, got[:30], expected[:30])
        changes = (tuple(map(int, line.split())) for line in lines)
        changed = 0
        change = next(changes, None)
        for tick in range(1, 203):
            if tick == 182:
                run(INIT)
                assert read_word(cpu, INDEX) == len(groups)
                groups = [read_word(cpu, read_word(cpu, GROUPS) + j*4) for j in range(len(groups))]
            run(0x434190)
            indices = [tick, struct.unpack('<f', cpu.mem_read(0x563d64, 4))[0]]
            for group in groups:
                indices.extend(struct.unpack('<2I', cpu.mem_read(group+4, 8)))
            assert tuple(indices) == change, (name, detail, tick, indices, change)
            change = next(changes, None)
            while change and change[0] == tick:
                changed += 1
                struct.pack_into('<I', actual, change[1], change[2])
                change = next(changes, None)
            expected = cpu.mem_read(MESH, len(mesh))
            if actual != expected:
                at = next(i for i, (a, b) in enumerate(zip(actual, expected)) if a != b)
                raise ValueError((name, detail, tick, at, actual[at], expected[at]))
        assert change is None
        print(name, detail, read_word(cpu, INDEX), 'groups', changed, 'word changes')


if __name__ == '__main__':
    pe = pefile.PE(data=load_target(ROOT)[1])
    for index, name in enumerate(('CANADA', 'USA', 'CARIB', 'BRAZIL', 'AUSTRIA', 'ICELAND', 'JAPAN')):
        compare(pe, index, name)
