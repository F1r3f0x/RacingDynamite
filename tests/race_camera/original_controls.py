"""Generate only private native reference instructions and original raw inputs."""
import json,struct
import pefile
from capstone import Cs,CS_ARCH_X86,CS_MODE_32,CS_OP_MEM
from matching_core import Coff
from windows_tracking import load_target
from oracle import Oracle,SPECS,BINDINGS,RO,bits
from table_init.contract import digest
QFIELDS=['control','filtered','speed','range','finish_time','elapsed','timer','velocity','steering','threshold','scale']
WFIELDS=['arg','finished','finish_gate','count','rank','event','drift','model','kind','override','divisor','table_flags','helper']
DEFAULTQ=dict(control=bits(1),filtered=bits(0),speed=bits(10),range=bits(1),finish_time=bits(0),elapsed=bits(0),timer=bits(-1),velocity=bits(3),steering=bits(0),threshold=0,scale=0)
DEFAULTW=dict(finished=0,finish_gate=0,count=6,rank=1,event=0x87654321,drift=0x12345678,model=0,kind=0,override=0,divisor=0)
def native_inputs(root):
 out=[]
 for helper,rva in enumerate(SPECS):
  for c in Oracle(root,rva).base_cases():
   q={n:c.get(n,DEFAULTQ[n]) for n in QFIELDS};q.update({n:c.get(n,DEFAULTW[n]) for n in DEFAULTW});q.update(arg=c.get('arg',0 if helper==0 else 16)&0xffffffff,helper=helper,table_flags=sum(1<<i for i,k in enumerate(['threshold','scale','divisor']) if k in c));out.append(q)
 return out

def caller_boundaries(raw):
 fn=Coff(raw).function('_Race_ApplyVehicleControlSink');code,refs=fn;md=Cs(CS_ARCH_X86,CS_MODE_32);ins=list(md.disasm(code,0));assert sum(i.size for i in ins)==len(code);out=[]
 for symbol in ['_Race_UpdateVehicleCamera','_Race_UpdateCameraSmoothing']:
  off=next(off for off,name,kind in refs if name==symbol and kind==20);at=off-1
  assert code[at:at+1]==b'\xe8' and code[off+4:off+7]==b'\x83\xc4\x04'
  push=code[at-1:at]
  if symbol=='_Race_UpdateVehicleCamera':assert push==b'\x53'
  else:
   # VC4.2 may choose EAX or ECX for the same third cdecl argument, with or without FPO.
   assert push in (b'\x50',b'\x51')
   ebp_load=b'\x8b\x45\x10' if push==b'\x50' else b'\x8b\x4d\x10'
   esp_prefix=b'\x8b\x44\x24' if push==b'\x50' else b'\x8b\x4c\x24'
   assert code[at-4:at-1]==ebp_load or code[at-5:at-2]==esp_prefix
  assert any(i.address==at-1 and i.mnemonic=='push' and i.size==1 for i in ins)
  assert any(i.address==at and i.mnemonic=='call' and i.size==5 for i in ins)
  assert any(i.address==off+4 and i.mnemonic=='add' and i.op_str=='esp, 4' for i in ins)
  out.append(dict(entry=at-1,operand=off,cleanup=off+4,continuation=off+7,target=symbol,push=push.hex()))
 return out

def render(root,candidate):
 target,raw=load_target(root);p=pefile.PE(data=raw);assert digest(raw)==target['sha256'].lower();md=Cs(CS_ARCH_X86,CS_MODE_32);md.detail=True;lines=['/* Authenticated original private reference, never production code. */'];functions={}
 for helper,(rva,(name,size,sha)) in enumerate(SPECS.items()):
  code=p.get_data(rva,size);assert digest(code)==sha;ins=list(md.disasm(code,0x400000+rva));assert sum(i.size for i in ins)==size;refs=[]
  for i in ins:
   assert i.mnemonic!='call'
   if i.group(1):assert 0x400000+rva<=i.operands[0].imm<0x400000+rva+size
   for op in i.operands:
    if op.type!=CS_OP_MEM or not i.disp_size:continue
    a=op.mem.disp&0xffffffff
    if not 0x400000<=a<0x400000+p.OPTIONAL_HEADER.SizeOfImage:continue
    choices=[(n,va) for n,va in BINDINGS.items() if a==va or n=='_g_carSpeedThresholds492418' and va<=a<va+96 or n=='_g_carSpeedScales492478' and va<=a<va+96 or n=='_g_carCameraDivisors4924D8' and va<=a<va+48];assert len(choices)==1 and i.disp_size==4
    n,va=choices[0];off=i.address-(0x400000+rva)+i.disp_offset;assert struct.unpack_from('<I',code,off)[0]==a;refs.append((off,n,a-va))
  assert {n for off,n,delta in refs}==set(Oracle(root,rva).bindings)
  tag='vehicle' if helper==0 else 'smoothing';lines += ['static const unsigned char original_'+tag+'[] = {'+','.join(str(v) for v in code)+'};','static const ReferenceOperand operands_'+tag+'[] = {'+','.join('{'+str(off)+',(const void *)&'+n[1:]+','+str(delta)+'}' for off,n,delta in refs)+'};'];functions[tag]=dict(rva=rva,bytes=size,sha256=sha,absolute_operands=refs)
 tables=p.get_data(0x92418,240);assert len(tables)==240;lines.append('static const unsigned char original_tables[] = {'+','.join(str(v) for v in tables)+'};')
 boundaries=caller_boundaries(candidate);lines.append('static const Boundary boundaries[] = {'+','.join('{'+','.join(str(b[k]) for k in ['entry','operand','continuation'])+'}' for b in boundaries)+'};')
 cases=native_inputs(root);lines.append('static const CameraInput camera_inputs[] = {')
 def val(v):return '{0x%08xu,0x%08xu}'%(v&0xffffffff,v>>32)
 for c in cases:lines.append('{'+','.join(val(c[k]) for k in QFIELDS)+','+','.join('0x%08xu'%(c[k]&0xffffffff) for k in WFIELDS)+'},')
 lines+=['};','#define CAMERA_BASE_CASES '+str(len(cases)),'#define CAMERA_TOTAL_CASES (CAMERA_BASE_CASES*3*4*2*5)','']
 return '\n'.join(lines),dict(original=target['sha256'].lower(),functions=functions,original_tables_sha256=digest(tables),base_cases=len(cases),total_cases=len(cases)*3*4*2*5,boundaries=boundaries,inputs_sha256=digest(json.dumps(cases,sort_keys=True,separators=(',',':')).encode()))
