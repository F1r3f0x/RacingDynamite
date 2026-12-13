# Windows CRT overlapping memory move

Proposed owner `crt_memory_move`, `memmove` RVA `0x71df0`, complete contiguous
334-byte extent through `0x471f3d`. Original filenames/TU boundaries are unknown.
This memory primitive is separate from game memory pools and string terminators.

Read-only Ghidra metadata/disassembly/decompilation/xrefs authenticate the program
identity first in `build/crt-memmove-ghidra.json`. Ghidra's function body counts285
instruction bytes; that count excludes internal tables and alignment. The actual
complete region is334 bytes:285 instruction bytes, two16-byte destination tables
at `0x471e28` and `0x471ec0`, and17 bytes of internal NOP alignment. All instructions
and table destinations are within the region, all exits are ordinary RET, following
INT3 padding is excluded, and no existing inventoried extent overlaps this region.
The existing `_memmove` external correspondence is already `0x471df0`. A source
definition will replace that alias with the same evidenced address.

Forward copy is selected unless unsigned destination is above source and below
source+count, with native32-bit wraparound. Destination alignment selects either
DWORD copies plus a0..3-byte tail, or byte-only copying for count<=12, or a short
byte prefix then DWORDs and a tail. Three-byte tails store a WORD before the BYTE.
Backward copy sets DF, advances to the end and copies in descending order. Its
three-byte tail reads/stores the higher WORD before the lower BYTE. Every normal
backward exit clears DF. Zero count performs no memory access and returns destination.

The backward unaligned count>12 path at `0x471f0f` NEGates incoming EDX without
initializing it from destination. This original register-dependent prefix count
is preserved as `(-incoming_edx)&3`, not silently corrected. Original EDX is not
an extra C argument. Minimal inline assembly captures it before C work; STD/CLD
retain the hardware direction flag, including on faults. All address arithmetic,
copy ordering and size selection use C and original unsigned32-bit semantics.
Volatile BYTE/WORD/DWORD accesses retain the evidenced widths/order. The ordinary
Windows C ABI requires DF clear on entry; invalid callers with DF set are not a
new supported interface. No fallback copy helper or original instruction blob is used.

This is unfinished matching work, not a whole-executable equality claim.

## Complete-region and caller audit

`build/crt-memmove-boundary.json` partitions all334 original bytes without trimming.
The125 Ghidra instructions consume285 bytes; both tables resolve exclusively to
instruction starts in the body. Nine alignment gaps consume17 bytes and decode
only as NOP or self-MOV forms. `build/crt-memmove-callers.json` retains both direct
inventoried caller contexts: the floating-format shift helper and the original
wide-character string-type wrapper. The original EDX quirk is confirmed by the
raw instructions, not merely the decompiler's uninitialized-register inference.

## Source comparison and native proof

Focused complete-unit build `4fc06ebe7aff45d99b984decf921e9c8` produces373 bytes
versus the complete original334. It remains different. No opcode data, padding,
truncation or comparison exception attempts to manufacture equality. Original
internal table/alignment bytes stay part of the comparison extent. The compiled
unit has no external helper calls or data references. Inspection confirms the
incoming EDX is saved before any C instruction changes it, and STD/CLD occur on
the backward path with the original normal-return and fault distinction.

`build/crt-memmove-native/result.json` binds that actual complete production
object, compiled with the pinned VC4.2 toolchain and linked with kernel32 and
/NODEFAULTLIB. No substitute runtime helper, original instruction bytes or default
CRT is used. An independent temporary byte snapshot determines expected results.
The executable passes272937 cases and157105272 assertions: lengths0..257,
source/destination overlap offsets-32..32, all source alignments, all low EDX bits
with nonzero high bits, and separate protected allocations for lengths0..512.
It checks every byte in the surrounding buffers, destination return value, DF
clear on normal return and preservation of EBX/ESI/EDI/EBP. Protected pointers
with count0 cause no access.

Two separate real access-violation executions verify store ordering and DF on
faults in the actual compiled function. The forward three-byte tail copies its
two-byte WORD before faulting on the following protected source byte; the backward
aligned tail copies the higher WORD before faulting on the lower protected source
byte. Their exception addresses lie within the unique complete production body
in the native PE; context DF is0 forward and1 backward. Expected surrounding
bytes are checked by the exception filter, without resuming or masking the fault.

These are native tests under Wine, not original-binary differential execution.
A fresh full-workflow complete-code/reference/material check must bind the new
object to this actual tested object. The full queue and actual-index gate must
preserve all336 HEAD matches. Production linking, remaining runtime/game helpers,
Lisa mapping, original layout and exact executable equality remain unfinished.

## Locked library section identity

Fresh identity-first readonly334-byte inspection is retained alongside the dialog
inspection in build/crt-runtime-dialog-ghidra.json. The locked LIBC.LIB member
714614 identifies intel/memmove.asm, public _memmove at section offset0. Resolving
all12 original internal DIR32 labels from their own complete334-byte section
positions reproduces every original byte, including both16-byte tables and all17
internal alignment bytes. build/crt-memmove-library-identity.json binds the locked
library/member hashes and each relocation. build/crt-memmove-original.json decodes
all302 non-table bytes separately, avoiding decoding table words as instructions.
This establishes section provenance and symbolic table destinations, not a new
source-built match. The373-byte production C body, existing hardware exceptions,
header assertions and complete comparison range remain unchanged. Source emission
of both internal tables/alignment and the native register/REP schedule remains
unfinished; no archive code is installed as production instructions.


