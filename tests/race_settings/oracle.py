"""Settings-persistence model with real normalized RNG/FTOL and explicit CRT/file boundaries."""
import struct
from itertools import product
import pefile
from unicorn import Uc,UcError,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE,UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE,UC_HOOK_MEM_INVALID,UC_PROT_ALL,UC_PROT_READ
from unicorn.x86_const import *
from matching_core import Coff
from memory_digest import memory_digest
from port_oracle_vm import CachedOracleVM
from table_init.contract import BASE,STACK,STOP,CANDIDATE,PRESERVED,VALUES,digest,words
from font_scan.contract import locked_conversion
from windows_tracking import load_target
from race_elimination.oracle import locked_crt_rng
RVA,SIZE,SHA=0x225d0,172,'57f9eaa98e4c07ff02ef184a61fa53f70cf65ac8b4e54461dfa05f27c5e1e2ff'
RAM,END,SEED=0x770000,0x7c0000,0x7b0000
MODE,COUNT,NETWORK=0x527f6c,0x6192f0,0x552f10
SETTINGS,ORDER,SCREEN,RESOLUTION,FILENAME=0x6393a0,0x6394d3,0x563c6c,0x552fc0,0x47e940
RAND=0x4694e0
CALLS={'_Random_GetUnitFloat':0x446180,'__ftol':0x46950c,'_File_Write':0x457590}
PUBLIC={'_g_gameMode527F6C':MODE,'_g_NumRacers':COUNT,'_g_raceNetworkState':NETWORK,'_g_gameSavedSettings':SETTINGS,'_g_raceScreenSizeShadow563C6C':SCREEN,'_g_gameResolutionMode':RESOLUTION,'_g_menuSettingsText':FILENAME}
class Oracle:
 def __init__(self,root):
  self.root=root;self.target,raw=load_target(root);assert digest(raw)==self.target['sha256'].lower()=='7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782'
  pe=pefile.PE(data=raw);self.image=pe.get_memory_mapped_image();self.size=pe.OPTIONAL_HEADER.SizeOfImage
  assert digest(pe.get_data(RVA,SIZE))==SHA
  assert digest(pe.get_data(0x222b0,796))=='ac498414479ce9260a8cec5efcabf0687039f53cdac83b50606f405d31029963'
  assert digest(pe.get_data(0x46180,76))=='c9d0177e83f8ba3b70155b6074d61227eb8417834e0bebc57e3c415a2c86c7cd'
  assert pe.get_data(FILENAME-BASE,12)==b'ign_win.btz\0'
  assert pe.get_data(0x7ad50,12)==struct.pack('<df',1./16384.,0.)
  self.runtime=locked_conversion(root,self.image);self.rng_provider=locked_crt_rng(root,self.image)
  self._vms={}
  ram_buf=bytearray(b'\xa5'*(END-RAM))
  struct.pack_into('<I',ram_buf,SEED-RAM,1)
  self._ram_init=bytes(ram_buf)
  img_buf=bytearray(self.image)
  img_buf[SETTINGS-BASE:SETTINGS-BASE+0x597]=bytes((i*37+11)&255 for i in range(0x597))
  for i in range(11):struct.pack_into('<I',img_buf,ORDER+i*4-BASE,0x13570000+i)
  for a,v in [(MODE,3),(COUNT,3),(NETWORK,2),(SCREEN,0x12345678),(RESOLUTION,0x23456789)]:
   struct.pack_into('<I',img_buf,a-BASE,v&0xffffffff)
  self._img_init=bytes(img_buf)
 def _get_vm(self,body):
  vm=self._vms.get(body)
  if vm is None:
   regions=[(BASE,self._img_init,UC_PROT_ALL),(RAM,self._ram_init,UC_PROT_ALL),(STACK&~4095,b'\x5a'*4096,UC_PROT_ALL)]
   if body is not None:regions.append((CANDIDATE,body.ljust(4096,b'\x00'),UC_PROT_ALL))
   vm=CachedOracleVM(regions,
                     read_hook_ranges=((BASE,BASE+self.size-1),(RAM,END-1)),
                     code_hook_addrs=(*CALLS.values(),RAND),
                     digest_filter=lambda low,_:BASE<=low<BASE+self.size or RAM<=low<END)
   if len(self._vms)<4:self._vms[body]=vm
  return vm
 def linked_body(self,raw):
  code,refs=Coff(raw).function('_Race_SaveSettings');bound=bytearray(code)
  assert {(n,k) for _,n,k in refs}=={(n,20) for n in CALLS}|{(n,6) for n in PUBLIC}
  for off,n,k in refs:
   addend,=struct.unpack_from('<i',code,off)
   if k==20:assert off>0 and code[off-1]==0xe8;value=CALLS[n]-(CANDIDATE+off+4)+addend
   else:value=PUBLIC[n]+addend
   struct.pack_into('<I',bound,off,value&0xffffffff)
  return bytes(bound)
 def fp(self,e,c):return [e.reg_read(UC_X86_REG_FPCW),e.reg_read(UC_X86_REG_FPSW)&0x383f,e.reg_read(UC_X86_REG_FPTAG),[e.reg_read(UC_X86_REG_FP7-i) for i in range(c.get('depth',0))]]
 def capture(self,body,c):
  if 'mode' in c:return self._capture_fresh(body,c)
  vm=self._get_vm(body);vm.reset();e=vm.uc
  vm.write(STACK,words(STOP));e.reg_write(UC_X86_REG_ESP,STACK);e.reg_write(UC_X86_REG_EFLAGS,0x202)
  for r,v in zip(PRESERVED,VALUES):e.reg_write(r,v)
  depth=c.get('depth',0);e.reg_write(UC_X86_REG_FPCW,c.get('cw',0x37f))
  for i in range(depth):e.reg_write(UC_X86_REG_FP7-i,(0xc000000000000000,0x3fff+i))
  e.reg_write(UC_X86_REG_FPTAG,0xffff>>(2*depth));e.reg_write(UC_X86_REG_FPSW,((8-depth)%8)<<11|c.get('sticky',0));before=self.fp(e,c)
  for a,k in [(MODE,'game_mode'),(COUNT,'count'),(NETWORK,'network'),(SCREEN,'screen'),(RESOLUTION,'resolution')]:
   if k in c:vm.write(a,words(c[k]))
  if 'seed' in c:vm.write(SEED,words(c['seed']))
  trace=[];faults=[];files=[];unit_calls=0;random_calls=0;conversions=0
  def access(uc,kind,a,size,value,op):
   if not (BASE<=a<BASE+self.size or RAM<=a<END):return
   if op=='r':
    try:value=int.from_bytes(uc.mem_read(a,size),'little')
    except UcError:return
   trace.append((op,a,size,value&((1<<(8*size))-1)))
  def ret(uc,value):
   sp=uc.reg_read(UC_X86_REG_ESP);uc.reg_write(UC_X86_REG_EAX,value&0xffffffff);uc.reg_write(UC_X86_REG_ECX,0xdead1234);uc.reg_write(UC_X86_REG_EDX,0xbeef5678);uc.reg_write(UC_X86_REG_EFLAGS,0xad7)
   uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,int.from_bytes(uc.mem_read(sp,4),'little'))
  def code(uc,a,size,user):
   nonlocal unit_calls,random_calls,conversions
   if a==CALLS['_Random_GetUnitFloat']:
    unit_calls+=1;trace.append(('unit',unit_calls,uc.reg_read(UC_X86_REG_FPCW),uc.reg_read(UC_X86_REG_FPSW)&0x3f));return
   if a==RAND:
    old=int.from_bytes(uc.mem_read(SEED,4),'little');new=(214013*old+2531011)&0xffffffff;vm.write(SEED,words(new));value=(new>>16)&0x7fff
    values=c.get('rng',[])
    if random_calls<len(values):value=values[random_calls]
    random_calls+=1;trace.append(('crt-random',random_calls,old,new,value&0xffffffff));ret(uc,value);return
   if a==CALLS['__ftol']:
    conversions+=1;top=(uc.reg_read(UC_X86_REG_FPSW)>>11)&7;trace.append(('convert',conversions,uc.reg_read(UC_X86_REG_FP0+top),uc.reg_read(UC_X86_REG_FPCW),uc.reg_read(UC_X86_REG_FPSW)&0x3f));return
   if a!=CALLS['_File_Write']:return
   sp=uc.reg_read(UC_X86_REG_ESP);args=struct.unpack('<3I',uc.mem_read(sp+4,12));filename=bytes(uc.mem_read(args[0],12));payload=bytes(uc.mem_read(args[1],args[2]));files.append((args,filename.hex(),payload.hex()))
   trace.append(('file',args,filename.hex(),payload.hex(),uc.reg_read(UC_X86_REG_FPCW),uc.reg_read(UC_X86_REG_FPSW)&0x3f))
   ret(uc,c.get('file_result',1))
  def invalid(uc,kind,a,size,value,user):faults.append((kind,a,size));return False
  vm.on_mem=access;vm.on_code=code;vm.on_invalid=invalid
  try:
   try:e.emu_start(BASE+RVA if body is None else CANDIDATE,STOP,count=100000)
   except UcError:
    if not faults:raise
  finally:
   vm.on_mem=vm.on_code=vm.on_invalid=None
  returned=not faults and e.reg_read(UC_X86_REG_EIP)==STOP;assert returned or faults
  fp=self.fp(e,c)
  if returned:
   assert e.reg_read(UC_X86_REG_ESP)==STACK+4 and e.mem_read(STACK,36)==words(STOP)+b'\x5a'*32
   assert tuple(e.reg_read(r) for r in PRESERVED)==VALUES and not e.reg_read(UC_X86_REG_EFLAGS)&0x400
   assert fp[0]==before[0] and not((fp[1]^before[1])&0x3800) and fp[2:]==before[2:]
  else:fp=[fp[0],fp[1]&0x3f]
  return dict(final=dict(outcome='returned' if returned else 'fault',faults=faults,memory=vm.memory_tuples(),fp=fp,files=files,random_calls=random_calls,unit_calls=unit_calls,conversions=conversions),accesses=trace)
 def _capture_fresh(self,body,c):
  e=Uc(UC_ARCH_X86,UC_MODE_32);e.mem_map(BASE,self.size);e.mem_write(BASE,self.image);e.mem_map(RAM,END-RAM);e.mem_write(RAM,b'\xa5'*(END-RAM))
  e.mem_map(STACK&~4095,4096);e.mem_write(STACK&~4095,b'\x5a'*4096);e.mem_write(STACK,words(STOP));e.reg_write(UC_X86_REG_ESP,STACK);e.reg_write(UC_X86_REG_EFLAGS,0x202)
  for r,v in zip(PRESERVED,VALUES):e.reg_write(r,v)
  depth=c.get('depth',0);e.reg_write(UC_X86_REG_FPCW,c.get('cw',0x37f))
  for i in range(depth):e.reg_write(UC_X86_REG_FP7-i,(0xc000000000000000,0x3fff+i))
  e.reg_write(UC_X86_REG_FPTAG,0xffff>>(2*depth));e.reg_write(UC_X86_REG_FPSW,((8-depth)%8)<<11|c.get('sticky',0));before=self.fp(e,c)
  if body is not None:e.mem_map(CANDIDATE,4096);e.mem_write(CANDIDATE,body)
  initial=bytes((i*37+11)&255 for i in range(0x597));e.mem_write(SETTINGS,initial)
  for i in range(11):e.mem_write(ORDER+i*4,words(0x13570000+i))
  e.mem_write(MODE,words(c.get('game_mode',3)));e.mem_write(COUNT,words(c.get('count',3)));e.mem_write(NETWORK,words(c.get('network',2)))
  e.mem_write(SCREEN,words(c.get('screen',0x12345678)));e.mem_write(RESOLUTION,words(c.get('resolution',0x23456789)));e.mem_write(SEED,words(c.get('seed',1)))
  mode=c.get('mode','')
  if mode=='readonly-settings':e.mem_protect(SETTINGS&~4095,4096,UC_PROT_READ)
  trace=[];faults=[];pending=[];fired=set();files=[];unit_calls=0;random_calls=0;conversions=0;swaps=0
  def inject(name,a,data):
   if name not in fired:fired.add(name);pending.append((name,a,data))
  def access(uc,kind,a,size,value,op):
   nonlocal swaps
   if not (BASE<=a<BASE+self.size or RAM<=a<END):return
   if op=='r':
    try:value=int.from_bytes(uc.mem_read(a,size),'little')
    except UcError:return
   trace.append((op,a,size,value&((1<<(8*size))-1)))
   if op=='w' and ORDER<=a<ORDER+44:
    swaps+=1
    if swaps==1 and mode=='count-between-swap-stores':inject(mode,COUNT,words(1))
   if op=='r' and a==SCREEN and mode=='resolution-after-screen-read':inject(mode,RESOLUTION,words(0xfedcba98))
   if op=='w' and a==SETTINGS+0x107 and mode=='resolution-after-screen-store':inject(mode,RESOLUTION,words(0xfedcba98))
  def ret(uc,value):
   sp=uc.reg_read(UC_X86_REG_ESP);uc.reg_write(UC_X86_REG_EAX,value&0xffffffff);uc.reg_write(UC_X86_REG_ECX,0xdead1234);uc.reg_write(UC_X86_REG_EDX,0xbeef5678);uc.reg_write(UC_X86_REG_EFLAGS,0xad7)
   uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,int.from_bytes(uc.mem_read(sp,4),'little'))
  def code(uc,a,size,user):
   nonlocal unit_calls,random_calls,conversions
   while pending:
    name,address,data=pending.pop(0);uc.mem_write(address,data);trace.append(('inject',name,address,data.hex()))
   if a==CALLS['_Random_GetUnitFloat']:
    unit_calls+=1;trace.append(('unit',unit_calls,uc.reg_read(UC_X86_REG_FPCW),uc.reg_read(UC_X86_REG_FPSW)&0x3f))
    if unit_calls==1 and mode=='count-at-first-random':inject(mode,COUNT,words(2))
    if unit_calls==2 and mode=='count-at-second-random':inject(mode,COUNT,words(1))
    if unit_calls==2 and mode=='negative-count-at-second-random':inject(mode,COUNT,words(-3))
    return
   if a==RAND:
    old=int.from_bytes(uc.mem_read(SEED,4),'little');new=(214013*old+2531011)&0xffffffff;uc.mem_write(SEED,words(new));value=(new>>16)&0x7fff
    values=c.get('rng',[])
    if random_calls<len(values):value=values[random_calls]
    random_calls+=1;trace.append(('crt-random',random_calls,old,new,value&0xffffffff));ret(uc,value);return
   if a==CALLS['__ftol']:
    conversions+=1;top=(uc.reg_read(UC_X86_REG_FPSW)>>11)&7;trace.append(('convert',conversions,uc.reg_read(UC_X86_REG_FP0+top),uc.reg_read(UC_X86_REG_FPCW),uc.reg_read(UC_X86_REG_FPSW)&0x3f));return
   if a!=CALLS['_File_Write']:return
   sp=uc.reg_read(UC_X86_REG_ESP);args=struct.unpack('<3I',uc.mem_read(sp+4,12));filename=bytes(uc.mem_read(args[0],12));payload=bytes(uc.mem_read(args[1],args[2]));files.append((args,filename.hex(),payload.hex()))
   trace.append(('file',args,filename.hex(),payload.hex(),uc.reg_read(UC_X86_REG_FPCW),uc.reg_read(UC_X86_REG_FPSW)&0x3f))
   if mode=='settings-at-file':uc.mem_write(SETTINGS+0x107,words(0x55667788));trace.append(('child-write','settings',0x55667788))
   ret(uc,c.get('file_result',1))
  def invalid(uc,kind,a,size,value,user):faults.append((kind,a,size));return False
  e.hook_add(UC_HOOK_MEM_READ,access,'r');e.hook_add(UC_HOOK_MEM_WRITE,access,'w');e.hook_add(UC_HOOK_CODE,code);e.hook_add(UC_HOOK_MEM_INVALID,invalid)
  try:e.emu_start(BASE+RVA if body is None else CANDIDATE,STOP,count=100000)
  except UcError:
   if not faults:raise
  returned=not faults and e.reg_read(UC_X86_REG_EIP)==STOP;assert returned or faults
  fp=self.fp(e,c)
  if returned:
   assert e.reg_read(UC_X86_REG_ESP)==STACK+4 and e.mem_read(STACK,36)==words(STOP)+b'\x5a'*32
   assert tuple(e.reg_read(r) for r in PRESERVED)==VALUES and not e.reg_read(UC_X86_REG_EFLAGS)&0x400
   assert fp[0]==before[0] and not((fp[1]^before[1])&0x3800) and fp[2:]==before[2:]
  else:fp=[fp[0],fp[1]&0x3f]
  memory=[]
  for low,high,perms in e.mem_regions():
   if BASE<=low<BASE+self.size or RAM<=low<END:memory.append((low,high,perms,memory_digest(e, low, high-low+1)))
  return dict(final=dict(outcome='returned' if returned else 'fault',faults=faults,memory=memory,fp=fp,files=files,random_calls=random_calls,unit_calls=unit_calls,conversions=conversions),accesses=trace)
 def scenarios(self):
  out=[dict(game_mode=m,count=n,network=s) for m,n,s in product([0,1,2,3,-1],[-1,0,1,2,3,6,11],[0,1,2,3])]
  out += [dict(seed=s) for s in [0,2,17,25,47,12345,0x7fffffff,0x80000000,0xffffffff]]
  out += [dict(rng=[v]*22) for v in [-0x80000000,-1,0,1,8191,8192,16383,16384,32767,0x7fffffff]]
  out += [{field:v} for field,v in product(['screen','resolution'],[-0x80000000,-1,0,1,0x7fffffff])]
  out += [dict(file_result=v) for v in [-0x80000000,-1,0,1,2000,2020,0x7fffffff]]
  out += [dict(mode=m) for m in ['count-at-first-random','count-at-second-random','negative-count-at-second-random','count-between-swap-stores','resolution-after-screen-read','resolution-after-screen-store','settings-at-file','readonly-settings']]
  out += [dict(mode='negative-count-at-second-random',rng=[0,16383]),dict(mode='count-at-first-random',rng=[16383]*4)]
  out += [dict(count=n,rng=[16383]*2) for n in [0x10000000,0x40000000,0x7fffffff]]
  return out
 def cases(self):
  controls=[0x7f|p|(r<<10) for p,r in product([0,0x200,0x300],range(4))]
  return [dict(c,cw=cw,depth=d) for c,cw,d in product(self.scenarios(),controls,[0,2])]+[dict(cw=cw,depth=d,sticky=0x21) for cw,d in product(controls,[0,2])]
