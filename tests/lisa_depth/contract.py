"""Authenticated whole-function depth-list effects, including writable aliases."""
import hashlib
import json
from pathlib import Path
import random
import struct
import sys

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_MEM_WRITE
from unicorn.x86_const import (UC_X86_REG_ESP, UC_X86_REG_EIP, UC_X86_REG_EAX,
    UC_X86_REG_EBX, UC_X86_REG_ESI, UC_X86_REG_EDI, UC_X86_REG_EBP,
    UC_X86_REG_FPCW, UC_X86_REG_FPTAG)

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT/'tools'))
from matching_core import Coff
from verify_matching import address_correspondences
from windows_tracking import inventory, load_target

target, raw = load_target(ROOT)
sha = lambda b: hashlib.sha256(b).hexdigest()
assert sha(raw) == target['sha256'].lower()
pe = pefile.PE(data=raw, fast_load=True)
base = pe.OPTIONAL_HEADER.ImageBase
image = pe.get_memory_mapped_image()
image_size = (pe.OPTIONAL_HEADER.SizeOfImage + 4095) & ~4095
assert sha(pe.get_data(0x4b570,107)) == '6fcfb3b45f92570bc00bda46ef6dde882200b524e6edb32772f22e54803ca4b6'
mapped = address_correspondences(ROOT, target, inventory(ROOT),
    json.loads((ROOT/'decomp/matching.json').read_bytes())['global_symbols'])
entry, candidate_entry = base+0x4b570, 0x740000
symbol = '_Lisa_FlattenDepthBuckets'
arena, arena_size = 0x800000, 0x20000
nodes, output, buckets = arena+0x1000, arena+0x8000, arena+0x10000
stack, stop = 0x8fe000, 0x8ffff0

def linked_body(raw):
    obj = Coff(raw)
    code, refs = obj.function(symbol)
    data = bytearray(code)
    bound = {**mapped, **obj.code_labels(symbol,candidate_entry)}
    for offset,name,kind in refs:
        assert name in bound and kind in (6,20)
        addend = struct.unpack_from('<I',data,offset)[0]
        value = addend+bound[name]-(candidate_entry+offset+4 if kind==20 else 0)
        struct.pack_into('<I',data,offset,value&0xffffffff)
    return bytes(data)

def cases():
    yield 'empty', dict(roots=[],nodes=[])
    for bucket in (0,1,2999,5998,5999):
        for packet in (0,0x12345678,0xffffffff):
            yield f'single-{bucket}-{packet:x}',dict(roots=[[bucket,0]],nodes=[[packet,None]])
    yield 'descending-and-shared-tail',dict(roots=[[0,0],[5999,1],[3000,2]],
        nodes=[[0x11,None],[0x22,0],[0x33,0]])
    yield 'zero-is-a-packet',dict(roots=[[5999,0]],nodes=[[0,1],[0x22,2],[0,None]])
    yield 'head-link-redirect',dict(roots=[[5999,0]],
        nodes=[['node:2',1],[0x11,None],[0x22,None]],output='head-next')
    yield 'head-null-test-before-store',dict(roots=[[5999,0]],
        nodes=[['node:2',None],[0x11,None],[0x22,None]],output='head-next')
    yield 'inner-link-redirect',dict(roots=[[5999,0]],
        nodes=[['node:3',1],['node:3',2],[0x22,None],[0x33,None]],output='node1-packet')
    yield 'future-bucket-created-by-output',dict(roots=[[5999,0]],
        nodes=[['node:1',None],[0x22,None]],output='bucket5998')
    yield 'current-bucket-cleared-after-output',dict(roots=[[5999,0]],
        nodes=[['node:1',None],[0x22,None]],output='bucket5999')
    for alias in ('bucket-global','output-global'):
        yield alias,dict(roots=[[5999,0]],nodes=[[0x12345678,None]],output=alias)
    rng = random.Random(0x4b570)
    for trial in range(8):
        records=[];roots=[]
        for b in sorted(rng.sample(range(6000),8)):
            first=len(records);length=rng.randrange(1,6);roots.append([b,first])
            for i in range(length):
                records.append([rng.getrandbits(32),len(records)+1 if i+1<length else None])
        yield f'disjoint-{trial}',dict(roots=roots,nodes=records)

