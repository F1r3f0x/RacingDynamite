"""Complete triangle parents with original executed helpers and test-only ABI adapters."""
SPECS = {'Gfx_RasterizeClippedTriangle': (4575600,
                                  1569,
                                  'd1d8d33f6f947f949ae7160d07da0fcc3e66d4a67168ad30c5eb80fa62f175f7',
                                  {'_g_spriteWorkspaceBBuffer0': 5351896,
                                   '_g_spriteWorkspaceBBuffer1': 5351900,
                                   '_g_spriteWorkspaceBBuffer2': 5351904,
                                   '_g_triangleClippedPacket': 5351936,
                                   '_g_triangleRasterCursor': 5351888,
                                   '_g_triangleRasterMaximumX': 5351928,
                                   '_g_triangleRasterMinimumX': 5351892,
                                   '_g_triangleRasterTexture': 5351876,
                                   '_g_triangleTextureGradients': 4959652,
                                   '_g_triangleVertices': 4959604,
                                   '_g_triangleViewportState': 6550192},
                                  ['_Gfx_BuildClippedCorrectedTriangleEdge',
                                   '_Gfx_BuildClippedRawTriangleEdge',
                                   '_Gfx_ComputeTriangleEdgeSlope',
                                   '_Gfx_ComputeTriangleGradients',
                                   '_Gfx_DrawClippedTriangleSpan',
                                   '_Gfx_DrawTriangleSpan',
                                   '_Gfx_SetTriangleSpanState']),
 'Gfx_RasterizeTexturedTriangle': (4573776,
                                   1813,
                                   '4458bb7690590a3289e6ce7d99b3a80338382fe2afc3b67a25891b2af0e5f8bf',
                                   {'_g_spriteWorkspaceBBuffer0': 5351896,
                                    '_g_spriteWorkspaceBBuffer1': 5351900,
                                    '_g_spriteWorkspaceBBuffer2': 5351904,
                                    '_g_triangleOrdinaryPacket': 5351840,
                                    '_g_triangleRasterCursor': 5351888,
                                    '_g_triangleRasterMaximumX': 5351928,
                                    '_g_triangleRasterMinimumX': 5351892,
                                    '_g_triangleRasterTexture': 5351876,
                                    '_g_triangleTextureGradients': 4959652,
                                    '_g_triangleVertices': 4959604,
                                    '_g_triangleViewportFramebuffer': 6550228,
                                    '_g_triangleViewportState': 6550192},
                                   ['_Gfx_BuildCorrectedTriangleEdge',
                                    '_Gfx_BuildRawTriangleEdge',
                                    '_Gfx_ComputeTriangleEdgeSlope',
                                    '_Gfx_ComputeTriangleGradients',
                                    '_Gfx_DrawTriangleSpan',
                                    '_Gfx_RasterizeClippedTriangle',
                                    '_Gfx_SetTriangleSpanState']),
 'Gfx_RasterizeWorkspaceAClippedTriangle': (4579248,
                                            1561,
                                            '739bf60339f6915a8460f79fdaeb474af0426aab014e2b386bd74c2e37ac433e',
                                            {'_g_spriteWorkspaceABuffer0': 5352028,
                                             '_g_spriteWorkspaceABuffer1': 5352032,
                                             '_g_spriteWorkspaceABuffer2': 5352036,
                                             '_g_triangleTextureGradients': 4959652,
                                             '_g_triangleVertices': 4959604,
                                             '_g_triangleViewportState': 6550192,
                                             '_g_triangleWorkspaceAClippedPacket': 5352064,
                                             '_g_triangleWorkspaceARasterCursor': 5352020,
                                             '_g_triangleWorkspaceARasterMaximumX': 5352056,
                                             '_g_triangleWorkspaceARasterMinimumX': 5352024,
                                             '_g_triangleWorkspaceARasterTexture': 5352008},
                                            ['_Gfx_BuildClippedCorrectedTriangleEdge',
                                             '_Gfx_BuildClippedRawTriangleEdge',
                                             '_Gfx_ComputeTriangleGradients',
                                             '_Gfx_ComputeWorkspaceATriangleSlope',
                                             '_Gfx_DrawWorkspaceAClippedTriangleSpan',
                                             '_Gfx_DrawWorkspaceATriangleSpan',
                                             '_Gfx_SetWorkspaceATriangleSpanState']),
 'Gfx_RasterizeWorkspaceATriangle': (4577440,
                                     1805,
                                     '78d4b4b04194828bc6b6683a6890568822a230369f947edda82cb6222c4640c4',
                                     {'_g_spriteWorkspaceABuffer0': 5352028,
                                      '_g_spriteWorkspaceABuffer1': 5352032,
                                      '_g_spriteWorkspaceABuffer2': 5352036,
                                      '_g_triangleTextureGradients': 4959652,
                                      '_g_triangleVertices': 4959604,
                                      '_g_triangleViewportFramebuffer': 6550228,
                                      '_g_triangleViewportState': 6550192,
                                      '_g_triangleWorkspaceAOrdinaryPacket': 5351976,
                                      '_g_triangleWorkspaceARasterCursor': 5352020,
                                      '_g_triangleWorkspaceARasterMaximumX': 5352056,
                                      '_g_triangleWorkspaceARasterMinimumX': 5352024,
                                      '_g_triangleWorkspaceARasterTexture': 5352008},
                                     ['_Gfx_BuildCorrectedTriangleEdge',
                                      '_Gfx_BuildRawTriangleEdge',
                                      '_Gfx_ComputeTriangleGradients',
                                      '_Gfx_ComputeWorkspaceATriangleSlope',
                                      '_Gfx_DrawWorkspaceATriangleSpan',
                                      '_Gfx_RasterizeWorkspaceAClippedTriangle',
                                      '_Gfx_SetWorkspaceATriangleSpanState'])}
