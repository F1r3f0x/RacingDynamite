# Color and DirectSound source-context controls

Baseline `0f0ff75950cc7fdc0e83a9ac91cf44708d3bb8ab` has803 game-source
functions,733 relocation-aware matches,70 differences and zero blockers. Matched
forms are350 C/C++ without assembly,21 hybrid and362 whole assembly bodies.
This color/audio investigation adopts no source, header, frontend, flags, ownership,
address, extent, frame, storage or comparison change. It records bounded failed
high-level hypotheses; all affected assembly references remain protected.

## Ownership and authenticated evidence

Color owns all14 functions in complete `decomp/src/color.c`, from RVA2260
through2940 plus46480/464F0. Scope and preflight list every owned RVA. Focused
roots are square initializer2260/67, average2690/36, pair2810/59,
interpolation2850/76 and nearest search28A0/155. Three real builder callers
2320/142,23B0/155,2450/142 and classifier24E0/424 are decoded through the
complete authenticated PE inventory. This direct-call census excludes indirect
and uninventoried consumers and cannot establish their absence.

Audio owns the complete67-function `decomp/src/audio.c`. The helper
Audio_UnlockBufferSlot is inlined into both paths of
Audio_UnlockDirectSoundBuffer677F0/179; its complete real caller is
Audio_MixCallback57890/64. Public APIs, vtable slot19, data and native signed
cursor/length comparisons remain unchanged.

Identity-first readonly Ghidra sessions verify original SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
All memory responses are independently checked against the PE; analysis changes
are discarded. Original instructions, xrefs and caller windows are retained:

| original-evidence.json directory under build/ | Responses | SHA256 |
| --- | ---: | --- |
| color-frontend-current-controls |18|672cfcc0ded13b33368daa44a116078b5265e6f94f12b263ad60d3ab95d5099a|
| audio-unlock-c-current-controls |9|698802214095f1834caab7df9119c008a8c5e37d57e345e9b2ccedc56e335b57|

## Color frontend, lexical scope and definition context

Fresh unchanged C and paired explicit-interface C controls match **all14** color
functions. Historical distance/arithmetic notes describe older baselines: their
three-byte search difference is no longer current. No new search match is earned
by refreshing this measurement. Source forms are two assembly-free C/C++ matches
and twelve assembly-body matches in this owner.

Unchanged raw C++ compiles but decorates game symbols, leaving all14 canonical
comparisons blocked. No aliases are invented. Explicit existing game C linkage
retains storage/public identities and13 matches, but nearest search grows from155
to171 bytes and its frame changes from two to three local DWORDs. This repeats
and extends the earlier controls in windows_file_color_schedule_controls.md;
production stays C and historical language remains unknown.

Eight paired C/C++ controls retain the three channel differences at outer scope,
reuse one actual temporary, or keep them at loop scope. Every C form matches
all14 routines; each C++ form retains the171-byte search difference. Lexical
scope changes do not repair this frontend regression.

Twelve pair-average controls use for/while/do loops and either one expression
or staged rgb2/rgb1 loads and signed division. All emit59 bytes with22 differing
bytes from offset0. The native loop counter is ECX; candidates use EDI, with
different argument/save scheduling. All also regress the previously matched
search: C stays155 bytes with15 differences; C++ emits171. Native input order,
three live DWORD publications, signed divide and265 clamp are retained in the
source hypotheses. No public-behavior or fault-state equivalence is certified
for rejected candidates.

Eight further controls move only real definitions: pair after search, pair last,
or all definitions in authenticated native RVA order after existing types/data,
with paired current-order controls. Pair stays59 bytes with21..22 differences;
search remains different. Some C orders reduce search differences from15 to9,
but none preserves the owner. No unused declaration, padding or address change
is introduced. Native RVA order is a source-order hypothesis, not proof of an
original compiland boundary or source language.

## DirectSound wrap-loop C/C++ controls

Nine complete C controls include an unchanged-source control and ordinary or
volatile size views with while guards, guarded do loops, early exits and explicit
cursor snapshots. Preserve the post-Unlock byte-count update, signed guard,
fresh per-iteration length, memory subtraction and updated live-cursor test.
The original zero-size looping behavior receives no repair or extra guard.

Unchanged C retains65 matches and two differences. Candidates produce179,185
or189 bytes. The closest C forms retain179 bytes with ten differing bytes from
79: guard operands and loop CMP/branch directions remain different. Other forms
also move the cursor read ahead of the multiply/update. Several controls regress
matched silence673D0/309; all regress unlock. Complete storage/public identities
are retained; changed private frames and already-different audio bodies remain
explicit diagnostics, never preservation passes.

Six paired complete C/C++ controls keep the existing game C ABI around the
unchanged owner or two live-size candidates. C++ baseline retains60 matches
and regresses five accepted source functions57ED0,57F10,59330,65FD0,66030.
The C++ cursor-snapshot candidate is179 bytes with seven differences from102;
it still loses those five matches and unlock. The other C++ candidate has ten
unlock differences. No frontend or helper replacement qualifies. Further work
needs a specific operand/control-flow or coherent semantic-owner hypothesis,
with complete-owner preservation, rather than more equivalent loop spellings.
These finite failures do not prove original assembly.

## Retained controls and completion gate

Each directory retains source, real compiler invocation, object, log, strict
whole-owner comparisons, frames/storage/public diagnostics and independently
recomputed conclusion.json. All47 controls compile with the pinned VC4.2 compiler,
complete owners, production header paths and unchanged production CPU profiles.
Independent audits repeat1453 function comparisons across the recorded rows.

| Directory under build/ | Controls | conclusion.json SHA256 |
| --- | ---: | --- |
|color-frontend-current-controls|4|4b25b2b176209329e16540e9b3e63a5eff6935882d2c00f7ee9637554d81459b|
|color-search-scope-controls|8|4e6771d94f5986e307481cc8994f9933d03470fc8c4d5e92686e2a63c1a6b7ef|
|color-pair-current-controls|12|fe7a4055351d6308d22b54734f74371c6176a9cf6f6b2007a67d1ab6fee36133|
|color-native-order-controls|8|2a91ec8e07a3e485b9f599a30bc2e78f8134ef91511c45073c28a4166e7913c8|
|audio-unlock-c-current-controls|9|8bbcc21edcd7dc4043538cbaba081e3890cdbc6fef829727d4fdcd8e88edd24e|
|audio-unlock-cpp-current-controls|6|ef4b171edf058f087a9cd8d7a0733dd1a7c8e2d446d991d45c46825557be16e0|

One initial driver attempt stopped because a local inspect.py shadowed Python's
standard inspect module after its first compile. The failed receipt/object are
retained in color-frontend-current-controls; the script was renamed and all four
final controls completed. That driver failure is excluded from47 valid controls.

Required fresh completion,25-case compiler calibration,841-test suite, fidelity,
database/export audits, production linking, complete code/data/frame preservation
and normal staged/commit gates bind the combined source-recovery batch. Preliminary
documentation-only receipts live in build/color-audio-source-context-review; final
source/header validation is in build/menu-resource-event-c-adoption. This color/audio
investigation claims no new source match,
resolved comparison blocker or native smoke acceptance. All804 production bodies,
791 frames,1909 publics and backing must remain unchanged. Literal executable
equality, remaining source differences, high-level recovery, original layout and
metadata, two clean identical builds and final native acceptance remain unfinished.

The independent menu byte-event family supplies two ordinary-C recoveries in
[the same campaign](windows_menu_resource_event_c_recovery.md). Color/audio source
forms remain unchanged; all47 rejected controls above remain explicit exclusions.
