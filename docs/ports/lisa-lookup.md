# LISA point, clear and destination-lookup commands

These [seven C functions](../../decomp/src/lisa3d.c) share the renderer's
framebuffer, clip bounds, row offsets and lookup state. Their callers enter
through the [writable command table](../../decomp/metadata/lisa_command_tables.c).
The two point commands look similar on screen but use different inputs:

| Opcode and review | Windows behavior |
| --- | --- |
| [1: palette point](../../tracking/behavior/0x50630.json) | Add `color * 256 + shade` to the context lookup base. Read the color at byte 16 and shade at byte 21. Write one pixel without sampling its previous value. |
| [2: destination-lookup point](../../tracking/behavior/0x53790.json) | Keep the high 16 bits of the packet lookup word. Replace the low 16 with the color byte at offset 12 and the old destination byte, then fetch the new pixel. |

Both commands read X **and** Y before rejecting a point. The four signed
8.8 bounds are inclusive. Visible points use the row-offset table, including
any changes to individual rows. Rejected points do not need the packet tail.

## Rectangle clearing

[Opcode 0](../../tracking/behavior/0x54548.json) uses the pitch directly.
The width and height include the last column and row. The lookup retains
bits above the low word of `shading_word >> 8` and substitutes the color in
bits 8–15. Four loads from that one address supply the fill word. Returning
`11 22 33 44` in hex from consecutive loads produces `0x22114433`, with
`0x33` for the byte tail.

Every row begins with four DWORD stores. If width is below 16, the block
counter starts at zero and wraps after those stores. A zero row count also
enters the loop. The controls use a memory boundary to stop these overruns
and check the first failed write. At row end the frame advances by the live
skip once and the packet by two separate reads of the skip.

## Applying a lookup to a triangle

The [opcode 19 parent](../../tracking/behavior/0x54604.json) publishes the
lookup before sorting by signed Y. Equal Y values can change vertex order.
Vertex rejection preserves earlier stores: all three X values are checked
against ±8,192,000, the first lower-X test is repeated, and only the last Y
has an upper check. A nonempty upper or lower half runs both edge setters
and the row renderer. The lower half advances its long edge across the
upper rows before ordering the two sides.

The [left](../../tracking/behavior/0x548c0.json) and
[right](../../tracking/behavior/0x54926.json) edge setters use unsigned
height for the short-edge test. At height ≤64 they compare the signed X
endpoints to select the magnitude. Magnitudes ≤65,536 use denominator 65;
larger magnitudes use at least 3. Each edge then reloads X and performs the
equivalent of signed `(deltaX * 65536) / denominator`, including the integer
fault when the quotient doesn't fit. The fractional correction shifts the
published step **before** multiplying by the distance to the next scanline.
After a layout assertion was added elsewhere in the owner, a VC4.2 build
reused the quotient instead of reading the published step. With a changed
step between publication and use, that also changed the starting X. Both
setters use a live pointer to the step cell and the `reread-step` cases
replace its value at the read.

The [row renderer](../../tracking/behavior/0x547c8.json) walks right to left,
using the old destination as the low address byte. It reads the lookup,
prefetches the next destination, then stores the previous result. The first
C build produced matching pixels on ordinary inputs but reversed those two
reads. Protecting both bytes made the difference visible: the original
faulted at `0x1097b39`, the candidate at `0x101ffff`. Capturing the two
bytes separately restored the original fault and access order. The
[two-page case](../../tests/lisa_lookup/cases.py) stays in the replay.

## Call boundary and evidence

The private dispatcher at `0x4f0e9` is still assembly. Its loop passes a
packet in ESI and tracks the next command in EDI. It now supplies typed
arguments at slots 0, 1, 2 and 19. The point adapters preserve ECX and EDX
as well as the packet and list. The clear adapter transfers the packet,
output address, fill, remaining count, lookup address and list cursor using
the existing 24-byte [cursor](../../decomp/include/lisa3d.h). The triangle
uses ordinary C calls internally. The loop at `+0x94` is still required by
the three threaded line handlers. Revisit the dispatcher together with
those continuations and the remaining private command interfaces.

The [route check](../../tests/lisa_lookup/dispatch.py) authenticates the
original table, all 23 linked slots, adapter calls and continuations, and
the adjacent nine initializers and terminator. The [comparison](../../tests/lisa_lookup/oracle.py)
checks public reads and stores in order, complete mapped game and test data,
child visits, selected divide and memory faults, and live register or cursor
outputs. Each review has its own [mutation](../../tests/lisa_lookup/run_common.py).
Both [native callers](../../tests/lisa_lookup/caller.c) use the real raster
initializer and dispatcher. They compare complete 64×64 planes and work
records to original results, including mixed lists and an invalid opcode
that stops a list before the next clear.

These cases do not qualify the dispatcher or unrelated handlers. Native
comparisons use normal returns; the fault checks are emulated. Private
stack aliases, arbitrary table edits, asynchronous rendering, native
exception recovery and exhaustive graphics fidelity are outside coverage.
See [game smoke tests](../game_smoke.md) for separate integration results.
