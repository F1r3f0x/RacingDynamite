"""Check both rails of every track against Race_LoadTrackSplines."""
import struct
import subprocess

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_FPCW, UC_X86_REG_FPTAG
from replay_road import ROOT, STACK, STOP, load_target, reference


def load_splines(pe, index, plc, msh, tri, precision, prepare=None):
    data, links = reference(pe, plc, msh)
    count, = struct.unpack_from('<I', plc)
    steps, = struct.unpack_from('<I', data, 4)
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0x600000)

    def word(addr):
        return struct.unpack('<I', cpu.mem_read(addr, 4))[0]

    for addr, value in {0x552fc4: index, 0x54f9cc: 0x920000, 0x525e60: 0x960000,
                        0x552f60: 0x930000, 0x5287f8: steps, 0x6192f0: 1, 0x5daffc: 0x940000,
                        STACK: STOP, 0x920000: count}.items():
        cpu.mem_write(addr, struct.pack('<I', value))
    cpu.mem_write(0x920004, bytes(data[8+12*count:8+32*count]))
    cpu.mem_write(0x960000, bytes(data[8+32*count:]))
    cpu.mem_write(0x930000, bytes(links[:steps*24]))
    heap = iter(range(0xb00000, 0xf00000, 0x80000))

    def service(machine, address, size, user):
        sp = machine.reg_read(UC_X86_REG_ESP)
        result = 0
        if address in (0x4692c0, 0x469400):
            result = next(heap)
        elif address == 0x457420:
            machine.mem_write(word(sp+8), tri[:word(sp+12)])
        machine.reg_write(UC_X86_REG_EAX, result)

    if prepare:
        prepare(cpu, data, links, count)
    for address in (0x457420, 0x4692c0, 0x4693b0, 0x469400, 0x4695c0):
        cpu.mem_write(address, b'\xc3')
        cpu.hook_add(UC_HOOK_CODE, service, begin=address, end=address)
    centers = []

    def sample_center(*_):
        centers.append(struct.pack('<II', word(0x639c10), word(0x639c18)))

    cpu.hook_add(UC_HOOK_CODE, sample_center, begin=0x415ee0, end=0x415ee0)
    cpu.reg_write(UC_X86_REG_ESP, STACK)
    cpu.reg_write(UC_X86_REG_FPCW, precision)
    cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
    cpu.emu_start(0x414e40, STOP, count=50000000)
    if cpu.reg_read(UC_X86_REG_EIP) != STOP:
        raise ValueError('spline loader did not return')
    return cpu, steps, centers, sample_center, word


def windows(pe, index, plc, msh, tri, precision, details):
    cpu, steps, centers, sample_center, word = load_splines(pe, index, plc, msh, tri, precision)
    if precision == 0x027f:
        sample_center()
        # Each entry captures the previous result. The loader first visits
        # the final section to seed its previous-position globals.
        assert centers[1] == struct.pack('<II', word(0x63a030), word(0x639b30))
        assert centers[1] == centers[-1]
        details.extend(b''.join(centers[2:]))
        for section in range(-1, steps + 1):
            for rail in (0, 1):
                for direction in (-1, 1):
                    cpu.mem_write(STACK, struct.pack('<Iiii', STOP, section, rail, direction))
                    cpu.reg_write(UC_X86_REG_ESP, STACK)
                    cpu.emu_start(0x4160b0, STOP, count=100000)
                    assert cpu.reg_read(UC_X86_REG_EIP) == STOP
                    details.extend(cpu.mem_read(0x63a150, 6))
    table = word(0x63a024)
    for i in range(steps):
        row = word(table + i*4)
        for rail in range(2):
            node = word(row+rail*4)
            if not node:
                yield bytes(75)
            elif cpu.mem_read(node, 1)[0]:
                # The controller also samples the marker buffer at the height offset.
                yield bytes([1]) + bytes(5) + bytes(cpu.mem_read(node+6, 4)) + bytes(65)
            else:
                yield bytes([2]) + bytes(cpu.mem_read(node+1, 74))


