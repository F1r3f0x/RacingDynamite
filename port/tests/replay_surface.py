"""Compare SRF ray queries in retail track geometry with the Windows grid loader and raycast."""
import struct
import subprocess

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP
from replay_road import ROOT, STACK, STOP, load_target, reference

OBJECTS, MESH, SRF = 0x920000, 0x940000, 0xb00000


def original(pe, base):
    plc = base.with_suffix('.PLC').read_bytes()
    srf = base.with_suffix('.SRF').read_bytes()
    data, links = reference(pe, plc, base.with_suffix('.MSH').read_bytes())
    count, = struct.unpack_from('<I', plc)
    steps, = struct.unpack_from('<I', data, 4)
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0x400000)
    cpu.mem_write(MESH, bytes(data[8+32*count:]))
    cpu.mem_write(SRF, srf)
    cpu.mem_write(0x4574a0, b'\xc3')  # File_LoadToMemory returns the resident SRF

    def load(machine, address, size, user):
        machine.reg_write(UC_X86_REG_EAX, SRF)

    cpu.hook_add(UC_HOOK_CODE, load, begin=0x4574a0, end=0x4574a0)

    def call(entry, *args):
        cpu.mem_write(STACK, struct.pack('<I'+'i'*len(args), STOP, *args))
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.emu_start(entry, STOP, count=3000000)
        if cpu.reg_read(UC_X86_REG_EIP) != STOP:
            raise ValueError(f'{entry:#x} did not return')

    slot = OBJECTS
    for i in range(count):
        mesh, kind, x, y, z = struct.unpack_from('<5i', data, 8+12*count+20*i)
        if kind >= 100:
            continue
        section, = struct.unpack_from('<i', links, 24*steps+12*i)
        cpu.mem_write(slot, struct.pack('<IIIiii6xhh', slot, MESH+mesh*4, 0, x+25600, y, z+25600, kind, section))
        slot += 42
    call(0x412670, 0, OBJECTS)
    return cpu, call, srf


def save_grid(cpu, call, srf):
    # Loading publishes the table bases. Set the builder's three write
    # cursors to their ends before calling the standalone Windows saver.
    nodes, a, b = struct.unpack_from('<3I', srf, 24)
    for cursor, base, length in ((0x4c53ac, 0x4c53a8, 24*nodes),
                                 (0x4c53bc, 0x4c53a4, 4*a), (0x4c53c4, 0x4c53c0, 4*b)):
        start, = struct.unpack('<I', cpu.mem_read(base, 4))
        cpu.mem_write(cursor, struct.pack('<I', start+length))
    buffer = 0xd00000
    cpu.mem_map(buffer, 0x200000)
    cpu.mem_write(0x469400, bytes([0xb8]) + struct.pack('<I', buffer) + bytes([0xc3]))
    cpu.mem_write(0x4693b0, bytes([0xc3]))
    cpu.mem_write(0x457590, bytes([0xc3]))
    writes = []

    def write(machine, address, size, user):
        sp = machine.reg_read(UC_X86_REG_ESP)
        data, length = struct.unpack('<2I', machine.mem_read(sp+8, 8))
        writes.append(bytes(machine.mem_read(data, length)))

    cpu.hook_add(UC_HOOK_CODE, write, begin=0x457590, end=0x457590)
    call(0x4127c0, 0, OBJECTS)
    saved, = writes
    return saved


def queries(srf):
    _, _, _, _, cols, rows, count = struct.unpack_from('<7i', srf)
    start = 36 + cols*rows*12
    for i in range(0, count, 13):
        x, z, left, right, span = struct.unpack_from('<4ih', srf, start+i*24)
        yield x, 0, z
        dz = int(span/2)
        middle = x + ((left*dz >> 16) + (right*dz >> 16))//2
        if i % 130 == 0:
            for y in (-2147483648, 2147483647):
                yield middle, y, z+dz
            for edge in (left, right):
                boundary = x + (edge*dz >> 16)
                for offset in (-1, 0, 1):
                    yield boundary+offset, 0, z+dz
        for y in (-500, 50, 800):
            yield middle, y, z+dz
    yield 0, 0, 0


def main():
    pe = pefile.PE(data=load_target(ROOT)[1])
    binary = ROOT / 'port/build-san/rd_scene_tests'
    for index, name in enumerate(('CANADA', 'USA', 'CARIB', 'BRAZIL', 'AUSTRIA', 'ICELAND', 'JAPAN')):
        base = ROOT / 'build/port-assets/data/LEVELS' / name / name
        cpu, call, srf = original(pe, base)
        saved = save_grid(cpu, call, srf)
        actual = subprocess.check_output([binary, str(index), '--surface'], cwd=ROOT)
        if saved != srf or saved != actual:
            raise ValueError(f'{name} serialized grid differs')
        print(f'{name} matched {len(saved)} loaded and saved grid bytes')
        visits = dict.fromkeys((0x446578, 0x4465e1, 0x413380), 0)

        def visit(machine, address, size, user):
            visits[address] += 1

        for entry in visits:
            cpu.hook_add(UC_HOOK_CODE, visit, begin=entry, end=entry)
        points = list(queries(srf))
        commands = ''.join(f'{x} {y} {z}\n' for x, y, z in points)
        output = subprocess.check_output([binary, str(index), '--rays'], cwd=ROOT, input=commands, text=True)
        multi = 0
        for point, line in zip(points, output.splitlines(), strict=True):
            call(0x412fc0, *point)
            expected = list(struct.unpack('<16i', cpu.mem_read(0x4c53e0, 64)))
            expected[13] = (expected[13]-OBJECTS)//42 if expected[13] else -1
            end, = struct.unpack('<I', cpu.mem_read(0x4c53d8, 4))
            multi += end > 0x63a178
            actual = list(map(int, line.split()))
            if expected != actual:
                raise ValueError(f'{name} {point} Windows {expected} vs portable {actual}')
        if not all(visits.values()):
            raise ValueError(f'{name} incomplete spatial coverage {visits}')
        if not multi:
            raise ValueError(f'{name} no overlapping surfaces tested')
        print(f'{name} matched {len(points)} raycasts including {multi} multi-hit queries')


if __name__ == '__main__':
    main()
