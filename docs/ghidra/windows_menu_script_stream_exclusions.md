# Menu script stream: bounded C hypotheses

The baseline is de70adde593debfe464c32f314dec5a8ba74112f: 733 relocation-aware
matches, 70 differences and zero production blockers among 803 functions.
Matched source forms are 352 C/C++ without assembly, 22 hybrid and 359 assembly
bodies, covering 33,853, 2,561 and 232,690 bytes respectively. The matched range
union is 269,104 bytes. This investigation adopts no implementation, header,
compiler option, address binding or source-form change and adds no match.
Historical source language remains unknown; the tested frontend is C.

Owner menu retains the complete canonical `decomp/src/menu.c` translation unit.
The target is `Menu_BuildScriptFrameCommands`, RVA 0x10440, with caller
`Menu_RenderScriptPlayerFrame`, RVA 0xC740. Nine serialized, identity-first,
discard-only Ghidra responses cover both full routines and incoming windows.
Every returned memory byte is independently checked against the authenticated
Windows image SHA-256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
The target's complete 1,241-byte hash is
c692d7916a5e2ce0fe7effbd3f5789aad422e441904264194e2ba3fbf70c1c10;
the caller's 207-byte hash is
6a7d4791be036b83c5ea37f96059febd069862cecb8012435a9aefe4e972ab6a.
Evidence is `build/menu-script-case-flow-20261129/original-evidence.json`, hash
a66eafebb1373d4526a43f87059e20806b4b62528686a97aa9d0565306f57793.

The native routine has separate positive-count loops for tags 7, 11, 15, 17, 18
and 19. Tag 13 skips seven-byte records; invalid tags return zero even with count
zero. Native field cursors advance after individual SHORT, byte and DWORD
consumption. Flat endpoints leave their existing opaque word unwritten. Signed
indices, wrapped coordinate-count doubling, FF short-circuit, cached opcode
publication, global root reloads and the error path remain significant.
The complete comparison includes the 1,193 executable bytes, three alignment
bytes, eight relocated case targets and thirteen selector bytes. No range is
trimmed, and no source padding or instruction payload is introduced.

## Five complete-owner invocations, three hypotheses

| Proposal | Bytes | Local bytes | Result |
| --- | ---: | ---: | --- |
| Unchanged canonical control | 749 | 20 | Reproduces all 114 code/reference tuples, backing, publics and frames. |
| Separate streamed opcode loops | 1,317 | 12 | Reduces artificial stride/vertex lifetimes but keeps quad packet/matrix temporaries live. Different. |
| Same hypothesis, advanced quad cursor | 1,237 | 0 | Recovers zero local storage; prefix, field scheduling and register roles still differ. |
| Shared cursor lifetimes across phases | 1,237 | 0 | Recovers native EAX packet/ESI list roles in emitters; coordinate-phase registers and instruction schedules still differ. |
| Typed DWORD output cursors | 1,237 | 0 | Emits the same complete target code/reference tuple as the preceding proposal. |

The first hypothesis uses three invocations including its unchanged control;
the next two reuse that control and use one candidate invocation each. No
hypothesis reaches eight trials. After three failed hypotheses, work rotates.
The new prefix still begins PUSH EBX rather than the native argument load.
Point roots are scheduled after signed index reads rather than before them;
the quad scale-register/matrix stores and some cursor/store schedules also
remain different. Four bytes of extent proximity do not establish a match.

Every candidate preserves complete non-debug backing and public identities.
Candidate source changes also alter already-different siblings, including page
background, page frame, controls and page-key routines; the first variant also
changes configuration. Some sibling FPO records change. Private compiler literal
names change, and four established matches become unresolved in these strict
experimental comparisons. These failures are retained, not suppressed or
reclassified as matches. Read-only lineage checks authenticate identical backing
section, offset, type and storage for renamed literal references in unchanged
instruction bodies; no new correspondence is adopted. Production is restored
and retains all established matches and source forms.

## Retained candidates and retry trigger

`build/menu-script-case-flow-20261129/conclusion.json` binds commands, actual
objects, complete comparisons, owner side effects, restoration and artifact
hashes. Its SHA-256 is
a6b478a084e0fa384f0db9bb50051e14b047122b984ba12dcbd478babc0a2412.
Useful guesses remain reachable through these Git trees, with full source trial
inputs and evidence kept at their recorded build paths:

| Ref under `refs/candidates/menu-script-case-flow-20261129/` | Tree |
| --- | --- |
| candidate | 5214e8da599d3be583bb16447b60dc7eea0e99d7 |
| cursor-quad | 84795e37061c75208e5b7f1ac1636a39dede4e5a |
| phase-cursors | cbb5feac491b121d2ab2c49ed681e65c375f21ec |
| typed-output | 63cd4e16bd1430b62c75934467410be1b692efe8 |

Retry when new evidence supports a different expression-level point-root/index
ordering or authentic compiler/owner context that recovers the prefix and
quad/field schedule while preserving the whole owner. Keep the useful zero-local,
per-opcode proposal; do not repeat output-pointer-only rewrites or insert dead
operations, declarations, barriers or padding. Documentation commits do not reset
these exclusions. Failed C trials do not prove original assembly.

The function remains unfinished. So do all other differences, assembly recovery,
original image layout, two independently built original-identical outputs and
native release acceptance. Production linking and relocation-aware matches do
not establish literal executable equality.
