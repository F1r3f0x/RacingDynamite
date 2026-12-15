ENTRY=6613504
SIZE=125
SHA='59bcf28acf07ad2bdd97da6ad31f66ee2aad4c4c1df79f342dae5a97bf3db1c5'
from itertools import product
from random import Random
import json,struct
import pefile
from unicorn import Uc,UcError,UC_ARCH_X86,UC_MODE_32,UC_HOOK_INTR,UC_HOOK_MEM_INVALID,UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE,UC_PROT_READ
from unicorn.x86_const import UC_X86_REG_ESI,UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EFLAGS
from build_directplay_imports import archive_records
from matching_build import toolchain
from matching_core import Coff
from table_init.contract import BASE,STACK,CANDIDATE,STOP,PRESERVED,VALUES,digest,row,words
from windows_tracking import load_target
STATE,STEP,START=0x4ba5d4,0x4ba630,0x4ba62c
AREA,EDGE,END,HELPER=0x760000,0x760100,0x761000,0x750000
class Oracle:
 targets={'__allmul':HELPER}
 data_targets={'_g_lisaRasterEdgeState':STATE}
 def __init__(self,root):
  from lisa_left_clamp.original_pixels import verify
  verify(root)
  archive=(toolchain(root)/'lib/LIBC.LIB').read_bytes()
  assert digest(archive)==json.loads((root/'decomp/toolchain.lock.json').read_bytes())['files']['lib/LIBC.LIB']
  records={o:(n,m) for o,n,m in archive_records(archive)};name,member=records[359162]
  assert digest(member)=='e7d326d75a30de41279408e5781707ea6af792b720bd33bceef874bed32edc2c'
  obj=Coff(member);defined=[(s['name'],s['value'],s['section']) for s in obj.symbols.values() if s['storage']==2 and s['section']>0]
  text,empty=obj.sections;self.helper=text['data']
  assert defined==[('__allmul',0,1)] and not empty['size'] and not text['relocations']
  assert len(self.helper)==52 and digest(self.helper)=='3d0898d998acc8af3ea17032ff56fd1b963c685b072f669c52d4b8267f9d0a78'
  self.runtime={'__allmul':('llmul.obj',self.helper)}
  self.target,raw=load_target(root);pe=pefile.PE(data=raw)
  assert digest(pe.get_data(ENTRY-BASE,SIZE))==SHA
  sites=[]
  for section in pe.sections:
   code=section.get_data()
   for i in range(len(code)-4):
    if code[i] in (0xe8,0xe9) and BASE+section.VirtualAddress+i+5+struct.unpack_from('<i',code,i+1)[0]==ENTRY:sites.append(BASE+section.VirtualAddress+i)
  assert len(sites)==3 and all(0x64e240<=s<0x64e270 or 0x64e380<=s<0x64e465 for s in sites)
  assert all(struct.unpack('<I',pe.get_data(r.rva,4))[0]!=ENTRY for b in pe.DIRECTORY_ENTRY_BASERELOC for r in b.entries if r.type==3)
  self.image=pe.get_memory_mapped_image();self.size=pe.OPTIONAL_HEADER.SizeOfImage
  assert self.image[STATE-BASE:STATE-BASE+96]==bytes(96)
 def capture(self,body,case):
  e=Uc(UC_ARCH_X86,UC_MODE_32);e.mem_map(BASE,self.size);e.mem_write(BASE,self.image)
  e.mem_map(AREA,END-AREA);e.mem_write(AREA,b'\xa5'*(END-AREA));e.mem_write(STATE,b'\xaf'*96)
  pointer=case.get('edge',EDGE)
  if AREA<=pointer<=END-16 or STATE<=pointer<=STATE+92:e.mem_write(pointer,words(*case.get('values',(512,255,4096,65535))))
  e.mem_map(STACK&~4095,4096);e.mem_write(STACK,words(STOP,pointer));e.reg_write(UC_X86_REG_ESP,STACK);e.reg_write(UC_X86_REG_EFLAGS,0x202)
  for reg,value in zip(PRESERVED,VALUES):e.reg_write(reg,value)
  if body is None:e.reg_write(UC_X86_REG_ESI,pointer)
  else:
   e.mem_map(CANDIDATE,4096);e.mem_write(CANDIDATE,body);e.mem_map(HELPER,4096);e.mem_write(HELPER,self.helper)
  if case.get('readonly'):e.mem_protect(STATE&~4095,4096,UC_PROT_READ)
  accesses=[];faults=[];interrupts=[];pending=False
  def access(uc,_kind,address,size,value,op):
   nonlocal pending
   if pending:
    uc.mem_write(STEP,words(0x80000001));pending=False
   if op=='read':value=int.from_bytes(uc.mem_read(address,size),'little')
   accesses.append((op,address,size,value&((1<<(size*8))-1)))
   if op=='write' and address==STEP and case.get('change_step'):pending=True
  def fault(_uc,kind,address,size,_value,_data):faults.append((kind,address,size));return False
  def interrupt(uc,number,_data):interrupts.append(number);uc.emu_stop()
  for a,s in ((AREA,END-AREA),(STATE&~4095,4096)):
   e.hook_add(UC_HOOK_MEM_READ,access,'read',begin=a,end=a+s-1);e.hook_add(UC_HOOK_MEM_WRITE,access,'write',begin=a,end=a+s-1)
  e.hook_add(UC_HOOK_MEM_INVALID,fault);e.hook_add(UC_HOOK_INTR,interrupt)
  try:e.emu_start(ENTRY if body is None else CANDIDATE,STOP,count=100000)
  except UcError:
   if not faults:raise
  returned=e.reg_read(UC_X86_REG_EIP)==STOP
  if returned:
   assert e.reg_read(UC_X86_REG_ESP)==STACK+4
   assert all(e.reg_read(r)==(pointer if body is None and r==UC_X86_REG_ESI else v) for r,v in zip(PRESERVED,VALUES))
   assert not e.reg_read(UC_X86_REG_EFLAGS)&0x400
   assert e.mem_read(STACK,8)==words(STOP,pointer)
  else:assert faults or interrupts
  return dict(final=dict(returned=returned,faults=faults,interrupts=interrupts,pending=pending,
               state=[digest(e.mem_read(a,s)) for a,s in ((AREA,END-AREA),(STATE&~4095,4096))]),accesses=accesses)
 def compare(self,bodies):
  cases=[{},dict(edge=0),dict(edge=END-12),dict(readonly=True),dict(change_step=True)]
  cases.extend(dict(edge=STATE+i,change_step=change) for i,change in product((0,80,84,88,92),(False,True)))
  for height,difference,y0 in product((0,1,2,3,255,256,65535,65536,65537,0x7fffffff,0x80000000,0xffffffff),(-0x80000000,-65536,-1,0,1,65536,0x7fffffff),(0,255)):
   cases.append(dict(values=(0,y0,difference,(y0+height)&0xffffffff)))
  rng=Random(ENTRY);cases.extend(dict(values=tuple(rng.getrandbits(32) for _ in range(4))) for _ in range(128))
  return [row(str(i)+':'+str(c),self.capture(None,c),{n:self.capture(b,c) for n,b in bodies.items()}) for i,c in enumerate(cases)]
