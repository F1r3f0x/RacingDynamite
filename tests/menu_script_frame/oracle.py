"""Complete script-frame cursor/context behavior with controlled child boundaries."""
import json,struct
from itertools import product
import pefile
from unicorn import Uc,UcError,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE,UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE,UC_HOOK_MEM_INVALID,UC_PROT_READ
from unicorn.x86_const import *
from matching_core import Coff
from port_leaf_contract import bind_body
from memory_digest import memory_digest
from table_init.contract import BASE,STACK,STOP,CANDIDATE,PRESERVED,VALUES,digest,words
from windows_tracking import load_target
RVA,SIZE,SHA=0xc740,207,'6a7d4791be036b83c5ea37f96059febd069862cecb8012435a9aefe4e972ab6a'
RAM,END,TABLE,ALT_TABLE,FRAME,LOOKUP,COMMANDS=0x770000,0x780000,0x771000,0x772000,0x773000,0x774000,0x775000
SEQ,OFFSET,BYTES,ROOT,CTX,MODE,RESOLUTIONS=0x4be5dc,0x4be75c,0x4be760,0x4be630,0x498730,0x4be730,0x47dc30
CALLS={'_Menu_UpdateAudio':0x403e70,'_Menu_BuildScriptFrameCommands':0x410440,'_Menu_ExecuteRasterCommands':0x40c720}
def at(p,i,s):return (p+i*s)&0xffffffff
class Oracle:
 def __init__(self,root):
  self.root=root;self.target,raw=load_target(root);assert digest(raw)==self.target['sha256'].lower()=='7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782'
  pe=pefile.PE(data=raw);assert pe.OPTIONAL_HEADER.ImageBase==BASE and digest(pe.get_data(RVA,SIZE))==SHA
  self.image,self.size=pe.get_memory_mapped_image(),pe.OPTIONAL_HEADER.SizeOfImage
  self.bindings={'_g_menuScriptSeqIndex':SEQ,'_g_menuLoadedFileBuffer':ROOT,'_g_menuScriptFrameOffset':OFFSET,'_g_menuScriptTableByteSize':BYTES,'_g_menuShadeTablePtr':0x4be610,'_g_menuRasterContext':CTX,'_g_menuBackdropPixelBuffer':0x4be81c,'_g_menuResolutionMode':MODE,'_g_lisaRasterClipRightBound':0x49ca34,'_g_menuStartupTables':RESOLUTIONS}
 def linked_body(self,raw):return bind_body(Coff(raw).function('_Menu_RenderScriptPlayerFrame'),CANDIDATE,CALLS,self.bindings)
 def fp(self,e,c):return [e.reg_read(UC_X86_REG_FPCW),e.reg_read(UC_X86_REG_FPSW),e.reg_read(UC_X86_REG_FPTAG),[e.reg_read(UC_X86_REG_FP7-i) for i in range(c.get('depth',0))]]
 def capture(self,body,c):
  e=Uc(UC_ARCH_X86,UC_MODE_32);e.mem_map(BASE,self.size);e.mem_write(BASE,self.image)
  e.mem_map(RAM,END-RAM);e.mem_write(RAM,b'\xa5'*(END-RAM))
  e.mem_map(STACK&~4095,4096);e.mem_write(STACK&~4095,b'\x5a'*4096);e.mem_write(STACK,words(STOP));e.reg_write(UC_X86_REG_ESP,STACK);e.reg_write(UC_X86_REG_EFLAGS,0x202)
  for r,v in zip(PRESERVED,VALUES):e.reg_write(r,v)
  depth=c.get('depth',0);e.reg_write(UC_X86_REG_FPCW,c.get('cw',0x37f))
  for i in range(depth):e.reg_write(UC_X86_REG_FP7-i,(0xc000000000000000,0x3fff+i))
  e.reg_write(UC_X86_REG_FPTAG,0xffff>>(2*depth));e.reg_write(UC_X86_REG_FPSW,((8-depth)%8)<<11|c.get('sticky',0))
  if body is not None:e.mem_map(CANDIDATE,4096);e.mem_write(CANDIDATE,body)
  for table in [TABLE,ALT_TABLE]:
   for i in range(-32,33):e.mem_write(at(table,i,12),words(c.get('start',100+i*7)+(1000 if table==ALT_TABLE else 0),c.get('length',3),0x12345678))
  for a,v in [(SEQ,c.get('seq',0)),(OFFSET,c.get('offset',0)),(BYTES,c.get('bytes',36)),(ROOT,c.get('table',TABLE)),(0x4be610,c.get('lookup',LOOKUP)),(0x4be81c,c.get('frame',FRAME)),(MODE,c.get('mode_index',0)),(0x49ca34,0x12345678)]:e.mem_write(a,words(v))
  e.mem_write(CTX,b'\xcc'*32)
  if 'dims' in c:e.mem_write(at(RESOLUTIONS,c.get('mode_index',0),8),words(*c['dims']))
  if c.get('mode')=='readonly-context':e.mem_protect(CTX&~4095,4096,UC_PROT_READ)
  if c.get('mode')=='readonly-counters':e.mem_protect(SEQ&~4095,4096,UC_PROT_READ)
  trace=[];faults=[];fired=set();before_fp=self.fp(e,c)
  def inject(name,changes):
   if name in fired:return
   fired.add(name)
   for a,v in changes:e.mem_write(a,words(v));trace.append(('inject',name,a,v&0xffffffff))
  def access(uc,kind,a,size,value,op):
   if not (BASE<=a<BASE+self.size or RAM<=a<END):return
   if op=='r':value=int.from_bytes(uc.mem_read(a,size),'little')
   trace.append((op,a,size,value&((1<<(8*size))-1)))
   mode=c.get('mode','')
   if op=='w' and a==OFFSET:
    if mode=='change-length-after-offset':inject(mode,[(TABLE+4,c.get('offset',0)+1)])
    if mode=='change-sequence-after-offset':inject(mode,[(SEQ,7)])
    if mode=='change-root-after-offset':inject(mode,[(ROOT,ALT_TABLE)])
   if op=='w' and a==SEQ:
    if mode=='change-count-after-sequence':inject(mode,[(BYTES,12)])
    if mode=='change-sequence-after-publication':inject(mode,[(SEQ,3)])
   if op=='w' and a==CTX:
    if mode=='change-mode-after-list':inject(mode,[(MODE,2)])
    if mode=='change-frame-after-list':inject(mode,[(0x4be81c,FRAME+128)])
  def helper(uc,a,size,user):
   names=[n for n,v in CALLS.items() if v==a]
   if not names:return
   name,=names;sp=uc.reg_read(UC_X86_REG_ESP);ret=int.from_bytes(uc.mem_read(sp,4),'little')
   args=() if name=='_Menu_UpdateAudio' else struct.unpack('<I',uc.mem_read(sp+4,4));trace.append(('call',name,args))
   mode=c.get('mode','')
   if name=='_Menu_UpdateAudio':
    result=c.get('audio_result',0x12345678)
    if mode=='audio-state-change':inject(mode,[(SEQ,2),(OFFSET,1),(ROOT,ALT_TABLE),(BYTES,36)])
   elif name=='_Menu_BuildScriptFrameCommands':
    result=c.get('commands',COMMANDS)
    if mode=='builder-state-change':inject(mode,[(0x4be610,LOOKUP+64),(0x4be81c,FRAME+128),(MODE,2)])
    if mode=='builder-context-alias':inject(mode,[(0x4be610,CTX),(0x4be81c,CTX+4)])
   else:result=c.get('raster_result',0x87654321)
   uc.reg_write(UC_X86_REG_EAX,result&0xffffffff);uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,ret)
  def fault(uc,kind,a,size,value,user):faults.append((kind,a,size));return False
  e.hook_add(UC_HOOK_MEM_READ,access,'r');e.hook_add(UC_HOOK_MEM_WRITE,access,'w');e.hook_add(UC_HOOK_CODE,helper);e.hook_add(UC_HOOK_MEM_INVALID,fault)
  try:e.emu_start(BASE+RVA if body is None else CANDIDATE,STOP,count=100000)
  except UcError:
   if not faults:raise
  returned=not faults and e.reg_read(UC_X86_REG_EIP)==STOP;assert returned or faults,('unexpected safety cap',c)
  if returned:
   assert e.reg_read(UC_X86_REG_ESP)==STACK+4 and e.mem_read(STACK,4)==words(STOP)
   assert tuple(e.reg_read(r) for r in PRESERVED)==VALUES and not e.reg_read(UC_X86_REG_EFLAGS)&0x400
   assert self.fp(e,c)==before_fp
  return dict(final=dict(outcome='returned' if returned else 'fault',faults=faults,ram=memory_digest(e, RAM, END-RAM),image=memory_digest(e, BASE, self.size),fp=self.fp(e,c)),accesses=trace)
 def scenarios(self):
  out=[dict(seq=s,offset=o,length=n,bytes=b) for s,o,n,b in product([0,1,2,3,-1],[0,1,2,3,-1],[0,1,3],[0,12,36])]
  out += [dict(seq=s,offset=o,length=n,bytes=b,start=v) for s,o,n,b,v in [(0,0x7fffffff,0x80000000,-1,0x7fffffff),(0,0xffffffff,0,-12,0xffffffff),(0,0x80000000,0x80000001,-0x80000000,0x80000000),(0x7fffffff,0,1,36,0),(0x80000000,0,1,36,0)]]
  out += [dict(mode=m) for m in ['readonly-context','readonly-counters','change-length-after-offset','change-sequence-after-offset','change-root-after-offset','change-mode-after-list','change-frame-after-list','audio-state-change','builder-state-change','builder-context-alias']]
  out += [dict(mode=m,offset=2,seq=0) for m in ['change-count-after-sequence','change-sequence-after-publication']]
  out += [dict(mode_index=v) for v in [-2,-1,0,1,2,3,4,5,8,0x20000000,0x40000000,0x7fffffff,0x80000000]]
  out += [dict(dims=v) for v in [(0,0),(-1,-1),(-0x80000000,0x7fffffff),(3,5)]]
  out += [dict(table=v) for v in [0,END,END-4,OFFSET-4,SEQ,CTX,ROOT]]
  out += [dict(commands=v) for v in [0,-1,CTX]]
  return out
 def cases(self):
  out=self.scenarios()
  out += [dict(cw=0x7f|pc|(rc<<10),depth=d,sticky=0x21,offset=2) for pc,rc,d in product([0,0x200,0x300],range(4),[0,2])]
  return out
 def compare(self,variants):
  from table_init.contract import row
  return [row(str(i)+':'+json.dumps(c,sort_keys=True),self.capture(None,c),{n:self.capture(body,c) for n,body in variants.items()}) for i,c in enumerate(self.cases())]
