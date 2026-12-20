"""Complete indexed gear-selector behavior oracle; original executes locked FTOL."""
import json,struct,math
from itertools import product
import pefile
from unicorn import Uc,UcError,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE,UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE,UC_HOOK_MEM_INVALID,UC_PROT_ALL,UC_PROT_READ
from unicorn.x86_const import *
from matching_core import Coff
from port_leaf_contract import bind_body
from port_oracle_vm import CachedOracleVM
from memory_digest import memory_digest
from table_init.contract import BASE,STACK,STOP,CANDIDATE,PRESERVED,VALUES,digest,words
from font_scan.contract import locked_conversion
from windows_tracking import load_target
RVA,SIZE,SHA=0x44e20,378,'2dee373a5a28032be942c56e496d14b09f5cd7ee5d4cf30b17f927fd665af414'
RAM,END=0x770000,0x7b0000
CAMERA,PLAYERS,RACERS,ALT_CAMERA,ALT_PLAYERS,ALT_RACERS=0x770800,0x771800,0x772000,0x790800,0x791800,0x782000
CAM_ROOT,PLAYER_ROOT,RACER_ROOT,TORQUE,COEFFICIENTS=0x563d54,0x552ffc,0x5daffc,0x54f9f0,0x47ac68
CALLS={'__ftol':0x46950c,'_Race_PlaySpatialSound':0x43e710}
def bits(x):return struct.unpack('<Q',struct.pack('<d',x))[0]
def at(p,i,stride):return (p+i*stride)&0xffffffff
class Oracle:
 def __init__(self,root):
  self.root=root;self.target,raw=load_target(root);assert digest(raw)==self.target['sha256'].lower()=='7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782'
  pe=pefile.PE(data=raw);assert pe.OPTIONAL_HEADER.ImageBase==BASE and digest(pe.get_data(RVA,SIZE))==SHA
  self.image,self.size=pe.get_memory_mapped_image(),pe.OPTIONAL_HEADER.SizeOfImage
  assert pe.get_data(COEFFICIENTS-BASE,32)==struct.pack('<4d',3.6,-1.5707963267949,1.5707963267949,4.7123889803847)
  assert self.image[TORQUE-BASE:TORQUE-BASE+13200]==bytes(13200)
  self.runtime=locked_conversion(root,self.image)
  self.bindings={'_g_pVehicleCameraStates':CAM_ROOT,'_g_raceGearSpeedScale':COEFFICIENTS,'_g_raceTorqueCurves':TORQUE,'_g_pGameRacerStates':RACER_ROOT,'_g_raceGearAngleLow':COEFFICIENTS+8,'_g_raceGearAngleMiddle':COEFFICIENTS+16,'_g_raceGearAngleHigh':COEFFICIENTS+24,'_g_pGamePlayers':PLAYER_ROOT}
  self._vms={}
  ram_buf=bytearray(b'\xa5'*(END-RAM))
  for cam,player,racer,alt in [(CAMERA,PLAYERS,RACERS,False),(ALT_CAMERA,ALT_PLAYERS,ALT_RACERS,True)]:
   for i in range(3):
    struct.pack_into('<Q',ram_buf,cam+i*464+0x98-RAM,bits(55.25))
    struct.pack_into('<I',ram_buf,player+i*76+4-RAM,0)
    struct.pack_into('<II',ram_buf,player+i*76+0x10-RAM,4,3)
    struct.pack_into('<3d',ram_buf,racer+i*18508-RAM,0.,0.,0.)
    struct.pack_into('<2Q',ram_buf,racer+i*18508+0x48-RAM,bits(10.75),bits(-20.25))
    struct.pack_into('<Q',ram_buf,racer+i*18508+0x90-RAM,bits(0.))
    struct.pack_into('<I',ram_buf,racer+i*18508+0x27c-RAM,7 if alt else 1)
  self._ram_init=bytes(ram_buf)
  img_buf=bytearray(self.image)
  struct.pack_into('<200h',img_buf,TORQUE+400-BASE,*([5]*200))
  struct.pack_into('<200h',img_buf,TORQUE+800-BASE,*([7]*200))
  for a,v in [(CAM_ROOT,CAMERA),(PLAYER_ROOT,PLAYERS),(RACER_ROOT,RACERS)]:
   struct.pack_into('<I',img_buf,a-BASE,v&0xffffffff)
  self._img_init=bytes(img_buf)
 def _get_vm(self,body):
  vm=self._vms.get(body)
  if vm is None:
   regions=[(BASE,self._img_init,UC_PROT_ALL),(RAM,self._ram_init,UC_PROT_ALL),(STACK&~4095,b'\x5a'*4096,UC_PROT_ALL)]
   if body is not None:regions.append((CANDIDATE,body.ljust(4096,b'\x00'),UC_PROT_ALL))
   vm=CachedOracleVM(regions,readonly_pages=(COEFFICIENTS&~4095,),
                     read_hook_ranges=((BASE,BASE+self.size-1),(RAM,END-1)),
                     code_hook_addrs=tuple(CALLS.values()))
   vm.add_hasher(RAM,self._ram_init);vm.add_hasher(BASE,self._img_init)
   if len(self._vms)<4:self._vms[body]=vm
  return vm
 def linked_body(self,raw):return bind_body(Coff(raw).function('_Race_SelectAutomaticGear'),CANDIDATE,CALLS,self.bindings)
 def fp(self,e,c):return [e.reg_read(UC_X86_REG_FPCW),e.reg_read(UC_X86_REG_FPSW)&0x383f,e.reg_read(UC_X86_REG_FPTAG),[e.reg_read(UC_X86_REG_FP7-i) for i in range(c.get('depth',0))]]
 def capture(self,body,c):
  if 'mode' in c:return self._capture_fresh(body,c)
  vm=self._get_vm(body);vm.reset();e=vm.uc
  index=c.get('index',0);vm.write(STACK,words(STOP,index));e.reg_write(UC_X86_REG_ESP,STACK);e.reg_write(UC_X86_REG_EFLAGS,0x202)
  for r,v in zip(PRESERVED,VALUES):e.reg_write(r,v)
  depth=c.get('depth',0);e.reg_write(UC_X86_REG_FPCW,c.get('cw',0x37f))
  for i in range(depth):e.reg_write(UC_X86_REG_FP7-i,(0xc000000000000000,0x3fff+i))
  e.reg_write(UC_X86_REG_FPTAG,0xffff>>(2*depth));e.reg_write(UC_X86_REG_FPSW,((8-depth)%8)<<11|c.get('sticky',0))
  has_cam='speed' in c
  has_pl=any(k in c for k in ('ai','counter','limit'))
  has_racer=any(k in c for k in ('x','z','angle','old','alt_gear'))
  if has_cam or has_pl or has_racer:
   for cam,player,racer,alt in [(CAMERA,PLAYERS,RACERS,False),(ALT_CAMERA,ALT_PLAYERS,ALT_RACERS,True)]:
    for i in range(3):
     if has_cam:vm.write(cam+i*464+0x98,struct.pack('<Q',c['speed']))
     if has_pl:
      if 'ai' in c:vm.write(player+i*76+4,words(c['ai']))
      if 'counter' in c or 'limit' in c:vm.write(player+i*76+0x10,words(c.get('counter',4),c.get('limit',3)))
     if has_racer:
      if 'x' in c or 'z' in c:vm.write(racer+i*18508+0x48,struct.pack('<2Q',c.get('x',bits(10.75)),c.get('z',bits(-20.25))))
      if 'angle' in c:vm.write(racer+i*18508+0x90,struct.pack('<Q',c['angle']))
      gkey='alt_gear' if alt else 'old'
      if gkey in c:vm.write(racer+i*18508+0x27c,words(c[gkey]))
  if 'curve_one' in c or 'first' in c:vm.write(TORQUE+400,struct.pack('<200h',*c.get('curve_one',[c.get('first',5)]*200)))
  if 'curve_two' in c or 'second' in c:vm.write(TORQUE+800,struct.pack('<200h',*c.get('curve_two',[c.get('second',7)]*200)))
  for a,k in [(CAM_ROOT,'camera'),(PLAYER_ROOT,'players'),(RACER_ROOT,'racers')]:
   if k in c:vm.write(a,words(c[k]))
  trace=[];faults=[];conversions=[];before=self.fp(e,c)
  def access(uc,kind,a,size,value,op):
   if not (BASE<=a<BASE+self.size or RAM<=a<END):return
   if op=='r':value=int.from_bytes(uc.mem_read(a,size),'little')
   trace.append((op,a,size,value&((1<<(8*size))-1)))
  def helper(uc,a,size,user):
   if a==CALLS['__ftol']:
    top=(uc.reg_read(UC_X86_REG_FPSW)>>11)&7
    obs=dict(value=uc.reg_read(UC_X86_REG_FP0+top),cw=uc.reg_read(UC_X86_REG_FPCW),flags=uc.reg_read(UC_X86_REG_FPSW)&0x3f)
    conversions.append(obs);trace.append(('convert',obs['value'],obs['cw'],obs['flags']));return
   if a!=CALLS['_Race_PlaySpatialSound']:return
   sp=uc.reg_read(UC_X86_REG_ESP);ret=int.from_bytes(uc.mem_read(sp,4),'little');args=struct.unpack('<9I',uc.mem_read(sp+4,36));trace.append(('sound',args,self.fp(uc,c)))
   uc.reg_write(UC_X86_REG_EAX,c.get('sound_result',0x8badf00d)&0xffffffff);uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,ret)
  def fault(uc,kind,a,size,value,user):faults.append((kind,a,size));return False
  vm.on_mem=access;vm.on_code=helper;vm.on_invalid=fault
  try:
   try:e.emu_start(BASE+RVA if body is None else CANDIDATE,STOP,count=100000)
   except UcError:
    if not faults:raise
  finally:
   vm.on_mem=vm.on_code=vm.on_invalid=None
  returned=not faults and e.reg_read(UC_X86_REG_EIP)==STOP;assert returned or faults,('unknown safety-cap exhaustion',c)
  if returned:
   assert e.reg_read(UC_X86_REG_ESP)==STACK+4 and e.mem_read(STACK,8)==words(STOP,index)
   assert tuple(e.reg_read(r) for r in PRESERVED)==VALUES and not e.reg_read(UC_X86_REG_EFLAGS)&0x400
   fp=self.fp(e,c);assert fp[0]==before[0] and not ((fp[1]^before[1])&0x3800) and fp[2:]==before[2:]
  else:fp=[e.reg_read(UC_X86_REG_FPCW),e.reg_read(UC_X86_REG_FPSW)&0x3f]
  return dict(final=dict(outcome='returned' if returned else 'fault',faults=faults,ram=vm.region_digest(RAM),image=vm.region_digest(BASE),fp=fp),accesses=trace,conversions=conversions)
 def _capture_fresh(self,body,c):
  e=Uc(UC_ARCH_X86,UC_MODE_32);e.mem_map(BASE,self.size);e.mem_write(BASE,self.image)
  e.mem_map(RAM,END-RAM);e.mem_write(RAM,b'\xa5'*(END-RAM))
  e.mem_map(STACK&~4095,4096);e.mem_write(STACK&~4095,b'\x5a'*4096)
  index=c.get('index',0);e.mem_write(STACK,words(STOP,index));e.reg_write(UC_X86_REG_ESP,STACK);e.reg_write(UC_X86_REG_EFLAGS,0x202)
  for r,v in zip(PRESERVED,VALUES):e.reg_write(r,v)
  depth=c.get('depth',0);e.reg_write(UC_X86_REG_FPCW,c.get('cw',0x37f))
  for i in range(depth):e.reg_write(UC_X86_REG_FP7-i,(0xc000000000000000,0x3fff+i))
  e.reg_write(UC_X86_REG_FPTAG,0xffff>>(2*depth));e.reg_write(UC_X86_REG_FPSW,((8-depth)%8)<<11|c.get('sticky',0))
  if body is not None:e.mem_map(CANDIDATE,4096);e.mem_write(CANDIDATE,body)
  for cam,player,racer,alt in [(CAMERA,PLAYERS,RACERS,False),(ALT_CAMERA,ALT_PLAYERS,ALT_RACERS,True)]:
   for i in range(3):
    e.mem_write(cam+i*464+0x98,struct.pack('<Q',c.get('speed',bits(55.25))))
    e.mem_write(player+i*76+4,words(c.get('ai',0)))
    e.mem_write(player+i*76+0x10,words(c.get('counter',4),c.get('limit',3)))
    e.mem_write(racer+i*18508,struct.pack('<3d',0.,0.,0.))
    e.mem_write(racer+i*18508+0x48,struct.pack('<2Q',c.get('x',bits(10.75)),c.get('z',bits(-20.25))))
    e.mem_write(racer+i*18508+0x90,struct.pack('<Q',c.get('angle',bits(0.))))
    e.mem_write(racer+i*18508+0x27c,words(c.get('alt_gear',7) if alt else c.get('old',1)))
  e.mem_write(TORQUE+400,struct.pack('<200h',*c.get('curve_one',[c.get('first',5)]*200)))
  e.mem_write(TORQUE+800,struct.pack('<200h',*c.get('curve_two',[c.get('second',7)]*200)))
  roots=[(CAM_ROOT,c.get('camera',CAMERA)),(PLAYER_ROOT,c.get('players',PLAYERS)),(RACER_ROOT,c.get('racers',RACERS))]
  if c.get('mode')=='bad-x':
   roots[-1]=(RACER_ROOT,RAM-0x50)
   e.mem_write(RAM,struct.pack('<Q',bits(16777217.)))
   e.mem_write(RAM+0x40,struct.pack('<Q',bits(0.)))
   e.mem_write(RAM+0x22c,words(1))
  for a,v in roots:e.mem_write(a,words(v))
  e.mem_protect(COEFFICIENTS&~4095,4096,UC_PROT_READ)
  if c.get('mode')=='readonly-player':e.mem_protect(PLAYERS&~4095,4096,UC_PROT_READ)
  if c.get('mode')=='readonly-racer':e.mem_protect(RACERS,4096,UC_PROT_READ)
  trace=[];faults=[];conversions=[];fired=set();pending=[];counts={};before=self.fp(e,c)
  def inject(name,address,data):
   if name in fired:return
   fired.add(name);pending.append((name,address,data))
  def access(uc,kind,a,size,value,op):
   if not (BASE<=a<BASE+self.size or RAM<=a<END):return
   if op=='r':value=int.from_bytes(uc.mem_read(a,size),'little')
   trace.append((op,a,size,value&((1<<(8*size))-1)))
   mode=c.get('mode','')
   if op=='r' and a==RACERS+0x90:
    counts['angle']=counts.get('angle',0)+1
    if counts['angle']==1:
     if mode=='angle-reload-nan':inject(mode,a,struct.pack('<Q',0x7ff8000000000042))
     if mode=='angle-reload-high':inject(mode,a,struct.pack('<d',5.))
     if mode=='angle-root-change':inject(mode,RACER_ROOT,words(ALT_RACERS))
   if op=='w' and a==PLAYERS+0x10:
    if mode=='player-root-after-counter':inject(mode,PLAYER_ROOT,words(ALT_PLAYERS))
    if mode=='racer-root-after-counter':inject(mode,RACER_ROOT,words(ALT_RACERS))
    if mode=='limit-after-counter':inject(mode,PLAYERS+0x14,words(-1))
   if op=='r' and a==PLAYERS+0x10:
    counts['counter']=counts.get('counter',0)+1
    if counts['counter']==2:
     if mode=='limit-before-read':inject(mode,PLAYERS+0x14,words(-1))
     if mode=='ai-after-counter-read':inject(mode,PLAYERS+4,words(1))
  def helper(uc,a,size,user):
   # Apply scripted interference only after the preceding memory instruction.
   while pending:
    name,address,data=pending.pop(0);uc.mem_write(address,data);trace.append(('inject',name,address,data.hex()))
   if a==CALLS['__ftol']:
    top=(uc.reg_read(UC_X86_REG_FPSW)>>11)&7
    obs=dict(value=uc.reg_read(UC_X86_REG_FP0+top),cw=uc.reg_read(UC_X86_REG_FPCW),flags=uc.reg_read(UC_X86_REG_FPSW)&0x3f)
    conversions.append(obs);trace.append(('convert',obs['value'],obs['cw'],obs['flags']));return
   if a!=CALLS['_Race_PlaySpatialSound']:return
   sp=uc.reg_read(UC_X86_REG_ESP);ret=int.from_bytes(uc.mem_read(sp,4),'little');args=struct.unpack('<9I',uc.mem_read(sp+4,36));trace.append(('sound',args,self.fp(uc,c)))
   mode=c.get('mode','')
   if mode=='racer-root-after-sound':inject(mode,RACER_ROOT,words(ALT_RACERS))
   if mode=='player-root-after-sound':inject(mode,PLAYER_ROOT,words(ALT_PLAYERS))
   if mode=='gear-after-sound':inject(mode,RACERS+0x27c,words(17))
   uc.reg_write(UC_X86_REG_EAX,c.get('sound_result',0x8badf00d)&0xffffffff);uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,ret)
  def fault(uc,kind,a,size,value,user):faults.append((kind,a,size));return False
  e.hook_add(UC_HOOK_MEM_READ,access,'r');e.hook_add(UC_HOOK_MEM_WRITE,access,'w');e.hook_add(UC_HOOK_CODE,helper);e.hook_add(UC_HOOK_MEM_INVALID,fault)
  try:e.emu_start(BASE+RVA if body is None else CANDIDATE,STOP,count=100000)
  except UcError:
   if not faults:raise
  returned=not faults and e.reg_read(UC_X86_REG_EIP)==STOP;assert returned or faults,('unknown safety-cap exhaustion',c)
  if returned:
   assert e.reg_read(UC_X86_REG_ESP)==STACK+4 and e.mem_read(STACK,8)==words(STOP,index)
   assert tuple(e.reg_read(r) for r in PRESERVED)==VALUES and not e.reg_read(UC_X86_REG_EFLAGS)&0x400
   fp=self.fp(e,c);assert fp[0]==before[0] and not ((fp[1]^before[1])&0x3800) and fp[2:]==before[2:]
  else:fp=[e.reg_read(UC_X86_REG_FPCW),e.reg_read(UC_X86_REG_FPSW)&0x3f]
  return dict(final=dict(outcome='returned' if returned else 'fault',faults=faults,ram=memory_digest(e, RAM, END-RAM),image=memory_digest(e, BASE, self.size),fp=fp),accesses=trace,conversions=conversions)
 def scenarios(self):
  out=[{},*[dict(index=i) for i in [1,2,-1,0x7fffffff,0x80000000]]]
  out += [dict(index=i,first=a,second=b) for i,(a,b) in product([1,2],[(32767,-32768),(-32768,32767)])]
  speeds=[bits(v) for v in [0.,-0.,1.,-1.,55.25,-55.25,100.,-100.,float('inf'),-float('inf')]]+[0x7ff8000000000042,0xfff8000000000042,0x7ff0000000000043,0xfff0000000000043,1,0x8000000000000001,0x7fefffffffffffff]
  for n in [-0x80000001,-0x80000000,-200,-199,-1,0,1,199,200,0x7fffffff,0x80000000,0x100000000,2**63,-2**63]:
   v=n/3.6;speeds.extend([bits(math.nextafter(v,-math.inf)),bits(v),bits(math.nextafter(v,math.inf))])
  out += [dict(speed=v) for v in dict.fromkeys(speeds)]
  angles=[0.,-0.,float('inf'),-float('inf')]
  for v in [-1.5707963267949,1.5707963267949,4.7123889803847]:angles.extend([math.nextafter(v,-math.inf),v,math.nextafter(v,math.inf)])
  out += [dict(angle=v) for v in [*[bits(v) for v in angles],0x7ff8000000000042,0xfff8000000000042,0x7ff0000000000043]]
  out += [dict(first=a,second=b) for a,b in product([-32768,-1,0,1,32767],repeat=2)]
  out += [dict(counter=n,limit=lim,old=old,ai=ai) for n,lim,old,ai in product([-0x80000000,-1,0,3,4,0x7fffffff],[0,3],[1,2],[0,1])]
  out += [dict(counter=n,limit=lim,old=old) for n,lim,old in product([0,0x7fffffff],[-0x80000000,-1,0x7fffffff],[0,2])]
  for field in ['x','z']:
   out += [{field:v} for v in [bits(-0.),bits(16777217.),bits(-16777217.),bits(0x7fffffff),bits(-0x80000000),bits(float('inf')),0x7ff8000000000042,0x7ff0000000000043]]
  out += [dict(mode=m) for m in ['angle-reload-nan','angle-reload-high','angle-root-change','player-root-after-counter','racer-root-after-counter','limit-after-counter','limit-before-read','ai-after-counter-read','racer-root-after-sound','player-root-after-sound','gear-after-sound','readonly-player','readonly-racer']]
  out += [dict(mode='bad-x',speed=bits(0.))]
  out += [{n:v} for n in ['camera','players','racers'] for v in [0,END,END-4,COEFFICIENTS]]
  out += [dict(players=PLAYER_ROOT-0x10),dict(players=RACER_ROOT-0x10),dict(racers=PLAYER_ROOT-0x27c)]
  out += [dict(curve_one=[i-100 for i in range(200)],curve_two=[100-i for i in range(200)],speed=bits(v)) for v in [0.,27.5,55.25,100.]]
  return out
 def cases(self):
  modes=[0x7f|pc|(rc<<10) for pc,rc in product([0,0x200,0x300],range(4))]
  out=[dict(c,cw=cw,depth=d) for c,cw,d in product(self.scenarios(),modes,[0,2])]
  out += [dict(cw=cw,depth=d,sticky=0x21) for cw,d in product(modes,[0,2])]
  return out
 def compare(self,variants):
  from table_init.contract import row
  return [row(str(i)+':'+json.dumps(c,sort_keys=True),self.capture(None,c),{n:self.capture(body,c) for n,body in variants.items()}) for i,c in enumerate(self.cases())]
