"""Complete command producer: packet values, shared-access order, aliases and first faults."""
import itertools,struct
from unicorn import UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE,UcError,UC_PROT_READ
from unicorn.x86_const import UC_X86_REG_EAX
from table_init.contract import OriginalImage,CANDIDATE,execute,words,digest
ENTRY,STATE,DATA,END=0x410440,0x4c4c50,0x710000,0x730000
FRAME,SOURCE,COORD,POINT,ALT_POINT,LIST,PACKET,LI02,LI03,ALT_LI03=[DATA+n for n in (0x100,0x1000,0x3000,0x4000,0x5000,0x6000,0x8000,0xe000,0x10000,0x12000)]
PUBLIC={'_g_menuModelChunkTable':STATE,'_g_menuModelBufferSecondary':STATE+16,
 '_g_menuModelBufferPrimary':STATE+12,'_g_menuModelBufferAuxiliary':STATE+92,
 '_g_menuModelChunkLi02Table':STATE+20,'_g_menuModelChunkLi03Table':STATE+8,'_g_menuModelSprites':STATE+24}
class Oracle(OriginalImage):
 def __init__(self,root):
  super().__init__(root,ENTRY,1241,'c692d7916a5e2ce0fe7effbd3f5789aad422e441904264194e2ba3fbf70c1c10',0x40c740,0x40c79f,207,'6a7d4791be036b83c5ea37f96059febd069862cecb8012435a9aefe4e972ab6a')
  assert self.target['sha256'].lower()=='7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782'
 def observe(self,code,c):
  frame_index=c.get('frame_index',0);e=self.mapped((frame_index,),code);e.mem_map(DATA,END-DATA);e.mem_write(DATA,b'\xa5'*(END-DATA))
  e.mem_write(STATE,words(FRAME,0,LI03,LIST,POINT,LI02,*range(0xabc00000,0xabc00010),0,PACKET))
  indices=c.get('indices',[0,1,2]);a,b,d=indices; tex=c.get('texture_index',0);sprite=c.get('sprite_index',4)
  def payload(op):
   return {7:struct.pack('<hHHh',tex,0x8000,0xffff,a),11:struct.pack('<hhB',a,b,53),13:bytes(7),15:struct.pack('<hhhB',a,b,d,77),17:struct.pack('<hhhh',a,b,d,tex),18:struct.pack('<hhhhB',a,b,d,tex,sprite),19:struct.pack('<hhhBB',a,b,d,43,sprite)}.get(op,b'')
  stream=b''
  for op,count in c.get('groups',[(c.get('op',11),c.get('count',1))]):
   stream+=b'\xff' if op==255 else bytes((op,count))+payload(op)*count
  stream+=b'\xff';e.mem_write(SOURCE,stream)
  coords=c.get('coordinates',[-32768,32767,-7,10,3,7,1,2]);e.mem_write(COORD,struct.pack('<'+'h'*len(coords),*coords))
  e.mem_write(ALT_POINT,words(*([0x11223344,0x55667788]*8)))
  for i in range(-4,36):e.mem_write(LI02+i*28,words(*(0x10000000+i*16+j for j in range(7))))
  for i in range(-4,12):e.mem_write(POINT+i*8,words(0x11110000+i,0x22220000+i))
  pointers=dict(table=FRAME,source=SOURCE,coordinates=COORD,points=POINT,list=LIST,packet=PACKET,li02=LI02,li03=LI03)
  pointers.update(c.get('pointers',{}));p=pointers
  e.mem_write(STATE,words(p['table']));e.mem_write(STATE+8,words(p['li03'],p['list'],p['points'],p['li02']));e.mem_write(STATE+92,words(p['packet']))
  # Wraparound and negative frame indices use an independently readable row.
  row=(p['table']+(frame_index&0xffffffff)*12)&0xffffffff
  if DATA<=row<END-12:e.mem_write(row,words(p['source'],p['coordinates'],c.get('pairs',4)))
  for address,raw in c.get('overrides',[]):e.mem_write(address,bytes.fromhex(raw))
  for page in c.get('readonly',[]):e.mem_protect(page,4096,UC_PROT_READ)
  accesses=[];fired=set();faults=[]
  def access(uc,kind,address,width,value,operation):
   key=c.get('intervention')
   effects={'quad-before-index':('read',SOURCE+2,STATE+8,ALT_LI03),'point-before-index':('read',SOURCE+2,STATE+16,ALT_POINT),'point-after-x':('write',PACKET+4,STATE+16,ALT_POINT),'texture-after-uv':('write',PACKET+28,STATE+20,LI02+28),'list-after-terminator':('write',LIST+4,STATE+12,LIST+0x100)}
   # Write hooks are before the store. The following read observes effects scheduled by a write.
   if 'pending' in fired:
    _,_,cell,replacement=effects[key];uc.mem_write(cell,words(replacement));accesses.append(['external-effect',cell,4,replacement]);fired.remove('pending')
   if key and key not in fired:
    op,at,cell,replacement=effects[key]
    if operation==op and address==at:
     fired.add(key)
     if operation=='write':fired.add('pending')
     else:uc.mem_write(cell,words(replacement));accesses.append(['external-effect',cell,4,replacement])
   if operation=='read':
    try:value=int.from_bytes(uc.mem_read(address,width),'little')
    except UcError:value=None
   else:value&=(1<<(width*8))-1
   accesses.append([operation,address,width,value])
  for start,end in ((STATE,STATE+95),(DATA,END-1)):
   e.hook_add(UC_HOOK_MEM_READ,access,'read',begin=start,end=end);e.hook_add(UC_HOOK_MEM_WRITE,access,'write',begin=start,end=end)
  faults=execute(e,ENTRY if code is None else CANDIDATE,(frame_index,))
  return dict(final=dict(result=e.reg_read(UC_X86_REG_EAX) if not faults else None,faults=faults,state=digest(e.mem_read(STATE,96)),data=digest(e.mem_read(DATA,END-DATA))),accesses=accesses)
 def cases(self):
  cases=[dict(op=op,count=count,pairs=pairs) for op,count,pairs in itertools.product((7,11,13,15,17,18,19,0,8,12,14,20,255),(0,1,2),(0,4))]
  cases += [dict(op=op,count=255) for op in (7,11,13,15,17,18,19)]
  cases += [dict(op=op,indices=indices,texture_index=tex,sprite_index=sprite) for op,indices,tex,sprite in itertools.product((7,11,15,17,18,19),([-1,0,1],[-32768,32767,-1]),(-1,0,1),(0,15,16,255))]
  cases += [dict(groups=[(7,1),(13,2),(11,2),(15,1),(17,1),(18,1),(19,1)]),dict(groups=[(11,1),(0,0)]),dict(groups=[(13,255),(255,0)])]
  cases += [dict(op=11,pairs=n) for n in (0x40000000,0x7fffffff,0x80000000,0x80000001,0xffffffff)]
  cases += [dict(frame_index=n,pointers={'table':(FRAME-(n&0xffffffff)*12)&0xffffffff}) for n in (-1,1,0x40000000,0x7fffffff,-0x80000000)]
  cases += [dict(op=op,intervention=key) for op,key in [(7,'quad-before-index'),(11,'point-before-index'),(11,'point-after-x'),(17,'texture-after-uv'),(11,'list-after-terminator')]]
  cases += [dict(pointers={name:value},op=op) for name,op in [('table',11),('source',11),('coordinates',11),('points',11),('list',11),('packet',11),('li02',17)] for value in (0,END,END-1)]
  cases += [dict(op=11,readonly=[page]) for page in (POINT,LIST,PACKET)]
  cases += [dict(op=op,pairs=0,pointers={'packet':POINT}) for op in (7,11,15,17,18,19)]
  cases += [dict(op=op,pointers={'list':SOURCE}) for op in (7,11,15,17,18,19)]
  cases += [dict(op=op,pointers={'points':COORD}) for op in (7,11,15,17,18,19)]
  cases += [dict(op=11,pointers={name:at}) for name,at in (('points',STATE),('list',STATE+12),('packet',STATE),('packet',STATE+16))]
  return cases


def linked_body(raw):
 from matching_core import Coff
 from port_leaf_contract import bind_body
 coff=Coff(raw);symbol='_Menu_BuildScriptFrameCommands'
 return bind_body(coff.function(symbol),CANDIDATE,{},dict(PUBLIC,**coff.code_labels(symbol,CANDIDATE)))
