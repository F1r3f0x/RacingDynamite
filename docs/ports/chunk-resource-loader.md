# Chunk resource loading

`ChunkInput_LoadResources` (RVA `0x68170`) prepares the chunk parser, terminates
its four resource-ID lists and returns the existing 20-byte list view. The
complete 337-byte original has SHA-256
`d035acd0f62a98d5642e578d13c560bc2209b27ee7ff4de551c4ecec97e7f48d`.
The complete production owner remains `decomp/src/chunk_input.c`, compiled
with pinned VC4.2 `/TC /O2 /Gy /Z7`, without a processor override. Existing
headers, shared storage, build inputs and calling convention remain in use.

The loader writes zero to the omit flag and all five list/count words, then
publishes the input cursor and prefix. Either zero option changes the omit
flag to exactly one. It captures the texture head **before** clearing the
resource-link head and publishing its append pointer. Each captured texture
has its identifier cleared before its next pointer is read. A volatile local
retains this snapshot schedule with the pinned optimizer.

Primitive kind 7 and point kind 2 are initialized in that order. The parser
runs before point-owned and primitive-owned fields are released, in that
order. Literal zero is appended to named, image, primitive and secondary lists,
in that order. Each temporary resource link's next pointer is captured before
`free`; the two global link cells retain their resulting dangling values.
There is no added bounds guard, cycle limit or cleanup of these cells.

The result is five live forward word copies into the hidden output buffer,
followed by that buffer's address in EAX. The four public arguments remain
cdecl; the caller cleans all five physical words including the hidden pointer.
The original dispatcher at RVA `0x61ba0` reaches the loader in format 5. Its
CALL opcode is at VA `0x461d08`; `0x461d07` is the preceding push, correcting
the old matching note. Ordinary Windows DF=0 entry is assumed. Some overlapping
result buffers amplify an earlier store into subsequent reads; the reviewed
pinned C producer preserves that observed behavior.

The [behavioral record](../../tracking/behavior/0x68170.json) binds the source,
fixtures and reviewed evidence. The [differential runner](../../tests/chunk_resource/run.py)
compares 1,920 identical-input original/C cases: 1,608 returns, 288 first faults
and 24 bounded cycle prefixes. Repeated original observations and independent
controls check reset values, option logic, texture clearing, child order and
arguments, cached free-next traversal, empty-link handling and live forward
return order. Full supplied public memory, ordered accesses, normal cdecl
stack/nonvolatile/DF state and defined x87 state are compared. Cases include
signed option extremes, lists of several lengths, child state changes,
read-only/unmapped/unaligned results, output aliases and 24 masked FP states.
The five children are explicit models in this lane; their models are not new
acceptances of those dependencies.

The [native fixture](../../tests/chunk_resource/caller.c) executes the complete
current format dispatcher and real production parser, descriptor, allocation,
append, free and postprocessing dependencies. Each of 480 scenarios runs the
authenticated original target twice and the actual linked C target once.
Only the reference target CALL operand is patched and restored. Empty roots,
one/two existing-name textures and one/two empty primitive records cover
texture ID updates, real resource creation and temporary-link freeing, with
four option combinations and 24 FP states. Logical arrays, counts, descriptors,
texture state, roots, pointer relationships and ABI/FP state compare. Heap
addresses and freed bytes are excluded; dangling addresses are never
dereferenced. The native parser is the current production dependency, whose
remaining review is separate from this loader's acceptance.

A function-scoped mutation changes the option-dependent omit value from one
to two. It changes 216 model final states and fails native comparison with exit
181. [Reviewed result](../../build/chunk-resource/1de2301c5f6b4e97a5c1461d38147e71/result.json)
and [earlier private trial controls](../../build/chunk-resource-next/controls-correction-v1.txt)
remain retained. The first independent control incorrectly expected return
copying immediately after the final child on empty-link paths; it was corrected
to require the intervening zero-head read, retaining the failed run. A private
native setup also rejected the old CALL address before execution; the raw
original instructions established the correction above. No failed run earns
an acceptance.

Private stack/code aliases, DF=1, unmasked traps, fault register/PC state,
arbitrary native malformed recovery, allocation failures, new texture files,
all resource tags and full-game/pixel/timing/audio fidelity are outside this
review. Bounded cycles are not successful termination. The separately reviewed
`a51db41` Championship integration predates this loader conversion. Live
progress comes from `python tools/port_status.py`.
