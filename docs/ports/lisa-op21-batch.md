# LISA default opcode 21 batch

The [selector](lisa-scene-handler-selection.md) installs
[Lisa_EmitDefaultExtendedTexturedBatch](../../tracking/behavior/0x4d550.json) in slot 21
when texture expansion is enabled or reset is zero. The
[submesh iterator](lisa-visible-submeshes.md) dispatches on a signed byte and
decrements the count on return. The handler reads the next low byte before
publishing the next 44-byte record. It continues only on 21 with a signed
count of at least three. Only continuation decrements the count inside the
handler. After a bounds rejection the next triangle goes straight to full
bounds checks. The count store falls between reading indices 0 and 2 and
reading index 1.

The wrapped depth sum must exceed 600 and the masked winding must be
positive. Only reset 1 enables the [three-level mip comparison](lisa-mip-batch.md).
Other values use binding index −5. With camera option 8 enabled, signed
materials below 100, 200 and 300 through 302 can produce a 68-byte opcode
20 packet through depth 720 (sum shifted right four). Depths through 480
keep the original vertex depths. Above 480 the emitter rounds the factor
`(720 - depth) * 0x3b888889` (second operand interpreted as binary32) to
binary32. It scales each wrapped displacement from the integer mean, truncates
toward zero and adds the mean back. The affine path writes a 36-byte opcode
17 packet with a pointer to the source UVs.

After advancing packet storage the handler subtracts 80 from depth and
rereads the signed material. It subtracts another 84 for 210 or 92 for other
values at least 100, clamps to 0–5999 and prepends the command. In a synthetic
overlap, opcode 20 overwrites material 200. The cached material remains 200
but the bucket becomes 402 instead of 310.

The [comparison](../../tests/lisa_op21_batch/run.py) covers 536 inputs,
all 240 blend steps, ordered non-stack accesses, real conversion calls,
return state and 15 first faults. Excluding depth 720 from perspective
changes 12 cases and fails the [native caller](../../tests/lisa_op21_batch/caller.c),
which exercises both selector branches. See the [original scratch map](../ghidra/windows_lisa_opcode21_batch_emitter.md).
Coverage excludes arbitrary overlaps, unmasked floating exceptions, recovery
after faults, raster output, timing and gameplay.
