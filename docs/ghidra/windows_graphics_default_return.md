# Default constructor observed return result

Owner graphics_resources, complete production decomp/src/graphics_resources.c.
Authenticated Windows image SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Scope60CB0/63 bytes, with indexed caller60CF0 preserved. Baseline c10cb26 has499
matches; this constructor has its complete63-byte extent with nine differences.

Identity-first read-only instructions/decompilation/xrefs are retained in
build/graphics-default-return-ghidra.json. The independent four caller records
in build/graphics-default-return-callers.json authenticate CALL through RET at
460BF1,460C1D,460D15,460D59. Each performs ordinary one-argument cleanup without
changing EAX. Ghidra omits the two initializer transfers; its xrefs are not treated
as exhaustive. No saved analysis or original image is modified.

## Observed EAX contract and source expression

The native constructor has one normal RET. At460CE1 it reloads the updated name
pointer from descriptor+0 into EAX, then reads the parameter pointer into ECX.
The final stores and saved-register POPs leave EAX unchanged. Thus every normal
return carries the freshly published name pointer, even if a caller ignores it.
This observation does not establish the historical C return type; Ghidra's void
annotation is not used to erase the actual register result.

Use a const char * source result and return the already cached name value. There
is no new read, helper, side effect or calling-convention/stack change. This
recovers the four EAX/ECX operand bytes. Compute the parameter-slot address in C
after the string-copy call. It is a pure local address calculation: the pinned
compiler still emits its LEA before that call, now after the initial name load,
matching the last five bytes. The native early destination-argument PUSH is
retained, including its copy-fault stack state.

The whole63-byte isolated code COMDAT now matches with verified references. No
assembly boundary is added or removed; existing memory/fault barriers remain.
No flag, address, range, padding, comparison or backing change is used. All existing
layout assertions and the canonical77-byte default/prefix/owned fields remain.

Six return-interface/early-boundary trials and four executed address-expression
trials are retained in build/graphics-default-return-trials.json and
build/graphics-default-return-order-trials.json. The explicit
return alone gives five differences. An early barrier delays the argument PUSH
and is rejected; integer/byte/argument address forms do not recover the remaining
order. The accepted source uses the observed return and later address statement,
not the unexecuted candidates listed by the trial generator.

## Fresh component checks and preservation

The2460-case corpus executes four actual functions from one complete source unit
with one explicit Gfx_AllocBytes fixture service. There are1918 normal returns,
542 faults,1252 independent packet/descriptor/service oracles and91 independent
default-return checks against the published name pointer. All four final owned-
store fault cases (default and indexed) compare captured GPRs/EFLAGS/ESP exactly.
The retained pre-return object fails the independent EAX check; see
build/graphics-default-return-before.log.

Fixture accesses, outputs, service traces, fault addresses, cdecl preserved state
and defined parameter-copy EAX still agree.730 whole-corpus GPR/flags snapshots
remain different because other source callees are unfinished; no full-processor,
native allocator/game or whole-subsystem identity is claimed. Source execution
never falls back to original code. Fresh graphics-default-return-paired.json binds
object/probe hashes and records these remaining differences explicitly.

Full and actual-index audits must preserve all499 prior matches, all75 sibling
bodies/references and98 other runtime units, adding only60CB0. Runtime data,
relocations, COMMON extents and source headers remain unchanged. Source signature
qualification affects only this private definition; its two reconstructed callers
ignore the C result and retain identical code. All original caller windows preserve
the machine result. Required tests, fidelity/provenance/exports, link diagnostics
and the normal staged rebuild remain mandatory. This is a relocation-aware
function match, not final layout, complete linking or executable equality.
