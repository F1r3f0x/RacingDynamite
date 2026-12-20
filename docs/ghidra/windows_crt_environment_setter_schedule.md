# Environment setter native schedule

Existing direct owner crt_environment_update covers complete __crtsetenv at
RVA76E60/587. Baseline e8b13ae has640 relocation-aware matches,431 differences
and one LISA mapping blocker over1072 reconstructed entries. No function range,
header assertion, global address, compiler profile or comparison is changed.

## Original evidence and compiler limitation

Fresh read-only identity-first evidence in build/crt-env-setter-schedule-ghidra.json
checks target SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782,
all587 original setter bytes, its xrefs, and the complete138-byte converter caller
at4765B0, whose call476608 supplies option and primary0. Original instructions
establish one four-byte private local, four preserved registers and ordinary RET.
All external function/data/IAT operands use existing authenticated names.

The earlier C version emits583 bytes. The historical112 complete-unit C trials
in crt-setenv-candidates and crt-setenv-refine-candidates vary real deletion
cursor/index lifetimes, shrink-result publication, missing-delete returns and
native-option pointer forms; none matches. Those records remain historical
compiler diagnostics, not current execution receipts. Fresh complete-unit
comparisons preserve the three sibling matches and compare every original byte.

Use a documented symbolic assembly exception for the complete setter schedule.
It retains native private-frame state, cursor/index update order, REP scan/copy
operations, exact failure paths and indirect imported API calling. No instruction
arrays, emitted opcode directives, original objects, manufactured padding or
comparison normalization are used. The public typed two-argument C interface
and all storage definitions remain unchanged. All labels describe actual paths.
The native API call is indirect through the existing SetEnvironmentVariableA IAT
slot; a preliminary direct-call spelling emitted the wrong relocation and was
rejected before execution.

## Preserved allocation, mutation and error behavior

Reject NULL options, missing equals and equals at the first byte. The deletion
flag is captured before copy-on-write and the delimiter pointer becomes a length
only after environment creation/conversion. Initial-vector aliasing still calls
real copy_environ; a missing narrow vector may invoke the real wide converter.
The converter can recursively call this setter with primary0. Empty-vector
creation and each failure return retain their actual order and publications.

The deletion path frees the old string, re-reads its still-published slot, then
shifts pointers through the sentinel while advancing the cursor/index before the
store. The original shrink request is index*4. A failed shrink still reaches the
native update with the old published vector; no replacement fallback or cleanup
is invented. Replacement stores the new option without freeing the old string.
Append retains wrapped index negation and (index+2)*4 sizing, NULL failure and
sentinel stores. A missing deletion returns without a native update.

Primary updates scan the original option twice with REPNE SCASB, allocate
strlen+2, then copy its complete string with DWORD/byte REP operations. Allocation
failure is ignored after the environment mutation. The captured name length
selects the terminator and the deletion mask selects NULL or the copied value.
The imported API result is ignored; the temporary is freed and success returned.
No new bounds, overflow check, readonly-input copy, ownership repair or fallback
is added. CPU access widths, flags, stack and fault publications are material
parts of this schedule.

## Remaining code-region blocker

The same fresh session re-authenticates both original Lisa_DrawPerspectiveRows
regions537DC+1111 and53CC8+2174 and their entry xrefs. The existing source emits
one complete2834-byte COMDAT, not two complete sections totaling3285 bytes.
Its intervening149-byte independent initializer remains excluded. The original
private clobber convention and source ADAPTED annotation also remain unresolved.
No valid bijective object_regions map exists for this source; truncating a section,
assigning it twice or absorbing the initializer would weaken comparison. Its
layout assertions and blocked result are retained while independent CRT work
continues. The memory-move inline-table producer limitation likewise remains
explicit in windows_crt_memmove_matching.md; its source is unchanged.

## Verification scope

The focused complete-unit candidate matches all four owner functions, including
the newly matched587-byte setter. /tmp/probe-crt-env-setter-schedule.py binds the
current complete object and e8b13ae's583-byte C body as a limitation witness.
339 paired cases execute all369 original instruction starts across setter210,
wide-converter70, lookup40 and copy49. They include312 returns,26 CPU memory
faults and one modeled fatal stop.208 independent vector oracles check actual
mutation/results. Whole ordered CPU accesses, calls, faults, heap/global/private
stack bytes, full GPR/EFLAGS/EIP and physical x87 state agree for original/source.

Six guarded deletion/terminator cases make the former C register schedule
limitation observable. At a guarded next-slot read, C has already incremented
EDI and changed EAX/flags; the original has not. At a readonly shift store, the
original EBX points to the next slot while C retains the old slot. At the native
terminator store, C exchanges the original EAX mask and ECX destination roles.
The terminator fixture applies readonly protection at that same semantic
publication point in each lane; it does not patch or skip instructions.

Five other guarded cases expose EIP, return-address/private-frame and access-
record differences while their general registers agree: readonly growth output
(two primary settings), unreadable primary argument (two paths) and protected
native-copy source. All eleven preserve the same fault addresses. The full
schedule removes these differences without changing the public C interface or
source-owned data.

Nine declared service fixtures are _mbschr, _mbsnbicoll, malloc, realloc, free,
_strdup, _amsg_exit, WideCharToMultiByte and SetEnvironmentVariableA. String/NLS
fixtures cover the stated ASCII inputs, not general host locale behavior. Actual
copy, lookup, converter and recursive setter bodies execute from fresh complete
source; no original-code fallback is allowed. Cases include copy-on-write,
allocation/shrink/duplication failures, recursive conversion, API failure,
missing/invalid names, embedded equals, empty vectors, prefix/sentinel lookup,
alias/callback changes, a returning fatal boundary, pointer/stack protection and
six x87 control words with four stack depths. No fault is resumed or repaired.

Full-queue protection, tests, provenance/export audits and the actual-index gate
must all pass. Explicit allocator/NLS/process-service fixtures are bounded tests,
not replacement production callees or native environment/game certification.
A CRT-only archive link retains the two application-entry dependencies. Including
all108 current source owners resolves those names but the native observer still
cannot link: Race_StepPhysicsFrame, Race_UpdateVehicleEffects and Race_RenderViewportFrame are not sourced. No native
observer executable is run, forced-unresolved image produced, or helper/global
substitute supplied. Exact executable layout and equality remain unfinished.
