# Native dynamic-source volume, snapshot quad and elimination emission

This is a historical byte-matching/native-frame record. All three producers now
have complete C behavioral contracts: [dynamic volume](../ports/race-dynamic-volume.md),
[snapshot quad](../ports/race-snapshot-quad.md) and
[elimination emission](../ports/race-elimination-emitter.md). Original data and
bugs remain; physical stack/instruction and match-count requirements below
describe retained earlier implementations. Current contracts state their bounded
native coverage and separate whole-game limits.
Live progress comes from `python tools/port_status.py`.

The complete producers remain in the existing race owner, with ordinary cdecl
ABIs void(void), void(SceneryParticle *, int32 slot) and void(int32 racer_index).
Original source filenames are unknown. Pinned VC4.2 compiles the full production
translation unit. No instruction blob, emitted opcode directive, extra padding,
comparison mask/truncation, runtime stub or modern compiler is introduced.

## Authenticated original instructions and callers

IGN_WIN.EXE is915968 bytes, image base400000, SHA-256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Fresh identity-first read-only Ghidra inspection reads all three complete bodies,
incoming references and caller windows. All2602 bytes from its10 responses are
independently checked against the authenticated PE. Evidence is
build/effects-native/original-evidence.json, SHA-256
b4ca9f605521e6811a636ddd12b126f12b7194a40f3ca6bcc3a589a8fbfbc6f3.
No original binary, assets or Ghidra changes are saved.

| Function | RVA / complete bytes | Caller in34190 | Original SHA-256 |
|---|---|---|---|
| Race_UpdateDynamicSourceVolumes / dynamic-source volume |2AA00 /681|4342A6|b57b73486d04d9c344e89e3e3ec94fd73fc08cef43a780cc179c1a6978a4bf6d|
| Race_UpdateSnapshotQuadParticleType9 / snapshot quad |31D00 /831|4341FB|fe17242695d4b2aae45d30eac6b74485d569978ae70137379f851ba7bf761cac|
| Race_SpawnEliminationParticles / elimination particles |44890 /898|43432D|bdc98c468a305c5cd7f319e8fcbc9bdf83ef0332d6cb32c1c7efc1c95f37dff7|

## Complete-owner compiler controls and symbolic exceptions

Four complete-owner controls remain different. Their actual commands, compiler,
source/object hashes and results are in build/effects-native/c-controls/results.json.
No flag override is adopted. Native default and size trials match every complete
extent; their full sources, commands, bindings and results remain in
build/effects-native/trials. The assembler requires explicit two-operand FADDP
spellings; the initial one-operand trial fails compilation and is corrected before
adoption. No encoding patch, byte producer or comparison exception is used.

| Body | Original | Baseline C | /G5 C | /O1 C | /Og- C |
|---|---:|---:|---:|---:|---:|
| Dynamic-source volume |681|769|769|691|979|
| Snapshot quad |831|740|740|686|1082|
| Elimination emitter |898|992|992|953|1105|

## Preserved behavior and data dependencies

The volume updater still resolves each voice before the POS/setting gate, uses
signed live count tests and an8-byte source cursor, and publishes only volume at
SoundVoice offset12. Finish/split/cinematic gates and the unchecked20-byte camera
records remain. The actual camera base498538 is already authenticated; +8 is the
Z float of the existing five-float record, independently used by earlier source
consumers. New sizeof/offset assertions retain record20, field8 and the existing
105-float backing. No camera/source-list capacity or new storage is inferred.

Both actual coordinate conversions, low32-bit squared-distance sums, zero-sum
1.0 construction, signed FILD and hardware FSQRT remain. Negative wrapped sums
still reach masked invalid operations. Only the first listener's negative factor
is clamped. The second remains unclamped; unordered comparison can replace the
first. Its fresh Z base reload, cached first-listener base, live descriptor reads,
real ftol operations and track4/first-two-records ordered volume overwrites remain.
The pre-save loop counter and the voice spill before resolver-argument cleanup
retain their original stack locations. No frequency store or distance repair is
introduced.

The quad snapshots its vertices, anchor, frame table, texture, frame/step, age and
lifetime before callbacks. Initial geometry still has four vertices and two
44-byte faces, primitive19, original indices, cached texture and radius20.
Cached anchors use signed /1024, orientation is zero, and the actual move/update/
log path precedes frame advancement. All12 UV reads retain the original two
patterns, wrapping shifts and alias-sensitive order. Expiry hides before clearing
type; cached age and frame publish last, with the frame store between restores.
The fourth vertex Z is held in EDX; its stack view deliberately contains three
complete vertices and only the fourth X/Y, rather than inventing a twelfth spilled
word. Every original mesh/descriptor/particle layout assertion remains.

The emitter still performs two unconditional publications, then actual RNG*2 and
ftol control the optional third. Wrapped racer indexing, cached/fresh racer bases,
RNG order, extended noise-plus-velocity order, frame FILD/FADDP, all real conversions
and angle reads remain. The two parameter sets retain their exact stores and frame
pointers. Shared scratch uses its canonical100-byte SceneryParticle view; stores
end at field58/offset88 and the last eight bytes remain untouched. No tail reset,
index check, noise spill, reassociation or additional RNG call is introduced.

All old numeric/string definitions, initialized game backing, COMMON extents,
headers and assertions remain. Superseded C bodies and unused DOPPLER, ELIMINATION
and remaining BILLBOARD macros are removed. Actual renderer, voice resolver, RNG,
converter, visibility and publisher definitions remain the callees.

