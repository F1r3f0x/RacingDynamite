"""Compare edge increments and initial fractional row state."""
from itertools import product
from random import Random
import struct

import pefile
from unicorn import Uc,UcError,UC_ARCH_X86,UC_MODE_32,UC_HOOK_INTR,UC_HOOK_MEM_INVALID,UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE,UC_PROT_READ
from unicorn.x86_const import UC_X86_REG_ESI,UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EFLAGS
from table_init.contract import BASE,STACK,CANDIDATE,STOP,PRESERVED,VALUES,digest,row,words
from windows_tracking import load_target

ENTRY=0x64f4d0
SHA='26ecf3f443aeac09a0baa2abe2104e6a883bf3b7d9c45d1fa3c20272dc944383'
STATE,AREA,EDGE,END=0x4baea4,0x760000,0x760100,0x761000
DATA={'_g_triangleEdgeSteps':STATE}

class Oracle:
    targets={}
    data_targets=DATA
    def __init__(self,root):
        from raster_gradients.original_pixels import verify
        verify(root)
        self.target,raw=load_target(root)
        pe=pefile.PE(data=raw)
        assert digest(pe.get_data(ENTRY-BASE,199))==SHA
        sites=[]
        for section in pe.sections:
            code=section.get_data()
            for i,opcode in enumerate(code[:-4]):
                if opcode in (0xe8,0xe9):
                    address=BASE+section.VirtualAddress+i
                    if address+5+struct.unpack_from('<i',code,i+1)[0]==ENTRY:
                        sites.append(address)
        assert sites==[0x64ec18,0x64ec58,0x64f005,0x64f091,0x64f125,0x64f1b1]
        assert all(struct.unpack('<I',pe.get_data(reloc.rva,4))[0]!=ENTRY
                   for block in pe.DIRECTORY_ENTRY_BASERELOC for reloc in block.entries if reloc.type==3)
        self.image=pe.get_memory_mapped_image()
        self.image_size=pe.OPTIONAL_HEADER.SizeOfImage
    def capture(self,body,case):
        e=Uc(UC_ARCH_X86,UC_MODE_32)
        e.mem_map(BASE,self.image_size)
        e.mem_write(BASE,self.image)
        e.mem_map(AREA,END-AREA)
        e.mem_write(AREA,b'\xc5'*(END-AREA))
        e.mem_write(STATE,b'\x8e'*32)
        ptr=case.get('edge',EDGE)
        if AREA<=ptr<=END-32 or STATE<=ptr<=STATE+32:
            e.mem_write(ptr,words(*case.get('values',(512,100,10240,2000,128,256,333,777))))
        e.mem_map(STACK&~4095,4096)
        e.reg_write(UC_X86_REG_ESP,STACK)
        e.reg_write(UC_X86_REG_EFLAGS,0x202)
        for reg,value in zip(PRESERVED,VALUES):
            e.reg_write(reg,value)
        e.mem_write(STACK,words(STOP,ptr))
        if body is None:
            e.reg_write(UC_X86_REG_ESI,ptr)
        else:
            e.mem_map(CANDIDATE,4096)
            e.mem_write(CANDIDATE,body)
        if case.get('readonly'):
            e.mem_protect(STATE&~4095,4096,UC_PROT_READ)
        trace,interrupts,faults=[],[],[]
        def access(uc,_kind,address,size,value,op):
            if op=='read':value=int.from_bytes(uc.mem_read(address,size),'little')
            trace.append((op,address,size,value&((1<<(size*8))-1)))
        def interrupt(uc,number,_data):
            interrupts.append(number)
            uc.emu_stop()
        def fault(uc,kind,address,size,_value,_data):
            faults.append((kind,address,size))
            return False
        for start,size in ((STATE,32),(AREA,END-AREA)):
            e.hook_add(UC_HOOK_MEM_READ,access,'read',begin=start,end=start+size-1)
            e.hook_add(UC_HOOK_MEM_WRITE,access,'write',begin=start,end=start+size-1)
        e.hook_add(UC_HOOK_MEM_INVALID,fault)
        e.hook_add(UC_HOOK_INTR,interrupt)
        try:e.emu_start(ENTRY if body is None else CANDIDATE,STOP,count=100000)
        except UcError:
            if not faults:raise
        returned=e.reg_read(UC_X86_REG_EIP)==STOP
        if returned:
            assert e.reg_read(UC_X86_REG_ESP)==STACK+4
            for reg,value in zip(PRESERVED,VALUES):
                if body is None and reg==UC_X86_REG_ESI:value=ptr
                assert e.reg_read(reg)==value
        else:assert interrupts or faults
        return dict(final=dict(returned=returned,faults=faults,interrupts=interrupts,
                     state=e.mem_read(STATE,32).hex(),arena=digest(e.mem_read(AREA,END-AREA))),
                    accesses=trace)
    def compare(self,bodies):
        cases=[{}, {'edge':0},{'edge':END-28},{'readonly':True},{'edge':STATE},{'edge':STATE+8}]
        for height,dx in product((0,1,3,4,64,65,-1,-0x80000000),(0,65536,65537,-1,-0x80000000)):
            cases.append(dict(values=(0,12,dx,12+height,123,456,234,678)))
        rng=Random(ENTRY)
        cases.extend(dict(values=tuple(rng.getrandbits(32) for _ in range(8))) for _ in range(128))
        return [row(str(case),self.capture(None,case),{n:self.capture(b,case) for n,b in bodies.items()}) for case in cases]
