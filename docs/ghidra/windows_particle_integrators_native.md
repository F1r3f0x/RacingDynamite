# Native integer sprite, floating sprite and billboard-point integrators

These complete producers belong to the existing race.c owner; original source
filenames are unknown. The pinned VC4.2 compiler still compiles the complete
translation unit. No original instruction payload, emitted opcode directive,
comparison mask, truncation, replacement stub or modern compiler is introduced.

## Original evidence and callers

The authenticated IGN_WIN.EXE is915968 bytes, image base400000, SHA-256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
The identity-first, read-only Ghidra session reads all three complete bodies,
incoming references and caller windows; it also inspects the unchanged Doppler
routine at2AA00. Its13 responses cover3102 independently authenticated PE bytes:
build/particle-integrators-native/original-evidence.json, SHA-256
83c0609778545c6c0b69e91b1b2c41bc660226b770f27d552d5d3511a224ae6a.
No program/original binary/asset changes are saved.

| Function / role | RVA | Complete bytes | Caller in34190 | Original SHA-256 |
|---|---|---:|---|---|
| Race_UpdateSpriteParticleType1 / integer sprite |2E2E0|703|4341B3|4f9df09d49652dcf6e2ee6ea3602888a4dacff54c283d2f31504e820a621cd9e|
| Race_UpdateSpriteParticleType4 / floating sprite |2E5A0|695|4341CE|825f93566190445d14ab3a7605e715824f7b6c1c5e8ab329ca8f72310a2bd977|
| Race_UpdateMeshParticleType8 / billboard point |2EA60|767|4341F2|7c002f6bb241ac00928857628b759de35ae308be828435bdd5ecabb0b38081d6|

Whole-owner controls remain different. Their commands, compiler/source/object
hashes and results are in build/particle-integrators-native/c-controls/results.json.
No profile override is adopted. Symbolic default and size native trials match all
complete extents, before adoption into the production owner.

| Body | Original | Baseline C | /G5 C | /O1 C | /Og- C |
|---|---:|---:|---:|---:|---:|
| Integer sprite |703|655|655|635|1188|
| Floating sprite |695|747|747|690|1151|
| Billboard point |767|787|787|688|1209|

## Preserved schedules and behavior

Both sprite routines retain the original one-vertex/one-polygon setup, style7,
texture pointer, canonical800-byte slot backing and32-byte descriptor stride.
The integer sprite's initial vertex comes from particle fields3C/40/44; its
setup/age gate is field54. The floating sprite starts at zero and uses field3C.
The same frame index is independently reloaded and signed-divided by1024 for
all four unchecked rectangle reads; each texture coordinate shifts left8 with
DWORD wrap. Width and height retain independent signed /32 operations for size
and projection dimensions, followed by wrapped32-bit multiplication. There is
no cached frame pointer or additional bounds/lifetime/slot check.

Each position uses signed truncation toward zero and fresh descriptor-base
loads. The integer variant publishes its three existing orientation words;
the floating variant publishes zeros. Their native setup calls, move/update
branch, diagnostic only after nonzero update result, cleanup and returning-log
continuation remain unchanged.

Integer integration retains wrapped coordinates, low32-bit IMUL drag products,
signed /1024 velocities, wrapped gravity and frame/size/age updates in their
original order. Floating integration retains the cached vertical/longitudinal
values, live x87 drag beneath both real ftol conversions and the original
integer gravity/publication order. Neither is replaced with higher-precision
integer arithmetic, software float conversion or a repaired overflow path.
Both hide the descriptor before clearing particle type when lifetime expires.

The billboard point caches size/growth and three angular increments before
callbacks, clamps only the original variant range, and retains four original
vertices and four one-vertex face records. Its six signed /1024 descriptor
publications, four size writes, move/update/log branch and live pointer reloads
remain. The two real ftol calls keep the x87 schedule; three angular additions
and age wrap as before. Expiry hides before clearing type. The final cached-size
write still occurs between POP EBP and the remaining register restores.

Existing named mesh/descriptor/particle types, numeric definitions, string
storage, COMMON extents and every old layout assertion remain. New checked
borrowed frames allocate no storage:28 bytes for saves/return/two arguments,
32 bytes with the floating scratch word, and48 bytes with the billboard scratch,
three angular words and growth. Assembly operands use sizeof/offsetof constants
and checked particle fields. The superseded C bodies and all unused sprite
macros are removed. The billboard quad routine still uses its existing remaining
macros; only its now-unused point-mesh macro is removed.

## Native frames and mandatory retention

| Body | Local words | Argument words | Saved registers | Prologue bytes | FPO flags |
|---|---:|---:|---|---:|---|
|2E2E0|0|2|EBX,ESI,EDI,EBP|10|140A|
|2E5A0|1|2|EBX,ESI,EDI,EBP|17|1411|
|2EA60|5|2|EBX,ESI,EDI,EBP|7|1407|

