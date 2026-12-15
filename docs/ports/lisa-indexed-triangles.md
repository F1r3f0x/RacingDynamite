# LISA indexed triangle producers in C

The complete zero-argument cdecl handlers at RVAs `0x4B770` and `0x4B980` remain
in `decomp/src/lisa3d.c`. Their original dispatch slots are 15 and 16. The real
`Lisa_RenderVisibleSubmeshes` caller installs projected vertices and polygons,
calls through the signed opcode byte, consumes each 20-byte polygon advance and
terminates the command list. Original shared backing, values and table identities
remain in place. [Slot 15 review](../../tracking/behavior/0x4b770.json) and
[slot 16 review](../../tracking/behavior/0x4b980.json).

The handlers reject triangles wholly outside the signed left, right, top or
bottom bounds, in that order. They retain repeated third-vertex reads and read
the second Y before the first Y. Crossing a bound does not itself clip or reject
the whole triangle. The right and top words are distinct original cells at
`0x49CA34` and `0x49CA30`; the
[comparison](../../tests/lisa_indexed/oracle.py) authenticates all ten data roles
against the complete original instruction operands and shared correspondence.

Winding is the wrapped 32-bit expression
`(y2-y1)*(x0-x1) + (y1-y0)*(x2-x1)`, XORed with the entire orientation-mask word.
The resulting signed winding must be positive. This is not a Boolean reversal:
for example, a zero winding and mask 1 can pass. Depth words are read third,
second, first even when winding will reject the triangle. Their wrapped signed
sum must exceed 600. Depth selection then uses arithmetic shift right by four,
subtracts 92 and clamps below zero only when the signed object word at offset 30
is at least 100. Both branches upper-clamp to 5999. No new input repair is added.

| Slot | Packet bytes | Vertex X/Y offsets | Untouched DWORD offsets | Zero offsets | Payload |
| --- | ---: | --- | --- | --- | ---: |
| 15 | 48 | 4/8, 16/20, 28/32 | 12, 24, 36 | 44 | 40 |
| 16 | 56 | 4/8, 20/24, 36/40 | 12, 28, 44 | 16, 32, 48 | 52 |

Both store the first X before the opcode's low 16 bits. Third X/Y values are
reread during emission. A live polygon reload precedes the payload read, and the
signed material read precedes the payload store. Slot 16's zero stores remain
on their original sides of those reads. Existing packet types assert every
field offset and total size; untouched words are preserved.

The command cursor is read initially for its packet, reloaded before the next
packet-pointer store, then reloaded again after reading the bucket global.
The previously calculated next cursor is published before linking through that
last reloaded cursor. Every exit, including bounds rejection, reloads the live
polygon global before advancing 20 bytes. These distinctions matter when packet,
polygon, cursor and global storage alias; the cached publisher used by the
[point/line producers](lisa-point-line-producers.md) does not replace this schedule.

Each [contract](../../tests/lisa_indexed/run_common.py) compares 357 complete
original/C cases, including bounds and depth thresholds, wrapped products and
sums, arbitrary masks, aliases, index wrap, protected writes and invalid pointers.
It checks complete supplied PE/RAM, ordered shared reads/writes, first fault
prefixes and normal-return stack, nonvolatile registers, clear direction flag and
FP control/tag words. The functions perform integer work; FP payload/status and
incidental flags or volatile-register values are not independently asserted.

For each handler, 960 [native controls](../../tests/lisa_indexed/caller.c) invoke
the actual submesh caller with one or three polygons. Three-polygon cases include
an intervening bounds rejection. Visible, reversed, collinear and partly/wholly
outside shapes, raw masks, signed material boundaries and wrapped depths use
[authenticated whole-original caller outputs](../../tests/lisa_indexed/original_controls.py).
All 176 supplied packet bytes, every command word, all 6000 buckets, counters,
polygon/cursor advances and termination are checked with pointers normalized to
native fixture storage. A function-specific X-store mutation fails differential
and native packet checks.

Expected numeric headers and their C driver are
[generated into each retained proof](../../tests/lisa_indexed/native_controls.py)
from the authenticated original. Their hashes accompany the native verdict.
The [link checker](../../tests/lisa_indexed/native_calls.py) binds the complete
tested body and relocations, complete 239-byte real caller, indirect instruction
and all 24 initialized dispatch identities. Qualification measures pinned VC4.2
`/TC` for the complete production owner and replays the accepted ledger against
the fresh production link. Generated instruction sizes and allocation may differ.

[Retained original instruction evidence](../../build/lisa-indexed-next/original-inspection.json)
and [sibling review](../../build/lisa-indexed-next/sibling-review.json) support the
recovery. The initial private comparison transposed the right/top fixture roles;
its full reports and the corrected-binding explanation remain in
[the excluded-trial record](../../build/lisa-indexed-next/fixture-binding-v1-exclusion.json).
No cases or observations were removed to obtain a passing comparison.

Private code/stack aliases, all possible aliases, exception recovery and concurrent
mutation are excluded. Fault prefixes are emulated; native controls return
normally. Raster consumers, payload interpretation, exhaustive geometry/assets,
timing, pixels and audio fidelity remain outside these contracts. The retained
borrowed-frame descriptors document historical assembly layouts, not the C
compiler's private stack. The separate latest
[paired game checkpoint](../game_smoke.md#reviewed-pointline-integration) precedes
these two ports. Use `python tools/port_status.py` for live progress counts.
