"""Replay the LISA behavioral fixture and its own native caller."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
from lisa_port_contract import run_contract
import contract

if __name__ == "__main__":
    run_contract("lisa-depth-buckets-v1", contract, Path(__file__).with_name("caller.c"),
                 "command = command->next;", "command->", "")
