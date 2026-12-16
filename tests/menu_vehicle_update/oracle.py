"""Complete original/C memory,ordering,API,ABI and masked-FP comparison."""
import itertools,struct
from unicorn import UcError,UC_HOOK_CODE,UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE,UC_HOOK_MEM_INVALID
from unicorn.x86_const import *
from memory_digest import memory_digest
from matching_core import Coff
from port_leaf_contract import bind_body
from table_init.contract import OriginalImage,words,digest,CANDIDATE,STACK,STOP,PRESERVED,VALUES
from menu_cheats.contract import CheatOracle
from font_scan.contract import locked_conversion
ENTRY=0x4109d0
PUBLIC={'_g_menuPageRuntime': 5001160, '_g_menuVehiclePreviewFirstFrame': 5000832, '_g_menuVehiclePreviewStepFraction': 5000776, '_g_viewDistance': 5000796}
CALLS={'_Menu_GetVehiclePreviewDeltaTime': 4265392, '_Menu_ReadVehiclePreviewDeltaTime': 7606272, '__ftol': 4625676, '_Menu_ProcessControls': 4263296, '_Menu_PollAudio': 4265520, '_Menu_SaveVehiclePreviewState': 4265248}
calls=CALLS
HELPERS={'_Menu_GetVehiclePreviewDeltaTime': {'va': 4265392, 'bytes': 117, 'sha256': '57c964f9ef6d2a65c53d881cb53f359674a2604718aa67020197e0d95f1f83d1'}, '__ftol': {'va': 4625676, 'bytes': 39, 'sha256': 'd0a2aca68648a0ae9d5cbfae1b276d4a64d4f797fc0c60f28b64096cdfa3148c'}, '_Menu_ProcessControls': {'va': 4263296, 'bytes': 1940, 'sha256': '7adc62baa5eed800a9ea72d0f8c907879859e02c70482d7173962446ea3c5ee4'}, '_Menu_PollAudio': {'va': 4265520, 'bytes': 15, 'sha256': '4a8135675028c7c83bb15cd7716480551658d179b55636c56411dd0b5ec53a67'}, '_Menu_SaveVehiclePreviewState': {'va': 4265248, 'bytes': 106, 'sha256': 'c65385e40565ca7b5084efcfdeb5add6dc8ae6daf256871dd397541622b95aeb'}}
DATA=0x710000;PAGE=DATA+0x100;CALLBACK=DATA+0xf000
STATE=PUBLIC['_g_menuPageRuntime'];FRAC=PUBLIC['_g_menuVehiclePreviewStepFraction'];DISTANCE=PUBLIC['_g_viewDistance'];FIRST=PUBLIC['_g_menuVehiclePreviewFirstFrame'];CLOCK=0x49373c;STEP=STATE+0x170;DELTA=STATE+0x1b8;EXIT=STATE+0x16c
class Oracle(OriginalImage):
 def __init__(self,root):
  super().__init__(root,0x4109d0,287,'25e0002c6867cbfe9a11e027cb2d6a8dc0c1117587078042304b8e66ef7467b2',0x402c00,0x40375b,3307,'c29db725ca57cfbf02a44801ac7313c6af0b9dec036b8b966a583f0520f9115e')
  op,displacement=struct.unpack('<Bi',self.image[0x37aa:0x37af]);assert op==0xe8 and 0x4037af+displacement==0x4109d0
  self.runtime=locked_conversion(root,self.image)
  self.helpers=HELPERS
  for name,record in HELPERS.items():
   address=record['va']-0x400000;assert digest(self.image[address:address+record['bytes']])==record['sha256']
 def observe(self,body,c):
  code=None if body is None else body['entry'];e=self.mapped((),code)
  if body is not None:e.mem_map(0x741000,0x1000);e.mem_write(0x741000,body['helper'])
  e.mem_map(DATA,0x10000);e.mem_write(DATA,b'\xa5'*0x10000);e.mem_write(STATE,b'\0'*0x372);e.mem_write(PAGE,words(CALLBACK if c.get('callback') else 0,0,0,0,0,c.get('selection',7)))
  e.mem_write(STATE+0x2d0,words(c.get('page',PAGE)));e.mem_write(STATE+0x2c8,struct.pack('<d',10.0-c.get('dt',.75)));e.mem_write(CLOCK,words(250));e.mem_write(FRAC,b'\x77'*8);e.mem_write(DISTANCE,words(c.get('distance',50)));e.mem_write(FIRST,words(c.get('first',1)));e.mem_write(EXIT,words(c.get('exit',0)));e.mem_write(STATE+0x36e,words(17))
  e.reg_write(UC_X86_REG_FPTAG,0xffff);e.reg_write(UC_X86_REG_FPSW,0);depth=c.get('depth',0);e.reg_write(UC_X86_REG_FPCW,c.get('cw',0x37f))
  if depth:
   e.reg_write(UC_X86_REG_FP7,(0xc000000000000000,0x3fff));e.reg_write(UC_X86_REG_FP6,(0xc000000000000000,0x4000));e.reg_write(UC_X86_REG_FPTAG,0x0fff);e.reg_write(UC_X86_REG_FPSW,6<<11)
  def fp():return [e.reg_read(r) for r in (UC_X86_REG_FPCW,UC_X86_REG_FPSW,UC_X86_REG_FPTAG)]+[e.reg_read(UC_X86_REG_FP7-i) for i in range(depth)]
  def snapshot():return dict(step=struct.unpack('<i',e.mem_read(STEP,4))[0],delta=e.mem_read(DELTA,8).hex(),fraction=e.mem_read(FRAC,8).hex(),distance=struct.unpack('<i',e.mem_read(DISTANCE,4))[0])
  before_fp=fp();trace=[];faults=[];helper_counts={};writes=0;pending=False;bounded=False;fired=False
  def access(uc,kind,a,n,v,op):
   nonlocal writes,pending
   if op=='read':v=int.from_bytes(uc.mem_read(a,n),'little')
   else:v&=(1<<(8*n))-1
   trace.append([op,a,n,v])
   if op=='write' and a==STEP:
    writes+=1
    if writes>=17:pending=True
  def dispatch(uc,a,n,user):
   nonlocal bounded,pending,fired
   if pending:bounded=True;uc.emu_stop();return
   names=[name for name,v in CALLS.items() if v==a]
   name=names[0] if names else 'callback' if a==CALLBACK else None
   if not name:return
   helper_counts[name]=helper_counts.get(name,0)+1
   if name not in ('__ftol','_Menu_ReadVehiclePreviewDeltaTime'):trace.append(['call',name,snapshot()])
   if name not in ('_Menu_ProcessControls','_Menu_PollAudio','callback'):return
   effect=c.get('effect')
   if name=='_Menu_ProcessControls' and not fired:
    if effect=='controls-delta':uc.mem_write(DELTA,struct.pack('<d',3.25));trace.append(['external-effect',DELTA,8,struct.pack('<d',3.25).hex()]);fired=True
    if effect=='controls-wrap-step':uc.mem_write(STEP,words(0x7fffffff));trace.append(['external-effect',STEP,4,0x7fffffff]);fired=True
    if effect=='controls-negative-distance':uc.mem_write(DISTANCE,words(-1));trace.append(['external-effect',DISTANCE,4,0xffffffff]);fired=True
   sp=uc.reg_read(UC_X86_REG_ESP);ret=int.from_bytes(uc.mem_read(sp,4),'little');uc.reg_write(UC_X86_REG_EAX,0x11223344);uc.reg_write(UC_X86_REG_ECX,0xdeadbeef);uc.reg_write(UC_X86_REG_EDX,0xcafebabe);uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,ret)
  def fault(uc,kind,a,n,v,user):faults.append((kind,a,n));return False
  for start,end in ((0x400000,0x400000+self.size-1),(DATA,DATA+0xffff)):
   e.hook_add(UC_HOOK_MEM_READ,access,'read',begin=start,end=end);e.hook_add(UC_HOOK_MEM_WRITE,access,'write',begin=start,end=end)
  e.hook_add(UC_HOOK_CODE,dispatch);e.hook_add(UC_HOOK_MEM_INVALID,fault)
  try:e.emu_start(ENTRY if code is None else CANDIDATE,STOP,count=2000000)
  except UcError:
   if not faults:raise
  returned=e.reg_read(UC_X86_REG_EIP)==STOP and not faults and not bounded
  assert returned or faults or bounded,('unexpected safety cap',c)
  if returned:assert e.reg_read(UC_X86_REG_ESP)==STACK+4 and e.mem_read(STACK,4)==words(STOP) and tuple(e.reg_read(r) for r in PRESERVED)==VALUES and not e.reg_read(UC_X86_REG_EFLAGS)&0x400
  return dict(final=dict(outcome='returned' if returned else 'fault' if faults else 'bounded',result=e.reg_read(UC_X86_REG_EAX) if returned else None,faults=faults,image=memory_digest(e,0x400000,self.size),data=memory_digest(e,DATA,0x10000),fp=fp() if returned else None,state=snapshot()),accesses=trace,helper_counts=helper_counts)
 def cases(self):
  inputs=[dict(dt=dt,distance=d,first=f,callback=b,exit=x) for dt,d,f,b,x in itertools.product((-.5,0.,.75,1.,2.5,12.),(0,1,25,50),(0,1),(False,True),(0,1))]
  inputs += [dict(dt=.75,distance=0,callback=True,effect=effect) for effect in ('controls-delta','controls-wrap-step','controls-negative-distance')]
  inputs += [dict(dt=dt,distance=0,callback=True) for dt in (float('nan'),float('-inf'),float('inf'),-2147483649.25)]
  inputs += [dict(dt=.75,distance=0,callback=True,cw=0x7f|pc|(rc<<10),depth=depth) for pc,rc,depth in itertools.product((0,0x200,0x300),range(4),(0,2))]
  return inputs

def linked_body(raw):
 coff=Coff(raw);helper=coff.function('_Menu_ReadVehiclePreviewDeltaTime')
 return dict(entry=bind_body(coff.function('_Menu_UpdateVehiclePreview'),CANDIDATE,CALLS,PUBLIC),helper=bind_body(helper,0x741000,{}, {'_g_menuPageRuntime':STATE}))
