"""Retain the production texture graph in each independent caller test."""
import json
from pathlib import Path
import sys
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]
import pefile
from lisa_command_tables import bind_packet_loop
from matching_core import Coff
import port_leaf_contract as leaf
from oracle import TABLE
from producer import (MIP, SPAN, F2, BLOCK, CHILDREN, CALLS, DATA, CANDIDATE,
                      Producer, NAMES, digest)
from vendor_runtime import game_map

OWNER = 'decomp/src/lisa3d.c'
RACE = '_Race_InitSceneAndCars'
CONFIG = {
    MIP: ('texture-mip-v1', ('expanded[0] = source;', 'source', 'source+1'), 'binding mismatch 0'),
    SPAN: ('texture-expand-v1',
           ('int32_t value = (4-u)*left[channel] + u*right[channel] + error[channel] + 8;',
            '8', '24'), 'pattern mismatch 1 0 0')
}
CHECK = leaf.check_linked_call


def caller(entry):
    if entry == MIP:
        return 'decomp/src/race_scene_init.c', RACE
    return OWNER, NAMES[MIP]


def verify(entry, env, ftol):
    def check(image, map_path, function, caller_obj, caller_symbol, symbol, calls, data, runtime):
        assert caller_symbol == caller(entry)[1] and symbol == NAMES[entry]
        assert caller_obj == (image.parent / Path(caller(entry)[0]).with_suffix('.obj').name).read_bytes()
        names = game_map(map_path.read_text())
        lisa = (image.parent / 'lisa3d.obj').read_bytes()
        race = (image.parent / 'race_scene_init.obj').read_bytes()
        obj = Coff(lisa)
        assert function == obj.function(symbol)
        assert names[RACE]['owner'].lower() == 'race_scene_init.obj'
        assert all(names[n]['owner'].lower() == 'lisa3d.obj' for n in NAMES.values())
        edges = {MIP: CHECK(image, map_path, obj.function(NAMES[MIP]), race, RACE, NAMES[MIP],
                            CALLS[MIP], DATA[MIP], ftol)}
        for n in (SPAN, F2, BLOCK):
            edges[n] = CHECK(image, map_path, obj.function(NAMES[n]), lisa, NAMES[MIP], NAMES[n],
                             CALLS.get(n, {}), DATA.get(n, TABLE), {})
            assert len(edges[n]['call_rvas']) == 1
        # This is the middle race call: track color data +8, signed byte
        # count /256, 64x64, levels=3, weight=800, base texture sheet.
        assert len(edges[MIP]['call_rvas']) == 3
        code, refs = Coff(race).function(RACE)
        start = edges[MIP]['call_rvas'][1]-53
        offset = start - edges[MIP]['caller_rva']
        span = code[offset:offset+61]
        reloc = [(i-offset, n, k) for i, n, k in refs if offset <= i < offset+61]
        assert sorted(reloc) == [(1, '_g_pTrackCOL', 6), (11, '_g_raceTrackTextureBytes54F974', 6),
                                 (29, '_g_lisaTextureSheets', 6), (54, NAMES[MIP], 20)]
        assert span.hex() == ('a10000000083c0085056a1000000009981e2ff00000003c2c1f8088b0d00000000'
                              '506a406a406a036a00bb04000000682003000051e80000000083c424')
        pe = pefile.PE(str(image), fast_load=True)
        linked = leaf.bind_body((span, reloc), pe.OPTIONAL_HEADER.ImageBase+start,
                                {NAMES[MIP]: names[NAMES[MIP]]['address']},
                                {n: names[n]['address'] for _, n, k in reloc if k == 6})
        assert pe.get_data(start, 61) == linked
        env['RACING_MIP_START'] = str(offset)
        result = dict(edges[entry])
        result.update(edges=edges, race_offset=offset, linked_span=linked.hex())
        return result
    return check


def execute(entry):
    key, change, wrong = CONFIG[entry]
    oracle = Producer(ROOT, entry)
    link = Path(sys.argv[sys.argv.index('--production-link')+1])
    report = json.loads(link.read_bytes())
    path = Path(report['image']).parent / 'lisa3d.obj'
    assert digest(path.read_bytes()) == report['artifact_hashes'][str(path)]
    production = Coff(path.read_bytes())
    if entry == MIP:
        for k, address in CHILDREN.items():
            oracle.children[k] = leaf.bind_body(production.function(NAMES[k]), address,
                                                CALLS.get(k, {}), DATA.get(k, TABLE))
    native_run = leaf.native

    def native(out, variants, link_report, fixture, *args):
        assert report == link_report
        bound = {}
        for name, raw in variants.items():
            bound[name] = bind_packet_loop(raw)
            for fn in NAMES.values():
                code = Coff(bound[name]).function(fn)
                assert code == Coff(raw).function(fn)
                if name == 'candidate' or fn != NAMES[entry]:
                    assert code == production.function(fn)
        with patch.object(leaf, 'check_linked_call', verify(entry, args[5], oracle.runtime)):
            results = native_run(out, bound, report, fixture, *args)
        for name, result in results.items():
            lines = (out / name / 'run.log').read_text().splitlines()
            result.update(lines=lines, fixture_sha256=digest(fixture.read_bytes()))
            assert lines == ['producer scenarios 6' if name == 'candidate' else wrong], lines
        return results

    with patch.object(leaf, 'native', native):
        leaf.run(key, OWNER, *caller(entry), Path(__file__).with_name('produce.c'), oracle,
                 {'negative': change}, emulated_entry=CANDIDATE,
                 targets=CALLS[entry], data_targets=DATA[entry],
                 runtime=oracle.runtime if entry == MIP else {})
