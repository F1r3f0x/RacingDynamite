"""Execute the clipped-left builder with authenticated original callees."""
ENTRY=0x64e270
SIZE=268
SHA='e601d80290c02cc3969ab5f8a70ef1c08402fd65ec7124f5197c3114114abd49'
from itertools import product
from random import Random
import struct
import pefile
from unicorn import Uc,UcError,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE,UC_HOOK_INTR,UC_HOOK_MEM_INVALID,UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE,UC_PROT_READ
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_ECX,UC_X86_REG_EDX,UC_X86_REG_ESI,UC_X86_REG_EDI,UC_X86_REG_EBX,UC_X86_REG_EBP,UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EFLAGS
from table_init.contract import BASE,STACK,CANDIDATE,STOP,PRESERVED,VALUES,digest,row,words
from windows_tracking import load_target
STATE,START,CONT,ROWS=0x4ba5d4,0x4ba62c,0x4ba634,0x4ba648
TOP,RIGHT,BOTTOM=0x49ca30,0x49ca34,0x49ca38
AREA,END,EDGE,OUTPUT=0x760000,0x764000,0x760100,0x761000
class Oracle:
 targets={'_Lisa_ClipRasterEdgeToViewport':0x750000,'_Lisa_InitRasterEdgeSteps':0x751000,
          '_Lisa_ClipRasterEdgeAtRightBoundary':0x752000,'_Lisa_EmitRasterPackets':0x753000}
 data_targets={'_g_lisaRasterEdgeState':STATE,'_g_lisaRasterClipContinuation':CONT,
               '_g_lisaRasterClipContinuationRows':ROWS,'_g_lisaRasterClipTopBound':TOP,
               '_g_lisaRasterClipBottomBound':BOTTOM}
 def __init__(self,root):
  from lisa_gradient.original_pixels import verify
  verify(root)
  from lisa_uv_clip.original_direct import verify as verify_direct
  verify_direct(root)
  self.target,raw=load_target(root);pe=pefile.PE(data=raw)
  for a,n,h in ((ENTRY,SIZE,SHA),(0x64e790,267,'2188247843aba6edef5dd162bfa36ed6df2f7c61a3c6545b577c321ac74df407'),
                (0x64e4e0,76,'1562fc87ffaf8d392ec3b5fc8aceed1f644444f08b260e7639f46acc4cc83df5'),
                (0x64e530,539,'e7d117deb6e49921e196eb44f1675d080c2989d48c048297030fcf484ee0f287'),
                (0x64e74b,63,'52ed2e7c070353ee44d13b55b49332ac13fc9215993b17640fe007cf090ebd54')):
   assert digest(pe.get_data(a-BASE,n))==h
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
 def capture(self,body,case):
  e=Uc(UC_ARCH_X86,UC_MODE_32);e.mem_map(BASE,self.size);e.mem_write(BASE,self.image)
  e.mem_map(AREA,END-AREA);e.mem_write(AREA,b'\xa5'*(END-AREA));e.mem_write(STATE,b'\xaf'*116);e.mem_write(0x4ba5c0,words(case.get('ug',0x12345),case.get('vg',0xfedcba98)))
  e.mem_write(TOP,words(case.get('top',0),case.get('right',16384),case.get('bottom',16384)))
  e.mem_write(0x49ca0c,words(case.get('left',0),case.get('top_row',0)));e.mem_write(0x49ca18,words(case.get('bottom_row',64)))
  edge=case.get('edge',EDGE);output=case.get('output',OUTPUT)
  if AREA<=edge<=END-32 or STATE<=edge<=STATE+112 or TOP-12<=edge<=BOTTOM:
   e.mem_write(edge,words(*case.get('values',(-512,-256,20000,17000,0x1111,0x2222,0x3333,0x4444))))
  e.mem_map(STACK&~4095,4096);e.mem_write(STACK,words(STOP,edge,output));e.reg_write(UC_X86_REG_ESP,STACK);e.reg_write(UC_X86_REG_EFLAGS,0x202)
  for reg,value in zip(PRESERVED,VALUES):e.reg_write(reg,value)
  if body is None:e.reg_write(UC_X86_REG_ESI,edge);e.reg_write(UC_X86_REG_EBX,output)
  else:
   e.mem_map(CANDIDATE,0x10000);e.mem_write(CANDIDATE,body)
   for name,address in self.targets.items():
    e.mem_map(address,4096);code=bytearray(b'\x53\x56\x57\x55\x8b\x7c\x24\x14')
    if name=='_Lisa_EmitRasterPackets':
     code+=b'\x57\x8b\x1f\x8b\x77\x04\x8b\x47\x08\x8b\x57\x0c\x8b\x4f\x14';target=0x64e4e0
     code+=b'\xe8'+words(target-(address+len(code)+5))
     code+=b'\x5d\x89\x5d\x00\x89\x75\x04\x89\x45\x08\x89\x55\x0c\x89\x7d\x10\x89\x4d\x14'
    else:
     code+=b'\x89\xfe';target={'_Lisa_InitRasterEdgeSteps':0x64e790,'_Lisa_ClipRasterEdgeToViewport':0x64e530,'_Lisa_ClipRasterEdgeAtRightBoundary':0x64e74b}[name]
     code+=b'\xe8'+words(target-(address+len(code)+5))
    code+=b'\x5d\x5f\x5e\x5b\xc3';e.mem_write(address,bytes(code))
  if case.get('readonly'):e.mem_protect(OUTPUT,4096,UC_PROT_READ)
  callbacks=[];step_count=0;emit_count=0
  def callback(uc,pc,_size,_data):
   nonlocal step_count,emit_count
   if pc==0x64e74a and 'continuation' in case:
    callbacks.append('viewport-return');uc.mem_write(CONT,words(case['continuation'],case.get('saved_x',8192),case.get('saved_y',20000),1234,5678))
   if pc==0x64e89a:
    step_count+=1
    name='count_after_step'+str(step_count)
    if name in case:
     callbacks.append('step-return-'+str(step_count));uc.mem_write(output+4 if step_count==1 else ROWS,words(case[name]));uc.mem_write(START,words(0x12345678))
   if pc==0x64e789 and case.get('zero_after_clamp'):
    callbacks.append('clamp-return');uc.mem_write((edge+12)&0xffffffff,bytes(uc.mem_read((edge+4)&0xffffffff,4)))
   if pc==0x64e52b:
    emit_count+=1
    if emit_count==1 and 'continuation_after_emit' in case:
     callbacks.append('emitter-return');uc.mem_write(CONT,words(case['continuation_after_emit'],8192,20000,1234,5678))
  for a in (0x64e74a,0x64e89a,0x64e789,0x64e52b):e.hook_add(UC_HOOK_CODE,callback,begin=a,end=a)
  accesses=[];faults=[];interrupts=[];bounded=False
  def access(uc,_kind,address,size,value,op):
   nonlocal bounded
   if op=='read':value=int.from_bytes(uc.mem_read(address,size),'little')
   accesses.append((op,address,size,value&0xffffffff))
   if len(accesses)>=1536:bounded=True;uc.emu_stop()
  def fault(_uc,kind,address,size,_value,_data):faults.append((kind,address,size));return False
  def interrupt(uc,number,_data):interrupts.append(number);uc.emu_stop()
  for a,s in ((AREA,END-AREA),(STATE&~4095,8192),(TOP&~4095,8192)):
   e.hook_add(UC_HOOK_MEM_READ,access,'read',begin=a,end=a+s-1);e.hook_add(UC_HOOK_MEM_WRITE,access,'write',begin=a,end=a+s-1)
  e.hook_add(UC_HOOK_MEM_INVALID,fault);e.hook_add(UC_HOOK_INTR,interrupt)
  try:e.emu_start(ENTRY if body is None else CANDIDATE,STOP,count=200000)
  except UcError:
   if not faults:raise
  returned=e.reg_read(UC_X86_REG_EIP)==STOP
  if returned:
   assert e.reg_read(UC_X86_REG_ESP)==STACK+4 and e.mem_read(STACK,12)==words(STOP,edge,output)
   assert not e.reg_read(UC_X86_REG_EFLAGS)&0x400
   if body is None:assert e.reg_read(UC_X86_REG_EBP)==VALUES[3]
   else:assert tuple(e.reg_read(r) for r in PRESERVED)==VALUES
  else:assert faults or interrupts or bounded
  return dict(final=dict(returned=returned,faults=faults,interrupts=interrupts,bounded=bounded,callbacks=callbacks,
                  contents=[digest(e.mem_read(a,s)) for a,s in ((AREA,END-AREA),(STATE&~4095,8192),(TOP&~4095,8192))]),accesses=accesses)
 def compare(self,bodies):
  cases=[{},dict(values=(512,257,4096,511,0,0,0,0)),dict(edge=0),dict(output=0),dict(edge=END-12),dict(output=END-4),dict(readonly=True)]
  cases.extend(dict(output=a) for a in (EDGE,EDGE+4,STATE,STATE+80,STATE+84,STATE+88,CONT,CONT+4,ROWS,TOP,TOP+4))
  cases.extend(dict(edge=a) for a in (STATE,STATE+80,STATE+84,STATE+88,CONT,CONT+4,TOP-8,TOP-4,TOP,RIGHT,BOTTOM))
  cases.extend(dict(continuation=n) for n in (0,1,2,0xffffffff))
  cases.extend(dict(continuation_after_emit=n) for n in (0,1,2,0xffffffff))
  cases.extend(dict(continuation=1,zero_after_clamp=True) for _ in (0,))
  cases.extend(dict(continuation=1,**{name:n}) for name in ('count_after_step1','count_after_step2') for n in (0,1,2,-1,-0x80000000,0x7fffffff))
  values=(-0x80000000,-256,0,256,16384,0x7fffffff)
  for x0,y0,x1,y1 in product(values,repeat=4):cases.append(dict(values=(x0,y0,x1,y1,0x1111,0x2222,0x3333,0x4444)))
  rng=Random(ENTRY);cases.extend(dict(values=tuple(rng.getrandbits(32) for _ in range(8)),top=rng.getrandbits(32),right=rng.getrandbits(32),bottom=rng.getrandbits(32),left=rng.getrandbits(32),ug=rng.getrandbits(32),vg=rng.getrandbits(32)) for _ in range(128))
  return [row(str(i)+':'+str(c),self.capture(None,c),{n:self.capture(b,c) for n,b in bodies.items()}) for i,c in enumerate(cases)]