## Typed frames and mandatory source/linked checks

A CFG stack-depth proof checks every reachable original instruction, agrees at
every branch join and returns to the incoming ESP at each RET. Each ESP operand
is bound to its typed save/local/caller field with the actual transient argument
or prologue adjustment: build/effects-native/stack-field-proof.json. These views
allocate no C runtime storage. The packed Doppler union names reused integer/
binary64 slots; the emitter's reserved local remains opaque and uninitialized.

| Body | Borrowed view bytes | Local words / arguments | Saves | Prologue bytes | FPO flags |
|---|---:|---|---|---:|---|
|2AA00|44|6 /0|EBX,ESI,EDI,EBP|22|1416|
|31D00|100|18 /2|EBX,ESI,EDI,EBP|12|140C|
|44890|28|1 /1|EBX,ESI,EDI,EBP|23|1417|

The existing tools/race_particle_frames.py registry now requires all six adopted
particle/effect bodies, full comparisons, decoded entries/every return tail and
actual original FPO. The volume counter before register saves, quad interleaved
argument load/scheduling NOP and final publications, and emitter argument load
before SUB ESP/index arithmetic remain explicit guards. Missing owner scope,
partial/different/blocked bodies and changed compiler placeholders fail closed.
Completion and actual-index code-order validation require every check.

Production binds only qualified FPO debug fields on the complete owner copy after
all earlier race frame bindings. The new three add nine changed debug payload
bytes; the six-entry registry changes17 overall, including eight already qualified
in the preceding batch. Code, data, symbols and relocations are untouched by frame
binding. Linked verification requires actual race.obj ownership and all native
frames. Generic linked-game verification still checks every actual body/operand.
All previous data/frame/layout/import/resource/library checks remain mandatory.

## Retiring an unreferenced compiler artifact and renewing private names

The old C zero-distance assignment causes VC4.2 to retain an unreferenced private
binary64 1.0 literal at source readonly offset3536, preceded by four alignment zeros
at3532. Earlier Doppler evidence explicitly recorded this source-only artifact,
with no guessed original address or source match claim. The native routine builds
its required factor in stack DWORDs and no longer causes the compiler artifact.

The old complete contribution is3544 bytes, SHA-256
963999e82f8a220b682df7cf243249828841ce4c231c0c3447aa2fed7c85407a.
The new complete contribution is3532 bytes, SHA-256
5650059ab828309856118a463fee8f1ca9003b935f914a22045da4fa2c751570,
exactly its unchanged prefix. Actual old private symbol $T30438 at3536 is the sole
definition in the retired range, has no relocation references, and no DIR32/REL32
reference via a readonly definition targets that range. No public or mapped data
identity is retired. All retained bytes, permissions, offsets and relocation
absence remain. Evidence with actual manifests/object hashes and definitions is
build/effects-native/private-and-artifact-proof.json.

| Previous private label | Current label | Unchanged offset | Original VA |
|---|---|---:|---|
| `$T30113` | `$T30160` | 3456 | 0x47a950 |
| `$T30115` | `$T30162` | 3464 | 0x47a958 |
| `$T30164` | `$T30211` | 3472 | 0x47a9b8 |
| `$T30204` | `$T30251` | 3480 | 0x47a848 |
| `$T30205` | `$T30252` | 3488 | 0x47a850 |
| `$T30206` | `$T30253` | 3496 | 0x47a858 |
| `$T30276` | `$T30323` | 3520 | 0x47a860 |

The seven correspondences follow actual definitions and identical retained data,
not equal floating values or temporary-name arithmetic. Existing native-asset
and spatial-numeric guards still require the entire current readonly contribution,
all semantic values, definitions, original identities, operand reads and linked
backing. Only the qualified source-only tail is retired; the guard is not a
prefix-only comparison and rejects any extra/missing byte. A new negative test
explicitly rejects reintroducing the old12-byte literal/padding trailer.
No alias object, new runtime storage or original instruction bytes are emitted.

## Validation and unfinished work

Focused production comparisons match all three whole bodies. The frame negatives
now exercise all six registered routines, every entry/exit byte, native FPO fields,
partial scopes, compiler placeholders and linked ownership. Full completion must
preserve all718 prior matches. Expected totals are721 relocation-aware matches,
82 differences and0 blockers across803 source functions; actual reports determine
progress. The original default LIBC/OLDNAMES hashes and ownership remain pinned,
and vendor code contributes no source reconstruction progress.

All803 source work items and804 compiled source functions still require the normal
full tests, fidelity/export audits, production link and staged gate. Absolute
original layout, remaining source/metadata/code fragments, native game acceptance,
two clean identical production builds and exact executable equality remain open.

The later [attached particle/burst/voice native evidence](windows_attached_burst_voice_native.md)
supersedes the corresponding differing schedule and earlier private numeric names.
It preserves the complete3532-byte readonly contribution, all earlier assertions
and all existing checks, and extends the mandatory particle frame registry to nine.
Earlier measurements remain historical.

The later [complete Doppler numeric-view evidence](windows_doppler_numeric_view.md)
recovers the original1.0 and opaque zeros in their authenticated56-byte span and
preserves the existing updater match. It supersedes earlier source private offsets;
all old values and the configuration view remain. The unmapped compiler trailer
cannot substitute for the canonical original layout. Earlier results are historical.
