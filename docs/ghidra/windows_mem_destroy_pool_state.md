Current Mem_Free C follow-up: [windows_mem_free_cursor_state.md](windows_mem_free_cursor_state.md). The free limitation below records the earlier assembly trial.

# Windows pool destruction: complete extent and native state

## Ownership and authenticated evidence

The `memory` module owns `Mem_DestroyPool`, RVA `0x5B080`, in complete
`decomp/src/mem.c`. The authenticated Windows image SHA256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Identity-first, read-only Ghidra inspection in `build/mem-pool-state-ghidra.json`
retains all 182 bytes / 58 instructions, the decompilation, seven callers and
64-byte windows around each caller. It also refreshes complete Mem_Free
instructions and its four callers. No Ghidra changes are saved.

The source reproduces the complete 182-byte destruction extent with named
assembly operations, public pool storage and the actual CRT `free` symbol.
No instruction arrays, added padding, shortened ranges, guessed addresses,
new mappings or compiler-profile overrides are used. All 18 other memory
functions retain identical instructions and references, and all runtime data
and COMMON definitions remain unchanged.

## Compiler limitation and native contract

The prior complete C unit emits 181 bytes. It spills each selected page before
testing for null and allocates different scan registers. Native tests the page
first, then caches a nonnull page in its local word and EBP. Historical
complete-unit conditional-cache, single-load, register-hint, inner-scope and
function-order trials are retained in `build/pool-scan-trials-next.json`,
`build/pool-cache-trials-next.json` and
`build/memory-destroy-lifetime-order-trials-next.json`; none reproduced the full
extent while preserving existing matches. The source exception retains the
original stack publication, registers, live accesses and partial-fault state.
This does not prove every possible C formulation has been exhausted.

`MemDestroyFrame` is a borrowed 44-byte view: four saved registers, five local
dwords (cached page, page cursor, cached root, block countdown, page countdown),
return address and original pool-ID argument. Fifteen assertion groups retain
all field, pointer-size, hierarchy count and record-layout conditions. Existing
memory layout assertions remain. The type creates no backing storage.

The routine reads the selected root through raw 32-bit scaled pool-ID arithmetic,
without a null or bounds guard. It visits 64 pages, 64 blocks per nonnull page,
and 16 records per nonnull block in ascending order. It tests each live size
word before loading the payload pointer, calls `free` only for nonzero sizes,
and then releases each block, page and finally the cached root. It does not
clear size words or detach hierarchy entries as it goes. Current page/block
objects remain cached across CRT calls; later slots are read live. After root
release it reloads the caller's pool-ID argument and clears that selected table
word, then returns one. Aliases, duplicate/null payload pointers, unchecked
indices, callback mutations and repeated releases are preserved rather than
repaired.

## Fresh bounded execution

The source lane executes only the entire compiled destruction function from the
complete production memory unit; it has no original-code fallback. The reference
lane executes the authenticated extent. Both use one explicit CRT-free boundary
model: opaque release notification, caller-saved register/condition-code clobbers,
optional documented live-storage mutations/poisoning or a stop at service entry.
The real CRT heap is not executed by this component check.

All 502 cases agree in ordered CPU memory operations, memory faults, modeled
call boundaries, release arguments, final data/table/stack, GPRs, flags, EIP and
full physical x87 state. There are 481 normal returns, 18 memory faults and three
model-entry stops. Independent live release-order, final-storage and CPU
read/write oracles each cover 482 cases. The campaign observes 6,864 release
notifications and includes:

- All 256 pool IDs, all 64 page and block positions, and all 16 record positions.
- Sparse/random hierarchies, signed/high-bit size values, zero-size records,
  null and repeated payloads, and five surrounding-table indices using authentic
  modular arithmetic without assigning a new valid pool-ID range.
- One complete dense 65,536-record hierarchy with three active payloads.
- Guard/trailing/null pointers and a readonly final table store.
- Detaching current page/block entries, replacing later slots/root, changing
  later records, changing the caller's pool ID at root release, and poisoning
  objects after release. These are explicit bounded mutation fixtures, not
  general reentry or concurrency validation.

Prior-C diagnostic lanes retain equal final storage and fault addresses but
show differing native register/stack state in six memory-fault fixtures and
three stopped service calls. Two normal-return cases also expose different
stack/boundary state. Three early-fault fixtures (table/root selection) agree
with prior C; an initial assumption that every fault fixture differed was
rejected. No false defect is claimed for those agreements.

Fresh manifests and paired/audit receipts bind object, source, input and probe
hashes. Relocation-aware function matching and these component results do not
establish native heap/game acceptance, original link layout, complete production
linking or exact executable equality.

## Independent Mem_Free limitation

Mem_Free at RVA `0x5B000` is restored byte for byte to its previous C source.
Its current source extent is 127 bytes but registers/operands still differ.
A fresh complete-unit native-state assembly trial emitted 126 bytes: the inline
assembler selected a seven-byte no-displacement `[esp]` immediate store where
the original compiler emitted an eight-byte store with explicit zero displacement.
Three equivalent ESP spellings retained the shorter encoding. A C/local-symbol
trial either addressed EBP or removed an unused assignment; invalid displacement
syntax was rejected. All seven candidate results/logs are retained in
`build/mem-free-zero-candidates/`. No extra instruction byte, opaque encoding,
comparison exception or reduced extent is introduced. Mem_Free remains different
and unfinished; this limitation does not block independent destruction work.
