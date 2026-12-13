# Graphics descriptor-copy ordering refinement

Owner graphics_resources, complete production decomp/src/graphics_resources.c.
Authenticated Windows image SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Scope: secondary descriptor selector5F690/86, named descriptor copy60CF0/117 and
parameter byte copy60D70/102. Existing named descriptor/layout assertions,
77-byte default backing and canonical resource controls remain unchanged.

Identity-first read-only Ghidra instructions/decompilation/xrefs are retained in
build/graphics-copy-refinement-ghidra.json. Independent complete-inventory-range
decoding in build/graphics-copy-refinement-callers.json authenticates eight
secondary-selector, seven named-copy and four parameter-copy direct transfers,
with surrounding decoded call instructions. Ghidra omits two named-copy sites;
no missing xref is treated as proof of no caller. Original analysis is not changed.

## Rejected parameter-copy experiments

The complete102-byte packet copy still differs in its final CMP/Jcc operands and
commuted store SIB. Ten loop/pointer forms and nine counter/address follow-ups
recover no accepted full match. The candidates are discarded; the complete body
is byte-for-byte unchanged from d5f1da7. Artifacts are
build/graphics-parameter-copy-refinement-trials.json and
build/graphics-parameter-copy-followup-trials.json. The86-byte selector remains
different at its two comparison/branch bytes; no selector edit is retained.

## Native final-store and epilogue order

Named descriptor copy60CF0 already occupies all117 native bytes. VC4.2 hoists
POP EDI before the owned-name store and POP ESI before the owned-parameter store.
The original orders them as store owned-name(+37), POP EDI, store owned-parameters
(+41), POP ESI. At a final write fault the early POP changes both the restored
register and stack pointer, even though successful-return behavior can agree.

Add one instruction-free __asm{} scheduling boundary between the two C stores.
This extends the module's existing documented barriers for native memory/fault
ordering. It emits no instruction, padding, relocation, data or substitute helper;
all machine operations still come from the ordinary C body. The complete117-byte
COMDAT now matches with verified references, including exact store/POP placement.
The experiment and actual object are in build/graphics-copy-epilogue-refinement-trials.json.
No compiler flag, address, extent, comparison rule or existing barrier is altered.

## Fresh component evidence and limits

The probe executes four actual functions from the complete production unit: named
and default constructors, packet copy and string copy. One explicit Gfx_AllocBytes
service model supplies deterministic fixture allocations; it is not production
code or native heap validation. Source execution never falls back to original
instructions. Its2458 cases include1918 normal returns,540 faults and1252
independent packet/descriptor/service oracles. Ordered fixture accesses, output,
service traces, fault addresses, cdecl preserved state and defined packet EAX
results agree. General-register/flags snapshots still differ in1069 corpus cases;
no full-processor or whole-subsystem identity is claimed.

Two new cases protect only the final owned-name or owned-parameter destination
after allocation, allowing earlier copy/prefix writes to complete. Both fault at
the intended store and compare all captured GPRs, EFLAGS and ESP exactly. The
retained pre-barrier object fails the first case2456 with EDI and ESP differences;
see build/graphics-copy-refinement-before-barrier.log. This reproduces the
compiler limitation rather than inferring fault preservation from normal returns.
The default, packet and string callees remain different and unfinished.

Each fresh build retains graphics-copy-refinement-paired.json with actual object
and probe hashes. Full and actual-index audits must preserve all498 prior matches,
all75 sibling bodies, all runtime data/relocations/COMMON extents and98 other
production units, adding only60CF0. No source backing changes. Tests, fidelity,
provenance, exports, production-link diagnostics and normal staged gate remain
required. A relocation-aware function match does not establish final executable
layout, complete linking, native game acceptance or exact executable equality.


## Complete native schedule follow-up

Fresh identity-first read-only build/resource-memory-schedule-ghidra.json binds
the same authenticated Windows SHA256, complete secondary5F690/86 and packet
60D70/102 bodies, eight secondary and four packet callers with original windows.
The caller at468381 belongs to the now-sourced chunk parser. The simultaneous
tracked-allocation5F4C0/151 inspection has no Ghidra direct xrefs; it does not
establish indirect reachability. Existing boundaries/addresses are unchanged.

The two/three differing bytes are real operand choices: secondary uses EAX versus
memory capacity CMP/JGE; packet uses length versus counter CMP/JG and its original
scale-one store SIB. Prior complete-TU C experiments did not recover them. Current
symbolic assembly keeps the established interfaces, native branches and physical
cdecl entry/exit ordering. It adds no opcode bytes, padding, storage, guessed
address, owner split, compiler flag or comparison exception. Existing named data
and layout assertions remain. Explicit stack offsets account for the return word,
saved registers and outgoing arguments; control offsets8/12 and eleven default
DWORDs follow the already asserted16-byte control and44-byte default view.

Thirteen recorded complete-TU producer variants under resource-memory-native-
candidates, -local-candidates, -pair-candidates and -minimal-candidates inspect
all established owner matches. The combined minimal producer matches all three
complete targets without regressions. Variants with new shared or local entry/
control declarations regress old matches and are rejected. No unused declaration
or dummy padding is retained to manipulate context. Nine unchanged-source differing
siblings have compiler-context instruction/reference changes; they stay unfinished
and receive real full-workflow results. The matching primitive-release body keeps
identical bytes and local-label target offsets; only compiler label names change.
No changed sibling is promoted by inference.

Fresh /tmp/probe-resource-memory-schedule.py executes eight actual source bodies:
tracked allocator, secondary selector and its61-byte loader, packet copier, raw
allocation wrapper, string copier and both named-descriptor callers. CRT malloc
and the still-differing grow-helper boundary are the only explicit service models;
there is no original-code fallback. Every step compares GPR/EIP/EFLAGS, all
captured physical x87 fields/registers, ordered accesses, faults, complete fixture,
global and stack bytes. Independent original-input snapshots determine allocation,
secondary44-byte copy, packet and named77-byte descriptor outputs. Signed IDs/
capacities, raw sizes, sparse/full tables, unaligned/overlapping copies, callback
mutations, readonly and invalid pointers, malformed packets and incoming DF are
covered. Native heap/grow implementation, game and exception delivery are outside
this emulator scope. Fresh full and actual-index objects bind the receipts.

Full workflow, tests, history/data/ownership/provenance/export audits and the
normal actual-index rebuild gate protect every603 prior match. SQLite, SQL,
inventory and both dashboards update together. These are relocation-aware
whole-function results, not complete production linking, final layout or exact
executable equality.

The fresh corpus has872 cases:831 returns and41 faults, with all275 instruction
starts reached in both lanes. Independent checks cover240 tracked allocations,
280 secondary selections,52 packet results and160 named-descriptor outputs.
There are no bounded or silently accepted unfinished walks in this corpus.
