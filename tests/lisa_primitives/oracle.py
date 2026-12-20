"""Compare complete original/C point and line producers, ordered accesses and fault prefixes."""
import json
import struct
from itertools import product
from random import Random

import pefile
from unicorn import (Uc, UcError, UC_ARCH_X86, UC_MODE_32,
                     UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE,
                     UC_HOOK_MEM_INVALID, UC_PROT_READ)
from unicorn.x86_const import (UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_EFLAGS,
                              UC_X86_REG_FPCW, UC_X86_REG_FPTAG)
from table_init.contract import BASE, STACK, STOP, CANDIDATE, PRESERVED, VALUES, digest, row, words
from windows_tracking import load_target

RAM, END = 0x760000, 0x780000
VERTICES, POLYGON, OBJECT, CURSOR, PACKET, BUCKETS = (
    0x761000, 0x762000, 0x763000, 0x764000, 0x765000, 0x768000)
CALLER, CALLER_SIZE = 0x44c1f0, 239
CALLER_SHA = '0b26267f0070d184b76b16662b70832e01263e7dbb759af2ef580b83e948b8b4'
SPECS = {
    0x4b5e0: ('Lisa_EmitPointPacket', 165, 1, 12, 24,
             '2693927d01abfc3a25067b1352815ff436b9f11910a1cf4a2ad986309d75ceda'),
    0x4dbb0: ('Lisa_EmitShadedPointPacket', 162, 2, 12, 20,
             'accf3ddcb7a2c36c5a1e77760ad4e34487beec81fa308e1faf0d944211bc2931'),
    0x4d3a0: ('Lisa_EmitLinePacket', 203, 11, 16, 36,
             'd1e29b263ee23d218996c021a1285576c11e2b30221f6c55804390ba6f1424f8'),
    0x4b690: ('Lisa_EmitZeroTailLinePacket', 210, 12, 16, 40,
             '0b58e13905dd9a1d585863dd7056bcd9a21255a47b4a9e09afd9c758008bfd8d'),
    0x4d470: ('Lisa_EmitPayloadLinePacket', 209, 13, 24, 40,
             'ffd27bea9043ad2622fefe9be7e09bc743b824783fcb65fd2e731ae5e4a6b0af'),
}
DATA = {'_g_lisaScenePolygon': 0x50dddc, '_g_lisaSceneVertices': 0x50dd8c,
        '_g_lisaSceneCommandCursor': 0x4cdc84, '_g_lisaSceneActiveObject': 0x50dd28,
        '_g_lisaDepthBuckets': 0x63b5e8}
SHADE_GLOBAL = 0x63b5f0
SHADE_VALUE = 0x766000


