"""Observe fixed-point corners, ordered publications and two live triangle packets."""
from random import Random
import json
import struct
import pefile
from unicorn import Uc,UcError,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE,UC_HOOK_MEM_INVALID,UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE,UC_PROT_READ
from unicorn.x86_const import UC_X86_REG_ESI,UC_X86_REG_EDI,UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EFLAGS
from build_directplay_imports import archive_records
from matching_build import toolchain
from matching_core import Coff
from table_init.contract import BASE,STACK,STOP,CANDIDATE,PRESERVED,VALUES,digest,row,words
from windows_tracking import load_target
ENTRY,TRIANGLE,HELPER=0x468c70,0x45ca50,0x750000
SCRATCH=0x4baf1c
AREA,END,PREPARED,COEFFICIENTS=0x760000,0x762000,0x760100,0x760200
class Oracle:
 targets={'_Gfx_RasterizeTexturedTriangle':0x741000,'__allmul':HELPER}
 data_targets={'_g_transformedSpriteScratch':SCRATCH}
 def __init__(self,root):
  relative='lib/LIBC.LIB';archive=(toolchain(root)/relative).read_bytes()
  assert digest(archive)==json.loads((root/'decomp/toolchain.lock.json').read_bytes())['files'][relative]
  records={o:(n,m) for o,n,m in archive_records(archive)};name,member=records[359162]
  assert digest(member)=='e7d326d75a30de41279408e5781707ea6af792b720bd33bceef874bed32edc2c'
  obj=Coff(member);defined=[(s['name'],s['value'],s['section']) for s in obj.symbols.values() if s['storage']==2 and s['section']>0]
  text,empty=obj.sections;self.helper=text['data']
  assert defined==[('__allmul',0,1)] and not empty['size'] and not text['relocations']
  assert len(self.helper)==52 and digest(self.helper)=='3d0898d998acc8af3ea17032ff56fd1b963c685b072f669c52d4b8267f9d0a78'
  self.runtime={'__allmul':('llmul.obj',self.helper)}
  self.target,raw=load_target(root);pe=pefile.PE(data=raw)
  assert digest(pe.get_data(ENTRY-BASE,631))=='c239f5eb8a12e6b59eb775b316f45e4d8c37ad81f2c0b66910cda5033f8f96b2'
  sites=[]
  for section in pe.sections:
   code=section.get_data()
   for i in range(len(code)-4):
    if code[i] in (0xe8,0xe9):
     address=BASE+section.VirtualAddress+i
     if address+5+struct.unpack_from('<i',code,i+1)[0]==ENTRY:sites.append(address)
  assert sites==[0x465be3]
  assert all(struct.unpack('<I',pe.get_data(r.rva,4))[0]!=ENTRY for b in pe.DIRECTORY_ENTRY_BASERELOC for r in b.entries if r.type==3)
  self.image=pe.get_memory_mapped_image();self.image_size=pe.OPTIONAL_HEADER.SizeOfImage
 def capture(self,body,case):
  e=Uc(UC_ARCH_X86,UC_MODE_32);e.mem_map(BASE,self.image_size);e.mem_write(BASE,self.image)
  e.mem_map(AREA,END-AREA);e.mem_write(AREA,b'\x9a'*(END-AREA));e.mem_write(SCRATCH,b'\xaf'*116)
  pointer=case.get('input',AREA);prepared=case.get('prepared',PREPARED);coefficients=case.get('coefficients',COEFFICIENTS)
  if AREA<=pointer<=END-20 or pointer in (SCRATCH,SCRATCH+56):e.mem_write(pointer,words(0,prepared,coefficients,*case.get('position',(2048,2048))))
  if AREA<=prepared<=END-32 or prepared in (SCRATCH,SCRATCH+56):e.mem_write(prepared,words(*case.get('values',(0,0,0,0,1024,768,0x780000,0x790000))))
  if AREA<=coefficients<=END-16 or coefficients in (SCRATCH,SCRATCH+56):e.mem_write(coefficients,words(*case.get('matrix',(65536,0,0,65536))))
  e.mem_map(STACK&~4095,4096);e.mem_write(STACK,words(STOP,pointer));e.reg_write(UC_X86_REG_ESP,STACK);e.reg_write(UC_X86_REG_EFLAGS,0x202)
  for reg,value in zip(PRESERVED,VALUES):e.reg_write(reg,value)
  if body is None:e.reg_write(UC_X86_REG_ESI,pointer)
  else:
   e.mem_map(CANDIDATE,4096);e.mem_write(CANDIDATE,body);e.mem_map(HELPER,4096);e.mem_write(HELPER,self.helper)
  if case.get('readonly'):e.mem_protect(SCRATCH&~4095,4096,UC_PROT_READ)
  accesses,faults,calls=[],[],[]
  def access(uc,_kind,addr,size,value,op):
   if op=='read':value=int.from_bytes(uc.mem_read(addr,size),'little')
   accesses.append((op,addr,size,value&((1<<(size*8))-1)))
  def fault(uc,kind,addr,size,_value,_data):faults.append((kind,addr,size));return False
  def triangle(uc,_pc,_size,_data):
   packet=struct.unpack('<I',uc.mem_read(uc.reg_read(UC_X86_REG_ESP)+4,4))[0]
   state=bytes(uc.mem_read(SCRATCH,116)).hex()
   event=('triangle',packet,state);accesses.append(event);calls.append(event)
   if case.get('child_change') and len(calls)==1:uc.mem_write(SCRATCH,words(*(0x11223344+i*0x17235 for i in range(29))))
  address=TRIANGLE if body is None else self.targets['_Gfx_RasterizeTexturedTriangle']
  if body is not None:e.mem_map(address,4096)
  e.mem_write(address,b'\xc3');e.hook_add(UC_HOOK_CODE,triangle,begin=address,end=address)
  regions=((SCRATCH,116),(AREA,END-AREA))
  for start,size in regions:
   e.hook_add(UC_HOOK_MEM_READ,access,'read',begin=start,end=start+size-1);e.hook_add(UC_HOOK_MEM_WRITE,access,'write',begin=start,end=start+size-1)
  e.hook_add(UC_HOOK_MEM_INVALID,fault)
  try:e.emu_start(ENTRY if body is None else CANDIDATE,STOP,count=100000)
  except UcError:
   if not faults:raise
  returned=e.reg_read(UC_X86_REG_EIP)==STOP
  if returned:
   assert e.reg_read(UC_X86_REG_ESP)==STACK+4
   if body is None:assert e.reg_read(UC_X86_REG_EDI)==VALUES[2]
   else:assert tuple(e.reg_read(reg) for reg in PRESERVED)==VALUES
  else:assert faults
  return dict(final=dict(returned=returned,faults=faults,calls=calls,contents=[digest(e.mem_read(a,s)) for a,s in regions]),accesses=accesses)
 def compare(self,bodies):
  cases=[{}, {'input':0},{'prepared':0},{'coefficients':0},{'input':END-16},{'prepared':END-28},{'coefficients':END-12},{'readonly':True},{'input':SCRATCH},{'prepared':SCRATCH},{'coefficients':SCRATCH},{'prepared':SCRATCH+56},{'child_change':True}]
  for matrix in ((0,0,0,0),(65536,0,0,65536),(0,65536,-65536,0),(-65536,0,0,-65536),(32768,0,0,131072),(0x7fffffff,-0x80000000,0x7fffffff,-0x80000000)):
   cases.append(dict(matrix=matrix,position=(-256,65536)))
  rng=Random(ENTRY)
  cases.extend(dict(matrix=tuple(rng.getrandbits(32) for _ in range(4)),values=tuple(rng.getrandbits(32) for _ in range(8)),position=tuple(rng.getrandbits(32) for _ in range(2))) for _ in range(128))
  return [row(str(c),self.capture(None,c),{n:self.capture(b,c) for n,b in bodies.items()}) for c in cases]
