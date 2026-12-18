"""Generate only authenticated menu-boundary offsets for the native harness."""
from pathlib import Path
import hashlib,re
from matching_core import Coff
from lisa_grid.native_calls import boundary
import port_leaf_contract as leaf
_native=leaf.native

def native(output,variants,report,fixture,owner,caller_owner,caller_symbol,symbol,compiler,env,targets,data_targets,runtime):
 menu=Path(report['image']).with_name('menu.obj')
 raw=menu.read_bytes()
 assert hashlib.sha256(raw).hexdigest()==report['artifact_hashes'][str(menu)]
 start,end=boundary(Coff(raw).function(caller_symbol),symbol)
 source=fixture.read_bytes()
 prefix=f'#define MENU_GRID_START {start}\n#define MENU_GRID_END {end}\n'.encode()
 driver=output/'native-fixture.c';driver.write_bytes(prefix+source)
 results=_native(output,variants,report,driver,owner,caller_owner,caller_symbol,symbol,compiler,env,targets,data_targets,runtime)
 for name,result in results.items():
  lines=(output/name/'run.log').read_text().splitlines()
  counts=[re.fullmatch(r'grid-controls (\d+) menu-boundaries (\d+)',line) for line in lines];counts=[m.groups() for m in counts if m]
  failures=[re.fullmatch(r'grid-failure (\d+) (\d+)',line) for line in lines];failures=[m.groups() for m in failures if m]
  if result['exit_code']==0:
   assert counts==[('6120','24')] and not failures
   completed,boundaries=6120,24
  else:
   assert result['exit_code']==181 and not counts and failures==[('3','4')]
   completed,boundaries=2,0
  result.update(planned_native_input_cases=6120,native_completed_cases=completed,native_menu_boundary_cases=boundaries,failed_case=failures,fixture_source_sha256=hashlib.sha256(source).hexdigest(),generated_driver_sha256=hashlib.sha256(prefix+source).hexdigest())
 return results
leaf.native=native
