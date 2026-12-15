"""Execute the clipped-left builder with authenticated original callees."""
ENTRY=0x64e380
SIZE=229
SHA='6e2e7eeea1e91a7b0b1e6a12a72b7884ce0c0fcbb3f75e3c17e2681d08e33602'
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
 targets={'_Lisa_ClipRasterLeftEdgeToViewport':0x750000,'_Lisa_InitRasterLeftSteps':0x751000,
          '_Lisa_ClipRasterLeftEdgeAtRightBoundary':0x752000,'_Lisa_EmitClippedRasterLeftEdge':0x753000}
 data_targets={'_g_lisaRasterEdgeState':STATE,'_g_lisaRasterClipContinuation':CONT,
               '_g_lisaRasterClipContinuationRows':ROWS,'_g_lisaRasterClipTopBound':TOP,
               '_g_lisaRasterClipBottomBound':BOTTOM,'_g_lisaRasterClipTopRow':0x49ca10,
               '_g_lisaRasterClipBottomRow':0x49ca18}
 def __init__(self,root):
  from lisa_clipped_left.original_pixels import verify
  verify(root)
  self.target,raw=load_target(root);pe=pefile.PE(data=raw)
  for a,n,h in ((ENTRY,SIZE,SHA),(0x64ea00,125,'59bcf28acf07ad2bdd97da6ad31f66ee2aad4c4c1df79f342dae5a97bf3db1c5'),
                (0x64e4a0,58,'a82a99a2c320d7752ecb8661b576c6ea823547a470c058527286f94ab4d43053'),
                (0x64e8a0,314,'266fc8928c44c1eb6ae115fb7e942d6ce38ce2670b5091e81e981222304d51fc'),
                (0x64e9da,29,'88250a912fddbcf2bccd8006330b19624f4e96662888caaaf03e1ce97297e5ac')):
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
  e.mem_map(AREA,END-AREA);e.mem_write(AREA,b'\xa5'*(END-AREA));e.mem_write(STATE,b'\xaf'*116)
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
    e.mem_map(address,4096);code=bytearray(b'\x53\x56\x57\x55\x8b\x44\x24\x14')
    if name=='_Lisa_EmitClippedRasterLeftEdge':
     # Retain the private C cursor pointer beneath the original call frame.
     code+=b'\x50\x8b\x18\x8b\x50\x04\x8b\x48\x18';target=0x64e4a0
     code+=b'\xe8'+words(target-(address+len(code)+5))
     # ESI no longer holds the edge: the original emitter caches the left bound.
     code+=b'\x5e\x89\x1e\x89\x56\x08\x89\x7e\x0c\x89\x46\x10\x89\x6e\x14\x89\x4e\x18'
    else:
     code+=b'\x89\xc6';target={'_Lisa_InitRasterLeftSteps':0x64ea00,'_Lisa_ClipRasterLeftEdgeToViewport':0x64e8a0,'_Lisa_ClipRasterLeftEdgeAtRightBoundary':0x64e9da}[name]
     code+=b'\xe8'+words(target-(address+len(code)+5))
    code+=b'\x5d\x5f\x5e\x5b\xc3';e.mem_write(address,bytes(code))
  if case.get('readonly'):e.mem_protect(OUTPUT,4096,UC_PROT_READ)
  callbacks=[];step_count=0;emit_count=0
  def callback(uc,pc,_size,_data):
   nonlocal step_count,emit_count
   if pc==0x64e9d9 and 'continuation' in case:
    callbacks.append('viewport-return');uc.mem_write(CONT,words(case['continuation'],case.get('saved_x',8192),case.get('saved_y',2048)))
   if pc==0x64ea7c:
    step_count+=1
    name='count_after_step'+str(step_count)
    if name in case:
     callbacks.append('step-return-'+str(step_count));uc.mem_write(output+4 if step_count==1 else ROWS,words(case[name]));uc.mem_write(START,words(0x12345678))
   if pc==0x64e9f6 and case.get('zero_after_clamp'):
    callbacks.append('clamp-return');uc.mem_write((edge+12)&0xffffffff,bytes(uc.mem_read((edge+4)&0xffffffff,4)))
   if pc in (0x64e4cc,0x64e4d9):
    emit_count+=1
    if emit_count==1 and 'continuation_after_emit' in case:
     callbacks.append('emitter-return');uc.mem_write(CONT,words(case['continuation_after_emit'],8192,2048))
  for a in (0x64e9d9,0x64ea7c,0x64e9f6,0x64e4cc,0x64e4d9):e.hook_add(UC_HOOK_CODE,callback,begin=a,end=a)
  accesses=[];faults=[];interrupts=[];bounded=False
  def access(uc,_kind,address,size,value,op):
   nonlocal bounded
   if op=='read':value=int.from_bytes(uc.mem_read(address,size),'little')
   accesses.append((op,address,size,value&0xffffffff))
   if len(accesses)>=512:bounded=True;uc.emu_stop()
  def fault(_uc,kind,address,size,_value,_data):faults.append((kind,address,size));return False
  def interrupt(uc,number,_data):interrupts.append(number);uc.emu_stop()
  for a,s in ((AREA,END-AREA),(STATE&~4095,4096),(TOP&~4095,4096)):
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
                  contents=[digest(e.mem_read(a,s)) for a,s in ((AREA,END-AREA),(STATE&~4095,4096),(TOP&~4095,4096))]),accesses=accesses)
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
  rng=Random(ENTRY);cases.extend(dict(values=tuple(rng.getrandbits(32) for _ in range(8)),top=rng.getrandbits(32),right=rng.getrandbits(32),bottom=rng.getrandbits(32),left=rng.getrandbits(32)) for _ in range(128))
  return [row(str(i)+':'+str(c),self.capture(None,c),{n:self.capture(b,c) for n,b in bodies.items()}) for i,c in enumerate(cases)]
