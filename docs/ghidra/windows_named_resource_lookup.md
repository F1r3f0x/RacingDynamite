# Windows named-resource lookup

The [name pair search in production C](../ports/resource-lookup.md) has a behavioral review. The matching trials and source status below are historical.

Owner: `graphics_resources`, existing complete production translation unit
`decomp/src/graphics_resources.c`. Semantic names; historical names unknown.

| RVA | Original extent | Interface |
| --- | --- | --- |
| `0x60C80` | 36 bytes | `int32_t __cdecl Gfx_FindNamedResource(const char *name)` |
| `0x637E0` | 119 bytes | `int32_t __cdecl Gfx_FindNamePair(uint32_t key, GfxPairStorageControl *control, uint32_t *found_index)` |

## Authenticated instructions and callers

Original SHA-256:
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Identity-first Ghidra inspection is retained in
`build/named-resource-lookup-ghidra.json` (five successful requests) and
`build/resource-lookup-inspection.json` (identity plus four successful requests
for the pair search). The latter also contains eight errors for two neighboring
undefined functions; those errors are excluded from successful evidence.
Both selected disassemblies cover complete extents and both pseudocode/caller
responses are untruncated. The original name wrapper returns the callee EAX,
despite Ghidra's inferred void signature; the source preserves that raw ID.

`build/named-lookup-raw-ghidra.json` contains identity, both raw ranges and
both caller windows. Independent E8/E9 executable-section scanning finds
one direct caller each: VA `0x462315` in RVA `0x62110` calls the name wrapper,
and VA `0x460C9B` calls the pair search. Full inventory-range decoding checks
the instruction boundaries; the raw windows authenticate argument/return usage.
No new address correspondences or owned globals are introduced. The wrapper
uses the existing canonical pair control at VA `0x520370` and the previously
matched signed-byte name hash at RVA `0x63790`.

## Behavior

The wrapper hashes the name, passes the hash and canonical pair control to
the search, supplies a local output index which it ignores, and returns the ID.
It adds no NULL-name check.

The search reads the mask at control offset 8, then caches capacity at offset 0.
It starts at key AND mask. Its first scan compares the index and capacity as
signed DWORDs, while increment and address arithmetic retain DWORD wrapping.
After reaching capacity it starts at slot zero and scans without a capacity
bound until a matching key or zero ID. It does not add NULL, length, overflow,
full-table or corruption guards. Each slot is key/ID DWORDs at offsets 0/4.
The key comparison occurs before the zero-ID check; a matching key with ID zero
still writes the found index. Misses leave the output index untouched.
On a hit it publishes the index, reloads the live control storage at offset 12,
and reads the ID through that reloaded pointer. Aliasing output with a slot or
control field can therefore change the return or cause a fault; this is retained.
Existing named types and layout assertions remain unchanged.

## Comparison and execution scope

The complete 36-byte wrapper matches relocation-aware, including both calls and
the canonical data reference. The search builds to the complete 119-byte extent,
with six differing bytes: at the wrap scan the original zeros ECX, zeros EDI,
then loads storage into EAX; the source zeros EDI, loads EAX, then zeros ECX.
The initial C candidate differed by 16 bytes; an unsigned capacity local with
explicit signed comparisons reduces this to six. Declaration/type and loop
trials are retained in `build/name-pair-form-trials.json` and
`build/name-pair-schedule-trials.json`; unsuccessful forms are restored.
No padding, copied instruction bytes, assembly exception or relaxed comparison
is used. This search remains `different` and unfinished.

The current focused object has a 551-case paired execution artifact
`named-lookup-paired.json` beside its manifest, with individual case results in
`named-lookup-cases.json`. All three functions (wrapper, search and hash) execute
actual original/compiled code with complete code-extent guards, no original
fallback for source execution, and no service models. The corpus includes
collisions, wrap scans, keys with high bits set, malformed capacities/masks,
zero IDs, output/slot/control aliasing, NULL and readonly outputs, invalid/guard
storage and names, and full-table guard faults. There are 123 fault cases and
216 independent scalar return/index oracles. Data, access traces and fault
addresses agree, as do defined EAX, normal cdecl stack cleanup and callee-saved
registers. One full processor-state difference remains when a zero-capacity
control ends at a page guard before its storage field: the reordered load faults
before source ECX is cleared. This is not runtime-equivalence certification.

The full workflow, tests, audits and actual-index gate protect prior matches
and synchronize SQLite and dashboards. Native game behavior, complete linking,
Lisa_DrawPerspectiveRows region mapping, original executable layout and exact
executable equality remain unproven.

