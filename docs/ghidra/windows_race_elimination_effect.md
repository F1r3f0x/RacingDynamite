# Elimination emitter44890

This is a historical compiler/native-frame record. The emitter now has a
[complete assembly-free C behavioral contract](../ports/race-elimination-emitter.md).
The new review explicitly preserves the seed25/velocity2^54 low wordFFFFFE07,
checks both particle-count paths and exercises real gateway and ordinary full-pool
publisher controls. Earlier physical-frame and byte-match requirements below
refer to retained prior implementations. Whole-game Elimination progression
remains unobserved. Use `python tools/port_status.py` for live progress.

Race owns the complete898-byte VA00444890..00444C11 extent. Identity-first
read-only Ghidra instructions/decompilation/xrefs, nine consumed doubles and the
caller window are retained in build/race-elimination-effect-ghidra.json and
-data-ghidra.json. Independent full decoding is in -original.asm. Authentic image
SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

Ghidra's void-argument inference is incomplete: entry reads[ESP+4], and sole
caller34190 pushes the current racer index at43432C before CALL43432D. Source
uses void cdecl(int32_t), a cached wrapping index*484C offset and ordinary RET.

Two particles are emitted unconditionally; actual RNG*2 followed by private FTOL
controls a third. Shared100-byte scratch/pool and the two existing UV-frame views
are reused. No mutable backing or frame-table copy is added. Nine distinct
readonly doubles47ABE8..47AC28 provide72 semantic bytes. Preserve every ordered
scratch store, first-racer snapshot for position/velocityX, fresh bases for
velocityZ/frame input and cached final angle base. The last eight scratch bytes
remain untouched. No age/tail reset or invalid-index guard is added.

A compile-time parameterized macro spells the two native variants without a new
helper or changed call boundary. Scoped x87 arithmetic preserves extended RNG,
FILD/FADD operand order, conversion/spill placement and original angle scaling.
Integer control/storage and ordinary calls remain source compiled; scoped FP
blocks invoke the existing x87-return RNG boundary. Complete production-TU/COMDAT
comparison, fresh component/preservation evidence, required tests/exports/link
and staged gate remain mandatory. Different results remain unfinished; native
game/layout acceptance and byte-for-byte executable equality are separate goals.

## Compiler trials and fresh component

The final whole source extent is990 bytes against898 native and remains different.
The initial1016-byte assembly-heavy form passes the initial245-case component.
Ordinary C position/angle casts and spin/chance expressions reduce it to990 while
preserving the observed behavior. A913-byte all-C candidate changes physical x87
state. A905-byte direct-C candidate with a frame FILD block initially passes245
cases, but instruction inspection reveals VC4.2 reassociation of velocity from
(R*1024-512)+V*512 to (R*1024+V*512)-512. New seed25/V=2^54 evidence changes a
published low FTOL word fromFFFFFE07 toFFFFFE08; that candidate is rejected.

A929-byte exact noise-spill candidate fixes those normal values but changes the
live x87 stack at a guarded velocity load. It is rejected too. The retained three
scoped x87 blocks preserve the native velocity and frame operations and fault-time
FP state. No comparison is relaxed and no ordinary integer encoding/register is
forced. Trial objects/results and rejected observations are retained under build/
in race-elimination-*-trial.json, -reassociation-before.log and -noise-fault-before.log.
The C macro remains a complete body with two compile-time variants, not extraction
of a favorable prefix. Static-frame arrays, layout assertions and original assets
are unchanged.

The final251-case component enters five actual functions from four complete units:
emitter, private FTOL, unit RNG, CRT RNG and publisher. No service models or
source-side original-code fallback are used. Ordered game writes, calls, publication
bytes, faults, final fixture state and all eight physical x87 registers plus
control/status/tag agree. Eight faults,70 optional-third cases and78 differing
GPR/flags snapshots remain explicit. FIP/FDP and full CPU/fault-frame identity are
not claimed. Independent checks cover225 emission/RNG cases,168 complete scratch
publications and four INT64-boundary conversion cases.

Cases cover128 seeds, signed racer indices, velocities/angles including NaNs and
infinities, signed frame edges, six masked x87 control words, two live x87 depths,
full/far pool publication, guarded racers/velocity fields, protected scratch/pool,
and mutations at real RNG/FTOL/publisher boundaries. The final scratch tail is
checked against its original nonzero bytes. Unmasked exceptions, arbitrary reentry
and native whole-game behavior/layout remain unproved.

Fresh race-elimination-effect-paired.json binds probe and object hashes. Full and
actual-index audits must preserve all501 prior matches, all79 prior race bodies
and references,98 other runtime units and existing data/headers/profile rules.
Only72 semantic readonly bytes are added, with no new mutable backing. Required
unit tests, provenance/fidelity, exports, fresh production-link diagnostics and
normal staged rebuild remain mandatory. Resolving44890 supplies a genuine missing
callee, without certifying its differing instructions or executable equality.

The later [native volume/quad/emission evidence](windows_race_native_effects.md)
supersedes the corresponding differing-producer status and earlier private labels.
It also qualifies removal of the unreferenced12-byte compiler tail while preserving
all retained readonly bytes and assertions. Earlier measurements remain historical.
