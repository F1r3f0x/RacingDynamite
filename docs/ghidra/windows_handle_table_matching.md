# Windows handle-table instruction and reference recovery

Owner: existing memory module, complete production mem.c. Preflight RVAs:
0x5b240, 0x5b2e0, 0x5b360, 0x5b3e0, 0x5b410, 0x5b450, 0x5b490.
Authenticated target SHA-256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
The original instructions and callers are inspected through project-local Ghidra
(get_program_info first) and independently from authenticated PE/FPO extents.
No layout assertion, code extent or comparator is changed.

## Table correspondences

Registration at VA0045b360 and secondary registration at VA0045b2e0 copy the
pending context DWORD at 0063c690 to the selected slot in table 00510bf0;
copy the incoming ID to table 005113c0; copy pending parameter 0063c698 to
00510f10; and copy pending callback 0063c694 to 00511a00. The primary/secondary
flags 0x10000/0x20000 are stored in table 00511d20. Each slot is four bytes.
The original loop bounds registration and shutdown to 200 slots. Close-by-ID
compares 005113c0, then clears the existing status table 005116e0, reads
00510f10 and calls through 00511a00. The single-slot close uses the same
parameter/callback bases. These repeated original transfers bind the existing
named source globals, independently of their current comparison state.

All eight newly bound cells/tables reside in the loader-zeroed virtual tail of
PE .data, independently checked against its file and virtual extents. The tables
remain separate named arrays; no new aggregate packing or completed link layout
is inferred. The pending words are shared dispatch inputs, not per-slot fields.
Primary registration instructions include context load 0045b38f, context store
0045b3a9, ID store 0045b3b3, parameter load/store 0045b3b9/0045b3bf and callback
load/store 0045b3c5/0045b3cb. Secondary registration repeats the same bases and
transfer order with its own 0x20000 pass flag.

## Original callers and inspection limits

Ghidra defines shutdown, primary registration and release-by-ID and returns their
caller xrefs. Secondary registration, release-by-slot and both close routines are
undefined in that project: disassembly/xref requests return FUNCTION_NOT_FOUND.
Their complete FPO extents were instead decoded directly from the authenticated
PE; a scan beginning at every inventoried range start supplies caller evidence.
No Ghidra project edits, synthesized functions or invented caller edges are used.

The range scan confirms primary registration at 004561c5 in Font_InitSystem
(RVA56180). Before the call, it pushes the handle ID, writes pending context
004ba6c8 to 0063c690, callback 00456210 to 0063c694, and its EDI parameter to
0063c698; it removes four argument bytes afterward. Font_Shutdown (RVA56210)
calls release-by-ID at 00456230 with the stored handle ID and caller cleanup.
Mem_ShutdownSystem calls shutdown at 0045b1a0 before destroying pools. No direct
call to secondary registration, release-by-slot or either close entry was found
in this scan; indirect/non-inventoried callers are not ruled out.

## Production C recovery and focused comparisons

Primary and secondary registration retain their disabled-zero result, first-free
slot result, and -1 on full table. The original has a top-of-loop equality check
for index 200, then checks the current status, increments, and tests index <=200.
The explicit equality guard exits before any status read at index 200. The former
C loop combined these checks and emitted 116 bytes. Restoring their original
shape produces 120 bytes, with an initially different context-load/LEA order.
An explicit unsigned slot-byte offset, calculated before the volatile pending
context read, recovers the original LEA EDX,[EAX*4] followed by MOV ECX,[0063c690].
Each named parallel table is accessed at that offset. Both complete 120-byte
production COMDATs now match, including all verified table relocations. Index
remains the returned slot number; no byte-offset return or out-of-range read is
introduced. The flat 32-bit address convention and named size assertions remain.

Single-slot close clears status, reads its parameter, pushes it and calls the
callback table entry. The former volatile *local* parameter introduced a stack
spill/reload and frame (68 bytes). A plain captured local recovers all 51 original
bytes. The actual global parameter and callback reads remain volatile, in separate
full expressions and in their original order; status is cleared before dispatch.
No null-callback check, index guard or changed callback ABI is introduced.

Shutdown originally clears the initialized flag, scans all 200 live slots with
flag 0x10000, then scans all 200 live slots with flag 0x20000. Two explicit C loops
recover the original 155-byte body; the former outer pass loop emitted 134 bytes
with another volatile-local spill. A plain captured parameter is sufficient, with
the live globals still volatile. Complete comparison verifies the store-before-call
order, parameter-before-callback reads, two distinct flag passes, enabled/disabled
return 1 and original callee-saved registers. Callbacks may mutate later slots or
reenter while the initialized flag is already zero; those effects are retained.

Release-by-slot remains its established 33-byte match. No source change to that
function is made; shared header assertions and all other established matches must
survive full workflow completion and the actual staged rebuild.

## Retained differences

Release-by-ID remains 61 emitted bytes versus 62 original. Its original byte-offset
induction register is ECX and the ID register is EAX; the emitted allocation swaps
those registers, including the shorter EAX immediate-CMP encoding. Local-ID and
explicit-byte-offset C trials did not match and were discarded.

Close-by-ID improves from 101 bytes to the original extent length of 84 after
removing the same volatile-local spill. It remains different in nine register
operand bytes: original EDI scans offsets while ESI holds ID; emitted ESI scans
while EDI holds ID. The clear/read/push/call sequence and full duplicate-ID scan
are retained. Local-ID and alternate byte-offset trials did not solve it. It is
unfinished and must not be counted as a match.

No instruction bytes are copied into source, no assembly exception or compiler
flag change is introduced, and comparisons and extents remain strict. These are
relocation-aware function matches; production linking, original executable layout,
metadata reconstruction and exact executable equality remain unfinished.
