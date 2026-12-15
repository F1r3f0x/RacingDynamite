"""Run direct and actual-caller hardware controls with private original references."""
import hashlib,json,re
from pathlib import Path
import port_leaf_contract as leaf
from port_records import ROOT
from original_controls import render
_native=leaf.native

def native(output,variants,report,fixture,owner,caller_owner,caller_symbol,symbol,compiler,env,targets,data_targets,runtime):
 header,reference=render(ROOT);(output/'reference.h').write_text(header);(output/'reference-inputs.json').write_text(json.dumps(reference,indent=2)+'\n')
 source=fixture.read_bytes();driver=output/'native-fixture.c';driver.write_bytes(source)
 results=_native(output,variants,report,driver,owner,caller_owner,caller_symbol,symbol,compiler,env,targets,data_targets,runtime)
 for name,result in results.items():
  lines=(output/name/'run.log').read_text().splitlines();counts=[re.fullmatch(r'point-controls (\d+) original (\d+)',line) for line in lines];counts=[m.groups() for m in counts if m]
  failures=[re.fullmatch(r'point-failure (\d+) (\d+) (\d+)',line) for line in lines];failures=[m.groups() for m in failures if m]
  total=reference['total_cases']
  if result['exit_code']==0:assert counts==[(str(total),str(total))] and not failures and lines.count('point-boundary 4')==1;completed=total
  else:
   assert result['exit_code']==181 and not counts and len(failures)==1
   case,phase,field=map(int,failures[0]);assert phase==2 and field==10 and 0<=case<total;completed=case
  result.update(original_reference=reference,reference_header_sha256=hashlib.sha256(header.encode()).hexdigest(),native_original_completed_cases=total,native_candidate_completed_cases=completed,failed_case=failures,fixture_source_sha256=hashlib.sha256(source).hexdigest(),generated_driver_sha256=hashlib.sha256(driver.read_bytes()).hexdigest())
 assert (output/'reference.h').read_text()==header
 return results
leaf.native=native
