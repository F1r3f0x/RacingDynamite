"""Execute authenticated original/C parser through the complete format dispatcher and loader."""
import json,struct
from capstone import Cs,CS_ARCH_X86,CS_MODE_32,CS_OP_IMM,CS_OP_MEM
import pefile
from matching_core import Coff
from table_init.contract import digest
from vendor_runtime import game_map
import port_leaf_contract as leaf

def render(root):
 from oracle import Oracle,PUBLIC,CALLS,REAL,RVA,SIZE,BASE
 o=Oracle(root);code=o.image[RVA:RVA+SIZE];md=Cs(CS_ARCH_X86,CS_MODE_32);md.detail=True;seq=list(md.disasm(code[:2038],BASE+RVA));assert sum(i.size for i in seq)==2038
 operands=[];extents={'_g_chunkResourceLists':20,'_g_chunkResourceCounts':20,'_g_chunkPrimitiveScratch':60,'_g_chunkPointScratch':60,'_g_chunkSecondaryScratch':44};targets={**CALLS,**REAL}
 for i in seq:
  if i.mnemonic=='call':
   assert i.operands[0].type==CS_OP_IMM and i.imm_size==4
   name,=[n for n,v in targets.items() if v==i.operands[0].imm];operands.append((i.address-BASE-RVA+i.imm_offset,name,0,20))
  elif i.group(1):
   op=i.operands[0]
   if op.type==CS_OP_IMM:assert BASE+RVA<=op.imm<BASE+RVA+2038
   else:assert i.mnemonic=='jmp' and op.type==CS_OP_MEM and op.mem.disp==BASE+RVA+2040
  for op in i.operands:
   if op.type==CS_OP_MEM:a=op.mem.disp&0xffffffff;offset=i.disp_offset;size=i.disp_size
   elif op.type==CS_OP_IMM and not i.group(1) and i.mnemonic!='call':a=op.imm&0xffffffff;offset=i.imm_offset;size=i.imm_size
   else:continue
   if not BASE<=a<BASE+o.size:continue
   at=i.address-BASE-RVA+offset;assert size==4 and struct.unpack_from('<I',code,at)[0]==a
   if BASE+RVA<=a<BASE+RVA+SIZE:operands.append((at,None,a-BASE-RVA,0));continue
   matches=[(n,v) for n,v in PUBLIC.items() if v<=a<v+extents.get(n,4)];assert len(matches)==1,(hex(i.address),hex(a));name,value=matches[0];operands.append((at,name,a-value,6))
 for off in range(2040,2060,4):
  a,=struct.unpack_from('<I',code,off);assert BASE+RVA<=a<BASE+RVA+2038;operands.append((off,None,a-BASE-RVA,0))
 assert len({at for at,*_ in operands})==len(operands)
 header='static const unsigned char original_function[] = {'+','.join(str(v) for v in code)+'};\nstatic const ReferenceOperand operands[] = {'+','.join('{'+str(at)+(','+'(const void *)&'+name[1:] if name else ',0')+','+str(add)+','+str(k)+'}' for at,name,add,k in operands)+'};\n'
 reference=dict(original=o.target['sha256'].lower(),rva=RVA,bytes=SIZE,sha256=digest(code),original_code_bytes=2038,alignment_hex=code[2038:2040].hex(),selector_sha256=digest(code[2060:]),operands=operands,original_caller=dict(rva=0x68170,bytes=337,sha256=digest(o.image[0x68170:0x68170+337]),call=0x468222),total_cases=1056,scope='Whole current format5 dispatcher and accepted C loader. Parser target only patched for original/repeated-original/C phases. Eleven bounded profiles include empty roots,existing textures,primitive/point records,point channels/defaults,secondary widening/angles missing secondary remap andknown/zero/unresolved carried polygon resources. Four option combinations and24 masked FP states. Real current graphics/parser helpers/heap andlocked FTOL. Compare defined state,logical objects,ABI/FP;normalize allocation addresses andexclude freed bytes. No arbitrary assets,allocation failures,scripted native interleavings or gameplay fidelity.')
 assert o.image[0x68222]==0xe8 and 0x468222+5+struct.unpack_from('<i',o.image,0x68223)[0]==BASE+RVA
 return header,reference,o.runtime

