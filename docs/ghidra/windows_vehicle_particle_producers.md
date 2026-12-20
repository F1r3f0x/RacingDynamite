# Windows vehicle particle producers

## Scope and authenticated ownership

Race owns complete `Race_SpawnDirtParticles`, RVA333E0,1262 original bytes, and
`Race_SpawnLandingPuffParticles`, RVA338D0,1727 original bytes. Both are no-argument ordinary-RET
entries called at VA0042BC60/0042BC65 by the existing race effects dispatcher.
Their observed callee-saved registers are EBX,ESI,EDI,EBP. The existing inventory
names are retained; original source files and translation-unit boundaries remain
unknown. No DOS body, alternate particle pool, successful stub or copied original
instruction payload is used.

Windows target SHA256:
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Identity-first read-only Ghidra transcripts:
`build/vehicle-particle-producers-ghidra.json` includes both complete instruction
lists (337/359 instructions), decompilations, bounds and full one-caller xref lists.
`build/vehicle-particle-raw-ghidra.json` reads the numeric/data regions and common
caller window. Returned bytes are independently checked against the authenticated
PE, direct-transfer scan and inventoried instruction boundaries. Ghidra's older
ADAPTED comments and incomplete floating decompilation are not source authority.

The canonical backing is reused: active index5285C0, racer pointer5DAFFC and484C
stride, player pointer552FFC and76-byte records with model word at0, ghost wheel
X/Z offsets5533B0/553300, race wheel geometry pointer563DA4,100-byte shared scratch
639330, mutable smoke frames497FF8, priority table4986E0, particle pool5DB040,
normalized RNG46180, CRT RNG694E0 and private x87 conversion6950C.

## Dirt contact and emission

333E0 first requires speed+118 greater than5 and racer+270 equal zero. It loops
four wheels, resetting racer+360 before each. Each iteration still reads all four
contact tags+150,+154,+158,+15C, accepting6,16,26 or force flag equal1, then checks
the corresponding wheel number. Wheel words are reversed3,2,1,0. FCOS/FSIN rotate
the model's signed X/Z offsets as `cos*x - sin*z`, `cos*z + sin*x`; the two results
spill to binary64 at the evidenced point. It sets racer+360 only for the selected
contact. The final flag describes the last wheel, even if earlier wheels emitted.

A qualifying wheel emits two type8 particles. Velocity X/Z are multiplied by
1/3.5 and spilled; vertical velocity is `(speed/15 + 1)*1024`, converted once per
wheel. Each particle consumes five normalized RNG samples: two noise values in
[-2,2), then three rotation values in[0,100). It uses racer X/Y/Z, retained wheel
contact offsets, fixed1024 scaling, damping983, vertical acceleration-153,
125952, -32, one and lifetime60 in the original fields. Words20..24 are left
untouched and subsequently copied by the actual25-DWORD publisher. No automatic
scratch initialization or discarded-field cleanup is added.

The [C review](../../tracking/behavior/0x333e0.json) checks the complete producer
through the [differential runner](../../tests/tire_dirt/run.py) and the
[native effects dispatcher](../../tests/tire_dirt/caller.c). The pinned compiler
keeps the trigonometric products extended until the volatile offset stores.
The second noise sample stays on the x87 stack across the position and first
velocity conversions. A volatile player pointer preserves the roster read
before the active index. Switching cars at the second draw changes the
position used for both particles while retaining the original contact offset.

The runner compares ordered racer, player and wheel reads, game writes,
conversion results, random state, packet snapshots and pool contents.
It exercises three precision modes and four rounding modes with masked
exceptions. The native control changes type 8 to 7. These tests exclude
invalid storage, arbitrary concurrent changes, exhaustive trigonometric
inputs, rendering and race completion.

Keep the producer beside landing dust in `race.c`. In its old position VC4.2
reordered multiplications in [type 3](../../tracking/behavior/0x2ed60.json).
The first failing case, `precision-127-51`, changed the racer memory digest.
Putting dirt last instead broke [impact emission](../../tracking/behavior/0x242b0.json)
starting at `indices-(0, 1)`. Replay both when changing function order or
floating-point expressions.

