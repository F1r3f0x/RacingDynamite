# Native point-particle, ghost and HUD asset schedules

The reconstruction owners are race, race_ghost_motion and race_hud_load; historical
source filenames are unknown. The complete production translation units are the
comparison and linking inputs. No instruction blob, emitted byte directive,
comparison trimming, generated runtime stub or original code patch is used.

## Authenticated instructions and callers

The original IGN_WIN.EXE is915968 bytes, image base400000, SHA-256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
A read-only Ghidra session authenticates program identity first, then all three
complete bodies, incoming references and caller windows. Its10 responses cover
2399 independently verified PE bytes and are retained in
build/particle-ghost-hud-native/original-evidence.json, SHA-256
54458e808841a546d755053b568f6516010860db3dc8164d070a2f4aa3295956.
No analysis/original asset changes are saved.

| Function | RVA / complete bytes | Incoming call | Original complete SHA-256 |
|---|---|---|---|
| Race_UpdatePointParticleType2 | 2E860 /497 | 4341BC in34190 | 1bb5f85369c742eb5491b7dcfb970d6111adb9d5861121eda491b59467980407 |
| Race_UpdateGhostMotion | 45940 /713 | 4177EE in172B0 | 8236d03323dacbf68a9cadffac4a49ea3f41f6daaa09abf2f56fcde1d38a71ef |
| Race_LoadHudOverlays | 1AF70 /997 | 41923F in18DD0 | c98323c2e598a8e7752b552f15f39d5148e2ccf8af9ea993801f318d311e75d6 |

## Native schedules and compiler controls

The point integrator keeps cached size/growth, signed fixed-point truncation,
live descriptor reloads, wrapped coordinates/age and the two real ftol conversions
with drag retained on the x87 stack. The original read/store/call order, unchecked
slot arithmetic, diagnostic continuation, hide-before-clear and final size write
between register restores remain. Existing100/800/32-byte views and assertions
are unchanged. The borrowed36-byte frame names two local words, four saves,
return slot and both arguments; it emits no storage.

Recorded ghost motion retains the early exact-one limit test after frame setup,
signed14-byte record reads, low-word-to-double scratch reuse, six rounded double
snapshots, both hardware FSIN phases, real ftol calls, live polygon counts, four
wheel slots, unchecked car IDs and per-field descriptor-base reloads. The two
move/update/log paths and all continuations remain. Cached coordinate low DWORDs
share their original double slots after conversion. The packed68-byte borrowed
frame adds no storage. Every old numeric definition, COMMON extent and layout
assertion remains unchanged; no software sin or new range/array guard is used.

HUD overlay loading retains eight unrolled open/length/allocate/read/close paths,
case-sensitive filenames and original diagnostics. It uses the existing pool and
canonical pointers, publishes before wrapping allocation accounting, tests NULL
after accounting, reloads after a returning fatal and republishes before read.
Negative/zero lengths, unchecked allocation, ignored read/close results and
continuation after a returning exit remain. The last file's native EDI/ESI roles
and the actual scheduling NOP at each allocation are retained. These are original
instructions, not added alignment or length filler. The existing C LOAD_BYTES
macro still serves the separate font loader; unused point/ghost macros are removed.

All old types, explicit definitions and layout assertions remain. New frame/field
assertions tie assembly operands to those types. No game-facing ABI is replaced.
The standard pinned default runtime libraries still own CRT code.

Four complete-owner controls, using the actual baseline and fresh /G5,/O1/register
variants, all compile but remain different. Prior compiler/control exclusions are
preserved in the linked historical evidence. No whole-unit flag override is adopted.

| Function | Original | Baseline C | /G5 C | /O1 C | Register C |
|---|---:|---:|---:|---:|---:|
| Point integrator |497|544|544|499|544|
| Ghost motion |713|708|714|672|708|
| HUD overlay |997|989|1061|989|989|

The complete control sources, commands, compiler/source/object hashes and logs are
in build/particle-ghost-hud-native/c-controls/results.json. Symbolic native trials
with default and size controls match all complete497/713/997-byte extents.
The native trials change no comparison rule and certify no executable layout.

## Canonical writable text

The two new ordinary C aggregates replace18 previously pooled string definitions.
Their addresses follow already authenticated original PUSH operands, actual old
COFF literal definitions and full original data, independently of the new producer.
They are writable, initialized, non-executable and pointer-free. Internal zero gaps
are semantic opaque fields; no instruction bytes or external asset payloads enter
them. The HUD component ends with the final filename NUL and makes no claim about
the following alignment bytes. Every string remains case-sensitive and mutable
through its existing pointer aliases.

### GhostDiagnosticText

Owner `decomp/src/race_ghost_motion.c`, symbol `_g_ghostDiagnosticText`, original VA0x499744, full80 bytes, SHA-256 `7ea5d43f2a459dcb01d305edb066be489a86f979a9e49528d5e88957ff51d6f5`.

| Field | Offset | Bytes including NUL |
|---|---:|---:|
| wheel_error | 0 | 42 |
| car_error | 44 | 36 |

### HudOverlayText

