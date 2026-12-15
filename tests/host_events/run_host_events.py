"""Run the race host notification handler and a racer-field control."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tools"), str(ROOT / "tests")]

from host_events_contract import CALLS, DATA, HostOracle
from port_leaf_contract import run
from table_init.contract import CANDIDATE


if __name__ == "__main__":
    run("game-host-events-v1", "decomp/src/platform.c", "decomp/src/game_state.c",
        "_Game_StateDispatcher", Path(__file__).with_name("host_events_caller.c"), HostOracle(ROOT),
        {"negative": ("*(volatile int32_t *)(racers + 0x484cu * player + 0x374u) = 0;",
                      "0x374u", "0x378u")},
        emulated_entry=CANDIDATE, targets=CALLS, data_targets=DATA)