`tools/race_particle_frames.py` derives the original entry and every return tail,
checks native FPO rows and requires all three complete relocation-aware matches.
Integer/floating argument loads interleaved with register saves and the billboard
size write between restores remain explicit entry/exit guards. Partial owner
scope, different/blocked bodies, foreign frames and changed compiler placeholders
fail closed. Completion and the actual-index code-order gate require the proof.

Production binds only qualified FPO debug fields on a copy of the complete race
owner, after all previous stage3/transition/point bindings. This adds eight changed
debug payload bytes, not instruction/data/symbol/relocation changes. The linked
check requires actual race.obj ownership and all native FPO extents/fields; generic
linked-game checks retain every compiled body and actual operand. All previous
source, frame, data, import, resource, library and layout guards remain mandatory.
Unit negatives exercise missing scope, altered entry/every-exit bytes, partial
bodies, changed original/linked FPO, unqualified placeholders and foreign owners.

## Private compiler identities and unchanged data

New local C types renumber seven private compiler labels. The previous and new
complete race objects retain the exact same3544-byte readonly contribution,
SHA-256963999e82f8a220b682df7cf243249828841ce4c231c0c3447aa2fed7c85407a.
Actual definitions at identical offsets/storage class and unchanged consumer
instructions bind the renewed names to the existing original operands. The
proof is in build/particle-integrators-native/private-renames.json. No identity
is inferred solely from equal floating values, and no alias object is emitted.

| Previous label | Current label | Unchanged contribution offset | Original VA |
|---|---|---:|---|
| `$T30074` | `$T30113` | 3456 | 0x47a950 |
| `$T30076` | `$T30115` | 3464 | 0x47a958 |
| `$T30125` | `$T30164` | 3472 | 0x47a9b8 |
| `$T30165` | `$T30204` | 3480 | 0x47a848 |
| `$T30166` | `$T30205` | 3488 | 0x47a850 |
| `$T30167` | `$T30206` | 3496 | 0x47a858 |
| `$T30237` | `$T30276` | 3520 | 0x47a860 |

The existing mandatory native-asset and spatial-numeric guards use the renewed
names and still check the full readonly hash, all semantic values, all actual
operands and real linked backing. All715 earlier source matches must survive.
Expected fresh totals are718 matches,85 differences and0 blockers across803
source functions; actual build/comparison results determine reported progress.
Default LIBC/OLDNAMES remain pinned and supply all compiler runtime functions.
Original absolute layout, native game acceptance and executable equality remain
unfinished. Native trials do not establish linked executable equality.

## Independent HUD font investigation remains unfinished

RVA1AC40 is still different. Fresh identity-first read-only Ghidra evidence covers
its complete802-byte body and caller: build/hud-font-schedule/original-evidence.json,
SHA-2561b4e8678c39b25a0a4971705905d6e9e24dbb4585dfd27f6cceff957b49b31a1.
Baseline C is801 bytes. In complete-owner trials, named pool staging plus the real
original NOP at41ACA0 produces802 bytes, but nine register bytes still differ
(file EDI/length ESI instead of original ESI/EDI). Six declaration orders, signed
length, shared handle/register forms and supported flag controls do not fix it.
The supported controls and exact sources/results are retained under
build/hud-font-schedule/c-controls2, c-controls4 and c-controls5; a flag variant
with an unbound compiler-private string remains blocked and is not accepted.
Early malformed macro and accidental diagnostic-text substitutions are rejected
exploratory trials, not behavior-preserving controls or progress claims.

A C sprintf/open prefix followed by symbolic native operations instead emits an
803-byte EBP frame, with or without explicit /Oy. A wholly naked form encounters
the already documented four-byte LEA [ESP+disp8(0)] at41AC43; the pinned inline
assembler shortens it. No instruction byte/padding/normalization exception is
introduced. No font code, trial text aggregate, flag or data-section change is
adopted. The unchanged2AA00 Doppler candidate also remains different. Independent
reconstruction continues through the three complete native integrators above.

The later [native volume/quad/emission evidence](windows_race_native_effects.md)
supersedes the corresponding differing-producer status and earlier private labels.
It also qualifies removal of the unreferenced12-byte compiler tail while preserving
all retained readonly bytes and assertions. Earlier measurements remain historical.

The later [attached particle/burst/voice native evidence](windows_attached_burst_voice_native.md)
supersedes the corresponding differing schedule and earlier private numeric names.
It preserves the complete3532-byte readonly contribution, all earlier assertions
and all existing checks, and extends the mandatory particle frame registry to nine.
Earlier measurements remain historical.
