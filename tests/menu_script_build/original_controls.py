"""Independent numeric checks for the authenticated command producer."""
from collections import Counter
from oracle import POINT,LIST,PACKET,LI02,LI03,END
def check(case,o):
 w=[(t[1],t[2],t[3]) for t in o['accesses'] if t[0]=='write']
 result=Counter(original_case=1)
 if o['final']['faults']:
  assert len(o['final']['faults'])==1 or (case.get('pointers') in ({'points':END-1},{'list':END-1},{'packet':END-1}) and [tuple(f) for f in o['final']['faults']]==[(20,END+i,1) for i in range(3)])
  result['first_fault']=1
 else:result['return']=1
 # Ordinary fixed disjoint inputs, independently checked without reading C code.
 if set(case)<={'op','count','pairs'} and case.get('count',1)<=2:
  op=case.get('op',11);count=case.get('count',1);pairs=case.get('pairs',4)
  signed=((pairs<<1)&0xffffffff);signed=signed if signed<0x80000000 else signed-0x100000000
  coords=[-32768,32767,-7,10,3,7,1,2]
  expected=[(POINT+i*4,4,(coords[i]<<4)&0xffffffff) for i in range(max(0,signed))]
  assert w[:len(expected)]==expected
  result['signed_coordinate_conversion']=1
  if op not in (7,11,13,15,17,18,19,255):
   assert o['final']['result']==0 and w==expected
   result['unknown_opcode_preserves_unterminated_output']=1
  else:
   assert not o['final']['faults'] and o['final']['result']==LIST
   packets=0 if op in (13,255) else count
   assert w[-1]==(LIST+4*packets,4,0)
   if packets:
    size={7:36,11:36,15:48,17:36,18:40,19:36}[op]
    for i in range(packets):
     assert (LIST+i*4,4,PACKET+i*size) in w
     assert (PACKET+i*size,4,op) in w
    result['packet_stride_and_list_publication']=1
    if op==7:
     assert (PACKET+4,4,LI03) in w and (PACKET+8,4,PACKET+20) in w
     assert (PACKET+20,4,0x800000) in w and (PACKET+32,4,0xffff00) in w
     result['quad_unsigned_scales_and_inline_matrix']=1
    if op in (11,15):
     at=28 if op==11 else 40;value=53 if op==11 else 77
     assert (PACKET+at,4,value) in w and (PACKET+at+4,4,0) in w
     result['flat_color_zero_shading']=1
    if op in (17,18):
     assert (PACKET+28,4,LI02) in w and (PACKET+32,4,0x10000006) in w
     result['texture_record_28']=1
    if op==18:assert (PACKET+36,4,0xabc00004) in w;result['composite_inline_lookup']=1
    if op==19:assert (PACKET+28,4,43) in w and (PACKET+32,4,0xabc00004) in w;result['lookup_color_and_unchecked_index']=1
   if op==13:result['skip_7_bytes_per_record']=1
 if case.get('intervention'):result['live_capture_intervention']=1
 if case.get('readonly'):result['readonly_first_fault']=1
 if case.get('frame_index'):result['modular_frame_index']=1
 if 'pointers' in case and not o['final']['faults']:result['aliases_or_pointer_offsets']=1
 return result
