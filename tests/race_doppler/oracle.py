"""Complete dynamic-volume comparison using real original voice resolver and FTOL."""
import json,math,struct
from itertools import product
from unicorn import Uc,UcError,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE,UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE,UC_HOOK_MEM_INVALID,UC_PROT_ALL,UC_PROT_READ
from unicorn.x86_const import *
from matching_core import Coff
from memory_digest import memory_digest
from port_oracle_vm import CachedOracleVM
from table_init.contract import BASE,STACK,STOP,CANDIDATE,PRESERVED,VALUES,digest,words
from font_scan.contract import locked_conversion
from windows_tracking import load_target
import pefile
RVA,SIZE,SHA=0x2aa00,681,'b57b73486d04d9c344e89e3e3ec94fd73fc08cef43a780cc179c1a6978a4bf6d'
RAM,END=0x770000,0x7c0000
SOURCES,DESCS,POSITIONS,RACERS,ALTERNATE=0x772000,0x774000,0x776000,0x782000,0x792000
COUNT,SOURCE_ROOT,DESC_ROOT,POS_ROOT,SETTING,TIMER,SPLIT,ROOT,TRACK,CAMERA,LEADER,TABLE,NUMBERS=0x563cf0,0x553078,0x54f908,0x553064,0x553084,0x54f980,0x55306c,0x5daffc,0x552fc4,0x563d20,0x4949a4,0x498538,0x479f30
DISABLED,INITIALIZED,GENERATIONS,POOL=0x50ed40,0x4ba7a4,0x50ed48,0x63caa0
CALLS={'__ftol':0x46950c,'_Audio_ResolveVoiceHandle':0x457aa0}
PUBLIC={'_g_raceDopplerCount563CF0':COUNT,'_g_raceDopplerSources553078':SOURCE_ROOT,'_g_posAnimatedDescriptors':DESC_ROOT,'_g_raceTrackPositions553064':POS_ROOT,'_g_raceSetting553084':SETTING,'_g_RaceTimer':TIMER,'_g_IsSplitScreen':SPLIT,'_g_pGameRacerStates':ROOT,'_g_CurrentTrackIndex':TRACK,'_g_CinematicCameraAngleState':CAMERA,'_g_leaderVehicle4949A4':LEADER,'_g_TrackFlybyCameras':TABLE,'_g_raceDopplerNumbers':NUMBERS}
def db(v):return struct.unpack('<Q',struct.pack('<d',v))[0]
def fb(v):return struct.unpack('<I',struct.pack('<f',v))[0]
class Oracle:
 def __init__(self,root):
  self.root=root;self.target,raw=load_target(root);assert digest(raw)==self.target['sha256'].lower()=='7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782'
  pe=pefile.PE(data=raw);self.image,self.size=pe.get_memory_mapped_image(),pe.OPTIONAL_HEADER.SizeOfImage
  assert digest(pe.get_data(RVA,SIZE))==SHA
  assert pe.get_data(NUMBERS-BASE,56)==struct.pack('<dddd8sdd',120.,1500.,1./1500.,1.,bytes(8),.75,65536.)
  assert digest(pe.get_data(0x57aa0,58))=='d6649c02e230173285a7353f6c16b5c4ddc7920ad90fe3bc166c5dc2f8f1eda9'
  self.runtime=locked_conversion(root,self.image)
  self._vms={}
  ram_buf=bytearray(b'\xa5'*(END-RAM))
  for r in (RACERS,ALTERNATE):
   for i in range(3):
    struct.pack_into('<Q',ram_buf,r+i*18508-RAM,db(0. if r==RACERS else 1000.+50.*i))
    struct.pack_into('<Q',ram_buf,r+i*18508+16-RAM,db(0. if r==RACERS else 2000.+70.*i))
    struct.pack_into('<I',ram_buf,r+i*18508+0x528-RAM,0)
  for i in range(4):
   struct.pack_into('<II',ram_buf,SOURCES+8*i-RAM,i,(i<<16)|(i+1))
   struct.pack_into('<I',ram_buf,DESCS+32*i+4-RAM,100+i*20)
   struct.pack_into('<I',ram_buf,DESCS+32*i+12-RAM,200+i*30)
   struct.pack_into('<i',ram_buf,POSITIONS+4*i-RAM,-1)
  self._ram_init=bytes(ram_buf)
  img_buf=bytearray(self.image)
  img_buf[GENERATIONS-BASE:GENERATIONS-BASE+512]=bytes(512)
  img_buf[POOL-BASE:POOL-BASE+10252]=b'\x6b'*10252
  for i in range(4):
   struct.pack_into('<H',img_buf,GENERATIONS+2*i-BASE,(i+1)&0xffff)
  for a,v in [(COUNT,1),(SOURCE_ROOT,SOURCES),(DESC_ROOT,DESCS),(POS_ROOT,POSITIONS),(SETTING,1),(SPLIT,0),(ROOT,RACERS),(TRACK,0),(CAMERA,0),(LEADER,0),(DISABLED,0),(INITIALIZED,1)]:
   struct.pack_into('<I',img_buf,a-BASE,v&0xffffffff)
  struct.pack_into('<Q',img_buf,TIMER-BASE,db(0.))
  self._img_init=bytes(img_buf)
 def _get_vm(self,body):
  vm=self._vms.get(body)
  if vm is None:
   regions=[(BASE,self._img_init,UC_PROT_ALL),(RAM,self._ram_init,UC_PROT_ALL),(STACK&~4095,b'\x5a'*4096,UC_PROT_ALL)]
   if body is not None:regions.append((CANDIDATE,body.ljust(4096,b'\x00'),UC_PROT_ALL))
   vm=CachedOracleVM(regions,readonly_pages=(NUMBERS&~4095,),
                     read_hook_ranges=((BASE,BASE+self.size-1),(RAM,END-1)),
                     code_hook_addrs=tuple(CALLS.values()),
                     digest_filter=lambda low,_:BASE<=low<BASE+self.size or RAM<=low<END)
   if len(self._vms)<4:self._vms[body]=vm
  return vm
 def linked_body(self,raw):
  coff=Coff(raw);code,refs=coff.function('_Race_UpdateDynamicSourceVolumes');bound=bytearray(code)
  assert {(n,k) for _,n,k in refs}=={(n,20) for n in CALLS}|{(n,6) for n in PUBLIC}
  defs=[s for s in coff.symbols.values() if s['name']=='_g_raceDopplerNumbers' and s['section']>0];assert len(defs)==1
  d=defs[0];sec=coff.sections[d['section']-1];assert d['storage']==2 and sec['flags']&0xe00000e0==0x40000040 and not sec['relocations']
  assert sec['data'][d['value']:d['value']+56]==self.image[NUMBERS-BASE:NUMBERS-BASE+56]
  for off,n,k in refs:
   addend,=struct.unpack_from('<i',code,off)
   if k==20:
    assert off>0 and code[off-1]==0xe8;value=CALLS[n]-(CANDIDATE+off+4)+addend
   else:value=PUBLIC[n]+addend
   struct.pack_into('<I',bound,off,value&0xffffffff)
  return bytes(bound)
 def fp(self,e,c):return [e.reg_read(UC_X86_REG_FPCW),e.reg_read(UC_X86_REG_FPSW)&0x383f,e.reg_read(UC_X86_REG_FPTAG),[e.reg_read(UC_X86_REG_FP7-i) for i in range(c.get('depth',0))]]
 def capture(self,body,c):
  if 'mode' in c or 'generation_outside' in c:return self._capture_fresh(body,c)
  vm=self._get_vm(body);vm.reset();e=vm.uc
  vm.write(STACK,words(STOP));e.reg_write(UC_X86_REG_ESP,STACK);e.reg_write(UC_X86_REG_EFLAGS,0x202)
  for r,v in zip(PRESERVED,VALUES):e.reg_write(r,v)
  depth=c.get('depth',0);e.reg_write(UC_X86_REG_FPCW,c.get('cw',0x37f))
  for i in range(depth):e.reg_write(UC_X86_REG_FP7-i,(0xc000000000000000,0x3fff+i))
  e.reg_write(UC_X86_REG_FPTAG,0xffff>>(2*depth));e.reg_write(UC_X86_REG_FPSW,((8-depth)%8)<<11|c.get('sticky',0))
  for r in (RACERS,ALTERNATE):
   px='world_x' if r==RACERS else 'alternate_world_x';pz='world_z' if r==RACERS else 'alternate_world_z'
   for i in range(3):
    if px+str(i) in c:vm.write(r+i*18508,struct.pack('<Q',c[px+str(i)]))
    if pz+str(i) in c:vm.write(r+i*18508+16,struct.pack('<Q',c[pz+str(i)]))
    if r==RACERS and 'finish'+str(i) in c:vm.write(r+i*18508+0x528,words(c['finish'+str(i)]))
    elif r==ALTERNATE and 'finish'+str(i) in c:vm.write(r+i*18508+0x528,words(c['finish'+str(i)]))
  for i in range(4):
   si=str(i)
   if 'generation'+si in c:vm.write(GENERATIONS+2*i,struct.pack('<H',c['generation'+si]&0xffff))
   if 'descriptor'+si in c or 'handle'+si in c:vm.write(SOURCES+8*i,words(c.get('descriptor'+si,i),c.get('handle'+si,(i<<16)|(i+1))))
   if 'x'+si in c:vm.write(DESCS+32*i+4,words(c['x'+si]))
   if 'z'+si in c:vm.write(DESCS+32*i+12,words(c['z'+si]))
   if 'position'+si in c:vm.write(POSITIONS+4*i,words(c['position'+si]))
  for a,k in [(COUNT,'count'),(SOURCE_ROOT,'source_root'),(DESC_ROOT,'desc_root'),(POS_ROOT,'pos_root'),(SETTING,'setting'),(SPLIT,'split'),(ROOT,'root'),(TRACK,'track'),(CAMERA,'camera'),(LEADER,'leader'),(DISABLED,'disabled'),(INITIALIZED,'initialized')]:
   if k in c:vm.write(a,words(c[k]))
  if 'timer' in c:vm.write(TIMER,struct.pack('<Q',c['timer']))
  trace=[];faults=[];conversions=[];before=self.fp(e,c)
  def access(uc,kind,a,size,value,op):
   if not (BASE<=a<BASE+self.size or RAM<=a<END):return
   if op=='r':
    try:value=int.from_bytes(uc.mem_read(a,size),'little')
    except UcError:return
   trace.append((op,a,size,value&((1<<(size*8))-1)))
  def helper(uc,a,size,user):
   if a==CALLS['__ftol']:
    top=(uc.reg_read(UC_X86_REG_FPSW)>>11)&7;v=dict(value=uc.reg_read(UC_X86_REG_FP0+top),cw=uc.reg_read(UC_X86_REG_FPCW),flags=uc.reg_read(UC_X86_REG_FPSW)&0x3f)
    conversions.append(v);trace.append(('convert',v['value'],v['cw'],v['flags']))
    return
   if a!=CALLS['_Audio_ResolveVoiceHandle']:return
   sp=uc.reg_read(UC_X86_REG_ESP);handle,=struct.unpack('<I',uc.mem_read(sp+4,4));trace.append(('resolve',handle,self.fp(uc,c)))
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
   assert e.reg_read(UC_X86_REG_ESP)==STACK+4 and e.mem_read(STACK,36)==words(STOP)+b'\x5a'*32
   assert tuple(e.reg_read(r) for r in PRESERVED)==VALUES and not e.reg_read(UC_X86_REG_EFLAGS)&0x400
   fp=self.fp(e,c);assert fp[0]==before[0] and not ((fp[1]^before[1])&0x3800) and fp[2:]==before[2:]
  else:fp=[e.reg_read(UC_X86_REG_FPCW),e.reg_read(UC_X86_REG_FPSW)&0x3f]
  return dict(final=dict(outcome='returned' if returned else 'fault',faults=faults,memory=vm.memory_tuples(),fp=fp),accesses=trace,conversions=conversions)
 def _capture_fresh(self,body,c):
  e=Uc(UC_ARCH_X86,UC_MODE_32);e.mem_map(BASE,self.size);e.mem_write(BASE,self.image)
  e.mem_map(RAM,END-RAM);e.mem_write(RAM,b'\xa5'*(END-RAM));e.mem_map(STACK&~4095,4096);e.mem_write(STACK&~4095,b'\x5a'*4096)
  e.mem_write(STACK,words(STOP));e.reg_write(UC_X86_REG_ESP,STACK);e.reg_write(UC_X86_REG_EFLAGS,0x202)
  for r,v in zip(PRESERVED,VALUES):e.reg_write(r,v)
  depth=c.get('depth',0);e.reg_write(UC_X86_REG_FPCW,c.get('cw',0x37f))
  for i in range(depth):e.reg_write(UC_X86_REG_FP7-i,(0xc000000000000000,0x3fff+i))
  e.reg_write(UC_X86_REG_FPTAG,0xffff>>(2*depth));e.reg_write(UC_X86_REG_FPSW,((8-depth)%8)<<11|c.get('sticky',0))
  if body is not None:e.mem_map(CANDIDATE,4096);e.mem_write(CANDIDATE,body)
  for r in (RACERS,ALTERNATE):
   for i in range(3):
    e.mem_write(r+i*18508,struct.pack('<Q',c.get(('world_x' if r==RACERS else 'alternate_world_x')+str(i),db(0. if r==RACERS else 1000.+50.*i))))
    e.mem_write(r+i*18508+16,struct.pack('<Q',c.get(('world_z' if r==RACERS else 'alternate_world_z')+str(i),db(0. if r==RACERS else 2000.+70.*i))))
    e.mem_write(r+i*18508+0x528,words(c.get('finish'+str(i),0)))
  e.mem_write(GENERATIONS,bytes(512));e.mem_write(POOL,b'\x6b'*10252)
  for i in range(4):
   e.mem_write(GENERATIONS+2*i,struct.pack('<H',c.get('generation'+str(i),i+1)&0xffff))
   e.mem_write(SOURCES+8*i,words(c.get('descriptor'+str(i),i),c.get('handle'+str(i),(i<<16)|(i+1))))
   e.mem_write(DESCS+32*i+4,words(c.get('x'+str(i),100+i*20)));e.mem_write(DESCS+32*i+12,words(c.get('z'+str(i),200+i*30)))
   e.mem_write(POSITIONS+4*i,words(c.get('position'+str(i),-1)))
  for a,v in [(COUNT,c.get('count',1)),(SOURCE_ROOT,c.get('source_root',SOURCES)),(DESC_ROOT,c.get('desc_root',DESCS)),(POS_ROOT,c.get('pos_root',POSITIONS)),(SETTING,c.get('setting',1)),(SPLIT,c.get('split',0)),(ROOT,c.get('root',RACERS)),(TRACK,c.get('track',0)),(CAMERA,c.get('camera',0)),(LEADER,c.get('leader',0)),(DISABLED,c.get('disabled',0)),(INITIALIZED,c.get('initialized',1))]:e.mem_write(a,words(v))
  e.mem_write(TIMER,struct.pack('<Q',c.get('timer',db(0.))))
  if 'generation_outside' in c:
   handle=c['handle0']&0xffffffff;slot=struct.unpack('<i',struct.pack('<I',handle))[0]>>16;e.mem_write(GENERATIONS+2*slot,struct.pack('<H',handle&0xffff))
  mode=c.get('mode','');e.mem_protect(NUMBERS&~4095,4096,UC_PROT_READ)
  if mode=='readonly-volume':e.mem_protect((POOL+4)&~4095,4096,UC_PROT_READ)
  trace=[];faults=[];conversions=[];pending=[];fired=set();counts={};before=self.fp(e,c)
  def inject(name,a,data):
   if name in fired:return
   fired.add(name);pending.append((name,a,data))
  def access(uc,kind,a,size,value,op):
   if not (BASE<=a<BASE+self.size or RAM<=a<END):return
   if op=='r':
    try:value=int.from_bytes(uc.mem_read(a,size),'little')
    except UcError:return
   trace.append((op,a,size,value&((1<<(size*8))-1)));counts[a]=counts.get(a,0)+1
   if op=='r' and a==SPLIT and counts[a]==1 and mode=='split-after-read':inject(mode,SPLIT,words(1))
   if op=='r' and a==RACERS+0x528:
    if mode=='root-after-finish':inject(mode,ROOT,words(ALTERNATE))
    if mode=='split-after-finish':inject(mode,SPLIT,words(1))
   if op=='w' and a==POOL+16:
    if mode=='track-after-volume':inject(mode,TRACK,words(4))
    if mode=='count-after-volume':inject(mode,COUNT,words(0))
  def helper(uc,a,size,user):
   while pending:
    name,address,data=pending.pop(0);uc.mem_write(address,data);trace.append(('inject',name,address,data.hex()))
   if a==CALLS['__ftol']:
    top=(uc.reg_read(UC_X86_REG_FPSW)>>11)&7;v=dict(value=uc.reg_read(UC_X86_REG_FP0+top),cw=uc.reg_read(UC_X86_REG_FPCW),flags=uc.reg_read(UC_X86_REG_FPSW)&0x3f)
    conversions.append(v);trace.append(('convert',v['value'],v['cw'],v['flags']))
    if len(conversions)==1 and mode=='root-after-first-x':inject(mode,ROOT,words(ALTERNATE))
    if len(conversions)==1 and mode=='desc-after-first-x':inject(mode,DESC_ROOT,words(DESCS+32))
    if len(conversions)==1 and mode=='source-after-first-x':inject(mode,SOURCE_ROOT,words(SOURCES+8))
    if len(conversions)==3 and mode=='root-after-second-x':inject(mode,ROOT,words(ALTERNATE))
    return
   if a!=CALLS['_Audio_ResolveVoiceHandle']:return
   sp=uc.reg_read(UC_X86_REG_ESP);handle,=struct.unpack('<I',uc.mem_read(sp+4,4));trace.append(('resolve',handle,self.fp(uc,c)))
   if mode=='count-at-resolve':inject(mode,COUNT,words(0))
   if mode=='source-at-resolve':inject(mode,SOURCE_ROOT,words(SOURCES+8))
   if mode=='desc-at-resolve':inject(mode,DESC_ROOT,words(DESCS+32))
   if mode=='resolver-root':inject(mode,ROOT,words(ALTERNATE))
  def fault(uc,kind,a,size,value,user):faults.append((kind,a,size));return False
  e.hook_add(UC_HOOK_MEM_READ,access,'r');e.hook_add(UC_HOOK_MEM_WRITE,access,'w');e.hook_add(UC_HOOK_CODE,helper);e.hook_add(UC_HOOK_MEM_INVALID,fault)
  try:e.emu_start(BASE+RVA if body is None else CANDIDATE,STOP,count=100000)
  except UcError:
   if not faults:raise
  returned=not faults and e.reg_read(UC_X86_REG_EIP)==STOP;assert returned or faults,('unexplained instruction cap',c)
  if returned:
   assert e.reg_read(UC_X86_REG_ESP)==STACK+4 and e.mem_read(STACK,36)==words(STOP)+b'\x5a'*32
   assert tuple(e.reg_read(r) for r in PRESERVED)==VALUES and not e.reg_read(UC_X86_REG_EFLAGS)&0x400
   fp=self.fp(e,c);assert fp[0]==before[0] and not ((fp[1]^before[1])&0x3800) and fp[2:]==before[2:]
  else:fp=[e.reg_read(UC_X86_REG_FPCW),e.reg_read(UC_X86_REG_FPSW)&0x3f]
  memory=[]
  for low,high,perms in e.mem_regions():
   if BASE<=low<BASE+self.size or RAM<=low<END:memory.append((low,high,perms,memory_digest(e, low, high-low+1)))
  return dict(final=dict(outcome='returned' if returned else 'fault',faults=faults,memory=memory,fp=fp),accesses=trace,conversions=conversions)
 def scenarios(self):
  out=[{}]
  out += [dict(count=v) for v in [-0x80000000,-1,0,2,3,4,5,0x7fffffff]]
  out += [dict(setting=s,position0=p,handle0=h) for s,p,h in product([0,1,-1],[-1,0,1],[1,0,0x10002])]
  out += [{field:v} for field in ['disabled','initialized'] for v in [-1,0,1,2]]
  out += [dict(handle0=v) for v in [0,1,2,0x10002,0x30004,0xffff0001,0x1000001,0x7fffffff]]
  out += [dict(timer=t) for t in [db(v) for v in [0.,-0.,math.nextafter(120.,-math.inf),120.,math.nextafter(120.,math.inf),float('inf'),-float('inf')]]+[0x7ff8000000000042,0x7ff0000000000043,1,0x8000000000000001,0x0010000000000000,0x000fffffffffffff,0x7fefffffffffffff]]
  out += [dict(timer=db(120.),split=s,finish0=a,finish1=b,camera=i) for s,a,b,i in product([-1,0,1,2],[0,1],[0,1],[0,3])]
  out += [dict(timer=db(120.),finish0=1,track=t,camera=i) for t,i in [(0,0),(0,1),(0,2),(4,0),(6,2),(-1,0),(0,-1),(0x7fffffff,2),(0x80000000,0)]]
  out += [dict(leader=i) for i in [-1,1,2,0x7fffffff,0x80000000]]
  out += [{field:v} for field in ['x0','z0'] for v in [-0x80000000,-65536,-46341,-1500,-1,0,1,1500,46340,46341,65536,0x7fffffff]]
  values=[db(v) for v in [0.,-0.,.25,-.25,1.,-1.,1500.,3000.,2.**63,float('inf'),-float('inf')]]+[0x7ff8000000000042,0x7ff0000000000043,1,0x7fefffffffffffff]
  out += [{field:v} for field in ['world_x0','world_z0'] for v in values]
  out += [dict(split=1,x0=0,z0=0,world_x0=db(46341.),world_x1=db(v)) for v in [0.,1500.,3000.]]
  out += [dict(split=1,world_x1=v) for v in values]
  out += [dict(count=4,track=t) for t in range(7)]
  out += [dict(generation0=v,handle0=h) for v,h in [(0,1),(0x7fff,0x7fff),(0x8000,0x8000),(0xffff,0xffff)]]
  out += [dict(handle0=0x10000,generation1=0),dict(count=3,handle0=0x10002,handle1=0x10002,handle2=0x10002),dict(count=3,descriptor0=1,descriptor1=1,descriptor2=0)]
  out += [dict(descriptor0=v,setting=s) for v,s in product([-1,0x7fffffff,0x80000000,0x08000000],[0,1])]
  out += [dict(setting=0,position0=v) for v in [-0x80000000,0x7fffffff]]
  out += [dict(x0=x,z0=z) for x,z in [(0,0),(65536,65536),(65536,0),(0,65536),(46341,0),(0,46341),(30000,40000)]]
  out += [{field:v} for field in ['root','source_root','desc_root','pos_root'] for v in [0,END,END-8,END-4,NUMBERS]]
  out += [dict(mode=m,count=2,split=1) for m in ['root-after-first-x','root-after-second-x','desc-after-first-x','source-after-first-x','count-at-resolve','source-at-resolve','desc-at-resolve','resolver-root','track-after-volume','count-after-volume','readonly-volume']]
  out += [dict(mode=m,timer=db(120.),finish0=1,finish1=1) for m in ['split-after-read','root-after-finish','split-after-finish']]
  out += [dict(split=1,x0=0,z0=0,**coords) for coords in [dict(world_x1=db(46341.)),dict(world_z1=db(46341.)),dict(world_x0=db(46341.),world_x1=db(46341.)),dict(world_z0=db(46341.),world_z1=db(46341.))]]
  return out
 def cases(self):
  controls=[0x7f|p|(r<<10) for p,r in product([0,0x200,0x300],range(4))]
  return [dict(c,cw=cw,depth=d) for c,cw,d in product(self.scenarios(),controls,[0,2])]+[dict(cw=cw,depth=d,sticky=0x21) for cw,d in product(controls,[0,2])]
