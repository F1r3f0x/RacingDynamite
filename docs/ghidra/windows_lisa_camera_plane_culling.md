# Alternate LISA camera culler

The authenticated Windows listing covers RVA `0x49470..0x49e6c` inclusive.
Ghidra reports no direct callers. The component is compared by entering its
original function explicitly. In `decomp/src/lisa3d.c`, projection mode at
camera offset `0xa4` selects either the rectangular spatial grid or the row
template terminated by -5000. Both follow object links at offset `0x26` and
collect the matching region before clipping.

The conditional rebuild at VA `0x449935..0x449bf6` compares six cached
values in order. The left, right, top and bottom offsets use VA `0x50dd88`,
`0x50dd68`, `0x50dd2c` and `0x4cdc24`. Horizontal and vertical projection
scales use `0x50dda4` and `0x4cdc20`. Original writable VA `0x49c9c0` starts
as the DWORD 1. A changed bound or scale, or a dirty value of exactly 1,
clears that flag and rebuilds the side normals.

Four cross products are normalized to 262144 and stored as binary32 triples
starting at VA `0x4cdca0`. Three zero stores at `0x4cdcd0..0x4cdcd8` supply
the fifth vector. Nine binary32 matrix stores at `0x449c4f..0x449ce7` write
the existing scene camera matrix at `0x4cdce8`. The calculation keeps angular
products live on the x87 stack across selected binary32 spills. Inline x87
preserves this precision and feeds the original ST(0) argument to the CRT
conversion routine. VC4.2 uses binary64 storage for C long double.

The loop at VA `0x449ced..0x449d75` advances by twelve bytes through five
vectors. Camera position conversion uses the fifth result. Four biases and
four distance tests follow, with the test loop at `0x449e0f..0x449e39`.
Object radius at offset `0x22` is signed and shifted left eighteen bits.
The routine compacts accepted pointers in place. The signed aggregate and
wrapping 32-bit arithmetic matter at extreme radius and coordinate values.

The complete source remains instruction-different. Execution fixtures cover
both projections, cache reuse, signed radius and masked floating-point
exceptions. They compare output pointers, camera counts, cache, matrix,
normal storage and x87 state.
