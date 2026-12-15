# LISA ordinary raster packets

The complete C packet builder reads Y0 then Y1, converts each to a signed
integer row, and writes only the wrapped row difference at header word one.
It leaves header word zero untouched. Only zero skips initialization/emission.
After step initialization it rereads count, starting V, X and U in that order,
then emits at workspace+8. All nine ordinary-packet sites in the composited,
wrapped-UV and textured parents now call the typed C edge/workspace entry.
[Builder comparison](../../tests/lisa_packets/builder.py) and
[review](../../tracking/behavior/0x24e200.json)

The step initializer reads Y1 before Y0. Unsigned heights through 65,536 use a
reciprocal, with heights zero through two saturated at `0x7fffffff`; larger
unsigned heights use the original signed paired-word divisions and overflow
faults. V1 is read before V0, whereas U0/X0 precede U1/X1. Each component's step
is published before the next component reads. The reciprocal quotient and
remainder have separate captures for the pinned compiler, preserving the
[earlier optimizer finding](lisa-left-edge-step.md).

Starting coordinates reread the endpoints and live steps after publication.
U and V multiply the fractional-row correction by their step before the signed
eight-bit shift. X shifts its step first, then multiplies. These rounding paths
are deliberately distinct. The actual pinned `allmul` helper is authenticated,
executed in comparison and checked as the native provider.
[Step comparison](../../tests/lisa_packets/step.py) and
[review](../../tracking/behavior/0x24e790.json)

Each emitted packet is laid out as V, U, signed integer X. The observable store
order is U at +4, V at +0, then X at +8. The emitter reads both correction-table
entries before those stores, rereads U step between the U and V stores, reads
X step after V, and reads V step before the X store. The correction byte offset
is `(x >> 11) & 0x1c`. Corrections and steps remain live on subsequent rows,
including when output aliases that shared state.

The 24-byte private C cursor returns the advanced output, U, V, X, correction
offset and count. The original `DEC/JG` continues only for a signed
pre-decrement count above one: zero and negative counts emit once, including
signed minimum. [Emitter comparison](../../tests/lisa_packets/emitter.py) and
[review](../../tracking/behavior/0x24e4e0.json)

The raw builder calls the C step/emitter directly. The still-open clipped
packet builder adapts its two step arguments and two emitter cursor frames,
restoring the six original working outputs. It does not consume the original
emitter's scratch EBP. Branches across the changed adapters use symbolic labels
instead of the historical fixed byte displacement. This caller remains
assembly/open; its complete C port can follow reviewed viewport/clamp
interfaces and must replay packet ordering and the original parent planes.

The [original runner](../../tests/lisa_packets/original_pixels.py) renews all 84
frozen parent planes and verifies ordinary/clipped packet visit combinations in
every mode. The [native fixture](../../tests/lisa_packets/caller.c) checks every
pixel through all three production parents, the original step words, one exact
three-word packet and its six returned cursor words, original zero state, cursor
layout and a zero-count header. Native links bind the ordinary and clipped
callers. Each function-scoped X mutation fails the native pixels.

Comparisons cover ordered shared accesses, complete caller/state pages, live
child-return reads, changed steps, aliases, random words and first faults. The
builder executes unchanged original children through test-only adapters;
reviewed leaves and native calls cover the C closure. Long emitter paths stop
after 64 shared stores, builder paths after 512 shared accesses. Private
cursor/stack/code aliases, incidental scratch flags/registers, exception
recovery, concurrency and execution beyond those prefixes are excluded.
Constant texture/lookup pixels verify supplied fill geometry; direct packet
words add U/V coverage without a general texture, compositing or whole-game
fidelity verdict. The [gradient initializer](lisa-raster-gradients.md) and
[clipped packet/viewport family](lisa-clipped-raster-packets.md) now have C
contracts. Span-row/dispatch work remains open.
