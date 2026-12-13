# Allocated-string raw EAX contract

Owner graphics_resources, complete decomp/src/graphics_resources.c, existing
shared declaration decomp/include/geputget.h. RVA60480/72 bytes; callers and
matched constructors60CB0/60CF0 are preservation scope. Authenticated Windows
image SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline b15503e has500 relocation-aware matches; this helper is70 source bytes
against72 native bytes and remains different in that baseline.

Identity-first read-only Ghidra records are retained in
build/graphics-string-return-ghidra.json. The full72-byte instructions and eight
xrefs agree with independent authenticated caller windows retained in
build/graphics-default-copy-callers.json. Direct calls are45FF29,460275,460CCD,
460D32,460F42,461181,461261,46148A. The ordinary cdecl two-pointer interface
and caller cleanup remain unchanged. Seven reconstructed call expressions discard
the C result; the complete unit/header-consumer audit must preserve every caller
body. No historical C signature is claimed.

## Source representation and compiler limitation

The native null branch writes zero to the destination and returns without
changing incoming EAX. Nonnull input captures the scanned byte count including
NUL, publishes the allocation before copying and returns the copy index in EAX:
the captured count if signed-positive, otherwise zero. No guard, scan, overflow,
allocation, alias, forward-copy or fault behavior is repaired.

Use a uint32_t source result and return the existing index after the copy loop.
Retain the null branch's bare return. This deliberately uses the pinned VC4.2
extension diagnosed by C4033; standard C requires a void function for a bare
return. The C result must never be consumed for null input. No invented zero,
uninitialized local, new read, copied instruction or assembly implements it.
The complete compiled body proves incoming machine EAX survives that branch.
This source interface expresses the observed path-dependent register contract,
not a portable callable return contract or evidence of the historical C type.

Keep input, index, count local declarations in that order, and capture the
allocation result from the volatile destination-publication assignment itself.
Both source changes preserve the existing unsigned operations and single volatile
publication. Return alone yields72 bytes but25 differences; count-first plus
publication recovers all but a commuted scan SIB byte. The final declaration
order recovers that byte too. The compiler emits the native POP EDI before the
null publication store, and all nonnull register choices and instructions agree.
No assembly, flags, address, backing, layout assertion, code-region mapping,
comparison normalization or extent/padding changes are introduced.

Executed trials are retained in graphics-string-return-trial.json, -forms.json,
-combinations.json, -final-trial.json and -scan-trials.json under build/. The
source-direct variant regresses a protected match and is discarded. The last
scan generator lists an index-before-count candidate that was not executed after
the accepted count-after-input variant. Historical failed candidates remain
historical evidence, never matching claims.

## Fresh component and full-queue requirements

The fresh paired corpus has2930 cases:2234 normal returns,696 faults and1304
independent packet/descriptor/service oracles. It executes four actual production
functions from one complete unit with one explicit Gfx_AllocBytes model; source
execution never falls back to original instructions.470 direct string fixtures
cover null/empty/1..256-byte nonzero strings, four alignments, source mutation,
null allocation, exact/forward/backward overlap, destination-in-source alias,
invalid source/destination and protected or partial boundary accesses. All470
compare captured EAX/EBX/ECX/EDX/ESI/EDI/EBP/ESP/EFLAGS exactly, including154 faults.
The316 normal direct cases independently check EAX against incoming EAX for null
or captured count for nonnull, and52 plain cases check output/allocation/content.
Four constructor final-store fault checks and91 default name-result checks remain.

Across the complete corpus528 captured GPR/flag snapshots still differ because
packet copying is unfinished. Ordered fixture accesses, outputs, allocation
traces, fault addresses and normal cdecl preserved state agree. No full CPU/FPU,
native allocator/game, arbitrary reentry, full32-bit overflow or executable/layout
certification is inferred from these bounded emulator cases. Fresh paired reports
bind probe and actual object hashes; the retained baseline must fail the new
independent direct-string state check.

Full and actual-index audits must preserve all500 prior matches, all75 sibling
code bodies/references and98 other runtime units; add only60480/72 bytes. Runtime
data, relocations and COMMON extents stay unchanged. The one shared header edit
is limited to the documented result type/comment. Full workflow completion,
required tests, provenance/fidelity, exports, fresh production-link diagnostics
and the normal staged rebuild remain mandatory. The result is a relocation-aware
function match; complete production linking and exact executable equality remain
unfinished.
