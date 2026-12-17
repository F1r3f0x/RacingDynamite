"""Bind complete ownership units to both in-memory replays and native callers."""
from contextlib import ExitStack
from pathlib import Path
import sys
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT/'tools'), str(ROOT/'tests')]
import port_leaf_contract as leaf
from matching_core import Coff
from table_init.contract import CANDIDATE, digest
from vendor_runtime import game_map

import parser3ds
import text_oracle
from parser3ds import CALLS, DATA, SYMBOL

TEXT = '_Gfx_TextMeshLoad'
FORMAT = '_Gfx_LoadMeshByFormat'
READER = '_Gfx_MeshRead3ds'
SPECS = {
    SYMBOL: ('mesh-read-chunk-v1', 'graphics_mesh_reader', 'graphics_mesh_reader',
             READER, 'reader.c', ('face[4u*index] = 3;', '3', '4'),
             '3ds material uv and default triangles, empty root', 'arity mismatch 8 4'),
    TEXT: ('text-mesh-load-v1', 'graphics_text_mesh', 'graphics_resources',
           FORMAT, 'text.c', ('parameters->count12 = face + 1;', '1', '2'),
           'text scenarios 12', 'text mismatch 0 5'),
}


def scoped_binding(objects):
    # The jump table refers to this exact function's internal COFF labels,
    # not mutable image data. No other relocation is inferred here.
    original = leaf.bind_body

    def bind(function, entry, calls, data):
        matches = [obj for obj in objects if obj.function(SYMBOL) == function]
        if len(matches) != 1:
            raise ValueError('Ambiguous switch-table owner')
        labels = matches[0].code_labels(SYMBOL, entry)
        if not labels or data.keys() & labels.keys() or set(calls) != set(CALLS) or set(data) != set(DATA):
            raise ValueError('Expected local labels and the complete extern set')
        if calls[SYMBOL] != entry:
            raise ValueError('Recursive children must enter the same implementation')
        return original(function, entry, calls, data | labels)
    return bind


def execute(symbol):
    contract, name, parent, caller, driver, change, success, failure = SPECS[symbol]
    owner, caller_owner = ('decomp/src/'+s+'.c' for s in (name, parent))
    oracle = text_oracle.Text(ROOT) if symbol == TEXT else parser3ds.Parser(ROOT)
    module = text_oracle if symbol == TEXT else parser3ds
    compile_control, run = leaf.compile_control, leaf.native
    objects = []

    def compile_negative(out, label, source, item, data, env):
        assert label == 'negative' and source == owner and not objects
        negative = compile_control(out, label, source, item, data, env)
        for record in (item, negative):
            raw = (ROOT/record['object']).read_bytes()
            assert digest(raw) == record['sha256'] and '/TC' in record['command']
            objects.append(Coff(raw))
        return negative

    def native(out, variants, report, fixture, *args):
        assert args[:4] == (owner, caller_owner, caller, symbol)
        assert len(objects) == 2
        support = Path(report['image']).parent

        def object_file(base):
            path = support/(base+'.obj')
            raw = path.read_bytes()
            assert digest(raw) == report['artifact_hashes'][str(path)]
            return Coff(raw)

        production = object_file(name)
        candidate = objects[0].function(symbol)
        assert candidate == production.function(symbol)
        assert candidate != objects[1].function(symbol)
        if symbol == SYMBOL:
            assert objects[0].code_labels(symbol, CANDIDATE) == production.code_labels(symbol, CANDIDATE)
            for obj in objects:
                assert obj.function(caller) == production.function(caller)

        results = run(out, variants, report, fixture, *args)
        for label, result in results.items():
            names = game_map((out/label/'smoke.map').read_text())
            assert names[symbol]['owner'].lower() == name+'.obj'
            assert names[caller]['owner'].lower() == parent+'.obj'
            assert len(result['call_rvas']) == 1
            lines = (out/label/'run.log').read_text().splitlines()
            result.update(lines=lines, fixture_sha256=digest(fixture.read_bytes()))
            if label == 'candidate':
                assert result['exit_code'] == 0 and lines == [success], lines
            else:
                assert label == 'negative' and result['exit_code'] == 181 and lines == [failure], lines
        return results

    with ExitStack() as stack:
        stack.enter_context(patch.object(leaf, 'compile_control', compile_negative))
        stack.enter_context(patch.object(leaf, 'native', native))
        if symbol == SYMBOL:
            stack.enter_context(patch.object(leaf, 'bind_body', scoped_binding(objects)))
        leaf.run(contract, owner, caller_owner, caller, Path(__file__).with_name(driver),
                 oracle, {'negative': change}, emulated_entry=CANDIDATE,
                 targets=module.CALLS, data_targets=module.DATA,
                 runtime=oracle.runtime if symbol == SYMBOL else {})
