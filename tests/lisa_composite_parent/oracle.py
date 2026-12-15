"""Whole composited parent and actual C children against the authenticated original."""
import hashlib,itertools,json,random,struct
from pathlib import Path
import pefile
from unicorn import (Uc,UcError,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE,UC_HOOK_MEM_READ,
    UC_HOOK_MEM_WRITE,UC_HOOK_MEM_INVALID,UC_HOOK_INTR,UC_MEM_WRITE,UC_PROT_ALL,UC_PROT_READ,UC_PROT_NONE)
from unicorn.x86_const import *
from table_init.contract import CANDIDATE, digest, row
from windows_tracking import load_target
from matching_core import Coff
from port_leaf_contract import bind_body
from lisa_gradient.runtime import authenticate
LABELS=(0x455a89,0x455a6c,0x455a7e,0x455a72,0,0,0,0,0x455a36,0x455a02,0x455a1e,0x455a11)
TAGS=LABELS
ROUTINES={
 'Lisa_DrawRasterCompositedTriangle':(0x4ff60,1741,'11132969f9f3d02763f89cbc46531ba739663da5e6268dfc3d6bcf1f59ba28e8'),
 'Lisa_DrawRasterWrappedUvTriangle':(0x52050,1815,'0d4ea5fc35d62641bb992d7d99ff430b22a00a60696062cb742e4f2d8890eb3d'),
 'Lisa_DrawRasterTexturedTriangle':(0x52800,1723,'2145370f6c1a5fb664b4fe5c8bd8cec7671f2daaa5e1a477913ef72043360b8d')}

CHILDREN={'Lisa_InitRasterGradients':0x64e000,'Lisa_BuildRasterPackets':0x64e200,
 'Lisa_BuildRasterLeftEdges':0x64e240,'Lisa_BuildClippedRasterPackets':0x64e270,
 'Lisa_BuildClippedRasterLeftEdges':0x64e380,'Lisa_DrawOpaqueSpanRows':0x4559a8,
 'Lisa_DrawCompositedSpanRows':0x4558c0}

FIELDS={
 'g_lisaRasterParentMinimumX':(0x63b4e0,4),'g_lisaRasterParentEdge':(0x63b4f0,32),
 'g_lisaRasterParentFrameRow':(0x63b510,4),'g_lisaRasterParentLastIndex':(0x63b514,4),
 'g_lisaRasterParentMiddleIndex':(0x63b550,4),'g_lisaRasterParentMaximumX':(0x63b554,4),
 'g_lisaRasterizerWorkspaceA':(0x63b51c,4),'g_lisaRasterizerWorkspaceB':(0x63b518,4),
 'g_lisaRasterizerDispatch':(0x63b520,48),'g_lisaRasterTriangle':(0x4ba584,48),
 'g_lisaRasterGradientState':(0x4ba5c0,20),'g_lisaRasterEdgeState':(0x4ba5d4,96),
 'g_lisaRasterClipContinuation':(0x4ba634,20),'g_lisaRasterClipContinuationRows':(0x4ba648,4),
 'g_lisaOpaqueColumnStep':(0x4ba5b4,1),'g_lisaOpaqueFractionStep':(0x4ba5b8,4),
 'g_lisaOpaqueTexturePage':(0x4ba5bc,4),'g_lisaCompositingPage':(0x4ba580,4),
 'g_lisaRasterCommandFrame':(0x49c9f0,4),'g_lisaRasterizerWidth':(0x49ca3c,4),
 'g_lisaRasterClipLeftBound':(0x49ca0c,4),'g_lisaRasterClipTopRow':(0x49ca10,4),
 'g_lisaRasterClipBottomRow':(0x49ca18,4),'g_lisaRasterClipLeftFixed':(0x49ca2c,4),
 'g_lisaRasterClipTopBound':(0x49ca30,4),'g_lisaRasterClipRightBound':(0x49ca34,4),
 'g_lisaRasterClipBottomBound':(0x49ca38,4)}

RAM,RAM_SIZE,STACK,STOP=0x1000000,0x100000,0x7000000,0x7100000

SEED=bytes(((i*37)^(i>>5)^0xa7)&255 for i in range(RAM_SIZE))

def case(kind,vertices=None,uv=None,**changes):
 row=[kind,64,64,0,0,63,63,0x10000,0x1000,0x3000,0x80000,0x90000,0x60000,0x64000,0,0,0]
 row += [v for xy in (vertices or [(512,512),(7680,2048),(2048,6912)]) for v in xy]
 row += [v for xy in (uv or [(0,0),(16000,2000),(3000,16000)]) for v in xy]
 keys={'pitch':1,'height':2,'left':3,'top':4,'right':5,'bottom':6,'frame':7,'packet':8,'uv_offset':9,
  'texture':10,'lookup':11,'workspace_a':12,'workspace_b':13,'guard':14,'readonly':15,'fault':16}
 for key,value in changes.items():row[keys[key]]=value
 assert len(row)==29
 return tuple(v&0xffffffff for v in row)