def centers(pe, binary):
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0x60000)
    for addr, value in ((0x639b24, 0x920000), (0x639b20, 0x921000), (0x63a164, 0x922000),
                        (0x639b2c, 0x930000), (STACK, STOP)):
        cpu.mem_write(addr, struct.pack('<I', value))
    inputs, expected = [], bytearray()
    for n, m in ((0, 0), (3, 0), (3, 1), (3, 2), (3, 3), (51, 17), (6, 51), (153, 51), (192, 64)):
        for material in (0, 5, 6, 7, 8, 15, 26, 37, 39, 40, 65535):
            origin = (2147483640, 0, -2147483600)
            vertices = [(i * 13 - 40000, i, -i * 17) for i in range(n)]
            faces = [(material << 16, (3*i) % n, (3*i+1) % n, (3*i+2) % n) for i in range(m)]
            if n == 6:
                # Only the excluded 51st face touches the last three vertices.
                faces = [faces[0]] * 50 + [faces[1]]
            inputs.append(' '.join(map(str, [n, m, *origin] + [v for row in vertices + faces for v in row])))
            cpu.mem_write(0x920000, struct.pack('<ii', n, m))
            cpu.mem_write(0x930000, struct.pack('<3i', *origin))
            if n:
                cpu.mem_write(0x921000, b''.join(struct.pack('<3i', *v) for v in vertices))
            if m:
                cpu.mem_write(0x922000, b''.join(struct.pack('<4I28x', *f) for f in faces))
            cpu.reg_write(UC_X86_REG_ESP, STACK)
            cpu.emu_start(0x415ee0, STOP, count=1000000)
            assert cpu.reg_read(UC_X86_REG_EIP) == STOP
            expected.extend(cpu.mem_read(0x639c10, 4) + cpu.mem_read(0x639c18, 4))
    actual = subprocess.check_output([binary, '--centers'], input='\n'.join(inputs).encode())
    assert actual == expected
    print(f'Matched {len(inputs)} Windows center cases including filters, incidence and caps')


def tuning(pe, binary):
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0x60000)
    cpu.mem_write(0x4692c0, b'\xb8' + struct.pack('<I', 0x920000) + b'\xc3')
    for addr, value in ((0x6192f0, 2), (0x552ffc, 0x930000), (0x5daffc, 0x940000), (STACK, STOP)):
        cpu.mem_write(addr, struct.pack('<I', value))
    raw = subprocess.check_output([binary, '--tuning'])
    assert len(raw) == 44 * 64
    for tier in range(4):
        cpu.mem_write(0x6393ac, struct.pack('<I', tier))
        for model in range(11):
            cpu.mem_write(0x930000 + 76, struct.pack('<I', model))
            cpu.mem_write(0x920000, bytes(248))
            cpu.reg_write(UC_X86_REG_ESP, STACK)
            cpu.reg_write(UC_X86_REG_FPCW, 0x027f)
            cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
            cpu.emu_start(0x414e40, 0x4694d0, count=10000)
            assert cpu.reg_read(UC_X86_REG_EIP) == 0x4694d0
            expected = cpu.mem_read(0x920000 + 124, 48) + cpu.mem_read(0x920000 + 180, 16)
            offset = (tier*11 + model)*64
            assert raw[offset:offset+64] == expected, (tier, model)
    print('Matched eight Windows tuning values for all 44 car and difficulty combinations')


def main():
    pe = pefile.PE(data=load_target(ROOT)[1])
    binary = ROOT / 'port/build-san/rd_road_tests'
    tuning(pe, binary)
    centers(pe, binary)
    for index, name in enumerate(('CANADA', 'USA', 'CARIB', 'BRAZIL', 'AUSTRIA', 'ICELAND', 'JAPAN')):
        base = ROOT / 'build/port-assets/data/LEVELS' / name / name
        paths = [base.with_suffix(ext) for ext in ('.PLC', '.MSH', '.TRI')]
        raw = subprocess.check_output([binary, *paths, str(index)])
        inputs = [p.read_bytes() for p in paths]
        for precision in (0x027f, 0x037f):
            details = bytearray()
            expected = windows(pe, index, *inputs, precision, details)
            changes = 0
            for i, (a, (b,)) in enumerate(zip(expected, struct.iter_unpack('75s', raw), strict=True)):
                if a == b:
                    continue
                # Extended x87 additions can truncate on the other side of an
                # integer boundary. Only the four inset coordinates may differ.
                x = struct.unpack_from('<4i', a, 26)
                y = struct.unpack_from('<4i', b, 26)
                if (precision == 0x027f or a[:26] != b[:26] or a[42:] != b[42:]
                        or any(abs(v-w) > 1 for v, w in zip(x, y))):
                    raise ValueError(f'{name} section/rail {divmod(i, 2)} differs at precision {precision:#x}')
                changes += sum(v != w for v, w in zip(x, y))
            if details:
                actual = subprocess.check_output([binary, *paths, str(index), '--details'])
                assert actual == details, (name, len(actual), len(details), next(
                    (i for i, (a,b) in enumerate(zip(actual, details)) if a != b), None))
                searches = 4 * (len(raw)//150 + 2)
                print(f'{name} matched {(len(details)-6*searches)//8} centers and {searches} node searches')
            print(f'{name} {precision:#x} checked {len(raw)//150} sections, {changes} inset differences')


if __name__ == '__main__':
    main()
