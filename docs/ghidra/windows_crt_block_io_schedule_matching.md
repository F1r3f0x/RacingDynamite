# CRT block-I/O native schedules

Authenticated Windows IGN_WIN.EXE SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline eab42a3:623 relocation-aware function matches,440 different,1 blocked,
1064 reconstructed functions/1130 inventory entries;101 complete units compile.
Baseline build/matching/628e38b2629a4c9dab310e0742144d84 retains actual objects.

## Ownership and original evidence

Keep fread RVA69170/328 bytes, fwrite69B20/384 bytes and existing matched
write_multi_char6CCF0/49 bytes in the complete crt_stdio owner. Preflights cover
those RVAs and decomp/src/crt_stdio.c. No source split, header/profile change,
new data owner or address correspondence is required. Existing layout assertions,
original extents and fingerprinted ranges remain unchanged.

Fresh read-only Ghidra get_program_info authenticates the original before complete
memory reads, decompilation, all xrefs and48-byte caller windows. Retained results
are build/crt-block-io-ghidra.json/log and build/crt-block-repeat-ghidra.json/log.
There are15 fread calls,2 fwrite calls and3 formatter repeat-helper calls. Calls
include native file/audio loaders and shade-table persistence; repeat calls are
in the actual formatter. Independent Capstone inspection covers every instruction
in the complete original328/384/49-byte extents. Ghidra is closed without saving.

The item-I/O behavior documented in windows_crt_block_io_matching.md remains:
unsigned32 product wrap; product0 returns before FILE access; total-minus-remaining
unsigned item division on partial completion; native flags/count/pointer accesses;
REP MOVSD/MOVSB retaining incoming DF; zero block size avoiding division; exact
zero/-1 read cases; write short-count errors; signed refill bytes; read's unclamped
refreshed block size and write's signed nonpositive-to-one clamp. There is no new
validation, repair of overflow/negative counts, EOF policy or error normalization.
The repeat helper decrements its private count before its signed test, calls the
actual write_char and stops only after observing written==-1. INT_MIN decrement,
partial output, access order and register/frame effects remain native.

## Reproducible C producer limits and exception

Pinned CL10.20.6166 /TC /O2 /Gy /Z7 compiles the complete production unit in every
trial. The unchanged C emits fread326 versus328 bytes: stream EBX/count EBP
instead of EBP/EBX shortens two memory operands. fwrite has384 bytes but21
instruction/operand differences, principally private frame slots plus the
post-intrinsic copy-count operand. Experiments are retained with complete sources,
objects, commands, hashes and protected-function comparisons:

- build/crt-block-io-order-candidates/result.json:718 dependency-safe declaration
  permutations,359 per routine. fread remains326; fwrite best remains21 differences.
- build/crt-block-io-c-roles-candidates/result.json:256 meaningful existing-variable
  role renames and moving the local remaining decrement before memcpy. No matches.
- build/crt-block-io-init-candidates/result.json:72 separate declaration/initialization
  order and copy-lifetime variants. No matches; no previous match regressions.

Use explicit symbolic x86 schedules for both complete routines. Private12-byte
frames, callee saves/restores, actual direct C callee references and intrinsic
REP operations are written as assembly instructions. There are no copied opcode
arrays, emitted instruction bytes, fabricated padding or relaxed comparisons.

The combined native schedules initially perturb the unchanged C repeat helper:
48 bytes instead of49 because its count/stream/written bindings differ and its
written comparison no longer needs EBP+0. Each I/O schedule alone also regresses
fprintf/get_short_arg and is rejected. See
build/crt-block-io-integration-candidates/result.json.26 semantic C repeat-loop,
count-cache and used parameter-cache/declaration variants fail to preserve all
matches (build/crt-block-io-repeat-c-candidates/result.json). The exact internal
compiler-context cause is unproved. Do not infer a historical source arrangement.
Retain the original49-byte repeat schedule symbolically as part of this same-unit
exception. Its matched output remains identical to baseline; it adds no new match.

The accepted complete-unit candidate matches all three full extents and preserves
every old stdio match. Source comments point here. No unused context variables,
helper stubs, copied original data or flag changes are introduced.

## Validation and remaining work

Focused comparison build/matching/a77004b0e30848219e19024de6a7d020/comparison.json
passes all three whole COMDATs. Fresh workflow completion and actual-index gating
recompile all101 production units and protect all623 baseline matches. The batch
adds only fread/fwrite:712 newly matched bytes,625 matches/438 differences/1 blocked,
83,367 matched bytes; no blocked-region mapping is resolved by this batch.
Database, SQL, inventory, registry and both dashboards are regenerated together.
Required171 tests, fidelity/provenance/export audits and diff checks apply.

/tmp/probe-crt-block-io-schedule.py is a retained independent execution probe.
Its report crt-block-io-schedule-paired.json in each validated build binds the
fresh manifest, actual stdio object and script hashes.577 paired cases execute
all327 instruction starts across the three roots plus real source write_char:
559 returns,18 matching processor/memory faults. Compare instruction states,
memory traces, complete fixture/frame bytes, preserved registers and calls.
Eight zero-product and38 buffered-copy independent oracles verify defined item
counts, data, pointer/count updates and no unexpected services. Cases include
wrapped products, zero/negative/live counts, storage flags, short/error transfers,
refill bytes, refreshed buffer sizes, alias-free faults, readonly memory, private
stack faults, DF and INT_MIN repeat count. The five explicitly modeled boundaries
are _read, _write, _filbuf, _flsbuf and Crt_FlushBuffer. No original-code fallback
or substituted real write_char is permitted. Models do not claim native OS I/O.

Object/data audit preserves100 other runtime units, every old stdio body except
the two new matches, all initialized/uninitialized data and global references.
Three sibling code sections change generated LABEL names only; their bytes,
LABEL storage class, owning COMDAT and target offsets agree. Matching history is
append-only. The repeat helper is byte-identical to its established match.

Descriptor guard work remains unfinished: get_osfhandle70D40, close6A9D0 and
filelength787C0 still differ at opposite CMP/Jcc encodings. Complete symbolic
candidates match all three but regress other old stdio matches. Declaration-order
restoration recovers only getstream, leaving six regressions; none is installed.
Evidence remains in build/crt-file-group-candidates/result.json and
build/crt-file-context-order-candidates/result.json. These rejected trials neither
establish matches nor permit downgrading existing ones.

Production linking remains a separate diagnostic with missing game definitions;
Lisa_DrawPerspectiveRows537DC still lacks its complete discontiguous object-region
mapping. No whole IGN_WIN.EXE, original section layout, executable equality or
native game acceptance is certified by relocation-aware function comparisons.