def cases():
 out=[];rng=random.Random(52800)
 for kind in range(1):
  triangles=[[(512,512),(7680,2048),(2048,6912)],[(512,512),(7680,512),(2048,6912)],
   [(512,512),(7680,6912),(2048,6912)],[(-2560,-2304),(18944,5632),(2048,20224)],
   [(543,529),(7789,2279),(2055,6931)]]
  for triangle in triangles:
   for order in itertools.permutations(triangle):out.append(case(kind,vertices=order))
  for _ in range(36):
   triangle=[(rng.randrange(-10,76)*256,(2+i*25)*256+rng.randrange(256)) for i in range(3)]
   coords=[(rng.randrange(65536),rng.randrange(65536)) for _ in range(3)]
   out.append(case(kind,vertices=triangle,uv=coords))
  for coords in [[(0,0)]*3,[(65535,65535)]*3,[(0,65535),(65535,0),(32768,32768)],
                 [(-1,-1),(-20000,3000),(4000,-16000)],
                 [(0,0),(0x7fffffff,0),(0,0)],[(0,0),(0,0x80000000),(0,0)]]:
   out.append(case(kind,uv=coords))
  if kind==1:
   for _ in range(8):out.append(case(kind,uv=[(rng.getrandbits(32),rng.getrandbits(32)) for _ in range(3)]))
  for order in itertools.permutations(triangles[3]):
   out.append(case(kind,vertices=order,left=5,top=3,right=55,bottom=57))
  for width,height in [(320,200),(640,480)]:
   triangle=[(-3*256,-2*256),((width+5)*256,19*256),(27*256,(height+3)*256)]
   for order in itertools.permutations(triangle):
    out.append(case(kind,vertices=order,pitch=width,height=height,right=width-1,bottom=height-1))
  for off in (4,8,12,16,28,32,36):out.append(case(kind,frame=0x1000+off-2*64-2))
  out += [case(kind,frame=0x3000-2*64-2),case(kind,frame=0x80000-2*64-2),
   case(kind,packet=0x1001,uv_offset=0x3001),
   case(kind,workspace_a=0x1000),case(kind,workspace_b=0x1000),
   case(kind,workspace_a=0x3000),case(kind,workspace_b=0x3000),
   case(kind,uv_offset=0x30000,guard=0x30000,fault=1),
   case(kind,packet=0x30000-8,guard=0x30000,fault=1),
   case(kind,packet=0x30000-36,guard=0x30000,fault=int(kind==0)),
   case(kind,uv=[(0,0)]*3,guard=0x80000,fault=1),
   # Constant zero UV samples seed texture byte A7h: its lookup row is9A7xx.
   case(kind,uv=[(0,0)]*3,guard=0x9a000,fault=int(kind==0)),
   case(kind,guard=0x10000,readonly=1,fault=1),
   case(kind,guard=0x60000,readonly=1,fault=1),
   case(kind,guard=0x64000,readonly=1,fault=1)]
  for triangle in [[(-10*256,2*256),(-2*256,8*256),(-3*256,27*256)],
   [(70*256,2*256),(80*256,8*256),(72*256,27*256)],
   [(2*256,-10*256),(30*256,-8*256),(8*256,-2*256)],
   [(2*256,70*256),(30*256,80*256),(8*256,72*256)],
   [(0x80000000,512),(0x7fffffff,2048),(0,6912)]]:
   out.append(case(kind,vertices=triangle,guard=0x80000))
 return out

