# Windows triangle edge increments

The edge initializer computes wrapped endpoint differences and three signed
paired-word quotients. A height of at most 64 takes the original horizontal
distance test. A horizontal magnitude of at most 65,536 selects denominator
65. Larger magnitudes clamp heights of at most three to three. Each quotient
is published before the next division. A later divide exception retains the
preceding fields.

Initial U, V and X incorporate the fractional part of the starting Y coordinate.
The observed low-word products wrap before the arithmetic shifts. The six
original register callers now pass their packet through the C parameter and
then reload the initial values from shared storage, as before. The two clipped
builders use symbolic exit labels so the new argument adapter cannot change
the original split-flag jump target.
[Original edge arithmetic](../ghidra/windows_edge_steps.md)

The [comparison](../../tests/raster_edge_steps/oracle.py) checks input and state
access order, endpoint thresholds, wrapped inputs, aliasing and partial memory
and division faults. It scans all original file-backed sections for direct
calls, including the original code section lacking an execute flag. A native
fixture exercises all four rasterizers, checks complete pixel buffers against the
authenticated original for interior triangles and triangles crossing each
horizontal boundary. The public adapters prepare clipped shared state before
entering the two clipped children. It also verifies a fixed edge's shared state. Its mutation changes initial U and fails that check.
[Native fixture](../../tests/raster_edge_steps/caller.c) ·
[Behavior record](../../tracking/behavior/0x24f4d0.json)

Private register and condition-flag values, fault recovery and arbitrary complete
edge paths remain outside this review.
