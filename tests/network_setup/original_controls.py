"""Independently verify original selective initialization, faults, ABI inputs and FP."""
import struct

def check(case,obs):
 trace=obs['accesses'];writes=[tuple(row[1:]) for row in trace if row[0]=='write'];expected=[(0x50f9e4,4,0),(0x4baaf8,4,0),(0x4baafc,4,0),(0x50f7a8,4,0),(0x510bec,4,0),(0x4bab00,4,1)]
 for base in (0x50f878,0x50f7b0,0x50f988,0x50f8d8):
  expected.extend((base+(-4 if case['df'] else 4)*i,4,0) for i in range(23))
 for i in range(23):
  for offset,width in [(0,1),(80,4),(84,4),(88,4),(92,4),(96,4)]:
   for base in (0x50f9f0,0x5102f0):expected.append((base+i*100+offset,width,0))
 n=case.get('stop_after');instance_fault=case.get('fault')=='instance';completed=expected if n is None else expected[:n]
 assert writes==(expected if n is None else expected[:n+1])
 calls=[row for row in trace if row[0]=='dialog']
 if n is None and not instance_fault:
  assert len(calls)==1 and calls[0][1:]==(0x31415926,0x66,0,0x45a3c0,0x31415926)
  assert obs['final']['eax']==1 and not obs['final']['faults'] and obs['final']['flags']==case['df']*0x400
  fp=[case.get('cw',0x37f),12288 if case.get('depth') else 0,4095 if case.get('depth') else 65535]
  if case.get('depth'):fp += [(13835058055282163712,16383),(13835058055282163712,16384)]
  assert obs['final']['fp']==fp
 elif n is not None:
  assert not calls and obs['final']['faults']==[(22,expected[n][0],expected[n][1])] and obs['final']['fp'] is None
  assert [row for row in trace if row[0]=='protection']==[('protection',expected[n][0]&~4095,4096,1)]
 else:
  assert not calls and obs['final']['faults']==[(23,0x4c5398,4)] and obs['final']['fp'] is None
  assert [row for row in trace if row[0]=='protection']==[('protection',0x4c5000,4096,0)]
 network=bytearray([case['seed']]*0x1500);scalar=bytearray([case['seed']]*12)
 for address,width,value in completed:
  if 0x50f700<=address and address+width<=0x510c00:network[address-0x50f700:address-0x50f700+width]=value.to_bytes(width,'little')
  if 0x4baaf8<=address and address+width<=0x4bab04:scalar[address-0x4baaf8:address-0x4baaf8+width]=value.to_bytes(width,'little')
 if n is None and not instance_fault and case['callback_changes']:
  for address,value in [(0x50f9e4,3),(0x50f7a8,7)]:struct.pack_into('<I',network,address-0x50f700,value)
 assert obs['final']['network_region']==network.hex() and obs['final']['scalar_region']==scalar.hex()
 return {'all_stores_in_order':1,'four_directional_rep_spans':1,'selective_record_bytes':1,'dialog_arguments_and_return':int(n is None and not instance_fault),'callback_state_retained':int(n is None and not instance_fault and case['callback_changes']),'defined_fp':int(n is None and not instance_fault),'selected_fault_prefix':int(n is not None or instance_fault)}