class Session:
 def __init__(self,pe,symbols=None):
  self.cpu=Uc(UC_ARCH_X86,UC_MODE_32);self.original=symbols is None
  base=pe.OPTIONAL_HEADER.ImageBase;self.cpu.mem_map(base,(pe.OPTIONAL_HEADER.SizeOfImage+4095)&~4095)
  self.cpu.mem_write(base,pe.get_memory_mapped_image())
  for a,n in [(RAM,RAM_SIZE),(STACK,0x10000),(STOP,4096)]:self.cpu.mem_map(a,n)
  self.fields={n:a if self.original else symbols[n] for n,(a,_) in FIELDS.items()}
  self.entries=[0x400000+r if self.original else symbols[n] for n,(r,_,_) in ROUTINES.items()]
  self.cpu.hook_add(UC_HOOK_MEM_READ|UC_HOOK_MEM_WRITE,self.memory)
  self.cpu.hook_add(UC_HOOK_MEM_INVALID,self.invalid);self.cpu.hook_add(UC_HOOK_INTR,self.interrupt)
  for n,a in CHILDREN.items():
   address=a if self.original else symbols[n]
   self.cpu.hook_add(UC_HOOK_CODE,self.enter,begin=address,end=address,user_data=n)
  self.fault=None

 def enter(self,cpu,address,size,name):self.visits.append(name)
 def memory(self,cpu,access,address,size,value,context):
  if RAM<=address<RAM+RAM_SIZE or any(a<=address<a+n for a,n in FIELDS.values()):
   value=value if access==UC_MEM_WRITE else int.from_bytes(cpu.mem_read(address,size),'little')
   self.events.append(('write' if access==UC_MEM_WRITE else 'read',address,size,value&((1<<(size*8))-1)))
 def invalid(self,cpu,access,address,size,value,context):self.fault=('memory',access,address-RAM,size);return False
 def interrupt(self,cpu,number,context):assert number==0,number;self.fault=('divide',);cpu.emu_stop()

 def invoke(self,c):
  cpu=self.cpu;cpu.mem_protect(RAM,RAM_SIZE,UC_PROT_ALL);data=bytearray(SEED)
  packet=[(18,22,17)[c[0]],*c[17:23],RAM+c[9],RAM+c[10],RAM+c[11]]
  struct.pack_into('<10I',data,c[8],*packet);struct.pack_into('<6I',data,c[9],*c[23:29]);cpu.mem_write(RAM,bytes(data))
  for idx,(n,(_,size)) in enumerate(FIELDS.items()):cpu.mem_write(self.fields[n],bytes((0x5a+idx+j)&255 for j in range(size)))
  def word(n,v):cpu.mem_write(self.fields[n],struct.pack('<I',v&0xffffffff))
  for n,v in [('g_lisaRasterizerWorkspaceA',RAM+c[12]),('g_lisaRasterizerWorkspaceB',RAM+c[13]),
   ('g_lisaRasterCommandFrame',RAM+c[7]),('g_lisaRasterizerWidth',c[1]),
   ('g_lisaRasterClipLeftBound',c[3]),('g_lisaRasterClipTopRow',c[4]),('g_lisaRasterClipBottomRow',c[6]+1),
   ('g_lisaRasterClipLeftFixed',c[3]<<8),('g_lisaRasterClipTopBound',c[4]<<8),
   ('g_lisaRasterClipRightBound',(c[5]+1)<<8),('g_lisaRasterClipBottomBound',(c[6]+1)<<8)]:word(n,v)
  words=list(LABELS if self.original else TAGS)
  for j in range(4,8):words[j]=0xa5a50000+j
  cpu.mem_write(self.fields['g_lisaRasterizerDispatch'],struct.pack('<12I',*words))
  sp=STACK+0x8000;cpu.mem_write(sp,struct.pack('<2I',STOP,RAM+c[8]));cpu.reg_write(UC_X86_REG_ESP,sp)
  for r,v in [(UC_X86_REG_EBX,0x27182818),(UC_X86_REG_ESI,0x31415926),(UC_X86_REG_EDI,0x11223344),
   (UC_X86_REG_EBP,0xabcdef01),(UC_X86_REG_EAX,0x12345678),(UC_X86_REG_ECX,0x76543210),(UC_X86_REG_EDX,0x87654321)]:cpu.reg_write(r,v)
  cpu.reg_write(UC_X86_REG_EFLAGS,0x202)
  cpu.reg_write(UC_X86_REG_FPCW,0x37f);cpu.reg_write(UC_X86_REG_FPTAG,0xffff)
  if c[14]:cpu.mem_protect(RAM+c[14],4096,UC_PROT_READ if c[15] else UC_PROT_NONE)
  self.events=[];self.visits=[];self.fault=None
  try:cpu.emu_start(self.entries[c[0]],STOP,count=20000000)
  except UcError:assert self.fault is not None,'Unexpected instruction/import error'
  if self.fault is None:
   assert cpu.reg_read(UC_X86_REG_EIP)==STOP and cpu.reg_read(UC_X86_REG_ESP)==sp+4,(
    'Incomplete execution',self.original,c[:17],hex(cpu.reg_read(UC_X86_REG_EIP)),hex(cpu.reg_read(UC_X86_REG_ESP)))
   assert [cpu.reg_read(r) for r in (UC_X86_REG_EBX,UC_X86_REG_ESI,UC_X86_REG_EDI,UC_X86_REG_EBP)]==[0x27182818,0x31415926,0x11223344,0xabcdef01]
  assert not cpu.reg_read(UC_X86_REG_EFLAGS)&0x400
  assert cpu.reg_read(UC_X86_REG_FPCW)==0x37f and cpu.reg_read(UC_X86_REG_FPTAG)==0xffff
  state=[]
  for n,(_,size) in FIELDS.items():
   raw=bytes(cpu.mem_read(self.fields[n],size))
   if n=='g_lisaRasterizerDispatch':
    mapping={a:t for a,t in zip(LABELS,TAGS) if a};raw=struct.pack('<12I',*(mapping.get(w,w) for w in struct.unpack('<12I',raw))) if self.original else raw
   state.append(raw)
  return self.fault,bytes(cpu.mem_read(RAM,RAM_SIZE)),tuple(state),tuple(self.events),tuple(self.visits)


