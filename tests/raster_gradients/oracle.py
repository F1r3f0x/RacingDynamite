"""Observe texture gradients, partial division faults and correction tables."""
from itertools import product
from random import Random
import struct

from unicorn import UC_HOOK_INTR, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_EBX, UC_X86_REG_ECX, UC_X86_REG_EDX, UC_X86_REG_ESP
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, VALUES, OriginalImage, digest, row, words

ENTRY, CALLER, CALL = 0x64ea80, 0x45ca50, 0x45ccb6
SHA = '83c0abc6600657871b1ca05baeb39fc3977b6e154ebcfe7578ce339495cfb7aa'
CALLER_SHA = '4458bb7690590a3289e6ce7d99b3a80338382fe2afc3b67a25891b2af0e5f8bf'
VERTICES,SCRATCH,GRADIENTS,U,V = 0x4bad74,0x4badf4,0x4bada4,0x4badb4,0x4badd4
DATA = dict(_g_triangleVertices=VERTICES,_g_triangleGradientScratch=SCRATCH,
            _g_triangleTextureGradients=GRADIENTS,_g_triangleEdgeUCorrections=U,_g_triangleEdgeVCorrections=V)


class Oracle(OriginalImage):
    targets={}
    data_targets=DATA

    def __init__(self,root):
        from raster_gradients.original_pixels import verify
        verify(root)
        from windows_tracking import load_target
        import pefile
        pe=pefile.PE(data=load_target(root)[1])
        code=pe.get_data(CALLER-BASE,1813)
        calls=[CALLER+i for i in range(len(code)-4) if code[i]==0xe8 and CALLER+i+5+struct.unpack_from('<i',code,i+1)[0]==ENTRY]
        assert len(calls)==1
        super().__init__(root,ENTRY,380,SHA,CALLER,calls[0],1813,CALLER_SHA)
        parents = ((0x5d170,1569,'d1d8d33f6f947f949ae7160d07da0fcc3e66d4a67168ad30c5eb80fa62f175f7'),
                   (0x5d8a0,1805,'78d4b4b04194828bc6b6683a6890568822a230369f947edda82cb6222c4640c4'),
                   (0x5dfb0,1561,'739bf60339f6915a8460f79fdaeb474af0426aab014e2b386bd74c2e37ac433e'))
        for rva,size,expected in parents:
            instructions=pe.get_data(rva,size)
            assert digest(instructions)==expected
            calls=[rva+BASE+i for i in range(size-4) if instructions[i]==0xe8
                   and rva+BASE+i+5+struct.unpack_from('<i',instructions,i+1)[0]==ENTRY]
            assert len(calls)==1

    def capture(self,code,values):
        e=self.mapped((),code)
        e.mem_write(VERTICES,words(*values))
        for address,size in ((SCRATCH,32),(GRADIENTS,8),(U,32),(V,32)):
            e.mem_write(address,b'\xaf'*size)
        trace=[]
        interrupts=[]
        def access(uc,_kind,address,size,value,op):
            if op=='read': value=int.from_bytes(uc.mem_read(address,size),'little')
            trace.append((op,address,size,value&((1<<(size*8))-1)))
        def interrupt(uc,number,_data):
            interrupts.append(number)
            uc.emu_stop()
        for start,size in ((VERTICES,48),(SCRATCH,32),(GRADIENTS,8),(U,32),(V,32)):
            e.hook_add(UC_HOOK_MEM_READ,access,'read',begin=start,end=start+size-1)
            e.hook_add(UC_HOOK_MEM_WRITE,access,'write',begin=start,end=start+size-1)
        e.hook_add(UC_HOOK_INTR,interrupt)
        # The original leaves EBX at the shared vertices. Its cdecl successor
        # preserves EBX. The raster parents' next instruction sequences are
        # inspected separately before a production change.
        e.emu_start(ENTRY if code is None else CANDIDATE,0x920000,count=100000)
        returned=e.reg_read(UC_X86_REG_EIP)==0x920000
        assert returned or interrupts
        if returned:
            assert e.reg_read(UC_X86_REG_ESP)==STACK+4
            for reg,value in zip(PRESERVED,VALUES):
                if code is not None or reg!=UC_X86_REG_EBX:
                    assert e.reg_read(reg)==value
        return dict(final=dict(returned=returned,interrupts=interrupts,
                     state=[digest(e.mem_read(a,s)) for a,s in ((SCRATCH,32),(GRADIENTS,8),(U,32),(V,32))]),
                    accesses=trace)

    def compare(self,bodies):
        base=(20,10,40,30,80,60,0x3000,0x5000,0x5000,0x6000,0x8000,0x9000)
        cases=[base,(0,0,0,0,0,0,*base[6:])]
        for y1,y2 in product((0,1,4,60,-1,0x7fffffff,-0x80000000),repeat=2):
            cases.append((20,0,40,y1,80,y2,*base[6:]))
        rng=Random(ENTRY)
        cases.extend(tuple(rng.getrandbits(32) for _ in range(12)) for _ in range(256))
        return [row(str(case),self.capture(None,case),{name:self.capture(body,case) for name,body in bodies.items()}) for case in cases]
