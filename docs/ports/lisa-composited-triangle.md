# LISA composited triangle parent in C

The complete Windows parent preserves X bounds, the original Y tie order,
strict clipped rejection, texture/lookup publication and sorted UV selection.
It calls the reviewed C gradient, raw/clipped left-edge and textured-packet
builders, then the C compositing span. Both triangle halves retain live
workspace/header reloads and the six cursor outputs used by the next phase.
The existing threaded dispatcher preserves its list cursor around the cdecl
parent call. [Whole-parent comparison](../../tests/lisa_composite_parent/oracle.py),
[native caller](../../tests/lisa_composite_parent/caller.c) and
[review](../../tracking/behavior/0x4ff60.json).

An initial probe matched complete supplied buffers, state and child order in
117 cases. Adding shared-state read observations exposed a difference: the
original reads both X/Y endpoint words before publishing X, while the pinned
compiler delayed Y until after the X store. Capturing X/Y as volatile locals
restored that order and exposed a second difference: frame must be read before
pitch. Volatile workspace/frame/pitch/start-row captures preserve that phase's
ordered inputs and header reads. The failed probes and both corrections remain
in `build/lisa-composite-parent-next/`, including `probe-ordered.json`,
`probe-volatile.json` and `probe-volatile-v2.json`. The observation boundary
was strengthened; no acceptance check was relaxed.

The formal comparison executes the authenticated original parent and original
children, then the C parent and actual production C children from the same
complete owner object. It checks ordered caller/shared-state reads and writes,
complete supplied RAM/state, child visits, normal-return stack/nonvolatiles,
integer-body FP state and fault prefixes. Cases cover vertex permutations,
flat top/bottom, clipping, random UV/geometry, 320/640 widths, unaligned packets,
overlapping frame/packet/UV/workspaces and protected input/output paths.
Compiler arithmetic helpers are authenticated from the pinned library; their
native providers are also replayed by the existing child contracts.

Native controls invoke `Menu_ExecuteRasterCommands`, the real threaded
raster dispatcher and this C parent. They check 28 original composited pixel
planes and 21 gradient/correction words per frame, with one-command and
repeated two-command lists. The function-scoped first-vertex mutation must
change original/C observations and fail the native pixel check.

Private stack/cursor/code aliases, incidental scratch registers/flags, exception
recovery and concurrent mutation are excluded. Fault prefixes are emulated;
native controls return normally. Supplied memory windows and geometry/assets
are finite; these checks do not establish exhaustive texture/blend behavior,
timing or whole-game visual/audio fidelity. The opaque span and the other two
hybrid parents retain their required dispatch dependency and remain open.

The first span-only staged qualification replayed all registered contracts but
was rejected because this newly C parent lacked its own review. Its source tree
is retained at `refs/candidates/port-lisa-composite/rejected-unreviewed-parent`,
with the rejected proof in
`build/port-proofs/dd9d69f1e2a80bdda17970d7d24893943131aff9/run-8l3swv0c/`.
Promotion includes the independent parent contract and a fresh staged replay.

The comparison checks full raw buffer/state tuples and complete access sequences
in memory before retaining summaries. The receipt records each access count,
SHA-256 trace digest and first mutation difference; assertions bind the summary
verdicts to the full comparisons. The earlier 1.5 GB expanded scoped result is
retained at `build/lisa-composite-parent/e9e7dda662bc46a7a518778507d1401e/`.
The first two staged attempts remain retained: one lacked the parent's review;
the next stopped when concurrent storage measurements timed out. The revised
reporting avoids retaining every successful trace repeatedly; coverage and
full comparisons are unchanged. Storage limits and validation stay unchanged.
