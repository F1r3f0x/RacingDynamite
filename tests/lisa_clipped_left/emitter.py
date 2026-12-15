ENTRY=6612128
SIZE=58
SHA='a82a99a2c320d7752ecb8661b576c6ea823547a470c058527286f94ab4d43053'
from itertools import product
from random import Random
import struct
import pefile
from unicorn import Uc,UcError,UC_ARCH_X86,UC_MODE_32,UC_HOOK_MEM_INVALID,UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE,UC_PROT_READ
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_ECX,UC_X86_REG_EDX,UC_X86_REG_EBX,UC_X86_REG_ESI,UC_X86_REG_EDI,UC_X86_REG_EBP,UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EFLAGS
from table_init.contract import BASE,STACK,CANDIDATE,STOP,PRESERVED,VALUES,digest,row,words
from windows_tracking import load_target
STATE,STEP=0x4ba5d4,0x4ba630
AREA,END,OUTPUT,CURSOR=0x760000,0x766000,0x761000,0x765000
class Oracle:
 targets={}
 data_targets={'_g_lisaRasterEdgeState':STATE,'_g_lisaRasterClipLeftBound':0x49ca0c}
 def __init__(self,root):
  from lisa_clipped_left.original_pixels import verify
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
  assert len(sites)==2 and all(t==ENTRY and 0x64e380<=a<0x64e465 for a,t in sites)
  assert all(not ENTRY<=struct.unpack('<I',pe.get_data(r.rva,4))[0]<ENTRY+SIZE for b in pe.DIRECTORY_ENTRY_BASERELOC for r in b.entries if r.type==3)
  self.image=pe.get_memory_mapped_image();self.size=pe.OPTIONAL_HEADER.SizeOfImage
  assert self.image[STATE-BASE:STATE-BASE+96]==bytes(96)
  direct=self.capture(None,dict(fixed=0x28000,step=0x18000,count=-0x80000000))
  assert direct['final']['result']==[OUTPUT+4,4,0,1,0x80000000,0x7fffffff]
  assert [a for a in direct['accesses'] if a[0]=='write']==[('write',OUTPUT,4,2)]
  wrapped=self.capture(None,dict(fixed=0x28000,step=0x18000,count=-0x80000000,left=-0x80000000))
  assert wrapped['final']['result']==direct['final']['result']
  assert [a for a in wrapped['accesses'] if a[0]=='write']==[('write',OUTPUT,4,0x80000000)]
 def capture(self,body,case):
  e=Uc(UC_ARCH_X86,UC_MODE_32);e.mem_map(BASE,self.size);e.mem_write(BASE,self.image)
  e.mem_map(AREA,END-AREA);e.mem_write(AREA,b'\xa5'*(END-AREA))
  step=case.get('step',0x12345);fixed=case.get('fixed',0x23456);count=case.get('count',3);output=case.get('output',OUTPUT)
  e.mem_write(0x49ca0c,words(case.get('left',0)));e.mem_write(STEP,words(step));e.mem_write(CURSOR,words(output,fixed,0xafafafaf,0xafafafaf,0xafafafaf,0xafafafaf,count))
  e.mem_map(STACK&~4095,4096);e.mem_write(STACK,words(STOP,CURSOR));e.reg_write(UC_X86_REG_ESP,STACK);e.reg_write(UC_X86_REG_EFLAGS,0x202)
  for reg,value in zip(PRESERVED,VALUES):e.reg_write(reg,value)
  if body is None:
   e.reg_write(UC_X86_REG_EBX,output);e.reg_write(UC_X86_REG_EDX,fixed);e.reg_write(UC_X86_REG_ECX,count&0xffffffff)
  else:e.mem_map(CANDIDATE,4096);e.mem_write(CANDIDATE,body)
  if case.get('readonly'):e.mem_protect(OUTPUT,4096,UC_PROT_READ)
  accesses=[];faults=[];writes=0;bounded=False;pending=False
  def access(uc,_kind,address,size,value,op):
   nonlocal writes,bounded,pending
   if CURSOR<=address<CURSOR+28:return
   if pending:
    uc.mem_write(0x49ca0c if case.get('change_bound') else STEP,words(0x7fffffff if case.get('change_bound') else 0xdeadbeef));pending=False
   if op=='read':value=int.from_bytes(uc.mem_read(address,size),'little')
   accesses.append((op,address,size,value&0xffffffff))
   if op=='write':
    writes+=1
    if writes==1 and (case.get('change_step') or case.get('change_bound')):pending=True
    if writes>=64:bounded=True;uc.emu_stop()
  def fault(_uc,kind,address,size,_value,_data):faults.append((kind,address,size));return False
  for a,s in ((AREA,END-AREA),(STATE&~4095,4096),(0x49c000,4096)):
   e.hook_add(UC_HOOK_MEM_READ,access,'read',begin=a,end=a+s-1);e.hook_add(UC_HOOK_MEM_WRITE,access,'write',begin=a,end=a+s-1)
  e.hook_add(UC_HOOK_MEM_INVALID,fault)
  try:e.emu_start(ENTRY if body is None else CANDIDATE,STOP,count=100000)
  except UcError:
   if not faults:raise
  returned=e.reg_read(UC_X86_REG_EIP)==STOP
  result=None
  if returned:
   assert e.reg_read(UC_X86_REG_ESP)==STACK+4 and e.mem_read(STACK,8)==words(STOP,CURSOR)
   assert not e.reg_read(UC_X86_REG_EFLAGS)&0x400
   if body is None:
    assert e.reg_read(UC_X86_REG_ESI)==(case.get('left',0)&0xffffffff)
    result=[e.reg_read(r) for r in (UC_X86_REG_EBX,UC_X86_REG_EDX,UC_X86_REG_EDI,UC_X86_REG_EAX,UC_X86_REG_EBP,UC_X86_REG_ECX)]
   else:
    assert tuple(e.reg_read(r) for r in PRESERVED)==VALUES
    c=struct.unpack('<7I',e.mem_read(CURSOR,28));assert c[1]==(fixed&0xffffffff)
    result=[c[i] for i in (0,2,3,4,5,6)]
  else:assert faults or bounded
  # Cursor storage is a newly explicit private frame. Its normalized outputs
  # above correspond to the original returned registers; frame aliases excluded.
  areas=((AREA,CURSOR-AREA),(CURSOR+28,END-CURSOR-28),(STATE&~4095,4096),(0x49c000,4096))
  return dict(final=dict(returned=returned,faults=faults,bounded=bounded,result=result,
                  contents=[digest(e.mem_read(a,s)) for a,s in areas]),accesses=accesses)
 def compare(self,bodies):
  vals=(0,1,0x7fff,0x8000,0x10000,0x7fffffff,0x80000000,0xffffffff)
  cases=[dict(fixed=x,step=s,count=n,left=l) for x,s,n,l in product(vals,vals,(0,1,2,7,-1,-0x80000000,0x7fffffff),(0,1,-1,0x7fffffff,-0x80000000))]
  cases.append(dict(fixed=0x28000,step=0x18000,count=-0x80000000))
  cases.append(dict(change_bound=True))
  cases.append(dict(output=0x49ca0c))
  cases.extend((dict(output=0),dict(output=END-2),dict(output=OUTPUT+1),dict(readonly=True),dict(output=STEP),dict(change_step=True)))
  rng=Random(ENTRY);cases.extend(dict(fixed=rng.getrandbits(32),step=rng.getrandbits(32),count=rng.randrange(-2,20)) for _ in range(128))
  return [row(str(i)+':'+str(c),self.capture(None,c),{n:self.capture(b,c) for n,b in bodies.items()}) for i,c in enumerate(cases)]
