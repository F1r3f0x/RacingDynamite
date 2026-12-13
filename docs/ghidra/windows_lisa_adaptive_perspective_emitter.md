# Windows LISA adaptive perspective emitters

Owner: `lisa`, complete production `decomp/src/lisa3d.c`.
Affected bodies: RVA4E1B0 (1869 original bytes) and RVA4E900 (1902 bytes).
Selector RVA4B480 and dispatcher RVA4C1F0 are inspected, unchanged callers.
Original source filename unknown. No headers or layout assertions change.

Evidence is authenticated Windows IGN_WIN.EXE, SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Identity-first Ghidra instructions/decompilation and callers are retained in
`build/lisa-adaptive-perspective-ghidra-next.json` and the `-op21-ghidra-next.json`
variant. Complete code, dispatch table, individual scratch reads and xrefs are in
`build/lisa-adaptive-perspective-raw-next.json` and its `-op21-raw-next.json`
variant (43 requests each; all memory authenticated, no gaps or xref pagination).
Original instructions take precedence over decompiler count/FP simplifications.

RVA4E1B0 is selected in slot17 when reset is nonzero, camera+58 nonzero and the
scene mode is zero. RVA4E900 is selected in slot21 when reset is nonzero and scene
mode is zero. Both consume 44-byte records, continue on low opcode17, decrement
remaining for each consumed record and compensate by incrementing on exit.
The slot21 leaf does not continue on21: preserve this original quirk. Rejected
runs retain full bounds checks; accepted bounds restart the first-vertex shortcut.

Winding and z sums retain 32-bit wrap. Mip selection uses signed wrapped cyclic
screen/UV areas and four descriptor offsets[-5,-4,-3,-2]. Reset exactly1 enables
area selection; every other value selects-4. Neither leaf rereads camera+58.
Signed material<100,200,300..302 and depth<=720 select a 68-byte opcode20 packet.
Depth<=480 retains vertex depths;481..720 blends each depth toward signed sum/3.
The binary32 coefficient at47AEA0 and original binary32 spill are preserved with
hardware FILD/FMUL plus the existing private ST0 `_ftol` interface. This explicit
assembly exception follows the already documented scene emitters: it retains x87
precision/spill/ABI behavior rather than relying on modern floating conversions.
No copied instruction blobs, manufactured code regions, trimming or padding.

When mip-5 differs from descriptor[0], both leaves quantize texture coordinates:
qU=signed U0>>14,qV=signed V0>>14; texture=(offset+qV*16384)*4+word(mip+qU*16),
all address arithmetic modulo32 bits. The perspective path retains opcode20 and
writes each UV as(low14 bits)<<2. The affine path emits opcode22 with the source
UV pointer; otherwise it emits opcode17. Descriptor[-4] also aliases qU=-1;
production array extents are not inferred from the test fixture size.

RVA4E900 subtracts an extra80 from depth. Both subtract84 for material210 or92
for other signed materials>=100; clamp0..5999 and preserve ordered scratch,
packet/cursor and linked bucket publication. Material is cached before emission.
The initial C reconstruction disabled global optimization to preserve volatile
access order under the pinned compiler.

New original scalar correspondences (all4-byte zero-initialized storage), grouped
by source name prefix. No duplicate backing replaces existing canonical cells.

| Suffix | `g_lisaAdaptivePerspective` VA | `g_lisaAdaptivePerspective21` VA |
| --- | --- | --- |
| CachedVertices | 004CDBEC | 004CDBCC |
| SecondVertexWord | 004CDBB4 | 004CDCE0 |
| ThirdVertexWord | 0050DE00 | 0050DDC4 |
| BoundScratch | 004CDC54 | 004CDC9C |
| FirstVertexWord | 0050DD7C | 004CDC50 |
| BoundOrArea | 0050DDD8 | 004CDBAC |
| Depth | 0050DD58 | 0050DDB8 |
| ScreenArea | 0050DD50 | 004CDC58 |
| UvOrSelectedMip | 004CDBA8 | 004CDC38 |
| Material | 0050DD74 | 004CDCDC |
| ActivePacket | 0050DDC0 | 0050DDF4 |
| MeanDepth | 004CDBD0 | 0050DD54 |
| DepthBlend | 0050DD44 | 0050DD98 |
| ThirdDepth | 004CDC90 | 004CDBF0 |
| QuantizedU | 0050DD38 | 0050DD60 |
| QuantizedV | 0050DDEC | 004CDBDC |

The initial C bodies compiled to 4,102 and 4,121 bytes. Strict comparison
recorded both as differences against the 1,869-byte and 1,902-byte originals.

Fresh source-object execution receipts accompany the focus manifest as
`lisa-adaptive-perspective-paired.json` and `lisa-adaptive-perspective-op21-paired.json`.
Each covers1548 cases/2583 polygons,1107 emitted/1476 rejected, all1548 exact
ordered input-read and output-write traces, including32 scratch-cell snapshots.
Per leaf: mip[-5,-4,-3,-2]=277/450/113/267; packets17/20/22=642/382/83;
direct perspective depths271/blended111; specialized affine83/perspective56;
equal descriptors138/unequal139. Each executes333 real original or real compiled
source `_ftol` calls. No callee models or original-code fallback in the candidate.
Both FPU control preservation and equal status are checked. An independent
wrapped-arithmetic/packet/bucket oracle checks all128KB fixture bytes, saved
registers, stack, polygon cursor and count. Binary32 blending is checked using
exact rational products and signed truncation. Cases cover signed UV quotient
extremes, the qU=-1 descriptor alias, reset/material/depth boundaries, rejected
runs, count overflow/exhaustion, low-byte opcode21 termination and wrapped indices.
The mip fixture covers4MB around a central pointer and forbids writes; this is
an explicit test fixture, not a guessed production allocation.

A strict batch audit checks all94 old LISA code bodies and resolved references,
all97 other compiled units, old data/common storage, headers and original ranges
against commit eb23652. The only added initialized-data suffix is128 zero bytes;
each of32 cells is grounded in the owning original's absolute operands.
Workflow completion,163 tests, fidelity/DB/export audits, production-link diagnostic
and the actual-index commit gate are required. SQLite and both dashboards record
real current results. Component execution uses canonical disjoint fixtures;
it does not validate native rendering, arbitrary aliases/asynchronous mutation,
original executable layout or exact image equality. The perspective-row range
blocker and remaining race dependencies are still unfinished.

## Complete native bodies and frames

An identity-first Ghidra read covers the full 1,869-byte and 1,902-byte
bodies. Both agree with the authenticated PE. The selector stores their
addresses to opcode-table slots 17 and 21 at VA `0x44B4DF` and `0x44B500`.
Slot 21 retains the original continuation on opcode 17. Each body makes
three private x87-to-integer calls and references the same immutable
binary32 depth-blend coefficient at VA `0x47AEA0`. Its original encoded
value is `0x3B888889`, the rounded binary32 representation of 1/240.
The initialized source cell also serves the other LISA depth-blend users.

The handwritten register and x87 schedules restore both full COMDAT
extents. Under VC++ 4.2, the size pragma selects the original two-byte
single-bit arithmetic shift while the restored global optimization setting
preserves the short branch fixups. The schedules retain the distinct
bounds scratch stores, depth bias, packet writes and two return paths.

Both original FPO records have thirteen local DWORDs, zero argument
words, a 19-byte prologue and four saved registers. Completion and the
staged gate check the source-built coefficient, body matches, original
prologues, both original exits and the naked compiler frame placeholders.
The production link supplies the authenticated frame fields through the
existing DIR32NB rows and verifies their final linked RVAs.