## Follow-up scheduling investigation

Fresh identity-first inspection of the complete search and its caller is in
build/name-pair-schedule-ghidra.json. Five code-free barrier placement trials
in build/name-pair-barrier-trials.json retain the six-byte difference and are
restored. The function and all compiler settings remain unchanged; the known
storage-field guard processor discrepancy is still unfinished. These failed
trials add no new comparison or execution-equivalence claim.


## Current producer/context follow-up

Fresh complete search119-byte evidence and caller windows are in
build/resource-table-rehash-ghidra.json. Two new full-TU C forms reuse the cached
capacity as the wrapped scan's zero marker; both retain119 bytes with16 differing
bytes. Rebasing both on the three matched mutators does not improve that result.
A symbolic119-byte search matches in isolation, but regresses Gfx_FreeTrackedBytes;
all four name-pair native bodies together also regress that established match.
These candidates are rejected and the original production C search is unchanged.
No unused declarations, guessed correspondence, padding or owner split are used
to evade that preservation gate. Current source/table fields and strict complete
range remain intact; the reordered wrap-scan fault state is still unfinished.
See windows_named_resource_registration.md for the accepted independent mutators.


## Nonregressing native lookup and tracked-free preservation

Fresh identity-first read-only build/resource-lookup-free-ghidra.json authenticates
the complete119-byte lookup, complete79-byte tracked free and reported caller
windows. Original SHA256 remains7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
This follow-up resolves the specific earlier producer/preservation limitation;
no prior failed trial or historical receipt is promoted to a fresh match.

The symbolic whole119-byte lookup preserves initial signed capacity comparison,
unbounded wrapped scan, separate first/wrapped hit/miss exits, key-before-zero-ID
checks, found-index write before live storage reload and incidental register/flag
state. In particular ECX and EDI are cleared before loading wrapped storage.
Found-output/control/slot aliases remain observable; no capacity/NULL/full-table
repair is added. Cdecl offsets include the actual saved DWORDs. Existing16-byte
control and8-byte pair assertions remain; there is no new backing or address.

Eleven complete-TU producers under resource-lookup-free-candidates retain their
actual source, compiler command, object hashes and all old-match comparisons.
Ten use C tracked-free preservation forms: unchanged baseline, unsigned index
with signed bounds, six empty-barrier positions and two loop-exit forms. Each
still emits reversed tracked-free CMP/Jcc operands in this context; two also
regress additional established matches. None is accepted. The final candidate
uses documented symbolic native schedules for lookup and tracked free. Lookup
matches all119 bytes, and tracked free retains its already-matched entire79-byte
instruction/reference tuple. Every609 prior match survives. No unused local,
padding, instruction payload, owner split, declaration-retention trick, flag or
comparison change is used. The code remains in its complete production unit.

Fresh /tmp/probe-resource-lookup-free.py executes actual lookup, name wrapper,
signed-byte hash and tracked free; only raw CRT free is explicitly modeled.
All668 paired cases agree:652 returns,16 faults, all129 instruction starts.
Each step compares GPR/EIP/EFLAGS, every captured physical x87 field/register,
ordered accesses/fault state and complete fixture/global/stack bytes. Independent
checks cover274 lookup results/index outputs,266 hashes and73 free/table/cursor
states. A separate guarded zero-capacity control verifies ECX=0 at the original
wrapped storage-field fault, preserving the exact processor prefix that earlier
C failed. Corpus cases include collision/wrap, signed/high-bit keys and capacities,
all nonzero single-byte name values, high-bit signed names, NULL/guarded names,
output aliases, unchecked reads beyond capacity, duplicate/unknown frees,
readonly tables/controls/outputs, callbacks and incoming DF. There are no bounded
walks in this corpus. Native heap/game/exceptions and executable equality remain
unverified; modeled free is not production heap validation.

One unchanged-source differing kind1 copier changes compiler register output.
The primitive descriptor and release bodies only rename same-offset own-section
LABEL symbols, retaining identical instruction bytes and relocation targets;
no differing sibling is inferred matched. Fresh full and actual-index objects
must bind these observations. Full workflow,171 tests, fidelity/provenance/history/
data/export audits, production link diagnostics and the normal staged rebuild
gate protect old matches and update SQLite, SQL, inventory and both dashboards.
Original executable layout, complete linking and byte-for-byte equality remain
unfinished.
