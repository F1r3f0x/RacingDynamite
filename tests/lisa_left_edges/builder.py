ENTRY=6611520
SIZE=48
SHA='56382e9297be341aae40723cce4a581693b0f9c5477efb38c43a03f26250228f'
from itertools import product
from random import Random
import struct
import pefile
from unicorn import Uc,UcError,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE,UC_HOOK_INTR,UC_HOOK_MEM_INVALID,UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE,UC_PROT_READ
from unicorn.x86_const import UC_X86_REG_ESI,UC_X86_REG_EBX,UC_X86_REG_EBP,UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EFLAGS
from table_init.contract import BASE,STACK,CANDIDATE,STOP,PRESERVED,VALUES,digest,row,words
from windows_tracking import load_target
STATE,START=0x4ba5d4,0x4ba62c
AREA,END,EDGE,OUTPUT=0x760000,0x764000,0x760100,0x761000
class Oracle:
 targets={'_Lisa_InitRasterLeftSteps':0x750000,'_Lisa_EmitRasterLeftEdge':0x751000}
 data_targets={'_g_lisaRasterEdgeState':STATE}
 def __init__(self,root):
  from original_pixels import verify
  verify(root)
  self.target,raw=load_target(root);pe=pefile.PE(data=raw)
  assert digest(pe.get_data(ENTRY-BASE,SIZE))==SHA
  assert digest(pe.get_data(0x24ea00,125))=='59bcf28acf07ad2bdd97da6ad31f66ee2aad4c4c1df79f342dae5a97bf3db1c5'
  assert digest(pe.get_data(0x24e470,35))=='91cdf26fba9032aae3c87a49c52ffa5aa4bdac0005af39fad470908ceb700ece'
  sites=[]
  for section in pe.sections:
   code=section.get_data()
   for i in range(len(code)-4):
    if code[i] in (0xe8,0xe9):
     a=BASE+section.VirtualAddress+i;t=a+5+struct.unpack_from('<i',code,i+1)[0]
     if ENTRY<=t<ENTRY+SIZE and not ENTRY<=a<ENTRY+SIZE:sites.append((a,t))
  assert len(sites)==9 and all(t==ENTRY for a,t in sites)
  assert all(not ENTRY<=struct.unpack('<I',pe.get_data(r.rva,4))[0]<ENTRY+SIZE for b in pe.DIRECTORY_ENTRY_BASERELOC for r in b.entries if r.type==3)
  self.image=pe.get_memory_mapped_image();self.size=pe.OPTIONAL_HEADER.SizeOfImage
  assert self.image[STATE-BASE:STATE-BASE+96]==bytes(96)
  zero=self.capture(None,dict(values=(512,257,4096,511)))
  assert zero['final']['returned'] and zero['accesses']==[
   ('read',EDGE+4,4,257),('write',OUTPUT,4,1),
   ('read',EDGE+12,4,511),('write',OUTPUT+4,4,0)]
 def capture(self,body,case):
  e=Uc(UC_ARCH_X86,UC_MODE_32);e.mem_map(BASE,self.size);e.mem_write(BASE,self.image)
  e.mem_map(AREA,END-AREA);e.mem_write(AREA,b'\xa5'*(END-AREA));e.mem_write(STATE,b'\xaf'*96)
  edge=case.get('edge',EDGE);output=case.get('output',OUTPUT)
  if AREA<=edge<=END-16 or STATE<=edge<=STATE+92:e.mem_write(edge,words(*case.get('values',(512,255,4096,2303))))
  e.mem_map(STACK&~4095,4096);e.mem_write(STACK,words(STOP,edge,output));e.reg_write(UC_X86_REG_ESP,STACK);e.reg_write(UC_X86_REG_EFLAGS,0x202)
  for reg,value in zip(PRESERVED,VALUES):e.reg_write(reg,value)
  if body is None:e.reg_write(UC_X86_REG_ESI,edge);e.reg_write(UC_X86_REG_EBX,output)
  else:
   e.mem_map(CANDIDATE,4096);e.mem_write(CANDIDATE,body)
   for name,address in self.targets.items():
    e.mem_map(address,4096);code=bytearray(b'\x53\x56\x57\x55\x8b\x44\x24\x14')
    if name=='_Lisa_InitRasterLeftSteps':code+=b'\x89\xc6';target=0x64ea00
    else:code+=b'\x8b\x18\x8b\x50\x04\x8b\x48\x18';target=0x64e470
    code+=b'\xe8'+words(target-(address+len(code)+5))+b'\x5d\x5f\x5e\x5b\xc3';e.mem_write(address,bytes(code))
  if case.get('readonly'):e.mem_protect(OUTPUT,4096,UC_PROT_READ)
  callbacks=[]
  def after_step(uc,_pc,_size,_data):
   if callbacks:return
   callbacks.append('step-return')
   uc.mem_write(output+4,words(case['count_after_step']))
   uc.mem_write(START,words(0x12345678))
  if 'count_after_step' in case:e.hook_add(UC_HOOK_CODE,after_step,begin=0x64ea00+124,end=0x64ea00+124)
  accesses=[];faults=[];interrupts=[];bounded=False
  def access(uc,_kind,address,size,value,op):
   nonlocal bounded
   if op=='read':value=int.from_bytes(uc.mem_read(address,size),'little')
   accesses.append((op,address,size,value&0xffffffff))
   if len(accesses)>=512:bounded=True;uc.emu_stop()
  def fault(_uc,kind,address,size,_value,_data):faults.append((kind,address,size));return False
  def interrupt(uc,number,_data):interrupts.append(number);uc.emu_stop()
  for a,s in ((AREA,END-AREA),(STATE&~4095,4096)):
   e.hook_add(UC_HOOK_MEM_READ,access,'read',begin=a,end=a+s-1);e.hook_add(UC_HOOK_MEM_WRITE,access,'write',begin=a,end=a+s-1)
  e.hook_add(UC_HOOK_MEM_INVALID,fault);e.hook_add(UC_HOOK_INTR,interrupt)
  try:e.emu_start(ENTRY if body is None else CANDIDATE,STOP,count=200000)
  except UcError:
   if not faults:raise
  returned=e.reg_read(UC_X86_REG_EIP)==STOP
  if returned:
   assert e.reg_read(UC_X86_REG_ESP)==STACK+4 and e.mem_read(STACK,12)==words(STOP,edge,output)
   assert not e.reg_read(UC_X86_REG_EFLAGS)&0x400
   if body is None:assert e.reg_read(UC_X86_REG_EBP)==VALUES[3] and e.reg_read(UC_X86_REG_ESI)==edge
   else:assert tuple(e.reg_read(r) for r in PRESERVED)==VALUES
  else:assert faults or interrupts or bounded
  return dict(final=dict(returned=returned,faults=faults,interrupts=interrupts,bounded=bounded,callbacks=callbacks,
                  contents=[digest(e.mem_read(a,s)) for a,s in ((AREA,END-AREA),(STATE&~4095,4096))]),accesses=accesses)
 def compare(self,bodies):
  cases=[{},dict(values=(512,257,4096,511)),dict(edge=0),dict(output=0),dict(edge=END-12),dict(output=END-4),dict(readonly=True),dict(output=EDGE),dict(output=EDGE+4)]
  cases.extend(dict(edge=STATE+i) for i in (0,80,84,88,92))
  cases.extend(dict(count_after_step=n) for n in (0,1,2,-1,-0x80000000,0x7fffffff))
  for y0,y1 in product((0,1,255,256,-1,0x7fffffff,-0x80000000),repeat=2):cases.append(dict(values=(512,y0,4096,y1)))
  rng=Random(ENTRY);cases.extend(dict(values=tuple(rng.getrandbits(32) for _ in range(4))) for _ in range(128))
  return [row(str(i)+':'+str(c),self.capture(None,c),{n:self.capture(b,c) for n,b in bodies.items()}) for i,c in enumerate(cases)]
