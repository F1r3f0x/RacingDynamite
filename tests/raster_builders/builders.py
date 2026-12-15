"""Observe complete builder schedules with explicit child-boundary effects."""
from itertools import product
import struct
import pefile
from unicorn import (Uc,UcError,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE,UC_HOOK_MEM_INVALID,
                     UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE,UC_PROT_READ)
from unicorn.x86_const import (UC_X86_REG_EAX,UC_X86_REG_ECX,UC_X86_REG_EDX,UC_X86_REG_EBX,
                              UC_X86_REG_ESI,UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EFLAGS)
from table_init.contract import BASE,STACK,STOP,CANDIDATE,PRESERVED,VALUES,digest,row,words
from windows_tracking import load_target

STATE,SPLIT,CONT,VIEWPORT=0x4baea4,0x4baec8,0x4baedc,0x63f2b0
GLOBALS=0x4bad60
AREA,EDGE,OUTPUT,END=0x760000,0x760100,0x761000,0x763000
REGISTERS=(UC_X86_REG_EAX,UC_X86_REG_ESI,UC_X86_REG_EDX,UC_X86_REG_EBX,UC_X86_REG_ECX)
SPECS={
 'raw':(0x64ec40,59,'31d786c6ae0152819d172f452e335972f98e2cf739cfc0821da8743c0ca791d3',[4574622,4574834,4575219,4578278,4578490,4578875]),
 'corrected':(0x64ec00,59,'3d7cf4d9c890809aee52eff06fe958abf5987150fee36ea62311c57118177390',[4574728,4575113,4575325,4578384,4578769,4578981]),
 'clipped-raw':(0x64f0c0,282,'481a1b8d63fbc07baff6bb008b9916fe07f4e5f7cc1c5a0cb7808e4f7c08fbb2',[4575894,4576106,4576643,4579534,4579746,4580283]),
 'clipped-corrected':(0x64efa0,282,'e10f563c0f702038ca423f24d915feeb909d74f16dad34b9eba4581dbe78209c',[4576000,4576537,4576749,4579640,4580177,4580389])}

