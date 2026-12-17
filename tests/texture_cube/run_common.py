"""Check both filter call edges or race setup -> cache -> shared RGB search."""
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
from oracle import (AUX, BLOCK, CACHE, CALLS, CANDIDATE, DATA, F2, NEAREST, Review)
from table_init.contract import digest, words
from vendor_runtime import game_map

OWNER = 'decomp/src/lisa3d.c'
SELECT, RACE = '_Lisa_SelectTextureFilter', '_Race_InitSceneAndCars'
NAMES = {F2: '_Lisa_FilterTexture2x2', BLOCK: '_Lisa_FilterTextureBlock',
         CACHE: '_Lisa_LoadOrCreateShadingTable', NEAREST: '_Lisa_FindNearestRGB24'}
ROUND = ('int32_t value = sum[channel] + error[channel] + 8;', '8', '24')
CONFIG = {
    F2: ('texture-box-v1', ROUND, 'filter mismatch 0 0 0'),
    BLOCK: ('texture-block-v1', ROUND, 'filter mismatch 1 0 0'),
    NEAREST: ('palette-nearest-v1', ('best = work.index;', 'work.index', 'work.index+1'),
              'cube mismatch 0'),
    CACHE: ('texture-cache-v1', ('_ultoa(checksum & 0xffff, checksum_text, 16);',
                                 '0xffff', '0x7fff'), 'cache path mismatch 1')
}
CHECK = leaf.check_linked_call


def caller(entry):
    if entry in (F2, BLOCK):
        return 'decomp/src/lisa_palette_filters.c', SELECT, 'filters.c'
    if entry == NEAREST:
        return OWNER, NAMES[CACHE], 'shading.c'
    return 'decomp/src/race_scene_init.c', RACE, 'shading.c'


def check_edges(entry, env):
    def check(image, map_path, function, caller_obj, caller_symbol, symbol, calls, data, runtime):
        assert caller_symbol == caller(entry)[1] and symbol == NAMES[entry] and not runtime
        lisa = (image.parent / 'lisa3d.obj').read_bytes()
        obj = Coff(lisa)
        names = game_map(map_path.read_text())
        assert function == obj.function(symbol)
        assert caller_obj == (image.parent / Path(caller(entry)[0]).with_suffix('.obj').name).read_bytes()

        def edge(n, raw, direct):
            assert names[NAMES[n]]['owner'].lower() == 'lisa3d.obj'
            result = CHECK(image, map_path, obj.function(NAMES[n]), raw, direct,
                           NAMES[n], CALLS[n], DATA[n], {})
            assert len(result['call_rvas']) == 1
            return result

        if entry in (F2, BLOCK):
            assert names[SELECT]['owner'].lower() == 'lisa_palette_filters.obj'
            edges = {n: edge(n, caller_obj, SELECT) for n in (F2, BLOCK)}
            result = dict(edges[entry])
            result.update(filter_edges=edges)
            return result

        assert names[RACE]['owner'].lower() == 'race_scene_init.obj'
        race = (image.parent / 'race_scene_init.obj').read_bytes()
        cache = edge(CACHE, race, RACE)
        search = edge(NEAREST, lisa, NAMES[CACHE])
        code, refs = Coff(race).function(RACE)
        start = cache['call_rva'] - 10
        offset = start - cache['caller_rva']
        span = code[offset:offset+18]
        reloc = [(i-offset, n, k) for i, n, k in refs if offset <= i < offset+18]
        assert sorted(reloc) == [(1, '_g_pTrackCOL', 6), (11, NAMES[CACHE], 20)]
        assert span == b'\xa1'+words(0)+b'\x83\xc0\x08\x50\x56\xe8'+words(0)+b'\x83\xc4\x08'
        pe = pefile.PE(str(image), fast_load=True)
        linked = leaf.bind_body((span, reloc), pe.OPTIONAL_HEADER.ImageBase+start,
                                {NAMES[CACHE]: names[NAMES[CACHE]]['address']},
                                {'_g_pTrackCOL': names['_g_pTrackCOL']['address']})
        assert pe.get_data(start, len(linked)) == linked
        result = dict(cache if entry == CACHE else search)
        result.update(race_to_cache=cache, cache_to_search=search,
                      setup_offset=offset, linked_span=linked.hex())
        env['RACING_CUBE_START'] = str(offset)
        return result
    return check


def execute(entry):
    key, change, wrong = CONFIG[entry]
    owner, caller_name, driver = caller(entry)
    oracle = Review(ROOT, entry)
    # The cache uses the shared, freshly linked production RGB search.
    # Both independently compiled objects must provide exactly that helper.
    link = Path(sys.argv[sys.argv.index('--production-link')+1])
    report = json.loads(link.read_bytes())
    path = Path(report['image']).parent / 'lisa3d.obj'
    assert digest(path.read_bytes()) == report['artifact_hashes'][str(path)]
    production = Coff(path.read_bytes())
    if entry == CACHE:
        oracle.aux = leaf.bind_body(production.function(NAMES[NEAREST]), AUX, {}, {})
    native_run = leaf.native

    def native(out, variants, link_report, fixture, *args):
        assert link_report == report
        bound = {}
        for name, raw in variants.items():
            bound[name] = bind_packet_loop(raw)
            for fn in NAMES.values():
                actual = Coff(bound[name]).function(fn)
                assert actual == Coff(raw).function(fn)
                if name == 'candidate' or fn != NAMES[entry]:
                    assert actual == production.function(fn)
        env = args[5]
        with patch.object(leaf, 'check_linked_call', check_edges(entry, env)):
            results = native_run(out, bound, report, fixture, *args)
        for name, result in results.items():
            lines = (out / name / 'run.log').read_text().splitlines()
            result.update(lines=lines, fixture_sha256=digest(fixture.read_bytes()))
            positive = 'filter scenarios 40' if entry in (F2, BLOCK) else 'cache scenarios 5'
            assert lines == [positive if name == 'candidate' else wrong], lines
        return results

    with patch.object(leaf, 'native', native):
        leaf.run(key, OWNER, owner, caller_name, Path(__file__).with_name(driver), oracle,
                 {'negative': change}, emulated_entry=CANDIDATE, targets=CALLS[entry],
                 data_targets=DATA[entry])
