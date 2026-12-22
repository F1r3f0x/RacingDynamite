"""Run the original powertrain on flat and varying torque curves."""
import itertools
import math
import struct

from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_FPCW
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tests"))
from race_powertrain.run import CASES, PowertrainOracle, CAMS, RACERS, PLAYERS, ENTRY, DATA


def variations():
    for model, tier, gear, ai, sample in itertools.product(range(11), range(4), range(3), range(2), range(12)):
        speed = (-80, -17.5, -.25, 0, 2, 4, 10, 20, 35, 42, 55, 80)[sample]
        params = dict(gear=gear, speed=speed, ai=ai, timer=(-1, -1, -1, 0)[sample % 4],
                      throttle=(-70, 0, 49, 50, 51, 80, 81, 100)[(sample + model) % 8],
                      p8=2 if model % 2 else 0, mode=int(gear != 0),
                      slip=(2, 3, 59, 60)[sample % 4], angle=(0, 1.5707963267949, 3, 4.7123889803847)[tier],
                      boost=sample % 2, elapsed=(190, 192, 193)[sample % 3],
                      finished=int(sample in (5, 8)), rtime=7, airborne=int(sample in (4, 6)))
        extra = dict(model=model, tier=tier, game=2 if sample == 9 else 0, air=int(sample in (3, 6, 7)),
                     limited=int(sample in (2, 3)), gate=sample % 2, bonus=sample % 3,
                     ticks=(sample % 3) * 8 + 14, gain=3.5, last=10, rank=2 + model % 3, varying=1)
        yield (model, tier, gear, ai, sample), params, extra



def main():
    win = PowertrainOracle()
    vm = win.engine(None)
    cases = CASES + [
        ("sideways", dict(angle=3, slip=100)),
        ("boost-boundary", dict(boost=1, elapsed=182)),
        ("boost-active", dict(boost=1, elapsed=183)),
        ("axis-dead-zone", dict(mode=1, throttle=49, p8=2)),
        ("axis-threshold", dict(mode=1, throttle=50, p8=2)),
        ("reverse", dict(gear=0, speed=-10)),
        ("clamped-speed", dict(gear=2, speed=80)),
        ("before-finish-delay", dict(finished=1, rtime=6.19)),
        ("after-finish-delay", dict(finished=1, rtime=6.21)),
        ("finish-delay", dict(finished=1, rtime=6.2)),
    ]
    defaults = dict(throttle=80, mode=0, gear=1, speed=20, timer=-1, p8=0, ai=0,
                    angle=0, slip=0, boost=0, elapsed=0, finished=0, rtime=0, airborne=0)
    # The Windows fixture calls offset 0x298 airborne. The effects code uses
    # it for the skid flag. The actual airborne field (0x270) stays zero.
    baseline = dict(model=0, tier=0, game=0, air=0, limited=0, gate=0, bonus=0, ticks=0,
                    gain=0, last=0, rank=3, varying=0)
    cases = [(name, args, baseline) for name, args in cases] + [
        ("tier-torque-index", dict(gear=1, speed=25.36992305026715),
         baseline | dict(tier=2, varying=1)),
    ] + list(variations())
    rows = [" ".join(map(str, (defaults | args | extra).values())) for _, args, extra in cases]

    # Extend the shared fixture at function entry, after each VM reset.
    curves = [struct.pack('<200h', *((m * 7 + g * 13 + j) % 101 - 25 for j in range(200)))
              for m in range(11) for g in range(3)]

    precision = 0x27f

    def seed(cpu, address, size, data):
        cpu.reg_write(UC_X86_REG_FPCW, precision)
        if not extra['varying']:
            return
        model = extra['model']
        slot = 3 * model + args['gear']
        vm.write(DATA['_g_raceTorqueCurves'] + slot * 400, curves[slot])
        for address, key in [(PLAYERS, 'model'), (DATA['_g_raceTrackStyle'], 'tier'),
                             (DATA['_g_gameMode'], 'game'), (RACERS + 0x270, 'air'),
                             (CAMS + 0xa8, 'limited'), (RACERS + 0x604, 'gate'),
                             (RACERS + 0x51c, 'bonus'), (RACERS + 0x520, 'ticks'),
                             (RACERS + 0x39c, 'rank')]:
            vm.write(address, struct.pack('<i', extra[key]))
        vm.write(RACERS + 0x594, struct.pack('<dd', extra['gain'], extra['last']))

    vm.uc.hook_add(UC_HOOK_CODE, seed, begin=ENTRY, end=ENTRY)
    lines = subprocess.check_output([ROOT / "port/build-san/rd_dynamics_tests", "--powertrain"],
                                    input="\n".join(rows), text=True).splitlines()
    for (name, args, extra), line in zip(cases, lines, strict=True):
        precision = 0x37f if name == "tier-torque-index" else 0x27f
        expected = win.observe(vm, True, **args)["final"]
        if name == "finish-delay":
            # The extended x87 intermediate falls just below the binary64
            # time sample. The 53-bit driving reference rounds to equality.
            precision = 0x37f
            extended = win.observe(vm, True, **args)["final"]
            assert extended["d8"] == -10000 and extended["f5a8"] == 0
            precision = 0x27f
            expected = win.observe(vm, True, **args)["final"]
            assert expected["d8"] == 9680 and expected["f5a8"] == 1
        expected["last"] = struct.unpack('<d', vm.uc.mem_read(RACERS + 0x59c, 8))[0]
        for key, actual in zip(("d8", "rpm", "b594", "f5a8", "f2f8", "f51c", "f520", "last"),
                               map(float, line.split()), strict=True):
            if not math.isclose(actual, expected[key], abs_tol=1e-10, rel_tol=1e-13):
                raise AssertionError((name, key, expected[key], actual))
    print(f"Matched {len(lines)} Windows powertrain cases")


if __name__ == "__main__":
    main()