def one(body, spec):
    u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(base,image_size);u.mem_write(base,image)
    u.mem_map(arena,arena_size);u.mem_write(arena,b'\xa5'*arena_size)
    u.mem_map(0x8f0000,0x10000)
    if body is not None:
        assert len(body)<4096
        u.mem_map(candidate_entry,4096);u.mem_write(candidate_entry,body)
    def put(a,v):u.mem_write(a,struct.pack('<I',v&0xffffffff))
    u.mem_write(buckets,b'\0'*(6002*4))
    for i,(packet,nxt) in enumerate(spec['nodes']):
        if isinstance(packet,str):packet=nodes+8*int(packet.split(':')[1])
        put(nodes+8*i,packet);put(nodes+8*i+4,0 if nxt is None else nodes+8*nxt)
    for b,n in spec['roots']:put(buckets+4*b,nodes+8*n)
    locations={'head-next':nodes+4,'node1-packet':nodes+8,
        'bucket5998':buckets+5998*4,'bucket5999':buckets+5999*4,
        'bucket-global':mapped['_g_lisaDepthBuckets'],
        'output-global':mapped['_g_lisaDrawCommands']}
    out=locations.get(spec.get('output'),output)
    put(mapped['_g_lisaDepthBuckets'],buckets);put(mapped['_g_lisaDrawCommands'],out)
    put(stack,stop);u.reg_write(UC_X86_REG_ESP,stack)
    regs=[UC_X86_REG_EBX,UC_X86_REG_ESI,UC_X86_REG_EDI,UC_X86_REG_EBP]
    for i,r in enumerate(regs):u.reg_write(r,0x11111000+i)
    u.reg_write(UC_X86_REG_FPCW,0x037f);u.reg_write(UC_X86_REG_FPTAG,0xffff)
    writes=[]
    def write(engine,kind,a,n,v,unused):
        if base<=a<base+image_size or arena<=a<arena+arena_size:
            writes.append((a,n,v&((1<<(8*n))-1)))
        elif not 0x8f0000<=a<a+n<=0x900000:raise ValueError(f'external write {a:#x}')
    u.hook_add(UC_HOOK_MEM_WRITE,write)
    u.emu_start(entry if body is None else candidate_entry,stop,count=1000000)
    assert u.reg_read(UC_X86_REG_EIP)==stop and u.reg_read(UC_X86_REG_ESP)==stack+4
    assert [u.reg_read(r)for r in regs]==[0x11111000+i for i in range(4)]
    assert u.reg_read(UC_X86_REG_FPCW)==0x037f and u.reg_read(UC_X86_REG_FPTAG)==0xffff
    summary=dict(image=sha(u.mem_read(base,image_size)),arena=sha(u.mem_read(arena,arena_size)),
        returned=u.reg_read(UC_X86_REG_EAX),write_count=len(writes))
    return summary,writes,u

def compare(variants):
    result=[]
    for label,spec in cases():
        original,ordered,reference=one(None,spec);comparisons={}
        for name,body in variants.items():
            actual,writes,vm=one(body,spec)
            changed=sorted({a+i for a,n,v in ordered+writes for i in range(n)})
            first=next((a for a in changed if reference.mem_read(a,1)!=vm.mem_read(a,1)),None)
            comparisons[name]=dict(final_equal=actual==original,ordered_writes_equal=writes==ordered,
                first_different_byte=hex(first)if first is not None else None)
        result.append(dict(case=label,inputs=spec,original=original,comparisons=comparisons))
    return result
