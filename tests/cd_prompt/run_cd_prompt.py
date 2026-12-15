"""Run the CD prompt through the state dispatcher with a scoped coordinate control."""

from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tools"), str(ROOT / "tests")]

from cd_prompt_contract import CALLS, CANDIDATE, DATA, PromptOracle
from port_leaf_contract import run


if __name__ == "__main__":
    oracle = PromptOracle(ROOT)
    run("game-cd-prompt-v1", "decomp/src/platform.c", "decomp/src/game_state.c",
        "_Game_StateDispatcher", Path(__file__).with_name("cd_prompt_caller.c"), oracle,
        {"negative": ("y = (int32_t)(*height_cell * scale[0]);", "0", "1")},
        emulated_entry=CANDIDATE, targets=CALLS, data_targets=DATA, runtime=oracle.runtime)
