# Authentic Windows file rename wrapper

Target: `Ignition/Ignition/IGN_WIN.EXE`, SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Preferred image base `0x00400000`; routine RVA `0x57680`, VA `0x00457680`.

The complete 34-byte FPO extent is `(34, 0, 2, 0)`: no local words, two
stack parameters, no saved register/prolog flags. Byte SHA-256 is
`ee547103b97e85835102283898aa2b6c19157ed32edb663cbaee7feec0c46ec2`.
Independent local PE/Capstone inspection ends at RET VA `0x004576A1`.
It loads newname from entry ESP+8 and oldname from ESP+4, pushes new then old,
calls CRT VA `0x00469FD0` at VA `0x0045768A`, and cleans eight bytes.
The CMP/SBB/AND/ADD sequence maps unsigned CRT result zero to 1 and every
nonzero word to 2070 (`0x816`). Neither pathname is read by this wrapper;
it forwards null, identical and overlapping pointers unchanged. No wrapper
shared-state writes occur. ABI is cdecl `(const char *, const char *) -> int`.

Ghidra HTTP responds with authentic section ranges and WinMain; it has no
defined function at this address. Selected-program identity remains the user's
operating assumption, not an automated check. Local target fingerprint, FPO,
instructions and call identity are the current independent evidence. No raw
decompiler output is retained. Original translation-unit name is unknown.

## Verification and limits

The takeover backup preserves inherited prototypes and SQLite state. That
pending record was already marked reconstructed although its body, evidence file
and passing contract were absent. It was returned to analyzed during review, then reconstructed only after the
real verifier passed against the new implementation. File subsystem placement and temporary
existing extracted-module ownership were declared before implementation; focused
helper, file-loader and font-chain harnesses compile complete file.c.

The complete production C89 file module compiles with provisional Clang/LLD19.1.1.
The focused helper contract passes 575 original/C rename comparisons, covering
all49 pairs of seven raw/normal/identical/overlapping path pointers, five CRT
result words and both unchanged/mutated fixture state, plus85 random/boundary
cases. It checks linked call identity, both ordered argument words, independent
status mapping, full image/fixture state at each boundary and return, stack and
preserved registers. Adjacent helper coverage remains310/310/100/94 comparisons.
CRT rename is intercepted by an explicit nonreturning harness boundary; it does
not synthesize a production dependency. File-loader and font-chain link fixtures
also declare this newly required CRT boundary. Full final-input renewal, fidelity auditing and synchronized export/check pass at
snapshot `644f9e73a95f623cda02cce5205b225d29a00e2aee6f717254a99270532b8594`:
240 reconstructed routines have fresh compilation/emulation,51 have scoped native
results. This routine has no native result. Staged gates and commit remain pending. CRT rename, filesystem behavior, native
file execution, instruction equality and original compiler identity are not yet
validated by this feature. Nothing here proves playable-game startup or menus.

## Companion provenance and inherited guard repair

Adding the CRT prototype changes the scanned declaration context before
File_GetStreamSize (RVA `0x575F0`); its body is unchanged. Preflight, renewal and
commit trailers include both RVAs. The helper verifier now hashes all directly
included project headers. New generated CRT fixtures use explicit UTF-8/LF.

An inherited tracking guard failed because its temporary shared-builder fixture
omitted color.c/color.h after the production dependency list added that module.
The fixture now includes both and checks color source/header staleness alongside
the other modules. All13 tracking guards and nine ownership guards pass; no
production tracking rule was relaxed. Full final-input verification passes; source and result inputs are settled.
