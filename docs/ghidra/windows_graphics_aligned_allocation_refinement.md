# Aligned allocation code and fault ordering

For the current assembly-free implementation and native page fixture, see the
[reviewed graphics allocation contract](../ports/gfx-aligned-allocation.md).
The register-scheduling controls below describe the historical matching workflow.

Owner graphics_resources, complete decomp/src/graphics_resources.c. Changed
RVA61840/47 bytes; actual unchanged caller617E0 and wrappers5F4A0/5F8B0/61A60
are validation scope. Authentic Windows image SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline429a497 has501 relocation-aware matches. The allocator previously emitted
48 bytes against47 original; no native extent or comparison is changed.

Identity-first read-only Ghidra records are retained in
build/graphics-aligned-allocation-ghidra.json and -callers-ghidra.json. The sole
returned xref is CALL46180F in the complete85-byte page allocator617E0. Its native
instructions push65536 for both size and alignment; wrappers and aligned free are
inspected independently. Original headers/data/assets and analysis are not modified.

## Source representation and compiler boundary

Native arithmetic calls Gfx_AllocBytes with wrapping size+alignment+4, divides the
wrapping allocation+4 by the original unsigned alignment, writes the allocation
back-pointer and returns the address four bytes after that store. Zero alignment
still divides by zero after allocation; zero wrapped size still bypasses malloc
through the real wrapper. NULL or bad allocation replies are unchecked. No power-
of-two assumption, extra alignment rule, overflow repair or guard is introduced.

The old compiler output forms header EA in EAX, restores EDI before the unchecked
store and later ADDs4 to the return register. Native retains EAX's DIV quotient and
EDI/ESP until the store, uses indexed storage and computes the return with LEA.
Keep the subtraction base separate from alignment, store base+alignment, then
advance that base by4 before the return. One instruction-free __asm{} boundary
between store and base advance preserves the native fault-state lifetime and
avoids the early shared return EA. All machine operations come from the C body;
no register is pinned and no instruction, padding or copied byte is emitted by
the boundary. The complete47-byte isolated COMDAT now relocation-matches.

Five expression trials and three initial boundary trials do not match. Four
executed lifetime trials show that advancing the base alone yields47 bytes with
six differences; the size-parameter variant regresses a protected match and is
rejected. The accepted base advance plus boundary gives zero differences while
preserving all45 established matches in the unit. The generator also lists two
unexecuted variants after that accepted result. Reports/objects are retained in
build/graphics-aligned-allocation-trials.json, -boundary-trials.json and
-lifetime-trials.json. No historical result is reused as current evidence.

## Fresh bounded component and preservation

The624-case paired component executes five actual functions from one complete
production unit: aligned allocation, allocation wrapper, page caller, aligned free
and free wrapper. Only CRT malloc/free are explicit fixture models. No source-side
original code fallback exists. It checks ordered fixture reads/writes, service
arguments, normal return values, memory faults, divide interrupts and final data.

There are384 normal cases,212 memory faults and28 divide-zero cases. All552 direct
allocator/free cases compare captured EAX/EBX/ECX/EDX/ESI/EDI/EBP/ESP/EFLAGS,
including the protected header store. The retained baseline fails that dedicated
case with premature EAX computation and EDI/ESP restoration; see
build/graphics-aligned-allocation-before.log. Independent checks cover549
allocator/free service/overflow cases and24 page publication/repair cases. Cases
include non-power-of-two and large alignments, wrapped zero sizes, unaligned and
bad/null allocation replies, allocation/free follow-ups, aliases, protected stores,
live template/head changes and partial mapped header writes.

The unchanged page caller remains118 source bytes versus85 native. Its36 captured
GPR/flags differences remain explicit; the component does not prove its full
fault frame. Partial store observations are emulator behavior, not native x86
fault atomicity or heap certification. No native game/layout/full CPU/FPU/FIP/FDP
identity is claimed. Fresh graphics-aligned-allocation-paired.json binds probe
and actual object hashes, without reusing a historical passing receipt.

Full and actual-index audits must preserve all501 prior matches, all75 sibling
bodies/references,98 other runtime units, all existing data/COMMON/header storage,
profile flags and layout assertions; add only61840/47 matched bytes. No new backing,
address correspondence or function boundary is needed. Required tests, fidelity,
provenance, exports, fresh production-link diagnostics and normal staged rebuild
remain mandatory. This is a relocation-aware function match; production linking,
original executable layout and byte-for-byte executable equality remain unfinished.
