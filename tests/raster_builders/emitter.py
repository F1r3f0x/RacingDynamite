"""Compare complete edge records and normalize the private register protocol."""
from itertools import product
from random import Random
import struct

import pefile
from unicorn import Uc,UcError,UC_ARCH_X86,UC_MODE_32,UC_HOOK_MEM_INVALID,UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE,UC_PROT_READ
from unicorn.x86_const import (UC_X86_REG_EAX,UC_X86_REG_ECX,UC_X86_REG_EDX,UC_X86_REG_EBX,
                              UC_X86_REG_ESI,UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EFLAGS)
from table_init.contract import BASE,STACK,STOP,CANDIDATE,PRESERVED,VALUES,digest,row,words
from windows_tracking import load_target

STATE,U,V=0x4baea4,0x4badb4,0x4badd4
GLOBALS=0x4bad60
AREA,END,PROTOCOL=0x760000,0x761000,0x770000
REGISTERS=(UC_X86_REG_EAX,UC_X86_REG_ESI,UC_X86_REG_EDX,UC_X86_REG_EBX,UC_X86_REG_ECX)
SPECS={
 'raw':(0x64f1e0,51,'a236e05fa139724a52b65926d5407dead47076e422411d8a02528937d2c48811',[6614132,6615361,6615507]),
 'corrected':(0x64f220,70,'39c7e37061dbb0ba74b5e5735eee6081a8d152da7a6391807d978cc1e9c0bbe6',[6614068,6615073,6615219])}

class Oracle:
    targets={}
    def __init__(self,root,kind):
        from raster_gradients.original_pixels import verify
        verify(root)
        self.entry,size,expected,sites=SPECS[kind]
        self.data_targets={'_g_triangleEdgeSteps':STATE}
        if kind=='corrected':self.data_targets.update(_g_triangleEdgeUCorrections=U,_g_triangleEdgeVCorrections=V)
        self.target,raw=load_target(root)
        pe=pefile.PE(data=raw)
        assert digest(pe.get_data(self.entry-BASE,size))==expected
        found=[]
        for section in pe.sections:
            code=section.get_data()
            for i in range(len(code)-4):
                if code[i] in (0xe8,0xe9):
                    address=BASE+section.VirtualAddress+i
                    if address+5+struct.unpack_from('<i',code,i+1)[0]==self.entry:found.append(address)
        assert found==sites
        assert all(struct.unpack('<I',pe.get_data(reloc.rva,4))[0]!=self.entry
                   for block in pe.DIRECTORY_ENTRY_BASERELOC for reloc in block.entries if reloc.type==3)
        self.image=pe.get_memory_mapped_image()
        self.image_size=pe.OPTIONAL_HEADER.SizeOfImage
    def capture(self,body,case):
        e=Uc(UC_ARCH_X86,UC_MODE_32)
        e.mem_map(BASE,self.image_size);e.mem_write(BASE,self.image)
        e.mem_map(AREA,END-AREA);e.mem_write(AREA,b'\x9a'*(END-AREA))
        e.mem_map(PROTOCOL,4096)
        e.mem_write(STATE,words(0,0,*case.get('steps',(0x10203040,0xfedc1234)),0,0,0,case.get('x_step',0x17824)))
        e.mem_write(U,words(*case.get('u',tuple(i*0x12345 for i in range(8)))))
        e.mem_write(V,words(*case.get('v',tuple(0x87654-i*0x23012 for i in range(8)))))
        arguments=(*case.get('uvx',(0x12345678,0x87654321,0x12847)),case.get('output',AREA),case.get('count',3))
        e.mem_write(PROTOCOL,words(*arguments))
        e.mem_map(STACK&~4095,4096);e.mem_write(STACK,words(STOP,PROTOCOL))
        e.reg_write(UC_X86_REG_ESP,STACK);e.reg_write(UC_X86_REG_EFLAGS,0x202)
        for reg,value in zip(PRESERVED,VALUES):e.reg_write(reg,value)
        if body is None:
            for reg,value in zip(REGISTERS,arguments):e.reg_write(reg,value)
        else:
            e.mem_map(CANDIDATE,4096);e.mem_write(CANDIDATE,body)
        if case.get('readonly'):e.mem_protect(AREA,END-AREA,UC_PROT_READ)
        accesses,faults=[],[]
        def access(uc,_kind,address,size,value,op):
            if op=='read':value=int.from_bytes(uc.mem_read(address,size),'little')
            accesses.append((op,address,size,value&((1<<(size*8))-1)))
        def fault(_uc,kind,address,size,_value,_data):
            faults.append((kind,address,size));return False
        regions=((AREA,END-AREA),(GLOBALS,0x200))
        for start,size in regions:
            e.hook_add(UC_HOOK_MEM_READ,access,'read',begin=start,end=start+size-1)
            e.hook_add(UC_HOOK_MEM_WRITE,access,'write',begin=start,end=start+size-1)
        e.hook_add(UC_HOOK_MEM_INVALID,fault)
        try:e.emu_start(self.entry if body is None else CANDIDATE,STOP,count=100000)
        except UcError:
            if not faults:raise
        returned=e.reg_read(UC_X86_REG_EIP)==STOP
        protocol=None
        if returned:
            assert e.reg_read(UC_X86_REG_ESP)==STACK+4
            protocol=tuple(e.reg_read(reg) for reg in REGISTERS) if body is None else struct.unpack('<5I',e.mem_read(PROTOCOL,20))
            if body is not None:assert tuple(e.reg_read(reg) for reg in PRESERVED)==VALUES
        else:assert faults
        return dict(final=dict(returned=returned,faults=faults,protocol=protocol,
                         contents=[digest(e.mem_read(a,s)) for a,s in regions]),accesses=accesses)
    def compare(self,bodies):
        cases=[{}, {'output':0}, {'output':END-4}, {'output':END-8}, {'readonly':True},
               {'output':STATE}, {'output':U}, {'output':V}]
        for count,x in product((0,1,2,8,16,-1,0x10000,0x10001,0x8000,0x80000000,0x7fffffff),
                               (0,0x7fff,0x8000,0xffffffff)):
            cases.append(dict(count=count,uvx=(0x12345678,0x87654321,x)))
        rng=Random(self.entry)
        cases.extend(dict(count=rng.randrange(1,17),uvx=tuple(rng.getrandbits(32) for _ in range(3)),
                          steps=tuple(rng.getrandbits(32) for _ in range(2)),x_step=rng.getrandbits(32),
                          u=tuple(rng.getrandbits(32) for _ in range(8)),v=tuple(rng.getrandbits(32) for _ in range(8))) for _ in range(96))
        return [row(str(c),self.capture(None,c),{n:self.capture(b,c) for n,b in bodies.items()}) for c in cases]
