"""Native original/C comparison and rejecting gear-counter mutation."""
import json,re
import port_leaf_contract as leaf
from port_records import ROOT
from table_init.contract import digest
from original_controls import render,boundary
from native_calls import install
_native=leaf.native
def native(output,variants,report,fixture,owner,caller_owner,caller_symbol,symbol,compiler,env,targets,data_targets,runtime):
 header,reference=render(ROOT)
 (output/'reference.h').write_text(header);(output/'reference-inputs.json').write_text(json.dumps(reference,indent=2)+'\n')
 source=fixture.read_bytes();driver=output/'native-fixture.c';driver.write_bytes(source)
 install(boundary,env)
 results=_native(output,variants,report,driver,owner,caller_owner,caller_symbol,symbol,compiler,env,targets,data_targets,runtime)
 for name,result in results.items():
  lines=(output/name/'run.log').read_text().splitlines()
  counts=[m.groups() for s in lines if (m:=re.fullmatch(r'gear-controls (\d+) original (\d+)',s))]
  failures=[m.groups() for s in lines if (m:=re.fullmatch(r'gear-failure (\d+) (\d+) (\d+)',s))]
  total=reference['total_cases']
  if name=='candidate':assert result['exit_code']==0 and counts==[(str(total),str(total))] and not failures
  else:assert name=='negative' and result['exit_code']==181 and not counts and failures==[('0','2','12')]
  result.update(counts=counts,failures=failures,original_reference=reference,reference_header_sha256=digest(header.encode()),native_original_completed_cases=total if name=='candidate' else 1,native_candidate_completed_cases=total if name=='candidate' else 0,fixture_source_sha256=digest(source),generated_driver_sha256=digest(driver.read_bytes()))
 return results
leaf.native=native
