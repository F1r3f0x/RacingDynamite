"""Bind real race packet functions to the adjacent dispatcher call spans."""
from pathlib import Path
import sys
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]
import pefile
import port_leaf_contract as leaf
from matching_core import Coff
from oracle import CALLS, CANDIDATE, DATA, RX, TX, Review
from table_init.contract import digest
from vendor_runtime import game_map

MENU = 'decomp/src/menu.c'
DISPATCH = '_Game_StateDispatcher'
NAMES = {TX: '_Menu_SendRaceState', RX: '_Menu_ReceiveRaceState'}
CONFIG = {
    TX: ('race-packet-send-v1', ('packet->type = 5;', '5', '4'), 1),
    RX: ('race-packet-receive-v1', ('racer->field_4848 = 1;', '1', '2'), 2),
}
CHECK = leaf.check_linked_call


def verify(entry, env):
    def check(image, map_path, function, caller_obj, caller_symbol, symbol, calls, data, runtime):
        assert caller_symbol == DISPATCH and symbol == NAMES[entry]
        assert caller_obj == (image.parent / 'game_state.obj').read_bytes()
        menu = Coff((image.parent / 'menu.obj').read_bytes())
        assert function == menu.function(symbol)
        providers = {n: CHECK(image, map_path, menu.function(NAMES[n]), caller_obj, DISPATCH,
                              NAMES[n], CALLS[n], DATA[n], {}) for n in (TX, RX)}
        result = dict(providers[entry])
        result['pair'] = providers
        # Verify both argument setups and cleanups in the linked caller,
        # including the high word of the raw elapsed-time argument.
        names = game_map(map_path.read_text())
        assert names[DISPATCH]['owner'].lower() == 'game_state.obj'
        assert all(names[n]['owner'].lower() == 'menu.obj' for n in NAMES.values())
        pe = pefile.PE(str(image), fast_load=True)
        base = pe.OPTIONAL_HEADER.ImageBase
        code, refs = Coff(caller_obj).function(DISPATCH)
        start = providers[TX]['call_rva'] - 18
        end = providers[RX]['call_rva'] + 8
        offset = start - result['caller_rva']
        assert end - start == 66 and offset >= 0
        span = code[offset:offset+66]
        relocations = [(at-offset, key, k) for at, key, k in refs if offset <= at < offset+66]
        assert sorted(relocations) == [
            (1, '_g_pVehicleCameraStates', 6), (8, '_g_pGameRacerStates', 6),
            (14, '_g_raceNetworkState', 6), (19, NAMES[TX], 20),
            (28, '_g_raceOrderingElapsedTime5285D8', 6),
            (34, '_g_raceOrderingElapsedTime5285D8', 6),
            (39, '_g_pVehicleCameraStates', 6), (47, '_g_pGameRacerStates', 6),
            (54, '_g_raceNetworkState', 6), (59, NAMES[RX], 20)]
        assert span[23:26] == b'\x83\xc4\x0c' and span[63:66] == b'\x83\xc4\x14'
        assert span[28:32] == b'\x04\0\0\0'
        linked = leaf.bind_body((span, relocations), base+start,
                                {k: names[k]['address'] for _, k, t in relocations if t == 20},
                                {k: names[k]['address'] for _, k, t in relocations if t == 6})
        assert pe.get_data(start, 66) == linked
        result.update(dispatcher_offset=offset, linked_span=linked.hex())
        env['RACING_PAIR_START'] = str(offset)
        return result
    return check


def execute(entry):
    contract, change, wrong = CONFIG[entry]
    original_native = leaf.native

    def native(out, variants, report, fixture, owner, caller_owner, caller,
               symbol, compiler, env, calls, data, runtime):
        with patch.object(leaf, 'check_linked_call', verify(entry, env)):
            outputs = original_native(out, variants, report, fixture, owner, caller_owner, caller,
                                      symbol, compiler, env, calls, data, runtime)
        for name, result in outputs.items():
            lines = (out / name / 'run.log').read_text().splitlines()
            result.update(lines=lines, fixture_sha256=digest(fixture.read_bytes()))
            if name == 'candidate':
                assert lines == ['packet scenarios 24'], lines
            else:
                assert name == 'negative' and lines == [f'packet mutation {wrong} 3 0'], lines
        return outputs

    with patch.object(leaf, 'native', native):
        leaf.run(contract, MENU, 'decomp/src/game_state.c', DISPATCH,
                 Path(__file__).with_name('caller.c'), Review(ROOT, entry), {'negative': change},
                 emulated_entry=CANDIDATE, targets=CALLS[entry], data_targets=DATA[entry])
