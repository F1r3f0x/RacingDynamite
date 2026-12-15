"""Compare actual packet row stores and normalized original working outputs."""
ENTRY=0x64e4e0
SIZE=76
SHA='1562fc87ffaf8d392ec3b5fc8aceed1f644444f08b260e7639f46acc4cc83df5'
from itertools import product
from random import Random
import struct
import pefile
from unicorn import Uc,UcError,UC_ARCH_X86,UC_MODE_32,UC_HOOK_MEM_INVALID,UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE,UC_PROT_READ
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_ECX,UC_X86_REG_EDX,UC_X86_REG_EBX,UC_X86_REG_ESI,UC_X86_REG_EDI,UC_X86_REG_EBP,UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EFLAGS
from table_init.contract import BASE,STACK,CANDIDATE,STOP,PRESERVED,VALUES,digest,row,words
from windows_tracking import load_target
STATE,USTEP,VSTEP,XSTEP=0x4ba5d4,0x4ba620,0x4ba624,0x4ba630
AREA,END,OUTPUT,CURSOR=0x760000,0x766000,0x761000,0x765000
class Oracle:
 targets={}
 data_targets={'_g_lisaRasterEdgeState':STATE}
 def __init__(self,root):
  from lisa_packets.original_pixels import verify
  verify(root)
  self.target,raw=load_target(root);pe=pefile.PE(data=raw)
  assert digest(pe.get_data(ENTRY-BASE,SIZE))==SHA
  sites=[]
  for section in pe.sections:
   code=section.get_data()
   for i in range(len(code)-4):
    if code[i] in (0xe8,0xe9):
     a=BASE+section.VirtualAddress+i;t=a+5+struct.unpack_from('<i',code,i+1)[0]
     if ENTRY<=t<ENTRY+SIZE and not ENTRY<=a<ENTRY+SIZE:sites.append((a,t))
  assert len(sites)==3 and all(t==ENTRY and (0x64e200<=a<0x64e239 or 0x64e280<=a<0x64e37c) for a,t in sites)
  assert all(not ENTRY<=struct.unpack('<I',pe.get_data(r.rva,4))[0]<ENTRY+SIZE for b in pe.DIRECTORY_ENTRY_BASERELOC for r in b.entries if r.type==3)
  self.image=pe.get_memory_mapped_image();self.size=pe.OPTIONAL_HEADER.SizeOfImage
  assert self.image[STATE-BASE:STATE-BASE+96]==bytes(96)
 def capture(self,body,case):
  e=Uc(UC_ARCH_X86,UC_MODE_32);e.mem_map(BASE,self.size);e.mem_write(BASE,self.image)
  e.mem_map(AREA,END-AREA);e.mem_write(AREA,b'\xa5'*(END-AREA))
  fixed=case.get('fixed',0x23456);count=case.get('count',3);output=case.get('output',OUTPUT);u=case.get('u',0x1234);v=case.get('v',0x5678)
  e.mem_write(STATE,words(*case.get('ucorr',[0x10203040+i*3 for i in range(8)]),*case.get('vcorr',[0x50607080+i*5 for i in range(8)])))
  for a,k,d in ((USTEP,'ustep',0x100),(VSTEP,'vstep',0x200),(XSTEP,'step',0x12345)):e.mem_write(a,words(case.get(k,d)))
  e.mem_write(CURSOR,words(output,u,v,fixed,0xafafafaf,count))
  e.mem_map(STACK&~4095,4096);e.mem_write(STACK,words(STOP,CURSOR));e.reg_write(UC_X86_REG_ESP,STACK);e.reg_write(UC_X86_REG_EFLAGS,0x202)
  for reg,value in zip(PRESERVED,VALUES):e.reg_write(reg,value)
  if body is None:
   for reg,value in ((UC_X86_REG_EBX,output),(UC_X86_REG_EDX,fixed),(UC_X86_REG_ECX,count),(UC_X86_REG_ESI,u),(UC_X86_REG_EAX,v)):e.reg_write(reg,value&0xffffffff)
  else:e.mem_map(CANDIDATE,4096);e.mem_write(CANDIDATE,body)
  if case.get('readonly'):e.mem_protect(OUTPUT,4096,UC_PROT_READ)
  accesses=[];faults=[];writes=0;bounded=False;pending=False;changes=[]
  def access(uc,_kind,address,size,value,op):
   nonlocal writes,bounded,pending
   if CURSOR<=address<CURSOR+24:return
   if pending:
    for a,val in ((USTEP,0xabcdef12),(VSTEP,0x01234567),(XSTEP,0xdeadbeef)):uc.mem_write(a,words(val));changes.append((a,val))
    pending=False
   if op=='read':value=int.from_bytes(uc.mem_read(address,size),'little')
   accesses.append((op,address,size,value&0xffffffff))
   if op=='write':
    writes+=1
    if writes==case.get('change_after',0):pending=True
    if writes>=64:bounded=True;uc.emu_stop()
  def fault(_uc,kind,address,size,_value,_data):faults.append((kind,address,size));return False
  for a,s in ((AREA,END-AREA),(STATE&~4095,4096)):
   e.hook_add(UC_HOOK_MEM_READ,access,'read',begin=a,end=a+s-1);e.hook_add(UC_HOOK_MEM_WRITE,access,'write',begin=a,end=a+s-1)
  e.hook_add(UC_HOOK_MEM_INVALID,fault)
  try:e.emu_start(ENTRY if body is None else CANDIDATE,STOP,count=100000)
  except UcError:
   if not faults:raise
  returned=e.reg_read(UC_X86_REG_EIP)==STOP;result=None
  if returned:
   assert e.reg_read(UC_X86_REG_ESP)==STACK+4 and e.mem_read(STACK,8)==words(STOP,CURSOR)
   assert not e.reg_read(UC_X86_REG_EFLAGS)&0x400
   if body is None:result=[e.reg_read(r) for r in (UC_X86_REG_EBX,UC_X86_REG_ESI,UC_X86_REG_EAX,UC_X86_REG_EDX,UC_X86_REG_EDI,UC_X86_REG_ECX)]
   else:
    assert tuple(e.reg_read(r) for r in PRESERVED)==VALUES
    result=list(struct.unpack('<6I',e.mem_read(CURSOR,24)))
  else:assert faults or bounded
  areas=((AREA,CURSOR-AREA),(CURSOR+24,END-CURSOR-24),(STATE&~4095,4096))
  return dict(final=dict(returned=returned,faults=faults,bounded=bounded,result=result,changes=changes,pending=pending,
                  contents=[digest(e.mem_read(a,s)) for a,s in areas]),accesses=accesses)
 def compare(self,bodies):
  vals=(0,1,0x7fff,0x8000,0x10000,0x7fffffff,0x80000000,0xffffffff)
  cases=[dict(fixed=x,step=s,count=n) for x,s,n in product(vals,vals,(0,1,2,7,-1,-0x80000000,0x7fffffff))]
  cases.extend(dict(output=a) for a in (0,END-2,OUTPUT+1,USTEP,VSTEP,XSTEP,STATE,STATE+4,STATE+28,STATE+32,STATE+60))
  cases.extend((dict(readonly=True),dict(fixed=0x28000,step=0x18000,count=-0x80000000)))
  cases.extend(dict(change_after=n) for n in (1,2,3,4))
  rng=Random(ENTRY)
  for _ in range(192):cases.append(dict(fixed=rng.getrandbits(32),step=rng.getrandbits(32),count=rng.randrange(-2,20),u=rng.getrandbits(32),v=rng.getrandbits(32),ustep=rng.getrandbits(32),vstep=rng.getrandbits(32),ucorr=[rng.getrandbits(32) for _ in range(8)],vcorr=[rng.getrandbits(32) for _ in range(8)]))
  return [row(str(i)+':'+str(c),self.capture(None,c),{n:self.capture(b,c) for n,b in bodies.items()}) for i,c in enumerate(cases)]
