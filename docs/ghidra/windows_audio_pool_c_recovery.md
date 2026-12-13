# Voice-pool initialization recovered in the complete C owner

Owner: `audio`, complete `decomp/src/audio.c`. Baseline commit `a27521713adb`
has733 relocation-aware source matches,70 differences and zero comparison blockers
among803 functions. Matched source forms are336 assembly-free C/C++,21 hybrid and
376 whole assembly. The selected frontend is C; original language and source order
remain unknown. Pinned default CRT routines remain outside source progress.

## Authenticated instructions, callers and layouts

The target is RVA65FD0/88, SHA256
`21ebc1a922c93959c82465feff242c583eec4de5fc62300fed90777c76b6f242`, in the
original image with SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
The native call at457874 in the complete237-byte Audio_InitSoundSystem passes
63CAA0 and releases four bytes. Fingerprints for all803 inventoried source
functions authenticate the direct-call scan, including canonical explicit-multirange
hashes. This scan makes no claim that indirect or uninventoried callers are absent.
Silence has a native tail jump from457910; PCM has two inventoried direct calls.

The initializer clears active_head, publishes256 consecutive voice pointers to the
free stack and zeros the seven DWORD fields at voice offsets4 through28. It advances
the36-byte cursor, then publishes free_count256 and master_volume65536, returning
one. The sample pointer at0 and next link at32 remain untouched. Existing36-byte
voice/10252-byte pool assertions and every consumed field assertion are retained.
No null checks, memset, cached capacity, bounds repair or storage is introduced.
The original raw FPO record at file910672 is(88,0,1,0x20B): no locals, one pointer
argument, two saved registers and an11-byte prologue. Ordinary C now emits that
record naturally, replacing the old naked placeholder flags0.

## Controlled complete-owner recovery

All experiments retain actual production header paths and compile complete owners
with pinned CL10.20.6166 and unchanged /TC /O2 /Gy /Z7 conditions. The former C
implementation comes from Git720f5f5, which is reconstruction history rather than
original-source evidence. In the current context, restoring it at its earlier
position matches88 but reverses two comparison opcodes in protected silence309.
C++ controls compile but regress protected siblings; they are not adopted.

Bounded controls cover live signed bounds, while/do forms, genuine local lifetimes,
COM receiver snapshots, complete definition placement, separate source-owner
hypotheses and the two original output paths. Explicit direct silence branches
can preserve65 matches, but alter both already-different PCM/initialization bodies.
They are not selected. Two malformed direct-expansion diagnostics fail compilation;
a separate corrected source control records the actual result. A failed script
assertion before compilation likewise provides no compiler evidence.

The selected smaller source change retains silence and every sibling source body.
It places the complete pool definition immediately after silence and declares its
used voice cursor before its used index. The public header already declares the
initializer for earlier callers. No unused declaration, helper, barrier, padding,
new assembly, address binding, flag change or comparison exemption is added.
Two fresh canonical production-path builds repeat every emitted code/reference
signature and preserve all65 audio matches. The67-function owner retains all
non-code storage and public identities. All frame fields are unchanged except the
pool's newly natural native record. The earlier assembly reference remains in Git.
This is qualified reconstruction context, not proof of historical order or spelling.

## Already-different PCM context and execution limits

The cleaned canonical owner changes register scheduling in the unchanged-source
PCM converter at66150. Its complete4312-byte extent and frame fields remain;
original4036-byte reconstruction is unfinished. The other66 complete code/reference
tuples, including already-different DirectSound initialization, retain their bytes
and references. The first conservative canonical audit stopped on this PCM change;
the subsequent explicit audit records it rather than excluding it from inspection.

Fresh original/baseline/candidate execution covers4929 fixtures, including aliases,
unaligned accesses, protected pages, wrapped offsets and inherited direction flags.
Baseline and candidate have identical core observations and global-read traces,
with zero regressions or newly differing fields. Each agrees with the original on
4913 core cases. The same16 packed-silence DF discrepancies and4285 original
read-trace differences remain;640 cases also agree with the original read trace.
Coverage includes1114 original instruction starts and1360 starts in each source
lane. Unicorn2.1.4 is an existing hash-verified analysis dependency, never a production
compiler/runtime or source fallback. Private frames, volatile registers, other flags,
asynchronous mutation and physical Windows/DirectSound behavior remain unproven.
The native converter contains switch tables: linear disassembly is diagnostic and
never replaces its complete4036-byte fingerprint or strict full-extent comparison.

## Adoption and evidence

Full preservation completion, the unchanged25-case/15-owner calibration, required
unit/fidelity/database/export checks, production linking, independent clean linking,
fresh original/rebuilt smoke and the normal actual-index/commit gate are required.
The intended source-form change is337 C/C++-only,21 hybrid and375 whole assembly,
with733 total matches,70 differences and zero blockers. It does not add a function
match or certify original layout, all assembly/hybrid recovery, native hardware
acceptance or literal executable equality.

Research receipts remain under `build/audio-pool-c-current-context/`; adoption and
full-gate receipts are under `build/audio-pool-c-recovery/`. Authenticated receipt
hashes at adoption are:

- `caller-authentication.json`: `678d1480ceb8ff0e8be0bc9235337dca7440eaa2d23cb7a8dcf0bca2972dacaa`
- `silence-caller-authentication.json`: `c0163205a7c307a878ede654e7530cfab02252bce9ba3057a358aeb8d110849f`
- `pcm-caller-authentication.json`: `ba3d039f8d0aebb035d1d25880ae43c8228342c3b2af5de8438235206f8d8287`
- `original-pool-family-frames.json`: `4e84010ab4c56f5105bc3ce2ac39b819f898cf14b2127a1f3c6cc002ed2b55cf`
- `canonical-selected-report.json`: `7afd42d5e8fff2866ecc7091bf3fab98312e7b9fabef6fdde7dd2123890ea31d`
- `pcm-probe/probe-report.json`: `edb0446af7f4397ad677ba7d7a02078e0f816e17cc6509987073d5e94ed14258`
