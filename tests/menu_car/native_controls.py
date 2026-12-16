"""Compare native original/C and reject the scoped angle mutation."""
import json,re
from pathlib import Path
import port_leaf_contract as leaf
from port_records import ROOT
from table_init.contract import digest
from original_controls import render
_native=leaf.native
RUN_ENV=None

def native(output,variants,report,fixture,owner,caller_owner,caller_symbol,symbol,compiler,env,targets,data_targets,runtime):
    global RUN_ENV
    assert RUN_ENV is None
    RUN_ENV=env
    header,reference=render(ROOT)
    (output/'reference.h').write_text(header);(output/'reference-inputs.json').write_text(json.dumps(reference,indent=2)+'\n')
    source=fixture.read_bytes();driver=output/'native-fixture.c';driver.write_bytes(source)
    results=_native(output,variants,report,driver,owner,caller_owner,caller_symbol,symbol,compiler,env,targets,data_targets,runtime)
    for name,result in results.items():
        lines=(output/name/'run.log').read_text().splitlines()
        counts=[m.groups() for s in lines if (m:=re.fullmatch(r'car-controls (\d+) original (\d+)',s))]
        failures=[m.groups() for s in lines if (m:=re.fullmatch(r'car-failure (\d+) (\d+) (\d+)',s))]
        total=reference['total_cases']
        if name=='candidate':
            assert result['exit_code']==0 and counts==[(str(total),str(total))] and not failures;completed=total
        else:
            assert name=='negative' and result['exit_code']==181 and not counts and failures==[('0','2','12')];completed=0
        result.update(counts=counts,failures=failures,original_reference=reference,reference_header_sha256=digest(header.encode()),native_original_completed_cases=total,native_candidate_completed_cases=completed,fixture_source_sha256=digest(source),generated_driver_sha256=digest(driver.read_bytes()))
    RUN_ENV=None
    return results
leaf.native=native
