"""Compare native original/C and fail the function-scoped mutation."""
import json,re
from pathlib import Path
import port_leaf_contract as leaf
from port_records import ROOT
from table_init.contract import digest
from original_controls import render
_native=leaf.native

def native(output,variants,report,fixture,owner,caller_owner,caller_symbol,symbol,compiler,env,targets,data_targets,runtime):
    caller=Path(report['image']).parent/Path(caller_owner).with_suffix('.obj').name
    assert digest(caller.read_bytes())==report['artifact_hashes'][str(caller)]
    rva=0x15ee0 if symbol=='_Menu_ComputeTrackCentroid' else 0x160b0
    header,reference=render(ROOT,caller.read_bytes(),rva)
    (output/'reference.h').write_text(header);(output/'reference-inputs.json').write_text(json.dumps(reference,indent=2)+'\n')
    source=fixture.read_bytes();driver=output/'native-fixture.c';driver.write_bytes(source)
    results=_native(output,variants,report,driver,owner,caller_owner,caller_symbol,symbol,compiler,env,targets,data_targets,runtime)
    for name,result in results.items():
        lines=(output/name/'run.log').read_text().splitlines()
        counts=[m.groups() for s in lines if (m:=re.fullmatch(r'spline-controls (\d+) original (\d+)',s))]
        failures=[m.groups() for s in lines if (m:=re.fullmatch(r'spline-failure (\d+) (\d+) (\d+)',s))]
        total=reference['total_cases']
        if result['exit_code']==0:
            assert counts==[(str(total),str(total))] and not failures;completed=total
        else:
            assert result['exit_code']==181 and not counts and len(failures)==1
            case,phase,field=map(int,failures[0]);assert phase==2 and field==12 and 0<=case<total;completed=case
        result.update(counts=counts,failures=failures,original_reference=reference,reference_header_sha256=digest(header.encode()),native_original_completed_cases=total,native_candidate_completed_cases=completed,fixture_source_sha256=digest(source),generated_driver_sha256=digest(driver.read_bytes()))
    return results
leaf.native=native
