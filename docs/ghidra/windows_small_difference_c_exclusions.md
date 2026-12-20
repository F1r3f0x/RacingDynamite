# Bounded C controls for smaller differing routines

Baseline c984fd4717c14fc757fe6299768f23f840da2c65 has803 source functions:
733 relocation-aware matches,70 differences and zero comparison blockers.
Matched forms are352 C/C++ without assembly,22 hybrid and359 whole assembly;
their byte unions are33853,2561 and232690 respectively,269104 overall.
These controls target existing differences, rather than already-matched wrappers.
No candidate below is adopted and no new function/source-form match is claimed.

All four owners retain their selected C frontend; historical language is unknown.
Each original and its real caller is read through identity-first, discard-only
Ghidra access. Returned memory is independently checked against authenticated
IGN_WIN.EXE SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Complete original regions, current assertions, address maps and comparison rules
remain intact. Candidate snapshots are reachable under refs/candidates; actual
objects, logs, receipts and reviews remain at the build paths below.

| Owner / routine | RVA | Native bytes | Retained research directory |
| --- | --- | ---: | --- |
| platform / Game_InitResources | 0x17EA0 |655|build/resource-init-loop-lifetimes-20261129|
| race / Race_DrawLoadingScreen | 0x18650 |1027|build/race-loading-screen-c-order-20261129|
| race_hud_load / Race_LoadHudFonts | 0x1AC40 |802|build/hud-font-handle-lifetime-20261129|
| race_sound_init / Race_InitSoundSystem | 0x1F9B0 |1193|build/race-sound-call-arguments-20261129|

## Actual outcomes and exclusions

The initializer's655-byte C body differs in89 bytes, first offset0x4A.
Qualifying its actual sprite descriptor volatile preserves the native frame,
all17 established owner matches, every other body/reference tuple and backing,
but increases differences to120. The early MOV ESI,1 crossing Mem_CreatePool
remains. Reject this candidate; do not repeat descriptor qualification alone.
Two complete-owner trials include the unchanged production-path control.
See the earlier [scalar lifetime recovery](windows_resource_init_lifetimes.md).

The loading-screen source emits1040 bytes against1027 native. Two original
dispatch calls each snapshot width once for two arguments; current C reads it
twice. Explicit lookup/height/width snapshots shorten the candidate to1029,
but still do not match and regress protected Race_UpdateSceneryParticles from496 to500 bytes.
Race_FormatLapTime also receives an unresolved private numeric identity.
These are rejections, never accepted matching results or new production blockers.
Moving only the copy-index initialization before the pixel-count reads keeps1040
bytes and all75 owner matches, but fails to recover the native EAX/ECX allocation.
Three trials use one fresh unchanged control. The native64-byte private frame
versus the current60-byte frame remains unexplained; frame size alone does not
authorize enlarging a string buffer, adding a record member or inserting padding.

The HUD font source stays801 bytes against802 native when the closed file's
integer variable is reused for the later font handles. Both complete owner
code/reference tuples, all backing/publics and raw frames remain identical.
The protected997-byte overlay stays matched. Reuse neither recovers the native
file/length ESI/EDI assignment nor its naturally generated NOP. Both diagnostic
strings and the52-byte path remain unchanged. Two trials include a fresh control;
prior type/order/frontend controls remain excluded, as documented in
[HUD loading](windows_race_hud_loading_matching.md).

The sound initializer has five complete-owner trials across three hypotheses.
Default unchanged C emits1201 bytes; direct coordinate conversions inside the
two actual sound calls emit1196. A signed32 curve index recovers signed JL,
but still emits1196 and retains other schedule differences. An isolated complete
owner/G5 experiment emits1212 for unchanged C and1205 for the combined candidate.
Every1193 native byte remains required. All backing/public identities and actual
callee correspondences are retained; natural FPO length changes are explicit.
The source and processor configuration are restored. No argument rewrite,
signedness or CPU profile is adopted. See the
[sound initializer contract](windows_race_sound_init_matching.md).

## Retry conditions and proof scope

Each research directory contains review.json, immutable hypothesis/packet receipts,
authenticated original-evidence.json and reachable source-tree identifiers.
There are12 actual complete-owner trial invocations, including controls, across
seven hypotheses. Each trial also compiles the code-free runtime ABI assertions.
Two source-preparation assertions failed before compilation; their corrected
setup receipts are retained and are not compiler/language evidence.

Read-only comparison of263 retained calibration-object/function pairs covering
45 of the70 differences finds no new match. It adds no compiler invocations or adopted
profile. Its report is retained as
build/resource-init-loop-lifetimes-20261129/retained-calibration-differences.json.

Retry only with distinct type/ABI/lifetime or compiler-context evidence explaining
the concrete remaining schedule. In particular, sound rotates after three failed
hypotheses; the loading-screen snapshot must also preserve the protected updater.
Retain the useful candidate guesses and their exclusions in Git/proof history.
Finite failed trials do not establish original handwritten assembly. Remaining
differences, original executable placement, native release acceptance and literal
executable equality stay unfinished. Fresh workflow, calibration, required tests,
audits, exports, linking and actual-index gates qualify this research record;
historical receipts cannot certify the current checkout.
