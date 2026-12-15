"""Hardware controls use generated original functions and actual caller spans."""
import json,re,hashlib
from pathlib import Path
import port_leaf_contract as leaf
from original_controls import render
from port_records import ROOT
_native=leaf.native

def native(output,variants,report,fixture,owner,caller_owner,caller_symbol,symbol,compiler,env,targets,data_targets,runtime):
 header,reference=render(ROOT,variants['candidate']);(output/'reference.h').write_text(header);(output/'reference-inputs.json').write_text(json.dumps(reference,indent=2)+'\n')
 source=fixture.read_bytes();driver=output/'native-fixture.c';driver.write_bytes(source)
 results=_native(output,variants,report,driver,owner,caller_owner,caller_symbol,symbol,compiler,env,targets,data_targets,runtime)
 for name,r in results.items():
  lines=(output/name/'run.log').read_text().splitlines();counts=[m.groups() for s in lines if (m:=re.fullmatch(r'camera-controls (\d+) original (\d+)',s))];failures=[m.groups() for s in lines if (m:=re.fullmatch(r'camera-failure (\d+) (\d+) (\d+)',s))];total=reference['total_cases']
  if r['exit_code']==0:assert counts==[(str(total),str(total))] and not failures;completed=total
  else:
   assert r['exit_code']==181 and not counts and len(failures)==1;case,phase,field=map(int,failures[0]);assert phase==2 and field==14 and 0<=case<total;completed=case
  r.update(original_reference=reference,reference_header_sha256=hashlib.sha256(header.encode()).hexdigest(),native_original_completed_cases=total,native_candidate_completed_cases=completed,failed_case=failures,fixture_source_sha256=hashlib.sha256(source).hexdigest(),generated_driver_sha256=hashlib.sha256(driver.read_bytes()).hexdigest())
 return results
leaf.native=native
