ENTRY=0x64e74b
SIZE=63
SHA='52ed2e7c070353ee44d13b55b49332ac13fc9215993b17640fe007cf090ebd54'
CALLER=0x64e270
CALLER_SIZE=268
CALLER_SHA='e601d80290c02cc3969ab5f8a70ef1c08402fd65ec7124f5197c3114114abd49'
from itertools import product
from random import Random
import struct
import pefile
from unicorn import Uc,UcError,UC_ARCH_X86,UC_MODE_32,UC_HOOK_MEM_INVALID,UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE,UC_PROT_READ
from unicorn.x86_const import UC_X86_REG_ESI,UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EFLAGS
from table_init.contract import BASE,STACK,CANDIDATE,STOP,PRESERVED,VALUES,digest,row,words
from windows_tracking import load_target
BOUND=0x49ca34
AREA,EDGE,END=0x760000,0x760100,0x761000
class Oracle:
 targets={'__allmul':0x750000}
 data_targets={'_g_lisaRasterClipRightBound':BOUND,'_g_lisaRasterGradientState':0x4ba5c0}
 def __init__(self,root):
  from lisa_gradient.original_pixels import verify as verify_parents
  from lisa_uv_clip.original_direct import verify as verify_direct
  verify_parents(root);verify_direct(root)
  from lisa_gradient.runtime import authenticate
  self.runtime={'__allmul':authenticate(root)['__allmul']}
  self.target,raw=load_target(root);pe=pefile.PE(data=raw)
  assert digest(pe.get_data(ENTRY-BASE,SIZE))==SHA
  caller=pe.get_data(CALLER-BASE,CALLER_SIZE);assert digest(caller)==CALLER_SHA
  self.calls=[CALLER+i for i in range(len(caller)-4) if caller[i]==0xe8 and CALLER+i+5+struct.unpack_from('<i',caller,i+1)[0]==ENTRY]
  assert len(self.calls)==1
  sites=[]
  for section in pe.sections:
   code=section.get_data()
   for i in range(len(code)-4):
    if code[i] in (0xe8,0xe9) and BASE+section.VirtualAddress+i+5+struct.unpack_from('<i',code,i+1)[0]==ENTRY:sites.append(BASE+section.VirtualAddress+i)
  assert sites==self.calls
  assert all(struct.unpack('<I',pe.get_data(r.rva,4))[0]!=ENTRY for b in pe.DIRECTORY_ENTRY_BASERELOC for r in b.entries if r.type==3)
  self.image=pe.get_memory_mapped_image();self.size=pe.OPTIONAL_HEADER.SizeOfImage
 def capture(self,body,case):
  e=Uc(UC_ARCH_X86,UC_MODE_32);e.mem_map(BASE,self.size);e.mem_write(BASE,self.image)
  e.mem_map(AREA,END-AREA);e.mem_write(AREA,b'\xa5'*(END-AREA));e.mem_write(BOUND,words(case.get('right',640)));e.mem_write(0x4ba5c0,words(case.get('ug',0x12345),case.get('vg',0xfedcba98)))
  pointer=case.get('edge',EDGE)
  if AREA<=pointer<=END-32 or BOUND-28<=pointer<=BOUND or 0x4ba5a0<=pointer<=0x4ba5d0:e.mem_write(pointer,words(11,22,case.get('x',1000),256,123,456,case.get('u',789),case.get('v',1023)))
  e.mem_map(STACK&~4095,4096);e.mem_write(STACK,words(STOP,pointer));e.reg_write(UC_X86_REG_ESP,STACK);e.reg_write(UC_X86_REG_EFLAGS,0x202)
  for reg,value in zip(PRESERVED,VALUES):e.reg_write(reg,value)
  if body is None:e.reg_write(UC_X86_REG_ESI,pointer)
  else:
   e.mem_map(CANDIDATE,4096);e.mem_write(CANDIDATE,body);e.mem_map(0x750000,4096);e.mem_write(0x750000,self.runtime['__allmul'][1])
  if case.get('readonly'):e.mem_protect(AREA,4096,UC_PROT_READ)
  accesses=[];faults=[];counts={'bound':0,'edge':0};pending=None
  def access(uc,_kind,address,size,value,op):
   nonlocal pending
   if pending is not None:
    uc.mem_write(BOUND,words(pending));pending=None
   if op=='read':value=int.from_bytes(uc.mem_read(address,size),'little')
   accesses.append((op,address,size,value&0xffffffff))
   if op=='read':
    if address==BOUND:
     counts['bound']+=1
     if case.get('change')=='second-bound' and counts['bound']==1:pending=777
     if case.get('change')=='last-bound' and counts['bound']==2:pending=888
    if address==((pointer+8)&0xffffffff):
     counts['edge']+=1
     if case.get('change')=='first-endpoint' and counts['edge']==1:pending=640
  def fault(_uc,kind,address,size,_value,_data):faults.append((kind,address,size));return False
  for a,s in ((AREA,END-AREA),(BOUND&~4095,4096),(0x4ba000,4096)):
   e.hook_add(UC_HOOK_MEM_READ,access,'read',begin=a,end=a+s-1);e.hook_add(UC_HOOK_MEM_WRITE,access,'write',begin=a,end=a+s-1)
  e.hook_add(UC_HOOK_MEM_INVALID,fault)
  try:e.emu_start(ENTRY if body is None else CANDIDATE,STOP,count=10000)
  except UcError:
   if not faults:raise
  returned=e.reg_read(UC_X86_REG_EIP)==STOP
  if returned:
   assert e.reg_read(UC_X86_REG_ESP)==STACK+4
   assert all(e.reg_read(r)==(pointer if body is None and r==UC_X86_REG_ESI else v) for r,v in zip(PRESERVED,VALUES))
   assert not e.reg_read(UC_X86_REG_EFLAGS)&0x400
   assert e.mem_read(STACK,8)==words(STOP,pointer)
  else:assert faults
  return dict(final=dict(returned=returned,faults=faults,pending=pending,
               state=[digest(e.mem_read(a,s)) for a,s in ((AREA,END-AREA),(BOUND&~4095,4096),(0x4ba000,4096))]),accesses=accesses)
 def compare(self,bodies):
  vals=(0,1,-1,640,641,0x7fffffff,-0x80000000)
  gradients=(0,1,0x7fffffff,0x80000000,0xffffffff)
  cases=[dict(x=x,right=r,ug=u,vg=v) for x,r,u,v in product(vals,vals,gradients,gradients)]
  cases.extend((dict(edge=0),dict(edge=END-28),dict(edge=0xfffffff8),dict(readonly=True)))
  cases.extend(dict(edge=a) for a in (BOUND-28,BOUND-24,BOUND-20,BOUND-8,0x4ba5a0,0x4ba5a4,0x4ba5a8,0x4ba5ac,0x4ba5b0,0x4ba5b8,0x4ba5c0))
  cases.extend(dict(change=c) for c in ('second-bound','last-bound','first-endpoint'))
  rng=Random(ENTRY);cases.extend(dict(x=rng.getrandbits(32),right=rng.getrandbits(32),ug=rng.getrandbits(32),vg=rng.getrandbits(32),u=rng.getrandbits(32),v=rng.getrandbits(32)) for _ in range(192))
  return [row(str(i)+':'+str(c),self.capture(None,c),{n:self.capture(b,c) for n,b in bodies.items()}) for i,c in enumerate(cases)]