class Oracle:
    targets = {}
    runtime = {}

    def __init__(self, root, rva):
        self.rva = rva
        self.name, self.extent, self.slot, self.advance, self.packet_size, expected = SPECS[rva]
        self.point = self.slot in (1, 2)
        self.data_targets = dict(DATA)
        if self.slot == 2:
            self.data_targets['_g_lisaActiveShadeTable'] = SHADE_GLOBAL
        self.target, raw = load_target(root)
        p = pefile.PE(data=raw)
        assert p.OPTIONAL_HEADER.ImageBase == BASE
        assert digest(raw) == self.target['sha256'].lower()
        assert digest(p.get_data(rva, self.extent)) == expected
        assert digest(p.get_data(CALLER-BASE, CALLER_SIZE)) == CALLER_SHA
        assert struct.unpack('<I', p.get_data(0x9c8e0+self.slot*4, 4))[0] == BASE+rva
        # The caller reads signed opcode bytes, calls the authentic dispatch
        # table, then consumes each handler's polygon/cursor publications.
        assert p.get_data(0x4c27b, 10) == bytes.fromhex('0fbe28ff14ade0c84900')
        self.image = p.get_memory_mapped_image()
        self.size = p.OPTIONAL_HEADER.SizeOfImage

    def capture(self, body, case, *, return_engine=False):
        e = Uc(UC_ARCH_X86, UC_MODE_32)
        e.mem_map(BASE, self.size)
        e.mem_write(BASE, self.image)
        e.mem_map(RAM, END-RAM)
        e.mem_write(RAM, b'\xa5'*(END-RAM))

        def put(address, value):
            e.mem_write(address, words(value))

        values = {'_g_lisaScenePolygon': case.get('polygon', POLYGON),
                  '_g_lisaSceneVertices': case.get('vertices', VERTICES),
                  '_g_lisaSceneCommandCursor': case.get('cursor', CURSOR),
                  '_g_lisaSceneActiveObject': case.get('object', OBJECT),
                  '_g_lisaDepthBuckets': case.get('buckets', BUCKETS)}
        for name, address in DATA.items():
            put(address, values[name])
        put(SHADE_GLOBAL, case.get('shade', SHADE_VALUE))
        coords = case.get('coords', (0x12345678, 0x87654321, 0x11223344, 0x55667788))
        for i, xyz in enumerate(((coords[0], coords[1], case.get('z0', 2501)),
                                 (coords[2], coords[3], case.get('z1', 2600)))):
            for j, value in enumerate(xyz):
                put(VERTICES + i*12 + j*4, value)
        payloads = case.get('payloads', (0x34567890, 0x44556677, 0x77889900))
        poly_words = (case.get('opcode', self.slot | 0xa5a50000),
                      case.get('index0', 0), case.get('index1', 1), *payloads)
        for i, value in enumerate(poly_words):
            put(POLYGON+i*4, value)
        if self.point:
            put(POLYGON+8, payloads[0])
        e.mem_write(OBJECT+30, struct.pack('<h', case.get('material', 0)))
        put(CURSOR, case.get('packet', PACKET))
        e.mem_write(BUCKETS, b''.join(words(0xb0000000+i*4) for i in range(6000)))
        # Deliberately overwrite after all ordinary setup, for input aliases.
        for address, value in case.get('overrides', ()):
            put(address, value)
        e.mem_map(STACK & ~4095, 4096)
        e.mem_write(STACK, words(STOP))
        e.reg_write(UC_X86_REG_ESP, STACK)
        e.reg_write(UC_X86_REG_EFLAGS, 0x202)
        e.reg_write(UC_X86_REG_FPCW, 0x37f)
        e.reg_write(UC_X86_REG_FPTAG, 0xffff)
        for reg, value in zip(PRESERVED, VALUES):
            e.reg_write(reg, value)
        if body is not None:
            assert len(body) < 4096
            e.mem_map(CANDIDATE, 4096)
            e.mem_write(CANDIDATE, body)
        for page in case.get('readonly', ()):
            e.mem_protect(page, 4096, UC_PROT_READ)
        accesses, faults = [], []

        def access(uc, _kind, address, size, value, op):
            if op == 'read':
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            accesses.append((op, address, size, value & ((1 << (size*8))-1)))

        for start, end in ((BASE, BASE+self.size-1), (RAM, END-1)):
            e.hook_add(UC_HOOK_MEM_READ, access, 'read', begin=start, end=end)
            e.hook_add(UC_HOOK_MEM_WRITE, access, 'write', begin=start, end=end)

        def fault(_uc, kind, address, size, _value, _data):
            faults.append((kind, address, size))
            return False

        e.hook_add(UC_HOOK_MEM_INVALID, fault)
        try:
            e.emu_start(BASE+self.rva if body is None else CANDIDATE, STOP, count=20000)
        except UcError:
            if not faults:
                raise
        returned = e.reg_read(UC_X86_REG_EIP) == STOP
        if returned:
            assert not faults and e.reg_read(UC_X86_REG_ESP) == STACK+4
            assert tuple(e.reg_read(reg) for reg in PRESERVED) == VALUES
            assert not e.reg_read(UC_X86_REG_EFLAGS) & 0x400
        else:
            assert faults, 'instruction limit'
        assert e.reg_read(UC_X86_REG_FPCW) == 0x37f and e.reg_read(UC_X86_REG_FPTAG) == 0xffff
        result = dict(final=dict(returned=returned, faults=faults,
                                pe=digest(e.mem_read(BASE, self.size)),
                                ram=digest(e.mem_read(RAM, END-RAM))), accesses=accesses)
        return (result, e) if return_engine else result

    def cases(self):
        materials = (-32768, -1, 0, 99, 100, 101, 32767)
        if self.point:
            depths = (-2147483648, -1, 0, 199, 200, 201, 490, 491, 31999,
                      32000, 0x7fffffff, 0x55555555, 0x55555556, 0x2aaaaaaa, 0x80000001)
            cases = [dict(z0=z, material=m) for z, m in product(depths, materials)]
        else:
            depths = ((200, 200), (200, 201), (201, 200), (0, 401), (-1, 402),
                      (1000, 1100), (490, 491), (31999, 32000), (0x7fffffff, 1),
                      (0x7fffffff, 0x7fffffff), (0x80000000, 0x80000000),
                      (0x80000000, 0x80000191), (0x40000000, 0x400001ff),
                      (0x60000000, 0x10000000), (0x10000000, 0x60000000))
            cases = [dict(z0=z0, z1=z1, material=m) for (z0, z1), m in product(depths, materials)]
        for packet, material in product((VERTICES, VERTICES+4, VERTICES+8, VERTICES+12,
                                         POLYGON, POLYGON+4, POLYGON+8,
                                         OBJECT+2, OBJECT+10, OBJECT+14, CURSOR,
                                         BUCKETS+4, DATA['_g_lisaScenePolygon'],
                                         DATA['_g_lisaSceneVertices'], DATA['_g_lisaSceneCommandCursor'],
                                         DATA['_g_lisaSceneActiveObject'], DATA['_g_lisaDepthBuckets'],
                                         SHADE_GLOBAL), (0, 100)):
            cases.append(dict(packet=packet, material=material))
        cases += [dict(index0=i, index1=j) for i, j in
                  ((1, 0), (1, 1), (0xffffffff, 0), (0x40000000, 0x40000001),
                   (0x80000000, 0x80000001), (0xaaaaaaaa, 0xaaaaaaab))]
        cases += [dict(**{name: value}) for name in ('polygon', 'vertices', 'cursor', 'packet', 'object', 'buckets')
                  for value in (0, 0xfffffff0, END-4)]
        cases += [dict(readonly=[page]) for page in (PACKET, CURSOR, BUCKETS, DATA['_g_lisaScenePolygon'] & ~4095)]
        cases += [dict(shade=v) for v in (0, 1, 0xffffffff)]
        cases += [dict(opcode=v) for v in (0, 0xffff, 0x80000000, 0xffffffff)]
        rng = Random(self.rva)
        cases += [dict(z0=rng.getrandbits(32), z1=rng.getrandbits(32),
                       coords=[rng.getrandbits(32) for _ in range(4)],
                       payloads=[rng.getrandbits(32) for _ in range(3)],
                       opcode=rng.getrandbits(32), material=rng.randrange(-32768, 32768))
                  for _ in range(128)]
        return cases

    def compare(self, bodies):
        return [row(str(i)+':'+json.dumps(case, sort_keys=True), self.capture(None, case),
                    {name: self.capture(body, case) for name, body in bodies.items()})
                for i, case in enumerate(self.cases())]
