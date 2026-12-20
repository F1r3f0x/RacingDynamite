"""Compare the complete shadow-triangle producer with authenticated original data."""
import json
import struct
from itertools import product
from random import Random

import pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32, CS_OP_MEM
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
    0x4cf00: ('Lisa_EmitShadowTriangle',492,20,20,36,'819ac3bbe9db248df899ec99e297079579fa6c070767aca79a015d7239d1fa5f'),
}
DATA = {'_g_lisaScenePolygon': 0x50dddc, '_g_lisaSceneVertices': 0x50dd8c,
        '_g_lisaSceneCommandCursor': 0x4cdc84, '_g_lisaSceneActiveObject': 0x50dd28,
        '_g_lisaDepthBuckets': 0x63b5e8,
        '_g_lisaRasterClipLeftFixed':0x49ca2c,'_g_lisaRasterClipRightBound':0x49ca34,
        '_g_lisaRasterClipTopBound':0x49ca30,'_g_lisaRasterClipBottomBound':0x49ca38,
        '_g_lisaSceneOrientationMask':0x49c9a8,'_g_lisaActiveShadeTable':0x63b5f0}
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
        self.target, raw = load_target(root)
        p = pefile.PE(data=raw)
        assert p.OPTIONAL_HEADER.ImageBase == BASE
        assert digest(raw) == self.target['sha256'].lower()
        assert digest(p.get_data(rva, self.extent)) == expected
        mapping=json.loads((root/'decomp/matching.json').read_text())['global_symbols']
        assert all(mapping[name]['va']==address for name,address in DATA.items())
        decoder=Cs(CS_ARCH_X86,CS_MODE_32);decoder.detail=True
        first_globals=[]
        for instruction in decoder.disasm(p.get_data(rva,self.extent),BASE+rva):
            for operand in instruction.operands:
                if operand.type==CS_OP_MEM and operand.mem.base==0 and operand.mem.index==0:
                    address=operand.mem.disp & 0xffffffff
                    if address not in first_globals:first_globals.append(address)
        roles=('_g_lisaScenePolygon','_g_lisaSceneVertices','_g_lisaRasterClipLeftFixed',
               '_g_lisaRasterClipRightBound','_g_lisaRasterClipTopBound','_g_lisaRasterClipBottomBound',
               '_g_lisaSceneOrientationMask','_g_lisaSceneCommandCursor','_g_lisaActiveShadeTable','_g_lisaSceneActiveObject','_g_lisaDepthBuckets')
        assert first_globals==[DATA[name] for name in roles]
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
                  '_g_lisaDepthBuckets': case.get('buckets', BUCKETS),
                  '_g_lisaRasterClipLeftFixed':case.get('left',0),
                  '_g_lisaRasterClipRightBound':case.get('right',4096),
                  '_g_lisaRasterClipTopBound':case.get('top',0),
                  '_g_lisaRasterClipBottomBound':case.get('bottom',4096),
                  '_g_lisaSceneOrientationMask':case.get('mask',0),'_g_lisaActiveShadeTable':case.get('shade',SHADE_VALUE)}
        for name, address in DATA.items():
            put(address, values[name])
        put(SHADE_GLOBAL, case.get('shade', SHADE_VALUE))
        coords = case.get('coords',(256,256,256,1280,1280,256))
        depths = (case.get('z0',2501),case.get('z1',2600),case.get('z2',2611))
        for i in range(3):
            for j,value in enumerate((coords[2*i],coords[2*i+1],depths[i])):
                put(VERTICES+i*12+j*4,value)
        poly_words=(case.get('opcode',self.slot|0xa5a50000),case.get('index0',0),
                    case.get('index1',1),case.get('index2',2),case.get('payload',0x34567890))
        for i,value in enumerate(poly_words):put(POLYGON+i*4,value)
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
        shapes={
            'visible':(256,256,256,1280,1280,256),
            'reverse':(256,256,1280,256,256,1280),
            'collinear':(256,256,512,512,1280,1280),
            'same':(256,256,256,256,256,256),
            'left':(-1024,256,-1024,1280,-256,256),
            'right':(4352,256,4352,1280,5120,256),
            'top':(256,-1024,256,-256,1280,-1024),
            'bottom':(256,4352,256,5120,1280,4352),
            'partial':(-256,256,256,1280,1280,256),
            'edge':(0,0,0,4096,4096,0),
            'huge':(0x80000000,0,0,0x7fffffff,0x7fffffff,0x80000000),
        }
        cases=[dict(coords=xy,mask=mask,material=m) for xy,mask,m in
               product(shapes.values(),(0,-1,1,0x80000000),(0,100))]
        depths=((200,200,200),(200,200,201),(199,199,199),(490,491,491),
                (496,496,496),(40000,40000,40000),(31999,32000,32001),(-1,301,301),
                (0x7fffffff,0x7fffffff,603),(0x80000000,0x80000000,601),
                (0x60000000,0x10000000,0x10000000))
        cases += [dict(z0=a,z1=b,z2=c,material=m) for (a,b,c),m in
                  product(depths,(-32768,-1,0,99,100,101,32767))]
        cases += [dict(packet=p,material=m) for p,m in product(
            (VERTICES,VERTICES+4,VERTICES+8,VERTICES+12,VERTICES+24,
             POLYGON,POLYGON+4,POLYGON+8,OBJECT+2,OBJECT+10,OBJECT+14,CURSOR,
             BUCKETS+4,DATA['_g_lisaScenePolygon']-4,DATA['_g_lisaScenePolygon'],
             DATA['_g_lisaSceneCommandCursor'],DATA['_g_lisaDepthBuckets'],
             DATA['_g_lisaRasterClipLeftFixed']),(0,100))]
        cases += [dict(cursor=DATA['_g_lisaSceneCommandCursor']-8,
                       overrides=[(DATA['_g_lisaSceneCommandCursor']-8,PACKET)])]
        cases += [dict(index0=a,index1=b,index2=c) for a,b,c in
                  ((2,1,0),(1,1,1),(0xffffffff,0,1),(0x40000000,0x40000001,0x40000002),
                   (0x80000000,0x80000001,0x80000002),(0xaaaaaaaa,0xaaaaaaab,0xaaaaaaac))]
        cases += [dict(**{name:value}) for name in ('polygon','vertices','cursor','packet','object','buckets')
                  for value in (0,0xfffffff0,END-4)]
        cases += [dict(readonly=[page]) for page in
                  (PACKET,CURSOR,BUCKETS,DATA['_g_lisaScenePolygon']&~4095,
                   DATA['_g_lisaSceneCommandCursor']&~4095)]
        cases += [dict(left=0x7fffffff),dict(right=0x80000000),dict(top=0x7fffffff),dict(bottom=0x80000000),
                  dict(left=256,right=256,top=256,bottom=256)]
        cases += [dict(z0=a,z1=b,z2=c,material=m) for (a,b,c),m in product(
            ((399,399,399),(400,400,400),(405,405,406),(410,410,412)),(-32768,99,100,210,32767))]
        cases += [dict(polygon=END-n) for n in (8,12,16,20)]
        cases += [dict(packet=DATA['_g_lisaActiveShadeTable']-n) for n in (0,4,28,32)]
        rng=Random(self.rva)
        cases += [dict(z0=rng.getrandbits(32),z1=rng.getrandbits(32),z2=rng.getrandbits(32),
                       coords=[rng.getrandbits(32) for _ in range(6)],
                       mask=rng.getrandbits(32),opcode=rng.getrandbits(32),payload=rng.getrandbits(32),
                       left=0x80000000,right=0x7fffffff,top=0x80000000,bottom=0x7fffffff,
                       material=rng.randrange(-32768,32768)) for _ in range(128)]
        return cases

    def compare(self, bodies):
        return [row(str(i)+':'+json.dumps(case, sort_keys=True), self.capture(None, case),
                    {name: self.capture(body, case) for name, body in bodies.items()})
                for i, case in enumerate(self.cases())]