HELPERS = {'_Gfx_BuildClippedCorrectedTriangleEdge': (6614944,
                                            2,
                                            282,
                                            'e10f563c0f702038ca423f24d915feeb909d74f16dad34b9eba4581dbe78209c'),
 '_Gfx_BuildClippedRawTriangleEdge': (6615232,
                                      2,
                                      282,
                                      '481a1b8d63fbc07baff6bb008b9916fe07f4e5f7cc1c5a0cb7808e4f7c08fbb2'),
 '_Gfx_BuildCorrectedTriangleEdge': (6614016,
                                     2,
                                     59,
                                     '3d7cf4d9c890809aee52eff06fe958abf5987150fee36ea62311c57118177390'),
 '_Gfx_BuildRawTriangleEdge': (6614080,
                               2,
                               59,
                               '31d786c6ae0152819d172f452e335972f98e2cf739cfc0821da8743c0ca791d3'),
 '_Gfx_ComputeTriangleEdgeSlope': (4577184,
                                   4,
                                   53,
                                   'fee5ce3932998c6905816c67a42acfbc80612edfa7abc7d724cc90fec87f3bb2'),
 '_Gfx_ComputeTriangleGradients': (6613632,
                                   0,
                                   380,
                                   '83c0abc6600657871b1ca05baeb39fc3977b6e154ebcfe7578ce339495cfb7aa'),
 '_Gfx_ComputeWorkspaceATriangleSlope': (4580816,
                                         4,
                                         53,
                                         '3a5ff8a33d3695a02677653fd016253eea225ac790ae027f3de712cf1f890890'),
 '_Gfx_DrawClippedTriangleSpan': (4573648,
                                  4,
                                  28,
                                  'fa88078708ae1fc6bd627bf2fd66459e95f5595bcc828ec82e108d4d7b2bf31e'),
 '_Gfx_DrawTriangleSpan': (4573616,
                           5,
                           32,
                           'e3dbc55544ab3db0f77135a83fac72ff4ba1293984655e31b72723eb1be5bf0d'),
 '_Gfx_DrawWorkspaceAClippedTriangleSpan': (4577312,
                                            4,
                                            28,
                                            '2b8f4fe6957fecf632ed99781d89d42316878a56a1fe65fed6c8cf20b81c1613'),
 '_Gfx_DrawWorkspaceATriangleSpan': (4577280,
                                     5,
                                     32,
                                     '9417fc7bfab5bfc310affbac2cb9e0f47ec3e6ebd52cb9a218d3873467d746a6'),
 '_Gfx_RasterizeClippedTriangle': (4575600,
                                   1,
                                   1569,
                                   'd1d8d33f6f947f949ae7160d07da0fcc3e66d4a67168ad30c5eb80fa62f175f7'),
 '_Gfx_RasterizeWorkspaceAClippedTriangle': (4579248,
                                             1,
                                             1561,
                                             '739bf60339f6915a8460f79fdaeb474af0426aab014e2b386bd74c2e37ac433e'),
 '_Gfx_SetTriangleSpanState': (4573584,
                               4,
                               24,
                               'bc5e0b937897780cefd8d87d3b95fff67e75ef98d1a91d60e0d2ceb368f0b9b8'),
 '_Gfx_SetWorkspaceATriangleSpanState': (4577248,
                                         3,
                                         20,
                                         'b44a68c97f162d2529a4c675b0b063d311c240ea0f7fee2b016b3b3edc667cd2')}
