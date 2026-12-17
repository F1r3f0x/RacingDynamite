# Windows mesh inputs: text and 3DS

This is a behavioral review of two complete VC4.2 `/TC` owners. It is not
a machine-code, source provenance or game-wide equivalence claim. The
[runner](../../tests/mesh_inputs/run_common.py) binds the actual compiled
body from each object, checks it against the production unit and verifies
the complete native body and direct caller operand in each linked test.
The original is authenticated by `load_target`; the independent scripts
pin entry, caller and underlying reader identities. The verdicts link
the reviewed source snapshots and their original comparison reports;
use the latest qualification receipt for replays.

## Text resource, RVA 0x61ea0

[Source](../../decomp/src/graphics_text_mesh.c) |
[comparisons](../../tests/mesh_inputs/text_oracle.py) |
[native caller](../../tests/mesh_inputs/text.c) |
[review](../../tracking/behavior/0x61ea0.json)

Format dispatch calls this routine at VA 461BF7. The caller supplies the
20-byte list result address ahead of text, position and offset and gets
the address back in EAX. Position and offset are unused here. The
line scanner skips the first line, seeks CR or LF *past* embedded NULs
and consumes a run of separators. The signed count selects templates
5, 6 or 7 below 100, 10000 or 100000; counts at least 100000 return
the initialized lists. A negative count skips the vertex loop without
repairing the published count. A missing required vertex line releases
the template and returns the initialized lists.

The loader ignores scan results. A three-float scan is not bounded by a
physical line: the native input containing `4\n3 1 2 3` produces a vertex
(4000, 3000, 1000) and then parses that second line again as a face.
With `4 X` the two old coordinates survive. Each component uses the live
storage pointer and scale; no coordinate index or capacity is validated.
Every face has arity three whatever the first scanned field says.
Count12 publishes **one more** than the number of written faces, including
one with no face lines. A nonzero primitive ID is appended, then zero
even on registration failure, before release and result publication.

The 111 cases include 28 faulting inputs. The oracle executes the
original list reset and scanner, controlling conversion outputs, template
copy, registration, append and release. It checks live changes, partial
conversions, aliases, guard boundaries, thresholds, EOF, exceptional
coordinates and all twelve selected x87 control combinations. The native
fixture uses twelve synthetic inputs with the real format dispatcher,
CRT, scanner and primitive services. Publishing two extra faces instead
of one changes 51 outcomes and trips the native count assertion.

## Recursive chunks, RVA 0x62540

[Source](../../decomp/src/graphics_mesh_reader.c) |
[comparisons](../../tests/mesh_inputs/parser3ds.py) |
[native caller](../../tests/mesh_inputs/reader.c) |
[review](../../tracking/behavior/0x62540.json)

The no-argument parser consumes the shared cursor. The wrapper calls it
at VA 4624C2. Each child runs the same implementation, not a response
script. The header address plus the unsigned length becomes the final
cursor, even for unknown, short, wrapping or overshot chunks. Name
readers for 4000/A000 publish a signed byte after the buffer write;
B010 publishes an unsigned value before it. The A300 backwards search
can run off a malformed filename. Only three extension bytes are
overwritten. The list append slot can change during allocation. Nodes
copy the name backwards including the terminator and take fresh raw
basis/angle words before resolving each live destination.

The preceding C body passed all 222 initial final-state comparisons
but differed in 93 access traces. For example, 4110 must read the active
parameters at 51FCF0 before clearing the index at 51AAD8. For 4120 the
six UV components reload pointers and indices at different points,
observable with aliasing. Without a UV base the stored vector is
`3f7fffef 3f7fffef 0 3f7fffef 0 0`. Material lookup uses the first exact
name and keeps the previous material when not found. The pivot path
reads the current ID and object again after descriptor copy. The first
dot product sums Z, X, Y; later ones X, Y, Z. The pinned x87 object
keeps the products and running sums in registers, calls the locked
`__ftol`, sign-extends the low integer through a double and clears three
words before the last double store.

The 250 cases include 76 faults, recursive combinations, malformed
lengths and names, unaligned and guarded data, pointer replacement,
word aliases, failed allocations and services, exceptional values and
fractional pivots. The oracle executes original scalar readers and
conversion, modeling allocation and resource boundaries. Compiler-private
switch tables are not image data: the original interval 4631E8–463210
is excluded from the read trace and candidate private labels are
resolved from each matching COFF object in both emulator and native
image. The linked caller executes a synthetic TGA material, one mapped
triangle, a second triangle with fallback UVs and an empty root. The
control writes arity four, changes 62 outcomes and fails the first
triangle's native arity check.

## Verification limits

Both oracles repeat the original and compare ordered image and mapped
buffer accesses, service calls, resulting memory, first faults and
successful ABI returns. The scope is 32-bit x86 with DF clear, masked
floating-point exceptions and this compiler's aliasing and wrap behavior.
Private emulation stacks are not compared byte-for-byte. Neither suite
establishes residue after an uninitialized first conversion, all locales,
unbounded malformed input, recursion limits, native heap corruption,
concurrent data changes, rendering fidelity or exhaustive asset support.
