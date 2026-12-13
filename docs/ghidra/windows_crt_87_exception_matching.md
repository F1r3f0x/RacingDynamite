# Windows CRT x87 math-error adapter

The new whole crt_87_exception production unit owns RVA0x72100, complete288-byte
original _87except adapter (COFF __87except). Baseline8d4a110 has409 matches,
458 different,two blocked among869 reconstructed functions. No existing unit
is split. Original control flow and callers are inspected in the identity-first
session build/crt87-input-wrapper-inspection-next.json against target SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

Caller-owned 32-byte math-error record and input two-byte control word feed a
local88-byte IEEE exception record and unsigned control snapshot. Existing
layout assertions, global policy, real handle/raise helpers, raw control restore,
math hook and errno helper are reused. No global storage or numeric instruction
blob is added. Original types1/5 map8,2 maps4,3 maps0x11,4 maps0x12,8 maps0x10;
type7 is changed to1 but uses no exception flags. Only operations16,22,29 expose
the second double operand to a raised IEEE exception. The partial record remains
uninitialized outside fields written by the original adapter and raise helper.

Source and strict comparison are under focused validation. Different results
remain unfinished. No complete intrinsic dispatch, production link, executable
layout, native application acceptance or whole-file equality is claimed.

## Authentication and comparison

The sole Ghidra direct caller is VA0x46D033 in the shared dispatcher at
VA0x46CF15. Its complete disassembly and argument setup are inspected separately
in build/crt87-caller-inspection-next.json after another program-identity check.
This caller is not currently a standalone FPO inventory extent; inspecting it
here does not mint a guessed code-region mapping or reconstruct the dispatcher.
The adapter's first256 bytes include the original final NOP; its last32 bytes
are the eight-entry type switch table. Strict comparison includes all288 bytes.

build/crt87-library-identity-next.json independently authenticates every byte,
reference addend and local label against read-only locked LIBC.LIB evidence.
Library SHA2562605dee35360600b9794f14138d44d2a89aab5d7346d7694a6dac3ecde574370,
member offset818922, member SHA256
025199ccd27b7fb128c784618abfbd99987ae24ff204e8214a7ee7d0206ae7ac.
The original full extent SHA256 is
7fa469a671c3c10d5f36b0dfe4ea6a2b2e90d8df2cb6a571ce22081386397fd5.
No archive object is linked, and no original instruction bytes initialize source.
All existing verified global/callee correspondences remain unchanged.

Pinned VC++4.2 complete-unit focused build
build/matching/0ff371974e5a4732bac6c2ce268ba1a0/build.json yields a full288-byte
relocation-aware match with zero differing bytes. This is C using existing typed
records; no assembly exception, compiler flag change or weakened comparison is
required. A fresh full build and actual-index hook must preserve all409 baseline
matches and all90 prior units' runtime material before committing this result.

## Component evidence and limits

The focused directory's crt87-component-audit-next.json binds the actual full
production objects used for1663 paired original/source executions, including two
unmapped-pointer faults. The remaining1661 calls have independent root oracles
for type7 remapping, type-to-flag selection, low16-bit control snapshot, unchanged
caller name/operands/control word, masked results, hook policy and errno.

Cases include types-5,0..9,32,INT_MAX and varied operations including16,22,29,
unknown operation values, mask/rounding/precision combinations, binary64 zeros,
subnormals, normal boundaries, infinities, NaNs and random payloads. Existing raw
status/decomposition/control/hook/errno functions execute as real source code.
Sixteen functions are loaded, eleven are reached. There are730 complete88-byte
pre-exception record checks and730 post-handler control/result checks, including
handler mutations of record fields, the control snapshot and the record pointer.
The original precision-restoration bug remains in the real raise helper.

The single explicit service model is Win32 RaiseException at the already
verified IAT slot: it observes arguments/record, applies stated handler mutations
and returns with stdcall cleanup. Production uses the real import; this modeled
boundary does not certify native SEH dispatch or a complete application run.
The genuine static default math hook returns zero; no alternate hook body is
substituted. Unsupported, uninitialized and native floating-trap behavior remains
outside these bounded observations.

Required full-queue, tests, fidelity, database audit/export and actual-index checks
are retained in fresh build artifacts. Production linking still requires missing
game/math dispatch functions; adapter matching alone does not resolve the intrinsic
thunks or demonstrate exact executable equality.
