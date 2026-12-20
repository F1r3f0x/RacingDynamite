"""Replay complete model-loader effects with real authenticated parser helpers."""
import hashlib,json,struct
from pathlib import Path
from capstone import Cs,CS_ARCH_X86,CS_MODE_32
from unicorn import UC_HOOK_CODE,UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE,UC_HOOK_MEM_INVALID,UcError
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_ECX,UC_X86_REG_EDX,UC_X86_REG_EIP,UC_X86_REG_ESP,UC_X86_REG_EFLAGS
from table_init.contract import OriginalImage,CANDIDATE,execute,words,read_word,row,digest,PRESERVED,VALUES,STACK,STOP

LOAD,CREATE,ALLOC,PARSE=0x40ffe0,0x45ad80,0x45ae10,0x410170
POOL,STATE,SPRITES=0x63a300,0x4c4c50,0x4c4c68
DATA,HEAP,BAD=0x710000,0x730000,0x720000
NAME=0x492af0
HASH='169f095b3352d6d7e613103b20071b372ad2d53cf81b84edb6f5d2434c6afe57'
HELPERS={
 0x4101f0:(28,'70f61a5d32b8ce17c2ae0efeafa6ad52d8d992fb18c0230d8309db999b136873','size-a',1),
 0x410210:(25,'e4862559774b42bbe7f4f93f47aa853d1a11736fad6555367ac3d53e2afa5a7a','size-b',1),
 0x410230:(242,'c99dc700968b50692382a37b7863374d81b7943f2670810bae40a9fd4d9c7929','li02',2),
 0x410330:(270,'67e235f87849ca5a8ac131c0af914e49a19654faed44214ded68d6dadf892af6','li03',3),
 PARSE:(123,'91c97ad1e50d89a5f7a325ebb9fe28f6c94ce644b4a0d0e3c48affe24c9acd81','descriptors',1)}

def chunk(tag,payload):return tag+words(len(payload))+payload
def stream(kind):
 model=chunk(b'li00',words(0x1234));sequence=chunk(b'li01',words(0x1235,0x1236))
 record=struct.pack('<6H',0x8000,0xffff,0x8001,4,0xabcd,6)
 li02=chunk(b'li02',record+words(30))
 li03=chunk(b'li03',record+struct.pack('<HH',1,15))
 if kind=='loop-a':return b'li00'+words(-8)
 if kind=='loop-b':return b'li01'+words(-8)
 if kind=='empty':return b'lixx'
 if kind=='model':return model+b'lixx'
 if kind=='sequence':return sequence+b'lixx'
 if kind=='leading':return model+sequence+model+model+b'lixx'
 if kind=='normal':return sequence+model+model+b'lixx'
 if kind=='li02':return li02+b'lixx'
 if kind=='li03':return li03+b'lixx'
 if kind=='mixed':return model+li02+sequence+model+li03+model+b'lixx'
 if kind=='unknown-after':return li02+b'junk'
 return words(int(kind,16))

