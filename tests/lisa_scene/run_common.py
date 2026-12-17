"""Replay the complete scene and sampler bodies, including their real VC4.2 RNG."""
import argparse
import json
import os
from pathlib import Path
import struct
import sys
from unittest.mock import patch
from uuid import uuid4

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

import pefile
import port_leaf_contract as leaf
from lisa_command_tables import bind_packet_loop
from lisa_port_contract import compiler_environment, mutate_statement
from matching_build import toolchain
from matching_core import Coff
from oracle import (BASE, CANDIDATE, RNG, SAMPLER, SCENE_CALLS, SCENE_DATA, SEED,
                    TOUCH_CALLS, TOUCH_DATA, Oracle)
from port_behavior import CONTRACTS, build_contract_owner, owner_evidence
from table_init.contract import digest, words
from vendor_runtime import game_map, rename_imports

OWNER = 'decomp/src/lisa3d.c'
SCENE_NAME, TOUCH_NAME = '_Lisa_RenderScene', '_Lisa_TouchRandomMemory'
MENU = '_Menu_DrawCarModel'
CHECK_LINK = leaf.check_linked_call


def bind_owner(raw):
    """Use production packet-loop publication and canonical RNG, changing no code."""
    bound, changed = rename_imports(bind_packet_loop(raw))
    assert changed['_Crt_Random'] == '_rand'
    for name in (SCENE_NAME, TOUCH_NAME):
        code, refs = Coff(raw).function(name)
        canonical = [(off, '_rand' if key == '_Crt_Random' else key, kind)
                     for off, key, kind in refs]
        assert Coff(bound).function(name) == (code, canonical)
    return bound


def check_native(oracle):
    def check(image, map_path, function, caller_obj, caller_symbol, symbol, targets, data, runtime):
        names = game_map(map_path.read_text())
        pe = pefile.PE(str(image), fast_load=True)
        base = pe.OPTIONAL_HEADER.ImageBase
        lisa = (image.parent / 'lisa3d.obj').read_bytes()
        menu = (image.parent / 'menu.obj').read_bytes()
        assert names[MENU]['owner'].lower() == 'menu.obj'
        assert names[SCENE_NAME]['owner'].lower() == names[TOUCH_NAME]['owner'].lower() == 'lisa3d.obj'
        assert Coff(lisa).function(symbol) == function
        assert caller_obj == (menu if oracle.scene else lisa)
        assert caller_symbol == (MENU if oracle.scene else SCENE_NAME)
        assert not runtime
        # The native tests always enter via Menu_DrawCarModel, then exercise
        # the standalone utility directly with a second set of counter values.
        scene = CHECK_LINK(image, map_path, Coff(lisa).function(SCENE_NAME),
                           menu, MENU, SCENE_NAME, SCENE_CALLS, SCENE_DATA, {})
        touch = CHECK_LINK(image, map_path, Coff(lisa).function(TOUCH_NAME), lisa,
                           SCENE_NAME, TOUCH_NAME, {'_rand': RNG}, TOUCH_DATA, {})
        assert len(scene['call_rvas']) == len(touch['call_rvas']) == 1
        # Both actual locked library members must match retail after relocating
        # their sole state word. Verify both accesses in rand and the setter.
        home = None
        providers = {}
        for name, start, length, sites in (('_srand', RNG - 16, 10, (5,)),
                                          ('_rand', RNG, 42, (1, 29))):
            assert names[name]['owner'].lower() == 'libc:rand.obj'
            rva = names[name]['address'] - base
            actual = pe.get_data(rva, length)
            expected = bytearray(oracle.image[start - BASE:start - BASE + length])
            for off in sites:
                assert expected[off:off + 4] == words(SEED)
                address, = struct.unpack_from('<I', actual, off)
                if home is None:
                    home = address
                assert address == home and pe.get_data(home - base, 4) == words(1)
                expected[off:off + 4] = words(address)
            assert actual == bytes(expected)
            providers[name] = dict(owner=names[name]['owner'], rva=rva,
                                   body_sha256=digest(actual), state_rva=home - base)
        result = dict(scene if oracle.scene else touch)
        result.update(menu_to_scene=scene, scene_to_sampler=touch, rng=providers)
        return result
    return check


