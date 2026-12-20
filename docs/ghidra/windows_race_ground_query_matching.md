# Complete ground-query reconstruction in progress

Declared direct owner race_ground_query, whole Race_QueryGroundSurface RVA27DC0/2406.
Fresh identity-first instructions, four callers, complete decompilation and all
references to the result/scratch/candidate bases are retained in
build/race-ground-query-ghidra.json. Original source filename is unknown;
no existing function/TU is split. Original target SHA256 is
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

The source implements both normal and special object paths, wrapped integer
geometry, projected point parity, material filtering, racer contacts, post-write
nonfatal logging, best candidate selection, normal/vertex packet publication and
stale-tail miss behavior. The shared state is a deliberately undefined external
non-owning796-byte address view at4C5498. Offsets64/104/144/784 bind the observed
X/Y/candidate-address/Z regions; the640-byte middle window measures the known
address separation and is not an allocated candidate capacity. Actual backing/
allocation/complete adjacent ownership remains unresolved. No capacity clamp,
owned array or production empty/success substitute is introduced.

Two correspondences bind the state view and authentic25-byte diagnostic499328.
The diagnostic is a normal C string initializer with the original Latin1 bytes,
newline and NUL. Existing canonical Lisa/racer cells and real Log_Printf are
reused. The nonfatal post-write comparison with4C5728 is not a bounds guard;
unchecked later writes and aliasing remain part of reconstruction.

Compilation, strict comparisons and bounded execution/data/provenance checks
must establish current claims. An unfinished different result remains explicit.
The backing state, exact code/layout, remaining game callees and whole executable
equality are not established by this source.


## Complete C producer and current limitations

The retained producer has separate normal-object and special-object traversals,
matching the native path topology. The earlier folded1892-byte candidate is
rejected as a code-generation direction. The full separate-path COMDAT emits
2233 bytes versus2406 original bytes and remains different. No range, instruction
comparison or previous match is weakened to admit it. The actual special packet
store order comes from disassembly: material, translation, vertex coordinates,
then object metadata. Ghidra's lifted assignment ordering is not used as a store-
order proof. The initially differing special-store candidate is corrected.

The query retains signed16 object kinds, normal kinds below100, special kinds
300..349 gated by the previous result tag, wrapped abs/centroid/intersection/cross
products, native signed division and the original signed-overflow divide trap.
It retains exact material filtering, positive-mask racer contact slots and their
terminators, repeated live state reads, best nonnegative height selection and
stale packet tail on misses. Candidate writes precede the logging threshold;
9..12-record fixtures retain the warning and later scratch aliasing instead of
introducing a limit. Source uses real Log_Printf, never an error-return shortcut.

The source borrows canonical LisaSpatialObject/LisaObjectMesh/LisaCamera and
racer cells. Six new assertion groups bind the64-byte packets,44-byte polygon
stride,12-byte vertices, consumed object homes and non-owning state-window
offsets. The state symbol is truly undefined, with no COMMON/BSS allocation.
The actual backing/total allocation remains unfinished; the view does not assign
meaning or ownership to its intervening bytes. The only emitted runtime data is
the authenticated25-byte C diagnostic. Both new addresses are original evidence,
not placement guesses.

## Fresh bounded comparisons

The182 original/source pairs reach all646 native and584 source instruction
starts. There are161 returns,20 memory faults and one native signed-divide
exception, with44 actual logging calls. There are101 independent full-packet
oracles and five no-object miss oracles. Fixtures cover object/material classes,
previous-tag gating, radius/height/centroid boundaries, multiple candidates,
degeneracy, wrapped zero-area products, logging after8 candidates, state-aliasing
overflow, log-time active-index/camera/mesh/tag mutation, malformed dependencies,
protected state/racer/arguments/frame/return and four x87 control settings.

Within the explicitly compared scope,180 cases agree on ordinary cdecl result/
saved-register ABI, ordered shared-memory writes, final state/input/contact data,
logs, fault accesses and x87 state. Compiler-private registers, extra input reads,
temporary stack contents and fault PCs are not claimed equal. Two frame-write-
protection cases remain different and are retained as counterexamples: original
first protected write is entry ESP-60, source is entry ESP-28. They are not
filtered or marked passing. The paired tool returns nonzero and stores state
`different`, just as strict instruction comparison does. Full receipts, exact
fault tuples, coverage and manifest/object/probe hashes are retained as
race-ground-query-paired.json. Only Log_Printf is modeled; fixture state backing
is not a production definition and the source lane has no original-code fallback.

The production link can now resolve the real query function, but its borrowed
state symbol remains unresolved. No complete parent/game execution, original
backing extent, complete link/layout or executable equality is claimed. The
required full101-unit queue must preserve all589 prior relocation-aware matches;
this batch adds one sourced different function, not a new function match or a
resolved Lisa code-region blocker. SQLite and both dashboards must report that
unfinished state. Data/provenance/history/export audits and the normal actual-
index gate remain mandatory.

Later shared image-backing recovery: [windows_zero_fill_layout.md](windows_zero_fill_layout.md). The complete PE zero region supplies physical backing without assigning individual buffer capacities; the incomplete arrays/non-owning views and unchecked indexing remain. Historical linking limitations above are retained as prior results.

## Windows C behavioral review

The [query contract](../../tracking/behavior/0x27dc0.json) checks the original
calls at 0x42479e, 0x426d31, 0x435cee and 0x435d13 and exercises the complete
[production owner](../../decomp/src/race_ground_query.c) with a writable cdecl
stack. A miss sets only word zero to −1. That stale tag prevents a subsequent
kind-301 object from publishing a special hit. With a nonnegative prior tag
below 350, a special hit overrides a normal plane in either object order.
Positive wheel indices still receive normal contacts and two terminators.

The [differential fixture](../../tests/ground_query/run.py) compares ordered
stores, modeled logging, packet, image and heap across 116 inputs. Nine through
twelve accepted triangles give one through four warnings after publication.
The warning does not stop traversal. The [native caller](../../tests/ground_query/caller.c)
checks successive plane, special, miss and gated queries against linked storage.
Changing the miss tag to zero fails 52 comparisons and exits 43 in that caller.
The earlier protected-frame differences remain outside the writable-stack
contract. These controls do not exercise the four complete parents, actual log
I/O, arbitrary traps, or prove gameplay or a safe candidate capacity.
