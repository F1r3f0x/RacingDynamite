"""Complete original/C network setup, ordered state, direction, FP and faults."""
import struct,itertools
from unicorn import UC_HOOK_CODE,UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE,UC_HOOK_MEM_INVALID,UC_PROT_READ,UC_PROT_NONE,UcError
from unicorn.x86_const import *
from table_init.contract import OriginalImage,words,STACK,STOP,CANDIDATE,PRESERVED,VALUES
from memory_digest import memory_digest
from matching_core import Coff
from port_leaf_contract import bind_body

TARGET=0x459d40;CALLER=0x404610;CALL=0x404673;API=0x710000;IAT=0x64c3f4
PUBLIC={'_g_multiplayerMode':0x50f9e4,'_g_networkFlagPrimary':0x4baaf8,'_g_networkFlagSecondary':0x4baafc,'_g_networkPlayerCount':0x50f7a8,'_g_networkEnumCount':0x510bec,'_g_networkSessionActive':0x4bab00,'_g_networkLocalState':0x50f810,'_g_networkPlayerIds':0x50f7b0,'_g_networkEnumActive':0x50f988,'_g_networkEnumPlayerIds':0x50f8d8,'_g_networkEnumRecords':0x50f9f0,'_g_networkPlayerRecords':0x5102f0,'_g_nativeWindowInstance':0x4c5398,'_Network_DialogProcedure@16':0x45a3c0,'__imp__DialogBoxParamA@20':IAT}
class Oracle(OriginalImage):
 def __init__(self,root):
  super().__init__(root,TARGET,205,'605c37e7aefabf0a4ed43779b7f95562ea58ccede176a92805b6d75387350c00',CALLER,CALL,290,'f700152c6fb9fc9e1952464ea062ee0dbeba544a3cea1323b659c706019c04ff')
 def cases(self):
  for df,seed,ret,changed in itertools.product((0,1),(0x25,0xa7),(0,0xffffffff),(False,True)):
   yield dict(df=df,seed=seed,api_return=ret,callback_changes=changed)
  for df,pc,rc,depth in itertools.product((0,1),(0,0x200,0x300),range(4),(0,2)):
   yield dict(df=df,seed=0x25,api_return=0,callback_changes=False,cw=0x7f|pc|(rc<<10),depth=depth)
  for df,n in itertools.product((0,1),(0,1,2,5,6,7,28,29,51,52,74,75,97,98,99,100,200,373)):
   yield dict(df=df,seed=0x25,api_return=0,callback_changes=False,stop_after=n)
  for df in (0,1):
   yield dict(df=df,seed=0x25,api_return=0,callback_changes=False,fault='instance')
 def observe(self,code,c):
  e=self.mapped((),code);e.mem_map(API,4096);e.mem_write(API,b'\xc3');e.mem_write(IAT,words(API))
  e.mem_write(0x50f000,bytes([c['seed']])*0x2000);e.mem_write(0x4ba000,bytes([c['seed']])*0x1000);e.mem_write(0x4c5398,words(0x31415926))
  e.reg_write(UC_X86_REG_EFLAGS,0x202|(c['df']<<10));e.reg_write(UC_X86_REG_FPTAG,0xffff);e.reg_write(UC_X86_REG_FPSW,0);e.reg_write(UC_X86_REG_FPCW,c.get('cw',0x37f))
  if c.get('depth'):
   e.reg_write(UC_X86_REG_FP7,(13835058055282163712,16383));e.reg_write(UC_X86_REG_FP6,(13835058055282163712,16384));e.reg_write(UC_X86_REG_FPTAG,4095);e.reg_write(UC_X86_REG_FPSW,6<<11)
  trace=[];faults=[];stores=0;pending=False
  expected=[0x50f9e4,0x4baaf8,0x4baafc,0x50f7a8,0x510bec,0x4bab00]
  for base in (0x50f878,0x50f7b0,0x50f988,0x50f8d8):expected.extend(base+(-4 if c['df'] else 4)*i for i in range(23))
  for i in range(23):
   for off in (0,80,84,88,92,96):
    for base in (0x50f9f0,0x5102f0):expected.append(base+100*i+off)
  assert len(expected)==374
  def protect(uc):
   page=expected[c['stop_after']]&~4095;uc.mem_protect(page,4096,UC_PROT_READ);trace.append(('protection',page,4096,UC_PROT_READ))
  if c.get('stop_after')==0:protect(e)
  if c.get('fault')=='instance':e.mem_protect(0x4c5000,4096,UC_PROT_NONE);trace.append(('protection',0x4c5000,4096,UC_PROT_NONE))
  def access(uc,kind,address,size,value,op):
   nonlocal stores,pending
   if not (0x50f000<=address<0x511000 or 0x4baaf8<=address<0x4bab04 or address==0x4c5398):return
   if op=='read':value=int.from_bytes(uc.mem_read(address,size),'little')
   trace.append((op,address,size,value&((1<<(size*8))-1)))
   if op=='write':
    stores+=1
    if stores==c.get('stop_after'):pending=True
  def call(uc,address,size,user):
   nonlocal pending
   if pending:protect(uc);pending=False
   if address!=API:return
   sp=uc.reg_read(UC_X86_REG_ESP);ret,*args=struct.unpack('<6I',uc.mem_read(sp,24));trace.append(('dialog',*args))
   if c['callback_changes']:
    uc.mem_write(0x50f9e4,words(3));uc.mem_write(0x50f7a8,words(7));trace.append(('callback-effects',0x50f9e4,3,0x50f7a8,7))
   uc.reg_write(UC_X86_REG_EAX,c['api_return']);uc.reg_write(UC_X86_REG_ESP,sp+24);uc.reg_write(UC_X86_REG_EIP,ret)
  def fault(uc,kind,address,size,value,user):faults.append((kind,address,size));return False
  e.hook_add(UC_HOOK_MEM_READ,access,'read');e.hook_add(UC_HOOK_MEM_WRITE,access,'write');e.hook_add(UC_HOOK_CODE,call);e.hook_add(UC_HOOK_MEM_INVALID,fault)
  try:e.emu_start(TARGET if code is None else CANDIDATE,STOP,count=1000000)
  except UcError:
   if not faults:raise
  if not faults:
   assert e.reg_read(UC_X86_REG_EIP)==STOP and e.reg_read(UC_X86_REG_ESP)==STACK+4
   assert tuple(e.reg_read(r) for r in PRESERVED)==VALUES and (e.reg_read(UC_X86_REG_EFLAGS)>>10)&1==c['df']
  return dict(final=dict(faults=faults,eax=e.reg_read(UC_X86_REG_EAX) if not faults else None,flags=e.reg_read(UC_X86_REG_EFLAGS)&0x400 if not faults else None,fp=([e.reg_read(r) for r in (UC_X86_REG_FPCW,UC_X86_REG_FPSW,UC_X86_REG_FPTAG)]+[e.reg_read(UC_X86_REG_FP7-i) for i in range(c.get('depth',0))]) if not faults else None,memory=memory_digest(e,0x400000,self.size),network_region=bytes(e.mem_read(0x50f700,0x1500)).hex(),scalar_region=bytes(e.mem_read(0x4baaf8,12)).hex()),accesses=trace)
def linked_body(raw):
 return bind_body(Coff(raw).function('_Network_ResetSetupDialogState'),CANDIDATE,{},PUBLIC)