class Oracle(OriginalImage):
 def __init__(self,root):
  from windows_tracking import load_target
  import pefile
  _,raw=load_target(root);pe=pefile.PE(data=raw)
  caller=pe.get_data(0xca60,760)
  assert digest(caller)=='d69fbcc27ff1192a47e216a88ba70901d0652e0bd1addf885f191ad300135caf'
  calls=[i.address for i in Cs(CS_ARCH_X86,CS_MODE_32).disasm(caller,0x40ca60) if i.mnemonic=='call' and i.op_str=='0x40ffe0']
  assert len(calls)==1
  super().__init__(root,LOAD,397,HASH,0x40ca60,calls[0],760,digest(caller))
  for va,(size,sha,_,_) in HELPERS.items():assert digest(pe.get_data(va-0x400000,size))==sha
  assert pe.get_data(NAME-0x400000,14)==b'Script Player\0'

 def observe(self,code,case):
  kind,mode,count,a,b,fail,alignment=case
  root=DATA+(32 if mode=='backward' else alignment);lookup=DATA+0xa00;source=DATA+0x800
  args=[root,lookup,source]
  if mode=='pool-fail':args=[BAD]*3
  if mode=='bad-root':args[0]=BAD
  if mode=='bad-sprites':args[2]=BAD
  if mode=='sprite-next-fault':args[2]=DATA+4096-64
  if mode=='overlap-forward':args[2]=SPRITES-4
  if mode=='overlap-backward':args[2]=SPRITES+4
  e=self.mapped(args,code)
  e.mem_map(DATA,4096);e.mem_write(DATA,b'\xa5'*4096)
  e.mem_map(HEAP,0x8000);e.mem_write(HEAP,b'\xcd'*0x8000)
  e.mem_write(root,stream(kind));e.mem_write(source,words(*range(0x87650001,0x87650001+count),0))
  e.mem_write(lookup,words(*range(0x11110000,0x11110000+64)))
  e.mem_write(STATE,words(0x11111111,b,0x22222222,0x33333333,0x44444444,0x55555555,
   *range(0x98760001,0x98760011),a,0))
  e.mem_write(POOL,words(42))
  if mode=='backward':e.mem_write(root,b'li00'+words(-20,0x1234));e.mem_write(DATA+20,b'lixx')
  if mode=='sprite-next-fault':e.mem_write(args[2],words(*range(1,17)))
  trace=[];requests=[];helper_calls=[];normalized=[];allocation_returns=[]
  parser_return=None;in_parser=False;pending_pool=False;bounded=False

  def legitimate(value):
   if not allocation_returns or value!=allocation_returns[-1]:return False
   raw=bytes(e.mem_read(value-5,5))
   return raw[0]==0xe8 and value+struct.unpack_from('<i',raw,1)[0]==ALLOC

  def service(uc,pc,width,unused):
   nonlocal parser_return,in_parser,bounded
   if parser_return is not None and pc==parser_return:in_parser=False
   if pc not in HELPERS and pc not in (CREATE,ALLOC):return
   sp=uc.reg_read(UC_X86_REG_ESP)
   if pc in HELPERS:
    _,_,name,n=HELPERS[pc];values=list(struct.unpack('<'+'I'*n,uc.mem_read(sp+4,n*4)))
    if mode=='bounded' and len(helper_calls)>=8:
     trace.append(['bounded-after-eight-helper-calls',name,*values]);bounded=True;uc.emu_stop();return
    helper_calls.append([name,*values]);trace.append(['call',name,*values])
    if pc==PARSE:parser_return=read_word(uc,sp);in_parser=True
    return
   if pc==CREATE:
    pointer=read_word(uc,sp+4);assert bytes(uc.mem_read(pointer,14))==b'Script Player\0'
    trace.append(['pool-create','Script Player']);result=0xffffffff if mode=='pool-fail' else 7
   else:
    pool,size=struct.unpack('<II',uc.mem_read(sp+4,8));requests.append([pool,size]);trace.append(['alloc',pool,size])
    allocation_returns.append(read_word(uc,sp))
    result=HEAP+(len(requests)-1)*0x800
    if len(requests)==fail:result=0
    if mode=='bad-table' and len(requests)==4:result=BAD
    if mode=='alloc-refresh' and len(requests)==1:
     uc.mem_write(STATE+0x58,words(44));uc.mem_write(STATE+4,words(18));uc.mem_write(POOL,words(23))
     trace.append(['allocator-effect',44,18,23])
    if mode=='child-header-change' and len(requests)==1:
     uc.mem_write(root+4,words(0));trace.append(['allocator-header-effect',root+4,0])
   uc.reg_write(UC_X86_REG_EAX,result);uc.reg_write(UC_X86_REG_ECX,0xaabbccdd);uc.reg_write(UC_X86_REG_EDX,0xdeadbeef)
   uc.reg_write(UC_X86_REG_EIP,read_word(uc,sp));uc.reg_write(UC_X86_REG_ESP,sp+4)

  def access(uc,kind,address,width,value,operation):
   nonlocal pending_pool
   if operation=='read':
    if pending_pool:
     uc.mem_write(POOL,words(-1));pending_pool=False;trace.append(['external-pool-effect',0xffffffff])
    try:value=int.from_bytes(uc.mem_read(address,width),'little')
    except UcError:value=None
   else:
    value&=(1<<(width*8))-1
    if in_parser and width==4 and legitimate(value):
     normalized.append(address);value='preceding-allocation-return'
    if address==POOL and mode=='pool-refresh':pending_pool=True
   trace.append([operation,address,width,value])

  e.hook_add(UC_HOOK_CODE,service)
  for start,end in ((POOL,POOL+3),(STATE,STATE+95),(DATA,DATA+4095),(HEAP,HEAP+0x7fff)):
   e.hook_add(UC_HOOK_MEM_READ,access,'read',begin=start,end=end)
   e.hook_add(UC_HOOK_MEM_WRITE,access,'write',begin=start,end=end)
  faults=[]
  def invalid(uc,kind,address,width,value,unused):faults.append((kind,address,width));return False
  e.hook_add(UC_HOOK_MEM_INVALID,invalid)
  try:e.emu_start(LOAD if code is None else CANDIDATE,STOP,count=2000000)
  except UcError:
   if not faults:raise
  if not faults and not bounded:
   assert e.reg_read(UC_X86_REG_EIP)==STOP and e.reg_read(UC_X86_REG_ESP)==STACK+4
   assert bytes(e.mem_read(STACK,4*(len(args)+1)))==words(STOP,*args)
   assert tuple(e.reg_read(r) for r in PRESERVED)==VALUES
   assert not (e.reg_read(UC_X86_REG_EFLAGS)&0x400)
  if bounded:assert e.reg_read(UC_X86_REG_EIP) in HELPERS

  memory=bytearray(e.mem_read(HEAP,0x8000))
  for address in normalized:
   if HEAP<=address<HEAP+0x8000 and legitimate(read_word(e,address)):
    struct.pack_into('<I',memory,address-HEAP,0xa110ca7e)
  result=e.reg_read(UC_X86_REG_EAX) if not faults and not bounded else None
  final=dict(result=result,termination='bounded' if bounded else 'fault' if faults else 'return',faults=faults,allocations=requests,helpers=helper_calls,pool=read_word(e,POOL),
   model_state=digest(e.mem_read(STATE,96)),input=digest(e.mem_read(DATA,4096)),heap=digest(memory),
   normalized_presequence_fields=len(normalized))
  final['state_values']=list(struct.unpack('<24I',e.mem_read(STATE,96)))
  self.last_observation=dict(final=final,accesses=trace)
  if code is None:
   if mode=='bounded':assert bounded and len(helper_calls)==8 and not faults
   elif mode=='pool-fail':assert not faults and result==0xffffffff and not requests and not helper_calls
   elif mode in ('bad-root','bad-sprites','sprite-next-fault','bad-table'):assert len(faults)==1
   elif mode=='child-header-change':assert not faults and result==0xffffffff
   else:
    assert not faults
    if kind not in ('empty','model','sequence','leading','normal','li02','li03','mixed','unknown-after') or kind=='unknown-after':assert result==0xffffffff
    elif fail and (kind in ('empty','model','leading','normal') or (kind in ('li02','li03') and fail>=2)):assert result==0xffffffff
    else:assert result==dict(empty=0,model=1,sequence=0,leading=3,normal=2,li02=0,li03=0,mixed=3)[kind]
    if kind=='leading' and not fail:assert len(normalized)==2
    if mode=='alloc-refresh':assert requests==[[7,(a if a<0x80000000 else a-0x100000000)//4],[23,44],[23,18],[23,0]]
  return self.last_observation

 def cases(self):
  cases=[(kind,'normal',n,24,16,0,align) for kind in ('empty','model','sequence','leading','normal','li02','li03','mixed','unknown-after','0','ffffffff','3130696d') for n in (0,1,15,16,17) for align in (0,1)]
  cases += [('empty','normal',0,a&0xffffffff,b&0xffffffff,0,0) for a in (-2147483648,-5,-1,0,1,3,4,5,2147483647) for b in (-2147483648,-1,0,1,2147483647)]
  cases += [(kind,'normal',2,24,16,fail,0) for kind in ('empty','model','leading','normal','li02','li03') for fail in (1,2,3,4)]
  cases += [('empty',mode,0,24,16,0,0) for mode in ('pool-fail','bad-root','bad-sprites','sprite-next-fault','overlap-forward','overlap-backward','pool-refresh','alloc-refresh')]
  cases += [('model','bad-table',0,24,16,0,0),('li02','child-header-change',2,24,16,0,0),('li03','child-header-change',16,24,16,0,0)]
  cases += [('model','backward',0,24,16,0,0),('loop-a','bounded',0,24,16,0,0),('loop-b','bounded',0,24,16,0,0)]
  return cases

 def compare(self,variants):
  rows=[]
  for case in self.cases():
   original=self.observe(None,case);repeat=self.observe(None,case);assert original==repeat
   rows.append(row('-'.join(map(str,case)),original,{n:self.observe(code,case) for n,code in variants.items()}))
  return rows

CALLS={'_Mem_CreatePool':CREATE,'_Mem_Alloc':ALLOC,'_Menu_ParseModelChunks':PARSE,
 '_Menu_UpdateModelBufferSizeA':0x4101f0,'_Menu_UpdateModelBufferSizeB':0x410210,
 '_Menu_ParseModelChunkSingleTable':0x410230,'_Menu_ParseModelChunkDualTable':0x410330}
LITERAL='??_C@_0O@EBMD@Script?5Player?$AA@'
PUBLIC={LITERAL:NAME,'_g_menuMemoryPool':POOL,'_g_menuModelSprites':SPRITES,
 '_g_menuModelBufferSizeA':STATE+0x58,'_g_menuModelBufferSizeB':STATE+4,
 '_g_menuModelBufferPrimary':STATE+12,'_g_menuModelBufferAuxiliary':STATE+0x5c,
 '_g_menuModelBufferSecondary':STATE+16,'_g_menuModelChunkTable':STATE}
def linked_body(raw):
 from matching_core import Coff
 from port_leaf_contract import bind_body
 return bind_body(Coff(raw).function('_Menu_LoadModelChunks'),CANDIDATE,CALLS,PUBLIC)
