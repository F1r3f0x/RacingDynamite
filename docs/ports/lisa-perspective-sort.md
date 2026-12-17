# Perspective triangle sorting at 0x512e0

[The Windows routine and ABI](../ghidra/windows_lisa_perspective_sort.md)
identify a 388-byte cdecl leaf. The [production implementation](../../decomp/src/lisa3d.c)
keeps the existing void interface. The perspective wrapper at 0x516f0 passes
the packet at call site 0x5171e, discards the argument and calls the gradient
initializer. It does not consume a return value.

The sorter compares the three signed 8.8 Y coordinates before rounding.
Strict comparisons retain the earliest minimum and maximum. With distinct
extrema, the other vertex fills the middle slot. Three equal Y values leave
both extrema at vertex one. The original uses one-based index zero for the
middle, reading the word before the packet as X, the opcode as Y and the
material as depth. Middle U and V come from the third position's Y and depth.
An unmapped prefix faults **after** the first X store. Two equal Y values
alone do not cause that read.

The sorter copies X, Y, depth, U and V one column at a time to 84 bytes at
0x63b580. It reads first X before the last V transfer and shifts signed X
and Y by eight for integer coordinates. It publishes the first vertex to
0x4b63d0, using the cached first V. Reads remain live when the packet
overlaps the work area.

## Evidence and limits

The [contract](../../tests/lisa_perspective_sort/run.py) checks the original
body and caller hashes and direct call. It compares the relocated VC4.2
/TC body against the authenticated executable on 113 identical inputs.
They include all orderings and ties, signed extremes, unaligned packets,
seeded Y values, selected overlaps and read-only page boundaries. All
non-stack read and write addresses, widths, write values, final image and
packet page digests, and 18 first-fault traces agree. Normal returns also
check cdecl stack cleanup, preserved registers and clear direction flag.

Changing the minimum comparison to allow equality changed 20 final outcomes.
The [linked caller](../../tests/lisa_perspective_sort/caller.c) exercises
opcode 20 with a tied top pair and zero raster rows. It checks sorted data,
current V and downstream gradient and edge fields. It returned zero and
rejected the mutation with exit 185. See the [review and hashes](../../tracking/behavior/0x512e0.json),
[private comparison](../../build/lisa-perspective-sort/4103fc7724734718aa880e0c774c59f8/result.json)
and [production link](../../build/production-link/5111bd385068479da9c41799156b722b/result.json).

This scope excludes arbitrary aliasing, concurrent changes, private stack
accesses, incidental flags and volatile registers, and fault recovery. The
caller control does not verify raster pixels, full gradient arithmetic or
gameplay. Whole-game milestones are [tracked separately](../game_smoke.md).
