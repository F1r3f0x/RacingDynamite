"""Read/write ordered comparison of the complete fixed-state gradient initializer."""
ENTRY,SIZE=0x64e000,500
SHA='edf24e63acf034c5cfe3ae9c10b6ce67e228d98b6810b90cfbf761da6e5cc9cf'
from random import Random
from itertools import product
import struct
import pefile
from unicorn import Uc,UcError,UC_ARCH_X86,UC_MODE_32,UC_HOOK_INTR,UC_HOOK_MEM_INVALID,UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE,UC_PROT_READ,UC_PROT_WRITE
from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EFLAGS
from table_init.contract import BASE,STACK,CANDIDATE,STOP,PRESERVED,VALUES,digest,row,words
from windows_tracking import load_target
from runtime import authenticate
TRI,GRAD,STATE,COLUMN,FRACTION=0x4ba584,0x4ba5c0,0x4ba5d4,0x4ba5b4,0x4ba5b8
DENOM=GRAD+16
class Oracle:
 targets={'__allmul':0x750000,'__aullshr':0x751000}
 data_targets={'_g_lisaRasterTriangle':TRI,'_g_lisaRasterGradientState':GRAD,'_g_lisaRasterEdgeState':STATE,'_g_lisaOpaqueColumnStep':COLUMN,'_g_lisaOpaqueFractionStep':FRACTION}
 def __init__(self,root):
  from lisa_gradient.original_pixels import verify
  verify(root)
  self.runtime=authenticate(root);self.mul=self.runtime['__allmul'][1];self.shift=self.runtime['__aullshr'][1]
  self.target,raw=load_target(root);pe=pefile.PE(data=raw)
  assert digest(pe.get_data(ENTRY-BASE,SIZE))==SHA
  sites=[]
  for section in pe.sections:
   code=section.get_data()
   for i in range(len(code)-4):
    if code[i] in (0xe8,0xe9):
     a=BASE+section.VirtualAddress+i;t=a+5+struct.unpack_from('<i',code,i+1)[0]
     if ENTRY<=t<ENTRY+SIZE and not ENTRY<=a<ENTRY+SIZE:sites.append((a,t))
  assert len(sites)==6 and all(t==ENTRY and any(p<=a<p+n for p,n in ((0x44ff60,1741),(0x452050,1815),(0x452800,1723))) for a,t in sites)
  assert all(sum(p<=a<p+n for a,_t in sites)==2 for p,n in ((0x44ff60,1741),(0x452050,1815),(0x452800,1723)))
  assert all(not ENTRY<=struct.unpack('<I',pe.get_data(r.rva,4))[0]<ENTRY+SIZE for b in pe.DIRECTORY_ENTRY_BASERELOC for r in b.entries if r.type==3)
  self.image=pe.get_memory_mapped_image();self.size=pe.OPTIONAL_HEADER.SizeOfImage
 def capture(self,body,case):
  e=Uc(UC_ARCH_X86,UC_MODE_32);e.mem_map(BASE,self.size);e.mem_write(BASE,self.image);e.mem_write(TRI,bytes.fromhex(case['state']))
  e.mem_write(TRI,words(*case['values']));e.mem_map(STACK&~4095,4096);e.mem_write(STACK,words(STOP));e.reg_write(UC_X86_REG_ESP,STACK);e.reg_write(UC_X86_REG_EFLAGS,0x202)
  for r,v in zip(PRESERVED,VALUES):e.reg_write(r,v)
  if body is not None:
   e.mem_map(CANDIDATE,4096);e.mem_write(CANDIDATE,body)
   for a,code in ((0x750000,self.mul),(0x751000,self.shift)):e.mem_map(a,4096);e.mem_write(a,code)
  if case.get('readonly'):e.mem_protect(TRI&~4095,4096,UC_PROT_READ)
  if case.get('no_read'):e.mem_protect(TRI&~4095,4096,UC_PROT_WRITE)
  accesses=[];faults=[];interrupts=[];pending=None;changes=[];denom_reads=0
  def access(uc,_kind,a,n,v,op):
   nonlocal pending,denom_reads
   if pending is not None:
    for address,new_value in pending:uc.mem_write(address,words(new_value));changes.append((address,new_value))
    pending=None
   if op=='read':v=int.from_bytes(uc.mem_read(a,n),'little')
   accesses.append((op,a,n,v&((1<<(n*8))-1)))
   if op=='read' and a==DENOM:denom_reads+=1
   if changes or pending is not None:return
   change=case.get('change')
   if op=='write' and a==DENOM and change=='after-denom':pending=[(TRI+28,0x80000001)]
   if op=='write' and a==STATE+64 and change=='after-interpolated':pending=[(TRI+24,0x80000001)]
   if op=='read' and a==TRI+20 and change=='after-y2':pending=[(TRI+4,0x80000001)]
   if op=='read' and a==DENOM and denom_reads==1 and change=='between-denom-reads':pending=[(DENOM,0x80000001)]
   if op=='write' and a==STATE+4 and change=='after-u-correction':pending=[(DENOM,case.get('new_denominator',0))]
   if op=='write' and a==GRAD+4 and change=='after-v-gradient':pending=[(GRAD,0x12345678),(GRAD+4,0x87654321)]
  def fault(_uc,k,a,n,_v,_d):faults.append((k,a,n));return False
  def interrupt(uc,n,_d):interrupts.append(n);uc.emu_stop()
  e.hook_add(UC_HOOK_MEM_READ,access,'read',begin=TRI&~4095,end=(TRI&~4095)+4095);e.hook_add(UC_HOOK_MEM_WRITE,access,'write',begin=TRI&~4095,end=(TRI&~4095)+4095)
  e.hook_add(UC_HOOK_MEM_INVALID,fault);e.hook_add(UC_HOOK_INTR,interrupt)
  try:e.emu_start(ENTRY if body is None else CANDIDATE,STOP,count=1000000)
  except UcError:
   if not faults:raise
  returned=e.reg_read(UC_X86_REG_EIP)==STOP
  if returned:
   assert e.reg_read(UC_X86_REG_ESP)==STACK+4 and e.mem_read(STACK,4)==words(STOP) and not e.reg_read(UC_X86_REG_EFLAGS)&0x400
   if body is None:assert tuple(e.reg_read(r) for r in PRESERVED[2:])==VALUES[2:]
   else:assert tuple(e.reg_read(r) for r in PRESERVED)==VALUES
  else:assert faults or interrupts
  return dict(final=dict(returned=returned,faults=faults,interrupts=interrupts,pending=pending,changes=changes,state=digest(e.mem_read(TRI&~4095,4096))),accesses=accesses)
 def compare(self,bodies):
  rng=Random(ENTRY);cases=[]
  def case(values,**kwargs):
   c=dict(values=values,state=bytes(rng.getrandbits(8) for _ in range(176)).hex(),**kwargs);cases.append(c)
  default=(512,255,4096,2048,7680,65535,123,456,789,1023,4567,8901)
  case(default);case(default,readonly=True);case(default,no_read=True)
  for d in (0,1,2,3,4,5,65535,65536,65537,65538,-1,-2,-3,-4,-5,-65535,-65536,-65537,-65538,-0x80000000,0x7fffffff):
   for uv in (0,1,0x7fffffff,0x80000000,0xffffffff):case((0,0,(-d)&0xffffffff,1,0,2,123,456,uv,uv,789,1023))
  for dy1,dy2 in ((0,0),(1,2),(2,3),(3,4),(1,0),(0x7fffffff,0x80000000),(0x80000000,0x7fffffff),(0xffffffff,0),(0,0xffffffff),(0xffff0000,0xffffffff)):
   v=[rng.getrandbits(32) for _ in range(12)];v[1],v[3],v[5]=0,dy1,dy2;case(tuple(v))
  for change in ('after-denom','after-interpolated','after-y2','between-denom-reads','after-v-gradient'):
   for d in (1,8,65537,-65538):case((0,0,(-d)&0xffffffff,1,0,2,123,456,789,1023,4567,8901),change=change)
  for d,new in product((1,8,65537,-65538),(0,1,8,0xffffffff)):
   case((0,0,(-d)&0xffffffff,1,0,2,123,456,789,1023,4567,8901),change='after-u-correction',new_denominator=new)
  for _ in range(384):case(tuple(rng.getrandbits(32) for _ in range(12)))
  return [row(str(i)+':'+str(c),self.capture(None,c),{n:self.capture(b,c) for n,b in bodies.items()}) for i,c in enumerate(cases)]
