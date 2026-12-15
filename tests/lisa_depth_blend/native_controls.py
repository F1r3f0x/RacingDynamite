"""Generate whole-original numeric packets and check native reference FP outcomes."""
import json,hashlib
from pathlib import Path
import port_leaf_contract as leaf
from port_records import ROOT
from original_controls import render,inputs
_native=leaf.native

def native(output,variants,report,fixture,owner,caller_owner,caller_symbol,symbol,compiler,env,targets,data_targets,runtime):
    header,rows=render(ROOT)
    expected=json.loads(Path(__file__).with_name('native_status.json').read_bytes())
    matrix=hashlib.sha256(json.dumps(inputs(),sort_keys=True,separators=(',',':')).encode()).hexdigest()
    assert len(rows)==len(expected['status'])==1224 and matrix==expected['input_matrix_sha256']
    header+='static const unsigned original_fp_status[] = {'+','.join(map(str,expected['status']))+'};\n'
    path=output/'expected.h';path.write_text(header)
    source=fixture.read_bytes();driver=output/'native-fixture.c';driver.write_bytes(b'#include "expected.h"\n'+source)
    results=_native(output,variants,report,driver,owner,caller_owner,caller_symbol,symbol,compiler,env,targets,data_targets,runtime)
    assert path.read_text()==header and driver.read_bytes()==b'#include "expected.h"\n'+source
    for result in results.values():
        result.update(original_caller_controls=len(rows),input_matrix_sha256=matrix,
            expected_header_sha256=hashlib.sha256(header.encode()).hexdigest(),
            native_status_sha256=hashlib.sha256(Path(__file__).with_name('native_status.json').read_bytes()).hexdigest(),
            fixture_source_sha256=hashlib.sha256(source).hexdigest(),generated_driver_sha256=hashlib.sha256(driver.read_bytes()).hexdigest())
    return results
leaf.native=native