class Oracle:
 def __init__(self,root,manifest):
  self.target,raw=load_target(root);self.pe=pefile.PE(data=raw)
  assert digest(self.pe.get_data(0x4ff60,1741))==ROUTINES['Lisa_DrawRasterCompositedTriangle'][2]
  build=json.loads(manifest.read_bytes());item=build['objects']['decomp/src/lisa3d.c']
  assert item['exit_code']==0 and '/TC' in item['command']
  raw=(root/item['object']).read_bytes();assert digest(raw)==item['sha256']
  owner=Coff(raw);self.functions={};self.addresses={'_Lisa_DrawRasterCompositedTriangle':CANDIDATE}
  pending=['_Lisa_DrawRasterCompositedTriangle'];self.globals={};self.runtime=authenticate(root)
  while pending:
   name=pending.pop();code,refs=owner.function(name);self.functions[name]=(code,refs)
   for _,target,kind in refs:
    if kind==6:self.globals[target]=None
    else:
     assert kind==20
     if target not in self.addresses:
      self.addresses[target]=0x700000+len(self.addresses)*4096
      if target not in self.runtime:pending.append(target)
  config=json.loads((root/'decomp/matching.json').read_bytes())['global_symbols']
  for name in self.globals:self.globals[name]=config[name]['va']
  _code,refs=self.functions['_Lisa_DrawRasterCompositedTriangle']
  self.targets={name:self.addresses[name] for _,name,kind in refs if kind==20}
  self.data_targets={name:self.globals[name] for _,name,kind in refs if kind==6}
  assert len(self.targets)==6
  self.sessions={};self.original=Session(self.pe)

 def session(self,body):
  key=digest(body)
  if key not in self.sessions:
   symbols={**{n:a for n,(a,_) in FIELDS.items()},
       **{n:self.addresses.get('_'+n,a) for n,a in CHILDREN.items()},
       **{n:self.addresses.get('_'+n,0x400000+v[0]) for n,v in ROUTINES.items()}}
   session=Session(self.pe,symbols);session.cpu.mem_map(0x700000,0x50000)
   for name,(code,refs) in self.functions.items():
    calls={t:self.addresses[t] for _,t,k in refs if k==20}
    data={t:self.globals[t] for _,t,k in refs if k==6}
    session.cpu.mem_write(self.addresses[name],bind_body((code,refs),self.addresses[name],calls,data))
   for name,(_member,code) in self.runtime.items():
    if name in self.addresses:session.cpu.mem_write(self.addresses[name],code)
   session.cpu.mem_write(CANDIDATE,body);self.sessions[key]=session
  return self.sessions[key]

 @staticmethod
 def summarize(outcome):
  fault,memory,state,accesses,visits=outcome
  trace=hashlib.sha256()
  for operation,address,size,value in accesses:
   trace.update(struct.pack('<BII',operation=='write',address,size))
   trace.update(value.to_bytes(size,'little'))
  return dict(final=dict(fault=fault,memory=digest(memory),state=[digest(s) for s in state],visits=visits),
              accesses=dict(count=len(accesses),sha256=trace.hexdigest()))

 def compare(self,bodies):
  result=[]
  for i,c in enumerate(cases()):
   assert c[0]==0
   original=self.original.invoke(c)
   variants={n:self.session(b).invoke(c) for n,b in bodies.items()}
   record=row(str(i)+':'+str(c),self.summarize(original),{n:self.summarize(v) for n,v in variants.items()})
   for name,outcome in variants.items():
    # Compare complete bytes/tuples before retaining compact, deterministic proofs.
    full_final=(original[0],original[1],original[2],original[4])==(outcome[0],outcome[1],outcome[2],outcome[4])
    full_trace=original[3]==outcome[3]
    comparison=record['comparisons'][name]
    assert comparison['final_equal']==full_final,(i,name,'final summary')
    assert comparison['ordered_writes_equal']==full_trace,(i,name,'trace summary')
    comparison['first_access_difference']=next(((j,a,b) for j,(a,b) in
        enumerate(itertools.zip_longest(original[3],outcome[3])) if a!=b),None)
   result.append(record)
  return result
