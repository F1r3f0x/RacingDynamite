# Windows destination-lookup triangle command

The [current C review](../ports/lisa-lookup.md) uses the complete pinned
owner, both game callers and separate mutation controls for all four entries.
The original register interfaces and earlier builds below are historical.

Primary target is `Ignition/Ignition/IGN_WIN.EXE`, SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`,
preferred base VA400000. Ghidra's authentic active program is the user's
operating assumption. Local byte hashes, complete instruction CFGs and static
reference scans independently authenticate these non-FPO bodies:

| Reconstruction role | RVA / VA | Bytes | SHA256 |
| --- | --- | ---: | --- |
| Triangle parent | 54604 /454604 | 452 | 428cd10422c7fdcbb5eae3105b3ea222b96dae96f7bdc0b3be302d1f314f6d2a |
| Row renderer | 547C8 /4547C8 | 248 | 46637524e3c4e0a9a68dd26471b39717d4512c659234f964cd1f03e27bd85af3 |
| Left edge setup | 548C0 /4548C0 | 102 | 061b4043c497919f2c3d26a3e7a76bfd059397caf43730d555452b876a66f9a7 |
| Right edge setup | 54926 /454926 | 102 | 295d2c69380f7f4a3733ba37beb9318228504db86abf9eb5e1975d8b7d980845 |

All decoded bytes are reachable in each bounded CFG; all paths end in RET and
all branches stay inside their body. There are no inventoried overlaps. Original
code table slot19 points to wrapper44F1CF, whose CALL invokes454604 and whose
JMP rejoins44F17D. Relative instruction scans find the parent only at44F1CF;
rows are called at45472E/4547C1, left setup at4546EA/45475D and right setup at
4546F9/45476C. No HIGHLOW-relocated absolute references target these four
entries. Ghidra xref queries return no recognized references for them; the local
instruction/data evidence supplies these boundaries, not guessed source labels.

## Recovered interface and state

The original parent takes a36-byte packet in ESI and preserves EDI, the outer
command-list cursor. Its packet contains the opcode, three 8.8 fixed-point X/Y
vertices, a color byte at28 and an encoded lookup word at32. It publishes that
word with bits8..15 replaced by the color byte, sorts vertex pointers by signed Y
with the original tie behavior, then copies selected vertices into working state.
The renderer applies the selected lookup row to **existing destination pixels**;
it is not a flat-color fill or an invented blending formula.

The56-byte working view VA4B64F8..4B652F contains row start/count, left/right
16.16 X positions, left/right steps, the encoded lookup word, a preserved opaque
DWORD at+28 and three copied vertices at+32. Existing framebuffer49C9F0,
integer viewport49C9FC..49CA08, rasterizer pitch49CA3C,600 row offsets49CA44
and exclusive bottom49CA18 are shared. Exclusive integer right49CA14 is
independent original storage, not the fixed right clip bound at49CA34.

Left/right setup take first/end vertex pointers in ESI/EDI and write their
respective step/start-X fields. Their callers reread those global results;
incidental scratch GPRs/flags are not C return values. Row rendering consumes
the working state. The parent/children receive explicit typed C parameters under
DEV-007, keeping production in the directly compiled Lisa module. Original
source filenames and original C qualifiers remain unknown.

## Behavior that must be retained

The parent checks all three X coordinates against signed limits+-0x7D0000,
but first/middle Y have no equivalent check and final Y has only an upper check.
The repeated first-X lower check is not a missing Y check to repair. Partial
coordinate stores on rejection, opaque state, signed Y ties and zero integer-row
skips are observable. Each nonempty half sets two real edges and invokes the
complete row renderer; no helper is replaced with a success stub.

Edge setup divides `(signed32 deltaX)*65536` by the adjusted signed raw deltaY,
retaining quotient-overflow faults. For unsigned deltaY<=64, the original
conditional negation uses the signed **input X comparison** from SUB/JG, not the
sign of a potentially wrapped delta. Small differences choose denominator65;
large differences with deltaY<=3 choose3. The first-row fraction correction uses
an arithmetic step shift before multiplying, preserving rounding loss.

Rows perform top/bottom and left/right clipping, then sample/write backward.
The next destination byte is fetched before storing the previous transformed
byte; packet/frame/lookup overlaps must retain that pipeline. Row counters,
steps, framebuffer advancement and all products wrap at32 bits. Top clipping's
SUB/JLE must retain overflow-aware signed operand comparison. Zero row counts
can enter the original do-loop when not clipped; no zero-success fix is added.

## Validation and supported commands

`uv run tools/verify_lisa_lookup_triangle.py --record` compiles the complete
production Lisa C89 module with provisional GCC16.2/LLD, authenticates all four
body hashes and opcode19's caller, then executes288 paired original/C roots.
The parent has126 cases, rows36 and each edge63. Six vertex permutations,
signed Y ties, fractional coordinates, both half-edge swaps, clipping, seeded
random triangles and full320x200/640x480 contexts are covered. Packet/frame
and lookup/frame overlaps exercise the backward prefetch/store pipeline.

Differential checks compare all512KiB of fixture RAM, all56 work bytes,
3,675,282 ordered data/work accesses and the actual child-entry sequence.
Seven memory faults and five division faults retain their surviving prefixes;
expected outcomes are independently required per case. Normal stack return,
applicable saved registers and unchanged x87 CW/tag are checked. A fresh
Unicorn instance follows a fault because stopping a divide exception leaves
pending internal exception state in Unicorn2.1.4; this does not suppress faults.

The same288 cases also pass paired native Windows execution. Owned worker
contexts supply private original register inputs and normal C arguments;
real RETs and a vectored exception observer capture normal/fault termination.
The original image is HIGHLOW-relocated to30000000 and the rebuilt DLL is
forced away from its preferred10000000. No original instruction is patched,
no assembly shim is used and no child is replaced. Actual original CRT heap
bootstrap RVA6AE90 runs; the authentic cdecl Menu_InitRasterizer wrapper2BE0
calls the private table initializer4F070 and its real callback chain. The C
side calls Lisa_InitRasterizerTables directly with real MSVCRT allocation.
All600 generated row offsets are checked before each triangle/root invocation.
Native checks compare full RAM/work, saved registers, unchanged CW/tag and
seven access-violation operation/address identities plus five integer faults.
The disposable archive is
`build/runtime/lisa_lookup_triangle_native/native_triangle_result.zip`.
Original executable/assets remain untouched.

The shared verifier registers this contract as its99th serialized suite;
`tools/workflow.py complete` must pass its real compilation, fidelity, export
and commit gates before the feature is complete. Emulation memory fixtures
seed the already validated600-entry table; native checks use real initialization.
Module work is disjoint from caller RAM. Arbitrary module-global aliases,
concurrency, raw fault GPR/flags/stack, incidental private scratch outputs,
original code/protection-map equality and full dispatcher integration are
outside this contract. Original compiler identity, instruction equality and
linked equality remain unestablished. This dependency group does not implement
the full23-way dispatcher, scene initialization, presentation or playable game.

## Lookup edge slope setup

The 56-byte workspace begins at VA `0x4b64f8`. The row renderer reads
the row start at the base. The parent passes pointers to its vertices at
offsets 32, 40 and 48. The left and right setup routines store their
steps at offsets 16 and 20, reread them after loading the first vertex,
and publish the corrected X positions at offsets 8 and 12. These
independent instructions bind one workspace symbol for all four routines.

The four parent calls now load ESI and EDI with the first and last
vertices. Earlier complete-unit C output used 377 bytes per slope and
received stack arguments. The register entries retain the signed SUB/JG
magnitude selection, the unsigned small-height tests and the signed
EDX:EAX division. The left entry shifts EDX first and the right entry
shifts EAX first. Each complete compiled extent matches 102 bytes after
resolving the three workspace references.

## Opcode 19 parent and row renderer

The dispatcher writes the four integer viewport bounds consecutively
beginning at VA `0x49c9fc`. The row renderer compares its row to the
second field at `0x49ca00` and clips X against the first. The dispatcher
also publishes right plus one at `0x49ca14`, which the row renderer
rereads for its exclusive right limit. These references qualify the
viewport rectangle and exclusive right bound separately.

The ESI packet parent preserves the outer EDI command-list cursor and
retains the original vertex sort on equality, repeated first-X lower
bound check, and partial workspace updates on rejected vertices. The
four slope calls and two scanline calls use the private register
interfaces. The row renderer counts down its workspace row count in
memory, keeps the row base minus one in EBP, and reads the next
destination sample before storing the previous transformed pixel.

The earlier C implementations used a cdecl parent and preserved working
registers across the scanline calls. Symbolic assembly with checked C
field offsets recovers all 452 parent bytes and all 248 row-renderer
bytes after address correspondence. The C dispatcher supplies ESI and
saves the live C registers around the private parent.