def execute(scene):
    if not __debug__ or not os.environ.get('RACING_BUILD_SCRATCH'):
        raise RuntimeError('Use the guarded workspace launcher and enabled assertions')
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--production-link', type=Path, required=True)
    parser.add_argument('--owner-manifest', type=Path)
    args = parser.parse_args()
    if scene:
        cid = 'lisa-render-scene-v1'
        mutation = ('Lisa_TouchRandomMemory(iteration < 10 ? 40 : 2);', '40', '39')
    else:
        cid = 'lisa-touch-memory-v1'
        mutation = ('g_lisaMemoryTouchChecksum += (uint32_t)value;', '+=', '-=')
    spec = CONTRACTS[cid]
    oracle = Oracle(ROOT, scene)
    compiler = toolchain(ROOT)
    env = compiler_environment(compiler)
    output = ROOT / spec.evidence_dir / uuid4().hex
    output.mkdir(parents=True)
    print('Contract evidence:', output, flush=True)
    source = (ROOT / OWNER).read_bytes()
    negative = mutate_statement(source, spec.coff_symbol[1:], *mutation)
    mp = args.owner_manifest.resolve() if args.owner_manifest else build_contract_owner(ROOT, OWNER)
    receipt = owner_evidence(ROOT, mp, OWNER, spec.rva)
    manifest = json.loads(mp.read_bytes())
    assert manifest['inputs'][OWNER] == digest(source)
    candidate = manifest['objects'][OWNER]
    control = leaf.compile_control(output, 'negative', OWNER, candidate, negative, env)
    variants, emulated = {}, {}
    for name, item in (('candidate', candidate), ('negative', control)):
        raw = (ROOT / item['object']).read_bytes()
        assert digest(raw) == item['sha256']
        compiler_object = Coff(raw)
        sampler = leaf.bind_body(compiler_object.function(TOUCH_NAME), SAMPLER,
                                 TOUCH_CALLS, TOUCH_DATA)
        render = leaf.bind_body(compiler_object.function(SCENE_NAME), CANDIDATE,
                                SCENE_CALLS, SCENE_DATA)
        variants[name] = bind_owner(raw)
        emulated[name] = {SAMPLER: sampler, CANDIDATE: render}
    entry = CANDIDATE if scene else SAMPLER
    assert emulated['candidate'][entry] != emulated['negative'][entry]
    sibling = SAMPLER if scene else CANDIDATE
    assert emulated['candidate'][sibling] == emulated['negative'][sibling]
    cases = oracle.compare(emulated)

    link = args.production_link.read_bytes()
    report = json.loads(link)
    linked = Path(report['image']).parent / 'lisa3d.obj'
    assert digest(linked.read_bytes()) == report['artifact_hashes'][str(linked)]
    for symbol in (SCENE_NAME, TOUCH_NAME):
        assert Coff(linked.read_bytes()).function(symbol) == Coff(variants['candidate']).function(symbol)
    with patch.object(leaf, 'check_linked_call', check_native(oracle)):
        native = leaf.native(output, variants, report, Path(__file__).with_name('caller.c'),
                             OWNER, 'decomp/src/menu.c' if scene else OWNER,
                             MENU if scene else SCENE_NAME, spec.coff_symbol, compiler, env,
                             SCENE_CALLS if scene else {'_rand': RNG},
                             SCENE_DATA if scene else TOUCH_DATA, {})
    result = dict(target=oracle.target['sha256'].lower(),
                  sources=dict(candidate=digest(source), negative=digest(negative)),
                  cases=cases, native=native, candidate_comparison=receipt,
                  control_compilations={'negative': control}, production_link_sha256=digest(link))
    (output / 'result.json').write_text(json.dumps(result, indent=2) + '\n')
    detections = sum(not c['comparisons']['negative']['final_equal'] for c in cases)
    exits = {name: value['exit_code'] for name, value in native.items()}
    assert detections and exits == {'candidate': 0, 'negative': spec.negative_exit}, (detections, exits)
    print(f'{len(cases)} cases passed, {detections} mutation detections, native exits {exits}')
