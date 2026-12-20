# LISA adaptive texture batch

The [selector](lisa-scene-handler-selection.md) puts
[Lisa_EmitAdaptiveTexturedBatch](../../tracking/behavior/0x4dc60.json) in slot 17
when expansion and camera option 8 are zero and scene reset is nonzero.
The [submesh iterator](lisa-visible-submeshes.md) calls the zero-argument
cdecl leaf through the signed opcode byte. Each input spans 44 bytes.
A rejected bounding box sends the next triangle directly to full clipping.
Winding or depth rejection restores the first-vertex shortcut. The wrapped
depth sum must exceed 600 and the orientation-masked winding must be positive.
Even at exhaustion the leaf reads the next opcode before decrementing the
count. It adds one back for the iterator's decrement.

The [expanded batch](lisa-mip-batch.md) describes the wrapped screen and UV
area calculations. Here, the first of screen, four times screen and sixteen
times screen strictly greater than UV selects index −5, −4 or −3 respectively.
Products wrap before signed comparison. Falling through selects −2.
The code publishes coordinates and the UV pointer before the opcode.

At index −5, unequal words at binding indices 0 and −5 select opcode 22.
The first U and V are shifted arithmetically right by 14. The texture word
is the sum of the binding word at byte offset `16 * shifted_U` and
`4 * (polygon_offset + 16384 * shifted_V)`, modulo 2³². Shifted U of −1
therefore reads binding index −4. Equal descriptors and all other mip levels
use opcode 17 and add the polygon offset to the selected mip word.
Both paths advance by 36 bytes and prepend the command to its depth bucket.

The [v2 comparison](../../tests/lisa_adaptive_batch/run.py) checks 163
identical inputs against the authenticated Windows body, including ordered
non-stack accesses, final image and arena digests, return ABI and nine
first-fault cases. In one synthetic overlap, writing opcode 22 replaces the
live cursor. The reload makes the next packet pointer store fault at address
30. The signed U extremes use a read-only test table, without inferring a
game allocation size.

The [native caller](../../tests/lisa_adaptive_batch/caller.c) exercises both
descriptor outcomes through the linked selector and iterator. Changing
the final threshold from inclusive to strict for −2 fails three comparisons
and the native control. This covers selected aliases, arithmetic boundaries
and faults. Arbitrary corruption, concurrency, downstream rendering, timing,
audio and gameplay remain outside the review.
