# Windows collision reflection leaf

Owner race, complete decomp/src/race.c. Authenticated Windows SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
RVA2A8D0 has298 complete native bytes and sole observed call42A505 from parent29A40.
Identity-first read-only Ghidra evidence is retained in
build/race-collision-reflection-ghidra.json and -caller-ghidra.json; parent inspection
is build/race-checkpoint-sources-ghidra.json. No DOS source/signature is accepted
as Windows evidence.

The caller passes a six-double48-byte record: normal at0/8/16 and mutable velocity
at24/32/40. The native routine reads all velocity words first. It rotates by yaw
FPATAN(normal.z,normal.x), then pitch FPATAN(normal.y,rotated normal.x), reflects
only a nonpositive perpendicular component, and rotates back. Hardware x87
FPATAN/FCOS/FSIN, selected binary64 spills and extended live values are significant.
NaN comparison does not take the write path. The X output is written high DWORD,
then Y double, then X low DWORD, then Z double; no normalized/dot-product substitute,
null checks or normal-length repair is inferred.

## Source and documented assembly exception

The tested C intrinsic candidates emit234..351 bytes. They differ in ordered
packet reads/writes or physical x87 state, including the simple normal(1,0,0),
velocity(-1,2,3) case. C graph/rotation/product forms, phase boundaries and complete
race-unit /G4,/G5,/GB processor candidates do not produce the native routine.
All processor settings are restored. No historical option is inferred from
these unsuccessful tests. Reports are retained in
build/race-collision-reflection-{c,expression,rotation,processor,graph,product,barrier}-trials.json;
actual failed observations include -nonvolatile-before.log and -inplace-before.log.
Unqualified legacy formulas were hypotheses only; no DOS binary/range or historical
behavioral receipt establishes a Windows claim.

The final source is a documented hardware x87/ABI exception in the complete race
unit. Its named48-byte input and40-byte frame layouts have compile-time assertions.
Three readable arithmetic phases retain the native trig and mixed binary64/extended
operations, spill roles, unordered predicate and split output stores. The C-callable
naked entry loads the argument before allocating the authenticated frame, then
restores exactly that frame and uses ordinary RET. Integer nonvolatile registers
are untouched. No opaque byte payload, original instruction-byte array, output
patch, guessed backing or truncated comparison is used.

The intermediate compiler-built frame/condition emits313 bytes and agrees on all
packet and physical x87 observations, but146 packet-fault integer/ESP snapshots
differ. The explicit frame fixes those states. A C-local-frame candidate instead
changes packet accesses and is rejected; see -local-frame-paired.log and
-local-frame-trial.json. The manual ABI is justified by these reproducible frame,
argument-load and FP-state observations, not a claim that every C formulation is
impossible or that the historical source used assembly.

The final complete COMDAT has288 bytes versus298 original and remains different.
A read-only encoding diagnostic finds the same116 instruction operations and
internal branch targets, with ten native zero-stack-displacement forms one byte
longer than the assembler's forms. This explains the size difference; it is not
an alternate matching rule or a match certificate. The production byte comparator
is unchanged and retains the whole298/288-byte difference. No padding, raw encoded
instructions or copied instruction bytes are injected to force equality.

## Fresh component and limits

The1238-case component executes the actual original and source leaf, with no
callee models or original-code fallback. All1238 captured integer registers,
flags/ESP, all eight physical x87 registers/control/status/tag, ordered packet
reads/writes, faults and final data agree:1002 normal cases and236 memory faults.
There are435 changed-packet cases and31 independent exact axis-reflection oracles.
Fixtures cover signed zeros, zero normals, NaNs/infinities, large/small values,
random packets, unaligned records, six x87 controls, nonempty FP stacks/overflow,
partial velocity reads, protected and split output stores, unreadable argument
slots and frame-store faults. The ordinary ABI/nonvolatile preservation is checked.
No FIP/FDP/EIP/full CPU, OS exception delivery, parent collision behavior, native
game or executable-layout equality is certified by these bounded fixtures.

Fresh full/index audits must preserve all504 established matches,82 existing race
bodies/references, all98 other runtime units and all data, headers and profiles.
Only one source function is added; no new mutable/readonly backing or address map
is introduced. Required tests, fidelity/import/data checks, current database/both
dashboards and normal staged rebuilding remain mandatory. Linking is still
unfinished; this leaf is recovered ahead of its unsourced parent.

## Parent work still outstanding

Parent29A40 owns3718 native bytes and is called without arguments at434298. It
uses the reflection leaf plus unsourced native collision helpers292C0/791 bytes
and295E0/1065 bytes. Its raycast entry412FC0 is absent from the current inventory,
so that boundary and interface must be recovered from Windows instructions before
admission. The parent also consumes mutable checkpoint records, racer/camera
state and scratch polygon views whose canonical ownership remains to be recovered.
No addresses, allocation extents or DOS-backed implementations are invented to
satisfy these dependencies. Parent remains unsourced while independent leaves
are reconstructed and compared.

## Current dependency/data follow-up afterdd0790a

The preceding parent dependency paragraph describes the earlier state. Polygon
295E0, impulse292C0 and raycast12FC0 are now inventoried and reconstructed; the
first two match. Reflection remains different288 versus298. Fresh complete
parent/constructor/caller inspection authenticates the152-byte checkpoint record,
its canonical pointer and two32-byte polygon work buffers. Twenty-two consumed
coefficients and the exact writable diagnostic are source-built and bound without
changing instruction comparisons. See
[the current checkpoint data evidence](windows_race_checkpoint_data.md). Parent
29A40 remains unsourced; shared rectangle producer497EF8/497F48 still needs a
verified source extent, and native collision/game/link/layout are unfinished.

## Checkpoint parent follow-up after2fbc824

The earlier unsourced-parent/shared-producer limitation is superseded by
[the complete checkpoint parent evidence](windows_race_checkpoint_parent.md).
The full3718-byte29A40 body now has source, with a documented native x87/frame
exception. The actual type9 reader and all twelve307B0 emit sites establish the
shared256-byte rectangle grid through its final consumed row, rather than from
neighbor adjacency or the parent lifetime word. Controlled paired evidence
covers all877 parent instruction starts with real source FTOL/RNG and explicit
service models. Reflection and other differing helpers, missing game roots,
complete production linking/layout and native game acceptance remain unfinished.
