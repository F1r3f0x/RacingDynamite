"""Replay the LISA behavioral fixture and its own native caller."""
from pathlib import Path
import struct
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
from lisa_port_contract import run_contract
import contract


def prepare_caller(output):
    _, _, reference = contract.one(None, ["visible", "left", "visible"])
    expected = struct.unpack("<34I", reference.mem_read(contract.packets, 136))
    (output / "expected.h").write_text(
        "#include <stdint.h>\nstatic const uint32_t expected[] = {"
        + ", ".join(hex(v) + "u" for v in expected) + "};\n"
    )


if __name__ == "__main__":
    run_contract("lisa-textured-batch-v1", contract, Path(__file__).with_name("caller.c"),
                 "a = Lisa_ScaleSceneDepthDelta(z2, mean);", "z2", "z1", prepare_caller)
