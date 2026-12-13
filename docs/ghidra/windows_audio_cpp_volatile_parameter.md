# Audio volatile parameter and complete-owner compiler controls

Target: authenticated IGN_WIN.EXE, SHA-256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Owner: audio, complete decomp/src/audio.c. Public header: decomp/include/audio.h.
Scope: Audio_BuildMixerVolumeTable RVA66030/106 and its header consumers in
audio_voice_mixer, race, race_vehicle_wreck, race_results_ui, race_teardown and
race_vehicle_effects. Independent CD hypotheses cover57D30/42 and57D60/49.
Original source filenames and historical C/C++ languages remain unknown.

## Binary and compiler evidence

Identity-first read-only project-local Ghidra evidence is retained at
build/audio-header-cpp-evidence/original-evidence.json, SHA-256
ed1cfcb3a32cf46edff7ea6a762572d18097a4ef8a9586d7f55b3b66559acd16.
All eight responses cover the complete table/seek functions, xrefs and caller
windows; every memory response is checked against the authenticated PE. The
106-byte table fingerprint is
5589f3fb22052fdad03ad9befd7f15906ddb46687032ced6387f6a0362d3b61c.
Existing windows_audio_volume_table_schedule.md documents the implementation:
128 rows of256 signed16-bit cells, modulo32 accumulators, arithmetic shifts,
one captured mixer-table pointer and one live caller-step read per row. Retain
those reads, all layout assertions, unchecked stores and overflow behavior.

The definition already uses a top-level volatile int32_t parameter. The public
prototype used int32_t without that qualifier. The pinned VC4.2 /TP frontend
rejects the pair with C2579, reporting parameter lists insufficiently different.
This is a reconstruction declaration disagreement in the candidate compiler;
it does not prove anything about the original language or source spelling.

Agree the prototype with the existing definition. Do not change the function
body, calling convention, stack word width, data, symbols or production C frontend.
Complete C controls retain all67 audio bodies and exact reference tuples. Complete
C++ controls retaining the current C linkage compile after the correction; the
table has11 differing bytes under C++ and remains unfinished in that lane. C++
is not adopted. Sources, commands, agreeing copied header, object hashes, logs and
all67 comparisons are in build/audio-cpp-header-trials/report.json. Earlier C++
failures and CD controls are retained in build/cd-track-c-trials-v3/report.json.

## Calibration and adoption

Add this already matched assembly-free C/C++ function to compiler_calibration.json,
bound to its complete extent, original fingerprint, source owner and this evidence.
The corpus now has13 cases across seven complete owners. Two fresh C baseline
builds must match every selected case and repeat code/reference signatures.
Unchanged-source /TP controls remain separate from explicit C-linkage trials;
compilation success with unresolved decorated symbols is still unfinished.
No new function, address correspondence or reconstruction match is claimed by
adding a calibration case. Keep the prior twelve cases and their fingerprints.

Run focused table/seek comparisons, full completion/preservation, the expanded
calibration, required tests, fidelity/export audits, fresh production linking
and the normal staged/commit gate. Check all804 compiled bodies/references,
all1093 existing layout assertions, every initialized/zero storage contribution,
all728 accepted matches and their source forms. Literal executable equality,
original layout, native game acceptance and75 differing functions remain open.

## Independent unfinished C/C++ hypotheses

CD track seeking57D30 remains the existing42-byte assembly reference. Ordinary C
and live predicate/lifetime forms give42 or45/53 bytes. The closest42-byte forms
retain two reversed CMP/branch bytes; others disturb accepted audio siblings.
They are not adopted. The original track>=1 gate precedes the live count read,
the start-frame lookup follows only on success, and the real frame-seek result
is ignored before returning1. No new guard, clamp, opcode or comparison mask is
introduced. Retain the original implementation in production and in Git history.

Fresh graphics-file evidence is in build/image-c-evidence/original-evidence.json,
SHA-256 e3d23cc16d548fdda978ff63501f4bcce23b037abd6a6d6c0251e1cc69031c50.
Legacy image63250 stays332 bytes with31 differing bytes. TGA633A0 stays469 versus
479 original bytes. Complete decode/lifetime controls are in build/image-c-trials
and build/tga-c-trials; all remain different. Their C++ full-owner control fails
on explicit pointer conversions and volatile aggregate assignment. A six-function
image/list boundary control in build/image-family-trials-v2 also regresses three
accepted parent functions. No split, failed pointer-reload form or new assembly
is adopted; original ranges, storage, source forms and all established matches
remain protected. These failures are concrete remaining hypotheses, not evidence
of original handwritten assembly or historical C.
