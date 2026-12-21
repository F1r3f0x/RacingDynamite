"""Run the original powertrain with the Windows contract's seeded curve."""
import math
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tests"))
from race_powertrain.run import CASES, PowertrainOracle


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
    rows = [" ".join(map(str, (defaults | args).values())) for _, args in cases]
    lines = subprocess.check_output([ROOT / "port/build-san/rd_dynamics_tests", "--powertrain"],
                                    input="\n".join(rows), text=True).splitlines()
    for (name, args), line in zip(cases, lines, strict=True):
        expected = win.observe(vm, True, **args)["final"]
        for key, actual in zip(("d8", "rpm", "b594", "f5a8", "f2f8", "f51c", "f520"),
                               map(float, line.split()), strict=True):
            if not math.isclose(actual, expected[key], abs_tol=1e-10, rel_tol=1e-13):
                raise AssertionError((name, key, expected[key], actual))
    print(f"Matched {len(lines)} Windows powertrain cases")


if __name__ == "__main__":
    main()
