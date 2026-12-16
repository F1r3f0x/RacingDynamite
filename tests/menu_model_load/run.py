"""Compare the complete C model loader, its mutation and native scene caller."""
import argparse
from collections import Counter
import json
import os
from pathlib import Path
import sys
from uuid import uuid4

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT/'tools'), str(ROOT/'tests')]

from oracle import Oracle, linked_body
from original_controls import check
from native_controls import native
from matching_build import toolchain
from port_behavior import CONTRACTS, build_contract_owner, owner_evidence
from lisa_port_contract import compiler_environment, mutate_statement
from port_leaf_contract import compile_control
from table_init.contract import digest, row

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--production-link', type=Path, required=True)
parser.add_argument('--owner-manifest', type=Path)
args = parser.parse_args()
assert os.environ.get('RACING_BUILD_SCRATCH') and __debug__
owner = 'decomp/src/menu.c'
spec = CONTRACTS['menu-model-load-v1']
oracle = Oracle(ROOT)
out = ROOT/spec.evidence_dir/uuid4().hex
out.mkdir(parents=True)
print('Contract evidence:', out, flush=True)
source = (ROOT/owner).read_bytes()
negative = mutate_statement(source, 'Menu_LoadModelChunks',
                            'buffer = Mem_Alloc(pool, count * 12u);', '12u', '16u')
manifest_path = args.owner_manifest.resolve() if args.owner_manifest else build_contract_owner(ROOT, owner)
manifest = json.loads(manifest_path.read_bytes())
candidate = manifest['objects'][owner]
receipt = owner_evidence(ROOT, manifest_path, owner, spec.rva)
assert manifest['inputs'][owner] == digest(source)
compiler = toolchain(ROOT)
env = compiler_environment(compiler)
control = compile_control(out, 'negative', owner, candidate, negative, env)
variants = {name: (ROOT/item['object']).read_bytes()
            for name, item in [('candidate', candidate), ('negative', control)]}
for name, item in [('candidate', candidate), ('negative', control)]:
    assert digest(variants[name]) == item['sha256']
bodies = {name: linked_body(raw) for name, raw in variants.items()}
assert bodies['candidate'] != bodies['negative']
cases, controls = [], Counter()
for index, case in enumerate(oracle.cases()):
    original = oracle.observe(None, case)
    assert oracle.observe(None, case) == original
    controls.update(check(case, original))
    cases.append(row(str(index)+':'+json.dumps(case), original,
                     {name: oracle.observe(body, case) for name, body in bodies.items()}))
required = ('pool_failure_before_input_reads', 'first_fault', 'seventeenth_sprite_word_fault',
            'sprite_prefix_and_retained_tail', 'leading_descriptor_and_allocation_order',
            'all_tag_families_and_child_order', 'child_failure_ignored', 'partial_workspace_failure',
            'cached_pool_result_then_live_allocations', 'live_capacities_and_pool_after_allocation',
            'signed_quarter_and_no_capacity_reset', 'backward_modular_traversal',
            'semantic_bounded_cycle', 'header_reloaded_after_child')
assert all(controls[name] > 0 for name in required), controls
(out/'model-cases.json').write_text(json.dumps(cases, separators=(',', ':'))+'\n')
link = args.production_link.read_bytes()
results = native(out, variants, json.loads(link), Path(__file__).with_name('caller.c'), owner, compiler, env)
result = dict(original_controls=dict(controls), target=oracle.target['sha256'].lower(),
              sources=dict(candidate=digest(source), negative=digest(negative)), cases=cases,
              native=results, candidate_comparison=receipt, control_compilations={'negative': control},
              production_link_sha256=digest(link))
(out/'result.json').write_text(json.dumps(result, indent=2)+'\n')
failures = [case['case'] for case in cases if not all(case['comparisons']['candidate'][key]
            for key in ('final_equal', 'ordered_writes_equal'))]
detections = sum(not case['comparisons']['negative']['final_equal'] for case in cases)
assert not failures and detections > 0
assert {name: value['exit_code'] for name, value in results.items()} == {'candidate': 0, 'negative': 181}
print(f'{len(cases)} cases passed, {detections} detected the mutation, and144 native original/C pairs passed.', flush=True)
