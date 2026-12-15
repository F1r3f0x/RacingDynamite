"""Generate original packets and replay the native FP matrix and spill control."""
import json,hashlib
from pathlib import Path
import port_leaf_contract as leaf
from port_records import ROOT
from original_controls import render,inputs
_native=leaf.native
_compile=leaf.compile_control
_controls={}

def compile_control(output,name,owner,item,source,env):
    result=_compile(output,name,owner,item,source,env)
    _controls[name]=result
    return result


def native(output,variants,report,fixture,owner,caller_owner,caller_symbol,symbol,compiler,env,targets,data_targets,runtime):
    from oracle import SPECS
    rva,spec=next((r,s) for r,s in SPECS.items() if '_'+s[0]==symbol)
    header,rows=render(ROOT,rva)
    status_path=Path(__file__).with_name('native_status_'+str(spec[2])+'.json')
    expected=json.loads(status_path.read_bytes())
    matrix=hashlib.sha256(json.dumps(inputs(spec[2]),sort_keys=True,separators=(',',':')).encode()).hexdigest()
    assert matrix==expected['input_matrix_sha256'] and len(rows)==len(expected['status'])
    header+='static const unsigned original_fp_status[] = {'+','.join(map(str,expected['status']))+'};\n'
    expected_path=output/'expected.h';expected_path.write_text(header)
    source=fixture.read_bytes();prefix=('extern void '+spec[0]+'(void);\n#define BILLBOARD_HANDLER '+spec[0]+'\n#include "expected.h"\n').encode()
    driver=output/'native-fixture.c';driver.write_bytes(prefix+source)
    variants=dict(variants)
    if spec[2]==7:
        control=_controls['factor_spill'];raw=(ROOT/control['object']).read_bytes()
        assert hashlib.sha256(raw).hexdigest()==control['sha256']
        variants['factor_spill']=raw
    results=_native(output,variants,report,driver,owner,caller_owner,caller_symbol,symbol,compiler,env,targets,data_targets,runtime)
    if spec[2]==7:
        spill=results.pop('factor_spill');assert spill['exit_code']==181
        for result in results.values():result.update(factor_spill_native=spill,factor_spill_compilation=_controls['factor_spill'])
    assert expected_path.read_text()==header and driver.read_bytes()==prefix+source
    for result in results.values():
        result.update(original_caller_controls=len(rows),input_matrix_sha256=matrix,
            expected_header_sha256=hashlib.sha256(header.encode()).hexdigest(),
            native_status_sha256=hashlib.sha256(status_path.read_bytes()).hexdigest(),
            fixture_source_sha256=hashlib.sha256(source).hexdigest(),generated_driver_sha256=hashlib.sha256(driver.read_bytes()).hexdigest())
    return results
leaf.compile_control=compile_control
leaf.native=native
