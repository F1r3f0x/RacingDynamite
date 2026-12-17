"""Complete vehicle-state/camera-smoothing shared effects and ABI controls."""
import json,struct
from pathlib import Path
from itertools import product
import pefile
from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE,UC_PROT_ALL,UC_PROT_READ,UcError
from unicorn.x86_const import *
from matching_core import Coff
from port_leaf_contract import bind_body
from port_oracle_vm import CachedOracleVM
from memory_digest import memory_digest
from table_init.contract import BASE,STACK,STOP,CANDIDATE,PRESERVED,VALUES,digest,words,row,execute
from windows_tracking import load_target
SPECS={0x42d70:('Race_UpdateVehicleCamera',322,'45b96e2d710b20a31c8db0350940cab55e2ece96f1954f16a98bde51ff66db9d'),0x44c20:('Race_UpdateCameraSmoothing',499,'b5d3e5df6ede097856413efcf78eec2e7eddd7300a84bea26adf4b4567b4cf23')}
RAM,END=0x770000,0x794000
RACER,CAMERA,PLAYER=0x77494c,0x7902d0,0x79214c
ALT_RACER,ALT_CAMERA,ALT_PLAYER=0x78294c,0x7912d0,0x79314c
BINDINGS={'_g_ActiveVehicleIndex':0x5285c0,'_g_pGameRacerStates':0x5daffc,'_g_NumRacers':0x6192f0,'_g_raceCameraFinishDelay':0x47aab8,'_g_raceTime553090':0x553090,'_g_pVehicleCameraStates':0x563d54,'_g_RaceTimer_P2':0x552e48,'_g_raceCameraTimerSentinel':0x47aac0,'_g_raceCameraSpeedLimit':0x47aac8,'_g_raceSmoothingTimeScale':0x47ac30,'_g_raceSmoothingResponse':0x47ac38,'_g_raceSmoothingBlend':0x47ac40,'_g_pGamePlayers':0x552ffc,'_g_carCameraDivisors4924D8':0x4924d8,'_g_carSpeedThresholds492418':0x492418,'_g_carSpeedScales492478':0x492478,'_g_raceSmoothingBase':0x47ac48,'_g_raceSmoothingNumerator':0x47ac50,'_g_raceSmoothingZero':0x47ac58,'_g_raceSmoothingHalf':0x47ac60}
RO={'_g_raceCameraFinishDelay':.4,'_g_raceCameraTimerSentinel':-1.,'_g_raceCameraSpeedLimit':2.,'_g_raceSmoothingTimeScale':.01,'_g_raceSmoothingResponse':4.,'_g_raceSmoothingBlend':.1,'_g_raceSmoothingBase':.3,'_g_raceSmoothingNumerator':5.,'_g_raceSmoothingZero':0.,'_g_raceSmoothingHalf':.5}
def bits(v):return struct.unpack('<Q',struct.pack('<d',v))[0]
def pos(base,index,stride):return (base+(index*stride&0xffffffff))&0xffffffff
class Oracle:
 def __init__(self,root,rva):
  self.root=root;self.rva=rva;self.name,self.size,self.sha=SPECS[rva];self.target,raw=load_target(root);p=pefile.PE(data=raw);assert p.OPTIONAL_HEADER.ImageBase==BASE and digest(raw)==self.target['sha256'].lower() and digest(p.get_data(rva,self.size))==self.sha
  self.image=p.get_memory_mapped_image();self.image_size=p.OPTIONAL_HEADER.SizeOfImage
  names=['_g_ActiveVehicleIndex','_g_pGameRacerStates','_g_pVehicleCameraStates']+(['_g_NumRacers','_g_raceTime553090','_g_RaceTimer_P2','_g_raceCameraFinishDelay','_g_raceCameraTimerSentinel','_g_raceCameraSpeedLimit'] if rva==0x42d70 else ['_g_pGamePlayers','_g_carCameraDivisors4924D8','_g_carSpeedThresholds492418','_g_carSpeedScales492478']+[n for n in RO if n.startswith('_g_raceSmoothing')])
  self.bindings={n:BINDINGS[n] for n in names}
  for n,v in RO.items():assert p.get_data(BINDINGS[n]-BASE,8)==struct.pack('<d',v) and not p.get_section_by_rva(BINDINGS[n]-BASE).Characteristics&0x80000000
  self._spans=[(a,8 if n in RO or n in ['_g_raceTime553090','_g_RaceTimer_P2'] else 4) for n,a in BINDINGS.items() if not n.startswith('_g_car')]+[(0x492418,240)]
  self._vms={}
  ram_buf=bytearray(b'\xa5'*(END-RAM))
  for rb,cb,pb in [(RACER,CAMERA,PLAYER),(ALT_RACER,ALT_CAMERA,ALT_PLAYER)]:
   for j in [-1,0,1]:
    r=pos(rb,j,0x484c);cam=pos(cb,j,464);pl=pos(pb,j,76)
    for off,_,default in [(0xa8,'control',1.),(0xb0,'filtered',0.),(0x118,'speed',10.),(0x148,'range',1.),(0x3a4,'finish_time',0.)]:
     if RAM<=r+off and r+off+8<=END:struct.pack_into('<Q',ram_buf,r+off-RAM,bits(default))
    for off,_,default in [(0x2f8,'event',0x87654321),(0x3a0,'rank',1),(0x528,'finished',0),(0x604,'finish_gate',0)]:
     if RAM<=r+off and r+off+4<=END:struct.pack_into('<I',ram_buf,r+off-RAM,default&0xffffffff)
    for off,_,default in [(0x98,'velocity',3.),(0xac,'steering',0.)]:
     if RAM<=cam+off and cam+off+8<=END:struct.pack_into('<Q',ram_buf,cam+off-RAM,bits(default))
    if RAM<=cam+0xd4 and cam+0xd8<=END:struct.pack_into('<I',ram_buf,cam+0xd4-RAM,0x12345678)
    for off in (0,4,8):
     if RAM<=pl+off and pl+off+4<=END:struct.pack_into('<I',ram_buf,pl+off-RAM,0)
  self._ram_init=bytes(ram_buf)
  img_buf=bytearray(self.image)
  for a,v in [(0x5285c0,0),(0x5daffc,RACER),(0x563d54,CAMERA),(0x552ffc,PLAYER),(0x6192f0,6)]:
   struct.pack_into('<I',img_buf,a-BASE,v&0xffffffff)
  for a,v in [(0x553090,0.),(0x552e48,-1.)]:
   struct.pack_into('<Q',img_buf,a-BASE,bits(v))
  self._img_init=bytes(img_buf)
 def _get_vm(self,body):
  vm=self._vms.get(body)
  if vm is None:
   regions=[(BASE,self._img_init,UC_PROT_ALL),(RAM,self._ram_init,UC_PROT_ALL),(STACK&~4095,bytes(4096),UC_PROT_ALL)]
   if body is not None:regions.append((CANDIDATE,body.ljust(4096,b'\x00'),UC_PROT_ALL))
   vm=CachedOracleVM(regions,readonly_pages=tuple({BINDINGS[n]&~4095 for n in RO}),
                     read_hook_ranges=((RAM,END-1),*((lo,lo+n-1) for lo,n in self._spans)))
   vm.add_hasher(RAM,self._ram_init);vm.add_hasher(BASE,self._img_init)
   if len(self._vms)<4:self._vms[body]=vm
  return vm
 def linked_body(self,raw):return bind_body(Coff(raw).function('_'+self.name),CANDIDATE,{},self.bindings)
 def capture(self,body,c):
  if c.get('mode','ordinary')!='ordinary' or any(k in c for k in ('racer_root','camera_root','player_root')):
   return self._capture_fresh(body,c)
  vm=self._get_vm(body)
  model=c.get('model',0)&0xffffffff;parameter=11 if c.get('kind',0)==1 else model
  table_writes=[]
  for key,base,stride,size in [('threshold',0x492418,8,8),('scale',0x492478,8,8),('divisor',0x4924d8,4,4)]:
   if key in c:
    addr=pos(base,model if key=='divisor' else parameter,stride)
    if not vm.is_writable_span(addr,size):return self._capture_fresh(body,c)
    table_writes.append((addr,struct.pack('<Q',c[key]) if size==8 else words(c[key])))
  vm.reset();e=vm.uc
  r_q=[(off,key) for off,key in [(0xa8,'control'),(0xb0,'filtered'),(0x118,'speed'),(0x148,'range'),(0x3a4,'finish_time')] if key in c]
  r_w=[(off,key) for off,key in [(0x2f8,'event'),(0x3a0,'rank'),(0x528,'finished'),(0x604,'finish_gate')] if key in c]
  c_q=[(off,key) for off,key in [(0x98,'velocity'),(0xac,'steering')] if key in c]
  p_w=[(off,key) for off,key in [(0,'model'),(4,'kind'),(8,'override')] if key in c]
  if r_q or r_w or c_q or 'drift' in c or p_w:
   for rb,cb,pb in [(RACER,CAMERA,PLAYER),(ALT_RACER,ALT_CAMERA,ALT_PLAYER)]:
    for j in [-1,0,1]:
     if r_q or r_w:
      r=pos(rb,j,0x484c)
      for off,key in r_q:
       if RAM<=r+off and r+off+8<=END:vm.write(r+off,struct.pack('<Q',c[key]))
      for off,key in r_w:
       if RAM<=r+off and r+off+4<=END:vm.write(r+off,words(c[key]))
     if c_q or 'drift' in c:
      cam=pos(cb,j,464)
      for off,key in c_q:
       if RAM<=cam+off and cam+off+8<=END:vm.write(cam+off,struct.pack('<Q',c[key]))
      if 'drift' in c and RAM<=cam+0xd4 and cam+0xd8<=END:vm.write(cam+0xd4,words(c['drift']))
     if p_w:
      pl=pos(pb,j,76)
      for off,key in p_w:
       if RAM<=pl+off and pl+off+4<=END:vm.write(pl+off,words(c[key]))
  if 'index' in c:vm.write(0x5285c0,words(c['index']))
  if 'count' in c:vm.write(0x6192f0,words(c['count']))
  if 'elapsed' in c:vm.write(0x553090,struct.pack('<Q',c['elapsed']))
  if 'timer' in c:vm.write(0x552e48,struct.pack('<Q',c['timer']))
  for addr,data in table_writes:vm.write(addr,data)
  arg=c.get('arg',0 if self.rva==0x42d70 else 16)&0xffffffff
  vm.write(STACK,words(STOP,arg));e.reg_write(UC_X86_REG_ESP,STACK);e.reg_write(UC_X86_REG_EFLAGS,0x202)
  depth=c.get('depth',0);e.reg_write(UC_X86_REG_FPCW,c.get('control_word',0x37f))
  for i in range(depth):e.reg_write(UC_X86_REG_FP7-i,(0xc000000000000000,0x3fff+i))
  e.reg_write(UC_X86_REG_FPTAG,0xffff>>(2*depth));e.reg_write(UC_X86_REG_FPSW,((8-depth)%8)<<11|c.get('sticky',0))
  for r,v in zip(PRESERVED,VALUES):e.reg_write(r,v)
  trace=[];faults=[];spans=self._spans
  def access(uc,kind,a,size,value,op):
   if not (RAM<=a<END or any(lo<=a<lo+n for lo,n in spans)):return
   if op=='r':value=int.from_bytes(uc.mem_read(a,size),'little')
   trace.append((op,a,size,value&((1<<(8*size))-1)))
  def fault(uc,kind,a,size,value,user):faults.append((kind,a,size));return False
  vm.on_mem=access;vm.on_invalid=fault
  try:
   try:e.emu_start(BASE+self.rva if body is None else CANDIDATE,STOP,count=2000000)
   except UcError:
    if not faults:raise
  finally:
   vm.on_mem=vm.on_invalid=None
  if not faults:
   assert e.reg_read(UC_X86_REG_EIP)==STOP and e.reg_read(UC_X86_REG_ESP)==STACK+4
   assert e.mem_read(STACK,8)==words(STOP,arg)
   assert tuple(e.reg_read(reg) for reg in PRESERVED)==VALUES and not e.reg_read(UC_X86_REG_EFLAGS)&0x400
  fp=[e.reg_read(UC_X86_REG_FPCW)]
  if not faults:fp += [e.reg_read(UC_X86_REG_FPSW)&0x383f,e.reg_read(UC_X86_REG_FPTAG),[e.reg_read(UC_X86_REG_FP7-i) for i in range(depth)]]
  return dict(final=dict(faults=faults,memory=vm.region_digest(RAM),shared_image=vm.region_digest(BASE),fp=fp),accesses=trace)
 def _capture_fresh(self,body,c):
  e=Uc(UC_ARCH_X86,UC_MODE_32);e.mem_map(BASE,self.image_size);e.mem_write(BASE,self.image);e.mem_map(RAM,END-RAM);e.mem_write(RAM,b'\xa5'*(END-RAM));e.mem_map(STACK&~4095,4096)
  index=c.get('index',0);mode=c.get('mode','ordinary');rr=c.get('racer_root',RACER);cr=c.get('camera_root',CAMERA);pr=c.get('player_root',PLAYER)
  def put(a,data):
   if RAM<=a and a+len(data)<=END:e.mem_write(a,data)
  def q(a,v):put(a,struct.pack('<Q',v))
  def w(a,v):put(a,words(v))
  for rb,cb,pb in [(rr,cr,pr),(ALT_RACER,ALT_CAMERA,ALT_PLAYER)]:
   for j in [-1,0,1]:
    r=pos(rb,j,0x484c);cam=pos(cb,j,464);p=pos(pb,j,76)
    for off,key,default in [(0xa8,'control',1.),(0xb0,'filtered',0.),(0x118,'speed',10.),(0x148,'range',1.),(0x3a4,'finish_time',0.)]:q(r+off,c.get(key,bits(default)))
    for off,key,default in [(0x2f8,'event',0x87654321),(0x3a0,'rank',1),(0x528,'finished',0),(0x604,'finish_gate',0)]:w(r+off,c.get(key,default))
    q(cam+0x98,c.get('velocity',bits(3.)));q(cam+0xac,c.get('steering',bits(0.)));w(cam+0xd4,c.get('drift',0x12345678))
    for off,key,default in [(0,'model',0),(4,'kind',0),(8,'override',0)]:w(p+off,c.get(key,default))
  for a,v in [(0x5285c0,index),(0x5daffc,rr),(0x563d54,cr),(0x552ffc,pr),(0x6192f0,c.get('count',6))]:e.mem_write(a,words(v))
  for a,key,default in [(0x553090,'elapsed',0.),(0x552e48,'timer',-1.)]:e.mem_write(a,struct.pack('<Q',c.get(key,bits(default))))
  model=c.get('model',0)&0xffffffff;parameter=11 if c.get('kind',0)==1 else model
  for key,base,stride,size in [('threshold',0x492418,8,8),('scale',0x492478,8,8),('divisor',0x4924d8,4,4)]:
   if key in c:e.mem_write(pos(base,model if key=='divisor' else parameter,stride),struct.pack('<Q',c[key]) if size==8 else words(c[key]))
  for page in {BINDINGS[n]&~4095 for n in RO}:e.mem_protect(page,4096,UC_PROT_READ)
  selected_r=pos(rr,index,0x484c);selected_c=pos(cr,index,464)
  if mode=='readonly-racer':e.mem_protect(selected_r&~4095,4096,UC_PROT_READ)
  if mode=='readonly-camera':e.mem_protect(selected_c&~4095,4096,UC_PROT_READ)
  arg=c.get('arg',0 if self.rva==0x42d70 else 16)&0xffffffff;e.mem_write(STACK,words(STOP,arg));e.reg_write(UC_X86_REG_ESP,STACK);e.reg_write(UC_X86_REG_EFLAGS,0x202)
  depth=c.get('depth',0);e.reg_write(UC_X86_REG_FPCW,c.get('control_word',0x37f))
  for i in range(depth):e.reg_write(UC_X86_REG_FP7-i,(0xc000000000000000,0x3fff+i))
  e.reg_write(UC_X86_REG_FPTAG,0xffff>>(2*depth));e.reg_write(UC_X86_REG_FPSW,((8-depth)%8)<<11|c.get('sticky',0))
  for r,v in zip(PRESERVED,VALUES):e.reg_write(r,v)
  if body is not None:e.mem_map(CANDIDATE,4096);e.mem_write(CANDIDATE,body)
  spans=[(a,8 if n in RO or n in ['_g_raceTime553090','_g_RaceTimer_P2'] else 4) for n,a in BINDINGS.items() if not n.startswith('_g_car')]+[(0x492418,240)];trace=[]
  def access(uc,kind,a,size,value,op):
   if not (RAM<=a<END or any(lo<=a<lo+n for lo,n in spans)):return
   if op=='r':value=int.from_bytes(uc.mem_read(a,size),'little')
   trace.append((op,a,size,value&((1<<(8*size))-1)))
   if op=='w' and a==selected_r+0xb0 and mode=='redirect-after-filter':e.mem_write(0x5285c0,words(1));e.mem_write(0x5daffc,words(ALT_RACER));e.mem_write(0x552ffc,words(ALT_PLAYER));e.mem_write(0x563d54,words(ALT_CAMERA))
   if op=='w' and a==selected_c+0xd4 and mode=='redirect-after-drift':e.mem_write(0x5285c0,words(1));e.mem_write(0x563d54,words(ALT_CAMERA));e.mem_write(0x5daffc,words(ALT_RACER))
   if op=='r' and a==0x492418 and mode=='change-threshold':e.mem_write(0x492418,struct.pack('<d',30.))
  e.hook_add(UC_HOOK_MEM_READ,access,'r');e.hook_add(UC_HOOK_MEM_WRITE,access,'w');faults=execute(e,BASE+self.rva if body is None else CANDIDATE,(arg,));fp=[e.reg_read(UC_X86_REG_FPCW)]
  if not faults:fp += [e.reg_read(UC_X86_REG_FPSW)&0x383f,e.reg_read(UC_X86_REG_FPTAG),[e.reg_read(UC_X86_REG_FP7-i) for i in range(depth)]]
  return dict(final=dict(faults=faults,memory=memory_digest(e, RAM, END-RAM),shared_image=memory_digest(e, BASE, self.image_size),fp=fp),accesses=trace)
 def base_cases(self):
  raw=[bits(0),bits(-0.),bits(1),bits(-1),bits(float('inf')),bits(-float('inf')),0x7ff8000000000042,0x7ff0000000000042,1,0x8000000000000001,0x7fefffffffffffff]
  if self.rva==0x42d70:
   c=[dict(arg=a,timer=bits(t),velocity=bits(v)) for a,t,v in product([-0x80000000,-1,0,50,51,80,81,100,0x7fffffff],[-1.,0.],[2.,3.])]
   c += [dict(finished=f,finish_gate=g,elapsed=bits(3.)) for f,g in product([0,1,-1,0x80000000],[-1,0,1])]
   c += [dict(count=n,rank=r,finished=1) for n,r in product([0,1,-1,0x7fffffff,-0x80000000],repeat=2)]
   c += [dict(arg=100,**{key:v}) for key,v in product(['timer','velocity'],raw)]
   c += [dict(finished=1,**{key:v}) for key,v in product(['elapsed','finish_time'],raw)]
   c += [dict(finished=1,count=3,rank=0,finish_time=bits(-1.2000000000000002),elapsed=bits(0),arg=0)]
  else:
   c=[dict(model=m) for m in range(12)]
   c += [dict(kind=k,override=o) for k,o in product([-1,0,1,2,0x80000000],[-1,0,1,0x7fffffff,-0x80000000])]
   c += [dict(arg=a,speed=bits(v)) for a,v in product([-0x80000000,-1,0,1,3,12345,0x7fffffff],[0.,20.,-20.,40.,-40.])]
   c += [dict(**{key:v}) for key,v in product(['control','filtered','speed','range','steering'],raw)]
   c += [dict(divisor=v,scale=bits(s)) for v,s in product([0,1,-1,0x7fffffff,-0x80000000],[0.,-10.])]
   c += [dict(control=bits(0),filtered=bits(0),speed=bits(0),arg=1,range=0x7fefffffffffffff,threshold=bits(3),scale=bits(-10),divisor=14,steering=bits(1)),dict(control=bits(0),speed=0x7ff8000000000042,arg=0,divisor=0x7fffffff)]
  if self.rva==0x44c20:c.append(dict(control=1,filtered=bits(0),arg=0x7fffffff))
  if self.rva==0x44c20:c.append(dict(kind=1,control=bits(0),filtered=bits(0),speed=0x7ff8000000000042,arg=0,divisor=0x7fffffff))
  nans=[0x7ff8000000000042,0xfff8000000000042,0x7ff0000000000043,0xfff0000000000043]
  if self.rva==0x42d70:
   c += [dict(finished=1,finish_time=a,elapsed=z) for a,z in product(nans,nans)]
  else:
   for a,z in product(nans,nans):c += [dict(control=a,filtered=z),dict(speed=a,range=z,steering=a)]
   state=0x44c20
   def finite(lo,hi,positive=False):
    nonlocal state
    state=(1664525*state+1013904223)&0xffffffff;low=state
    state=(1664525*state+1013904223)&0xffffffff;high=state
    exponent=lo+high%(hi-lo+1)
    return (0 if positive else (high&0x80000000)<<32)|(exponent<<52)|((high&0xfffff)<<32)|low
   for i in range(24):c.append(dict(control=finite(0x3e0,0x410),filtered=finite(0x3e0,0x410),speed=finite(0x3e0,0x406),range=finite(0x3e0,0x410,True),steering=finite(0x3e0,0x410),arg=(i*0x789abc)&0x7fffffff,model=i%12))
  seen=set();out=[]
  for x in c:
   s=json.dumps(x,sort_keys=True)
   if s not in seen:seen.add(s);out.append(x)
  return out
 def cases(self):
  controls=[0x7f|pc|rc<<10 for pc,rc in product([0,0x200,0x300],range(4))];c=[dict(q,control_word=cw,depth=d) for q,cw,d in product(self.base_cases(),controls,[0,2])]
  c += [dict(index=i,control_word=cw,depth=d) for i,cw,d in product([-1,1,0x40000000,0x80000000],controls,[0,2])]
  for cw in controls:
   for mode in ['readonly-racer','readonly-camera','redirect-after-filter','redirect-after-drift','change-threshold']:c.append(dict(mode=mode,arg=100 if self.rva==0x42d70 else 16,timer=bits(0),control_word=cw))
   for root,value in [('racer_root',0),('racer_root',END-0xb0),('camera_root',0),('camera_root',END-0xb0),('player_root',0),('player_root',END-4)]:c.append(dict(**{root:value},arg=100,control_word=cw))
   c.append(dict(model=0x1000000,control_word=cw));c.append(dict(model=0x40000000,control_word=cw));c.append(dict(model=0x80000000,control_word=cw))
  c += [dict(sticky=s,depth=d) for s,d in product([1,4,0x20,0x3f],[0,1,2])]
  return c
 def compare(self,variants):return [row(str(i)+':'+json.dumps(c,sort_keys=True),self.capture(None,c),{n:self.capture(b,c) for n,b in variants.items()}) for i,c in enumerate(self.cases())]
