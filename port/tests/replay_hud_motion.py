"""Compare displaced HUD and speedometer anchors with the Windows random stream."""
from itertools import product
import struct
import subprocess
import sys

from unicorn.x86_const import UC_X86_REG_FPCW
from replay_road import ROOT

sys.path.insert(0, str(ROOT / 'tests'))
from race_player_hud.run import HudOracle, PLAYERS, PLAYER_STRIDE
from race_results_helpers import run_speed


def main():
    hud = HudOracle()
    speed = run_speed.SpeedoOracle()
    outer, dial = hud.engine(None), speed.engine(None)
    write_outer, write_dial = outer.write, dial.write

    def player_write(address, data):
        # Retain the executable's own RNG instead of the fixture's constant.
        if address == 0x446180:
            # The shared Windows harness resets to extended precision.
            outer.uc.reg_write(UC_X86_REG_FPCW, 0x27f)
            write_outer(0x4bb08c, struct.pack('<I', seed))
            return
        if address == PLAYERS + PLAYER_STRIDE * player + 0x2c:
            data = struct.pack('<4i', *viewport)
        write_outer(address, data)

    def speed_write(address, data):
        if address == run_speed.PLAYERS + 0x2c:
            dial.uc.reg_write(UC_X86_REG_FPCW, 0x27f)
            data = struct.pack('<4i', *viewport)
        write_dial(address, data)

    outer.write = player_write
    dial.write = speed_write
    cases, expected = [], []
    views = [(0, 0, 320, 200), (160, 0, 320, 120), (12, 43, 299, 410), (401, 78, 746, 522)]
    for viewport, shake, paused, seed in product(views, (0., -0., .01, 24.99, 25., 127.5, 500.),
                                                 (0, 1, 2), (1, 30000, 841, 123456)):
        player = int(viewport[0] >= 160)
        events = hud.observe(outer, True, player=player, mode=1, n_racers=2, shake=shake,
                             paused=paused, timer=-1.)['accesses']
        sprites = {e[1]: (e[2] >> 8, e[3] >> 8) for e in events if e[0] == 'draw'}
        after, = struct.unpack('<I', outer.uc.mem_read(0x4bb08c, 4))
        events = speed.observe(dial, True, jitter=shake, paused=paused, seed=after)['accesses']
        final, = struct.unpack('<I', dial.uc.mem_read(0x4bb08c, 4))
        _, _, dx, dy, _ = next(e for e in events if e[0] == 'sprite')
        # Strip the fixture's fixed offsets for the time label, gear and dial.
        cases.append(' '.join(map(str, (*viewport, shake, paused, seed))))
        expected.append((sprites[1000][0]-7, sprites[1000][1]-7, sprites[1005][0]-7,
                         sprites[1005][1]-9, (dx >> 8)-10, (dy >> 8)-20, final))
    raw = subprocess.check_output([ROOT/'port/build-san/rd_camera_tests', '--hud-motion'],
                                  input='\n'.join(cases), text=True)
    for case, ref, line in zip(cases, expected, raw.splitlines(), strict=True):
        got = tuple(map(int, line.split()))
        assert got == ref, (case, ref, got)
    print(f'Matched {len(cases)} Windows instrument positions and final random seeds.')


if __name__ == '__main__':
    main()
