"""Replay full pause menu,original controls,scoped credit mutation and real dispatcher callers."""
import argparse
from collections import Counter
import json,os
from pathlib import Path
import sys
from uuid import uuid4
ROOT=Path(__file__).resolve().parents[2]
sys.path[:0]=[str(ROOT/'tools'),str(ROOT/'tests')]
from oracle import Oracle,linked_body
from original_controls import check
from native_controls import native
from matching_build import toolchain
from port_behavior import CONTRACTS,build_contract_owner,owner_evidence
from lisa_port_contract import compiler_environment,mutate_statement
from port_leaf_contract import compile_control
from table_init.contract import digest,row

parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--production-link',type=Path,required=True)
parser.add_argument('--owner-manifest',type=Path)
args=parser.parse_args()
assert os.environ.get('RACING_BUILD_SCRATCH') and __debug__
owner='decomp/src/race.c';spec=CONTRACTS['race-pause-menu-v1'];oracle=Oracle(ROOT)
out=ROOT/spec.evidence_dir/uuid4().hex;out.mkdir(parents=True)
print('Contract evidence:',out,flush=True)
source=(ROOT/owner).read_bytes()
negative=mutate_statement(source,'Race_DrawPauseMenu',
 'pos.y = 0x1B00;','0x1B00','0x1B01')
manifest_path=args.owner_manifest.resolve() if args.owner_manifest else build_contract_owner(ROOT,owner)
manifest=json.loads(manifest_path.read_bytes());candidate=manifest['objects'][owner]
receipt=owner_evidence(ROOT,manifest_path,owner,spec.rva)
assert manifest['inputs'][owner]==digest(source)
compiler=toolchain(ROOT);env=compiler_environment(compiler)
control=compile_control(out,'negative',owner,candidate,negative,env)
variants={name:(ROOT/item['object']).read_bytes() for name,item in [('candidate',candidate),('negative',control)]}
for name,item in [('candidate',candidate),('negative',control)]:assert digest(variants[name])==item['sha256']
bodies={name:linked_body(raw) for name,raw in variants.items()};assert bodies['candidate']!=bodies['negative']
cases=[];controls=Counter()
for index,case in enumerate(oracle.cases()):
 original=oracle.observe(None,case);assert oracle.observe(None,case)==original
 controls.update(check(case,original))
 cases.append(row(str(index)+':'+json.dumps(case,sort_keys=True),original,{name:oracle.observe(body,case) for name,body in bodies.items()}))
required=('defined_fp_and_direction', 'configure_lookup_and_32000_byte_clear', 'backward_clear_preserves_direction', 'four_localized_widths_and_background_nodes', 'cd_width_and_second_background', 'restart_gates_and_option_fonts', 'format_branch_and_text_position', 'font_captured_before_language', 'credit_sprite_positions', 'first_credit_before_count_reload', 'shade_blit_and_restore_order', 'selected_fault_address_width_and_prefix', 'wrapped_font_index_returns', 'invalid_font_alignment_fault_after_format')
assert all(controls[name]>0 for name in required),controls
link=args.production_link.read_bytes()
results=native(out,variants,json.loads(link),Path(__file__).with_name('caller.c'),compiler,env)
result=dict(original_controls=dict(controls),target=oracle.target['sha256'].lower(),
 sources=dict(candidate=digest(source),negative=digest(negative)),cases=cases,native=results,
 candidate_comparison=receipt,control_compilations={'negative':control},production_link_sha256=digest(link))
(out/'result.json').write_text(json.dumps(result,indent=2)+'\n')
failures=[c['case'] for c in cases if not all(c['comparisons']['candidate'][k] for k in ('final_equal','ordered_writes_equal'))]
detections=sum(not c['comparisons']['negative']['final_equal'] for c in cases)
assert not failures and detections>0
assert {name:v['exit_code'] for name,v in results.items()}=={'candidate':0,'negative':181}
print(f'{len(cases)} cases passed,{detections} detected mutation,3456 native original/repeated-original/C scenarios passed.',flush=True)
