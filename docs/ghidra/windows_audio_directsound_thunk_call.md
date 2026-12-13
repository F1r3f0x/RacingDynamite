# Original DirectSoundCreate call linkage

Owner: complete `decomp/src/audio.c`, Audio_InitDirectSound at RVA `0x67920`
(1531 original bytes). The selected frontend remains C; historical language and
original translation-unit filename remain unknown. This is a callee-linkage
correction, with no new function-match or high-level source-conversion credit.

The authenticated original image SHA-256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
The complete initializer fingerprint is
`42ce2a233fdf4841ab27ec7fc3f8227bad8e826a93b0273d2d448a1184835b74`.
Identity-first, discard-only Ghidra evidence in
`build/audio-init-first-mismatch-20261129/original-evidence.json` binds the
complete initializer, 110-byte teardown and actual caller windows; its SHA-256 is
`21868aff04b4981456c3bcfe9fc7c9c847df7b83a9b069bc454972df0ce1b69d`.
All returned memory is independently checked against the PE.

A separate serialized inspection authenticates the call target, its incoming
reference and IAT cell. The five responses at
`build/audio-init-direct-thunk-20261129/original-evidence.json` have SHA-256
`0a295dfe286147de39e757285627b395b32b32fdaa0743ba4392c1750ab81a6a`.
At VA `0x4679E2`, the original makes a direct REL32 CALL to the six-byte import
thunk at `0x4787A2`. That thunk tail-jumps through IAT cell `0x64C2B8`, whose
authenticated import name is DirectSoundCreate in DSOUND.dll. The existing
`_DirectSoundCreate@12` and `__imp__DirectSoundCreate@12` correspondences already
bind these distinct addresses. No new address or library is introduced.

The source's explicit `dllimport` attribute selected an indirect IAT call.
Remove only that attribute from its existing declaration. The signed 32-bit
return, three pointer parameters and `__stdcall` calling convention are unchanged.
The locked import library supplies the same existing, ordered thunk. No function
statement, SDK record, header, assertion, data initializer, frontend, processor
option or comparison rule changes. Native partial-failure behavior remains
unfinished as documented in the initializer's existing evidence; no cleanup or
success check is added.

The canonical-path unchanged control and candidate use one foreground-owned
Wine prefix and complete production audio units. Their two invocations, commands,
objects, frozen packets and reachable candidate trees are retained under
`build/audio-init-direct-thunk-20261129/`. The controlled candidate emits the
direct call and shrinks the initializer from 1456 to 1455 bytes. All 65 accepted
audio matches, complete backing and public identities survive. The only other
changed code/reference tuple is the already-different scratch converter: its
4312 raw instruction bytes are identical, and eight local switch labels have new
names at identical section offsets. Each binding is checked independently.
The sole frame-record change is the initializer's natural one-byte extent change;
locals, parameters and flags remain 59 words, zero and `0x1420`.

This does not resolve the first overall mismatch: the source still reserves
236 bytes against the original's 232. STRICT, success-sentinel/secondary-loop
restructuring and actual-field alignment reads were previously rejected in
`build/audio-directsound-type-proposal/`, `build/audio-dsound-loop-lifetime-recovery/`
and `build/audio-dsound-alignment-loads/`. They are not repeated from a changed
input closure. The uncompiled duplicate loop preparation is explicitly excluded
in `build/audio-init-first-mismatch-20261129/prior-trial-exclusions.json`.
Retry frame recovery only with a distinct mechanism explaining the primary
divisor/tick spill and preserving every accepted owner match. Failed C trials
do not establish original assembly.

Fresh full-owner completion, required tests/calibration, original import/thunk
and other link audits, actual-index verification, the normal hook and post-commit
exports qualify adoption. Proof belongs in `build/audio-thunk-adoption-20261129/`.
All 70 differing functions, the remaining C/C++ recovery and original executable
layout remain unfinished. Neither this direct call nor a production link
certifies literal image equality, two original-identical builds or native release
acceptance.
