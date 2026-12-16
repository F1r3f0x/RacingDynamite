"""Native original/C full format dispatcher with real parser,heap and graphics children."""
import json,struct,re
from capstone import Cs,CS_ARCH_X86,CS_MODE_32,CS_OP_IMM,CS_OP_MEM
from matching_core import Coff
from table_init.contract import digest
from vendor_runtime import game_map
import port_leaf_contract as leaf
import pefile

def render(root):
 from oracle import Oracle,PUBLIC,CALLS,RVA,SIZE,BASE
 o=Oracle(root);code=o.image[RVA:RVA+SIZE];md=Cs(CS_ARCH_X86,CS_MODE_32);md.detail=True;seq=list(md.disasm(code,BASE+RVA));assert sum(i.size for i in seq)==SIZE
 operands=[];extents={'_g_chunkResourceLists':20,'_g_chunkResourceCounts':20,'_g_chunkPrimitiveScratch':60,'_g_chunkPointScratch':60}
 for i in seq:
  if i.mnemonic=='call':
   assert i.operands[0].type==CS_OP_IMM and i.imm_size==4
   name,=[n for n,v in CALLS.items() if v==i.operands[0].imm];operands.append((i.address-BASE-RVA+i.imm_offset,name,0,20))
  elif i.group(1):assert i.operands[0].type==CS_OP_IMM and BASE+RVA<=i.operands[0].imm<BASE+RVA+SIZE
  for op in i.operands:
   if op.type==CS_OP_MEM:a=op.mem.disp&0xffffffff;offset=i.disp_offset;size=i.disp_size
   elif op.type==CS_OP_IMM and not i.group(1) and i.mnemonic!='call':a=op.imm&0xffffffff;offset=i.imm_offset;size=i.imm_size
   else:continue
   if not BASE<=a<BASE+o.size:continue
   matches=[(n,v) for n,v in PUBLIC.items() if v<=a<v+extents.get(n,4)];assert len(matches)==1
   name,value=matches[0];at=i.address-BASE-RVA+offset;assert size==4 and struct.unpack_from('<I',code,at)[0]==a;operands.append((at,name,a-value,6))
 assert len({at for at,*_ in operands})==len(operands)
 site=0x461d08;assert o.image[site-BASE]==0xe8 and site+5+struct.unpack_from('<i',o.image,site-BASE+1)[0]==BASE+RVA
 header='static const unsigned char original_function[] = {'+','.join(str(v) for v in code)+'};\nstatic const ReferenceOperand operands[] = {'+','.join('{'+str(at)+',(const void *)&'+name[1:]+','+str(add)+','+str(k)+'}' for at,name,add,k in operands)+'};\n'
 return header,dict(original=o.target['sha256'].lower(),rva=RVA,bytes=SIZE,sha256=digest(code),operands=operands,original_caller=dict(rva=0x61ba0,bytes=448,sha256=digest(o.image[0x61ba0:0x61ba0+448]),call=site),total_cases=480,scope='Current complete format5 dispatcher;reference target only patched/restored. Three phases original/repeated-original/C,480 identical input pairs. Empty root,one/two existing-name textures andone/two empty primitive records;four valid option combinations and24 masked FP states. Real parser,primitive alloc/copy/free,ID append,heap and caller postprocessing. Defined values,pointer presence/alias relationships andlogical arrays;allocation addresses/freed bytes normalized. No arbitrary assets,allocation failure or gameplay claim.')

def native(out,variants,report,fixture,owner,compiler,env):
 from oracle import CALLS,PUBLIC
 header,reference=render(leaf.ROOT);(out/'reference.h').write_text(header);(out/'reference-inputs.json').write_text(json.dumps(reference,indent=2)+'\n');driver=out/'native-fixture.c';driver.write_bytes(fixture.read_bytes());old=leaf.check_linked_call
 def checked(image,map_path,function,caller_obj,caller_symbol,symbol,targets,data_targets,runtime):
  result=old(image,map_path,function,caller_obj,caller_symbol,symbol,targets,data_targets,runtime);names=game_map(map_path.read_text());pe=pefile.PE(str(image),fast_load=True);base=pe.OPTIONAL_HEADER.ImageBase;coff=Coff(caller_obj);code,refs=coff.function(caller_symbol);definitions={s['name']:s for s in coff.symbols.values() if s['section']>0};d=definitions[caller_symbol];entry=names[caller_symbol]['address'];bound=bytearray(code)
  for off,n,k in refs:
   add,=struct.unpack_from('<i',code,off);assert k in (6,20)
   if n in names:value=names[n]['address']+add
   else:
    s=definitions[n];assert k==6 and s['section']==d['section'] and d['value']<=s['value']<d['value']+len(code);value=entry+s['value']-d['value']+add
   if k==20:value-=entry+off+4
   struct.pack_into('<I',bound,off,value&0xffffffff)
  assert pe.get_data(entry-base,len(bound))==bound
  operand,=[off for off,n,k in refs if (n,k)==(symbol,20)];env['RACING_CHUNK_CALL_OPERAND']=str(operand)
  result.update(caller_body_bytes=len(bound),caller_body_sha256=digest(bound),original_reference=reference,scope=reference['scope']);return result
 leaf.check_linked_call=checked
 try:results=leaf.native(out,variants,report,driver,owner,'decomp/src/graphics_resources.c','_Gfx_LoadMeshByFormat','_ChunkInput_LoadResources',compiler,env,CALLS,PUBLIC,{})
 finally:leaf.check_linked_call=old
 for name,r in results.items():
  lines=(out/name/'run.log').read_text().splitlines();counts=[s for s in lines if s.startswith('chunk-controls ')];failures=[s for s in lines if s.startswith('chunk-failure ')]
  if name=='candidate':assert r['exit_code']==0 and counts==['chunk-controls 480 original 480'] and not failures,(r,lines)
  else:assert name=='negative' and r['exit_code']==181 and failures==['chunk-failure 0 2 18'] and not counts,(r,lines)
  r.update(counts=counts,failures=failures,reference_header_sha256=digest(header.encode()),fixture_source_sha256=digest(fixture.read_bytes()))
 return results