## Inline table producer follow-up

Fresh preflight and identity-first read-only334-byte evidence are retained in
`build/crt-move-schedule-preflight.log` and -ghidra.json. A complete-unit syntax
probe in `build/crt-move-table-syntax/` tests symbolic DD address entries under the
pinned compiler. CL returns2 with C2400 at OFFSET; the pinned bin directory has
no assembler. The source/hash/command/log receipt explicitly identifies a syntax
probe, not a behavior-preserving candidate, execution result or function match.
It is not installed. Production memmove, headers, ranges and maps are byte-identical
to HEAD and remain373 versus334 bytes. An authenticated producer for the complete
inline tables/alignment is still missing on this path; no claim exhausts all C
alternatives. No library code, byte patch, emit directive, invented padding or
compiler fallback is used. Independent x87 frame work continues in
windows_crt_intrinsic_native_frames_matching.md.


## Alternate inline-label syntax diagnostic

Fresh identity-first read-only build/crt-move-table-revisit-ghidra.json retains
the complete334-byte original and caller evidence. Full-TU syntax diagnostics
in build/crt-move-inline-data-revisit/result.json test bare DD labels, one label
per DD line and parenthesized labels with pinned CL10.20.6166. All three fail
C2400 at the label token; no object is produced. These are syntax diagnostics,
not installed behavior-preserving candidates or matching evidence. Earlier
DD OFFSET label rejection and the complete original table/alignment requirement
remain in force. The production373-byte C body is unchanged. A valid symbolic
producer for both internal destination tables and the full native schedule is
still required; these rejected forms do not prove every producer impossible.

## Compiler-generated C switch table diagnostic

A fresh identity-first334-byte read and complete inventoried caller contexts are
retained in `build/crt-move-switch-ghidra.log`. The existing373-byte production
source remains unchanged. Eight full-unit compiler-only diagnostics use four,
five,six or eight C cases with short/long symbolic case bodies; none is a complete
memmove implementation, installed candidate, executed memory-copy test or match.
They deliberately test the table producer rather than supply replacement behavior.
The pinned compiler does produce a four-entry16-byte table with five internal
DIR32 relocations (one dispatch operand and four destinations). Both four-case
forms put it at the function end (offset52/100, total68/116), after the case
bodies, and add CMP/JA bounds checks. They do not supply the original two inline
tables at offsets56/208 or the native unchecked REP/branch schedule. Five-,six-
and eight-case forms also produce terminal tables; extra destinations cannot be
used to pad the original function. No rejected form changes the source,profile,
range,comparison or matching state. The original incoming-EDX/DF bug remains.
This is evidence about these diagnostics, not proof that every C producer is
impossible. Source-built full334-byte identity remains unfinished.

## Direction-sensitive REP reconstruction

RVA 0x71df0 is owned by the complete crt_memory_move translation unit.
The forward path leaves DF as supplied by its caller. REP MOVSB and REP
MOVSD therefore move toward lower addresses if DF is set, even when the
overlap test selected the forward algorithm. The earlier forward C loops
always advanced their addresses. On a fault the original exposes the REP
iteration count and the source and destination registers at that iteration.
The backward path sets DF itself. Its unaligned prefix still uses the
incoming EDX, and its returning tails clear DF.

The new instruction body uses the real REP instructions, the native EBP
frame and four indexed transfers to eight tail entries. The separate
data-only unit takes byte addresses of the compiled entry. Six forms of
function pointer arithmetic in the instruction unit silently lost all eight
addends in pinned VC++ 4.2. Treating the entry as an external byte address
in the data unit produces eight DIR32 relocations with their full addends.
The two tables originally begin at VA 0x471e28 and 0x471ec0 within the
334-byte code section. The current linker places them in read-only data.
The compiled instruction contribution is 298 bytes. Its first overlap
branch is short and its alignment instructions also differ. This remains a
whole-function difference.

Both the staged object check and the production image check trace original
and rebuilt instructions from the public entry. They follow both outcomes
of each conditional branch and each of the four indexed destinations at
every indirect jump. The eight target instruction sequences, direction
flag instructions, return sites, register operands and access widths have to
agree. The normal whole-extent comparison remains in force.

The discard-only Ghidra session authenticated 813 bytes across the body and
the two recorded callers, __shift at RVA 0x6c170 and __crtGetStringTypeW at
0x726b0. The independent PE comparison agreed with every byte read.

Separate Wine observers executed the original and production-linked functions.
All 40,320 normal returns agreed on the complete observed buffer, returned
address, status flags, ECX, EDX and preserved registers. Both images faulted
in the same 1,122 guard-page cases and agreed on the read/write direction,
fault address, source/destination register offsets, remaining count, EDX,
condition flags and bytes left at both edges of the page. The previous
production version differed in 9,696 normal buffer results with DF set and
faulted in 934 guarded cases. The current link comparison traces 125 reachable
instructions. The original inline placement of the two tables remains open.

The backward half has two alignment instructions at original offsets 0xF6
and 0x116. Both are two-byte MOV EAX,EAX. Explicit register operands before
ALIGN 4 reproduce them at offsets 0xD2 and 0xF2 in the 298-byte contribution.
All eight tail offsets are unchanged. The three-byte alignments at original
offsets 0x69, 0x9D and 0xA9 still differ. The original uses a CS prefix on
MOV EAX,EAX there, which the pinned inline assembler rejects as a register
operand override. The short overlap branch and separate tables still prevent
a complete match.
