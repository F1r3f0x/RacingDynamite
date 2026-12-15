ENTRY=6613152
SIZE=314
SHA='266fc8928c44c1eb6ae115fb7e942d6ce38ce2670b5091e81e981222304d51fc'
from itertools import product
from random import Random
import json,struct
import pefile
from unicorn import Uc,UcError,UC_ARCH_X86,UC_MODE_32,UC_HOOK_INTR,UC_HOOK_MEM_INVALID,UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE,UC_PROT_READ
from unicorn.x86_const import UC_X86_REG_ESI,UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EFLAGS
from build_directplay_imports import archive_records
from matching_build import toolchain
from matching_core import Coff
from lisa_left_step.oracle import Oracle as StepOracle
from table_init.contract import BASE,STACK,CANDIDATE,STOP,PRESERVED,VALUES,digest,row,words
from windows_tracking import load_target
TOP,RIGHT,BOTTOM,CONT=0x49ca30,0x49ca34,0x49ca38,0x4ba634
AREA,EDGE,END,MUL,SHIFT=0x760000,0x760100,0x764000,0x750000,0x751000
class Oracle:
 targets={'__allmul':MUL,'__aullshr':SHIFT}
 data_targets={'_g_lisaRasterClipTopBound':TOP,'_g_lisaRasterClipBottomBound':BOTTOM,
               '_g_lisaRasterClipRightBound':RIGHT,'_g_lisaRasterClipContinuation':CONT}
 def __init__(self,root):
  from lisa_clipped_left.original_pixels import verify
  verify(root)
  original=StepOracle(root);self.mul=original.helper
  lib=(toolchain(root)/'lib/LIBC.LIB').read_bytes()
  assert digest(lib)==json.loads((root/'decomp/toolchain.lock.json').read_bytes())['files']['lib/LIBC.LIB']
  name,raw={o:(n,r) for o,n,r in archive_records(lib)}[361440]
  assert digest(raw)=='3a6993f73f1c6f01677c13346ef5eb4b47bcddd109802c78fb350340e9b4989c'
  obj=Coff(raw);text,empty=obj.sections
  assert [(s['name'],s['section'],s['value']) for s in obj.symbols.values() if s['storage']==2 and s['section']>0]==[('__aullshr',1,0)]
  assert not empty['size'] and not text['relocations'];self.shift=text['data']
  assert len(self.shift)==31 and digest(self.shift)=='909b1a39b7337f2fa8d8626167f578bf92643cf163ee37f401893b5b813db166'
  self.runtime={**original.runtime,'__aullshr':('ullshr.obj',self.shift)}
  self.target,raw=load_target(root);pe=pefile.PE(data=raw)
  assert digest(pe.get_data(ENTRY-BASE,SIZE))==SHA
  sites=[]
  for section in pe.sections:
   code=section.get_data()
   for i in range(len(code)-4):
    if code[i] in (0xe8,0xe9) and BASE+section.VirtualAddress+i+5+struct.unpack_from('<i',code,i+1)[0]==ENTRY:sites.append(BASE+section.VirtualAddress+i)
  assert len(sites)==1 and 0x64e380<=sites[0]<0x64e465
  assert all(not ENTRY<=struct.unpack('<I',pe.get_data(r.rva,4))[0]<ENTRY+SIZE for b in pe.DIRECTORY_ENTRY_BASERELOC for r in b.entries if r.type==3)
  self.image=pe.get_memory_mapped_image();self.size=pe.OPTIONAL_HEADER.SizeOfImage
 def capture(self,body,case):
  e=Uc(UC_ARCH_X86,UC_MODE_32);e.mem_map(BASE,self.size);e.mem_write(BASE,self.image)
  e.mem_map(AREA,END-AREA);e.mem_write(AREA,b'\xa5'*(END-AREA))
  e.mem_write(TOP,words(case.get('top',0),case.get('right',16384),case.get('bottom',16384)));e.mem_write(CONT,b'\xaf'*20)
  edge=case.get('edge',EDGE)
  if AREA<=edge<=END-32 or CONT-12<=edge<=CONT+16 or TOP-12<=edge<=BOTTOM:
   e.mem_write(edge,words(*case.get('values',(-512,-256,20000,17000,0x1111,0x2222,0x3333,0x4444))))
  e.mem_map(STACK&~4095,4096);e.mem_write(STACK,words(STOP,edge));e.reg_write(UC_X86_REG_ESP,STACK);e.reg_write(UC_X86_REG_EFLAGS,0x202)
  for r,v in zip(PRESERVED,VALUES):e.reg_write(r,v)
  if body is None:e.reg_write(UC_X86_REG_ESI,edge)
  else:
   e.mem_map(CANDIDATE,0x10000);e.mem_write(CANDIDATE,body)
   for address,code in ((MUL,self.mul),(SHIFT,self.shift)):e.mem_map(address,4096);e.mem_write(address,code)
  if case.get('readonly'):e.mem_protect(AREA,4096,UC_PROT_READ)
  accesses=[];faults=[];interrupts=[];pending=None;changes=[]
  def access(uc,_kind,address,size,value,op):
   nonlocal pending
   if pending is not None:
    a,v=pending;uc.mem_write(a,words(v));changes.append((a,v));pending=None
   if op=='read':value=int.from_bytes(uc.mem_read(address,size),'little')
   accesses.append((op,address,size,value&0xffffffff))
   if op=='write' and not changes:
    if case.get('change')=='after-top' and address==((edge+4)&0xffffffff):pending=(BOTTOM,8192)
    if case.get('change')=='after-clear' and address==CONT and value==0:pending=(RIGHT,0)
    if case.get('change')=='after-save-y' and address==CONT+8:pending=((edge+8)&0xffffffff,16384)
  def fault(_uc,kind,address,size,_value,_data):faults.append((kind,address,size));return False
  def interrupt(uc,number,_data):interrupts.append(number);uc.emu_stop()
  for a,s in ((AREA,END-AREA),(TOP&~4095,4096),(CONT&~4095,4096)):
   e.hook_add(UC_HOOK_MEM_READ,access,'read',begin=a,end=a+s-1);e.hook_add(UC_HOOK_MEM_WRITE,access,'write',begin=a,end=a+s-1)
  e.hook_add(UC_HOOK_MEM_INVALID,fault);e.hook_add(UC_HOOK_INTR,interrupt)
  try:e.emu_start(ENTRY if body is None else CANDIDATE,STOP,count=200000)
  except UcError:
   if not faults:raise
  returned=e.reg_read(UC_X86_REG_EIP)==STOP
  if returned:
   assert e.reg_read(UC_X86_REG_ESP)==STACK+4 and e.mem_read(STACK,8)==words(STOP,edge)
   assert all(e.reg_read(r)==(edge if body is None and r==UC_X86_REG_ESI else v) for r,v in zip(PRESERVED,VALUES))
   assert not e.reg_read(UC_X86_REG_EFLAGS)&0x400
  else:assert faults or interrupts
  return dict(final=dict(returned=returned,faults=faults,interrupts=interrupts,pending=pending,changes=changes,
                contents=[digest(e.mem_read(a,s)) for a,s in ((AREA,END-AREA),(TOP&~4095,4096),(CONT&~4095,4096))]),accesses=accesses)
 def compare(self,bodies):
  cases=[{},dict(edge=0),dict(edge=END-12),dict(readonly=True)]
  cases.extend(dict(edge=a) for a in (CONT-8,CONT-4,CONT,CONT+4,CONT+8,CONT+12,TOP-8,TOP-4,TOP,RIGHT,BOTTOM))
  cases.extend(dict(change=change) for change in ('after-top','after-clear','after-save-y'))
  values=(-0x80000000,-256,0,256,16384,0x7fffffff)
  for x0,y0,x1,y1 in product(values,repeat=4):cases.append(dict(values=(x0,y0,x1,y1,0x1111,0x2222,0x3333,0x4444)))
  rng=Random(ENTRY);cases.extend(dict(values=tuple(rng.getrandbits(32) for _ in range(8)),top=rng.getrandbits(32),right=rng.getrandbits(32),bottom=rng.getrandbits(32)) for _ in range(128))
  return [row(str(i)+':'+str(c),self.capture(None,c),{n:self.capture(b,c) for n,b in bodies.items()}) for i,c in enumerate(cases)]
