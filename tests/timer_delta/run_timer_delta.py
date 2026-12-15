"""Replay the frame timer and its scoped sampling-threshold control."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tools"), str(ROOT / "tests")]

from port_leaf_contract import run
from table_init.contract import CANDIDATE
from timer_delta_contract import CALLS, DATA, TimerOracle


if __name__ == "__main__":
    oracle = TimerOracle(ROOT)
    run("timer-delta-v1", "decomp/src/platform.c", "decomp/src/game_state.c",
        "_Game_StateDispatcher", Path(__file__).with_name("timer_delta_caller.c"), oracle,
        {"negative": ("if (!((elapsed = scaled.value - g_timerFrameDeltaAccumulator) >= factors->minimum_sample))",
                      "minimum_sample", "units_per_second")},
        emulated_entry=CANDIDATE, targets=CALLS, data_targets=DATA, runtime=oracle.runtime)
