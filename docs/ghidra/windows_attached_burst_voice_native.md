# Native attached particle, control burst and surface voice

The attached sprite now has a [reviewed complete C port](../ports/race-attached-sprite.md)
and [behavioral contract](../../tracking/behavior/0x32bb0.json). Its cached packet
values, height/root read order, separate clamp stores, real FTOL low words and
renderer/expiry/publication ordering are verified within that scope. The
register/frame/machine-code measurements below are historical; their source
matching requirements are not the current behavioral acceptance standard.
Surface voice remains separate work.

## Control burst in C

The [control burst review](../../tracking/behavior/0x43320.json) covers
the void cdecl function called at 0x4423d7, 0x4425c0 and 0x442eef.
It truncates the two sound coordinates at racer offsets 0x50 and 0x48
before float conversion and requests sample model + 4. Only model 3 with
an unresolved voice at +0x5c4 requests looping sample 3 using position
coordinates. It writes the returned handle, including zero, to the racer
selected before that second call.

Each burst attempts ten publications with five random draws each, smoke
row 9 and 50 at +0x58. The final eight scratch bytes survive. The
[differential tests](../../tests/control_burst/run.py) change the active
index across calls, model sound returns and run the original publisher.
The [native caller](../../tests/control_burst/caller.c) exercises the
pending flag at +0x550 with sound disabled. Audio playback, the other
caller paths and complete parent behavior remain outside this review.

## Historical native implementation

All three complete producers remain in the existing race.c owner. Their cdecl
ABIs remain void(SceneryParticle *, int32 slot), void(void) and void(void).
Pinned VC4.2 compiles the complete production translation unit. No original opcode
payload, emit directive, padding producer, comparison mask, modern compiler or
replacement callee is introduced. Default LIBC/OLDNAMES remain pinned.

## Authenticated instructions and callers

The target is IGN_WIN.EXE,915968 bytes, image base400000, SHA-256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Fresh identity-first read-only Ghidra inspection checks all2460 body bytes and
320 caller bytes against the authenticated PE. Its12 responses are retained in
build/attached-burst-native/original-evidence.json, SHA-256
266714ff2118d8387aeac7f55c0f62170d24c2d627284bc22747ccd025e8a48e.
The original binary, assets and Ghidra project remain unchanged.

| Producer | RVA / complete bytes | Original incoming call sites | Original SHA-256 |
|---|---|---|---|
| Race_UpdateAttachedSpriteParticleType11 / attached particle |32BB0 /880|43420D in434190|47a9a33ed94c5cf2ee797dccb820cd167819f383923c8d9ef35af30d1e5dcd32|
| Race_PlayAttachedBurstVoice / control burst |43320 /790|4423D7,4425C0 in442030;442EEF in442EC0|97fadb0bca2f041ba8ab51d3efe9453004aa89a116f037a66537211a06c91bca|
| Race_UpdateSurfaceVoice / surface voice |44FA0 /790|442111 in442030|14aba9071001f31b50713e864dfddd7431ee1a305f724cfbe902dffd26bd5131|

## Complete-owner controls and symbolic assembly exceptions

The baseline C, /G5, /O1 and /Og- complete-owner experiments all compile and remain
different. Actual commands, source/object hashes and results are retained in
build/attached-burst-native/c-controls/results.json. No experimental flag is adopted.

| Producer | Original | Baseline C | /G5 C | /O1 C | /Og- C |
|---|---:|---:|---:|---:|---:|
| Attached particle |880|859|859|734|1201|
| Control burst |790|854|854|756|952|
| Surface voice |790|825|825|799|1241|

Default and /O1 native whole-owner trials match all six full extents. Their actual
sources, commands and symbolic bindings are in build/attached-burst-native/trials.
The initial burst trial exposed the missing smoke-row expression; the existing
288-byte g_raceSmokeFrames[18][4] backing proves row9 at root497FF8+144=498088.
The adopted sizeof expression retains the existing canonical root and addend.
No new global/callee address is guessed or introduced.

VC4.2 rejects nested offsetof expressions and unsigned negative-offset enum
arithmetic in inline assembly. The adopted named outgoing-argument type uses the
sum of its two member offsets and signed casts instead. All layout assertions
remain and additionally qualify the complete outgoing view. This changes no code
or data meaning. Focused production comparison matches each complete body.

## Preserved behavior and dependencies

The attached sprite retains six native unsigned high/low DIV wrap paths, original
vertex-age clamping, fresh racer-base reads before its three actual ftol coordinate
conversions and live descriptor fields. Y rotation remains in EDI and Z in ESI;
only X is cached in a local. Move/update/log callbacks precede final publications.
Expiry hides the mesh before clearing type. The final rotation and age stores
remain interleaved with register restores. Existing mesh, descriptor and particle
views/assertions remain; no storage, index guard or arithmetic repair is added.

The burst converts real ftol results to binary32 directly in the original outgoing
sound slots, preserving the unspilled X value and nine-argument call ABI. Optional
model3 looping voice handling, cached racer publication and the ten scratch/RNG
emissions retain their original live reads and x87 order. The shared100-byte
SceneryParticle scratch writes end at field58/offset88; its final eight bytes remain
untouched. The canonical smoke-table row and original sound/conversion/RNG/publisher
callees remain. Superseded C schedules and unused attached-particle macros are
removed; game-facing declarations and all old numeric/string definitions remain.

The surface voice retains the disabled two-handle mute path (frequency1000,
volume0), finish/split/cinematic gates and cached/fresh listener roots. The first
listener retains0.8 scaling and its sole negative-factor clamp. Wrapped square sums,
hardware FSQRT and integer zero-distance quotient remain. The second listener reads
X twice without the first scaling; no corrected Z read is introduced. The real
register-ABI _CIfmod and ftol calls, unchecked selector9-to4 table lookup, wrapped
frequency product, high-only volume clamp and selector-versus-voice-zero test all
remain. Both native return paths restore the same frame. No CRT body is restored.

