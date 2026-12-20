# Graphics keyed-record lookup and allocation wrapper

Declared owner: existing complete `graphics_resources` translation unit.
Authenticated original extents: `Gfx_FindOrAllocKeyedRecord`, RVA63730/45 bytes, and
`Gfx_FindKeyedRecord`, RVA63760/38 bytes. Their original inventory names, boundaries
and fingerprints remain unchanged. This batch adds ordinary vintage C and a
borrowed record-prefix type; no assembly exception or new storage is needed.

Identity-first read-only evidence is retained in
`build/graphics-small-resource-ghidra.json`, bound to target SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Both complete original bodies were read. Ghidra has no analyzed function or
xrefs at these entries; its decompiler therefore supplies no function body.
An independent disassembly scan of every authenticated inventoried code range
finds the direct call46373D from the wrapper into the lookup. It finds no other
direct call/jump to either entry, and no literal entry-address word in the PE
sections. This is a bounded inventory/reference search, not proof of reachability
or absence of indirect callers. The existing real allocator45F4A0 is used.

## Native contract and C producer

Lookup is cdecl `pointer(pointer storage, uint32 key)`; it returns zero for
null storage, otherwise starts a record at storage+4 with wrapping32-bit
address arithmetic. A wrapped-null first record also returns zero. Each record
reads its key at+0 and next pointer at+4; a hit returns record+12, including
wrapped-null payload results. The borrowed12-byte prefix leaves the word at+8
uninterpreted and establishes no backing allocation or payload capacity. The
key argument is not fetched on the null/first-record-null paths. A cyclic chain
remains cyclic. No safety check or iteration limit is added.

Wrapper is cdecl `pointer(uint32 key, pointer* storage, uint32 size)`. It first
reads *storage and calls the complete lookup. A nonzero hit is returned without
allocation or publication. On a zero result, it calls Gfx_AllocBytes(size+12)
and then stores/returns the allocation base, including null. The size addition
wraps; a zero size reaches the real allocator's existing zero-size bypass. The
new memory is not initialized, no old storage is freed and the returned base
on a miss differs from the payload pointer on a hit. Those observed quirks
remain intact, without inferring a broader record builder or intended API.

Both typed and volatile-record C trials, plus helper-first source order, match
both complete extents under the pinned unchanged candidate profile. Receipts
are in `build/graphics-keyed-record-candidates/` and the corresponding logs.
The adopted helper-first form needs no new shared-header declarations or
address correspondence: inventory-backed source definitions resolve actual
references. Every existing source byte is retained as the file prefix, and
all existing layout assertions remain. Existing sibling instruction bytes and
public references are unchanged; two switch-table LABEL names change while
their actual section offsets remain identical. No range, comparator, compiler
profile, existing binding, asset or unrelated source is changed.

## Verification scope

Focused and full comparisons use complete production translation units and all
original ranges. Paired execution additionally covers both new functions and
the real complete Gfx_AllocBytes callee; only CRT malloc is modeled. Receipts
bind fresh manifest/object/probe hashes, full GPR/flags/x87 state, ordered memory
and faults, whole fixture data and stack. Normal-result/allocation/publication
oracles are independent of the C producer. Cycles, if exercised, are bounded
prefix comparisons and do not establish termination. These checks do not run
the native game or real heap and do not establish original executable layout
or byte-for-byte executable equality. Production linking remains unfinished.

## Independent blocked investigations

`build/race-ground-storage-overlap-audit.json` checks101 previous complete
objects. None of1344 mapped data definitions covers4C5498..4C57B4 when its
COMMON extent or next-symbol section upper bound is used. A shared-section
end alone misleadingly overlaps13 earlier menu scalars; their next-symbol
bounds remove those false positives.3452 unmapped storage entries cannot be
assigned original addresses from this result. This supplies no ground-query
allocation boundary; the borrowed ground state remains undefined.

Twelve cached/volatile CRT getter argument trials in
`build/crt-handle-cached-candidates/` also remain rejected: the best still
reverses two comparison bytes, while extra cached locals regress two older
stdio matches. No production CRT source, pragma or processor setting is changed.
