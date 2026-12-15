# LISA clipped left-edge rows

The complete C builder rejects an edge at or above the top, or starting at or
below the bottom, by writing a zero count before the original integer boundary.
After viewport clipping it publishes the workspace row cursor before reading
and writing the two header words. Only zero skips the first step/emitter run.
The count and initial X are reread after step initialization; the advanced
cursor is published after that first emission.

A continuation runs only when its enabled word equals one. The builder copies
the live endpoint into the first endpoint, then loads and copies the saved
endpoint, calls the right-bound clamp, and publishes the continuation row count.
After the second step call it rereads that count, initial X and saved cursor in
that order. It does not publish the second emitter's advanced cursor. All nine
clipped-left sites in the composited, wrapped-UV and textured parents now call
this C edge/workspace interface.
[Builder comparison](../../tests/lisa_clipped_left/builder.py) and
[review](../../tracking/behavior/0x24e380.json)

The viewport clip preserves the original top/bottom paired unsigned division,
including zero/overflow faults. Coordinate differences double with 32-bit wrap;
the adjustment is the high word of the signed product. A C restoring-division
loop computes half the paired quotient without introducing an unapproved wide
division runtime. The pinned `allmul` and logical-right-shift `aullshr` helpers
are authenticated and their actual native providers checked.

Right-bound crossings can split the edge and save its continuation. Endpoint
caches, repeated bound/endpoint reads and save order are observable when the
inputs alias shared state. In particular, the first crossing retains the X1
captured before saving the continuation; the final crossing saves one X1 but
uses a later X1 reread in its ratio. Equal numerator/span uses `0x7fffffff`
without dividing. These distinctions and first pointer/write/division faults
are checked by the [viewport comparison](../../tests/lisa_clipped_left/viewport.py)
and [review](../../tracking/behavior/0x24e8a0.json).

The emitter captures the step and integer left bound once. Its clamp tests the
sign bit of the wrapped `integer_x - left_bound`, preserving the original
`CMP/JS` behavior even when subtraction overflows. For example, X=2 with the
left bound at signed minimum emits signed minimum. It advances split integer
and fraction words with carry. As in the raw emitter, a nonpositive count emits
one row; signed-minimum decrement does not continue. A private 28-byte C cursor
normalizes the original working-register outputs. Both original calls belong
to the complete C builder; its game callers consume memory and save working
registers. [Emitter comparison](../../tests/lisa_clipped_left/emitter.py) and
[review](../../tracking/behavior/0x24e4a0.json)

The [original parent runner](../../tests/lisa_clipped_left/original_pixels.py)
renews all 84 frozen pixel planes: 28 geometries in each of three modes. Every
mode exercises no clipped builder, one ordinary emission, and a two-emission
continuation, with a viewport call for each clipped builder. The
[native fixture](../../tests/lisa_clipped_left/caller.c) checks every pixel via
the real production parents and adds a direct wrapped-sign/signed-minimum
emitter case. All three function-scoped mutations fail native pixels. The
production packet-loop binding is reused unchanged.

Comparisons include ordered shared accesses, whole caller/state pages, aliases,
changed bounds and child-return callbacks. Long emitter paths stop after 64
shared stores; builder paths stop after 512 shared accesses. Original children
run through test-only ABI adapters in the builder comparison; reviewed helper
contracts and native calls cover the C closure. Private cursor/stack/code
aliases, scratch flags/registers, exception recovery, concurrency, exhaustive
assets and execution beyond bounded prefixes are excluded. Constant texture
and lookup pixels check fill geometry, without general UV/compositing or
whole-game fidelity. The [textured packet/viewport family](lisa-clipped-raster-packets.md) and
[gradient initializer](lisa-raster-gradients.md) now have reviewed C interfaces.
Span-row/dispatch dependencies remain open; replay these original parent planes
when their complete C interfaces are available.
