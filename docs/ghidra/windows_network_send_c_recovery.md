# Compiler-generated network send

Owner: complete `decomp/src/network.c`. Target: `Network_Send`, RVA `0x5A140`,
168 bytes. Baseline `dc488b510c46257b02da8de2490a969a04a3353c` has 803 source
functions: 733 relocation-aware matches, 70 differences and zero blockers. Its
matched forms are 341 C/C++ only, 21 hybrid and 371 whole assembly bodies.
Compiler-provided runtime identities remain external provenance.

## Original evidence and behaviour

The authenticated original image SHA256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
The complete send fingerprint is
`19b0b24d85acb89cb644aa4015edfb939b351563105b8ade6308b878f7cc7ea3`.
Fresh identity-first, read-only Ghidra evidence includes send, receive5A1F0/184,
system dispatch5A2B0/96, sender resolution5A310/166 and actual caller windows.
All returned memory bytes agree independently with the authenticated PE. The
35-response receipt is `build/network-send-ordinary-cell-current-context/original-evidence.json`,
SHA256 `4c5cde116218cb8da016930518ab23da8a2f5d832ff4f013b77a98328be961bd`.
Send has ten direct Ghidra call sites, including40CF65,40D03D,40D1D0,40D25B,
40D4DE,40D55B,40D6CF,40D735,40E36F and40E649. Their surrounding original
instructions were read; this does not assert absence of indirect callers.
Unsaved analysis is discarded.

Slot01000000 selects target player0. Other slots must be signed nonnegative,
less than the existing23-entry ID table and active exactly1. Invalid slots return
BD6 before session or packet arguments are read. The selected C retains a single
shared invalid-slot exit, the signed gates and the original active-cell access.
No clamp, null guard, packet validation or new table extent is added.

The ordinary session cell was qualified consistently in source/header by the
preceding shutdown recovery. A direct C vtable call now emits the original size
then data loads, flags8, single session read, target/local-player pushes, receiver
push, vtable load and send-method104 call. It neither rereads the session nor
caches it before the original argument loads. The callback's result maps
8877010E toBE0,887700E6 toBEA,88770082 toBEB,80070057 toBEC and88770096 toBED;
zero returns1 and any other statusBF4. It adds no error-line publication.
Every original instruction and relocation is retained over the full168 bytes.

## Controlled complete-owner results

The pinned CL10.20.6166 C profile and owner-local STRICT SDK model remain
unchanged. Source-only controls compile the complete production network unit at
its actual source path using the original production header paths. Inputs are
restored and hash-checked after every control. The historical language, qualifiers,
SDK switches and original translation-unit boundaries remain unknown.

The unchanged control preserves all20 matches. A direct-call candidate emits174
bytes: its call and result schedule agree, but separate C error returns duplicate
the invalid-slot exit. Explicit session or session/local-player temporaries emit
175 bytes and move the receiver read before the original argument loads. Some
candidates also regress dialog register allocation; none is adopted partially.

Three control-flow follow-ups share the same direct call. A compound negative
gate, a positive gate and a shared labelled error exit each recover all168 send
bytes. The compound/positive gates regress the166-byte sender and580-byte dialog.
The selected single error exit preserves all20 network functions and every code/
reference tuple, raw frame, complete non-code contribution and public identity.
It uses ordinary C control flow, no inline assembly or code-free barrier.

Two fresh full66-owner builds reproduce all804 complete code bodies,425536 code
bytes,791 raw frames and all733 established matches. Code/reference signatures
repeat. The new ordinary C body emits the original zero-local/zero-save frame
without frame rewriting. All existing source/header layout assertions remain.
Only the now-unused local send-offset enums are removed along with the old body;
their shared vtable/structure assertions remain. Prior assembly is in Git history.
No header, address correspondence, instruction extent, compiler option, data,
asset, assembly exception, comparison rule or calibration case is changed.

## Gate and limits

Adoption requires full completion, the unchanged25-case calibration, required
tests, audits/exports, default-library production linking, independent clean
reproduction, fresh original/rebuilt Wine smoke and the normal actual-index and
commit gates. Intended matched forms become342 C/C++ only,21 hybrid and370 whole
assembly, while totals stay733 matches,70 differences and zero blockers.

The complete executable is still different from the original. A matching send
body or successful link does not certify original layout/metadata, actual
DirectPlay multiplayer operation, physical Windows hardware or full release
parity. The code retains original behaviour and faults. Finite failed C trials
in earlier contexts did not prove original assembly or source language.

Canonical and gate receipts: `build/network-send-c-recovery/`.
