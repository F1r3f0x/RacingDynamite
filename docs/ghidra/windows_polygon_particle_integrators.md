# Sprite particle handlers2E2E0 and2E5A0

## Authenticated scope and ownership

The target is the Windows image with SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
and image base00400000. The reconstruction race unit owns both complete FPO
extents: RVA2E2E0/703 bytes and2E5A0/695 bytes. Original source filename unknown.

`build/polygon-particle-ghidra.json` retains identity-first complete disassembly,
decompilation and caller xrefs for both; `build/polygon-particle-original.txt`
retains the independent complete instruction listings. The separate read-only
`build/polygon-particle-data-ghidra.json` session authenticates identity, the
new numeric/string cells, caller window and projection-cell xrefs. Both sessions
close without saving analysis changes.

Calls at4341B3 and4341CE in frame gateway34190 push slot then particle pointer.
The ABI is ordinary cdecl void(SceneryParticle *, signed32 slot); a decompiler
omitting the slot argument is incorrect. Both source bodies use the actual
Lisa mesh replacement47070, grid updater46F30, mover46EB0, visibility remover47150
and logger5B5C0. The floating handler also uses actual CRT conversion6950C.
No synthetic success boundary, DOS implementation or partial function is added.

## Data correspondences and views

| Definition | Original VA | Source/data evidence |
|---|---|---|
| g_raceProjectionWidth552D80 | 00552D80 | existing volatile signed DWORD, graphics-scene producer3E2A0 and handler operands |
| g_raceProjectionHeight552F5C | 00552F5C | existing volatile signed DWORD, same producer and handler operands |
| g_raceSpriteParticleScale | 0047A0E8 | new distinct immutable double1/1024, all8 bytes authenticated |
| g_raceSpriteParticleMoveError | 004993B4 | new35-byte immutable diagnostic including newline and NUL |

The complete diagnostic is `FEL VID LI_MOVEOBJECT TRAN SPRITE\n` plus NUL.
Both compiled initializers must agree with the complete authenticated PE data.
The projection variables already exist in race.c and race.h; this adds their
address correspondences without duplicate backing. The new semantic readonly
content is43 bytes; it is not an original section-order/padding recipe.

Reuse the200 existing800-byte geometry records,100-byte particle records and
32-byte Lisa descriptors established in the point-particle record. The new
56-byte mesh prefix is a consumed view inside each800-byte record, not a new
arena. It contains the existing two counts/one integer vertex, opaque14/18/2C
fields, four fixed-point rectangle coordinates and width/height. Assertions bind
the prefix size/offsets and each particle field used for textures, frames, size
and the two distinct age/lifetime layouts. All older layout assertions remain.

Frame rectangles come from the caller-supplied pointer at particle38, with an
unchecked signed frame index from particle28/1024,16-byte stride and four DWORDs.
No frame-array allocation size or new index clamp is invented. Pointer/slot
calculations and shifts retain low32-bit wrapping.

## Native behavior and deliberate differences between handlers

Age zero initializes counts1/1, primitive field14=7 and the remaining prefix
fields. The integer handler takes the vertex from particle3C/40/44 and tests age
at54; the floating handler zeroes the vertex and tests age at3C. The original
seven mesh arguments are descriptor,mesh,particle24,200,0,20,0. The texture value
is read after initialization, including when fields alias.

Every coordinate reloads both the frame index and frame pointer before scaling
the corresponding rectangle word by256 with low32-bit wrap. Width and height
independently reload particle30/32 and the corresponding signed projection
DWORD/32, then retain the low32 product. This reread matters when geometry and
particle memory alias. Signed positions divide by1024 with truncation toward
zero. The integer handler copies descriptor orientation from particle48/4C/50;
the floating handler clears it. Canonical descriptor bases are reloaded at the
native phases. Existing nonzero state uses the real grid updater, with the
original diagnostic on failure; zero state uses the real mover.

