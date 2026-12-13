# C shutdown with a qualified Win32 handle model

Owner: complete `decomp/src/network.c`, with consistent session-cell declarations
in `decomp/include/network.h`. Baseline34aa4a07b55c has803 source functions,
733 relocation-aware matches,70 differences and zero blockers. Matched forms:
339 C/C++ without assembly,21 hybrid,373 whole assembly bodies. Pinned default
runtime libraries remain external provenance outside source progress.

The selected frontend stays C, CL10.20.6166 /TC /O2 /Gy /Z7. `STRICT` is selected
before the Windows headers in this one owner. It enables the pinned SDK's real
opaque Win32 handle types; no SDK file or interface definition is substituted.
Historical language, original SDK switches, qualifiers and source boundaries
remain unknown. SDK handle classes do not establish original game C++.

## Authenticated complete bodies and behaviour

The original target SHA256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
CloseSession59E10/97 has fingerprint
`d6e9a50b53d9511ddb4d78f5447c120bb2c5c1b081b9337314f0416f9d03a578`.
DialogClose5A610/104 retains its complete original inventory fingerprint.
Fresh identity-first Ghidra reads cover both roots, callers and the three
preserved C consumers5A310/166,5A3C0/580 and5A710/131. Every returned byte is
independently authenticated against the Windows PE. Unsaved analysis is discarded.

Both entries guard the session first, then retain repeated live multiplayer-mode
reads. Ordinary close accepts3/4; dialog close also accepts1. The calls use the
existing authenticated vtable: DestroyPlayer36, Close16 and Release8. The local
player read precedes the first session reload. Every method shares its actual
receiver between self and vtable lookup, and every subsequent method reloads the
cell after the callback. HRESULTs are ignored. A callback can replace or null the
cell, including causing the original unchecked fault. The pointer clears only
after Release returns, even if that callback published another pointer.

Ordinary close always clears mode then4BAB00; dialog close clears only mode.
Other modes retain a nonnull session while clearing mode. No guard, mode clamp,
retry, ownership repair or changed error return is added. Both routines return1.
The full97/104-byte matches retain every original access, flag and exit schedule.
Prior assembly references remain in Git. Only now-unused local call-offset enums
are removed; every existing source/header layout assertion remains exactly once.

## Controlled complete-owner experiments

The session cell is consistently ordinary in its sole source definition and
shared declaration. Its original file-backed four-byte zero at4BAB04, storage,
address and ownership remain. This is a tested declaration hypothesis, not a
cast that discards a declared volatile qualifier. The mode, local-player and
other observed volatile state keep their existing declarations.

Twenty-nine complete-network controls run at the actual production source and
header paths; both files are restored and hash-checked after every run. The
unchanged control retains all20 functions. Declaration-only ordinary storage
also retains all20. Explicit receiver temporaries produce95/102 differing bytes
of code; the ordinary-cell direct calls recover exact97/104 bodies but initially
regress three accepted C routines. No partial candidate is adopted.

Reordering only the two existing, genuinely used sender scalar declarations
restores the166-byte CMP/branch schedule. Its values, live count reads and
unchecked active-cell access remain. Other scalar-type, count-view and real
API-lifetime controls do not preserve every routine. Source-placement controls
move complete annotated definitions, retaining all bodies and assertions, and
also fail the whole-owner gate. No dummy declaration or new assembly is added.

The pinned Windows SDK's `STRICT` control restores both the580-byte dialog and
131-byte list cleanup while retaining the sender and both C shutdowns. Lean
Windows headers alone or combined with STRICT do not preserve all matches.
The adopted candidate selects only STRICT. The GUI bodies themselves remain
unchanged. This qualifies a narrow reconstruction condition across all20 actual
bodies, rather than proving an original compiler command line.

Two fresh complete66-owner builds then retain all804 instruction bodies,
425536 code bytes,791 raw frames, full non-code storage/public identities and all
733 established matches. Every code/reference signature repeats. Focused checks
include both shutdowns, sender, full dialog with switch data, cleanup and session
creation. There is no instruction normalization, extent trimming, frame patch,
profile change, padding, donor or replacement runtime.

## Private GUID identity

The renamed `_g_networkDirectPlay2aInterface$S25560` is the same sole16-byte
readonly contribution at47B590, source offset0 and complete-section SHA256
`fe37a235f7d037a19eda1501129daeee4e7aad50a4392f4c518eae549d5d7d18`.
Fresh GUID bytes, original creation104-byte consumer and original cell are read
independently. The preceding source identityS25491 already binds this original
field. Full backing, flags, type/storage and symbol offsets qualify the new
spelling; no address is inferred from a candidate operand or coincidental value.
Every earlier alias remains. The session creator and dialog only rename proven
same-field/private or own-section labels; no instruction or raw frame changes.

## Gate and limits

Full workflow completion, unchanged25-case calibration, required tests/audits,
exports, production linking, independent clean reproduction, fresh paired Wine
smoke and the normal actual-index/commit gate are required for adoption. Intended
forms become341 C/C++ only,21 hybrid and371 whole assembly, with733 total matches,
70 differences and zero blockers. Source matches remain separate from executable
equality. Original layout/metadata, differing and assembly/hybrid functions,
physical Windows/real DirectPlay acceptance and original-image certification stay
unfinished. Wine game smoke does not establish live multiplayer acceptance.

Canonical/adoption receipts: `build/network-shutdown-c-recovery/`.
Research controls: `build/network-session-cell-current-context/`.
