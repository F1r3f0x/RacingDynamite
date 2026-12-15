"""Private authenticated original reference and raw native input generation."""
import json
import pefile
from capstone import Cs,CS_ARCH_X86,CS_MODE_32,CS_OP_MEM,CS_OP_IMM
from windows_tracking import load_target
from oracle import Oracle,ENTRY,SIZE,SHA,BASE,bits
from table_init.contract import digest

def native_inputs(root):
 cases=[];seen=set()
 for c in Oracle(root).cases():
  if c.get('mode','ordinary')!='ordinary' or 'camera' in c or c.get('control',0x37f)!=0x37f or c.get('depth',0)!=0 or c.get('sticky',0):continue
  q=dict(angle=c.get('angle',bits(0)),x=c.get('x',bits(20.5)),z=c.get('z',bits(-7.25)),scale=c.get('scale',bits(2)),local_x=c.get('local_x',[bits(v) for v in [2.,-3.,4.,8.]]),local_z=c.get('local_z',[bits(v) for v in [-5.,7.,-9.,11.]]))
  key=json.dumps(q,sort_keys=True)
  if key not in seen:seen.add(key);cases.append(q)
 return cases

def render(root):
 target,raw=load_target(root);p=pefile.PE(data=raw);assert digest(raw)==target['sha256'].lower();code=p.get_data(ENTRY-BASE,SIZE);assert digest(code)==SHA
 md=Cs(CS_ARCH_X86,CS_MODE_32);md.detail=True;ins=list(md.disasm(code,ENTRY));assert sum(i.size for i in ins)==SIZE
 for i in ins:
  assert i.mnemonic!='call'
  for op in i.operands:
   if op.type==CS_OP_MEM:assert op.mem.base or op.mem.index
   if op.type==CS_OP_IMM and i.group(1):assert ENTRY<=op.imm<ENTRY+SIZE
 lines=['/* Generated authenticated original test body; never production. */','static const unsigned char original_point[] = {'+','.join(str(v) for v in code)+'};','static const PointInput point_inputs[] = {']
 cases=native_inputs(root)
 boundary=[i for i,c in enumerate(cases) if c['x']==0xc013736d11aba75e and c['angle']==bits(1) and c['local_x']==[bits(9)]*4 and c['local_z']==[bits(0)]*4];assert len(boundary)==1
 lines.append('#define POINT_BOUNDARY_CASE '+str(boundary[0]))
 def val(v):return '{0x%08xu,0x%08xu}'%(v&0xffffffff,v>>32)
 for c in cases:lines.append('{'+','.join(val(c[k]) for k in ['angle','x','z','scale'])+',{'+','.join(map(val,c['local_x']))+'},{'+','.join(map(val,c['local_z']))+'}},')
 lines+=['};','#define POINT_BASE_CASES '+str(len(cases)),'#define POINT_TOTAL_CASES (POINT_BASE_CASES*3*4*2*2)','']
 return '\n'.join(lines),dict(original=target['sha256'].lower(),function=dict(rva=ENTRY-BASE,bytes=SIZE,sha256=SHA,absolute_data_operands=[],calls=[]),base_cases=len(cases),total_cases=len(cases)*3*4*2*2,boundary_base_case=boundary[0],boundary_expected='Unscaled X=-2^-51 at PC64/nearest, original and C, direct and actual caller',inputs_sha256=digest(json.dumps(cases,sort_keys=True,separators=(',',':')).encode()))
