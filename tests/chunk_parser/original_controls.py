"""Independent original-only checks for selected parser behavior facts."""
from collections import Counter
import json,math,struct

def check(case,observation):
 from oracle import INPUT,POINT_PARAMS,SECONDARY,STORAGE
 o=json.loads(json.dumps(observation));out=Counter();out[o['final']['outcome']]+=1
 if o['final']['outcome']!='returned':return out
 packet=bytes.fromhex(case['input']);tag,length=struct.unpack_from('<HI',packet)
 assert o['final']['head']==0 and o['final']['cursor']==(INPUT+length)&0xffffffff
 out['complete_chunk_pop_and_declared_end']+=1
 if tag!=0x1000:
  assert o['final']['resources']==o['final']['appends']==0;out['wrong_root_still_leaves']+=1;return out
 def children(data):
  at=0;result=[]
  while at+6<=len(data):
   tag,n=struct.unpack_from('<HI',data,at)
   if n<6 or at+n>len(data):return result
   result.append((tag,data[at+6:at+n]));at+=n
  return result
 root=children(packet[6:]);points=[];secondary=[];polygon_payloads=[]
 for group,data in root:
  if group==0x4000:
   for item,payload in children(data):
    if item==0x4200:points.append(children(payload))
    elif item==0x4100:polygon_payloads.extend(v for t,v in children(payload) if t==0x4140)
  elif group==0x5000:secondary.extend(children(v) for t,v in children(data) if t==0x5100)
 if points:
  expected_channels=[0x3f000001,0x3f000002,0x3f000003];expected_value=0x3f000007;bounds=None
  for item in points:
   bounds=[0x7f7fffff,0x7f7fffff]
   for t,p in item:
    if t==0x4220:expected_value,=struct.unpack('<I',p[:4])
    elif t==0x4230:bounds=list(struct.unpack('<2I',p[:8]))
    elif t==0x8002:
     values=struct.unpack('<3f',p[:12]);expected_channels=[]
     for v in values:
      x=v*255
      expected_channels.append(0 if not math.isfinite(x) or x>=2**63 or x<-(2**63) else int(x)&0xffffffff)
     out['actual_255_low32_channel_conversion']+=1
  actual=bytes.fromhex(o['observed']['point']);assert list(struct.unpack_from('<3I',actual,4))==expected_channels
  assert list(struct.unpack_from('<2I',actual,20))==bounds and struct.unpack_from('<I',actual,28)[0]==expected_value
  out['point_default_max_bounds_and_live_values']+=1
 if secondary and case.get('omit',0)==1:
  calls=[t for t in o['accesses'] if t[0]=='call'];assert not any(t[1] in ['_Gfx_CopySecondaryResourceDescriptor','_Gfx_SecondaryResourceOpNative'] for t in calls);out['only_omit_one_skips_secondary']+=1
 elif secondary:
  values=[0.0]*3;angles=[0]*3
  for item in secondary:
   values=[0.0]*3;angles=[0]*3
   for t,p in item:
    if t==0x5120:values=list(struct.unpack('<3f',p[:12]))
    elif t==0x5130:angles=[int(v)&0xffffffff for v in struct.unpack('<3f',p[:12])]
  actual=bytes.fromhex(o['observed']['secondary']);assert actual[:24]==struct.pack('<3d',*values) and actual[24:36]==struct.pack('<3I',*angles)
  out['float_to_double_and_unscaled_angle_conversion']+=1
 if any(len(p)==52 and p==struct.pack('<13I',3,0x12345678,0,1,1,0,1,0,1,99,1,1,0) for p in polygon_payloads):
  assert struct.unpack_from('<3I',bytes.fromhex(o['observed']['polygon_resources']))==(403,403,403);out['carried_polygon_texture_resource']+=1
 if case.get('mode')=='input-after-name-pointer':
  assert o['observed']['texture_ids'][0]==0x12345678;out['name_pointer_before_input_copy']+=1
 if case.get('mode')=='cursor-after-filename-capture':
  writes=[t for t in o['accesses'] if t[0]=='w' and INPUT+0x800<=t[1]<INPUT+0x808];assert writes==[['w',INPUT+0x802,1,84],['w',INPUT+0x803,1,71],['w',INPUT+0x804,1,65]];out['cached_first_filename_byte']+=1
 return out