Both then advance wrapped positions using native cached velocity values. The
integer routine multiplies drag by velocity as a **wrapped32-bit** product before
signed truncation by1024. It must not be widened or changed into the floating
routine. Y adds gravity to the cached Y velocity. Frame28 adds2C, size30 adds34,
and age54 increments before signed comparison with lifetime58. Visibility removal
precedes clearing type on expiry.

The sibling instead retains signed drag on the x87 stack across two actual
conversions. It loads drag/X before publishing X/Y positions, retains pre-call Z
and Y velocity, scales by the distinct double47A0E8 and keeps each `_ftol` low
DWORD. Its live second multiply, Y update and frame/size publications follow the
original phases. Scoped assembly expresses only that observed x87 calculation;
there are no copied instruction blobs or assembly solely to force register bytes.
Its age/lifetime use3C/40, not54/58. Original overflow, signed division, unchecked
accesses, cached/reloaded values and diagnostic behavior remain intact.

## Complete-unit and component checks

Pinned VC4.2 compiles the whole race translation unit. The new C integer routine
emits654 bytes against703 original; the floating routine emits739 against695.
Both remain **different**. Entire COMDAT extents are compared with no trimming,
patched bytes, reduced region mappings or relaxed comparisons.

`/tmp/probe-polygon-particles.py` loads seven actual source functions from four
complete units (race, Lisa, visibility and CRT conversion). All seven are entered;
original executable sections are erased in the source engine and any original
code execution is rejected. There are no successful service models. Error cases
stop before executing Log_Printf, without supplying a return; they are diagnostic
prefixes rather than full handler acceptance. Ordinary saved GPRs/cdecl stack are
checked on complete returns.

The662 paired cases (331 per handler) cover slot0/1/7/199/-1/200, all descriptor
states, initialization/continuation/age overflow, signed frame-index edges,
projection/size/product overflow, both drag algorithms with signed extremes,
frame/size-step wrapping, six masked x87 control words, populated x87 stacks,
invalid/protected memory, bad spatial lists, particle/mesh/frame aliasing,
renderer-induced base/size/frame/velocity changes and conversion-time mutations.
There are570 independent integer/state/rectangle oracles,23 fault cases and18
explicit diagnostic prefixes. Ordered game writes, real calls and their arguments,
fault points, final observed data and all measured x87 registers agree. All662
full GPR/flag states differ, so this is not full processor-state equivalence,
exhaustive concurrency/alias proof, native hardware or whole-game acceptance.

All64 previously sourced race bodies and98 other runtime units must remain
unchanged. The full comparison and actual-index gate must preserve every495
established relocation-aware match. SQLite evidence remains append-only and both
dashboards are regenerated from the same current snapshot.

Gateway34190 remains unsourced: after these three recovered particle handlers,
eight particle handlers and five other game callees still lack source (13 bodies).
No fake parent map or stub is introduced to hide that work. The existing Lisa
code-region blocker, all differing functions, complete production linking,
original executable layout and exact image equality remain unfinished.

## Indexed geometry/compiler follow-up

The read-only identity-first build/particle-geometry-refinement-ghidra.json renews
the original evidence. Complete-race-unit C trials in
build/particle-geometry-expression-trials.json,
build/particle-integer-lifetime-trials.json,
build/particle-parameter-cast-trials.json and
build/particle-geometry-word-trial.json test indexed800-byte geometry views,
word-offset access, parameter casts, declaration/lifetime and product/predicate
forms. Fourteen valid forms fail to match; all six race matches survive those
valid complete-unit comparisons. The indexed integer form emits709/711 rather
than703 bytes, corrected word access710, and direct-parameter pointer access636.
Indexed floating forms emit762/763 rather than695. Two temporary malformed macro
forms fail compilation and are corrected in the later manifests; they are not
retained or treated as compiler limitations. Every production source/header trial
is restored byte for byte. No forced-register assembly, extent change or weakened
comparison is added. Different results remain unfinished.

The later native sprite/billboard integrators and renewed private compiler labels
are documented in [the native integrator evidence](windows_particle_integrators_native.md).
Earlier measurements and labels remain historical evidence; they are not current
matching or executable-equality claims.
