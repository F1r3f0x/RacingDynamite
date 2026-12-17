"""Check the actual leader call and a compiler-generated camera test call."""
from pathlib import Path
import sys
from unittest.mock import patch

import pefile

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]
import port_leaf_contract as leaf
from matching_core import Coff
from vendor_runtime import game_map
from focus import (Focus, INTRO, LEADER, EDGE, FALLTHROUGH, COEFF, DATA, NAMES,
                   CANDIDATE, digest, words)

OWNER = 'decomp/src/race.c'
CONTROLS = {
    LEADER: ('race-leader-v1', ('if (elapsed > 20)', '20', '19'), 48, '0 20'),
    INTRO: ('race-intro-camera-v1', ('*(volatile uint32_t *)(config + 0xac) = '
                                    '*(const volatile uint32_t *)(racer + 0xfc);',
                                    '0xfc', '0xf8'), 56, '2 2'),
}
CHECK = leaf.check_linked_call
CALLERS = {LEADER: ('decomp/src/race_viewport.c', '_sub_00436990'),
           INTRO: ('decomp/src/race.c', '_Focus_TestCamera')}


def windows(entry, env):
    def check(image, path, function, caller_obj, caller_symbol, symbol, calls, data, runtime):
        assert caller_symbol == CALLERS[entry][1] and symbol == NAMES[entry]
        assert not calls and data == DATA[entry] and not runtime
        symbols = game_map(path.read_text())
        pe = pefile.PE(str(image), fast_load=True)
        base = pe.OPTIONAL_HEADER.ImageBase
        if entry == INTRO:
            caller_obj = (image.parent/'driver.obj').read_bytes()
        result = CHECK(image, path, function, caller_obj, caller_symbol, symbol, calls, data, runtime)
        assert len(result['call_rvas']) == 1 and symbols[symbol]['owner'].lower() == 'race.obj'
        names = {n: row['address'] for n, row in symbols.items()}
        if entry == INTRO:
            assert symbols[caller_symbol]['owner'].lower() == 'driver.obj'
            assert pe.get_data(names['_g_raceIntroCameraCoefficients']-base, len(COEFF)) == COEFF
            result.update(fixture_only=True, coefficients=COEFF.hex())
            env['RACING_FOCUS_OFFSET'] = '-1'
        else:
            assert symbols[caller_symbol]['owner'].lower() == 'race_viewport.obj'
            site = result['call_rva']
            span = (b'\xe8'+words(result['leaf_rva']-site-5)+b'\xa3'+words(names['_g_resultsState601664'])
                    +b'\xa1'+words(names['_g_NumRacers'])+b'\x2b\x05'+words(names['_g_resultsState601664'])
                    +b'\x83\xf8\xff\x0f\x85'+words(FALLTHROUGH-EDGE-30)
                    +b'\x33\xc9\xa1'+words(names['_g_CurrentTrackIndex'])+b'\xc1\xe0\x02\x89\x0d'
                    +words(names['_g_CinematicCameraAngleState'])+b'\x89\x0d'+words(names['_g_leaderVehicle4949A4']))
            assert len(span) == 52 and pe.get_data(site, 52) == span
            env['RACING_FOCUS_OFFSET'] = str(site-result['caller_rva'])
            result.update(fixture_only=False, viewport=span.hex(), offset=site-result['caller_rva'])
        return result
    return check


def execute(entry):
    key, mutation, count, failure = CONTROLS[entry]
    review = Focus(ROOT, entry)
    run = leaf.native

    def native(out, variants, report, fixture, *args):
        assert args[:4] == (OWNER, *CALLERS[entry], NAMES[entry])
        path = Path(report['image']).with_name('race.obj')
        raw = path.read_bytes()
        assert digest(raw) == report['artifact_hashes'][str(path)]
        assert Coff(variants['candidate']).function(NAMES[entry]) == Coff(raw).function(NAMES[entry])
        with patch.object(leaf, 'check_linked_call', windows(entry, args[5])):
            results = run(out, variants, report, fixture, *args)
        for label, result in results.items():
            lines = (out/label/'run.log').read_text().splitlines()
            result.update(lines=lines, fixture_sha256=digest(fixture.read_bytes()))
            if label == 'candidate':
                assert result['exit_code'] == 0 and lines == ['focus cases '+str(count)], lines
            else:
                assert label == 'negative' and result['exit_code'] == 181
                assert lines == ['focus mismatch '+failure], lines
        return results

    with patch.object(leaf, 'native', native):
        leaf.run(key, OWNER, *CALLERS[entry], Path(__file__).with_name('camera.c'), review,
                 {'negative': mutation}, emulated_entry=CANDIDATE, data_targets=DATA[entry])
