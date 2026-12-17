"""Replay wave equations, direct caller windows and both native controls."""
from pathlib import Path
import sys
from unittest.mock import patch

import pefile

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]
import port_leaf_contract as leaf
from matching_core import Coff
from vendor_runtime import game_map, rename_imports
from oracle import CALLS, DATA, MENU, RACE, RANGES, NAMES, Wave, CANDIDATE, digest, factors, words

CONTROLS = {
    MENU: ('menu-transition-wave-v1', ('lighting = gradient[800 * shift + 400 - width / 2 + column];',
                                      '400', '401'), 48),
    RACE: ('race-transition-wave-v1', ('lighting = gradient[800 * shift + 400 - half_width + column];',
                                      '400', '401'), 32),
}
CHECK = leaf.check_linked_call
CALLERS = {MENU: ('decomp/src/menu.c', '_Menu_Tick'),
           RACE: ('decomp/src/race_viewport.c', '_sub_00436990')}


def windows(entry, env):
    def check(image, path, function, caller_obj, caller_symbol, symbol, calls, data, runtime):
        assert caller_symbol == CALLERS[entry][1] and symbol == NAMES[entry]
        assert calls == CALLS[entry] and data == DATA[entry] and set(runtime) == {'__ftol'}
        result = CHECK(image, path, function, caller_obj, caller_symbol, symbol, calls, data, runtime)
        symbols = game_map(path.read_text())
        pe = pefile.PE(str(image), fast_load=True)
        base = pe.OPTIONAL_HEADER.ImageBase
        names = {n: row['address'] for n, row in symbols.items()}
        assert symbols[caller_symbol]['owner'].lower() == Path(CALLERS[entry][0]).with_suffix('.obj').name
        assert symbols[symbol]['owner'].lower() == ('menu.obj' if entry == MENU else 'race.obj')
        for n, provider in [('__CIasin', '87ctriga'), ('__cintrindisp1', '87cdisp'), ('__OP_ASINjmptab', '87triga')]:
            assert symbols[n]['owner'].lower() == 'libc:'+provider+'.obj'
        address = names['__CIasin']
        assert pe.get_data(address-base, 10) == (b'\xba'+words(names['__OP_ASINjmptab'])+b'\xe9'
                                               +words(names['__cintrindisp1']-address-10))
        assert pe.get_data(names['__OP_ASINjmptab']-base, 16) == b'\x04asin'+bytes(8)+b'\x01\x0e\x00'
        numeric = '_g_menuWaveCoefficients' if entry == MENU else '_g_raceWaveCoefficients'
        assert pe.get_data(names[numeric]-base, len(factors(entry))) == factors(entry)

        offsets, spans = [], []
        assert len(result['call_rvas']) == len(RANGES[entry])
        for i, site in enumerate(result['call_rvas']):
            if entry == MENU:
                prefix = b'\x8b\x44\x24\x14\x8b\x4c\x24\x10\x50\x51'
            elif i == 0:
                prefix = (b'\xdd\x05'+words(names['_g_RaceTimer_P2'])+b'\xe8'
                          +words(names['__ftol']-(base+site-1))+b'\x50')
            else:
                prefix = b'\xa1'+words(names['_g_resetMusicVolume552F4C'])+b'\x50'
            start = site-len(prefix)
            span = prefix+b'\xe8'+words(result['leaf_rva']-(site+5))+b'\x83\xc4'+bytes([8 if entry == MENU else 4])
            assert pe.get_data(start, len(span)) == span
            offsets.append(start-result['caller_rva'])
            spans.append(span.hex())
        env['RACING_WAVE_OFFSETS'] = ' '.join(map(str, [int(entry == MENU), *(offsets+[0])[:3]]))
        result.update(wave_windows=spans, caller_offsets=offsets,
                      asin_dispatch=symbols['__CIasin']['owner'], coefficients=factors(entry).hex())
        return result
    return check



def execute(entry):
    key, mutation, frames = CONTROLS[entry]
    owner = 'decomp/src/'+('menu.c' if entry == MENU else 'race.c')
    review = Wave(ROOT, entry)
    run = leaf.native

    def native(out, variants, report, fixture, *args):
        assert args[:4] == (owner, *CALLERS[entry], NAMES[entry])
        production = Path(report['image']).with_name(Path(owner).with_suffix('.obj').name)
        raw = production.read_bytes()
        assert digest(raw) == report['artifact_hashes'][str(production)]
        target = Coff(variants['candidate']).function(NAMES[entry])
        assert target == Coff(raw).function(NAMES[entry])
        if entry == MENU:
            for obj in variants.values():
                # Production already binds the two rand and one delete imports.
                bound, _ = rename_imports(obj)
                assert Coff(bound).function('_Menu_Tick') == Coff(raw).function('_Menu_Tick')
        emu = leaf.bind_body(target, CANDIDATE, CALLS[entry], DATA[entry])
        bulk = review.frames(emu)
        assert len(bulk) == 16
        env = args[5]
        with patch.object(leaf, 'check_linked_call', windows(entry, env)):
            results = run(out, variants, report, fixture, *args)
        for label, result in results.items():
            lines = (out/label/'run.log').read_text().splitlines()
            result.update(lines=lines, fixture_sha256=digest(fixture.read_bytes()))
            if label == 'candidate':
                assert result['exit_code'] == 0 and lines == ['wave frames '+str(frames)], lines
                result['emulated_buffers'] = bulk
            else:
                assert label == 'negative' and result['exit_code'] == 181
                assert lines == ['wave mismatch 0 0 0 3015219145'], lines
        return results

    with patch.object(leaf, 'native', native):
        leaf.run(key, owner, *CALLERS[entry], Path(__file__).with_name('caller.c'),
                 review, {'negative': mutation}, emulated_entry=CANDIDATE, targets=CALLS[entry],
                 data_targets=DATA[entry], runtime=review.runtime)
