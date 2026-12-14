# Spatial raycast

## Surface selection

The [game query](../../decomp/src/menu.c) divides Z and X by the cell
dimensions with signed truncation. It [scans](windows_menu_spatial_kernel_schedule.md#collecting-candidates)
positive spans before negative spans. A miss writes −1 to the result kind
and leaves the rest of the previous result intact. A single candidate wins
without any height calculation.

With multiple candidates the caller passes the pair, X and Z to the
[height helper](windows_menu_spatial_height_state.md#behavioral-review).
For a negative signed height difference (surface minus query Y) the score
is its negation. For zero or a positive difference the score is its square.
The game wraps arithmetic to 32 bits and compares scores as signed values.
A square can therefore win by wrapping negative.

Kinds 40 through 79 have lower priority than every other kind. Within
the same priority a smaller score wins and ties keep the earlier entry.
Selection starts with the first pair as fallback, kind 79 and a score of
1,000,000,000. If every kind has lower priority and no score beats that
initial value, the first pair survives even when another has a smaller score.
The normal is the cross product of the edges from vertex 1 to vertices
0 and 2. Translation adds X and Z but subtracts Y. Both object options
are sign extended from 16 bits.

The [differential tests](../../tests/menu_raycast/ray.py) run the Windows
query and its three helpers against the corresponding production C bodies.
They compare scan inputs, height arguments, ordered shared accesses, return
values, selected invalid reads and division exceptions. The [checkpoint
caller](../../tests/menu_raycast/caller.c) checks a ground hit and the
subsequent grid move. The [review](../../tracking/behavior/0x12fc0.json)
covers the pinned x86 cdecl boundary. It excludes exception frame contents,
arbitrary corrupt grids, candidate capacity, concurrency and full races.

## Historical assembly review


Current dependency follow-up: the height helper now matches71 source/original
bytes. See [height state evidence](windows_menu_spatial_height_state.md). All
three prior height-fault exclusions are now checked; the earlier61-byte helper
limitations below describe this parent batch. The kernels remain104 versus105.

Owner `menu`, full production `decomp/src/menu.c`, RVA `0x12FC0`, complete
958-byte / 256-instruction original extent. Authenticated Windows SHA256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Identity-first read-only inspection in `build/spatial-raycast-state-ghidra.json`
retains all instructions, decompilation, four callers and caller windows. The
unreachable-hit warnings remain a Ghidra register-ABI analysis limitation; the
real EDI-producing kernels and full hit path are retained. No Ghidra edits are saved.

## Compiler and machine-state evidence

The prior typed C/ABI-block reconstruction emits930 bytes. Fresh complete-menu
trials with frame omission, forced frame retention, global optimization disabled
and size optimization emit930,930,1235 and922 bytes respectively. All issue the
first IDIV at source offset13, after the compiler establishes EBP and saves the
working registers. None matches the full extent. These are diagnostic candidates,
not retained compiler flags or claims of original settings; commands and full
objects are retained in `build/spatial-raycast-prologue-candidates/`.

Native first saves EBP, loads Z, executes CDQ/IDIV, and only then establishes EBP,
reserves12 local bytes and saves EBX/ESI/EDI. Four direct zero/overflow division
witnesses retain equal processor exceptions but different prior-C GPR/flags/EIP
and stack bytes. See `build/spatial-raycast-prologue-witnesses.json`; its exact
prior production-object hash and probe hash are recorded. Pure C with this
compiler-generated frame cannot express the native pre-frame instruction timing.

The documented assembly exception now reconstructs the complete parent using
named x86 operations, typed globals and checked member offsets. It matches all
958 source-built bytes after verified relocation resolution. There are no copied
instruction arrays, forced encodings, added NOPs/padding, trimmed ranges, changed
comparisons or compiler-profile overrides. The first valid complete-unit build
with supported typed offsets matches the entire extent.

`MenuSpatialRaycastFrame` is a borrowed44-byte view of the saved EDI/ESI/EBX,
three local words, saved EBP, return address and X/Y/Z arguments. Two locals hold
cross-product deltas; the remaining local word stays unused as in the observed
12-byte allocation. Fifteen additional assertion groups retain every frame,
width, argument, local and mesh-header condition. All existing header/layout
assertions remain byte-for-byte unchanged. The compiler rejects nested offsetof
expressions as enum constants; sums of the checked parent/member offsets express
the same layouts without relaxing assertions. No storage is allocated by the view.

## Preserved behavior, data and callees

The source retains both hardware divisions, all unchecked indices, live table/
object/mesh reloads, private EDI candidate-cursor mutations and legacy X/Z words
at the height call. Asymmetric negative/positive scoring, strict class/tie rules,
single-candidate skipped scoring, stale miss fields, signed options, wrapped
cross products, and world-Y subtraction retain the original operations/order.
It restores registers around the private kernels and publishes fields around
register pops exactly as the original, including partial-state paths.

All113 other menu instruction bodies and every prior initialized runtime datum
remain identical. Sixty-one referenced compiler-private names shift with the
same definitions, offsets, contents and relocation addends. The sole existing
configured private zero moves from$T28626 to actual$T28666 at readonly offset1080,
with unchanged binary64 zero and original VA00479140. Identity-first evidence in
`build/spatial-raycast-state-zero-ghidra.json` authenticates the original FCOM at
004043A5 and its zero operand. No other global correspondence changes.

The existing end/result/scratch storage remains4+64+88=156 zero-fill bytes;
there is no new data. The candidate base at0063A170 remains an undefined
incomplete array with unproved allocation extent. The two candidate kernels
still emit104 versus105 original bytes, and the height helper61 versus71. Their
full comparisons remain different. No inert native kernel NOP is supplied as
source padding, no callee model replaces their real bodies, and no candidate
capacity is inferred to satisfy production linking.

## Fresh execution scope

The four-function component executes the actual parent, two kernels and height
helper from the complete source menu object, versus the authenticated original
functions. There is no service model or original-code fallback in the source
lane. The source parent is additionally checked against the complete relocated
original extent before execution.

All425 cases retain equal ordered shared writes, complete fixture storage,
memory-fault access tuples, processor exceptions, height arguments/call counts,
return/nonvolatile ABI and unchanged full physical x87 state. All425 borrowed
parent-frame snapshots agree. Full parent GPR/flags/EIP and active-stack checks
pass410 cases:396 normal returns,8 hardware-division exceptions and6 parent-body
memory faults. Twelve faults in the actual private kernels pass GPR/flags and
active-stack checks with EIP explicitly excluded because of their unreconstructed
native NOP. Three faults inside the differing height helper remain outside full
callee-machine-state comparison; their shared storage, writes, accesses and
parent-frame checks remain strict. Guard fixtures execute each actual instruction
to commit lazy flags before a possible emulator memory exception.

Independent live-storage, geometry, class/distance-selection and ordered-write
oracles cover395 cases:7 misses,31 single-candidate paths and357 multiple-candidate
paths. The campaign contains21 memory faults,8 division exceptions and868 real
height calls, with kind/score boundaries, wrapped arithmetic, alignments, stale
state, guarded candidates/objects/meshes/vertices, final lookahead, candidate/object
aliasing, six x87 controls and four stack depths. The direct paired alias fixture
is separate from the independent oracle. Fixture mappings do not prove original
buffer capacity.

This establishes relocation-aware equality of the complete parent, not the three
still-differing callees, native CPU/OS exception delivery, unrestricted aliases/
reentry/concurrency, original storage allocation/layout, full-game behavior or
exact executable equality. Fresh complete/index builds must preserve all516 prior
matches and98 other runtime units. Full production linking remains unfinished.
