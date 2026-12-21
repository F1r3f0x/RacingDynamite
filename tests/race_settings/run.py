"""Replay complete settings persistence with full native completion caller and real file I/O."""
import argparse,json,os,sys
from pathlib import Path
from uuid import uuid4
ROOT=Path(__file__).resolve().parents[2]
sys.path[:0]=[str(ROOT/'tools'),str(ROOT/'tests')]
from oracle import Oracle,CALLS
from matching_build import toolchain
from port_behavior import CONTRACTS,build_contract_owner,owner_evidence
from lisa_port_contract import compiler_environment,mutate_statement
from port_leaf_contract import compile_control
from table_init.contract import digest,row
from native_controls import native
from original_controls import check_original
from collections import Counter
p=argparse.ArgumentParser(description=__doc__);p.add_argument('--production-link',type=Path,required=True);p.add_argument('--owner-manifest',type=Path);args=p.parse_args()
assert os.environ.get('RACING_BUILD_SCRATCH') and __debug__
owner='decomp/src/race_teardown.c';cid='race-settings-v1';spec=CONTRACTS[cid];o=Oracle(ROOT)
out=ROOT/spec.evidence_dir/uuid4().hex;out.mkdir(parents=True);print('Contract evidence:',out,flush=True)
source=(ROOT/owner).read_bytes();negative=mutate_statement(source,'Race_SaveSettings','*(volatile int32_t *)((uint8_t *)&g_gameSavedSettings + offsetof(MenuPersistentSettings, resolution_mode)) = resolution;','resolution','(int32_t)((uint32_t)resolution + 1u)')
mp=args.owner_manifest.resolve() if args.owner_manifest else build_contract_owner(ROOT,owner);manifest=json.loads(mp.read_bytes());candidate=manifest['objects'][owner]
receipt=owner_evidence(ROOT,mp,owner,spec.rva);assert manifest['inputs'][owner]==digest(source)
compiler=toolchain(ROOT);env=compiler_environment(compiler);control=compile_control(out,'negative',owner,candidate,negative,env)
variants={name:(ROOT/item['object']).read_bytes() for name,item in [('candidate',candidate),('negative',control)]}
for name,item in [('candidate',candidate),('negative',control)]:assert digest(variants[name])==item['sha256']
bodies={n:o.linked_body(raw) for n,raw in variants.items()};assert bodies['candidate']!=bodies['negative']
cases=[];original_controls=Counter()
for i,c in enumerate(o.cases()):
 original=o.capture(None,c);assert o.capture(None,c)==original;original_controls.update(check_original(c,original))
 cases.append(row(str(i)+':'+json.dumps(c,sort_keys=True),original,{n:o.capture(body,c) for n,body in bodies.items()}))
 if i%500==0:print('Compared',i,flush=True)
assert all(original_controls[k]>0 for k in ['returned','first_fault','gate_read_order','independent_shuffle','shuffle_disabled','draw_conversion_count','complete_expected_file_payload','publication_before_file_order','first_count_cached','second_count_fresh','between_store_count_fresh','resolution_after_screen_read','resolution_cached_before_store']),original_controls
(out/'model-cases.json').write_text(json.dumps(cases,separators=(',',':'))+'\n')
link=args.production_link.read_bytes();results=native(out,variants,json.loads(link),Path(__file__).with_name('caller.c'),owner,'decomp/src/race_ghost_save.c','_Race_SaveGhostAndStandings','_Race_SaveSettings',compiler,env,CALLS,o.runtime)
result=dict(original_controls=dict(original_controls),original_crt_rng=o.rng_provider,target=o.target['sha256'].lower(),sources=dict(candidate=digest(source),negative=digest(negative)),cases=cases,native=results,candidate_comparison=receipt,control_compilations={'negative':control},production_link_sha256=digest(link))
(out/'result.json').write_text(json.dumps(result,indent=2)+'\n')
failures=[c['case'] for c in cases if not all(c['comparisons']['candidate'][k] for k in ['final_equal','ordered_writes_equal'])];detections=sum(not c['comparisons']['negative']['final_equal'] for c in cases)
assert not failures and detections>0 and {n:v['exit_code'] for n,v in results.items()}=={'candidate':0,'negative':181},(failures,detections,results)
print(str(len(cases))+' cases passed, '+str(detections)+' detected the mutation, and the native caller passed.',flush=True)
