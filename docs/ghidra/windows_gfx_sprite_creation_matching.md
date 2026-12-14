# Sprite descriptor creation: native lookup and ownership

See the [production C tests for sprite constructor](../ports/sprite-creation.md) for current behavior and limits. Earlier matching results below describe historical builds.

Authenticated standard IGN_WIN.EXE SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline dbc7edd/run594 has755 relocation-aware matches,329 different,zero blocked.
The existing graphics_resources owner retains its complete translation unit and
unchanged geputget.h. Root61210/143 plus preserved iterator5F770/61; the declared
contextual scope includes all78 owner functions in
build/gfx-sprite-create-declared-scope.json and preflight.log.
Original Windows filename identity remains unknown.

Identity-first read-only Ghidra records are build/gfx-sprite-create-ghidra.json/log
and build/gfx-sprite-create-iterator-ghidra.json/log. Independent authentication
checks all4871 original constructor/callee/caller bytes in the first record,
including complete61-byte pixel and72-byte string-copy dependencies. Original/
current instruction decoding is build/gfx-sprite-create-disassembly.txt. No new
address correspondence, original extent or code-region mapping is introduced.

## Original accesses and recovered behavior

The entry captures image ID before allocating its four-byte local/saving four
registers. Negative/out-of-capacity IDs clear ECX, read the native uninitialized
local at saved-frame+16 into EBP, then overwrite EBP with the default address.
That discarded read remains; it is not replaced by initialization or validation.

An admitted ID, including zero, first reads records[id]. A null entry changes
index to zero. The original always rereads the live records pointer and then
records[index], before choosing the default when index is zero. A changed/null
second lookup is not revalidated. Thus even an otherwise default ID0 with
positive capacity and a NULL table faults at the original table read. The old C
short-circuited ID0 and skipped those observable accesses.

The original uses16 DWORD REP MOVSD, preserving caller DF and overlap order.
It copies the selected source's live name through the real allocation/copy helper,
then publishes the copied name as ownership word6. Signed IMUL supplies the low
32-bit wrapped width*height request to the real allocator, without a NULL/size/
capacity guard. Width is reloaded before pixel-pointer/stride publication. The
real pixel copier receives cached source and destination descriptors; only after
its return does a live pixel-pointer reload publish ownership word7. The source
is not snapshotted across those calls. Partial writes, aliases, failures and
incidental returned registers retain the original sequence.

A checked32-byte borrowed view defines no runtime backing: four saved registers
at0/4/8/12, discarded source at16, return20, destination24 and image ID28. Derived
stack phases account for the early ID read, four-byte local and four saves.
Existing64-byte/16-word descriptor, pixel view and every older layout assertion
remain. The symbolic producer contains actual mnemonic operations, original
field/stack constants, semantic labels and existing real callees. No instruction
blob, raw opcode directive, filler, guessed pointer, truncation or comparison
exception supplies the match.

## Complete-owner compiler evidence and preservation

build/gfx-sprite-create-candidates retains seven complete-owner C forms: control,
corrected live lookup/uninitialized-local access, word/aggregate/memcpy copies and
instruction-free barriers. The faithful memcpy form reaches143 bytes with only
a reversed capacity CMP/Jcc pair remaining. All eight subsequent guard/cache/goto
forms in gfx-sprite-create-guard-candidates remain different; some regress an
established iterator match and are rejected. No old match is downgraded.

The checked symbolic constructor in gfx-sprite-create-native-candidate.json
matches143 bytes but initially reverses two iterator comparisons. The first
preservation trial keeps its C capacity local signed, matching the already-signed
control field and replacing the former unsigned-cache/signed-cast spelling.
The iterator's entire previous61-byte code/reference tuple is restored. Its public
API, one cached capacity read, signed guards, unchecked pointer walk and return
semantics stay unchanged; this is no new iterator match or extra assembly producer.
Actual sources/commands/objects/logs and strict full-owner reports are retained.

Seven of1087 physical function/reference tuples change: this new match, four
unchanged-source already-different siblings (5F950,60150,604D0,60DE0), and two
same-offset local-LABEL renamings (5FE30,60060). The other1080 tuples are identical.
The preserved iterator and all755 old matches remain; all runtime data/COMMON,
headers, named types, qualifiers, old assertion conditions, profiles, ranges and
address bindings are unchanged. The four differing siblings stay unfinished.

## Validation and limits

Focused full-owner comparison reports64 matches/14 different. Fresh full completion,
all284 tests, fidelity/database/material/export audits and the normal actual-index
rebuild gate protect the complete queue. Notes/runs are append-only, SQLite remains
authoritative and SQL/inventory/registry/both dashboards export one snapshot.

Native Wine diagnostics link the actual complete production inputs with pinned
LINK, NODEFAULTLIB and real source CRT heap/allocation/string/pixel/free helpers.
The prior2443 resource cases remain, plus378 sprite-creation cases spanning zero/
positive dimensions, strided source pixels, live/null/invalid/zero IDs and a poison
slot0 value. Independent name/pixel/field/ownership/ABI oracles check outputs and
real frees. A separate native process checks the actual ID0/positive-capacity/NULL-
table read access violation at constructor+28, with address0 and ECX0. The handler
exits after observing the fault; it does not repair or resume it. No service model,
original instruction fallback or probe code enters the production link.

These bounded native cases do not certify every alias, allocation failure, DF1,
stack-local guard, fault or original game execution. Production link audits retain
all1087 complete functions/fragments,120 code owners/three numeric data producers,
four code-free metadata objects, original code order, private numeric proof and114
original imports. Original absolute layout, all unmatched/unreviewed code/data,
two clean identical builds, full native game acceptance and exact executable
equality remain unfinished.
