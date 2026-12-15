"""Generate native packet/link controls with the authenticated whole original caller."""
from itertools import product
import struct

from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP
from table_init.contract import BASE, STACK, STOP, words
from oracle import Oracle, SPECS, RAM, END, VERTICES, OBJECT, CURSOR, PACKET, BUCKETS, SHADE_GLOBAL, SHADE_VALUE, CALLER

MESH, OBJECT_LIST, SUBMESHES, SHEETS, CAMERA = 0x760100, 0x760400, 0x760410, 0x760420, 0x760500
GLOBALS = {'camera':0x63c5f0,'objects':0x63c5cc,'submeshes':0x63c5fc,
           'sheets':0x63c5c8,'commands':0x63b600,'packets':0x63c600,'buckets':0x63b5e8}
PACKET_WORDS = 44
COLOR, UV0, UV1 = 0x34567890, 0x11223344, 0x55667788


def inputs():
    pairs=((199,199),(200,201),(201,200),(201,201),(490,491),(491,490),
           (2501,2600),(31999,32000),(32000,32000),(64000,65000))
    return [dict(z0=z0,z1=z1,material=m,count=n) for (z0,z1),m,n in
            product(pairs,(-32768,-1,0,99,100,101,32767),(1,2,3))]


def one(oracle, case):
    e=Uc(UC_ARCH_X86,UC_MODE_32)
    e.mem_map(BASE,oracle.size);e.mem_write(BASE,oracle.image)
    e.mem_map(RAM,END-RAM);e.mem_write(RAM,b'\xa5'*(END-RAM))
    def put(a,v):e.mem_write(a,words(v))
    def get(a):return struct.unpack('<I',e.mem_read(a,4))[0]
    for name,value in (('camera',CAMERA),('objects',OBJECT_LIST),('submeshes',SUBMESHES),
                       ('sheets',SHEETS),('commands',CURSOR),('packets',PACKET),('buckets',BUCKETS)):
        put(GLOBALS[name],value)
    e.mem_write(CAMERA,bytes(168));put(CAMERA+0x60,1)
    put(0x49c9b4,0);put(0x49c9ac,0)
    put(OBJECT+8,0);e.mem_write(OBJECT+30,struct.pack('<h',case['material']))
    put(OBJECT_LIST,OBJECT);put(SUBMESHES,MESH);put(SUBMESHES+4,VERTICES);put(SHEETS,0x767000)
    put(SHADE_GLOBAL,SHADE_VALUE)
    e.mem_write(BUCKETS,bytes(6000*4))
    put(MESH,2);put(MESH+4,case['count'])
    for i,xyz in enumerate(((256,512,case['z0']),(1280,1536,case['z1']))):
        for j,v in enumerate(xyz):put(VERTICES+i*12+j*4,v)
    for i in range(case['count']):
        poly=MESH+32+i*oracle.advance
        put(poly,oracle.slot | 0xa5a50000);put(poly+4,i%2)
        if oracle.point:put(poly+8,COLOR+i)
        else:
            put(poly+8,(i+1)%2)
            if oracle.slot==13:
                put(poly+12,UV0+i);put(poly+16,UV1+i);put(poly+20,COLOR+i)
            else:put(poly+12,COLOR+i)
    e.mem_map(STACK&~4095,4096);put(STACK,STOP);e.reg_write(UC_X86_REG_ESP,STACK)
    e.emu_start(CALLER,STOP,count=100000)
    assert e.reg_read(UC_X86_REG_EIP)==STOP and e.reg_read(UC_X86_REG_ESP)==STACK+4
    assert e.reg_read(UC_X86_REG_EAX)==0
    n=get(CAMERA+0x68);assert n<=case['count']
    assert get(0x4cdc84)==CURSOR+8*n and get(0x50dd6c)==0
    assert get(0x50dddc)==MESH+32+case['count']*oracle.advance
    assert get(CURSOR+n*8)==0
    offsets,next_indices=[-1]*3,[-1]*3
    for i in range(n):
        p=get(CURSOR+8*i);assert p==PACKET+i*oracle.packet_size
        offsets[i]=(p-PACKET)//4
        previous=get(CURSOR+8*i+4)
        assert previous==0 or CURSOR<=previous<CURSOR+8*i and (previous-CURSOR)%8==0
        next_indices[i]=(previous-CURSOR)//8 if previous else -1
    heads=[]
    for i in range(6000):
        value=get(BUCKETS+i*4)
        if value:
            assert CURSOR<=value<CURSOR+n*8 and (value-CURSOR)%8==0
            heads.append((i,(value-CURSOR)//8))
    assert len(heads)<=3
    return dict(**case,emitted=n,packet_words=list(struct.unpack('<44I',e.mem_read(PACKET,176))),
                offsets=offsets,next=next_indices,heads=heads)


def controls(root,rva):
    oracle=Oracle(root,rva)
    return [one(oracle,case) for case in inputs()]


def render(root,rva):
    rows=controls(root,rva);slot=SPECS[rva][2]
    text=['/* Authenticated original caller outputs; regenerate with original_controls.py. */',
          '#include <stdint.h>',f'#define PRIMITIVE_SLOT {slot}',f'#define PRIMITIVE_ADVANCE {SPECS[rva][3]}',
          'typedef struct PrimitiveCase {',
          '    int32_t z0, z1, material;',
          '    uint32_t count, emitted, packet_words[44];',
          '    int32_t offsets[3], next[3];',
          '    uint32_t used_buckets;',
          '    int32_t bucket_index[3], bucket_head[3];',
          '} PrimitiveCase;','static const PrimitiveCase primitive_cases[] = {']
    array=lambda values:'{'+','.join(str(v) for v in values)+'}'
    for r in rows:
        indices=[h[0] for h in r['heads']]+[-1]*(3-len(r['heads']))
        heads=[h[1] for h in r['heads']]+[-1]*(3-len(r['heads']))
        packets='{'+','.join(f'0x{v:08x}u' for v in r['packet_words'])+'}'
        text.append('    {'+','.join((str(r['z0']),str(r['z1']),str(r['material']),str(r['count']),
                    str(r['emitted']),packets,array(r['offsets']),array(r['next']),str(len(r['heads'])),array(indices),array(heads)))+'},')
    return '\n'.join([*text,'};','']),rows


def verify(root,rva,directory):
    text,rows=render(root,rva)
    assert (directory/f'expected_{SPECS[rva][2]}.h').read_text()==text
    return rows
