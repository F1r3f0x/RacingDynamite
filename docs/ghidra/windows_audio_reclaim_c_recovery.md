# Complete-owner finished-voice reclamation in C

Owner audio, complete `decomp/src/audio.c`. Target RVA67120/85, original SHA256
`9e11193cb313485362e5dfc2b14faf484c9cf6a2913ee69f922fe8393fb49299`.
Baseline cf4844b4 has730 relocation-aware matches,73 differences and zero
comparison blockers among803 source functions; matched forms are314 assembly-free
C/C++,24 hybrid and392 assembly bodies. Historical source language remains unknown.

## Original evidence and source hypothesis

Identity-first read-only Ghidra records authenticate the Windows image SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782` before
instruction/caller inspection. Every memory response agrees with the PE:

| Evidence under build/ | Responses / memory reads | SHA256 |
| --- | ---: | --- |
| audio-family-c-evidence/original-evidence.json | 15 / 10 | 086ee2c21d87c307d6ba2c219340c06440afc15746d6fa32fe0b8b34cab3066e |
| audio-reclaim-context-evidence/original-evidence.json | 8 / 5 | 0e5be2c90b4ba83993a6b4785057fe7682e6d128982e19b60bb3cac3b2885046 |

Scope includes group release594D0/53, pool initialization65FD0/88, reclamation
67120/85, protected volume66030/106 and silence673D0/309, plus the already-different
PCM converter66150/4036. Existing36-byte voice and10252-byte pool views retain all
field assertions. Reclamation still removes only frequency-zero voices whose
retention mode is not exactly one. It publishes the following link, appends the
removed descriptor at the live free count, increments that unchecked count, then
reloads the removed descriptor's next link. Aliases, noncanonical predicates,
cycles, untouched removed fields and original faults are not repaired.

The ordinary C body comes from the prior reconstruction at5b300e1; it is not
original-source evidence. Its real current/previous local order produces all85
native bytes in the current complete owner. No relocations, x87 operations, new
helper, barrier, header, address, storage, flag or comparison change is required.
The definition follows DirectSound silence, retaining the public header declaration
for its earlier caller. Unit-end placement also works. This is a tested compiler
context, not a historical source-order or C-versus-C++ conclusion.

## Coordinated family controls

`build/audio-family-c-controls` compiles all seven nonempty subsets of earlier
C group/pool/reclamation implementations. `build/audio-family-placement-c-controls`
adds seven actual-definition placements, and `build/audio-family-joint-placement-c-controls`
adds six coordinated two-function placements. Every experiment builds the complete
67-function owner with its unchanged /TC /O2 /Gy /Z7 profile and actual includes,
path, declaration order and separate compiler process. Complete ordered non-debug
storage is identical; no private data identity needs renewal.

Reclamation at its original definition position matches85 and preserves the C
volume table, but changes two silence bytes. Moving its complete C definition
after silence or to unit end restores all65 owner matches. Group release can
match53 and initialization88, but their individual/joint candidates still regress
volume or silence; none is installed. An isolated leaf match is insufficient.
`build/audio-reclaim-c-adoption/control` repeats the cleaned selected owner twice.
Prior assembly is recoverable from cf4844b4, without a duplicate source archive.

## Converter context and fresh execution

All66 sibling source definitions remain unchanged. The PCM converter still emits
4304 bytes against4036 original; its integer register assignments, scheduling and
some equivalent XOR encodings change. It remains ADAPTED and different. Diagnostic
`build/audio-reclaim-current-inspection/pcm-context.diff` documents the changed
instructions; it is not a normalization rule for byte comparison. Every other
complete code/reference tuple is retained.

Fresh `build/audio-reclaim-pcm-probe/probe-report.json` executes separate original,
accepted-baseline and candidate complete bodies with Unicorn2.1.4. Existing verified
globals and actual local labels are placed for this isolated analysis only. There
are no child models, original-code source fallbacks or production dependencies.
Across4929 fixtures, baseline and candidate have identical core observations and
global-read traces, with zero case regressions or newly differing observation
fields. Both agree with the original on4913 core cases. The same16 inherited-DF
packed-silence discrepancies and4285 original global-read-trace differences remain.
All1114 original instruction starts and1359 starts in each source lane execute.

Core scope covers return/fault information, payload and selected image-state bytes,
caller argument bytes, ordered payload accesses/global writes and normal callee-save,
ESP, DF and x87 control-word checks. Private frames, volatile registers, other flags,
full x87 state, asynchronous mutation and native DirectSound/game acceptance remain
unproven. `independent-oracles.json` additionally checks1024 separate-buffer arithmetic
fixtures in both original/candidate lanes and the literal live-sign alias oracle.
These fresh diagnostics retain the prior limitations; no unmatched function is
promoted by behavioral observations.

The C reclamation producer naturally emits FPO(85,0,1,0307), matching the original
three-save/seven-byte entry instead of its old naked placeholder. No metadata
patch is added. The unchanged converter's natural FPO changes only its prologue
length from21 to19; its six local words, three arguments and saved-register/EBP
flags remain. Original prologue13 and the complete4036-byte converter are still
unfinished. Full source/data/frame audits and linking must retain all other rows.

## Adoption requirements and remaining work

Full completion, the unchanged20-case/13-owner calibration,739 tests, fidelity and
export checks, production linking and normal actual-index/commit gates remain
mandatory. This recovery is intended to preserve all730 matches and267973 matched
original bytes while moving one match from assembly to ordinary C:315/24/391.
It does not certify the73 differences, remaining assembly/hybrid source recovery,
original layout, two clean identical release builds, native smoke checks or exact
executable equality. Review receipts are in `build/audio-reclaim-c-adoption`.
