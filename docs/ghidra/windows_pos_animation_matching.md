# Windows cyclic POS keyframe preparation

The current [C port](../../decomp/src/pos_animation.c) and
[POS format notes](../formats/pos.md) cover preparation, playback and
their limits. [Race_InitSceneAndCars](../../decomp/src/race_scene_init.c)
now allocates and publishes the descriptor array. The historical build
and matching notes below describe earlier source and evidence.

## Historical reconstruction

Owner pos_animation: PosAnim_PrepareKeyframes, RVA356d0, complete193-byte FPO extent.
Original source filename unknown. Target IGN_WIN.EXE SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Complete original routine SHA256
3e9842be0efc9a7022322e86ba7e2dfe22e4cded633cbf948605a95614c283a3.

## Instructions, caller and shared storage

Read-only program identity, metadata, complete instructions, decompilation and
callers are retained in build/game-closure-leaves-next-ghidra.json and
build/pos-animation-caller-next-ghidra.json. Both sessions authenticate the
program first. Original418c44 calls4356d0 before the actual spline/scenery
loading sequence. The source-backed caller is Race_LoadStage3 in race.c. The
no-argument leaf has no calls, returns with unadjusted RET, and preserves
EBX/ESI/EDI/EBP. Ghidra's inferred stdcall/cdecl distinction for no arguments
is not separate stack-cleanup evidence.

Original4356d5/43577c load the active PLC pointer cell54f9cc and read its first
signed count, initially and after every object. Original4356e9/4356fc load the
POS pointer cell553064 before reading the index entry and forming its relative
DWORD address. Both cells already have production storage owned by race.c:
g_pActivePLC is a four-byte COMMON; g_raceTrackPositions is a four-byte
zero-initialized definition at actual race COFF section4 offset1868. Neither is
redefined in the new unit. The existing PLC correspondence is retained. The
new POS correspondence follows these two literal original address operands and
the existing source-backed resource-loading publication, not a guessed address.
The original POS pointer cell's initial four bytes are zero.

An index entry of FFFFFFFF skips the object. Otherwise add the object index to
the relative DWORD offset, then select its POS header. Save the first XYZ at
header+8/+12/+16. The signed loop limit is the header's live DWORD count minus
one with 32-bit wrap. Six-DWORD keyframe records preserve their other words.
For each nonfinal record subtract the NEXT XYZ from current XYZ; subtract the
SAVED first XYZ from the final record. There is no frame-count/offset validation.
Zero and ordinary negative frame counts still zero the first XYZ. INT_MIN wraps
the loop limit to INT_MAX and may fault on later reads, as the original does.
The initializer is destructive; no idempotence guard or repaired file format is
introduced. All coordinate subtraction uses unsigned DWORD arithmetic.

Original43572f reads next X BEFORE current X, but43573f/435742 and435748/43574b
read current Y/Z BEFORE next Y/Z. Separate volatile reads preserve that ordering.
Header and outer count reloads remain live. No new bounds/null checks, cached
count, substitute callee, assembly exception or original byte copying is used.

## Actual source evidence and unfinished comparison

Focused complete-TU build e0032476ff7f4a0c8d1b6d10981b499d emits164 bytes,
SHA2563093a399d9be0791f73f0a877e2e35327c53ae5580d6250c378de41489fd212a.
The complete193-byte original remains DIFFERENT. The source uses a smaller
private frame and different register allocation/scheduling. Nothing trims,
pads, masks or maps a subsection to turn this difference into a match.
All previous67 complete units/794 definitions must retain their complete
runtime material and all341 relocation-aware function matches must survive.
The new unit adds one definition and no public data, new callees or libraries.

Fresh component evidence is retained in
build/pos-animation-component/6e42add7866242bba8d8b2cb875785bc/result.json
and its exact probe.py. It compares492 complete original/compiled executions,
3864 checks, including12 guarded invalid-input fault pairs. Actual whole-TU
COFF code and actual race section/COMMON definition locations are used; source
execution cannot enter original code. The leaf has no mocked or replaced
callees. All fixture bytes, ordered input/global reads and writes, fault access
kind/address/size, preserved registers, stack cleanup and direction flag agree.
An independent cyclic-difference oracle checks480 normal cases with signed
outer/frame counts, skipped entries, multiple keyframes, wraparound and untouched
rotation/metadata words. Invalid cases include NULL PLC/POS, unmapped pointers,
relative offset overflow, partial last records and INT_MIN frame counts.

These are emulated component fixtures, not native resource loading/game,
arbitrary overlapping/concurrent state, production link/layout or executable
equality certification. Full/staged objects must equal the actually tested
runtime material; dashboards and DB exports must share the fresh full snapshot.
The production link diagnostic must show the actual remaining unresolved set;
this reconstruction supplies only the existing4356d0 interface.

## Native preparation frame

A fresh identity-first Ghidra inspection and PE decode cover all 71
instructions and the stage-three caller at VA `0x418c44`. The pinned
complete-owner C build emits 164 bytes for the 193-byte original. The
symbolic implementation preserves the four local DWORDs, live header and
PLC count reloads, and coordinate load order. Its FPO record describes
a 19-byte prologue and four saved registers. The production linker checks
the original 15-byte gap before the update routine at RVA `0x357a0`.
