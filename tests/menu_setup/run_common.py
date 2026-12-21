"""Replay one reviewed initializer, verifying the full native startup chain."""
import json
from pathlib import Path
import sys
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]
import port_leaf_contract as leaf
from lisa_command_tables import bind_packet_loop
from matching_core import Coff
from menu_configuration_image import verify_linked
from table_init.contract import CANDIDATE, digest
from vendor_runtime import game_map, rename_imports
from windows_tracking import inventory, load_target

import config
import engine
import oracle
from config import CONFIG
from engine import ENGINE
from oracle import ASSETS, SCENE

LISA, MENU = 'decomp/src/lisa3d.c', 'decomp/src/menu.c'
START, KEY = '_Menu_InitMenuData', '_Menu_ProcessPageKey'
NAME = {ENGINE: '_Lisa_InitEngineMemory', CONFIG: '_Menu_InitConfiguration', **oracle.NAMES}
PARENT = {ENGINE: START, ASSETS: START, CONFIG: NAME[ASSETS], SCENE: KEY}
CALLS = {ENGINE: engine.CALLS, CONFIG: config.CALLS, **oracle.CALLS}
DATA = {ENGINE: engine.DATA, CONFIG: config.DATA, **oracle.DATA}
CONTROLS = {
    ENGINE: ('lisa-engine-setup-v1', ('view->depth_bias = 44;', '44', '45'), '2 0 0'),
    ASSETS: ('menu-asset-setup-v1', ('g_menuPageRedrawRequired = 1;', '1', '2'), '27 0 7'),
    CONFIG: ('menu-configuration-v1', ('g_menuPageRuntime.route_count = 25;', '25', '24'), '20 0 7'),
    SCENE: ('menu-scene-setup-v1', ('camera->position[1].words.high = 0x40913000;',
                                   '0x40913000', '0x40913001'), '37 4 7'),
}
CHECK = leaf.check_linked_call


def canonical(name):
    return '??2@YAPAXI@Z' if name == '_Crt_New' else name


def owner(entry):
    return LISA if entry == ENGINE else MENU


def check_all(entry):
    """Check the four direct call operands, linked bodies and their providers."""
    def check(image, path, function, caller_obj, caller_symbol, symbol, calls, data, runtime):
        assert caller_symbol == PARENT[entry] and symbol == NAME[entry]
        assert calls == {canonical(k): v for k, v in CALLS[entry].items()}
        assert data == DATA[entry] and not runtime
        names = game_map(path.read_text())
        assert names['_calloc']['owner'].lower() == 'libc:calloc.obj'
        assert names[canonical('_Crt_New')]['owner'].lower() == 'libc:new.obj'
        assert caller_obj == (image.parent/'menu.obj').read_bytes()
        edges = {}
        for key, fn in NAME.items():
            filename = Path(owner(key)).with_suffix('.obj').name
            assert names[fn]['owner'].lower() == filename
            assert names[PARENT[key]]['owner'].lower() == 'menu.obj'
            body = Coff((image.parent/filename).read_bytes()).function(fn)
            if key == entry:
                assert body == function
            targets = {canonical(k): v for k, v in CALLS[key].items()}
            edges[fn] = CHECK(image, path, body, caller_obj, PARENT[key], fn, targets, DATA[key], {})
            assert len(edges[fn]['call_rvas']) == 1
        return dict(edges[symbol], startup_edges=edges)
    return check


def execute(entry):
    key, change, failure = CONTROLS[entry]
    if entry == ENGINE:
        review = engine.Engine(ROOT)
    elif entry == CONFIG:
        review = config.Configuration(ROOT)
    else:
        review = oracle.Menu(ROOT, entry)
    run = leaf.native

    def native(out, variants, report, fixture, *args):
        assert args[:4] == (owner(entry), MENU, PARENT[entry], NAME[entry])
        image = Path(report['image'])

        def artifact(name):
            path = image.with_name(name)
            raw = path.read_bytes()
            assert digest(raw) == report['artifact_hashes'][str(path)]
            return raw

        production = Coff(artifact(Path(owner(entry)).with_suffix('.obj').name))
        bound = {}
        for label, raw in variants.items():
            prepared = bind_packet_loop(raw) if entry == ENGINE else raw
            bound[label] = rename_imports(prepared)[0]
            for other, fn in NAME.items():
                if owner(other) != owner(entry):
                    continue
                code, refs = Coff(raw).function(fn)
                body = Coff(bound[label]).function(fn)
                assert body == (code, [(i, canonical(n), t) for i, n, t in refs])
                if label == 'candidate' or other != entry:
                    assert body == production.function(fn)

        # Resolve settings, writable pages and resource pointers back to the
        # authenticated retail image as well as testing their dynamic effects.
        if entry == CONFIG:
            _, original = load_target(ROOT)
            definitions = json.loads((ROOT/'decomp/matching.json').read_bytes())['global_symbols']
            functions = {'_'+f['symbol_name']: 0x400000+f['rva'] for f in inventory(ROOT)}
            layout = verify_linked(original, artifact(image.name), game_map(artifact('link.map').decode()),
                                   production, definitions, functions)
            assert layout['verified_bytes'] == 76436 and layout['verified_pointers'] == 3473
        # The emulator takes the C declarations; the linker sees the
        # canonical operator-new symbol from rename_imports above.
        assert args[6] == CALLS[entry] and len(args) == 9
        linked_calls = {canonical(n): v for n, v in args[6].items()}
        assert len(linked_calls) == len(args[6])
        native_args = (*args[:6], linked_calls, *args[7:])
        with patch.object(leaf, 'check_linked_call', check_all(entry)):
            results = run(out, bound, report, fixture, *native_args)
        for label, result in results.items():
            lines = (out/label/'run.log').read_text().splitlines()
            result.update(lines=lines, fixture_sha256=digest(fixture.read_bytes()))
            if label == 'candidate':
                assert result['exit_code'] == 0 and lines == ['startup scenarios 4; scene via page 21'], lines
                if entry == CONFIG:
                    result['production_layout'] = layout
            else:
                assert label == 'negative' and result['exit_code'] == 181
                assert lines == ['startup mismatch '+failure], lines
        return results

    with patch.object(leaf, 'native', native):
        leaf.run(key, owner(entry), MENU, PARENT[entry], Path(__file__).with_name('caller.c'),
                 review, {'negative': change}, emulated_entry=CANDIDATE,
                 targets=CALLS[entry], data_targets=DATA[entry])
