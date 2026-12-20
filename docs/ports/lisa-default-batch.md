# LISA default textured batch

[Lisa_EmitDefaultTexturedBatch](../../tracking/behavior/0x4c2e0.json) is the
815-byte, zero-argument cdecl leaf at retail VA `0x44c2e0`. The
[handler selector](lisa-scene-handler-selection.md) places it in slot 17
when camera option 8 and scene reset are clear. The
[submesh iterator](lisa-visible-submeshes.md) dispatches through that slot
using a signed opcode byte. The complete C definition remains in `lisa3d.c`.

The emitter reads 44-byte polygons. It first checks the first projected vertex
against all four inclusive clip bounds using wrapped subtraction. A first
vertex outside the clip uses the three-vertex bounding box. A batch that
rejects a box continues at the full box check. A winding or depth decision
restores the first-vertex check. The winding uses signed coordinates shifted
right by four, two wrapped products and an orientation XOR. Emission requires
a positive masked result and a wrapped depth sum greater than 600.

Each accepted polygon publishes a 36-byte opcode-17 packet with six projected
coordinates, a pointer to the polygon’s original UV words, and the wrapping
sum of the word at mip binding minus 20 bytes and the polygon's texture offset.
The signed sum shifts right by four. Signed object option 210 subtracts 84,
and other options at least 100 subtract 92. This bias path clamps at zero
and all paths cap at 5999. The emitter writes the next-packet pointer before
the texture field, publishes the command cursor, and then links the command
at the head of its depth bucket. The bounds and depth scratch retain repeated
stores where the original publishes both intermediate and final values.

The low byte of the following opcode is read before the polygon cursor and
remaining count are updated, including when the current polygon exhausts the
count. The leaf reloads and adds one to the remaining count at exit, leaving
the outer iterator to perform its own final decrement.

The [differential fixture](../../tests/lisa_default_batch/oracle.py) compares
107 identical inputs on the authenticated retail entry and the independent
VC4.2 `/TC` owner body. It records external read/write order and width, fault
prefixes, complete image and arena digests, and cdecl return checks on
successful paths. It covers wrapped indices, count, texture and depth,
mixed runs, and selected aliases. The
[native fixture](../../tests/lisa_default_batch/caller.c) calls the linked
submesh iterator with a visible, rejected and visible polygon. It checks
the selected handler, two complete packets, cursor terminator, and bucket
links. Changing the option-210 bias from 84 to 92 shifts the bucket and
fails the fixture.

The review covers selected pointer faults and aliases in the emulator.
Asynchronous mutation, arbitrary corrupt inputs, downstream raster output,
and whole-game image, timing and audio fidelity remain beyond these fixtures.
