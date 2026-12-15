"""Observe sprite request publications and descriptor/raster child boundaries."""
from random import Random
import struct
import pefile
from unicorn import Uc,UcError,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE,UC_HOOK_MEM_INVALID,UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_ESI,UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EFLAGS
from table_init.contract import BASE,STACK,STOP,CANDIDATE,PRESERVED,VALUES,digest,row,words
from windows_tracking import load_target
ENTRY,COPY,RASTER=0x457370,0x4612e0,0x465bb5
ACTIVE,PREPARED,PACKET,LOOKUP=0x50ebfc,0x4ba758,0x4ba778,0x63f2d8
AREA,END,HANDLE=0x760000,0x762000,0x760100
class Oracle:
 targets={'_Gfx_CopySpriteDescriptor':0x741000,'_Gfx_RasterizeSpritePacket':0x742000}
 data_targets={'_g_activeSpriteRequest':ACTIVE,'_g_spritePreparedStorage':PREPARED,'_g_spriteRasterPacket':PACKET,'_g_spriteRenderLookup':LOOKUP}
 def __init__(self,root):
  self.target,raw=load_target(root);pe=pefile.PE(data=raw)
  assert digest(pe.get_data(ENTRY-BASE,167))=='203cc8648be172994ad229e423e9f05c83ff3a5d541277de7e9864ac47ae79fe'
  self.image=pe.get_memory_mapped_image();self.image_size=pe.OPTIONAL_HEADER.SizeOfImage
  for target,expected in ((ENTRY,[0x457232]),(RASTER,[0x45740d])):
   sites=[]
   for section in pe.sections:
    code=section.get_data()
    for i in range(len(code)-4):
     if code[i] in (0xe8,0xe9):
      addr=BASE+section.VirtualAddress+i
      if addr+5+struct.unpack_from('<i',code,i+1)[0]==target:sites.append(addr)
   assert sites==expected
   assert all(struct.unpack('<I',pe.get_data(r.rva,4))[0]!=target for b in pe.DIRECTORY_ENTRY_BASERELOC for r in b.entries if r.type==3)
 def capture(self,body,case):
  e=Uc(UC_ARCH_X86,UC_MODE_32);e.mem_map(BASE,self.image_size);e.mem_write(BASE,self.image)
  e.mem_map(AREA,END-AREA);e.mem_write(AREA,b'\x9a'*(END-AREA))
  e.mem_write(PREPARED,b'\xaf'*32);e.mem_write(PACKET,words(4,0x12345678,PREPARED,0x23456789))
  e.mem_write(LOOKUP,words(0x789a0000))
  request=case.get('request',AREA);handle=case.get('handle',HANDLE)
  e.mem_write(ACTIVE,words(request))
  if AREA<=request<=END-12 or request in (PREPARED,PACKET):e.mem_write(request,words(AREA+0x200,handle,case.get('coefficients',0)))
  if AREA<=handle<=END-12:e.mem_write(handle,words(case.get('image',3),*case.get('origin',(0x12345,0xfedcb))))
  e.mem_map(STACK&~4095,4096);e.mem_write(STACK,words(STOP));e.reg_write(UC_X86_REG_ESP,STACK);e.reg_write(UC_X86_REG_EFLAGS,0x202)
  for reg,value in zip(PRESERVED,VALUES):e.reg_write(reg,value)
  if body is not None:e.mem_map(CANDIDATE,4096);e.mem_write(CANDIDATE,body)
  accesses,faults=[],[]
  def access(uc,_kind,addr,size,value,op):
   if op=='read':value=int.from_bytes(uc.mem_read(addr,size),'little')
   accesses.append((op,addr,size,value&((1<<(size*8))-1)))
  def fault(uc,kind,addr,size,_value,_data):faults.append((kind,addr,size));return False
  def copy(uc,_pc,_size,_data):
   destination,image=struct.unpack('<2I',uc.mem_read(uc.reg_read(UC_X86_REG_ESP)+4,8))
   accesses.append(('descriptor',image))
   uc.mem_write(destination,words(*case.get('descriptor',(0,4,3,0,0x78560102,*range(11)))))
   if case.get('change'):
    uc.mem_write(ACTIVE,words(0));uc.mem_write(LOOKUP,words(0x76540000))
    uc.mem_write(HANDLE+4,words(0x11110000,0x22220000))
   uc.reg_write(UC_X86_REG_EAX,0x89abcdef)
  def raster(uc,_pc,_size,_data):
   pointer=uc.reg_read(UC_X86_REG_ESI) if body is None else struct.unpack('<I',uc.mem_read(uc.reg_read(UC_X86_REG_ESP)+4,4))[0]
   accesses.append(('raster',pointer,bytes(uc.mem_read(PACKET,16)).hex(),bytes(uc.mem_read(PREPARED,32)).hex()))
   if case.get('raster_change'):uc.mem_write(PREPARED,words(0x11223344))
  for addr,hook in ((COPY if body is None else self.targets['_Gfx_CopySpriteDescriptor'],copy),(RASTER if body is None else self.targets['_Gfx_RasterizeSpritePacket'],raster)):
   if body is not None:e.mem_map(addr,4096)
   e.mem_write(addr,b'\xc3');e.hook_add(UC_HOOK_CODE,hook,begin=addr,end=addr)
  regions=((ACTIVE,4),(PREPARED,48),(LOOKUP,4),(AREA,END-AREA))
  for start,size in regions:
   e.hook_add(UC_HOOK_MEM_READ,access,'read',begin=start,end=start+size-1);e.hook_add(UC_HOOK_MEM_WRITE,access,'write',begin=start,end=start+size-1)
  e.hook_add(UC_HOOK_MEM_INVALID,fault)
  try:e.emu_start(ENTRY if body is None else CANDIDATE,STOP,count=100000)
  except UcError:
   if not faults:raise
  returned=e.reg_read(UC_X86_REG_EIP)==STOP
  if returned:
   assert e.reg_read(UC_X86_REG_ESP)==STACK+4
   assert tuple(e.reg_read(reg) for reg in PRESERVED)==VALUES
  else:assert faults
  return dict(final=dict(returned=returned,faults=faults,contents=[digest(e.mem_read(a,s)) for a,s in regions]),accesses=accesses)
 def compare(self,bodies):
  cases=[{}, {'request':0},{'handle':0},{'request':END-8},{'handle':END-8},{'request':PREPARED},{'request':PACKET},{'change':True},{'raster_change':True},{'coefficients':AREA+0x300}]
  rng=Random(ENTRY)
  cases.extend(dict(descriptor=tuple(rng.getrandbits(32) for _ in range(16)),origin=tuple(rng.getrandbits(32) for _ in range(2)),image=rng.getrandbits(32)) for _ in range(96))
  return [row(str(c),self.capture(None,c),{n:self.capture(b,c) for n,b in bodies.items()}) for c in cases]