Owner `decomp/src/race_hud_load.c`, symbol `_g_hudOverlayText`, original VA0x498c9c, full429 bytes, SHA-256 `e1acc17be5da89be72c0ca7d2297ee8ee2033a78221b3960882430fc891b321c`.

| Field | Offset | Bytes including NUL |
|---|---:|---:|
| trophy_error | 0 | 38 |
| trophy_path | 40 | 10 |
| wide_signs_error | 52 | 40 |
| wide_signs_path | 92 | 12 |
| standard_signs_error | 104 | 40 |
| standard_signs_path | 144 | 12 |
| small_signs_error | 156 | 40 |
| small_signs_path | 196 | 12 |
| wide_panel2_error | 208 | 39 |
| wide_panel2_path | 248 | 11 |
| wide_panel1_error | 260 | 39 |
| wide_panel1_path | 300 | 11 |
| standard_panel_error | 312 | 41 |
| standard_panel_path | 356 | 13 |
| small_panel_error | 372 | 41 |
| small_panel_path | 416 | 13 |

The mandatory code-order checks inspect every complete owner, rejecting any
retired literal definition, foreign/duplicate canonical owner or duplicate/moved
text payload. They require the entire compiled span at symbol offset zero, exact
permissions/extent/bytes, no data relocations and all2/16 DIR32 field addends.
Production checks actual map ownership, complete linked spans and every original/
linked text relocation exclusion. Generic linked-game verification also checks
all actual code operands. The inactive historical geputget.c is not a code input.

## Private readonly correspondence renewal

Changing the point routine's C scopes renumbers seven private compiler labels.
Both complete race objects retain the same3544-byte ordinary readonly contribution,
SHA-256963999e82f8a220b682df7cf243249828841ce4c231c0c3447aa2fed7c85407a,
including all public anchors, bytes, offsets and absence of relocations. Old/new
actual private definitions at identical offsets and unchanged consumer code/fields
bind the names to the earlier authenticated original operands. No identity follows
from matching a floating value alone, and no runtime storage or alias is added.

| Previous COFF label | Current COFF label | Unchanged contribution offset | Original VA |
|---|---|---:|---|
| `$T30058` | `$T30074` | 3456 | 0x47a950 |
| `$T30060` | `$T30076` | 3464 | 0x47a958 |
| `$T30109` | `$T30125` | 3472 | 0x47a9b8 |
| `$T30149` | `$T30165` | 3480 | 0x47a848 |
| `$T30150` | `$T30166` | 3488 | 0x47a850 |
| `$T30151` | `$T30167` | 3496 | 0x47a858 |
| `$T30221` | `$T30237` | 3520 | 0x47a860 |

The conversion factors remain1/60 and100, followed by250,1/2,204.796875,327.675
and the120 timer. The private alias guard requires the full unchanged readonly
hash, current definitions/storage/offsets, all seven original addresses and every
semantic binary64 value. The existing spatial storage/call/read and linked whole-
contribution checks remain mandatory with the timer's renewed compiler identity.
All earlier game matches must survive. No old byte match is downgraded or waived.

## Frames, mandatory gates and limitations

| Body | Locals / argument words | Saved registers | Prologue bytes | Native FPO flags |
|---|---|---|---:|---|
|2E860|2 /2|EBX,ESI,EDI,EBP|7|1407|
|45940|12 /0|EBX,ESI,EDI,EBP|16|1410|
|1AF70|0 /0|ESI,EDI|2|0202|

`tools/race_native_assets.py` derives the entry and every return tail from complete
original instructions, requires the exact original FPO rows and whole source body
matches, and checks strict compiler debug placeholders. The point size publication
between restores and the last HUD close argument/call remain explicit guards.
Production binds only qualified FPO debug fields on complete-owner copies, retaining
all previously bound race frames. It changes no instruction, data, symbol or
relocation site. Actual linked code, field operands, frames and text are audited.

Completion and the actual-index gate require all three complete owners and every
frame/text/private numeric check. Unit negatives exercise missing/foreign scope,
changed bodies/entries/returns/FPO, debug placeholders, pointer addends, duplicate
storage, permissions, relocations, full readonly backing and actual linked owners.
Focused function matches are relocation-aware; original absolute placement, native
game acceptance and exact executable equality remain unfinished. Other88 source
functions are expected to remain different until independently reconstructed.

Fresh graphics inspection also confirms the known explicit zero-ESP-displacement
obstacle at463256/4633A6/45E88C. The unchanged graphics candidates retain their
different results; no byte directive, padding or comparator exception is adopted.
Its11 authenticated responses/1479 PE bytes are in build/gfx-native/original-evidence.json,
SHA-256e78121f926257835f4425d032279215cfff5216503dfeff42056dc81319eb1e4.
Independent source progress continues through the three native routines above.

The later native sprite/billboard integrators and renewed private compiler labels
are documented in [the native integrator evidence](windows_particle_integrators_native.md).
Earlier measurements and labels remain historical evidence; they are not current
matching or executable-equality claims.

The later [native volume/quad/emission evidence](windows_race_native_effects.md)
supersedes the corresponding differing-producer status and earlier private labels.
It also qualifies removal of the unreferenced12-byte compiler tail while preserving
all retained readonly bytes and assertions. Earlier measurements remain historical.