## Landing dust

338D0 requires racer+278 exactly1. It selects+158 if in0..39, otherwise+15C,
otherwise tag0. It compares the selected native byte with1. Four type1 puffs use
`heading + 1.5707963267949`, model geometry word+8 at model*48, and opposite
cosine/sine offsets around coordinates+68/+70 then+48/+50. Y is racer+8. The sine
product stays extended beneath two `_ftol` calls. Each puff consumes four RNG
samples: two velocities in[-1,1), size in[50,100), and growth in[2,4), all scaled
by1024. Vertical velocity is-1024; damping1024, tag4, opacity204, smoke frame
pointer and lifetime40 are retained. Words23/24 remain untouched.

Each puff reloads the current active racer/model state as in the original. The
first and subsequent index-load positions differ, and the second puff's zero
stores plus later puffs' age stores have different native order. Explicit macro
parameters retain those observed accesses. A volatile local player-pointer word
prevents VC4.2 from moving an index read ahead of the preceding pointer read.
No guard or correction is added for out-of-range model IDs.

## New semantic data and correspondences

Thirteen immutable binary64 cells,104 bytes, are initialized numerically:

| VA | Source value | Role |
| --- | --- | --- |
| 47A380 | 5.0 | dirt minimum speed |
| 47A388 | 1.0/3.5 | planar velocity scale |
| 47A390 | 1.0/15.0 | vertical speed scale |
| 47A398 | 1.0 | vertical bias |
| 47A3A0 | 1024.0 | dirt fixed scale |
| 47A3A8 | 4.0 | dirt noise range |
| 47A3B0 | 2.0 | dirt noise bias |
| 47A3B8 | 100.0 | dirt rotation range |
| 47A3C0 | 1.5707963267949 | landing angle offset |
| 47A3C8 | 1024.0 | landing fixed scale |
| 47A3D0 | 2.0 | landing noise/growth range |
| 47A3D8 | 1.0 | landing noise bias |
| 47A3E0 | 50.0 | landing size range |

Two mutable views are also bound: four-byte zero-initialized force word4949B0
and the40-byte byte-indexed view497438. That view preserves all original bytes,
including `16,39,0,0,224,46,0,0` after tag31. These may be neighboring numeric data;
a40-byte historical C object is not inferred. Tags32..39 nevertheless read those
bytes in the original and none equals1. No host-generated boolean substitute is
used. A size assertion fixes the reconstructed view; compiled initialized bytes,
section mutability and actual relocation addends are checked. Fifteen mappings
are added; existing maps and original extent boundaries remain unchanged.

## Historical reconstruction checks and limits

`build/vehicle-particle-focus.json` builds the complete race unit and three actual
runtime units. Source333E0 is1475 versus1262 original bytes;338D0 is1863 versus1727.
They remain different. The existing publisher remains568 versus497. Normalized
RNG, CRT RNG and `_ftol` preserve their complete established matches.

`vehicle-particle-paired.json` in the focused build binds all four actual object
hashes and six executed source functions.239 paired cases cover wheel/tag
selection, speed boundaries, force flags, disabled paths, all40 surface indices,
fallbacks, model indices, nonzero headings, precision/rounding controls, pool
selection/rejection and active/player/racer state mutation at an actual RNG call.
There is no successful callee model or original-code fallback on the source side.
Ordered game-memory/callee events, publication snapshots and complete fixture
bytes agree; ten protected-memory faults agree, and normal cdecl/saved-register
checks pass.221 independent-oracle cases check emission counts, exact LCG seed
consumption, static/stale fields, rational random velocities/size/rotations and
zero-heading dirt coordinates. Those oracles do not certify all trig values.

Full general-register/flags/IP state differs in230 cases and full x87 state in54;
these are explicitly unfinished reconstruction, not waved through as native or
function equality. The probe compares game-memory fault behavior, not identical
faulting IP/stack layout. Full queue completion must preserve all492 established
matches and every prior race body/data region. Production linking should resolve
the two genuine definitions without substitutes; original layout, remaining
unresolved routines, Lisa's code-region blocker and exact executable equality
remain unfinished. Emulator evidence is not native whole-game acceptance.
