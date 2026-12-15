"""Generate original numeric controls, preserving the standard native link checks."""
from pathlib import Path
from hashlib import sha256
import port_leaf_contract as leaf
from port_records import ROOT
from oracle import SPECS
from original_controls import render
_native=leaf.native

def native(output,variants,report,fixture,owner,caller_owner,caller_symbol,symbol,compiler,env,targets,data_targets,runtime):
    rva,spec=next((r,s) for r,s in SPECS.items() if '_'+s[0]==symbol)
    header,rows=render(ROOT,rva)
    assert len(rows)==1120
    expected=output/'expected.h';expected.write_text(header)
    source=fixture.read_bytes()
    prefix=('extern void '+spec[0]+'(void);\n#define INDEXED_HANDLER '+spec[0]+'\n#include "expected.h"\n').encode()
    driver=output/'native-fixture.c';driver.write_bytes(prefix+source)
    results=_native(output,variants,report,driver,owner,caller_owner,caller_symbol,symbol,compiler,env,targets,data_targets,runtime)
    assert expected.read_text()==header and driver.read_bytes()==prefix+source
    for result in results.values():
        result.update(original_caller_controls=len(rows),expected_header_sha256=sha256(header.encode()).hexdigest(),
                      fixture_source_sha256=sha256(source).hexdigest(),generated_driver_sha256=sha256(driver.read_bytes()).hexdigest())
    return results

leaf.native=native