class Oracle:
    def __init__(self,root,kind):
        from raster_gradients.original_pixels import verify
        verify(root)
        self.entry,size,expected,sites=SPECS[kind]
        self.corrected=kind.endswith('corrected')
        self.clipped=kind.startswith('clipped')
        self.original_children={'step':0x64f4d0,'emit':0x64f220 if self.corrected else 0x64f1e0}
        self.children={'step':0x741000,'emit':0x742000}
        self.targets={'_Gfx_InitializeTriangleEdgeSteps':self.children['step'],
                      '_Gfx_Emit'+('Corrected' if self.corrected else 'Raw')+'TriangleEdgeRecords':self.children['emit']}
        self.data_targets={'_g_triangleEdgeSteps':STATE}
        if self.clipped:
            self.original_children.update(split=0x64f270,clamp=0x64f489)
            self.children.update(split=0x743000,clamp=0x744000)
            self.targets.update(_Gfx_ClipAndSplitTriangleEdge=self.children['split'],
                                _Gfx_ClampTriangleEdgeRightEndpoint=self.children['clamp'])
            self.data_targets.update(_g_triangleEdgeContinuation=CONT,_g_triangleEdgeSplit=SPLIT,
                                     _g_triangleViewportState=VIEWPORT)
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
        self.image=pe.get_memory_mapped_image();self.image_size=pe.OPTIONAL_HEADER.SizeOfImage
    def capture(self,body,case):
        e=Uc(UC_ARCH_X86,UC_MODE_32)
        e.mem_map(BASE,self.image_size);e.mem_write(BASE,self.image)
        e.mem_map(AREA,END-AREA);e.mem_write(AREA,b'\x9a'*(END-AREA))
        e.mem_write(STATE,b'\xaf'*0x60)
        e.mem_write(VIEWPORT,words(case.get('top',0),64,0,64,0,case.get('bottom',16384),64,0,16384))
        packet=case.get('edge',EDGE);output=case.get('output',OUTPUT)
        if AREA<=packet<=END-32 or packet==STATE:
            e.mem_write(packet,words(*case.get('values',(512,256,1000,768,128,256,100000,200000))))
        e.mem_map(STACK&~4095,4096);e.mem_write(STACK,words(STOP,packet,output))
        e.reg_write(UC_X86_REG_ESP,STACK);e.reg_write(UC_X86_REG_EFLAGS,0x202)
        for reg,value in zip(PRESERVED,VALUES):e.reg_write(reg,value)
        if body is None:
            e.reg_write(UC_X86_REG_ESI,packet);e.reg_write(UC_X86_REG_EBX,output)
        else:
            e.mem_map(CANDIDATE,4096);e.mem_write(CANDIDATE,body)
        if case.get('readonly'):e.mem_protect(OUTPUT,4096,UC_PROT_READ)
        accesses,faults=[],[]
        def access(uc,_kind,address,size,value,op):
            if op=='read':value=int.from_bytes(uc.mem_read(address,size),'little')
            accesses.append((op,address,size,value&((1<<(size*8))-1)))
        def fault(_uc,kind,address,size,_value,_data):
            faults.append((kind,address,size));return False
        def child(uc,_pc,_size,kind):
            pointer=uc.reg_read(UC_X86_REG_ESI) if body is None else struct.unpack('<I',uc.mem_read(uc.reg_read(UC_X86_REG_ESP)+4,4))[0]
            if kind=='emit':
                args=tuple(uc.reg_read(r) for r in REGISTERS) if body is None else struct.unpack('<5I',uc.mem_read(pointer,20))
                accesses.append(('emit',*args))
                result=((args[0]+17)&0xffffffff,(args[1]+19)&0xffffffff,(args[2]+23)&0xffffffff,(args[3]+36)&0xffffffff,0)
                if body is None:
                    for reg,value in zip(REGISTERS,result):uc.reg_write(reg,value)
                else:uc.mem_write(pointer,words(*result))
            else:
                accesses.append((kind,pointer))
                if kind=='step':
                    uc.mem_write(STATE,words(0x11223344,0x55667788,0,0))
                    uc.mem_write(STATE+24,words(0x12345678))
                elif kind=='split':
                    uc.mem_write(SPLIT,words(case.get('split',0),1200,case.get('saved_y',1280),0x1111,0x2222))
        for kind,address in (self.original_children if body is None else self.children).items():
            if body is not None:e.mem_map(address,4096)
            e.mem_write(address,b'\xc3')
            e.hook_add(UC_HOOK_CODE,child,kind,begin=address,end=address)
        regions=((AREA,END-AREA),(GLOBALS,0x200),(VIEWPORT,36))
        for start,size in regions:
            e.hook_add(UC_HOOK_MEM_READ,access,'read',begin=start,end=start+size-1)
            e.hook_add(UC_HOOK_MEM_WRITE,access,'write',begin=start,end=start+size-1)
        e.hook_add(UC_HOOK_MEM_INVALID,fault)
        try:e.emu_start(self.entry if body is None else CANDIDATE,STOP,count=100000)
        except UcError:
            if not faults:raise
        returned=e.reg_read(UC_X86_REG_EIP)==STOP
        if returned:
            assert e.reg_read(UC_X86_REG_ESP)==STACK+4
            if body is not None:assert tuple(e.reg_read(reg) for reg in PRESERVED)==VALUES
        else:assert faults
        return dict(final=dict(returned=returned,faults=faults,
                         contents=[digest(e.mem_read(a,s)) for a,s in regions]),accesses=accesses)
    def compare(self,bodies):
        cases=[{}, {'edge':0}, {'output':0}, {'edge':END-28}, {'output':END-4}, {'readonly':True},
               {'output':EDGE}, {'edge':STATE}, {'output':STATE}, {'split':1}, {'split':2}]
        for y0,y1,split in product((-256,0,256,16384,0x7fffffff,-0x80000000),repeat=3):
            cases.append(dict(split=split,values=(512,y0,1000,y1,128,256,100000,200000)))
        cases.extend(dict(split=1,saved_y=y) for y in (-256,256,768,1280,0x7fffffff,-0x80000000))
        return [row(str(c),self.capture(None,c),{n:self.capture(b,c) for n,b in bodies.items()}) for c in cases]
