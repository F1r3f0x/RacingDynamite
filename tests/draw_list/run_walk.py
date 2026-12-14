"""Check the installed indirect draw-list entry and its direct submission call."""
import argparse
import json
import os
from pathlib import Path
import struct
import sys
import uuid

import pefile

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from contract import CANDIDATE, SubmitOracle, WalkOracle
from lisa_port_contract import compiler_environment, digest, mutate_statement, read
from matching_build import toolchain
from matching_core import Coff
from port_behavior import CONTRACTS, build_contract_owner, owner_evidence
from port_leaf_contract import bind_body, compile_control, native
from vendor_runtime import game_map

OWNER = 'decomp/src/renderer.c'
WALK, SUBMIT = '_Gfx_SpriteDrawListNative', '_Gfx_SubmitDrawListTriangleRequest'
INSTALL, DISPATCH = '_Gfx_InstallSpriteDispatch', '_Gfx_DrawListDispatch'
SLOT = '_g_spriteDrawList'


def check_dispatch(directory, raw, oracle, submission):
    # The general native helper verifies the direct walk -> submit edge. The
    # game reaches the walker itself through a slot in graphics_dispatch.obj.
    pe = pefile.PE(str(directory / 'smoke.exe'), fast_load=True)
    base = pe.OPTIONAL_HEADER.ImageBase
    symbols = game_map((directory / 'smoke.map').read_text())

    def address(name):
        return symbols[name]['address']

    def verify_body(obj, name, calls, data):
        function = obj.function(name)
        body = bind_body(function, address(name), {s: address(s) for s in calls},
                         {s: address(s) for s in data})
        assert pe.get_data(address(name) - base, len(body)) == body
        return function[1]

    verify_body(Coff(raw), WALK, oracle.targets, oracle.bindings)
    dispatch = Coff((directory / 'graphics_dispatch.obj').read_bytes())
    refs = verify_body(dispatch, DISPATCH, (), [SLOT])
    slot_offset, = [i for i, symbol, kind in refs if symbol == SLOT and kind == 6]
    indirect = address(DISPATCH) + slot_offset - 2 - base
    assert pe.get_data(indirect, 6) == b'\xff\x15' + struct.pack('<I', address(SLOT))
    _, refs = dispatch.function(INSTALL)
    verify_body(dispatch, INSTALL, {s for _, s, k in refs if k == 20}, {s for _, s, k in refs if k == 6})
    offset, = [i for i, symbol, kind in refs if symbol == WALK and kind == 6]
    assert (offset - 4, SLOT, 6) in refs
    store = address(INSTALL) + offset - 6 - base
    assert pe.get_data(store, 10) == b'\xc7\x05' + struct.pack('<II', address(SLOT), address(WALK))
    assert submission['caller_rva'] == address(WALK) - base
    return dict(exit_code=submission['exit_code'], image_sha256=submission['image_sha256'],
                leaf_rva=address(WALK) - base, caller_rva=address(DISPATCH) - base,
                call_rvas=[indirect], slot_rva=address(SLOT) - base, install_store_rva=store,
                submission=submission)


def main():
    if not __debug__ or not os.environ.get('RACING_BUILD_SCRATCH'):
        raise RuntimeError('Run under the storage launcher with assertions enabled')
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--production-link', type=Path, required=True)
    parser.add_argument('--owner-manifest', type=Path)
    args = parser.parse_args()
    spec = CONTRACTS['draw-list-walk-v1']
    oracle, submit = WalkOracle(ROOT), SubmitOracle(ROOT)
    output = ROOT / spec.evidence_dir / uuid.uuid4().hex
    output.mkdir(parents=True)
    print('Contract evidence:', output, flush=True)
    path = args.owner_manifest.resolve() if args.owner_manifest else build_contract_owner(ROOT, OWNER)
    receipt = owner_evidence(ROOT, path, OWNER, spec.rva)
    manifest = read(path)
    source = (ROOT / OWNER).read_bytes()
    assert manifest['inputs'][OWNER] == digest(source)
    compiler = toolchain(ROOT)
    env = compiler_environment(compiler)
    wrong = mutate_statement(source, WALK[1:], 'return 1;', '1', '0')
    candidate = manifest['objects'][OWNER]
    negative = compile_control(output, 'negative', OWNER, candidate, wrong, env)
    variants, bodies = {}, {}
    for name, item in dict(candidate=candidate, negative=negative).items():
        raw = (ROOT / item['object']).read_bytes()
        assert digest(raw) == item['sha256']
        variants[name] = raw
        bodies[name] = bind_body(Coff(raw).function(WALK), CANDIDATE, oracle.targets, oracle.bindings)
    assert bodies['candidate'] != bodies['negative']
    cases = oracle.compare(bodies)
    link = args.production_link.read_bytes()
    direct = native(output, variants, json.loads(link), Path(__file__).with_name('caller.c'),
                    OWNER, OWNER, WALK, SUBMIT, compiler, env, submit.targets, submit.bindings, {})
    results = {k: check_dispatch(output / k, raw, oracle, direct[k]) for k, raw in variants.items()}
    result = dict(target=oracle.target['sha256'].lower(), cases=cases, native=results,
                  sources=dict(candidate=digest(source), negative=digest(wrong)),
                  candidate_comparison=receipt, control_compilations=dict(negative=negative),
                  production_link_sha256=digest(link))
    (output / 'result.json').write_text(json.dumps(result, indent=2) + '\n')
    assert all(c['comparisons']['candidate'][k] for c in cases for k in ('final_equal', 'ordered_writes_equal'))
    detections = sum(not c['comparisons']['negative']['final_equal'] for c in cases)
    assert detections and results['candidate']['exit_code'] == 0 and results['negative']['exit_code'] == spec.negative_exit
    print(f'{len(cases)} cases passed, {detections} detected the mutation, and native dispatch passed.')


if __name__ == '__main__':
    main()
