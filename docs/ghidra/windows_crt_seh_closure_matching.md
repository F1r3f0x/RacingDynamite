# Windows compiler SEH closure

Authenticated target SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
The startup owner crt_startup is unchanged. The new crt_seh owner is reserved
for native registration/scope unwinding, distinct from CRT signal/action handling
in crt_exception. Original source filenames and TU boundaries are unknown.

Fresh read-only get_program_info followed by memory and address-xref inspection
is retained in build/crt-seh-closure-next-ghidra.json. Function-level requests for
the main handler in build/crt-seh-handler-next-ghidra.json fail because it is not
defined in the read-only project. Those failures are not instruction evidence.
Independent authenticated PE decoding, branch targets and complete terminal paths
establish the following non-FPO extents. Names except _except_handler3 describe
observed roles and do not assert recovered COFF spellings.

| Analysis name | RVA regions (hex size) | Boundary evidence |
| --- | --- | --- |
| Crt_SehGlobalUnwind | 6E0FC:20 | own frame, RtlUnwind call and complete epilogue; next entry6E11C |
| Crt_SehCollisionHandler | 6E11C:22 | both paths share terminal RET6E13D; next entry6E13E |
| Crt_SehLocalUnwind | 6E13E:68 | FS registration, scope loop and complete restore/RET6E1A5 |
| Crt_SehIsLocalUnwind | 6E1A6:23 | both tests converge on terminal RET6E1C8 |
| Crt_SehNotifyFromEcx | 6E1C9:9 + 6E1DC:E | entry jumps across the next entry's prefix to shared complete14-byte tail |
| Crt_SehNotifyFromEbp | 6E1D2:18 | prefix falls into the same14-byte tail, RET4 ends6E1E9 |
| _except_handler3 | 6F11C:BD | all branches, native EBP switching and shared epilogue through RET6F1D8 |
| Crt_SehUnwindFrame | 6F1D9:1B | separate EBP setup, local-unwind call and terminal RET4 through6F1F3 |

The notification functions deliberately share14 bytes. No intervening bytes are
assigned to NotifyFromEcx and no shared tail is omitted. A future source/object
mapping must account for both complete regions; no guessed contiguous prefix
comparison or manufactured match is permitted. These entries are initially
analysis evidence, not reconstructed callable closure or completed production link.

## Calls, frame access and data evidence

Startup stores the handler address46F11C at469960. The complete pinned startup
COMDAT references __except_handler3 at that role, reconfirming the existing
correspondence. The handler passes its registration to46E0FC at46F176 and invokes
local unwinding46E13E at46F183 and46F1C3; the frame adapter calls it at46F1E8.
Global unwind calls the original RtlUnwind thunk47761E, which jumps through
IAT64C374. Its explicit target IP46E114 is an internal epilogue address, not a
separate function. Original import metadata identifies this as KERNEL32 RtlUnwind.

The local-unwind helper installs collision handler46E11C through FS:[0]. It
updates registration try-level and its temporary registration level before
invoking any termination handler. The collision callback tests exception flags6;
ordinary dispatch returns1, unwind writes the establisher pointer through the
fourth argument and returns3. Context is unused. The query checks FS:[0]'s
handler address and compares the two observed try-level fields.

Both notification entries load base4BBEB0 and write DWORDs at offsets8,4,C from
ECX,EAX,EBP, then restore ECX/EBX and RET4. The second entry first loads ECX from
[EBP+8]; the first retains incoming ECX. These unusual frame/register contracts
must be preserved, not replaced with a guessed ordinary C callback. The observed
16-byte data view starts with DWORD19930520 and three zero DWORDs. This view is
not a claim about the full original allocation. No production backing or fake
link marker is introduced in this analysis batch.

The main handler's filters/termination calls switch EBP to registration+10.
Signed filter results select continue execution, search or unwind/handler paths.
It writes a temporary exception-information pair at registration-4. The complete
closure therefore requires native stack/frame, FS-chain and RtlUnwind behavior;
recovering a thunk or returning a fabricated disposition would not resolve it.

## Collision callback source and unfinished comparison

This section records the first-batch C candidate. The later native frame helpers
and recovered34-byte callback are in windows_crt_seh_frame_helpers_matching.md.

The complete crt_seh C translation unit currently reconstructs only the real
collision callback. The other seven entries remain analyzed without source or
link definitions. This is not a replacement for _except_handler3. Header asserts
bind the four-byte pointer and exception-flags offset4. No assembly exception,
new globals, copied instruction data, compiler override or production stub.

The initial plain C candidate emits31 versus34 original bytes and narrows the
flag test to one byte. Qualifying the record pointer volatile does not change
that output with VC4.2. Those candidates are discarded: a byte load would avoid
an original DWORD read fault at a page boundary. A volatile DWORD local snapshot
forces the complete four-byte input read. The retained complete callback emits
45 bytes, including its private stack slot, and therefore remains different.
Its source uses the same flags6 decision, returns1/3 and writes the establisher
pointer only on unwind. Context is unused and never dereferenced. It introduces
no default result for a failing input read. Focused trial artifacts:
4dd73fb47bbf4b859038732e79ca0749 (plain),
d26a8c6d9c574c01a1a5aab3d74a3066 (volatile pointer), and
5752686c130048c9b1535e8118bae520 (retained full-width snapshot), under build/matching.

Independent original/compiled component execution covers11,520 successful calls:
all low-byte flag combinations and2,048 seeded DWORD flags, each with five
output locations including unaligned and record-field aliases. Disposition,
complete fixture memory, ABI callee-saved registers, cdecl stack cleanup and the
four-byte flag read agree with the independent flags/write model. Five further
paired cases cover an ignored inaccessible output on ordinary dispatch, plus
four inaccessible/page-crossing record/output faults. Fault class, memory effects
and record/output access trace agree. The candidate's private stack and EAX at
input faults differ; complete native fault-context equivalence remains unproven.
This is emulation, not native OS exception dispatch or unwind validation.

The closure audit authenticates all10 Ghidra memory extents against the PE,
every original instruction/branch/terminal boundary, and the eight inventory
range records. Their summed extent is468 bytes; the union is454 because the14-byte
notification tail is shared. Full completion and the actual-index gate must
preserve every prior production code/data/COMMON definition and all349 matches.
No layout/comparison rule is relaxed for the new different callback. The production
link must still report the real missing handler; native frame/unwind behavior,
full source closure, original linked layout and exact executable equality remain
unfinished.
