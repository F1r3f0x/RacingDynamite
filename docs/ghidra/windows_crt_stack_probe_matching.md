# Compiler stack-allocation probe

Authenticated Windows IGN_WIN.EXE SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline8f4441e:235 relocation-aware matches,407 different,1 blocked among643
reconstructed functions and1081 candidates.30 production units compile.

Owner crt_startup, existing complete decomp/src/crt_startup.c. This boundary
includes compiler/runtime initialization support; original source TU is unknown.
File/module preflight precedes new-candidate import, followed by explicit RVA
preflight. The prior resize batch established COFF __chkstk VA476210 as a callee
but the function was missing from the inventory. This batch adds its authenticated
extent without replacing any established code ranges or counting alignment bytes
as a reconstructed function.

## Independent boundary and caller evidence

Separate Ghidra get_program_info first authenticates the loaded image, then
function disassembly returns exactly17 instructions spanning476210..47623e,
ending RET. get_function_xrefs independently returns _chsize's call473805.
All requests succeed in build/crt-stack-probe-ghidra.json. Independent original
file decoding and caller scan are build/crt-stack-probe-original.txt and
-callers.json. Both decoders agree on the entire47 bytes, routine SHA256
4be32df90e8e3db3f5eed0d31857bddd88255c7ed09ae57e0e20e4510124a255.

_setmode's128-byte extent ends immediately before476210. The probe's final RET
is at47623e; following INT3 at47623f is outside Ghidra's function body and precedes
independent next function ___ld12mul476240. No inventory extent overlaps the new
47-byte body. The only direct CALL/JMP found in existing code ranges is473805,
preceded by MOV EAX,1004h, allocating resize's4096-byte buffer plus saved position.
This is evidence for this discovered function, not proof of exhaustive inventory
or absence of other undiscovered/indirect callers.

## Required assembly exception and private ABI

The compiler supplies allocation byte count in EAX, not ordinary C parameters.
The helper saves ECX, derives caller stack top from ESP+8, and for each complete
4096-byte page subtracts1000h from ECX/EAX and performs a DWORD TEST memory read.
It then subtracts the residual EAX count, captures the old saved-register/return
stack address, and touches the final target stack address even when the residual
is zero. After that probe it switches ESP to the target, restores ECX from the
old stack, fetches the saved return address into EAX, pushes it on the new stack,
and returns. Thus caller ESP is lowered by the requested count; EAX becomes the
return address, ECX and nonvolatile registers are preserved. Flags retain native
arithmetic/TEST effects; DF is unchanged. Probe faults are preserved with the same
access ordering and no invented error handling or clamping.

Ordinary C cannot implement this ABI: it must change its caller's stack allocation,
accept EAX input, and transfer the saved return address after switching ESP. The
normal compiler prologue/epilogue and void-function C calling convention would
change those effects. The explicit assembly exception uses a naked declaration
and semantic x86 instructions/local labels assembled by pinned VC4.2. The void
C spelling supplies the external symbol only; it is NOT a general callable C API
and is intentionally absent from the public startup header. Existing compiler-
emitted __chkstk calls bind it. No original instruction arrays or binary blobs
are copied into executable data, and no comparison exception is added.

All existing layout assertions remain. The entire generated isolated /Gy COMDAT
must agree with the independently authenticated47-byte body; no RET/alignment
padding is trimmed from the object. The prior explicit __chkstk address binding
is removed only after verifying the same VA476210, because the actual _chkstk
source definition supplies COFF __chkstk. Production link/layout and exact EXE
equality remain unfinished.

## Current validation

Focused build/matching/2fe105a096564065b8b6406775cddc36/comparison.json records
relocation_match over the entire47-byte isolated COMDAT. Independent object
inspection confirms zero relocations and raw equality to all47 original bytes;
no compiler-generated prologue, epilogue, extra RET or alignment is removed.
The named definition is detected by the normal source audit and is not a stub.
Full-queue completion and staged gates protect established matches, recheck
caller symbol resolution, run source/provenance/import audits, and refresh the
DB, SQL dump, inventory and both dashboards. The native body equality is not
whole-executable equality or a completed production link.

Adding the helper renumbers the startup compiler's private SEH data object from
$T25590 to $T25595, temporarily blocking the still-different CRT_Entry until its
correspondence is refreshed. /tmp/bind-entry-seh.py resolves the current12-byte
object's actual parent-section DIR32 label relocations and independently verifies
(-1,469aa3,469abe) against original47afe0 before replacing the name binding.
/tmp/check-entry-initializers.py then rechecks all64 bytes of14 startup/SEH
records; report build/crt-stack-probe-startup-initializers.json. No original table
or code addresses are guessed from anonymous symbol spelling, and no comparison
is masked. Entry retains its prior different status after correspondence repair.
