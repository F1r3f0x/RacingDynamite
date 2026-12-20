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

## Pure C behavioral port (`0x49470`)

`Lisa_CullObjects` (`decomp/src/lisa3d.c`) is now assembly-free pure C, verified
by `lisa-cull-objects-v1` (`tests/lisa_cull_objects/run.py`) against original
`0x449470`:

- Preserves both grid walks (`projection_mode != 0` square grid and row-template
  walk terminated by `-5000`), stale-head chain suppression, and `region` filter.
- Preserves the 6-word frustum clip cache, `g_lisaCullClipDirty == 1` trigger,
  exact corner normalization to `262144.0f`, and zeroed 5th normal slot.
- Preserves the original binary32 spills (`cr`, `sp_sy`) and the `IGN_WIN.EXE`
  `g_lisaSceneCameraMatrix[2] = sp * sy` entry (verified by mutation control).
- Preserves computing biases and testing only the first 4 planes (`p < 4`),
  signed `radius << 18`, wrapping 32-bit dot products, and `or_acc > 0` acceptance.
- Evidence: `build/lisa-cull-objects/f2b1e3f68f5044e8af30f284f46126f5/result.json`
  (7/7 cases passed, 5/7 mutation detections, native caller exit `0` / negative `86`).
