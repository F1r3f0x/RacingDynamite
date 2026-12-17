"""Private complete spatial-sound oracle; actual locked FTOL, controlled audio."""
import json,math,struct
from itertools import product
from unicorn import Uc,UcError,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE,UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE,UC_HOOK_MEM_INVALID,UC_PROT_ALL,UC_PROT_READ
from unicorn.x86_const import *
from matching_core import Coff
from port_leaf_contract import bind_body
from port_oracle_vm import CachedOracleVM
from memory_digest import memory_digest
from table_init.contract import BASE,STACK,STOP,CANDIDATE,PRESERVED,VALUES,digest,words
from font_scan.contract import locked_conversion
from windows_tracking import load_target
import spatial_sound_storage as storage
RVA,SIZE,SHA=storage.RVA,storage.SIZE,storage.BODY_HASH
RAM,END,RACERS,ALTERNATE=0x770000,0x7b0000,0x772000,0x782000
TIMER,SPLIT,ROOT,TRACK,CAMERA,LEADER,MODE,TABLE,REQUEST=0x54f980,0x55306c,0x5daffc,0x552fc4,0x563d20,0x4949a4,0x552f58,0x498538,0x5532d0
CALLS={'__ftol':0x46950c,'_Audio_PlaySoundRequest':0x4579b0}
PUBLIC={'_g_RaceTimer':TIMER,'_g_IsSplitScreen':SPLIT,'_g_pGameRacerStates':ROOT,'_g_CurrentTrackIndex':TRACK,'_g_CinematicCameraAngleState':CAMERA,'_g_leaderVehicle4949A4':LEADER,'_g_SplitScreenMode':MODE,'_g_TrackFlybyCameras':TABLE,'_g_raceSpatialSoundRequest':REQUEST}
def db(v):return struct.unpack('<Q',struct.pack('<d',v))[0]
def fb(v):return struct.unpack('<I',struct.pack('<f',v))[0]
def fvalue(v):return struct.unpack('<f',struct.pack('<I',v))[0]
class Oracle:
 def __init__(self,root):
  self.root=root;self.target,raw=load_target(root);assert digest(raw)==self.target['sha256'].lower()=='7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782'
  pe=storage.authenticate(raw);assert pe.OPTIONAL_HEADER.ImageBase==BASE
  self.image,self.size=pe.get_memory_mapped_image(),pe.OPTIONAL_HEADER.SizeOfImage
  assert digest(pe.get_data(RVA,SIZE))==SHA and pe.get_data(0x7a860,40)==struct.pack('<5d',120.,0.,.8,1500.,1./1500.)
  self.camera_bytes=pe.get_data(TABLE-BASE,420);assert len(self.camera_bytes)==420
  self.runtime=locked_conversion(root,self.image)
  self._vms={}
  ram_buf=bytearray(b'\xa5'*(END-RAM))
  for r in (RACERS,ALTERNATE):
   for i in range(3):
    struct.pack_into('<Q',ram_buf,r+i*18508-RAM,db(0.))
    struct.pack_into('<Q',ram_buf,r+i*18508+16-RAM,db(0.))
    struct.pack_into('<I',ram_buf,r+i*18508+0x528-RAM,0)
  self._ram_init=bytes(ram_buf)
  img_buf=bytearray(self.image)
  for a,v in [(SPLIT,0),(ROOT,RACERS),(TRACK,0),(CAMERA,0),(LEADER,0),(MODE,0)]:
   struct.pack_into('<I',img_buf,a-BASE,v&0xffffffff)
  struct.pack_into('<Q',img_buf,TIMER-BASE,db(0.))
  img_buf[REQUEST-BASE:REQUEST-BASE+32]=bytes(range(0x70,0x90))
  self._img_init=bytes(img_buf)
 def _get_vm(self,body):
  vm=self._vms.get(body)
  if vm is None:
   regions=[(BASE,self._img_init,UC_PROT_ALL),(RAM,self._ram_init,UC_PROT_ALL),(STACK&~4095,b'\x5a'*4096,UC_PROT_ALL)]
   if body is not None:regions.append((CANDIDATE,body.ljust(4096,b'\x00'),UC_PROT_ALL))
   vm=CachedOracleVM(regions,readonly_pages=(0x47a000,),
                     read_hook_ranges=((BASE,BASE+self.size-1),(RAM,END-1)),
                     code_hook_addrs=tuple(CALLS.values()),
                     digest_filter=lambda low,_:BASE<=low<BASE+self.size or RAM<=low<END)
   if len(self._vms)<4:self._vms[body]=vm
  return vm
 def bindings(self,raw):
  coff=Coff(raw);code,refs=coff.function('_Race_PlaySpatialSound');data=dict(PUBLIC);private=dict(storage.FIELDS);timer=[]
  first=storage.definition(coff,storage.FIELDS[0][0]);sec=coff.sections[first['section']-1]
  assert sec['flags']&0xe00000e0==0x40000040 and not sec['relocations']
  assert sec['data'][first['value']:first['value']+32]==storage.render()
  for name,offset in storage.FIELDS:
   d=storage.definition(coff,name);assert d['storage']==3 and d['section']==first['section'] and d['value']==first['value']+offset
  for _,name,kind in refs:
   if kind!=6 or name in PUBLIC:continue
   s,=[s for s in coff.symbols.values() if s['name']==name and s['section']>0]
   assert s['storage']==3 and s['section']==first['section']
   if name in private:data[name]=storage.BASE+private[name]
   else:
    assert name.startswith('$') and sec['data'][s['value']:s['value']+8]==struct.pack('<d',120.)
    data[name]=0x47a860;timer.append(name)
  assert set(data)-set(PUBLIC)==set(private)|set(timer) and len(set(timer))==1
  return {n:data[n] for _,n,k in refs if k==6}
 def linked_body(self,raw):
  code,refs=Coff(raw).function('_Race_PlaySpatialSound');data=self.bindings(raw);bound=bytearray(code)
  assert {(n,k) for _,n,k in refs}=={(n,20) for n in CALLS}|{(n,6) for n in data}
  for off,name,kind in refs:
   addend,=struct.unpack_from('<i',code,off)
   if kind==20:
    assert off>0 and (code[off-1]==0xe8 or (name=='_Audio_PlaySoundRequest' and code[off-1]==0xe9))
    value=CALLS[name]-(CANDIDATE+off+4)+addend
   else:value=data[name]+addend
   struct.pack_into('<I',bound,off,value&0xffffffff)
  return bytes(bound)
 def fp(self,e,c):return [e.reg_read(UC_X86_REG_FPCW),e.reg_read(UC_X86_REG_FPSW)&0x383f,e.reg_read(UC_X86_REG_FPTAG),[e.reg_read(UC_X86_REG_FP7-i) for i in range(c.get('depth',0))]]
 def capture(self,body,c):
  if 'mode' in c:return self._capture_fresh(body,c)
  vm=self._get_vm(body);vm.reset();e=vm.uc
  args=[c.get(n,v) for n,v in zip(('bank','group','sample','loops','volume','frequency','priority','x','z'),(0,4,2,0,0xd000,22000,0,fb(10.75),fb(-20.25)))]
  vm.write(STACK,words(STOP,*args));e.reg_write(UC_X86_REG_ESP,STACK);e.reg_write(UC_X86_REG_EFLAGS,0x202)
  for r,v in zip(PRESERVED,VALUES):e.reg_write(r,v)
  depth=c.get('depth',0);e.reg_write(UC_X86_REG_FPCW,c.get('cw',0x37f))
  for i in range(depth):e.reg_write(UC_X86_REG_FP7-i,(0xc000000000000000,0x3fff+i))
  e.reg_write(UC_X86_REG_FPTAG,0xffff>>(2*depth));e.reg_write(UC_X86_REG_FPSW,((8-depth)%8)<<11|c.get('sticky',0))
  for i in range(3):
   si=str(i)
   if 'world_x'+si in c:
    d=struct.pack('<Q',c['world_x'+si]);vm.write(RACERS+i*18508,d);vm.write(ALTERNATE+i*18508,d)
   if 'world_z'+si in c:
    d=struct.pack('<Q',c['world_z'+si]);vm.write(RACERS+i*18508+16,d);vm.write(ALTERNATE+i*18508+16,d)
   if 'finish'+si in c:
    d=words(c['finish'+si]);vm.write(RACERS+i*18508+0x528,d);vm.write(ALTERNATE+i*18508+0x528,d)
  for a,k in [(SPLIT,'split'),(ROOT,'root'),(TRACK,'track'),(CAMERA,'camera'),(LEADER,'leader'),(MODE,'split_mode')]:
   if k in c:vm.write(a,words(c[k]))
  if 'timer' in c:vm.write(TIMER,struct.pack('<Q',c['timer']))
  if 'retention' in c:vm.write(REQUEST+28,words(c['retention']))
  trace=[];faults=[];conversions=[];before=self.fp(e,c)
  def access(uc,kind,a,size,value,op):
   if not (BASE<=a<BASE+self.size or RAM<=a<END):return
   if op=='r':value=int.from_bytes(uc.mem_read(a,size),'little')
   trace.append((op,a,size,value&((1<<(8*size))-1)))
  def helper(uc,a,size,user):
   if a==CALLS['__ftol']:
    top=(uc.reg_read(UC_X86_REG_FPSW)>>11)&7;v=dict(value=uc.reg_read(UC_X86_REG_FP0+top),cw=uc.reg_read(UC_X86_REG_FPCW),flags=uc.reg_read(UC_X86_REG_FPSW)&0x3f)
    conversions.append(v);trace.append(('convert',v['value'],v['cw'],v['flags']));return
   if a!=CALLS['_Audio_PlaySoundRequest']:return
   sp=uc.reg_read(UC_X86_REG_ESP);ret,pointer=struct.unpack('<2I',uc.mem_read(sp,8));assert pointer==REQUEST
   trace.append(('audio',pointer,bytes(uc.mem_read(pointer,32)).hex(),self.fp(uc,c)))
   uc.reg_write(UC_X86_REG_EAX,c.get('result',0x81234567)&0xffffffff);uc.reg_write(UC_X86_REG_ECX,0x12345678);uc.reg_write(UC_X86_REG_EDX,0x89abcdef)
   uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,ret)
  def fault(uc,kind,a,size,value,user):faults.append((kind,a,size));return False
  vm.on_mem=access;vm.on_code=helper;vm.on_invalid=fault
  try:
   try:e.emu_start(BASE+RVA if body is None else CANDIDATE,STOP,count=100000)
   except UcError:
    if not faults:raise
  finally:
   vm.on_mem=vm.on_code=vm.on_invalid=None
  returned=not faults and e.reg_read(UC_X86_REG_EIP)==STOP;assert returned or faults,('unexplained instruction cap',c)
  if returned:
   assert e.reg_read(UC_X86_REG_ESP)==STACK+4 and e.mem_read(STACK,4)==words(STOP) and e.mem_read(STACK+40,32)==b'\x5a'*32
   assert tuple(e.reg_read(r) for r in PRESERVED)==VALUES and not e.reg_read(UC_X86_REG_EFLAGS)&0x400
   fp=self.fp(e,c);assert fp[0]==before[0] and not ((fp[1]^before[1])&0x3800) and fp[2:]==before[2:]
  else:fp=[e.reg_read(UC_X86_REG_FPCW),e.reg_read(UC_X86_REG_FPSW)&0x3f]
  return dict(final=dict(outcome='returned' if returned else 'fault',faults=faults,memory=vm.memory_tuples(),fp=fp,**({'result':e.reg_read(UC_X86_REG_EAX)} if returned else {})),accesses=trace,conversions=conversions)
 def _capture_fresh(self,body,c):
  e=Uc(UC_ARCH_X86,UC_MODE_32);e.mem_map(BASE,self.size);e.mem_write(BASE,self.image)
  e.mem_map(RAM,END-RAM);e.mem_write(RAM,b'\xa5'*(END-RAM));e.mem_map(STACK&~4095,4096);e.mem_write(STACK&~4095,b'\x5a'*4096)
  args=[c.get(n,v) for n,v in zip(('bank','group','sample','loops','volume','frequency','priority','x','z'),(0,4,2,0,0xd000,22000,0,fb(10.75),fb(-20.25)))]
  e.mem_write(STACK,words(STOP,*args));e.reg_write(UC_X86_REG_ESP,STACK);e.reg_write(UC_X86_REG_EFLAGS,0x202)
  for r,v in zip(PRESERVED,VALUES):e.reg_write(r,v)
  depth=c.get('depth',0);e.reg_write(UC_X86_REG_FPCW,c.get('cw',0x37f))
  for i in range(depth):e.reg_write(UC_X86_REG_FP7-i,(0xc000000000000000,0x3fff+i))
  e.reg_write(UC_X86_REG_FPTAG,0xffff>>(2*depth));e.reg_write(UC_X86_REG_FPSW,((8-depth)%8)<<11|c.get('sticky',0))
  if body is not None:e.mem_map(CANDIDATE,4096);e.mem_write(CANDIDATE,body)
  for root in (RACERS,ALTERNATE):
   for i in range(3):
    e.mem_write(root+i*18508,struct.pack('<Q',c.get('world_x'+str(i),db(0.))))
    e.mem_write(root+i*18508+16,struct.pack('<Q',c.get('world_z'+str(i),db(0.))))
    e.mem_write(root+i*18508+0x528,words(c.get('finish'+str(i),0)))
  for a,v in [(SPLIT,c.get('split',0)),(ROOT,c.get('root',RACERS)),(TRACK,c.get('track',0)),(CAMERA,c.get('camera',0)),(LEADER,c.get('leader',0)),(MODE,c.get('split_mode',0))]:e.mem_write(a,words(v))
  e.mem_write(TIMER,struct.pack('<Q',c.get('timer',db(0.))));e.mem_write(REQUEST,bytes(range(0x70,0x90)))
  if 'retention' in c:e.mem_write(REQUEST+28,words(c['retention']))
  mode=c.get('mode','')
  if mode=='first-x-fault':
   e.mem_write(ROOT,words(RAM-16));e.mem_write(RAM,struct.pack('<d',1.))
  if mode=='camera-x-fault':
   e.mem_write(0x49c000,struct.pack('<f',1.));e.mem_unmap(0x49b000,4096)
  e.mem_protect(0x47a000,4096,UC_PROT_READ)
  if mode=='readonly-request':e.mem_protect(REQUEST&~4095,4096,UC_PROT_READ)
  trace=[];faults=[];conversions=[];pending=[];fired=set();counts={};before=self.fp(e,c)
  def inject(name,a,data):
   if name in fired:return
   fired.add(name);pending.append((name,a,data))
  def access(uc,kind,a,size,value,op):
   if not (BASE<=a<BASE+self.size or RAM<=a<END):return
   if op=='r':value=int.from_bytes(uc.mem_read(a,size),'little')
   trace.append((op,a,size,value&((1<<(size*8))-1)))
   counts[a]=counts.get(a,0)+1
   if op=='r' and a==SPLIT and counts[a]==1:
    if mode=='split-after-read':inject(mode,SPLIT,words(1))
   if op=='r' and a==RACERS+16 and mode=='root-after-z':inject(mode,ROOT,words(ALTERNATE))
   if op=='r' and a==RACERS+0x528:
    if mode=='root-after-finish':inject(mode,ROOT,words(ALTERNATE))
    if mode=='split-after-finish':inject(mode,SPLIT,words(1))
   if op=='w' and a==REQUEST and mode=='retention-after-bank':inject(mode,REQUEST+28,words(0x12345678))
  def helper(uc,a,size,user):
   while pending:
    name,address,data=pending.pop(0);uc.mem_write(address,data);trace.append(('inject',name,address,data.hex()))
   if a==CALLS['__ftol']:
    top=(uc.reg_read(UC_X86_REG_FPSW)>>11)&7;v=dict(value=uc.reg_read(UC_X86_REG_FP0+top),cw=uc.reg_read(UC_X86_REG_FPCW),flags=uc.reg_read(UC_X86_REG_FPSW)&0x3f)
    conversions.append(v);trace.append(('convert',v['value'],v['cw'],v['flags']));return
   if a!=CALLS['_Audio_PlaySoundRequest']:return
   sp=uc.reg_read(UC_X86_REG_ESP);ret,pointer=struct.unpack('<2I',uc.mem_read(sp,8));assert pointer==REQUEST
   trace.append(('audio',pointer,bytes(uc.mem_read(pointer,32)).hex(),self.fp(uc,c)))
   if mode=='audio-mutates-request':uc.mem_write(REQUEST,words(0x12345678));trace.append(('audio-write',REQUEST,0x12345678))
   if mode=='audio-mutates-root':uc.mem_write(ROOT,words(ALTERNATE));trace.append(('audio-write',ROOT,ALTERNATE))
   uc.reg_write(UC_X86_REG_EAX,c.get('result',0x81234567)&0xffffffff);uc.reg_write(UC_X86_REG_ECX,0x12345678);uc.reg_write(UC_X86_REG_EDX,0x89abcdef)
   uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,ret)
  def fault(uc,kind,a,size,value,user):faults.append((kind,a,size));return False
  e.hook_add(UC_HOOK_MEM_READ,access,'r');e.hook_add(UC_HOOK_MEM_WRITE,access,'w');e.hook_add(UC_HOOK_CODE,helper);e.hook_add(UC_HOOK_MEM_INVALID,fault)
  try:e.emu_start(BASE+RVA if body is None else CANDIDATE,STOP,count=100000)
  except UcError:
   if not faults:raise
  returned=not faults and e.reg_read(UC_X86_REG_EIP)==STOP;assert returned or faults,('unexplained instruction cap',c)
  if returned:
   assert e.reg_read(UC_X86_REG_ESP)==STACK+4 and e.mem_read(STACK,4)==words(STOP) and e.mem_read(STACK+40,32)==b'\x5a'*32
   assert tuple(e.reg_read(r) for r in PRESERVED)==VALUES and not e.reg_read(UC_X86_REG_EFLAGS)&0x400
   fp=self.fp(e,c);assert fp[0]==before[0] and not ((fp[1]^before[1])&0x3800) and fp[2:]==before[2:]
  else:fp=[e.reg_read(UC_X86_REG_FPCW),e.reg_read(UC_X86_REG_FPSW)&0x3f]
  memory=[]
  for low,high,perms in e.mem_regions():
   if BASE<=low<BASE+self.size or RAM<=low<END:memory.append((low,high,perms,memory_digest(e, low, high-low+1)))
  return dict(final=dict(outcome='returned' if returned else 'fault',faults=faults,memory=memory,fp=fp,**({'result':e.reg_read(UC_X86_REG_EAX)} if returned else {})),accesses=trace,conversions=conversions)
 def scenarios(self):
  out=[{}]
  out += [dict(timer=t) for t in [db(v) for v in [0.,-0.,math.nextafter(120.,-math.inf),120.,math.nextafter(120.,math.inf),float('inf'),-float('inf')]]+[0x7ff8000000000042,0x7ff0000000000043]]
  out += [dict(timer=db(120.),split=s,split_mode=m,finish0=a,finish1=b) for s,m,a,b in product([-1,0,1,2],[-1,0,1],[0,1,2],[0,1])]
  out += [dict(timer=db(120.),finish0=1,track=t,camera=i) for t,i in [(0,0),(0,1),(0,2),(1,0),(6,2),(-1,0),(0,-1),(0x7fffffff,2),(0x80000000,0)]]
  out += [dict(leader=i) for i in [-1,1,2,0x7fffffff,0x80000000]]
  coords=[fb(v) for v in [0.,-0.,1.,-1.,1500.,1875.,-1875.,3000.,float('inf'),-float('inf')]]+[fb(1875.)-1,fb(1875.)+1,0x7fc00042,0x7f800043,1,0x80000001,0x7f7fffff]
  out += [{field:v} for field in ['x','z'] for v in coords]
  values=[db(v) for v in [0.,-0.,1.,-1.,1875.,3000.,2.**63,float('inf'),-float('inf')]]+[0x7ff8000000000042,0x7ff0000000000043,1,0x7fefffffffffffff]
  out += [{field:v} for field in ['world_x0','world_z0'] for v in values]
  out += [dict(split=1,world_x0=0x7ff8000000000042,world_x1=db(v),x=fb(0.),z=fb(0.)) for v in [0.,1875.,3000.]]
  out += [dict(split=1,world_x1=v) for v in values]
  out += [{field:v} for field in ['bank','group','sample','loops','volume','frequency','priority','retention','result'] for v in [-0x80000000,-1,0,1,0x7fffffff]]
  out += [dict(volume=v,x=fb(100.),z=fb(100.)) for v in [-0x80000000,0xd000,0x10000,0x7fffffff]]
  out += [dict(root=v) for v in [0,END,END-8,0x47a860,REQUEST]]
  out += [dict(mode=m,timer=db(120.),finish0=1) for m in ['split-after-read','root-after-finish','split-after-finish']]
  out += [dict(mode=m) for m in ['root-after-z','retention-after-bank','audio-mutates-request','audio-mutates-root','readonly-request']]
  out += [dict(mode='first-x-fault',source='extended Z before bad X',z=fb(2.**63),x=fb(0.))]
  out += [dict(mode='first-x-fault',z=fb(2.**63),x=0x7f800043)]
  out += [dict(mode='camera-x-fault',timer=db(120.),finish0=1,track=250,camera=2,z=fb(2.**63),x=fb(0.))]
  return out
 def cases(self):
  controls=[0x7f|p|(r<<10) for p,r in product([0,0x200,0x300],range(4))]
  return [dict(c,cw=cw,depth=d) for c,cw,d in product(self.scenarios(),controls,[0,2])]+[dict(cw=cw,depth=d,sticky=0x21) for cw,d in product(controls,[0,2])]