## Typed borrowed frames and mandatory native checks

build/attached-burst-native/stack-field-proof.json checks every reachable original
instruction, branch-join depth and zero net stack change at every return. Every ESP
operand is bound to its typed field with actual transient argument adjustments.
These compile-time borrowed views allocate no C storage.

| Producer | View bytes | Local words / argument words | Saved registers | Prologue bytes | FPO flags |
|---|---:|---|---|---:|---|
|32BB0|56|7 /2|EBX,ESI,EDI,EBP|12|140C|
|43320|60 including36 outgoing bytes|1 /0|EBX,ESI,EDI,EBP|15|140F|
|44FA0|24|1 /0|EBX,ESI,EDI,EBP|15|140F|

The attached fixed frame is44 bytes; its typed view also names caller arguments
through its typed particle pointer. The burst fixed frame is20 bytes. Its36-byte
outgoing prefix names all nine call fields, including X/Z at offsets-8/-4 relative
to the saved-register base. Transient argument depth adjustments retain the actual
original locations; no anonymous negative scratch cell is introduced.

The existing race_particle_frames registry now requires nine complete functions,
including all earlier six. Entry checks preserve attached argument loading between
saves and its scheduling NOP, both voice routines' live active-vehicle load between
saves, and all original frame fields. Every return tail is checked. Surface has two
mandatory return ends at offsets715 and790; missing/extra returns or either changed
tail fail closed. Tests mutate every entry/tail byte and both surface returns.

Completion and actual-index code-order checks require every whole body, owner and
native FPO row. Production binds only qualified compiler FPO debug fields on a
complete-owner copy after all earlier frame bindings: the new three add nine changed
payload bytes,26 across this registry including17 already qualified. Code, data,
symbols and relocations are untouched by frame binding. Linked checks require
actual ownership, frames, every game body and semantic operand. Every existing data,
layout, import, resource, library and debug audit remains mandatory.

## Unchanged readonly contribution and renewed private names

The complete3532-byte readonly contribution remains identical, SHA-256
5650059ab828309856118a463fee8f1ca9003b935f914a22045da4fa2c751570.
No further compiler artifact or game data is retired. Seven private names change
with compiler context; actual definitions retain their storage class, offsets,
values, complete section contents/flags and relocation absence. Evidence is
build/attached-burst-native/private-proof.json with actual manifests/object hashes.

| Previous private label | Current label | Unchanged offset | Original VA |
|---|---|---:|---|
| `$T30160` | `$T30166` | 3456 | 0x47a950 |
| `$T30162` | `$T30168` | 3464 | 0x47a958 |
| `$T30211` | `$T30217` | 3472 | 0x47a9b8 |
| `$T30251` | `$T30257` | 3480 | 0x47a848 |
| `$T30252` | `$T30258` | 3488 | 0x47a850 |
| `$T30253` | `$T30259` | 3496 | 0x47a858 |
| `$T30323` | `$T30329` | 3520 | 0x47a860 |

The correspondences follow actual definitions and unchanged complete storage,
rather than equal values or temporary-name arithmetic. Native-asset and spatial
numeric guards continue to require all semantic fields, definitions, actual
operands and linked backing. No alias object, data producer or executable payload
is added. All other game storage and every earlier layout assertion remain.

## Validation and unfinished work

Focused comparisons match all2460 bytes across the three complete routines.
All nine frame tests and15 native-asset tests pass, including the earlier retired
trailer rejection. Full completion must preserve all721 prior source matches;
expected totals are724 relocation-aware matches,79 differences and0 blockers across
803 source work items, with804 compiled game functions in63 complete owners.
Actual reports determine progress. All vendor routines remain external identities
and contribute no source reconstruction count.

Normal full tests, fidelity/export audits, production linking and the staged gate
remain required. Original absolute layout, remaining differing routines, metadata
and renderer fragments, native game acceptance, two clean identical builds and
exact executable equality remain unfinished. Relocation-aware source matches do
not certify the production image.

## Preserving the established heading match

The first full completion correctly rejects a regression at29280: unchanged C
causes VC4.2 to load the turn constant before its spilled phase for the conditional
addition. Both explicit operand-order C spellings retain that different sequence.
Moving the unchanged64-byte producer definition after the confirmation dialog
restores its existing whole-range match, as qualified in
build/attached-burst-native/heading-context/placement-results.json. No expression,
ABI, data, compiler flag or linked order is changed. The established heading
source already records this compiler context sensitivity and the absence of known
direct callers. Fresh identity-first read-only Ghidra body/xref evidence is retained
in the same directory's original-evidence.json. Every original source match remains
mandatory; the rejected completion is not counted as reconstruction progress.

The later [native vehicle setup/visual/periodic evidence](windows_vehicle_effects_native.md)
supersedes the corresponding differing schedules and earlier private names/offsets.
It recovers the complete64-byte original configuration numeric view, including
25600.0 and other cells without direct reads. All earlier identities, other game
data and old assertions/guards remain. Earlier measurements are historical.

## Surface voice in C

`Race_UpdateSurfaceVoice` (`0x44fa0`) now has an assembly-free C port in
`decomp/src/race.c`. Contract `surface-voice-v1`
(`tracking/behavior/0x44fa0.json`, 21 cases, 4 mutation detections) checks the
mute path, cinematic/split-screen gates, second-listener X-twice read, selector
9-to-4 wrap, high-only volume clamp, ordered `Audio_ResolveVoiceHandle` calls
and voice writes, plus a native Wine caller. Limits: audio playback, caller
integration and caller-saved registers/flags are excluded.
