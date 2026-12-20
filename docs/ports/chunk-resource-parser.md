# Chunk resource parser

`ChunkInput_ParseResourceEntries` parses the resource families inside a memory chunk. Its complete
original RVA `0x68300`, 2,125 bytes, has SHA-256
`ef8e5205a8ed9f781d5a3a8f15f2146aae732f2ec6733829a1339c5f5b3b4865`.
That extent includes 2,038 instruction bytes, two alignment bytes, a five-entry
jump table and 65 selector bytes. The existing production owner remains
`decomp/src/chunk_input.c`, with its existing `void __cdecl(void)` interface
and measured pinned VC4.2 `/TC /O2 /Gy /Z7` invocation. No processor override,
new backing storage, declaration change or build-input change is required.

The imported ordinary C definition was unreviewed. Its string reads needed two
corrections before behavioral acceptance. During owned-name copying, the
original captures the cursor-derived source address, then the live owned-name
destination address, before reading the source byte. The old C read that byte
before the destination pointer. With the same scripted input change at the
pointer read, it updated an existing texture ID that the original left alone.
The C now captures both addresses first.

During filename scanning, the first byte comes from the captured filename
pointer. Later scan bytes reload the live cursor. The old C reloaded the cursor
before the first byte too. An identical queued cursor change after filename
capture made the original write `TGA` into the alternate buffer while that C
wrote nothing. The C now primes the first byte through the captured filename,
then retains each later live cursor reload. These are scripted shared-state
controls; they do not establish native game concurrency.
[Name-copy counterexample](../../build/chunk-parser-next/interleaving-counterexample-v3.json),
[filename counterexample](../../build/chunk-parser-next/filename-interleaving-counterexample-v6.json)
and [retained intermediate comparison](../../build/chunk-parser-next/filename-first-difference-v3.json).

The complete parser preserves these families and values:

| Group/item | Fields and observable behavior |
| --- | --- |
| `0x3000 / 0x3100` textures | Identifier `0x3110`, filename `0x3130`, scalar `0x3140`, four more parameters `0x3150`, owned name `0x8001`. Names use the paired-byte comparison. Existing names update the existing identifier, then the new unresolved node is freed. |
| `0x4000 / 0x4100` primitives | Identifier, vertices, polygons and UVs use `0x4110`, `0x4120`, `0x4140`, `0x4150`. Polygon texture resolution carries the previous resource across later zero or missing IDs. |
| `0x4000 / 0x4200` points | Identifier `0x4210`, value `0x4220`, bounds `0x4230`, channels `0x8002`. Both initial bounds are raw `0x7f7fffff`. Channels multiply by the original binary32 `255.0f`, convert through signed 64-bit FTOL and retain the low 32 bits. |
| `0x5000 / 0x5100` secondary records | Mapping `0x5110`, position `0x5120`, angles `0x5130`. Positions widen float32 to binary64; angles use unscaled signed 64-bit FTOL/low32 conversion. A missing later mapping retains the earlier resolved resource within the item. Only omit value exactly one skips the group. |

The filename rewrite replaces three bytes after the last non-leading dot with
uppercase `TGA`, without appending a NUL. Short suffixes can overwrite the
previous terminator and following supplied bytes. A leading dot or no dot leaves
the filename alone. Input scans, allocation results, counts and indices retain
their unchecked behavior. Signed loop tests, 32-bit offset wrap, repeated live
storage/count reads, link publication and cleanup remain. Even a wrong root tag
receives the final chunk leave. No capacity or failure guard is added.

The [behavioral record](../../tracking/behavior/0x68300.json) binds the source,
fixtures and [reviewed result](../../build/chunk-parser/17bae525e7bc4f968d70218ff91220b5/result.json).
The [differential runner](../../tests/chunk_parser/run.py) compares 1,824
identical-input original/C cases, including 1,632 returns and 192 first faults.
It repeats the original and independently checks declared chunk-end return,
empty chunk stack, wrong-root cleanup, point defaults and conversions, secondary
widening/angles, carried polygon resources, omit semantics and both corrected
string schedules. Six original chunk helpers and the hash-locked 39-byte FTOL
execute in the model. Allocation/free and graphics interfaces are explicit
boundaries. Public memory, ordered accesses/calls, normal cdecl stack/nonvolatile/
DF state and defined FP state compare across 24 masked FP controls plus sticky
controls. Dispatch-table reads and private stack locations are compiler context.
The cases reach 546 of 548 decoded original parser instruction starts; this is
instruction coverage, without an exhaustive branch or input-space claim.

The [native fixture](../../tests/chunk_parser/caller.c) runs the complete current
format-5 dispatcher and the accepted C resource loader, with original parser
twice followed by linked C parser for each of 1,056 scenarios. The original
reference authenticates/rebases all 2,125 bytes, including internal tables.
Only the loader's target CALL operand is patched/restored; normal callers,
cleanup and real production helpers execute. Eleven valid profiles cover
existing textures, empty primitives, point defaults/channels, secondary
position/angle/mapping behavior and a known/zero/unresolved polygon sequence
whose three resources remain 403. Defined objects/arrays, counts, roots, pointer
relationships and ABI/FP state compare. Heap addresses, freed contents and
uninitialized auxiliary storage are excluded. A function-scoped point-bound
mutation must fail the model and native comparison with exit 181.

Native inputs are checked independently for valid nested declared extents
before target invocation. An earlier private fixture had a point-group/item
length ten bytes too large and timed out. The corrected fixture retained the
60-second limit, added extent validation/profile progress and completed all
scenarios. The earlier run had no progress markers, so its exact timeout case
was not observed. [Retained fixture review](../../build/chunk-parser-next/native-timeout-fixture-review-v1.json).
An earlier name-copy control changed only ordering because seed and input IDs
were equal; its mistaken final-difference narrative was rejected before review.
[Erratum](../../build/chunk-parser-next/counterexample-v2-review-erratum.json).

Native execution covers bounded valid resource data and current dependencies.
Malformed first faults and queued interleavings remain modeled controls, not
native recovery or concurrency guarantees. New texture files, all allocation/
filesystem errors, unmasked traps, DF=1, private stack/code aliases and fault
register/PC context remain outside the verdict. Unknown surrounding capacities
and private frame layout are not inferred. Whole-game integration in
[the smoke log](../game_smoke.md) predates this module's qualification; gameplay,
visual, timing and audio fidelity require separate observations. Live progress
comes from `python tools/port_status.py`.
