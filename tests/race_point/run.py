"""Verify the complete four-point C transform and observable precision controls."""
import argparse,json,os
from pathlib import Path
import sys
ROOT=Path(__file__).resolve().parents[2]
sys.path[:0]=[str(ROOT/'tools'),str(ROOT/'tests')]
from uuid import uuid4
from port_behavior import CONTRACTS,build_contract_owner,owner_evidence
from port_records import ROOT
from matching_build import toolchain
from lisa_port_contract import compiler_environment,digest,read
from port_leaf_contract import compile_control
from oracle import Oracle
from mutations import wrong,spill
import native_calls,native_controls

def run():
 if not __debug__:raise RuntimeError('Assertions are required')
 parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--production-link',type=Path,required=True);parser.add_argument('--owner-manifest',type=Path);args=parser.parse_args()
 if not os.environ.get('RACING_BUILD_SCRATCH'):parser.error('Use the workspace storage launcher')
 spec=CONTRACTS['race-point-transform-v1'];oracle=Oracle(ROOT);owner='decomp/src/race.c';source=(ROOT/owner).read_bytes();out=ROOT/spec.evidence_dir/uuid4().hex;out.mkdir(parents=True);print('Contract evidence:',out,flush=True)
 manifest_path=args.owner_manifest.resolve() if args.owner_manifest else build_contract_owner(ROOT,owner)
 receipt=owner_evidence(ROOT,manifest_path,owner,spec.rva);manifest=read(manifest_path);assert manifest['inputs'][owner]==digest(source);candidate=manifest['objects'][owner]
 (out/'candidate.json').write_text(json.dumps(receipt,indent=2)+'\n')
 controls={'negative':wrong(source),'spill':spill(source)};env=compiler_environment(toolchain(ROOT));compiled={n:compile_control(out,n,owner,candidate,s,env) for n,s in controls.items()}
 objects={}
 for name,item in dict(candidate=candidate,**compiled).items():
  raw=(ROOT/item['object']).read_bytes();assert digest(raw)==item['sha256'];objects[name]=raw
 bodies={n:oracle.linked_body(raw) for n,raw in objects.items()};assert all(bodies[n]!=bodies['candidate'] for n in controls)
 cases=oracle.compare(bodies)
 failures=[c['case'] for c in cases if not c['comparisons']['candidate']['final_equal'] or not c['comparisons']['candidate']['ordered_writes_equal']]
 detections={n:sum(not c['comparisons'][n]['final_equal'] for c in cases) for n in controls};assert not failures and all(detections.values()),(failures,detections)
 link=args.production_link.read_bytes();native=native_controls.native(out,objects,json.loads(link),Path(__file__).with_name('caller.c'),owner,owner,'_Race_FindVehiclePairContacts',spec.coff_symbol,toolchain(ROOT),env,{},{},{})
 spill_native=native.pop('spill');assert spill_native['exit_code']==181
 for result in native.values():result.update(spill_native=spill_native,spill_compilation=compiled['spill'])
 result=dict(target=oracle.target['sha256'].lower(),sources=dict(candidate=digest(source),**{n:digest(s) for n,s in controls.items()}),cases=cases,native=native,candidate_comparison=receipt,control_compilations=compiled,production_link_sha256=digest(link))
 (out/'result.json').write_text(json.dumps(result,indent=2)+'\n')
 assert {n:r['exit_code'] for n,r in native.items()}=={'candidate':0,'negative':181}
 print(str(len(cases))+' cases passed; '+str(detections['negative'])+' detected mutation, '+str(detections['spill'])+' detected forced spill. Native original/C and both mutations passed.',flush=True)
if __name__=='__main__':run()