from hashlib import sha256
from itertools import permutations
from random import Random
import struct
import pefile
from unicorn import Uc,UcError,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE,UC_HOOK_INTR,UC_HOOK_MEM_INVALID,UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE,UC_PROT_READ
from unicorn.x86_const import UC_X86_REG_EIP,UC_X86_REG_ESP,UC_X86_REG_EFLAGS
from table_init.contract import BASE,STACK,STOP,CANDIDATE,PRESERVED,VALUES,digest,row,words
from windows_tracking import load_target
AREA,END,INPUT,FRAME,TEXTURE,LOOKUP=0x760000,0x870000,0x790000,0x780000,0x760000,0x770000
VERTICES,VIEWPORT=0x4bad74,0x63f2b0
BRIDGE=0x750000

class Oracle:
 def __init__(self,root,name):
  from raster_gradients.original_pixels import verify
  verify(root)
  self.name=name;self.entry,size,expected,self.data_targets,calls=SPECS[name]
  self.targets={name:BRIDGE+i*128 for i,name in enumerate(calls)}
  self.target,raw=load_target(root);pe=pefile.PE(data=raw)
  assert digest(pe.get_data(self.entry-BASE,size))==expected
  for name,(address,args,extent,expected) in HELPERS.items():
   assert digest(pe.get_data(address-BASE,extent))==expected
  name=self.name
  if 'Clipped' in name:
   caller='Gfx_RasterizeWorkspaceATriangle' if 'WorkspaceA' in name else 'Gfx_RasterizeTexturedTriangle'
   caller_address,caller_size,caller_sha,_,_=SPECS[caller];expected_calls=4
  elif 'WorkspaceA' in name:
   caller_address,caller_size,caller_sha,expected_calls=0x4572c0,173,'a116b31c386c034e36c50180e8d4bf76dcde6d08064b825d0c5880373880e8de',1
  else:
   caller_address,caller_size,caller_sha,expected_calls=0x468c70,631,'c239f5eb8a12e6b59eb775b316f45e4d8c37ad81f2c0b66910cda5033f8f96b2',2
  caller_code=pe.get_data(caller_address-BASE,caller_size)
  assert digest(caller_code)==caller_sha
  self.original_calls=[caller_address+i for i in range(caller_size-4) if caller_code[i]==0xe8
      and caller_address+i+5+struct.unpack_from('<i',caller_code,i+1)[0]==self.entry]
  assert len(self.original_calls)==expected_calls
  self.image=pe.get_memory_mapped_image();self.size=pe.OPTIONAL_HEADER.SizeOfImage
  for address,size in ((0x51a9a0,32),(0x51aa00,32),(0x51aa28,32),(0x51aa80,32),
                       (0x51a9c4,4),(0x51a9d0,12),(0x51a9f8,4),
                       (0x51aa48,4),(0x51aa54,12),(0x51aa78,4)):
   assert self.image[address-BASE:address-BASE+size]==bytes(size)
  self.workspace='WorkspaceA' in self.name;self.clipped='Clipped' in self.name
  self.outer=0x45d8a0 if self.workspace else 0x45ca50
  self.child=0x45dfb0 if self.workspace else 0x45d170
  self.cursor=0x51aa54 if self.workspace else 0x51a9d0

 def capture(self,body,case):
  e=Uc(UC_ARCH_X86,UC_MODE_32);e.mem_map(BASE,self.size);e.mem_write(BASE,self.image)
  e.mem_map(AREA,END-AREA);e.mem_write(AREA,b'\x9a'*(END-AREA))
  e.mem_map(0x900000,0x10000)
  def invoke(address,args):
   e.mem_write(STACK,words(STOP,*args));e.reg_write(UC_X86_REG_ESP,STACK);e.reg_write(UC_X86_REG_EFLAGS,0x202)
   e.emu_start(address,STOP,count=1000000);assert e.reg_read(UC_X86_REG_EIP)==STOP
  invoke(0x456f60,(FRAME,64,64,64,8))
  if 'viewport' in case:e.mem_write(VIEWPORT,words(*case['viewport']))
  for base in (0x51a9d8,0x51aa5c):e.mem_write(base,words(0x800000,0x810000,0x820000))
  for pointer in (0x800000,0x810000,0x820000):e.mem_write(pointer,b'\xaf'*8408)
  e.mem_write(TEXTURE,bytes((i*7+(i>>8)*13)&255 for i in range(65536)))
  e.mem_write(LOOKUP,bytes(((i>>8)+(i&255)*3)&255 for i in range(65536)))
  e.mem_write(FRAME,bytes((i*5+11)&255 for i in range(4096)))
  coords=case.get('coords',(2048,2048,10240,5120,4096,12288))
  uv=case.get('uv',(0,0,65536,0,0,65536))
  pointer=case.get('input',INPUT)
  if pointer and pointer!=END-52:
   e.mem_write(pointer,words(0,*coords,*uv,case.get('texture',TEXTURE),case.get('lookup',LOOKUP)))
  elif pointer==END-52:e.mem_write(pointer,words(0,*coords,*uv))
  if self.clipped:
   # Use the real outer parent's preparation, stopping before the first child
   # or gradient entry. No rendering helper is modeled.
   def prepared(uc,_pc,_size,_data):uc.emu_stop()
   hooks=[e.hook_add(UC_HOOK_CODE,prepared,begin=a,end=a) for a in (self.child,0x64ea80)]
   e.mem_write(STACK,words(STOP,pointer));e.reg_write(UC_X86_REG_ESP,STACK)
   e.emu_start(self.outer,STOP,count=1000000)
   assert e.reg_read(UC_X86_REG_EIP) in (self.child,0x64ea80)
   for h in hooks:e.hook_del(h)
  if body is not None:
   e.mem_map(CANDIDATE,0x20000);e.mem_write(CANDIDATE,body)
   for name,address in self.targets.items():
    target,args,_,_=HELPERS[name]
    code=bytearray(b'\x53\x56\x57\x55')
    if 'Build' in name:
     code+=b'\x8b\x74\x24\x14\x8b\x5c\x24\x18'
     pushed=0
    else:
     for _ in range(args):code+=bytes((0xff,0x74,0x24,20+(args-1)*4))
     pushed=args*4
    code+=b'\xe8'+words(target-(address+len(code)+5))
    if pushed:code+=bytes((0x83,0xc4,pushed))
    code+=b'\x5d\x5f\x5e\x5b\xc3';e.mem_write(address,bytes(code))
  if case.get('readonly'):e.mem_protect(FRAME,4096,UC_PROT_READ)
  e.mem_write(STACK,words(STOP,pointer));e.reg_write(UC_X86_REG_ESP,STACK);e.reg_write(UC_X86_REG_EFLAGS,0x202)
  for reg,value in zip(PRESERVED,VALUES):e.reg_write(reg,value)
  trace=sha256();events=[];access_count=0;faults=[];interrupts=[];bounded=False
  callbacks=[]
  def callback(uc,_pc,_size,_data):
   if callbacks:return
   mode=case['callback'];callbacks.append(mode)
   slot=0x51aa5c if self.workspace else 0x51a9d8
   if mode=='gradient':
    uc.mem_write(pointer+56,words(LOOKUP+256))
    uc.mem_write(0x51aa48 if self.workspace else 0x51a9c4,words(TEXTURE+256))
   elif mode=='cursor':
    uc.mem_write(self.cursor,words(FRAME+128));uc.mem_write(VIEWPORT+24,words(63))
   elif mode=='header':
    uc.mem_write(0x800004,words(0));uc.mem_write(0x820004,words(0))
   elif mode=='slot':
    uc.mem_write(0x830000,words(0,64)+words(0,0,50)*64)
    uc.mem_write(slot+4,words(0x830000))
   else:raise AssertionError(mode)
  if 'callback' in case:
   helper='_Gfx_ComputeTriangleGradients' if case['callback']=='gradient' else ('_Gfx_DrawWorkspaceATriangleSpan' if self.workspace else '_Gfx_DrawTriangleSpan')
   address,_,extent,_=HELPERS[helper]
   assert self.image[address-BASE+extent-1]==0xc3
   e.hook_add(UC_HOOK_CODE,callback,begin=address+extent-1,end=address+extent-1)
  def access(uc,_kind,address,size,value,op):
   nonlocal access_count,bounded
   if 0x900000<=address<0x910000 or CANDIDATE<=address<AREA:return
   if op=='read':value=int.from_bytes(uc.mem_read(address,size),'little')
   value&=(1<<(size*8))-1;event=(op,address,size,value)
   trace.update(struct.pack('<BIIQ',op=='write',address,size,value));access_count+=1
   if len(events)<getattr(self,'trace_limit',64):events.append(event)
   if access_count>=100000:bounded=True;uc.emu_stop()
  def fault(_uc,kind,address,size,_value,_data):faults.append((kind,address,size));return False
  def interrupt(uc,number,_data):interrupts.append(number);uc.emu_stop()
  e.hook_add(UC_HOOK_MEM_READ,access,'read');e.hook_add(UC_HOOK_MEM_WRITE,access,'write')
  e.hook_add(UC_HOOK_MEM_INVALID,fault);e.hook_add(UC_HOOK_INTR,interrupt)
  try:e.emu_start(self.entry if body is None else CANDIDATE,STOP,count=2000000)
  except UcError:
   if not faults:raise
  returned=e.reg_read(UC_X86_REG_EIP)==STOP
  if returned:
   assert e.reg_read(UC_X86_REG_ESP)==STACK+4
   assert tuple(e.reg_read(reg) for reg in PRESERVED)==VALUES
   assert not e.reg_read(UC_X86_REG_EFLAGS)&0x400
   assert e.mem_read(STACK,8)==words(STOP,pointer)
  else:assert faults or interrupts or bounded
  return dict(final=dict(returned=returned,faults=faults,interrupts=interrupts,bounded=bounded,
                 callbacks=callbacks,contents=[digest(e.mem_read(a,s)) for a,s in ((BASE,self.size),(AREA,END-AREA))]),
              accesses=[('ordered-memory',access_count,trace.hexdigest()),*events])

 def cases(self):
  base=((2048,2048),(10240,5120),(4096,12288))
  cases=[{},dict(coords=(-4096,2048,4096,5120,-2048,12288)),dict(coords=(12288,2048,20480,5120,14336,12288))]
  cases.extend(dict(coords=sum(order,())) for order in permutations(base))
  for coords in ((0,0,8192,0,4096,8192),(0,0,8192,8192,0,8192),
                 (0,0,0,0,0,0),(0,0,4096,4096,8192,8192),
                 (256,256,511,511,767,767),(2049,2047,10241,5119,4097,12287),
                 (-256,2048,0,5120,256,12288),(16128,2048,16384,5120,16640,12288)):
   cases.append(dict(coords=coords))
  for axis in (0,1):
   for shift in (-16384,-2048,0,2048,16384,0x7fffffff,-0x80000000):
    coords=list(sum(base,()))
    for i in range(axis,6,2):coords[i]=(coords[i]+shift)&0xffffffff
    cases.append(dict(coords=tuple(coords)))
  for uv in ((0,)*6,(1,255,256,65535,65536,0xffffffff),
             (0x7fffffff,0x80000000,0xffffffff,0,65536,0x7fffffff)):
   cases.append(dict(uv=uv))
  cases.extend((dict(texture=0),dict(lookup=0),dict(readonly=True),
                dict(input=FRAME),dict(input=VERTICES),dict(input=VERTICES-4),
                dict(texture=FRAME),dict(lookup=FRAME)))
  if not self.clipped:cases.extend((dict(input=0),dict(input=END-52)))
  cases.extend(dict(callback=mode) for mode in ('gradient','cursor','header','slot'))
  rng=Random(self.entry)
  for i in range(32):
   cases.append(dict(coords=tuple(rng.randrange(-8*256,72*256) for _ in range(6)),
                     uv=tuple(rng.getrandbits(32) for _ in range(6))))
  for i in range(32):
   cases.append(dict(coords=tuple(rng.randrange(-8*256,72*256) for _ in range(6)),
                     uv=tuple(rng.randrange(65537) for _ in range(6))))
  return cases

 def compare(self,bodies):
  return [row(str(i)+':'+str(c),self.capture(None,c),{n:self.capture(b,c) for n,b in bodies.items()}) for i,c in enumerate(self.cases())]
