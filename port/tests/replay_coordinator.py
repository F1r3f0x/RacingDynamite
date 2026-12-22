"""Compare gear, AI and cached-control requests with Race_StepPhysicsFrame."""
from itertools import product
import struct
import sys

from unicorn import UC_HOOK_CODE
from replay_game_time import ROOT, compare

sys.path.insert(0, str(ROOT / 'tests'))
from race_collision_coordinator.run import (CoordinatorOracle, ENTRY, RACERS, RACER_STRIDE,
                                            PLAYERS, PLAYER_STRIDE)


def main():
    oracle = CoordinatorOracle()
    vm = oracle.engine(None)

    def configure(cpu, *_):
        # Leave the other driver human so all sink requests belong to this slot.
        for i in range(2):
            base = RACERS + i*RACER_STRIDE
            cpu.mem_write(PLAYERS + i*PLAYER_STRIDE + 4, struct.pack('<i', kind if i == slot else 0))
            cpu.mem_write(base + 0x528, struct.pack('<i', finished))
            cpu.mem_write(base + 0x604, struct.pack('<i', follow if i == slot else 0))
            cpu.mem_write(base + 0x27c, struct.pack('<i', gear))

    vm.uc.hook_add(UC_HOOK_CODE, configure, begin=ENTRY, end=ENTRY)
    cases, expected = [], []
    for slot, mode, kind, (finished, follow), (automatic, gear), (toggle, cursor), timer in product(
            range(2), (2, 3, 4), (0, 1, 2), ((0, 0), (1, 0), (1, 1)), ((0, 1), (1, 0), (1, 2)),
            ((0, 0), (1, 0), (1, 1)), (-1., 0., 170., 170.001)):
        result = oracle.observe(vm, True, n=2, parity=toggle, selected=cursor, net=mode,
                                gear_auto=automatic, timer_p2=timer, r2_x=150, r2_z=205)
        events = result['accesses']
        assert ('pair', 0, 1) in events
        assert result['final']['parity'] == 1-toggle
        assert result['final']['sel'] == (cursor+1-toggle) % 2
        if kind != 2 and not (mode == 4 and kind == 1):
            assert ('after_int', slot) in events
        actions = [e for e in events if e[0] in ('gear', 'ai', 'sink')]
        request = 0
        for event in actions:
            if event == ('gear', slot):
                request |= 1
            elif event == ('ai', slot):
                request |= 2
            else:
                assert event == ('sink', 0x1f02, 0, 0, 0), event
                request |= 4
        cases.append((toggle, cursor, slot, mode, kind, automatic, gear, follow, timer))
        expected.append([request])
    compare('--ai-dispatch', cases, expected)


if __name__ == '__main__':
    main()
