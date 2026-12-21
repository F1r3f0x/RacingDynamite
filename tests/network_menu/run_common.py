"""Verify each complete menu/network owner, mutation and linked caller span."""
from pathlib import Path
import json
import sys
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]
import pefile
import port_leaf_contract as leaf
from matching_core import Coff
from oracle import (BASE, CALLS, CANDIDATE, DATA_ADDR, ENUM_N, IDS, LIMIT, LOBBY,
                    POLL, SYNC, Oracle)
from table_init.contract import digest, row, words
from vendor_runtime import game_map

TICK, FRAME = '_Menu_Tick', '_Menu_DrawPageFrame'
SYNC_NAME, LOBBY_NAME = '_Menu_SyncMultiplayerTransition', '_Menu_NetworkLobbyTick'
MENU, NET = 'decomp/src/menu.c', 'decomp/src/network.c'
CHECK = leaf.check_linked_call
POLL_DATA = {k: v for k, v in DATA_ADDR.items() if k.startswith(('_g_network', '_Network_'))}
MENU_DATA = {k: v for k, v in DATA_ADDR.items() if k in (
    '_g_menuNetworkSessionPlayerCount', '_g_menuNetworkHostPeerSlot', '_g_menuNetworkLobbyTickCounter',
    '_g_networkPlayerCount', '_g_logStringFormat')}
SYNC_DATA = {k: v for k, v in MENU_DATA.items() if k != '_g_menuNetworkLobbyTickCounter'}
SYNC_DATA['_g_menuNetworkPacketBuffer'] = DATA_ADDR['_g_menuNetworkPacketBuffer']
LOBBY_DATA = dict(MENU_DATA, **{k: DATA_ADDR[k] for k in
                              ('_g_networkLocalState', '_g_menuLobbyPacket', '_g_menuSelectedCarPreviewIndex')})
LOBBY_CALLS = {k: v for k, v in CALLS.items() if k != '_Menu_FilterCarIndex'}
CONFIG = {
    POLL: ('network-poll-v1', NET, SYNC_NAME, {}, POLL_DATA,
           ('*next_active++ = 1;', '1', '2'), 51, 3),
    SYNC: ('menu-sync-v1', MENU, TICK, CALLS, SYNC_DATA,
           ('g_menuNetworkPacketBuffer[0] = 8;', '8', '9'), 103, 1),
    LOBBY: ('menu-lobby-v1', MENU, FRAME, LOBBY_CALLS, LOBBY_DATA,
            ('work.host.type = 6;', '6', '5'), 176, 2),
}


class Review(Oracle):
    def compare(self, bodies):
        cases, errors, markers = [], set(), set()
        for c in self.cases():
            original = self.observe(None, c)
            assert original == self.observe(None, c)
            if c.get('fault') and original['final']['faults']:
                errors.add(c['fault'])
            if self.entry == POLL and 'eax' in original['final']:
                markers.add(original['final']['eax'])
            for item in original['accesses']:
                if item[0] == 'send':
                    markers.add(item[3])
            outcomes = {k: self.observe(v, c) for k, v in bodies.items()}
            cases.append(row(json.dumps(c, sort_keys=True), original, outcomes))
        assert len(cases) == len({case['case'] for case in cases}) == CONFIG[self.entry][6]
        if self.entry == POLL:
            assert len(errors) == 10 and markers == {1, 3000, 3010, 3020, 3250}
        else:
            assert errors == {'settings', 'state', 'count', 'packet'}
            assert markers == ({4} if self.entry == SYNC else {8, 27, 244})
        if self.entry == LOBBY:
            mismatches = 0
            for case in cases:
                before = case['original']['final']['outbound']
                after = case['comparisons']['negative']['final']['outbound']
                assert len(before) == len(after)
                for original, mutant in zip(before, after):
                    if original != mutant:
                        assert original[1] == 244 and original[:2] == mutant[:2]
                        assert original[2][:8] == '06000000' and mutant[2][:8] == '05000000'
                        assert original[2][8:] == mutant[2][8:]
                        mismatches += 1
            assert mismatches
        return cases


def linked(entry, env):
    def check(image, map_path, function, caller_obj, caller_symbol, symbol, calls, data, runtime):
        result = CHECK(image, map_path, function, caller_obj, caller_symbol, symbol, calls, data, runtime)
        names = game_map(map_path.read_text())
        pe = pefile.PE(str(image), fast_load=True)
        base = pe.OPTIONAL_HEADER.ImageBase
        assert names[symbol]['owner'].lower() == ('network.obj' if entry == POLL else 'menu.obj')
        assert caller_obj == (image.parent / 'menu.obj').read_bytes()
        if entry == POLL:
            # The actual menu entry point calls transition sync, which polls
            # on mode 4. Verify both links before running that caller span.
            outer = CHECK(image, map_path, Coff(caller_obj).function(SYNC_NAME),
                          caller_obj, TICK, SYNC_NAME, CALLS, SYNC_DATA, {})
            result['transition'] = outer
        else:
            outer = result
        assert len(outer['call_rvas']) == 1
        start = outer['call_rva'] - 10
        offset = start - outer['caller_rva']
        assert offset >= 0
        actual = pe.get_data(start, 18)
        expected = (b'\x68' + words(names['_g_menuPersistentSettings']['address']) +
                    b'\x68' + words(names['_g_menuCarNetworkState']['address'] + 48) +
                    b'\xe8' + words(outer['leaf_rva'] - (start + 15)) + b'\x83\xc4\x08')
        assert actual == expected
        result.update(launch_span=actual.hex(), launch_offset=offset)
        # Both overflow aliases are observable, even though the native cases
        # below stay inside the ordinary slot range.
        for key, addr in POLL_DATA.items():
            if key.startswith('_g_network') and key != '_g_networkSession':
                assert names[key]['address'] - names['_g_networkPlayerIds']['address'] == addr - IDS
        assert LIMIT == IDS + 4*23 and ENUM_N == DATA_ADDR['_g_networkPlayerRecords'] + 100*23
        env['RACING_MENU_CALL_OFFSET'] = str(offset)
        if entry == LOBBY:
            env['RACING_MENU_LOBBY'] = '1'
        else:
            env.pop('RACING_MENU_LOBBY', None)
        return result
    return check


def execute(entry):
    contract, owner, caller, calls, data, mutation, _, wrong = CONFIG[entry]
    run = leaf.native

    def native(out, variants, report, fixture, owner_path, caller_path, caller_name,
               symbol, compiler, env, targets, data_targets, runtime):
        with patch.object(leaf, 'check_linked_call', linked(entry, env)):
            results = run(out, variants, report, fixture, owner_path, caller_path, caller_name,
                          symbol, compiler, env, targets, data_targets, runtime)
        for key, result in results.items():
            lines = (out / key / 'run.log').read_text().splitlines()
            result.update(lines=lines, driver_sha256=digest(fixture.read_bytes()))
            if key == 'candidate':
                assert lines == ['menu scenarios 18' if entry == LOBBY else 'menu scenarios 22'], lines
            else:
                assert key == 'negative' and len(lines) == 1, lines
                assert lines[0].split()[:5] == ['menu', 'mismatch', '4' if entry == POLL else '3',
                                                 '0', str(wrong)], lines
        return results

    with patch.object(leaf, 'native', native):
        leaf.run(contract, owner, MENU, caller, Path(__file__).with_name('caller.c'),
                 Review(ROOT, entry), {'negative': mutation}, emulated_entry=CANDIDATE,
                 targets=calls, data_targets=data)