def native(out,variants,report,fixture,owner,compiler,env):
 from oracle import CALLS,REAL,PUBLIC
 header,reference,runtime=render(leaf.ROOT);(out/'reference.h').write_text(header);(out/'reference-inputs.json').write_text(json.dumps(reference,indent=2)+'\n');driver=out/'native-fixture.c';driver.write_bytes(fixture.read_bytes());old=leaf.check_linked_call
 def checked(image,map_path,function,caller_obj,caller_symbol,symbol,targets,data_targets,providers):
  assert symbol=='_ChunkInput_ParseResourceEntries' and caller_symbol=='_ChunkInput_LoadResources';names=game_map(map_path.read_text());pe=pefile.PE(str(image),fast_load=True);base=pe.OPTIONAL_HEADER.ImageBase;coff=Coff(caller_obj);assert coff.function(symbol)==function
  def bind(obj,n):
   code,refs=obj.function(n);definitions={s['name']:s for s in obj.symbols.values() if s['section']>0};d=definitions[n];entry=names[n]['address'];bound=bytearray(code)
   for off,t,k in refs:
    add,=struct.unpack_from('<i',code,off);assert k in (6,20)
    if t in names:value=names[t]['address']+add
    else:
     s=definitions[t];assert k==6 and s['section']==d['section'] and d['value']<=s['value']<d['value']+len(code);value=entry+s['value']-d['value']+add
    if k==20:assert code[off-1] in (0xe8,0xe9);value-=entry+off+4
    struct.pack_into('<I',bound,off,value&0xffffffff)
   assert pe.get_data(entry-base,len(bound))==bound;return bytes(bound),refs
  root_body,_=bind(coff,symbol);parent_body,refs=bind(coff,caller_symbol);operand,=[off for off,n,k in refs if (n,k)==(symbol,20)];entry=names[caller_symbol]['address'];site=entry+operand-1;call=pe.get_data(site-base,5);assert call[0]==0xe8 and site+5+struct.unpack_from('<i',call,1)[0]==names[symbol]['address'];env['RACING_CHUNK_CALL_OPERAND']=str(operand)
  grand=Coff((image.parent/'graphics_resources.obj').read_bytes());grand_body,grand_refs=bind(grand,'_Gfx_LoadMeshByFormat');grand_offsets=[at for at,n,k in grand_refs if (n,k)==(caller_symbol,20)];assert len(grand_offsets)==1
  locked={}
  for n,(member,code) in providers.items():
   a=names[n]['address'];assert names[n]['owner'].lower()==('libc:'+member).lower() and pe.get_data(a-base,len(code))==code;locked[n]=dict(owner=names[n]['owner'],rva=a-base,body_sha256=digest(code))
  return dict(leaf_rva=names[symbol]['address']-base,caller_rva=entry-base,call_rva=site-base,call_rvas=[site-base],call_targets={n:names[n]['address']-base for n in targets},data_targets={n:names[n]['address']-base for n in data_targets},runtime_providers=locked,root_body_bytes=len(root_body),root_body_sha256=digest(root_body),caller_body_bytes=len(parent_body),caller_body_sha256=digest(parent_body),grandparent_body_bytes=len(grand_body),grandparent_body_sha256=digest(grand_body),grandparent_call_rvas=[names['_Gfx_LoadMeshByFormat']['address']-base+at-1 for at in grand_offsets],original_reference=reference,scope=reference['scope'])
 leaf.check_linked_call=checked
 try:results=leaf.native(out,variants,report,driver,owner,owner,'_ChunkInput_LoadResources','_ChunkInput_ParseResourceEntries',compiler,env,{**CALLS,**REAL},PUBLIC,runtime)
 finally:leaf.check_linked_call=old
 for name,r in results.items():
  lines=(out/name/'run.log').read_text().splitlines();counts=[s for s in lines if s.startswith('chunk-controls ')];failures=[s for s in lines if s.startswith('chunk-failure ')]
  if name=='candidate':assert r['exit_code']==0 and counts==['chunk-controls 1056 original 1056'] and not failures,(r,lines)
  else:assert name=='negative' and r['exit_code']==181 and failures==['chunk-failure 480 2 18'] and not counts,(r,lines)
  r.update(counts=counts,failures=failures,reference_header_sha256=digest(header.encode()),fixture_source_sha256=digest(fixture.read_bytes()))
 return results
