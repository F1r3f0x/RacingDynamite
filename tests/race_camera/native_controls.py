"""Hardware controls use generated original functions and actual caller spans."""
import hashlib
import json
import re

import port_leaf_contract as leaf
from original_controls import caller_boundaries, render
from port_records import ROOT

_native = leaf.native


def native(output, variants, report, fixture, owner, caller_owner, caller_symbol, symbol,
           compiler, env, targets, data_targets, runtime):
    # Recompiling a mutated leaf can move the two call sites in the same owner.
    # Share a driver only when both decoded spans agree, including their offsets.
    groups = {}
    for name, raw in variants.items():
        key = json.dumps(caller_boundaries(raw), sort_keys=True)
        groups.setdefault(key, {})[name] = raw

    source = fixture.read_bytes()
    results = {}
    for index, group in enumerate(groups.values()):
        directory = output / f'd{index}'
        directory.mkdir()
        header, reference = render(ROOT, next(iter(group.values())))
        (directory / 'reference.h').write_text(header)
        (directory / 'reference-inputs.json').write_text(json.dumps(reference, indent=2) + '\n')
        driver = directory / 'native-fixture.c'
        driver.write_bytes(source)
        linked = _native(directory, group, report, driver, owner, caller_owner, caller_symbol,
                         symbol, compiler, env, targets, data_targets, runtime)
        for name, result in linked.items():
            assert result['native_caller_boundaries'] == reference['boundaries']
            # Publish each complete image directory at the usual proof path.
            (directory / name).rename(output / name)
            lines = (output / name / 'run.log').read_text().splitlines()
            counts = [m.groups() for s in lines if (m := re.fullmatch(r'camera-controls (\d+) original (\d+)', s))]
            failures = [m.groups() for s in lines if (m := re.fullmatch(r'camera-failure (\d+) (\d+) (\d+)', s))]
            total = reference['total_cases']
            if result['exit_code'] == 0:
                assert counts == [(str(total), str(total))] and not failures
                completed = total
            else:
                assert result['exit_code'] == 181 and not counts and len(failures) == 1
                case, phase, field = map(int, failures[0])
                assert phase == 2 and field == 14 and 0 <= case < total
                completed = case
            result.update(original_reference=reference, driver_directory=directory.name,
                          reference_header_sha256=hashlib.sha256(header.encode()).hexdigest(),
                          native_original_completed_cases=total, native_candidate_completed_cases=completed,
                          failed_case=failures, fixture_source_sha256=hashlib.sha256(source).hexdigest(),
                          generated_driver_sha256=hashlib.sha256(driver.read_bytes()).hexdigest())
            results[name] = result
    assert results.keys() == variants.keys()
    return results


leaf.native = native
