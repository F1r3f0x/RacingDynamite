"""Materialize authenticated original reference functions only in private native tests."""
import json,struct
from itertools import product
import pefile
from capstone import Cs,CS_ARCH_X86,CS_MODE_32,CS_OP_MEM,CS_OP_IMM
from windows_tracking import load_target
from oracle import Oracle,SPECS,CONSTANTS,BASE,RACER_ROOT,CAMERA_ROOT,CALLER,CALLER_SIZE,CALLER_SHA,double
from table_init.contract import digest

def native_inputs(root):
 cases=[];seen=set()
 for rva in SPECS:
  for c in Oracle(root,rva).cases():
   if c.get('mode','ordinary')!='ordinary' or c.get('control',0x37f)!=0x37f or c.get('fp_depth',0)!=0 or c.get('index',0)!=0 or c.get('sticky',0):continue
   q=dict(ground=c.get('ground',double(0)),y=c.get('y',double(0)),airborne=c.get('airborne',1),impact=c.get('impact',0x12345678),gate=c.get('gate',0),x=c.get('x',double(1)),z=c.get('z',double(-1)),vx=c.get('vx',double(72)),vz=c.get('vz',double(-72)))
   if rva==0x23ea0:q['gate']=1
   else:q['airborne']=0
   key=json.dumps(q,sort_keys=True)
   if key not in seen:seen.add(key);cases.append(q)
 # A single actual two-call context exercising both extended boundaries.
 cases.append(dict(ground=double(2**53),y=double(2**53+4),airborne=1,impact=0x12345678,gate=0,x=double(-1),z=double(1),vx=double(72),vz=double(-72)))
 return cases

def render(root):
 target,raw=load_target(root);p=pefile.PE(data=raw);assert digest(raw)==target['sha256'].lower()
 md=Cs(CS_ARCH_X86,CS_MODE_32);md.detail=True
 roles={RACER_ROOT:'&g_pGameRacerStates',CAMERA_ROOT:'&g_pVehicleCameraStates',0x479ba8:'&g_raceDynamicsLandingMargin',0x479bb0:'&g_raceDynamicsTrackingStep'}
 lines=['/* Authenticated original PE functions; generated private reference, never a production input. */']
 report={}
 for rva,(name,size,expected) in SPECS.items():
  code=p.get_data(rva,size);assert digest(code)==expected;refs=[];instructions=list(md.disasm(code,BASE+rva));assert sum(i.size for i in instructions)==size
  for i in instructions:
   assert i.mnemonic!='call'
   for op in i.operands:
    if op.type==CS_OP_MEM and op.mem.base==op.mem.index==0:
     a=op.mem.disp&0xffffffff;assert a in roles and i.disp_size==4;off=i.address-(BASE+rva)+i.disp_offset;assert struct.unpack_from('<I',code,off)[0]==a;refs.append((off,a))
    if op.type==CS_OP_IMM and i.group(1):assert BASE+rva<=op.imm<BASE+rva+size
  expected_roles=[RACER_ROOT,0x479ba8,RACER_ROOT] if rva==0x23ea0 else [RACER_ROOT,CAMERA_ROOT,0x479bb0,CAMERA_ROOT,0x479bb0]
  assert [a for off,a in refs]==expected_roles
  tag='landing' if rva==0x23ea0 else 'tracking'
  lines.append('static const unsigned char original_'+tag+'[] = {'+','.join(str(v) for v in code)+'};')
  lines.append('static const ReferenceOperand operands_'+tag+'[] = {'+','.join('{'+str(off)+',(const void *)'+roles[a]+'}' for off,a in refs)+'};')
  report[tag]=dict(rva=rva,bytes=size,sha256=expected,absolute_data_operands=refs)
 cases=native_inputs(root)
 lines.append('static const DynamicsInput dynamics_inputs[] = {')
 for c in cases:
  values=[]
  for key in ['ground','y','x','z','vx','vz']:
   v=c[key];values.append('{0x%08xu,0x%08xu}'%(v&0xffffffff,v>>32))
  values += ['0x%08xu'%(c[k]&0xffffffff) for k in ['airborne','impact','gate']]
  lines.append('{'+','.join(values)+'},')
 lines += ['};','#define DYNAMICS_BASE_CASES '+str(len(cases)),'#define DYNAMICS_TOTAL_CASES (DYNAMICS_BASE_CASES*3*4*2*5)','']
 return '\n'.join(lines),dict(original=target['sha256'].lower(),functions=report,base_cases=len(cases),total_cases=len(cases)*3*4*2*5,inputs_sha256=digest(json.dumps(cases,sort_keys=True,separators=(',',':')).encode()))
