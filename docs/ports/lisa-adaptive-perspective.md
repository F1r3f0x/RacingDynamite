# LISA adaptive perspective batches

With expansion off and reset nonzero, the [scene selector](lisa-scene-handler-selection.md)
installs [4E900](../../tracking/behavior/0x4e900.json) in slot 21 and, if camera
option 8 is set, [4E1B0](../../tracking/behavior/0x4e1b0.json) in slot 17.
Neither handler consults that option again. Both read the next low opcode
even at exhaustion, decrement the count for each 44-byte polygon and add
one back for the [iterator](lisa-visible-submeshes.md) on exit.

**Slot 21 continues on 17.** With records 21, 17, 17, 17, the slot 21
handler can consume all four and apply its extra depth bias of 80 to
every emitted command. A second 21 ends the batch. After a bounds rejection
the next polygon goes straight to full bounds checks. Reaching winding
and depth testing restores the first-vertex shortcut.

The wrapped depth sum must exceed 600 and masked winding must be positive.
Reset 1 enables the [four mip choices and signed tile lookup](lisa-adaptive-batch.md).
Other reset values select index −4. At depths through 720, signed materials
below 100, exactly 200 or 300 through 302 select the 68-byte perspective
packet. Its [depth blend](lisa-op21-batch.md) starts at 481. Tiled perspective
keeps opcode 20 and stores the low 14 bits of each UV shifted left two.
Affine packets keep the UV pointer and use opcode 22 for tiles or 17 otherwise.

Both handlers cache the signed material before packet writes. They subtract
84 for material 210 or 92 for other values at least 100 and prepend the
command to the resulting bucket, bounded to 0–5999. When the opcode
overwrites material 200 in the overlap fixture, depth 482 still goes to
bucket 390 in slot 17 and 310 in slot 21.

The [differential tests](../../tests/lisa_adaptive/contract.py) cover 623
inputs per handler, including all 240 blend steps, real conversion calls,
ordered non-stack accesses, final memory, return ABI and 16 first faults.
Excluding depth 720 in slot 17 changes 12 cases. Increasing the slot 21
bias to 81 changes 543. Both mutations fail the [native selector and
iterator test](../../tests/lisa_adaptive/caller.h). See the [historical
scratch map](../ghidra/windows_lisa_adaptive_perspective_emitter.md).
The read-only tile table is a fixture. Coverage excludes arbitrary aliases,
fault recovery, unmasked floating exceptions, raster output and gameplay.
